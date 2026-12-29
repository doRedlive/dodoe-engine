// do@Redlive

#include "font_importer.h"

#include "runtime/resource/asset/types/font_asset.h"
#include "runtime/resource/file/file_system.h"

namespace dodoe {

    Scope<Asset> FontImporter::import(const ImportContext& ctx) {
        auto font = create_scope<FontAsset>();
        font->setName(FileSystem::PathToNameNoExt(ctx.source_path));
        if (!font->loadFromSource(ctx.absolute_source_path)) {
            return nullptr;
        }
        font->setLoadState(AssetLoadState::Loaded);
        return font;
    }

}
