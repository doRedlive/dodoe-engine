// do@Redlive

#include "ui_button.h"
#include "ui_image.h"
#include "ui_label.h"
#include "ui_render_batch.h"
#include "ui_preset_manager.h"

namespace dodoe {

    UILabel* UIButton::findLabel() const {
        for (const auto& child : getChildren())
            if (auto* label = dynamic_cast<UILabel*>(child.get())) return label;
        return nullptr;
    }

    UILabel* UIButton::ensureLabel() {
        if (auto* label = findLabel()) return label;
        auto child = create_scope<UILabel>();
        child->setAnchor({0, 0}, {1, 1});
        child->setDepth(getDepth());
        auto* label = child.get();
        addChild(std::move(child));
        applyVisuals();
        return label;
    }

    Vector2f UIButton::measureSize(Vector2f requested, Vector2f parent) const {
        const UIElement* label = findLabel();
        if (!label) return requested;
        const auto& padding = getPadding();
        const auto text = label->measureSize({0, 0}, parent);
        return {requested.x > 0 ? requested.x : text.x + padding.left + padding.right,
                requested.y > 0 ? requested.y : text.y + padding.top + padding.bottom};
    }

    String UIButton::getLabel() const {
        auto* label = findLabel();
        return label ? label->getText() : String();
    }

    void UIButton::setLabel(const String& text) {
        ensureLabel()->setText(text);
    }

    void UIButton::setStateImage(ButtonState state, Texture2D* texture, Rect uv) {
        auto& vis = m_visuals[static_cast<Size_t>(state)];
        vis.texture = texture;
        vis.uv_rect = uv;
    }

    void UIButton::setStateColor(ButtonState state, Color color) {
        m_has_state_colors = true;
        auto& vis = m_visuals[static_cast<Size_t>(state)];
        vis.color = color;
        if (state == m_state) applyVisuals();
    }

    void UIButton::applyPreset(const ButtonPreset& preset) {
        setStateImage(ButtonState::Normal, preset.normal_texture, {0, 0, 1, 1});
        setStateColor(ButtonState::Normal, preset.normal_color);
        setStateImage(ButtonState::Hovered, preset.hovered_texture, {0, 0, 1, 1});
        setStateColor(ButtonState::Hovered, preset.hovered_color);
        setStateImage(ButtonState::Pressed, preset.pressed_texture, {0, 0, 1, 1});
        setStateColor(ButtonState::Pressed, preset.pressed_color);
        m_preset_id = preset.id;

        applyVisuals();
    }

    void UIButton::onCollectRenderData(UIRenderBatch& batch) {
        if (!isVisible()) return;
        if (m_background.a > 0) {
            auto color = m_background;
            if (!isInteractable()) color.a *= 0.45f;
            else if (isPressed()) color.a *= 0.7f;
            else if (isHovered() || m_checked) {
                color.r += (1 - color.r) * 0.2f;
                color.g += (1 - color.g) * 0.2f;
                color.b += (1 - color.b) * 0.2f;
            }
            UISceneInfo quad;
            const auto rect = getScreenRect();
            quad.setPosition(rect.pos);
            quad.setSize(rect.size);
            quad.setUV({0, 0}, {1, 1});
            quad.setDepth(getDepth());
            quad.setColor(color.to_rgba32());
            batch.addQuad(std::move(quad));
        }
        UIElement::onCollectRenderData(batch);
    }

    void UIButton::applyVisuals() {
        auto& vis = m_visuals[static_cast<Size_t>(m_state)];
        if (m_icon) {
            m_icon->setTexture(vis.texture);
            m_icon->setUVRect(vis.uv_rect);
            m_icon->setColor(vis.color);
        }
        if (m_has_state_colors) {
            if (auto* label = findLabel()) label->setColor(vis.color);
        }
    }

    void UIButton::transitionTo(ButtonState state) {
        if (m_state == state) return;
        m_state = state;
        applyVisuals();
    }

    void UIButton::onMouseEnter() {
        UIInteractive::onMouseEnter();
        transitionTo(ButtonState::Hovered);
    }

    void UIButton::onMouseExit() {
        UIInteractive::onMouseExit();
        transitionTo(ButtonState::Normal);
    }

    void UIButton::onMouseDown() {
        UIInteractive::onMouseDown();
        transitionTo(ButtonState::Pressed);
    }

    void UIButton::onMouseUp(Bool isInside) {
        if (isInside && m_toggle) setChecked(!m_checked);
        UIInteractive::onMouseUp(isInside);
        transitionTo(isInside ? ButtonState::Hovered : ButtonState::Normal);
    }

} // namespace dodoe
