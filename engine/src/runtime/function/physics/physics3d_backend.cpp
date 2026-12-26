// do@Redlive

#include "physics3d_backend.h"

#include "physics_layer_table.h"
#include "runtime/core/context/system_context.h"
#include "runtime/function/time/time_system.h"
#include "runtime/function/world/scene.h"

#include <cmath>

namespace dodoe {

    namespace {

        UInt64 createRawStaticBody(PhysicsWorld& world, const UInt64 user_data) {
            BodyCreateInfo body_info;
            body_info.type = RigidBodyType::Static;
            body_info.enabled = true;
            body_info.emit_contact_events = false;
            body_info.user_data = user_data;
            return world.createBody(body_info);
        }

        Bool hasFinitePoints(const DynamicArray<Vector3f>& points) {
            for (const Vector3f& point : points) {
                if (!std::isfinite(point.x) || !std::isfinite(point.y) || !std::isfinite(point.z)) {
                    return false;
                }
            }
            return true;
        }

    } // namespace

    void Physics3DBackend::attach(Registry& reg) {
        auto& state = getRegistryState(reg);
        if (state.rb3d_construct) {
            return;
        }

        state.scene_context = reg.scene_context;
        state.rb3d_construct = reg.onConstruct<RigidbodyComponent>([this](Registry& registry, const Entity& entity) {
            onConstructRigidbody(registry, entity);
        });
        state.rb3d_destroy = reg.onDestroy<RigidbodyComponent>([this](Registry& registry, const Entity& entity) {
            onDestroyRigidbody(registry, entity);
        });
        state.box_construct = reg.onConstruct<BoxColliderComponent>([this](Registry& registry, const Entity& entity) {
            onConstructBoxCollider(registry, entity);
        });
        state.box_destroy = reg.onDestroy<BoxColliderComponent>([this](Registry& registry, const Entity& entity) {
            onDestroyBoxCollider(registry, entity);
        });
        state.sphere_construct = reg.onConstruct<SphereColliderComponent>([this](Registry& registry, const Entity& entity) {
            onConstructSphereCollider(registry, entity);
        });
        state.sphere_destroy = reg.onDestroy<SphereColliderComponent>([this](Registry& registry, const Entity& entity) {
            onDestroySphereCollider(registry, entity);
        });
        state.capsule_construct = reg.onConstruct<CapsuleColliderComponent>([this](Registry& registry, const Entity& entity) {
            onConstructCapsuleCollider(registry, entity);
        });
        state.capsule_destroy = reg.onDestroy<CapsuleColliderComponent>([this](Registry& registry, const Entity& entity) {
            onDestroyCapsuleCollider(registry, entity);
        });
        state.cylinder_construct = reg.onConstruct<CylinderColliderComponent>([this](Registry& registry, const Entity& entity) {
            onConstructCylinderCollider(registry, entity);
        });
        state.cylinder_destroy = reg.onDestroy<CylinderColliderComponent>([this](Registry& registry, const Entity& entity) {
            onDestroyCylinderCollider(registry, entity);
        });
        state.convex_hull_construct = reg.onConstruct<ConvexHullColliderComponent>([this](Registry& registry, const Entity& entity) {
            onConstructConvexHullCollider(registry, entity);
        });
        state.convex_hull_destroy = reg.onDestroy<ConvexHullColliderComponent>([this](Registry& registry, const Entity& entity) {
            onDestroyConvexHullCollider(registry, entity);
        });
        state.mesh_construct = reg.onConstruct<MeshColliderComponent>([this](Registry& registry, const Entity& entity) {
            onConstructMeshCollider(registry, entity);
        });
        state.mesh_destroy = reg.onDestroy<MeshColliderComponent>([this](Registry& registry, const Entity& entity) {
            onDestroyMeshCollider(registry, entity);
        });
        state.joint_construct = reg.onConstruct<Joint3DComponent>([this](Registry& registry, const Entity& entity) {
            onConstructJoint3D(registry, entity);
        });
        state.joint_destroy = reg.onDestroy<Joint3DComponent>([this](Registry& registry, const Entity& entity) {
            onDestroyJoint3D(registry, entity);
        });

        auto view = reg.view<RigidbodyComponent, TransformComponent>();
        for (auto entity : view) {
            const UInt32 key = static_cast<UInt32>(entity);
            if (state.entities.contains(key)) {
                continue;
            }
            if (createBody(state, reg, entity) == 0) {
                continue;
            }
            rebuildShapes(state, reg, entity);
        }
    }

    void Physics3DBackend::detach(Registry& reg) {
        destroyStaticColliders(reg);
        const auto it = m_registry_state_umap.find(&reg);
        if (it == m_registry_state_umap.end()) {
            return;
        }

        auto* world = GetPhysicsSystem()->getWorld3d();
        destroyAllRagdolls(it->second);
        for (auto& [_, entity_state] : it->second.entities) {
            if (world && entity_state.body != 0) {
                world->destroyBody(entity_state.body);
            }
        }
        it->second.rb3d_construct.release();
        it->second.rb3d_destroy.release();
        it->second.box_construct.release();
        it->second.box_destroy.release();
        it->second.sphere_construct.release();
        it->second.sphere_destroy.release();
        it->second.capsule_construct.release();
        it->second.capsule_destroy.release();
        it->second.cylinder_construct.release();
        it->second.cylinder_destroy.release();
        it->second.convex_hull_construct.release();
        it->second.convex_hull_destroy.release();
        it->second.mesh_construct.release();
        it->second.mesh_destroy.release();
        it->second.joint_construct.release();
        it->second.joint_destroy.release();
        m_registry_state_umap.erase(it);
    }

    void Physics3DBackend::sync(Registry& reg) {
        auto& state = getRegistryState(reg);
        updateRuntimeParams(state, reg);
        applyRequests(state, reg);
        updateJoints(state, reg);

        syncTransform(state, reg);
        syncBoneAttachments(state, reg);
        syncRagdolls(state, reg);
        processCollisionEvents(state, reg);
    }

    UInt64 Physics3DBackend::getBodyHandle(Registry& reg, const Entity& entity) const {
        const auto it = m_registry_state_umap.find(&reg);
        if (it == m_registry_state_umap.end()) {
            return 0;
        }

        const UInt32 key = static_cast<UInt32>(entity);
        const auto body_it = it->second.entities.find(key);
        if (body_it == it->second.entities.end() || body_it->second.body == 0) {
            return 0;
        }
        return body_it->second.body;
    }

    Vector3f Physics3DBackend::getBodyPosition(Registry& reg, const Entity& entity) const {
        const auto it = m_registry_state_umap.find(&reg);
        if (it == m_registry_state_umap.end()) {
            return {};
        }

        const UInt32 key = static_cast<UInt32>(entity);
        const auto body_it = it->second.entities.find(key);
        if (body_it == it->second.entities.end() || body_it->second.body == 0) {
            return {};
        }
        auto* world = GetPhysicsSystem()->getWorld3d();
        return world ? world->getBodyPosition(body_it->second.body) : Vector3f{};
    }

    Vector3f Physics3DBackend::getBodyLinearVelocity(Registry& reg, const Entity& entity) const {
        const auto it = m_registry_state_umap.find(&reg);
        if (it == m_registry_state_umap.end()) {
            return {};
        }

        const UInt32 key = static_cast<UInt32>(entity);
        const auto body_it = it->second.entities.find(key);
        if (body_it == it->second.entities.end() || body_it->second.body == 0) {
            return {};
        }
        auto* world = GetPhysicsSystem()->getWorld3d();
        return world ? world->getBodyLinearVelocity(body_it->second.body) : Vector3f{};
    }

    Vector3f Physics3DBackend::getBodyAngularVelocity(Registry& reg, const Entity& entity) const {
        const auto it = m_registry_state_umap.find(&reg);
        if (it == m_registry_state_umap.end()) {
            return {};
        }

        const UInt32 key = static_cast<UInt32>(entity);
        const auto body_it = it->second.entities.find(key);
        if (body_it == it->second.entities.end() || body_it->second.body == 0) {
            return {};
        }
        auto* world = GetPhysicsSystem()->getWorld3d();
        return world ? world->getBodyAngularVelocity(body_it->second.body) : Vector3f{};
    }

    void Physics3DBackend::takeCollisionEvents(Registry& reg, DynamicArray<CollisionEvent>& out_events) {
        out_events.clear();
        const auto it = m_registry_state_umap.find(&reg);
        if (it == m_registry_state_umap.end() || it->second.collision_events.empty()) {
            return;
        }
        out_events.swap(it->second.collision_events);
    }

    void Physics3DBackend::raycast(Registry& reg, const Vector3f& origin, const Vector3f& direction, const Float max_distance,
                                   const Query3dFilter& filter, DynamicArray<RaycastHit3d>& out_hits) const {
        DO_PROFILE_SCOPE_CATEGORY("Physics3dRunSystem::raycast", "physics-query");
        (void)reg;
        out_hits.clear();
        const auto* world = GetPhysicsSystem()->getWorld3d();
        if (!world) {
            return;
        }

        DynamicArray<RaycastHit> raw_hits{};
        const UInt64 ray_start_us = TimeSystem::GetSteadyTimeUs();
        world->raycast(origin, direction, max_distance, filter, raw_hits);
        m_last_raycast_ms = static_cast<Float>(TimeSystem::GetSteadyTimeUs() - ray_start_us) / 1000.0f;

        for (const auto& raw_hit : raw_hits) {
            const UInt64 user_data = world->getBodyUserData(raw_hit.body);
            const Bool is_entity = physics_body_tag::isEntity(user_data);
            const Bool is_static = physics_body_tag::isStaticCollider(user_data);
            if (!is_entity && !is_static) {
                continue;
            }
            RaycastHit3d hit;
            hit.entity = is_entity ? physics_body_tag::entityKey(user_data) : 0;
            hit.point = raw_hit.point;
            hit.normal = raw_hit.normal;
            hit.fraction = raw_hit.fraction;
            hit.static_collider = is_static ? physics_body_tag::staticColliderHandle(user_data) : 0;
            out_hits.push_back(hit);
        }
    }

    void Physics3DBackend::sphereCast(Registry& reg, const Vector3f& origin, const Float radius, const Vector3f& direction,
                                      const Float max_distance, const Query3dFilter& filter,
                                      DynamicArray<ShapeCastHit3d>& out_hits) const {
        DO_PROFILE_SCOPE_CATEGORY("Physics3dRunSystem::sphereCast", "physics-query");
        (void)reg;
        out_hits.clear();
        const auto* world = GetPhysicsSystem()->getWorld3d();
        if (!world) {
            return;
        }

        DynamicArray<ShapeCastHit> raw_hits{};
        const UInt64 cast_start_us = TimeSystem::GetSteadyTimeUs();
        world->sphereCast(origin, radius, direction, max_distance, filter, raw_hits);
        m_last_raycast_ms = static_cast<Float>(TimeSystem::GetSteadyTimeUs() - cast_start_us) / 1000.0f;
        for (const ShapeCastHit& raw_hit : raw_hits) {
            const UInt64 user_data = world->getBodyUserData(raw_hit.body);
            const Bool is_entity = physics_body_tag::isEntity(user_data);
            const Bool is_static = physics_body_tag::isStaticCollider(user_data);
            if (!is_entity && !is_static) {
                continue;
            }
            out_hits.push_back({
                is_entity ? physics_body_tag::entityKey(user_data) : 0,
                raw_hit.point, raw_hit.normal, raw_hit.fraction,
                is_static ? physics_body_tag::staticColliderHandle(user_data) : 0 });
        }
    }

    void Physics3DBackend::boxCast(Registry& reg, const Vector3f& origin, const Vector3f& half_extents, const Quaternion& rotation,
                                   const Vector3f& direction, const Float max_distance, const Query3dFilter& filter,
                                   DynamicArray<ShapeCastHit3d>& out_hits) const {
        DO_PROFILE_SCOPE_CATEGORY("Physics3dRunSystem::boxCast", "physics-query");
        (void)reg;
        out_hits.clear();
        const auto* world = GetPhysicsSystem()->getWorld3d();
        if (!world) {
            return;
        }

        DynamicArray<ShapeCastHit> raw_hits{};
        const UInt64 cast_start_us = TimeSystem::GetSteadyTimeUs();
        world->boxCast(origin, half_extents, rotation, direction, max_distance, filter, raw_hits);
        m_last_raycast_ms = static_cast<Float>(TimeSystem::GetSteadyTimeUs() - cast_start_us) / 1000.0f;
        for (const ShapeCastHit& raw_hit : raw_hits) {
            const UInt64 user_data = world->getBodyUserData(raw_hit.body);
            const Bool is_entity = physics_body_tag::isEntity(user_data);
            const Bool is_static = physics_body_tag::isStaticCollider(user_data);
            if (!is_entity && !is_static) {
                continue;
            }
            out_hits.push_back({
                is_entity ? physics_body_tag::entityKey(user_data) : 0,
                raw_hit.point, raw_hit.normal, raw_hit.fraction,
                is_static ? physics_body_tag::staticColliderHandle(user_data) : 0 });
        }
    }

    void Physics3DBackend::overlapBox(Registry& reg, const Vector3f& center, const Vector3f& half_extents, const Quaternion& rotation,
                                      const Query3dFilter& filter, DynamicArray<UInt32>& out_entities) const {
        DO_PROFILE_SCOPE_CATEGORY("Physics3dRunSystem::overlapBox", "physics-query");
        (void)reg;
        out_entities.clear();
        const auto* world = GetPhysicsSystem()->getWorld3d();
        if (!world) {
            return;
        }

        DynamicArray<OverlapHit> raw_hits{};
        world->overlapBox(center, half_extents, rotation, filter, raw_hits);

        for (const auto& raw_hit : raw_hits) {
            const UInt32 entity = BodyToEntity(world, raw_hit.body);
            // Entity-key overlap results cannot represent static colliders (no ECS entity).
            if (entity == 0 && BodyToStaticCollider(world, raw_hit.body) != 0) {
                continue;
            }
            out_entities.push_back(entity);
        }
    }

    void Physics3DBackend::overlapSphere(Registry& reg, const Vector3f& center, const Float radius,
                                         const Query3dFilter& filter, DynamicArray<UInt32>& out_entities) const {
        DO_PROFILE_SCOPE_CATEGORY("Physics3dRunSystem::overlapSphere", "physics-query");
        (void)reg;
        out_entities.clear();
        const auto* world = GetPhysicsSystem()->getWorld3d();
        if (!world) {
            return;
        }

        DynamicArray<OverlapHit> raw_hits{};
        world->overlapSphere(center, radius, filter, raw_hits);

        for (const auto& raw_hit : raw_hits) {
            const UInt32 entity = BodyToEntity(world, raw_hit.body);
            // Entity-key overlap results cannot represent static colliders (no ECS entity).
            if (entity == 0 && BodyToStaticCollider(world, raw_hit.body) != 0) {
                continue;
            }
            out_entities.push_back(entity);
        }
    }

    void Physics3DBackend::ignoreCollision(Registry& reg, const Entity& a, const Entity& b, const Bool ignore) {
        if (!a.valid() || !b.valid()) {
            return;
        }
        auto* world = GetPhysicsSystem()->getWorld3d();
        if (!world) {
            return;
        }
        const auto it = m_registry_state_umap.find(&reg);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        const auto body_a = it->second.entities.find(static_cast<UInt32>(a));
        const auto body_b = it->second.entities.find(static_cast<UInt32>(b));
        if (body_a == it->second.entities.end() || body_b == it->second.entities.end()) {
            return;
        }
        if (body_a->second.body == 0 || body_b->second.body == 0) {
            return;
        }
        world->ignoreCollision(body_a->second.body, body_b->second.body, ignore);
    }

    void Physics3DBackend::setDebugDraw(const Bool enabled) {
        m_debug_draw = enabled;
        if (auto* world = GetPhysicsSystem()->getWorld3d()) {
            world->enableDebugDraw(enabled);
        }
    }

    void Physics3DBackend::getStats(Registry& reg, PhysicsStats& out_stats) const {
        (void)reg;
        out_stats = {};
        const auto* world = GetPhysicsSystem()->getWorld3d();
        if (!world) {
            return;
        }
        out_stats.step_count = static_cast<UInt32>(world->getLastStepCount());
        out_stats.active_body_count = static_cast<UInt32>(world->getActiveBodyCount());
        out_stats.static_collider_count = static_cast<UInt32>(m_static_colliders.size());
        out_stats.raycast_ms = m_last_raycast_ms;
    }

    UInt64 Physics3DBackend::createStaticBoxCompound(Registry& reg, const DynamicArray<StaticBoxShape3d>& boxes,
                                                     const UInt32 layer, const UInt32 mask) {
        PhysicsSystem* physics_system = GetPhysicsSystem();
        auto* world = physics_system ? physics_system->getWorld3d() : nullptr;
        if (!world || boxes.empty()) {
            return 0;
        }

        DynamicArray<BoxShapeCreateInfo> shapes{};
        shapes.reserve(boxes.size());
        const UInt32 resolved_mask = PhysicsLayerTable::Self().resolveMask(layer, mask);
        for (const StaticBoxShape3d& box : boxes) {
            if (box.half_extents.x <= 0.0f || box.half_extents.y <= 0.0f || box.half_extents.z <= 0.0f) {
                continue;
            }
            BoxShapeCreateInfo info;
            info.offset = box.offset;
            info.half_extents = box.half_extents;
            info.is_sensor = false;
            info.layer = layer;
            info.mask = resolved_mask;
            info.user_data = 0;
            shapes.push_back(info);
        }
        if (shapes.empty()) {
            return 0;
        }

        const UInt64 handle = m_next_static_collider++;
        const UInt64 body = createRawStaticBody(*world, physics_body_tag::makeStaticColliderUserData(handle));
        if (body == 0) {
            return 0;
        }
        if (!world->addBoxCompoundShape(body, shapes)) {
            world->destroyBody(body);
            return 0;
        }

        m_static_colliders[handle] = StaticColliderRecord{ body, &reg, world };
        return handle;
    }

    UInt64 Physics3DBackend::createStaticTriangleMesh(Registry& reg, const DynamicArray<Vector3f>& vertices,
                                                      const DynamicArray<UInt32>& indices,
                                                      const UInt32 layer, const UInt32 mask,
                                                      const Bool fast_cooking,
                                                      const Int32 max_triangles_per_leaf) {
        PhysicsSystem* physics_system = GetPhysicsSystem();
        auto* world = physics_system ? physics_system->getWorld3d() : nullptr;
        if (!world || vertices.size() < 3 || indices.size() < 3 || (indices.size() % 3) != 0) {
            return 0;
        }
        for (const UInt32 index : indices) {
            if (index >= vertices.size()) {
                return 0;
            }
        }
        if (!hasFinitePoints(vertices)) {
            return 0;
        }

        const UInt64 handle = m_next_static_collider++;
        const UInt64 body = createRawStaticBody(*world, physics_body_tag::makeStaticColliderUserData(handle));
        if (body == 0) {
            return 0;
        }
        TriangleMeshShapeCreateInfo info;
        info.vertices = vertices;
        info.indices = indices;
        info.is_sensor = false;
        info.layer = layer;
        info.mask = PhysicsLayerTable::Self().resolveMask(layer, mask);
        info.user_data = 0;
        info.fast_cooking = fast_cooking;
        info.max_triangles_per_leaf = max_triangles_per_leaf;
        if (world->createTriangleMeshShape(body, info) == 0) {
            world->destroyBody(body);
            return 0;
        }

        m_static_colliders[handle] = StaticColliderRecord{ body, &reg, world };
        return handle;
    }

    UInt64 Physics3DBackend::createStaticConvexHull(Registry& reg, const DynamicArray<Vector3f>& points,
                                                    const UInt32 layer, const UInt32 mask) {
        PhysicsSystem* physics_system = GetPhysicsSystem();
        auto* world = physics_system ? physics_system->getWorld3d() : nullptr;
        if (!world || points.size() < 4 || !hasFinitePoints(points)) {
            return 0;
        }

        const UInt64 handle = m_next_static_collider++;
        const UInt64 body = createRawStaticBody(*world, physics_body_tag::makeStaticColliderUserData(handle));
        if (body == 0) {
            return 0;
        }
        ConvexHullShapeCreateInfo info;
        info.points = points;
        info.is_sensor = false;
        info.layer = layer;
        info.mask = PhysicsLayerTable::Self().resolveMask(layer, mask);
        info.user_data = 0;
        if (world->createConvexHullShape(body, info) == 0) {
            world->destroyBody(body);
            return 0;
        }

        m_static_colliders[handle] = StaticColliderRecord{ body, &reg, world };
        return handle;
    }

    void Physics3DBackend::destroyStaticCollider(Registry& reg, const UInt64 handle) {
        const auto it = m_static_colliders.find(handle);
        if (it == m_static_colliders.end() || it->second.owner != &reg) {
            return;
        }
        PhysicsSystem* physics_system = GetPhysicsSystem();
        auto* world = physics_system ? physics_system->getWorld3d() : nullptr;
        if (world && it->second.world == world && it->second.body != 0) {
            world->destroyBody(it->second.body);
        }
        m_static_colliders.erase(it);
    }

    void Physics3DBackend::destroyStaticColliders(Registry& reg) {
        PhysicsSystem* physics_system = GetPhysicsSystem();
        auto* world = physics_system ? physics_system->getWorld3d() : nullptr;
        for (auto it = m_static_colliders.begin(); it != m_static_colliders.end();) {
            if (it->second.owner != &reg) {
                ++it;
                continue;
            }
            if (world && it->second.world == world && it->second.body != 0) {
                world->destroyBody(it->second.body);
            }
            it = m_static_colliders.erase(it);
        }
    }

    Physics3DBackend::State& Physics3DBackend::getRegistryState(Registry& registry) {
        return m_registry_state_umap[&registry];
    }

    void Physics3DBackend::onConstructRigidbody(Registry& registry, const Entity& entity) {
        auto& state = getRegistryState(registry);
        const UInt32 key = static_cast<UInt32>(entity);
        if (state.entities.contains(key)) {
            return;
        }
        if (!registry.all_of<TransformComponent>(entity)) {
            return;
        }
        if (createBody(state, registry, entity) == 0) {
            return;
        }
        rebuildShapes(state, registry, entity);
    }

    void Physics3DBackend::onDestroyRigidbody(Registry& registry, const Entity& entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        destroyBody(it->second, entity);
    }

    void Physics3DBackend::onConstructBoxCollider(Registry& registry, const Entity& entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        const UInt32 key = static_cast<UInt32>(entity);
        auto& state = it->second;
        const auto eit = state.entities.find(key);
        if (eit == state.entities.end() || eit->second.body == 0 || eit->second.box_shape != 0) {
            return;
        }
        createBoxShape(state, registry, entity);
    }

    void Physics3DBackend::onDestroyBoxCollider(Registry& registry, const Entity& entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        destroyBoxShape(it->second, entity);
    }

    void Physics3DBackend::onConstructSphereCollider(Registry& registry, const Entity& entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        const UInt32 key = static_cast<UInt32>(entity);
        auto& state = it->second;
        const auto eit = state.entities.find(key);
        if (eit == state.entities.end() || eit->second.body == 0 || eit->second.sphere_shape != 0) {
            return;
        }
        createSphereShape(state, registry, entity);
    }

    void Physics3DBackend::onDestroySphereCollider(Registry& registry, const Entity& entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        destroySphereShape(it->second, entity);
    }

    void Physics3DBackend::onConstructCapsuleCollider(Registry& registry, const Entity& entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        const UInt32 key = static_cast<UInt32>(entity);
        auto& state = it->second;
        const auto eit = state.entities.find(key);
        if (eit == state.entities.end() || eit->second.body == 0 || eit->second.capsule_shape != 0) {
            return;
        }
        createCapsuleShape(state, registry, entity);
    }

    void Physics3DBackend::onDestroyCapsuleCollider(Registry& registry, const Entity& entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        destroyCapsuleShape(it->second, entity);
    }

    void Physics3DBackend::onConstructCylinderCollider(Registry& registry, const Entity& entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        const UInt32 key = static_cast<UInt32>(entity);
        auto& state = it->second;
        const auto eit = state.entities.find(key);
        if (eit == state.entities.end() || eit->second.body == 0 || eit->second.cylinder_shape != 0) {
            return;
        }
        createCylinderShape(state, registry, entity);
    }

    void Physics3DBackend::onDestroyCylinderCollider(Registry& registry, const Entity& entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        destroyCylinderShape(it->second, entity);
    }

    void Physics3DBackend::onConstructConvexHullCollider(Registry& registry, const Entity& entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        const UInt32 key = static_cast<UInt32>(entity);
        auto& state = it->second;
        const auto eit = state.entities.find(key);
        if (eit == state.entities.end() || eit->second.body == 0 || eit->second.convex_hull_shape != 0) {
            return;
        }
        createConvexHullShape(state, registry, entity);
    }

    void Physics3DBackend::onDestroyConvexHullCollider(Registry& registry, const Entity& entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        destroyConvexHullShape(it->second, entity);
    }

    void Physics3DBackend::onConstructMeshCollider(Registry& registry, const Entity& entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        const UInt32 key = static_cast<UInt32>(entity);
        auto& state = it->second;
        const auto eit = state.entities.find(key);
        if (eit == state.entities.end() || eit->second.body == 0 || eit->second.mesh_shape != 0) {
            return;
        }
        createMeshShape(state, registry, entity);
    }

    void Physics3DBackend::onDestroyMeshCollider(Registry& registry, const Entity& entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        destroyMeshShape(it->second, entity);
    }

    void Physics3DBackend::onConstructJoint3D(Registry& registry, const Entity& entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        createJoint3D(it->second, registry, entity);
    }

    void Physics3DBackend::onDestroyJoint3D(Registry& registry, const Entity& entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        destroyJoint3D(it->second, entity);
    }

    void Physics3DBackend::processCollisionEvents(State& state, Registry& registry) {
        auto* world = GetPhysicsSystem()->getWorld3d();
        if (!world) {
            return;
        }

        DynamicArray<ContactEvent> raw_events{};
        world->takeContactEvents(raw_events);

        state.collision_events.clear();
        for (const auto& raw_event : raw_events) {
            const UInt64 user_data_a = world->getBodyUserData(raw_event.body_a);
            const UInt64 user_data_b = world->getBodyUserData(raw_event.body_b);
            // Static colliders and bodies outside this backend have no ECS entity and are ignored here.
            if (!physics_body_tag::isEntity(user_data_a) || !physics_body_tag::isEntity(user_data_b)) {
                continue;
            }
            const UInt32 entity_a = physics_body_tag::entityKey(user_data_a);
            const UInt32 entity_b = physics_body_tag::entityKey(user_data_b);

            CollisionEvent collision_event;
            collision_event.entity_a = entity_a;
            collision_event.entity_b = entity_b;
            collision_event.point = raw_event.point;
            collision_event.normal = raw_event.normal;
            collision_event.relative_speed = raw_event.relative_speed;
            collision_event.is_sensor = IsSensorEntity(registry, entity_a) || IsSensorEntity(registry, entity_b);
            collision_event.phase = raw_event.phase;
            state.collision_events.push_back(collision_event);
        }
    }

    UInt32 Physics3DBackend::BodyToEntity(const PhysicsWorld* world, const UInt64 body) {
        if (!world) {
            return 0;
        }
        const UInt64 user_data = world->getBodyUserData(body);
        return physics_body_tag::isEntity(user_data) ? physics_body_tag::entityKey(user_data) : 0;
    }

    UInt64 Physics3DBackend::BodyToStaticCollider(const PhysicsWorld* world, const UInt64 body) {
        if (!world) {
            return 0;
        }
        const UInt64 user_data = world->getBodyUserData(body);
        return physics_body_tag::isStaticCollider(user_data)
            ? physics_body_tag::staticColliderHandle(user_data) : 0;
    }

    Bool Physics3DBackend::IsSensorEntity(const Registry& registry, const UInt32 entity_key) {
        if (const auto* c = registry.try_get<BoxColliderComponent>(entity_key)) {
            if (c->is_sensor) return true;
        }
        if (const auto* c = registry.try_get<SphereColliderComponent>(entity_key)) {
            if (c->is_sensor) return true;
        }
        if (const auto* c = registry.try_get<CapsuleColliderComponent>(entity_key)) {
            if (c->is_sensor) return true;
        }
        if (const auto* c = registry.try_get<CylinderColliderComponent>(entity_key)) {
            if (c->is_sensor) return true;
        }
        if (const auto* c = registry.try_get<ConvexHullColliderComponent>(entity_key)) {
            if (c->is_sensor) return true;
        }
        if (const auto* c = registry.try_get<MeshColliderComponent>(entity_key)) {
            if (c->is_sensor) return true;
        }
        return false;
    }

    RigidBodyType Physics3DBackend::RigidbodyTypeToJoltType(const RigidbodyComponent::BodyType type) {
        switch (type) {
            case RigidbodyComponent::BodyType::Static: return RigidBodyType::Static;
            case RigidbodyComponent::BodyType::Dynamic: return RigidBodyType::Dynamic;
            case RigidbodyComponent::BodyType::Kinematic: return RigidBodyType::Kinematic;
            default: return RigidBodyType::Static;
        }
    }

} // dodoe
