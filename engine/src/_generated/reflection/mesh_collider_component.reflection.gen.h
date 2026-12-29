#pragma once

#include "runtime/core/meta/reflection/reflection.h"
#include "runtime/core/utils/json.h"
#include "runtime/core/meta/serializer/serializer.h"

#include "runtime\function\world\components\mesh_collider_component.h"

namespace dodoe::TypeFieldReflectionOperator {

class TypeMeshColliderComponentOperator {
public:
    static const char* TypeName() { return "MeshColliderComponent"; }

    static int GetBaseClassReflectionInstanceList(dodoe::ReflectionInstance*& out_list, void* instance) {
        
        out_list = nullptr;
        return 0;
    }

    static void* ConstructorWithJson(const dodoe::Json& json_context) {
        auto* obj = new MeshColliderComponent();
        if (json_context.is_object()) {
            if (json_context.contains("mesh")) {
                
                dodoe::Serializer::read(json_context.at("mesh"), obj->mesh);
                
            }
            if (json_context.contains("convex")) {
                
                dodoe::Serializer::read(json_context.at("convex"), obj->convex);
                
            }
            if (json_context.contains("offset")) {
                
                dodoe::Serializer::read(json_context.at("offset"), obj->offset);
                
            }
            if (json_context.contains("rotation")) {
                
                dodoe::Serializer::read(json_context.at("rotation"), obj->rotation);
                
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
        auto* obj = static_cast<MeshColliderComponent*>(instance);
        dodoe::Json j = dodoe::Json::object();
        j["mesh"] = dodoe::Serializer::write(obj->mesh);
        j["convex"] = dodoe::Serializer::write(obj->convex);
        j["offset"] = dodoe::Serializer::write(obj->offset);
        j["rotation"] = dodoe::Serializer::write(obj->rotation);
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<MeshColliderComponent*>(instance)->mesh)>>;
                    static_cast<MeshColliderComponent*>(instance)->mesh = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<MeshColliderComponent*>(instance)->mesh);
                },
                []() -> const char* { return "MeshColliderComponent"; },
                []() -> const char* { return "mesh"; },
                []() -> const char* { return "PPtr<Mesh>"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Ptr; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "Mesh");
                    out.emplace_back("CSharpType", "Mesh");
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<MeshColliderComponent*>(instance)->convex)>>;
                    static_cast<MeshColliderComponent*>(instance)->convex = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<MeshColliderComponent*>(instance)->convex);
                },
                []() -> const char* { return "MeshColliderComponent"; },
                []() -> const char* { return "convex"; },
                []() -> const char* { return "bool"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Bool; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "Convex");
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<MeshColliderComponent*>(instance)->offset)>>;
                    static_cast<MeshColliderComponent*>(instance)->offset = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<MeshColliderComponent*>(instance)->offset);
                },
                []() -> const char* { return "MeshColliderComponent"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<MeshColliderComponent*>(instance)->rotation)>>;
                    static_cast<MeshColliderComponent*>(instance)->rotation = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<MeshColliderComponent*>(instance)->rotation);
                },
                []() -> const char* { return "MeshColliderComponent"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<MeshColliderComponent*>(instance)->is_sensor)>>;
                    static_cast<MeshColliderComponent*>(instance)->is_sensor = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<MeshColliderComponent*>(instance)->is_sensor);
                },
                []() -> const char* { return "MeshColliderComponent"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<MeshColliderComponent*>(instance)->layer)>>;
                    static_cast<MeshColliderComponent*>(instance)->layer = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<MeshColliderComponent*>(instance)->layer);
                },
                []() -> const char* { return "MeshColliderComponent"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<MeshColliderComponent*>(instance)->mask)>>;
                    static_cast<MeshColliderComponent*>(instance)->mask = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<MeshColliderComponent*>(instance)->mask);
                },
                []() -> const char* { return "MeshColliderComponent"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<MeshColliderComponent*>(instance)->density)>>;
                    static_cast<MeshColliderComponent*>(instance)->density = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<MeshColliderComponent*>(instance)->density);
                },
                []() -> const char* { return "MeshColliderComponent"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<MeshColliderComponent*>(instance)->friction)>>;
                    static_cast<MeshColliderComponent*>(instance)->friction = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<MeshColliderComponent*>(instance)->friction);
                },
                []() -> const char* { return "MeshColliderComponent"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<MeshColliderComponent*>(instance)->restitution)>>;
                    static_cast<MeshColliderComponent*>(instance)->restitution = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<MeshColliderComponent*>(instance)->restitution);
                },
                []() -> const char* { return "MeshColliderComponent"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<MeshColliderComponent*>(instance)->material)>>;
                    static_cast<MeshColliderComponent*>(instance)->material = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<MeshColliderComponent*>(instance)->material);
                },
                []() -> const char* { return "MeshColliderComponent"; },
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

inline void RegisterAllMeshColliderComponentReflection() {
    TypeMeshColliderComponentOperator::Register();

}

} // namespace dodoe::TypeFieldReflectionOperator


