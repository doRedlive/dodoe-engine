// do@Redlive

#include "physics_shape_builder.h"

#include "physics_jolt_util.h"

#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/CompoundShape.h>
#include <Jolt/Physics/Collision/Shape/ConvexHullShape.h>
#include <Jolt/Physics/Collision/Shape/CylinderShape.h>
#include <Jolt/Physics/Collision/Shape/HeightFieldShape.h>
#include <Jolt/Physics/Collision/Shape/MeshShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/Collision/Shape/StaticCompoundShape.h>

namespace dodoe {

    namespace {

        JPH::ShapeRefC FinishShapeSettings(JPH::ShapeSettings& settings) {
            JPH::ShapeSettings::ShapeResult result = settings.Create();
            if (!result.IsValid()) {
                DO_ERROR("Physics shape creation failed: {}", result.GetError().c_str());
                return {};
            }
            return result.Get();
        }

        JPH::PhysicsMaterialList MakeMaterialList(const ShapeCreateInfo& info) {
            JPH::PhysicsMaterialList materials;
            materials.push_back(jolt_util::MakePhysicsMaterial(info));
            return materials;
        }

    } // namespace

    JPH::ShapeRefC PhysicsShapeBuilder::CreateBox(const BoxShapeCreateInfo& info, const UInt64 entity_key) {
        if (info.half_extents.x <= 0.0f || info.half_extents.y <= 0.0f || info.half_extents.z <= 0.0f) {
            return {};
        }
        JPH::BoxShapeSettings settings(JPH::Vec3(info.half_extents.x, info.half_extents.y, info.half_extents.z));
        settings.SetDensity(info.density);
        settings.mUserData = jolt_util::MakeShapeUserData(info.is_sensor, entity_key);
        settings.mMaterial = jolt_util::MakePhysicsMaterial(info);
        settings.SetEmbedded();
        return FinishShapeSettings(settings);
    }

    JPH::ShapeRefC PhysicsShapeBuilder::CreateSphere(const SphereShapeCreateInfo& info, const UInt64 entity_key) {
        if (info.radius <= 0.0f) {
            return {};
        }
        JPH::SphereShapeSettings settings(info.radius);
        settings.SetDensity(info.density);
        settings.mUserData = jolt_util::MakeShapeUserData(info.is_sensor, entity_key);
        settings.mMaterial = jolt_util::MakePhysicsMaterial(info);
        settings.SetEmbedded();
        return FinishShapeSettings(settings);
    }

    JPH::ShapeRefC PhysicsShapeBuilder::CreateCapsule(const CapsuleShapeCreateInfo& info, const UInt64 entity_key) {
        if (info.radius <= 0.0f || info.half_height < 0.0f) {
            return {};
        }
        JPH::CapsuleShapeSettings settings(info.half_height, info.radius);
        settings.SetDensity(info.density);
        settings.mUserData = jolt_util::MakeShapeUserData(info.is_sensor, entity_key);
        settings.mMaterial = jolt_util::MakePhysicsMaterial(info);
        settings.SetEmbedded();
        return FinishShapeSettings(settings);
    }

    JPH::ShapeRefC PhysicsShapeBuilder::CreateCylinder(const CylinderShapeCreateInfo& info, const UInt64 entity_key) {
        if (info.radius <= 0.0f || info.half_height <= 0.0f) {
            return {};
        }
        JPH::CylinderShapeSettings settings(info.half_height, info.radius);
        settings.SetDensity(info.density);
        settings.mUserData = jolt_util::MakeShapeUserData(info.is_sensor, entity_key);
        settings.mMaterial = jolt_util::MakePhysicsMaterial(info);
        settings.SetEmbedded();
        return FinishShapeSettings(settings);
    }

    JPH::ShapeRefC PhysicsShapeBuilder::CreateConvexHull(const ConvexHullShapeCreateInfo& info, const UInt64 entity_key) {
        if (info.points.size() < 4) {
            return {};
        }
        JPH::Array<JPH::Vec3> points;
        points.reserve(info.points.size());
        for (const Vector3f& point : info.points) {
            points.push_back(jolt_util::ToVec3(point));
        }
        JPH::ConvexHullShapeSettings settings(points);
        settings.SetDensity(info.density);
        settings.mUserData = jolt_util::MakeShapeUserData(info.is_sensor, entity_key);
        settings.mMaterial = jolt_util::MakePhysicsMaterial(info);
        settings.SetEmbedded();
        return FinishShapeSettings(settings);
    }

    JPH::ShapeRefC PhysicsShapeBuilder::CreateTriangleMesh(const TriangleMeshShapeCreateInfo& info, const UInt64 entity_key) {
        if (info.vertices.empty() || info.indices.size() < 3 || (info.indices.size() % 3) != 0) {
            return {};
        }
        JPH::VertexList vertices;
        vertices.reserve(info.vertices.size());
        for (const Vector3f& vertex : info.vertices) {
            vertices.push_back(JPH::Float3(vertex.x, vertex.y, vertex.z));
        }
        JPH::IndexedTriangleList triangles;
        triangles.reserve(info.indices.size() / 3);
        for (Size_t i = 0; i < info.indices.size(); i += 3) {
            const UInt32 i0 = info.indices[i];
            const UInt32 i1 = info.indices[i + 1];
            const UInt32 i2 = info.indices[i + 2];
            if (i0 >= info.vertices.size() || i1 >= info.vertices.size() || i2 >= info.vertices.size()) {
                return {};
            }
            triangles.push_back(JPH::IndexedTriangle(i0, i1, i2, 0));
        }
        JPH::MeshShapeSettings settings(std::move(vertices), std::move(triangles), MakeMaterialList(info));
        settings.mUserData = jolt_util::MakeShapeUserData(info.is_sensor, entity_key);
        settings.mBuildQuality = info.fast_cooking
            ? JPH::MeshShapeSettings::EBuildQuality::FavorBuildSpeed
            : JPH::MeshShapeSettings::EBuildQuality::FavorRuntimePerformance;
        settings.mMaxTrianglesPerLeaf = static_cast<JPH::uint>(std::clamp<Int32>(info.max_triangles_per_leaf, 1, 8));
        settings.SetEmbedded();
        return FinishShapeSettings(settings);
    }

    JPH::ShapeRefC PhysicsShapeBuilder::CreateHeightField(const HeightFieldShapeCreateInfo& info, const UInt64 entity_key) {
        if (info.sample_count < 2 || info.samples.size() < static_cast<Size_t>(info.sample_count) * static_cast<Size_t>(info.sample_count)) {
            return {};
        }
        JPH::HeightFieldShapeSettings settings(
            info.samples.data(),
            jolt_util::ToVec3(info.offset),
            jolt_util::ToVec3(info.scale),
            static_cast<JPH::uint32>(info.sample_count),
            nullptr,
            MakeMaterialList(info));
        settings.mUserData = jolt_util::MakeShapeUserData(info.is_sensor, entity_key);
        settings.SetEmbedded();
        return FinishShapeSettings(settings);
    }

    JPH::ShapeRefC PhysicsShapeBuilder::BuildCompound(const DynamicArray<PhysicsShapeRecord>& shapes) {
        if (shapes.empty()) {
            return {};
        }

        JPH::StaticCompoundShapeSettings settings;
        JPH::uint added = 0;
        for (const PhysicsShapeRecord& record : shapes) {
            if (!record.shape) {
                continue;
            }
            settings.AddShape(jolt_util::ToVec3(record.offset), jolt_util::ToQuat(record.rotation), record.shape.GetPtr());
            ++added;
        }
        if (added == 0) {
            return {};
        }

        return FinishShapeSettings(settings);
    }

} // dodoe
