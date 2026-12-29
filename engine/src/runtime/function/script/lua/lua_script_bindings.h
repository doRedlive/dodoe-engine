// do@Redlive

#pragma once

#include "dopch.h"
#include "runtime/function/world/entity.h"

struct lua_State;

#if defined(DODOE_LUA_ENABLED)
#include <sol/sol.hpp>

namespace sol {
    template <typename T>
    struct unique_usertype_traits<dodoe::Ref<T>> {
        using type = T;
        using actual_type = dodoe::Ref<T>;
        template <typename U>
        using rebind_actual_type = dodoe::Ref<U>;
        static constexpr bool value = true;
        static bool is_null(const actual_type& ptr) noexcept { return ptr == nullptr; }
        static type* get(const actual_type& ptr) noexcept { return ptr.get(); }
    };
}
#endif

namespace dodoe {

    class Scene;
    class World;
    class TimeSystem;
    class WindowManager;
    class Window;
    class InputManager;
    class UIButton;
    class UIWindow;

    [[nodiscard]] bool IsLuaEntityAlive(const Entity& entity);

    // Configures package.path for project modules and clears cached project modules.
    void ConfigureLuaModuleSearch(lua_State* state);
    void ResetLuaProjectModules(lua_State* state);

    struct LuaWorldHandle {
        World* world{nullptr};
    };

    struct LuaSceneHandle {
        World* world{nullptr};
        Scene* scene{nullptr};
    };

    struct LuaTimeSystemHandle {
        TimeSystem* time{nullptr};
    };

    struct LuaWindowManagerHandle {
        WindowManager* manager{nullptr};
    };

    struct LuaWindowHandle {
        WindowManager* manager{nullptr};
        Window* window{nullptr};
    };

    struct LuaInputManagerHandle {
        InputManager* manager{nullptr};
    };

    class LuaScriptBindings {
    public:
        struct ComponentType {
            std::string name;
        };

        template <typename T>
        struct ComponentInstance {
            mutable Entity entity{};

            [[nodiscard]] T* get() const {
                return IsLuaEntityAlive(entity) && entity.hasComponent<T>()
                    ? &entity.getComponent<T>()
                    : nullptr;
            }
        };

        LuaScriptBindings() = default;
        LuaScriptBindings(const LuaScriptBindings&) = delete;
        LuaScriptBindings& operator=(const LuaScriptBindings&) = delete;

        void registerApi(lua_State* state);
        void releaseState();

#if defined(DODOE_LUA_ENABLED)
        struct ButtonSubscription {
            Weak<Int> lifetime;
            UInt64 clicks;
            sol::protected_function handler;
        };
        struct WindowBinding {
            Ref<UIWindow> window;
            sol::table controller;
        };
        struct UISubscriptions {
            std::unordered_map<UIButton*, ButtonSubscription> buttons;
            std::vector<WindowBinding> windows;
            bool closing{};
        };

        class CallbackScope {
            LuaScriptBindings& bindings;
            UISubscriptions* previous;
        public:
            CallbackScope(LuaScriptBindings& owner, UISubscriptions& subscriptions)
                : bindings(owner), previous(owner.m_ui_subscriptions) { bindings.m_ui_subscriptions = &subscriptions; }
            ~CallbackScope() { bindings.m_ui_subscriptions = previous; }
        };
        void dispatchButtonClicks();
        bool bindWindow(const Ref<UIWindow>& window, sol::object context);
        void dispatchWindows(float dt, bool closing = false);

        template <typename T>
        void registerComponentType(sol::table& components, const String& name) {
            m_component_getters.insert_or_assign(name, [this](const Entity& entity) {
                sol::state_view lua(m_state);
                if (!IsLuaEntityAlive(entity) || !entity.hasComponent<T>()) {
                    return sol::make_object(lua, sol::lua_nil);
                }
                return sol::make_object(lua, ComponentInstance<T>{entity});
            });
            const std::string type_name(name);
            m_component_adders.insert_or_assign(name, [this, type_name](Entity entity, const ComponentType&) {
                sol::state_view lua(m_state);
                if (!IsLuaEntityAlive(entity)) {
                    return sol::make_object(lua, sol::lua_nil);
                }
                if (!entity.hasComponent<T>()) {
                    entity.addComponent<T>();
                }
                return getComponent(entity, ComponentType{type_name});
            });
            m_component_removers.insert_or_assign(name, [](Entity entity, const ComponentType&) {
                if (!IsLuaEntityAlive(entity) || !entity.hasComponent<T>()) {
                    return false;
                }
                entity.removeComponent<T>();
                return true;
            });
            components.set(std::string(name), ComponentType{std::string(name)});
        }
#endif

    private:
#if defined(DODOE_LUA_ENABLED)
        using ComponentGetter = std::function<sol::object(const Entity&)>;
        using ComponentAdder = std::function<sol::object(Entity, const ComponentType&)>;
        using ComponentRemover = std::function<bool(Entity, const ComponentType&)>;

        void registerEntityBindings(sol::state_view lua);
        void registerComponentBindings(sol::state_view lua, sol::table dodoe_api);
        void registerPhysicsBindings(sol::state_view lua, sol::table dodoe_api);
        void registerSceneBindings(sol::state_view lua, sol::table dodoe_api);
        void registerTimeBindings(sol::state_view lua, sol::table dodoe_api);
        void registerWindowBindings(sol::state_view lua, sol::table dodoe_api);
        void registerInputBindings(sol::state_view lua, sol::table dodoe_api);
        void registerUIBindings(sol::state_view lua, sol::table dodoe_api);
        void registerSaveBindings(sol::state_view lua, sol::table dodoe_api);
        void clearInputSubscriptions();
        [[nodiscard]] sol::object wrapEntity(const Entity& entity) const;
        [[nodiscard]] sol::object getComponent(const Entity& entity, const ComponentType& type) const;
        [[nodiscard]] sol::object addComponent(const Entity& entity, const ComponentType& type) const;
        [[nodiscard]] bool removeComponent(const Entity& entity, const ComponentType& type) const;
        [[nodiscard]] bool hasComponent(const Entity& entity, const ComponentType& type) const;
#endif
        void log(const String& message) const;
        void warn(const String& message) const;
        void error(const String& message) const;

        lua_State* m_state{nullptr};
#if defined(DODOE_LUA_ENABLED)
        UnorderedMap<String, ComponentGetter> m_component_getters{};
        UnorderedMap<String, ComponentAdder> m_component_adders{};
        UnorderedMap<String, ComponentRemover> m_component_removers{};
        UnorderedSet<UInt64> m_input_subscriptions{};
        UISubscriptions* m_ui_subscriptions{nullptr};
#endif
    };

#if defined(DODOE_LUA_COMPONENT_BINDINGS_GENERATED)
    void RegisterLuaGeneratedComponents(LuaScriptBindings& bindings, sol::state_view lua);
#endif

} // namespace dodoe
