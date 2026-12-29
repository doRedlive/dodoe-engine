// do@Redlive

#pragma once

#include "dopch.h"

#include "ui_element.h"
#include "ui_interactive.h"

namespace dodoe {

    class DODOE_API UIInputRouter {
    private:
        UIElement* m_root{nullptr};
        UIInteractive* m_hovered{nullptr};
        UIInteractive* m_pressed{nullptr};
        Vector2f m_last_mouse_pos{0, 0};

    public:
        void setRoot(UIElement* root);
        void forgetSubtree(UIElement* root);
        [[nodiscard]] Bool isPointerOverUI() const { return m_hovered || m_pressed; }

        [[nodiscard]] Bool processMouseMove(Vector2f screen_pos);
        [[nodiscard]] Bool processMouseDown(Vector2f screen_pos);
        [[nodiscard]] Bool processMouseUp(Vector2f screen_pos);
        [[nodiscard]] Bool processScroll(Vector2f screen_pos, Float delta);

    private:
        [[nodiscard]] UIInteractive* hitTest(UIElement* element, Vector2f screen_pos) const;
    };

} // namespace dodoe
