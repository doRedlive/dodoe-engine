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

        float LuaToNumber(sol::object value) {
            if (value.get_type() == sol::type::number) {
                return static_cast<float>(value.as<double>());
            }
            return 0.0f;
        }

        // Accepts either a flat {x, y, z, ...} table or a nested {{x, y, z}, ...} table.
        DynamicArray<Vector3f> ReadLuaVector3Array(sol::table values) {
            DynamicArray<Vector3f> points;
            const size_t count = values.size();
            if (count == 0) return points;
            sol::object first = values[1];
            if (first.valid() && first.is<sol::table>()) {
                points.reserve(count);
                for (size_t index = 1; index <= count; ++index) {
                    sol::object entry = values[index];
                    if (!entry.valid() || !entry.is<sol::table>()) continue;
                    sol::table item = entry.as<sol::table>();
                    sol::object x = item[1];
                    sol::object y = item[2];
                    sol::object z = item[3];
                    points.push_back(Vector3f(LuaToNumber(x), LuaToNumber(y), LuaToNumber(z)));
                }
                return points;
            }
            points.reserve(count / 3);
            for (size_t index = 1; index + 2 <= count; index += 3) {
                sol::object x = values[index];
                sol::object y = values[index + 1];
                sol::object z = values[index + 2];
                points.push_back(Vector3f(LuaToNumber(x), LuaToNumber(y), LuaToNumber(z)));
            }
            return points;
        }

        DynamicArray<UInt32> ReadLuaIndexArray(sol::table values) {
            DynamicArray<UInt32> indices;
            const size_t count = values.size();
            indices.reserve(count);
            for (size_t index = 1; index <= count; ++index) {
                sol::object entry = values[index];
                if (entry.get_type() != sol::type::number) {
                    // A malformed entry would shift every following triangle index; reject the whole array.
                    return {};
                }
                const double raw = entry.as<double>();
                if (raw < 0.0 || !std::isfinite(raw)) {
                    return {};
                }
                indices.push_back(static_cast<UInt32>(raw));
            }
            return indices;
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
                if (hit.static_collider != 0) {
                    result["static_collider"] = hit.static_collider;
                }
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

        physics_api.set_function("createStaticBoxCompound",
            [](sol::table boxes, sol::optional<uint32_t> layer, sol::optional<uint32_t> mask) -> UInt64 {
                Scene* scene = GetActiveLuaScene();
                Physics3dRunSystem* physics = GetActivePhysics3d();
                if (!scene || !physics || boxes.size() == 0) return 0;
                DynamicArray<StaticBoxShape3d> shapes;
                const size_t count = boxes.size();
                shapes.reserve(count);
                for (size_t index = 1; index <= count; ++index) {
                    sol::object entry = boxes[index];
                    if (!entry.valid() || !entry.is<sol::table>()) continue;
                    sol::table item = entry.as<sol::table>();
                    const sol::optional<float> x = item.get<sol::optional<float>>(1);
                    const sol::optional<float> y = item.get<sol::optional<float>>(2);
                    const sol::optional<float> z = item.get<sol::optional<float>>(3);
                    const sol::optional<float> hx = item.get<sol::optional<float>>(4);
                    const sol::optional<float> hy = item.get<sol::optional<float>>(5);
                    const sol::optional<float> hz = item.get<sol::optional<float>>(6);
                    if (!x || !y || !z || !hx || !hy || !hz) continue;
                    StaticBoxShape3d shape;
                    shape.offset = Vector3f(*x, *y, *z);
                    shape.half_extents = Vector3f(*hx, *hy, *hz);
                    if (shape.half_extents.x <= 0.0f || shape.half_extents.y <= 0.0f || shape.half_extents.z <= 0.0f) {
                        continue;
                    }
                    shapes.push_back(shape);
                }
                if (shapes.empty()) return 0;
                return physics->createStaticBoxCompound(scene->registry(), shapes, layer.value_or(1u), mask.value_or(0xFFFFFFFFu));
            });

        physics_api.set_function("createStaticMeshCollider",
            [](sol::table vertices, sol::table indices, sol::optional<uint32_t> layer,
               sol::optional<uint32_t> mask, sol::optional<sol::table> options) -> UInt64 {
                Scene* scene = GetActiveLuaScene();
                Physics3dRunSystem* physics = GetActivePhysics3d();
                if (!scene || !physics) return 0;
                const DynamicArray<Vector3f> points = ReadLuaVector3Array(vertices);
                const DynamicArray<UInt32> triangles = ReadLuaIndexArray(indices);
                if (points.size() < 3 || triangles.size() < 3) return 0;
                bool fast_cooking = false;
                int max_triangles_per_leaf = 8;
                if (options) {
                    sol::table opts = *options;
                    sol::object fast = opts["fast_cooking"];
                    if (fast.valid() && fast.get_type() == sol::type::boolean) {
                        fast_cooking = fast.as<bool>();
                    }
                    sol::object leaf = opts["max_triangles_per_leaf"];
                    if (leaf.valid() && leaf.get_type() == sol::type::number) {
                        max_triangles_per_leaf = static_cast<int>(leaf.as<double>());
                    }
                }
                return physics->createStaticTriangleMesh(scene->registry(), points, triangles, layer.value_or(1u),
                                                         mask.value_or(0xFFFFFFFFu), fast_cooking, max_triangles_per_leaf);
            });

        physics_api.set_function("createStaticConvexCollider",
            [](sol::table point_table, sol::optional<uint32_t> layer, sol::optional<uint32_t> mask) -> UInt64 {
                Scene* scene = GetActiveLuaScene();
                Physics3dRunSystem* physics = GetActivePhysics3d();
                if (!scene || !physics) return 0;
                const DynamicArray<Vector3f> points = ReadLuaVector3Array(point_table);
                if (points.size() < 4) return 0;
                return physics->createStaticConvexHull(scene->registry(), points, layer.value_or(1u), mask.value_or(0xFFFFFFFFu));
            });

        physics_api.set_function("destroyStaticCollider",
            [](const UInt64 handle) {
                if (handle == 0) return;
                Scene* scene = GetActiveLuaScene();
                if (!scene) return;
                if (Physics3dRunSystem* physics = GetActivePhysics3d()) {
                    physics->destroyStaticCollider(scene->registry(), handle);
                }
            });
    }

} // namespace dodoe

#endif
