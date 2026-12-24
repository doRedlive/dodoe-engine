// do@Redlive

#pragma once

#include "dopch.h"

#include "physics_types.h"

#include <Jolt/Jolt.h>

#include <Jolt/Core/Color.h>
#include <Jolt/Core/Reference.h>
#include <Jolt/Math/Quat.h>
#include <Jolt/Math/Vec3.h>
#include <Jolt/Physics/Body/AllowedDOFs.h>
#include <Jolt/Physics/Body/MotionType.h>
#include <Jolt/Physics/Collision/CollisionGroup.h>
#include <Jolt/Physics/Collision/GroupFilter.h>
#include <Jolt/Physics/Collision/ObjectLayer.h>
#include <Jolt/Physics/Collision/PhysicsMaterial.h>
#include <Jolt/Physics/Collision/Shape/Shape.h>

#include "runtime/core/memory/memory.h"

namespace dodoe {

    class PhysicsMaterialImpl;

    namespace jolt_util {

        constexpr JPH::ObjectLayer kDefaultObjectLayer{ 0 };

        template <typename Vec>
        inline Vector3f ToVector3(const Vec& v) {
            return Vector3f(static_cast<Float>(v.GetX()), static_cast<Float>(v.GetY()), static_cast<Float>(v.GetZ()));
        }

        inline JPH::Vec3 ToVec3(const Vector3f& v) {
            return JPH::Vec3(v.x, v.y, v.z);
        }

        inline JPH::Quat ToQuat(const Quaternion& q) {
            return JPH::Quat(q.x, q.y, q.z, q.w);
        }

        inline Quaternion FromQuat(const JPH::Quat& q) {
            return Quaternion(q.GetW(), q.GetX(), q.GetY(), q.GetZ());
        }

        inline UInt32 ColorToRgba32(const JPH::Color& color) {
            return (static_cast<UInt32>(color.r) << 24)
                | (static_cast<UInt32>(color.g) << 16)
                | (static_cast<UInt32>(color.b) << 8)
                | static_cast<UInt32>(color.a);
        }

        constexpr UInt64 kSensorBit = 1ull << 63;

        inline UInt64 MakeShapeUserData(const Bool is_sensor, const UInt64 entity_key) {
            return (is_sensor ? kSensorBit : 0ull) | (entity_key & ~kSensorBit);
        }

        inline Bool IsSensorUserData(const UInt64 user_data) {
            return (user_data & kSensorBit) != 0;
        }

        inline UInt64 MakePairKey(const UInt64 a, const UInt64 b) {
            const UInt64 low = std::min(a, b);
            const UInt64 high = std::max(a, b);
            UInt64 seed = low;
            seed ^= high + 0x9e3779b97f4a7c15ull + (seed << 6) + (seed >> 2);
            return seed;
        }

        inline JPH::EAllowedDOFs MakeAllowedDofs(const UInt32 lock_flags) {
            JPH::EAllowedDOFs allowed = JPH::EAllowedDOFs::All;
            if (lock_flags & body_lock::kLinearX) {
                allowed &= ~JPH::EAllowedDOFs::TranslationX;
            }
            if (lock_flags & body_lock::kLinearY) {
                allowed &= ~JPH::EAllowedDOFs::TranslationY;
            }
            if (lock_flags & body_lock::kLinearZ) {
                allowed &= ~JPH::EAllowedDOFs::TranslationZ;
            }
            if (lock_flags & body_lock::kAngularX) {
                allowed &= ~JPH::EAllowedDOFs::RotationX;
            }
            if (lock_flags & body_lock::kAngularY) {
                allowed &= ~JPH::EAllowedDOFs::RotationY;
            }
            if (lock_flags & body_lock::kAngularZ) {
                allowed &= ~JPH::EAllowedDOFs::RotationZ;
            }
            return allowed;
        }

        inline JPH::EMotionType ToJoltMotionType(const RigidBodyType body_type) {
            switch (body_type) {
                case RigidBodyType::Static: return JPH::EMotionType::Static;
                case RigidBodyType::Dynamic: return JPH::EMotionType::Dynamic;
                case RigidBodyType::Kinematic: return JPH::EMotionType::Kinematic;
                default: return JPH::EMotionType::Static;
            }
        }

    } // namespace jolt_util

    class PhysicsMaterialImpl final : public JPH::PhysicsMaterial {
    private:
        Float m_friction{ 0.5f };
        Float m_restitution{ 0.0f };
        CombineMode m_friction_combine{ CombineMode::GeometricMean };
        CombineMode m_restitution_combine{ CombineMode::Maximum };
        Float m_restitution_threshold{ 1.0f };
        Float m_rolling_friction{ 0.0f };

    public:
        PhysicsMaterialImpl(const Float friction, const Float restitution, const CombineMode friction_combine,
                            const CombineMode restitution_combine, const Float restitution_threshold,
                            const Float rolling_friction)
            : m_friction(friction),
              m_restitution(restitution),
              m_friction_combine(friction_combine),
              m_restitution_combine(restitution_combine),
              m_restitution_threshold(restitution_threshold),
              m_rolling_friction(rolling_friction) {}

        [[nodiscard]] const char* GetDebugName() const override { return "DodoePhysicsMaterial"; }

        [[nodiscard]] Float friction() const { return m_friction; }
        [[nodiscard]] Float restitution() const { return m_restitution; }
        [[nodiscard]] CombineMode frictionCombine() const { return m_friction_combine; }
        [[nodiscard]] CombineMode restitutionCombine() const { return m_restitution_combine; }
        [[nodiscard]] Float restitutionThreshold() const { return m_restitution_threshold; }
        [[nodiscard]] Float rollingFriction() const { return m_rolling_friction; }
    };

    namespace jolt_util {

        inline JPH::RefConst<JPH::PhysicsMaterial> MakePhysicsMaterial(const ShapeCreateInfo& info) {
            JPH::RefConst<JPH::PhysicsMaterial> material = new PhysicsMaterialImpl(
                info.friction, info.restitution, info.friction_combine, info.restitution_combine,
                info.restitution_threshold, info.rolling_friction);
            return material;
        }

        inline const PhysicsMaterialImpl* GetShapeMaterialImpl(const JPH::Shape* shape, const JPH::SubShapeID& sub_shape_id) {
            if (shape == nullptr) {
                return nullptr;
            }
            const JPH::PhysicsMaterial* material = shape->GetMaterial(sub_shape_id);
            if (material == nullptr || material == JPH::PhysicsMaterial::sDefault) {
                return nullptr;
            }
            return static_cast<const PhysicsMaterialImpl*>(material);
        }

    } // namespace jolt_util

    class EntityGroupFilter final : public JPH::GroupFilter {
    private:
        UInt64 m_body_handle{ 0 };
        UInt32 m_layer{ 1 };
        UInt32 m_mask{ 0xFFFFFFFF };
        Bool m_emit_events{ true };
        const UnorderedSet<UInt64>* m_ignored_pairs{ nullptr };

    public:
        static void* operator new(std::size_t size) {
            void* p = Memory::AllocatePersistent(static_cast<Size_t>(size), alignof(std::max_align_t), AllocTag::Object);
            if (!p) {
                throw std::bad_alloc();
            }
            return p;
        }

        static void* operator new(std::size_t size, void* where) noexcept {
            (void)size;
            return where;
        }

        static void operator delete(void* ptr, void*) noexcept {
            (void)ptr;
        }

        static void operator delete(void* ptr, std::size_t size) noexcept {
            Memory::DeallocatePersistent(ptr, static_cast<Size_t>(size), AllocTag::Object);
        }

        EntityGroupFilter(const UInt64 body_handle, const UInt32 layer, const UInt32 mask,
                          const UnorderedSet<UInt64>* ignored_pairs)
            : m_body_handle(body_handle),
              m_layer(layer),
              m_mask(mask),
              m_ignored_pairs(ignored_pairs) {}

        void updateFilter(const UInt32 layer, const UInt32 mask) {
            m_layer = layer;
            m_mask = mask;
        }

        void setEmitEvents(const Bool emit) { m_emit_events = emit; }
        [[nodiscard]] Bool emitEvents() const { return m_emit_events; }

        Bool CanCollide(const JPH::CollisionGroup& inGroup1, const JPH::CollisionGroup& inGroup2) const override {
            (void)inGroup1;
            const JPH::GroupFilter* other_filter = inGroup2.GetGroupFilter();
            if (other_filter == nullptr) {
                return true;
            }
            const auto* other = static_cast<const EntityGroupFilter*>(other_filter);
            if ((m_layer & other->m_mask) == 0 || (other->m_layer & m_mask) == 0) {
                return false;
            }
            if (m_ignored_pairs != nullptr && m_ignored_pairs == other->m_ignored_pairs) {
                return m_ignored_pairs->find(jolt_util::MakePairKey(m_body_handle, other->m_body_handle)) == m_ignored_pairs->end();
            }
            return true;
        }
    };

} // dodoe
