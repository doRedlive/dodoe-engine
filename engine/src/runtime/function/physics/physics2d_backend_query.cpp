// do@Redlive

#include "physics2d_backend.h"

#include "physics_layer_table.h"
#include "runtime/core/context/system_context.h"
#include "runtime/core/math/math.h"
#include "runtime/function/world/scene.h"

#include <cmath>
#include <limits>

namespace dodoe {

    namespace {

        struct ColliderFilter2D {
            UInt32 layer{ 1 };
            UInt32 mask{ 0xFFFFFFFFu };
        };

        ColliderFilter2D ReadColliderFilter2D(const entt::registry& registry, const entt::entity entity) {
            ColliderFilter2D filter{};
            if (const auto* c = registry.try_get<BoxCollider2DComponent>(entity)) {
                filter.layer = c->layer; filter.mask = c->mask;
            } else if (const auto* c = registry.try_get<CapsuleCollider2DComponent>(entity)) {
                filter.layer = c->layer; filter.mask = c->mask;
            } else if (const auto* c = registry.try_get<CircleCollider2DComponent>(entity)) {
                filter.layer = c->layer; filter.mask = c->mask;
            } else if (const auto* c = registry.try_get<EdgeCollider2DComponent>(entity)) {
                filter.layer = c->layer; filter.mask = c->mask;
            } else if (const auto* c = registry.try_get<PolygonCollider2DComponent>(entity)) {
                filter.layer = c->layer; filter.mask = c->mask;
            }
            filter.mask = PhysicsLayerTable::Self().resolveMask(filter.layer, filter.mask);
            return filter;
        }

        Bool PassesQueryFilter(const UInt32 entity, const entt::registry& registry, const Query2DFilter& filter) {
            if (entity == filter.exclude_entity) {
                return false;
            }
            const ColliderFilter2D collider = ReadColliderFilter2D(registry, static_cast<entt::entity>(entity));
            return (collider.layer & filter.mask) != 0 && (filter.layer & collider.mask) != 0;
        }

        UInt32 ShapeIdToEntity(const b2ShapeId shape_id) {
            if (!b2Shape_IsValid(shape_id)) {
                return 0;
            }
            return static_cast<UInt32>(reinterpret_cast<uintptr_t>(b2Shape_GetUserData(shape_id)));
        }

        void AppendCastHits(const DynamicArray<Raycast2DHit>& raw_hits, Registry& reg, const Query2DFilter& filter,
                            DynamicArray<RaycastHit2D>& out_hits) {
            auto& raw_reg = reg.raw();
            for (const Raycast2DHit& raw_hit : raw_hits) {
                const UInt32 entity = ShapeIdToEntity(raw_hit.shape);
                if (entity == 0 || !PassesQueryFilter(entity, raw_reg, filter)) {
                    continue;
                }
                RaycastHit2D hit;
                hit.entity = entity;
                hit.point = raw_hit.point;
                hit.normal = raw_hit.normal;
                hit.fraction = raw_hit.fraction;
                out_hits.push_back(hit);
            }
        }

    } // namespace

    void Physics2DBackend::raycast(Registry& reg, const Vector2f& origin, const Vector2f& direction, const Float max_distance,
                                   const Query2DFilter& filter, DynamicArray<RaycastHit2D>& out_hits) const {
        out_hits.clear();
        const auto* world_2d = GetPhysicsSystem()->getWorld2d();
        if (!world_2d) return;

        DynamicArray<Raycast2DHit> raw_hits{};
        world_2d->raycast(origin, direction, max_distance, filter, raw_hits);
        AppendCastHits(raw_hits, reg, filter, out_hits);
    }

    void Physics2DBackend::overlapAABB(Registry& reg, const Vector2f& center, const Vector2f& half_size,
                                       const Query2DFilter& filter, DynamicArray<UInt32>& out_entities) const {
        out_entities.clear();
        const auto* world_2d = GetPhysicsSystem()->getWorld2d();
        if (!world_2d) return;

        DynamicArray<b2ShapeId> raw_shapes{};
        world_2d->overlapAABB(center, half_size, filter, raw_shapes);

        auto& raw_reg = reg.raw();
        for (const auto& shape : raw_shapes) {
            const UInt32 entity = ShapeToEntity(shape);
            if (entity == 0 || !PassesQueryFilter(entity, raw_reg, filter)) continue;
            out_entities.push_back(entity);
        }
    }

    void Physics2DBackend::boxCast(Registry& reg, const Vector2f& center, const Vector2f& half_size, const Float angle,
                                   const Vector2f& direction, const Float max_distance,
                                   const Query2DFilter& filter, DynamicArray<RaycastHit2D>& out_hits) const {
        out_hits.clear();
        const auto* world_2d = GetPhysicsSystem()->getWorld2d();
        if (!world_2d) return;

        const b2Vec2 box_points[4] = {
            { -half_size.x, -half_size.y }, { half_size.x, -half_size.y },
            { half_size.x, half_size.y }, { -half_size.x, half_size.y }
        };
        const b2ShapeProxy proxy = b2MakeOffsetProxy(box_points, 4, 0.0f, { center.x, center.y }, b2MakeRot(angle));
        DynamicArray<Raycast2DHit> raw_hits{};
        world_2d->shapeCast(proxy, direction, max_distance, filter, raw_hits);
        AppendCastHits(raw_hits, reg, filter, out_hits);
    }

    void Physics2DBackend::circleCast(Registry& reg, const Vector2f& center, const Float radius,
                                      const Vector2f& direction, const Float max_distance,
                                      const Query2DFilter& filter, DynamicArray<RaycastHit2D>& out_hits) const {
        out_hits.clear();
        const auto* world_2d = GetPhysicsSystem()->getWorld2d();
        if (!world_2d || radius <= 0.0f) return;

        const b2Vec2 point{ center.x, center.y };
        const b2ShapeProxy proxy = b2MakeProxy(&point, 1, radius);
        DynamicArray<Raycast2DHit> raw_hits{};
        world_2d->shapeCast(proxy, direction, max_distance, filter, raw_hits);
        AppendCastHits(raw_hits, reg, filter, out_hits);
    }

    void Physics2DBackend::capsuleCast(Registry& reg, const Vector2f& p1, const Vector2f& p2, const Float radius,
                                       const Vector2f& direction, const Float max_distance,
                                       const Query2DFilter& filter, DynamicArray<RaycastHit2D>& out_hits) const {
        out_hits.clear();
        const auto* world_2d = GetPhysicsSystem()->getWorld2d();
        if (!world_2d || radius <= 0.0f) return;

        const b2Vec2 points[2] = { { p1.x, p1.y }, { p2.x, p2.y } };
        const b2ShapeProxy proxy = b2MakeProxy(points, 2, radius);
        DynamicArray<Raycast2DHit> raw_hits{};
        world_2d->shapeCast(proxy, direction, max_distance, filter, raw_hits);
        AppendCastHits(raw_hits, reg, filter, out_hits);
    }

    void Physics2DBackend::ignoreCollision(Registry& reg, const Entity& a, const Entity& b, const Bool ignore) {
        if (!a.valid() || !b.valid()) return;
        auto* world_2d = GetPhysicsSystem()->getWorld2d();
        if (!world_2d) return;
        const UInt32 key_a = static_cast<UInt32>(GetEntityHandle_Help(a));
        const UInt32 key_b = static_cast<UInt32>(GetEntityHandle_Help(b));
        world_2d->setCollisionIgnored(key_a, key_b, ignore);
    }

    void Physics2DBackend::getColliderContacts(Registry& reg, const Entity& entity, DynamicArray<UInt32>& out_entities) const {
        out_entities.clear();
        if (!entity.valid()) return;
        b2BodyId body = getBodyId(reg, entity);
        if (!B2_IS_NON_NULL(body)) return;

        UnorderedSet<UInt32> uniq{};
        b2ShapeId shapes[8]{};
        const Int shape_count = b2Body_GetShapes(body, shapes, 8);
        b2ContactData contacts[64]{};
        for (Int s = 0; s < shape_count; ++s) {
            const Int count = b2Shape_GetContactData(shapes[s], contacts, 64);
            const UInt32 self_key = ShapeToEntity(shapes[s]);
            for (Int i = 0; i < count; ++i) {
                const UInt32 ea = ShapeToEntity(contacts[i].shapeIdA);
                const UInt32 eb = ShapeToEntity(contacts[i].shapeIdB);
                if (ea && ea != self_key) uniq.insert(ea);
                if (eb && eb != self_key) uniq.insert(eb);
            }
        }
        out_entities.reserve(uniq.size());
        for (UInt32 e : uniq) out_entities.push_back(e);
    }

    Bool Physics2DBackend::colliderDistance(Registry& reg, const Entity& a, const Entity& b, Float& out_distance) const {
        out_distance = 0.0f;
        if (!a.valid() || !b.valid()) return false;
        b2BodyId ba = getBodyId(reg, a);
        b2BodyId bb = getBodyId(reg, b);
        if (!B2_IS_NON_NULL(ba) || !B2_IS_NON_NULL(bb)) return false;

        Float best = std::numeric_limits<Float>::max();
        Bool ok = false;
        b2ShapeId shapes_a[8]{};
        b2ShapeId shapes_b[8]{};
        const Int count_a = b2Body_GetShapes(ba, shapes_a, 8);
        const Int count_b = b2Body_GetShapes(bb, shapes_b, 8);
        for (Int i = 0; i < count_a; ++i) {
            const b2AABB aabb_a = b2Shape_GetAABB(shapes_a[i]);
            for (Int j = 0; j < count_b; ++j) {
                const b2AABB aabb_b = b2Shape_GetAABB(shapes_b[j]);
                const Float dx = std::max(std::max(aabb_a.lowerBound.x - aabb_b.upperBound.x, aabb_b.lowerBound.x - aabb_a.upperBound.x), 0.0f);
                const Float dy = std::max(std::max(aabb_a.lowerBound.y - aabb_b.upperBound.y, aabb_b.lowerBound.y - aabb_a.upperBound.y), 0.0f);
                const Float dist = std::sqrt(dx * dx + dy * dy);
                if (dist < best) { best = dist; ok = true; }
            }
        }
        if (ok) out_distance = best;
        return ok;
    }

    Float Physics2DBackend::getBodyAngularVelocity(Registry& reg, const Entity& entity) const {
        if (!entity.valid()) return 0.0f;
        const b2BodyId body_id = getBodyId(reg, entity);
        if (!B2_IS_NON_NULL(body_id)) return 0.0f;
        return b2Body_GetAngularVelocity(body_id);
    }

    void Physics2DBackend::applyRequests(State& state, entt::registry& registry) {
        for (auto entity : registry.view<Rigidbody2DComponent, SetVelocity2DRequest>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            const auto body_it = state.body_umap.find(key);
            if (body_it == state.body_umap.end()) {
                continue;
            }
            const auto& request = registry.get<SetVelocity2DRequest>(entity);
            b2Body_SetLinearVelocity(body_it->second, { request.velocity.x, request.velocity.y });
        }
        registry.clear<SetVelocity2DRequest>();

        for (auto entity : registry.view<Rigidbody2DComponent, SetAngularVelocity2DRequest>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            const auto body_it = state.body_umap.find(key);
            if (body_it == state.body_umap.end()) {
                continue;
            }
            b2Body_SetAngularVelocity(body_it->second, registry.get<SetAngularVelocity2DRequest>(entity).angular_velocity);
        }
        registry.clear<SetAngularVelocity2DRequest>();

        for (auto entity : registry.view<Rigidbody2DComponent, ApplyForce2DRequest>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            const auto body_it = state.body_umap.find(key);
            if (body_it == state.body_umap.end()) {
                continue;
            }
            const auto& request = registry.get<ApplyForce2DRequest>(entity);
            b2Body_ApplyForceToCenter(body_it->second, { request.force.x, request.force.y }, true);
        }
        registry.clear<ApplyForce2DRequest>();

        for (auto entity : registry.view<Rigidbody2DComponent, ApplyForceAtPoint2DRequest>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            const auto body_it = state.body_umap.find(key);
            if (body_it == state.body_umap.end()) {
                continue;
            }
            const auto& request = registry.get<ApplyForceAtPoint2DRequest>(entity);
            b2Body_ApplyForce(body_it->second, { request.force.x, request.force.y }, { request.point.x, request.point.y }, true);
        }
        registry.clear<ApplyForceAtPoint2DRequest>();

        for (auto entity : registry.view<Rigidbody2DComponent, ApplyTorque2DRequest>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            const auto body_it = state.body_umap.find(key);
            if (body_it == state.body_umap.end()) {
                continue;
            }
            b2Body_ApplyTorque(body_it->second, registry.get<ApplyTorque2DRequest>(entity).torque, true);
        }
        registry.clear<ApplyTorque2DRequest>();

        for (auto entity : registry.view<Rigidbody2DComponent, ApplyImpulse2DRequest>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            const auto body_it = state.body_umap.find(key);
            if (body_it == state.body_umap.end()) {
                continue;
            }
            const auto& request = registry.get<ApplyImpulse2DRequest>(entity);
            b2Body_ApplyLinearImpulseToCenter(body_it->second, { request.impulse.x, request.impulse.y }, true);
        }
        registry.clear<ApplyImpulse2DRequest>();

        for (auto entity : registry.view<Rigidbody2DComponent, ApplyImpulseAtPoint2DRequest>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            const auto body_it = state.body_umap.find(key);
            if (body_it == state.body_umap.end()) {
                continue;
            }
            const auto& request = registry.get<ApplyImpulseAtPoint2DRequest>(entity);
            b2Body_ApplyLinearImpulse(body_it->second, { request.impulse.x, request.impulse.y }, { request.point.x, request.point.y }, true);
        }
        registry.clear<ApplyImpulseAtPoint2DRequest>();

        for (auto entity : registry.view<Rigidbody2DComponent, ApplyAngularImpulse2DRequest>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            const auto body_it = state.body_umap.find(key);
            if (body_it == state.body_umap.end()) {
                continue;
            }
            b2Body_ApplyAngularImpulse(body_it->second, registry.get<ApplyAngularImpulse2DRequest>(entity).angular_impulse, true);
        }
        registry.clear<ApplyAngularImpulse2DRequest>();
    }

    void Physics2DBackend::syncTransform(State& state, entt::registry& registry) {
        for (auto entity : registry.view<Rigidbody2DComponent, TransformComponent>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            const auto body_it = state.body_umap.find(key);
            if (body_it == state.body_umap.end()) {
                continue;
            }

            auto& transform = registry.get<TransformComponent>(entity);

            const auto scale_it = state.scale_umap.find(key);
            const Vector3f& scale = transform.scale;
            if (scale_it == state.scale_umap.end()
                || scale_it->second.x != scale.x || scale_it->second.y != scale.y) {
                state.scale_umap[key] = { scale.x, scale.y };
                rebuildShapes(state, registry, entity);
            }

            const Transform2dSnapshot current{ transform.position, transform.rotation };
            const auto last_it = state.last_transform_umap.find(key);
            if (last_it != state.last_transform_umap.end() && !(last_it->second == current)) {
                const b2Rot rotation = b2MakeRot(Math::Radians(transform.rotation.z));
                b2Body_SetTransform(body_it->second, { transform.position.x, transform.position.y }, rotation);
                state.last_transform_umap[key] = current;
                continue;
            }

            const b2Vec2 position = b2Body_GetPosition(body_it->second);
            const b2Rot rotation = b2Body_GetRotation(body_it->second);
            const Float rotation_z = Math::Degrees(b2Rot_GetAngle(rotation));
            const Bool moved = transform.position.x != position.x
                || transform.position.y != position.y
                || transform.rotation.z != rotation_z;
            if (moved) {
                transform.setPosition(Vector3f(position.x, position.y, transform.position.z));
                transform.setRotation(Vector3f(transform.rotation.x, transform.rotation.y, rotation_z));
            }
            state.last_transform_umap[key] = { transform.position, transform.rotation };
        }
    }

    void Physics2DBackend::processCollisionEvents(State& state, entt::registry& registry) {
        auto* world_2d = GetPhysicsSystem()->getWorld2d();
        if (!world_2d) {
            return;
        }

        DynamicArray<Contact2DEvent> raw_events{};
        world_2d->takeContactEvents(raw_events);

        state.collision_events.clear();
        for (const auto& raw_event : raw_events) {
            const UInt32 entity_a = ShapeToEntity(raw_event.shape_a);
            const UInt32 entity_b = ShapeToEntity(raw_event.shape_b);
            if (entity_a == 0 || entity_b == 0) {
                continue;
            }

            Collision2DEvent collision_event;
            collision_event.entity_a = entity_a;
            collision_event.entity_b = entity_b;
            collision_event.point = { raw_event.point.x, raw_event.point.y };
            collision_event.normal = { raw_event.normal.x, raw_event.normal.y };
            collision_event.relative_speed = raw_event.relative_speed;
            collision_event.is_sensor = IsSensorEntity(registry, entity_a) || IsSensorEntity(registry, entity_b);
            collision_event.phase = raw_event.phase;
            state.collision_events.push_back(collision_event);
        }
    }

    UInt32 Physics2DBackend::ShapeToEntity(const b2ShapeId shape_id) {
        if (!b2Shape_IsValid(shape_id)) {
            return 0;
        }
        return static_cast<UInt32>(reinterpret_cast<uintptr_t>(b2Shape_GetUserData(shape_id)));
    }

    Bool Physics2DBackend::IsSensorEntity(entt::registry& registry, const UInt32 entity_key) {
        const entt::entity entity = static_cast<entt::entity>(entity_key);
        if (const auto* c = registry.try_get<BoxCollider2DComponent>(entity)) {
            if (c->is_sensor) return true;
        }
        if (const auto* c = registry.try_get<CapsuleCollider2DComponent>(entity)) {
            if (c->is_sensor) return true;
        }
        if (const auto* c = registry.try_get<CircleCollider2DComponent>(entity)) {
            if (c->is_sensor) return true;
        }
        if (const auto* c = registry.try_get<EdgeCollider2DComponent>(entity)) {
            if (c->is_sensor) return true;
        }
        if (const auto* c = registry.try_get<PolygonCollider2DComponent>(entity)) {
            if (c->is_sensor) return true;
        }
        return false;
    }

} // dodoe
