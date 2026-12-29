#pragma once

#include "runtime/core/meta/reflection/reflection.h"
#include "runtime/core/utils/json.h"
#include "runtime/core/meta/serializer/serializer.h"

#include "runtime\core\project\project_settings.h"

namespace dodoe::TypeFieldReflectionOperator {

class TypePhysicsSettingsOperator {
public:
    static const char* TypeName() { return "PhysicsSettings"; }

    static int GetBaseClassReflectionInstanceList(dodoe::ReflectionInstance*& out_list, void* instance) {
        
        out_list = nullptr;
        return 0;
    }

    static void* ConstructorWithJson(const dodoe::Json& json_context) {
        auto* obj = new PhysicsSettings();
        if (json_context.is_object()) {
            if (json_context.contains("gravity")) {
                
                dodoe::Serializer::read(json_context.at("gravity"), obj->gravity);
                
            }
            if (json_context.contains("fixed_dt")) {
                
                dodoe::Serializer::read(json_context.at("fixed_dt"), obj->fixed_dt);
                
            }
            if (json_context.contains("worker_threads")) {
                
                dodoe::Serializer::read(json_context.at("worker_threads"), obj->worker_threads);
                
            }
            if (json_context.contains("sub_step_count_2d")) {
                
                dodoe::Serializer::read(json_context.at("sub_step_count_2d"), obj->sub_step_count_2d);
                
            }
            if (json_context.contains("max_sub_steps_2d")) {
                
                dodoe::Serializer::read(json_context.at("max_sub_steps_2d"), obj->max_sub_steps_2d);
                
            }
            if (json_context.contains("sub_step_count_3d")) {
                
                dodoe::Serializer::read(json_context.at("sub_step_count_3d"), obj->sub_step_count_3d);
                
            }
            if (json_context.contains("max_sub_steps_3d")) {
                
                dodoe::Serializer::read(json_context.at("max_sub_steps_3d"), obj->max_sub_steps_3d);
                
            }
        }
        return obj;
    }

    static dodoe::Json WriteJsonByName(void* instance) {
        auto* obj = static_cast<PhysicsSettings*>(instance);
        dodoe::Json j = dodoe::Json::object();
        j["gravity"] = dodoe::Serializer::write(obj->gravity);
        j["fixed_dt"] = dodoe::Serializer::write(obj->fixed_dt);
        j["worker_threads"] = dodoe::Serializer::write(obj->worker_threads);
        j["sub_step_count_2d"] = dodoe::Serializer::write(obj->sub_step_count_2d);
        j["max_sub_steps_2d"] = dodoe::Serializer::write(obj->max_sub_steps_2d);
        j["sub_step_count_3d"] = dodoe::Serializer::write(obj->sub_step_count_3d);
        j["max_sub_steps_3d"] = dodoe::Serializer::write(obj->max_sub_steps_3d);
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<PhysicsSettings*>(instance)->gravity)>>;
                    static_cast<PhysicsSettings*>(instance)->gravity = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<PhysicsSettings*>(instance)->gravity);
                },
                []() -> const char* { return "PhysicsSettings"; },
                []() -> const char* { return "gravity"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<PhysicsSettings*>(instance)->fixed_dt)>>;
                    static_cast<PhysicsSettings*>(instance)->fixed_dt = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<PhysicsSettings*>(instance)->fixed_dt);
                },
                []() -> const char* { return "PhysicsSettings"; },
                []() -> const char* { return "fixed_dt"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<PhysicsSettings*>(instance)->worker_threads)>>;
                    static_cast<PhysicsSettings*>(instance)->worker_threads = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<PhysicsSettings*>(instance)->worker_threads);
                },
                []() -> const char* { return "PhysicsSettings"; },
                []() -> const char* { return "worker_threads"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<PhysicsSettings*>(instance)->sub_step_count_2d)>>;
                    static_cast<PhysicsSettings*>(instance)->sub_step_count_2d = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<PhysicsSettings*>(instance)->sub_step_count_2d);
                },
                []() -> const char* { return "PhysicsSettings"; },
                []() -> const char* { return "sub_step_count_2d"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<PhysicsSettings*>(instance)->max_sub_steps_2d)>>;
                    static_cast<PhysicsSettings*>(instance)->max_sub_steps_2d = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<PhysicsSettings*>(instance)->max_sub_steps_2d);
                },
                []() -> const char* { return "PhysicsSettings"; },
                []() -> const char* { return "max_sub_steps_2d"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<PhysicsSettings*>(instance)->sub_step_count_3d)>>;
                    static_cast<PhysicsSettings*>(instance)->sub_step_count_3d = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<PhysicsSettings*>(instance)->sub_step_count_3d);
                },
                []() -> const char* { return "PhysicsSettings"; },
                []() -> const char* { return "sub_step_count_3d"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<PhysicsSettings*>(instance)->max_sub_steps_3d)>>;
                    static_cast<PhysicsSettings*>(instance)->max_sub_steps_3d = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<PhysicsSettings*>(instance)->max_sub_steps_3d);
                },
                []() -> const char* { return "PhysicsSettings"; },
                []() -> const char* { return "max_sub_steps_3d"; },
                []() -> const char* { return "Int32"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::I32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );

        

        
    }
};

inline void RegisterAllProjectSettingsReflection() {
    TypePhysicsSettingsOperator::Register();

}

} // namespace dodoe::TypeFieldReflectionOperator


