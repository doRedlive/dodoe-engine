// do@Redlive

#pragma once

#include "dopch.h"

#include "physics_types.h"

#include <Jolt/Jolt.h>

#include <Jolt/Physics/Collision/Shape/Shape.h>

namespace dodoe {

    struct PhysicsShapeRecord {
        UInt64 handle{ 0 };
        JPH::ShapeRefC shape{};
        Vector3f offset{};
        Vector3f rotation_euler{};
        Quaternion rotation{ 1.0f, 0.0f, 0.0f, 0.0f };
        Bool is_sensor{ false };
        UInt32 layer{ 1 };
        UInt32 mask{ 0xFFFFFFFF };
        Float density{ 1.0f };
        Float friction{ 0.5f };
        Float restitution{ 0.0f };
        Float rolling_friction{ 0.0f };
        UInt64 user_data{ 0 };
    };

    class PhysicsShapeBuilder {
    public:
        PhysicsShapeBuilder() = delete;

        [[nodiscard]] static JPH::ShapeRefC CreateBox(const BoxShapeCreateInfo& info, UInt64 entity_key);
        [[nodiscard]] static JPH::ShapeRefC CreateSphere(const SphereShapeCreateInfo& info, UInt64 entity_key);
        [[nodiscard]] static JPH::ShapeRefC CreateCapsule(const CapsuleShapeCreateInfo& info, UInt64 entity_key);
        [[nodiscard]] static JPH::ShapeRefC CreateCylinder(const CylinderShapeCreateInfo& info, UInt64 entity_key);
        [[nodiscard]] static JPH::ShapeRefC CreateConvexHull(const ConvexHullShapeCreateInfo& info, UInt64 entity_key);
        [[nodiscard]] static JPH::ShapeRefC CreateTriangleMesh(const TriangleMeshShapeCreateInfo& info, UInt64 entity_key);
        [[nodiscard]] static JPH::ShapeRefC CreateHeightField(const HeightFieldShapeCreateInfo& info, UInt64 entity_key);
        [[nodiscard]] static JPH::ShapeRefC BuildCompound(const DynamicArray<PhysicsShapeRecord>& shapes);
    };

} // dodoe
