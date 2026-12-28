// do@Redlive
#pragma once

#include "ui_element.h"

namespace dodoe {
    class UIManager;
    class Registry;

    struct UIEvent {
        String method;
        String source;
        std::optional<bool> value;
        std::weak_ptr<int> lifetime;
    };

    // The canvas owns the elements. Script handles can outlive a closed window.
    class DODOE_API UIWindow {
        friend class UIManager;
        UIElement* m_root{};
        std::weak_ptr<int> m_lifetime;
        String m_controller;
        Registry* m_scene{};
        bool m_claimed{};
        std::vector<UIEvent> m_pending;

    public:
        explicit UIWindow(UIElement& root) : m_root(&root), m_lifetime(root.lifetime()) {}
        [[nodiscard]] bool isValid() const { return !m_lifetime.expired(); }
        [[nodiscard]] UIElement* root() const { return isValid() ? m_root : nullptr; }
        [[nodiscard]] const String& controller() const { return m_controller; }
        [[nodiscard]] UIElement* find(const String& id) const;
        UIElement* createElement(const String& type, const String& id, const String& parentId);
        [[nodiscard]] std::vector<UIEvent> takeEvents() { return std::exchange(m_pending, {}); }
    };
}
