#pragma once

#include "runtime/core/meta/reflection/reflection.h"
#include "runtime/core/utils/json.h"
#include "runtime/core/meta/serializer/serializer.h"

#include "runtime\function\world\components\joint3d_component.h"

namespace dodoe::TypeFieldReflectionOperator {

class TypeJoint3DComponentOperator {
public:
    static const char* TypeName() { return "Joint3DComponent"; }

    static int GetBaseClassReflectionInstanceList(dodoe::ReflectionInstance*& out_list, void* instance) {
        
        out_list = nullptr;
        return 0;
    }

    static void* ConstructorWithJson(const dodoe::Json& json_context) {
        auto* obj = new Joint3DComponent();
        if (json_context.is_object()) {
            if (json_context.contains("type")) {
                
                dodoe::Serializer::read(json_context.at("type"), obj->type);
                
            }
            if (json_context.contains("target_entity")) {
                
                dodoe::Serializer::read(json_context.at("target_entity"), obj->target_entity);
                
            }
            if (json_context.contains("local_anchor_a")) {
                
                dodoe::Serializer::read(json_context.at("local_anchor_a"), obj->local_anchor_a);
                
            }
            if (json_context.contains("local_anchor_b")) {
                
                dodoe::Serializer::read(json_context.at("local_anchor_b"), obj->local_anchor_b);
                
            }
            if (json_context.contains("axis_a")) {
                
                dodoe::Serializer::read(json_context.at("axis_a"), obj->axis_a);
                
            }
            if (json_context.contains("axis_b")) {
                
                dodoe::Serializer::read(json_context.at("axis_b"), obj->axis_b);
                
            }
            if (json_context.contains("normal_a")) {
                
                dodoe::Serializer::read(json_context.at("normal_a"), obj->normal_a);
                
            }
            if (json_context.contains("normal_b")) {
                
                dodoe::Serializer::read(json_context.at("normal_b"), obj->normal_b);
                
            }
            if (json_context.contains("enable_limit")) {
                
                dodoe::Serializer::read(json_context.at("enable_limit"), obj->enable_limit);
                
            }
            if (json_context.contains("lower_limit")) {
                
                dodoe::Serializer::read(json_context.at("lower_limit"), obj->lower_limit);
                
            }
            if (json_context.contains("upper_limit")) {
                
                dodoe::Serializer::read(json_context.at("upper_limit"), obj->upper_limit);
                
            }
            if (json_context.contains("cone_angle")) {
                
                dodoe::Serializer::read(json_context.at("cone_angle"), obj->cone_angle);
                
            }
            if (json_context.contains("enable_motor")) {
                
                dodoe::Serializer::read(json_context.at("enable_motor"), obj->enable_motor);
                
            }
            if (json_context.contains("motor_velocity")) {
                
                dodoe::Serializer::read(json_context.at("motor_velocity"), obj->motor_velocity);
                
            }
            if (json_context.contains("motor_max_force")) {
                
                dodoe::Serializer::read(json_context.at("motor_max_force"), obj->motor_max_force);
                
            }
            if (json_context.contains("spring_frequency")) {
                
                dodoe::Serializer::read(json_context.at("spring_frequency"), obj->spring_frequency);
                
            }
            if (json_context.contains("spring_damping")) {
                
                dodoe::Serializer::read(json_context.at("spring_damping"), obj->spring_damping);
                
            }
            if (json_context.contains("break_impulse")) {
                
                dodoe::Serializer::read(json_context.at("break_impulse"), obj->break_impulse);
                
            }
            if (json_context.contains("collide_bodies")) {
                
                dodoe::Serializer::read(json_context.at("collide_bodies"), obj->collide_bodies);
                
            }
        }
        return obj;
    }

    static dodoe::Json WriteJsonByName(void* instance) {
        auto* obj = static_cast<Joint3DComponent*>(instance);
        dodoe::Json j = dodoe::Json::object();
        j["type"] = dodoe::Serializer::write(obj->type);
        j["target_entity"] = dodoe::Serializer::write(obj->target_entity);
        j["local_anchor_a"] = dodoe::Serializer::write(obj->local_anchor_a);
        j["local_anchor_b"] = dodoe::Serializer::write(obj->local_anchor_b);
        j["axis_a"] = dodoe::Serializer::write(obj->axis_a);
        j["axis_b"] = dodoe::Serializer::write(obj->axis_b);
        j["normal_a"] = dodoe::Serializer::write(obj->normal_a);
        j["normal_b"] = dodoe::Serializer::write(obj->normal_b);
        j["enable_limit"] = dodoe::Serializer::write(obj->enable_limit);
        j["lower_limit"] = dodoe::Serializer::write(obj->lower_limit);
        j["upper_limit"] = dodoe::Serializer::write(obj->upper_limit);
        j["cone_angle"] = dodoe::Serializer::write(obj->cone_angle);
        j["enable_motor"] = dodoe::Serializer::write(obj->enable_motor);
        j["motor_velocity"] = dodoe::Serializer::write(obj->motor_velocity);
        j["motor_max_force"] = dodoe::Serializer::write(obj->motor_max_force);
        j["spring_frequency"] = dodoe::Serializer::write(obj->spring_frequency);
        j["spring_damping"] = dodoe::Serializer::write(obj->spring_damping);
        j["break_impulse"] = dodoe::Serializer::write(obj->break_impulse);
        j["collide_bodies"] = dodoe::Serializer::write(obj->collide_bodies);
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<Joint3DComponent*>(instance)->type)>>;
                    static_cast<Joint3DComponent*>(instance)->type = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<Joint3DComponent*>(instance)->type);
                },
                []() -> const char* { return "Joint3DComponent"; },
                []() -> const char* { return "type"; },
                []() -> const char* { return "JointType"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<Joint3DComponent*>(instance)->target_entity)>>;
                    static_cast<Joint3DComponent*>(instance)->target_entity = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<Joint3DComponent*>(instance)->target_entity);
                },
                []() -> const char* { return "Joint3DComponent"; },
                []() -> const char* { return "target_entity"; },
                []() -> const char* { return "UUID"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Struct; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "TargetEntity");
                    out.emplace_back("CSharpType", "ulong");
                    out.emplace_back("Enable", "");
                    out.emplace_back("EntityReference", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<Joint3DComponent*>(instance)->local_anchor_a)>>;
                    static_cast<Joint3DComponent*>(instance)->local_anchor_a = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<Joint3DComponent*>(instance)->local_anchor_a);
                },
                []() -> const char* { return "Joint3DComponent"; },
                []() -> const char* { return "local_anchor_a"; },
                []() -> const char* { return "Vector3f"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Vec3; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "LocalAnchorA");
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<Joint3DComponent*>(instance)->local_anchor_b)>>;
                    static_cast<Joint3DComponent*>(instance)->local_anchor_b = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<Joint3DComponent*>(instance)->local_anchor_b);
                },
                []() -> const char* { return "Joint3DComponent"; },
                []() -> const char* { return "local_anchor_b"; },
                []() -> const char* { return "Vector3f"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Vec3; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "LocalAnchorB");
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<Joint3DComponent*>(instance)->axis_a)>>;
                    static_cast<Joint3DComponent*>(instance)->axis_a = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<Joint3DComponent*>(instance)->axis_a);
                },
                []() -> const char* { return "Joint3DComponent"; },
                []() -> const char* { return "axis_a"; },
                []() -> const char* { return "Vector3f"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Vec3; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "AxisA");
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<Joint3DComponent*>(instance)->axis_b)>>;
                    static_cast<Joint3DComponent*>(instance)->axis_b = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<Joint3DComponent*>(instance)->axis_b);
                },
                []() -> const char* { return "Joint3DComponent"; },
                []() -> const char* { return "axis_b"; },
                []() -> const char* { return "Vector3f"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Vec3; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "AxisB");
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<Joint3DComponent*>(instance)->normal_a)>>;
                    static_cast<Joint3DComponent*>(instance)->normal_a = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<Joint3DComponent*>(instance)->normal_a);
                },
                []() -> const char* { return "Joint3DComponent"; },
                []() -> const char* { return "normal_a"; },
                []() -> const char* { return "Vector3f"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Vec3; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "NormalA");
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<Joint3DComponent*>(instance)->normal_b)>>;
                    static_cast<Joint3DComponent*>(instance)->normal_b = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<Joint3DComponent*>(instance)->normal_b);
                },
                []() -> const char* { return "Joint3DComponent"; },
                []() -> const char* { return "normal_b"; },
                []() -> const char* { return "Vector3f"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Vec3; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "NormalB");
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<Joint3DComponent*>(instance)->enable_limit)>>;
                    static_cast<Joint3DComponent*>(instance)->enable_limit = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<Joint3DComponent*>(instance)->enable_limit);
                },
                []() -> const char* { return "Joint3DComponent"; },
                []() -> const char* { return "enable_limit"; },
                []() -> const char* { return "bool"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Bool; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "EnableLimit");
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<Joint3DComponent*>(instance)->lower_limit)>>;
                    static_cast<Joint3DComponent*>(instance)->lower_limit = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<Joint3DComponent*>(instance)->lower_limit);
                },
                []() -> const char* { return "Joint3DComponent"; },
                []() -> const char* { return "lower_limit"; },
                []() -> const char* { return "float"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::F32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "LowerLimit");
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<Joint3DComponent*>(instance)->upper_limit)>>;
                    static_cast<Joint3DComponent*>(instance)->upper_limit = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<Joint3DComponent*>(instance)->upper_limit);
                },
                []() -> const char* { return "Joint3DComponent"; },
                []() -> const char* { return "upper_limit"; },
                []() -> const char* { return "float"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::F32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "UpperLimit");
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<Joint3DComponent*>(instance)->cone_angle)>>;
                    static_cast<Joint3DComponent*>(instance)->cone_angle = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<Joint3DComponent*>(instance)->cone_angle);
                },
                []() -> const char* { return "Joint3DComponent"; },
                []() -> const char* { return "cone_angle"; },
                []() -> const char* { return "float"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::F32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "ConeAngle");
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<Joint3DComponent*>(instance)->enable_motor)>>;
                    static_cast<Joint3DComponent*>(instance)->enable_motor = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<Joint3DComponent*>(instance)->enable_motor);
                },
                []() -> const char* { return "Joint3DComponent"; },
                []() -> const char* { return "enable_motor"; },
                []() -> const char* { return "bool"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Bool; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "EnableMotor");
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<Joint3DComponent*>(instance)->motor_velocity)>>;
                    static_cast<Joint3DComponent*>(instance)->motor_velocity = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<Joint3DComponent*>(instance)->motor_velocity);
                },
                []() -> const char* { return "Joint3DComponent"; },
                []() -> const char* { return "motor_velocity"; },
                []() -> const char* { return "float"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::F32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "MotorVelocity");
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<Joint3DComponent*>(instance)->motor_max_force)>>;
                    static_cast<Joint3DComponent*>(instance)->motor_max_force = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<Joint3DComponent*>(instance)->motor_max_force);
                },
                []() -> const char* { return "Joint3DComponent"; },
                []() -> const char* { return "motor_max_force"; },
                []() -> const char* { return "float"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::F32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "MotorMaxForce");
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<Joint3DComponent*>(instance)->spring_frequency)>>;
                    static_cast<Joint3DComponent*>(instance)->spring_frequency = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<Joint3DComponent*>(instance)->spring_frequency);
                },
                []() -> const char* { return "Joint3DComponent"; },
                []() -> const char* { return "spring_frequency"; },
                []() -> const char* { return "float"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::F32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "SpringFrequency");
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<Joint3DComponent*>(instance)->spring_damping)>>;
                    static_cast<Joint3DComponent*>(instance)->spring_damping = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<Joint3DComponent*>(instance)->spring_damping);
                },
                []() -> const char* { return "Joint3DComponent"; },
                []() -> const char* { return "spring_damping"; },
                []() -> const char* { return "float"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::F32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "SpringDamping");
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<Joint3DComponent*>(instance)->break_impulse)>>;
                    static_cast<Joint3DComponent*>(instance)->break_impulse = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<Joint3DComponent*>(instance)->break_impulse);
                },
                []() -> const char* { return "Joint3DComponent"; },
                []() -> const char* { return "break_impulse"; },
                []() -> const char* { return "float"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::F32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "BreakImpulse");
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<Joint3DComponent*>(instance)->collide_bodies)>>;
                    static_cast<Joint3DComponent*>(instance)->collide_bodies = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<Joint3DComponent*>(instance)->collide_bodies);
                },
                []() -> const char* { return "Joint3DComponent"; },
                []() -> const char* { return "collide_bodies"; },
                []() -> const char* { return "bool"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Bool; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "CollideBodies");
                    out.emplace_back("CSharpType", "bool");
                    out.emplace_back("Enable", "");
                    out.emplace_back("Lua", "auto");
                    out.emplace_back("Python", "auto");
                }
            )
        );

        

        
    }
};

inline void RegisterAllJoint3dComponentReflection() {
    TypeJoint3DComponentOperator::Register();
        dodoe::TypeMetaRegisterInterface::register2enummap(
            "JointType",
            dodoe::EnumValueList{
                { "Fixed", 0 },
                { "Point", 1 },
                { "Distance", 2 },
                { "Hinge", 3 },
                { "Slider", 4 },
                { "SwingTwist", 5 },
            });
}

} // namespace dodoe::TypeFieldReflectionOperator


