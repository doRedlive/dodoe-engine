#include <gtest/gtest.h>

#include "presentation/assets/MaterialViewModel.h"

#include <filesystem>
#include <fstream>
#include <string>

namespace {

String ToDodoe(const std::string& value)
{
    return String(value.c_str(), value.size());
}

std::string TempMaterialPath(const char* name)
{
    const auto dir = std::filesystem::temp_directory_path() / "cakery_material_vm_tests";
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    return (dir / name).string();
}

} // namespace

TEST(MaterialViewModel, ParsesAndSerializesDocument)
{
    nlohmann::json root = {
        {"color", {1.0, 0.5, 0.25, 0.75}},
        {"emissive", {0.1, 0.2, 0.3}},
        {"metallic", 0.25},
        {"roughness", 0.5},
        {"base_color_texture", {{"asset_id", 7}, {"sub_object_id", 2}}},
        {"normal_texture", {{"asset_id", 0}, {"sub_object_id", 0}}},
        {"metallic_roughness_texture", {{"asset_id", 9}, {"sub_object_id", 0}}},
        {"emissive_texture", {{"asset_id", 0}, {"sub_object_id", 0}}},
    };

    cakery::MaterialViewModel viewModel(ToDodoe("unused.domat"));
    ASSERT_TRUE(viewModel.loadFromJson(root));
    EXPECT_FALSE(viewModel.isDirty());
    const cakery::MaterialSnapshot& snapshot = viewModel.snapshot();
    EXPECT_FLOAT_EQ(snapshot.baseColor[0], 1.0f);
    EXPECT_FLOAT_EQ(snapshot.baseColor[3], 0.75f);
    EXPECT_FLOAT_EQ(snapshot.emissive[2], 0.3f);
    EXPECT_FLOAT_EQ(snapshot.metallic, 0.25f);
    EXPECT_FLOAT_EQ(snapshot.roughness, 0.5f);
    EXPECT_EQ(snapshot.baseColorTexture.assetId, 7u);
    EXPECT_EQ(snapshot.baseColorTexture.subObjectId, 2u);
    EXPECT_EQ(snapshot.metallicRoughnessTexture.assetId, 9u);

    const nlohmann::json saved = viewModel.toJson();
    EXPECT_DOUBLE_EQ(saved.at("color").at(1).get<double>(), 0.5);
    EXPECT_EQ(saved.at("base_color_texture").at("asset_id").get<unsigned long long>(), 7ull);
    EXPECT_EQ(saved.at("base_color_texture").at("sub_object_id").get<unsigned long long>(), 2ull);
    EXPECT_DOUBLE_EQ(saved.at("roughness").get<double>(), 0.5);
}

TEST(MaterialViewModel, IntentsMarkDirtyAndClampValues)
{
    cakery::MaterialViewModel viewModel(ToDodoe("unused.domat"));
    ASSERT_TRUE(viewModel.loadFromJson(nlohmann::json::object()));

    int dirtyNotifications = 0;
    viewModel.dirtyChanged.connect([&dirtyNotifications](bool dirty) {
        if (dirty) ++dirtyNotifications;
    });

    EXPECT_FALSE(viewModel.setMetallic(0.0f));
    EXPECT_FALSE(viewModel.isDirty());

    EXPECT_TRUE(viewModel.setMetallic(0.42f));
    EXPECT_TRUE(viewModel.isDirty());
    EXPECT_EQ(dirtyNotifications, 1);
    EXPECT_FLOAT_EQ(viewModel.snapshot().metallic, 0.42f);

    EXPECT_FALSE(viewModel.setMetallic(0.42f));
    EXPECT_EQ(dirtyNotifications, 1);

    EXPECT_TRUE(viewModel.setRoughness(5.0f));
    EXPECT_FLOAT_EQ(viewModel.snapshot().roughness, 1.0f);
    EXPECT_TRUE(viewModel.setRoughness(-1.0f));
    EXPECT_FLOAT_EQ(viewModel.snapshot().roughness, 0.0f);

    EXPECT_TRUE(viewModel.setBaseColor(0.2f, 0.3f, 0.4f, 0.5f));
    EXPECT_FLOAT_EQ(viewModel.snapshot().baseColor[2], 0.4f);
    EXPECT_FALSE(viewModel.setBaseColor(0.2f, 0.3f, 0.4f, 0.5f));

    EXPECT_TRUE(viewModel.setTexture(cakery::MaterialTextureSlot::Normal, 123u));
    EXPECT_EQ(viewModel.snapshot().normalTexture.assetId, 123u);
    EXPECT_TRUE(viewModel.setTextureSubObject(cakery::MaterialTextureSlot::Normal, 4u));
    EXPECT_EQ(viewModel.snapshot().normalTexture.subObjectId, 4u);
    EXPECT_FALSE(viewModel.setTexture(cakery::MaterialTextureSlot::Normal, 123u));

    DynamicArray<String> messages;
    EXPECT_TRUE(viewModel.validate(messages));
    EXPECT_TRUE(messages.empty());
}

TEST(MaterialViewModel, SavesAndReloadsAtomically)
{
    const std::string path = TempMaterialPath("roundtrip.domat");
    std::error_code ec;
    std::filesystem::remove(path, ec);
    std::filesystem::remove(path + ".bak", ec);
    std::filesystem::remove(path + ".tmp", ec);
    {
        std::ofstream file(path);
        file << "{\"color\":[1,1,1,1],\"emissive\":[0,0,0],\"metallic\":0,\"roughness\":1,"
                "\"base_color_texture\":{\"asset_id\":0,\"sub_object_id\":0},"
                "\"normal_texture\":{\"asset_id\":0,\"sub_object_id\":0},"
                "\"metallic_roughness_texture\":{\"asset_id\":0,\"sub_object_id\":0},"
                "\"emissive_texture\":{\"asset_id\":0,\"sub_object_id\":0}}";
    }

    cakery::MaterialViewModel first(ToDodoe(path));
    ASSERT_TRUE(first.load());
    EXPECT_FALSE(first.isDirty());
    EXPECT_TRUE(first.setMetallic(0.8f));
    EXPECT_TRUE(first.setTexture(cakery::MaterialTextureSlot::Emissive, 55u));
    ASSERT_TRUE(first.save());
    EXPECT_FALSE(first.isDirty());
    EXPECT_TRUE(first.lastError().empty());

    cakery::MaterialViewModel second(ToDodoe(path));
    ASSERT_TRUE(second.load());
    EXPECT_FLOAT_EQ(second.snapshot().metallic, 0.8f);
    EXPECT_EQ(second.snapshot().emissiveTexture.assetId, 55u);
    EXPECT_FALSE(second.isDirty());

    std::filesystem::remove(path + ".bak", ec);
    std::filesystem::remove(path, ec);
}

TEST(MaterialViewModel, ReportsErrorsForMissingOrInvalidFiles)
{
    cakery::MaterialViewModel missing(
        ToDodoe(TempMaterialPath("does_not_exist.domat")));
    EXPECT_FALSE(missing.load());
    EXPECT_FALSE(missing.lastError().empty());
    EXPECT_FALSE(missing.isDirty());

    const std::string path = TempMaterialPath("invalid.domat");
    {
        std::ofstream file(path);
        file << "{ not json";
    }
    cakery::MaterialViewModel invalid(ToDodoe(path));
    EXPECT_FALSE(invalid.load());
    EXPECT_FALSE(invalid.lastError().empty());
    std::error_code ec;
    std::filesystem::remove(path, ec);
}

TEST(MaterialViewModel, RecognizesTextureExtensions)
{
    EXPECT_TRUE(cakery::MaterialViewModel::IsTextureAssetExtension(ToDodoe("png")));
    EXPECT_TRUE(cakery::MaterialViewModel::IsTextureAssetExtension(ToDodoe(".JPG")));
    EXPECT_TRUE(cakery::MaterialViewModel::IsTextureAssetExtension(ToDodoe("tga")));
    EXPECT_FALSE(cakery::MaterialViewModel::IsTextureAssetExtension(ToDodoe("domat")));
    EXPECT_FALSE(cakery::MaterialViewModel::IsTextureAssetExtension(ToDodoe("")));
}

TEST(MaterialViewModel, PreservesUnknownFieldsOnSaveAndCleansBackup)
{
    const std::string path = TempMaterialPath("unknown_fields.domat");
    std::error_code ec;
    std::filesystem::remove(path, ec);
    std::filesystem::remove(path + ".bak", ec);
    std::filesystem::remove(path + ".tmp", ec);
    {
        std::ofstream file(path);
        file << "{\"color\":[1,1,1,1],\"emissive\":[0,0,0],\"metallic\":0,\"roughness\":1,"
                "\"base_color_texture\":{\"asset_id\":0,\"sub_object_id\":0},"
                "\"normal_texture\":{\"asset_id\":0,\"sub_object_id\":0},"
                "\"metallic_roughness_texture\":{\"asset_id\":0,\"sub_object_id\":0},"
                "\"emissive_texture\":{\"asset_id\":0,\"sub_object_id\":0},"
                "\"file_id\":{\"asset_id\":42},\"custom_root\":{\"author\":\"test\"}}";
    }

    cakery::MaterialViewModel viewModel(ToDodoe(path));
    ASSERT_TRUE(viewModel.load());
    EXPECT_TRUE(viewModel.setMetallic(0.4f));
    ASSERT_TRUE(viewModel.save());
    EXPECT_FALSE(std::filesystem::exists(path + ".bak"));

    nlohmann::json saved;
    {
        std::ifstream file(path);
        file >> saved;
    }
    EXPECT_EQ(saved.at("file_id").at("asset_id").get<unsigned long long>(), 42ull);
    EXPECT_EQ(saved.at("custom_root").at("author").get<std::string>(), "test");
    EXPECT_DOUBLE_EQ(saved.at("metallic").get<double>(), 0.4);

    std::filesystem::remove(path, ec);
}
