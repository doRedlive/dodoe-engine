// do@Redlive
#include "lua_script_bindings_custom.h"

#if defined(DODOE_LUA_ENABLED)
#include "runtime/service/camera/camera_2d.h"

namespace dodoe {
    using CameraView = LuaScriptBindings::ComponentInstance<CameraComponent>;

    namespace {
        sol::object convertPoint(sol::state_view lua, CameraView& view, Vector2f point, bool to_world) {
            auto* camera = view.get();
            if (!camera) return sol::make_object(lua, sol::lua_nil);
            const Camera2D camera2d(view.entity, *camera);
            Vector2f result;
            const bool ok = to_world ? camera2d.convertScreenToWorld(point, result)
                                     : camera2d.convertWorldToScreen(point, result);
            return ok ? sol::make_object(lua, result) : sol::make_object(lua, sol::lua_nil);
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
            auto* camera = view.get();
            if (!camera) return Vector4f(0.0f);
            return Camera2D(view.entity, *camera).getViewportRect();
        });
        type.set_function("getAspect", [](View& view) {
            auto* camera = view.get();
            return camera ? Camera2D(view.entity, *camera).getAspect() : 16.0f / 9.0f;
        });
        type.set_function("getWorldSize", [](View& view) -> Vector2f {
            auto* camera = view.get();
            return camera ? Camera2D(view.entity, *camera).getWorldSize() : Vector2f(0.0f);
        });
        type.set_function("isPointerInViewport", [](View& view) {
            auto* camera = view.get();
            return camera && Camera2D(view.entity, *camera).isPointerInViewport();
        });
    }
} // namespace dodoe
#endif
