// do@Redlive

#include "dopch.h"

#include "AnimatorControllerViewModel.h"
#include "presentation/assets/AssetJsonHelpers.h"

#include <algorithm>
#include <cctype>
#include <cmath>

namespace cakery {

namespace {

constexpr Float kGridStepX = 230.0f;
constexpr Float kGridStepY = 140.0f;

} // namespace

AnimatorControllerViewModel::AnimatorControllerViewModel(String assetPath)
    : AssetEditorViewModel(std::move(assetPath))
{
}

bool AnimatorControllerViewModel::parseDocument(const Json& root)
{
    DynamicArray<AnimatorParameterModel> parameters;
    if (root.contains("parameters") && root.at("parameters").is_array()) {
        for (const auto& entry : root.at("parameters")) {
            AnimatorParameterModel parameter;
            parameter.name = ReadString(entry, "name");
            parameter.type = ReadInt(entry, "type", 0);
            parameter.defaultFloat = ReadNumber(entry, "default_float", 0.0f);
            parameter.defaultInt = ReadInt(entry, "default_int", 0);
            parameter.defaultBool = ReadBool(entry, "default_bool", false);
            parameters.push_back(std::move(parameter));
        }
    }

    DynamicArray<AnimatorStateModel> states;
    if (root.contains("states") && root.at("states").is_array()) {
        for (const auto& entry : root.at("states")) {
            AnimatorStateModel state;
            state.name = ReadString(entry, "name");
            state.loop = ReadBool(entry, "loop", true);
            state.speed = ReadNumber(entry, "speed", 1.0f);
            state.speedParameter = ReadString(entry, "speed_parameter");
            state.useBlendTree = ReadBool(entry, "use_blend_tree", false);
            if (entry.is_object() && entry.contains("clip") && entry.at("clip").is_object()) {
                const auto& clip = entry.at("clip");
                state.clipType = ReadInt(clip, "type", 0);
                if (clip.contains("clip_2d") && clip.at("clip_2d").is_object()) {
                    state.clipAssetId = ReadU64(clip.at("clip_2d"), "asset_id");
                    state.clipSubObjectId = ReadU64(clip.at("clip_2d"), "sub_object_id");
                } else if (clip.contains("clip_3d") && clip.at("clip_3d").is_object()) {
                    state.clipAssetId = ReadU64(clip.at("clip_3d"), "asset_id");
                    state.clipSubObjectId = ReadU64(clip.at("clip_3d"), "sub_object_id");
                }
            }
            if (entry.is_object() && entry.contains("blend_tree") && entry.at("blend_tree").is_object()) {
                const auto& tree = entry.at("blend_tree");
                state.blendTree.mode = ReadInt(tree, "mode", 0);
                state.blendTree.parameter = ReadString(tree, "parameter");
                state.blendTree.parameterY = ReadString(tree, "parameter_y");
                if (tree.contains("children") && tree.at("children").is_array()) {
                    for (const auto& child_entry : tree.at("children")) {
                        AnimatorBlendTreeChildModel child;
                        child.threshold = ReadNumber(child_entry, "threshold", 0.0f);
                        child.thresholdY = ReadNumber(child_entry, "threshold_y", 0.0f);
                        child.speed = ReadNumber(child_entry, "speed", 1.0f);
                        child.parameter = ReadString(child_entry, "parameter");
                        if (child_entry.is_object() && child_entry.contains("clip") && child_entry.at("clip").is_object()) {
                            const auto& clip = child_entry.at("clip");
                            child.clipType = ReadInt(clip, "type", 0);
                            if (clip.contains("clip_2d") && clip.at("clip_2d").is_object()) {
                                child.clipAssetId = ReadU64(clip.at("clip_2d"), "asset_id");
                                child.clipSubObjectId = ReadU64(clip.at("clip_2d"), "sub_object_id");
                            } else if (clip.contains("clip_3d") && clip.at("clip_3d").is_object()) {
                                child.clipAssetId = ReadU64(clip.at("clip_3d"), "asset_id");
                                child.clipSubObjectId = ReadU64(clip.at("clip_3d"), "sub_object_id");
                            }
                        }
                        state.blendTree.children.push_back(std::move(child));
                    }
                }
            }
            states.push_back(std::move(state));
        }
    }
    if (root.contains("editor_state_positions")
        && root.at("editor_state_positions").is_array()) {
        const auto& positions = root.at("editor_state_positions");
        for (Size_t i = 0; i < states.size() && i < positions.size(); ++i) {
            const auto& position = positions[i];
            if (position.is_array() && position.size() >= 2
                && position[0].is_number() && position[1].is_number()) {
                states[i].editorX = static_cast<Float>(position[0].get<double>());
                states[i].editorY = static_cast<Float>(position[1].get<double>());
            }
        }
    }

    DynamicArray<AnimatorTransitionModel> transitions;
    if (root.contains("transitions") && root.at("transitions").is_array()) {
        for (const auto& entry : root.at("transitions")) {
            AnimatorTransitionModel transition;
            transition.from = ReadInt(entry, "from_state", 0);
            transition.to = ReadInt(entry, "to_state", 0);
            transition.layer = ReadInt(entry, "layer", 0);
            transition.anyState = ReadBool(entry, "any_state", false);
            transition.interruptionSource = ReadInt(entry, "interruption_source", 0);
            transition.orderedInterruption = ReadBool(entry, "ordered_interruption", true);
            transition.hasExitTime = ReadBool(entry, "has_exit_time", false);
            transition.exitTime = ReadNumber(entry, "exit_time", 1.0f);
            transition.duration = ReadNumber(entry, "duration", 0.0f);
            if (entry.is_object() && entry.contains("conditions")
                && entry.at("conditions").is_array()) {
                for (const auto& item : entry.at("conditions")) {
                    AnimatorConditionModel condition;
                    condition.parameter = ReadString(item, "parameter");
                    condition.mode = ReadInt(item, "mode", 0);
                    condition.threshold = ReadNumber(item, "threshold", 0.0f);
                    transition.conditions.push_back(std::move(condition));
                }
            }
            transitions.push_back(std::move(transition));
        }
    }

    int defaultState = ReadInt(root, "default_state", 0);
    if (defaultState < 0 || defaultState >= static_cast<int>(states.size())) {
        defaultState = 0;
    }

    DynamicArray<AnimatorLayerModel> layers;
    if (root.contains("layers") && root.at("layers").is_array()) {
        for (const auto& entry : root.at("layers")) {
            AnimatorLayerModel layer;
            layer.name = ReadString(entry, "name");
            layer.weight = ReadNumber(entry, "weight", 1.0f);
            layer.speed = ReadNumber(entry, "speed", 1.0f);
            layer.blendMode = ReadInt(entry, "blend_mode", 0);
            layer.maskIndex = ReadInt(entry, "mask_index", -1);
            layer.defaultState = ReadInt(entry, "default_state", 0);
            layers.push_back(std::move(layer));
        }
    }

    DynamicArray<AvatarMaskModel> masks;
    if (root.contains("masks") && root.at("masks").is_array()) {
        for (const auto& entry : root.at("masks")) {
            AvatarMaskModel mask;
            mask.name = ReadString(entry, "name");
            mask.useAllBones = ReadBool(entry, "use_all_bones", true);
            if (entry.is_object() && entry.contains("bones") && entry.at("bones").is_array()) {
                for (const auto& bone : entry.at("bones")) {
                    if (bone.is_string()) {
                        mask.bones.push_back(String(bone.get<std::string>()));
                    }
                }
            }
            masks.push_back(std::move(mask));
        }
    }

    m_parameters = std::move(parameters);
    m_states = std::move(states);
    m_transitions = std::move(transitions);
    m_layers = std::move(layers);
    m_masks = std::move(masks);
    m_defaultState = defaultState;
    assignAutoPositions();
    return true;
}

void AnimatorControllerViewModel::assignAutoPositions()
{
    for (Size_t i = 0; i < m_states.size(); ++i) {
        if (m_states[i].editorX == 0.0f && m_states[i].editorY == 0.0f) {
            m_states[i].editorX = 40.0f + static_cast<Float>(i % 4) * kGridStepX;
            m_states[i].editorY = 40.0f + static_cast<Float>(i / 4) * kGridStepY;
        }
    }
}

Json AnimatorControllerViewModel::serializeDocument() const
{
    Json root = Json::object();

    Json parameters = Json::array();
    for (const AnimatorParameterModel& parameter : m_parameters) {
        Json entry = Json::object();
        entry["name"] = std::string(parameter.name.c_str(), parameter.name.size());
        entry["type"] = parameter.type;
        entry["default_float"] = parameter.defaultFloat;
        entry["default_int"] = parameter.defaultInt;
        entry["default_bool"] = parameter.defaultBool;
        parameters.push_back(std::move(entry));
    }
    root["parameters"] = std::move(parameters);

    Json states = Json::array();
    Json positions = Json::array();
    for (const AnimatorStateModel& state : m_states) {
        Json entry = Json::object();
        entry["name"] = std::string(state.name.c_str(), state.name.size());
        Json clip = Json::object();
        clip["type"] = state.clipType;
        if (state.clipType == 1) {
            clip["clip_2d"] = Json{{"asset_id", state.clipAssetId},
                                   {"sub_object_id", state.clipSubObjectId}};
        } else if (state.clipType == 2) {
            clip["clip_3d"] = Json{{"asset_id", state.clipAssetId},
                                   {"sub_object_id", state.clipSubObjectId}};
        }
        entry["clip"] = std::move(clip);
        entry["loop"] = state.loop;
        entry["speed"] = state.speed;
        entry["speed_parameter"] = std::string(state.speedParameter.c_str(), state.speedParameter.size());
        entry["use_blend_tree"] = state.useBlendTree;
        if (state.useBlendTree) {
            Json tree = Json::object();
            tree["mode"] = state.blendTree.mode;
            tree["parameter"] = std::string(state.blendTree.parameter.c_str(), state.blendTree.parameter.size());
            tree["parameter_y"] = std::string(state.blendTree.parameterY.c_str(), state.blendTree.parameterY.size());
            Json children = Json::array();
            for (const AnimatorBlendTreeChildModel& child : state.blendTree.children) {
                Json child_entry = Json::object();
                Json child_clip = Json::object();
                child_clip["type"] = child.clipType;
                if (child.clipType == 1) {
                    child_clip["clip_2d"] = Json{{"asset_id", child.clipAssetId},
                                                 {"sub_object_id", child.clipSubObjectId}};
                } else if (child.clipType == 2) {
                    child_clip["clip_3d"] = Json{{"asset_id", child.clipAssetId},
                                                 {"sub_object_id", child.clipSubObjectId}};
                }
                child_entry["clip"] = std::move(child_clip);
                child_entry["threshold"] = child.threshold;
                child_entry["threshold_y"] = child.thresholdY;
                child_entry["speed"] = child.speed;
                child_entry["parameter"] = std::string(child.parameter.c_str(), child.parameter.size());
                children.push_back(std::move(child_entry));
            }
            tree["children"] = std::move(children);
            entry["blend_tree"] = std::move(tree);
        }
        states.push_back(std::move(entry));
        positions.push_back(Json::array({state.editorX, state.editorY}));
    }
    root["states"] = std::move(states);
    root["editor_state_positions"] = std::move(positions);

    Json transitions = Json::array();
    for (const AnimatorTransitionModel& transition : m_transitions) {
        Json entry = Json::object();
        entry["from_state"] = transition.from;
        entry["to_state"] = transition.to;
        entry["layer"] = transition.layer;
        entry["any_state"] = transition.anyState;
        entry["interruption_source"] = transition.interruptionSource;
        entry["ordered_interruption"] = transition.orderedInterruption;
        Json conditions = Json::array();
        for (const AnimatorConditionModel& condition : transition.conditions) {
            Json item = Json::object();
            item["parameter"] = std::string(condition.parameter.c_str(), condition.parameter.size());
            item["mode"] = condition.mode;
            item["threshold"] = condition.threshold;
            conditions.push_back(std::move(item));
        }
        entry["conditions"] = std::move(conditions);
        entry["has_exit_time"] = transition.hasExitTime;
        entry["exit_time"] = transition.exitTime;
        entry["duration"] = transition.duration;
        transitions.push_back(std::move(entry));
    }
    root["transitions"] = std::move(transitions);

    Json layers = Json::array();
    for (const AnimatorLayerModel& layer : m_layers) {
        Json entry = Json::object();
        entry["name"] = std::string(layer.name.c_str(), layer.name.size());
        entry["weight"] = layer.weight;
        entry["speed"] = layer.speed;
        entry["blend_mode"] = layer.blendMode;
        entry["mask_index"] = layer.maskIndex;
        entry["default_state"] = layer.defaultState;
        layers.push_back(std::move(entry));
    }
    root["layers"] = std::move(layers);

    Json masks = Json::array();
    for (const AvatarMaskModel& mask : m_masks) {
        Json entry = Json::object();
        entry["name"] = std::string(mask.name.c_str(), mask.name.size());
        entry["use_all_bones"] = mask.useAllBones;
        Json bones = Json::array();
        for (const String& bone : mask.bones) {
            bones.push_back(std::string(bone.c_str(), bone.size()));
        }
        entry["bones"] = std::move(bones);
        masks.push_back(std::move(entry));
    }
    root["masks"] = std::move(masks);

    root["default_state"] = m_defaultState < 0 ? 0 : m_defaultState;
    return root;
}

void AnimatorControllerViewModel::validateDocument(DynamicArray<String>& outMessages) const
{
    if (m_states.empty()) {
        outMessages.push_back("controller has no states");
    }
    if (m_defaultState < 0 || m_defaultState >= static_cast<int>(m_states.size())) {
        outMessages.push_back("default_state is outside the state list");
    }
    for (Size_t i = 0; i < m_transitions.size(); ++i) {
        const AnimatorTransitionModel& transition = m_transitions[i];
        if ((!transition.anyState
             && (transition.from < 0 || transition.from >= static_cast<int>(m_states.size())))
            || transition.to < 0 || transition.to >= static_cast<int>(m_states.size())) {
            outMessages.push_back("transition " + ToString(static_cast<long long>(i))
                + " references an invalid state");
        }
    }
    for (Size_t i = 0; i < m_states.size(); ++i) {
        if (m_states[i].speed < 0.0f) {
            outMessages.push_back("state " + ToString(static_cast<long long>(i))
                + " has a negative speed");
        }
    }
}

bool AnimatorControllerViewModel::setDefaultState(int index)
{
    if (index < 0 || index >= static_cast<int>(m_states.size()) || m_defaultState == index) {
        return false;
    }
    m_defaultState = index;
    markDirty();
    notifyChanged();
    return true;
}

bool AnimatorControllerViewModel::setParameterName(int index, const String& name)
{
    if (index < 0 || index >= static_cast<int>(m_parameters.size()) || name.empty()) {
        return false;
    }
    AnimatorParameterModel& parameter = m_parameters[static_cast<Size_t>(index)];
    if (parameter.name == name) {
        return false;
    }
    const String previousName = parameter.name;
    parameter.name = name;
    for (AnimatorTransitionModel& transition : m_transitions) {
        for (AnimatorConditionModel& condition : transition.conditions) {
            if (condition.parameter == previousName) {
                condition.parameter = name;
            }
        }
    }
    markDirty();
    notifyChanged();
    return true;
}

bool AnimatorControllerViewModel::setParameterType(int index, int type)
{
    if (index < 0 || index >= static_cast<int>(m_parameters.size()) || type < 0 || type > 3) {
        return false;
    }
    AnimatorParameterModel& parameter = m_parameters[static_cast<Size_t>(index)];
    if (parameter.type == type) {
        return false;
    }
    parameter.type = type;
    markDirty();
    notifyChanged();
    return true;
}

bool AnimatorControllerViewModel::setParameterDefaultFloat(int index, Float value)
{
    if (index < 0 || index >= static_cast<int>(m_parameters.size()) || !std::isfinite(value)) {
        return false;
    }
    AnimatorParameterModel& parameter = m_parameters[static_cast<Size_t>(index)];
    if (NearlyEqual(parameter.defaultFloat, value)) {
        return false;
    }
    parameter.defaultFloat = value;
    markDirty();
    notifyChanged();
    return true;
}

bool AnimatorControllerViewModel::setParameterDefaultInt(int index, Int32 value)
{
    if (index < 0 || index >= static_cast<int>(m_parameters.size())) {
        return false;
    }
    AnimatorParameterModel& parameter = m_parameters[static_cast<Size_t>(index)];
    if (parameter.defaultInt == value) {
        return false;
    }
    parameter.defaultInt = value;
    markDirty();
    notifyChanged();
    return true;
}

bool AnimatorControllerViewModel::setParameterDefaultBool(int index, bool value)
{
    if (index < 0 || index >= static_cast<int>(m_parameters.size())) {
        return false;
    }
    AnimatorParameterModel& parameter = m_parameters[static_cast<Size_t>(index)];
    if (parameter.defaultBool == value) {
        return false;
    }
    parameter.defaultBool = value;
    markDirty();
    notifyChanged();
    return true;
}

int AnimatorControllerViewModel::addParameter()
{
    AnimatorParameterModel parameter;
    parameter.name = "Param" + ToString(static_cast<long long>(m_parameters.size() + 1));
    m_parameters.push_back(std::move(parameter));
    markDirty();
    notifyChanged();
    return static_cast<int>(m_parameters.size()) - 1;
}

bool AnimatorControllerViewModel::removeParameter(int index)
{
    if (index < 0 || index >= static_cast<int>(m_parameters.size())) {
        return false;
    }
    const String removedName = m_parameters[static_cast<Size_t>(index)].name;
    m_parameters.erase(m_parameters.begin() + static_cast<std::ptrdiff_t>(index));
    for (AnimatorTransitionModel& transition : m_transitions) {
        DynamicArray<AnimatorConditionModel> kept;
        for (AnimatorConditionModel& condition : transition.conditions) {
            if (condition.parameter != removedName) {
                kept.push_back(std::move(condition));
            }
        }
        transition.conditions = std::move(kept);
    }
    markDirty();
    notifyChanged();
    return true;
}

bool AnimatorControllerViewModel::setStateName(int index, const String& name)
{
    if (index < 0 || index >= static_cast<int>(m_states.size()) || name.empty()) {
        return false;
    }
    AnimatorStateModel& state = m_states[static_cast<Size_t>(index)];
    if (state.name == name) {
        return false;
    }
    state.name = name;
    markDirty();
    notifyChanged();
    return true;
}

bool AnimatorControllerViewModel::setStateLoop(int index, bool loop)
{
    if (index < 0 || index >= static_cast<int>(m_states.size())) {
        return false;
    }
    AnimatorStateModel& state = m_states[static_cast<Size_t>(index)];
    if (state.loop == loop) {
        return false;
    }
    state.loop = loop;
    markDirty();
    notifyChanged();
    return true;
}

bool AnimatorControllerViewModel::setStateSpeed(int index, Float speed)
{
    if (index < 0 || index >= static_cast<int>(m_states.size()) || !std::isfinite(speed)) {
        return false;
    }
    const Float next = std::clamp(speed, 0.0f, 100.0f);
    AnimatorStateModel& state = m_states[static_cast<Size_t>(index)];
    if (NearlyEqual(state.speed, next)) {
        return false;
    }
    state.speed = next;
    markDirty();
    notifyChanged();
    return true;
}

bool AnimatorControllerViewModel::setStateClipAsset(int index, UInt64 assetId)
{
    return setStateClipRef(index, assetId == 0 ? 0 : 1, assetId, 0);
}

bool AnimatorControllerViewModel::setStateClipRef(int index, int clipType, UInt64 assetId,
                                                  UInt64 subObjectId)
{
    if (index < 0 || index >= static_cast<int>(m_states.size())) {
        return false;
    }
    AnimatorStateModel& state = m_states[static_cast<Size_t>(index)];
    if (state.clipType == clipType && state.clipAssetId == assetId
        && state.clipSubObjectId == subObjectId) {
        return false;
    }
    state.clipType = clipType;
    state.clipAssetId = clipType == 0 ? 0 : assetId;
    state.clipSubObjectId = clipType == 0 ? 0 : subObjectId;
    markDirty();
    notifyChanged();
    return true;
}

bool AnimatorControllerViewModel::setStatePosition(int index, Float x, Float y)
{
    if (index < 0 || index >= static_cast<int>(m_states.size())) {
        return false;
    }
    AnimatorStateModel& state = m_states[static_cast<Size_t>(index)];
    if (NearlyEqual(state.editorX, x) && NearlyEqual(state.editorY, y)) {
        return false;
    }
    state.editorX = x;
    state.editorY = y;
    markDirty();
    layoutChanged.fire();
    return true;
}

int AnimatorControllerViewModel::addState()
{
    AnimatorStateModel state;
    const int ordinal = static_cast<int>(m_states.size()) + 1;
    state.name = "State " + ToString(static_cast<long long>(ordinal));
    state.editorX = 40.0f + static_cast<Float>((ordinal - 1) % 4) * kGridStepX;
    state.editorY = 40.0f + static_cast<Float>((ordinal - 1) / 4) * kGridStepY;
    m_states.push_back(state);
    markDirty();
    notifyChanged();
    return static_cast<int>(m_states.size()) - 1;
}

bool AnimatorControllerViewModel::removeState(int index)
{
    if (index < 0 || index >= static_cast<int>(m_states.size()) || m_states.size() <= 1) {
        return false;
    }
    const int removed = index;
    m_states.erase(m_states.begin() + static_cast<std::ptrdiff_t>(removed));
    if (m_defaultState == removed) {
        m_defaultState = 0;
    } else if (m_defaultState > removed) {
        --m_defaultState;
    }
    if (m_defaultState >= static_cast<int>(m_states.size())) {
        m_defaultState = 0;
    }
    DynamicArray<AnimatorTransitionModel> filtered;
    for (AnimatorTransitionModel transition : m_transitions) {
        if (transition.from == removed || transition.to == removed) {
            continue;
        }
        if (transition.from > removed) --transition.from;
        if (transition.to > removed) --transition.to;
        filtered.push_back(std::move(transition));
    }
    m_transitions = std::move(filtered);
    for (AnimatorLayerModel& layer : m_layers) {
        if (layer.defaultState == removed) {
            layer.defaultState = 0;
        } else if (layer.defaultState > removed) {
            --layer.defaultState;
        }
        if (layer.defaultState >= static_cast<int>(m_states.size())) {
            layer.defaultState = 0;
        }
    }
    markDirty();
    notifyChanged();
    return true;
}

int AnimatorControllerViewModel::addTransition(int preferredFrom)
{
    if (m_states.empty()) {
        return -1;
    }
    AnimatorTransitionModel transition;
    transition.from = std::clamp(preferredFrom < 0 ? 0 : preferredFrom,
                                 0, static_cast<int>(m_states.size()) - 1);
    transition.to = m_states.size() > 1
        ? (transition.from + 1) % static_cast<int>(m_states.size())
        : transition.from;
    m_transitions.push_back(std::move(transition));
    markDirty();
    notifyChanged();
    return static_cast<int>(m_transitions.size()) - 1;
}

bool AnimatorControllerViewModel::removeTransition(int index)
{
    if (index < 0 || index >= static_cast<int>(m_transitions.size())) {
        return false;
    }
    m_transitions.erase(m_transitions.begin() + static_cast<std::ptrdiff_t>(index));
    markDirty();
    notifyChanged();
    return true;
}

bool AnimatorControllerViewModel::setTransitionFrom(int index, int from)
{
    if (index < 0 || index >= static_cast<int>(m_transitions.size())
        || from < 0 || from >= static_cast<int>(m_states.size())) {
        return false;
    }
    AnimatorTransitionModel& transition = m_transitions[static_cast<Size_t>(index)];
    if (transition.from == from) {
        return false;
    }
    transition.from = from;
    markDirty();
    notifyChanged();
    return true;
}

bool AnimatorControllerViewModel::setTransitionTo(int index, int to)
{
    if (index < 0 || index >= static_cast<int>(m_transitions.size())
        || to < 0 || to >= static_cast<int>(m_states.size())) {
        return false;
    }
    AnimatorTransitionModel& transition = m_transitions[static_cast<Size_t>(index)];
    if (transition.to == to) {
        return false;
    }
    transition.to = to;
    markDirty();
    notifyChanged();
    return true;
}

bool AnimatorControllerViewModel::setTransitionAnyState(int index, bool anyState)
{
    if (index < 0 || index >= static_cast<int>(m_transitions.size())) {
        return false;
    }
    AnimatorTransitionModel& transition = m_transitions[static_cast<Size_t>(index)];
    if (transition.anyState == anyState) {
        return false;
    }
    transition.anyState = anyState;
    markDirty();
    notifyChanged();
    return true;
}

bool AnimatorControllerViewModel::setTransitionHasExitTime(int index, bool hasExitTime)
{
    if (index < 0 || index >= static_cast<int>(m_transitions.size())) {
        return false;
    }
    AnimatorTransitionModel& transition = m_transitions[static_cast<Size_t>(index)];
    if (transition.hasExitTime == hasExitTime) {
        return false;
    }
    transition.hasExitTime = hasExitTime;
    markDirty();
    notifyChanged();
    return true;
}

bool AnimatorControllerViewModel::setTransitionExitTime(int index, Float exitTime)
{
    if (index < 0 || index >= static_cast<int>(m_transitions.size()) || !std::isfinite(exitTime)) {
        return false;
    }
    const Float next = std::clamp(exitTime, 0.0f, 10.0f);
    AnimatorTransitionModel& transition = m_transitions[static_cast<Size_t>(index)];
    if (NearlyEqual(transition.exitTime, next)) {
        return false;
    }
    transition.exitTime = next;
    markDirty();
    notifyChanged();
    return true;
}

bool AnimatorControllerViewModel::setTransitionDuration(int index, Float duration)
{
    if (index < 0 || index >= static_cast<int>(m_transitions.size()) || !std::isfinite(duration)) {
        return false;
    }
    const Float next = std::clamp(duration, 0.0f, 10.0f);
    AnimatorTransitionModel& transition = m_transitions[static_cast<Size_t>(index)];
    if (NearlyEqual(transition.duration, next)) {
        return false;
    }
    transition.duration = next;
    markDirty();
    notifyChanged();
    return true;
}

int AnimatorControllerViewModel::addCondition(int transitionIndex)
{
    if (transitionIndex < 0 || transitionIndex >= static_cast<int>(m_transitions.size())) {
        return -1;
    }
    AnimatorConditionModel condition;
    if (!m_parameters.empty()) {
        condition.parameter = m_parameters.front().name;
    }
    m_transitions[static_cast<Size_t>(transitionIndex)].conditions.push_back(std::move(condition));
    markDirty();
    notifyChanged();
    return static_cast<int>(
        m_transitions[static_cast<Size_t>(transitionIndex)].conditions.size()) - 1;
}

bool AnimatorControllerViewModel::removeCondition(int transitionIndex, int conditionIndex)
{
    if (transitionIndex < 0 || transitionIndex >= static_cast<int>(m_transitions.size())) {
        return false;
    }
    auto& conditions = m_transitions[static_cast<Size_t>(transitionIndex)].conditions;
    if (conditionIndex < 0 || conditionIndex >= static_cast<int>(conditions.size())) {
        return false;
    }
    conditions.erase(conditions.begin() + static_cast<std::ptrdiff_t>(conditionIndex));
    markDirty();
    notifyChanged();
    return true;
}

bool AnimatorControllerViewModel::setConditionParameter(int transitionIndex, int conditionIndex,
                                                        const String& parameter)
{
    if (transitionIndex < 0 || transitionIndex >= static_cast<int>(m_transitions.size())) {
        return false;
    }
    auto& conditions = m_transitions[static_cast<Size_t>(transitionIndex)].conditions;
    if (conditionIndex < 0 || conditionIndex >= static_cast<int>(conditions.size())) {
        return false;
    }
    if (conditions[static_cast<Size_t>(conditionIndex)].parameter == parameter) {
        return false;
    }
    conditions[static_cast<Size_t>(conditionIndex)].parameter = parameter;
    markDirty();
    notifyChanged();
    return true;
}

bool AnimatorControllerViewModel::setConditionMode(int transitionIndex, int conditionIndex, int mode)
{
    if (transitionIndex < 0 || transitionIndex >= static_cast<int>(m_transitions.size())) {
        return false;
    }
    auto& conditions = m_transitions[static_cast<Size_t>(transitionIndex)].conditions;
    if (conditionIndex < 0 || conditionIndex >= static_cast<int>(conditions.size())
        || mode < 0 || mode > 5) {
        return false;
    }
    if (conditions[static_cast<Size_t>(conditionIndex)].mode == mode) {
        return false;
    }
    conditions[static_cast<Size_t>(conditionIndex)].mode = mode;
    markDirty();
    notifyChanged();
    return true;
}

bool AnimatorControllerViewModel::setConditionThreshold(int transitionIndex, int conditionIndex,
                                                        Float threshold)
{
    if (transitionIndex < 0 || transitionIndex >= static_cast<int>(m_transitions.size())
        || !std::isfinite(threshold)) {
        return false;
    }
    auto& conditions = m_transitions[static_cast<Size_t>(transitionIndex)].conditions;
    if (conditionIndex < 0 || conditionIndex >= static_cast<int>(conditions.size())) {
        return false;
    }
    AnimatorConditionModel& condition = conditions[static_cast<Size_t>(conditionIndex)];
    if (NearlyEqual(condition.threshold, threshold)) {
        return false;
    }
    condition.threshold = threshold;
    markDirty();
    notifyChanged();
    return true;
}

bool AnimatorControllerViewModel::IsClipAssetExtension(const String& extension)
{
    return ExtensionMatches(extension, {"doaniclip"});
}

} // namespace cakery
