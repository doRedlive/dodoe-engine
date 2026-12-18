// do@Redlive

#pragma once

#include "dopch.h"

#include "runtime/core/math/math.h"

#include <cstring>

namespace dodoe::mipgen {

    inline Float SrgbToLinearChannel(Float c) {
        return c <= 0.04045f ? c / 12.92f : Math::Pow((c + 0.055f) / 1.055f, 2.4f);
    }

    inline Float LinearToSrgbChannel(Float c) {
        c = Math::Max(c, 0.0f);
        return c <= 0.0031308f ? c * 12.92f : 1.055f * Math::Pow(c, 1.0f / 2.4f) - 0.055f;
    }

    inline void DecodeToLinearRgba(const UByte* src, bool is_hdr, Size_t pixel_count, DynamicArray<Float>& out_rgba) {
        out_rgba.resize(pixel_count * 4u);
        if (is_hdr) {
            const Float* floats = reinterpret_cast<const Float*>(src);
            for (Size_t i = 0; i < pixel_count * 4u; ++i) {
                out_rgba[i] = floats[i];
            }
            return;
        }
        for (Size_t i = 0; i < pixel_count; ++i) {
            out_rgba[i * 4u + 0u] = SrgbToLinearChannel(static_cast<Float>(src[i * 4u + 0u]) / 255.0f);
            out_rgba[i * 4u + 1u] = SrgbToLinearChannel(static_cast<Float>(src[i * 4u + 1u]) / 255.0f);
            out_rgba[i * 4u + 2u] = SrgbToLinearChannel(static_cast<Float>(src[i * 4u + 2u]) / 255.0f);
            out_rgba[i * 4u + 3u] = static_cast<Float>(src[i * 4u + 3u]) / 255.0f;
        }
    }

    inline void BuildMipChain(const UByte* base_pixels, bool is_hdr,
                              UInt32 width, UInt32 height,
                              DynamicArray<DynamicArray<UByte>>& out_mips,
                              UInt32& out_mip_count) {
        out_mips.clear();
        out_mip_count = 1;
        if (!base_pixels || width == 0 || height == 0) {
            return;
        }
        UInt32 mip_width = width;
        UInt32 mip_height = height;
        UInt32 mip_count = 1;
        while ((mip_width > 1u || mip_height > 1u)) {
            mip_width = Math::Max(mip_width / 2u, 1u);
            mip_height = Math::Max(mip_height / 2u, 1u);
            ++mip_count;
        }
        out_mip_count = mip_count;
        if (mip_count <= 1u) {
            return;
        }

        DynamicArray<Float> source_rgba{};
        DecodeToLinearRgba(base_pixels, is_hdr, static_cast<Size_t>(width) * height, source_rgba);
        DynamicArray<Float> target_rgba{};

        UInt32 src_width = width;
        UInt32 src_height = height;
        while (src_width > 1u || src_height > 1u) {
            const UInt32 dst_width = Math::Max(src_width / 2u, 1u);
            const UInt32 dst_height = Math::Max(src_height / 2u, 1u);
            target_rgba.resize(static_cast<Size_t>(dst_width) * dst_height * 4u);
            for (UInt32 y = 0; y < dst_height; ++y) {
                const UInt64 y_begin_numerator = static_cast<UInt64>(y) * src_height;
                const UInt64 y_end_numerator = static_cast<UInt64>(y + 1u) * src_height;
                const Float y_begin = static_cast<Float>(y_begin_numerator) / static_cast<Float>(dst_height);
                const Float y_end = static_cast<Float>(y_end_numerator) / static_cast<Float>(dst_height);
                const UInt32 src_y_begin = static_cast<UInt32>(y_begin_numerator / dst_height);
                const UInt32 src_y_end = Math::Min(static_cast<UInt32>((y_end_numerator + dst_height - 1u) / dst_height), src_height);
                for (UInt32 x = 0; x < dst_width; ++x) {
                    const UInt64 x_begin_numerator = static_cast<UInt64>(x) * src_width;
                    const UInt64 x_end_numerator = static_cast<UInt64>(x + 1u) * src_width;
                    const Float x_begin = static_cast<Float>(x_begin_numerator) / static_cast<Float>(dst_width);
                    const Float x_end = static_cast<Float>(x_end_numerator) / static_cast<Float>(dst_width);
                    const UInt32 src_x_begin = static_cast<UInt32>(x_begin_numerator / dst_width);
                    const UInt32 src_x_end = Math::Min(static_cast<UInt32>((x_end_numerator + dst_width - 1u) / dst_width), src_width);
                    Float accum[4]{};
                    Float total_weight = 0.0f;
                    for (UInt32 src_y = src_y_begin; src_y < src_y_end; ++src_y) {
                        const Float weight_y = Math::Max(0.0f,
                            Math::Min(y_end, static_cast<Float>(src_y + 1u)) - Math::Max(y_begin, static_cast<Float>(src_y)));
                        for (UInt32 src_x = src_x_begin; src_x < src_x_end; ++src_x) {
                            const Float weight_x = Math::Max(0.0f,
                                Math::Min(x_end, static_cast<Float>(src_x + 1u)) - Math::Max(x_begin, static_cast<Float>(src_x)));
                            const Float weight = weight_x * weight_y;
                            const Size_t src_index = (static_cast<Size_t>(src_y) * src_width + src_x) * 4u;
                            for (UInt32 c = 0; c < 4u; ++c) {
                                accum[c] += source_rgba[src_index + c] * weight;
                            }
                            total_weight += weight;
                        }
                    }
                    const Size_t dst_index = (static_cast<Size_t>(y) * dst_width + x) * 4u;
                    if (total_weight > 0.0f) {
                        for (UInt32 c = 0; c < 4u; ++c) {
                            target_rgba[dst_index + c] = accum[c] / total_weight;
                        }
                    }
                }
            }

            const Size_t bytes_per_pixel = is_hdr ? sizeof(Float) * 4u : 4u;
            DynamicArray<UByte> mip_bytes(static_cast<Size_t>(dst_width) * dst_height * bytes_per_pixel);
            for (Size_t i = 0; i < static_cast<Size_t>(dst_width) * dst_height; ++i) {
                if (is_hdr) {
                    Float value[4] = {
                        target_rgba[i * 4u + 0u], target_rgba[i * 4u + 1u],
                        target_rgba[i * 4u + 2u], target_rgba[i * 4u + 3u]};
                    std::memcpy(&mip_bytes[i * bytes_per_pixel], value, sizeof(Float) * 4u);
                } else {
                    mip_bytes[i * 4u + 0u] = static_cast<UByte>(Math::Clamp(
                        LinearToSrgbChannel(target_rgba[i * 4u + 0u]) * 255.0f + 0.5f, 0.0f, 255.0f));
                    mip_bytes[i * 4u + 1u] = static_cast<UByte>(Math::Clamp(
                        LinearToSrgbChannel(target_rgba[i * 4u + 1u]) * 255.0f + 0.5f, 0.0f, 255.0f));
                    mip_bytes[i * 4u + 2u] = static_cast<UByte>(Math::Clamp(
                        LinearToSrgbChannel(target_rgba[i * 4u + 2u]) * 255.0f + 0.5f, 0.0f, 255.0f));
                    mip_bytes[i * 4u + 3u] = static_cast<UByte>(Math::Clamp(
                        target_rgba[i * 4u + 3u] * 255.0f + 0.5f, 0.0f, 255.0f));
                }
            }
            out_mips.push_back(std::move(mip_bytes));

            source_rgba = std::move(target_rgba);
            target_rgba.clear();
            src_width = dst_width;
            src_height = dst_height;
        }
    }

} // namespace dodoe::mipgen
