// do@Redlive

#pragma once

#include "dopch.h"

#include "physics3d_snapshots.h"
#include "physics_world.h"
#include "runtime/function/world/components.h"
#include "runtime/function/world/entity.h"
#include "runtime/function/world/registry.h"
#include "runtime/function/world/registry_connection.h"

namespace dodoe {

    class Scene;

    struct CollisionEvent {
        UInt32 entity_a{ 0 };
        UInt32 entity_b{ 0 };
        Vector3f point{};
        Vector3f normal{};
        Float relative_speed{ 0.0f };
        Bool is_sensor{ false };
        ContactPhase phase{ ContactPhase::Begin };
    };

    struct RaycastHit3d {
        UInt32 entity{ 0 };
        Vector3f point{};
        Vector3f normal{};
        Float fraction{ 0.0f };
        // Non-zero when the hit is a static collider created via createStatic* (entity is 0 then).
        UInt64 static_collider{ 0 };
    };

    struct ShapeCastHit3d {
        UInt32 entity{ 0 };
        Vector3f point{};
        Vector3f normal{};
        Float fraction{ 0.0f };
        // Non-zero when the hit is a static collider created via createStatic* (entity is 0 then).
        UInt64 static_collider{ 0 };
    };

    struct PhysicsStats {
        UInt32 step_count{ 0 };
        UInt32 active_body_count{ 0 };
        UInt32 static_collider_count{ 0 };
        Float raycast_ms{ 0.0f };
    };

    // Body user_data encoding so queries can tell ECS-entity bodies apart from static colliders.
    // Entity keys may legitimately be 0, so an explicit tag bit is required for both kinds.
    namespace physics_body_tag {
        constexpr UInt64 kStaticColliderFlag = 1ull << 32;
        constexpr UInt64 kEntityFlag = 1ull << 33;
        constexpr UInt64 kKeyMask = 0xFFFFFFFFull;

        inline UInt64 makeEntityUserData(const UInt32 entity_key) { return kEntityFlag | static_cast<UInt64>(entity_key); }
        inline UInt64 makeStaticColliderUserData(const UInt64 handle) { return kStaticColliderFlag | (handle & kKeyMask); }
        inline Bool isStaticCollider(const UInt64 user_data) { return (user_data & kStaticColliderFlag) != 0; }
        inline Bool isEntity(const UInt64 user_data) { return (user_data & kEntityFlag) != 0; }
        inline UInt32 entityKey(const UInt64 user_data) { return static_cast<UInt32>(user_data & kKeyMask); }
        inline UInt64 staticColliderHandle(const UInt64 user_data) { return user_data & kKeyMask; }
    }

    // Box shape described in body-local space; used by static compound bodies that are not backed by ECS entities.
    struct StaticBoxShape3d {
        Vector3f offset{};
        Vector3f half_extents{ 0.5f, 0.5f, 0.5f };
    };

    class Physics3DBackend {
    private:
        enum class MeshShapeStatus : UInt8 {
            None,
            Built,
            PendingLoad,
            Failed,
            Disallowed
        };

        struct EntityPhysicsState {
            UInt64 body{ 0 };
            UInt64 box_shape{ 0 };
            UInt64 sphere_shape{ 0 };
            UInt64 capsule_shape{ 0 };
            UInt64 cylinder_shape{ 0 };
            UInt64 convex_hull_shape{ 0 };
            UInt64 mesh_shape{ 0 };
            Vector3f scale{ 1.0f, 1.0f, 1.0f };
            Body3dSnapshot body_snapshot{};
            BoxShape3dSnapshot box_snapshot{};
            SphereShape3dSnapshot sphere_snapshot{};
            CapsuleShape3dSnapshot capsule_snapshot{};
            CylinderShape3dSnapshot cylinder_snapshot{};
            ConvexHullShape3dSnapshot convex_hull_snapshot{};
            MeshShape3dSnapshot mesh_snapshot{};
            MeshShape3dSnapshot mesh_attempt_snapshot{};
            MeshShapeStatus mesh_status{ MeshShapeStatus::None };
            String mesh_failure{};
            Transform3dSnapshot last_transform{};
        };

        struct RagdollRuntime {
            Entity entity{};
            DynamicArray<UInt64> bodies{};
            DynamicArray<UInt64> constraints{};
            Size_t node_count{ 0 };
        };

        struct StaticColliderRecord {
            UInt64 body{ 0 };
            Registry* owner{ nullptr };
            const PhysicsWorld* world{ nullptr };
        };

        struct State {
            Scene* scene_context{ nullptr };
            UnorderedMap<UInt32, EntityPhysicsState> entities{};
            UnorderedMap<UInt32, UInt64> joint_umap{};
            UnorderedMap<UInt32, Joint3DSnapshot> joint_snapshot_umap{};
            UnorderedSet<UInt32> broken_joint_keys{};
            UnorderedMap<UInt32, RagdollRuntime> ragdolls{};
            DynamicArray<CollisionEvent> collision_events{};
            ComponentConnection rb3d_construct{};
            ComponentConnection rb3d_destroy{};
            ComponentConnection box_construct{};
            ComponentConnection box_destroy{};
            ComponentConnection sphere_construct{};
            ComponentConnection sphere_destroy{};
            ComponentConnection capsule_construct{};
            ComponentConnection capsule_destroy{};
            ComponentConnection cylinder_construct{};
            ComponentConnection cylinder_destroy{};
            ComponentConnection convex_hull_construct{};
            ComponentConnection convex_hull_destroy{};
            ComponentConnection mesh_construct{};
            ComponentConnection mesh_destroy{};
            ComponentConnection joint_construct{};
            ComponentConnection joint_destroy{};
        };

        UnorderedMap<Registry*, State> m_registry_state_umap{};
        UnorderedMap<UInt64, StaticColliderRecord> m_static_colliders{};
        UInt64 m_next_static_collider{ 1 };
        Bool m_debug_draw{ false };
        mutable Float m_last_raycast_ms{ 0.0f };

    public:
        void attach(Registry& reg);
        void detach(Registry& reg);
        void sync(Registry& reg);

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

        // Static colliders built directly in the physics world (no ECS entity, no per-frame sync cost).
        // Handles follow Unity-style MeshCollider/CompoundCollider usage: one physics body per chunk.
        // Every collider is owned by the Registry that created it and destroyed together with that Registry.
        UInt64 createStaticBoxCompound(Registry& reg, const DynamicArray<StaticBoxShape3d>& boxes, UInt32 layer, UInt32 mask);
        UInt64 createStaticTriangleMesh(Registry& reg, const DynamicArray<Vector3f>& vertices, const DynamicArray<UInt32>& indices,
                                        UInt32 layer, UInt32 mask, Bool fast_cooking = false, Int32 max_triangles_per_leaf = 8);
        UInt64 createStaticConvexHull(Registry& reg, const DynamicArray<Vector3f>& points, UInt32 layer, UInt32 mask);
        void destroyStaticCollider(Registry& reg, UInt64 handle);
        void destroyStaticColliders(Registry& reg);

    private:
        State& getRegistryState(Registry& registry);

        void onConstructRigidbody(Registry& registry, const Entity& entity);
        void onDestroyRigidbody(Registry& registry, const Entity& entity);
        void onConstructBoxCollider(Registry& registry, const Entity& entity);
        void onDestroyBoxCollider(Registry& registry, const Entity& entity);
        void onConstructSphereCollider(Registry& registry, const Entity& entity);
        void onDestroySphereCollider(Registry& registry, const Entity& entity);
        void onConstructCapsuleCollider(Registry& registry, const Entity& entity);
        void onDestroyCapsuleCollider(Registry& registry, const Entity& entity);
        void onConstructCylinderCollider(Registry& registry, const Entity& entity);
        void onDestroyCylinderCollider(Registry& registry, const Entity& entity);
        void onConstructConvexHullCollider(Registry& registry, const Entity& entity);
        void onDestroyConvexHullCollider(Registry& registry, const Entity& entity);
        void onConstructMeshCollider(Registry& registry, const Entity& entity);
        void onDestroyMeshCollider(Registry& registry, const Entity& entity);
        void onConstructJoint3D(Registry& registry, const Entity& entity);
        void onDestroyJoint3D(Registry& registry, const Entity& entity);

        UInt64 createBody(State& state, Registry& registry, const Entity& entity);
        void destroyBody(State& state, const Entity& entity);
        void destroyBoxShape(State& state, const Entity& entity);
        void destroySphereShape(State& state, const Entity& entity);
        void destroyCapsuleShape(State& state, const Entity& entity);
        void destroyCylinderShape(State& state, const Entity& entity);
        void destroyConvexHullShape(State& state, const Entity& entity);
        void destroyMeshShape(State& state, const Entity& entity);
        void destroyShapes(State& state, const Entity& entity);
        void createBoxShape(State& state, Registry& registry, const Entity& entity);
        void createSphereShape(State& state, Registry& registry, const Entity& entity);
        void createCapsuleShape(State& state, Registry& registry, const Entity& entity);
        void createCylinderShape(State& state, Registry& registry, const Entity& entity);
        void createConvexHullShape(State& state, Registry& registry, const Entity& entity);
        void createMeshShape(State& state, Registry& registry, const Entity& entity);
        void rebuildShapes(State& state, Registry& registry, const Entity& entity);
        void applyRequests(State& state, Registry& registry);
        void updateRuntimeParams(State& state, Registry& registry);
        void syncTransform(State& state, Registry& registry);
        void syncBoneAttachments(State& state, Registry& registry);
        void syncRagdolls(State& state, Registry& registry);
        void processCollisionEvents(State& state, Registry& registry);

        UInt64 ResolveTargetBodyHandle(State& state, UUID target_entity_uuid) const;
        void createJoint3D(State& state, Registry& registry, const Entity& entity);
        void destroyJoint3D(State& state, const Entity& entity);
        void updateJoints(State& state, Registry& registry);

        void createRagdoll(State& state, Registry& registry, const Entity& entity, UInt32 key);
        void destroyRagdoll(State& state, UInt32 key);
        void destroyAllRagdolls(State& state);

        static RigidBodyType RigidbodyTypeToJoltType(RigidbodyComponent::BodyType type);
        static UInt32 BodyToEntity(const PhysicsWorld* world, UInt64 body);
        static UInt64 BodyToStaticCollider(const PhysicsWorld* world, UInt64 body);
        static Bool IsSensorEntity(const Registry& registry, UInt32 entity_key);
    };

} // dodoe
