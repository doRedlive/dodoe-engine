// do@Redlive

#pragma once

#include "dopch.h"

#include "runtime/function/animation/animator_controller.h"

namespace dodoe {

    struct AnimatorLayerRuntime {
        Size_t cur_state{0};
        Float state_time{0.0f};
        Float prev_state_time{0.0f};
        Size_t cur_frame_id{0};
        Size_t applied_frame_id{static_cast<Size_t>(-1)};
        Bool state_initialized{false};
        Size_t fade_from_state{static_cast<Size_t>(-1)};
        Float fade_from_time{0.0f};
        Float fade_duration{0.0f};
        Float fade_elapsed{0.0f};
        AnimatorInterruptionSource fade_interruption_source{AnimatorInterruptionSource::None};
        Bool fade_ordered_interruption{true};
    };

    class AnimatorInstance {
    public:
        UnorderedMap<String, Float> parameters{};
        Bool playing{false};
        Bool auto_played{false};
        Bool stop_requested{false};
        Bool resume_requested{false};
        String play_request{};
        Float play_request_fade{0.0f};
        DynamicArray<String> pending_events{};
        DynamicArray<AnimatorLayerRuntime> layers{};
        InstanceID controller_instance_id{0};

        AnimatorInstance() = default;

        void reset();
        void ensureController(const AnimatorController& controller);
        void applyRequests(const AnimatorController& controller);
        void ensureDefaultStates(const AnimatorController& controller);

        [[nodiscard]] static Size_t layerCount(const AnimatorController& controller);
        [[nodiscard]] static AnimatorLayer resolveLayer(const AnimatorController& controller, Size_t index);
        [[nodiscard]] AnimatorLayerRuntime& layer(Size_t index);
        [[nodiscard]] const AnimatorLayerRuntime& layer(Size_t index) const;

        void setParameter(const String& name, Float value);
        [[nodiscard]] Float getParameter(const AnimatorController& controller, const String& name) const;
        [[nodiscard]] static Float parameterDefault(const AnimatorParameter& parameter);
        [[nodiscard]] Bool evaluateCondition(const AnimatorController& controller,
                                             const AnimatorCondition& condition) const;

        [[nodiscard]] Float stateSpeed(const AnimatorController& controller,
                                       const AnimatorState& state,
                                       Float layer_speed) const;
        void advanceTime(Size_t layer_index,
                         const AnimatorController& controller,
                         const AnimatorState& state,
                         Float layer_speed,
                         Float animator_speed,
                         Float dt);
        void fireEvents(Size_t layer_index,
                        const DynamicArray<AnimClipEvent>& events,
                        Float total_ms,
                        Bool loop);
        void fireEventsAt(Float start_ms,
                          Float end_ms,
                          const DynamicArray<AnimClipEvent>& events,
                          Float total_ms,
                          Bool loop);

        void beginCrossFade(Size_t layer_index,
                            Size_t from_state,
                            Float from_time_ms,
                            Float duration_seconds,
                            AnimatorInterruptionSource interruption_source = AnimatorInterruptionSource::None,
                            Bool ordered_interruption = true);
        void clearCrossFade(Size_t layer_index);
        void advanceCrossFade(Size_t layer_index,
                              const AnimatorController& controller,
                              Float layer_speed,
                              Float animator_speed,
                              Float dt);
        [[nodiscard]] Float crossFadeWeight(Size_t layer_index) const;
        [[nodiscard]] Bool hasActiveCrossFade(Size_t layer_index, const AnimatorController& controller) const;

        [[nodiscard]] Bool evaluateTransitions(const AnimatorController& controller,
                                               Size_t layer_index,
                                               Float current_total_ms,
                                               Float fade_total_ms);
        [[nodiscard]] Bool applyPlayRequest(const AnimatorController& controller,
                                            const String& state_name,
                                            Float fade_duration = 0.0f);
        void evaluateBlendTreeWeights(const AnimatorController& controller,
                                      const AnimatorBlendTree& tree,
                                      DynamicArray<Float>& out_weights) const;
    };

} // dodoe
