# 给组件加一个字段

[文档中心](../README.md) · [原生组件速查](../reference/modules/components.md) · [引擎扩展](engine.md) · [AI 任务指南](../ai.md)

## 先看一个真实字段

[CameraComponent](../../engine/src/runtime/function/world/components/camera_component.h) 在 `STRUCT` 上声明了 `WhiteListFields, ScriptBind`。它的视野角声明如下。

```cpp
META(Enable, Range(1,179), Tooltip("Vertical field of view in degrees"))
float fov{60.0f};
```

| 从哪里使用 | 怎么读写 |
|---|---|
| 场景 JSON | 键名 `fov`，新组件的初始值为 60。回读时缺少键会保留组件原值。 |
| Inspector | 数字控件范围为 1 到 179，悬停查看单位。项目可覆盖提示。 |
| Lua / Python | 已取得相机组件后使用 `camera.fov = 75`。 |
| C# | 使用 `camera.Fov = 75f;`。大小写以生成的属性为准。 |
| AI | 在线查 `component.schema CameraComponent`，离线查 [JSON 目录](../../engine/src/_generated/reflection/components.schema.json) 的 `components.CameraComponent.fields`。 |

同一个组件的 `type` 有枚举选项，但没有登记脚本属性。编写脚本前查 `bindings`，不要根据 Inspector 是否可见推断语言支持。

## 一次改动经过哪些文件

1. 在 [组件目录](../../engine/src/runtime/function/world/components) 修改声明。普通数值提供初始值，写入有副作用时定义 `setXxx`。例子见 [TagComponent](../../engine/src/runtime/function/world/components/tag_component.h) 的 `setTag`，它会同步更新哈希和脏标记。
2. 如果新增组件，按 [ComponentDB](../../engine/src/runtime/core/meta/component_db.cpp) 登记添加权限、依赖和别名。已有组件加字段可以跳过这一步。
3. 引擎的元数据生成流程通过 [describeField](../../engine/src/metaparser/parser/generator/field_schema.cpp) 计算访问方法和脚本支持情况。[反射生成器](../../engine/src/metaparser/parser/generator/reflection_generator.cpp) 同步产出反射注册表和 JSON 目录，[绑定生成器](../../engine/src/metaparser/parser/generator/script_binding_generator.cpp) 输出语言接口。`_generated` 下的结果会被覆盖。
4. 等这些产物更新后，从仓库根目录执行下面的命令。第一条用已有 JSON 重写速查页，第二条只检查。若提示 `stale schema`，先核对声明及元数据生成结果。文档脚本不会重写语言接口。

```powershell
python -B scripts/generate_component_docs.py
python -B scripts/generate_component_docs.py --check
python -B scripts/check_docs.py
```

5. 验收时用非默认值做一次面板编辑、撤销重做、保存重开，再用所需语言赋值。检查最终效果，例如改 `tag` 后检查哈希，改 Transform 后检查世界矩阵。手写适配还要验证空引用和失效对象。

## 字段标注

| 标注 | 作用 |
|---|---|
| `Enable` | 将白名单字段纳入反射和序列化。仅运行时使用的缓存通常不加。 |
| `Range(min,max)` | Inspector 数值范围，要求两个有限数且下限不大于上限。脚本写入不会自动截断。 |
| `Tooltip("说明")` | Inspector 提示文字和速查页说明。 |
| `Hidden` / `ReadOnly` | 控制面板隐藏或只读。持久化与脚本权限独立。 |
| `LayerMask` / `EntityReference` | 选择层掩码或实体引用控件，避免依赖字段名。单个 `PPtr<T>` 使用资源控件。 |
| `NoScript` | 跳过此字段的自动脚本绑定。已有手写属性须同步移除。 |
| `LuaCustom` / `PythonCustom` | 该语言由手写适配提供同名属性，跳过重复的自动绑定。适配代码仍需实现。 |

白名单类只有加了 `ScriptBind` 才参与脚本生成。`snake_case` 的 `spatial_blend` 对应 `getSpatialBlend` 和 `setSpatialBlend`。访问器应为公开方法，getter 不接收参数，setter 接收一个字段值。生成器按名称查找，避免使用同名的不兼容方法。若存在 setter，它负责变更通知。没有 setter 时，生成的写入会给组件已有的布尔 `dirty` 赋值。直接修改 C++ 成员或修改对象内部的子字段不会自动调用外层 setter。

### 有特殊转换时

`PPtr<T>` 和 `UUID` 在 C# 代理中分别使用对象引用与 `ulong`。Lua、Python 需要按语言登记转换。可参照 [Lua 自定义绑定](../../engine/src/runtime/function/script/lua/lua_script_bindings_custom.h) 的 `sprite` 和 [Python 自定义绑定](../../engine/src/runtime/function/script/python/py_bindings_custom.h) 的 `clip`。手写适配负责保持 setter 和变更通知语义。扩展通用类型时，同时验证代理、原生调用参数和具体脚本值的转换。

## 查询和覆盖

没有打开编辑器时，可以只取一个组件的机器可读记录。

```powershell
python -B scripts/generate_component_docs.py --component CameraComponent
```

完整目录的 `schemaVersion` 当前为 `1`。`source` 相对 `engine/src`。`fields` 保留声明顺序，`name` 是原生字段名。`bindings.lua` 与 `bindings.python` 的值为 `auto` 或 `custom`。`bindings.csharp` 给出 `name` 和 `type`。某种语言缺席时不要为它生成该属性的访问代码。目录覆盖原生组件字段，手写方法、托管脚本类和动态对象需另查对应语言的 API。

在 Cakery 命令入口执行 `component.schema CameraComponent`，结构化调用使用 `{"type":"CameraComponent"}` 作为参数。结果来自当前 Inspector 元数据，可手动添加且有默认数据的原生组件还会返回 `defaults`。若范围与离线目录不同，检查 [inspectors.json](../../engine/res/editor/config/inspectors.json) 的分层配置。例如只在当前项目缩小相机范围，可以合并下面的内容。

```json
{
  "fieldAttributes": {
    "CameraComponent.fov": { "Range": [25, 100], "Tooltip": "Camera FOV (degrees)" }
  }
}
```

检查器会核对原生注册、白名单声明、反射产物、三种语言的属性与速查页。它按仓库的声明和模板格式读取文本。若调整模板布局或新增适配写法，也要更新 [检查器](../../scripts/generate_component_docs.py) 和相应用例。
