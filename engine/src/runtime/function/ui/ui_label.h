// do@Redlive

#pragma once

#include "dopch.h"

#include "ui_widget.h"
#include "text/text_layout.h"
#include "runtime/core/object/object_id.h"

namespace dodoe {

    class DODOE_API UILabel : public UIWidget {
    private:
        mutable Ref<ui_text::TextLayout> m_layout;
        ObjectID m_font_asset{};
        String m_font_path{};
        String m_text{};
        Int m_font_size{16};
        TextAnchor m_alignment{TextAnchor::MiddleCenter};
        Float m_line_spacing{1};

    public:
        void setFontPath(const String& path) {
            if (m_font_path == path && !m_font_asset.isValid()) return;
            m_font_path = path;
            m_font_asset = {};
            m_layout.reset();
            invalidateLayout();
        }
        [[nodiscard]] const String& getFontPath() const { return m_font_path; }
        void setFontAsset(const ObjectID& asset_id) {
            if (m_font_asset == asset_id && m_font_path.empty()) return;
            m_font_asset = asset_id;
            m_font_path.clear();
            m_layout.reset();
            invalidateLayout();
        }
        [[nodiscard]] const ObjectID& getFontAsset() const { return m_font_asset; }
        void setText(const String& text) {
            if (m_text == text) return;
            m_text = text;
            m_layout.reset();
            invalidateLayout();
        }
        [[nodiscard]] const String& getText() const { return m_text; }
        void setFontSize(Int size) {
            size = std::clamp(size, 1, 256);
            if (m_font_size == size) return;
            m_font_size = size;
            m_layout.reset();
            invalidateLayout();
        }
        [[nodiscard]] Int getFontSize() const { return m_font_size; }
        void setTextAlignment(TextAnchor alignment) { m_alignment = alignment; }
        void setLineSpacing(Float spacing) {
            if (m_line_spacing == spacing) return;
            m_line_spacing = spacing;
            invalidateLayout();
        }

    protected:
        [[nodiscard]] Vector2f measureSize(Vector2f requested_size, Vector2f parent_size) const override;
        void onCollectRenderData(class UIRenderBatch& batch) override;

    private:
        [[nodiscard]] const ui_text::TextLayout& textLayout() const;
    };

} // namespace dodoe
