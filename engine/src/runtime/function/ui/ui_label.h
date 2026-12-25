// do@Redlive

#pragma once

#include "dopch.h"

#include "ui_widget.h"

namespace dodoe {

    class UILabel : public UIWidget {
    private:
        String m_text{};
        Int m_font_size{16};
        TextAnchor m_alignment{TextAnchor::MiddleCenter};
        Float m_line_spacing{1};

    public:
        void setText(const String& text) {
            if (m_text == text) return;
            m_text = text;
            invalidateLayout();
        }
        [[nodiscard]] const String& getText() const { return m_text; }
        void setFontSize(Int size) {
            if (m_font_size == size) return;
            m_font_size = size;
            invalidateLayout();
        }
        [[nodiscard]] Int getFontSize() const { return m_font_size; }
        void setTextAlignment(TextAnchor alignment) { m_alignment = alignment; }
        void setLineSpacing(Float spacing) {
            if (m_line_spacing == spacing) return;
            m_line_spacing = spacing;
            invalidateLayout();
        }

    private:
        [[nodiscard]] static const char* getGlyphPattern(UInt8 character);

    protected:
        [[nodiscard]] Vector2f measureSize(Vector2f requested_size, Vector2f parent_size) const override;
        void onCollectRenderData(class UIRenderBatch& batch) override;
    };

} // namespace dodoe
