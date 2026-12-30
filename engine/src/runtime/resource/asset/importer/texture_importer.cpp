// do@Redlive

#include "texture_importer.h"

#include "runtime/resource/file/file_system.h"

namespace dodoe {

    Scope<Asset> TextureImporter::import(const ImportContext& ctx) {
        auto texture = create_scope<TextureAsset>();
        texture->setName(FileSystem::PathToNameNoExt(ctx.source_path));

        if (ctx.import_settings) {
            texture->applyImportSettings(*ctx.import_settings);
        } else {
            ImportSettings settings;
            settings.settings = ctx.settings;
            // Standalone importer calls may not have gone through the asset scan.
            ImportSettingsIO::Load(FsPath(ctx.absolute_source_path), settings);
            texture->applyImportSettings(settings);
        }

        if (texture->loadFromSource(ctx.absolute_source_path)) {
            texture->setLoadState(AssetLoadState::Loaded);
        }

        return texture;
    }

} // dodoe
