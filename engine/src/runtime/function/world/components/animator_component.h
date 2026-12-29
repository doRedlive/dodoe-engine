// do@Redlive

#pragma once

#include "dopch.h"

#include "runtime/core/meta/reflection/reflection.h"
#include "runtime/core/utils/uuid.h"
#include "runtime/core/object/pptr.h"
#include "runtime/function/animation/animator_instance.h"

REFLECTION_TYPE(AnimatorComponent)

namespace dodoe {

    STRUCT(AnimatorComponent, WhiteListFields, ScriptBind) {
        REFLECTION_BODY(AnimatorComponent)

        META(Enable, PythonCustom)
        PPtr<AnimatorController> controller{};
        META(Enable)
        Float speed{1.0f};
        META(Enable)
        Bool play_on_awake{true};

        Ref<AnimatorInstance> instance{};
    };

    inline AnimatorInstance* GetOrCreateAnimatorInstance(AnimatorComponent& component) {
        if (!component.instance) {
            component.instance = create_ref<AnimatorInstance>();
        }
        return component.instance.get();
    }

    inline AnimatorInstance* FindAnimatorInstance(const AnimatorComponent& component) {
        return component.instance.get();
    }

} // dodoe
