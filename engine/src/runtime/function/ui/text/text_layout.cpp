// do@Redlive
#include "text_layout.h"

#include "runtime/function/ui/text/font.h"

namespace dodoe::ui_text {

    namespace {
        UInt32 NextCodepoint(const char*& it, const char* end) {
            const auto first = static_cast<UInt8>(*it++);
            if (first < 0x80) return first;
            if (first < 0xc2 || first > 0xf4) return 0xfffd;
            const Int count = first < 0xe0 ? 1 : first < 0xf0 ? 2 : 3;
            UInt32 code = first & (0x3fu >> count);
            for (Int i = 0; i < count; ++i) {
                if (it == end || (*it & 0xc0) != 0x80) return 0xfffd;
                code = (code << 6) | static_cast<UInt32>(*it++ & 0x3f);
            }
            if ((count == 2 && code < 0x800) || (count == 3 && code < 0x10000) ||
                (code >= 0xd800 && code <= 0xdfff) || code > 0x10ffff) return 0xfffd;
            return code;
        }

        void FillLines(TextLayout& layout, const String& text, FontResolver& resolver) {
            if (text.empty()) return;
            const char* it = text.data();
            const char* end = it + text.size();
            while (it < end) {
                const UInt32 code = NextCodepoint(it, end);
                if (code == '\r') continue;
                if (code == '\n') {
                    layout.lines.emplace_back();
                    continue;
                }
                auto glyph = resolver.resolve(code == '\t' ? ' ' : code, layout.size);
                if (code == '\t') glyph.advance *= 4;
                if (code == '\t' || code == ' ') glyph.index = 0;
                auto& line = layout.lines.back();
                line.width += glyph.advance;
                line.glyphs.push_back(std::move(glyph));
                layout.width = std::max(layout.width, line.width);
            }
        }
    }

    TextLayout::TextLayout(const String& text, const String& font_path, Int font_size)
        : size(font_size) {
        FontResolver font(font_path);
        FillLines(*this, text, font);
    }

    TextLayout::TextLayout(const String& text, const Font& font, Int font_size)
        : size(font_size) {
        FontResolver resolver(font);
        FillLines(*this, text, resolver);
    }

    Float TextLayout::height(Float spacing) const {
        return static_cast<Float>(size) *
               (1.0f + static_cast<Float>(lines.size() - 1) * std::max(spacing, 0.1f));
    }

} // namespace dodoe::ui_text
