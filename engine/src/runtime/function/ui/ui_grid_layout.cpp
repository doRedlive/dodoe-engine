// do@Redlive

#include "ui_grid_layout.h"

namespace dodoe {

    void UIGridLayout::onLayout() {
        const auto& children = getChildren();
        if (children.empty() || m_columns <= 0) return;

        Int col = 0;
        Int row = 0;

        for (auto& child : children) {
            if (!child->isVisible()) continue;

            const Float x = static_cast<Float>(col) * (m_cell_size.x + m_spacing.x);
            const Float y = static_cast<Float>(row) * (m_cell_size.y + m_spacing.y);
            child->applyLayoutSize(m_cell_size);
            child->applyLayoutPosition({x, y});

            ++col;
            if (col >= m_columns) {
                col = 0;
                ++row;
            }
        }
    }

} // namespace dodoe
