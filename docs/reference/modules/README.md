# 运行时功能模块

[文档中心](../../README.md) · [工程与资产格式](../../guides/project.md) · [引擎扩展](../../guides/engine.md)

| 要处理的数据 | 参考 | 直接查实现 |
|---|---|---|
| 组件字段、枚举、脚本属性名和面板提示 | [组件字段速查](components.md) · [增加字段](../../guides/field-schema.md) | [JSON 目录](../../../engine/src/_generated/reflection/components.schema.json) |
| 场景切换、实体、组件、系统 | [World 生命周期](world.md) | [world](../../../engine/src/runtime/function/world) |
| 模板、实例、子节点覆盖 | [Prefab](prefab.md) | [SceneImporter](../../../engine/src/runtime/service/world/scene_importer.cpp) |
| 碰撞、动画、固定步 | [Physics、Animation、Time](simulation.md) | [physics](../../../engine/src/runtime/function/physics) · [animation](../../../engine/src/runtime/function/animation) · [time](../../../engine/src/runtime/function/time) |
| 音效、空间定位、粒子 | [音频与粒子](effects.md) | [audio](../../../engine/src/runtime/function/audio) · [particle](../../../engine/src/runtime/function/particle) |
| HUD、动作映射、窗口尺寸 | [UI、输入与窗口](ui-input-window.md) | [ui](../../../engine/src/runtime/function/ui) · [input](../../../engine/src/runtime/function/input) · [window](../../../engine/src/runtime/function/window) |
| 游戏行为与玩家存档 | [脚本入口](../scripting/README.md) · [计数器实战](../../guides/counter.md) | [script](../../../engine/src/runtime/function/script) · [project](../../../engine/src/runtime/core/project) |
| 从世界到画面 | [2D 提交](../render-2d-submission.md) · [Tilemap](../rendering/tilemap.md) · [渲染管线](../rendering/render-pipeline.md) | [系统实现](../../../engine/src/runtime/function/world/systems) |

`simulation.md` 同时记录了后续工作。判断某个玩法能否直接调用时，还需查对应语言的绑定。
