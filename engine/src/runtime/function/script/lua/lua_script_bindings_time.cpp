// do@Redlive

#include "lua_script_bindings.h"

#if defined(DODOE_LUA_ENABLED)

#include "runtime/core/context/system_context.h"
#include "runtime/function/time/time_system.h"
#include <chrono>
#include <sol/sol.hpp>

namespace dodoe {

#if defined(DODOE_TRACY_ENABLED) && DODOE_TRACY_ENABLED
    // profileScope(name, callback, ...) keeps the name below the call and its results.
    static int ProfileLuaScope(lua_State* state) {
        size_t length = 0;
        const char* name = luaL_checklstring(state, 1, &length);
        luaL_checktype(state, 2, LUA_TFUNCTION);
        const int arguments = lua_gettop(state) - 2;
        if (!TracyIsConnected) {
            lua_call(state, arguments, LUA_MULTRET);
            return lua_gettop(state) - 1;
        }
        int status;
        {
            DO_PROFILE_SCOPE_CATEGORY(std::string_view(name, length).substr(0, 256), "lua");
            status = lua_pcall(state, arguments, LUA_MULTRET, 0);
        }
        // Close the Tracy zone before propagating a Lua error through longjmp.
        if (status != LUA_OK) return lua_error(state);
        return lua_gettop(state) - 1;
    }
#endif

    static TimeSystem* ResolveLuaTimeSystem(const LuaTimeSystemHandle& handle) {
        TimeSystem* time = GetTimeSystem();
        return time && handle.time == time ? time : nullptr;
    }

    void LuaScriptBindings::registerTimeBindings(sol::state_view lua, sol::table dodoe_api) {
#if defined(DODOE_TRACY_ENABLED) && DODOE_TRACY_ENABLED
        dodoe_api.set("profileScope", &ProfileLuaScope);
#endif
        dodoe_api.set_function("unixTimeSeconds", []() {
            using namespace std::chrono;
            return duration_cast<seconds>(system_clock::now().time_since_epoch()).count();
        });
        lua.new_usertype<LuaTimeSystemHandle>("TimeSystem", sol::no_constructor,
            "isValid", [](const LuaTimeSystemHandle& self) {
                return ResolveLuaTimeSystem(self) != nullptr;
            },
            "getDeltaTime", [](const LuaTimeSystemHandle& self) {
                TimeSystem* time = ResolveLuaTimeSystem(self);
                return time ? time->getDeltaTime() : 0.0f;
            },
            "getUnscaledDeltaTime", [](const LuaTimeSystemHandle& self) {
                TimeSystem* time = ResolveLuaTimeSystem(self);
                return time ? time->getUnscaledDeltaTime() : 0.0f;
            },
            "getCurrentTime", [](const LuaTimeSystemHandle& self) {
                TimeSystem* time = ResolveLuaTimeSystem(self);
                return time ? time->getCurrentTime() : 0.0f;
            },
            "getTimeScale", [](const LuaTimeSystemHandle& self) {
                TimeSystem* time = ResolveLuaTimeSystem(self);
                return time ? time->getTimeScale() : 1.0f;
            },
            "setTimeScale", [](const LuaTimeSystemHandle& self, float scale) {
                if (TimeSystem* time = ResolveLuaTimeSystem(self)) time->setTimeScale(scale);
            },
            "getTargetFps", [](const LuaTimeSystemHandle& self) {
                TimeSystem* time = ResolveLuaTimeSystem(self);
                return time ? time->getTargetFps() : -1;
            },
            "setTargetFps", [](const LuaTimeSystemHandle& self, int fps) {
                if (TimeSystem* time = ResolveLuaTimeSystem(self)) time->setTargetFps(fps);
            },
            "getFps", [](const LuaTimeSystemHandle& self) {
                TimeSystem* time = ResolveLuaTimeSystem(self);
                return time ? time->getFps() : 0;
            },
            "getSteadyTimeMs", []() {
                return TimeSystem::GetSteadyTimeMs();
            },
            "getSteadyTimeUs", []() {
                return TimeSystem::GetSteadyTimeUs();
            });

        dodoe_api.set_function("getTimeSystem", [lua]() -> sol::object {
            TimeSystem* time = GetTimeSystem();
            if (!time) return sol::make_object(lua, sol::lua_nil);
            return sol::make_object(lua, LuaTimeSystemHandle{time});
        });
    }

} // namespace dodoe

#endif
