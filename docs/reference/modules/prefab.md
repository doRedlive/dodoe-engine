# Prefab：把一棵子树复用到多个位置

[运行时目录](README.md) · [工程和资源路径](../../guides/project.md) · [对象引用](../core/object-reference.md)

例如，路灯由底座、灯罩和灯光组成。把它们放到一个共同的根节点下，保存为一份 `.prefab`。关卡中两盏灯共享模板，各自保存摆放信息。先用普通场景副本练习。

## 从保存到重开

1. 在层级中选中唯一根节点 `Lamp`。确认所有希望复用的物体都在它下面。调用 [HierarchyPanel](../../../engine/src/editor/ui/panels/HierarchyPanel.cpp) 的 **Save As Prefab**，在项目资源目录内选择一个新路径，例如 `Prefabs/Lamp.prefab`。
2. 确认项目资源中能找到它。将该资源拖入场景两次，分别把两个实例根放在 X = 0 和 X = 5 的位置。保留原始对象时，注意区分源对象和两个新实例。
3. 保存场景并重新打开。分别展开两个实例，检查每份只有一套子节点、两个根位置仍然不同。再对其中一个实例做一次可撤销的修改，验证另一个没有变化。
4. 要验证子节点覆盖，单独改变一个子节点的原生字段，记录修改前后值，保存并重开。对子节点的增删、重排或脚本数据，逐项做同样的往返检查。

## 根、模板和实例的身份

| 数据 | 意义 | 实现 |
|---|---|---|
| `Prefab` 内的 `SceneRes` | 模板中保存的实体及组件 | [prefab.h](../../../engine/src/runtime/function/world/prefab.h) |
| `PrefabInstanceComponent` | 关联模板，记录位置、旋转、缩放与覆盖数据 | [实例组件](../../../engine/src/runtime/function/world/components/prefab_instance_component.h) |
| `PrefabNodeComponent.template_uuid` | 展开后的节点对应模板中的哪个节点 | [节点组件](../../../engine/src/runtime/function/world/components/prefab_node_component.h) |
| 实体 UUID | 当前场景中的实例身份 | [SceneImporter](../../../engine/src/runtime/service/world/scene_importer.cpp) |

`SceneImporter::InstantiatePrefab` 需要活动场景和可解析的模板。它先为每条模板记录创建新实体，再按父节点映射重建层级，恰有一个根时返回有效根。不要用模板 UUID 在场景中查某个具体实例。遇到无效根，先检查场景中是否已创建了部分节点，再决定如何重试。

## 为什么保存后看不到完整子树

[Scene::serialize](../../../engine/src/runtime/function/world/scene.cpp) 会收集实例下面的内部节点，跳过它们作为独立实体的写出。实例根同步 Transform，`SerializeInstanceOverrides` 按模板 UUID 对照组件，根的原生记录保留 ID、Active 和 PrefabInstance。反序列化时查找 `InstantiatePrefab` 和 `ApplyInstanceOverrides`，核对展开后的位置和覆盖值。

编辑器还有 [实例化命令](../../../engine/src/editor/core/commands/InstantiatePrefabCommand.cpp) 与 [PrefabService](../../../engine/src/editor/services/PrefabService.cpp)。排查重复展开，先分辨标记实体和实际子树，再检查 `IsPrefabInstanceExpanded`。排查资源丢失，先检查模板引用、`.meta` 和导入结果。设计背景见 [Prefab 方案](../../plan/dodoe-prefab-system.md)。

运行时脚本也可以创建实例：对已有的分组或实体调用 `GameObject:instantiatePrefab("Prefabs/Name.prefab")`，或在场景根层级调用 `scene:instantiatePrefab(...)`；返回的 `GameObject` 带有模板内的组件，Prefab 节点上的 `LuaScriptComponent` 会自动进入脚本生命周期。具体接口见 [Lua 脚本参考](../scripting/lua-scripting.md#prefab-实例化与层级)。
