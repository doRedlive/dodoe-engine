// do@Redlive

#include "lua_script_bindings.h"
#include "lua_resource_bindings.h"
#include "lua_script_object_model.h"

#include "runtime/core/context/system_context.h"
#include "runtime/core/project/project.h"
#include "runtime/function/world/scene.h"
#include "runtime/function/world/world.h"

#if defined(DODOE_LUA_ENABLED)
#include <algorithm>
#include <filesystem>
#include <sol/sol.hpp>
#endif

namespace dodoe {

#if defined(DODOE_LUA_ENABLED)
    namespace {
        const char* const kStandardLuaModules[] = {
            "_G", "coroutine", "table", "io", "os", "string", "math", "utf8", "debug", "package", "jit",
        };
    }
#endif

    void ConfigureLuaModuleSearch(lua_State* state) {
#if defined(DODOE_LUA_ENABLED)
        if (!state || !Project::ActiveProject()) return;
        sol::state_view lua(state);
        sol::object package_object = lua["package"];
        if (!package_object.valid() || package_object.get_type() != sol::type::table) return;
        sol::table package = package_object.as<sol::table>();

        const FsPath asset_dir = Project::AssetDirectory();
        const FsPath scripts_dir = asset_dir / "Scripts";
        const std::string asset_path = asset_dir.generic_string();
        const std::string scripts_path = scripts_dir.generic_string();
        std::string search_path = scripts_path + "/?.lua;" + scripts_path + "/?/init.lua;" +
                                  asset_path + "/?.lua;" + asset_path + "/?/init.lua";

        sol::object existing = package["path"];
        if (existing.valid() && existing.get_type() == sol::type::string) {
            const std::string old_path = existing.as<std::string>();
            if (!old_path.empty()) search_path += ";" + old_path;
        }
        package["path"] = search_path;
#else
        (void)state;
#endif
    }

    void ResetLuaProjectModules(lua_State* state) {
#if defined(DODOE_LUA_ENABLED)
        if (!state) return;
        sol::state_view lua(state);
        sol::object package_object = lua["package"];
        if (!package_object.valid() || package_object.get_type() != sol::type::table) return;
        sol::table package = package_object.as<sol::table>();
        sol::object loaded_object = package["loaded"];
        if (!loaded_object.valid() || loaded_object.get_type() != sol::type::table) return;
        sol::table loaded = loaded_object.as<sol::table>();

        DynamicArray<std::string> to_remove;
        loaded.for_each([&to_remove](sol::object key, sol::object value) {
            (void)value;
            if (key.get_type() != sol::type::string) return;
            const std::string name = key.as<std::string>();
            bool standard = false;
            for (const char* standard_name : kStandardLuaModules) {
                if (name == standard_name) {
                    standard = true;
                    break;
                }
            }
            if (!standard) to_remove.push_back(name);
        });
        for (const std::string& name : to_remove) {
            loaded[name] = sol::lua_nil;
        }
#else
        (void)state;
#endif
    }

    void LuaScriptBindings::registerApi(lua_State* state) {
#if defined(DODOE_LUA_ENABLED)
        m_state = state;
        sol::state_view lua(m_state);
        registerEntityBindings(lua);

        sol::table dodoe_api = lua.create_named_table("dodoe");
        dodoe_api.set_function("logInfo", [this](const std::string& message) {
            log(String(message));
        });
        dodoe_api.set_function("logWarn", [this](const std::string& message) {
            warn(String(message));
        });
        dodoe_api.set_function("logError", [this](const std::string& message) {
            error(String(message));
        });
        dodoe_api.set_function("resolveAssetPath", [](const std::string& path) -> std::string {
            if (path.empty()) return path;
            FsPath fs_path(path);
            if (fs_path.is_absolute()) return fs_path.lexically_normal().string();
            if (!Project::ActiveProject()) return path;
            return (Project::AssetDirectory() / fs_path).lexically_normal().string();
        });

        registerSceneBindings(lua, dodoe_api);
        registerTimeBindings(lua, dodoe_api);
        registerWindowBindings(lua, dodoe_api);
        registerInputBindings(lua, dodoe_api);
        registerComponentBindings(lua, dodoe_api);
        registerPhysicsBindings(lua, dodoe_api);
        registerUIBindings(lua, dodoe_api);
        registerSaveBindings(lua, dodoe_api);

        RegisterLuaScriptObjectModel(lua);
        RegisterLuaResourceBindings(lua, dodoe_api);
        ConfigureLuaModuleSearch(m_state);
#else
        (void)state;
#endif
    }

    void LuaScriptBindings::releaseState() {
#if defined(DODOE_LUA_ENABLED)
        clearInputSubscriptions();
        m_component_getters.clear();
        m_component_adders.clear();
        m_component_removers.clear();
#endif
        m_state = nullptr;
    }

    bool IsLuaEntityAlive(const Entity& entity) {
        if (!entity.valid()) return false;
        Scene* scene = entity.getScene();
        World* world = GetWorld();
        return scene && world && world->containsScene(scene) && scene->registry().valid(entity.handle());
    }

#if defined(DODOE_LUA_ENABLED)
    sol::object LuaScriptBindings::wrapEntity(const Entity& entity) const {
        sol::state_view lua(m_state);
        if (!IsLuaEntityAlive(entity)) {
            return sol::make_object(lua, sol::lua_nil);
        }
        sol::table dodoe_api = lua["dodoe"];
        sol::object game_object_class = dodoe_api["GameObject"];
        if (game_object_class.get_type() == sol::type::table) {
            sol::table game_object_table = game_object_class.as<sol::table>();
            sol::object constructor_object = game_object_table["new"];
            if (constructor_object.get_type() == sol::type::function) {
                sol::protected_function constructor = constructor_object.as<sol::protected_function>();
                sol::protected_function_result result = constructor(entity);
                if (result.valid()) {
                    return result.get<sol::object>();
                }
            }
        }
        return sol::make_object(lua, entity);
    }

    sol::object LuaScriptBindings::getComponent(const Entity& entity, const ComponentType& type) const {
        sol::state_view lua(m_state);
        if (!IsLuaEntityAlive(entity)) return sol::make_object(lua, sol::lua_nil);
        const auto getter = m_component_getters.find(type.name);
        if (getter == m_component_getters.end()) return sol::make_object(lua, sol::lua_nil);
        return getter->second(entity);
    }

    sol::object LuaScriptBindings::addComponent(const Entity& entity, const ComponentType& type) const {
        sol::state_view lua(m_state);
        if (!IsLuaEntityAlive(entity)) return sol::make_object(lua, sol::lua_nil);
        const auto adder = m_component_adders.find(type.name);
        if (adder == m_component_adders.end()) return sol::make_object(lua, sol::lua_nil);
        return adder->second(entity, type);
    }

    bool LuaScriptBindings::removeComponent(const Entity& entity, const ComponentType& type) const {
        if (!IsLuaEntityAlive(entity)) return false;
        const auto remover = m_component_removers.find(type.name);
        if (remover == m_component_removers.end()) return false;
        return remover->second(entity, type);
    }

    bool LuaScriptBindings::hasComponent(const Entity& entity, const ComponentType& type) const {
        if (!IsLuaEntityAlive(entity)) return false;
        const auto getter = m_component_getters.find(type.name);
        if (getter == m_component_getters.end()) return false;
        const sol::object component = getter->second(entity);
        return component.valid() && component.get_type() != sol::type::lua_nil;
    }

#endif

    void LuaScriptBindings::log(const String& message) const {
        DO_INFO("Lua: {}", message);
    }

    void LuaScriptBindings::warn(const String& message) const {
        DO_WARN("Lua: {}", message);
    }

    void LuaScriptBindings::error(const String& message) const {
        DO_ERROR("Lua: {}", message);
    }

} // namespace dodoe
