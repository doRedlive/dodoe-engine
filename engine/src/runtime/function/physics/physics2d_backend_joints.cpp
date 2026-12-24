// do@Redlive

#include "physics2d_backend.h"

#include "runtime/core/context/system_context.h"
#include "runtime/function/world/scene.h"

namespace dodoe {

    b2BodyId Physics2DBackend::findJointTargetBody(State& state, const UUID target_entity_uuid) const {
        if (!state.scene_context || !target_entity_uuid.isValid()) {
            return b2_nullBodyId;
        }
        const Entity target_entity = state.scene_context->tryGetEntityByUUID(target_entity_uuid);
        if (!target_entity.valid()) {
            return b2_nullBodyId;
        }
        const UInt32 target_key = static_cast<UInt32>(GetEntityHandle_Help(target_entity));
        if (auto body_it = state.body_umap.find(target_key); body_it != state.body_umap.end()) {
            return body_it->second;
        }
        return b2_nullBodyId;
    }

    void Physics2DBackend::createDistanceJoint(State& state, entt::registry& registry, const entt::entity entity) {
        const UInt32 key = static_cast<UInt32>(entity);
        const auto body_a_it = state.body_umap.find(key);
        if (body_a_it == state.body_umap.end()) {
            return;
        }

        auto& joint = registry.get<DistanceJoint2DComponent>(entity);
        const b2BodyId body_b = findJointTargetBody(state, joint.target_entity);
        if (!B2_IS_NON_NULL(body_b)) {
            return;
        }

        const auto* world_2d = GetPhysicsSystem()->getWorld2d();
        if (!world_2d) {
            return;
        }

        b2DistanceJointDef joint_def = b2DefaultDistanceJointDef();
        joint_def.bodyIdA = body_a_it->second;
        joint_def.bodyIdB = body_b;
        joint_def.localAnchorA = { joint.local_anchor_a.x, joint.local_anchor_a.y };
        joint_def.localAnchorB = { joint.local_anchor_b.x, joint.local_anchor_b.y };
        joint_def.length = joint.length;
        joint_def.enableSpring = joint.frequency > 0.0f;
        joint_def.hertz = joint.frequency;
        joint_def.dampingRatio = joint.damping_ratio;

        const b2JointId joint_id = b2CreateDistanceJoint(world_2d->getWorldId(), &joint_def);
        if (B2_IS_NON_NULL(joint_id)) {
            state.distance_joint_umap[key] = joint_id;
        }
        state.distance_joint_snapshot_umap[key] = {
            joint.target_entity, joint.local_anchor_a, joint.local_anchor_b,
            joint.length, joint.frequency, joint.damping_ratio
        };
    }

    void Physics2DBackend::createRevoluteJoint(State& state, entt::registry& registry, const entt::entity entity) {
        const UInt32 key = static_cast<UInt32>(entity);
        const auto body_a_it = state.body_umap.find(key);
        if (body_a_it == state.body_umap.end()) {
            return;
        }

        auto& joint = registry.get<RevoluteJoint2DComponent>(entity);
        const b2BodyId body_b = findJointTargetBody(state, joint.target_entity);
        if (!B2_IS_NON_NULL(body_b)) {
            return;
        }

        const auto* world_2d = GetPhysicsSystem()->getWorld2d();
        if (!world_2d) {
            return;
        }

        b2RevoluteJointDef joint_def = b2DefaultRevoluteJointDef();
        joint_def.bodyIdA = body_a_it->second;
        joint_def.bodyIdB = body_b;
        joint_def.localAnchorA = { joint.local_anchor_a.x, joint.local_anchor_a.y };
        joint_def.localAnchorB = { joint.local_anchor_b.x, joint.local_anchor_b.y };
        joint_def.enableLimit = joint.enable_limit;
        joint_def.lowerAngle = joint.lower_angle;
        joint_def.upperAngle = joint.upper_angle;
        joint_def.enableMotor = joint.enable_motor;
        joint_def.motorSpeed = joint.motor_speed;
        joint_def.maxMotorTorque = joint.max_motor_torque;

        const b2JointId joint_id = b2CreateRevoluteJoint(world_2d->getWorldId(), &joint_def);
        if (B2_IS_NON_NULL(joint_id)) {
            state.revolute_joint_umap[key] = joint_id;
        }
        state.revolute_joint_snapshot_umap[key] = {
            joint.target_entity, joint.local_anchor_a, joint.local_anchor_b,
            joint.enable_limit, joint.lower_angle, joint.upper_angle,
            joint.enable_motor, joint.motor_speed, joint.max_motor_torque
        };
    }

    void Physics2DBackend::destroyDistanceJoint(State& state, const entt::entity entity) {
        const UInt32 key = static_cast<UInt32>(entity);
        if (auto it = state.distance_joint_umap.find(key); it != state.distance_joint_umap.end()) {
            if (B2_IS_NON_NULL(it->second) && b2Joint_IsValid(it->second)) {
                b2DestroyJoint(it->second);
            }
            state.distance_joint_umap.erase(it);
        }
        state.distance_joint_snapshot_umap.erase(key);
    }

    void Physics2DBackend::destroyRevoluteJoint(State& state, const entt::entity entity) {
        const UInt32 key = static_cast<UInt32>(entity);
        if (auto it = state.revolute_joint_umap.find(key); it != state.revolute_joint_umap.end()) {
            if (B2_IS_NON_NULL(it->second) && b2Joint_IsValid(it->second)) {
                b2DestroyJoint(it->second);
            }
            state.revolute_joint_umap.erase(it);
        }
        state.revolute_joint_snapshot_umap.erase(key);
    }

    void Physics2DBackend::createFixedJoint(State& state, entt::registry& registry, const entt::entity entity) {
        const UInt32 key = static_cast<UInt32>(entity);
        const auto body_a_it = state.body_umap.find(key);
        if (body_a_it == state.body_umap.end()) {
            return;
        }

        auto& joint = registry.get<FixedJoint2DComponent>(entity);
        const b2BodyId body_b = findJointTargetBody(state, joint.target_entity);
        if (!B2_IS_NON_NULL(body_b)) {
            return;
        }

        const auto* world_2d = GetPhysicsSystem()->getWorld2d();
        if (!world_2d) {
            return;
        }

        b2WeldJointDef joint_def = b2DefaultWeldJointDef();
        joint_def.bodyIdA = body_a_it->second;
        joint_def.bodyIdB = body_b;
        joint_def.localAnchorA = { joint.local_anchor_a.x, joint.local_anchor_a.y };
        joint_def.localAnchorB = { joint.local_anchor_b.x, joint.local_anchor_b.y };
        joint_def.linearHertz = joint.frequency;
        joint_def.angularHertz = joint.frequency;
        joint_def.linearDampingRatio = joint.damping_ratio;
        joint_def.angularDampingRatio = joint.damping_ratio;

        const b2JointId joint_id = b2CreateWeldJoint(world_2d->getWorldId(), &joint_def);
        if (B2_IS_NON_NULL(joint_id)) {
            state.fixed_joint_umap[key] = joint_id;
        }
        state.fixed_joint_snapshot_umap[key] = {
            joint.target_entity, joint.local_anchor_a, joint.local_anchor_b,
            joint.frequency, joint.damping_ratio
        };
    }

    void Physics2DBackend::destroyFixedJoint(State& state, const entt::entity entity) {
        const UInt32 key = static_cast<UInt32>(entity);
        if (auto it = state.fixed_joint_umap.find(key); it != state.fixed_joint_umap.end()) {
            if (B2_IS_NON_NULL(it->second) && b2Joint_IsValid(it->second)) {
                b2DestroyJoint(it->second);
            }
            state.fixed_joint_umap.erase(it);
        }
        state.fixed_joint_snapshot_umap.erase(key);
    }

    void Physics2DBackend::createSliderJoint(State& state, entt::registry& registry, const entt::entity entity) {
        const UInt32 key = static_cast<UInt32>(entity);
        const auto body_a_it = state.body_umap.find(key);
        if (body_a_it == state.body_umap.end()) {
            return;
        }

        auto& joint = registry.get<SliderJoint2DComponent>(entity);
        const b2BodyId body_b = findJointTargetBody(state, joint.target_entity);
        if (!B2_IS_NON_NULL(body_b)) {
            return;
        }

        const auto* world_2d = GetPhysicsSystem()->getWorld2d();
        if (!world_2d) {
            return;
        }

        b2PrismaticJointDef joint_def = b2DefaultPrismaticJointDef();
        joint_def.bodyIdA = body_a_it->second;
        joint_def.bodyIdB = body_b;
        joint_def.localAnchorA = { joint.local_anchor_a.x, joint.local_anchor_a.y };
        joint_def.localAnchorB = { joint.local_anchor_b.x, joint.local_anchor_b.y };
        joint_def.localAxisA = b2Normalize({ joint.axis.x, joint.axis.y });
        joint_def.enableLimit = joint.enable_limit;
        joint_def.lowerTranslation = joint.lower_translation;
        joint_def.upperTranslation = joint.upper_translation;
        joint_def.enableMotor = joint.enable_motor;
        joint_def.motorSpeed = joint.motor_speed;
        joint_def.maxMotorForce = joint.max_motor_force;

        const b2JointId joint_id = b2CreatePrismaticJoint(world_2d->getWorldId(), &joint_def);
        if (B2_IS_NON_NULL(joint_id)) {
            state.slider_joint_umap[key] = joint_id;
        }
        state.slider_joint_snapshot_umap[key] = {
            joint.target_entity, joint.local_anchor_a, joint.local_anchor_b, joint.axis,
            joint.enable_limit, joint.lower_translation, joint.upper_translation,
            joint.enable_motor, joint.motor_speed, joint.max_motor_force
        };
    }

    void Physics2DBackend::destroySliderJoint(State& state, const entt::entity entity) {
        const UInt32 key = static_cast<UInt32>(entity);
        if (auto it = state.slider_joint_umap.find(key); it != state.slider_joint_umap.end()) {
            if (B2_IS_NON_NULL(it->second) && b2Joint_IsValid(it->second)) {
                b2DestroyJoint(it->second);
            }
            state.slider_joint_umap.erase(it);
        }
        state.slider_joint_snapshot_umap.erase(key);
    }

    void Physics2DBackend::createWheelJoint(State& state, entt::registry& registry, const entt::entity entity) {
        const UInt32 key = static_cast<UInt32>(entity);
        const auto body_a_it = state.body_umap.find(key);
        if (body_a_it == state.body_umap.end()) {
            return;
        }

        auto& joint = registry.get<WheelJoint2DComponent>(entity);
        const b2BodyId body_b = findJointTargetBody(state, joint.target_entity);
        if (!B2_IS_NON_NULL(body_b)) {
            return;
        }

        const auto* world_2d = GetPhysicsSystem()->getWorld2d();
        if (!world_2d) {
            return;
        }

        b2WheelJointDef joint_def = b2DefaultWheelJointDef();
        joint_def.bodyIdA = body_a_it->second;
        joint_def.bodyIdB = body_b;
        joint_def.localAnchorA = { joint.local_anchor_a.x, joint.local_anchor_a.y };
        joint_def.localAnchorB = { joint.local_anchor_b.x, joint.local_anchor_b.y };
        joint_def.localAxisA = b2Normalize({ joint.axis.x, joint.axis.y });
        joint_def.enableSpring = joint.frequency > 0.0f;
        joint_def.hertz = joint.frequency;
        joint_def.dampingRatio = joint.damping_ratio;
        joint_def.enableLimit = joint.enable_limit;
        joint_def.lowerTranslation = joint.lower_translation;
        joint_def.upperTranslation = joint.upper_translation;
        joint_def.enableMotor = joint.enable_motor;
        joint_def.motorSpeed = joint.motor_speed;
        joint_def.maxMotorTorque = joint.max_motor_torque;

        const b2JointId joint_id = b2CreateWheelJoint(world_2d->getWorldId(), &joint_def);
        if (B2_IS_NON_NULL(joint_id)) {
            state.wheel_joint_umap[key] = joint_id;
        }
        state.wheel_joint_snapshot_umap[key] = {
            joint.target_entity, joint.local_anchor_a, joint.local_anchor_b, joint.axis,
            joint.frequency, joint.damping_ratio,
            joint.enable_limit, joint.lower_translation, joint.upper_translation,
            joint.enable_motor, joint.motor_speed, joint.max_motor_torque
        };
    }

    void Physics2DBackend::destroyWheelJoint(State& state, const entt::entity entity) {
        const UInt32 key = static_cast<UInt32>(entity);
        if (auto it = state.wheel_joint_umap.find(key); it != state.wheel_joint_umap.end()) {
            if (B2_IS_NON_NULL(it->second) && b2Joint_IsValid(it->second)) {
                b2DestroyJoint(it->second);
            }
            state.wheel_joint_umap.erase(it);
        }
        state.wheel_joint_snapshot_umap.erase(key);
    }

    void Physics2DBackend::updateJoints(State& state, entt::registry& registry) {
        for (auto entity : registry.view<DistanceJoint2DComponent>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            auto& joint = registry.get<DistanceJoint2DComponent>(entity);
            const DistanceJoint2dSnapshot snapshot{
                joint.target_entity, joint.local_anchor_a, joint.local_anchor_b,
                joint.length, joint.frequency, joint.damping_ratio
            };
            const auto snap_it = state.distance_joint_snapshot_umap.find(key);
            if (snap_it != state.distance_joint_snapshot_umap.end() && snap_it->second == snapshot) {
                continue;
            }

            destroyDistanceJoint(state, entity);
            createDistanceJoint(state, registry, entity);
        }

        for (auto entity : registry.view<FixedJoint2DComponent>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            auto& joint = registry.get<FixedJoint2DComponent>(entity);
            const FixedJoint2dSnapshot snapshot{
                joint.target_entity, joint.local_anchor_a, joint.local_anchor_b,
                joint.frequency, joint.damping_ratio
            };
            const auto snap_it = state.fixed_joint_snapshot_umap.find(key);
            if (snap_it != state.fixed_joint_snapshot_umap.end() && snap_it->second == snapshot) {
                continue;
            }

            destroyFixedJoint(state, entity);
            createFixedJoint(state, registry, entity);
        }

        for (auto entity : registry.view<RevoluteJoint2DComponent>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            auto& joint = registry.get<RevoluteJoint2DComponent>(entity);
            const RevoluteJoint2dSnapshot snapshot{
                joint.target_entity, joint.local_anchor_a, joint.local_anchor_b,
                joint.enable_limit, joint.lower_angle, joint.upper_angle,
                joint.enable_motor, joint.motor_speed, joint.max_motor_torque
            };
            const auto snap_it = state.revolute_joint_snapshot_umap.find(key);
            if (snap_it != state.revolute_joint_snapshot_umap.end() && snap_it->second == snapshot) {
                continue;
            }

            destroyRevoluteJoint(state, entity);
            createRevoluteJoint(state, registry, entity);
        }

        for (auto entity : registry.view<SliderJoint2DComponent>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            auto& joint = registry.get<SliderJoint2DComponent>(entity);
            const SliderJoint2dSnapshot snapshot{
                joint.target_entity, joint.local_anchor_a, joint.local_anchor_b, joint.axis,
                joint.enable_limit, joint.lower_translation, joint.upper_translation,
                joint.enable_motor, joint.motor_speed, joint.max_motor_force
            };
            const auto snap_it = state.slider_joint_snapshot_umap.find(key);
            if (snap_it != state.slider_joint_snapshot_umap.end() && snap_it->second == snapshot) {
                continue;
            }

            destroySliderJoint(state, entity);
            createSliderJoint(state, registry, entity);
        }

        for (auto entity : registry.view<WheelJoint2DComponent>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            auto& joint = registry.get<WheelJoint2DComponent>(entity);
            const WheelJoint2dSnapshot snapshot{
                joint.target_entity, joint.local_anchor_a, joint.local_anchor_b, joint.axis,
                joint.frequency, joint.damping_ratio,
                joint.enable_limit, joint.lower_translation, joint.upper_translation,
                joint.enable_motor, joint.motor_speed, joint.max_motor_torque
            };
            const auto snap_it = state.wheel_joint_snapshot_umap.find(key);
            if (snap_it != state.wheel_joint_snapshot_umap.end() && snap_it->second == snapshot) {
                continue;
            }

            destroyWheelJoint(state, entity);
            createWheelJoint(state, registry, entity);
        }
    }

} // dodoe
