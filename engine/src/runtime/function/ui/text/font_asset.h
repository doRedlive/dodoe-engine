// do@Redlive
#pragma once

#include "dopch.h"

namespace dodoe::ui_text {

    class FontFace;

    struct GlyphBitmap {
        Vector2i offset{}, size{};
        std::vector<UInt8> coverage;
    };

    struct Glyph {
        std::shared_ptr<const FontFace> face;
        UInt32 index{};
        float advance{}; // Logical units at the requested font size.

        [[nodiscard]] UInt64 cacheKey(int pixels) const;
        [[nodiscard]] GlyphBitmap rasterize(int pixels) const;
    };

    // Resolve font files lazily. A label using the bundled face never needs to open a system font.
    class FontAsset {
        std::vector<FsPath> m_paths;
        std::vector<std::shared_ptr<const FontFace>> m_faces;
        Size_t m_loaded{};
        std::optional<Glyph> find(unsigned codepoint, int size);

    public:
        explicit FontAsset(const String& project_path);
        [[nodiscard]] Glyph resolve(unsigned codepoint, int size);
    };
}
