// do@Redlive

#pragma once

#include "dopch.h"

#include "physics3d_snapshots.h"
#include "physics_world.h"
#include "runtime/function/world/components.h"
#include "runtime/function/world/entity.h"
#include "runtime/function/world/registry.h"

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
    };

    struct ShapeCastHit3d {
        UInt32 entity{ 0 };
        Vector3f point{};
        Vector3f normal{};
        Float fraction{ 0.0f };
    };

    struct PhysicsStats {
        UInt32 step_count{ 0 };
        UInt32 active_body_count{ 0 };
        Float raycast_ms{ 0.0f };
    };

    class Physics3DBackend {
    private:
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
            Transform3dSnapshot last_transform{};
        };

        struct RagdollRuntime {
            DynamicArray<UInt64> bodies{};
            DynamicArray<UInt64> constraints{};
            Size_t node_count{ 0 };
        };

        struct State {
            Scene* scene_context{ nullptr };
            UnorderedMap<UInt32, EntityPhysicsState> entities{};
            UnorderedMap<UInt32, UInt64> joint_umap{};
            UnorderedMap<UInt32, Joint3DSnapshot> joint_snapshot_umap{};
            UnorderedSet<UInt32> broken_joint_keys{};
            UnorderedMap<UInt32, RagdollRuntime> ragdolls{};
            DynamicArray<CollisionEvent> collision_events{};
            entt::connection rb3d_construct{};
            entt::connection rb3d_destroy{};
            entt::connection box_construct{};
            entt::connection box_destroy{};
            entt::connection sphere_construct{};
            entt::connection sphere_destroy{};
            entt::connection capsule_construct{};
            entt::connection capsule_destroy{};
            entt::connection cylinder_construct{};
            entt::connection cylinder_destroy{};
            entt::connection convex_hull_construct{};
            entt::connection convex_hull_destroy{};
            entt::connection mesh_construct{};
            entt::connection mesh_destroy{};
            entt::connection joint_construct{};
            entt::connection joint_destroy{};
        };

        UnorderedMap<entt::registry*, State> m_registry_state_umap{};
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

    private:
        State& getRegistryState(entt::registry& registry);

        void onConstructRigidbody(entt::registry& registry, entt::entity entity);
        void onDestroyRigidbody(entt::registry& registry, entt::entity entity);
        void onConstructBoxCollider(entt::registry& registry, entt::entity entity);
        void onDestroyBoxCollider(entt::registry& registry, entt::entity entity);
        void onConstructSphereCollider(entt::registry& registry, entt::entity entity);
        void onDestroySphereCollider(entt::registry& registry, entt::entity entity);
        void onConstructCapsuleCollider(entt::registry& registry, entt::entity entity);
        void onDestroyCapsuleCollider(entt::registry& registry, entt::entity entity);
        void onConstructCylinderCollider(entt::registry& registry, entt::entity entity);
        void onDestroyCylinderCollider(entt::registry& registry, entt::entity entity);
        void onConstructConvexHullCollider(entt::registry& registry, entt::entity entity);
        void onDestroyConvexHullCollider(entt::registry& registry, entt::entity entity);
        void onConstructMeshCollider(entt::registry& registry, entt::entity entity);
        void onDestroyMeshCollider(entt::registry& registry, entt::entity entity);
        void onConstructJoint3D(entt::registry& registry, entt::entity entity);
        void onDestroyJoint3D(entt::registry& registry, entt::entity entity);

        UInt64 createBody(State& state, entt::registry& registry, entt::entity entity);
        void destroyBody(State& state, entt::entity entity);
        void destroyBoxShape(State& state, entt::entity entity);
        void destroySphereShape(State& state, entt::entity entity);
        void destroyCapsuleShape(State& state, entt::entity entity);
        void destroyCylinderShape(State& state, entt::entity entity);
        void destroyConvexHullShape(State& state, entt::entity entity);
        void destroyMeshShape(State& state, entt::entity entity);
        void destroyShapes(State& state, entt::entity entity);
        void createBoxShape(State& state, entt::registry& registry, entt::entity entity);
        void createSphereShape(State& state, entt::registry& registry, entt::entity entity);
        void createCapsuleShape(State& state, entt::registry& registry, entt::entity entity);
        void createCylinderShape(State& state, entt::registry& registry, entt::entity entity);
        void createConvexHullShape(State& state, entt::registry& registry, entt::entity entity);
        void createMeshShape(State& state, entt::registry& registry, entt::entity entity);
        void rebuildShapes(State& state, entt::registry& registry, entt::entity entity);
        void applyRequests(State& state, entt::registry& registry);
        void updateRuntimeParams(State& state, entt::registry& registry);
        void syncTransform(State& state, entt::registry& registry);
        void syncBoneAttachments(State& state, entt::registry& registry);
        void syncRagdolls(State& state, entt::registry& registry);
        void processCollisionEvents(State& state, entt::registry& registry);

        UInt64 ResolveTargetBodyHandle(State& state, entt::registry& registry, const UUID target_entity_uuid) const;
        void createJoint3D(State& state, entt::registry& registry, entt::entity entity);
        void destroyJoint3D(State& state, entt::entity entity);
        void updateJoints(State& state, entt::registry& registry);

        void createRagdoll(State& state, entt::registry& registry, entt::entity entity, UInt32 key);
        void destroyRagdoll(State& state, UInt32 key);
        void destroyAllRagdolls(State& state);

        static RigidBodyType RigidbodyTypeToJoltType(RigidbodyComponent::BodyType type);
        static UInt32 BodyToEntity(const PhysicsWorld* world, UInt64 body);
        static Bool IsSensorEntity(entt::registry& registry, UInt32 entity_key);
    };

} // dodoe
