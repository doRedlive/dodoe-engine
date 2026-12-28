// do@Redlive

#include "lua_script_bindings.h"

#include "runtime/function/world/components/transform_component.h"
#include "runtime/function/world/components/instanced_mesh_renderer_component.h"
#include "runtime/function/script/lua/lua_resource_bindings.h"
#include "runtime/function/render/mesh_draw/mesh.h"

#if defined(DODOE_LUA_ENABLED)
#include "lua_script_bindings_custom.h"
#include <sol/sol.hpp>

namespace dodoe {

    void LuaScriptBindings::registerComponentBindings(sol::state_view lua, sol::table dodoe_api) {
        sol::table components = lua.create_table();
        dodoe_api.set("components", components);
#if defined(DODOE_LUA_COMPONENT_BINDINGS_GENERATED)
        RegisterLuaGeneratedComponents(*this, lua);
#else
        lua.new_usertype<Vector2f>("Vector2", sol::constructors<Vector2f(), Vector2f(float, float)>(),
            "x", &Vector2f::x, "y", &Vector2f::y);
        lua.new_usertype<Vector3f>("Vector3", sol::constructors<Vector3f(), Vector3f(float, float, float)>(),
            "x", &Vector3f::x, "y", &Vector3f::y, "z", &Vector3f::z);
        using TransformView = ComponentInstance<TransformComponent>;
        lua.new_usertype<TransformView>("TransformComponent", sol::no_constructor,
            "position", sol::property(
                [](const TransformView& view) {
                    const auto* component = view.get();
                    return component ? component->getPosition() : Vector3f{};
                },
                [](const TransformView& view, const Vector3f& value) {
                    if (auto* component = view.get()) component->setPosition(value);
                }),
            "rotation", sol::property(
                [](const TransformView& view) {
                    const auto* component = view.get();
                    return component ? component->getRotation() : Vector3f{};
                },
                [](const TransformView& view, const Vector3f& value) {
                    if (auto* component = view.get()) component->setRotation(value);
                }),
            "scale", sol::property(
                [](const TransformView& view) {
                    const auto* component = view.get();
                    return component ? component->getScale() : Vector3f{1.0f};
                },
                [](const TransformView& view, const Vector3f& value) {
                    if (auto* component = view.get()) component->setScale(value);
                }));
        registerComponentType<TransformComponent>(components, "TransformComponent");
        lua.new_usertype<Color>("Color", sol::constructors<Color(), Color(float, float, float, float)>(),
            "r", &Color::r, "g", &Color::g, "b", &Color::b, "a", &Color::a);
        lua.new_usertype<Vector4f>("Vector4", sol::constructors<Vector4f(), Vector4f(float, float, float, float)>(),
            "x", &Vector4f::x, "y", &Vector4f::y, "z", &Vector4f::z, "w", &Vector4f::w);
        {
            using View = ComponentInstance<CameraComponent>;
            auto type = lua.new_usertype<View>("CameraComponent", sol::no_constructor);
            type["zoom"] = sol::property(
                [](View& v) { auto* c = v.get(); return c ? c->zoom : 0.0f; },
                [](View& v, float zoom) { if (auto* c = v.get()) c->setZoom(zoom); });
            LuaComponentBindingCustomizer<CameraComponent>::apply(type, lua);
            registerComponentType<CameraComponent>(components, "CameraComponent");
        }
        {
            using View = ComponentInstance<SpriteRendererComponent>;
            auto type = lua.new_usertype<View>("SpriteRendererComponent", sol::no_constructor);
            type["color"] = sol::property(
                [](View& v) { auto* c = v.get(); return c ? c->color : Color{}; },
                [](View& v, const Color& value) { if (auto* c = v.get()) c->setColor(value); });
            type["flip"] = sol::property(
                [](View& v) { auto* c = v.get(); return c && c->flip; },
                [](View& v, bool value) { if (auto* c = v.get()) c->setFlip(value); });
            type["pivot"] = sol::property(
                [](View& v) { auto* c = v.get(); return c ? c->pivot : Vector2f{}; },
                [](View& v, const Vector2f& value) { if (auto* c = v.get()) c->setPivot(value); });
            LuaComponentBindingCustomizer<SpriteRendererComponent>::apply(type, lua);
            registerComponentType<SpriteRendererComponent>(components, "SpriteRendererComponent");
        }
        lua.new_usertype<InstancedMeshRendererInstance>("InstancedMeshRendererInstance",
            sol::constructors<InstancedMeshRendererInstance()>(),
            "position", &InstancedMeshRendererInstance::position,
            "rotation", &InstancedMeshRendererInstance::rotation,
            "scale", &InstancedMeshRendererInstance::scale,
            "color_tint", &InstancedMeshRendererInstance::color_tint);
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<InstancedMeshRendererComponent>;
            auto component_type = lua.new_usertype<ComponentView>("InstancedMeshRendererComponent", sol::no_constructor);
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
            component_type["section_index"] = sol::property(
                [](ComponentView& view) -> Int32 {
                    auto* component = view.get();
                    return component ? Int32(component->section_index) : Int32{};
                },
                [](ComponentView& view, const Int32& value) {
                    if (auto* component = view.get()) { component->section_index = value; }
                });
            component_type["visible"] = sol::property(
                [](ComponentView& view) -> bool {
                    auto* component = view.get();
                    return component ? bool(component->visible) : bool{};
                },
                [](ComponentView& view, const bool& value) {
                    if (auto* component = view.get()) { component->visible = value; }
                });
            component_type["cast_shadow"] = sol::property(
                [](ComponentView& view) -> bool {
                    auto* component = view.get();
                    return component ? bool(component->cast_shadow) : bool{};
                },
                [](ComponentView& view, const bool& value) {
                    if (auto* component = view.get()) { component->cast_shadow = value; }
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
            registerComponentType<InstancedMeshRendererComponent>(components, "InstancedMeshRendererComponent");
        }
#endif
    }

} // namespace dodoe

#endif
