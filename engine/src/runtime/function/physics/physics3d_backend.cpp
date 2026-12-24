// do@Redlive

#include "physics3d_backend.h"

#include "runtime/core/context/system_context.h"
#include "runtime/function/time/time_system.h"
#include "runtime/function/world/scene.h"

namespace dodoe {

    void Physics3DBackend::attach(Registry& reg) {
        auto& state = getRegistryState(reg.raw());
        if (state.rb3d_construct) {
            return;
        }

        auto& raw_reg = reg.raw();
        state.scene_context = reg.scene_context;
        state.rb3d_construct = raw_reg.on_construct<RigidbodyComponent>().connect<&Physics3DBackend::onConstructRigidbody>(*this);
        state.rb3d_destroy = raw_reg.on_destroy<RigidbodyComponent>().connect<&Physics3DBackend::onDestroyRigidbody>(*this);
        state.box_construct = raw_reg.on_construct<BoxColliderComponent>().connect<&Physics3DBackend::onConstructBoxCollider>(*this);
        state.box_destroy = raw_reg.on_destroy<BoxColliderComponent>().connect<&Physics3DBackend::onDestroyBoxCollider>(*this);
        state.sphere_construct = raw_reg.on_construct<SphereColliderComponent>().connect<&Physics3DBackend::onConstructSphereCollider>(*this);
        state.sphere_destroy = raw_reg.on_destroy<SphereColliderComponent>().connect<&Physics3DBackend::onDestroySphereCollider>(*this);
        state.capsule_construct = raw_reg.on_construct<CapsuleColliderComponent>().connect<&Physics3DBackend::onConstructCapsuleCollider>(*this);
        state.capsule_destroy = raw_reg.on_destroy<CapsuleColliderComponent>().connect<&Physics3DBackend::onDestroyCapsuleCollider>(*this);
        state.cylinder_construct = raw_reg.on_construct<CylinderColliderComponent>().connect<&Physics3DBackend::onConstructCylinderCollider>(*this);
        state.cylinder_destroy = raw_reg.on_destroy<CylinderColliderComponent>().connect<&Physics3DBackend::onDestroyCylinderCollider>(*this);
        state.convex_hull_construct = raw_reg.on_construct<ConvexHullColliderComponent>().connect<&Physics3DBackend::onConstructConvexHullCollider>(*this);
        state.convex_hull_destroy = raw_reg.on_destroy<ConvexHullColliderComponent>().connect<&Physics3DBackend::onDestroyConvexHullCollider>(*this);
        state.mesh_construct = raw_reg.on_construct<MeshColliderComponent>().connect<&Physics3DBackend::onConstructMeshCollider>(*this);
        state.mesh_destroy = raw_reg.on_destroy<MeshColliderComponent>().connect<&Physics3DBackend::onDestroyMeshCollider>(*this);
        state.joint_construct = raw_reg.on_construct<Joint3DComponent>().connect<&Physics3DBackend::onConstructJoint3D>(*this);
        state.joint_destroy = raw_reg.on_destroy<Joint3DComponent>().connect<&Physics3DBackend::onDestroyJoint3D>(*this);

        auto view = reg.view<RigidbodyComponent, TransformComponent>();
        for (auto entity : view) {
            const entt::entity handle = GetEntityHandle_Help(entity);
            const UInt32 key = static_cast<UInt32>(handle);
            if (state.entities.contains(key)) {
                continue;
            }
            if (createBody(state, raw_reg, handle) == 0) {
                continue;
            }
            rebuildShapes(state, raw_reg, handle);
        }
    }

    void Physics3DBackend::detach(Registry& reg) {
        const auto it = m_registry_state_umap.find(&reg.raw());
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
        auto& state = getRegistryState(reg.raw());
        updateRuntimeParams(state, reg.raw());
        applyRequests(state, reg.raw());
        updateJoints(state, reg.raw());

        syncTransform(state, reg.raw());
        syncBoneAttachments(state, reg.raw());
        syncRagdolls(state, reg.raw());
        processCollisionEvents(state, reg.raw());
    }

    UInt64 Physics3DBackend::getBodyHandle(Registry& reg, const Entity& entity) const {
        const auto it = m_registry_state_umap.find(&reg.raw());
        if (it == m_registry_state_umap.end()) {
            return 0;
        }

        const UInt32 key = static_cast<UInt32>(GetEntityHandle_Help(entity));
        const auto body_it = it->second.entities.find(key);
        if (body_it == it->second.entities.end() || body_it->second.body == 0) {
            return 0;
        }
        return body_it->second.body;
    }

    Vector3f Physics3DBackend::getBodyPosition(Registry& reg, const Entity& entity) const {
        const auto it = m_registry_state_umap.find(&reg.raw());
        if (it == m_registry_state_umap.end()) {
            return {};
        }
        const UInt32 key = static_cast<UInt32>(GetEntityHandle_Help(entity));
        const auto body_it = it->second.entities.find(key);
        if (body_it == it->second.entities.end() || body_it->second.body == 0) {
            return {};
        }
        auto* world = GetPhysicsSystem()->getWorld3d();
        return world ? world->getBodyPosition(body_it->second.body) : Vector3f{};
    }

    Vector3f Physics3DBackend::getBodyLinearVelocity(Registry& reg, const Entity& entity) const {
        const auto it = m_registry_state_umap.find(&reg.raw());
        if (it == m_registry_state_umap.end()) {
            return {};
        }
        const UInt32 key = static_cast<UInt32>(GetEntityHandle_Help(entity));
        const auto body_it = it->second.entities.find(key);
        if (body_it == it->second.entities.end() || body_it->second.body == 0) {
            return {};
        }
        auto* world = GetPhysicsSystem()->getWorld3d();
        return world ? world->getBodyLinearVelocity(body_it->second.body) : Vector3f{};
    }

    Vector3f Physics3DBackend::getBodyAngularVelocity(Registry& reg, const Entity& entity) const {
        const auto it = m_registry_state_umap.find(&reg.raw());
        if (it == m_registry_state_umap.end()) {
            return {};
        }
        const UInt32 key = static_cast<UInt32>(GetEntityHandle_Help(entity));
        const auto body_it = it->second.entities.find(key);
        if (body_it == it->second.entities.end() || body_it->second.body == 0) {
            return {};
        }
        auto* world = GetPhysicsSystem()->getWorld3d();
        return world ? world->getBodyAngularVelocity(body_it->second.body) : Vector3f{};
    }

    void Physics3DBackend::takeCollisionEvents(Registry& reg, DynamicArray<CollisionEvent>& out_events) {
        out_events.clear();
        const auto it = m_registry_state_umap.find(&reg.raw());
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
            const UInt32 entity = BodyToEntity(world, raw_hit.body);
            if (entity == 0) {
                continue;
            }
            RaycastHit3d hit;
            hit.entity = entity;
            hit.point = raw_hit.point;
            hit.normal = raw_hit.normal;
            hit.fraction = raw_hit.fraction;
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
            const UInt32 entity = BodyToEntity(world, raw_hit.body);
            if (entity == 0) {
                continue;
            }
            out_hits.push_back({ entity, raw_hit.point, raw_hit.normal, raw_hit.fraction });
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
            const UInt32 entity = BodyToEntity(world, raw_hit.body);
            if (entity == 0) {
                continue;
            }
            out_hits.push_back({ entity, raw_hit.point, raw_hit.normal, raw_hit.fraction });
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
            if (entity == 0) {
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
            if (entity == 0) {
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
        const auto it = m_registry_state_umap.find(&reg.raw());
        if (it == m_registry_state_umap.end()) {
            return;
        }
        const auto body_a = it->second.entities.find(static_cast<UInt32>(GetEntityHandle_Help(a)));
        const auto body_b = it->second.entities.find(static_cast<UInt32>(GetEntityHandle_Help(b)));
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
        out_stats.raycast_ms = m_last_raycast_ms;
    }

    Physics3DBackend::State& Physics3DBackend::getRegistryState(entt::registry& registry) {
        return m_registry_state_umap[&registry];
    }

    void Physics3DBackend::onConstructRigidbody(entt::registry& registry, const entt::entity entity) {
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

    void Physics3DBackend::onDestroyRigidbody(entt::registry& registry, const entt::entity entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        destroyBody(it->second, entity);
    }

    void Physics3DBackend::onConstructBoxCollider(entt::registry& registry, const entt::entity entity) {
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

    void Physics3DBackend::onDestroyBoxCollider(entt::registry& registry, const entt::entity entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        destroyBoxShape(it->second, entity);
    }

    void Physics3DBackend::onConstructSphereCollider(entt::registry& registry, const entt::entity entity) {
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

    void Physics3DBackend::onDestroySphereCollider(entt::registry& registry, const entt::entity entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        destroySphereShape(it->second, entity);
    }

    void Physics3DBackend::onConstructCapsuleCollider(entt::registry& registry, const entt::entity entity) {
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

    void Physics3DBackend::onDestroyCapsuleCollider(entt::registry& registry, const entt::entity entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        destroyCapsuleShape(it->second, entity);
    }

    void Physics3DBackend::onConstructCylinderCollider(entt::registry& registry, const entt::entity entity) {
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

    void Physics3DBackend::onDestroyCylinderCollider(entt::registry& registry, const entt::entity entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        destroyCylinderShape(it->second, entity);
    }

    void Physics3DBackend::onConstructConvexHullCollider(entt::registry& registry, const entt::entity entity) {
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

    void Physics3DBackend::onDestroyConvexHullCollider(entt::registry& registry, const entt::entity entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        destroyConvexHullShape(it->second, entity);
    }

    void Physics3DBackend::onConstructMeshCollider(entt::registry& registry, const entt::entity entity) {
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

    void Physics3DBackend::onDestroyMeshCollider(entt::registry& registry, const entt::entity entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        destroyMeshShape(it->second, entity);
    }

    void Physics3DBackend::onConstructJoint3D(entt::registry& registry, const entt::entity entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        createJoint3D(it->second, registry, entity);
    }

    void Physics3DBackend::onDestroyJoint3D(entt::registry& registry, const entt::entity entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        destroyJoint3D(it->second, entity);
    }

    void Physics3DBackend::processCollisionEvents(State& state, entt::registry& registry) {
        auto* world = GetPhysicsSystem()->getWorld3d();
        if (!world) {
            return;
        }

        DynamicArray<ContactEvent> raw_events{};
        world->takeContactEvents(raw_events);

        state.collision_events.clear();
        for (const auto& raw_event : raw_events) {
            const UInt32 entity_a = BodyToEntity(world, raw_event.body_a);
            const UInt32 entity_b = BodyToEntity(world, raw_event.body_b);
            if (entity_a == 0 || entity_b == 0) {
                continue;
            }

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
        return world ? static_cast<UInt32>(world->getBodyUserData(body)) : 0;
    }

    Bool Physics3DBackend::IsSensorEntity(entt::registry& registry, const UInt32 entity_key) {
        const entt::entity entity = static_cast<entt::entity>(entity_key);
        if (const auto* c = registry.try_get<BoxColliderComponent>(entity)) {
            if (c->is_sensor) return true;
        }
        if (const auto* c = registry.try_get<SphereColliderComponent>(entity)) {
            if (c->is_sensor) return true;
        }
        if (const auto* c = registry.try_get<CapsuleColliderComponent>(entity)) {
            if (c->is_sensor) return true;
        }
        if (const auto* c = registry.try_get<CylinderColliderComponent>(entity)) {
            if (c->is_sensor) return true;
        }
        if (const auto* c = registry.try_get<ConvexHullColliderComponent>(entity)) {
            if (c->is_sensor) return true;
        }
        if (const auto* c = registry.try_get<MeshColliderComponent>(entity)) {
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
