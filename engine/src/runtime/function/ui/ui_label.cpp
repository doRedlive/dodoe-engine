// do@Redlive

#include "ui_label.h"
#include "ui_render_batch.h"
#include "text/text_layout.h"
#include "text/font.h"
#include "runtime/resource/resource_manager.h"

namespace dodoe {

    const ui_text::TextLayout& UILabel::textLayout() const {
        if (!m_layout) {
            const Font* font = nullptr;
            if (m_font_asset.isValid() || !m_font_path.empty()) {
                auto& resources = ResourceManager::Self();
                if (resources.getAssetManager()) {
                    if (m_font_asset.isValid()) font = resources.loadSync<Font>(m_font_asset);
                    else font = resources.loadSyncByPath<Font>(FileID(m_font_path));
                }
            }
            if (font) m_layout = create_ref<ui_text::TextLayout>(m_text, *font, m_font_size);
            else m_layout = create_ref<ui_text::TextLayout>(m_text, m_font_path, m_font_size);
        }
        return *m_layout;
    }

    Vector2f UILabel::measureSize(Vector2f requested_size, Vector2f) const {
        if (m_text.empty()) return requested_size;
        const auto& layout = textLayout();
        return {requested_size.x > 0 ? requested_size.x : layout.width,
                requested_size.y > 0 ? requested_size.y : layout.height(m_line_spacing)};
    }

    void UILabel::onCollectRenderData(UIRenderBatch& batch) {
        if (!isVisible()) return;
        const auto& layout = textLayout();
        const Rect rect = getScreenRect();
        const auto anchor = static_cast<Int>(m_alignment);
        const Float line_height = static_cast<Float>(layout.size) * std::max(m_line_spacing, 0.1f);
        const auto color = getColor().to_rgba32();
        Float y = rect.pos.y + (rect.size.y - layout.height(m_line_spacing)) * (anchor / 3) * 0.5f;
        for (const auto& line : layout.lines) {
            Float x = rect.pos.x + (rect.size.x - line.width) * (anchor % 3) * 0.5f;
            for (const auto& glyph : line.glyphs) {
                if (glyph.index) batch.addGlyph(glyph, layout.size, {x, y}, color, getDepth());
                x += glyph.advance;
            }
            y += line_height;
        }
        UIElement::onCollectRenderData(batch);
    }

} // namespace dodoe
