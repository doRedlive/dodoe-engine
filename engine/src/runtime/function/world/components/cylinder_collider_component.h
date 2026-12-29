// do@Redlive

#pragma once

#include "dopch.h"

#include "runtime/core/meta/reflection/reflection.h"
#include "runtime/core/math/math.h"
#include "runtime/core/object/pptr.h"

REFLECTION_TYPE(CylinderColliderComponent)

namespace dodoe {
    class PhysicsMaterial;

    STRUCT(CylinderColliderComponent, WhiteListFields, ScriptBind) {
        REFLECTION_BODY(CylinderColliderComponent)

        META(Enable)
        Vector3f offset{ 0.0f, 0.0f, 0.0f };
        META(Enable)
        Vector3f rotation{ 0.0f, 0.0f, 0.0f };
        META(Enable)
        float radius{ 0.5f };
        META(Enable)
        float half_height{ 0.5f };
        META(Enable)
        bool is_sensor{ false };
        META(Enable, LayerMask)
        uint32_t layer{ 1 };
        META(Enable, LayerMask)
        uint32_t mask{ 0xFFFFFFFF };
        META(Enable)
        float density{ 1.0f };
        META(Enable)
        float friction{ 0.5f };
        META(Enable)
        float restitution{ 0.0f };
        META(Enable)
        PPtr<PhysicsMaterial> material{};
    };

} // dodoe
