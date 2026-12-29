// do@Redlive

#include "animator2d_run_sys.h"

#include "runtime/function/world/components.h"
#include "runtime/function/animation/animator_controller.h"
#include "runtime/function/animation/animator_instance.h"
#include "runtime/function/animation/anim2d_clip.h"
#include "runtime/function/render/pixel2d/sprite.h"
#include "runtime/resource/asset/asset_manager.h"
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

        const Anim2DClip* Resolve2DClip(const AnimatorClipRef& ref) {
            if (ref.type != AnimatorClipType::Clip2D) {
                return nullptr;
            }
            return RequestLoadedResource<Anim2DClip>(ref.clip_2d.getObjectID());
        }

        Float StateDurationMs2D(const AnimatorState& state) {
            if (state.use_blend_tree) {
                Float max_ms = 0.0f;
                for (const auto& child : state.blend_tree.children) {
                    if (const Anim2DClip* clip = Resolve2DClip(child.clip)) {
                        max_ms = std::max(max_ms, clip->totalDurationMs());
                    }
                }
                return max_ms;
            }
            const Anim2DClip* clip = Resolve2DClip(state.clip);
            return clip ? clip->totalDurationMs() : 0.0f;
        }

        Bool Resolve2DFrame(const Anim2DClip& clip, const Float time_ms, const Bool loop, Size_t& out_frame_id) {
            const DynamicArray<AnimFrame2D>& frames = clip.getFrames();
            if (frames.empty()) {
                return false;
            }
            const Float total_ms = clip.totalDurationMs();
            if (total_ms <= 0.0f) {
                return false;
            }
            Float cycle_time = loop ? glm::mod(time_ms, total_ms) : Math::Clamp(time_ms, 0.0f, total_ms);
            Size_t frame_id = 0;
            while (frame_id + 1 < frames.size() && cycle_time >= frames[frame_id].duration) {
                cycle_time -= frames[frame_id].duration;
                ++frame_id;
            }
            out_frame_id = frame_id;
            return true;
        }

        void Apply2DClipFrame(Registry& reg,
                              Entity entity,
                              const Anim2DClip& clip,
                              const Size_t frame_id,
                              AnimatorLayerRuntime& runtime) {
            const DynamicArray<AnimFrame2D>& frames = clip.getFrames();
            if (frame_id >= frames.size() || !entity.hasComponent<SpriteRendererComponent>()) {
                return;
            }
            const AnimFrame2D& frame = frames[frame_id];
            if (!frame.texture.isValid()) {
                return;
            }
            const ObjectID texture_id = frame.texture.getObjectID();
            const ObjectID sprite_id{texture_id.asset_id, texture_id.local_id};
            if (Sprite* sprite = RequestLoadedResource<Sprite>(sprite_id)) {
                auto& sprite_renderer = reg.get<SpriteRendererComponent>(entity);
                const ObjectHandle sprite_handle = sprite->getHandle();
                if (runtime.applied_frame_id == frame_id
                    && sprite_renderer.animation_sprite_override == sprite_handle) {
                    return;
                }
                sprite_renderer.animation_sprite_override = sprite_handle;
                sprite_renderer.dirty = true;
                runtime.applied_frame_id = frame_id;
            }
        }

        void ClearEntityRequests(Registry& reg, Entity entity) {
            if (reg.all_of<PlayAnimationRequest>(entity)) reg.remove<PlayAnimationRequest>(entity);
            if (reg.all_of<StopAnimationRequest>(entity)) reg.remove<StopAnimationRequest>(entity);
            if (reg.all_of<ResumeAnimationRequest>(entity)) reg.remove<ResumeAnimationRequest>(entity);
        }
    }

    Animator2DRunSystem::~Animator2DRunSystem() = default;

    SystemAccess Animator2DRunSystem::getAccess() const {
        return SystemAccessBuilder{}
            .readsComponents<AnimatorComponent, SpriteRendererComponent, MeshRendererComponent,
                             PlayAnimationRequest, StopAnimationRequest, ResumeAnimationRequest,
                             ActiveComponent, HierarchyComponent>()
            .writesComponents<AnimatorComponent, SpriteRendererComponent,
                              PlayAnimationRequest, StopAnimationRequest, ResumeAnimationRequest>()
            .hasStructuralChanges(true)
            .build();
    }

    void Animator2DRunSystem::update(Registry& reg, float dt) {
        auto view = reg.view<AnimatorComponent>();
        DynamicArray<Entity> owned_entities;
        for (auto entity : view) {
            if (reg.all_of<MeshRendererComponent>(entity)) {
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
                if (entity.hasComponent<SpriteRendererComponent>()) {
                    auto& sprite_renderer = reg.get<SpriteRendererComponent>(entity);
                    if (sprite_renderer.animation_sprite_override.isAssigned()) {
                        sprite_renderer.animation_sprite_override = ObjectHandle{};
                        sprite_renderer.dirty = true;
                    }
                }
                continue;
            }

            const Size_t layer_count = AnimatorInstance::layerCount(*controller);
            for (Size_t layer_index = 0; layer_index < layer_count; ++layer_index) {
                AnimatorLayer layer_info = AnimatorInstance::resolveLayer(*controller, layer_index);
                AnimatorLayerRuntime& runtime = instance->layer(layer_index);
                instance->clearCrossFade(layer_index);
                if (runtime.cur_state >= controller->getStateCount()) {
                    continue;
                }

                const AnimatorState& state = controller->getState(runtime.cur_state);
                if (state.use_blend_tree) {
                    const Float total_ms = StateDurationMs2D(state);
                    if (total_ms <= 0.0f) {
                        continue;
                    }
                    DynamicArray<Float> weights;
                    instance->evaluateBlendTreeWeights(*controller, state.blend_tree, weights);

                    const AnimatorBlendTreeChild* best_child = nullptr;
                    const Anim2DClip* clip = nullptr;
                    Float best_weight = 0.0f;
                    for (Size_t i = 0; i < state.blend_tree.children.size() && i < weights.size(); ++i) {
                        if (weights[i] <= 1e-6f || weights[i] <= best_weight) {
                            continue;
                        }
                        const Anim2DClip* candidate = Resolve2DClip(state.blend_tree.children[i].clip);
                        if (!candidate || candidate->getFrames().empty() || candidate->totalDurationMs() <= 0.0f) {
                            continue;
                        }
                        best_weight = weights[i];
                        best_child = &state.blend_tree.children[i];
                        clip = candidate;
                    }
                    if (!best_child || !clip) {
                        continue;
                    }

                    instance->advanceTime(layer_index, *controller, state, layer_info.speed, animator.speed, dt);
                    const Bool clip_loop = state.loop && clip->getLoop();
                    const Float child_speed = best_child->speed > 0.0f ? best_child->speed : 1.0f;
                    instance->fireEventsAt(runtime.prev_state_time * child_speed,
                                           runtime.state_time * child_speed,
                                           clip->getEvents(),
                                           clip->totalDurationMs(),
                                           clip_loop);
                    if (instance->evaluateTransitions(*controller, layer_index, total_ms, 0.0f)) {
                        instance->clearCrossFade(layer_index);
                        continue;
                    }

                    Size_t frame_id = 0;
                    if (!Resolve2DFrame(*clip, runtime.state_time * child_speed, clip_loop, frame_id)) {
                        continue;
                    }
                    runtime.cur_frame_id = frame_id;
                    if (layer_info.weight > 0.0f
                        && layer_info.blend_mode == AnimatorLayerBlendMode::Override) {
                        Apply2DClipFrame(reg, entity, *clip, frame_id, runtime);
                    }
                    continue;
                }

                const Anim2DClip* clip = Resolve2DClip(state.clip);
                if (!clip || clip->getFrames().empty()) {
                    continue;
                }
                const Float total_ms = clip->totalDurationMs();
                if (total_ms <= 0.0f) {
                    continue;
                }
                const Bool loop = state.loop && clip->getLoop();

                instance->advanceTime(layer_index, *controller, state, layer_info.speed, animator.speed, dt);
                instance->fireEvents(layer_index, clip->getEvents(), total_ms, loop);
                if (instance->evaluateTransitions(*controller, layer_index, total_ms, 0.0f)) {
                    instance->clearCrossFade(layer_index);
                    continue;
                }

                Size_t frame_id = 0;
                if (!Resolve2DFrame(*clip, runtime.state_time, loop, frame_id)) {
                    continue;
                }
                runtime.cur_frame_id = frame_id;
                if (layer_info.weight > 0.0f
                    && layer_info.blend_mode == AnimatorLayerBlendMode::Override) {
                    Apply2DClipFrame(reg, entity, *clip, frame_id, runtime);
                }
            }
        }

        for (Entity entity : owned_entities) {
            ClearEntityRequests(reg, entity);
        }
    }

} // dodoe
