#pragma once

#include "runtime/core/meta/reflection/reflection.h"
#include "runtime/core/utils/json.h"
#include "runtime/core/meta/serializer/serializer.h"

#include "runtime\function\world\components\instanced_mesh_renderer_component.h"

namespace dodoe::TypeFieldReflectionOperator {

class TypeInstancedMeshRendererInstanceOperator {
public:
    static const char* TypeName() { return "InstancedMeshRendererInstance"; }

    static int GetBaseClassReflectionInstanceList(dodoe::ReflectionInstance*& out_list, void* instance) {
        
        out_list = nullptr;
        return 0;
    }

    static void* ConstructorWithJson(const dodoe::Json& json_context) {
        auto* obj = new InstancedMeshRendererInstance();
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
        }
        return obj;
    }

    static dodoe::Json WriteJsonByName(void* instance) {
        auto* obj = static_cast<InstancedMeshRendererInstance*>(instance);
        dodoe::Json j = dodoe::Json::object();
        j["position"] = dodoe::Serializer::write(obj->position);
        j["rotation"] = dodoe::Serializer::write(obj->rotation);
        j["scale"] = dodoe::Serializer::write(obj->scale);
        j["color_tint"] = dodoe::Serializer::write(obj->color_tint);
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<InstancedMeshRendererInstance*>(instance)->position)>>;
                    static_cast<InstancedMeshRendererInstance*>(instance)->position = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<InstancedMeshRendererInstance*>(instance)->position);
                },
                []() -> const char* { return "InstancedMeshRendererInstance"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<InstancedMeshRendererInstance*>(instance)->rotation)>>;
                    static_cast<InstancedMeshRendererInstance*>(instance)->rotation = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<InstancedMeshRendererInstance*>(instance)->rotation);
                },
                []() -> const char* { return "InstancedMeshRendererInstance"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<InstancedMeshRendererInstance*>(instance)->scale)>>;
                    static_cast<InstancedMeshRendererInstance*>(instance)->scale = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<InstancedMeshRendererInstance*>(instance)->scale);
                },
                []() -> const char* { return "InstancedMeshRendererInstance"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<InstancedMeshRendererInstance*>(instance)->color_tint)>>;
                    static_cast<InstancedMeshRendererInstance*>(instance)->color_tint = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<InstancedMeshRendererInstance*>(instance)->color_tint);
                },
                []() -> const char* { return "InstancedMeshRendererInstance"; },
                []() -> const char* { return "color_tint"; },
                []() -> const char* { return "Color"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Color; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );

        

        
    }
};
class TypeInstancedMeshRendererComponentOperator {
public:
    static const char* TypeName() { return "InstancedMeshRendererComponent"; }

    static int GetBaseClassReflectionInstanceList(dodoe::ReflectionInstance*& out_list, void* instance) {
        
        out_list = nullptr;
        return 0;
    }

    static void* ConstructorWithJson(const dodoe::Json& json_context) {
        auto* obj = new InstancedMeshRendererComponent();
        if (json_context.is_object()) {
            if (json_context.contains("mesh")) {
                dodoe::Serializer::read(json_context.at("mesh"), obj->mesh);
            }
            if (json_context.contains("section_index")) {
                dodoe::Serializer::read(json_context.at("section_index"), obj->section_index);
            }
            if (json_context.contains("override_materials")) {
                dodoe::Serializer::read(json_context.at("override_materials"), obj->override_materials);
            }
            if (json_context.contains("mobility")) {
                dodoe::Serializer::read(json_context.at("mobility"), obj->mobility);
            }
            if (json_context.contains("visible")) {
                dodoe::Serializer::read(json_context.at("visible"), obj->visible);
            }
            if (json_context.contains("cast_shadow")) {
                dodoe::Serializer::read(json_context.at("cast_shadow"), obj->cast_shadow);
            }
            if (json_context.contains("instances")) {
                dodoe::Serializer::read(json_context.at("instances"), obj->instances);
            }
        }
        return obj;
    }

    static dodoe::Json WriteJsonByName(void* instance) {
        auto* obj = static_cast<InstancedMeshRendererComponent*>(instance);
        dodoe::Json j = dodoe::Json::object();
        j["mesh"] = dodoe::Serializer::write(obj->mesh);
        j["section_index"] = dodoe::Serializer::write(obj->section_index);
        j["override_materials"] = dodoe::Serializer::write(obj->override_materials);
        j["mobility"] = dodoe::Serializer::write(obj->mobility);
        j["visible"] = dodoe::Serializer::write(obj->visible);
        j["cast_shadow"] = dodoe::Serializer::write(obj->cast_shadow);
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<InstancedMeshRendererComponent*>(instance)->mesh)>>;
                    static_cast<InstancedMeshRendererComponent*>(instance)->mesh = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<InstancedMeshRendererComponent*>(instance)->mesh);
                },
                []() -> const char* { return "InstancedMeshRendererComponent"; },
                []() -> const char* { return "mesh"; },
                []() -> const char* { return "PPtr<Mesh>"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Ptr; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<InstancedMeshRendererComponent*>(instance)->section_index)>>;
                    static_cast<InstancedMeshRendererComponent*>(instance)->section_index = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<InstancedMeshRendererComponent*>(instance)->section_index);
                },
                []() -> const char* { return "InstancedMeshRendererComponent"; },
                []() -> const char* { return "section_index"; },
                []() -> const char* { return "Int32"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::I32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<InstancedMeshRendererComponent*>(instance)->override_materials)>>;
                    static_cast<InstancedMeshRendererComponent*>(instance)->override_materials = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<InstancedMeshRendererComponent*>(instance)->override_materials);
                },
                []() -> const char* { return "InstancedMeshRendererComponent"; },
                []() -> const char* { return "override_materials"; },
                []() -> const char* { return "DynamicArray<PPtr<Material>>"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Struct; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<InstancedMeshRendererComponent*>(instance)->mobility)>>;
                    static_cast<InstancedMeshRendererComponent*>(instance)->mobility = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<InstancedMeshRendererComponent*>(instance)->mobility);
                },
                []() -> const char* { return "InstancedMeshRendererComponent"; },
                []() -> const char* { return "mobility"; },
                []() -> const char* { return "PrimitiveMobility"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Enum; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<InstancedMeshRendererComponent*>(instance)->visible)>>;
                    static_cast<InstancedMeshRendererComponent*>(instance)->visible = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<InstancedMeshRendererComponent*>(instance)->visible);
                },
                []() -> const char* { return "InstancedMeshRendererComponent"; },
                []() -> const char* { return "visible"; },
                []() -> const char* { return "bool"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Bool; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<InstancedMeshRendererComponent*>(instance)->cast_shadow)>>;
                    static_cast<InstancedMeshRendererComponent*>(instance)->cast_shadow = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<InstancedMeshRendererComponent*>(instance)->cast_shadow);
                },
                []() -> const char* { return "InstancedMeshRendererComponent"; },
                []() -> const char* { return "cast_shadow"; },
                []() -> const char* { return "bool"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Bool; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<InstancedMeshRendererComponent*>(instance)->instances)>>;
                    static_cast<InstancedMeshRendererComponent*>(instance)->instances = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<InstancedMeshRendererComponent*>(instance)->instances);
                },
                []() -> const char* { return "InstancedMeshRendererComponent"; },
                []() -> const char* { return "instances"; },
                []() -> const char* { return "DynamicArray<InstancedMeshRendererInstance>"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Struct; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );

        

        
    }
};

inline void RegisterAllInstancedMeshRendererComponentReflection() {
    TypeInstancedMeshRendererInstanceOperator::Register();
    TypeInstancedMeshRendererComponentOperator::Register();
        dodoe::TypeMetaRegisterInterface::register2enummap(
            "PrimitiveMobility",
            dodoe::EnumValueList{
                { "Static", 0 },
                { "Stationary", 1 },
                { "Movable", 2 },
            });
}

} // namespace dodoe::TypeFieldReflectionOperator


