// do@Redlive

#include "texture_asset.h"

#include "runtime/resource/asset/importer/asset_importer.h"
#include "runtime/resource/asset/importer/import_settings_io.h"
#include "runtime/resource/parser/texture_cooked_payload.h"
#include "runtime/function/render/texture/mip_chain.h"
#include "runtime/core/project/project.h"
#include "runtime/core/project/project_settings.h"

namespace dodoe {

    Bool TextureAsset::applyImportSettings(const ImportSettings& settings) {
        DO_PROFILE_SCOPE_CATEGORY("TextureAsset::applyImportSettings", "asset");
        const auto& options = settings.settings;
        const auto read_flag = [&](const char* key) {
            const auto value = options.find(key);
            return value != options.end() && value->is_boolean() ? value->get<Bool>() : true;
        };
        m_flip_vertical = read_flag("flipVertical");
        m_generate_mipmaps = read_flag("generateMipmaps");
        m_ppu = options.contains("pixelsPerUnit") && options["pixelsPerUnit"].is_number()
            ? options["pixelsPerUnit"].get<Float>() : ProjectSettings::Self().getDefaultPixelsPerUnit();
        TextureSpriteIndex next;
        next.rebuild(settings.sprites, m_ppu);
        const bool sprites_changed = !m_has_import_settings || next != m_sprite_index;
        if (sprites_changed) m_sprite_index = std::move(next);
        m_cooked_signature = TextureCookedPayloadFile::ComputeSignature(
            options, settings.importer.empty() ? String("TextureImporter") : settings.importer);
        m_has_import_settings = true;
        return sprites_changed;
    }

    Bool TextureAsset::loadFromSource(const String& absolute_source_path) {
        DO_PROFILE_SCOPE_CATEGORY("TextureAsset::loadFromSource", "asset");
        // Registered assets already have the settings read by the import scan.
        if (!m_has_import_settings || m_cooked_payload.base_level.isValid()) {
            DO_PROFILE_SCOPE_CATEGORY("TextureAsset::readImportSettings", "asset");
            ImportSettings settings;
            if (!ImportSettingsIO::Load(FsPath(absolute_source_path), settings)) {
                settings.settings = Json{{"flipVertical", true}, {"pixelsPerUnit", ProjectSettings::Self().getDefaultPixelsPerUnit()}, {"generateMipmaps", true}};
            }
            applyImportSettings(settings);
        }

        const FsPath cooked_root = Project::ProjectDirectory() / "Library" / "TextureCookedPayload";
        const FsPath cooked_path = TextureCookedPayloadFile::GetPath(absolute_source_path, cooked_root);
        const UInt64 import_signature = m_cooked_signature;
        if (TextureCookedPayloadFile::Load(absolute_source_path, cooked_path, m_flip_vertical,
                                           m_generate_mipmaps, import_signature, m_cooked_payload)) {
            if (m_meta.source_path.empty()) m_meta.source_path = absolute_source_path;
            return true;
        }

        TextureCookedSourceStamp decode_source_stamp{};
        if (!TextureCookedPayloadFile::CaptureSourceStamp(absolute_source_path, decode_source_stamp)) {
            DO_ERROR("TextureAsset: failed to capture source stamp for '{}'", absolute_source_path);
            return false;
        }
        m_cooked_payload.base_level.load(absolute_source_path, m_flip_vertical);
        if (!m_cooked_payload.base_level.isValid()) {
            return false;
        }

        m_cooked_payload.mip_levels.clear();
        m_cooked_payload.mip_count = 1;
        if (m_generate_mipmaps) {
            DO_PROFILE_SCOPE_CATEGORY("TextureAsset::BuildMipChain", "asset");
            mipgen::BuildMipChain(static_cast<const UByte*>(m_cooked_payload.base_level.pixels),
                m_cooked_payload.base_level.is_hdr,
                static_cast<UInt32>(m_cooked_payload.base_level.width),
                static_cast<UInt32>(m_cooked_payload.base_level.height),
                m_cooked_payload.mip_levels, m_cooked_payload.mip_count);
            UInt64 mip_bytes = 0;
            for (const auto& mip : m_cooked_payload.mip_levels) {
                mip_bytes += static_cast<UInt64>(mip.size());
            }
            TextureBlob::RecordMipGenerationBytes(mip_bytes);
        }

        if (!TextureCookedPayloadFile::Save(absolute_source_path, cooked_path, m_flip_vertical,
                                            import_signature, decode_source_stamp, m_cooked_payload)) {
            DO_WARN("TextureAsset: failed to write cooked texture payload for '{}'", absolute_source_path);
        }
        if (m_meta.source_path.empty()) m_meta.source_path = absolute_source_path;
        return true;
    }

    void TextureAsset::unloadRuntime() {
        m_sprite_index = TextureSpriteIndex{};
        m_has_import_settings = false;
        m_cooked_signature = 0;
        m_cooked_payload.base_level.free();
        m_cooked_payload.mip_levels.clear();
        m_cooked_payload.mip_count = 1;
    }

} // dodoe
