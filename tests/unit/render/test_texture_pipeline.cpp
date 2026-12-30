#include <gtest/gtest.h>

#include "runtime/function/render/texture/mip_chain.h"
#include "runtime/core/utils/uuid.h"
#include "runtime/resource/parser/texture_cooked_payload.h"
#include "runtime/resource/asset/types/texture_sprite_index.h"

#include <cstring>
#include <fstream>

namespace dodoe {

    TEST(TextureSpriteIndex, PreservesFileOrderAndExplicitSubObjectIds) {
        SpriteMeta first;
        first.local_id = 42;
        first.ppu = 32.0f;
        first.pivot_x = 0.25f;
        first.slice_right = 64.0f;
        SpriteMeta one;
        one.local_id = 1;
        one.ppu = 16.0f;
        SpriteMeta duplicate = first;
        duplicate.ppu = 99.0f;

        TextureSpriteIndex index;
        index.rebuild({first, one, duplicate}, 8.0f);
        EXPECT_EQ(index.resolveLocalId(0), 42u);
        EXPECT_EQ(index.resolveLocalId(900), 42u);
        EXPECT_EQ(index.resolveLocalId(1), 1u);
        EXPECT_EQ(index.lookup(42), first);
        EXPECT_EQ(index.lookup(0), one);
        EXPECT_FLOAT_EQ(index.lookup(900).ppu, 8.0f);
    }

    TEST(TextureSpriteIndex, ReimportReplacesRemovedSlicesAndDefaults) {
        SpriteMeta original;
        original.local_id = 7;
        TextureSpriteIndex index;
        index.rebuild({original}, 4.0f);
        const auto previous = index;
        original.slice_top = 24.0f;
        index.rebuild({original}, 4.0f);
        EXPECT_NE(index, previous);
        EXPECT_FLOAT_EQ(index.lookup(7).slice_top, 24.0f);

        index.rebuild({}, 12.0f);
        EXPECT_EQ(index.resolveLocalId(7), 0u);
        EXPECT_EQ(index.lookup(7).local_id, 0u);
        EXPECT_FLOAT_EQ(index.lookup(7).ppu, 12.0f);
    }

    TEST(TextureMipChain, GeneratesExpectedRgba8MipSizes) {
        DynamicArray<UByte> pixels(4u * 4u * 4u, 128u);
        DynamicArray<DynamicArray<UByte>> mips{};
        UInt32 mip_count = 0;

        mipgen::BuildMipChain(pixels.data(), false, 4, 4, mips, mip_count);

        ASSERT_EQ(mip_count, 3u);
        ASSERT_EQ(mips.size(), 2u);
        EXPECT_EQ(mips[0].size(), 2u * 2u * 4u);
        EXPECT_EQ(mips[1].size(), 1u * 1u * 4u);
    }

    TEST(TextureMipChain, IncludesEdgesForNonPowerOfTwoSource) {
        DynamicArray<UByte> pixels(3u * 3u * 4u, 0u);
        for (Size_t channel = 0; channel < 4u; ++channel) {
            pixels[(8u * 4u) + channel] = 255u;
        }
        DynamicArray<DynamicArray<UByte>> mips{};
        UInt32 mip_count = 0;

        mipgen::BuildMipChain(pixels.data(), false, 3, 3, mips, mip_count);

        ASSERT_EQ(mip_count, 2u);
        ASSERT_EQ(mips.size(), 1u);
        ASSERT_EQ(mips[0].size(), 4u);
        EXPECT_GT(mips[0][0], 0u);
    }

    TEST(TextureMipChain, GeneratesHdrMipDataWithFourFloatsPerPixel) {
        DynamicArray<Float> pixels(4u * 4u * 4u);
        for (Size_t pixel = 0; pixel < 16; ++pixel) {
            pixels[pixel * 4u + 0u] = 1.0f;
            pixels[pixel * 4u + 1u] = 2.0f;
            pixels[pixel * 4u + 2u] = 3.0f;
            pixels[pixel * 4u + 3u] = 4.0f;
        }
        DynamicArray<DynamicArray<UByte>> mips{};
        UInt32 mip_count = 0;

        mipgen::BuildMipChain(reinterpret_cast<const UByte*>(pixels.data()), true, 4, 4, mips, mip_count);

        ASSERT_EQ(mip_count, 3u);
        ASSERT_EQ(mips.size(), 2u);
        ASSERT_EQ(mips[0].size(), 2u * 2u * 4u * sizeof(Float));
        ASSERT_EQ(mips[1].size(), 1u * 1u * 4u * sizeof(Float));
        for (const auto& mip : mips) {
            ASSERT_EQ(mip.size() % (4u * sizeof(Float)), 0u);
            for (Size_t offset = 0; offset < mip.size(); offset += 4u * sizeof(Float)) {
                Float value[4]{};
                std::memcpy(value, mip.data() + offset, sizeof(value));
                EXPECT_FLOAT_EQ(value[0], 1.0f);
                EXPECT_FLOAT_EQ(value[1], 2.0f);
                EXPECT_FLOAT_EQ(value[2], 3.0f);
                EXPECT_FLOAT_EQ(value[3], 4.0f);
            }
        }
    }

    TEST(TextureCookedPayloadFile, RoundTripsPayloadAndRejectsStaleOrDamagedData) {
        const FsPath test_root = std::filesystem::temp_directory_path() /
            ("dodoe_texture_payload_test_" + std::to_string(static_cast<UInt64>(UUID::Generate())));
        const FsPath source_path = test_root / "source.png";
        const FsPath derived_root = test_root / "Library" / "TextureCookedPayload";
        const String source(source_path.generic_string());
        std::filesystem::create_directories(test_root);
        {
            std::ofstream source_file(source_path, std::ios::binary);
            source_file << "test source stamp";
        }

        DynamicArray<UByte> base_pixels(4u * 4u * 4u);
        for (Size_t i = 0; i < base_pixels.size(); ++i) {
            base_pixels[i] = static_cast<UByte>(i * 3u);
        }
        TextureCookedPayload original{};
        original.base_level.loadOwnedPixels(4, 4, 4, false, std::move(base_pixels));
        mipgen::BuildMipChain(static_cast<const UByte*>(original.base_level.pixels), false, 4, 4,
                              original.mip_levels, original.mip_count);

        const Json settings = Json{{"flipVertical", true}, {"generateMipmaps", true}};
        const UInt64 signature = TextureCookedPayloadFile::ComputeSignature(settings, "TextureImporter");
        const FsPath payload_path = TextureCookedPayloadFile::GetPath(source, derived_root);
        TextureCookedSourceStamp source_stamp{};
        ASSERT_TRUE(TextureCookedPayloadFile::CaptureSourceStamp(source, source_stamp));
        ASSERT_TRUE(TextureCookedPayloadFile::Save(source, payload_path, true, signature, source_stamp, original));
        EXPECT_TRUE(TextureCookedPayloadFile::HasCompatibleMetadata(source, payload_path, true, true, signature));

        TextureCookedPayload restored{};
        ASSERT_TRUE(TextureCookedPayloadFile::Load(source, payload_path, true, true, signature, restored));
        ASSERT_EQ(restored.base_level.width, original.base_level.width);
        ASSERT_EQ(restored.base_level.height, original.base_level.height);
        ASSERT_EQ(restored.mip_count, original.mip_count);
        EXPECT_EQ(std::memcmp(restored.base_level.pixels, original.base_level.pixels, 4u * 4u * 4u), 0);
        ASSERT_EQ(restored.mip_levels.size(), original.mip_levels.size());
        for (Size_t i = 0; i < restored.mip_levels.size(); ++i) {
            ASSERT_EQ(restored.mip_levels[i].size(), original.mip_levels[i].size());
            EXPECT_EQ(std::memcmp(restored.mip_levels[i].data(), original.mip_levels[i].data(),
                                  original.mip_levels[i].size()), 0);
        }
        EXPECT_FALSE(TextureCookedPayloadFile::HasCompatibleMetadata(source, payload_path, true, false, signature));
        EXPECT_NE(signature, TextureCookedPayloadFile::ComputeSignature(settings, "OtherTextureImporter"));
        TextureCookedPayload stale_signature{};
        EXPECT_FALSE(TextureCookedPayloadFile::Load(source, payload_path, true, true, signature + 1u,
                                                    stale_signature));

        {
            std::fstream payload_file(payload_path, std::ios::binary | std::ios::in | std::ios::out);
            ASSERT_TRUE(payload_file.is_open());
            payload_file.seekg(-1, std::ios::end);
            char byte = 0;
            payload_file.read(&byte, 1);
            ASSERT_TRUE(payload_file.good());
            byte ^= 0x1;
            payload_file.seekp(-1, std::ios::end);
            payload_file.write(&byte, 1);
            ASSERT_TRUE(payload_file.good());
        }
        TextureCookedPayload damaged{};
        EXPECT_FALSE(TextureCookedPayloadFile::Load(source, payload_path, true, true, signature, damaged));
        {
            std::ofstream source_file(source_path, std::ios::binary | std::ios::trunc);
            source_file << "updated source stamp";
        }
        EXPECT_FALSE(TextureCookedPayloadFile::HasCompatibleMetadata(source, payload_path, true, true, signature));
        std::error_code ec;
        std::filesystem::remove_all(test_root, ec);
    }

} // namespace dodoe
