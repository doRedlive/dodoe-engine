// do@Redlive
#pragma once

#include "font_asset.h"

namespace dodoe::ui_text {

    struct TextLayout {
        struct Line {
            float width{};
            std::vector<Glyph> glyphs;
        };
        std::vector<Line> lines{1};
        float width{};
        int size{};

        TextLayout(const String& text, const String& font_path, int font_size);
        [[nodiscard]] float height(float spacing) const;
    };
}
