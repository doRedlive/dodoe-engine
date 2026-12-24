// do@Redlive

#pragma once

#include "dopch.h"

#include "physics2d_snapshots.h"
#include "physics2d_world.h"
#include "runtime/function/world/components.h"
#include "runtime/function/world/entity.h"
#include "runtime/function/world/registry.h"

namespace dodoe {

    class Scene;

    struct Collision2DEvent {
        UInt32 entity_a{0};
        UInt32 entity_b{0};
        Vector2f point{};
        Vector2f normal{};
        Float relative_speed{0.0f};
        Bool is_sensor{false};
        Contact2DPhase phase{Contact2DPhase::Begin};
    };

    struct RaycastHit2D {
        UInt32 entity{0};
        Vector2f point{};
        Vector2f normal{};
        Float fraction{0.0f};
    };

    class Physics2DBackend {
    private:
        struct State {
            Scene* scene_context{ nullptr };
            UnorderedMap<UInt32, b2BodyId> body_umap{};
            UnorderedMap<UInt32, b2ShapeId> box_shape_umap{};
            UnorderedMap<UInt32, b2ShapeId> capsule_shape_umap{};
            UnorderedMap<UInt32, b2ShapeId> circle_shape_umap{};
            UnorderedMap<UInt32, b2ShapeId> edge_shape_umap{};
            UnorderedMap<UInt32, b2ChainId> edge_chain_umap{};
            UnorderedMap<UInt32, b2ShapeId> polygon_shape_umap{};
            UnorderedMap<UInt32, b2JointId> distance_joint_umap{};
            UnorderedMap<UInt32, b2JointId> fixed_joint_umap{};
            UnorderedMap<UInt32, b2JointId> revolute_joint_umap{};
            UnorderedMap<UInt32, b2JointId> slider_joint_umap{};
            UnorderedMap<UInt32, b2JointId> wheel_joint_umap{};
            UnorderedMap<UInt32, Vector2f> scale_umap{};
            UnorderedMap<UInt32, Transform2dSnapshot> last_transform_umap{};
            UnorderedMap<UInt32, Body2dSnapshot> body_snapshot_umap{};
            UnorderedMap<UInt32, BoxShape2dSnapshot> box_snapshot_umap{};
            UnorderedMap<UInt32, CapsuleShape2dSnapshot> capsule_snapshot_umap{};
            UnorderedMap<UInt32, CircleShape2dSnapshot> circle_snapshot_umap{};
            UnorderedMap<UInt32, EdgeShape2dSnapshot> edge_snapshot_umap{};
            UnorderedMap<UInt32, PolygonShape2dSnapshot> polygon_snapshot_umap{};
            UnorderedMap<UInt32, DistanceJoint2dSnapshot> distance_joint_snapshot_umap{};
            UnorderedMap<UInt32, FixedJoint2dSnapshot> fixed_joint_snapshot_umap{};
            UnorderedMap<UInt32, RevoluteJoint2dSnapshot> revolute_joint_snapshot_umap{};
            UnorderedMap<UInt32, SliderJoint2dSnapshot> slider_joint_snapshot_umap{};
            UnorderedMap<UInt32, WheelJoint2dSnapshot> wheel_joint_snapshot_umap{};
            DynamicArray<Collision2DEvent> collision_events{};
            entt::connection rb2d_construct{};
            entt::connection rb2d_destroy{};
            entt::connection box_construct{};
            entt::connection box_destroy{};
            entt::connection capsule_construct{};
            entt::connection capsule_destroy{};
            entt::connection circle_construct{};
            entt::connection circle_destroy{};
            entt::connection edge_construct{};
            entt::connection edge_destroy{};
            entt::connection polygon_construct{};
            entt::connection polygon_destroy{};
            entt::connection distance_joint_construct{};
            entt::connection distance_joint_destroy{};
            entt::connection fixed_joint_construct{};
            entt::connection fixed_joint_destroy{};
            entt::connection revolute_joint_construct{};
            entt::connection revolute_joint_destroy{};
            entt::connection slider_joint_construct{};
            entt::connection slider_joint_destroy{};
            entt::connection wheel_joint_construct{};
            entt::connection wheel_joint_destroy{};
        };

        UnorderedMap<entt::registry*, State> m_registry_state_umap{};

    public:
        void attach(Registry& reg);
        void detach(Registry& reg);
        void sync(Registry& reg);

        [[nodiscard]] b2BodyId getBodyId(Registry& reg, const Entity& entity) const;
        [[nodiscard]] Vector2f getBodyPosition(Registry& reg, const Entity& entity) const;
        [[nodiscard]] Vector2f getBodyLinearVelocity(Registry& reg, const Entity& entity) const;
        void moveBodyPosition(Registry& reg, const Entity& entity, const Vector2f& position);
        void takeCollisionEvents(Registry& reg, DynamicArray<Collision2DEvent>& out_events);
        void raycast(Registry& reg, const Vector2f& origin, const Vector2f& direction, Float max_distance,
                     const Query2DFilter& filter, DynamicArray<RaycastHit2D>& out_hits) const;
        [[nodiscard]] Float getBodyAngularVelocity(Registry& reg, const Entity& entity) const;
        void boxCast(Registry& reg, const Vector2f& center, const Vector2f& half_size, Float angle,
                     const Vector2f& direction, Float max_distance,
                     const Query2DFilter& filter, DynamicArray<RaycastHit2D>& out_hits) const;
        void circleCast(Registry& reg, const Vector2f& center, Float radius,
                        const Vector2f& direction, Float max_distance,
                        const Query2DFilter& filter, DynamicArray<RaycastHit2D>& out_hits) const;
        void capsuleCast(Registry& reg, const Vector2f& p1, const Vector2f& p2, Float radius,
                         const Vector2f& direction, Float max_distance,
                         const Query2DFilter& filter, DynamicArray<RaycastHit2D>& out_hits) const;
        void overlapAABB(Registry& reg, const Vector2f& center, const Vector2f& half_size,
                         const Query2DFilter& filter, DynamicArray<UInt32>& out_entities) const;
        void ignoreCollision(Registry& reg, const Entity& a, const Entity& b, Bool ignore);
        void getColliderContacts(Registry& reg, const Entity& entity, DynamicArray<UInt32>& out_entities) const;
        Bool colliderDistance(Registry& reg, const Entity& a, const Entity& b, Float& out_distance) const;

    private:
        State& getRegistryState(entt::registry& registry);

        void onConstructRigidbody2d(entt::registry& registry, entt::entity entity);
        void onDestroyRigidbody2d(entt::registry& registry, entt::entity entity);
        void onConstructBoxCollider2d(entt::registry& registry, entt::entity entity);
        void onDestroyBoxCollider2d(entt::registry& registry, entt::entity entity);
        void onConstructCapsuleCollider2d(entt::registry& registry, entt::entity entity);
        void onDestroyCapsuleCollider2d(entt::registry& registry, entt::entity entity);
        void onConstructCircleCollider2d(entt::registry& registry, entt::entity entity);
        void onDestroyCircleCollider2d(entt::registry& registry, entt::entity entity);
        void onConstructEdgeCollider2d(entt::registry& registry, entt::entity entity);
        void onDestroyEdgeCollider2d(entt::registry& registry, entt::entity entity);
        void onConstructPolygonCollider2d(entt::registry& registry, entt::entity entity);
        void onDestroyPolygonCollider2d(entt::registry& registry, entt::entity entity);
        void onConstructDistanceJoint2d(entt::registry& registry, entt::entity entity);
        void onDestroyDistanceJoint2d(entt::registry& registry, entt::entity entity);
        void onConstructFixedJoint2d(entt::registry& registry, entt::entity entity);
        void onDestroyFixedJoint2d(entt::registry& registry, entt::entity entity);
        void onConstructRevoluteJoint2d(entt::registry& registry, entt::entity entity);
        void onDestroyRevoluteJoint2d(entt::registry& registry, entt::entity entity);
        void onConstructSliderJoint2d(entt::registry& registry, entt::entity entity);
        void onDestroySliderJoint2d(entt::registry& registry, entt::entity entity);
        void onConstructWheelJoint2d(entt::registry& registry, entt::entity entity);
        void onDestroyWheelJoint2d(entt::registry& registry, entt::entity entity);

        b2BodyId createBody(State& state, entt::registry& registry, entt::entity entity);
        void destroyBody(State& state, entt::entity entity);
        b2BodyId findJointTargetBody(State& state, const UUID target_entity_uuid) const;
        void destroyBoxShape(State& state, entt::entity entity);
        void destroyCapsuleShape(State& state, entt::entity entity);
        void destroyCircleShape(State& state, entt::entity entity);
        void destroyEdgeShape(State& state, entt::entity entity);
        void destroyPolygonShape(State& state, entt::entity entity);
        void destroyShapes(State& state, entt::entity entity);
        void createBoxShape(State& state, entt::registry& registry, entt::entity entity);
        void createCapsuleShape(State& state, entt::registry& registry, entt::entity entity);
        void createCircleShape(State& state, entt::registry& registry, entt::entity entity);
        void createEdgeShape(State& state, entt::registry& registry, entt::entity entity);
        void createPolygonShape(State& state, entt::registry& registry, entt::entity entity);
        void createDistanceJoint(State& state, entt::registry& registry, entt::entity entity);
        void createFixedJoint(State& state, entt::registry& registry, entt::entity entity);
        void createRevoluteJoint(State& state, entt::registry& registry, entt::entity entity);
        void createSliderJoint(State& state, entt::registry& registry, entt::entity entity);
        void createWheelJoint(State& state, entt::registry& registry, entt::entity entity);
        void destroyDistanceJoint(State& state, entt::entity entity);
        void destroyFixedJoint(State& state, entt::entity entity);
        void destroyRevoluteJoint(State& state, entt::entity entity);
        void destroySliderJoint(State& state, entt::entity entity);
        void destroyWheelJoint(State& state, entt::entity entity);
        void rebuildShapes(State& state, entt::registry& registry, entt::entity entity);
        void applyRequests(State& state, entt::registry& registry);
        void updateRuntimeParams(State& state, entt::registry& registry);
        void updateJoints(State& state, entt::registry& registry);
        void syncTransform(State& state, entt::registry& registry);
        void processCollisionEvents(State& state, entt::registry& registry);

        static b2BodyType RigidbodyTypeToBox2dType(Rigidbody2DComponent::BodyType type);
        static UInt32 ShapeToEntity(const b2ShapeId shape_id);
        static Bool IsSensorEntity(entt::registry& registry, UInt32 entity_key);
    };

} // dodoe
