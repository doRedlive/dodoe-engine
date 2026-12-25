// do@Redlive

#include "physics_world_impl.h"

#include <Jolt/Jolt.h>

#include <Jolt/Physics/Body/BodyFilter.h>
#include <Jolt/Physics/Body/BodyLock.h>
#include <Jolt/Physics/Body/BodyManager.h>
#include <Jolt/Physics/Collision/CastResult.h>
#include <Jolt/Physics/Collision/CollideShape.h>
#include <Jolt/Physics/Collision/CollisionCollector.h>
#include <Jolt/Physics/Collision/CollisionCollectorImpl.h>
#include <Jolt/Physics/Collision/NarrowPhaseQuery.h>
#include <Jolt/Physics/Collision/RayCast.h>
#include <Jolt/Physics/Collision/Shape/Shape.h>
#include <Jolt/Physics/Collision/ShapeCast.h>

namespace dodoe {

    namespace physics_internal {

        Bool MatchesQueryFilter(const LogicalBody& body, const Query3dFilter& filter) {
            if (body.handle == filter.exclude_body) {
                return false;
            }
            return (body.filter_layer & filter.mask) != 0 && (filter.layer & body.filter_mask) != 0;
        }

    } // namespace physics_internal

    namespace {

        // Rejects bodies that do not pass the logical layer/mask filter before narrowphase runs.
        // Works for both all-hit and closest-hit collectors; hit results are still re-checked after collection.
        class QueryBodyFilter final : public JPH::BodyFilter {
        public:
            QueryBodyFilter(const PhysicsWorld::Impl& impl, const Query3dFilter& filter)
                : m_impl(impl), m_filter(filter) {}

            bool ShouldCollide(const JPH::BodyID& inBodyID) const override {
                const UInt64 handle = physics_internal::JoltBodyToLogicalHandle(
                    m_impl, inBodyID.GetIndexAndSequenceNumber());
                if (handle == 0) {
                    return false;
                }
                const LogicalBody* body = physics_internal::FindBody(m_impl, handle);
                return body != nullptr && physics_internal::MatchesQueryFilter(*body, m_filter);
            }

        private:
            const PhysicsWorld::Impl& m_impl;
            const Query3dFilter& m_filter;
        };

        void CastShapeImpl(const PhysicsWorld::Impl& impl, const JPH::Shape* shape, const JPH::Vec3& scale,
                           const JPH::RMat44& start, const JPH::Vec3& displacement, const Query3dFilter& filter,
                           DynamicArray<ShapeCastHit>& out_hits) {
            JPH::ShapeCastSettings settings;
            settings.SetBackFaceMode(JPH::EBackFaceMode::IgnoreBackFaces);
            JPH::AllHitCollisionCollector<JPH::CastShapeCollector> collector;
            const JPH::NarrowPhaseQuery& query = impl.system.GetNarrowPhaseQuery();
            const JPH::DefaultBroadPhaseLayerFilter broad_phase_filter(
                impl.object_vs_broad_phase, jolt_util::kDefaultObjectLayer);
            const JPH::DefaultObjectLayerFilter object_layer_filter(
                impl.object_layer_pair, jolt_util::kDefaultObjectLayer);
            const QueryBodyFilter body_filter(impl, filter);
            const JPH::RShapeCast shape_cast(shape, scale, start, displacement);
            query.CastShape(
                shape_cast, settings, JPH::Vec3::sZero(), collector,
                broad_phase_filter, object_layer_filter, body_filter);
            collector.Sort();
            for (const JPH::ShapeCastResult& result : collector.mHits) {
                const UInt64 body_handle = physics_internal::JoltBodyToLogicalHandle(
                    impl, result.mBodyID2.GetIndexAndSequenceNumber());
                if (body_handle == 0) {
                    continue;
                }
                const LogicalBody* body = physics_internal::FindBody(impl, body_handle);
                if (!body || !physics_internal::MatchesQueryFilter(*body, filter)) {
                    continue;
                }
                ShapeCastHit hit;
                hit.body = body_handle;
                hit.fraction = result.mFraction;
                hit.point = jolt_util::ToVector3(result.mContactPointOn2);
                hit.normal = jolt_util::ToVector3((-result.mPenetrationAxis).Normalized());
                out_hits.push_back(hit);
            }
        }

    } // namespace

    void PhysicsWorld::raycast(const Vector3f& origin, const Vector3f& direction, const Float max_distance,
                               const Query3dFilter& filter, DynamicArray<RaycastHit>& out_hits) const {
        DO_PROFILE_SCOPE_CATEGORY("PhysicsWorld::raycast", "physics-query");
        out_hits.clear();
        if (!m_impl || max_distance <= 0.0f) {
            return;
        }
        const PhysicsWorld::Impl& impl = *m_impl;
        const JPH::NarrowPhaseQuery& query = impl.system.GetNarrowPhaseQuery();
        const JPH::RRayCast ray(jolt_util::ToVec3(origin), jolt_util::ToVec3(direction) * max_distance);
        JPH::RayCastSettings settings;
        settings.SetBackFaceMode(JPH::EBackFaceMode::IgnoreBackFaces);
        const JPH::DefaultBroadPhaseLayerFilter broad_phase_filter(
            impl.object_vs_broad_phase, jolt_util::kDefaultObjectLayer);
        const JPH::DefaultObjectLayerFilter object_layer_filter(
            impl.object_layer_pair, jolt_util::kDefaultObjectLayer);
        const QueryBodyFilter body_filter(impl, filter);
        // Raycast keeps returning every hit sorted by fraction (closest first); callers that only
        // need the first hit read out_hits.front(). This matches Physics2DWorld::raycast semantics.
        JPH::AllHitCollisionCollector<JPH::CastRayCollector> collector;
        query.CastRay(
            ray, settings, collector,
            broad_phase_filter, object_layer_filter, body_filter);
        collector.Sort();
        const JPH::BodyLockInterface& lock_interface = impl.system.GetBodyLockInterface();
        for (const JPH::RayCastResult& result : collector.mHits) {
            const UInt64 body_handle = physics_internal::JoltBodyToLogicalHandle(
                impl, result.mBodyID.GetIndexAndSequenceNumber());
            if (body_handle == 0) {
                continue;
            }
            const LogicalBody* body = physics_internal::FindBody(impl, body_handle);
            if (!body || !physics_internal::MatchesQueryFilter(*body, filter)) {
                continue;
            }
            RaycastHit hit;
            hit.body = body_handle;
            hit.point = jolt_util::ToVector3(ray.GetPointOnRay(result.mFraction));
            hit.normal = Vector3f(0.0f, 1.0f, 0.0f);
            JPH::BodyLockRead lock(lock_interface, result.mBodyID);
            if (lock.Succeeded()) {
                hit.normal = jolt_util::ToVector3(
                    lock.GetBody().GetWorldSpaceSurfaceNormal(result.mSubShapeID2, jolt_util::ToVec3(hit.point)));
            }
            hit.fraction = result.mFraction;
            out_hits.push_back(hit);
        }
    }

    void PhysicsWorld::sphereCast(const Vector3f& origin, const Float radius, const Vector3f& direction,
                                  const Float max_distance, const Query3dFilter& filter,
                                  DynamicArray<ShapeCastHit>& out_hits) const {
        DO_PROFILE_SCOPE_CATEGORY("PhysicsWorld::sphereCast", "physics-query");
        out_hits.clear();
        if (!m_impl || radius <= 0.0f || max_distance <= 0.0f || !m_impl->unit_sphere_shape) {
            return;
        }
        const PhysicsWorld::Impl& impl = *m_impl;
        const JPH::RMat44 start = JPH::RMat44::sRotationTranslation(JPH::Quat::sIdentity(), jolt_util::ToVec3(origin));
        CastShapeImpl(impl, impl.unit_sphere_shape.GetPtr(), JPH::Vec3::sReplicate(radius * 2.0f), start,
                      jolt_util::ToVec3(direction) * max_distance, filter, out_hits);
    }

    void PhysicsWorld::boxCast(const Vector3f& origin, const Vector3f& half_extents, const Quaternion& rotation,
                               const Vector3f& direction, const Float max_distance,
                               const Query3dFilter& filter, DynamicArray<ShapeCastHit>& out_hits) const {
        DO_PROFILE_SCOPE_CATEGORY("PhysicsWorld::boxCast", "physics-query");
        out_hits.clear();
        if (!m_impl || half_extents.x <= 0.0f || half_extents.y <= 0.0f || half_extents.z <= 0.0f
            || max_distance <= 0.0f || !m_impl->unit_box_shape) {
            return;
        }
        const PhysicsWorld::Impl& impl = *m_impl;
        const JPH::RMat44 start = JPH::RMat44::sRotationTranslation(jolt_util::ToQuat(rotation), jolt_util::ToVec3(origin));
        const JPH::Vec3 scale(half_extents.x * 2.0f, half_extents.y * 2.0f, half_extents.z * 2.0f);
        CastShapeImpl(impl, impl.unit_box_shape.GetPtr(), scale, start,
                      jolt_util::ToVec3(direction) * max_distance, filter, out_hits);
    }

    void PhysicsWorld::overlapBox(const Vector3f& center, const Vector3f& half_extents, const Quaternion& rotation,
                                  const Query3dFilter& filter, DynamicArray<OverlapHit>& out_hits) const {
        DO_PROFILE_SCOPE_CATEGORY("PhysicsWorld::overlapBox", "physics-query");
        out_hits.clear();
        if (!m_impl || half_extents.x <= 0.0f || half_extents.y <= 0.0f || half_extents.z <= 0.0f
            || !m_impl->unit_box_shape) {
            return;
        }
        const PhysicsWorld::Impl& impl = *m_impl;
        JPH::CollideShapeSettings collide_settings;
        collide_settings.mMaxSeparationDistance = 0.0f;
        collide_settings.mBackFaceMode = JPH::EBackFaceMode::CollideWithBackFaces;
        JPH::AllHitCollisionCollector<JPH::CollideShapeCollector> collector;
        const JPH::NarrowPhaseQuery& query = impl.system.GetNarrowPhaseQuery();
        const JPH::DefaultBroadPhaseLayerFilter broad_phase_filter(
            impl.object_vs_broad_phase, jolt_util::kDefaultObjectLayer);
        const JPH::DefaultObjectLayerFilter object_layer_filter(
            impl.object_layer_pair, jolt_util::kDefaultObjectLayer);
        const QueryBodyFilter body_filter(impl, filter);
        query.CollideShape(
            impl.unit_box_shape.GetPtr(),
            JPH::Vec3(half_extents.x * 2.0f, half_extents.y * 2.0f, half_extents.z * 2.0f),
            JPH::RMat44::sRotationTranslation(jolt_util::ToQuat(rotation), jolt_util::ToVec3(center)),
            collide_settings, JPH::Vec3::sZero(), collector,
            broad_phase_filter, object_layer_filter, body_filter);
        collector.Sort();
        for (const JPH::CollideShapeResult& result : collector.mHits) {
            const UInt64 body_handle = physics_internal::JoltBodyToLogicalHandle(
                impl, result.mBodyID2.GetIndexAndSequenceNumber());
            if (body_handle == 0) {
                continue;
            }
            const LogicalBody* body = physics_internal::FindBody(impl, body_handle);
            if (!body || !physics_internal::MatchesQueryFilter(*body, filter)) {
                continue;
            }
            out_hits.push_back({ body_handle, jolt_util::ToVector3(result.mContactPointOn2) });
        }
    }

    void PhysicsWorld::overlapSphere(const Vector3f& center, const Float radius,
                                     const Query3dFilter& filter, DynamicArray<OverlapHit>& out_hits) const {
        DO_PROFILE_SCOPE_CATEGORY("PhysicsWorld::overlapSphere", "physics-query");
        out_hits.clear();
        if (!m_impl || radius <= 0.0f || !m_impl->unit_sphere_shape) {
            return;
        }
        const PhysicsWorld::Impl& impl = *m_impl;
        JPH::CollideShapeSettings collide_settings;
        collide_settings.mMaxSeparationDistance = 0.0f;
        collide_settings.mBackFaceMode = JPH::EBackFaceMode::CollideWithBackFaces;
        JPH::AllHitCollisionCollector<JPH::CollideShapeCollector> collector;
        const JPH::NarrowPhaseQuery& query = impl.system.GetNarrowPhaseQuery();
        const JPH::DefaultBroadPhaseLayerFilter broad_phase_filter(
            impl.object_vs_broad_phase, jolt_util::kDefaultObjectLayer);
        const JPH::DefaultObjectLayerFilter object_layer_filter(
            impl.object_layer_pair, jolt_util::kDefaultObjectLayer);
        const QueryBodyFilter body_filter(impl, filter);
        query.CollideShape(
            impl.unit_sphere_shape.GetPtr(), JPH::Vec3::sReplicate(radius * 2.0f),
            JPH::RMat44::sRotationTranslation(JPH::Quat::sIdentity(), jolt_util::ToVec3(center)),
            collide_settings, JPH::Vec3::sZero(), collector,
            broad_phase_filter, object_layer_filter, body_filter);
        collector.Sort();
        for (const JPH::CollideShapeResult& result : collector.mHits) {
            const UInt64 body_handle = physics_internal::JoltBodyToLogicalHandle(
                impl, result.mBodyID2.GetIndexAndSequenceNumber());
            if (body_handle == 0) {
                continue;
            }
            const LogicalBody* body = physics_internal::FindBody(impl, body_handle);
            if (!body || !physics_internal::MatchesQueryFilter(*body, filter)) {
                continue;
            }
            out_hits.push_back({ body_handle, jolt_util::ToVector3(result.mContactPointOn2) });
        }
    }

    void PhysicsWorld::enableDebugDraw(const Bool enabled) {
        if (!m_impl) {
            return;
        }
        m_impl->debug_enabled = enabled;
    }

    Int PhysicsWorld::getLastStepCount() const {
        return m_impl ? m_impl->last_step_count : 0;
    }

    Int PhysicsWorld::getActiveBodyCount() const {
        if (!m_impl) {
            return 0;
        }
        return static_cast<Int>(m_impl->system.GetNumActiveBodies(JPH::EBodyType::RigidBody));
    }

} // dodoe
