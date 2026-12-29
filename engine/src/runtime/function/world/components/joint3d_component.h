// do@Redlive

#pragma once

#include "dopch.h"

#include "runtime/core/meta/reflection/reflection.h"
#include "runtime/core/math/math.h"
#include "runtime/core/utils/uuid.h"

REFLECTION_TYPE(Joint3DComponent)

namespace dodoe {
    STRUCT(Joint3DComponent, WhiteListFields, ScriptBind) {
        REFLECTION_BODY(Joint3DComponent)

        enum class JointType {
            Fixed = 0,
            Point = 1,
            Distance = 2,
            Hinge = 3,
            Slider = 4,
            SwingTwist = 5
        };

        META(Enable)
        JointType type{ JointType::Fixed };
        META(Enable, EntityReference)
        UUID target_entity{};
        META(Enable)
        Vector3f local_anchor_a{ 0.0f, 0.0f, 0.0f };
        META(Enable)
        Vector3f local_anchor_b{ 0.0f, 0.0f, 0.0f };
        META(Enable)
        Vector3f axis_a{ 1.0f, 0.0f, 0.0f };
        META(Enable)
        Vector3f axis_b{ 1.0f, 0.0f, 0.0f };
        META(Enable)
        Vector3f normal_a{ 0.0f, 1.0f, 0.0f };
        META(Enable)
        Vector3f normal_b{ 0.0f, 1.0f, 0.0f };
        META(Enable)
        bool enable_limit{ false };
        META(Enable)
        float lower_limit{ 0.0f };
        META(Enable)
        float upper_limit{ 0.0f };
        META(Enable)
        float cone_angle{ 0.5f };
        META(Enable)
        bool enable_motor{ false };
        META(Enable)
        float motor_velocity{ 0.0f };
        META(Enable)
        float motor_max_force{ 0.0f };
        META(Enable)
        float spring_frequency{ 0.0f };
        META(Enable)
        float spring_damping{ 0.0f };
        META(Enable)
        float break_impulse{ 0.0f };
        META(Enable)
        bool collide_bodies{ false };

        Joint3DComponent() = default;
    };

} // dodoe
