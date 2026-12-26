#include <gtest/gtest.h>

#include "presentation/assets/Anim2DClipViewModel.h"

#include <filesystem>
#include <fstream>
#include <string>

namespace {

String ToDodoe(const std::string& value)
{
    return String(value.c_str(), value.size());
}

std::string TempClipPath(const char* name)
{
    const auto dir = std::filesystem::temp_directory_path() / "cakery_anim2d_vm_tests";
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    return (dir / name).string();
}

} // namespace

TEST(Anim2DClipViewModel, ParsesAndSerializesDocument)
{
    const nlohmann::json root = {
        {"frames", nlohmann::json::array({
            {{"texture", {{"asset_id", 11}, {"sub_object_id", 1}}}, {"duration", 50.0}},
            {{"texture", {{"asset_id", 22}, {"sub_object_id", 0}}}, {"duration", 150.0}},
        })},
        {"events", nlohmann::json::array({
            {{"time", 200.0}, {"function_name", "Late"}},
            {{"time", 50.0}, {"function_name", "Early"}},
        })},
        {"loop", true},
        {"frame_ms", 80.0},
    };

    cakery::Anim2DClipViewModel viewModel(ToDodoe("unused.doaniclip"));
    ASSERT_TRUE(viewModel.loadFromJson(root));
    EXPECT_FALSE(viewModel.isDirty());
    ASSERT_EQ(viewModel.frames().size(), 2u);
    EXPECT_EQ(viewModel.frames()[0].assetId, 11u);
    EXPECT_EQ(viewModel.frames()[0].subObjectId, 1u);
    EXPECT_FLOAT_EQ(viewModel.frames()[0].duration, 50.0f);
    EXPECT_FLOAT_EQ(viewModel.frameMs(), 80.0f);
    EXPECT_TRUE(viewModel.loop());
    EXPECT_FLOAT_EQ(viewModel.totalDurationMs(), 200.0f);
    EXPECT_EQ(viewModel.frameIndexAt(0.0f), 0);
    EXPECT_EQ(viewModel.frameIndexAt(75.0f), 1);
    EXPECT_EQ(viewModel.frameIndexAt(250.0f), 0);

    const nlohmann::json saved = viewModel.toJson();
    ASSERT_EQ(saved.at("events").size(), 2u);
    EXPECT_EQ(saved.at("events").at(0).at("function_name").get<std::string>(), "Early");
    EXPECT_EQ(saved.at("events").at(1).at("function_name").get<std::string>(), "Late");
    EXPECT_EQ(saved.at("frames").at(0).at("texture").at("asset_id").get<unsigned long long>(), 11ull);
    EXPECT_TRUE(saved.at("loop").get<bool>());
    EXPECT_DOUBLE_EQ(saved.at("frame_ms").get<double>(), 80.0);
}

TEST(Anim2DClipViewModel, FrameEditingIntents)
{
    cakery::Anim2DClipViewModel viewModel(ToDodoe("unused.doaniclip"));
    ASSERT_TRUE(viewModel.loadFromJson(nlohmann::json::object()));
    EXPECT_EQ(viewModel.frameIndexAt(0.0f), -1);
    EXPECT_FLOAT_EQ(viewModel.frameMs(), 100.0f);
    EXPECT_FALSE(viewModel.loop());

    int dirtyNotifications = 0;
    viewModel.dirtyChanged.connect([&dirtyNotifications](bool dirty) {
        if (dirty) ++dirtyNotifications;
    });

    EXPECT_EQ(viewModel.addFrame(-1), 0);
    EXPECT_TRUE(viewModel.isDirty());
    EXPECT_EQ(dirtyNotifications, 1);
    EXPECT_FLOAT_EQ(viewModel.frames()[0].duration, 100.0f);

    EXPECT_TRUE(viewModel.setFrameSprite(0, 77u));
    EXPECT_EQ(viewModel.frames()[0].assetId, 77u);
    EXPECT_FALSE(viewModel.setFrameSprite(0, 77u));
    EXPECT_TRUE(viewModel.setFrameDuration(0, 40.0f));
    EXPECT_FLOAT_EQ(viewModel.frames()[0].duration, 40.0f);
    EXPECT_TRUE(viewModel.setFrameDuration(0, 0.0f));
    EXPECT_FLOAT_EQ(viewModel.frames()[0].duration, 1.0f);

    EXPECT_TRUE(viewModel.setFrameMs(75.0f));
    EXPECT_FLOAT_EQ(viewModel.frameMs(), 75.0f);

    const int added = viewModel.addFrame(0);
    EXPECT_EQ(added, 1);
    ASSERT_EQ(viewModel.frames().size(), 2u);
    EXPECT_EQ(viewModel.frames()[1].assetId, 77u);
    EXPECT_FLOAT_EQ(viewModel.frames()[1].duration, 75.0f);

    EXPECT_TRUE(viewModel.setLoop(true));
    EXPECT_FALSE(viewModel.setLoop(true));

    EXPECT_TRUE(viewModel.setFrameSprite(0, 55u));
    EXPECT_TRUE(viewModel.moveFrame(0, 1));
    EXPECT_EQ(viewModel.frames()[1].assetId, 55u);
    EXPECT_FALSE(viewModel.moveFrame(0, -1));
    EXPECT_FALSE(viewModel.moveFrame(5, 1));

    EXPECT_TRUE(viewModel.removeFrame(0));
    EXPECT_EQ(viewModel.frames().size(), 1u);
    EXPECT_EQ(viewModel.frames()[0].assetId, 55u);

    EXPECT_EQ(viewModel.assignSprite(99u, 10), -1);
    EXPECT_EQ(viewModel.assignSprite(99u, -1), 1);
    ASSERT_EQ(viewModel.frames().size(), 2u);
    EXPECT_EQ(viewModel.frames()[1].assetId, 99u);
    EXPECT_EQ(viewModel.assignSprite(0u, 0), -1);
    EXPECT_EQ(viewModel.assignSprite(33u, 0), 0);
    EXPECT_EQ(viewModel.frames()[0].assetId, 33u);
    EXPECT_EQ(viewModel.frames()[0].subObjectId, 0u);
    EXPECT_EQ(viewModel.frames()[1].assetId, 99u);
}

TEST(Anim2DClipViewModel, ZeroDurationFramesResolveToFirst)
{
    cakery::Anim2DClipViewModel viewModel(ToDodoe("unused.doaniclip"));
    ASSERT_TRUE(viewModel.loadFromJson(nlohmann::json{
        {"frames", nlohmann::json::array({
            {{"texture", {{"asset_id", 1}, {"sub_object_id", 0}}}, {"duration", 0.0}},
            {{"texture", {{"asset_id", 2}, {"sub_object_id", 0}}}, {"duration", 0.0}},
        })},
    }));
    EXPECT_FLOAT_EQ(viewModel.totalDurationMs(), 0.0f);
    EXPECT_EQ(viewModel.frameIndexAt(0.0f), 0);
    EXPECT_EQ(viewModel.frameIndexAt(999.0f), 0);
}

TEST(Anim2DClipViewModel, EventEditingIntents)
{
    cakery::Anim2DClipViewModel viewModel(ToDodoe("unused.doaniclip"));
    ASSERT_TRUE(viewModel.loadFromJson(nlohmann::json::object()));

    const int first = viewModel.addEvent(120.0f, ToDodoe("OnStep"));
    EXPECT_EQ(first, 0);
    const int negative = viewModel.addEvent(-5.0f, ToDodoe("Clamped"));
    EXPECT_EQ(negative, 1);
    EXPECT_FLOAT_EQ(viewModel.events()[1].time, 0.0f);

    EXPECT_TRUE(viewModel.setEventTime(0, 40.0f));
    EXPECT_FALSE(viewModel.setEventTime(0, 40.0f));
    EXPECT_TRUE(viewModel.setEventFunction(1, ToDodoe("Renamed")));
    EXPECT_FALSE(viewModel.setEventFunction(1, ToDodoe("Renamed")));
    EXPECT_FALSE(viewModel.setEventTime(9, 1.0f));
    EXPECT_FALSE(viewModel.removeEvent(9));
    EXPECT_TRUE(viewModel.removeEvent(0));
    ASSERT_EQ(viewModel.events().size(), 1u);
    EXPECT_EQ(viewModel.events()[0].functionName, "Renamed");
}

TEST(Anim2DClipViewModel, SavesAndReloadsAtomically)
{
    const std::string path = TempClipPath("roundtrip.doaniclip");
    std::error_code ec;
    std::filesystem::remove(path, ec);
    std::filesystem::remove(path + ".bak", ec);
    std::filesystem::remove(path + ".tmp", ec);
    {
        std::ofstream file(path);
        file << "{\"frames\":[],\"events\":[],\"loop\":false,\"frame_ms\":0}";
    }

    cakery::Anim2DClipViewModel first(ToDodoe(path));
    ASSERT_TRUE(first.load());
    EXPECT_FLOAT_EQ(first.frameMs(), 100.0f);
    EXPECT_FALSE(first.isDirty());
    ASSERT_EQ(first.addFrame(-1), 0);
    EXPECT_TRUE(first.setFrameSprite(0, 12u));
    EXPECT_TRUE(first.setFrameDuration(0, 25.0f));
    EXPECT_TRUE(first.addEvent(10.0f, ToDodoe("Spark")));
    ASSERT_TRUE(first.save());
    EXPECT_FALSE(first.isDirty());

    cakery::Anim2DClipViewModel second(ToDodoe(path));
    ASSERT_TRUE(second.load());
    ASSERT_EQ(second.frames().size(), 1u);
    EXPECT_EQ(second.frames()[0].assetId, 12u);
    EXPECT_FLOAT_EQ(second.frames()[0].duration, 25.0f);
    ASSERT_EQ(second.events().size(), 1u);
    EXPECT_EQ(second.events()[0].functionName, "Spark");

    std::filesystem::remove(path + ".bak", ec);
    std::filesystem::remove(path, ec);
}

TEST(Anim2DClipViewModel, ReportsErrorsAndExtensions)
{
    cakery::Anim2DClipViewModel missing(ToDodoe(TempClipPath("missing.doaniclip")));
    EXPECT_FALSE(missing.load());
    EXPECT_FALSE(missing.lastError().empty());

    const std::string path = TempClipPath("invalid.doaniclip");
    {
        std::ofstream file(path);
        file << "[1,2,3]";
    }
    cakery::Anim2DClipViewModel invalid(ToDodoe(path));
    EXPECT_FALSE(invalid.load());
    EXPECT_FALSE(invalid.lastError().empty());
    std::error_code ec;
    std::filesystem::remove(path, ec);

    EXPECT_TRUE(cakery::Anim2DClipViewModel::IsSpriteAssetExtension(ToDodoe("png")));
    EXPECT_TRUE(cakery::Anim2DClipViewModel::IsSpriteAssetExtension(ToDodoe(".WEBP")));
    EXPECT_FALSE(cakery::Anim2DClipViewModel::IsSpriteAssetExtension(ToDodoe("doaniclip")));
}
