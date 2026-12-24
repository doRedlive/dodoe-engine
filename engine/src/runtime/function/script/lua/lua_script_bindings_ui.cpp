// do@Redlive

#include "lua_script_bindings.h"

#if defined(DODOE_LUA_ENABLED)

#include "runtime/core/context/system_context.h"
#include "runtime/core/project/project.h"
#include "runtime/function/ui/ui_element.h"
#include "runtime/function/ui/ui_label.h"
#include "runtime/function/ui/ui_manager.h"
#include "runtime/function/ui/ui_panel.h"
#include "runtime/function/ui/ui_types.h"
#include "runtime/function/ui/ui_widget.h"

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
        sol::object MakeUiObject(sol::state_view lua, T* ptr) {
            if (!ptr) return sol::make_object(lua, sol::lua_nil);
            return sol::make_object(lua, ptr);
        }

        template <typename T>
        void BindElementMembers(sol::usertype<T>& type) {
            type["visible"] = sol::property(
                [](T& element) -> bool { return element.isVisible(); },
                [](T& element, bool visible) { element.setVisible(visible); });
            type["depth"] = sol::property(
                [](T& element) -> float { return element.getDepth(); },
                [](T& element, float depth) { element.setDepth(depth); });
            type["position"] = sol::property(
                [](T& element) -> Vector2f { return element.getPosition(); },
                [](T& element, const Vector2f& position) { element.setPosition(position); });
            type["size"] = sol::property(
                [](T& element) -> Vector2f { return element.getSize(); },
                [](T& element, const Vector2f& size) { element.setSize(size); });
            type["anchor_min"] = sol::property(
                [](T& element) -> Vector2f { return element.getAnchorMin(); },
                [](T& element, const Vector2f& anchor) {
                    element.setAnchor(anchor, element.getAnchorMax());
                });
            type["anchor_max"] = sol::property(
                [](T& element) -> Vector2f { return element.getAnchorMax(); },
                [](T& element, const Vector2f& anchor) {
                    element.setAnchor(element.getAnchorMin(), anchor);
                });
            type["pivot"] = sol::property(
                [](T& element) -> Vector2f { return element.getPivot(); },
                [](T& element, const Vector2f& pivot) { element.setPivot(pivot); });
            type.set_function("ensureLayout", [](T& element) { element.ensureLayout(); });
            type.set_function("invalidateLayout", [](T& element, sol::optional<bool> propagate) {
                element.invalidateLayout(propagate.value_or(true));
            });
            type.set_function("getScreenPosition", [](T& element) -> Vector2f {
                return element.getScreenPosition();
            });
            type.set_function("getLayoutSize", [](T& element) -> Vector2f {
                return element.getLayoutSize();
            });
            type.set_function("hitTest", [](T& element, const Vector2f& local_position) -> bool {
                return element.hitTest(local_position);
            });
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

        auto element_type = lua.new_usertype<UIElement>("UIElement", sol::no_constructor);
        BindElementMembers(element_type);

        auto label_type = lua.new_usertype<UILabel>("UILabel", sol::no_constructor);
        BindElementMembers(label_type);
        label_type["color"] = sol::property(
            [](UILabel& label) -> Color { return label.getColor(); },
            [](UILabel& label, const Color& color) { label.setColor(color); });
        label_type["alpha"] = sol::property(
            [](UILabel& label) -> float { return label.getAlpha(); },
            [](UILabel& label, float alpha) { label.setAlpha(alpha); });
        label_type["text"] = sol::property(
            [](UILabel& label) -> std::string { return std::string(label.getText()); },
            [](UILabel& label, const std::string& text) { label.setText(String(text)); });
        label_type["font_size"] = sol::property(
            [](UILabel& label) -> int { return label.getFontSize(); },
            [](UILabel& label, int font_size) { label.setFontSize(font_size); });
        label_type.set_function("setTextAlignment", [](UILabel& label, TextAnchor alignment) {
            label.setTextAlignment(alignment);
        });
        label_type.set_function("setLineSpacing", [](UILabel& label, float spacing) {
            label.setLineSpacing(spacing);
        });

        auto panel_type = lua.new_usertype<UIPanel>("UIPanel", sol::no_constructor);
        BindElementMembers(panel_type);
        panel_type["background_color"] = sol::property(
            [](UIPanel& panel) -> Color { return panel.getBackgroundColor(); },
            [](UIPanel& panel, const Color& color) { panel.setBackgroundColor(color); });
        panel_type["clip_children"] = sol::property(
            [](UIPanel& panel) -> bool { return panel.isClipChildrenEnabled(); },
            [](UIPanel& panel, bool clip) { panel.setClipChildren(clip); });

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
        ui_api.set_function("findPanel", [lua](const std::string& id) -> sol::object {
            UIElement* element = FindUiElementById(id);
            return MakeUiObject(sol::state_view(lua.lua_state()), dynamic_cast<UIPanel*>(element));
        });
        ui_api.set_function("createElement", [lua](const std::string& type,
                                                   const std::string& id,
                                                   sol::optional<std::string> parent_id) -> sol::object {
            UIManager* ui = GetUIManager();
            if (!ui) return sol::make_object(sol::state_view(lua.lua_state()), sol::lua_nil);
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
