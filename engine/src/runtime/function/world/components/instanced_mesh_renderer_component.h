// do@Redlive

#pragma once

#include "dopch.h"
#include "runtime/core/utils/util.h"
#include "runtime/core/meta/reflection/reflection.h"
#include "runtime/core/object/pptr.h"
#include "runtime/function/render/render_scene/primitive_scene_info.h"
#include "runtime/function/render/material/material.h"

namespace dodoe {
    class Mesh;
}

REFLECTION_TYPE(InstancedMeshRendererInstance)
REFLECTION_TYPE(InstancedMeshRendererComponent)

namespace dodoe {

    STRUCT(InstancedMeshRendererInstance, WhiteListFields, ScriptBind) {
        REFLECTION_BODY(InstancedMeshRendererInstance)

        META(Enable)
        Vector3f position{0.0f, 0.0f, 0.0f};
        META(Enable)
        Vector3f rotation{0.0f, 0.0f, 0.0f};
        META(Enable)
        Vector3f scale{1.0f, 1.0f, 1.0f};
        META(Enable)
        Color color_tint{Color::white()};
    };

    STRUCT(InstancedMeshRendererComponent, WhiteListFields, ScriptBind) {
        REFLECTION_BODY(InstancedMeshRendererComponent)

        META(Enable, LuaCustom, PythonCustom)
        PPtr<Mesh> mesh;
        META(Enable)
        Int32 section_index{-1};
        META(Enable)
        DynamicArray<PPtr<Material>> override_materials{};
        META(Enable)
        PrimitiveMobility mobility{PrimitiveMobility::Static};
        META(Enable)
        bool visible{true};
        META(Enable)
        bool cast_shadow{true};
        META(Enable, LuaCustom, PythonCustom)
        DynamicArray<InstancedMeshRendererInstance> instances{};
        bool dirty{true};
    };

} // namespace dodoe
