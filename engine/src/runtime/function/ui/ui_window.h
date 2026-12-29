// do@Redlive
#pragma once

#include "dopch.h"

#include "ui_element.h"

namespace dodoe {

    class UIManager;
    class Registry;

    struct UIEvent {
        String method;
        String source;
        Optional<Bool> value;
        Weak<Int> lifetime;
    };

    // The canvas owns the elements. Script handles can outlive a closed window.
    class DODOE_API UIWindow {
        friend class UIManager;
        UIElement* m_root{};
        Weak<Int> m_lifetime;
        String m_controller;
        Registry* m_scene{};
        Bool m_claimed{};
        DynamicArray<UIEvent> m_pending;

    public:
        explicit UIWindow(UIElement& root) : m_root(&root), m_lifetime(root.lifetime()) {}
        [[nodiscard]] Bool isValid() const { return !m_lifetime.expired(); }
        [[nodiscard]] UIElement* root() const { return isValid() ? m_root : nullptr; }
        [[nodiscard]] const String& controller() const { return m_controller; }
        [[nodiscard]] UIElement* find(const String& id) const;
        UIElement* createElement(const String& type, const String& id, const String& parentId);
        [[nodiscard]] DynamicArray<UIEvent> takeEvents() { return std::exchange(m_pending, {}); }
    };

} // namespace dodoe
