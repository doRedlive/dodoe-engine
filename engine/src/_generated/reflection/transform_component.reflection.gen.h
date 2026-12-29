#pragma once

#include "runtime/core/meta/reflection/reflection.h"
#include "runtime/core/utils/json.h"
#include "runtime/core/meta/serializer/serializer.h"

#include "runtime\function\world\components\transform_component.h"

namespace dodoe::TypeFieldReflectionOperator {

class TypeTransformComponentOperator {
public:
    static const char* TypeName() { return "TransformComponent"; }

    static int GetBaseClassReflectionInstanceList(dodoe::ReflectionInstance*& out_list, void* instance) {
        
        out_list = nullptr;
        return 0;
    }

    static void* ConstructorWithJson(const dodoe::Json& json_context) {
        auto* obj = new TransformComponent();
        if (json_context.is_object()) {
            if (json_context.contains("position")) {
                auto value = obj->position;
                dodoe::Serializer::read(json_context.at("position"), value);
                obj->setPosition(value);
                
            }
            if (json_context.contains("rotation")) {
                auto value = obj->rotation;
                dodoe::Serializer::read(json_context.at("rotation"), value);
                obj->setRotation(value);
                
            }
            if (json_context.contains("scale")) {
                auto value = obj->scale;
                dodoe::Serializer::read(json_context.at("scale"), value);
                obj->setScale(value);
                
            }
        }
        return obj;
    }

    static dodoe::Json WriteJsonByName(void* instance) {
        auto* obj = static_cast<TransformComponent*>(instance);
        dodoe::Json j = dodoe::Json::object();
        j["position"] = dodoe::Serializer::write(obj->position);
        j["rotation"] = dodoe::Serializer::write(obj->rotation);
        j["scale"] = dodoe::Serializer::write(obj->scale);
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<TransformComponent*>(instance)->position)>>;
                    static_cast<TransformComponent*>(instance)->setPosition(*static_cast<FieldType*>(value));
                },
                [](void* instance) -> void* {
                    return &(static_cast<TransformComponent*>(instance)->position);
                },
                []() -> const char* { return "TransformComponent"; },
                []() -> const char* { return "position"; },
                []() -> const char* { return "Vector3f"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Vec3; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "Position");
                    out.emplace_back("CSharpType", "Vector3f");
                    out.emplace_back("Enable", "");
                    out.emplace_back("Lua", "auto");
                    out.emplace_back("Python", "auto");
                    out.emplace_back("Setter", "setPosition");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<TransformComponent*>(instance)->rotation)>>;
                    static_cast<TransformComponent*>(instance)->setRotation(*static_cast<FieldType*>(value));
                },
                [](void* instance) -> void* {
                    return &(static_cast<TransformComponent*>(instance)->rotation);
                },
                []() -> const char* { return "TransformComponent"; },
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
                    out.emplace_back("Range", "0,360");
                    out.emplace_back("Setter", "setRotation");
                    out.emplace_back("Tooltip", "Euler angles (degrees)");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<TransformComponent*>(instance)->scale)>>;
                    static_cast<TransformComponent*>(instance)->setScale(*static_cast<FieldType*>(value));
                },
                [](void* instance) -> void* {
                    return &(static_cast<TransformComponent*>(instance)->scale);
                },
                []() -> const char* { return "TransformComponent"; },
                []() -> const char* { return "scale"; },
                []() -> const char* { return "Vector3f"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Vec3; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "Scale");
                    out.emplace_back("CSharpType", "Vector3f");
                    out.emplace_back("Enable", "");
                    out.emplace_back("Lua", "auto");
                    out.emplace_back("Python", "auto");
                    out.emplace_back("Setter", "setScale");
                }
            )
        );

        

        
    }
};

inline void RegisterAllTransformComponentReflection() {
    TypeTransformComponentOperator::Register();

}

} // namespace dodoe::TypeFieldReflectionOperator


