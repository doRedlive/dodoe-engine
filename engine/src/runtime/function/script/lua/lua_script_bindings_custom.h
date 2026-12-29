// do@Redlive

#pragma once

#include "runtime/function/script/lua/lua_script_bindings.h"

#if defined(DODOE_LUA_ENABLED)

#include "runtime/function/script/lua/lua_resource_bindings.h"
#include "runtime/core/context/system_context.h"
#include "runtime/function/render/mesh_draw/mesh.h"
#include "runtime/function/world/components.h"
#include "runtime/function/world/entity_requests.h"
#include "runtime/function/world/scene.h"
#include "runtime/function/world/systems/physics3d_run_sys.h"
#include "runtime/function/world/world.h"

#include <sol/sol.hpp>

namespace dodoe {

    template <typename T>
    struct LuaComponentBindingCustomizer {
        static void apply(sol::usertype<LuaScriptBindings::ComponentInstance<T>>&, sol::state_view) {}
    };

    template <>
    struct LuaComponentBindingCustomizer<SpriteRendererComponent> {
        using View = LuaScriptBindings::ComponentInstance<SpriteRendererComponent>;
        static void apply(sol::usertype<View>& type, sol::state_view lua) {
            type["sprite"] = sol::property(
                [lua](View& view) -> sol::object {
                    auto* renderer = view.get();
                    Sprite* sprite = renderer ? renderer->sprite.get() : nullptr;
                    if (!sprite) return sol::make_object(lua, sol::lua_nil);
                    return sol::make_object(lua, LuaResourceRef<Sprite>{sprite->getHandle()});
                },
                [](View& view, sol::object value) {
                    auto* renderer = view.get();
                    if (!renderer) return;
                    PPtr<Sprite> next;
                    if (value.get_type() != sol::type::lua_nil) {
                        if (!value.is<LuaResourceRef<Sprite>>()) throw sol::error("Expected Sprite or nil");
                        auto* sprite = value.as<LuaResourceRef<Sprite>>().get();
                        if (!sprite || !sprite->getID().isValid()) throw sol::error("Invalid Sprite");
                        next = PPtr<Sprite>(sprite->getID());
                    }
                    renderer->sprite = next;
                    renderer->dirty = true;
                });
        }
    };

    template <>
    struct LuaComponentBindingCustomizer<CameraComponent> {
        using View = LuaScriptBindings::ComponentInstance<CameraComponent>;
        static void apply(sol::usertype<View>& type, sol::state_view lua);
    };

    template <>
    struct LuaComponentBindingCustomizer<InstancedMeshRendererComponent> {
        static void apply(
            sol::usertype<LuaScriptBindings::ComponentInstance<InstancedMeshRendererComponent>>& component_type,
            sol::state_view lua) {
            using ComponentView = LuaScriptBindings::ComponentInstance<InstancedMeshRendererComponent>;
            component_type["mesh"] = sol::property(
                [](ComponentView& view) -> LuaResourceRef<Mesh> {
                    auto* component = view.get();
                    Mesh* mesh = component ? component->mesh.get() : nullptr;
                    return mesh ? LuaResourceRef<Mesh>{mesh->getHandle()} : LuaResourceRef<Mesh>{};
                },
                [](ComponentView& view, const LuaResourceRef<Mesh>& value) {
                    if (auto* component = view.get()) {
                        component->mesh = PPtr<Mesh>(value.get());
                        component->dirty = true;
                    }
                });
            component_type["instances"] = sol::property(
                [lua](ComponentView& view) -> sol::table {
                    sol::state_view state(lua.lua_state());
                    sol::table result = state.create_table();
                    auto* component = view.get();
                    if (!component) return result;
                    int index = 1;
                    for (const auto& instance : component->instances) {
                        sol::table item = state.create_table();
                        item["position"] = instance.position;
                        item["rotation"] = instance.rotation;
                        item["scale"] = instance.scale;
                        item["color_tint"] = instance.color_tint;
                        result[index++] = item;
                    }
                    return result;
                },
                [](ComponentView& view, sol::table values) {
                    auto* component = view.get();
                    if (!component) return;
                    component->instances.clear();
                    for (size_t i = 1; i <= values.size(); ++i) {
                        InstancedMeshRendererInstance instance{};
                        sol::object value = values[i];
                        if (value.valid() && value.is<InstancedMeshRendererInstance>()) {
                            instance = value.as<InstancedMeshRendererInstance>();
                        } else if (value.valid() && value.is<sol::table>()) {
                            sol::table item = value.as<sol::table>();
                            sol::object position = item["position"];
                            sol::object rotation = item["rotation"];
                            sol::object scale = item["scale"];
                            sol::object color_tint = item["color_tint"];
                            if (position.valid() && position.is<Vector3f>()) instance.position = position.as<Vector3f>();
                            if (rotation.valid() && rotation.is<Vector3f>()) instance.rotation = rotation.as<Vector3f>();
                            if (scale.valid() && scale.is<Vector3f>()) instance.scale = scale.as<Vector3f>();
                            if (color_tint.valid() && color_tint.is<Color>()) instance.color_tint = color_tint.as<Color>();
                        }
                        component->instances.push_back(instance);
                    }
                    component->dirty = true;
                });
        }
    };

    template <>
    struct LuaComponentBindingCustomizer<AnimatorComponent> {
        using View = LuaScriptBindings::ComponentInstance<AnimatorComponent>;

        static void apply(sol::usertype<View>& component_type, sol::state_view lua) {
            (void)lua;
            component_type.set_function("play", [](View& view, const std::string& state_name) {
                if (auto* component = view.get()) {
                    GetOrCreateAnimatorInstance(*component)->play_request = String(state_name);
                }
            });
            component_type.set_function("stop", [](View& view) {
                if (auto* component = view.get()) {
                    GetOrCreateAnimatorInstance(*component)->stop_requested = true;
                }
            });
            component_type.set_function("resume", [](View& view) {
                if (auto* component = view.get()) {
                    GetOrCreateAnimatorInstance(*component)->resume_requested = true;
                }
            });
            component_type.set_function("crossFade", [](View& view, const std::string& state_name, float duration) {
                if (auto* component = view.get()) {
                    AnimatorInstance* instance = GetOrCreateAnimatorInstance(*component);
                    instance->play_request = String(state_name);
                    instance->play_request_fade = duration;
                }
            });
            component_type.set_function("setFloat", [](View& view, const std::string& name, float value) {
                if (auto* component = view.get()) {
                    GetOrCreateAnimatorInstance(*component)->setParameter(String(name), value);
                }
            });
            component_type.set_function("setInt", [](View& view, const std::string& name, int value) {
                if (auto* component = view.get()) {
                    GetOrCreateAnimatorInstance(*component)->setParameter(String(name), static_cast<Float>(value));
                }
            });
            component_type.set_function("setBool", [](View& view, const std::string& name, bool value) {
                if (auto* component = view.get()) {
                    GetOrCreateAnimatorInstance(*component)->setParameter(String(name), value ? 1.0f : 0.0f);
                }
            });
            component_type.set_function("setTrigger", [](View& view, const std::string& name) {
                if (auto* component = view.get()) {
                    GetOrCreateAnimatorInstance(*component)->setParameter(String(name), 1.0f);
                }
            });
            component_type.set_function("resetTrigger", [](View& view, const std::string& name) {
                if (auto* component = view.get()) {
                    GetOrCreateAnimatorInstance(*component)->setParameter(String(name), 0.0f);
                }
            });
            component_type.set_function("getCurrentFrame", [](View& view) -> int {
                if (auto* component = view.get()) {
                    if (const AnimatorInstance* instance = FindAnimatorInstance(*component)) {
                        if (!instance->layers.empty()) {
                            return static_cast<int>(instance->layers[0].cur_frame_id);
                        }
                    }
                }
                return 0;
            });
            component_type.set_function("getFloat", [](View& view, const std::string& name) -> float {
                if (auto* component = view.get()) {
                    if (const AnimatorInstance* instance = FindAnimatorInstance(*component)) {
                        const auto it = instance->parameters.find(String(name));
                        return it != instance->parameters.end() ? it->second : 0.0f;
                    }
                }
                return 0.0f;
            });
            component_type.set_function("getInt", [](View& view, const std::string& name) -> int {
                if (auto* component = view.get()) {
                    if (const AnimatorInstance* instance = FindAnimatorInstance(*component)) {
                        const auto it = instance->parameters.find(String(name));
                        return it != instance->parameters.end() ? static_cast<int>(it->second) : 0;
                    }
                }
                return 0;
            });
            component_type.set_function("getBool", [](View& view, const std::string& name) -> bool {
                if (auto* component = view.get()) {
                    if (const AnimatorInstance* instance = FindAnimatorInstance(*component)) {
                        const auto it = instance->parameters.find(String(name));
                        return it != instance->parameters.end() && it->second != 0.0f;
                    }
                }
                return false;
            });
        }
    };

    template <>
    struct LuaComponentBindingCustomizer<RigidbodyComponent> {
        static void apply(
            sol::usertype<LuaScriptBindings::ComponentInstance<RigidbodyComponent>>& component_type,
            sol::state_view lua) {
            (void)lua;
            using ComponentView = LuaScriptBindings::ComponentInstance<RigidbodyComponent>;
            component_type["type"] = sol::property(
                [](ComponentView& view) -> RigidbodyComponent::BodyType {
                    auto* component = view.get();
                    return component ? component->type : RigidbodyComponent::BodyType::Static;
                },
                [](ComponentView& view, const RigidbodyComponent::BodyType& value) {
                    if (auto* component = view.get()) { component->type = value; }
                });
            component_type.set_function("setVelocity", [](ComponentView& view, const Vector3f& velocity) {
                if (!view.get()) return;
                setVelocity3d(view.entity, velocity);
            });
            component_type.set_function("getVelocity", [](ComponentView& view) -> Vector3f {
                if (!view.get()) return {};
                Scene* scene = view.entity.getScene();
                World* world = GetWorld();
                if (!scene || !world) return {};
                auto* physics = world->findRuntimeSystem<Physics3dRunSystem>();
                if (!physics) return {};
                return physics->getBodyLinearVelocity(scene->registry(), view.entity);
            });
            component_type.set_function("getPosition", [](ComponentView& view) -> Vector3f {
                if (!view.get()) return {};
                Scene* scene = view.entity.getScene();
                World* world = GetWorld();
                if (!scene || !world) return {};
                auto* physics = world->findRuntimeSystem<Physics3dRunSystem>();
                if (!physics) return {};
                return physics->getBodyPosition(scene->registry(), view.entity);
            });
            component_type.set_function("applyForce", [](ComponentView& view, const Vector3f& force) {
                if (!view.get()) return;
                applyForce3d(view.entity, force);
            });
            component_type.set_function("applyImpulse", [](ComponentView& view, const Vector3f& impulse) {
                if (!view.get()) return;
                applyImpulse3d(view.entity, impulse);
            });
            component_type.set_function("teleport", [](ComponentView& view, const Vector3f& position) {
                if (!view.get()) return;
                teleportEntity(view.entity, position, Quaternion(1.0f, 0.0f, 0.0f, 0.0f));
            });
        }
    };

} // namespace dodoe

#endif
