// do@Redlive

#include "physics3d_backend.h"

#include "runtime/core/context/system_context.h"
#include "runtime/function/animation/skeleton.h"
#include "runtime/function/world/scene.h"

#include <cmath>

namespace dodoe {

    namespace {

        struct RagdollTransformContext {
            Vector3f position{};
            Quaternion rotation{ 1.0f, 0.0f, 0.0f, 0.0f };
        };

        RagdollTransformContext ReadTransformContext(const entt::registry& registry, const entt::entity entity) {
            RagdollTransformContext context;
            if (const auto* transform = registry.try_get<TransformComponent>(entity)) {
                context.position = transform->position;
                context.rotation = glm::normalize(Quaternion(transform->rotation));
            }
            return context;
        }

        Matrix4f MakeBoneWorld(const Vector3f& position, const Quaternion& rotation, const Vector3f& scale) {
            Matrix4f matrix(1.0f);
            matrix = Math::Translate(matrix, position);
            matrix = matrix * glm::mat4_cast(rotation);
            matrix = Math::Scale(matrix, scale);
            return matrix;
        }

        Quaternion QuaternionFromYAxis(const Vector3f& direction) {
            const Vector3f y_axis(0.0f, 1.0f, 0.0f);
            const Float dot = glm::dot(y_axis, direction);
            if (dot > 0.9999f) {
                return Quaternion(1.0f, 0.0f, 0.0f, 0.0f);
            }
            if (dot < -0.9999f) {
                return Quaternion(0.0f, 1.0f, 0.0f, 0.0f);
            }
            const Vector3f cross = glm::cross(y_axis, direction);
            Quaternion rotation(1.0f + dot, cross.x, cross.y, cross.z);
            return glm::normalize(rotation);
        }

        Vector3f OrthogonalDirection(const Vector3f& direction) {
            const Vector3f hint = std::fabs(direction.y) < 0.9f ? Vector3f(0.0f, 1.0f, 0.0f) : Vector3f(1.0f, 0.0f, 0.0f);
            Vector3f result = hint - direction * glm::dot(hint, direction);
            const Float length = glm::length(result);
            return length > 1.0e-5f ? result / length : Vector3f(1.0f, 0.0f, 0.0f);
        }

        Vector3f ToWorldPosition(const RagdollTransformContext& context, const Vector3f& local_position) {
            return context.position + context.rotation * local_position;
        }

        Quaternion ToWorldRotation(const RagdollTransformContext& context, const Quaternion& local_rotation) {
            return glm::normalize(context.rotation * local_rotation);
        }

        Vector3f ToLocalPosition(const RagdollTransformContext& context, const Vector3f& world_position) {
            return glm::conjugate(context.rotation) * (world_position - context.position);
        }

        Quaternion ToLocalRotation(const RagdollTransformContext& context, const Quaternion& world_rotation) {
            return glm::normalize(glm::conjugate(context.rotation) * world_rotation);
        }

    } // namespace

    void Physics3DBackend::createRagdoll(State& state, entt::registry& registry, const entt::entity entity, const UInt32 key) {
        auto* world = GetPhysicsSystem()->getWorld3d();
        if (!world) {
            return;
        }
        auto& mesh = registry.get<MeshRendererComponent>(entity);
        const Skeleton* skeleton = mesh.skeleton.get();
        if (!skeleton || skeleton->getNodeCount() == 0) {
            return;
        }
        const Size_t node_count = skeleton->getNodeCount();
        DynamicArray<Matrix4f> model_matrices{};
        if (registry.all_of<AnimationPoseComponent>(entity)) {
            const auto& pose = registry.get<AnimationPoseComponent>(entity);
            if (pose.world_matrices.size() == node_count) {
                model_matrices = pose.world_matrices;
            }
        }
        if (model_matrices.size() != node_count) {
            skeleton->computeBindWorldMatrices(model_matrices);
        }

        const RagdollTransformContext context = ReadTransformContext(registry, entity);
        RagdollRuntime runtime;
        runtime.node_count = node_count;
        runtime.bodies.resize(node_count, 0);

        DynamicArray<Vector3f> body_positions{};
        body_positions.resize(node_count);
        DynamicArray<Quaternion> body_rotations{};
        body_rotations.resize(node_count, Quaternion(1.0f, 0.0f, 0.0f, 0.0f));

        for (Size_t i = 0; i < node_count; ++i) {
            const Matrix4f& model_matrix = model_matrices[i];
            const Vector3f model_position(model_matrix[3]);
            const Quaternion model_rotation = glm::normalize(glm::quat_cast(model_matrix));
            const Vector3f world_position = ToWorldPosition(context, model_position);
            const Quaternion world_rotation = ToWorldRotation(context, model_rotation);

            const SkeletonNode& node = skeleton->getNode(static_cast<Int32>(i));
            Vector3f scale = node.bind_pose.scale;
            if (scale.x <= 0.0001f || scale.y <= 0.0001f || scale.z <= 0.0001f) {
                scale = Vector3f(1.0f, 1.0f, 1.0f);
            }

            BodyCreateInfo body_info;
            body_info.type = RigidBodyType::Dynamic;
            body_info.position = world_position;
            body_info.rotation = world_rotation;
            body_info.gravity_scale = 1.0f;
            body_info.linear_damping = 0.05f;
            body_info.angular_damping = 0.05f;
            body_info.user_data = key;
            body_info.emit_contact_events = false;
            const UInt64 body = world->createBody(body_info);
            if (body == 0) {
                continue;
            }
            runtime.bodies[i] = body;
            body_positions[i] = world_position;
            body_rotations[i] = world_rotation;

            Int32 child = -1;
            for (Size_t j = 0; j < node_count; ++j) {
                if (skeleton->getNode(static_cast<Int32>(j)).parent == static_cast<Int32>(i)) {
                    child = static_cast<Int32>(j);
                    break;
                }
            }

            if (child >= 0) {
                const Vector3f child_model_position(model_matrices[static_cast<Size_t>(child)][3]);
                const Vector3f child_world_position = ToWorldPosition(context, child_model_position);
                const Vector3f delta = child_world_position - world_position;
                const Float length = glm::length(delta);
                if (length > 0.001f) {
                    const Vector3f world_direction = delta / length;
                    const Vector3f local_direction = glm::conjugate(world_rotation) * world_direction;
                    const Float radius = Math::Clamp(length * 0.15f, 0.06f, 0.25f);
                    CapsuleShapeCreateInfo shape_info;
                    shape_info.offset = local_direction * (length * 0.5f);
                    shape_info.rotation = Math::EulerAngles(QuaternionFromYAxis(local_direction));
                    shape_info.radius = radius;
                    shape_info.half_height = Math::Max(length * 0.5f - radius, 0.01f);
                    shape_info.density = 1000.0f;
                    shape_info.friction = 0.5f;
                    shape_info.restitution = 0.0f;
                    shape_info.user_data = key;
                    world->createCapsuleShape(body, shape_info);
                }
            } else {
                SphereShapeCreateInfo shape_info;
                shape_info.radius = 0.1f;
                shape_info.density = 1000.0f;
                shape_info.friction = 0.5f;
                shape_info.restitution = 0.0f;
                shape_info.user_data = key;
                world->createSphereShape(body, shape_info);
            }
        }

        for (Size_t i = 0; i < node_count; ++i) {
            const Int32 parent = skeleton->getNode(static_cast<Int32>(i)).parent;
            if (parent < 0 || runtime.bodies[i] == 0 || runtime.bodies[static_cast<Size_t>(parent)] == 0) {
                continue;
            }
            const Size_t parent_index = static_cast<Size_t>(parent);
            const Vector3f delta = body_positions[i] - body_positions[parent_index];
            const Float length = glm::length(delta);
            const Vector3f world_direction = length > 0.001f ? delta / length : Vector3f(0.0f, 1.0f, 0.0f);
            const Vector3f normal_world = OrthogonalDirection(world_direction);
            const Quaternion parent_conjugate = glm::conjugate(body_rotations[parent_index]);
            const Quaternion child_conjugate = glm::conjugate(body_rotations[i]);

            ConstraintCreateInfo constraint_info;
            constraint_info.type = ConstraintType::SwingTwist;
            constraint_info.body_a = runtime.bodies[parent_index];
            constraint_info.body_b = runtime.bodies[i];
            constraint_info.anchor_a = parent_conjugate * delta;
            constraint_info.anchor_b = Vector3f(0.0f, 0.0f, 0.0f);
            constraint_info.axis_a = parent_conjugate * world_direction;
            constraint_info.axis_b = child_conjugate * world_direction;
            constraint_info.normal_a = parent_conjugate * normal_world;
            constraint_info.normal_b = child_conjugate * normal_world;
            constraint_info.enable_limit = true;
            constraint_info.lower_limit = -0.5f;
            constraint_info.upper_limit = 0.5f;
            constraint_info.cone_angle = 0.6f;
            constraint_info.collide_bodies = false;

            const UInt64 constraint = world->createConstraint(constraint_info);
            if (constraint != 0) {
                runtime.constraints.push_back(constraint);
            }
        }

        state.ragdolls.emplace(key, std::move(runtime));
    }

    void Physics3DBackend::destroyRagdoll(State& state, const UInt32 key) {
        const auto it = state.ragdolls.find(key);
        if (it == state.ragdolls.end()) {
            return;
        }
        auto* world = GetPhysicsSystem()->getWorld3d();
        if (world) {
            for (const UInt64 constraint : it->second.constraints) {
                world->destroyConstraint(constraint);
            }
            for (const UInt64 body : it->second.bodies) {
                if (body != 0) {
                    world->destroyBody(body);
                }
            }
        }
        state.ragdolls.erase(it);
    }

    void Physics3DBackend::destroyAllRagdolls(State& state) {
        DynamicArray<UInt32> keys{};
        keys.reserve(state.ragdolls.size());
        for (const auto& [key, runtime] : state.ragdolls) {
            (void)runtime;
            keys.push_back(key);
        }
        for (const UInt32 key : keys) {
            destroyRagdoll(state, key);
        }
    }

    void Physics3DBackend::syncRagdolls(State& state, entt::registry& registry) {
        auto* world = GetPhysicsSystem()->getWorld3d();
        if (!world) {
            return;
        }

        DynamicArray<UInt32> to_destroy{};
        for (const auto& [key, runtime] : state.ragdolls) {
            (void)runtime;
            const entt::entity entity = static_cast<entt::entity>(key);
            if (!registry.valid(entity) || !registry.all_of<AnimationDriveModeComponent, AnimationPoseComponent, MeshRendererComponent>(entity)) {
                to_destroy.push_back(key);
                continue;
            }
            const auto& drive = registry.get<AnimationDriveModeComponent>(entity);
            if (!drive.enabled || (drive.mode != AnimationDriveModeComponent::DriveMode::Ragdoll
                                   && drive.mode != AnimationDriveModeComponent::DriveMode::Partial)) {
                to_destroy.push_back(key);
            }
        }
        for (const UInt32 key : to_destroy) {
            destroyRagdoll(state, key);
        }

        for (auto entity : registry.view<AnimationDriveModeComponent, AnimationPoseComponent, MeshRendererComponent>()) {
            const auto& drive = registry.get<AnimationDriveModeComponent>(entity);
            if (!drive.enabled || (drive.mode != AnimationDriveModeComponent::DriveMode::Ragdoll
                                   && drive.mode != AnimationDriveModeComponent::DriveMode::Partial)) {
                continue;
            }
            const UInt32 key = static_cast<UInt32>(entity);
            auto& mesh = registry.get<MeshRendererComponent>(entity);
            const Skeleton* skeleton = mesh.skeleton.get();
            if (!skeleton || skeleton->getNodeCount() == 0) {
                continue;
            }
            auto it = state.ragdolls.find(key);
            if (it == state.ragdolls.end()) {
                createRagdoll(state, registry, entity, key);
                it = state.ragdolls.find(key);
                if (it == state.ragdolls.end()) {
                    continue;
                }
            }
            const auto& runtime = it->second;
            const Size_t node_count = runtime.node_count;
            if (node_count != skeleton->getNodeCount()) {
                destroyRagdoll(state, key);
                createRagdoll(state, registry, entity, key);
                continue;
            }

            const RagdollTransformContext context = ReadTransformContext(registry, entity);
            DynamicArray<Vector3f> positions{};
            positions.resize(node_count);
            DynamicArray<Quaternion> rotations{};
            rotations.resize(node_count, Quaternion(1.0f, 0.0f, 0.0f, 0.0f));
            for (Size_t i = 0; i < node_count; ++i) {
                if (runtime.bodies[i] != 0) {
                    positions[i] = world->getBodyPosition(runtime.bodies[i]);
                    rotations[i] = world->getBodyRotation(runtime.bodies[i]);
                } else {
                    const Vector3f local_position = skeleton->getNode(static_cast<Int32>(i)).bind_pose.position;
                    positions[i] = ToWorldPosition(context, local_position);
                    rotations[i] = context.rotation;
                }
            }

            DynamicArray<Matrix4f> ragdoll_world{};
            ragdoll_world.resize(node_count);
            for (Size_t i = 0; i < node_count; ++i) {
                const Vector3f local_position = ToLocalPosition(context, positions[i]);
                const Quaternion local_rotation = ToLocalRotation(context, rotations[i]);
                Vector3f scale = skeleton->getNode(static_cast<Int32>(i)).bind_pose.scale;
                if (scale.x <= 0.0001f || scale.y <= 0.0001f || scale.z <= 0.0001f) {
                    scale = Vector3f(1.0f, 1.0f, 1.0f);
                }
                ragdoll_world[i] = MakeBoneWorld(local_position, local_rotation, scale);
            }

            DynamicArray<BoneBindPose> ragdoll_local{};
            ragdoll_local.resize(node_count);
            for (Size_t i = 0; i < node_count; ++i) {
                const Int32 parent = skeleton->getNode(static_cast<Int32>(i)).parent;
                const Vector3f scale = skeleton->getNode(static_cast<Int32>(i)).bind_pose.scale;
                if (parent >= 0) {
                    const Matrix4f local_matrix = Math::Inverse(ragdoll_world[static_cast<Size_t>(parent)]) * ragdoll_world[i];
                    ragdoll_local[i].position = Vector3f(local_matrix[3]);
                    ragdoll_local[i].rotation = glm::normalize(glm::quat_cast(local_matrix));
                    ragdoll_local[i].scale = scale;
                } else {
                    ragdoll_local[i].position = Vector3f(ragdoll_world[i][3]);
                    ragdoll_local[i].rotation = glm::normalize(glm::quat_cast(ragdoll_world[i]));
                    ragdoll_local[i].scale = scale;
                }
            }

            const auto& pose_component = registry.get<AnimationPoseComponent>(entity);
            DynamicArray<BoneBindPose> local_poses = ragdoll_local;
            const Float blend = drive.mode == AnimationDriveModeComponent::DriveMode::Ragdoll
                ? 1.0f : Math::Clamp(drive.ragdoll_blend, 0.0f, 1.0f);
            if (blend < 1.0f && pose_component.local_poses.size() == node_count) {
                for (Size_t i = 0; i < node_count; ++i) {
                    const BoneBindPose& animated = pose_component.local_poses[i];
                    local_poses[i].position = glm::mix(animated.position, ragdoll_local[i].position, blend);
                    local_poses[i].rotation = glm::slerp(animated.rotation, ragdoll_local[i].rotation, blend);
                    local_poses[i].scale = animated.scale;
                }
            }

            DynamicArray<Matrix4f> world_matrices{};
            skeleton->computeWorldMatrices(local_poses, world_matrices);
            DynamicArray<Matrix4f> skinning_matrices{};
            skeleton->computeSkinningMatrices(world_matrices, skinning_matrices);
            auto& pose = registry.get<AnimationPoseComponent>(entity);
            pose.local_poses = std::move(local_poses);
            pose.world_matrices = std::move(world_matrices);
            pose.skinning_matrices = skinning_matrices;
            pose.dirty = true;
            mesh.skinning_matrices = std::move(skinning_matrices);
        }
    }

} // dodoe
