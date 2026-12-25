// do@Redlive

#pragma once

#include "dopch.h"

#include "physics2d_snapshots.h"
#include "physics2d_world.h"
#include "runtime/function/world/components.h"
#include "runtime/function/world/entity.h"
#include "runtime/function/world/registry.h"
#include "runtime/function/world/registry_connection.h"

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
            ComponentConnection rb2d_construct{};
            ComponentConnection rb2d_destroy{};
            ComponentConnection box_construct{};
            ComponentConnection box_destroy{};
            ComponentConnection capsule_construct{};
            ComponentConnection capsule_destroy{};
            ComponentConnection circle_construct{};
            ComponentConnection circle_destroy{};
            ComponentConnection edge_construct{};
            ComponentConnection edge_destroy{};
            ComponentConnection polygon_construct{};
            ComponentConnection polygon_destroy{};
            ComponentConnection distance_joint_construct{};
            ComponentConnection distance_joint_destroy{};
            ComponentConnection fixed_joint_construct{};
            ComponentConnection fixed_joint_destroy{};
            ComponentConnection revolute_joint_construct{};
            ComponentConnection revolute_joint_destroy{};
            ComponentConnection slider_joint_construct{};
            ComponentConnection slider_joint_destroy{};
            ComponentConnection wheel_joint_construct{};
            ComponentConnection wheel_joint_destroy{};
        };

        UnorderedMap<Registry*, State> m_registry_state_umap{};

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
        State& getRegistryState(Registry& registry);

        void onConstructRigidbody2d(Registry& registry, const Entity& entity);
        void onDestroyRigidbody2d(Registry& registry, const Entity& entity);
        void onConstructBoxCollider2d(Registry& registry, const Entity& entity);
        void onDestroyBoxCollider2d(Registry& registry, const Entity& entity);
        void onConstructCapsuleCollider2d(Registry& registry, const Entity& entity);
        void onDestroyCapsuleCollider2d(Registry& registry, const Entity& entity);
        void onConstructCircleCollider2d(Registry& registry, const Entity& entity);
        void onDestroyCircleCollider2d(Registry& registry, const Entity& entity);
        void onConstructEdgeCollider2d(Registry& registry, const Entity& entity);
        void onDestroyEdgeCollider2d(Registry& registry, const Entity& entity);
        void onConstructPolygonCollider2d(Registry& registry, const Entity& entity);
        void onDestroyPolygonCollider2d(Registry& registry, const Entity& entity);
        void onConstructDistanceJoint2d(Registry& registry, const Entity& entity);
        void onDestroyDistanceJoint2d(Registry& registry, const Entity& entity);
        void onConstructFixedJoint2d(Registry& registry, const Entity& entity);
        void onDestroyFixedJoint2d(Registry& registry, const Entity& entity);
        void onConstructRevoluteJoint2d(Registry& registry, const Entity& entity);
        void onDestroyRevoluteJoint2d(Registry& registry, const Entity& entity);
        void onConstructSliderJoint2d(Registry& registry, const Entity& entity);
        void onDestroySliderJoint2d(Registry& registry, const Entity& entity);
        void onConstructWheelJoint2d(Registry& registry, const Entity& entity);
        void onDestroyWheelJoint2d(Registry& registry, const Entity& entity);

        b2BodyId createBody(State& state, Registry& registry, const Entity& entity);
        void destroyBody(State& state, const Entity& entity);
        b2BodyId findJointTargetBody(State& state, const UUID target_entity_uuid) const;
        void destroyBoxShape(State& state, const Entity& entity);
        void destroyCapsuleShape(State& state, const Entity& entity);
        void destroyCircleShape(State& state, const Entity& entity);
        void destroyEdgeShape(State& state, const Entity& entity);
        void destroyPolygonShape(State& state, const Entity& entity);
        void destroyShapes(State& state, const Entity& entity);
        void createBoxShape(State& state, Registry& registry, const Entity& entity);
        void createCapsuleShape(State& state, Registry& registry, const Entity& entity);
        void createCircleShape(State& state, Registry& registry, const Entity& entity);
        void createEdgeShape(State& state, Registry& registry, const Entity& entity);
        void createPolygonShape(State& state, Registry& registry, const Entity& entity);
        void createDistanceJoint(State& state, Registry& registry, const Entity& entity);
        void createFixedJoint(State& state, Registry& registry, const Entity& entity);
        void createRevoluteJoint(State& state, Registry& registry, const Entity& entity);
        void createSliderJoint(State& state, Registry& registry, const Entity& entity);
        void createWheelJoint(State& state, Registry& registry, const Entity& entity);
        void destroyDistanceJoint(State& state, const Entity& entity);
        void destroyFixedJoint(State& state, const Entity& entity);
        void destroyRevoluteJoint(State& state, const Entity& entity);
        void destroySliderJoint(State& state, const Entity& entity);
        void destroyWheelJoint(State& state, const Entity& entity);
        void rebuildShapes(State& state, Registry& registry, const Entity& entity);
        void applyRequests(State& state, Registry& registry);
        void updateRuntimeParams(State& state, Registry& registry);
        void updateJoints(State& state, Registry& registry);
        void syncTransform(State& state, Registry& registry);
        void processCollisionEvents(State& state, Registry& registry);

        static b2BodyType RigidbodyTypeToBox2dType(Rigidbody2DComponent::BodyType type);
        static UInt32 ShapeToEntity(const b2ShapeId shape_id);
        static Bool IsSensorEntity(const Registry& registry, UInt32 entity_key);
    };

} // dodoe
