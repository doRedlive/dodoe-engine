// do@Redlive

#include "animator_instance.h"

#include "runtime/function/animation/anim_clip.h"

#include <algorithm>
#include <cmath>

namespace dodoe {

    namespace {
        Float ClampUnit(const Float value) {
            return value < 0.0f ? 0.0f : (value > 1.0f ? 1.0f : value);
        }
    }

    void AnimatorInstance::reset() {
        parameters.clear();
        playing = false;
        auto_played = false;
        stop_requested = false;
        resume_requested = false;
        play_request.clear();
        play_request_fade = 0.0f;
        pending_events.clear();
        layers.clear();
        controller_instance_id = 0;
    }

    Size_t AnimatorInstance::layerCount(const AnimatorController& controller) {
        return controller.getLayerCount() > 0 ? controller.getLayerCount() : 1;
    }

    AnimatorLayer AnimatorInstance::resolveLayer(const AnimatorController& controller, const Size_t index) {
        if (controller.getLayerCount() > 0) {
            return controller.getLayer(index);
        }
        AnimatorLayer layer{};
        layer.default_state = controller.getDefaultState();
        return layer;
    }

    AnimatorLayerRuntime& AnimatorInstance::layer(const Size_t index) {
        if (index >= layers.size()) {
            layers.resize(index + 1);
        }
        return layers[index];
    }

    const AnimatorLayerRuntime& AnimatorInstance::layer(const Size_t index) const {
        return layers[index];
    }

    void AnimatorInstance::ensureController(const AnimatorController& controller) {
        const Size_t count = layerCount(controller);
        if (controller_instance_id == controller.getInstanceID() && layers.size() == count) {
            return;
        }
        controller_instance_id = controller.getInstanceID();
        layers.clear();
        layers.resize(count);
        for (Size_t i = 0; i < count; ++i) {
            AnimatorLayer info = resolveLayer(controller, i);
            Size_t default_state = info.default_state;
            if (default_state >= controller.getStateCount()) {
                default_state = controller.getDefaultState();
            }
            if (default_state >= controller.getStateCount()) {
                default_state = 0;
            }
            AnimatorLayerRuntime& runtime = layer(i);
            runtime.cur_state = default_state;
            runtime.state_time = 0.0f;
            runtime.prev_state_time = 0.0f;
            runtime.cur_frame_id = 0;
            runtime.applied_frame_id = static_cast<Size_t>(-1);
            runtime.state_initialized = true;
            clearCrossFade(i);
        }
    }

    void AnimatorInstance::applyRequests(const AnimatorController& controller) {
        if (!play_request.empty()) {
            applyPlayRequest(controller, play_request, play_request_fade);
            play_request.clear();
            play_request_fade = 0.0f;
        }
        if (stop_requested) {
            playing = false;
        }
        stop_requested = false;
        if (resume_requested) {
            playing = true;
        }
        resume_requested = false;
    }

    void AnimatorInstance::ensureDefaultStates(const AnimatorController& controller) {
        if (controller.getStateCount() == 0) {
            return;
        }
        const Size_t count = layerCount(controller);
        for (Size_t i = 0; i < count; ++i) {
            AnimatorLayerRuntime& runtime = layer(i);
            if (runtime.state_initialized) {
                continue;
            }
            AnimatorLayer info = resolveLayer(controller, i);
            Size_t default_state = info.default_state < controller.getStateCount()
                ? info.default_state
                : controller.getDefaultState();
            if (default_state >= controller.getStateCount()) {
                default_state = 0;
            }
            runtime.cur_state = default_state;
            runtime.state_time = 0.0f;
            runtime.prev_state_time = 0.0f;
            runtime.cur_frame_id = 0;
            runtime.applied_frame_id = static_cast<size_t>(-1);
            runtime.state_initialized = true;
        }
    }

    void AnimatorInstance::setParameter(const String& name, const Float value) {
        parameters[name] = value;
    }

    Float AnimatorInstance::getParameter(const AnimatorController& controller, const String& name) const {
        const auto it = parameters.find(name);
        if (it != parameters.end()) {
            return it->second;
        }
        const AnimatorParameter* parameter = controller.findParameter(name);
        return parameter ? parameterDefault(*parameter) : 0.0f;
    }

    Float AnimatorInstance::parameterDefault(const AnimatorParameter& parameter) {
        switch (parameter.type) {
            case AnimatorParameterType::Int:
                return static_cast<Float>(parameter.default_int);
            case AnimatorParameterType::Bool:
                return parameter.default_bool ? 1.0f : 0.0f;
            case AnimatorParameterType::Trigger:
                return 0.0f;
            case AnimatorParameterType::Float:
            default:
                return parameter.default_float;
        }
    }

    Bool AnimatorInstance::evaluateCondition(const AnimatorController& controller,
                                             const AnimatorCondition& condition) const {
        const Float value = getParameter(controller, condition.parameter);
        switch (condition.mode) {
            case AnimatorConditionMode::If:
                return value != 0.0f;
            case AnimatorConditionMode::IfNot:
                return value == 0.0f;
            case AnimatorConditionMode::Equals:
                return value == condition.threshold;
            case AnimatorConditionMode::NotEqual:
                return value != condition.threshold;
            case AnimatorConditionMode::Less:
                return value < condition.threshold;
            case AnimatorConditionMode::Greater:
            default:
                return value > condition.threshold;
        }
    }

    Float AnimatorInstance::stateSpeed(const AnimatorController& controller,
                                       const AnimatorState& state,
                                       const Float layer_speed) const {
        Float speed = state.speed * layer_speed;
        if (!state.speed_parameter.empty()) {
            speed *= getParameter(controller, state.speed_parameter);
        }
        return speed;
    }

    void AnimatorInstance::advanceTime(const Size_t layer_index,
                                       const AnimatorController& controller,
                                       const AnimatorState& state,
                                       const Float layer_speed,
                                       const Float animator_speed,
                                       const Float dt) {
        AnimatorLayerRuntime& runtime = layer(layer_index);
        runtime.prev_state_time = runtime.state_time;
        runtime.state_time += dt * 1000.0f * animator_speed * stateSpeed(controller, state, layer_speed);
    }

    void AnimatorInstance::fireEvents(const Size_t layer_index,
                                      const DynamicArray<AnimClipEvent>& events,
                                      const Float total_ms,
                                      const Bool loop) {
        const AnimatorLayerRuntime& runtime = layer(layer_index);
        fireEventsAt(runtime.prev_state_time, runtime.state_time, events, total_ms, loop);
    }

    void AnimatorInstance::fireEventsAt(const Float start_ms,
                                        const Float end_ms,
                                        const DynamicArray<AnimClipEvent>& events,
                                        const Float total_ms,
                                        const Bool loop) {
        if (total_ms <= 0.0f) {
            return;
        }
        const Float start = start_ms;
        const Float end = loop ? end_ms : (end_ms < total_ms ? end_ms : total_ms);
        if (end <= start) {
            return;
        }
        for (const auto& event : events) {
            if (event.time < 0.0f) {
                continue;
            }
            Bool fired = false;
            if (start == 0.0f && event.time == 0.0f) {
                fired = true;
            }
            else if (!loop) {
                fired = event.time > start && event.time <= end;
            }
            else if (event.time < total_ms) {
                Float occurrence = event.time;
                if (occurrence <= start) {
                    const Float cycles = std::floor((start - occurrence) / total_ms) + 1.0f;
                    occurrence += cycles * total_ms;
                }
                fired = occurrence <= end;
            }
            if (fired) {
                pending_events.push_back(event.function_name);
            }
        }
    }

    void AnimatorInstance::beginCrossFade(const Size_t layer_index,
                                          const Size_t from_state,
                                          const Float from_time_ms,
                                          const Float duration_seconds,
                                          const AnimatorInterruptionSource interruption_source,
                                          const Bool ordered_interruption) {
        AnimatorLayerRuntime& runtime = layer(layer_index);
        runtime.fade_from_state = from_state;
        runtime.fade_from_time = from_time_ms;
        runtime.fade_duration = duration_seconds;
        runtime.fade_elapsed = 0.0f;
        runtime.fade_interruption_source = interruption_source;
        runtime.fade_ordered_interruption = ordered_interruption;
    }

    void AnimatorInstance::clearCrossFade(const Size_t layer_index) {
        AnimatorLayerRuntime& runtime = layer(layer_index);
        runtime.fade_from_state = static_cast<Size_t>(-1);
        runtime.fade_from_time = 0.0f;
        runtime.fade_duration = 0.0f;
        runtime.fade_elapsed = 0.0f;
        runtime.fade_interruption_source = AnimatorInterruptionSource::None;
        runtime.fade_ordered_interruption = true;
    }

    void AnimatorInstance::advanceCrossFade(const Size_t layer_index,
                                            const AnimatorController& controller,
                                            const Float layer_speed,
                                            const Float animator_speed,
                                            const Float dt) {
        AnimatorLayerRuntime& runtime = layer(layer_index);
        if (runtime.fade_duration <= 0.0f) {
            return;
        }
        runtime.fade_elapsed += dt * animator_speed * layer_speed;
        if (runtime.fade_from_state < controller.getStateCount()) {
            const AnimatorState& from_state = controller.getState(runtime.fade_from_state);
            runtime.fade_from_time += dt * 1000.0f * animator_speed
                * stateSpeed(controller, from_state, layer_speed);
        }
        if (runtime.fade_elapsed >= runtime.fade_duration) {
            clearCrossFade(layer_index);
        }
    }

    Float AnimatorInstance::crossFadeWeight(const Size_t layer_index) const {
        const AnimatorLayerRuntime& runtime = layer(layer_index);
        if (runtime.fade_duration <= 0.0f) {
            return 1.0f;
        }
        return ClampUnit(runtime.fade_elapsed / runtime.fade_duration);
    }

    Bool AnimatorInstance::hasActiveCrossFade(const Size_t layer_index,
                                              const AnimatorController& controller) const {
        if (layer_index >= layers.size()) {
            return false;
        }
        const AnimatorLayerRuntime& runtime = layers[layer_index];
        return runtime.fade_duration > 0.0f
            && runtime.fade_from_state < controller.getStateCount()
            && runtime.fade_elapsed < runtime.fade_duration;
    }

    Bool AnimatorInstance::evaluateTransitions(const AnimatorController& controller,
                                               const Size_t layer_index,
                                               const Float current_total_ms,
                                               const Float fade_total_ms) {
        AnimatorLayerRuntime& runtime = layer(layer_index);
        if (runtime.cur_state >= controller.getStateCount()) {
            return false;
        }
        const Int32 layer_id = static_cast<Int32>(layer_index);
        const Bool fade_active = hasActiveCrossFade(layer_index, controller);

        const auto try_transition = [&](const AnimatorTransition& transition,
                                        const Size_t source_state,
                                        const Bool source_is_fade) -> Bool {
            if (transition.layer != layer_id) {
                return false;
            }
            if (transition.to_state >= controller.getStateCount()) {
                return false;
            }
            if (transition.to_state == runtime.cur_state) {
                if (!transition.any_state || transition.conditions.empty()) {
                    return false;
                }
            }
            Bool should_transition = true;
            if (transition.has_exit_time) {
                const Float total_ms = source_is_fade ? fade_total_ms : current_total_ms;
                const Float elapsed = source_is_fade ? runtime.fade_from_time : runtime.state_time;
                const Float normalized_time = total_ms > 0.0f ? elapsed / total_ms : 1.0f;
                if (normalized_time < transition.exit_time) {
                    should_transition = false;
                }
            }
            if (should_transition) {
                for (const auto& condition : transition.conditions) {
                    if (!evaluateCondition(controller, condition)) {
                        should_transition = false;
                        break;
                    }
                }
            }
            if (!should_transition) {
                return false;
            }
            for (const auto& condition : transition.conditions) {
                const auto* parameter = controller.findParameter(condition.parameter);
                if (parameter && parameter->type == AnimatorParameterType::Trigger) {
                    parameters[condition.parameter] = 0.0f;
                }
            }
            if (transition.duration > 0.0f && source_state < controller.getStateCount()) {
                beginCrossFade(layer_index,
                               source_state,
                               source_is_fade ? runtime.fade_from_time : runtime.state_time,
                               transition.duration,
                               transition.interruption_source,
                               transition.ordered_interruption);
            }
            else {
                clearCrossFade(layer_index);
            }
            runtime.cur_state = transition.to_state;
            runtime.state_time = 0.0f;
            runtime.prev_state_time = 0.0f;
            runtime.cur_frame_id = 0;
            runtime.applied_frame_id = static_cast<size_t>(-1);
            runtime.state_initialized = true;
            return true;
        };

        for (Size_t ti = 0; ti < controller.getTransitionCount(); ++ti) {
            const auto& transition = controller.getTransition(ti);
            if (transition.any_state && try_transition(transition, runtime.cur_state, false)) {
                return true;
            }
        }

        if (!fade_active) {
            for (Size_t ti = 0; ti < controller.getTransitionCount(); ++ti) {
                const auto& transition = controller.getTransition(ti);
                if (!transition.any_state && transition.from_state == runtime.cur_state
                    && try_transition(transition, runtime.cur_state, false)) {
                    return true;
                }
            }
            return false;
        }

        Bool allow_source = false;
        Bool allow_destination = false;
        Bool source_first = true;
        switch (runtime.fade_interruption_source) {
            case AnimatorInterruptionSource::None:
                break;
            case AnimatorInterruptionSource::Source:
                allow_source = true;
                break;
            case AnimatorInterruptionSource::Destination:
                allow_destination = true;
                break;
            case AnimatorInterruptionSource::SourceThenDestination:
                allow_source = true;
                allow_destination = true;
                source_first = true;
                break;
            case AnimatorInterruptionSource::DestinationThenSource:
                allow_source = true;
                allow_destination = true;
                source_first = false;
                break;
            default:
                break;
        }
        if (!runtime.fade_ordered_interruption && allow_source && allow_destination) {
            source_first = !source_first;
        }

        const auto evaluate_from = [&](const Bool from_fade_source) -> Bool {
            const Size_t source = from_fade_source ? runtime.fade_from_state : runtime.cur_state;
            for (Size_t ti = 0; ti < controller.getTransitionCount(); ++ti) {
                const auto& transition = controller.getTransition(ti);
                if (!transition.any_state && transition.from_state == source
                    && try_transition(transition, source, from_fade_source)) {
                    return true;
                }
            }
            return false;
        };

        if (allow_source && allow_destination) {
            if (source_first) {
                if (evaluate_from(true)) return true;
                if (runtime.fade_from_state != runtime.cur_state && evaluate_from(false)) return true;
            }
            else {
                if (evaluate_from(false)) return true;
                if (runtime.fade_from_state != runtime.cur_state && evaluate_from(true)) return true;
            }
        }
        else if (allow_source) {
            return evaluate_from(true);
        }
        else if (allow_destination) {
            return evaluate_from(false);
        }
        return false;
    }

    Bool AnimatorInstance::applyPlayRequest(const AnimatorController& controller,
                                            const String& state_name,
                                            const Float fade_duration) {
        const Size_t index = controller.findState(state_name);
        if (index == AnimatorController::kInvalidState) {
            return false;
        }
        AnimatorLayerRuntime& runtime = layer(0);
        if (fade_duration > 0.0f && runtime.state_initialized
            && runtime.cur_state < controller.getStateCount()
            && runtime.cur_state != index) {
            beginCrossFade(0,
                           runtime.cur_state,
                           runtime.state_time,
                           fade_duration,
                           AnimatorInterruptionSource::Destination,
                           true);
        }
        else {
            clearCrossFade(0);
        }
        runtime.cur_state = index;
        runtime.state_time = 0.0f;
        runtime.prev_state_time = 0.0f;
        runtime.cur_frame_id = 0;
        runtime.applied_frame_id = static_cast<size_t>(-1);
        runtime.state_initialized = true;
        playing = true;
        return true;
    }

    void AnimatorInstance::evaluateBlendTreeWeights(const AnimatorController& controller,
                                                    const AnimatorBlendTree& tree,
                                                    DynamicArray<Float>& out_weights) const {
        const Size_t count = tree.children.size();
        out_weights.assign(count, 0.0f);
        if (count == 0) {
            return;
        }
        if (count == 1) {
            out_weights[0] = 1.0f;
            return;
        }
        if (tree.mode == AnimatorBlendTreeMode::Direct) {
            Float sum = 0.0f;
            for (Size_t i = 0; i < count; ++i) {
                const String& parameter = tree.children[i].parameter;
                const Float weight = parameter.empty() ? 0.0f : std::max(0.0f, getParameter(controller, parameter));
                out_weights[i] = weight;
                sum += weight;
            }
            if (sum > 1e-5f) {
                for (Float& weight : out_weights) {
                    weight /= sum;
                }
            }
            return;
        }

        const Float x = getParameter(controller, tree.parameter);
        if (tree.mode == AnimatorBlendTreeMode::Simple1D) {
            Size_t lower = count;
            Size_t upper = count;
            for (Size_t i = 0; i < count; ++i) {
                const Float threshold = tree.children[i].threshold;
                if (std::fabs(threshold - x) <= 1e-5f) {
                    out_weights[i] = 1.0f;
                    return;
                }
                if (threshold <= x && (lower == count || threshold > tree.children[lower].threshold)) {
                    lower = i;
                }
                if (threshold >= x && (upper == count || threshold < tree.children[upper].threshold)) {
                    upper = i;
                }
            }
            if (lower == count && upper == count) {
                out_weights[0] = 1.0f;
                return;
            }
            if (lower == count) {
                out_weights[upper] = 1.0f;
                return;
            }
            if (upper == count) {
                out_weights[lower] = 1.0f;
                return;
            }
            const Float span = tree.children[upper].threshold - tree.children[lower].threshold;
            if (span <= 1e-6f) {
                out_weights[lower] = 1.0f;
                return;
            }
            const Float t = ClampUnit((x - tree.children[lower].threshold) / span);
            out_weights[lower] = 1.0f - t;
            out_weights[upper] = t;
            return;
        }

        const Float y = getParameter(controller, tree.parameter_y);
        for (Size_t i = 0; i < count; ++i) {
            const Float dx = tree.children[i].threshold - x;
            const Float dy = tree.children[i].threshold_y - y;
            if (dx * dx + dy * dy <= 1e-8f) {
                out_weights[i] = 1.0f;
                return;
            }
        }

        for (Size_t i = 0; i < count; ++i) {
            for (Size_t j = i + 1; j < count; ++j) {
                for (Size_t k = j + 1; k < count; ++k) {
                    const Float x1 = tree.children[i].threshold;
                    const Float y1 = tree.children[i].threshold_y;
                    const Float x2 = tree.children[j].threshold;
                    const Float y2 = tree.children[j].threshold_y;
                    const Float x3 = tree.children[k].threshold;
                    const Float y3 = tree.children[k].threshold_y;
                    const Float denom = (y2 - y3) * (x1 - x3) + (x3 - x2) * (y1 - y3);
                    if (std::fabs(denom) <= 1e-8f) {
                        continue;
                    }
                    const Float w1 = ((y2 - y3) * (x - x3) + (x3 - x2) * (y - y3)) / denom;
                    const Float w2 = ((y3 - y1) * (x - x3) + (x1 - x3) * (y - y3)) / denom;
                    const Float w3 = 1.0f - w1 - w2;
                    if (w1 >= -1e-5f && w2 >= -1e-5f && w3 >= -1e-5f) {
                        out_weights[i] = std::max(0.0f, w1);
                        out_weights[j] = std::max(0.0f, w2);
                        out_weights[k] = std::max(0.0f, w3);
                        const Float sum = out_weights[i] + out_weights[j] + out_weights[k];
                        if (sum > 1e-6f) {
                            out_weights[i] /= sum;
                            out_weights[j] /= sum;
                            out_weights[k] /= sum;
                        }
                        return;
                    }
                }
            }
        }

        Float best_distance = -1.0f;
        Size_t best_a = 0;
        Size_t best_b = 0;
        Float best_t = 0.0f;
        for (Size_t i = 0; i < count; ++i) {
            for (Size_t j = i + 1; j < count; ++j) {
                const Float ax = tree.children[i].threshold;
                const Float ay = tree.children[i].threshold_y;
                const Float bx = tree.children[j].threshold;
                const Float by = tree.children[j].threshold_y;
                const Float abx = bx - ax;
                const Float aby = by - ay;
                const Float length_sq = abx * abx + aby * aby;
                Float t = 0.0f;
                if (length_sq > 1e-8f) {
                    t = ClampUnit(((x - ax) * abx + (y - ay) * aby) / length_sq);
                }
                const Float px = ax + abx * t;
                const Float py = ay + aby * t;
                const Float dx = px - x;
                const Float dy = py - y;
                const Float distance_sq = dx * dx + dy * dy;
                if (best_distance < 0.0f || distance_sq < best_distance) {
                    best_distance = distance_sq;
                    best_a = i;
                    best_b = j;
                    best_t = t;
                }
            }
        }
        out_weights[best_a] = 1.0f - best_t;
        out_weights[best_b] = best_t;
    }

} // dodoe
