// do@Redlive

#pragma once

#include "dopch.h"

#include "ui_element.h"
#include "ui_window.h"
#include "ui_input_router.h"
#include "ui_render_batch.h"
#include "ui_preset_manager.h"

namespace dodoe {

    class WindowManager;
    class UIDocument;
    struct InputRawState;

    struct UIManagerCreateInfo {
        WindowManager* window_manager{nullptr};
    };

    class DODOE_API UIManager : public Managed<UIManager, UIManagerCreateInfo> {
    private:
        friend class Managed<UIManager, UIManagerCreateInfo>;

        WindowManager* m_window_manager{nullptr};
        UIElement m_canvas;
        std::vector<std::shared_ptr<UIWindow>> m_windows;
        std::shared_ptr<UIWindow> attach(Scope<UIElement> root);
        Scope<UIInputRouter> m_input_router{nullptr};
        Scope<UIRenderBatch> m_render_batch{nullptr};
        Scope<UIPresetManager> m_preset_manager{nullptr};
        Bool m_pixel_perfect{true};

        void syncCanvas();

    public:
        Bool initialize(const UIManagerCreateInfo& info);
        void shutdown();

        void setPixelPerfect(Bool enabled) { m_pixel_perfect = enabled; }
        [[nodiscard]] Bool isPixelPerfect() const { return m_pixel_perfect; }

        void update(Float deltaTime);
        Bool processInput(const InputRawState& input);

        void setRoot(Scope<UIElement> root);
        [[nodiscard]] UIElement* getRoot() const {
            return m_windows.empty() ? nullptr : m_windows.back()->root();
        }
        std::shared_ptr<UIWindow> open(const Json& document, Registry* scene = nullptr);
        std::vector<std::shared_ptr<UIWindow>> claimControllers(Registry& scene);
        void closeScene(Registry& scene);
        void close(const std::shared_ptr<UIWindow>& window);
        void setVisible(const std::shared_ptr<UIWindow>& window, bool visible);
        [[nodiscard]] UIInputRouter* getInputRouter() const { return m_input_router.get(); }
        [[nodiscard]] UIPresetManager* getPresetManager() const { return m_preset_manager.get(); }

        Bool loadLayout(const String& filePath);
        Bool loadDocument(const UIDocument& document);
        void unloadLayout();
        void clearAll();
        [[nodiscard]] UIElement* findElementById(const String& id) const;

        [[nodiscard]] UIElement* createElement(const String& type, const String& id, const String& parentId);
        Bool removeElement(const String& id);

        void onMouseMove(Vector2f pos);
        void onMouseDown(Vector2f pos);
        void onMouseUp(Vector2f pos);
        void onScroll(Vector2f pos, Float delta);
    };

} // namespace dodoe
