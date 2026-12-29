// do@Redlive

#pragma once

#include "py_bindings.h"

#ifdef DODOE_PYTHON_ENABLED

#include "runtime/function/animation/animator_controller.h"
#include "runtime/function/audio/audio_clip.h"
#include "runtime/function/render/mesh_draw/mesh.h"
#include "runtime/function/render/pixel2d/sprite.h"
#include "runtime/function/render/texture/texture.h"
#include "runtime/function/world/components/animator_component.h"
#include "runtime/function/world/components/audio_source_component.h"
#include "runtime/function/world/components/foliage_renderer_component.h"
#include "runtime/function/world/components/hierarchy_component.h"
#include "runtime/function/world/components/instanced_mesh_renderer_component.h"
#include "runtime/function/world/components/joint2d_component.h"
#include "runtime/function/world/components/mesh_renderer_component.h"
#include "runtime/function/world/components/prefab_instance_component.h"
#include "runtime/function/world/components/rigidbody2d_component.h"
#include "runtime/function/world/components/rigidbody_component.h"
#include "runtime/function/world/components/sky_light_component.h"
#include "runtime/function/world/components/sprite_renderer_component.h"
#include "runtime/function/world/components/tilemap/tile_layer_component.h"
#include "runtime/function/world/prefab.h"

namespace dodoe::py_bindings {

    template <typename T>
    void CustomizeComponentBinding(py::class_<T>&) {}

    template <typename Owner, typename Target>
    inline void BindPPtrProperty(py::class_<Owner>& cls, const char* name, PPtr<Target> Owner::* member,
                                 void (Owner::*setter)(const PPtr<Target>&) = nullptr) {
        cls.def_property(name,
            [member](const Owner& owner) -> py::object {
                Target* object = (owner.*member).get();
                if (!object) return py::none();
                return py::cast(object, py::return_value_policy::reference);
            },
            [member, setter](Owner& owner, py::object value) {
                Target* object = value.is_none() ? nullptr : value.cast<Target*>();
                const auto ref = object ? PPtr<Target>(object) : PPtr<Target>{};
                if (setter) {
                    (owner.*setter)(ref);
                    return;
                }
                owner.*member = ref;
                if constexpr (requires { owner.dirty = true; }) owner.dirty = true;
            });
    }

    template <typename Owner>
    inline void BindUuidProperty(py::class_<Owner>& cls, const char* name, UUID Owner::* member) {
        cls.def_property(name,
            [member](const Owner& owner) { return static_cast<UInt64>(owner.*member); },
            [member](Owner& owner, UInt64 value) {
                owner.*member = UUID(value);
                if constexpr (requires { owner.dirty = true; }) owner.dirty = true;
            });
    }

    inline void CustomizeComponentBinding(py::class_<Rigidbody2DComponent>& cls) {
        cls.def_readwrite("type", &Rigidbody2DComponent::type);
    }

    inline void CustomizeComponentBinding(py::class_<RigidbodyComponent>& cls) {
        cls.def_readwrite("type", &RigidbodyComponent::type);
    }

    inline void CustomizeComponentBinding(py::class_<AnimatorComponent>& cls) {
        BindPPtrProperty(cls, "controller", &AnimatorComponent::controller);
        cls.def("play", [](AnimatorComponent& self, const String& state_name) {
                GetOrCreateAnimatorInstance(self)->play_request = state_name;
            })
            .def("stop", [](AnimatorComponent& self) { GetOrCreateAnimatorInstance(self)->stop_requested = true; })
            .def("resume", [](AnimatorComponent& self) { GetOrCreateAnimatorInstance(self)->resume_requested = true; })
            .def("crossFade", [](AnimatorComponent& self, const String& state_name, const Float duration) {
                AnimatorInstance* instance = GetOrCreateAnimatorInstance(self);
                instance->play_request = state_name;
                instance->play_request_fade = duration;
            })
            .def("setFloat", [](AnimatorComponent& self, const String& name, const Float value) {
                GetOrCreateAnimatorInstance(self)->setParameter(name, value);
            })
            .def("setInt", [](AnimatorComponent& self, const String& name, const Int32 value) {
                GetOrCreateAnimatorInstance(self)->setParameter(name, static_cast<Float>(value));
            })
            .def("setBool", [](AnimatorComponent& self, const String& name, const Bool value) {
                GetOrCreateAnimatorInstance(self)->setParameter(name, value ? 1.0f : 0.0f);
            })
            .def("setTrigger", [](AnimatorComponent& self, const String& name) {
                GetOrCreateAnimatorInstance(self)->setParameter(name, 1.0f);
            })
            .def("resetTrigger", [](AnimatorComponent& self, const String& name) {
                GetOrCreateAnimatorInstance(self)->setParameter(name, 0.0f);
            })
            .def("getFloat", [](const AnimatorComponent& self, const String& name) {
                const AnimatorInstance* instance = FindAnimatorInstance(self);
                if (!instance) return 0.0f;
                const auto it = instance->parameters.find(name);
                return it != instance->parameters.end() ? it->second : 0.0f;
            })
            .def("getInt", [](const AnimatorComponent& self, const String& name) {
                const AnimatorInstance* instance = FindAnimatorInstance(self);
                if (!instance) return 0;
                const auto it = instance->parameters.find(name);
                return it != instance->parameters.end() ? static_cast<Int32>(it->second) : 0;
            })
            .def("getBool", [](const AnimatorComponent& self, const String& name) {
                const AnimatorInstance* instance = FindAnimatorInstance(self);
                if (!instance) return false;
                const auto it = instance->parameters.find(name);
                return it != instance->parameters.end() && it->second != 0.0f;
            });
    }

    inline void CustomizeComponentBinding(py::class_<AudioSourceComponent>& cls) {
        BindPPtrProperty(cls, "clip", &AudioSourceComponent::clip, &AudioSourceComponent::setClip);
        cls.def("play", &AudioSourceComponent::play)
            .def("stop", &AudioSourceComponent::stop)
            .def("pause", &AudioSourceComponent::pause)
            .def("unpause", &AudioSourceComponent::unPause)
            .def_property_readonly("is_playing", &AudioSourceComponent::isPlaying);
    }

    inline void CustomizeComponentBinding(py::class_<SpriteRendererComponent>& cls) {
        BindPPtrProperty(cls, "sprite", &SpriteRendererComponent::sprite);
    }

    inline void CustomizeComponentBinding(py::class_<MeshRendererComponent>& cls) {
        BindPPtrProperty(cls, "mesh", &MeshRendererComponent::mesh);
    }

    inline void CustomizeComponentBinding(py::class_<InstancedMeshRendererInstance>&) {}

    inline void CustomizeComponentBinding(py::class_<InstancedMeshRendererComponent>& cls) {
        BindPPtrProperty(cls, "mesh", &InstancedMeshRendererComponent::mesh);
        cls.def_property("instances",
            [](const InstancedMeshRendererComponent& self) {
                py::list result;
                for (const auto& instance : self.instances) {
                    result.append(py::cast(instance));
                }
                return result;
            },
            [](InstancedMeshRendererComponent& self, py::iterable values) {
                self.instances.clear();
                for (py::handle value : values) {
                    self.instances.push_back(py::cast<InstancedMeshRendererInstance>(value));
                }
                self.dirty = true;
            });
    }

    inline void CustomizeComponentBinding(py::class_<FoliageRendererComponent>& cls) {
        BindPPtrProperty(cls, "mesh", &FoliageRendererComponent::mesh);
    }

    inline void CustomizeComponentBinding(py::class_<SkyLightComponent>& cls) {
        BindPPtrProperty(cls, "cubemap", &SkyLightComponent::cubemap);
    }

    inline void CustomizeComponentBinding(py::class_<PrefabInstanceComponent>& cls) {
        BindPPtrProperty(cls, "prefab", &PrefabInstanceComponent::prefab);
    }

    inline void CustomizeComponentBinding(py::class_<HierarchyComponent>& cls) {
        BindUuidProperty(cls, "parent_uuid", &HierarchyComponent::parent_uuid);
    }

    template <typename JointT>
    inline void BindJointTarget(py::class_<JointT>& cls) {
        BindUuidProperty(cls, "target_entity", &JointT::target_entity);
    }

    inline void CustomizeComponentBinding(py::class_<DistanceJoint2DComponent>& cls) { BindJointTarget(cls); }
    inline void CustomizeComponentBinding(py::class_<FixedJoint2DComponent>& cls) { BindJointTarget(cls); }
    inline void CustomizeComponentBinding(py::class_<RevoluteJoint2DComponent>& cls) { BindJointTarget(cls); }
    inline void CustomizeComponentBinding(py::class_<SliderJoint2DComponent>& cls) { BindJointTarget(cls); }
    inline void CustomizeComponentBinding(py::class_<WheelJoint2DComponent>& cls) { BindJointTarget(cls); }

    inline void CustomizeComponentBinding(py::class_<TileLayerComponent>& cls) {
        cls.def("getTile", &TileLayerComponent::getTile)
            .def("setTile", &TileLayerComponent::setTile)
            .def("resize", &TileLayerComponent::resize)
            .def_property("tiles",
                [](const TileLayerComponent& self) {
                    py::list result;
                    for (UInt32 tile : self.tiles) result.append(tile);
                    return result;
                },
                [](TileLayerComponent& self, py::iterable values) {
                    self.tiles.clear();
                    for (py::handle value : values) self.tiles.push_back(py::cast<UInt32>(value));
                });
    }

}

#endif // DODOE_PYTHON_ENABLED
