// do@Redlive

#include "dopch.h"

#include "AnimatorControllerViewModel.h"

#include <algorithm>
#include <cctype>
#include <cmath>

namespace cakery {

namespace {

constexpr Float kGridStepX = 230.0f;
constexpr Float kGridStepY = 140.0f;

int ReadInt(const Json& object, const char* key, int fallback)
{
    if (!object.is_object() || !object.contains(key)) {
        return fallback;
    }
    if (object.at(key).is_number_unsigned()) {
        return static_cast<int>(object.at(key).get<unsigned long long>());
    }
    if (object.at(key).is_number_integer()) {
        return object.at(key).get<int>();
    }
    if (object.at(key).is_number_float()) {
        return static_cast<int>(object.at(key).get<double>());
    }
    return fallback;
}

Float ReadNumber(const Json& object, const char* key, Float fallback)
{
    if (!object.is_object() || !object.contains(key) || !object.at(key).is_number()) {
        return fallback;
    }
    return static_cast<Float>(object.at(key).get<double>());
}

bool ReadBool(const Json& object, const char* key, bool fallback)
{
    if (!object.is_object() || !object.contains(key) || !object.at(key).is_boolean()) {
        return fallback;
    }
    return object.at(key).get<bool>();
}

String ReadString(const Json& object, const char* key)
{
    if (!object.is_object() || !object.contains(key) || !object.at(key).is_string()) {
        return {};
    }
    return String(object.at(key).get<std::string>());
}

UInt64 ReadU64(const Json& object, const char* key)
{
    if (!object.is_object() || !object.contains(key)) {
        return 0;
    }
    if (object.at(key).is_number_unsigned()) {
        return static_cast<UInt64>(object.at(key).get<unsigned long long>());
    }
    if (object.at(key).is_number_integer()) {
        const long long value = object.at(key).get<long long>();
        return value > 0 ? static_cast<UInt64>(value) : 0;
    }
    return 0;
}

bool NearlyEqual(Float a, Float b)
{
    return std::fabs(a - b) <= 1.0e-5f;
}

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

    m_parameters = std::move(parameters);
    m_states = std::move(states);
    m_transitions = std::move(transitions);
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
        if (transition.from < 0 || transition.from >= static_cast<int>(m_states.size())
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
    parameter.name = name;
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
    m_parameters.erase(m_parameters.begin() + static_cast<std::ptrdiff_t>(index));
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
    std::string suffix(extension.c_str(), extension.size());
    if (!suffix.empty() && suffix.front() == '.') {
        suffix.erase(suffix.begin());
    }
    std::transform(suffix.begin(), suffix.end(), suffix.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return suffix == "doaniclip";
}

} // namespace cakery
