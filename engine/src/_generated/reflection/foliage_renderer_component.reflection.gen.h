#pragma once

#include "runtime/core/meta/reflection/reflection.h"
#include "runtime/core/utils/json.h"
#include "runtime/core/meta/serializer/serializer.h"

#include "runtime\function\world\components\foliage_renderer_component.h"

namespace dodoe::TypeFieldReflectionOperator {

class TypeFoliageRendererInstanceOperator {
public:
    static const char* TypeName() { return "FoliageRendererInstance"; }

    static int GetBaseClassReflectionInstanceList(dodoe::ReflectionInstance*& out_list, void* instance) {
        
        out_list = nullptr;
        return 0;
    }

    static void* ConstructorWithJson(const dodoe::Json& json_context) {
        auto* obj = new FoliageRendererInstance();
        if (json_context.is_object()) {
            if (json_context.contains("position")) {
                
                dodoe::Serializer::read(json_context.at("position"), obj->position);
                
            }
            if (json_context.contains("rotation")) {
                
                dodoe::Serializer::read(json_context.at("rotation"), obj->rotation);
                
            }
            if (json_context.contains("scale")) {
                
                dodoe::Serializer::read(json_context.at("scale"), obj->scale);
                
            }
            if (json_context.contains("color_tint")) {
                
                dodoe::Serializer::read(json_context.at("color_tint"), obj->color_tint);
                
            }
            if (json_context.contains("wind_phase")) {
                
                dodoe::Serializer::read(json_context.at("wind_phase"), obj->wind_phase);
                
            }
            if (json_context.contains("variation")) {
                
                dodoe::Serializer::read(json_context.at("variation"), obj->variation);
                
            }
        }
        return obj;
    }

    static dodoe::Json WriteJsonByName(void* instance) {
        auto* obj = static_cast<FoliageRendererInstance*>(instance);
        dodoe::Json j = dodoe::Json::object();
        j["position"] = dodoe::Serializer::write(obj->position);
        j["rotation"] = dodoe::Serializer::write(obj->rotation);
        j["scale"] = dodoe::Serializer::write(obj->scale);
        j["color_tint"] = dodoe::Serializer::write(obj->color_tint);
        j["wind_phase"] = dodoe::Serializer::write(obj->wind_phase);
        j["variation"] = dodoe::Serializer::write(obj->variation);
        return j;
    }

    static void Register() {
        dodoe::TypeMetaRegisterInterface::register2classmap(
            TypeName(),
            new dodoe::ClassFuncTuple(
                GetBaseClassReflectionInstanceList,
                ConstructorWithJson,
                WriteJsonByName
            )
        );

        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<FoliageRendererInstance*>(instance)->position)>>;
                    static_cast<FoliageRendererInstance*>(instance)->position = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<FoliageRendererInstance*>(instance)->position);
                },
                []() -> const char* { return "FoliageRendererInstance"; },
                []() -> const char* { return "position"; },
                []() -> const char* { return "Vector3f"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Vec3; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<FoliageRendererInstance*>(instance)->rotation)>>;
                    static_cast<FoliageRendererInstance*>(instance)->rotation = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<FoliageRendererInstance*>(instance)->rotation);
                },
                []() -> const char* { return "FoliageRendererInstance"; },
                []() -> const char* { return "rotation"; },
                []() -> const char* { return "Vector3f"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Vec3; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<FoliageRendererInstance*>(instance)->scale)>>;
                    static_cast<FoliageRendererInstance*>(instance)->scale = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<FoliageRendererInstance*>(instance)->scale);
                },
                []() -> const char* { return "FoliageRendererInstance"; },
                []() -> const char* { return "scale"; },
                []() -> const char* { return "Vector3f"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Vec3; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<FoliageRendererInstance*>(instance)->color_tint)>>;
                    static_cast<FoliageRendererInstance*>(instance)->color_tint = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<FoliageRendererInstance*>(instance)->color_tint);
                },
                []() -> const char* { return "FoliageRendererInstance"; },
                []() -> const char* { return "color_tint"; },
                []() -> const char* { return "Color"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Color; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<FoliageRendererInstance*>(instance)->wind_phase)>>;
                    static_cast<FoliageRendererInstance*>(instance)->wind_phase = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<FoliageRendererInstance*>(instance)->wind_phase);
                },
                []() -> const char* { return "FoliageRendererInstance"; },
                []() -> const char* { return "wind_phase"; },
                []() -> const char* { return "float"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::F32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<FoliageRendererInstance*>(instance)->variation)>>;
                    static_cast<FoliageRendererInstance*>(instance)->variation = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<FoliageRendererInstance*>(instance)->variation);
                },
                []() -> const char* { return "FoliageRendererInstance"; },
                []() -> const char* { return "variation"; },
                []() -> const char* { return "float"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::F32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );

        

        
    }
};
class TypeFoliageRendererComponentOperator {
public:
    static const char* TypeName() { return "FoliageRendererComponent"; }

    static int GetBaseClassReflectionInstanceList(dodoe::ReflectionInstance*& out_list, void* instance) {
        
        out_list = nullptr;
        return 0;
    }

    static void* ConstructorWithJson(const dodoe::Json& json_context) {
        auto* obj = new FoliageRendererComponent();
        if (json_context.is_object()) {
            if (json_context.contains("mesh")) {
                
                dodoe::Serializer::read(json_context.at("mesh"), obj->mesh);
                obj->dirty = true;
            }
            if (json_context.contains("override_materials")) {
                
                dodoe::Serializer::read(json_context.at("override_materials"), obj->override_materials);
                obj->dirty = true;
            }
            if (json_context.contains("mobility")) {
                
                dodoe::Serializer::read(json_context.at("mobility"), obj->mobility);
                obj->dirty = true;
            }
            if (json_context.contains("visible")) {
                
                dodoe::Serializer::read(json_context.at("visible"), obj->visible);
                obj->dirty = true;
            }
            if (json_context.contains("cast_shadow")) {
                
                dodoe::Serializer::read(json_context.at("cast_shadow"), obj->cast_shadow);
                obj->dirty = true;
            }
            if (json_context.contains("instance_bounds_extent")) {
                
                dodoe::Serializer::read(json_context.at("instance_bounds_extent"), obj->instance_bounds_extent);
                obj->dirty = true;
            }
            if (json_context.contains("instances")) {
                
                dodoe::Serializer::read(json_context.at("instances"), obj->instances);
                obj->dirty = true;
            }
        }
        return obj;
    }

    static dodoe::Json WriteJsonByName(void* instance) {
        auto* obj = static_cast<FoliageRendererComponent*>(instance);
        dodoe::Json j = dodoe::Json::object();
        j["mesh"] = dodoe::Serializer::write(obj->mesh);
        j["override_materials"] = dodoe::Serializer::write(obj->override_materials);
        j["mobility"] = dodoe::Serializer::write(obj->mobility);
        j["visible"] = dodoe::Serializer::write(obj->visible);
        j["cast_shadow"] = dodoe::Serializer::write(obj->cast_shadow);
        j["instance_bounds_extent"] = dodoe::Serializer::write(obj->instance_bounds_extent);
        j["instances"] = dodoe::Serializer::write(obj->instances);
        return j;
    }

    static void Register() {
        dodoe::TypeMetaRegisterInterface::register2classmap(
            TypeName(),
            new dodoe::ClassFuncTuple(
                GetBaseClassReflectionInstanceList,
                ConstructorWithJson,
                WriteJsonByName
            )
        );

        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<FoliageRendererComponent*>(instance)->mesh)>>;
                    static_cast<FoliageRendererComponent*>(instance)->mesh = *static_cast<FieldType*>(value); static_cast<FoliageRendererComponent*>(instance)->dirty = true;
                },
                [](void* instance) -> void* {
                    return &(static_cast<FoliageRendererComponent*>(instance)->mesh);
                },
                []() -> const char* { return "FoliageRendererComponent"; },
                []() -> const char* { return "mesh"; },
                []() -> const char* { return "PPtr<Mesh>"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Ptr; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "Mesh");
                    out.emplace_back("CSharpType", "Mesh");
                    out.emplace_back("Enable", "");
                    out.emplace_back("MarkDirty", "true");
                    out.emplace_back("Python", "custom");
                    out.emplace_back("PythonCustom", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<FoliageRendererComponent*>(instance)->override_materials)>>;
                    static_cast<FoliageRendererComponent*>(instance)->override_materials = *static_cast<FieldType*>(value); static_cast<FoliageRendererComponent*>(instance)->dirty = true;
                },
                [](void* instance) -> void* {
                    return &(static_cast<FoliageRendererComponent*>(instance)->override_materials);
                },
                []() -> const char* { return "FoliageRendererComponent"; },
                []() -> const char* { return "override_materials"; },
                []() -> const char* { return "DynamicArray<PPtr<Material>>"; },
                []() -> bool { return true; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Array; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                    out.emplace_back("MarkDirty", "true");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<FoliageRendererComponent*>(instance)->mobility)>>;
                    static_cast<FoliageRendererComponent*>(instance)->mobility = *static_cast<FieldType*>(value); static_cast<FoliageRendererComponent*>(instance)->dirty = true;
                },
                [](void* instance) -> void* {
                    return &(static_cast<FoliageRendererComponent*>(instance)->mobility);
                },
                []() -> const char* { return "FoliageRendererComponent"; },
                []() -> const char* { return "mobility"; },
                []() -> const char* { return "PrimitiveMobility"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Enum; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                    out.emplace_back("MarkDirty", "true");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<FoliageRendererComponent*>(instance)->visible)>>;
                    static_cast<FoliageRendererComponent*>(instance)->visible = *static_cast<FieldType*>(value); static_cast<FoliageRendererComponent*>(instance)->dirty = true;
                },
                [](void* instance) -> void* {
                    return &(static_cast<FoliageRendererComponent*>(instance)->visible);
                },
                []() -> const char* { return "FoliageRendererComponent"; },
                []() -> const char* { return "visible"; },
                []() -> const char* { return "bool"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Bool; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "Visible");
                    out.emplace_back("CSharpType", "bool");
                    out.emplace_back("Enable", "");
                    out.emplace_back("Lua", "auto");
                    out.emplace_back("MarkDirty", "true");
                    out.emplace_back("Python", "auto");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<FoliageRendererComponent*>(instance)->cast_shadow)>>;
                    static_cast<FoliageRendererComponent*>(instance)->cast_shadow = *static_cast<FieldType*>(value); static_cast<FoliageRendererComponent*>(instance)->dirty = true;
                },
                [](void* instance) -> void* {
                    return &(static_cast<FoliageRendererComponent*>(instance)->cast_shadow);
                },
                []() -> const char* { return "FoliageRendererComponent"; },
                []() -> const char* { return "cast_shadow"; },
                []() -> const char* { return "bool"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Bool; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "CastShadow");
                    out.emplace_back("CSharpType", "bool");
                    out.emplace_back("Enable", "");
                    out.emplace_back("Lua", "auto");
                    out.emplace_back("MarkDirty", "true");
                    out.emplace_back("Python", "auto");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<FoliageRendererComponent*>(instance)->instance_bounds_extent)>>;
                    static_cast<FoliageRendererComponent*>(instance)->instance_bounds_extent = *static_cast<FieldType*>(value); static_cast<FoliageRendererComponent*>(instance)->dirty = true;
                },
                [](void* instance) -> void* {
                    return &(static_cast<FoliageRendererComponent*>(instance)->instance_bounds_extent);
                },
                []() -> const char* { return "FoliageRendererComponent"; },
                []() -> const char* { return "instance_bounds_extent"; },
                []() -> const char* { return "Vector3f"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Vec3; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "InstanceBoundsExtent");
                    out.emplace_back("CSharpType", "Vector3f");
                    out.emplace_back("Enable", "");
                    out.emplace_back("Lua", "auto");
                    out.emplace_back("MarkDirty", "true");
                    out.emplace_back("Python", "auto");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<FoliageRendererComponent*>(instance)->instances)>>;
                    static_cast<FoliageRendererComponent*>(instance)->instances = *static_cast<FieldType*>(value); static_cast<FoliageRendererComponent*>(instance)->dirty = true;
                },
                [](void* instance) -> void* {
                    return &(static_cast<FoliageRendererComponent*>(instance)->instances);
                },
                []() -> const char* { return "FoliageRendererComponent"; },
                []() -> const char* { return "instances"; },
                []() -> const char* { return "DynamicArray<FoliageRendererInstance>"; },
                []() -> bool { return true; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Array; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                    out.emplace_back("MarkDirty", "true");
                }
            )
        );

        dodoe::TypeMetaRegisterInterface::register2arraymap(
            "DynamicArray<FoliageRendererInstance>",
            new dodoe::ArrayFuncTuple(
                [](int index, void* instance, void* element_value) {
                    auto* vec = static_cast<DynamicArray<FoliageRendererInstance>*>(instance);
                    (*vec)[index] = *static_cast<FoliageRendererInstance*>(element_value);
                },
                [](int index, void* instance) -> void* {
                    auto* vec = static_cast<DynamicArray<FoliageRendererInstance>*>(instance);
                    return &((*vec)[index]);
                },
                [](void* instance) -> int {
                    auto* vec = static_cast<DynamicArray<FoliageRendererInstance>*>(instance);
                    return static_cast<int>(vec->size());
                },
                []() -> const char* { return "DynamicArray<FoliageRendererInstance>"; },
                []() -> const char* { return "FoliageRendererInstance"; }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2arraymap(
            "DynamicArray<PPtr<Material>>",
            new dodoe::ArrayFuncTuple(
                [](int index, void* instance, void* element_value) {
                    auto* vec = static_cast<DynamicArray<PPtr<Material>>*>(instance);
                    (*vec)[index] = *static_cast<PPtr<Material>*>(element_value);
                },
                [](int index, void* instance) -> void* {
                    auto* vec = static_cast<DynamicArray<PPtr<Material>>*>(instance);
                    return &((*vec)[index]);
                },
                [](void* instance) -> int {
                    auto* vec = static_cast<DynamicArray<PPtr<Material>>*>(instance);
                    return static_cast<int>(vec->size());
                },
                []() -> const char* { return "DynamicArray<PPtr<Material>>"; },
                []() -> const char* { return "PPtr<Material>"; }
            )
        );

        
    }
};

inline void RegisterAllFoliageRendererComponentReflection() {
    TypeFoliageRendererInstanceOperator::Register();
    TypeFoliageRendererComponentOperator::Register();
        dodoe::TypeMetaRegisterInterface::register2enummap(
            "PrimitiveMobility",
            dodoe::EnumValueList{
                { "Static", 0 },
                { "Stationary", 1 },
                { "Movable", 2 },
            });
}

} // namespace dodoe::TypeFieldReflectionOperator


