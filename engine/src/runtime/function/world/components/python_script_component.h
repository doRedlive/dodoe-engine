// do@Redlive

#pragma once

#include "dopch.h"
#include "runtime/core/meta/reflection/reflection.h"

REFLECTION_TYPE(PythonScriptComponent)

namespace dodoe {

    STRUCT(PythonScriptComponent, WhiteListFields, ScriptBind) {
        REFLECTION_BODY(PythonScriptComponent)

        META(Enable)
        String script_path{};
        META(Enable)
        bool enabled{true};
        bool dirty{true};
    };

} // namespace dodoe
