// do@Redlive

#include "physics3d_run_sys.h"

namespace dodoe {

    Physics3dRunSystem::~Physics3dRunSystem() = default;

    SystemAccess Physics3dRunSystem::getAccess() const {
        return SystemAccessBuilder{}
            .readsComponents<RigidbodyComponent, BoxColliderComponent, SphereColliderComponent, CapsuleColliderComponent,
                             CylinderColliderComponent, ConvexHullColliderComponent, MeshColliderComponent, Joint3DComponent,
                             SetVelocityRequest, SetAngularVelocityRequest, ApplyForceRequest, ApplyForceAtPointRequest,
                             ApplyTorqueRequest, ApplyImpulseRequest, ApplyImpulseAtPointRequest, ApplyAngularImpulseRequest,
                             TeleportRequest, AnimationPoseComponent, AnimationDriveModeComponent, BoneAttachmentComponent,
                             MeshRendererComponent, ActiveComponent, HierarchyComponent>()
            .writesComponents<TransformComponent, SetVelocityRequest, SetAngularVelocityRequest, ApplyForceRequest,
                              ApplyForceAtPointRequest, ApplyTorqueRequest, ApplyImpulseRequest, ApplyImpulseAtPointRequest,
                              ApplyAngularImpulseRequest, TeleportRequest, AnimationPoseComponent, MeshRendererComponent>()
            .hasStructuralChanges(true)
            .build();
    }

    void Physics3dRunSystem::start(Registry& reg) {
        m_backend.attach(reg);
    }

    void Physics3dRunSystem::update(Registry& reg, const float dt) {
        DO_PROFILE_SCOPE_CATEGORY("Physics3dRunSystem::update", "frame");
        (void)dt;
        m_backend.sync(reg);
    }

    void Physics3dRunSystem::finalize(Registry& reg) {
        m_backend.detach(reg);
    }

    UInt64 Physics3dRunSystem::getBodyHandle(Registry& reg, const Entity& entity) const {
        return m_backend.getBodyHandle(reg, entity);
    }

    Vector3f Physics3dRunSystem::getBodyPosition(Registry& reg, const Entity& entity) const {
        return m_backend.getBodyPosition(reg, entity);
    }

    Vector3f Physics3dRunSystem::getBodyLinearVelocity(Registry& reg, const Entity& entity) const {
        return m_backend.getBodyLinearVelocity(reg, entity);
    }

    Vector3f Physics3dRunSystem::getBodyAngularVelocity(Registry& reg, const Entity& entity) const {
        return m_backend.getBodyAngularVelocity(reg, entity);
    }

    void Physics3dRunSystem::takeCollisionEvents(Registry& reg, DynamicArray<CollisionEvent>& out_events) {
        m_backend.takeCollisionEvents(reg, out_events);
    }

    void Physics3dRunSystem::raycast(Registry& reg, const Vector3f& origin, const Vector3f& direction, const Float max_distance,
                                     const Query3dFilter& filter, DynamicArray<RaycastHit3d>& out_hits) const {
        m_backend.raycast(reg, origin, direction, max_distance, filter, out_hits);
    }

    void Physics3dRunSystem::sphereCast(Registry& reg, const Vector3f& origin, const Float radius, const Vector3f& direction,
                                        const Float max_distance, const Query3dFilter& filter,
                                        DynamicArray<ShapeCastHit3d>& out_hits) const {
        m_backend.sphereCast(reg, origin, radius, direction, max_distance, filter, out_hits);
    }

    void Physics3dRunSystem::boxCast(Registry& reg, const Vector3f& origin, const Vector3f& half_extents,
                                     const Quaternion& rotation, const Vector3f& direction, const Float max_distance,
                                     const Query3dFilter& filter, DynamicArray<ShapeCastHit3d>& out_hits) const {
        m_backend.boxCast(reg, origin, half_extents, rotation, direction, max_distance, filter, out_hits);
    }

    void Physics3dRunSystem::overlapBox(Registry& reg, const Vector3f& center, const Vector3f& half_extents, const Quaternion& rotation,
                                        const Query3dFilter& filter, DynamicArray<UInt32>& out_entities) const {
        m_backend.overlapBox(reg, center, half_extents, rotation, filter, out_entities);
    }

    void Physics3dRunSystem::overlapSphere(Registry& reg, const Vector3f& center, const Float radius,
                                           const Query3dFilter& filter, DynamicArray<UInt32>& out_entities) const {
        m_backend.overlapSphere(reg, center, radius, filter, out_entities);
    }

    void Physics3dRunSystem::ignoreCollision(Registry& reg, const Entity& a, const Entity& b, const Bool ignore) {
        m_backend.ignoreCollision(reg, a, b, ignore);
    }

    void Physics3dRunSystem::setDebugDraw(const Bool enabled) {
        m_backend.setDebugDraw(enabled);
    }

    void Physics3dRunSystem::getStats(Registry& reg, PhysicsStats& out_stats) const {
        m_backend.getStats(reg, out_stats);
    }

    UInt64 Physics3dRunSystem::createStaticBoxCompound(Registry& reg, const DynamicArray<StaticBoxShape3d>& boxes, const UInt32 layer, const UInt32 mask) {
        return m_backend.createStaticBoxCompound(reg, boxes, layer, mask);
    }

    UInt64 Physics3dRunSystem::createStaticTriangleMesh(Registry& reg, const DynamicArray<Vector3f>& vertices, const DynamicArray<UInt32>& indices,
                                                       const UInt32 layer, const UInt32 mask, const Bool fast_cooking,
                                                       const Int32 max_triangles_per_leaf) {
        return m_backend.createStaticTriangleMesh(reg, vertices, indices, layer, mask, fast_cooking, max_triangles_per_leaf);
    }

    UInt64 Physics3dRunSystem::createStaticConvexHull(Registry& reg, const DynamicArray<Vector3f>& points, const UInt32 layer, const UInt32 mask) {
        return m_backend.createStaticConvexHull(reg, points, layer, mask);
    }

    void Physics3dRunSystem::destroyStaticCollider(Registry& reg, const UInt64 handle) {
        m_backend.destroyStaticCollider(reg, handle);
    }

} // dodoe
