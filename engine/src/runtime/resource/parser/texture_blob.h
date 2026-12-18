// do@Redlive

#pragma once

#include "dopch.h"

namespace dodoe {

    struct TextureBlob {
        int width{0}, height{0};
        int channels{0};
        bool is_hdr{false};
        void* pixels{nullptr};

        TextureBlob() = default;
        TextureBlob(const TextureBlob&) = delete;
        TextureBlob& operator=(const TextureBlob&) = delete;
        TextureBlob(TextureBlob&&) = delete;
        TextureBlob& operator=(TextureBlob&&) = delete;
        explicit TextureBlob(const String& paht);
        ~TextureBlob();

        void load(const String& path, bool flip_vertical = true);
        void loadOwnedPixels(int pixel_width, int pixel_height, int source_channels, bool hdr,
                             DynamicArray<UByte>&& pixel_data);
        void free();

        bool isValid() const { return pixels != nullptr; }

        static void RecordDecode();
        static void RecordMipGenerationBytes(UInt64 mip_bytes);
        static void RecordCacheResult(bool hit, UInt64 bytes);
        static void RecordCacheWrite(UInt64 bytes);
        static void RecordUploadBytes(UInt64 bytes);

#ifdef DODOE_PERF_ENABLED
        struct MemoryStats {
            Size_t blob_count{0};
            UInt64 pixel_bytes{0};
            UInt64 peak_pixel_bytes{0};
            UInt32 max_width{0};
            UInt32 max_height{0};
            UInt64 decode_count{0};
            UInt64 mip_generation_count{0};
            UInt64 mip_bytes_generated{0};
            UInt64 cache_hits{0};
            UInt64 cache_misses{0};
            UInt64 cache_bytes_read{0};
            UInt64 cache_bytes_written{0};
            UInt64 upload_payload_bytes{0};
        };
        static MemoryStats QueryMemoryStats();
#endif

    private:
        DynamicArray<UByte> m_owned_pixels{};
        UInt64 m_tracked_pixel_bytes{0};
        bool m_pixels_owned_by_stb{false};
    };

} // dodoe
