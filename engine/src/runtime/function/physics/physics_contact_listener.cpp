// do@Redlive

#include "physics_contact_listener.h"

#include "physics_jolt_util.h"

#include <Jolt/Physics/Body/Body.h>
#include <Jolt/Physics/Collision/Shape/Shape.h>

#include <cmath>

namespace dodoe {

    namespace {

        Float ComputeRelativeNormalSpeed(const JPH::Body& body1, const JPH::Body& body2,
                                         const JPH::ContactManifold& manifold) {
            const JPH::Vec3 relative_velocity = body1.GetLinearVelocity() - body2.GetLinearVelocity();
            return static_cast<Float>(relative_velocity.Dot(manifold.mWorldSpaceNormal));
        }

        Bool ShouldEmitContactEvents(const JPH::Body& body) {
            const JPH::GroupFilter* filter = body.GetCollisionGroup().GetGroupFilter();
            if (filter == nullptr) {
                return true;
            }
            return static_cast<const EntityGroupFilter*>(filter)->emitEvents();
        }

        Float GetRestitutionThreshold(const JPH::Body& body, const JPH::SubShapeID& sub_shape_id) {
            const PhysicsMaterialImpl* material = jolt_util::GetShapeMaterialImpl(body.GetShape(), sub_shape_id);
            return material ? material->restitutionThreshold() : 1.0f;
        }

    } // namespace

    void PhysicsContactListener::takeEvents(DynamicArray<RawContactEvent>& out_events) {
        out_events.clear();
        std::lock_guard<std::mutex> lock(m_mutex);
        if (!m_events.empty()) {
            out_events.swap(m_events);
        }
    }

    void PhysicsContactListener::PushEvent(const RawContactEvent& event) {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_events.push_back(event);
    }

    void PhysicsContactListener::PushContact(const JPH::Body& inBody1, const JPH::Body& inBody2,
                                            const JPH::ContactManifold& inManifold,
                                            const ContactPhase phase, const Bool is_sensor) {
        RawContactEvent event;
        event.body_a = inBody1.GetID().GetIndexAndSequenceNumber();
        event.body_b = inBody2.GetID().GetIndexAndSequenceNumber();
        if (inManifold.mRelativeContactPointsOn1.size() > 0) {
            event.point = jolt_util::ToVector3(inManifold.GetWorldSpaceContactPointOn1(0));
        }
        event.normal = jolt_util::ToVector3(inManifold.mWorldSpaceNormal);
        event.relative_speed = ComputeRelativeNormalSpeed(inBody1, inBody2, inManifold);
        event.phase = phase;
        event.is_sensor = is_sensor;
        PushEvent(event);
    }

    Bool PhysicsContactListener::IsSensorContact(const JPH::Body& inBody1, const JPH::Body& inBody2,
                                                 const JPH::ContactManifold& inManifold) const {
        const UInt64 user_data_1 = inBody1.GetShape()->GetSubShapeUserData(inManifold.mSubShapeID1);
        const UInt64 user_data_2 = inBody2.GetShape()->GetSubShapeUserData(inManifold.mSubShapeID2);
        return jolt_util::IsSensorUserData(user_data_1) || jolt_util::IsSensorUserData(user_data_2);
    }

    void PhysicsContactListener::OnContactAdded(const JPH::Body& inBody1, const JPH::Body& inBody2,
                                                const JPH::ContactManifold& inManifold,
                                                JPH::ContactSettings& ioSettings) {
        const Bool is_sensor = IsSensorContact(inBody1, inBody2, inManifold);
        if (is_sensor) {
            ioSettings.mIsSensor = true;
        }
        const Float restitution_threshold = std::max(
            GetRestitutionThreshold(inBody1, inManifold.mSubShapeID1),
            GetRestitutionThreshold(inBody2, inManifold.mSubShapeID2));
        const Float relative_speed = ComputeRelativeNormalSpeed(inBody1, inBody2, inManifold);
        if (std::fabs(relative_speed) < restitution_threshold) {
            ioSettings.mCombinedRestitution = 0.0f;
        }
        if (!ShouldEmitContactEvents(inBody1) || !ShouldEmitContactEvents(inBody2)) {
            return;
        }
        PushContact(inBody1, inBody2, inManifold, ContactPhase::Begin, is_sensor);
    }

    void PhysicsContactListener::OnContactPersisted(const JPH::Body& inBody1, const JPH::Body& inBody2,
                                                    const JPH::ContactManifold& inManifold,
                                                    JPH::ContactSettings& ioSettings) {
        const Bool is_sensor = IsSensorContact(inBody1, inBody2, inManifold);
        if (is_sensor) {
            ioSettings.mIsSensor = true;
        }
        const Float restitution_threshold = std::max(
            GetRestitutionThreshold(inBody1, inManifold.mSubShapeID1),
            GetRestitutionThreshold(inBody2, inManifold.mSubShapeID2));
        const Float relative_speed = ComputeRelativeNormalSpeed(inBody1, inBody2, inManifold);
        if (std::fabs(relative_speed) < restitution_threshold) {
            ioSettings.mCombinedRestitution = 0.0f;
        }
        if (!ShouldEmitContactEvents(inBody1) || !ShouldEmitContactEvents(inBody2)) {
            return;
        }
        if (is_sensor || std::fabs(relative_speed) >= m_hit_speed_threshold) {
            PushContact(inBody1, inBody2, inManifold, ContactPhase::Hit, is_sensor);
        }
    }

    void PhysicsContactListener::OnContactRemoved(const JPH::SubShapeIDPair& inSubShapePair) {
        RawContactEvent event;
        event.body_a = inSubShapePair.GetBody1ID().GetIndexAndSequenceNumber();
        event.body_b = inSubShapePair.GetBody2ID().GetIndexAndSequenceNumber();
        event.phase = ContactPhase::End;
        PushEvent(event);
    }

} // dodoe
