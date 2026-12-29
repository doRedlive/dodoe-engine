#include <gtest/gtest.h>

#include "presentation/assets/AnimatorControllerViewModel.h"

#include <filesystem>
#include <fstream>
#include <string>

namespace {

String ToDodoe(const std::string& value)
{
    return String(value.c_str(), value.size());
}

std::string TempControllerPath(const char* name)
{
    const auto dir = std::filesystem::temp_directory_path() / "cakery_animator_vm_tests";
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    return (dir / name).string();
}

nlohmann::json SampleController()
{
    return {
        {"parameters", nlohmann::json::array({
            {{"name", "Speed"}, {"type", 0}, {"default_float", 1.5}, {"default_int", 0}, {"default_bool", false}},
            {{"name", "Jump"}, {"type", 3}, {"default_float", 0.0}, {"default_int", 0}, {"default_bool", false}},
        })},
        {"states", nlohmann::json::array({
            {{"name", "Idle"}, {"loop", true}, {"speed", 1.0},
             {"clip", {{"type", 1}, {"clip_2d", {{"asset_id", 10}, {"sub_object_id", 0}}}}}},
            {{"name", "Run"}, {"loop", true}, {"speed", 1.5},
             {"clip", {{"type", 0}}}},
        })},
        {"editor_state_positions", nlohmann::json::array({
            {40.0, 40.0}, {270.0, 40.0},
        })},
        {"transitions", nlohmann::json::array({
            {{"from_state", 0}, {"to_state", 1},
             {"conditions", nlohmann::json::array({
                 {{"parameter", "Speed"}, {"mode", 2}, {"threshold", 0.5}},
             })},
             {"has_exit_time", false}, {"exit_time", 1.0}, {"duration", 0.25}},
        })},
        {"default_state", 1},
    };
}

} // namespace

TEST(AnimatorControllerViewModel, ParsesAndSerializesDocument)
{
    cakery::AnimatorControllerViewModel viewModel(ToDodoe("unused.doanim"));
    ASSERT_TRUE(viewModel.loadFromJson(SampleController()));
    EXPECT_FALSE(viewModel.isDirty());
    ASSERT_EQ(viewModel.parameters().size(), 2u);
    EXPECT_EQ(viewModel.parameters()[0].name, "Speed");
    EXPECT_FLOAT_EQ(viewModel.parameters()[0].defaultFloat, 1.5f);
    ASSERT_EQ(viewModel.states().size(), 2u);
    EXPECT_EQ(viewModel.states()[0].name, "Idle");
    EXPECT_EQ(viewModel.states()[0].clipType, 1);
    EXPECT_EQ(viewModel.states()[0].clipAssetId, 10u);
    EXPECT_FLOAT_EQ(viewModel.states()[1].editorX, 270.0f);
    EXPECT_EQ(viewModel.defaultState(), 1);
    ASSERT_EQ(viewModel.transitions().size(), 1u);
    EXPECT_FLOAT_EQ(viewModel.transitions()[0].duration, 0.25f);
    ASSERT_EQ(viewModel.transitions()[0].conditions.size(), 1u);
    EXPECT_EQ(viewModel.transitions()[0].conditions[0].parameter, "Speed");
    EXPECT_EQ(viewModel.transitions()[0].conditions[0].mode, 2);

    const nlohmann::json saved = viewModel.toJson();
    EXPECT_EQ(saved.at("default_state").get<int>(), 1);
    EXPECT_EQ(saved.at("states").at(0).at("name").get<std::string>(), "Idle");
    EXPECT_EQ(saved.at("states").at(0).at("clip").at("clip_2d").at("asset_id").get<unsigned long long>(), 10ull);
    EXPECT_DOUBLE_EQ(saved.at("editor_state_positions").at(1).at(0).get<double>(), 270.0);
    EXPECT_DOUBLE_EQ(saved.at("transitions").at(0).at("conditions").at(0).at("threshold").get<double>(), 0.5);
}

TEST(AnimatorControllerViewModel, DefaultsAndValidation)
{
    nlohmann::json root = SampleController();
    root["default_state"] = 99;
    root["states"].at(0).at("speed") = -2.0;
    cakery::AnimatorControllerViewModel viewModel(ToDodoe("unused.doanim"));
    ASSERT_TRUE(viewModel.loadFromJson(root));
    EXPECT_EQ(viewModel.defaultState(), 0);

    DynamicArray<String> messages;
    EXPECT_FALSE(viewModel.validate(messages));
    ASSERT_FALSE(messages.empty());
}

TEST(AnimatorControllerViewModel, ParameterAndStateIntents)
{
    cakery::AnimatorControllerViewModel viewModel(ToDodoe("unused.doanim"));
    ASSERT_TRUE(viewModel.loadFromJson(SampleController()));

    int dirtyCount = 0;
    viewModel.dirtyChanged.connect([&dirtyCount](bool dirty) {
        if (dirty) ++dirtyCount;
    });
    int layoutCount = 0;
    viewModel.layoutChanged.connect([&layoutCount]() { ++layoutCount; });
    int changedCount = 0;
    viewModel.changed.connect([&changedCount]() { ++changedCount; });

    EXPECT_TRUE(viewModel.setParameterName(0, "MoveSpeed"));
    EXPECT_FALSE(viewModel.setParameterName(0, "MoveSpeed"));
    EXPECT_FALSE(viewModel.setParameterName(0, ""));
    EXPECT_TRUE(viewModel.setParameterType(1, 2));
    EXPECT_FALSE(viewModel.setParameterType(1, 7));
    EXPECT_TRUE(viewModel.setParameterDefaultFloat(0, 2.5f));
    EXPECT_FALSE(viewModel.setParameterDefaultFloat(0, 2.5f));
    EXPECT_TRUE(viewModel.setParameterDefaultInt(0, 3));
    EXPECT_TRUE(viewModel.setParameterDefaultBool(1, true));
    const int parameterIndex = viewModel.addParameter();
    EXPECT_EQ(parameterIndex, 2);
    EXPECT_EQ(viewModel.parameters()[2].name, "Param3");
    EXPECT_TRUE(viewModel.removeParameter(2));
    EXPECT_FALSE(viewModel.removeParameter(9));

    EXPECT_TRUE(viewModel.setStateName(0, "Stand"));
    EXPECT_FALSE(viewModel.setStateName(0, ""));
    EXPECT_TRUE(viewModel.setStateLoop(0, false));
    EXPECT_TRUE(viewModel.setStateSpeed(0, 150.0f));
    EXPECT_FLOAT_EQ(viewModel.states()[0].speed, 100.0f);
    EXPECT_TRUE(viewModel.setStateClipAsset(1, 44u));
    EXPECT_EQ(viewModel.states()[1].clipType, 1);
    EXPECT_EQ(viewModel.states()[1].clipAssetId, 44u);
    EXPECT_TRUE(viewModel.setStateClipRef(1, 2, 44u, 3u));
    EXPECT_EQ(viewModel.states()[1].clipType, 2);
    EXPECT_EQ(viewModel.states()[1].clipSubObjectId, 3u);
    EXPECT_TRUE(viewModel.setStateClipAsset(1, 0u));
    EXPECT_EQ(viewModel.states()[1].clipType, 0);
    EXPECT_EQ(viewModel.states()[1].clipAssetId, 0u);

    const int beforeChanged = changedCount;
    EXPECT_TRUE(viewModel.setStatePosition(0, 120.0f, 140.0f));
    EXPECT_EQ(layoutCount, 1);
    EXPECT_EQ(changedCount, beforeChanged);
    EXPECT_FALSE(viewModel.setStatePosition(0, 120.0f, 140.0f));

    const int added = viewModel.addState();
    EXPECT_EQ(added, 2);
    EXPECT_EQ(viewModel.states()[2].name, "State 3");
    EXPECT_FLOAT_EQ(viewModel.states()[2].editorX, 40.0f + 2 * 230.0f);
    EXPECT_TRUE(viewModel.setDefaultState(2));
    EXPECT_FALSE(viewModel.setDefaultState(2));
    EXPECT_FALSE(viewModel.setDefaultState(9));
    EXPECT_TRUE(viewModel.removeState(0));
    EXPECT_FALSE(viewModel.removeState(9));
    ASSERT_EQ(viewModel.states().size(), 2u);
    EXPECT_EQ(viewModel.defaultState(), 1);
    EXPECT_FALSE(viewModel.setStateLoop(9, true));
    EXPECT_TRUE(dirtyCount > 0);
}

TEST(AnimatorControllerViewModel, TransitionAndConditionIntents)
{
    cakery::AnimatorControllerViewModel viewModel(ToDodoe("unused.doanim"));
    ASSERT_TRUE(viewModel.loadFromJson(SampleController()));

    const int addedTransition = viewModel.addTransition(1);
    EXPECT_EQ(addedTransition, 1);
    ASSERT_EQ(viewModel.transitions().size(), 2u);
    EXPECT_EQ(viewModel.transitions()[1].from, 1);
    EXPECT_EQ(viewModel.transitions()[1].to, 0);

    EXPECT_TRUE(viewModel.setTransitionFrom(1, 0));
    EXPECT_FALSE(viewModel.setTransitionFrom(1, 0));
    EXPECT_FALSE(viewModel.setTransitionFrom(1, 9));
    EXPECT_TRUE(viewModel.setTransitionTo(1, 1));
    EXPECT_TRUE(viewModel.setTransitionAnyState(1, true));
    EXPECT_FALSE(viewModel.setTransitionAnyState(1, true));
    EXPECT_TRUE(viewModel.transitions()[1].anyState);
    EXPECT_TRUE(viewModel.setTransitionHasExitTime(1, true));
    EXPECT_TRUE(viewModel.setTransitionExitTime(1, 20.0f));
    EXPECT_FLOAT_EQ(viewModel.transitions()[1].exitTime, 10.0f);
    EXPECT_TRUE(viewModel.setTransitionDuration(1, 0.5f));

    const int conditionIndex = viewModel.addCondition(1);
    EXPECT_EQ(conditionIndex, 0);
    ASSERT_EQ(viewModel.transitions()[1].conditions.size(), 1u);
    EXPECT_EQ(viewModel.transitions()[1].conditions[0].parameter, "Speed");
    EXPECT_TRUE(viewModel.setConditionParameter(1, 0, "Jump"));
    EXPECT_FALSE(viewModel.setConditionParameter(1, 0, "Jump"));
    EXPECT_TRUE(viewModel.setConditionMode(1, 0, 5));
    EXPECT_FALSE(viewModel.setConditionMode(1, 0, 9));
    EXPECT_TRUE(viewModel.setConditionThreshold(1, 0, -1.5f));
    EXPECT_FALSE(viewModel.setConditionThreshold(1, 0, -1.5f));
    const int secondCondition = viewModel.addCondition(1);
    EXPECT_EQ(secondCondition, 1);
    EXPECT_TRUE(viewModel.removeCondition(1, 0));
    EXPECT_FALSE(viewModel.removeCondition(1, 9));
    ASSERT_EQ(viewModel.transitions()[1].conditions.size(), 1u);

    EXPECT_TRUE(viewModel.removeTransition(1));
    EXPECT_FALSE(viewModel.removeTransition(5));
    ASSERT_EQ(viewModel.transitions().size(), 1u);
    const nlohmann::json saved = viewModel.toJson();
    EXPECT_EQ(saved.at("transitions").at(0).at("conditions").at(0).at("parameter").get<std::string>(), "Speed");
}

TEST(AnimatorControllerViewModel, ParameterRenameAndRemoveUpdateConditions)
{
    cakery::AnimatorControllerViewModel viewModel(ToDodoe("unused.doanim"));
    ASSERT_TRUE(viewModel.loadFromJson(SampleController()));
    ASSERT_TRUE(viewModel.setParameterName(0, "MoveSpeed"));
    ASSERT_EQ(viewModel.transitions()[0].conditions.size(), 1u);
    EXPECT_EQ(viewModel.transitions()[0].conditions[0].parameter, "MoveSpeed");

    ASSERT_TRUE(viewModel.removeParameter(0));
    EXPECT_TRUE(viewModel.transitions()[0].conditions.empty());
}

TEST(AnimatorControllerViewModel, SavesAndReloadsAtomically)
{
    const std::string path = TempControllerPath("roundtrip.doanim");
    std::error_code ec;
    std::filesystem::remove(path, ec);
    std::filesystem::remove(path + ".bak", ec);
    std::filesystem::remove(path + ".tmp", ec);
    {
        std::ofstream file(path);
        file << SampleController().dump(2);
    }

    cakery::AnimatorControllerViewModel first(ToDodoe(path));
    ASSERT_TRUE(first.load());
    EXPECT_FALSE(first.isDirty());
    EXPECT_TRUE(first.setDefaultState(0));
    EXPECT_TRUE(first.setStateName(1, "Sprint"));
    ASSERT_TRUE(first.save());
    EXPECT_FALSE(first.isDirty());

    cakery::AnimatorControllerViewModel second(ToDodoe(path));
    ASSERT_TRUE(second.load());
    EXPECT_EQ(second.defaultState(), 0);
    ASSERT_EQ(second.states().size(), 2u);
    EXPECT_EQ(second.states()[1].name, "Sprint");

    std::filesystem::remove(path + ".bak", ec);
    std::filesystem::remove(path, ec);
}

TEST(AnimatorControllerViewModel, PreservesLayersMasksAndBlendTrees)
{
    nlohmann::json root = SampleController();
    root["states"].at(0)["speed_parameter"] = "Speed";
    root["states"].at(0)["use_blend_tree"] = true;
    root["states"].at(0)["blend_tree"] = {
        {"mode", 0}, {"parameter", "Speed"}, {"parameter_y", ""},
        {"children", nlohmann::json::array({
            {{"clip", {{"type", 2}, {"clip_3d", {{"asset_id", 7}, {"sub_object_id", 2}}}}},
             {"threshold", 0.0}, {"threshold_y", 0.0}, {"speed", 1.0}, {"parameter", ""}},
            {{"clip", {{"type", 2}, {"clip_3d", {{"asset_id", 7}, {"sub_object_id", 3}}}}},
             {"threshold", 1.0}, {"threshold_y", 0.0}, {"speed", 2.0}, {"parameter", ""}},
        })},
    };
    root["transitions"].at(0)["layer"] = 1;
    root["transitions"].at(0)["interruption_source"] = 3;
    root["transitions"].at(0)["ordered_interruption"] = false;
    root["layers"] = nlohmann::json::array({
        {{"name", "Base"}, {"weight", 1.0}, {"speed", 1.0}, {"blend_mode", 0}, {"mask_index", -1}, {"default_state", 0}},
        {{"name", "Upper"}, {"weight", 0.5}, {"speed", 1.0}, {"blend_mode", 1}, {"mask_index", 0}, {"default_state", 1}},
    });
    root["masks"] = nlohmann::json::array({
        {{"name", "UpperBody"}, {"use_all_bones", false}, {"bones", nlohmann::json::array({"spine", "arm"})}},
    });

    cakery::AnimatorControllerViewModel viewModel(ToDodoe("unused.doanim"));
    ASSERT_TRUE(viewModel.loadFromJson(root));
    ASSERT_EQ(viewModel.layers().size(), 2u);
    EXPECT_EQ(viewModel.layers()[1].name, "Upper");
    EXPECT_FLOAT_EQ(viewModel.layers()[1].weight, 0.5f);
    EXPECT_EQ(viewModel.layers()[1].maskIndex, 0);
    EXPECT_EQ(viewModel.layers()[1].blendMode, 1);
    ASSERT_EQ(viewModel.masks().size(), 1u);
    EXPECT_FALSE(viewModel.masks()[0].useAllBones);
    ASSERT_EQ(viewModel.masks()[0].bones.size(), 2u);
    EXPECT_EQ(viewModel.masks()[0].bones[1], "arm");
    EXPECT_EQ(viewModel.states()[0].speedParameter, "Speed");
    EXPECT_TRUE(viewModel.states()[0].useBlendTree);
    ASSERT_EQ(viewModel.states()[0].blendTree.children.size(), 2u);
    EXPECT_EQ(viewModel.states()[0].blendTree.children[1].clipAssetId, 7u);
    EXPECT_FLOAT_EQ(viewModel.states()[0].blendTree.children[1].speed, 2.0f);
    EXPECT_EQ(viewModel.transitions()[0].layer, 1);
    EXPECT_EQ(viewModel.transitions()[0].interruptionSource, 3);
    EXPECT_FALSE(viewModel.transitions()[0].orderedInterruption);

    const nlohmann::json saved = viewModel.toJson();
    EXPECT_EQ(saved.at("layers").at(1).at("name").get<std::string>(), "Upper");
    EXPECT_EQ(saved.at("masks").at(0).at("bones").at(1).get<std::string>(), "arm");
    EXPECT_EQ(saved.at("states").at(0).at("blend_tree").at("children").size(), 2u);
    EXPECT_EQ(saved.at("transitions").at(0).at("interruption_source").get<int>(), 3);
}

TEST(AnimatorControllerViewModel, ReportsErrorsAndExtensions)
{
    cakery::AnimatorControllerViewModel missing(ToDodoe(TempControllerPath("missing.doanim")));
    EXPECT_FALSE(missing.load());
    EXPECT_FALSE(missing.lastError().empty());

    EXPECT_TRUE(cakery::AnimatorControllerViewModel::IsClipAssetExtension(ToDodoe("doaniclip")));
    EXPECT_TRUE(cakery::AnimatorControllerViewModel::IsClipAssetExtension(ToDodoe(".DOANICLIP")));
    EXPECT_FALSE(cakery::AnimatorControllerViewModel::IsClipAssetExtension(ToDodoe("doanim")));
}
