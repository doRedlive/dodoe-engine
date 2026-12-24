// do@Redlive

#pragma once

#include "dopch.h"

#include "runtime/core/object/pptr.h"
#include "runtime/core/utils/uuid.h"
#include "runtime/function/world/components/rigidbody_component.h"
#include "runtime/function/world/components/joint3d_component.h"

namespace dodoe {

    class Mesh;
    class PhysicsMaterial;

    struct Body3dSnapshot {
        RigidbodyComponent::BodyType type{};
        Float gravity_scale{ 1.0f };
        Float linear_damping{ 0.0f };
        Float angular_damping{ 0.0f };
        Float mass_override{ -1.0f };
        Bool lock_rotation{ false };
        Bool is_bullet{ false };
        Bool enabled{ true };
        UInt32 motion_lock_flags{ 0 };
        Bool emit_contact_events{ true };
        Bool operator==(const Body3dSnapshot& other) const {
            return type == other.type
                && gravity_scale == other.gravity_scale
                && linear_damping == other.linear_damping
                && angular_damping == other.angular_damping
                && mass_override == other.mass_override
                && lock_rotation == other.lock_rotation
                && is_bullet == other.is_bullet
                && enabled == other.enabled
                && motion_lock_flags == other.motion_lock_flags
                && emit_contact_events == other.emit_contact_events;
        }
    };

    struct BoxShape3dSnapshot {
        Vector3f offset{};
        Vector3f rotation{};
        Vector3f size{};
        Float density{};
        Float friction{};
        Float restitution{};
        Bool is_sensor{};
        UInt32 layer{};
        UInt32 mask{};
        PPtr<PhysicsMaterial> material{};
        Bool material_applied{};
        Bool operator==(const BoxShape3dSnapshot& other) const {
            return offset == other.offset
                && rotation == other.rotation
                && size == other.size
                && density == other.density
                && friction == other.friction
                && restitution == other.restitution
                && is_sensor == other.is_sensor
                && layer == other.layer
                && mask == other.mask
                && material == other.material
                && material_applied == other.material_applied;
        }
    };

    struct SphereShape3dSnapshot {
        Vector3f offset{};
        Vector3f rotation{};
        Float radius{};
        Float density{};
        Float friction{};
        Float restitution{};
        Bool is_sensor{};
        UInt32 layer{};
        UInt32 mask{};
        PPtr<PhysicsMaterial> material{};
        Bool material_applied{};
        Bool operator==(const SphereShape3dSnapshot& other) const {
            return offset == other.offset
                && rotation == other.rotation
                && radius == other.radius
                && density == other.density
                && friction == other.friction
                && restitution == other.restitution
                && is_sensor == other.is_sensor
                && layer == other.layer
                && mask == other.mask
                && material == other.material
                && material_applied == other.material_applied;
        }
    };

    struct CapsuleShape3dSnapshot {
        Vector3f offset{};
        Vector3f rotation{};
        Float radius{};
        Float half_height{};
        Float density{};
        Float friction{};
        Float restitution{};
        Bool is_sensor{};
        UInt32 layer{};
        UInt32 mask{};
        PPtr<PhysicsMaterial> material{};
        Bool material_applied{};
        Bool operator==(const CapsuleShape3dSnapshot& other) const {
            return offset == other.offset
                && rotation == other.rotation
                && radius == other.radius
                && half_height == other.half_height
                && density == other.density
                && friction == other.friction
                && restitution == other.restitution
                && is_sensor == other.is_sensor
                && layer == other.layer
                && mask == other.mask
                && material == other.material
                && material_applied == other.material_applied;
        }
    };

    struct CylinderShape3dSnapshot {
        Vector3f offset{};
        Vector3f rotation{};
        Float radius{};
        Float half_height{};
        Float density{};
        Float friction{};
        Float restitution{};
        Bool is_sensor{};
        UInt32 layer{};
        UInt32 mask{};
        PPtr<PhysicsMaterial> material{};
        Bool material_applied{};
        Bool operator==(const CylinderShape3dSnapshot& other) const {
            return offset == other.offset
                && rotation == other.rotation
                && radius == other.radius
                && half_height == other.half_height
                && density == other.density
                && friction == other.friction
                && restitution == other.restitution
                && is_sensor == other.is_sensor
                && layer == other.layer
                && mask == other.mask
                && material == other.material
                && material_applied == other.material_applied;
        }
    };

    struct ConvexHullShape3dSnapshot {
        Vector3f offset{};
        Vector3f rotation{};
        DynamicArray<Vector3f> points{};
        Float density{};
        Float friction{};
        Float restitution{};
        Bool is_sensor{};
        UInt32 layer{};
        UInt32 mask{};
        PPtr<PhysicsMaterial> material{};
        Bool material_applied{};
        Bool operator==(const ConvexHullShape3dSnapshot& other) const {
            if (points.size() != other.points.size()) {
                return false;
            }
            for (Size_t i = 0; i < points.size(); ++i) {
                if (points[i] != other.points[i]) {
                    return false;
                }
            }
            return offset == other.offset
                && rotation == other.rotation
                && density == other.density
                && friction == other.friction
                && restitution == other.restitution
                && is_sensor == other.is_sensor
                && layer == other.layer
                && mask == other.mask
                && material == other.material
                && material_applied == other.material_applied;
        }
    };

    struct MeshShape3dSnapshot {
        PPtr<Mesh> mesh{};
        Bool convex{};
        Vector3f offset{};
        Vector3f rotation{};
        Float density{};
        Float friction{};
        Float restitution{};
        Bool is_sensor{};
        UInt32 layer{};
        UInt32 mask{};
        PPtr<PhysicsMaterial> material{};
        Bool material_applied{};
        Bool operator==(const MeshShape3dSnapshot& other) const {
            return mesh == other.mesh
                && convex == other.convex
                && offset == other.offset
                && rotation == other.rotation
                && density == other.density
                && friction == other.friction
                && restitution == other.restitution
                && is_sensor == other.is_sensor
                && layer == other.layer
                && mask == other.mask
                && material == other.material
                && material_applied == other.material_applied;
        }
    };

    struct Joint3DSnapshot {
        Joint3DComponent::JointType type{};
        UUID target_entity{ UUID(0) };
        Vector3f local_anchor_a{};
        Vector3f local_anchor_b{};
        Vector3f axis_a{};
        Vector3f axis_b{};
        Vector3f normal_a{};
        Vector3f normal_b{};
        Bool enable_limit{};
        Float lower_limit{};
        Float upper_limit{};
        Float cone_angle{};
        Bool enable_motor{};
        Float motor_velocity{};
        Float motor_max_force{};
        Float spring_frequency{};
        Float spring_damping{};
        Float break_impulse{};
        Bool collide_bodies{};
        Bool operator==(const Joint3DSnapshot& other) const {
            return type == other.type
                && target_entity == other.target_entity
                && local_anchor_a == other.local_anchor_a
                && local_anchor_b == other.local_anchor_b
                && axis_a == other.axis_a
                && axis_b == other.axis_b
                && normal_a == other.normal_a
                && normal_b == other.normal_b
                && enable_limit == other.enable_limit
                && lower_limit == other.lower_limit
                && upper_limit == other.upper_limit
                && cone_angle == other.cone_angle
                && enable_motor == other.enable_motor
                && motor_velocity == other.motor_velocity
                && motor_max_force == other.motor_max_force
                && spring_frequency == other.spring_frequency
                && spring_damping == other.spring_damping
                && break_impulse == other.break_impulse
                && collide_bodies == other.collide_bodies;
        }
    };

    struct Transform3dSnapshot {
        Vector3f position{};
        Vector3f rotation{};
        Bool operator==(const Transform3dSnapshot& other) const {
            return position == other.position
                && rotation == other.rotation;
        }
    };

} // dodoe
