// do@Redlive

#include "texture_asset.h"

#include "runtime/resource/asset/importer/asset_importer.h"
#include "runtime/resource/asset/importer/import_settings_io.h"
#include "runtime/resource/parser/texture_cooked_payload.h"
#include "runtime/function/render/texture/mip_chain.h"
#include "runtime/core/project/project.h"

namespace dodoe {

    Bool TextureAsset::loadFromSource(const String& absolute_source_path) {
        DO_PROFILE_SCOPE_CATEGORY("TextureAsset::loadFromSource", "asset");
        ImportSettings settings;
        Json cache_settings = Json{
            {"flipVertical", true},
            {"pixelsPerUnit", 100.0f},
            {"generateMipmaps", true}
        };
        String importer_name("TextureImporter");
        if (ImportSettingsIO::Load(FsPath(absolute_source_path), settings)) {
            if (!settings.importer.empty()) importer_name = settings.importer;
            cache_settings = settings.settings;
            if (settings.settings.contains("flipVertical") && settings.settings["flipVertical"].is_boolean()) {
                m_flip_vertical = settings.settings["flipVertical"].get<Bool>();
            }
            if (settings.settings.contains("pixelsPerUnit") && settings.settings["pixelsPerUnit"].is_number()) {
                m_ppu = settings.settings["pixelsPerUnit"].get<Float>();
            }
            if (settings.settings.contains("generateMipmaps") && settings.settings["generateMipmaps"].is_boolean()) {
                m_generate_mipmaps = settings.settings["generateMipmaps"].get<Bool>();
            }
        }

        const FsPath cooked_root = Project::ProjectDirectory() / "Library" / "TextureCookedPayload";
        const FsPath cooked_path = TextureCookedPayloadFile::GetPath(absolute_source_path, cooked_root);
        const UInt64 import_signature = TextureCookedPayloadFile::ComputeSignature(cache_settings, importer_name);
        if (TextureCookedPayloadFile::Load(absolute_source_path, cooked_path, m_flip_vertical,
                                           m_generate_mipmaps, import_signature, m_cooked_payload)) {
            m_meta.source_path = absolute_source_path;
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
        m_meta.source_path = absolute_source_path;
        return true;
    }

    void TextureAsset::unloadRuntime() {
        m_cooked_payload.base_level.free();
        m_cooked_payload.mip_levels.clear();
        m_cooked_payload.mip_count = 1;
    }

} // dodoe