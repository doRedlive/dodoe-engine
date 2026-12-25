#include <gtest/gtest.h>

#include "presentation/assets/ParticleEffectViewModel.h"

#include <filesystem>
#include <fstream>
#include <set>
#include <string>

namespace {

String ToDodoe(const std::string& value)
{
    return String(value.c_str(), value.size());
}

std::string TempParticlePath(const char* name)
{
    const auto dir = std::filesystem::temp_directory_path() / "cakery_particle_vm_tests";
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    return (dir / name).string();
}

nlohmann::json SampleEffect()
{
    return {
        {"version", 1},
        {"custom_root", {{"author", "test"}}},
        {"emitters", nlohmann::json::array({
            {
                {"id", 991},
                {"name", "Sparkles"},
                {"max_particles", 512},
                {"duration", 3.5},
                {"lifetime", {{"minimum", 0.5}, {"maximum", 1.5}}},
                {"direction", {{"minimum", {0.0, 1.0, 0.0}}, {"maximum", {0.0, 2.0, 0.0}}}},
                {"start_color", {1.0, 0.5, 0.25, 0.75}},
                {"sprite", {{"asset_id", 42}, {"sub_object_id", 1}}},
                {"bursts", nlohmann::json::array({
                    {{"time", 2.0}, {"count", 5}, {"probability", 0.5}},
                    {{"time", 0.5}, {"count", 2}, {"probability", 1.0}},
                })},
                {"size_over_life", nlohmann::json::array({
                    {{"time", 1.0}, {"value", 0.5}},
                    {{"time", 0.0}, {"value", 1.0}},
                })},
                {"color_over_life", nlohmann::json::array({
                    {{"time", 0.25}, {"color", {0.2, 0.4, 0.6, 1.0}}},
                })},
                {"custom_emitter", nlohmann::json::array({1, 2, 3})},
            },
        })},
    };
}

} // namespace

TEST(ParticleEffectViewModel, ParsesAndSerializesPreservingUnknownFields)
{
    cakery::ParticleEffectViewModel viewModel(ToDodoe("unused.dopfx"));
    ASSERT_TRUE(viewModel.loadFromJson(SampleEffect()));
    EXPECT_FALSE(viewModel.isDirty());
    ASSERT_EQ(viewModel.emitterCount(), 1);
    EXPECT_EQ(viewModel.emitterName(0), "Sparkles");
    EXPECT_FLOAT_EQ(viewModel.emitterNumber(0, "lifetime.minimum", 0.0f), 0.5f);
    EXPECT_EQ(viewModel.emitterInt(0, "max_particles", 0), 512);
    EXPECT_EQ(viewModel.emitterRefAssetId(0, "sprite"), 42u);

    Float color[4] = {0, 0, 0, 0};
    ASSERT_TRUE(viewModel.emitterColor(0, "start_color", color));
    EXPECT_FLOAT_EQ(color[1], 0.5f);
    EXPECT_FLOAT_EQ(color[3], 0.75f);

    Float direction[3] = {0, 0, 0};
    ASSERT_TRUE(viewModel.emitterNumberArray(0, "direction.minimum", direction));
    EXPECT_FLOAT_EQ(direction[1], 1.0f);

    const auto bursts = viewModel.bursts(0);
    ASSERT_EQ(bursts.size(), 2u);
    EXPECT_FLOAT_EQ(bursts[0].time, 2.0f);
    const auto curve = viewModel.sizeOverLife(0);
    ASSERT_EQ(curve.size(), 2u);
    EXPECT_FLOAT_EQ(curve[0].time, 0.0f);
    EXPECT_FLOAT_EQ(curve[0].value, 1.0f);
    const auto gradient = viewModel.colorOverLife(0);
    ASSERT_EQ(gradient.size(), 1u);
    EXPECT_FLOAT_EQ(gradient[0].time, 0.25f);
    EXPECT_FLOAT_EQ(gradient[0].b, 0.6f);

    const nlohmann::json saved = viewModel.toJson();
    EXPECT_EQ(saved.at("custom_root").at("author").get<std::string>(), "test");
    EXPECT_EQ(saved.at("emitters").at(0).at("custom_emitter").size(), 3u);
    EXPECT_EQ(saved.at("version").get<int>(), 1);
    EXPECT_DOUBLE_EQ(saved.at("emitters").at(0).at("bursts").at(0).at("time").get<double>(), 0.5);
    EXPECT_DOUBLE_EQ(saved.at("emitters").at(0).at("size_over_life").at(0).at("time").get<double>(), 0.0);
}

TEST(ParticleEffectViewModel, NormalizesMissingRootFields)
{
    cakery::ParticleEffectViewModel viewModel(ToDodoe("unused.dopfx"));
    ASSERT_TRUE(viewModel.loadFromJson(nlohmann::json::object()));
    EXPECT_EQ(viewModel.emitterCount(), 0);
    const nlohmann::json saved = viewModel.toJson();
    EXPECT_EQ(saved.at("version").get<int>(), 1);
    EXPECT_TRUE(saved.at("emitters").is_array());
    EXPECT_TRUE(saved.at("emitters").empty());
    EXPECT_EQ(viewModel.emitterName(0), "");
    EXPECT_FALSE(viewModel.setEmitterName(0, "x"));
    EXPECT_FALSE(viewModel.removeEmitter(0));
}

TEST(ParticleEffectViewModel, EmitterManagementIntents)
{
    cakery::ParticleEffectViewModel viewModel(ToDodoe("unused.dopfx"));
    ASSERT_TRUE(viewModel.loadFromJson(nlohmann::json::object()));

    int dirtyCount = 0;
    viewModel.dirtyChanged.connect([&dirtyCount](bool dirty) { if (dirty) ++dirtyCount; });

    EXPECT_EQ(viewModel.addEmitter(), 0);
    EXPECT_EQ(viewModel.emitterCount(), 1);
    EXPECT_EQ(viewModel.emitterName(0), "Emitter 1");
    EXPECT_EQ(viewModel.emitterInt(0, "max_particles", 0), 1024);
    EXPECT_TRUE(viewModel.emitterBool(0, "looping", false));
    EXPECT_FLOAT_EQ(viewModel.emitterNumber(0, "duration", 0.0f), 5.0f);
    Float gravity[3] = {0, 0, 0};
    ASSERT_TRUE(viewModel.emitterNumberArray(0, "gravity", gravity));
    EXPECT_FLOAT_EQ(gravity[1], -9.81f);

    EXPECT_TRUE(viewModel.setEmitterName(0, ToDodoe("  Fire  ")));
    EXPECT_EQ(viewModel.emitterName(0), "Fire");
    EXPECT_FALSE(viewModel.setEmitterName(0, ToDodoe("   ")));

    const int copyIndex = viewModel.duplicateEmitter(0);
    EXPECT_EQ(copyIndex, 1);
    EXPECT_EQ(viewModel.emitterCount(), 2);
    EXPECT_EQ(viewModel.emitterName(1), "Fire Copy");
    const nlohmann::json savedCopy = viewModel.toJson();
    EXPECT_EQ(savedCopy.at("emitters").at(1).at("id").get<unsigned long long>(),
              0x790000000000000002ULL);

    EXPECT_TRUE(viewModel.removeEmitter(0));
    EXPECT_EQ(viewModel.emitterCount(), 1);
    EXPECT_EQ(viewModel.emitterName(0), "Fire Copy");
    EXPECT_FALSE(viewModel.removeEmitter(5));
    EXPECT_TRUE(dirtyCount > 0);
}

TEST(ParticleEffectViewModel, PathAndReferenceIntents)
{
    cakery::ParticleEffectViewModel viewModel(ToDodoe("unused.dopfx"));
    ASSERT_TRUE(viewModel.loadFromJson(SampleEffect()));

    EXPECT_TRUE(viewModel.setEmitterNumber(0, "emission_rate", 25.0f));
    EXPECT_FALSE(viewModel.setEmitterNumber(0, "emission_rate", 25.0f));
    EXPECT_FLOAT_EQ(viewModel.emitterNumber(0, "emission_rate", 0.0f), 25.0f);
    EXPECT_TRUE(viewModel.setEmitterNumber(0, "lifetime.maximum", 2.0f));
    EXPECT_FLOAT_EQ(viewModel.emitterNumber(0, "lifetime.maximum", 0.0f), 2.0f);

    EXPECT_TRUE(viewModel.setEmitterInt(0, "sorting_layer", 3));
    EXPECT_FALSE(viewModel.setEmitterInt(0, "sorting_layer", 3));
    EXPECT_TRUE(viewModel.setEmitterBool(0, "cast_shadows", true));
    EXPECT_TRUE(viewModel.emitterBool(0, "cast_shadows", false));

    EXPECT_TRUE(viewModel.setEmitterNumberArray(0, "shape_extent", 1.0f, 2.0f, 3.0f));
    Float extent[3] = {0, 0, 0};
    ASSERT_TRUE(viewModel.emitterNumberArray(0, "shape_extent", extent));
    EXPECT_FLOAT_EQ(extent[2], 3.0f);

    EXPECT_TRUE(viewModel.setEmitterColor(0, "start_color", 2.0f, -1.0f, 0.5f, 0.25f));
    Float color[4] = {0, 0, 0, 0};
    ASSERT_TRUE(viewModel.emitterColor(0, "start_color", color));
    EXPECT_FLOAT_EQ(color[0], 1.0f);
    EXPECT_FLOAT_EQ(color[1], 0.0f);
    EXPECT_FLOAT_EQ(color[2], 0.5f);

    EXPECT_TRUE(viewModel.setEmitterRef(0, "material", 777u));
    EXPECT_EQ(viewModel.emitterRefAssetId(0, "material"), 777u);
    EXPECT_FALSE(viewModel.setEmitterRef(0, "material", 777u));
    EXPECT_EQ(viewModel.emitterRefAssetId(0, "missing_ref"), 0u);
}

TEST(ParticleEffectViewModel, BurstCurveAndGradientIntents)
{
    cakery::ParticleEffectViewModel viewModel(ToDodoe("unused.dopfx"));
    ASSERT_TRUE(viewModel.loadFromJson(SampleEffect()));

    EXPECT_TRUE(viewModel.addBurst(0));
    ASSERT_EQ(viewModel.bursts(0).size(), 3u);
    EXPECT_TRUE(viewModel.removeBurst(0, 0));
    EXPECT_FALSE(viewModel.removeBurst(0, 99));

    DynamicArray<cakery::ParticleBurstModel> bursts;
    bursts.push_back({-1.0f, 0, 2.0f});
    bursts.push_back({0.75f, 4, 0.5f});
    EXPECT_TRUE(viewModel.setBursts(0, bursts));
    const auto saved = viewModel.bursts(0);
    ASSERT_EQ(saved.size(), 2u);
    EXPECT_FLOAT_EQ(saved[0].time, 0.0f);
    EXPECT_EQ(saved[0].count, 0);
    EXPECT_FLOAT_EQ(saved[0].probability, 1.0f);
    EXPECT_FLOAT_EQ(saved[1].time, 0.75f);
    EXPECT_FALSE(viewModel.setBursts(0, bursts));

    DynamicArray<cakery::ParticleCurveKey> curve;
    curve.push_back({1.5f, -2.0f});
    curve.push_back({0.5f, 2.0f});
    EXPECT_TRUE(viewModel.setSizeOverLife(0, curve));
    const auto savedCurve = viewModel.sizeOverLife(0);
    ASSERT_EQ(savedCurve.size(), 2u);
    EXPECT_FLOAT_EQ(savedCurve[0].time, 0.5f);
    EXPECT_FLOAT_EQ(savedCurve[1].time, 1.0f);
    EXPECT_FLOAT_EQ(savedCurve[1].value, 0.0f);

    DynamicArray<cakery::ParticleGradientKey> gradient;
    gradient.push_back({2.0f, 2.0f, -1.0f, 0.5f, 0.25f});
    gradient.push_back({0.1f, 0.2f, 0.3f, 0.4f, 0.5f});
    EXPECT_TRUE(viewModel.setColorOverLife(0, gradient));
    const auto savedGradient = viewModel.colorOverLife(0);
    ASSERT_EQ(savedGradient.size(), 2u);
    EXPECT_FLOAT_EQ(savedGradient[0].time, 0.1f);
    EXPECT_FLOAT_EQ(savedGradient[1].time, 1.0f);
    EXPECT_FLOAT_EQ(savedGradient[1].r, 1.0f);
    EXPECT_FLOAT_EQ(savedGradient[1].g, 0.0f);
}

TEST(ParticleEffectViewModel, SavesAndReloadsAtomically)
{
    const std::string path = TempParticlePath("roundtrip.dopfx");
    std::error_code ec;
    std::filesystem::remove(path, ec);
    std::filesystem::remove(path + ".bak", ec);
    std::filesystem::remove(path + ".tmp", ec);
    {
        std::ofstream file(path);
        file << SampleEffect().dump(2);
    }

    cakery::ParticleEffectViewModel first(ToDodoe(path));
    ASSERT_TRUE(first.load());
    EXPECT_FALSE(first.isDirty());
    EXPECT_TRUE(first.setEmitterName(0, ToDodoe("Renamed")));
    EXPECT_EQ(first.addEmitter(), 1);
    ASSERT_TRUE(first.save());
    EXPECT_FALSE(first.isDirty());

    cakery::ParticleEffectViewModel second(ToDodoe(path));
    ASSERT_TRUE(second.load());
    EXPECT_EQ(second.emitterCount(), 2);
    EXPECT_EQ(second.emitterName(0), "Renamed");
    EXPECT_EQ(second.emitterName(1), "Emitter 2");
    const nlohmann::json saved = second.toJson();
    EXPECT_EQ(saved.at("emitters").at(0).at("custom_emitter").size(), 3u);
    EXPECT_EQ(saved.at("custom_root").at("author").get<std::string>(), "test");

    std::filesystem::remove(path + ".bak", ec);
    std::filesystem::remove(path, ec);
}

TEST(ParticleEffectViewModel, DuplicateEmitterIdsStayUniqueAfterReload)
{
    const std::string path = TempParticlePath("duplicate_ids.dopfx");
    std::error_code ec;
    std::filesystem::remove(path, ec);
    std::filesystem::remove(path + ".bak", ec);
    {
        std::ofstream file(path);
        file << SampleEffect().dump(2);
    }

    {
        cakery::ParticleEffectViewModel first(ToDodoe(path));
        ASSERT_TRUE(first.load());
        ASSERT_EQ(first.duplicateEmitter(0), 1);
        ASSERT_TRUE(first.save());
    }
    cakery::ParticleEffectViewModel second(ToDodoe(path));
    ASSERT_TRUE(second.load());
    ASSERT_EQ(second.emitterCount(), 2);
    ASSERT_EQ(second.duplicateEmitter(0), 2);
    ASSERT_EQ(second.duplicateEmitter(0), 3);
    const nlohmann::json saved = second.toJson();
    std::set<unsigned long long> ids;
    for (const auto& emitter : saved.at("emitters")) {
        ids.insert(emitter.at("id").get<unsigned long long>());
    }
    EXPECT_EQ(ids.size(), saved.at("emitters").size());

    std::filesystem::remove(path, ec);
}

TEST(ParticleEffectViewModel, SaveRejectsInvalidDocument)
{
    const std::string path = TempParticlePath("invalid_save.dopfx");
    std::error_code ec;
    std::filesystem::remove(path, ec);
    std::filesystem::remove(path + ".tmp", ec);

    nlohmann::json root = SampleEffect();
    root["emitters"].at(0)["name"] = "";
    cakery::ParticleEffectViewModel viewModel(ToDodoe(path));
    ASSERT_TRUE(viewModel.loadFromJson(root));
    EXPECT_FALSE(viewModel.save());
    EXPECT_FALSE(viewModel.lastError().empty());
    EXPECT_FALSE(std::filesystem::exists(path));
    EXPECT_TRUE(viewModel.isDirty() == false);
}

TEST(ParticleEffectViewModel, ReportsErrorsAndValidation)
{
    cakery::ParticleEffectViewModel missing(ToDodoe(TempParticlePath("missing.dopfx")));
    EXPECT_FALSE(missing.load());
    EXPECT_FALSE(missing.lastError().empty());

    nlohmann::json root = SampleEffect();
    root["emitters"].at(0)["name"] = "";
    root["emitters"].at(0)["bursts"].at(0)["count"] = 0;
    root["emitters"].at(0)["size_over_life"].at(0)["value"] = -1.0;
    cakery::ParticleEffectViewModel invalid(ToDodoe("unused.dopfx"));
    ASSERT_TRUE(invalid.loadFromJson(root));
    DynamicArray<String> messages;
    EXPECT_FALSE(invalid.validate(messages));
    EXPECT_GE(messages.size(), 3u);

    cakery::ParticleEffectViewModel valid(ToDodoe("unused.dopfx"));
    ASSERT_TRUE(valid.loadFromJson(SampleEffect()));
    EXPECT_TRUE(valid.validate(messages));
    EXPECT_TRUE(messages.empty());
}
