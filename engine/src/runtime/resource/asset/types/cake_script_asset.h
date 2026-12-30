// do@Redlive

#pragma once

#include "dopch.h"

#include "runtime/resource/asset/asset.h"

namespace dodoe {

    class CakeScriptAsset final : public Asset {
        String m_source{};

    public:
        static constexpr AssetType kStaticType = AssetType::CakeScript;

        CakeScriptAsset() { m_meta.type = AssetType::CakeScript; }

        [[nodiscard]] Bool loadFromSource(const String& absolute_source_path) override;
        void unloadRuntime() override { m_source.clear(); }
        [[nodiscard]] Bool isReadOnly() const override { return true; }
        [[nodiscard]] const String& getSource() const { return m_source; }
    };

}
