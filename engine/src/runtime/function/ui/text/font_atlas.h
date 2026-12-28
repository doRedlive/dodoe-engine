// do@Redlive
#pragma once

#include "font_asset.h"
#include "runtime/core/object/object_id.h"

namespace dodoe::ui_text {

    struct AtlasGlyph {
        Vector2f uv_min{}, uv_max{};
        Vector2f offset{}, size{}; // Physical pixels relative to the line origin.
        Size_t page{};
    };

    class FontAtlas {
        static constexpr int Edge = 1024;
        static constexpr int Padding = 2;
        static constexpr Size_t MaxPages = 8;

        struct Page {
            ObjectHandle texture;
            std::vector<UInt8> coverage;
            std::unordered_map<UInt64, AtlasGlyph> glyphs;
            int x{}, y{}, row_height{};
            UInt64 last_used{};
            bool dirty{};

            bool pack(Vector2i size, Vector2i& origin);
            void reset();
        };

        std::vector<Page> m_pages;
        UInt64 m_frame{1};
        std::optional<Size_t> allocate(Vector2i size, Vector2i& origin);

    public:
        void beginFrame() { ++m_frame; }
        [[nodiscard]] std::optional<AtlasGlyph> lookup(const Glyph& glyph, int pixels);
        void flush();
        [[nodiscard]] ObjectHandle texture(Size_t page) const { return m_pages[page].texture; }
    };
}
