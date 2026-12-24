// do@Redlive

#pragma once

#include "dopch.h"

#include "physics_types.h"

#include <Jolt/Jolt.h>

#include <Jolt/Physics/Collision/ContactListener.h>

namespace dodoe {

    struct RawContactEvent {
        UInt64 body_a{ 0 };
        UInt64 body_b{ 0 };
        Vector3f point{};
        Vector3f normal{};
        Float relative_speed{ 0.0f };
        ContactPhase phase{ ContactPhase::Begin };
        Bool is_sensor{ false };
    };

    class PhysicsContactListener final : public JPH::ContactListener {
    private:
        Float m_hit_speed_threshold{ 1.0f };
        std::mutex m_mutex{};
        DynamicArray<RawContactEvent> m_events{};

    public:
        PhysicsContactListener() = default;

        void setHitSpeedThreshold(const Float threshold) { m_hit_speed_threshold = threshold; }
        void takeEvents(DynamicArray<RawContactEvent>& out_events);

        void OnContactAdded(const JPH::Body& inBody1, const JPH::Body& inBody2,
                            const JPH::ContactManifold& inManifold, JPH::ContactSettings& ioSettings) override;
        void OnContactPersisted(const JPH::Body& inBody1, const JPH::Body& inBody2,
                                const JPH::ContactManifold& inManifold, JPH::ContactSettings& ioSettings) override;
        void OnContactRemoved(const JPH::SubShapeIDPair& inSubShapePair) override;

    private:
        void PushContact(const JPH::Body& inBody1, const JPH::Body& inBody2,
                         const JPH::ContactManifold& inManifold, ContactPhase phase, Bool is_sensor);
        void PushEvent(const RawContactEvent& event);
        Bool IsSensorContact(const JPH::Body& inBody1, const JPH::Body& inBody2,
                             const JPH::ContactManifold& inManifold) const;
    };

} // dodoe
