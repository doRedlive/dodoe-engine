#pragma once

#include "runtime/core/meta/reflection/reflection.h"
#include "runtime/core/utils/json.h"
#include "runtime/core/meta/serializer/serializer.h"

#include "runtime\function\world\components\rigidbody_component.h"

namespace dodoe::TypeFieldReflectionOperator {

class TypeRigidbodyComponentOperator {
public:
    static const char* TypeName() { return "RigidbodyComponent"; }

    static int GetBaseClassReflectionInstanceList(dodoe::ReflectionInstance*& out_list, void* instance) {
        
        out_list = nullptr;
        return 0;
    }

    static void* ConstructorWithJson(const dodoe::Json& json_context) {
        auto* obj = new RigidbodyComponent();
        if (json_context.is_object()) {
            if (json_context.contains("type")) {
                
                dodoe::Serializer::read(json_context.at("type"), obj->type);
                
            }
            if (json_context.contains("gravity_scale")) {
                
                dodoe::Serializer::read(json_context.at("gravity_scale"), obj->gravity_scale);
                
            }
            if (json_context.contains("linear_damping")) {
                
                dodoe::Serializer::read(json_context.at("linear_damping"), obj->linear_damping);
                
            }
            if (json_context.contains("angular_damping")) {
                
                dodoe::Serializer::read(json_context.at("angular_damping"), obj->angular_damping);
                
            }
            if (json_context.contains("mass_override")) {
                
                dodoe::Serializer::read(json_context.at("mass_override"), obj->mass_override);
                
            }
            if (json_context.contains("lock_rotation")) {
                
                dodoe::Serializer::read(json_context.at("lock_rotation"), obj->lock_rotation);
                
            }
            if (json_context.contains("is_bullet")) {
                
                dodoe::Serializer::read(json_context.at("is_bullet"), obj->is_bullet);
                
            }
            if (json_context.contains("enabled")) {
                
                dodoe::Serializer::read(json_context.at("enabled"), obj->enabled);
                
            }
            if (json_context.contains("motion_lock_flags")) {
                
                dodoe::Serializer::read(json_context.at("motion_lock_flags"), obj->motion_lock_flags);
                
            }
            if (json_context.contains("emit_contact_events")) {
                
                dodoe::Serializer::read(json_context.at("emit_contact_events"), obj->emit_contact_events);
                
            }
        }
        return obj;
    }

    static dodoe::Json WriteJsonByName(void* instance) {
        auto* obj = static_cast<RigidbodyComponent*>(instance);
        dodoe::Json j = dodoe::Json::object();
        j["type"] = dodoe::Serializer::write(obj->type);
        j["gravity_scale"] = dodoe::Serializer::write(obj->gravity_scale);
        j["linear_damping"] = dodoe::Serializer::write(obj->linear_damping);
        j["angular_damping"] = dodoe::Serializer::write(obj->angular_damping);
        j["mass_override"] = dodoe::Serializer::write(obj->mass_override);
        j["lock_rotation"] = dodoe::Serializer::write(obj->lock_rotation);
        j["is_bullet"] = dodoe::Serializer::write(obj->is_bullet);
        j["enabled"] = dodoe::Serializer::write(obj->enabled);
        j["motion_lock_flags"] = dodoe::Serializer::write(obj->motion_lock_flags);
        j["emit_contact_events"] = dodoe::Serializer::write(obj->emit_contact_events);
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<RigidbodyComponent*>(instance)->type)>>;
                    static_cast<RigidbodyComponent*>(instance)->type = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<RigidbodyComponent*>(instance)->type);
                },
                []() -> const char* { return "RigidbodyComponent"; },
                []() -> const char* { return "type"; },
                []() -> const char* { return "BodyType"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Enum; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                    out.emplace_back("Lua", "custom");
                    out.emplace_back("LuaCustom", "");
                    out.emplace_back("Python", "custom");
                    out.emplace_back("PythonCustom", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<RigidbodyComponent*>(instance)->gravity_scale)>>;
                    static_cast<RigidbodyComponent*>(instance)->gravity_scale = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<RigidbodyComponent*>(instance)->gravity_scale);
                },
                []() -> const char* { return "RigidbodyComponent"; },
                []() -> const char* { return "gravity_scale"; },
                []() -> const char* { return "float"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::F32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "GravityScale");
                    out.emplace_back("CSharpType", "float");
                    out.emplace_back("Enable", "");
                    out.emplace_back("Lua", "auto");
                    out.emplace_back("Python", "auto");
                    out.emplace_back("Range", "0,10");
                    out.emplace_back("Tooltip", "Multiplier for world gravity");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<RigidbodyComponent*>(instance)->linear_damping)>>;
                    static_cast<RigidbodyComponent*>(instance)->linear_damping = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<RigidbodyComponent*>(instance)->linear_damping);
                },
                []() -> const char* { return "RigidbodyComponent"; },
                []() -> const char* { return "linear_damping"; },
                []() -> const char* { return "float"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::F32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "LinearDamping");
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<RigidbodyComponent*>(instance)->angular_damping)>>;
                    static_cast<RigidbodyComponent*>(instance)->angular_damping = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<RigidbodyComponent*>(instance)->angular_damping);
                },
                []() -> const char* { return "RigidbodyComponent"; },
                []() -> const char* { return "angular_damping"; },
                []() -> const char* { return "float"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::F32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "AngularDamping");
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<RigidbodyComponent*>(instance)->mass_override)>>;
                    static_cast<RigidbodyComponent*>(instance)->mass_override = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<RigidbodyComponent*>(instance)->mass_override);
                },
                []() -> const char* { return "RigidbodyComponent"; },
                []() -> const char* { return "mass_override"; },
                []() -> const char* { return "float"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::F32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "MassOverride");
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<RigidbodyComponent*>(instance)->lock_rotation)>>;
                    static_cast<RigidbodyComponent*>(instance)->lock_rotation = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<RigidbodyComponent*>(instance)->lock_rotation);
                },
                []() -> const char* { return "RigidbodyComponent"; },
                []() -> const char* { return "lock_rotation"; },
                []() -> const char* { return "bool"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Bool; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "LockRotation");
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<RigidbodyComponent*>(instance)->is_bullet)>>;
                    static_cast<RigidbodyComponent*>(instance)->is_bullet = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<RigidbodyComponent*>(instance)->is_bullet);
                },
                []() -> const char* { return "RigidbodyComponent"; },
                []() -> const char* { return "is_bullet"; },
                []() -> const char* { return "bool"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Bool; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "IsBullet");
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<RigidbodyComponent*>(instance)->enabled)>>;
                    static_cast<RigidbodyComponent*>(instance)->enabled = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<RigidbodyComponent*>(instance)->enabled);
                },
                []() -> const char* { return "RigidbodyComponent"; },
                []() -> const char* { return "enabled"; },
                []() -> const char* { return "bool"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Bool; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "Enabled");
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<RigidbodyComponent*>(instance)->motion_lock_flags)>>;
                    static_cast<RigidbodyComponent*>(instance)->motion_lock_flags = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<RigidbodyComponent*>(instance)->motion_lock_flags);
                },
                []() -> const char* { return "RigidbodyComponent"; },
                []() -> const char* { return "motion_lock_flags"; },
                []() -> const char* { return "uint32_t"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::U32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "MotionLockFlags");
                    out.emplace_back("CSharpType", "uint");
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<RigidbodyComponent*>(instance)->emit_contact_events)>>;
                    static_cast<RigidbodyComponent*>(instance)->emit_contact_events = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<RigidbodyComponent*>(instance)->emit_contact_events);
                },
                []() -> const char* { return "RigidbodyComponent"; },
                []() -> const char* { return "emit_contact_events"; },
                []() -> const char* { return "bool"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Bool; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "EmitContactEvents");
                    out.emplace_back("CSharpType", "bool");
                    out.emplace_back("Enable", "");
                    out.emplace_back("Lua", "auto");
                    out.emplace_back("Python", "auto");
                }
            )
        );

        

        
    }
};

inline void RegisterAllRigidbodyComponentReflection() {
    TypeRigidbodyComponentOperator::Register();
        dodoe::TypeMetaRegisterInterface::register2enummap(
            "BodyType",
            dodoe::EnumValueList{
                { "Static", 0 },
                { "Dynamic", 1 },
                { "Kinematic", 2 },
            });
}

} // namespace dodoe::TypeFieldReflectionOperator


