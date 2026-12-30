// do@Redlive

#include "ui_manager.h"

#include "ui_layout_loader.h"
#include "ui_document.h"
#include "ui_render_batch.h"
#include "runtime/function/input/input_types.h"
#include "runtime/function/input/mouse_code.h"
#include "runtime/function/window/window.h"
#include "runtime/function/window/window_manager.h"

namespace dodoe {

    Bool UIManager::initialize(const UIManagerCreateInfo& info) {
        m_window_manager = info.window_manager;
        m_input_router = create_scope<UIInputRouter>();
        m_render_batch = create_scope<UIRenderBatch>();
        m_preset_manager = create_scope<UIPresetManager>();
        return true;
    }

    void UIManager::shutdown() {
        clearAll();
        m_input_router.reset();
        m_render_batch.reset();
        m_preset_manager.reset();
    }

    void UIManager::syncCanvas() {
        if (!m_render_batch) return;

        Vector2f logical{0.0f, 0.0f};
        Vector2i pixel{0, 0};
        if (m_window_manager) {
            if (Window* window = m_window_manager->getWindow()) {
                logical = {static_cast<Float>(window->getWidth()), static_cast<Float>(window->getHeight())};
                pixel = window->getPixelSize();
            }
        }

        if (logical.x > 0 && logical.y > 0) {
            for (const auto& window : m_windows)
                if (window->root()->getSize() != logical) window->root()->setSize(logical);
        }

        if (logical.x > 0.0f && logical.y > 0.0f && pixel.x > 0 && pixel.y > 0) {
            m_render_batch->setCanvasScale({
                static_cast<Float>(pixel.x) / logical.x,
                static_cast<Float>(pixel.y) / logical.y});
        } else {
            m_render_batch->setCanvasScale({1.0f, 1.0f});
        }
        m_render_batch->setPixelSnap(m_pixel_perfect);
    }

    void UIManager::update(Float deltaTime) {
        DO_PROFILE_SCOPE_CATEGORY("UIManager::update", "ui");
        (void)deltaTime;
        syncCanvas();
        m_render_batch->clear();
        for (const auto& window : m_windows) {
            if (!window->root()->isVisible()) continue;
            m_render_batch->beginLayer();
            {
                DO_PROFILE_SCOPE_CATEGORY("UIManager::ensureLayout", "ui");
                window->root()->ensureLayout();
            }
            {
                DO_PROFILE_SCOPE_CATEGORY("UIManager::collectRenderData", "ui");
                window->root()->onCollectRenderData(*m_render_batch);
            }
        }
        {
            DO_PROFILE_SCOPE_CATEGORY("UIManager::submit", "ui");
            m_render_batch->submit();
        }
    }

    Bool UIManager::processInput(const InputRawState& input) {
        if (m_windows.empty() || !m_input_router) return false;

        syncCanvas();
        Bool consumed = m_input_router->processMouseMove(input.mouse_position);

        const Size_t primary_button = static_cast<Size_t>(MouseCode::ButtonLeft);
        if (primary_button < input.mouse_buttons.size()) {
            const InputButtonState& button = input.mouse_buttons[primary_button];
            if (button.pressed_this_frame) {
                consumed = m_input_router->processMouseDown(input.mouse_position) || consumed;
            }
            if (button.released_this_frame) {
                consumed = m_input_router->processMouseUp(input.mouse_position) || consumed;
            }
        }

        if (input.mouse_wheel.x != 0.0f || input.mouse_wheel.y != 0.0f) {
            consumed = m_input_router->processScroll(input.mouse_position, input.mouse_wheel.y) || consumed;
        }
        return consumed;
    }

    UIElement* UIWindow::find(const String& id) const {
        if (!isValid() || id.empty()) return nullptr;
        const auto key = static_cast<identifier>(std::hash<String>{}(id));
        return m_root->getId() == key ? m_root : m_root->findChildById(key);
    }

    Ref<UIWindow> UIManager::attach(Scope<UIElement> root) {
        auto window = create_ref<UIWindow>(*root);
        m_canvas.addChild(std::move(root));
        m_windows.push_back(window);
        if (m_input_router) m_input_router->setRoot(&m_canvas);
        syncCanvas();
        return window;
    }

    void UIManager::setRoot(Scope<UIElement> root) {
        clearAll();
        if (root) attach(std::move(root));
    }

    DynamicArray<Ref<UIWindow>> UIManager::claimControllers(Registry& scene) {
        DynamicArray<Ref<UIWindow>> result;
        for (auto& window : m_windows) {
            if (window->m_scene == &scene && !window->m_claimed && !window->controller().empty()) {
                window->m_claimed = true;
                result.push_back(window);
            }
        }
        return result;
    }

    void UIManager::closeScene(Registry& scene) {
        for (auto i = m_windows.size(); i > 0; --i)
            if (m_windows[i - 1]->m_scene == &scene) close(m_windows[i - 1]);
    }

    Ref<UIWindow> UIManager::open(const Json& document, Registry* scene) {
        auto root = UILayoutLoader::LoadFromJson(document, m_preset_manager.get());
        if (!root) return {};
        auto window = attach(std::move(root));
        window->m_scene = scene;
        window->m_controller = document.value("controller", String{});
        auto bind = [&](auto&& self, const Json& node) -> void {
            if (node.contains("events")) {
                const String id = node.value("id", String{});
                auto* target = dynamic_cast<UIInteractive*>(window->find(id));
                if (target) {
                    UnorderedMap<String, DynamicArray<String>> methods;
                    for (const auto& [name, entries] : node["events"].items())
                        for (const auto& entry : entries)
                            methods[name].push_back(entry["method"].get<String>());
                    target->on_document_event = [weak = Weak<UIWindow>(window), id,
                        lifetime = target->lifetime(), methods = std::move(methods)]
                        (const char* name, Optional<Bool> value) {
                        auto current = weak.lock();
                        auto it = methods.find(name);
                        if (!current || it == methods.end()) return;
                        for (const auto& method : it->second) {
                            if (current->m_pending.size() >= 1024) break;
                            current->m_pending.push_back({method, id, value, lifetime});
                        }
                    };
                }
            }
            if (node.contains("children")) for (const auto& child : node["children"]) self(self, child);
        };
        bind(bind, document["root"]);
        return window;
    }

    void UIManager::setVisible(const Ref<UIWindow>& window, Bool visible) {
        if (!window || !window->isValid()) return;
        if (!visible && m_input_router) m_input_router->forgetSubtree(window->root());
        window->root()->setVisible(visible);
    }

    void UIManager::close(const Ref<UIWindow>& window) {
        auto it = std::find_if(m_windows.begin(), m_windows.end(),
            [&](const Ref<UIWindow>& entry) { return entry.get() == window.get(); });
        if (it == m_windows.end()) return;
        auto* root = window->root();
        if (m_input_router) m_input_router->forgetSubtree(root);
        window->m_pending.clear();
        m_canvas.removeChild(root);
        m_windows.erase(it);
        if (m_windows.empty() && m_input_router) m_input_router->setRoot(nullptr);
    }

    void UIManager::onMouseMove(Vector2f pos) {
        if (m_input_router) (void)m_input_router->processMouseMove(pos);
    }

    void UIManager::onMouseDown(Vector2f pos) {
        if (m_input_router) (void)m_input_router->processMouseDown(pos);
    }

    void UIManager::onMouseUp(Vector2f pos) {
        if (m_input_router) (void)m_input_router->processMouseUp(pos);
    }

    void UIManager::onScroll(Vector2f pos, Float delta) {
        if (m_input_router) (void)m_input_router->processScroll(pos, delta);
    }

    Bool UIManager::loadLayout(const String& filePath) {
        auto root = UILayoutLoader::LoadFromFile(filePath, m_preset_manager.get());
        if (!root) {
            DO_ERROR("UIManager: Failed to load layout from {}", filePath);
            return false;
        }
        setRoot(std::move(root));
        return true;
    }

    Bool UIManager::loadDocument(const UIDocument& document) {
        auto root = UILayoutLoader::LoadFromJson(document.getDocument(), m_preset_manager.get());
        if (!root) {
            DO_ERROR("UIManager: Failed to load UIDocument '{}'", document.getName());
            return false;
        }
        setRoot(std::move(root));
        return true;
    }

    void UIManager::unloadLayout() { clearAll(); }

    void UIManager::clearAll() {
        while (!m_windows.empty()) close(m_windows.back());
    }

    UIElement* UIManager::findElementById(const String& id) const {
        for (auto it = m_windows.rbegin(); it != m_windows.rend(); ++it)
            if (auto* element = (*it)->find(id)) return element;
        return nullptr;
    }

    UIElement* UIManager::createElement(const String& type, const String& id, const String& parentId) {
        return m_windows.empty() ? nullptr : m_windows.back()->createElement(type, id, parentId);
    }

    UIElement* UIWindow::createElement(const String& type, const String& id, const String& parentId) {
        if (!isValid() || id.empty() || find(id)) return nullptr;
        auto element = UILayoutLoader::CreateElementByType(type);
        if (!element) return nullptr;

        element->setId(static_cast<identifier>(std::hash<String>{}(id)));

        UIElement* parent = parentId.empty() ? root() : find(parentId);
        if (!parent) return nullptr;

        auto* raw_ptr = element.get();
        parent->addChild(std::move(element));
        return raw_ptr;
    }

    Bool UIManager::removeElement(const String& id) {
        auto* elem = findElementById(id);
        if (!elem) return false;

        auto* parent = elem->getParent();
        if (parent == &m_canvas) {
            for (const auto& window : m_windows) {
                if (window->root() == elem) {
                    close(window);
                    return true;
                }
            }
            return false;
        }
        if (!parent) return false;
        if (m_input_router) m_input_router->forgetSubtree(elem);
        parent->removeChild(elem);
        return true;
    }

} // namespace dodoe
