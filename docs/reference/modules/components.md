# 原生组件字段速查

[组件开发指南](../../guides/field-schema.md) · [JSON 目录](../../../engine/src/_generated/reflection/components.schema.json) · [运行时模块](README.md)

共 49 个组件，305 个反射字段。由 `scripts/generate_component_docs.py` 生成，修改入口在组件声明。

Lua 和 Python 使用第一列的字段名。**手写**表示值的转换由绑定代码负责。横线表示该语言没有登记此字段。C# 列给出属性名和类型。范围是 Inspector 的默认提示。

## ActiveComponent

[查看声明](../../../engine/src/runtime/function/world/components/active_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `active_self` | `bool` | — | — | — | 写入后标脏 |

## AnimationDriveModeComponent

[查看声明](../../../engine/src/runtime/function/world/components/animation_drive_mode_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `mode` | `DriveMode` | — | — | — | `Animated=0`、`Kinematic=1`、`Ragdoll=2`、`Partial=3` |
| `enabled` | `bool` | 自动 | 自动 | `Enabled` (bool) | — |
| `ragdoll_blend` | `float` | 自动 | 自动 | `RagdollBlend` (float) | — |

## AnimatorComponent

[查看声明](../../../engine/src/runtime/function/world/components/animator_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `controller` | `PPtr<AnimatorController>` | — | 手写 | `Controller` (AnimatorController) | AssetHandle |
| `speed` | `Float` | 自动 | 自动 | `Speed` (float) | — |
| `play_on_awake` | `Bool` | 自动 | 自动 | `PlayOnAwake` (bool) | — |

## AudioListenerComponent

[查看声明](../../../engine/src/runtime/function/world/components/audio_listener_component.h)

此组件没有反射字段。

## AudioSourceComponent

[查看声明](../../../engine/src/runtime/function/world/components/audio_source_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `clip` | `PPtr<AudioClip>` | — | 手写 | `Clip` (AudioClip) | AssetHandle · `setClip()` |
| `volume` | `Float` | 自动 | 自动 | `Volume` (float) | `setVolume()` |
| `pitch` | `Float` | 自动 | 自动 | `Pitch` (float) | `setPitch()` |
| `loop` | `Bool` | 自动 | 自动 | `Loop` (bool) | `setLoop()` |
| `play_on_awake` | `Bool` | 自动 | 自动 | `PlayOnAwake` (bool) | 写入后标脏 |
| `spatial_blend` | `Float` | 自动 | 自动 | `SpatialBlend` (float) | `setSpatialBlend()` |

## BoneAttachmentComponent

[查看声明](../../../engine/src/runtime/function/world/components/bone_attachment_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `bone_name` | `String` | 自动 | 自动 | `BoneName` (string) | — |
| `local_offset` | `Vector3f` | 自动 | 自动 | `LocalOffset` (Vector3f) | — |
| `follow_rotation` | `bool` | 自动 | 自动 | `FollowRotation` (bool) | — |

## BoxCollider2DComponent

[查看声明](../../../engine/src/runtime/function/world/components/collider2d_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `offset` | `Vector2f` | 自动 | 自动 | `Offset` (Vector2f) | — |
| `size` | `Vector2f` | 自动 | 自动 | `Size` (Vector2f) | — |
| `is_sensor` | `bool` | 自动 | 自动 | `IsSensor` (bool) | — |
| `layer` | `uint32_t` | 自动 | 自动 | `Layer` (uint) | LayerMask |
| `mask` | `uint32_t` | 自动 | 自动 | `Mask` (uint) | LayerMask |
| `density` | `float` | 自动 | 自动 | `Density` (float) | — |
| `friction` | `float` | 自动 | 自动 | `Friction` (float) | — |
| `restitution` | `float` | 自动 | 自动 | `Restitution` (float) | — |
| `restitution_threshold` | `float` | 自动 | 自动 | `RestitutionThreshold` (float) | — |

## BoxColliderComponent

[查看声明](../../../engine/src/runtime/function/world/components/box_collider_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `offset` | `Vector3f` | 自动 | 自动 | `Offset` (Vector3f) | — |
| `rotation` | `Vector3f` | 自动 | 自动 | `Rotation` (Vector3f) | — |
| `size` | `Vector3f` | 自动 | 自动 | `Size` (Vector3f) | — |
| `is_sensor` | `bool` | 自动 | 自动 | `IsSensor` (bool) | — |
| `layer` | `uint32_t` | 自动 | 自动 | `Layer` (uint) | LayerMask |
| `mask` | `uint32_t` | 自动 | 自动 | `Mask` (uint) | LayerMask |
| `density` | `float` | 自动 | 自动 | `Density` (float) | — |
| `friction` | `float` | 自动 | 自动 | `Friction` (float) | — |
| `restitution` | `float` | 自动 | 自动 | `Restitution` (float) | — |
| `material` | `PPtr<PhysicsMaterial>` | — | — | `Material` (PhysicsMaterial) | AssetHandle |

## CameraComponent

[查看声明](../../../engine/src/runtime/function/world/components/camera_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `type` | `CameraType` | — | — | — | `None=0`、`Perspective=1`、`Orthographic=2` · 写入后标脏 |
| `zoom` | `float` | 自动 | 自动 | `Zoom` (float) | `setZoom()` |
| `ortho_size` | `float` | 自动 | 自动 | `OrthoSize` (float) | 0.001 ～ 100000 · Orthographic half-height in world units · 写入后标脏 |
| `fov` | `float` | 自动 | 自动 | `Fov` (float) | 1 ～ 179 · Vertical field of view in degrees · 写入后标脏 |
| `near_plane` | `float` | 自动 | 自动 | `NearPlane` (float) | 0.001 ～ 1000 · Near clipping distance · 写入后标脏 |
| `far_plane` | `float` | 自动 | 自动 | `FarPlane` (float) | 1 ～ 100000 · Far clipping distance · 写入后标脏 |
| `background` | `Color` | 自动 | 自动 | `Background` (Color) | 写入后标脏 |

## CapsuleCollider2DComponent

[查看声明](../../../engine/src/runtime/function/world/components/collider2d_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `offset` | `Vector2f` | 自动 | 自动 | `Offset` (Vector2f) | — |
| `size` | `Vector2f` | 自动 | 自动 | `Size` (Vector2f) | — |
| `radius` | `float` | 自动 | 自动 | `Radius` (float) | — |
| `is_sensor` | `bool` | 自动 | 自动 | `IsSensor` (bool) | — |
| `layer` | `uint32_t` | 自动 | 自动 | `Layer` (uint) | LayerMask |
| `mask` | `uint32_t` | 自动 | 自动 | `Mask` (uint) | LayerMask |
| `density` | `float` | 自动 | 自动 | `Density` (float) | — |
| `friction` | `float` | 自动 | 自动 | `Friction` (float) | — |
| `restitution` | `float` | 自动 | 自动 | `Restitution` (float) | — |
| `restitution_threshold` | `float` | 自动 | 自动 | `RestitutionThreshold` (float) | — |

## CapsuleColliderComponent

[查看声明](../../../engine/src/runtime/function/world/components/capsule_collider_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `offset` | `Vector3f` | 自动 | 自动 | `Offset` (Vector3f) | — |
| `rotation` | `Vector3f` | 自动 | 自动 | `Rotation` (Vector3f) | — |
| `radius` | `float` | 自动 | 自动 | `Radius` (float) | — |
| `half_height` | `float` | 自动 | 自动 | `HalfHeight` (float) | — |
| `is_sensor` | `bool` | 自动 | 自动 | `IsSensor` (bool) | — |
| `layer` | `uint32_t` | 自动 | 自动 | `Layer` (uint) | LayerMask |
| `mask` | `uint32_t` | 自动 | 自动 | `Mask` (uint) | LayerMask |
| `density` | `float` | 自动 | 自动 | `Density` (float) | — |
| `friction` | `float` | 自动 | 自动 | `Friction` (float) | — |
| `restitution` | `float` | 自动 | 自动 | `Restitution` (float) | — |
| `material` | `PPtr<PhysicsMaterial>` | — | — | `Material` (PhysicsMaterial) | AssetHandle |

## CircleCollider2DComponent

[查看声明](../../../engine/src/runtime/function/world/components/collider2d_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `offset` | `Vector2f` | 自动 | 自动 | `Offset` (Vector2f) | — |
| `radius` | `float` | 自动 | 自动 | `Radius` (float) | — |
| `is_sensor` | `bool` | 自动 | 自动 | `IsSensor` (bool) | — |
| `layer` | `uint32_t` | 自动 | 自动 | `Layer` (uint) | LayerMask |
| `mask` | `uint32_t` | 自动 | 自动 | `Mask` (uint) | LayerMask |
| `density` | `float` | 自动 | 自动 | `Density` (float) | — |
| `friction` | `float` | 自动 | 自动 | `Friction` (float) | — |
| `restitution` | `float` | 自动 | 自动 | `Restitution` (float) | — |
| `restitution_threshold` | `float` | 自动 | 自动 | `RestitutionThreshold` (float) | — |

## CircleRendererComponent

[查看声明](../../../engine/src/runtime/function/world/components/circle_renderer_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `radius` | `Float` | 自动 | 自动 | `Radius` (float) | 写入后标脏 |
| `color` | `Color` | 自动 | 自动 | `Color` (Color) | 写入后标脏 |
| `segments` | `UInt32` | 自动 | 自动 | `Segments` (uint) | 写入后标脏 |
| `thickness` | `Float` | 自动 | 自动 | `Thickness` (float) | 写入后标脏 |

## ConvexHullColliderComponent

[查看声明](../../../engine/src/runtime/function/world/components/convex_hull_collider_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `offset` | `Vector3f` | 自动 | 自动 | `Offset` (Vector3f) | — |
| `rotation` | `Vector3f` | 自动 | 自动 | `Rotation` (Vector3f) | — |
| `points` | `DynamicArray<Vector3f>` | — | — | — | Array |
| `is_sensor` | `bool` | 自动 | 自动 | `IsSensor` (bool) | — |
| `layer` | `uint32_t` | 自动 | 自动 | `Layer` (uint) | LayerMask |
| `mask` | `uint32_t` | 自动 | 自动 | `Mask` (uint) | LayerMask |
| `density` | `float` | 自动 | 自动 | `Density` (float) | — |
| `friction` | `float` | 自动 | 自动 | `Friction` (float) | — |
| `restitution` | `float` | 自动 | 自动 | `Restitution` (float) | — |
| `material` | `PPtr<PhysicsMaterial>` | — | — | `Material` (PhysicsMaterial) | AssetHandle |

## CylinderColliderComponent

[查看声明](../../../engine/src/runtime/function/world/components/cylinder_collider_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `offset` | `Vector3f` | 自动 | 自动 | `Offset` (Vector3f) | — |
| `rotation` | `Vector3f` | 自动 | 自动 | `Rotation` (Vector3f) | — |
| `radius` | `float` | 自动 | 自动 | `Radius` (float) | — |
| `half_height` | `float` | 自动 | 自动 | `HalfHeight` (float) | — |
| `is_sensor` | `bool` | 自动 | 自动 | `IsSensor` (bool) | — |
| `layer` | `uint32_t` | 自动 | 自动 | `Layer` (uint) | LayerMask |
| `mask` | `uint32_t` | 自动 | 自动 | `Mask` (uint) | LayerMask |
| `density` | `float` | 自动 | 自动 | `Density` (float) | — |
| `friction` | `float` | 自动 | 自动 | `Friction` (float) | — |
| `restitution` | `float` | 自动 | 自动 | `Restitution` (float) | — |
| `material` | `PPtr<PhysicsMaterial>` | — | — | `Material` (PhysicsMaterial) | AssetHandle |

## DecalRendererComponent

[查看声明](../../../engine/src/runtime/function/world/components/decal_renderer_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `texture` | `PPtr<Texture2D>` | — | — | `Texture` (Texture2D) | AssetHandle · 写入后标脏 |
| `tint` | `Vector4f` | 自动 | 自动 | `Tint` (Vector4f) | 写入后标脏 |
| `opacity` | `Float` | 自动 | 自动 | `Opacity` (float) | 写入后标脏 |
| `projection_depth` | `Float` | 自动 | 自动 | `ProjectionDepth` (float) | 写入后标脏 |
| `normal_fade` | `Float` | 自动 | 自动 | `NormalFade` (float) | 写入后标脏 |
| `edge_fade` | `Float` | 自动 | 自动 | `EdgeFade` (float) | 写入后标脏 |
| `enabled` | `Bool` | 自动 | 自动 | `Enabled` (bool) | 写入后标脏 |

## DirectionalLightComponent

[查看声明](../../../engine/src/runtime/function/world/components/light_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `color` | `Color` | 自动 | 自动 | `Color` (Color) | 写入后标脏 |
| `intensity` | `float` | 自动 | 自动 | `Intensity` (float) | 写入后标脏 |

## DistanceJoint2DComponent

[查看声明](../../../engine/src/runtime/function/world/components/joint2d_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `target_entity` | `UUID` | — | 手写 | `TargetEntity` (ulong) | EntityReference |
| `local_anchor_a` | `Vector2f` | 自动 | 自动 | `LocalAnchorA` (Vector2f) | — |
| `local_anchor_b` | `Vector2f` | 自动 | 自动 | `LocalAnchorB` (Vector2f) | — |
| `length` | `float` | 自动 | 自动 | `Length` (float) | — |
| `frequency` | `float` | 自动 | 自动 | `Frequency` (float) | — |
| `damping_ratio` | `float` | 自动 | 自动 | `DampingRatio` (float) | — |

## EdgeCollider2DComponent

[查看声明](../../../engine/src/runtime/function/world/components/collider2d_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `offset` | `Vector2f` | 自动 | 自动 | `Offset` (Vector2f) | — |
| `points` | `DynamicArray<Vector2f>` | — | — | — | Array |
| `is_sensor` | `bool` | 自动 | 自动 | `IsSensor` (bool) | — |
| `layer` | `uint32_t` | 自动 | 自动 | `Layer` (uint) | LayerMask |
| `mask` | `uint32_t` | 自动 | 自动 | `Mask` (uint) | LayerMask |
| `friction` | `float` | 自动 | 自动 | `Friction` (float) | — |
| `restitution` | `float` | 自动 | 自动 | `Restitution` (float) | — |

## FixedJoint2DComponent

[查看声明](../../../engine/src/runtime/function/world/components/joint2d_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `target_entity` | `UUID` | — | 手写 | `TargetEntity` (ulong) | EntityReference |
| `local_anchor_a` | `Vector2f` | 自动 | 自动 | `LocalAnchorA` (Vector2f) | — |
| `local_anchor_b` | `Vector2f` | 自动 | 自动 | `LocalAnchorB` (Vector2f) | — |
| `frequency` | `float` | 自动 | 自动 | `Frequency` (float) | — |
| `damping_ratio` | `float` | 自动 | 自动 | `DampingRatio` (float) | — |

## FoliageRendererComponent

[查看声明](../../../engine/src/runtime/function/world/components/foliage_renderer_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `mesh` | `PPtr<Mesh>` | — | 手写 | `Mesh` (Mesh) | AssetHandle · 写入后标脏 |
| `override_materials` | `DynamicArray<PPtr<Material>>` | — | — | — | Array · 写入后标脏 |
| `mobility` | `PrimitiveMobility` | — | — | — | `Static=0`、`Stationary=1`、`Movable=2` · 写入后标脏 |
| `visible` | `bool` | 自动 | 自动 | `Visible` (bool) | 写入后标脏 |
| `cast_shadow` | `bool` | 自动 | 自动 | `CastShadow` (bool) | 写入后标脏 |
| `instance_bounds_extent` | `Vector3f` | 自动 | 自动 | `InstanceBoundsExtent` (Vector3f) | 写入后标脏 |
| `instances` | `DynamicArray<FoliageRendererInstance>` | — | — | — | Array · 写入后标脏 |

## HierarchyComponent

[查看声明](../../../engine/src/runtime/function/world/components/hierarchy_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `parent_uuid` | `UUID` | — | 手写 | `ParentUuid` (ulong) | EntityReference · 写入后标脏 |
| `child_count` | `int` | 自动 | 自动 | `ChildCount` (int) | 写入后标脏 |

## IDComponent

[查看声明](../../../engine/src/runtime/function/world/components/id_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `id` | `UUID` | — | — | — | 写入后标脏 |
| `name` | `String` | — | — | — | `setName()` |

## InstancedMeshRendererComponent

[查看声明](../../../engine/src/runtime/function/world/components/instanced_mesh_renderer_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `mesh` | `PPtr<Mesh>` | 手写 | 手写 | `Mesh` (Mesh) | AssetHandle · 写入后标脏 |
| `section_index` | `Int32` | 自动 | 自动 | `SectionIndex` (int) | 写入后标脏 |
| `override_materials` | `DynamicArray<PPtr<Material>>` | — | — | — | Array · 写入后标脏 |
| `mobility` | `PrimitiveMobility` | — | — | — | `Static=0`、`Stationary=1`、`Movable=2` · 写入后标脏 |
| `visible` | `bool` | 自动 | 自动 | `Visible` (bool) | 写入后标脏 |
| `cast_shadow` | `bool` | 自动 | 自动 | `CastShadow` (bool) | 写入后标脏 |
| `instances` | `DynamicArray<InstancedMeshRendererInstance>` | 手写 | 手写 | — | Array · 写入后标脏 |

## Joint3DComponent

[查看声明](../../../engine/src/runtime/function/world/components/joint3d_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `type` | `JointType` | — | — | — | `Fixed=0`、`Point=1`、`Distance=2`、`Hinge=3`、`Slider=4`、`SwingTwist=5` |
| `target_entity` | `UUID` | — | — | `TargetEntity` (ulong) | EntityReference |
| `local_anchor_a` | `Vector3f` | 自动 | 自动 | `LocalAnchorA` (Vector3f) | — |
| `local_anchor_b` | `Vector3f` | 自动 | 自动 | `LocalAnchorB` (Vector3f) | — |
| `axis_a` | `Vector3f` | 自动 | 自动 | `AxisA` (Vector3f) | — |
| `axis_b` | `Vector3f` | 自动 | 自动 | `AxisB` (Vector3f) | — |
| `normal_a` | `Vector3f` | 自动 | 自动 | `NormalA` (Vector3f) | — |
| `normal_b` | `Vector3f` | 自动 | 自动 | `NormalB` (Vector3f) | — |
| `enable_limit` | `bool` | 自动 | 自动 | `EnableLimit` (bool) | — |
| `lower_limit` | `float` | 自动 | 自动 | `LowerLimit` (float) | — |
| `upper_limit` | `float` | 自动 | 自动 | `UpperLimit` (float) | — |
| `cone_angle` | `float` | 自动 | 自动 | `ConeAngle` (float) | — |
| `enable_motor` | `bool` | 自动 | 自动 | `EnableMotor` (bool) | — |
| `motor_velocity` | `float` | 自动 | 自动 | `MotorVelocity` (float) | — |
| `motor_max_force` | `float` | 自动 | 自动 | `MotorMaxForce` (float) | — |
| `spring_frequency` | `float` | 自动 | 自动 | `SpringFrequency` (float) | — |
| `spring_damping` | `float` | 自动 | 自动 | `SpringDamping` (float) | — |
| `break_impulse` | `float` | 自动 | 自动 | `BreakImpulse` (float) | — |
| `collide_bodies` | `bool` | 自动 | 自动 | `CollideBodies` (bool) | — |

## LineRendererComponent

[查看声明](../../../engine/src/runtime/function/world/components/line_renderer_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `direction` | `Vector2f` | 自动 | 自动 | `Direction` (Vector2f) | 写入后标脏 |
| `length` | `Float` | 自动 | 自动 | `Length` (float) | 写入后标脏 |
| `thickness` | `Float` | 自动 | 自动 | `Thickness` (float) | 写入后标脏 |
| `color` | `Color` | 自动 | 自动 | `Color` (Color) | 写入后标脏 |

## LuaScriptComponent

[查看声明](../../../engine/src/runtime/function/world/components/lua_script_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `script` | `PPtr<LuaScript>` | — | — | — | AssetHandle · 写入后标脏 |
| `enabled` | `bool` | — | — | — | 写入后标脏 |

## MeshColliderComponent

[查看声明](../../../engine/src/runtime/function/world/components/mesh_collider_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `mesh` | `PPtr<Mesh>` | — | — | `Mesh` (Mesh) | AssetHandle |
| `convex` | `bool` | 自动 | 自动 | `Convex` (bool) | — |
| `offset` | `Vector3f` | 自动 | 自动 | `Offset` (Vector3f) | — |
| `rotation` | `Vector3f` | 自动 | 自动 | `Rotation` (Vector3f) | — |
| `is_sensor` | `bool` | 自动 | 自动 | `IsSensor` (bool) | — |
| `layer` | `uint32_t` | 自动 | 自动 | `Layer` (uint) | LayerMask |
| `mask` | `uint32_t` | 自动 | 自动 | `Mask` (uint) | LayerMask |
| `density` | `float` | 自动 | 自动 | `Density` (float) | — |
| `friction` | `float` | 自动 | 自动 | `Friction` (float) | — |
| `restitution` | `float` | 自动 | 自动 | `Restitution` (float) | — |
| `material` | `PPtr<PhysicsMaterial>` | — | — | `Material` (PhysicsMaterial) | AssetHandle |

## MeshRendererComponent

[查看声明](../../../engine/src/runtime/function/world/components/mesh_renderer_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `mesh` | `PPtr<Mesh>` | — | 手写 | `Mesh` (Mesh) | AssetHandle · 写入后标脏 |
| `section_index` | `Int32` | 自动 | 自动 | `SectionIndex` (int) | 写入后标脏 |
| `override_materials` | `DynamicArray<PPtr<Material>>` | — | — | — | Array · 写入后标脏 |
| `visible` | `bool` | 自动 | 自动 | `Visible` (bool) | 写入后标脏 |
| `cast_shadow` | `bool` | 自动 | 自动 | `CastShadow` (bool) | 写入后标脏 |
| `mobility` | `PrimitiveMobility` | — | — | — | `Static=0`、`Stationary=1`、`Movable=2` · 写入后标脏 |

## ParticleEmitterComponent

[查看声明](../../../engine/src/runtime/function/world/components/particle_emitter_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `effect` | `PPtr<ParticleEffect>` | — | — | `Effect` (ParticleEffect) | AssetHandle · 写入后标脏 |
| `play_on_awake` | `Bool` | 自动 | 自动 | `PlayOnAwake` (bool) | 写入后标脏 |
| `time_scale` | `Float` | 自动 | 自动 | `TimeScale` (float) | 写入后标脏 |
| `seed` | `UInt32` | 自动 | 自动 | `Seed` (uint) | 写入后标脏 |
| `backend` | `ParticleBackendPolicy` | — | — | — | `Auto=0`、`ForceCPU=1`、`ForceGPU=2` · 写入后标脏 |
| `simulate_when_hidden` | `Bool` | 自动 | 自动 | `SimulateWhenHidden` (bool) | 写入后标脏 |

## PointLightComponent

[查看声明](../../../engine/src/runtime/function/world/components/light_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `color` | `Color` | 自动 | 自动 | `Color` (Color) | 写入后标脏 |
| `intensity` | `float` | 自动 | 自动 | `Intensity` (float) | 写入后标脏 |
| `radius` | `float` | 自动 | 自动 | `Radius` (float) | 写入后标脏 |
| `range` | `float` | 自动 | 自动 | `Range` (float) | 写入后标脏 |

## PolygonCollider2DComponent

[查看声明](../../../engine/src/runtime/function/world/components/collider2d_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `offset` | `Vector2f` | 自动 | 自动 | `Offset` (Vector2f) | — |
| `points` | `DynamicArray<Vector2f>` | — | — | — | Array |
| `is_sensor` | `bool` | 自动 | 自动 | `IsSensor` (bool) | — |
| `layer` | `uint32_t` | 自动 | 自动 | `Layer` (uint) | LayerMask |
| `mask` | `uint32_t` | 自动 | 自动 | `Mask` (uint) | LayerMask |
| `density` | `float` | 自动 | 自动 | `Density` (float) | — |
| `friction` | `float` | 自动 | 自动 | `Friction` (float) | — |
| `restitution` | `float` | 自动 | 自动 | `Restitution` (float) | — |
| `restitution_threshold` | `float` | 自动 | 自动 | `RestitutionThreshold` (float) | — |

## PrefabInstanceComponent

[查看声明](../../../engine/src/runtime/function/world/components/prefab_instance_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `prefab` | `PPtr<Prefab>` | — | 手写 | `Prefab` (Prefab) | AssetHandle |
| `position` | `Vector3f` | 自动 | 自动 | `Position` (Vector3f) | — |
| `rotation` | `Vector3f` | 自动 | 自动 | `Rotation` (Vector3f) | — |
| `scale` | `Vector3f` | 自动 | 自动 | `Scale` (Vector3f) | — |
| `overrides` | `String` | 自动 | 自动 | `Overrides` (string) | — |

## PythonScriptComponent

[查看声明](../../../engine/src/runtime/function/world/components/python_script_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `script_path` | `String` | 自动 | 自动 | `ScriptPath` (string) | 写入后标脏 |
| `enabled` | `bool` | 自动 | 自动 | `Enabled` (bool) | 写入后标脏 |

## RectRendererComponent

[查看声明](../../../engine/src/runtime/function/world/components/rect_renderer_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `size` | `Vector2f` | 自动 | 自动 | `Size` (Vector2f) | 写入后标脏 |
| `color` | `Color` | 自动 | 自动 | `Color` (Color) | 写入后标脏 |
| `thickness` | `Float` | 自动 | 自动 | `Thickness` (float) | 写入后标脏 |

## RevoluteJoint2DComponent

[查看声明](../../../engine/src/runtime/function/world/components/joint2d_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `target_entity` | `UUID` | — | 手写 | `TargetEntity` (ulong) | EntityReference |
| `local_anchor_a` | `Vector2f` | 自动 | 自动 | `LocalAnchorA` (Vector2f) | — |
| `local_anchor_b` | `Vector2f` | 自动 | 自动 | `LocalAnchorB` (Vector2f) | — |
| `enable_limit` | `bool` | 自动 | 自动 | `EnableLimit` (bool) | — |
| `lower_angle` | `float` | 自动 | 自动 | `LowerAngle` (float) | — |
| `upper_angle` | `float` | 自动 | 自动 | `UpperAngle` (float) | — |
| `enable_motor` | `bool` | 自动 | 自动 | `EnableMotor` (bool) | — |
| `motor_speed` | `float` | 自动 | 自动 | `MotorSpeed` (float) | — |
| `max_motor_torque` | `float` | 自动 | 自动 | `MaxMotorTorque` (float) | — |

## Rigidbody2DComponent

[查看声明](../../../engine/src/runtime/function/world/components/rigidbody2d_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `type` | `BodyType` | — | 手写 | — | `Static=0`、`Dynamic=1`、`Kinematic=2` |
| `gravity_scale` | `float` | 自动 | 自动 | `GravityScale` (float) | 0 ～ 10 · Multiplier for world gravity |
| `linear_drag` | `float` | 自动 | 自动 | `LinearDrag` (float) | — |
| `angular_drag` | `float` | 自动 | 自动 | `AngularDrag` (float) | — |
| `fixed_rotation` | `bool` | 自动 | 自动 | `FixedRotation` (bool) | — |

## RigidbodyComponent

[查看声明](../../../engine/src/runtime/function/world/components/rigidbody_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `type` | `BodyType` | 手写 | 手写 | — | `Static=0`、`Dynamic=1`、`Kinematic=2` |
| `gravity_scale` | `float` | 自动 | 自动 | `GravityScale` (float) | 0 ～ 10 · Multiplier for world gravity |
| `linear_damping` | `float` | 自动 | 自动 | `LinearDamping` (float) | — |
| `angular_damping` | `float` | 自动 | 自动 | `AngularDamping` (float) | — |
| `mass_override` | `float` | 自动 | 自动 | `MassOverride` (float) | — |
| `lock_rotation` | `bool` | 自动 | 自动 | `LockRotation` (bool) | — |
| `is_bullet` | `bool` | 自动 | 自动 | `IsBullet` (bool) | — |
| `enabled` | `bool` | 自动 | 自动 | `Enabled` (bool) | — |
| `motion_lock_flags` | `uint32_t` | 自动 | 自动 | `MotionLockFlags` (uint) | — |
| `emit_contact_events` | `bool` | 自动 | 自动 | `EmitContactEvents` (bool) | — |

## SkyLightComponent

[查看声明](../../../engine/src/runtime/function/world/components/sky_light_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `cubemap` | `PPtr<TextureCubemap>` | — | 手写 | `Cubemap` (TextureCubemap) | AssetHandle · 写入后标脏 |
| `intensity` | `Float` | 自动 | 自动 | `Intensity` (float) | 写入后标脏 |

## SliderJoint2DComponent

[查看声明](../../../engine/src/runtime/function/world/components/joint2d_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `target_entity` | `UUID` | — | 手写 | `TargetEntity` (ulong) | EntityReference |
| `local_anchor_a` | `Vector2f` | 自动 | 自动 | `LocalAnchorA` (Vector2f) | — |
| `local_anchor_b` | `Vector2f` | 自动 | 自动 | `LocalAnchorB` (Vector2f) | — |
| `axis` | `Vector2f` | 自动 | 自动 | `Axis` (Vector2f) | — |
| `enable_limit` | `bool` | 自动 | 自动 | `EnableLimit` (bool) | — |
| `lower_translation` | `float` | 自动 | 自动 | `LowerTranslation` (float) | — |
| `upper_translation` | `float` | 自动 | 自动 | `UpperTranslation` (float) | — |
| `enable_motor` | `bool` | 自动 | 自动 | `EnableMotor` (bool) | — |
| `motor_speed` | `float` | 自动 | 自动 | `MotorSpeed` (float) | — |
| `max_motor_force` | `float` | 自动 | 自动 | `MaxMotorForce` (float) | — |

## SphereColliderComponent

[查看声明](../../../engine/src/runtime/function/world/components/sphere_collider_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `offset` | `Vector3f` | 自动 | 自动 | `Offset` (Vector3f) | — |
| `rotation` | `Vector3f` | 自动 | 自动 | `Rotation` (Vector3f) | — |
| `radius` | `float` | 自动 | 自动 | `Radius` (float) | — |
| `is_sensor` | `bool` | 自动 | 自动 | `IsSensor` (bool) | — |
| `layer` | `uint32_t` | 自动 | 自动 | `Layer` (uint) | LayerMask |
| `mask` | `uint32_t` | 自动 | 自动 | `Mask` (uint) | LayerMask |
| `density` | `float` | 自动 | 自动 | `Density` (float) | — |
| `friction` | `float` | 自动 | 自动 | `Friction` (float) | — |
| `restitution` | `float` | 自动 | 自动 | `Restitution` (float) | — |
| `material` | `PPtr<PhysicsMaterial>` | — | — | `Material` (PhysicsMaterial) | AssetHandle |

## SpotLightComponent

[查看声明](../../../engine/src/runtime/function/world/components/light_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `color` | `Color` | 自动 | 自动 | `Color` (Color) | 写入后标脏 |
| `intensity` | `float` | 自动 | 自动 | `Intensity` (float) | 写入后标脏 |
| `radius` | `float` | 自动 | 自动 | `Radius` (float) | 写入后标脏 |
| `range` | `float` | 自动 | 自动 | `Range` (float) | 写入后标脏 |
| `inner_angle` | `float` | 自动 | 自动 | `InnerAngle` (float) | 写入后标脏 |
| `outer_angle` | `float` | 自动 | 自动 | `OuterAngle` (float) | 写入后标脏 |

## SpriteRendererComponent

[查看声明](../../../engine/src/runtime/function/world/components/sprite_renderer_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `sprite` | `PPtr<Sprite>` | 手写 | 手写 | `Sprite` (Sprite) | AssetHandle · 写入后标脏 |
| `flip` | `bool` | 自动 | 自动 | `Flip` (bool) | `setFlip()` |
| `pivot` | `Vector2f` | 自动 | 自动 | `Pivot` (Vector2f) | `setPivot()` |
| `depth` | `float` | 自动 | 自动 | `Depth` (float) | 写入后标脏 |
| `color` | `Color` | 自动 | 自动 | `Color` (Color) | `setColor()` |
| `sorting_layer` | `Int32` | 自动 | 自动 | `SortingLayer` (int) | 写入后标脏 |
| `order_in_layer` | `Int32` | 自动 | 自动 | `OrderInLayer` (int) | 写入后标脏 |

## TagComponent

[查看声明](../../../engine/src/runtime/function/world/components/tag_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `tag` | `String` | 自动 | 自动 | `Tag` (string) | Changing the tag also updates its hash · `setTag()` |

## TileLayerComponent

[查看声明](../../../engine/src/runtime/function/world/components/tilemap/tile_layer_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `layer_name` | `String` | 自动 | 自动 | `LayerName` (string) | — |
| `layer_width` | `UInt32` | 自动 | 自动 | `LayerWidth` (uint) | — |
| `layer_height` | `UInt32` | 自动 | 自动 | `LayerHeight` (uint) | — |
| `tiles` | `DynamicArray<UInt32>` | — | 手写 | — | Array |
| `visible` | `Bool` | 自动 | 自动 | `Visible` (bool) | — |
| `opacity` | `float` | 自动 | 自动 | `Opacity` (float) | — |
| `offset_x` | `Int32` | 自动 | 自动 | `OffsetX` (int) | — |
| `offset_y` | `Int32` | 自动 | 自动 | `OffsetY` (int) | — |
| `sorting_layer` | `Int32` | 自动 | 自动 | `SortingLayer` (int) | — |
| `order_in_layer` | `Int32` | 自动 | 自动 | `OrderInLayer` (int) | — |

## TilemapComponent

[查看声明](../../../engine/src/runtime/function/world/components/tilemap/tilemap_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `map_width` | `UInt32` | 自动 | 自动 | `MapWidth` (uint) | 写入后标脏 |
| `map_height` | `UInt32` | 自动 | 自动 | `MapHeight` (uint) | 写入后标脏 |
| `tile_width` | `UInt32` | 自动 | 自动 | `TileWidth` (uint) | 写入后标脏 |
| `tile_height` | `UInt32` | 自动 | 自动 | `TileHeight` (uint) | 写入后标脏 |
| `pixels_per_unit` | `Float` | 自动 | 自动 | `PixelsPerUnit` (float) | 1 ～ 10000 · Pixels per world unit; new tilemaps default to the project 2D setting · 写入后标脏 |
| `tilesets` | `DynamicArray<PPtr<Tileset>>` | — | — | — | Array · 写入后标脏 |

## TransformComponent

[查看声明](../../../engine/src/runtime/function/world/components/transform_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `position` | `Vector3f` | 自动 | 自动 | `Position` (Vector3f) | `setPosition()` |
| `rotation` | `Vector3f` | 自动 | 自动 | `Rotation` (Vector3f) | 0 ～ 360 · Euler angles (degrees) · `setRotation()` |
| `scale` | `Vector3f` | 自动 | 自动 | `Scale` (Vector3f) | `setScale()` |

## UIDocumentComponent

[查看声明](../../../engine/src/runtime/function/world/components/ui_document_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `document` | `PPtr<UIDocument>` | — | — | — | AssetHandle |

## WheelJoint2DComponent

[查看声明](../../../engine/src/runtime/function/world/components/joint2d_component.h)

| 字段 | C++ 类型 | Lua | Python | C# | Inspector 与写入行为 |
|---|---|---|---|---|---|
| `target_entity` | `UUID` | — | 手写 | `TargetEntity` (ulong) | EntityReference |
| `local_anchor_a` | `Vector2f` | 自动 | 自动 | `LocalAnchorA` (Vector2f) | — |
| `local_anchor_b` | `Vector2f` | 自动 | 自动 | `LocalAnchorB` (Vector2f) | — |
| `axis` | `Vector2f` | 自动 | 自动 | `Axis` (Vector2f) | — |
| `frequency` | `float` | 自动 | 自动 | `Frequency` (float) | — |
| `damping_ratio` | `float` | 自动 | 自动 | `DampingRatio` (float) | — |
| `enable_limit` | `bool` | 自动 | 自动 | `EnableLimit` (bool) | — |
| `lower_translation` | `float` | 自动 | 自动 | `LowerTranslation` (float) | — |
| `upper_translation` | `float` | 自动 | 自动 | `UpperTranslation` (float) | — |
| `enable_motor` | `bool` | 自动 | 自动 | `EnableMotor` (bool) | — |
| `motor_speed` | `float` | 自动 | 自动 | `MotorSpeed` (float) | — |
| `max_motor_torque` | `float` | 自动 | 自动 | `MaxMotorTorque` (float) | — |
