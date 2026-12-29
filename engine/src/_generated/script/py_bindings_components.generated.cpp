#ifdef DODOE_PYTHON_ENABLED

#include "runtime/function/script/python/py_bindings.h"

#include "runtime/function/world/components.h"
#include "runtime/function/world/entity.h"
#include "runtime/function/script/python/py_bindings_custom.h"

namespace dodoe::py_bindings {

void RegisterGeneratedComponents(py::module_& m) {
    {
    py::class_<AnimationDriveModeComponent> cls(m, "AnimationDriveModeComponent");
    cls.def(py::init<>())

        .def_readwrite("enabled", &AnimationDriveModeComponent::enabled)

        .def_readwrite("ragdoll_blend", &AnimationDriveModeComponent::ragdoll_blend)
        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<AnimationDriveModeComponent>("AnimationDriveModeComponent");
    }
    {
    py::class_<AnimatorComponent> cls(m, "AnimatorComponent");
    cls.def(py::init<>())


        .def_readwrite("speed", &AnimatorComponent::speed)

        .def_readwrite("play_on_awake", &AnimatorComponent::play_on_awake)
        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<AnimatorComponent>("AnimatorComponent");
    }
    {
    py::class_<AudioSourceComponent> cls(m, "AudioSourceComponent");
    cls.def(py::init<>())

        .def_property("volume", [](AudioSourceComponent& self) -> decltype(auto) { return (self.volume); },
                      [](AudioSourceComponent& self, const decltype(AudioSourceComponent::volume)& value) { self.setVolume(value); })

        .def_property("pitch", [](AudioSourceComponent& self) -> decltype(auto) { return (self.pitch); },
                      [](AudioSourceComponent& self, const decltype(AudioSourceComponent::pitch)& value) { self.setPitch(value); })

        .def_property("loop", [](AudioSourceComponent& self) -> decltype(auto) { return (self.loop); },
                      [](AudioSourceComponent& self, const decltype(AudioSourceComponent::loop)& value) { self.setLoop(value); })

        .def_property("play_on_awake", [](AudioSourceComponent& self) -> decltype(auto) { return (self.play_on_awake); },
                      [](AudioSourceComponent& self, const decltype(AudioSourceComponent::play_on_awake)& value) { self.play_on_awake = value; self.dirty = true; })

        .def_property("spatial_blend", [](AudioSourceComponent& self) -> decltype(auto) { return (self.spatial_blend); },
                      [](AudioSourceComponent& self, const decltype(AudioSourceComponent::spatial_blend)& value) { self.setSpatialBlend(value); })

        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<AudioSourceComponent>("AudioSourceComponent");
    }
    {
    py::class_<BoneAttachmentComponent> cls(m, "BoneAttachmentComponent");
    cls.def(py::init<>())

        .def_readwrite("bone_name", &BoneAttachmentComponent::bone_name)

        .def_readwrite("local_offset", &BoneAttachmentComponent::local_offset)

        .def_readwrite("follow_rotation", &BoneAttachmentComponent::follow_rotation)
        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<BoneAttachmentComponent>("BoneAttachmentComponent");
    }
    {
    py::class_<BoxColliderComponent> cls(m, "BoxColliderComponent");
    cls.def(py::init<>())

        .def_readwrite("offset", &BoxColliderComponent::offset)

        .def_readwrite("rotation", &BoxColliderComponent::rotation)

        .def_readwrite("size", &BoxColliderComponent::size)

        .def_readwrite("is_sensor", &BoxColliderComponent::is_sensor)

        .def_readwrite("layer", &BoxColliderComponent::layer)

        .def_readwrite("mask", &BoxColliderComponent::mask)

        .def_readwrite("density", &BoxColliderComponent::density)

        .def_readwrite("friction", &BoxColliderComponent::friction)

        .def_readwrite("restitution", &BoxColliderComponent::restitution)

        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<BoxColliderComponent>("BoxColliderComponent");
    }
    {
    py::class_<CameraComponent> cls(m, "CameraComponent");
    cls.def(py::init<>())
        .def_property("zoom", [](CameraComponent& self) -> decltype(auto) { return (self.zoom); },
                      [](CameraComponent& self, const decltype(CameraComponent::zoom)& value) { self.setZoom(value); })

        .def_property("fov", [](CameraComponent& self) -> decltype(auto) { return (self.fov); },
                      [](CameraComponent& self, const decltype(CameraComponent::fov)& value) { self.fov = value; self.dirty = true; })

        .def_property("near_plane", [](CameraComponent& self) -> decltype(auto) { return (self.near_plane); },
                      [](CameraComponent& self, const decltype(CameraComponent::near_plane)& value) { self.near_plane = value; self.dirty = true; })

        .def_property("far_plane", [](CameraComponent& self) -> decltype(auto) { return (self.far_plane); },
                      [](CameraComponent& self, const decltype(CameraComponent::far_plane)& value) { self.far_plane = value; self.dirty = true; })

        .def_property("aspect_ratio", [](CameraComponent& self) -> decltype(auto) { return (self.aspect_ratio); },
                      [](CameraComponent& self, const decltype(CameraComponent::aspect_ratio)& value) { self.aspect_ratio = value; self.dirty = true; })

        .def_property("background", [](CameraComponent& self) -> decltype(auto) { return (self.background); },
                      [](CameraComponent& self, const decltype(CameraComponent::background)& value) { self.background = value; self.dirty = true; })

        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<CameraComponent>("CameraComponent");
    }
    {
    py::class_<CapsuleColliderComponent> cls(m, "CapsuleColliderComponent");
    cls.def(py::init<>())

        .def_readwrite("offset", &CapsuleColliderComponent::offset)

        .def_readwrite("rotation", &CapsuleColliderComponent::rotation)

        .def_readwrite("radius", &CapsuleColliderComponent::radius)

        .def_readwrite("half_height", &CapsuleColliderComponent::half_height)

        .def_readwrite("is_sensor", &CapsuleColliderComponent::is_sensor)

        .def_readwrite("layer", &CapsuleColliderComponent::layer)

        .def_readwrite("mask", &CapsuleColliderComponent::mask)

        .def_readwrite("density", &CapsuleColliderComponent::density)

        .def_readwrite("friction", &CapsuleColliderComponent::friction)

        .def_readwrite("restitution", &CapsuleColliderComponent::restitution)

        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<CapsuleColliderComponent>("CapsuleColliderComponent");
    }
    {
    py::class_<CircleRendererComponent> cls(m, "CircleRendererComponent");
    cls.def(py::init<>())
        .def_property("radius", [](CircleRendererComponent& self) -> decltype(auto) { return (self.radius); },
                      [](CircleRendererComponent& self, const decltype(CircleRendererComponent::radius)& value) { self.radius = value; self.dirty = true; })

        .def_property("color", [](CircleRendererComponent& self) -> decltype(auto) { return (self.color); },
                      [](CircleRendererComponent& self, const decltype(CircleRendererComponent::color)& value) { self.color = value; self.dirty = true; })

        .def_property("segments", [](CircleRendererComponent& self) -> decltype(auto) { return (self.segments); },
                      [](CircleRendererComponent& self, const decltype(CircleRendererComponent::segments)& value) { self.segments = value; self.dirty = true; })

        .def_property("thickness", [](CircleRendererComponent& self) -> decltype(auto) { return (self.thickness); },
                      [](CircleRendererComponent& self, const decltype(CircleRendererComponent::thickness)& value) { self.thickness = value; self.dirty = true; })

        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<CircleRendererComponent>("CircleRendererComponent");
    }
    {
    py::class_<BoxCollider2DComponent> cls(m, "BoxCollider2DComponent");
    cls.def(py::init<>())

        .def_readwrite("offset", &BoxCollider2DComponent::offset)

        .def_readwrite("size", &BoxCollider2DComponent::size)

        .def_readwrite("is_sensor", &BoxCollider2DComponent::is_sensor)

        .def_readwrite("layer", &BoxCollider2DComponent::layer)

        .def_readwrite("mask", &BoxCollider2DComponent::mask)

        .def_readwrite("density", &BoxCollider2DComponent::density)

        .def_readwrite("friction", &BoxCollider2DComponent::friction)

        .def_readwrite("restitution", &BoxCollider2DComponent::restitution)

        .def_readwrite("restitution_threshold", &BoxCollider2DComponent::restitution_threshold)
        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<BoxCollider2DComponent>("BoxCollider2DComponent");
    }
    {
    py::class_<CircleCollider2DComponent> cls(m, "CircleCollider2DComponent");
    cls.def(py::init<>())

        .def_readwrite("offset", &CircleCollider2DComponent::offset)

        .def_readwrite("radius", &CircleCollider2DComponent::radius)

        .def_readwrite("is_sensor", &CircleCollider2DComponent::is_sensor)

        .def_readwrite("layer", &CircleCollider2DComponent::layer)

        .def_readwrite("mask", &CircleCollider2DComponent::mask)

        .def_readwrite("density", &CircleCollider2DComponent::density)

        .def_readwrite("friction", &CircleCollider2DComponent::friction)

        .def_readwrite("restitution", &CircleCollider2DComponent::restitution)

        .def_readwrite("restitution_threshold", &CircleCollider2DComponent::restitution_threshold)
        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<CircleCollider2DComponent>("CircleCollider2DComponent");
    }
    {
    py::class_<CapsuleCollider2DComponent> cls(m, "CapsuleCollider2DComponent");
    cls.def(py::init<>())

        .def_readwrite("offset", &CapsuleCollider2DComponent::offset)

        .def_readwrite("size", &CapsuleCollider2DComponent::size)

        .def_readwrite("radius", &CapsuleCollider2DComponent::radius)

        .def_readwrite("is_sensor", &CapsuleCollider2DComponent::is_sensor)

        .def_readwrite("layer", &CapsuleCollider2DComponent::layer)

        .def_readwrite("mask", &CapsuleCollider2DComponent::mask)

        .def_readwrite("density", &CapsuleCollider2DComponent::density)

        .def_readwrite("friction", &CapsuleCollider2DComponent::friction)

        .def_readwrite("restitution", &CapsuleCollider2DComponent::restitution)

        .def_readwrite("restitution_threshold", &CapsuleCollider2DComponent::restitution_threshold)
        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<CapsuleCollider2DComponent>("CapsuleCollider2DComponent");
    }
    {
    py::class_<EdgeCollider2DComponent> cls(m, "EdgeCollider2DComponent");
    cls.def(py::init<>())

        .def_readwrite("offset", &EdgeCollider2DComponent::offset)

        .def_readwrite("is_sensor", &EdgeCollider2DComponent::is_sensor)

        .def_readwrite("layer", &EdgeCollider2DComponent::layer)

        .def_readwrite("mask", &EdgeCollider2DComponent::mask)

        .def_readwrite("friction", &EdgeCollider2DComponent::friction)

        .def_readwrite("restitution", &EdgeCollider2DComponent::restitution)
        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<EdgeCollider2DComponent>("EdgeCollider2DComponent");
    }
    {
    py::class_<PolygonCollider2DComponent> cls(m, "PolygonCollider2DComponent");
    cls.def(py::init<>())

        .def_readwrite("offset", &PolygonCollider2DComponent::offset)

        .def_readwrite("is_sensor", &PolygonCollider2DComponent::is_sensor)

        .def_readwrite("layer", &PolygonCollider2DComponent::layer)

        .def_readwrite("mask", &PolygonCollider2DComponent::mask)

        .def_readwrite("density", &PolygonCollider2DComponent::density)

        .def_readwrite("friction", &PolygonCollider2DComponent::friction)

        .def_readwrite("restitution", &PolygonCollider2DComponent::restitution)

        .def_readwrite("restitution_threshold", &PolygonCollider2DComponent::restitution_threshold)
        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<PolygonCollider2DComponent>("PolygonCollider2DComponent");
    }
    {
    py::class_<ConvexHullColliderComponent> cls(m, "ConvexHullColliderComponent");
    cls.def(py::init<>())

        .def_readwrite("offset", &ConvexHullColliderComponent::offset)

        .def_readwrite("rotation", &ConvexHullColliderComponent::rotation)

        .def_readwrite("is_sensor", &ConvexHullColliderComponent::is_sensor)

        .def_readwrite("layer", &ConvexHullColliderComponent::layer)

        .def_readwrite("mask", &ConvexHullColliderComponent::mask)

        .def_readwrite("density", &ConvexHullColliderComponent::density)

        .def_readwrite("friction", &ConvexHullColliderComponent::friction)

        .def_readwrite("restitution", &ConvexHullColliderComponent::restitution)

        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<ConvexHullColliderComponent>("ConvexHullColliderComponent");
    }
    {
    py::class_<CylinderColliderComponent> cls(m, "CylinderColliderComponent");
    cls.def(py::init<>())

        .def_readwrite("offset", &CylinderColliderComponent::offset)

        .def_readwrite("rotation", &CylinderColliderComponent::rotation)

        .def_readwrite("radius", &CylinderColliderComponent::radius)

        .def_readwrite("half_height", &CylinderColliderComponent::half_height)

        .def_readwrite("is_sensor", &CylinderColliderComponent::is_sensor)

        .def_readwrite("layer", &CylinderColliderComponent::layer)

        .def_readwrite("mask", &CylinderColliderComponent::mask)

        .def_readwrite("density", &CylinderColliderComponent::density)

        .def_readwrite("friction", &CylinderColliderComponent::friction)

        .def_readwrite("restitution", &CylinderColliderComponent::restitution)

        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<CylinderColliderComponent>("CylinderColliderComponent");
    }
    {
    py::class_<DecalRendererComponent> cls(m, "DecalRendererComponent");
    cls.def(py::init<>())

        .def_property("tint", [](DecalRendererComponent& self) -> decltype(auto) { return (self.tint); },
                      [](DecalRendererComponent& self, const decltype(DecalRendererComponent::tint)& value) { self.tint = value; self.dirty = true; })

        .def_property("opacity", [](DecalRendererComponent& self) -> decltype(auto) { return (self.opacity); },
                      [](DecalRendererComponent& self, const decltype(DecalRendererComponent::opacity)& value) { self.opacity = value; self.dirty = true; })

        .def_property("projection_depth", [](DecalRendererComponent& self) -> decltype(auto) { return (self.projection_depth); },
                      [](DecalRendererComponent& self, const decltype(DecalRendererComponent::projection_depth)& value) { self.projection_depth = value; self.dirty = true; })

        .def_property("normal_fade", [](DecalRendererComponent& self) -> decltype(auto) { return (self.normal_fade); },
                      [](DecalRendererComponent& self, const decltype(DecalRendererComponent::normal_fade)& value) { self.normal_fade = value; self.dirty = true; })

        .def_property("edge_fade", [](DecalRendererComponent& self) -> decltype(auto) { return (self.edge_fade); },
                      [](DecalRendererComponent& self, const decltype(DecalRendererComponent::edge_fade)& value) { self.edge_fade = value; self.dirty = true; })

        .def_property("enabled", [](DecalRendererComponent& self) -> decltype(auto) { return (self.enabled); },
                      [](DecalRendererComponent& self, const decltype(DecalRendererComponent::enabled)& value) { self.enabled = value; self.dirty = true; })

        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<DecalRendererComponent>("DecalRendererComponent");
    }
    {
    py::class_<FoliageRendererInstance> cls(m, "FoliageRendererInstance");
    cls.def(py::init<>())

        .def_readwrite("position", &FoliageRendererInstance::position)

        .def_readwrite("rotation", &FoliageRendererInstance::rotation)

        .def_readwrite("scale", &FoliageRendererInstance::scale)

        .def_readwrite("color_tint", &FoliageRendererInstance::color_tint)

        .def_readwrite("wind_phase", &FoliageRendererInstance::wind_phase)

        .def_readwrite("variation", &FoliageRendererInstance::variation)
        ;

    CustomizeComponentBinding(cls);

    }
    {
    py::class_<FoliageRendererComponent> cls(m, "FoliageRendererComponent");
    cls.def(py::init<>())

        .def_property("visible", [](FoliageRendererComponent& self) -> decltype(auto) { return (self.visible); },
                      [](FoliageRendererComponent& self, const decltype(FoliageRendererComponent::visible)& value) { self.visible = value; self.dirty = true; })

        .def_property("cast_shadow", [](FoliageRendererComponent& self) -> decltype(auto) { return (self.cast_shadow); },
                      [](FoliageRendererComponent& self, const decltype(FoliageRendererComponent::cast_shadow)& value) { self.cast_shadow = value; self.dirty = true; })

        .def_property("instance_bounds_extent", [](FoliageRendererComponent& self) -> decltype(auto) { return (self.instance_bounds_extent); },
                      [](FoliageRendererComponent& self, const decltype(FoliageRendererComponent::instance_bounds_extent)& value) { self.instance_bounds_extent = value; self.dirty = true; })

        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<FoliageRendererComponent>("FoliageRendererComponent");
    }
    {
    py::class_<HierarchyComponent> cls(m, "HierarchyComponent");
    cls.def(py::init<>())

        .def_property("child_count", [](HierarchyComponent& self) -> decltype(auto) { return (self.child_count); },
                      [](HierarchyComponent& self, const decltype(HierarchyComponent::child_count)& value) { self.child_count = value; self.dirty = true; })

        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<HierarchyComponent>("HierarchyComponent");
    }
    {
    py::class_<InstancedMeshRendererInstance> cls(m, "InstancedMeshRendererInstance");
    cls.def(py::init<>())

        .def_readwrite("position", &InstancedMeshRendererInstance::position)

        .def_readwrite("rotation", &InstancedMeshRendererInstance::rotation)

        .def_readwrite("scale", &InstancedMeshRendererInstance::scale)

        .def_readwrite("color_tint", &InstancedMeshRendererInstance::color_tint)
        ;

    CustomizeComponentBinding(cls);

    }
    {
    py::class_<InstancedMeshRendererComponent> cls(m, "InstancedMeshRendererComponent");
    cls.def(py::init<>())

        .def_property("section_index", [](InstancedMeshRendererComponent& self) -> decltype(auto) { return (self.section_index); },
                      [](InstancedMeshRendererComponent& self, const decltype(InstancedMeshRendererComponent::section_index)& value) { self.section_index = value; self.dirty = true; })

        .def_property("visible", [](InstancedMeshRendererComponent& self) -> decltype(auto) { return (self.visible); },
                      [](InstancedMeshRendererComponent& self, const decltype(InstancedMeshRendererComponent::visible)& value) { self.visible = value; self.dirty = true; })

        .def_property("cast_shadow", [](InstancedMeshRendererComponent& self) -> decltype(auto) { return (self.cast_shadow); },
                      [](InstancedMeshRendererComponent& self, const decltype(InstancedMeshRendererComponent::cast_shadow)& value) { self.cast_shadow = value; self.dirty = true; })

        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<InstancedMeshRendererComponent>("InstancedMeshRendererComponent");
    }
    {
    py::class_<DistanceJoint2DComponent> cls(m, "DistanceJoint2DComponent");
    cls.def(py::init<>())


        .def_readwrite("local_anchor_a", &DistanceJoint2DComponent::local_anchor_a)

        .def_readwrite("local_anchor_b", &DistanceJoint2DComponent::local_anchor_b)

        .def_readwrite("length", &DistanceJoint2DComponent::length)

        .def_readwrite("frequency", &DistanceJoint2DComponent::frequency)

        .def_readwrite("damping_ratio", &DistanceJoint2DComponent::damping_ratio)
        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<DistanceJoint2DComponent>("DistanceJoint2DComponent");
    }
    {
    py::class_<FixedJoint2DComponent> cls(m, "FixedJoint2DComponent");
    cls.def(py::init<>())


        .def_readwrite("local_anchor_a", &FixedJoint2DComponent::local_anchor_a)

        .def_readwrite("local_anchor_b", &FixedJoint2DComponent::local_anchor_b)

        .def_readwrite("frequency", &FixedJoint2DComponent::frequency)

        .def_readwrite("damping_ratio", &FixedJoint2DComponent::damping_ratio)
        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<FixedJoint2DComponent>("FixedJoint2DComponent");
    }
    {
    py::class_<RevoluteJoint2DComponent> cls(m, "RevoluteJoint2DComponent");
    cls.def(py::init<>())


        .def_readwrite("local_anchor_a", &RevoluteJoint2DComponent::local_anchor_a)

        .def_readwrite("local_anchor_b", &RevoluteJoint2DComponent::local_anchor_b)

        .def_readwrite("enable_limit", &RevoluteJoint2DComponent::enable_limit)

        .def_readwrite("lower_angle", &RevoluteJoint2DComponent::lower_angle)

        .def_readwrite("upper_angle", &RevoluteJoint2DComponent::upper_angle)

        .def_readwrite("enable_motor", &RevoluteJoint2DComponent::enable_motor)

        .def_readwrite("motor_speed", &RevoluteJoint2DComponent::motor_speed)

        .def_readwrite("max_motor_torque", &RevoluteJoint2DComponent::max_motor_torque)
        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<RevoluteJoint2DComponent>("RevoluteJoint2DComponent");
    }
    {
    py::class_<SliderJoint2DComponent> cls(m, "SliderJoint2DComponent");
    cls.def(py::init<>())


        .def_readwrite("local_anchor_a", &SliderJoint2DComponent::local_anchor_a)

        .def_readwrite("local_anchor_b", &SliderJoint2DComponent::local_anchor_b)

        .def_readwrite("axis", &SliderJoint2DComponent::axis)

        .def_readwrite("enable_limit", &SliderJoint2DComponent::enable_limit)

        .def_readwrite("lower_translation", &SliderJoint2DComponent::lower_translation)

        .def_readwrite("upper_translation", &SliderJoint2DComponent::upper_translation)

        .def_readwrite("enable_motor", &SliderJoint2DComponent::enable_motor)

        .def_readwrite("motor_speed", &SliderJoint2DComponent::motor_speed)

        .def_readwrite("max_motor_force", &SliderJoint2DComponent::max_motor_force)
        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<SliderJoint2DComponent>("SliderJoint2DComponent");
    }
    {
    py::class_<WheelJoint2DComponent> cls(m, "WheelJoint2DComponent");
    cls.def(py::init<>())


        .def_readwrite("local_anchor_a", &WheelJoint2DComponent::local_anchor_a)

        .def_readwrite("local_anchor_b", &WheelJoint2DComponent::local_anchor_b)

        .def_readwrite("axis", &WheelJoint2DComponent::axis)

        .def_readwrite("frequency", &WheelJoint2DComponent::frequency)

        .def_readwrite("damping_ratio", &WheelJoint2DComponent::damping_ratio)

        .def_readwrite("enable_limit", &WheelJoint2DComponent::enable_limit)

        .def_readwrite("lower_translation", &WheelJoint2DComponent::lower_translation)

        .def_readwrite("upper_translation", &WheelJoint2DComponent::upper_translation)

        .def_readwrite("enable_motor", &WheelJoint2DComponent::enable_motor)

        .def_readwrite("motor_speed", &WheelJoint2DComponent::motor_speed)

        .def_readwrite("max_motor_torque", &WheelJoint2DComponent::max_motor_torque)
        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<WheelJoint2DComponent>("WheelJoint2DComponent");
    }
    {
    py::class_<Joint3DComponent> cls(m, "Joint3DComponent");
    cls.def(py::init<>())


        .def_readwrite("local_anchor_a", &Joint3DComponent::local_anchor_a)

        .def_readwrite("local_anchor_b", &Joint3DComponent::local_anchor_b)

        .def_readwrite("axis_a", &Joint3DComponent::axis_a)

        .def_readwrite("axis_b", &Joint3DComponent::axis_b)

        .def_readwrite("normal_a", &Joint3DComponent::normal_a)

        .def_readwrite("normal_b", &Joint3DComponent::normal_b)

        .def_readwrite("enable_limit", &Joint3DComponent::enable_limit)

        .def_readwrite("lower_limit", &Joint3DComponent::lower_limit)

        .def_readwrite("upper_limit", &Joint3DComponent::upper_limit)

        .def_readwrite("cone_angle", &Joint3DComponent::cone_angle)

        .def_readwrite("enable_motor", &Joint3DComponent::enable_motor)

        .def_readwrite("motor_velocity", &Joint3DComponent::motor_velocity)

        .def_readwrite("motor_max_force", &Joint3DComponent::motor_max_force)

        .def_readwrite("spring_frequency", &Joint3DComponent::spring_frequency)

        .def_readwrite("spring_damping", &Joint3DComponent::spring_damping)

        .def_readwrite("break_impulse", &Joint3DComponent::break_impulse)

        .def_readwrite("collide_bodies", &Joint3DComponent::collide_bodies)
        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<Joint3DComponent>("Joint3DComponent");
    }
    {
    py::class_<DirectionalLightComponent> cls(m, "DirectionalLightComponent");
    cls.def(py::init<>())
        .def_property("color", [](DirectionalLightComponent& self) -> decltype(auto) { return (self.color); },
                      [](DirectionalLightComponent& self, const decltype(DirectionalLightComponent::color)& value) { self.color = value; self.dirty = true; })

        .def_property("intensity", [](DirectionalLightComponent& self) -> decltype(auto) { return (self.intensity); },
                      [](DirectionalLightComponent& self, const decltype(DirectionalLightComponent::intensity)& value) { self.intensity = value; self.dirty = true; })

        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<DirectionalLightComponent>("DirectionalLightComponent");
    }
    {
    py::class_<PointLightComponent> cls(m, "PointLightComponent");
    cls.def(py::init<>())
        .def_property("color", [](PointLightComponent& self) -> decltype(auto) { return (self.color); },
                      [](PointLightComponent& self, const decltype(PointLightComponent::color)& value) { self.color = value; self.dirty = true; })

        .def_property("intensity", [](PointLightComponent& self) -> decltype(auto) { return (self.intensity); },
                      [](PointLightComponent& self, const decltype(PointLightComponent::intensity)& value) { self.intensity = value; self.dirty = true; })

        .def_property("radius", [](PointLightComponent& self) -> decltype(auto) { return (self.radius); },
                      [](PointLightComponent& self, const decltype(PointLightComponent::radius)& value) { self.radius = value; self.dirty = true; })

        .def_property("range", [](PointLightComponent& self) -> decltype(auto) { return (self.range); },
                      [](PointLightComponent& self, const decltype(PointLightComponent::range)& value) { self.range = value; self.dirty = true; })

        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<PointLightComponent>("PointLightComponent");
    }
    {
    py::class_<SpotLightComponent> cls(m, "SpotLightComponent");
    cls.def(py::init<>())
        .def_property("color", [](SpotLightComponent& self) -> decltype(auto) { return (self.color); },
                      [](SpotLightComponent& self, const decltype(SpotLightComponent::color)& value) { self.color = value; self.dirty = true; })

        .def_property("intensity", [](SpotLightComponent& self) -> decltype(auto) { return (self.intensity); },
                      [](SpotLightComponent& self, const decltype(SpotLightComponent::intensity)& value) { self.intensity = value; self.dirty = true; })

        .def_property("radius", [](SpotLightComponent& self) -> decltype(auto) { return (self.radius); },
                      [](SpotLightComponent& self, const decltype(SpotLightComponent::radius)& value) { self.radius = value; self.dirty = true; })

        .def_property("range", [](SpotLightComponent& self) -> decltype(auto) { return (self.range); },
                      [](SpotLightComponent& self, const decltype(SpotLightComponent::range)& value) { self.range = value; self.dirty = true; })

        .def_property("inner_angle", [](SpotLightComponent& self) -> decltype(auto) { return (self.inner_angle); },
                      [](SpotLightComponent& self, const decltype(SpotLightComponent::inner_angle)& value) { self.inner_angle = value; self.dirty = true; })

        .def_property("outer_angle", [](SpotLightComponent& self) -> decltype(auto) { return (self.outer_angle); },
                      [](SpotLightComponent& self, const decltype(SpotLightComponent::outer_angle)& value) { self.outer_angle = value; self.dirty = true; })

        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<SpotLightComponent>("SpotLightComponent");
    }
    {
    py::class_<LineRendererComponent> cls(m, "LineRendererComponent");
    cls.def(py::init<>())
        .def_property("direction", [](LineRendererComponent& self) -> decltype(auto) { return (self.direction); },
                      [](LineRendererComponent& self, const decltype(LineRendererComponent::direction)& value) { self.direction = value; self.dirty = true; })

        .def_property("length", [](LineRendererComponent& self) -> decltype(auto) { return (self.length); },
                      [](LineRendererComponent& self, const decltype(LineRendererComponent::length)& value) { self.length = value; self.dirty = true; })

        .def_property("thickness", [](LineRendererComponent& self) -> decltype(auto) { return (self.thickness); },
                      [](LineRendererComponent& self, const decltype(LineRendererComponent::thickness)& value) { self.thickness = value; self.dirty = true; })

        .def_property("color", [](LineRendererComponent& self) -> decltype(auto) { return (self.color); },
                      [](LineRendererComponent& self, const decltype(LineRendererComponent::color)& value) { self.color = value; self.dirty = true; })

        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<LineRendererComponent>("LineRendererComponent");
    }
    {
    py::class_<MeshColliderComponent> cls(m, "MeshColliderComponent");
    cls.def(py::init<>())


        .def_readwrite("convex", &MeshColliderComponent::convex)

        .def_readwrite("offset", &MeshColliderComponent::offset)

        .def_readwrite("rotation", &MeshColliderComponent::rotation)

        .def_readwrite("is_sensor", &MeshColliderComponent::is_sensor)

        .def_readwrite("layer", &MeshColliderComponent::layer)

        .def_readwrite("mask", &MeshColliderComponent::mask)

        .def_readwrite("density", &MeshColliderComponent::density)

        .def_readwrite("friction", &MeshColliderComponent::friction)

        .def_readwrite("restitution", &MeshColliderComponent::restitution)

        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<MeshColliderComponent>("MeshColliderComponent");
    }
    {
    py::class_<MeshRendererComponent> cls(m, "MeshRendererComponent");
    cls.def(py::init<>())

        .def_property("section_index", [](MeshRendererComponent& self) -> decltype(auto) { return (self.section_index); },
                      [](MeshRendererComponent& self, const decltype(MeshRendererComponent::section_index)& value) { self.section_index = value; self.dirty = true; })

        .def_property("visible", [](MeshRendererComponent& self) -> decltype(auto) { return (self.visible); },
                      [](MeshRendererComponent& self, const decltype(MeshRendererComponent::visible)& value) { self.visible = value; self.dirty = true; })

        .def_property("cast_shadow", [](MeshRendererComponent& self) -> decltype(auto) { return (self.cast_shadow); },
                      [](MeshRendererComponent& self, const decltype(MeshRendererComponent::cast_shadow)& value) { self.cast_shadow = value; self.dirty = true; })

        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<MeshRendererComponent>("MeshRendererComponent");
    }
    {
    py::class_<ParticleEmitterComponent> cls(m, "ParticleEmitterComponent");
    cls.def(py::init<>())

        .def_property("play_on_awake", [](ParticleEmitterComponent& self) -> decltype(auto) { return (self.play_on_awake); },
                      [](ParticleEmitterComponent& self, const decltype(ParticleEmitterComponent::play_on_awake)& value) { self.play_on_awake = value; self.dirty = true; })

        .def_property("time_scale", [](ParticleEmitterComponent& self) -> decltype(auto) { return (self.time_scale); },
                      [](ParticleEmitterComponent& self, const decltype(ParticleEmitterComponent::time_scale)& value) { self.time_scale = value; self.dirty = true; })

        .def_property("seed", [](ParticleEmitterComponent& self) -> decltype(auto) { return (self.seed); },
                      [](ParticleEmitterComponent& self, const decltype(ParticleEmitterComponent::seed)& value) { self.seed = value; self.dirty = true; })

        .def_property("simulate_when_hidden", [](ParticleEmitterComponent& self) -> decltype(auto) { return (self.simulate_when_hidden); },
                      [](ParticleEmitterComponent& self, const decltype(ParticleEmitterComponent::simulate_when_hidden)& value) { self.simulate_when_hidden = value; self.dirty = true; })

        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<ParticleEmitterComponent>("ParticleEmitterComponent");
    }
    {
    py::class_<PrefabInstanceComponent> cls(m, "PrefabInstanceComponent");
    cls.def(py::init<>())


        .def_readwrite("position", &PrefabInstanceComponent::position)

        .def_readwrite("rotation", &PrefabInstanceComponent::rotation)

        .def_readwrite("scale", &PrefabInstanceComponent::scale)

        .def_readwrite("overrides", &PrefabInstanceComponent::overrides)
        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<PrefabInstanceComponent>("PrefabInstanceComponent");
    }
    {
    py::class_<PythonScriptComponent> cls(m, "PythonScriptComponent");
    cls.def(py::init<>())
        .def_property("script_path", [](PythonScriptComponent& self) -> decltype(auto) { return (self.script_path); },
                      [](PythonScriptComponent& self, const decltype(PythonScriptComponent::script_path)& value) { self.script_path = value; self.dirty = true; })

        .def_property("enabled", [](PythonScriptComponent& self) -> decltype(auto) { return (self.enabled); },
                      [](PythonScriptComponent& self, const decltype(PythonScriptComponent::enabled)& value) { self.enabled = value; self.dirty = true; })

        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<PythonScriptComponent>("PythonScriptComponent");
    }
    {
    py::class_<RectRendererComponent> cls(m, "RectRendererComponent");
    cls.def(py::init<>())
        .def_property("size", [](RectRendererComponent& self) -> decltype(auto) { return (self.size); },
                      [](RectRendererComponent& self, const decltype(RectRendererComponent::size)& value) { self.size = value; self.dirty = true; })

        .def_property("color", [](RectRendererComponent& self) -> decltype(auto) { return (self.color); },
                      [](RectRendererComponent& self, const decltype(RectRendererComponent::color)& value) { self.color = value; self.dirty = true; })

        .def_property("thickness", [](RectRendererComponent& self) -> decltype(auto) { return (self.thickness); },
                      [](RectRendererComponent& self, const decltype(RectRendererComponent::thickness)& value) { self.thickness = value; self.dirty = true; })

        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<RectRendererComponent>("RectRendererComponent");
    }
    {
    py::class_<Rigidbody2DComponent> cls(m, "Rigidbody2DComponent");
    cls.def(py::init<>())

        .def_readwrite("gravity_scale", &Rigidbody2DComponent::gravity_scale)

        .def_readwrite("linear_drag", &Rigidbody2DComponent::linear_drag)

        .def_readwrite("angular_drag", &Rigidbody2DComponent::angular_drag)

        .def_readwrite("fixed_rotation", &Rigidbody2DComponent::fixed_rotation)
        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<Rigidbody2DComponent>("Rigidbody2DComponent");
    }
    {
    py::class_<RigidbodyComponent> cls(m, "RigidbodyComponent");
    cls.def(py::init<>())

        .def_readwrite("gravity_scale", &RigidbodyComponent::gravity_scale)

        .def_readwrite("linear_damping", &RigidbodyComponent::linear_damping)

        .def_readwrite("angular_damping", &RigidbodyComponent::angular_damping)

        .def_readwrite("mass_override", &RigidbodyComponent::mass_override)

        .def_readwrite("lock_rotation", &RigidbodyComponent::lock_rotation)

        .def_readwrite("is_bullet", &RigidbodyComponent::is_bullet)

        .def_readwrite("enabled", &RigidbodyComponent::enabled)

        .def_readwrite("motion_lock_flags", &RigidbodyComponent::motion_lock_flags)

        .def_readwrite("emit_contact_events", &RigidbodyComponent::emit_contact_events)
        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<RigidbodyComponent>("RigidbodyComponent");
    }
    {
    py::class_<SkyLightComponent> cls(m, "SkyLightComponent");
    cls.def(py::init<>())

        .def_property("intensity", [](SkyLightComponent& self) -> decltype(auto) { return (self.intensity); },
                      [](SkyLightComponent& self, const decltype(SkyLightComponent::intensity)& value) { self.intensity = value; self.dirty = true; })

        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<SkyLightComponent>("SkyLightComponent");
    }
    {
    py::class_<SphereColliderComponent> cls(m, "SphereColliderComponent");
    cls.def(py::init<>())

        .def_readwrite("offset", &SphereColliderComponent::offset)

        .def_readwrite("rotation", &SphereColliderComponent::rotation)

        .def_readwrite("radius", &SphereColliderComponent::radius)

        .def_readwrite("is_sensor", &SphereColliderComponent::is_sensor)

        .def_readwrite("layer", &SphereColliderComponent::layer)

        .def_readwrite("mask", &SphereColliderComponent::mask)

        .def_readwrite("density", &SphereColliderComponent::density)

        .def_readwrite("friction", &SphereColliderComponent::friction)

        .def_readwrite("restitution", &SphereColliderComponent::restitution)

        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<SphereColliderComponent>("SphereColliderComponent");
    }
    {
    py::class_<SpriteRendererComponent> cls(m, "SpriteRendererComponent");
    cls.def(py::init<>())

        .def_property("flip", [](SpriteRendererComponent& self) -> decltype(auto) { return (self.flip); },
                      [](SpriteRendererComponent& self, const decltype(SpriteRendererComponent::flip)& value) { self.setFlip(value); })

        .def_property("pivot", [](SpriteRendererComponent& self) -> decltype(auto) { return (self.pivot); },
                      [](SpriteRendererComponent& self, const decltype(SpriteRendererComponent::pivot)& value) { self.setPivot(value); })

        .def_property("depth", [](SpriteRendererComponent& self) -> decltype(auto) { return (self.depth); },
                      [](SpriteRendererComponent& self, const decltype(SpriteRendererComponent::depth)& value) { self.depth = value; self.dirty = true; })

        .def_property("color", [](SpriteRendererComponent& self) -> decltype(auto) { return (self.color); },
                      [](SpriteRendererComponent& self, const decltype(SpriteRendererComponent::color)& value) { self.setColor(value); })

        .def_property("sorting_layer", [](SpriteRendererComponent& self) -> decltype(auto) { return (self.sorting_layer); },
                      [](SpriteRendererComponent& self, const decltype(SpriteRendererComponent::sorting_layer)& value) { self.sorting_layer = value; self.dirty = true; })

        .def_property("order_in_layer", [](SpriteRendererComponent& self) -> decltype(auto) { return (self.order_in_layer); },
                      [](SpriteRendererComponent& self, const decltype(SpriteRendererComponent::order_in_layer)& value) { self.order_in_layer = value; self.dirty = true; })

        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<SpriteRendererComponent>("SpriteRendererComponent");
    }
    {
    py::class_<TagComponent> cls(m, "TagComponent");
    cls.def(py::init<>())
        .def_property("tag", [](TagComponent& self) -> decltype(auto) { return (self.getTag()); },
                      [](TagComponent& self, const decltype(TagComponent::tag)& value) { self.setTag(value); })

        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<TagComponent>("TagComponent");
    }
    {
    py::class_<TileLayerComponent> cls(m, "TileLayerComponent");
    cls.def(py::init<>())

        .def_readwrite("layer_name", &TileLayerComponent::layer_name)

        .def_readwrite("layer_width", &TileLayerComponent::layer_width)

        .def_readwrite("layer_height", &TileLayerComponent::layer_height)

        .def_readwrite("visible", &TileLayerComponent::visible)

        .def_readwrite("opacity", &TileLayerComponent::opacity)

        .def_readwrite("offset_x", &TileLayerComponent::offset_x)

        .def_readwrite("offset_y", &TileLayerComponent::offset_y)

        .def_readwrite("sorting_layer", &TileLayerComponent::sorting_layer)

        .def_readwrite("order_in_layer", &TileLayerComponent::order_in_layer)
        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<TileLayerComponent>("TileLayerComponent");
    }
    {
    py::class_<TilemapComponent> cls(m, "TilemapComponent");
    cls.def(py::init<>())
        .def_property("map_width", [](TilemapComponent& self) -> decltype(auto) { return (self.map_width); },
                      [](TilemapComponent& self, const decltype(TilemapComponent::map_width)& value) { self.map_width = value; self.dirty = true; })

        .def_property("map_height", [](TilemapComponent& self) -> decltype(auto) { return (self.map_height); },
                      [](TilemapComponent& self, const decltype(TilemapComponent::map_height)& value) { self.map_height = value; self.dirty = true; })

        .def_property("tile_width", [](TilemapComponent& self) -> decltype(auto) { return (self.tile_width); },
                      [](TilemapComponent& self, const decltype(TilemapComponent::tile_width)& value) { self.tile_width = value; self.dirty = true; })

        .def_property("tile_height", [](TilemapComponent& self) -> decltype(auto) { return (self.tile_height); },
                      [](TilemapComponent& self, const decltype(TilemapComponent::tile_height)& value) { self.tile_height = value; self.dirty = true; })

        .def_property("pixels_per_unit", [](TilemapComponent& self) -> decltype(auto) { return (self.getPixelsPerUnit()); },
                      [](TilemapComponent& self, const decltype(TilemapComponent::pixels_per_unit)& value) { self.pixels_per_unit = value; self.dirty = true; })

        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<TilemapComponent>("TilemapComponent");
    }
    {
    py::class_<TransformComponent> cls(m, "TransformComponent");
    cls.def(py::init<>())
        .def_property("position", [](TransformComponent& self) -> decltype(auto) { return (self.getPosition()); },
                      [](TransformComponent& self, const decltype(TransformComponent::position)& value) { self.setPosition(value); })

        .def_property("rotation", [](TransformComponent& self) -> decltype(auto) { return (self.getRotation()); },
                      [](TransformComponent& self, const decltype(TransformComponent::rotation)& value) { self.setRotation(value); })

        .def_property("scale", [](TransformComponent& self) -> decltype(auto) { return (self.getScale()); },
                      [](TransformComponent& self, const decltype(TransformComponent::scale)& value) { self.setScale(value); })

        ;

    CustomizeComponentBinding(cls);
    RegisterComponentType<TransformComponent>("TransformComponent");
    }
}

} // namespace dodoe::py_bindings

#endif // DODOE_PYTHON_ENABLED

