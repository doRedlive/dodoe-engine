// do@Redlive
#include "lua_script_bindings_custom.h"

#if defined(DODOE_LUA_ENABLED)
#include "runtime/function/input/input_manager.h"
#include "runtime/function/world/camera_2d.h"
#include "runtime/function/world/systems/transform_update_run_sys.h"

namespace dodoe {
    namespace {
        using CameraView = LuaScriptBindings::ComponentInstance<CameraComponent>;

        sol::object convertPoint(sol::state_view lua, CameraView& view, Vector2f point, bool to_world) {
            auto* camera = view.get();
            const auto viewport = GetCamera2DViewport();
            if (!camera || camera->type != CameraType::Orthographic || !viewport.valid() ||
                !view.entity.hasComponent<TransformComponent>()) return sol::make_object(lua, sol::lua_nil);

            // Scripts can move the camera or its ancestors before this frame's transform pass.
            Entity current = view.entity;
            Vector4f position(current.getComponent<TransformComponent>().position, 1.0f);
            int depth = 0;
            while (current.hasComponent<HierarchyComponent>()) {
                current = current.getComponent<HierarchyComponent>().parent;
                if (!current.valid()) break;
                if (++depth > 256 || !IsLuaEntityAlive(current) || !current.hasComponent<TransformComponent>())
                    return sol::make_object(lua, sol::lua_nil);
                position = TransformUpdateRunSystem::buildLocalMatrix(current.getComponent<TransformComponent>()) * position;
            }
            const Vector2f center(position.x, position.y);
            return sol::make_object(lua, to_world ? viewport.screenToWorld(point, center, camera->zoom)
                                                  : viewport.worldToScreen(point, center, camera->zoom));
        }
    }

    void LuaComponentBindingCustomizer<CameraComponent>::apply(sol::usertype<View>& type, sol::state_view lua) {
        type.set_function("screenToWorld", [lua](View& view, Vector2f point) {
            return convertPoint(lua, view, point, true);
        });
        type.set_function("worldToScreen", [lua](View& view, Vector2f point) {
            return convertPoint(lua, view, point, false);
        });
        type.set_function("getViewportRect", [](View& view) {
            const auto viewport = view.get() ? GetCamera2DViewport() : Camera2DViewport{};
            return Vector4f(0, 0, viewport.size.x, viewport.size.y);
        });
        type.set_function("isPointerInViewport", [](View& view) {
            auto* input = GetInputManager();
            return view.get() && input && GetCamera2DViewport().contains(input->getMousePosition());
        });
    }
} // namespace dodoe
#endif
