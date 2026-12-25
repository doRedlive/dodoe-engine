// do@Redlive

#pragma once

#include "dopch.h"

#include "runtime/core/math/math.h"

namespace dodoe {

    namespace body_lock {
        constexpr UInt32 kLinearX{ 1u << 0 };
        constexpr UInt32 kLinearY{ 1u << 1 };
        constexpr UInt32 kLinearZ{ 1u << 2 };
        constexpr UInt32 kAngularX{ 1u << 3 };
        constexpr UInt32 kAngularY{ 1u << 4 };
        constexpr UInt32 kAngularZ{ 1u << 5 };
        constexpr UInt32 kRotation{ kAngularX | kAngularY | kAngularZ };
    } // namespace body_lock

    enum class CombineMode : UInt8 {
        GeometricMean = 0,
        Average = 1,
        Minimum = 2,
        Maximum = 3,
        Multiply = 4
    };

    enum class ContactPhase {
        Begin = 0,
        End = 1,
        Hit = 2
    };

    struct ContactEvent {
        UInt64 body_a{ 0 };
        UInt64 body_b{ 0 };
        Vector3f point{};
        Vector3f normal{};
        Float relative_speed{ 0.0f };
        ContactPhase phase{ ContactPhase::Begin };
    };

    struct Query3dFilter {
        UInt32 layer{ 1 };
        UInt32 mask{ 0xFFFFFFFF };
        UInt64 exclude_body{ 0 };
    };

    struct RaycastHit {
        UInt64 body{ 0 };
        Vector3f point{};
        Vector3f normal{};
        Float fraction{ 0.0f };
    };

    struct ShapeCastHit {
        UInt64 body{ 0 };
        Vector3f point{};
        Vector3f normal{};
        Float fraction{ 0.0f };
    };

    struct OverlapHit {
        UInt64 body{ 0 };
        Vector3f point{};
    };

    enum class RigidBodyType {
        Static = 0,
        Dynamic = 1,
        Kinematic = 2
    };

    struct BodyCreateInfo {
        RigidBodyType type{ RigidBodyType::Static };
        Vector3f position{};
        Quaternion rotation{};
        Float gravity_scale{ 1.0f };
        Float linear_damping{ 0.0f };
        Float angular_damping{ 0.0f };
        Bool lock_rotation{ false };
        Bool is_bullet{ false };
        Float mass_override{ -1.0f };
        Bool enabled{ true };
        UInt64 user_data{ 0 };
        UInt32 motion_lock_flags{ 0 };
        Bool emit_contact_events{ true };
    };

    struct ShapeCreateInfo {
        Vector3f offset{};
        Vector3f rotation{};
        Bool is_sensor{ false };
        UInt32 layer{ 1 };
        UInt32 mask{ 0xFFFFFFFF };
        Float density{ 1.0f };
        Float friction{ 0.5f };
        Float restitution{ 0.0f };
        UInt64 user_data{ 0 };
        CombineMode friction_combine{ CombineMode::GeometricMean };
        CombineMode restitution_combine{ CombineMode::Maximum };
        Float restitution_threshold{ 1.0f };
        Float rolling_friction{ 0.0f };
    };

    struct BoxShapeCreateInfo : ShapeCreateInfo {
        Vector3f half_extents{ 0.5f, 0.5f, 0.5f };
    };

    struct SphereShapeCreateInfo : ShapeCreateInfo {
        Float radius{ 0.5f };
    };

    struct CapsuleShapeCreateInfo : ShapeCreateInfo {
        Float radius{ 0.5f };
        Float half_height{ 0.5f };
    };

    struct CylinderShapeCreateInfo : ShapeCreateInfo {
        Float radius{ 0.5f };
        Float half_height{ 0.5f };
    };

    struct ConvexHullShapeCreateInfo : ShapeCreateInfo {
        DynamicArray<Vector3f> points{};
    };

    struct TriangleMeshShapeCreateInfo : ShapeCreateInfo {
        DynamicArray<Vector3f> vertices{};
        DynamicArray<UInt32> indices{};
        Bool fast_cooking{ false };
        Int32 max_triangles_per_leaf{ 8 };
    };

    struct HeightFieldShapeCreateInfo : ShapeCreateInfo {
        DynamicArray<Float> samples{};
        Int32 sample_count{ 2 };
        Vector3f scale{ 1.0f, 1.0f, 1.0f };
    };

    enum class ConstraintType : UInt8 {
        Fixed = 0,
        Point = 1,
        Distance = 2,
        Hinge = 3,
        Slider = 4,
        SwingTwist = 5
    };

    struct ConstraintCreateInfo {
        ConstraintType type{ ConstraintType::Fixed };
        UInt64 body_a{ 0 };
        UInt64 body_b{ 0 };
        Vector3f anchor_a{};
        Vector3f anchor_b{};
        Vector3f axis_a{ 1.0f, 0.0f, 0.0f };
        Vector3f axis_b{ 1.0f, 0.0f, 0.0f };
        Vector3f normal_a{ 0.0f, 1.0f, 0.0f };
        Vector3f normal_b{ 0.0f, 1.0f, 0.0f };
        Bool enable_limit{ false };
        Float lower_limit{ 0.0f };
        Float upper_limit{ 0.0f };
        Float cone_angle{ 0.5f };
        Bool enable_motor{ false };
        Float motor_velocity{ 0.0f };
        Float motor_max_force{ 0.0f };
        Float spring_frequency{ 0.0f };
        Float spring_damping{ 0.0f };
        Float break_impulse{ 0.0f };
        Bool collide_bodies{ false };
    };

} // dodoe
