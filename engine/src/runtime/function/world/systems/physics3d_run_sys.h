// do@Redlive

#pragma once

#include "dopch.h"

#include "system.h"
#include "runtime/function/physics/physics3d_backend.h"

namespace dodoe {

    class Physics3dRunSystem : public System {
        Physics3DBackend m_backend{};

    public:
        ~Physics3dRunSystem() override;

        [[nodiscard]] SystemAccess getAccess() const override;
        void start(Registry& reg) override;
        void update(Registry& reg, float dt) override;
        void finalize(Registry& reg) override;

        [[nodiscard]] UInt64 getBodyHandle(Registry& reg, const Entity& entity) const;
        [[nodiscard]] Vector3f getBodyPosition(Registry& reg, const Entity& entity) const;
        [[nodiscard]] Vector3f getBodyLinearVelocity(Registry& reg, const Entity& entity) const;
        [[nodiscard]] Vector3f getBodyAngularVelocity(Registry& reg, const Entity& entity) const;
        void takeCollisionEvents(Registry& reg, DynamicArray<CollisionEvent>& out_events);
        void raycast(Registry& reg, const Vector3f& origin, const Vector3f& direction, Float max_distance,
                     const Query3dFilter& filter, DynamicArray<RaycastHit3d>& out_hits) const;
        void sphereCast(Registry& reg, const Vector3f& origin, Float radius, const Vector3f& direction, Float max_distance,
                        const Query3dFilter& filter, DynamicArray<ShapeCastHit3d>& out_hits) const;
        void boxCast(Registry& reg, const Vector3f& origin, const Vector3f& half_extents, const Quaternion& rotation,
                     const Vector3f& direction, Float max_distance,
                     const Query3dFilter& filter, DynamicArray<ShapeCastHit3d>& out_hits) const;
        void overlapBox(Registry& reg, const Vector3f& center, const Vector3f& half_extents, const Quaternion& rotation,
                        const Query3dFilter& filter, DynamicArray<UInt32>& out_entities) const;
        void overlapSphere(Registry& reg, const Vector3f& center, Float radius,
                           const Query3dFilter& filter, DynamicArray<UInt32>& out_entities) const;
        void ignoreCollision(Registry& reg, const Entity& a, const Entity& b, Bool ignore);
        void setDebugDraw(Bool enabled);
        void getStats(Registry& reg, PhysicsStats& out_stats) const;

        UInt64 createStaticBoxCompound(Registry& reg, const DynamicArray<StaticBoxShape3d>& boxes, UInt32 layer, UInt32 mask);
        UInt64 createStaticTriangleMesh(Registry& reg, const DynamicArray<Vector3f>& vertices, const DynamicArray<UInt32>& indices,
                                        UInt32 layer, UInt32 mask, Bool fast_cooking = false, Int32 max_triangles_per_leaf = 8);
        UInt64 createStaticConvexHull(Registry& reg, const DynamicArray<Vector3f>& points, UInt32 layer, UInt32 mask);
        void destroyStaticCollider(Registry& reg, UInt64 handle);
    };

} // dodoe
