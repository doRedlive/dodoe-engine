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
        DynamicArray<Ref<UIWindow>> m_windows;
        Scope<UIInputRouter> m_input_router{nullptr};
        Scope<UIRenderBatch> m_render_batch{nullptr};
        Scope<UIPresetManager> m_preset_manager{nullptr};
        Bool m_pixel_perfect{true};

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
        [[nodiscard]] Ref<UIWindow> open(const Json& document, Registry* scene = nullptr);
        DynamicArray<Ref<UIWindow>> claimControllers(Registry& scene);
        void closeScene(Registry& scene);
        void close(const Ref<UIWindow>& window);
        void setVisible(const Ref<UIWindow>& window, Bool visible);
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

    private:
        Ref<UIWindow> attach(Scope<UIElement> root);
        void syncCanvas();
    };

} // namespace dodoe
