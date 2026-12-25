// do@Redlive

#include "ui_stack_layout.h"

namespace dodoe {

    void UIStackLayout::onLayout() {
        const auto& children = getChildren();
        if (children.empty()) return;

        const Vector2f layout_size = getLayoutSize();
        const Thickness& padding = getPadding();
        const Float inner_width = std::max(layout_size.x - padding.left - padding.right, 0.0f);
        const Float inner_height = std::max(layout_size.y - padding.top - padding.bottom, 0.0f);

        Float offset = 0;
        for (auto& child : children) {
            if (!child->isVisible()) continue;

            const Rect child_rect = child->getScreenRect();
            const Vector2f child_size = child_rect.size;

            if (m_direction == LayoutDirection::Vertical) {
                Float x = 0.0f;
                switch (m_child_alignment) {
                case Alignment::Center:
                    x = (inner_width - child_size.x) * 0.5f;
                    break;
                case Alignment::End:
                    x = inner_width - child_size.x;
                    break;
                case Alignment::Stretch:
                    if (inner_width > 0.0f) child->applyLayoutSize({inner_width, child_size.y});
                    break;
                case Alignment::Start:
                default:
                    break;
                }
                child->applyLayoutPosition({x, offset});
                offset += child_size.y + m_spacing;
            } else {
                Float y = 0.0f;
                switch (m_child_alignment) {
                case Alignment::Center:
                    y = (inner_height - child_size.y) * 0.5f;
                    break;
                case Alignment::End:
                    y = inner_height - child_size.y;
                    break;
                case Alignment::Stretch:
                    if (inner_height > 0.0f) child->applyLayoutSize({child_size.x, inner_height});
                    break;
                case Alignment::Start:
                default:
                    break;
                }
                child->applyLayoutPosition({offset, y});
                offset += child_size.x + m_spacing;
            }
        }
    }

} // namespace dodoe
