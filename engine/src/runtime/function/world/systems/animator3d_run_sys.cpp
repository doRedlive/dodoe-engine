// do@Redlive

#include "animator3d_run_sys.h"

#include "runtime/function/world/components.h"
#include "runtime/function/animation/animator_controller.h"
#include "runtime/function/animation/animator_instance.h"
#include "runtime/function/animation/anim_clip.h"
#include "runtime/function/animation/skeleton.h"
#include "runtime/function/render/mesh_draw/mesh.h"
#include "runtime/resource/asset/asset_manager.h"
#include "runtime/resource/asset/types/mesh_asset.h"
#include "runtime/resource/file/file_id.h"
#include "runtime/resource/resource_manager.h"

namespace dodoe {

    namespace {
        template<typename T>
        T* RequestLoadedResource(const ObjectID& id) {
            auto& resources = ResourceManager::Self();
            resources.requestLoad<T>(id);
            return resources.findLoaded<T>(id);
        }

        const AnimClip* Resolve3DClip(const AnimatorClipRef& ref) {
            if (ref.type != AnimatorClipType::Clip3D) {
                return nullptr;
            }
            return RequestLoadedResource<AnimClip>(ref.clip_3d.getObjectID());
        }

        Float StateDurationMs3D(const AnimatorState& state) {
            if (state.use_blend_tree) {
                Float max_ms = 0.0f;
                for (const auto& child : state.blend_tree.children) {
                    if (const AnimClip* clip = Resolve3DClip(child.clip)) {
                        if (clip->duration > 0.0f) {
                            max_ms = std::max(max_ms, clip->duration * 1000.0f);
                        }
                    }
                }
                return max_ms;
            }
            const AnimClip* clip = Resolve3DClip(state.clip);
            return clip ? clip->duration * 1000.0f : 0.0f;
        }

        Bool MaskAllowsBone(const AvatarMask* mask, const String& bone_name) {
            if (!mask || mask->use_all_bones) {
                return true;
            }
            for (const String& bone : mask->bones) {
                if (bone == bone_name) {
                    return true;
                }
            }
            return false;
        }

        Bool SampleState3D(const AnimatorController& controller,
                           const AnimatorInstance& instance,
                           const AnimatorState& state,
                           const Skeleton& skeleton,
                           const Float state_time_ms,
                           DynamicArray<BoneBindPose>& out_poses) {
            if (!state.use_blend_tree) {
                const AnimClip* clip = Resolve3DClip(state.clip);
                if (!clip || clip->duration <= 0.0f) {
                    return false;
                }
                const Bool loop = state.loop && clip->loop;
                Float sample_time = state_time_ms / 1000.0f;
                if (loop) {
                    sample_time = glm::mod(sample_time, clip->duration);
                }
                else {
                    sample_time = Math::Clamp(sample_time, 0.0f, clip->duration);
                }
                clip->sample(skeleton, sample_time, out_poses);
                return true;
            }

            DynamicArray<Float> weights;
            instance.evaluateBlendTreeWeights(controller, state.blend_tree, weights);
            DynamicArray<BoneBindPose> blended;
            DynamicArray<BoneBindPose> child_poses;
            Float total_weight = 0.0f;
            Bool has_pose = false;
            for (Size_t i = 0; i < state.blend_tree.children.size() && i < weights.size(); ++i) {
                if (weights[i] <= 1e-6f) {
                    continue;
                }
                const AnimatorBlendTreeChild& child = state.blend_tree.children[i];
                const AnimClip* clip = Resolve3DClip(child.clip);
                if (!clip || clip->duration <= 0.0f) {
                    continue;
                }
                const Bool loop = state.loop && clip->loop;
                const Float child_speed = child.speed > 0.0f ? child.speed : 1.0f;
                Float sample_time = (state_time_ms / 1000.0f) * child_speed;
                if (loop) {
                    sample_time = glm::mod(sample_time, clip->duration);
                }
                else {
                    sample_time = Math::Clamp(sample_time, 0.0f, clip->duration);
                }
                clip->sample(skeleton, sample_time, child_poses);
                if (!has_pose) {
                    blended = child_poses;
                    total_weight = weights[i];
                    has_pose = true;
                }
                else {
                    const Float new_total = total_weight + weights[i];
                    const Float t = new_total > 1e-6f ? weights[i] / new_total : 0.0f;
                    const Size_t count = std::min(blended.size(), child_poses.size());
                    for (Size_t j = 0; j < count; ++j) {
                        blended[j].position = glm::mix(blended[j].position, child_poses[j].position, t);
                        blended[j].rotation = Math::Normalize(
                            glm::slerp(blended[j].rotation, child_poses[j].rotation, t));
                        blended[j].scale = glm::mix(blended[j].scale, child_poses[j].scale, t);
                    }
                    total_weight = new_total;
                }
            }
            if (!has_pose) {
                return false;
            }
            out_poses = std::move(blended);
            return true;
        }

        void ClearEntityRequests(Registry& reg, Entity entity) {
            if (reg.all_of<PlayAnimationRequest>(entity)) reg.remove<PlayAnimationRequest>(entity);
            if (reg.all_of<StopAnimationRequest>(entity)) reg.remove<StopAnimationRequest>(entity);
            if (reg.all_of<ResumeAnimationRequest>(entity)) reg.remove<ResumeAnimationRequest>(entity);
        }
    }

    Animator3DRunSystem::~Animator3DRunSystem() = default;

    SystemAccess Animator3DRunSystem::getAccess() const {
        return SystemAccessBuilder{}
            .readsComponents<AnimatorComponent, MeshRendererComponent, AnimationPoseComponent,
                             PlayAnimationRequest, StopAnimationRequest, ResumeAnimationRequest,
                             ActiveComponent, HierarchyComponent>()
            .writesComponents<AnimatorComponent, MeshRendererComponent, AnimationPoseComponent,
                              PlayAnimationRequest, StopAnimationRequest, ResumeAnimationRequest>()
            .hasStructuralChanges(true)
            .build();
    }

    void Animator3DRunSystem::update(Registry& reg, float dt) {
        auto view = reg.view<AnimatorComponent>();
        DynamicArray<Entity> owned_entities;
        for (auto entity : view) {
            if (!reg.all_of<MeshRendererComponent>(entity)) {
                continue;
            }
            owned_entities.push_back(entity);
            auto& animator = reg.get<AnimatorComponent>(entity);
            AnimatorInstance* instance = GetOrCreateAnimatorInstance(animator);
            instance->pending_events.clear();
            if (!entity.activeInHierarchy()) {
                continue;
            }
            const AnimatorController* controller = RequestLoadedResource<AnimatorController>(
                animator.controller.getObjectID());
            if (!controller) continue;

            instance->ensureController(*controller);

            if (reg.all_of<PlayAnimationRequest>(entity)) {
                const auto& request = reg.get<PlayAnimationRequest>(entity);
                instance->applyPlayRequest(*controller, request.name, request.fade);
            }
            instance->applyRequests(*controller);

            if (animator.play_on_awake && !instance->playing && !instance->auto_played) {
                instance->playing = true;
                instance->auto_played = true;
            }
            instance->ensureDefaultStates(*controller);

            if (!instance->playing) {
                continue;
            }

            auto& mesh_renderer = reg.get<MeshRendererComponent>(entity);
            const ObjectID skeleton_id = mesh_renderer.skeleton.getObjectID();
            Skeleton* skeleton = nullptr;
            if (skeleton_id.isValid()) {
                skeleton = RequestLoadedResource<Skeleton>(skeleton_id);
            }
            else if (const Mesh* mesh = RequestLoadedResource<Mesh>(mesh_renderer.mesh.getObjectID())) {
                skeleton = mesh->getSkeleton().getAs<Skeleton>();
            }
            if (!skeleton || skeleton->getNodeCount() == 0) {
                continue;
            }
            const Size_t node_count = skeleton->getNodeCount();

            DynamicArray<BoneBindPose> final_poses;
            final_poses.resize(node_count);
            for (Size_t i = 0; i < node_count; ++i) {
                final_poses[i] = skeleton->getNode(static_cast<Int32>(i)).bind_pose;
            }
            Bool any_layer_sampled = false;

            const Size_t layer_count = AnimatorInstance::layerCount(*controller);
            for (Size_t layer_index = 0; layer_index < layer_count; ++layer_index) {
                const AnimatorLayer layer_info = AnimatorInstance::resolveLayer(*controller, layer_index);
                AnimatorLayerRuntime& runtime = instance->layer(layer_index);
                if (runtime.cur_state >= controller->getStateCount()) {
                    continue;
                }

                const AnimatorState& state = controller->getState(runtime.cur_state);
                const Float total_ms = StateDurationMs3D(state);
                if (total_ms <= 0.0f) {
                    continue;
                }

                if (!state.use_blend_tree) {
                    const AnimClip* clip = Resolve3DClip(state.clip);
                    if (!clip || clip->duration <= 0.0f) {
                        continue;
                    }
                    instance->advanceTime(layer_index, *controller, state, layer_info.speed, animator.speed, dt);
                    instance->fireEvents(layer_index, clip->events, total_ms, state.loop && clip->loop);
                }
                else {
                    instance->advanceTime(layer_index, *controller, state, layer_info.speed, animator.speed, dt);
                    DynamicArray<Float> weights;
                    instance->evaluateBlendTreeWeights(*controller, state.blend_tree, weights);
                    for (Size_t i = 0; i < state.blend_tree.children.size() && i < weights.size(); ++i) {
                        if (weights[i] <= 1e-6f) {
                            continue;
                        }
                        const AnimatorBlendTreeChild& child = state.blend_tree.children[i];
                        const AnimClip* child_clip = Resolve3DClip(child.clip);
                        if (!child_clip || child_clip->duration <= 0.0f) {
                            continue;
                        }
                        const Float child_speed = child.speed > 0.0f ? child.speed : 1.0f;
                        instance->fireEventsAt(runtime.prev_state_time * child_speed,
                                               runtime.state_time * child_speed,
                                               child_clip->events,
                                               child_clip->duration * 1000.0f,
                                               state.loop && child_clip->loop);
                    }
                }

                Float fade_total_ms = 0.0f;
                if (instance->hasActiveCrossFade(layer_index, *controller)) {
                    const AnimatorState& from_info = controller->getState(runtime.fade_from_state);
                    fade_total_ms = StateDurationMs3D(from_info);
                }
                instance->evaluateTransitions(*controller, layer_index, total_ms, fade_total_ms);

                if (runtime.cur_state >= controller->getStateCount()) {
                    instance->clearCrossFade(layer_index);
                    continue;
                }
                const AnimatorState& target_state = controller->getState(runtime.cur_state);
                DynamicArray<BoneBindPose> layer_poses;
                if (!SampleState3D(*controller, *instance, target_state, *skeleton, runtime.state_time, layer_poses)) {
                    instance->clearCrossFade(layer_index);
                    continue;
                }

                instance->advanceCrossFade(layer_index, *controller, layer_info.speed, animator.speed, dt);
                if (instance->hasActiveCrossFade(layer_index, *controller)) {
                    const AnimatorLayerRuntime& fade_runtime = instance->layer(layer_index);
                    const AnimatorState& from_state = controller->getState(fade_runtime.fade_from_state);
                    DynamicArray<BoneBindPose> from_poses;
                    if (SampleState3D(*controller, *instance, from_state, *skeleton, fade_runtime.fade_from_time, from_poses)) {
                        const Float weight = instance->crossFadeWeight(layer_index);
                        const Size_t count = std::min(layer_poses.size(), from_poses.size());
                        for (Size_t i = 0; i < count; ++i) {
                            layer_poses[i].position = glm::mix(from_poses[i].position, layer_poses[i].position, weight);
                            layer_poses[i].rotation = Math::Normalize(
                                glm::slerp(from_poses[i].rotation, layer_poses[i].rotation, weight));
                            layer_poses[i].scale = glm::mix(from_poses[i].scale, layer_poses[i].scale, weight);
                        }
                    }
                }

                if (layer_info.weight <= 0.0f) {
                    continue;
                }
                const AvatarMask* mask = nullptr;
                if (layer_info.mask_index >= 0
                    && static_cast<Size_t>(layer_info.mask_index) < controller->getMaskCount()) {
                    mask = &controller->getMask(static_cast<Size_t>(layer_info.mask_index));
                }
                const Float layer_weight = Math::Clamp(layer_info.weight, 0.0f, 1.0f);
                const Size_t count = std::min(final_poses.size(), layer_poses.size());
                if (layer_info.blend_mode == AnimatorLayerBlendMode::Override) {
                    for (Size_t i = 0; i < count; ++i) {
                        if (!MaskAllowsBone(mask, skeleton->getNode(static_cast<Int32>(i)).name)) {
                            continue;
                        }
                        final_poses[i].position = glm::mix(final_poses[i].position, layer_poses[i].position, layer_weight);
                        final_poses[i].rotation = Math::Normalize(
                            glm::slerp(final_poses[i].rotation, layer_poses[i].rotation, layer_weight));
                        final_poses[i].scale = glm::mix(final_poses[i].scale, layer_poses[i].scale, layer_weight);
                    }
                }
                else {
                    for (Size_t i = 0; i < count; ++i) {
                        if (!MaskAllowsBone(mask, skeleton->getNode(static_cast<Int32>(i)).name)) {
                            continue;
                        }
                        const BoneBindPose& bind_pose = skeleton->getNode(static_cast<Int32>(i)).bind_pose;
                        final_poses[i].position += (layer_poses[i].position - bind_pose.position) * layer_weight;
                        const Quaternion delta = layer_poses[i].rotation * glm::inverse(bind_pose.rotation);
                        const Quaternion weighted = glm::slerp(
                            Quaternion(1.0f, 0.0f, 0.0f, 0.0f), delta, layer_weight);
                        final_poses[i].rotation = Math::Normalize(final_poses[i].rotation * weighted);
                        if (bind_pose.scale.x != 0.0f && bind_pose.scale.y != 0.0f && bind_pose.scale.z != 0.0f) {
                            const Vector3f ratio(layer_poses[i].scale.x / bind_pose.scale.x,
                                                 layer_poses[i].scale.y / bind_pose.scale.y,
                                                 layer_poses[i].scale.z / bind_pose.scale.z);
                            final_poses[i].scale *= glm::mix(Vector3f(1.0f), ratio, layer_weight);
                        }
                    }
                }
                any_layer_sampled = true;
            }

            if (!any_layer_sampled) {
                continue;
            }

            DynamicArray<Matrix4f> world_matrices;
            DynamicArray<Matrix4f> skinning_matrices;
            skeleton->computeWorldMatrices(final_poses, world_matrices);
            skeleton->computeSkinningMatrices(world_matrices, skinning_matrices);
            mesh_renderer.skinning_matrices.swap(skinning_matrices);

            auto& pose = reg.get_or_emplace<AnimationPoseComponent>(entity);
            pose.local_poses = std::move(final_poses);
            pose.world_matrices = std::move(world_matrices);
            pose.skinning_matrices = mesh_renderer.skinning_matrices;
            pose.dirty = true;
        }

        for (Entity entity : owned_entities) {
            ClearEntityRequests(reg, entity);
        }
    }

} // dodoe
