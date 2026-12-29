// do@Redlive

#pragma once

#include "dopch.h"

#include "ui_interactive.h"
#include "ui_types.h"

namespace dodoe {

    struct ButtonPreset;
    class Texture2D;
    class UIImage;
    class UILabel;

    struct ButtonVisual {
        Texture2D* texture{nullptr};
        Rect uv_rect{0, 0, 1, 1};
        Color color{1, 1, 1, 1};
    };

    class DODOE_API UIButton : public UIInteractive {
    private:
        ButtonState m_state{ButtonState::Normal};
        UIImage* m_icon{nullptr};
        identifier m_preset_id{0};
        Bool m_has_state_colors{false};
        Bool m_toggle{false};
        Bool m_checked{false};
        Color m_background{0, 0, 0, 0};
        ButtonVisual m_visuals[4]{};

    public:
        void setPreset(identifier preset_id) { m_preset_id = preset_id; }
        void setLabel(const String& text);
        void setBackgroundColor(Color color) { m_background = color; }
        [[nodiscard]] Color getBackgroundColor() const { return m_background; }
        void setToggle(Bool enabled) { m_toggle = enabled; }
        [[nodiscard]] Bool isChecked() const { return m_checked; }
        void setChecked(Bool checked, Bool notify = true) {
            if (m_checked == checked) return;
            m_checked = checked;
            if (notify) emitEvent("onValueChanged", checked);
        }
        [[nodiscard]] UILabel* ensureLabel();
        [[nodiscard]] String getLabel() const;
        void setStateImage(ButtonState state, Texture2D* texture, Rect uv);
        void setStateColor(ButtonState state, Color color);
        void applyPreset(const ButtonPreset& preset);

    protected:
        [[nodiscard]] Vector2f measureSize(Vector2f requested, Vector2f parent) const override;
        void onCollectRenderData(class UIRenderBatch& batch) override;
        void onMouseEnter() override;
        void onMouseExit() override;
        void onMouseDown() override;
        void onMouseUp(Bool isInside) override;

    private:
        [[nodiscard]] UILabel* findLabel() const;
        void transitionTo(ButtonState state);
        void applyVisuals();
    };

} // namespace dodoe
