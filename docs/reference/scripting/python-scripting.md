# Python 脚本编写参考

[脚本目录](README.md) · [工程路径](../../guides/project.md) · [原生绑定](../../../engine/src/runtime/function/script/python)

`dodoe` 是引擎内嵌解释器提供的模块。以下片段需要当前环境提供 Python 扩展。要核实接口，先查 [模块注册表](../../../engine/src/runtime/function/script/python/py_bindings.cpp)，再查对应的 `py_bindings_*.cpp`。

## 三种入口

| 用途 | 放在哪里 | 宿主执行什么 |
|---|---|---|
| 全局逻辑 | `Assets/Scripts/main.py` | 读取模块级 `doStart`、`doUpdate`、`doFixedUpdate`、`doFinalize` |
| 单个物体 | `PythonScriptComponent.script_path`，如 `Scripts/Drift.py` | 找名为 `Behaviour` 的类，传入当前 Entity 实例化 |
| 编辑器工具 | 可信的独立 `.py` 文件 | 注册表中的 `script.execute path=<文件>` 立即执行文件顶层代码 |

### 主脚本

```python
import dodoe

def doStart():
    world = dodoe.getWorld()
    if world is not None and world.isValid():
        dodoe.logInfo(f"[Main] {world.getActiveSceneName()}")

def doUpdate(dt):
    pass

def doFixedUpdate(fixed_dt):
    pass

def doFinalize():
    dodoe.logInfo("[Main] stop")
```

回调可以省略，定义了就必须可调用。`doStart` 异常会影响主脚本后续调度。没有全局任务的项目可以只挂行为组件。

### 组件脚本

把下例存为 `Assets/Scripts/Drift.py`，挂到有 Transform 的实体，启用 `enabled`。每秒沿局部 X 正方向增加 2 个单位。用两个实体挂同一份脚本，可检查名称和位置是否独立。

```python
import dodoe

class Behaviour(dodoe.ScriptBehaviour):
    def onStart(self):
        self.speed = 2.0
        dodoe.logInfo(f"[Drift] {self.entity.getName()}")

    def onUpdate(self, dt):
        if not self.entity.isValid():
            return
        transform = self.entity.getComponent(dodoe.components.TransformComponent)
        if transform is None:
            return
        p = transform.position
        transform.position = dodoe.Vector3f(p.x + self.speed * dt, p.y, p.z)

    def onFixedUpdate(self, fixed_dt):
        pass

    def onFinalize(self):
        dodoe.logInfo("[Drift] stop")
```

- 文件名可变，类名固定为 `Behaviour`。基类构造函数设置 `self.entity`，若重写 `__init__` 要接收 `entity` 并调用 `super().__init__(entity)`。
- 每个行为有自己的 globals 和实例。共享模块可被多个实例导入，角色私有状态放在 `self`。
- [PythonScriptRunSystem](../../../engine/src/runtime/function/world/systems/python_script_run_sys.cpp) 按累计更新时间约每 0.5 秒检查入口文件是否存在、大小和修改时间。路径或签名变化时会卸载再创建。改了依赖模块后，停止再 Play 以重新导入。
- [PythonScriptExtension](../../../engine/src/runtime/function/script/python/python_script_extension.cpp) 会记录失败的回调名，该实例后续跳过这个回调。出现“只报一次然后不动”时，先查第一条 traceback，修复后重新载入实例。

### 只读工具

新建 `InspectScene.py`。若宿主已提供 [命令调用入口](../editor/ai-command-mcp.md)，行式写法为 `script.execute path=D:/Demo/InspectScene.py`，替换为实际绝对路径。行式命令按空白分词，路径含空格时用结构化参数传完整字符串。文件由 `eval_file` 直接执行，不会为工具自动调用 `doStart`。

```python
import dodoe

def inspect_scene():
    world = dodoe.getWorld()
    scene = world.getActiveScene() if world is not None and world.isValid() else None
    if scene is None or not scene.isValid():
        dodoe.logInfo("[Inspect] no active scene")
        return
    entities = scene.getEntities()
    dodoe.logInfo(f"[Inspect] {scene.getName()} ({len(entities)})")
    for entity in entities:
        if entity.isValid():
            dodoe.logInfo(f"{entity.getId()} {entity.getName()}")

inspect_scene()
```

没有命令入口时，可在练习工程的 `main.py` 里放入函数定义，将末行调用移到 `doStart()` 中。预期输出活动场景、数量和实体清单。这里读取运行时 World。编辑器命令 `query.entities` 读取文档模型，比较前先确认两边处于同一场景和状态。

## 常用对象

| 任务 | 调用 | 判定和注意点 |
|---|---|---|
| 取活动场景 | `dodoe.getWorld().getActiveScene()` | 分步判空。切场景后重新获取 |
| 按名或标签找实体 | `scene.findEntityByName(name)`、`scene.findEntitiesByTag(tag)` | 重名时核对 `getId()`，并检查有效性 |
| 组件读写 | `entity.hasComponent(t)`、`getComponent(t)`、`addComponent(t)`、`removeComponent(t)` | `t` 可取 `dodoe.components.TagComponent`，字段名为 `tag` |
| 二维运动 | `entity.setLinearVelocity(dodoe.Vector2f(x, y))` | 先确保实体有对应刚体。3D 对应 `setVelocity` 和 `Vector3f` |
| 输入 | `dodoe.getInputManager().isActionDown("Game/Jump")` | 前提是该动作已绑定且上下文已入栈 |
| 纹理 | `dodoe.getResourceManager().loadTexture2D("Textures/grm.jpg")` | 检查返回值与 `texture.valid`，路径需对应实际资产 |
| 时间 | `dodoe.Time.getFixedDeltaTime()` | 固定更新回调也会收到步长 |

继续查 [World](../../../engine/src/runtime/function/script/python/py_bindings_world.cpp)、[Entity](../../../engine/src/runtime/function/script/python/py_bindings_entity.cpp)、[UI](../../../engine/src/runtime/function/script/python/py_bindings_ui.cpp)、[物理](../../../engine/src/runtime/function/script/python/py_bindings_physics.cpp)、[Tilemap](../../../engine/src/runtime/function/script/python/py_bindings_tilemap.cpp) 和 [资源](../../../engine/src/runtime/function/script/python/py_bindings_resource.cpp)。[Showcase/test.py](../../../tests/Projects/Showcase/Assets/Scripts/test.py) 包含断言和创建实体等操作，适合在隔离场景中参考。
