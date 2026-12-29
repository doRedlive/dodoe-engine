#pragma once

#include "runtime/core/meta/reflection/reflection.h"
#include "runtime/core/utils/json.h"
#include "runtime/core/meta/serializer/serializer.h"

#include "runtime\function\world\components\cylinder_collider_component.h"

namespace dodoe::TypeFieldReflectionOperator {

class TypeCylinderColliderComponentOperator {
public:
    static const char* TypeName() { return "CylinderColliderComponent"; }

    static int GetBaseClassReflectionInstanceList(dodoe::ReflectionInstance*& out_list, void* instance) {
        
        out_list = nullptr;
        return 0;
    }

    static void* ConstructorWithJson(const dodoe::Json& json_context) {
        auto* obj = new CylinderColliderComponent();
        if (json_context.is_object()) {
            if (json_context.contains("offset")) {
                
                dodoe::Serializer::read(json_context.at("offset"), obj->offset);
                
            }
            if (json_context.contains("rotation")) {
                
                dodoe::Serializer::read(json_context.at("rotation"), obj->rotation);
                
            }
            if (json_context.contains("radius")) {
                
                dodoe::Serializer::read(json_context.at("radius"), obj->radius);
                
            }
            if (json_context.contains("half_height")) {
                
                dodoe::Serializer::read(json_context.at("half_height"), obj->half_height);
                
            }
            if (json_context.contains("is_sensor")) {
                
                dodoe::Serializer::read(json_context.at("is_sensor"), obj->is_sensor);
                
            }
            if (json_context.contains("layer")) {
                
                dodoe::Serializer::read(json_context.at("layer"), obj->layer);
                
            }
            if (json_context.contains("mask")) {
                
                dodoe::Serializer::read(json_context.at("mask"), obj->mask);
                
            }
            if (json_context.contains("density")) {
                
                dodoe::Serializer::read(json_context.at("density"), obj->density);
                
            }
            if (json_context.contains("friction")) {
                
                dodoe::Serializer::read(json_context.at("friction"), obj->friction);
                
            }
            if (json_context.contains("restitution")) {
                
                dodoe::Serializer::read(json_context.at("restitution"), obj->restitution);
                
            }
            if (json_context.contains("material")) {
                
                dodoe::Serializer::read(json_context.at("material"), obj->material);
                
            }
        }
        return obj;
    }

    static dodoe::Json WriteJsonByName(void* instance) {
        auto* obj = static_cast<CylinderColliderComponent*>(instance);
        dodoe::Json j = dodoe::Json::object();
        j["offset"] = dodoe::Serializer::write(obj->offset);
        j["rotation"] = dodoe::Serializer::write(obj->rotation);
        j["radius"] = dodoe::Serializer::write(obj->radius);
        j["half_height"] = dodoe::Serializer::write(obj->half_height);
        j["is_sensor"] = dodoe::Serializer::write(obj->is_sensor);
        j["layer"] = dodoe::Serializer::write(obj->layer);
        j["mask"] = dodoe::Serializer::write(obj->mask);
        j["density"] = dodoe::Serializer::write(obj->density);
        j["friction"] = dodoe::Serializer::write(obj->friction);
        j["restitution"] = dodoe::Serializer::write(obj->restitution);
        j["material"] = dodoe::Serializer::write(obj->material);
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<CylinderColliderComponent*>(instance)->offset)>>;
                    static_cast<CylinderColliderComponent*>(instance)->offset = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<CylinderColliderComponent*>(instance)->offset);
                },
                []() -> const char* { return "CylinderColliderComponent"; },
                []() -> const char* { return "offset"; },
                []() -> const char* { return "Vector3f"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Vec3; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "Offset");
                    out.emplace_back("CSharpType", "Vector3f");
                    out.emplace_back("Enable", "");
                    out.emplace_back("Lua", "auto");
                    out.emplace_back("Python", "auto");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<CylinderColliderComponent*>(instance)->rotation)>>;
                    static_cast<CylinderColliderComponent*>(instance)->rotation = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<CylinderColliderComponent*>(instance)->rotation);
                },
                []() -> const char* { return "CylinderColliderComponent"; },
                []() -> const char* { return "rotation"; },
                []() -> const char* { return "Vector3f"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Vec3; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "Rotation");
                    out.emplace_back("CSharpType", "Vector3f");
                    out.emplace_back("Enable", "");
                    out.emplace_back("Lua", "auto");
                    out.emplace_back("Python", "auto");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<CylinderColliderComponent*>(instance)->radius)>>;
                    static_cast<CylinderColliderComponent*>(instance)->radius = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<CylinderColliderComponent*>(instance)->radius);
                },
                []() -> const char* { return "CylinderColliderComponent"; },
                []() -> const char* { return "radius"; },
                []() -> const char* { return "float"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::F32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "Radius");
                    out.emplace_back("CSharpType", "float");
                    out.emplace_back("Enable", "");
                    out.emplace_back("Lua", "auto");
                    out.emplace_back("Python", "auto");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<CylinderColliderComponent*>(instance)->half_height)>>;
                    static_cast<CylinderColliderComponent*>(instance)->half_height = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<CylinderColliderComponent*>(instance)->half_height);
                },
                []() -> const char* { return "CylinderColliderComponent"; },
                []() -> const char* { return "half_height"; },
                []() -> const char* { return "float"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::F32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "HalfHeight");
                    out.emplace_back("CSharpType", "float");
                    out.emplace_back("Enable", "");
                    out.emplace_back("Lua", "auto");
                    out.emplace_back("Python", "auto");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<CylinderColliderComponent*>(instance)->is_sensor)>>;
                    static_cast<CylinderColliderComponent*>(instance)->is_sensor = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<CylinderColliderComponent*>(instance)->is_sensor);
                },
                []() -> const char* { return "CylinderColliderComponent"; },
                []() -> const char* { return "is_sensor"; },
                []() -> const char* { return "bool"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Bool; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "IsSensor");
                    out.emplace_back("CSharpType", "bool");
                    out.emplace_back("Enable", "");
                    out.emplace_back("Lua", "auto");
                    out.emplace_back("Python", "auto");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<CylinderColliderComponent*>(instance)->layer)>>;
                    static_cast<CylinderColliderComponent*>(instance)->layer = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<CylinderColliderComponent*>(instance)->layer);
                },
                []() -> const char* { return "CylinderColliderComponent"; },
                []() -> const char* { return "layer"; },
                []() -> const char* { return "uint32_t"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::U32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "Layer");
                    out.emplace_back("CSharpType", "uint");
                    out.emplace_back("Enable", "");
                    out.emplace_back("LayerMask", "");
                    out.emplace_back("Lua", "auto");
                    out.emplace_back("Python", "auto");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<CylinderColliderComponent*>(instance)->mask)>>;
                    static_cast<CylinderColliderComponent*>(instance)->mask = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<CylinderColliderComponent*>(instance)->mask);
                },
                []() -> const char* { return "CylinderColliderComponent"; },
                []() -> const char* { return "mask"; },
                []() -> const char* { return "uint32_t"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::U32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "Mask");
                    out.emplace_back("CSharpType", "uint");
                    out.emplace_back("Enable", "");
                    out.emplace_back("LayerMask", "");
                    out.emplace_back("Lua", "auto");
                    out.emplace_back("Python", "auto");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<CylinderColliderComponent*>(instance)->density)>>;
                    static_cast<CylinderColliderComponent*>(instance)->density = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<CylinderColliderComponent*>(instance)->density);
                },
                []() -> const char* { return "CylinderColliderComponent"; },
                []() -> const char* { return "density"; },
                []() -> const char* { return "float"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::F32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "Density");
                    out.emplace_back("CSharpType", "float");
                    out.emplace_back("Enable", "");
                    out.emplace_back("Lua", "auto");
                    out.emplace_back("Python", "auto");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<CylinderColliderComponent*>(instance)->friction)>>;
                    static_cast<CylinderColliderComponent*>(instance)->friction = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<CylinderColliderComponent*>(instance)->friction);
                },
                []() -> const char* { return "CylinderColliderComponent"; },
                []() -> const char* { return "friction"; },
                []() -> const char* { return "float"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::F32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "Friction");
                    out.emplace_back("CSharpType", "float");
                    out.emplace_back("Enable", "");
                    out.emplace_back("Lua", "auto");
                    out.emplace_back("Python", "auto");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<CylinderColliderComponent*>(instance)->restitution)>>;
                    static_cast<CylinderColliderComponent*>(instance)->restitution = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<CylinderColliderComponent*>(instance)->restitution);
                },
                []() -> const char* { return "CylinderColliderComponent"; },
                []() -> const char* { return "restitution"; },
                []() -> const char* { return "float"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::F32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "Restitution");
                    out.emplace_back("CSharpType", "float");
                    out.emplace_back("Enable", "");
                    out.emplace_back("Lua", "auto");
                    out.emplace_back("Python", "auto");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<CylinderColliderComponent*>(instance)->material)>>;
                    static_cast<CylinderColliderComponent*>(instance)->material = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<CylinderColliderComponent*>(instance)->material);
                },
                []() -> const char* { return "CylinderColliderComponent"; },
                []() -> const char* { return "material"; },
                []() -> const char* { return "PPtr<PhysicsMaterial>"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Ptr; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "Material");
                    out.emplace_back("CSharpType", "PhysicsMaterial");
                    out.emplace_back("Enable", "");
                }
            )
        );

        

        
    }
};

inline void RegisterAllCylinderColliderComponentReflection() {
    TypeCylinderColliderComponentOperator::Register();

}

} // namespace dodoe::TypeFieldReflectionOperator


