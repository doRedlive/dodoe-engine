// do@Redlive

#include "physics3d_backend.h"

#include "runtime/core/context/system_context.h"
#include "runtime/function/world/scene.h"

namespace dodoe {

    namespace {

        Joint3DSnapshot MakeJointSnapshot(const Joint3DComponent& joint) {
            Joint3DSnapshot snapshot;
            snapshot.type = joint.type;
            snapshot.target_entity = joint.target_entity;
            snapshot.local_anchor_a = joint.local_anchor_a;
            snapshot.local_anchor_b = joint.local_anchor_b;
            snapshot.axis_a = joint.axis_a;
            snapshot.axis_b = joint.axis_b;
            snapshot.normal_a = joint.normal_a;
            snapshot.normal_b = joint.normal_b;
            snapshot.enable_limit = joint.enable_limit;
            snapshot.lower_limit = joint.lower_limit;
            snapshot.upper_limit = joint.upper_limit;
            snapshot.cone_angle = joint.cone_angle;
            snapshot.enable_motor = joint.enable_motor;
            snapshot.motor_velocity = joint.motor_velocity;
            snapshot.motor_max_force = joint.motor_max_force;
            snapshot.spring_frequency = joint.spring_frequency;
            snapshot.spring_damping = joint.spring_damping;
            snapshot.break_impulse = joint.break_impulse;
            snapshot.collide_bodies = joint.collide_bodies;
            return snapshot;
        }

        ConstraintCreateInfo MakeConstraintInfo(const Joint3DComponent& joint, const UInt64 body_a, const UInt64 body_b) {
            ConstraintCreateInfo info;
            switch (joint.type) {
                case Joint3DComponent::JointType::Fixed: info.type = ConstraintType::Fixed; break;
                case Joint3DComponent::JointType::Point: info.type = ConstraintType::Point; break;
                case Joint3DComponent::JointType::Distance: info.type = ConstraintType::Distance; break;
                case Joint3DComponent::JointType::Hinge: info.type = ConstraintType::Hinge; break;
                case Joint3DComponent::JointType::Slider: info.type = ConstraintType::Slider; break;
                case Joint3DComponent::JointType::SwingTwist: info.type = ConstraintType::SwingTwist; break;
                default: info.type = ConstraintType::Fixed; break;
            }
            info.body_a = body_a;
            info.body_b = body_b;
            info.anchor_a = joint.local_anchor_a;
            info.anchor_b = joint.local_anchor_b;
            info.axis_a = joint.axis_a;
            info.axis_b = joint.axis_b;
            info.normal_a = joint.normal_a;
            info.normal_b = joint.normal_b;
            info.enable_limit = joint.enable_limit;
            info.lower_limit = joint.lower_limit;
            info.upper_limit = joint.upper_limit;
            info.cone_angle = joint.cone_angle;
            info.enable_motor = joint.enable_motor;
            info.motor_velocity = joint.motor_velocity;
            info.motor_max_force = joint.motor_max_force;
            info.spring_frequency = joint.spring_frequency;
            info.spring_damping = joint.spring_damping;
            info.break_impulse = joint.break_impulse;
            info.collide_bodies = joint.collide_bodies;
            return info;
        }

    } // namespace

    UInt64 Physics3DBackend::ResolveTargetBodyHandle(State& state, entt::registry& registry, const UUID target_entity_uuid) const {
        (void)registry;
        if (!state.scene_context || !target_entity_uuid.isValid()) {
            return 0;
        }
        const Entity target_entity = state.scene_context->tryGetEntityByUUID(target_entity_uuid);
        if (!target_entity.valid()) {
            return 0;
        }
        const UInt32 target_key = static_cast<UInt32>(GetEntityHandle_Help(target_entity));
        const auto body_it = state.entities.find(target_key);
        if (body_it == state.entities.end()) {
            return 0;
        }
        return body_it->second.body;
    }

    void Physics3DBackend::createJoint3D(State& state, entt::registry& registry, const entt::entity entity) {
        const UInt32 key = static_cast<UInt32>(entity);
        const auto body_it = state.entities.find(key);
        if (body_it == state.entities.end() || body_it->second.body == 0) {
            return;
        }
        auto* world = GetPhysicsSystem()->getWorld3d();
        if (!world) {
            return;
        }
        if (!registry.all_of<Joint3DComponent>(entity)) {
            return;
        }
        const auto& joint = registry.get<Joint3DComponent>(entity);
        const UInt64 target_body = ResolveTargetBodyHandle(state, registry, joint.target_entity);
        if (target_body == 0) {
            return;
        }
        const UInt64 constraint = world->createConstraint(MakeConstraintInfo(joint, body_it->second.body, target_body));
        if (constraint != 0) {
            state.joint_umap[key] = constraint;
        }
        state.joint_snapshot_umap[key] = MakeJointSnapshot(joint);
    }

    void Physics3DBackend::destroyJoint3D(State& state, const entt::entity entity) {
        const UInt32 key = static_cast<UInt32>(entity);
        if (const auto it = state.joint_umap.find(key); it != state.joint_umap.end()) {
            if (auto* world = GetPhysicsSystem()->getWorld3d()) {
                world->destroyConstraint(it->second);
            }
            state.joint_umap.erase(it);
        }
        state.joint_snapshot_umap.erase(key);
        state.broken_joint_keys.erase(key);
    }

    void Physics3DBackend::updateJoints(State& state, entt::registry& registry) {
        auto* world = GetPhysicsSystem()->getWorld3d();
        if (!world) {
            return;
        }

        DynamicArray<UInt64> broken_constraints{};
        world->takeBrokenConstraints(broken_constraints);
        if (!broken_constraints.empty()) {
            DynamicArray<UInt32> broken_keys{};
            for (const auto& [key, constraint] : state.joint_umap) {
                for (const UInt64 broken : broken_constraints) {
                    if (constraint == broken) {
                        broken_keys.push_back(key);
                        break;
                    }
                }
            }
            for (const UInt32 broken_key : broken_keys) {
                state.broken_joint_keys.insert(broken_key);
                state.joint_umap.erase(broken_key);
            }
        }

        for (auto entity : registry.view<Joint3DComponent>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            const auto& joint = registry.get<Joint3DComponent>(entity);
            const Joint3DSnapshot snapshot = MakeJointSnapshot(joint);
            const auto snapshot_it = state.joint_snapshot_umap.find(key);
            const Bool snapshot_changed = snapshot_it == state.joint_snapshot_umap.end() || !(snapshot_it->second == snapshot);
            if (snapshot_changed) {
                state.broken_joint_keys.erase(key);
            }
            if (state.broken_joint_keys.contains(key)) {
                continue;
            }
            if (state.joint_umap.contains(key) && !snapshot_changed) {
                continue;
            }
            if (state.joint_umap.contains(key)) {
                destroyJoint3D(state, entity);
            }
            createJoint3D(state, registry, entity);
        }
    }

} // dodoe
