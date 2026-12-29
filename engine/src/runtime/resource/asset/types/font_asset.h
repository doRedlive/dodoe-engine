// do@Redlive

#pragma once

#include "dopch.h"

#include "runtime/resource/asset/asset.h"

namespace dodoe {

    class FontAsset final : public Asset {
        DynamicArray<UInt8> m_bytes{};

    public:
        static constexpr AssetType kStaticType = AssetType::Font;

        FontAsset() { m_meta.type = AssetType::Font; }

        [[nodiscard]] Bool loadFromSource(const String& absolute_source_path) override;
        void unloadRuntime() override { m_bytes.clear(); }
        [[nodiscard]] Bool isReadOnly() const override { return true; }
        [[nodiscard]] const DynamicArray<UInt8>& getBytes() const { return m_bytes; }
        [[nodiscard]] Bool isValid() const { return !m_bytes.empty(); }
    };

}
