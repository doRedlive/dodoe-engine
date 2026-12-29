// do@Redlive

#pragma once

#include "dopch.h"

#include "runtime/core/meta/reflection/reflection.h"
#include "runtime/core/math/math.h"

REFLECTION_TYPE(RigidbodyComponent)

namespace dodoe {
    STRUCT(RigidbodyComponent, WhiteListFields, ScriptBind) {
        REFLECTION_BODY(RigidbodyComponent)

        enum class BodyType {
            Static = 0,
            Dynamic = 1,
            Kinematic = 2
        };

        META(Enable, LuaCustom, PythonCustom)
        BodyType type{ BodyType::Static };
        META(Enable, Range(0,10), Tooltip("Multiplier for world gravity"))
        float gravity_scale{1.0f};
        META(Enable)
        float linear_damping{0.0f};
        META(Enable)
        float angular_damping{0.0f};
        META(Enable)
        float mass_override{-1.0f};
        META(Enable)
        bool lock_rotation{ false };
        META(Enable)
        bool is_bullet{ false };
        META(Enable)
        bool enabled{ true };
        META(Enable)
        uint32_t motion_lock_flags{ 0 };
        META(Enable)
        bool emit_contact_events{ true };
    };

} // dodoe
