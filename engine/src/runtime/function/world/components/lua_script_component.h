// do@Redlive

#pragma once

#include "dopch.h"
#include "runtime/core/meta/reflection/reflection.h"
#include "runtime/core/object/pptr.h"
#include "runtime/function/script/lua/lua_script.h"

REFLECTION_TYPE(LuaScriptComponent)

namespace dodoe {

    STRUCT(LuaScriptComponent, WhiteListFields) {
        REFLECTION_BODY(LuaScriptComponent)

        META(Enable)
        PPtr<LuaScript> script{};
        META(Enable)
        bool enabled{true};
        bool dirty{true};
    };

} // namespace dodoe
