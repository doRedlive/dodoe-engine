// do@Redlive

#pragma once

#include "dopch.h"

#include "runtime/resource/asset/asset.h"
#include "runtime/resource/parser/texture_cooked_payload.h"
#include "runtime/function/render/pixel2d/sprite.h"

namespace dodoe {

    class Texture2D;

    class TextureAsset : public Asset {
        TextureCookedPayload m_cooked_payload{};
        Float m_ppu{kDefaultPixelsPerUnit};
        Bool m_flip_vertical{true};
        Bool m_generate_mipmaps{true};

    public:
        static constexpr AssetType kStaticType = AssetType::Texture;

        TextureAsset() { m_meta.type = AssetType::Texture; }

        [[nodiscard]] Bool loadFromSource(const String& absolute_source_path) override;
        void unloadRuntime() override;
        [[nodiscard]] Bool isReadOnly() const override { return true; }

        [[nodiscard]] const TextureCookedPayload& getCookedPayload() const { return m_cooked_payload; }
        [[nodiscard]] Float getPPU() const { return m_ppu; }
        [[nodiscard]] Bool getFlipVertical() const { return m_flip_vertical; }
        [[nodiscard]] Bool getGenerateMipmaps() const { return m_generate_mipmaps; }
        [[nodiscard]] Int32 getWidth() const { return m_cooked_payload.base_level.width; }
        [[nodiscard]] Int32 getHeight() const { return m_cooked_payload.base_level.height; }
        [[nodiscard]] Int32 getChannels() const { return m_cooked_payload.base_level.channels; }

        void setPPU(Float ppu) { m_ppu = ppu; }
        void setFlipVertical(Bool flip) { m_flip_vertical = flip; }
        void setGenerateMipmaps(Bool generate) { m_generate_mipmaps = generate; }
    };

} // dodoe
