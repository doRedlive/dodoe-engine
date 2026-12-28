// do@Redlive
#include "text_layout.h"

namespace dodoe::ui_text {

    namespace {
        // Decode Unicode scalar values independently of the editor's ImWchar width.
        unsigned nextCodepoint(const char*& it, const char* end) {
            const auto first = static_cast<unsigned char>(*it++);
            if (first < 0x80) return first;
            if (first < 0xc2 || first > 0xf4) return 0xfffd;
            const int count = first < 0xe0 ? 1 : first < 0xf0 ? 2 : 3;
            unsigned code = first & (0x3fu >> count);
            for (int i = 0; i < count; ++i) {
                if (it == end || (*it & 0xc0) != 0x80) return 0xfffd;
                code = (code << 6) | (*it++ & 0x3f);
            }
            if ((count == 2 && code < 0x800) || (count == 3 && code < 0x10000) ||
                (code >= 0xd800 && code <= 0xdfff) || code > 0x10ffff) return 0xfffd;
            return code;
        }
    }

    TextLayout::TextLayout(const String& text, const String& font_path, int font_size)
        : size(font_size) {
        if (text.empty()) return;
        FontAsset font(font_path);
        const char* it = text.data();
        const char* end = it + text.size();
        while (it < end) {
            const unsigned code = nextCodepoint(it, end);
            if (code == '\r') continue;
            if (code == '\n') {
                lines.emplace_back();
                continue;
            }
            auto glyph = font.resolve(code == '\t' ? ' ' : code, size);
            if (code == '\t') glyph.advance *= 4;
            if (code == '\t' || code == ' ') glyph.index = 0;
            auto& line = lines.back();
            line.width += glyph.advance;
            line.glyphs.push_back(std::move(glyph));
            width = std::max(width, line.width);
        }
    }

    float TextLayout::height(float spacing) const {
        return size * (1.0f + static_cast<float>(lines.size() - 1) * std::max(spacing, 0.1f));
    }

} // namespace dodoe::ui_text
