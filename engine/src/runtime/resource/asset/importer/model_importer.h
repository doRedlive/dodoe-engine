// do@Redlive

#pragma once

#include "dopch.h"

#include "runtime/resource/asset/importer/asset_importer.h"
#include "runtime/resource/asset/types/mesh_asset.h"

namespace dodoe {

    class ModelImporter : public AssetImporter {
    public:
        [[nodiscard]] const char* getName() const override { return "ModelImporter"; }
        [[nodiscard]] Json getDefaultSettings() const override {
            return Json{{"unitScale", 1.0f}};
        }
        Scope<Asset> import(const ImportContext& ctx) override;
    };

} // dodoe
