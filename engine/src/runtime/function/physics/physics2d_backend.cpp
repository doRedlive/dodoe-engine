// do@Redlive

#include "physics2d_backend.h"

#include "physics_layer_table.h"
#include "runtime/core/context/system_context.h"
#include "runtime/core/math/math.h"
#include "runtime/function/world/scene.h"

#include <cmath>
#include <cfloat>

namespace dodoe {

    namespace {

        DynamicArray<b2Vec2> ScalePoints(const DynamicArray<Vector2f>& points, const TransformComponent& transform, const Vector2f& offset) {
            DynamicArray<b2Vec2> scaled{};
            scaled.reserve(points.size());
            for (const auto& point : points) {
                scaled.push_back({
                    (offset.x + point.x) * transform.scale.x,
                    (offset.y + point.y) * transform.scale.y
                });
            }
            return scaled;
        }

        void FillPolygonShapeDef(b2ShapeDef& shape_def, Bool is_sensor, UInt32 layer, UInt32 mask,
                                 Float density, Float friction, Float restitution, UInt32 entity_key) {
            shape_def.density = density;
            shape_def.isSensor = is_sensor;
            shape_def.userData = reinterpret_cast<void*>(static_cast<uintptr_t>(entity_key));
            shape_def.filter.categoryBits = layer;
            shape_def.filter.maskBits = PhysicsLayerTable::Self().resolveMask(layer, mask);
            if (is_sensor) {
                shape_def.enableSensorEvents = true;
            } else {
                shape_def.enableContactEvents = true;
                shape_def.enableHitEvents = true;
            }
            shape_def.material.friction = friction;
            shape_def.material.restitution = restitution;
        }

    } // namespace

    void Physics2DBackend::attach(Registry& reg) {
        auto& state = getRegistryState(reg.raw());
        if (state.rb2d_construct) {
            return;
        }

        auto& raw_reg = reg.raw();
        state.scene_context = reg.scene_context;
        state.rb2d_construct = raw_reg.on_construct<Rigidbody2DComponent>().connect<&Physics2DBackend::onConstructRigidbody2d>(*this);
        state.rb2d_destroy = raw_reg.on_destroy<Rigidbody2DComponent>().connect<&Physics2DBackend::onDestroyRigidbody2d>(*this);
        state.box_construct = raw_reg.on_construct<BoxCollider2DComponent>().connect<&Physics2DBackend::onConstructBoxCollider2d>(*this);
        state.box_destroy = raw_reg.on_destroy<BoxCollider2DComponent>().connect<&Physics2DBackend::onDestroyBoxCollider2d>(*this);
        state.capsule_construct = raw_reg.on_construct<CapsuleCollider2DComponent>().connect<&Physics2DBackend::onConstructCapsuleCollider2d>(*this);
        state.capsule_destroy = raw_reg.on_destroy<CapsuleCollider2DComponent>().connect<&Physics2DBackend::onDestroyCapsuleCollider2d>(*this);
        state.circle_construct = raw_reg.on_construct<CircleCollider2DComponent>().connect<&Physics2DBackend::onConstructCircleCollider2d>(*this);
        state.circle_destroy = raw_reg.on_destroy<CircleCollider2DComponent>().connect<&Physics2DBackend::onDestroyCircleCollider2d>(*this);
        state.edge_construct = raw_reg.on_construct<EdgeCollider2DComponent>().connect<&Physics2DBackend::onConstructEdgeCollider2d>(*this);
        state.edge_destroy = raw_reg.on_destroy<EdgeCollider2DComponent>().connect<&Physics2DBackend::onDestroyEdgeCollider2d>(*this);
        state.polygon_construct = raw_reg.on_construct<PolygonCollider2DComponent>().connect<&Physics2DBackend::onConstructPolygonCollider2d>(*this);
        state.polygon_destroy = raw_reg.on_destroy<PolygonCollider2DComponent>().connect<&Physics2DBackend::onDestroyPolygonCollider2d>(*this);
        state.distance_joint_construct = raw_reg.on_construct<DistanceJoint2DComponent>().connect<&Physics2DBackend::onConstructDistanceJoint2d>(*this);
        state.distance_joint_destroy = raw_reg.on_destroy<DistanceJoint2DComponent>().connect<&Physics2DBackend::onDestroyDistanceJoint2d>(*this);
        state.fixed_joint_construct = raw_reg.on_construct<FixedJoint2DComponent>().connect<&Physics2DBackend::onConstructFixedJoint2d>(*this);
        state.fixed_joint_destroy = raw_reg.on_destroy<FixedJoint2DComponent>().connect<&Physics2DBackend::onDestroyFixedJoint2d>(*this);
        state.revolute_joint_construct = raw_reg.on_construct<RevoluteJoint2DComponent>().connect<&Physics2DBackend::onConstructRevoluteJoint2d>(*this);
        state.revolute_joint_destroy = raw_reg.on_destroy<RevoluteJoint2DComponent>().connect<&Physics2DBackend::onDestroyRevoluteJoint2d>(*this);
        state.slider_joint_construct = raw_reg.on_construct<SliderJoint2DComponent>().connect<&Physics2DBackend::onConstructSliderJoint2d>(*this);
        state.slider_joint_destroy = raw_reg.on_destroy<SliderJoint2DComponent>().connect<&Physics2DBackend::onDestroySliderJoint2d>(*this);
        state.wheel_joint_construct = raw_reg.on_construct<WheelJoint2DComponent>().connect<&Physics2DBackend::onConstructWheelJoint2d>(*this);
        state.wheel_joint_destroy = raw_reg.on_destroy<WheelJoint2DComponent>().connect<&Physics2DBackend::onDestroyWheelJoint2d>(*this);

        auto view = reg.view<Rigidbody2DComponent, TransformComponent>();
        for (auto entity : view) {
            const entt::entity handle = GetEntityHandle_Help(entity);
            const UInt32 key = static_cast<UInt32>(handle);
            if (state.body_umap.contains(key)) {
                continue;
            }
            if (!B2_IS_NON_NULL(createBody(state, raw_reg, handle))) {
                continue;
            }
            rebuildShapes(state, raw_reg, handle);
        }

        for (auto entity : raw_reg.view<DistanceJoint2DComponent>()) {
            createDistanceJoint(state, raw_reg, entity);
        }
        for (auto entity : raw_reg.view<FixedJoint2DComponent>()) {
            createFixedJoint(state, raw_reg, entity);
        }
        for (auto entity : raw_reg.view<RevoluteJoint2DComponent>()) {
            createRevoluteJoint(state, raw_reg, entity);
        }
        for (auto entity : raw_reg.view<SliderJoint2DComponent>()) {
            createSliderJoint(state, raw_reg, entity);
        }
        for (auto entity : raw_reg.view<WheelJoint2DComponent>()) {
            createWheelJoint(state, raw_reg, entity);
        }
    }

    void Physics2DBackend::detach(Registry& reg) {
        const auto it = m_registry_state_umap.find(&reg.raw());
        if (it == m_registry_state_umap.end()) {
            return;
        }

        for (auto& [_, joint_id] : it->second.distance_joint_umap) {
            if (B2_IS_NON_NULL(joint_id) && b2Joint_IsValid(joint_id)) {
                b2DestroyJoint(joint_id);
            }
        }
        for (auto& [_, joint_id] : it->second.fixed_joint_umap) {
            if (B2_IS_NON_NULL(joint_id) && b2Joint_IsValid(joint_id)) {
                b2DestroyJoint(joint_id);
            }
        }
        for (auto& [_, joint_id] : it->second.revolute_joint_umap) {
            if (B2_IS_NON_NULL(joint_id) && b2Joint_IsValid(joint_id)) {
                b2DestroyJoint(joint_id);
            }
        }
        for (auto& [_, joint_id] : it->second.slider_joint_umap) {
            if (B2_IS_NON_NULL(joint_id) && b2Joint_IsValid(joint_id)) {
                b2DestroyJoint(joint_id);
            }
        }
        for (auto& [_, joint_id] : it->second.wheel_joint_umap) {
            if (B2_IS_NON_NULL(joint_id) && b2Joint_IsValid(joint_id)) {
                b2DestroyJoint(joint_id);
            }
        }
        for (auto& [_, body_id] : it->second.body_umap) {
            if (B2_IS_NON_NULL(body_id)) {
                b2DestroyBody(body_id);
            }
        }
        it->second.rb2d_construct.release();
        it->second.rb2d_destroy.release();
        it->second.box_construct.release();
        it->second.box_destroy.release();
        it->second.capsule_construct.release();
        it->second.capsule_destroy.release();
        it->second.circle_construct.release();
        it->second.circle_destroy.release();
        it->second.edge_construct.release();
        it->second.edge_destroy.release();
        it->second.polygon_construct.release();
        it->second.polygon_destroy.release();
        it->second.distance_joint_construct.release();
        it->second.distance_joint_destroy.release();
        it->second.fixed_joint_construct.release();
        it->second.fixed_joint_destroy.release();
        it->second.revolute_joint_construct.release();
        it->second.revolute_joint_destroy.release();
        it->second.slider_joint_construct.release();
        it->second.slider_joint_destroy.release();
        it->second.wheel_joint_construct.release();
        it->second.wheel_joint_destroy.release();
        m_registry_state_umap.erase(it);
    }

    void Physics2DBackend::sync(Registry& reg) {
        auto& state = getRegistryState(reg.raw());
        updateRuntimeParams(state, reg.raw());
        updateJoints(state, reg.raw());
        applyRequests(state, reg.raw());

        syncTransform(state, reg.raw());
        processCollisionEvents(state, reg.raw());
    }

    b2BodyId Physics2DBackend::getBodyId(Registry& reg, const Entity& entity) const {
        const auto it = m_registry_state_umap.find(&reg.raw());
        if (it == m_registry_state_umap.end()) {
            return b2_nullBodyId;
        }

        const UInt32 key = static_cast<UInt32>(GetEntityHandle_Help(entity));
        if (auto body_it = it->second.body_umap.find(key); body_it != it->second.body_umap.end()) {
            return body_it->second;
        }
        return b2_nullBodyId;
    }

    Vector2f Physics2DBackend::getBodyPosition(Registry& reg, const Entity& entity) const {
        if (!entity.valid()) return {};
        const b2BodyId body_id = getBodyId(reg, entity);
        if (B2_IS_NON_NULL(body_id)) {
            const b2Vec2 p = b2Body_GetPosition(body_id);
            return { p.x, p.y };
        }
        const entt::entity ent = entity.handle();
        if (reg.raw().all_of<TransformComponent>(ent)) {
            const auto& tc = reg.raw().get<TransformComponent>(ent);
            return { tc.position.x, tc.position.y };
        }
        return {};
    }

    Vector2f Physics2DBackend::getBodyLinearVelocity(Registry& reg, const Entity& entity) const {
        if (!entity.valid()) return {};
        const b2BodyId body_id = getBodyId(reg, entity);
        if (!B2_IS_NON_NULL(body_id)) return {};
        const b2Vec2 v = b2Body_GetLinearVelocity(body_id);
        return { v.x, v.y };
    }

    void Physics2DBackend::moveBodyPosition(Registry& reg, const Entity& entity, const Vector2f& position) {
        if (!entity.valid()) return;
        const entt::entity ent = entity.handle();
        if (reg.raw().all_of<TransformComponent>(ent)) {
            auto& tc = reg.raw().get<TransformComponent>(ent);
            tc.position.x = position.x;
            tc.position.y = position.y;
        }
        const b2BodyId body_id = getBodyId(reg, entity);
        if (B2_IS_NON_NULL(body_id)) {
            const b2Rot rot = b2Body_GetRotation(body_id);
            b2Body_SetTransform(body_id, { position.x, position.y }, rot);
        }
    }

    void Physics2DBackend::takeCollisionEvents(Registry& reg, DynamicArray<Collision2DEvent>& out_events) {
        out_events.clear();
        const auto it = m_registry_state_umap.find(&reg.raw());
        if (it == m_registry_state_umap.end() || it->second.collision_events.empty()) {
            return;
        }
        out_events.swap(it->second.collision_events);
    }

    Physics2DBackend::State& Physics2DBackend::getRegistryState(entt::registry& registry) {
        return m_registry_state_umap[&registry];
    }

    void Physics2DBackend::onConstructRigidbody2d(entt::registry& registry, const entt::entity entity) {
        auto& state = getRegistryState(registry);
        const UInt32 key = static_cast<UInt32>(entity);
        if (state.body_umap.contains(key)) {
            return;
        }
        if (!registry.all_of<TransformComponent>(entity)) {
            return;
        }
        if (!B2_IS_NON_NULL(createBody(state, registry, entity))) {
            return;
        }
        rebuildShapes(state, registry, entity);
    }

    void Physics2DBackend::onDestroyRigidbody2d(entt::registry& registry, const entt::entity entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        destroyBody(it->second, entity);
    }

    void Physics2DBackend::onConstructBoxCollider2d(entt::registry& registry, const entt::entity entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        const UInt32 key = static_cast<UInt32>(entity);
        auto& state = it->second;
        if (!state.body_umap.contains(key) || state.box_shape_umap.contains(key)) {
            return;
        }
        createBoxShape(state, registry, entity);
    }

    void Physics2DBackend::onDestroyBoxCollider2d(entt::registry& registry, const entt::entity entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        destroyBoxShape(it->second, entity);
    }

    void Physics2DBackend::onConstructCircleCollider2d(entt::registry& registry, const entt::entity entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        const UInt32 key = static_cast<UInt32>(entity);
        auto& state = it->second;
        if (!state.body_umap.contains(key) || state.circle_shape_umap.contains(key)) {
            return;
        }
        createCircleShape(state, registry, entity);
    }

    void Physics2DBackend::onDestroyCircleCollider2d(entt::registry& registry, const entt::entity entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        destroyCircleShape(it->second, entity);
    }

    void Physics2DBackend::onConstructCapsuleCollider2d(entt::registry& registry, const entt::entity entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        const UInt32 key = static_cast<UInt32>(entity);
        auto& state = it->second;
        if (!state.body_umap.contains(key) || state.capsule_shape_umap.contains(key)) {
            return;
        }
        createCapsuleShape(state, registry, entity);
    }

    void Physics2DBackend::onDestroyCapsuleCollider2d(entt::registry& registry, const entt::entity entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        destroyCapsuleShape(it->second, entity);
    }

    void Physics2DBackend::onConstructEdgeCollider2d(entt::registry& registry, const entt::entity entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        const UInt32 key = static_cast<UInt32>(entity);
        auto& state = it->second;
        if (!state.body_umap.contains(key) || state.edge_shape_umap.contains(key) || state.edge_chain_umap.contains(key)) {
            return;
        }
        createEdgeShape(state, registry, entity);
    }

    void Physics2DBackend::onDestroyEdgeCollider2d(entt::registry& registry, const entt::entity entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        destroyEdgeShape(it->second, entity);
    }

    void Physics2DBackend::onConstructPolygonCollider2d(entt::registry& registry, const entt::entity entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        const UInt32 key = static_cast<UInt32>(entity);
        auto& state = it->second;
        if (!state.body_umap.contains(key) || state.polygon_shape_umap.contains(key)) {
            return;
        }
        createPolygonShape(state, registry, entity);
    }

    void Physics2DBackend::onDestroyPolygonCollider2d(entt::registry& registry, const entt::entity entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        destroyPolygonShape(it->second, entity);
    }

    void Physics2DBackend::onConstructDistanceJoint2d(entt::registry& registry, const entt::entity entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        const UInt32 key = static_cast<UInt32>(entity);
        auto& state = it->second;
        if (state.distance_joint_umap.contains(key)) {
            return;
        }
        createDistanceJoint(state, registry, entity);
    }

    void Physics2DBackend::onDestroyDistanceJoint2d(entt::registry& registry, const entt::entity entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        destroyDistanceJoint(it->second, entity);
    }

    void Physics2DBackend::onConstructFixedJoint2d(entt::registry& registry, const entt::entity entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        const UInt32 key = static_cast<UInt32>(entity);
        auto& state = it->second;
        if (state.fixed_joint_umap.contains(key)) {
            return;
        }
        createFixedJoint(state, registry, entity);
    }

    void Physics2DBackend::onDestroyFixedJoint2d(entt::registry& registry, const entt::entity entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        destroyFixedJoint(it->second, entity);
    }

    void Physics2DBackend::onConstructSliderJoint2d(entt::registry& registry, const entt::entity entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        const UInt32 key = static_cast<UInt32>(entity);
        auto& state = it->second;
        if (state.slider_joint_umap.contains(key)) {
            return;
        }
        createSliderJoint(state, registry, entity);
    }

    void Physics2DBackend::onDestroySliderJoint2d(entt::registry& registry, const entt::entity entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        destroySliderJoint(it->second, entity);
    }

    void Physics2DBackend::onConstructWheelJoint2d(entt::registry& registry, const entt::entity entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        const UInt32 key = static_cast<UInt32>(entity);
        auto& state = it->second;
        if (state.wheel_joint_umap.contains(key)) {
            return;
        }
        createWheelJoint(state, registry, entity);
    }

    void Physics2DBackend::onDestroyWheelJoint2d(entt::registry& registry, const entt::entity entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        destroyWheelJoint(it->second, entity);
    }

    void Physics2DBackend::onConstructRevoluteJoint2d(entt::registry& registry, const entt::entity entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        const UInt32 key = static_cast<UInt32>(entity);
        auto& state = it->second;
        if (state.revolute_joint_umap.contains(key)) {
            return;
        }
        createRevoluteJoint(state, registry, entity);
    }

    void Physics2DBackend::onDestroyRevoluteJoint2d(entt::registry& registry, const entt::entity entity) {
        const auto it = m_registry_state_umap.find(&registry);
        if (it == m_registry_state_umap.end()) {
            return;
        }
        destroyRevoluteJoint(it->second, entity);
    }

    b2BodyId Physics2DBackend::createBody(State& state, entt::registry& registry, const entt::entity entity) {
        const auto* world_2d = GetPhysicsSystem()->getWorld2d();
        if (!world_2d) {
            return b2_nullBodyId;
        }

        auto& transform = registry.get<TransformComponent>(entity);
        auto& rb2d = registry.get<Rigidbody2DComponent>(entity);

        b2BodyDef body_def = b2DefaultBodyDef();
        body_def.type = RigidbodyTypeToBox2dType(rb2d.type);
        body_def.position = { transform.position.x, transform.position.y };
        body_def.rotation = b2MakeRot(Math::Radians(transform.rotation.z));
        body_def.gravityScale = rb2d.gravity_scale;

        b2BodyId body_id = b2CreateBody(world_2d->getWorldId(), &body_def);
        if (!B2_IS_NON_NULL(body_id)) {
            DO_ERROR("Created b2body failed!");
            return b2_nullBodyId;
        }

        b2Body_SetFixedRotation(body_id, rb2d.fixed_rotation);
        b2Body_SetLinearDamping(body_id, rb2d.linear_drag);
        b2Body_SetAngularDamping(body_id, rb2d.angular_drag);

        const UInt32 key = static_cast<UInt32>(entity);
        state.body_umap[key] = body_id;
        state.scale_umap[key] = { transform.scale.x, transform.scale.y };
        state.last_transform_umap[key] = { transform.position, transform.rotation };
        state.body_snapshot_umap[key] = { rb2d.type, rb2d.gravity_scale, rb2d.linear_drag, rb2d.angular_drag, rb2d.fixed_rotation };
        return body_id;
    }

    void Physics2DBackend::destroyBody(State& state, const entt::entity entity) {
        const UInt32 key = static_cast<UInt32>(entity);
        const auto body_it = state.body_umap.find(key);
        if (body_it != state.body_umap.end()) {
            const auto destroy_joints_of = [&body_it](auto& umap) {
                for (auto it = umap.begin(); it != umap.end();) {
                    const b2JointId joint_id = it->second;
                    if (B2_IS_NON_NULL(joint_id) && b2Joint_IsValid(joint_id)
                        && (B2_ID_EQUALS(b2Joint_GetBodyA(joint_id), body_it->second)
                            || B2_ID_EQUALS(b2Joint_GetBodyB(joint_id), body_it->second))) {
                        b2DestroyJoint(joint_id);
                        it = umap.erase(it);
                    } else {
                        ++it;
                    }
                }
            };
            destroy_joints_of(state.distance_joint_umap);
            destroy_joints_of(state.fixed_joint_umap);
            destroy_joints_of(state.revolute_joint_umap);
            destroy_joints_of(state.slider_joint_umap);
            destroy_joints_of(state.wheel_joint_umap);
            b2DestroyBody(body_it->second);
            state.body_umap.erase(body_it);
        }
        state.distance_joint_snapshot_umap.erase(key);
        state.fixed_joint_snapshot_umap.erase(key);
        state.revolute_joint_snapshot_umap.erase(key);
        state.slider_joint_snapshot_umap.erase(key);
        state.wheel_joint_snapshot_umap.erase(key);
        state.box_shape_umap.erase(key);
        state.capsule_shape_umap.erase(key);
        state.circle_shape_umap.erase(key);
        state.edge_shape_umap.erase(key);
        state.edge_chain_umap.erase(key);
        state.polygon_shape_umap.erase(key);
        state.scale_umap.erase(key);
        state.last_transform_umap.erase(key);
        state.body_snapshot_umap.erase(key);
        state.box_snapshot_umap.erase(key);
        state.capsule_snapshot_umap.erase(key);
        state.circle_snapshot_umap.erase(key);
        state.edge_snapshot_umap.erase(key);
        state.polygon_snapshot_umap.erase(key);
    }

    void Physics2DBackend::destroyBoxShape(State& state, const entt::entity entity) {
        const UInt32 key = static_cast<UInt32>(entity);
        if (auto it = state.box_shape_umap.find(key); it != state.box_shape_umap.end()) {
            if (B2_IS_NON_NULL(it->second)) {
                b2DestroyShape(it->second, true);
            }
            state.box_shape_umap.erase(it);
        }
    }

    void Physics2DBackend::destroyCircleShape(State& state, const entt::entity entity) {
        const UInt32 key = static_cast<UInt32>(entity);
        if (auto it = state.circle_shape_umap.find(key); it != state.circle_shape_umap.end()) {
            if (B2_IS_NON_NULL(it->second)) {
                b2DestroyShape(it->second, true);
            }
            state.circle_shape_umap.erase(it);
        }
    }

    void Physics2DBackend::destroyCapsuleShape(State& state, const entt::entity entity) {
        const UInt32 key = static_cast<UInt32>(entity);
        if (auto it = state.capsule_shape_umap.find(key); it != state.capsule_shape_umap.end()) {
            if (B2_IS_NON_NULL(it->second)) {
                b2DestroyShape(it->second, true);
            }
            state.capsule_shape_umap.erase(it);
        }
    }

    void Physics2DBackend::destroyEdgeShape(State& state, const entt::entity entity) {
        const UInt32 key = static_cast<UInt32>(entity);
        if (auto it = state.edge_chain_umap.find(key); it != state.edge_chain_umap.end()) {
            if (B2_IS_NON_NULL(it->second)) {
                b2DestroyChain(it->second);
            }
            state.edge_chain_umap.erase(it);
            state.edge_shape_umap.erase(key);
            return;
        }
        if (auto it = state.edge_shape_umap.find(key); it != state.edge_shape_umap.end()) {
            if (B2_IS_NON_NULL(it->second)) {
                b2DestroyShape(it->second, true);
            }
            state.edge_shape_umap.erase(it);
        }
    }

    void Physics2DBackend::destroyPolygonShape(State& state, const entt::entity entity) {
        const UInt32 key = static_cast<UInt32>(entity);
        if (auto it = state.polygon_shape_umap.find(key); it != state.polygon_shape_umap.end()) {
            if (B2_IS_NON_NULL(it->second)) {
                b2DestroyShape(it->second, true);
            }
            state.polygon_shape_umap.erase(it);
        }
    }

    void Physics2DBackend::destroyShapes(State& state, const entt::entity entity) {
        destroyBoxShape(state, entity);
        destroyCapsuleShape(state, entity);
        destroyCircleShape(state, entity);
        destroyEdgeShape(state, entity);
        destroyPolygonShape(state, entity);
    }

    void Physics2DBackend::createBoxShape(State& state, entt::registry& registry, const entt::entity entity) {
        const UInt32 key = static_cast<UInt32>(entity);
        const auto body_it = state.body_umap.find(key);
        if (body_it == state.body_umap.end()) {
            return;
        }

        auto& transform = registry.get<TransformComponent>(entity);
        auto& bc2d = registry.get<BoxCollider2DComponent>(entity);

        const Float half_width = std::abs(bc2d.size.x * transform.scale.x) * 0.5f;
        const Float half_height = std::abs(bc2d.size.y * transform.scale.y) * 0.5f;
        if (half_width <= FLT_EPSILON || half_height <= FLT_EPSILON) {
            return;
        }

        b2ShapeDef shape_def = b2DefaultShapeDef();
        FillPolygonShapeDef(shape_def, bc2d.is_sensor, bc2d.layer, bc2d.mask,
                            bc2d.density, bc2d.friction, bc2d.restitution, key);

        b2Polygon box = b2MakeOffsetBox(half_width, half_height,
            { bc2d.offset.x * transform.scale.x, bc2d.offset.y * transform.scale.y }, b2Rot_identity);
        b2ShapeId shape_id = b2CreatePolygonShape(body_it->second, &shape_def, &box);
        if (B2_IS_NON_NULL(shape_id)) {
            state.box_shape_umap[key] = shape_id;
        }
        state.box_snapshot_umap[key] = { bc2d.offset, bc2d.size, bc2d.density, bc2d.friction, bc2d.restitution, bc2d.is_sensor, bc2d.layer, bc2d.mask };
    }

    void Physics2DBackend::createCapsuleShape(State& state, entt::registry& registry, const entt::entity entity) {
        const UInt32 key = static_cast<UInt32>(entity);
        const auto body_it = state.body_umap.find(key);
        if (body_it == state.body_umap.end()) {
            return;
        }

        auto& transform = registry.get<TransformComponent>(entity);
        auto& cc2d = registry.get<CapsuleCollider2DComponent>(entity);

        const Float half_width = std::abs(cc2d.size.x * transform.scale.x) * 0.5f;
        const Float half_height = std::abs(cc2d.size.y * transform.scale.y) * 0.5f;
        if (half_width <= FLT_EPSILON || half_height <= FLT_EPSILON) {
            return;
        }
        const Float radius = std::min(std::abs(cc2d.radius) * transform.scale.x, std::min(half_width, half_height));

        b2ShapeDef shape_def = b2DefaultShapeDef();
        FillPolygonShapeDef(shape_def, cc2d.is_sensor, cc2d.layer, cc2d.mask,
                            cc2d.density, cc2d.friction, cc2d.restitution, key);

        const b2Vec2 center = { cc2d.offset.x * transform.scale.x, cc2d.offset.y * transform.scale.y };
        b2Polygon capsule = b2MakeOffsetRoundedBox(half_width, half_height, center, b2Rot_identity, radius);
        b2ShapeId shape_id = b2CreatePolygonShape(body_it->second, &shape_def, &capsule);
        if (B2_IS_NON_NULL(shape_id)) {
            state.capsule_shape_umap[key] = shape_id;
        }
        state.capsule_snapshot_umap[key] = { cc2d.offset, cc2d.size, cc2d.radius, cc2d.density, cc2d.friction, cc2d.restitution, cc2d.is_sensor, cc2d.layer, cc2d.mask };
    }

    void Physics2DBackend::createCircleShape(State& state, entt::registry& registry, const entt::entity entity) {
        const UInt32 key = static_cast<UInt32>(entity);
        const auto body_it = state.body_umap.find(key);
        if (body_it == state.body_umap.end()) {
            return;
        }

        auto& transform = registry.get<TransformComponent>(entity);
        auto& cc2d = registry.get<CircleCollider2DComponent>(entity);

        const Float radius = std::abs(cc2d.radius * transform.scale.x);
        if (radius <= FLT_EPSILON) {
            return;
        }

        b2ShapeDef shape_def = b2DefaultShapeDef();
        FillPolygonShapeDef(shape_def, cc2d.is_sensor, cc2d.layer, cc2d.mask,
                            cc2d.density, cc2d.friction, cc2d.restitution, key);

        const b2Circle circle{ { cc2d.offset.x, cc2d.offset.y }, radius };
        b2ShapeId shape_id = b2CreateCircleShape(body_it->second, &shape_def, &circle);
        if (B2_IS_NON_NULL(shape_id)) {
            state.circle_shape_umap[key] = shape_id;
        }
        state.circle_snapshot_umap[key] = { cc2d.offset, cc2d.radius, cc2d.density, cc2d.friction, cc2d.restitution, cc2d.is_sensor, cc2d.layer, cc2d.mask };
    }

    void Physics2DBackend::createEdgeShape(State& state, entt::registry& registry, const entt::entity entity) {
        const UInt32 key = static_cast<UInt32>(entity);
        const auto body_it = state.body_umap.find(key);
        if (body_it == state.body_umap.end()) {
            return;
        }

        auto& transform = registry.get<TransformComponent>(entity);
        auto& ec2d = registry.get<EdgeCollider2DComponent>(entity);
        if (ec2d.points.size() < 2) {
            return;
        }

        const DynamicArray<b2Vec2> scaled = ScalePoints(ec2d.points, transform, ec2d.offset);

        b2ShapeDef shape_def = b2DefaultShapeDef();
        FillPolygonShapeDef(shape_def, ec2d.is_sensor, ec2d.layer, ec2d.mask, 0.0f, ec2d.friction, ec2d.restitution, key);

        // box2d v3：单段用 b2CreateSegmentShape，完整链(>=4 点)用 b2CreateChain
        if (scaled.size() >= 4) {
            b2ChainDef chain_def = b2DefaultChainDef();
            chain_def.points = scaled.data();
            chain_def.count = static_cast<Int>(scaled.size());
            chain_def.userData = shape_def.userData;
            chain_def.filter = shape_def.filter;
            const b2SurfaceMaterial material{
                .friction = ec2d.friction,
                .restitution = ec2d.restitution
            };
            chain_def.materials = &material;
            chain_def.materialCount = 1;
            const b2ChainId chain_id = b2CreateChain(body_it->second, &chain_def);
            if (B2_IS_NON_NULL(chain_id)) {
                state.edge_chain_umap[key] = chain_id;
                b2ShapeId segment_ids[64]{};
                const Int segment_count = b2Chain_GetSegments(chain_id, segment_ids, 64);
                for (Int s = 0; s < segment_count; ++s) {
                    b2Shape_SetUserData(segment_ids[s], shape_def.userData);
                }
            }
        } else {
            for (Size_t i = 0; i + 1 < scaled.size(); ++i) {
                const b2Segment segment{ scaled[i], scaled[i + 1] };
                const b2ShapeId segment_id = b2CreateSegmentShape(body_it->second, &shape_def, &segment);
                if (B2_IS_NON_NULL(segment_id) && i == 0) {
                    state.edge_shape_umap[key] = segment_id;
                }
            }
        }
        state.edge_snapshot_umap[key] = { ec2d.offset, ec2d.points, ec2d.friction, ec2d.restitution, ec2d.is_sensor, ec2d.layer, ec2d.mask };
    }

    void Physics2DBackend::createPolygonShape(State& state, entt::registry& registry, const entt::entity entity) {
        const UInt32 key = static_cast<UInt32>(entity);
        const auto body_it = state.body_umap.find(key);
        if (body_it == state.body_umap.end()) {
            return;
        }

        auto& transform = registry.get<TransformComponent>(entity);
        auto& pc2d = registry.get<PolygonCollider2DComponent>(entity);
        if (pc2d.points.size() < 3) {
            return;
        }

        const DynamicArray<b2Vec2> scaled = ScalePoints(pc2d.points, transform, pc2d.offset);

        const b2Hull hull = b2ComputeHull(scaled.data(), static_cast<Int>(scaled.size()));
        if (!b2ValidateHull(&hull)) {
            DO_ERROR("PolygonCollider2D: degenerate polygon on entity {}", key);
            return;
        }

        b2ShapeDef shape_def = b2DefaultShapeDef();
        FillPolygonShapeDef(shape_def, pc2d.is_sensor, pc2d.layer, pc2d.mask,
                            pc2d.density, pc2d.friction, pc2d.restitution, key);

        const b2Polygon polygon = b2MakeOffsetPolygon(&hull,
            { pc2d.offset.x * transform.scale.x, pc2d.offset.y * transform.scale.y }, b2Rot_identity);
        b2ShapeId shape_id = b2CreatePolygonShape(body_it->second, &shape_def, &polygon);
        if (B2_IS_NON_NULL(shape_id)) {
            state.polygon_shape_umap[key] = shape_id;
        }
        state.polygon_snapshot_umap[key] = { pc2d.offset, pc2d.points, pc2d.density, pc2d.friction, pc2d.restitution, pc2d.is_sensor, pc2d.layer, pc2d.mask };
    }

    void Physics2DBackend::rebuildShapes(State& state, entt::registry& registry, const entt::entity entity) {
        destroyShapes(state, entity);
        if (registry.all_of<BoxCollider2DComponent>(entity)) {
            createBoxShape(state, registry, entity);
        }
        if (registry.all_of<CapsuleCollider2DComponent>(entity)) {
            createCapsuleShape(state, registry, entity);
        }
        if (registry.all_of<CircleCollider2DComponent>(entity)) {
            createCircleShape(state, registry, entity);
        }
        if (registry.all_of<EdgeCollider2DComponent>(entity)) {
            createEdgeShape(state, registry, entity);
        }
        if (registry.all_of<PolygonCollider2DComponent>(entity)) {
            createPolygonShape(state, registry, entity);
        }
    }

    void Physics2DBackend::updateRuntimeParams(State& state, entt::registry& registry) {
        for (auto entity : registry.view<Rigidbody2DComponent>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            const auto body_it = state.body_umap.find(key);
            if (body_it == state.body_umap.end()) {
                continue;
            }

            auto& rb2d = registry.get<Rigidbody2DComponent>(entity);

            const Bool hierarchy_active = Entity::activeInHierarchy(registry, entity);
            if (b2Body_IsEnabled(body_it->second) != hierarchy_active) {
                if (hierarchy_active) {
                    b2Body_Enable(body_it->second);
                } else {
                    b2Body_Disable(body_it->second);
                }
            }

            const Body2dSnapshot snapshot{ rb2d.type, rb2d.gravity_scale, rb2d.linear_drag, rb2d.angular_drag, rb2d.fixed_rotation };
            const auto snap_it = state.body_snapshot_umap.find(key);
            if (snap_it != state.body_snapshot_umap.end() && snap_it->second == snapshot) {
                continue;
            }

            const b2BodyType body_type = RigidbodyTypeToBox2dType(rb2d.type);
            if (b2Body_GetType(body_it->second) != body_type) {
                b2Body_SetType(body_it->second, body_type);
            }
            b2Body_SetGravityScale(body_it->second, rb2d.gravity_scale);
            b2Body_SetLinearDamping(body_it->second, rb2d.linear_drag);
            b2Body_SetAngularDamping(body_it->second, rb2d.angular_drag);
            b2Body_SetFixedRotation(body_it->second, rb2d.fixed_rotation);
            state.body_snapshot_umap[key] = snapshot;
        }

        for (auto entity : registry.view<BoxCollider2DComponent>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            if (!state.body_umap.contains(key)) {
                continue;
            }

            auto& bc2d = registry.get<BoxCollider2DComponent>(entity);
            const BoxShape2dSnapshot snapshot{
                bc2d.offset, bc2d.size, bc2d.density, bc2d.friction,
                bc2d.restitution, bc2d.is_sensor, bc2d.layer, bc2d.mask
            };
            const auto snap_it = state.box_snapshot_umap.find(key);
            if (snap_it != state.box_snapshot_umap.end() && snap_it->second == snapshot) {
                continue;
            }

            destroyBoxShape(state, entity);
            createBoxShape(state, registry, entity);
        }

        for (auto entity : registry.view<CircleCollider2DComponent>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            if (!state.body_umap.contains(key)) {
                continue;
            }

            auto& cc2d = registry.get<CircleCollider2DComponent>(entity);
            const CircleShape2dSnapshot snapshot{
                cc2d.offset, cc2d.radius, cc2d.density, cc2d.friction,
                cc2d.restitution, cc2d.is_sensor, cc2d.layer, cc2d.mask
            };
            const auto snap_it = state.circle_snapshot_umap.find(key);
            if (snap_it != state.circle_snapshot_umap.end() && snap_it->second == snapshot) {
                continue;
            }

            destroyCircleShape(state, entity);
            createCircleShape(state, registry, entity);
            state.circle_snapshot_umap[key] = snapshot;
        }

        for (auto entity : registry.view<CapsuleCollider2DComponent>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            if (!state.body_umap.contains(key)) {
                continue;
            }

            auto& cap2d = registry.get<CapsuleCollider2DComponent>(entity);
            const CapsuleShape2dSnapshot snapshot{
                cap2d.offset, cap2d.size, cap2d.radius, cap2d.density, cap2d.friction,
                cap2d.restitution, cap2d.is_sensor, cap2d.layer, cap2d.mask
            };
            const auto snap_it = state.capsule_snapshot_umap.find(key);
            if (snap_it != state.capsule_snapshot_umap.end() && snap_it->second == snapshot) {
                continue;
            }

            destroyCapsuleShape(state, entity);
            createCapsuleShape(state, registry, entity);
            state.capsule_snapshot_umap[key] = snapshot;
        }

        for (auto entity : registry.view<EdgeCollider2DComponent>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            if (!state.body_umap.contains(key)) {
                continue;
            }

            auto& ec2d = registry.get<EdgeCollider2DComponent>(entity);
            const EdgeShape2dSnapshot snapshot{
                ec2d.offset, ec2d.points, ec2d.friction, ec2d.restitution, ec2d.is_sensor, ec2d.layer, ec2d.mask
            };
            const auto snap_it = state.edge_snapshot_umap.find(key);
            if (snap_it != state.edge_snapshot_umap.end() && snap_it->second == snapshot) {
                continue;
            }

            destroyEdgeShape(state, entity);
            createEdgeShape(state, registry, entity);
            state.edge_snapshot_umap[key] = snapshot;
        }

        for (auto entity : registry.view<PolygonCollider2DComponent>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            if (!state.body_umap.contains(key)) {
                continue;
            }

            auto& pc2d = registry.get<PolygonCollider2DComponent>(entity);
            const PolygonShape2dSnapshot snapshot{
                pc2d.offset, pc2d.points, pc2d.density, pc2d.friction,
                pc2d.restitution, pc2d.is_sensor, pc2d.layer, pc2d.mask
            };
            const auto snap_it = state.polygon_snapshot_umap.find(key);
            if (snap_it != state.polygon_snapshot_umap.end() && snap_it->second == snapshot) {
                continue;
            }

            destroyPolygonShape(state, entity);
            createPolygonShape(state, registry, entity);
            state.polygon_snapshot_umap[key] = snapshot;
        }
    }

    b2BodyType Physics2DBackend::RigidbodyTypeToBox2dType(const Rigidbody2DComponent::BodyType type) {
        switch (type) {
            case Rigidbody2DComponent::BodyType::Static: return b2_staticBody;
            case Rigidbody2DComponent::BodyType::Dynamic: return b2_dynamicBody;
            case Rigidbody2DComponent::BodyType::Kinematic: return b2_kinematicBody;
            default: return b2_staticBody;
        }
    }

} // dodoe
