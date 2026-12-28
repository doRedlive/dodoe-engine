# World、场景与实体

[运行时目录](README.md) · [读取场景文件](../../guides/project.md) · [新增组件或系统](../../guides/engine.md)

要找“谁在改这个物体”，先确认 World 当前运行状态，再确认实体属于哪个 Scene，最后找读写它的组件和系统。

## 所有权与身份

| 对象 | 职责 | 入口 |
|---|---|---|
| World | 持有场景集合、活动列表、当前场景、系统和命令缓冲 | [world.cpp](../../../engine/src/runtime/function/world/world.cpp) |
| Scene | 管理 Registry 和 UUID 到实体的映射、保存和恢复 | [scene.cpp](../../../engine/src/runtime/function/world/scene.cpp) |
| Entity | 指向某个场景中实体的轻量句柄 | [entity.h](../../../engine/src/runtime/function/world/entity.h) · [registry.h](../../../engine/src/runtime/function/world/registry.h) |
| Component | 持有数据和变更通知 | [组件目录](../../../engine/src/runtime/function/world/components) · [ComponentDB](../../../engine/src/runtime/core/meta/component_db.cpp) |
| System | 遍历匹配的实体，执行每帧、固定步或清理工作 | [系统目录](../../../engine/src/runtime/function/world/systems) |

`Scene::createEntity` 添加 ID、Tag、Transform 和 Active 组件。用 `tryGetEntityByUUID` 重新定位已保存的身份，使用前检查句柄。卸载、恢复快照或销毁后，重新取得场景与实体。资源引用里的 `ObjectID` 另见 [对象身份](../core/object-reference.md)。

## 加载、激活和卸载

- `createScene(name)` 在 World 中创建或取得同名场景。`getScene(name)` 查找已有对象。
- `loadScene(name, mode)` 解析 `Scenes/<name>.doscn`。资源内部 `m_name` 为空时回退到传入名。若已有同名场景，这条同步路径会复用它。再次 load 不保证重读文件内容。
- `Single` 先停用现有活动场景，使新场景成为当前场景。`Additive` 保留其他活动场景，已有当前场景时不会自动取代它。多个场景可以一起更新，`getActiveScene()` 只返回其中的当前场景。
- `deactivateScene` 停止当前状态下该场景的生命周期并移出活动列表。`unloadScene` 还会删除场景。`deleteScene` 拒绝直接删除仍活动的场景。
- 异步路径从 `loadSceneAsync` 查起。`World::update` 先 `drainAsyncCompletions`，再进入本帧模拟。

## 三种状态

| 状态 | 工作 | 验证 |
|---|---|---|
| Simulation | 运行模拟系统，可更新相机、动画、渲染等 | 预览可见不代表已调用玩法脚本 |
| Runtime | 步进物理、运行脚本和各活动场景的系统 | 用启动日志和输入反馈确认 |
| Pause | 保留本轮运行会话，常规更新分支停止 | 恢复时不应重新触发整个启动流程 |

`Simulation → Runtime` 时，`capturePlayState` 为当时活动的场景建立快照。返回 Simulation 时，`restorePlayState` 对仍活动且有快照的场景反序列化并解析引用。暂停后直接停止也会结束运行会话。这个过程没有撤回外部文件写入的能力。

## 一帧里何时看得到修改

```text
World::update
  ├─ 处理异步完成项
  ├─ Runtime 且 dt > 0 时步进物理
  │    └─ 固定步回调 → ScriptSystem 和 gameplay systems
  ├─ 有活动场景时调用 ScriptSystem::onRuntimeUpdate
  └─ 对每个活动场景调用 Scene::onRuntimeUpdate
       ├─ 串行更新 gameplay systems（Lua、Python 组件等）
       ├─ apply 并 reset 命令缓冲
       └─ 按依赖图执行 runtime systems
```

图中展开的是 Runtime 分支。`System::getAccess` 描述读、写和结构变更。检查系统顺序时看 `World::setupSystems` 和任务图。`EngineMode::TwoD` 下不会创建 3D 物理、网格渲染、天空光等部分系统。脚本真正走哪条路径见 [脚本宿主](../scripting/scripting.md)。

## 按症状查组件

| 症状 | 先查 | 再追 |
|---|---|---|
| 数值变了，物体没动 | `TransformComponent::setPosition` 是否触发 `markChanged` | 父级、世界矩阵及物理回写 |
| 子节点突然消失 | `ActiveComponent` 与 `HierarchyComponent` | `activeInHierarchy()` 及使用它的系统 |
| 逻辑正常但无画面 | Camera、SpriteRenderer 或 MeshRenderer | [渲染资源同步](../rendering/resources.md) |
| 组件保存后没了 | `ComponentDB::Entry` 的读写函数、反射字段 | 原生和托管载荷是否写入正确的数组 |
| 实例展开与保存内容不同 | `PrefabInstanceComponent` | [模板与覆盖数据](prefab.md) |

`Scene::serialize` 与 `deserialize` 使用 `SceneRes`、`EntityRes`、`ComponentRes`。原生和托管载荷分开保存。改持久化字段时至少验证新建、读旧文件、保存重开和 Play 后恢复这四条路径。
