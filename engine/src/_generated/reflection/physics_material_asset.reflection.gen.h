#pragma once

#include "runtime/core/meta/reflection/reflection.h"
#include "runtime/core/utils/json.h"
#include "runtime/core/meta/serializer/serializer.h"

#include "runtime\resource\asset\types\physics_material_asset.h"

namespace dodoe::TypeFieldReflectionOperator {

class TypePhysicsMaterialAssetOperator {
public:
    static const char* TypeName() { return "PhysicsMaterialAsset"; }

    static int GetBaseClassReflectionInstanceList(dodoe::ReflectionInstance*& out_list, void* instance) {
        out_list = new dodoe::ReflectionInstance[1];
        out_list[0] = dodoe::ReflectionInstance(
            dodoe::TypeMeta::newMetaFromName("Asset"),
            static_cast<Asset*>(static_cast<PhysicsMaterialAsset*>(instance))
        );
        return 1;
        
    }

    static void* ConstructorWithJson(const dodoe::Json& json_context) {
        auto* obj = new PhysicsMaterialAsset();
        if (json_context.is_object()) {
            if (json_context.contains("m_friction")) {
                
                dodoe::Serializer::read(json_context.at("m_friction"), obj->m_friction);
                
            }
            if (json_context.contains("m_restitution")) {
                
                dodoe::Serializer::read(json_context.at("m_restitution"), obj->m_restitution);
                
            }
            if (json_context.contains("m_friction_combine")) {
                
                dodoe::Serializer::read(json_context.at("m_friction_combine"), obj->m_friction_combine);
                
            }
            if (json_context.contains("m_restitution_combine")) {
                
                dodoe::Serializer::read(json_context.at("m_restitution_combine"), obj->m_restitution_combine);
                
            }
            if (json_context.contains("m_restitution_threshold")) {
                
                dodoe::Serializer::read(json_context.at("m_restitution_threshold"), obj->m_restitution_threshold);
                
            }
            if (json_context.contains("m_rolling_friction")) {
                
                dodoe::Serializer::read(json_context.at("m_rolling_friction"), obj->m_rolling_friction);
                
            }
        }
        return obj;
    }

    static dodoe::Json WriteJsonByName(void* instance) {
        auto* obj = static_cast<PhysicsMaterialAsset*>(instance);
        dodoe::Json j = dodoe::Json::object();
        j["m_friction"] = dodoe::Serializer::write(obj->m_friction);
        j["m_restitution"] = dodoe::Serializer::write(obj->m_restitution);
        j["m_friction_combine"] = dodoe::Serializer::write(obj->m_friction_combine);
        j["m_restitution_combine"] = dodoe::Serializer::write(obj->m_restitution_combine);
        j["m_restitution_threshold"] = dodoe::Serializer::write(obj->m_restitution_threshold);
        j["m_rolling_friction"] = dodoe::Serializer::write(obj->m_rolling_friction);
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<PhysicsMaterialAsset*>(instance)->m_friction)>>;
                    static_cast<PhysicsMaterialAsset*>(instance)->m_friction = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<PhysicsMaterialAsset*>(instance)->m_friction);
                },
                []() -> const char* { return "PhysicsMaterialAsset"; },
                []() -> const char* { return "m_friction"; },
                []() -> const char* { return "Float"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<PhysicsMaterialAsset*>(instance)->m_restitution)>>;
                    static_cast<PhysicsMaterialAsset*>(instance)->m_restitution = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<PhysicsMaterialAsset*>(instance)->m_restitution);
                },
                []() -> const char* { return "PhysicsMaterialAsset"; },
                []() -> const char* { return "m_restitution"; },
                []() -> const char* { return "Float"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<PhysicsMaterialAsset*>(instance)->m_friction_combine)>>;
                    static_cast<PhysicsMaterialAsset*>(instance)->m_friction_combine = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<PhysicsMaterialAsset*>(instance)->m_friction_combine);
                },
                []() -> const char* { return "PhysicsMaterialAsset"; },
                []() -> const char* { return "m_friction_combine"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<PhysicsMaterialAsset*>(instance)->m_restitution_combine)>>;
                    static_cast<PhysicsMaterialAsset*>(instance)->m_restitution_combine = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<PhysicsMaterialAsset*>(instance)->m_restitution_combine);
                },
                []() -> const char* { return "PhysicsMaterialAsset"; },
                []() -> const char* { return "m_restitution_combine"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<PhysicsMaterialAsset*>(instance)->m_restitution_threshold)>>;
                    static_cast<PhysicsMaterialAsset*>(instance)->m_restitution_threshold = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<PhysicsMaterialAsset*>(instance)->m_restitution_threshold);
                },
                []() -> const char* { return "PhysicsMaterialAsset"; },
                []() -> const char* { return "m_restitution_threshold"; },
                []() -> const char* { return "Float"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<PhysicsMaterialAsset*>(instance)->m_rolling_friction)>>;
                    static_cast<PhysicsMaterialAsset*>(instance)->m_rolling_friction = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<PhysicsMaterialAsset*>(instance)->m_rolling_friction);
                },
                []() -> const char* { return "PhysicsMaterialAsset"; },
                []() -> const char* { return "m_rolling_friction"; },
                []() -> const char* { return "Float"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::F32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );

        

        
    }
};

inline void RegisterAllPhysicsMaterialAssetReflection() {
    TypePhysicsMaterialAssetOperator::Register();

}

} // namespace dodoe::TypeFieldReflectionOperator


