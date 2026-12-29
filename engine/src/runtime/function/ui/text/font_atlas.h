// do@Redlive
#pragma once

#include "dopch.h"

#include "font_resolver.h"
#include "runtime/core/object/object_id.h"

namespace dodoe::ui_text {

    struct AtlasGlyph {
        Vector2f uv_min{}, uv_max{};
        Vector2f offset{}, size{}; // Physical pixels relative to the line origin.
        Size_t page{};
    };

    class FontAtlas {
        inline static constexpr Int kEdge = 1024;
        inline static constexpr Int kPadding = 2;
        inline static constexpr Size_t kMaxPages = 8;

        struct Page {
            ObjectHandle texture;
            DynamicArray<UInt8> coverage;
            UnorderedMap<UInt64, AtlasGlyph> glyphs;
            Int x{}, y{}, row_height{};
            UInt64 last_used{};
            Bool dirty{};

            Bool pack(Vector2i size, Vector2i& origin);
            void reset();
        };

        DynamicArray<Page> m_pages;
        UInt64 m_frame{1};

    public:
        void beginFrame() { ++m_frame; }
        [[nodiscard]] Optional<AtlasGlyph> lookup(const Glyph& glyph, Int pixels);
        void flush();
        [[nodiscard]] ObjectHandle texture(Size_t page) const { return m_pages[page].texture; }

    private:
        Optional<Size_t> allocate(Vector2i size, Vector2i& origin);
    };

} // namespace dodoe::ui_text
