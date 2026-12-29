# 修改引擎时从哪里开始

[文档中心](../README.md) · [代码风格](../reference/core/code-style.md) · [工具与生成文件](../reference/core/tooling.md) · [验收与排障](debugging.md)

先选最接近需求的现有功能，沿数据流查明需要改哪几层。比如让角色按键变色，从现有脚本和 SpriteRenderer 的字段开始。只有缺少通用数据或行为时，才需要继续向下扩展。

## 选择代码入口

| 变化 | 第一站 | 接下来查 |
|---|---|---|
| 每个工程都需要的新组件 | [组件定义](../../engine/src/runtime/function/world/components) | ComponentDB、序列化、系统、编辑器、目标语言 |
| 新增脚本可调用的服务 | [脚本宿主](../reference/scripting/scripting.md) | 服务生命周期、绑定注册、参数转换、失败返回值 |
| 增加一种资源 | [类型表](../../engine/src/runtime/resource/asset/asset_type_registry.h) | [导入器](../../engine/src/runtime/resource/asset/importer)、[AssetManager](../../engine/src/runtime/resource/asset/asset_manager.cpp)、运行时消费者 |
| 编辑器面板和自动化 | [编辑器分层](../reference/editor/editor.md) | Session、命令、历史、文档同步 |
| 画面或性能 | [渲染目录](../reference/rendering/README.md) | World 提交、Feature、Pass、RenderGraph、后端 |

## 增加组件或字段

以“给一个已有组件增加可持久化参数”为例。先写清默认值、单位、合法范围和旧场景缺少字段时的行为。具体标注、脚本适配和文档同步参照[给组件加一个字段](field-schema.md)。

1. **定义**。参照 [TransformComponent](../../engine/src/runtime/function/world/components/transform_component.h)。`REFLECTION_TYPE`、`STRUCT` 和 `REFLECTION_BODY` 描述反射类型，白名单下的持久字段用 `META(Enable)`。运行时缓存如 `world_matrix` 和 dirty 回调无需照搬进场景。
2. **变更通知**。C++ 写位置用 `setPosition`，它会触发 `markChanged`、推进 revision 并通知脏队列。给新字段确定同样清晰的更新路径，避免面板数值已变、系统仍在读旧缓存。
3. **注册**。新增类型时到 [ComponentDB::registerBuiltinComponents](../../engine/src/runtime/core/meta/component_db.cpp) 对照相邻注册，决定是否允许手工添加、需要哪些依赖和旧名称别名。已有类型加字段无需再次注册类型。查 [Entry](../../engine/src/runtime/core/meta/component_db.h) 的 `defaultJson`、`readJson`、`writeJson` 及 `markDirty`。
4. **接入**。先从 [Scene](../../engine/src/runtime/function/world/scene.cpp) 的原生组件读写核对字段，再检查编辑器默认值、Inspector 和所需语言的代理。生成文件用于核对结果，长期修改放在声明、生成规则或手写绑定处。
5. **验收**。新建实体查默认值，改成非默认值，撤销再重做，保存重开，读取缺字段的旧场景。若提供脚本写入，再用脚本写一次并核对系统实际效果。

## 增加 World 系统

先决定是串行玩法逻辑、运行时系统，还是还需要 Simulation 预览。对照 [World::setupSystems](../../engine/src/runtime/function/world/world.cpp) 的 `registerGameplaySystem`、`registerRuntimeSystem`、`registerSimulationSystem`。注意 TwoD 分支，以及预览和运行是否应共享同一实例。

[System](../../engine/src/runtime/function/world/systems/system.h) 提供 `start`、`update`、`fixedUpdate`、`finalize` 和 `getAccess`。例如只读身份和层级、修改 Transform 的系统，可在类内这样声明访问意图。

```cpp
SystemAccess getAccess() const override {
    return SystemAccessBuilder{}
        .readsComponents<IDComponent, ActiveComponent, HierarchyComponent>()
        .writesComponents<TransformComponent>()
        .build();
}
```

实际读写集合以实现为准。增删组件或实体时还要设计安全的结构变更时机，检查 `hasStructuralChanges` 与命令缓冲。声明访问集合无法保护全局可变容器。固定步回调应查 `World::notifyFixedUpdate` 的实际分发对象，仅在普通系统里覆盖方法可能收不到回调。

参照 [精灵系统](../../engine/src/runtime/function/world/systems/sprite_renderer_run_sys.cpp)，分别处理首次出现、数据变更、失活或删除、场景停止。验证两次 Play 之间没有残留对象。

## 把一个接口暴露给脚本

| 语言 | 注册与实现 | 需要核对的边界 |
|---|---|---|
| Lua | [LuaScriptBindings](../../engine/src/runtime/function/script/lua/lua_script_bindings.cpp) → 对应 `lua_script_bindings_*.cpp` → [GameObject 门面](../../engine/src/runtime/function/script/lua/lua_script_object_model.cpp) | `dodoe` 表、冒号与点、失效对象行为、回调清理 |
| Python | [RegisterAll](../../engine/src/runtime/function/script/python/py_bindings.cpp) → 相应 `py_bindings_*.cpp` | 返回值所有权、对象有效性、工具与行为两条入口 |
| C# | [ScriptGlue](../../engine/src/runtime/function/script/script_glue.cpp) ↔ [NativeCalls](../../engine/src/scriptcore/Source/NativeCalls.cs) → [GreenCake](../../engine/src/scriptcore/Source) | 类型名、参数顺序、对象身份和重载后的引用 |

先查是否已经有反射生成的字段或同名定制绑定。选一个成功调用、一个缺组件或无场景的调用、一次重新进入来验证。最后把参数、单位、返回值与失败表现写进 [相应语言页](../reference/scripting/README.md)。

## 增加编辑器命令

跟读 [builtin_commands.cpp](../../engine/src/editor/core/commands/builtin_commands.cpp) 中的 `entity.rename` 与 `query.entities`。前者会修改文档，后者只查询。

1. 找到 Session 已有操作和撤销边界。新编辑操作应有可逆的命令，写清什么会被保存。
2. 在注册表声明名称、用途、参数类型、必填项和是否修改状态。输入不合法时先返回错误，避免部分写入。
3. 分别核对行式参数与结构化 JSON。尤其检查空格、布尔值、UUID 精度和可选参数。让结果包含可再次查询的身份。
4. 对照 [Console 测试](../../tests/unit/editor/test_console.cpp) 和 [MCP 测试](../../tests/unit/editor/test_mcp_protocol.cpp)，再检查 EditorSession、撤销重做和保存重开。接入 AI 前核对 [会话边界](../reference/editor/ai-command-mcp.md)。

## 修改一个渲染步骤

以精灵为例，从没有画面的第一处数据开始查。

1. [SpriteRendererRunSystem](../../engine/src/runtime/function/world/systems/sprite_renderer_run_sys.cpp) 解析资源、检查脏状态并向队列提交，失活后还要移除。先确认有可见对象。
2. [SpriteFeature](../../engine/src/runtime/function/render/render_pipeline/render_feature/sprite_feature.cpp) 初始化布局并在 `collectPasses` 中注册 SpritePass。确认目标管线确实收集了该功能。
3. [SpritePass::build](../../engine/src/runtime/function/render/render_pipeline/passes/render_sprite_pass.cpp) 处理附件、排序、上传与资源读取。实例缓冲按 Vertex 读，相机数据按 Constant 读。新增读取必须向图声明用途，不能只在绘制回调里绑定。
4. 比较 [RenderGraph](../reference/rendering/render-graph.md) 的依赖、裁剪、实际 pass 和输出。关闭功能、空场景、改变视口尺寸、多个同排序键精灵都要有可解释的结果。若基线渲染路径也应生效，另外检查 [baseline passes](../../engine/src/runtime/service/reference/passes)。

继续阅读 [Shader 参数](../reference/rendering/shader-system.md)、[材质](../reference/rendering/material-system.md)、[帧资源与提交](../reference/render-2d-submission.md) 和 [线程同步](../reference/rendering/threading.md)。
