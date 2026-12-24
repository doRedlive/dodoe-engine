// do@Redlive

#pragma once

#include "dopch.h"

#include "runtime/core/utils/uuid.h"
#include "runtime/function/world/components/rigidbody2d_component.h"

namespace dodoe {

    struct Body2dSnapshot {
        Rigidbody2DComponent::BodyType type{};
        Float gravity_scale{};
        Float linear_drag{};
        Float angular_drag{};
        Bool fixed_rotation{};
        Bool operator==(const Body2dSnapshot& other) const {
            return type == other.type
                && gravity_scale == other.gravity_scale
                && linear_drag == other.linear_drag
                && angular_drag == other.angular_drag
                && fixed_rotation == other.fixed_rotation;
        }
    };

    struct Transform2dSnapshot {
        Vector3f position{};
        Vector3f rotation{};
        Bool operator==(const Transform2dSnapshot& other) const {
            return position == other.position
                && rotation == other.rotation;
        }
    };

    struct BoxShape2dSnapshot {
        Vector2f offset{};
        Vector2f size{};
        Float density{};
        Float friction{};
        Float restitution{};
        Bool is_sensor{};
        UInt32 layer{};
        UInt32 mask{};
        Bool operator==(const BoxShape2dSnapshot& other) const {
            return offset == other.offset
                && size == other.size
                && density == other.density
                && friction == other.friction
                && restitution == other.restitution
                && is_sensor == other.is_sensor
                && layer == other.layer
                && mask == other.mask;
        }
    };

    struct CircleShape2dSnapshot {
        Vector2f offset{};
        Float radius{};
        Float density{};
        Float friction{};
        Float restitution{};
        Bool is_sensor{};
        UInt32 layer{};
        UInt32 mask{};
        Bool operator==(const CircleShape2dSnapshot& other) const {
            return offset == other.offset
                && radius == other.radius
                && density == other.density
                && friction == other.friction
                && restitution == other.restitution
                && is_sensor == other.is_sensor
                && layer == other.layer
                && mask == other.mask;
        }
    };

    struct CapsuleShape2dSnapshot {
        Vector2f offset{};
        Vector2f size{};
        Float radius{};
        Float density{};
        Float friction{};
        Float restitution{};
        Bool is_sensor{};
        UInt32 layer{};
        UInt32 mask{};
        Bool operator==(const CapsuleShape2dSnapshot& other) const {
            return offset == other.offset
                && size == other.size
                && radius == other.radius
                && density == other.density
                && friction == other.friction
                && restitution == other.restitution
                && is_sensor == other.is_sensor
                && layer == other.layer
                && mask == other.mask;
        }
    };

    struct EdgeShape2dSnapshot {
        Vector2f offset{};
        DynamicArray<Vector2f> points{};
        Float friction{};
        Float restitution{};
        Bool is_sensor{};
        UInt32 layer{};
        UInt32 mask{};
        Bool operator==(const EdgeShape2dSnapshot& other) const {
            if (points.size() != other.points.size()) return false;
            for (Size_t i = 0; i < points.size(); ++i) {
                if (points[i] != other.points[i]) return false;
            }
            return offset == other.offset
                && friction == other.friction
                && restitution == other.restitution
                && is_sensor == other.is_sensor
                && layer == other.layer
                && mask == other.mask;
        }
    };

    struct PolygonShape2dSnapshot {
        Vector2f offset{};
        DynamicArray<Vector2f> points{};
        Float density{};
        Float friction{};
        Float restitution{};
        Bool is_sensor{};
        UInt32 layer{};
        UInt32 mask{};
        Bool operator==(const PolygonShape2dSnapshot& other) const {
            if (points.size() != other.points.size()) return false;
            for (Size_t i = 0; i < points.size(); ++i) {
                if (points[i] != other.points[i]) return false;
            }
            return offset == other.offset
                && density == other.density
                && friction == other.friction
                && restitution == other.restitution
                && is_sensor == other.is_sensor
                && layer == other.layer
                && mask == other.mask;
        }
    };

    struct DistanceJoint2dSnapshot {
        UUID target_entity{ UUID(0) };
        Vector2f local_anchor_a{};
        Vector2f local_anchor_b{};
        Float length{};
        Float frequency{};
        Float damping_ratio{};
        Bool operator==(const DistanceJoint2dSnapshot& other) const {
            return target_entity == other.target_entity
                && local_anchor_a == other.local_anchor_a
                && local_anchor_b == other.local_anchor_b
                && length == other.length
                && frequency == other.frequency
                && damping_ratio == other.damping_ratio;
        }
    };

    struct RevoluteJoint2dSnapshot {
        UUID target_entity{ UUID(0) };
        Vector2f local_anchor_a{};
        Vector2f local_anchor_b{};
        Bool enable_limit{};
        Float lower_angle{};
        Float upper_angle{};
        Bool enable_motor{};
        Float motor_speed{};
        Float max_motor_torque{};
        Bool operator==(const RevoluteJoint2dSnapshot& other) const {
            return target_entity == other.target_entity
                && local_anchor_a == other.local_anchor_a
                && local_anchor_b == other.local_anchor_b
                && enable_limit == other.enable_limit
                && lower_angle == other.lower_angle
                && upper_angle == other.upper_angle
                && enable_motor == other.enable_motor
                && motor_speed == other.motor_speed
                && max_motor_torque == other.max_motor_torque;
        }
    };

    struct FixedJoint2dSnapshot {
        UUID target_entity{ UUID(0) };
        Vector2f local_anchor_a{};
        Vector2f local_anchor_b{};
        Float frequency{};
        Float damping_ratio{};
        Bool operator==(const FixedJoint2dSnapshot& other) const {
            return target_entity == other.target_entity
                && local_anchor_a == other.local_anchor_a
                && local_anchor_b == other.local_anchor_b
                && frequency == other.frequency
                && damping_ratio == other.damping_ratio;
        }
    };

    struct SliderJoint2dSnapshot {
        UUID target_entity{ UUID(0) };
        Vector2f local_anchor_a{};
        Vector2f local_anchor_b{};
        Vector2f axis{};
        Bool enable_limit{};
        Float lower_translation{};
        Float upper_translation{};
        Bool enable_motor{};
        Float motor_speed{};
        Float max_motor_force{};
        Bool operator==(const SliderJoint2dSnapshot& other) const {
            return target_entity == other.target_entity
                && local_anchor_a == other.local_anchor_a
                && local_anchor_b == other.local_anchor_b
                && axis == other.axis
                && enable_limit == other.enable_limit
                && lower_translation == other.lower_translation
                && upper_translation == other.upper_translation
                && enable_motor == other.enable_motor
                && motor_speed == other.motor_speed
                && max_motor_force == other.max_motor_force;
        }
    };

    struct WheelJoint2dSnapshot {
        UUID target_entity{ UUID(0) };
        Vector2f local_anchor_a{};
        Vector2f local_anchor_b{};
        Vector2f axis{};
        Float frequency{};
        Float damping_ratio{};
        Bool enable_limit{};
        Float lower_translation{};
        Float upper_translation{};
        Bool enable_motor{};
        Float motor_speed{};
        Float max_motor_torque{};
        Bool operator==(const WheelJoint2dSnapshot& other) const {
            return target_entity == other.target_entity
                && local_anchor_a == other.local_anchor_a
                && local_anchor_b == other.local_anchor_b
                && axis == other.axis
                && frequency == other.frequency
                && damping_ratio == other.damping_ratio
                && enable_limit == other.enable_limit
                && lower_translation == other.lower_translation
                && upper_translation == other.upper_translation
                && enable_motor == other.enable_motor
                && motor_speed == other.motor_speed
                && max_motor_torque == other.max_motor_torque;
        }
    };

} // dodoe
