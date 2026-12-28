// do@Redlive

#include "ui_interactive.h"

namespace dodoe {

    void UIInteractive::onMouseEnter() {
        m_is_hovered = true;
        m_entered = true;
        emitEvent("onPointerEnter");
        if (on_hover_enter) on_hover_enter();
    }

    void UIInteractive::onMouseExit() {
        m_is_hovered = false;
        m_exited = true;
        emitEvent("onPointerExit");
        if (on_hover_leave) on_hover_leave();
    }

    void UIInteractive::onMouseDown() {
        m_is_pressed = true;
        emitEvent("onPointerDown");
        if (on_press_changed) on_press_changed(true);
    }

    void UIInteractive::onMouseUp(Bool isInside) {
        m_is_pressed = false;
        emitEvent("onPointerUp");
        if (on_press_changed) on_press_changed(false);
        if (isInside) {
            m_clicked = true;
            ++m_click_count;
            emitEvent("onClick");
            if (on_click) on_click();
        }
    }

    void UIInteractive::onScroll(Float delta) {
        if (on_scroll) on_scroll(delta);
    }

} // namespace dodoe
