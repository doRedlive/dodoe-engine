// do@Redlive
#pragma once
#include "dopch.h"

#include "presentation/assets/AssetEditorViewModel.h"

namespace cakery {

struct AnimatorParameterModel {
    String name;
    int type = 0;
    Float defaultFloat = 0.0f;
    Int32 defaultInt = 0;
    bool defaultBool = false;
};

struct AnimatorBlendTreeChildModel {
    int clipType = 0;
    UInt64 clipAssetId = 0;
    UInt64 clipSubObjectId = 0;
    Float threshold = 0.0f;
    Float thresholdY = 0.0f;
    Float speed = 1.0f;
    String parameter;
};

struct AnimatorBlendTreeModel {
    int mode = 0;
    String parameter;
    String parameterY;
    DynamicArray<AnimatorBlendTreeChildModel> children;
};

struct AnimatorStateModel {
    String name;
    bool loop = true;
    Float speed = 1.0f;
    String speedParameter;
    bool useBlendTree = false;
    AnimatorBlendTreeModel blendTree;
    int clipType = 0;
    UInt64 clipAssetId = 0;
    UInt64 clipSubObjectId = 0;
    Float editorX = 40.0f;
    Float editorY = 40.0f;
};

struct AnimatorConditionModel {
    String parameter;
    int mode = 0;
    Float threshold = 0.0f;
};

struct AnimatorTransitionModel {
    int from = 0;
    int to = 0;
    int layer = 0;
    bool anyState = false;
    int interruptionSource = 0;
    bool orderedInterruption = true;
    bool hasExitTime = false;
    Float exitTime = 1.0f;
    Float duration = 0.0f;
    DynamicArray<AnimatorConditionModel> conditions;
};

struct AnimatorLayerModel {
    String name;
    Float weight = 1.0f;
    Float speed = 1.0f;
    int blendMode = 0;
    int maskIndex = -1;
    int defaultState = 0;
};

struct AvatarMaskModel {
    String name;
    bool useAllBones = true;
    DynamicArray<String> bones;
};

class AnimatorControllerViewModel final : public AssetEditorViewModel {
public:
    explicit AnimatorControllerViewModel(String assetPath);

    [[nodiscard]] const DynamicArray<AnimatorParameterModel>& parameters() const { return m_parameters; }
    [[nodiscard]] const DynamicArray<AnimatorStateModel>& states() const { return m_states; }
    [[nodiscard]] const DynamicArray<AnimatorTransitionModel>& transitions() const { return m_transitions; }
    [[nodiscard]] const DynamicArray<AnimatorLayerModel>& layers() const { return m_layers; }
    [[nodiscard]] const DynamicArray<AvatarMaskModel>& masks() const { return m_masks; }
    [[nodiscard]] int defaultState() const { return m_defaultState; }

    bool setDefaultState(int index);

    bool setParameterName(int index, const String& name);
    bool setParameterType(int index, int type);
    bool setParameterDefaultFloat(int index, Float value);
    bool setParameterDefaultInt(int index, Int32 value);
    bool setParameterDefaultBool(int index, bool value);
    int addParameter();
    bool removeParameter(int index);

    bool setStateName(int index, const String& name);
    bool setStateLoop(int index, bool loop);
    bool setStateSpeed(int index, Float speed);
    bool setStateClipAsset(int index, UInt64 assetId);
    bool setStateClipRef(int index, int clipType, UInt64 assetId, UInt64 subObjectId);
    bool setStatePosition(int index, Float x, Float y);
    int addState();
    bool removeState(int index);

    int addTransition(int preferredFrom);
    bool removeTransition(int index);
    bool setTransitionFrom(int index, int from);
    bool setTransitionTo(int index, int to);
    bool setTransitionAnyState(int index, bool anyState);
    bool setTransitionHasExitTime(int index, bool hasExitTime);
    bool setTransitionExitTime(int index, Float exitTime);
    bool setTransitionDuration(int index, Float duration);
    int addCondition(int transitionIndex);
    bool removeCondition(int transitionIndex, int conditionIndex);
    bool setConditionParameter(int transitionIndex, int conditionIndex, const String& parameter);
    bool setConditionMode(int transitionIndex, int conditionIndex, int mode);
    bool setConditionThreshold(int transitionIndex, int conditionIndex, Float threshold);

    [[nodiscard]] static bool IsClipAssetExtension(const String& extension);

    Signal<> layoutChanged;

protected:
    bool parseDocument(const Json& root) override;
    [[nodiscard]] Json serializeDocument() const override;
    void validateDocument(DynamicArray<String>& outMessages) const override;

private:
    void assignAutoPositions();

    DynamicArray<AnimatorParameterModel> m_parameters;
    DynamicArray<AnimatorStateModel> m_states;
    DynamicArray<AnimatorTransitionModel> m_transitions;
    DynamicArray<AnimatorLayerModel> m_layers;
    DynamicArray<AvatarMaskModel> m_masks;
    int m_defaultState = 0;
};

} // namespace cakery
