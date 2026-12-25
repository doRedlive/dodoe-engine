// do@Redlive

#pragma once

#include "dopch.h"

#include "physics_debug.h"
#include "physics_types.h"
#include "runtime/core/math/math.h"
#include "runtime/core/memory/own_ptr.h"

namespace dodoe {

    struct PhysicsWorldCreateInfo {
        Vector3f gravity{ 0.0f, -9.81f, 0.0f };
        Float fixed_dt{ 1.0f / 60.0f };
        Int max_sub_steps{ 4 };
        Int worker_threads{ 0 };
        Int sub_step_count{ 1 };
        Float hit_event_speed_threshold{ 1.0f };
    };

    class PhysicsWorld : public Managed<PhysicsWorld, PhysicsWorldCreateInfo> {
        friend class Managed<PhysicsWorld, PhysicsWorldCreateInfo>;

    public:
        struct Impl;

    private:
        OwnPtr<Impl> m_impl{ nullptr };

    public:
#ifdef DODOE_PERF_ENABLED
        struct MemoryStats {
            Size_t world_count{0};
            UInt64 temp_allocator_bytes{0};
            UInt64 peak_temp_allocator_bytes{0};
            Size_t body_count{0};
            Size_t peak_body_count{0};
            Size_t shape_count{0};
            Size_t peak_shape_count{0};
        };
#endif

        ~PhysicsWorld();

#ifdef DODOE_PERF_ENABLED
        static MemoryStats QueryMemoryStats();
#endif

        void simulate(Float dt);
        void step(Float dt);
        // Clears accumulated time so the next step() starts from a clean timestep.
        void resetAccumulator();
        void takeContactEvents(DynamicArray<ContactEvent>& out_events);

        void setGravity(const Vector3f& gravity);
        [[nodiscard]] Vector3f getGravity() const;

        UInt64 createBody(const BodyCreateInfo& info);
        void destroyBody(UInt64 body);
        void setBodyEnabled(UInt64 body, Bool enabled);
        void setBodyType(UInt64 body, RigidBodyType type);
        void setGravityScale(UInt64 body, Float scale);
        void setLinearDamping(UInt64 body, Float damping);
        void setAngularDamping(UInt64 body, Float damping);
        void setFixedRotation(UInt64 body, Bool fixed);
        void setBodyMotionLocks(UInt64 body, UInt32 lock_flags);
        [[nodiscard]] UInt32 getBodyMotionLocks(UInt64 body) const;
        void setBullet(UInt64 body, Bool bullet);
        void setMassOverride(UInt64 body, Float mass);
        [[nodiscard]] Float getBodyMass(UInt64 body) const;
        [[nodiscard]] Vector3f getBodyCenterOfMass(UInt64 body) const;
        [[nodiscard]] Vector3f getBodyInertia(UInt64 body) const;
        void teleportBody(UInt64 body, const Vector3f& position, const Quaternion& rotation);
        [[nodiscard]] Vector3f getBodyPosition(UInt64 body) const;
        [[nodiscard]] Quaternion getBodyRotation(UInt64 body) const;
        void setBodyLinearVelocity(UInt64 body, const Vector3f& velocity);
        [[nodiscard]] Vector3f getBodyLinearVelocity(UInt64 body) const;
        void setBodyAngularVelocity(UInt64 body, const Vector3f& velocity);
        [[nodiscard]] Vector3f getBodyAngularVelocity(UInt64 body) const;
        void applyBodyForce(UInt64 body, const Vector3f& force);
        void applyBodyForceAtPoint(UInt64 body, const Vector3f& force, const Vector3f& point);
        void applyBodyTorque(UInt64 body, const Vector3f& torque);
        void applyBodyImpulse(UInt64 body, const Vector3f& impulse);
        void applyBodyImpulseAtPoint(UInt64 body, const Vector3f& impulse, const Vector3f& point);
        void applyBodyAngularImpulse(UInt64 body, const Vector3f& impulse);
        void wakeBody(UInt64 body);
        void sleepBody(UInt64 body);
        [[nodiscard]] Bool isBodyActive(UInt64 body) const;

        [[nodiscard]] UInt64 getBodyUserData(UInt64 body) const;
        void setBodyUserData(UInt64 body, UInt64 user_data);
        void setBodyEmitEvents(UInt64 body, Bool emit);
        void ignoreCollision(UInt64 body_a, UInt64 body_b, Bool ignore);

        UInt64 createBoxShape(UInt64 body, const BoxShapeCreateInfo& info);
        // Adds many box shapes to one compound shape and rebuilds the body only once.
        Bool addBoxCompoundShape(UInt64 body, const DynamicArray<BoxShapeCreateInfo>& infos);
        UInt64 createSphereShape(UInt64 body, const SphereShapeCreateInfo& info);
        UInt64 createCapsuleShape(UInt64 body, const CapsuleShapeCreateInfo& info);
        UInt64 createCylinderShape(UInt64 body, const CylinderShapeCreateInfo& info);
        UInt64 createConvexHullShape(UInt64 body, const ConvexHullShapeCreateInfo& info);
        UInt64 createTriangleMeshShape(UInt64 body, const TriangleMeshShapeCreateInfo& info);
        UInt64 createHeightFieldShape(UInt64 body, const HeightFieldShapeCreateInfo& info);
        Bool updateBoxShape(UInt64 body, UInt64 shape, const BoxShapeCreateInfo& info);
        Bool updateSphereShape(UInt64 body, UInt64 shape, const SphereShapeCreateInfo& info);
        Bool updateCapsuleShape(UInt64 body, UInt64 shape, const CapsuleShapeCreateInfo& info);
        Bool updateCylinderShape(UInt64 body, UInt64 shape, const CylinderShapeCreateInfo& info);
        Bool updateConvexHullShape(UInt64 body, UInt64 shape, const ConvexHullShapeCreateInfo& info);
        Bool updateTriangleMeshShape(UInt64 body, UInt64 shape, const TriangleMeshShapeCreateInfo& info);
        Bool updateHeightFieldShape(UInt64 body, UInt64 shape, const HeightFieldShapeCreateInfo& info);
        void destroyShape(UInt64 shape);

        UInt64 createConstraint(const ConstraintCreateInfo& info);
        void destroyConstraint(UInt64 constraint);
        void setConstraintMotor(UInt64 constraint, Bool enabled, Float target_velocity, Float max_force);
        void takeBrokenConstraints(DynamicArray<UInt64>& out_constraints);

        // Returns every hit along the ray sorted by fraction (closest first).
        void raycast(const Vector3f& origin, const Vector3f& direction, Float max_distance,
                     const Query3dFilter& filter, DynamicArray<RaycastHit>& out_hits) const;
        void sphereCast(const Vector3f& origin, Float radius, const Vector3f& direction, Float max_distance,
                        const Query3dFilter& filter, DynamicArray<ShapeCastHit>& out_hits) const;
        void boxCast(const Vector3f& origin, const Vector3f& half_extents, const Quaternion& rotation,
                     const Vector3f& direction, Float max_distance,
                     const Query3dFilter& filter, DynamicArray<ShapeCastHit>& out_hits) const;
        void overlapBox(const Vector3f& center, const Vector3f& half_extents, const Quaternion& rotation,
                        const Query3dFilter& filter, DynamicArray<OverlapHit>& out_hits) const;
        void overlapSphere(const Vector3f& center, Float radius,
                           const Query3dFilter& filter, DynamicArray<OverlapHit>& out_hits) const;

        void enableDebugDraw(Bool enabled);

        [[nodiscard]] Int getLastStepCount() const;
        [[nodiscard]] Int getActiveBodyCount() const;

    private:
        Bool initialize(const PhysicsWorldCreateInfo& create_info);
        void shutdown();
    };

} // dodoe
