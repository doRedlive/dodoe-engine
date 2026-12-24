// do@Redlive

#include "lua_script_bindings.h"

#if defined(DODOE_LUA_ENABLED)

#include "runtime/core/context/system_context.h"
#include "runtime/function/physics/physics_world.h"
#include "runtime/function/world/components/rigidbody_component.h"
#include "runtime/function/world/scene.h"
#include "runtime/function/world/systems/physics3d_run_sys.h"
#include "runtime/function/world/world.h"

#include <cmath>
#include <sol/sol.hpp>

namespace dodoe {

    namespace {

        Scene* GetActiveLuaScene() {
            World* world = GetWorld();
            return world ? world->getActiveScene() : nullptr;
        }

        Physics3dRunSystem* GetActivePhysics3d() {
            World* world = GetWorld();
            return world ? world->findRuntimeSystem<Physics3dRunSystem>() : nullptr;
        }

    }

    void LuaScriptBindings::registerPhysicsBindings(sol::state_view lua, sol::table dodoe_api) {
        lua.new_enum<RigidbodyComponent::BodyType>("RigidBodyType", {
            {"Static", RigidbodyComponent::BodyType::Static},
            {"Dynamic", RigidbodyComponent::BodyType::Dynamic},
            {"Kinematic", RigidbodyComponent::BodyType::Kinematic},
        });
        dodoe_api.set("RigidBodyType", lua["RigidBodyType"]);

        sol::table physics_api = lua.create_table();
        dodoe_api.set("Physics3D", physics_api);

        physics_api.set_function("raycast",
            [lua](const Vector3f& origin, const Vector3f& direction, float max_distance,
                  sol::optional<uint32_t> layer, sol::optional<uint32_t> mask) -> sol::object {
                sol::state_view state(lua.lua_state());
                Scene* scene = GetActiveLuaScene();
                Physics3dRunSystem* physics = GetActivePhysics3d();
                if (!scene || !physics || max_distance <= 0.0f) {
                    return sol::make_object(state, sol::lua_nil);
                }
                const float length = std::sqrt(direction.x * direction.x +
                                               direction.y * direction.y +
                                               direction.z * direction.z);
                if (length <= 1e-6f) {
                    return sol::make_object(state, sol::lua_nil);
                }
                const Vector3f normalized = direction / length;
                const Query3dFilter filter{ layer.value_or(1u), mask.value_or(0xFFFFFFFFu) };
                DynamicArray<RaycastHit3d> hits;
                physics->raycast(scene->registry(), origin, normalized, max_distance, filter, hits);
                if (hits.empty()) {
                    return sol::make_object(state, sol::lua_nil);
                }
                const RaycastHit3d& hit = hits.front();
                sol::table result = state.create_table();
                result["point"] = hit.point;
                result["normal"] = hit.normal;
                result["fraction"] = hit.fraction;
                return sol::make_object(state, result);
            });

        physics_api.set_function("overlapBox",
            [](const Vector3f& center, const Vector3f& half_extents,
               sol::optional<uint32_t> layer, sol::optional<uint32_t> mask) -> int {
                Scene* scene = GetActiveLuaScene();
                Physics3dRunSystem* physics = GetActivePhysics3d();
                if (!scene || !physics) return 0;
                DynamicArray<UInt32> entities;
                physics->overlapBox(scene->registry(), center, half_extents, Quaternion(1.0f, 0.0f, 0.0f, 0.0f),
                                    Query3dFilter{ layer.value_or(1u), mask.value_or(0xFFFFFFFFu) }, entities);
                return static_cast<int>(entities.size());
            });

        physics_api.set_function("overlapSphere",
            [](const Vector3f& center, float radius,
               sol::optional<uint32_t> layer, sol::optional<uint32_t> mask) -> int {
                Scene* scene = GetActiveLuaScene();
                Physics3dRunSystem* physics = GetActivePhysics3d();
                if (!scene || !physics) return 0;
                DynamicArray<UInt32> entities;
                physics->overlapSphere(scene->registry(), center, radius,
                                       Query3dFilter{ layer.value_or(1u), mask.value_or(0xFFFFFFFFu) }, entities);
                return static_cast<int>(entities.size());
            });
    }

} // namespace dodoe

#endif
