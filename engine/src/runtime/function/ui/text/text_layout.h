// do@Redlive
#pragma once

#include "dopch.h"

#include "font_resolver.h"

namespace dodoe::ui_text {

    struct TextLayout {
        struct Line {
            Float width{};
            DynamicArray<Glyph> glyphs;
        };
        DynamicArray<Line> lines{1};
        Float width{};
        Int size{};

        TextLayout(const String& text, const String& font_path, Int font_size);
        TextLayout(const String& text, const Font& font, Int font_size);
        [[nodiscard]] Float height(Float spacing) const;
    };

} // namespace dodoe::ui_text
