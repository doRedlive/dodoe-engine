// do@Redlive

#pragma once

#include "physics_contact_listener.h"
#include "physics_debug_renderer.h"
#include "physics_jolt_util.h"
#include "physics_shape_builder.h"
#include "physics_world.h"

#include <Jolt/Jolt.h>

#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Physics/Body/Body.h>
#include <Jolt/Physics/Body/BodyID.h>
#include <Jolt/Physics/Body/MotionProperties.h>
#include <Jolt/Physics/Collision/BroadPhase/BroadPhaseLayer.h>
#include <Jolt/Physics/Collision/GroupFilter.h>
#include <Jolt/Physics/Collision/Shape/Shape.h>
#include <Jolt/Physics/Constraints/Constraint.h>
#include <Jolt/Physics/PhysicsSystem.h>

namespace dodoe {

#ifdef DODOE_PERF_ENABLED
    namespace physics_perf {
        inline std::atomic<Size_t> s_physics_world_count{ 0 };
        inline std::atomic<UInt64> s_physics_temp_allocator_bytes{ 0 };
        inline std::atomic<UInt64> s_physics_temp_allocator_peak{ 0 };
        inline std::atomic<Size_t> s_physics_body_count{ 0 };
        inline std::atomic<Size_t> s_physics_body_peak{ 0 };
        inline std::atomic<Size_t> s_physics_shape_count{ 0 };
        inline std::atomic<Size_t> s_physics_shape_peak{ 0 };

        template <typename T>
        inline void RecordPeak(std::atomic<T>& peak, const T current) {
            T expected = peak.load(std::memory_order_relaxed);
            while (current > expected
                   && !peak.compare_exchange_weak(expected, current, std::memory_order_relaxed, std::memory_order_relaxed)) {
            }
        }
    } // namespace physics_perf
#endif

    namespace physics_detail {

        class BroadPhaseLayerImpl final : public JPH::BroadPhaseLayerInterface {
        public:
            JPH::uint GetNumBroadPhaseLayers() const override { return 1; }
            JPH::BroadPhaseLayer GetBroadPhaseLayer(JPH::ObjectLayer) const override { return JPH::BroadPhaseLayer(0); }
#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
            const Char* GetBroadPhaseLayerName(JPH::BroadPhaseLayer) const override { return "Default"; }
#endif
        };

        class ObjectVsBroadPhaseImpl final : public JPH::ObjectVsBroadPhaseLayerFilter {
        public:
            Bool ShouldCollide(JPH::ObjectLayer, JPH::BroadPhaseLayer) const override { return true; }
        };

        class ObjectLayerPairImpl final : public JPH::ObjectLayerPairFilter {
        public:
            Bool ShouldCollide(JPH::ObjectLayer, JPH::ObjectLayer) const override { return true; }
        };

    } // namespace physics_detail

    struct LogicalBody {
        UInt64 handle{ 0 };
        RigidBodyType type{ RigidBodyType::Static };
        Bool enabled{ true };
        JPH::Ref<JPH::GroupFilter> group_filter{};
        Bool has_body{ false };
        JPH::BodyID body_id{};
        DynamicArray<PhysicsShapeRecord> shapes{};
        Vector3f position{};
        Quaternion rotation{};
        Float gravity_scale{ 1.0f };
        Float linear_damping{ 0.0f };
        Float angular_damping{ 0.0f };
        UInt32 lock_flags{ 0 };
        Bool is_bullet{ false };
        Float mass_override{ -1.0f };
        UInt64 user_data{ 0 };
        Bool emit_contact_events{ true };
        UInt32 filter_layer{ 1 };
        UInt32 filter_mask{ 0xFFFFFFFF };
        Float rolling_friction{ 0.0f };
    };

    struct ConstraintRecord {
        UInt64 handle{ 0 };
        UInt64 body_a{ 0 };
        UInt64 body_b{ 0 };
        JPH::Ref<JPH::Constraint> constraint{};
        Float break_impulse{ 0.0f };
        Bool disables_collision{ false };
    };

    struct PhysicsWorld::Impl {
        JPH::TempAllocatorImpl allocator;
        JPH::JobSystemThreadPool job_system;
        JPH::PhysicsSystem system;
        physics_detail::BroadPhaseLayerImpl broad_phase{};
        physics_detail::ObjectVsBroadPhaseImpl object_vs_broad_phase{};
        physics_detail::ObjectLayerPairImpl object_layer_pair{};
        PhysicsContactListener contact_listener{};
        Bool debug_enabled{ false };
        Float fixed_dt{ 1.0f / 60.0f };
        Int max_sub_steps{ 4 };
        Int sub_step_count{ 1 };
        Float accumulator{ 0.0f };
        Int last_step_count{ 0 };
        Scope<PhysicsDebugger> debugger{ nullptr };
        Scope<JoltDebugRendererImpl> debug_renderer{ nullptr };
        UnorderedMap<UInt64, LogicalBody> bodies{};
        UnorderedMap<UInt64, UInt64> shape_to_body{};
        UnorderedMap<UInt64, UInt64> jolt_to_body{};
        UnorderedMap<UInt64, ConstraintRecord> constraints{};
        DynamicArray<UInt64> broken_constraints{};
        UnorderedSet<UInt64> ignored_pairs{};
        UInt64 next_body_handle{ 1 };
        UInt64 next_shape_handle{ 1 };
        UInt64 next_constraint_handle{ 1 };
        JPH::ShapeRefC unit_box_shape{};
        JPH::ShapeRefC unit_sphere_shape{};

        explicit Impl(const PhysicsWorldCreateInfo& info);
    };

    namespace physics_internal {

        LogicalBody* FindBody(PhysicsWorld::Impl& impl, UInt64 body_handle);
        const LogicalBody* FindBody(const PhysicsWorld::Impl& impl, UInt64 body_handle);
        void RegisterJoltBody(PhysicsWorld::Impl& impl, const JPH::BodyID& body_id, UInt64 body_handle);
        void UnregisterJoltBody(PhysicsWorld::Impl& impl, const JPH::BodyID& body_id);
        UInt64 JoltBodyToLogicalHandle(const PhysicsWorld::Impl& impl, UInt64 jolt_body_id);
        void CacheBodyTransform(PhysicsWorld::Impl& impl, LogicalBody& body);
        void ApplyBodyMassAndDofs(JPH::Body& jolt_body, const LogicalBody& body);
        Bool CreateJoltBody(PhysicsWorld::Impl& impl, LogicalBody& body);
        void DestroyJoltBody(PhysicsWorld::Impl& impl, LogicalBody& body);
        Bool RebuildBodyShape(PhysicsWorld::Impl& impl, LogicalBody& body);
        Bool MatchesQueryFilter(const LogicalBody& body, const Query3dFilter& filter);
        void DestroyConstraintsForBody(PhysicsWorld::Impl& impl, UInt64 body_handle);
        void DestroyAllConstraints(PhysicsWorld::Impl& impl);
        void CheckBrokenConstraints(PhysicsWorld::Impl& impl);

    } // namespace physics_internal

} // dodoe
