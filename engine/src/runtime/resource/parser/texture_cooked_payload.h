// do@Redlive

#pragma once

#include "dopch.h"

#include "runtime/resource/parser/texture_blob.h"

namespace dodoe {

    struct TextureCookedPayload {
        TextureBlob base_level{};
        DynamicArray<DynamicArray<UByte>> mip_levels{};
        UInt32 mip_count{1};

        TextureCookedPayload() = default;
        TextureCookedPayload(const TextureCookedPayload&) = delete;
        TextureCookedPayload& operator=(const TextureCookedPayload&) = delete;
        TextureCookedPayload(TextureCookedPayload&&) = delete;
        TextureCookedPayload& operator=(TextureCookedPayload&&) = delete;
    };

    struct TextureCookedSourceStamp {
        UInt64 file_size{0};
        UInt64 write_time{0};
    };

    class TextureCookedPayloadFile {
    public:
        static FsPath GetPath(const String& absolute_source_path, const FsPath& derived_data_root);
        static UInt64 ComputeSignature(const Json& settings, const String& importer);
        static Bool CaptureSourceStamp(const String& absolute_source_path, TextureCookedSourceStamp& out_stamp);
        static Bool HasCompatibleMetadata(const String& absolute_source_path, const FsPath& payload_path,
                                          Bool flip_vertical, Bool generate_mipmaps, UInt64 import_signature);
        static Bool Load(const String& absolute_source_path, const FsPath& payload_path,
                         Bool flip_vertical, Bool generate_mipmaps, UInt64 import_signature,
                         TextureCookedPayload& out_payload);
        static Bool Save(const String& absolute_source_path, const FsPath& payload_path,
                         Bool flip_vertical, UInt64 import_signature,
                         const TextureCookedSourceStamp& decode_source_stamp,
                         const TextureCookedPayload& payload);
    };

} // namespace dodoe