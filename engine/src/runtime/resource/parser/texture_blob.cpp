// do@Redlive

#include "texture_blob.h"

#include "runtime/core/utils/common.h"

#include <cstring>

#include "stb_image.h"

namespace dodoe {

    namespace {
        UInt64 ComputePixelBytes(const int width, const int height, const bool is_hdr) {
            return static_cast<UInt64>(width) * static_cast<UInt64>(height) * 4u
                * (is_hdr ? sizeof(float) : sizeof(UInt8));
        }

#ifdef DODOE_PERF_ENABLED
        std::atomic<Size_t> s_texture_blob_count{0};
        std::atomic<UInt64> s_texture_pixel_bytes{0};
        std::atomic<UInt64> s_texture_pixel_peak{0};
        std::atomic<UInt32> s_texture_max_width{0};
        std::atomic<UInt32> s_texture_max_height{0};
        std::atomic<UInt64> s_texture_decode_count{0};
        std::atomic<UInt64> s_texture_mip_generation_count{0};
        std::atomic<UInt64> s_texture_mip_bytes_generated{0};
        std::atomic<UInt64> s_texture_cache_hits{0};
        std::atomic<UInt64> s_texture_cache_misses{0};
        std::atomic<UInt64> s_texture_cache_bytes_read{0};
        std::atomic<UInt64> s_texture_cache_bytes_written{0};
        std::atomic<UInt64> s_texture_upload_payload_bytes{0};

        void RecordPeak(std::atomic<UInt64>& peak, const UInt64 current) {
            UInt64 expected = peak.load(std::memory_order_relaxed);
            while (current > expected &&
                   !peak.compare_exchange_weak(expected, current, std::memory_order_relaxed, std::memory_order_relaxed)) {
            }
        }

        void AddResidentPixels(const UInt64 bytes, const UInt32 width, const UInt32 height) {
            const UInt64 current = s_texture_pixel_bytes.fetch_add(bytes, std::memory_order_relaxed) + bytes;
            s_texture_blob_count.fetch_add(1, std::memory_order_relaxed);
            RecordPeak(s_texture_pixel_peak, current);
            UInt32 max_width = s_texture_max_width.load(std::memory_order_relaxed);
            while (width > max_width && !s_texture_max_width.compare_exchange_weak(
                max_width, width, std::memory_order_relaxed, std::memory_order_relaxed)) {
            }
            UInt32 max_height = s_texture_max_height.load(std::memory_order_relaxed);
            while (height > max_height && !s_texture_max_height.compare_exchange_weak(
                max_height, height, std::memory_order_relaxed, std::memory_order_relaxed)) {
            }
        }
#endif
    }

    TextureBlob::TextureBlob(const String& path) {
        load(path);
    }

    TextureBlob::~TextureBlob() {
        free();
    }

    void TextureBlob::load(const String& path, bool flip_vertical) {
        DO_PROFILE_SCOPE_CATEGORY("TextureBlob::load", "asset");
        if (pixels) {
            free();
        }
        stbi_set_flip_vertically_on_load(flip_vertical);
        is_hdr = stbi_is_hdr(path.c_str()) != 0;
        if (is_hdr) {
            pixels = stbi_loadf(path.c_str(), &width, &height, &channels, STBI_rgb_alpha);
        } else {
            pixels = stbi_load(path.c_str(), &width, &height, &channels, STBI_rgb_alpha);
        }

        if (!flip_vertical) {
            stbi_set_flip_vertically_on_load(true);
        }
        RecordDecode();

        if (!pixels) {
            DO_ERROR("Load texture {} error!", path);
            width = 0;
            height = 0;
            channels = 0;
            is_hdr = false;
            return;
        }
        m_pixels_owned_by_stb = true;
        m_tracked_pixel_bytes = ComputePixelBytes(width, height, is_hdr);
#ifdef DODOE_PERF_ENABLED
        AddResidentPixels(m_tracked_pixel_bytes, static_cast<UInt32>(width), static_cast<UInt32>(height));
#endif
    }

    void TextureBlob::loadOwnedPixels(const int pixel_width, const int pixel_height, const int source_channels,
                                      const bool hdr, DynamicArray<UByte>&& pixel_data) {
        free();
        if (pixel_width <= 0 || pixel_height <= 0 || pixel_data.empty()) {
            return;
        }
        width = pixel_width;
        height = pixel_height;
        channels = source_channels;
        is_hdr = hdr;
        m_owned_pixels = std::move(pixel_data);
        pixels = m_owned_pixels.data();
        m_pixels_owned_by_stb = false;
        m_tracked_pixel_bytes = ComputePixelBytes(width, height, is_hdr);
#ifdef DODOE_PERF_ENABLED
        AddResidentPixels(m_tracked_pixel_bytes, static_cast<UInt32>(width), static_cast<UInt32>(height));
#endif
    }

    void TextureBlob::free() {
        if (pixels) {
#ifdef DODOE_PERF_ENABLED
            s_texture_blob_count.fetch_sub(1, std::memory_order_relaxed);
            s_texture_pixel_bytes.fetch_sub(m_tracked_pixel_bytes, std::memory_order_relaxed);
#endif
            if (m_pixels_owned_by_stb) {
                stbi_image_free(pixels);
            }
        }
        DynamicArray<UByte>{}.swap(m_owned_pixels);
        pixels = nullptr;
        width = 0;
        height = 0;
        channels = 0;
        is_hdr = false;
        m_pixels_owned_by_stb = false;
        m_tracked_pixel_bytes = 0;
    }

    void TextureBlob::RecordDecode() {
#ifdef DODOE_PERF_ENABLED
        s_texture_decode_count.fetch_add(1, std::memory_order_relaxed);
#endif
    }

    void TextureBlob::RecordMipGenerationBytes(const UInt64 mip_bytes) {
#ifdef DODOE_PERF_ENABLED
        s_texture_mip_generation_count.fetch_add(1, std::memory_order_relaxed);
        s_texture_mip_bytes_generated.fetch_add(mip_bytes, std::memory_order_relaxed);
#else
        (void)mip_bytes;
#endif
    }

    void TextureBlob::RecordCacheResult(const bool hit, const UInt64 bytes) {
#ifdef DODOE_PERF_ENABLED
        if (hit) {
            s_texture_cache_hits.fetch_add(1, std::memory_order_relaxed);
            s_texture_cache_bytes_read.fetch_add(bytes, std::memory_order_relaxed);
        } else {
            s_texture_cache_misses.fetch_add(1, std::memory_order_relaxed);
        }
#else
        (void)hit;
        (void)bytes;
#endif
    }

    void TextureBlob::RecordCacheWrite(const UInt64 bytes) {
#ifdef DODOE_PERF_ENABLED
        s_texture_cache_bytes_written.fetch_add(bytes, std::memory_order_relaxed);
#else
        (void)bytes;
#endif
    }

    void TextureBlob::RecordUploadBytes(const UInt64 bytes) {
#ifdef DODOE_PERF_ENABLED
        s_texture_upload_payload_bytes.fetch_add(bytes, std::memory_order_relaxed);
#else
        (void)bytes;
#endif
    }

#ifdef DODOE_PERF_ENABLED
    TextureBlob::MemoryStats TextureBlob::QueryMemoryStats() {
        MemoryStats stats;
        stats.blob_count = s_texture_blob_count.load(std::memory_order_relaxed);
        stats.pixel_bytes = s_texture_pixel_bytes.load(std::memory_order_relaxed);
        stats.peak_pixel_bytes = s_texture_pixel_peak.load(std::memory_order_relaxed);
        stats.max_width = s_texture_max_width.load(std::memory_order_relaxed);
        stats.max_height = s_texture_max_height.load(std::memory_order_relaxed);
        stats.decode_count = s_texture_decode_count.load(std::memory_order_relaxed);
        stats.mip_generation_count = s_texture_mip_generation_count.load(std::memory_order_relaxed);
        stats.mip_bytes_generated = s_texture_mip_bytes_generated.load(std::memory_order_relaxed);
        stats.cache_hits = s_texture_cache_hits.load(std::memory_order_relaxed);
        stats.cache_misses = s_texture_cache_misses.load(std::memory_order_relaxed);
        stats.cache_bytes_read = s_texture_cache_bytes_read.load(std::memory_order_relaxed);
        stats.cache_bytes_written = s_texture_cache_bytes_written.load(std::memory_order_relaxed);
        stats.upload_payload_bytes = s_texture_upload_payload_bytes.load(std::memory_order_relaxed);
        return stats;
    }
#endif

} // dodoe