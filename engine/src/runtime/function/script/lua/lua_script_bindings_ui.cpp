// do@Redlive

#include "lua_script_bindings.h"
#include "lua_resource_bindings.h"

#if defined(DODOE_LUA_ENABLED)

#include "runtime/core/context/system_context.h"
#include "runtime/core/project/project.h"
#include "runtime/function/render/pixel2d/sprite.h"
#include "runtime/function/ui/ui_button.h"
#include "runtime/function/ui/ui_image.h"
#include "runtime/function/ui/ui_element.h"
#include "runtime/function/ui/ui_label.h"
#include "runtime/function/ui/ui_manager.h"
#include "runtime/function/ui/ui_document.h"
#include "runtime/resource/resource_manager.h"
#include "runtime/function/ui/ui_panel.h"
#include "runtime/function/ui/ui_types.h"
#include "runtime/function/ui/ui_widget.h"

#include <algorithm>
#include <filesystem>
#include <sol/sol.hpp>

namespace dodoe {

    namespace {

        UIElement* FindUiElementById(const std::string& id) {
            UIManager* ui = GetUIManager();
            if (!ui) return nullptr;
            return ui->findElementById(String(id));
        }

        template <typename T>
        struct UiView {
            T* ptr;
            std::weak_ptr<int> lifetime;
            T* operator->() const {
                if (lifetime.expired()) throw sol::error("UI element has been removed");
                return ptr;
            }
        };

        template <typename T>
        sol::object MakeUiObject(sol::state_view lua, T* ptr) {
            if (!ptr) return sol::make_object(lua, sol::lua_nil);
            if constexpr (std::is_same_v<T, UIElement>) {
                if (auto* button = dynamic_cast<UIButton*>(ptr)) return MakeUiObject(lua, button);
                if (auto* image = dynamic_cast<UIImage*>(ptr)) return MakeUiObject(lua, image);
                if (auto* label = dynamic_cast<UILabel*>(ptr)) return MakeUiObject(lua, label);
                if (auto* panel = dynamic_cast<UIPanel*>(ptr)) return MakeUiObject(lua, panel);
            }
            return sol::make_object(lua, UiView<T>{ptr, ptr->lifetime()});
        }

        template <typename T>
        void BindElementMembers(sol::usertype<UiView<T>>& type) {
            type.set_function("isValid", [](UiView<T>& view) { return !view.lifetime.expired(); });
            if constexpr (std::is_base_of_v<UIInteractive, T>) {
                type["raycast_target"] = sol::property(
                    [](UiView<T>& view) { return view->isRaycastTarget(); },
                    [](UiView<T>& view, bool enabled) { view->setRaycastTarget(enabled); });
            }
            type["visible"] = sol::property(
                [](UiView<T>& element) -> bool { return element->isVisible(); },
                [](UiView<T>& element, bool visible) { element->setVisible(visible); });
            type["depth"] = sol::property(
                [](UiView<T>& element) -> float { return element->getDepth(); },
                [](UiView<T>& element, float depth) { element->setDepth(depth); });
            type["position"] = sol::property(
                [](UiView<T>& element) -> Vector2f { return element->getPosition(); },
                [](UiView<T>& element, const Vector2f& position) { element->setPosition(position); });
            type["size"] = sol::property(
                [](UiView<T>& element) -> Vector2f { return element->getSize(); },
                [](UiView<T>& element, const Vector2f& size) { element->setSize(size); });
            type["anchor_min"] = sol::property(
                [](UiView<T>& element) -> Vector2f { return element->getAnchorMin(); },
                [](UiView<T>& element, const Vector2f& anchor) {
                    element->setAnchor(anchor, element->getAnchorMax());
                });
            type["anchor_max"] = sol::property(
                [](UiView<T>& element) -> Vector2f { return element->getAnchorMax(); },
                [](UiView<T>& element, const Vector2f& anchor) {
                    element->setAnchor(element->getAnchorMin(), anchor);
                });
            type["pivot"] = sol::property(
                [](UiView<T>& element) -> Vector2f { return element->getPivot(); },
                [](UiView<T>& element, const Vector2f& pivot) { element->setPivot(pivot); });
            type.set_function("ensureLayout", [](UiView<T>& element) { element->ensureLayout(); });
            type.set_function("invalidateLayout", [](UiView<T>& element, sol::optional<bool> propagate) {
                element->invalidateLayout(propagate.value_or(true));
            });
            type.set_function("getScreenPosition", [](UiView<T>& element) -> Vector2f {
                return element->getScreenPosition();
            });
            type.set_function("getLayoutSize", [](UiView<T>& element) -> Vector2f {
                return element->getLayoutSize();
            });
            type.set_function("hitTest", [](UiView<T>& element, const Vector2f& local_position) -> bool {
                return element->hitTest(local_position);
            });
        }

    }

    bool LuaScriptBindings::bindWindow(const std::shared_ptr<UIWindow>& window, sol::object context) {
        if (!m_ui_subscriptions || m_ui_subscriptions->closing || !window || !window->isValid()) return false;
        sol::state_view lua(m_state);
        sol::table controller = lua.create_table();
        if (!window->controller().empty()) {
            sol::protected_function create = lua["dodoe"]["_createUIController"];
            auto result = create(std::string(window->controller()), window, context);
            if (!result.valid()) {
                sol::error error = result;
                DO_ERROR("UI controller '{}' failed: {}", window->controller(), error.what());
                if (auto* ui = GetUIManager()) ui->close(window);
                return false;
            }
            controller = result.get<sol::table>();
        } else if (context.get_type() == sol::type::table) {
            controller = context.as<sol::table>();
        }
        m_ui_subscriptions->windows.push_back({window, controller});
        return true;
    }

    void LuaScriptBindings::dispatchWindows(float dt, bool closing) {
        if (!m_ui_subscriptions) return;
        m_ui_subscriptions->closing = closing;
        auto& windows = m_ui_subscriptions->windows;
        // Callbacks may open other windows, close themselves, or remove a later target.
        // Copy the binding before entering Lua and defer new windows to the next tick.
        const auto count = windows.size();
        for (Size_t i = 0; i < count; ++i) {
            auto binding = windows[i];
            auto& window = binding.window;
            auto call = [&](const String& method, bool required, auto&&... args) {
                sol::object callback = binding.controller[std::string(method)];
                if (callback.get_type() != sol::type::function) {
                    if (required) DO_ERROR("Missing UI handler '{}' in '{}'", method, window->controller());
                    return;
                }
                auto result = callback.as<sol::protected_function>()(binding.controller, args...);
                if (!result.valid()) {
                    sol::error error = result;
                    DO_ERROR("UI handler '{}' failed: {}", method, error.what());
                }
            };
            if (!closing && window->isValid()) {
                for (const auto& event : window->takeEvents()) {
                    if (!window->isValid()) break;
                    if (event.lifetime.expired()) continue;
                    if (event.value) call(event.method, true, std::string(event.source), *event.value);
                    else call(event.method, true, std::string(event.source));
                }
                if (window->isValid() && window->root()->isVisible() && !window->controller().empty())
                    call("onUpdate", false, dt);
            }
            if (closing && window->isValid()) {
                if (auto* ui = GetUIManager()) ui->close(window);
            }
            if (closing || !window->isValid()) {
                if (!window->controller().empty()) call("onClose", false);
                windows[i].window.reset();
            }
        }
        std::erase_if(windows, [](const WindowBinding& binding) { return !binding.window; });
    }

    // Dispatch outside the input router so a handler can safely destroy its own layout.
    void LuaScriptBindings::dispatchButtonClicks() {
        if (!m_ui_subscriptions || m_ui_subscriptions->buttons.empty()) return;
        std::vector<UIButton*> pending;
        for (auto it = m_ui_subscriptions->buttons.begin(); it != m_ui_subscriptions->buttons.end();) {
            if (it->second.lifetime.expired()) {
                it = m_ui_subscriptions->buttons.erase(it);
                continue;
            }
            if (it->first->clickCount() != it->second.clicks) pending.push_back(it->first);
            ++it;
        }
        for (auto* button : pending) {
            for (;;) {
                auto it = m_ui_subscriptions->buttons.find(button);
                if (it == m_ui_subscriptions->buttons.end() || it->second.lifetime.expired() ||
                    it->second.clicks == button->clickCount()) break;
                ++it->second.clicks;
                auto handler = it->second.handler;
                sol::protected_function_result result = handler();
                if (!result.valid()) {
                    sol::error error = result;
                    DO_ERROR("Lua button click failed: {}", error.what());
                }
            }
        }
    }

    void LuaScriptBindings::registerUIBindings(sol::state_view lua, sol::table dodoe_api) {
        lua.new_enum<TextAnchor>("TextAnchor", {
            {"UpperLeft", TextAnchor::UpperLeft},
            {"UpperCenter", TextAnchor::UpperCenter},
            {"UpperRight", TextAnchor::UpperRight},
            {"MiddleLeft", TextAnchor::MiddleLeft},
            {"MiddleCenter", TextAnchor::MiddleCenter},
            {"MiddleRight", TextAnchor::MiddleRight},
            {"LowerLeft", TextAnchor::LowerLeft},
            {"LowerCenter", TextAnchor::LowerCenter},
            {"LowerRight", TextAnchor::LowerRight},
        });
        dodoe_api.set("TextAnchor", lua["TextAnchor"]);

        auto element_type = lua.new_usertype<UiView<UIElement>>("UIElement", sol::no_constructor);
        BindElementMembers(element_type);

        auto label_type = lua.new_usertype<UiView<UILabel>>("UILabel", sol::no_constructor);
        BindElementMembers(label_type);
        label_type["color"] = sol::property(
            [](UiView<UILabel>& label) -> Color { return label->getColor(); },
            [](UiView<UILabel>& label, const Color& color) { label->setColor(color); });
        label_type["alpha"] = sol::property(
            [](UiView<UILabel>& label) -> float { return label->getAlpha(); },
            [](UiView<UILabel>& label, float alpha) { label->setAlpha(alpha); });
        label_type["text"] = sol::property(
            [](UiView<UILabel>& label) -> std::string { return std::string(label->getText()); },
            [](UiView<UILabel>& label, const std::string& text) { label->setText(String(text)); });
        label_type["font_path"] = sol::property(
            [](UiView<UILabel>& label) { return std::string(label->getFontPath()); },
            [](UiView<UILabel>& label, const std::string& path) { label->setFontPath(String(path)); });
        label_type["font_size"] = sol::property(
            [](UiView<UILabel>& label) -> int { return label->getFontSize(); },
            [](UiView<UILabel>& label, int font_size) { label->setFontSize(font_size); });
        label_type.set_function("setTextAlignment", [](UiView<UILabel>& label, TextAnchor alignment) {
            label->setTextAlignment(alignment);
        });
        label_type.set_function("setLineSpacing", [](UiView<UILabel>& label, float spacing) {
            label->setLineSpacing(spacing);
        });

        auto panel_type = lua.new_usertype<UiView<UIPanel>>("UIPanel", sol::no_constructor);
        BindElementMembers(panel_type);
        panel_type["background_color"] = sol::property(
            [](UiView<UIPanel>& panel) -> Color { return panel->getBackgroundColor(); },
            [](UiView<UIPanel>& panel, const Color& color) { panel->setBackgroundColor(color); });
        panel_type["clip_children"] = sol::property(
            [](UiView<UIPanel>& panel) -> bool { return panel->isClipChildrenEnabled(); },
            [](UiView<UIPanel>& panel, bool clip) { panel->setClipChildren(clip); });

        using Image = UiView<UIImage>;
        auto image_type = lua.new_usertype<Image>("UIImage", sol::no_constructor);
        BindElementMembers(image_type);
        image_type["color"] = sol::property(
            [](Image& image) { return image->getColor(); },
            [](Image& image, const Color& color) { image->setColor(color); });
        image_type["alpha"] = sol::property(
            [](Image& image) { return image->getAlpha(); },
            [](Image& image, float alpha) { image->setAlpha(alpha); });
        image_type["texture"] = sol::property(
            [lua](Image& image) {
                const auto handle = image->getTexture();
                return handle.isValid() ? sol::make_object(lua, LuaResourceRef<Texture2D>{handle})
                                        : sol::make_object(lua, sol::lua_nil);
            },
            [](Image& image, sol::object value) {
                Texture2D* texture = nullptr;
                if (value.get_type() != sol::type::lua_nil) {
                    if (!value.is<LuaResourceRef<Texture2D>>()) throw sol::error("Expected Texture2D or nil");
                    texture = value.as<LuaResourceRef<Texture2D>>().get();
                    if (!texture) throw sol::error("Invalid Texture2D");
                }
                image->setTexture(texture);
                image->setUVRect({0, 0, 1, 1});
            });
        image_type.set_function("setSprite", [](Image& image, const LuaResourceRef<Sprite>& ref) {
            auto* sprite = ref.get();
            auto* texture = sprite ? sprite->getTexture().getAs<Texture2D>() : nullptr;
            if (!texture) return false;
            image->setTexture(texture);
            image->setUVRect({sprite->getUVMinX(), sprite->getUVMinY(),
                              sprite->getUVMaxX() - sprite->getUVMinX(),
                              sprite->getUVMaxY() - sprite->getUVMinY()});
            return true;
        });
        image_type["preserve_aspect"] = sol::property(
            [](Image& image) { return image->isPreserveAspect(); },
            [](Image& image, bool enabled) { image->setPreserveAspect(enabled); });
        image_type.set_function("setUVRect", [](Image& image, float x, float y, float w, float h) {
            image->setUVRect({x, y, w, h});
        });
        image_type.set_function("setFlipped", [](Image& image, bool x, bool y) { image->setFlipped(x, y); });
        image_type.set_function("setFill", [](Image& image, float amount, sol::optional<bool> vertical) {
            image->setFillMethod(vertical.value_or(false) ? FillMethod::Vertical : FillMethod::Horizontal,
                                 std::clamp(amount, 0.0f, 1.0f));
        });

        using Button = UiView<UIButton>;
        auto button_type = lua.new_usertype<Button>("UIButton", sol::no_constructor);
        BindElementMembers(button_type);
        button_type["label"] = sol::property(
            [](Button& button) { return std::string(button->getLabel()); },
            [](Button& button, const std::string& text) { button->setLabel(String(text)); });
        button_type.set_function("getLabel", [lua](Button& button) {
            return MakeUiObject(lua, button->ensureLabel());
        });
        button_type["interactable"] = sol::property(
            [](Button& button) { return button->isInteractable(); },
            [](Button& button, bool value) { button->setInteractable(value); });
        button_type["hovered"] = sol::property([](Button& button) { return button->isHovered(); });
        button_type["pressed"] = sol::property([](Button& button) { return button->isPressed(); });
        button_type.set_function("pollClicked", [](Button& button) { return button->pollClicked(); });
        button_type.set_function("onClick", [this](Button& button, sol::object handler) {
            if (!m_ui_subscriptions) throw sol::error("Bind a button inside a script lifecycle callback");
            if (button.lifetime.expired()) throw sol::error("UI element has been removed");
            if (handler.get_type() == sol::type::lua_nil) {
                m_ui_subscriptions->buttons.erase(button.ptr);
                return;
            }
            if (handler.get_type() != sol::type::function) throw sol::error("Expected a function or nil");
            m_ui_subscriptions->buttons.insert_or_assign(button.ptr, ButtonSubscription{
                button.lifetime, button->clickCount(), handler.as<sol::protected_function>()});
        });

        button_type["checked"] = sol::property(
            [](Button& button) { return button->isChecked(); },
            [](Button& button, bool checked) { button->setChecked(checked); });
        button_type["background_color"] = sol::property(
            [](Button& button) { return button->getBackgroundColor(); },
            [](Button& button, Color color) { button->setBackgroundColor(color); });

        using WindowRef = std::shared_ptr<UIWindow>;
        auto window_type = lua.new_usertype<UIWindow>("UIWindow", sol::no_constructor);
        window_type.set_function("isValid", &UIWindow::isValid);
        window_type.set_function("close", [](const WindowRef& window) {
            if (auto* ui = GetUIManager()) ui->close(window);
        });
        for (bool visible : {false, true}) {
            window_type.set_function(visible ? "show" : "hide", [visible](const WindowRef& window) {
                if (auto* ui = GetUIManager()) ui->setVisible(window, visible);
            });
        }
        window_type.set_function("getRoot", [lua](UIWindow& window) { return MakeUiObject(lua, window.root()); });
        window_type.set_function("createElement", [lua](UIWindow& window, const std::string& type,
                                                        const std::string& id, sol::optional<std::string> parent) {
            return MakeUiObject(lua, window.createElement(type, id, parent.value_or("")));
        });
        window_type.set_function("find", [lua](UIWindow& window, const std::string& id) {
            return MakeUiObject(lua, window.find(id));
        });
        auto bindFind = [&]<class T>(const char* name) {
            window_type.set_function(name, [lua](UIWindow& window, const std::string& id) {
                return MakeUiObject(lua, dynamic_cast<T*>(window.find(id)));
            });
        };
        bindFind.operator()<UIButton>("findButton");
        bindFind.operator()<UILabel>("findLabel");
        bindFind.operator()<UIImage>("findImage");
        bindFind.operator()<UIPanel>("findPanel");

        sol::table manager = lua.create_table();
        manager.set_function("open", [this, lua](sol::table, const std::string& path,
                                                 sol::optional<sol::table> context) -> sol::object {
            auto* ui = GetUIManager();
            if (!m_ui_subscriptions || m_ui_subscriptions->closing) throw sol::error("Open a UI window inside a script callback");
            if (!ui || !Project::ActiveProject() || !ResourceManager::Self().getAssetManager())
                return sol::make_object(lua, sol::lua_nil);
            const auto* asset = ResourceManager::Self().loadSyncByPath<UIDocument>(FileID(String(path)));
            if (!asset) {
                DO_ERROR("UI asset '{}' could not be loaded", path);
                return sol::make_object(lua, sol::lua_nil);
            }
            auto window = ui->open(asset->getDocument());
            auto value = context ? sol::make_object(lua, *context) : sol::make_object(lua, sol::lua_nil);
            if (!bindWindow(window, value)) return sol::make_object(lua, sol::lua_nil);
            return sol::make_object(lua, window);
        });
        manager.set_function("isPointerOverUI", [](sol::table) {
            auto* ui = GetUIManager();
            return ui && ui->getInputRouter() && ui->getInputRouter()->isPointerOverUI();
        });
        dodoe_api.set_function("getUIManager", [manager]() { return manager; });

        sol::table ui_api = lua.create_table();
        dodoe_api.set("UIDocument", ui_api);
        dodoe_api.set("UI", ui_api);

        ui_api.set_function("loadLayout", [](const std::string& path) -> bool {
            UIManager* ui = GetUIManager();
            if (!ui) return false;
            FsPath resolved(path);
            if (resolved.is_relative() && Project::ActiveProject()) {
                resolved = Project::AssetDirectory() / resolved;
            }
            return ui->loadLayout(resolved.lexically_normal().string());
        });
        ui_api.set_function("clearAll", []() {
            if (UIManager* ui = GetUIManager()) ui->clearAll();
        });
        ui_api.set_function("getRoot", [lua]() -> sol::object {
            UIManager* ui = GetUIManager();
            return MakeUiObject(sol::state_view(lua.lua_state()), ui ? ui->getRoot() : nullptr);
        });
        ui_api.set_function("find", [lua](const std::string& id) -> sol::object {
            return MakeUiObject(sol::state_view(lua.lua_state()), FindUiElementById(id));
        });
        ui_api.set_function("findLabel", [lua](const std::string& id) -> sol::object {
            UIElement* element = FindUiElementById(id);
            return MakeUiObject(sol::state_view(lua.lua_state()), dynamic_cast<UILabel*>(element));
        });
        ui_api.set_function("findButton", [lua](const std::string& id) {
            return MakeUiObject(lua, dynamic_cast<UIButton*>(FindUiElementById(id)));
        });
        ui_api.set_function("findImage", [lua](const std::string& id) {
            return MakeUiObject(lua, dynamic_cast<UIImage*>(FindUiElementById(id)));
        });
        ui_api.set_function("findPanel", [lua](const std::string& id) -> sol::object {
            UIElement* element = FindUiElementById(id);
            return MakeUiObject(sol::state_view(lua.lua_state()), dynamic_cast<UIPanel*>(element));
        });
        ui_api.set_function("createElement", [lua](const std::string& type,
                                                   const std::string& id,
                                                   sol::optional<std::string> parent_id) -> sol::object {
            UIManager* ui = GetUIManager();
            if (!ui) return sol::make_object(sol::state_view(lua.lua_state()), sol::lua_nil);
            if (!ui->getRoot() && parent_id.value_or("").empty())
                ui->setRoot(create_scope<UIPanel>());
            UIElement* element = ui->createElement(String(type), String(id), String(parent_id.value_or("")));
            return MakeUiObject(sol::state_view(lua.lua_state()), element);
        });
        ui_api.set_function("removeElement", [](const std::string& id) -> bool {
            UIManager* ui = GetUIManager();
            return ui ? ui->removeElement(String(id)) : false;
        });
        dodoe_api.set_function("findUIElement", [lua](const std::string& id) -> sol::object {
            return MakeUiObject(sol::state_view(lua.lua_state()), FindUiElementById(id));
        });
        dodoe_api.set_function("findUILabel", [lua](const std::string& id) -> sol::object {
            UIElement* element = FindUiElementById(id);
            return MakeUiObject(sol::state_view(lua.lua_state()), dynamic_cast<UILabel*>(element));
        });
    }

} // namespace dodoe

#endif
