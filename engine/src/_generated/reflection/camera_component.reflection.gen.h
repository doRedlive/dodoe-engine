#pragma once

#include "runtime/core/meta/reflection/reflection.h"
#include "runtime/core/utils/json.h"
#include "runtime/core/meta/serializer/serializer.h"

#include "runtime\function\world\components\camera_component.h"

namespace dodoe::TypeFieldReflectionOperator {

class TypeCameraComponentOperator {
public:
    static const char* TypeName() { return "CameraComponent"; }

    static int GetBaseClassReflectionInstanceList(dodoe::ReflectionInstance*& out_list, void* instance) {
        
        out_list = nullptr;
        return 0;
    }

    static void* ConstructorWithJson(const dodoe::Json& json_context) {
        auto* obj = new CameraComponent();
        if (json_context.is_object()) {
            if (json_context.contains("type")) {
                
                dodoe::Serializer::read(json_context.at("type"), obj->type);
                obj->dirty = true;
            }
            if (json_context.contains("zoom")) {
                auto value = obj->zoom;
                dodoe::Serializer::read(json_context.at("zoom"), value);
                obj->setZoom(value);
                
            }
            if (json_context.contains("ortho_size")) {
                
                dodoe::Serializer::read(json_context.at("ortho_size"), obj->ortho_size);
                obj->dirty = true;
            }
            if (json_context.contains("fov")) {
                
                dodoe::Serializer::read(json_context.at("fov"), obj->fov);
                obj->dirty = true;
            }
            if (json_context.contains("near_plane")) {
                
                dodoe::Serializer::read(json_context.at("near_plane"), obj->near_plane);
                obj->dirty = true;
            }
            if (json_context.contains("far_plane")) {
                
                dodoe::Serializer::read(json_context.at("far_plane"), obj->far_plane);
                obj->dirty = true;
            }
            if (json_context.contains("background")) {
                
                dodoe::Serializer::read(json_context.at("background"), obj->background);
                obj->dirty = true;
            }
        }
        return obj;
    }

    static dodoe::Json WriteJsonByName(void* instance) {
        auto* obj = static_cast<CameraComponent*>(instance);
        dodoe::Json j = dodoe::Json::object();
        j["type"] = dodoe::Serializer::write(obj->type);
        j["zoom"] = dodoe::Serializer::write(obj->zoom);
        j["ortho_size"] = dodoe::Serializer::write(obj->ortho_size);
        j["fov"] = dodoe::Serializer::write(obj->fov);
        j["near_plane"] = dodoe::Serializer::write(obj->near_plane);
        j["far_plane"] = dodoe::Serializer::write(obj->far_plane);
        j["background"] = dodoe::Serializer::write(obj->background);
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<CameraComponent*>(instance)->type)>>;
                    static_cast<CameraComponent*>(instance)->type = *static_cast<FieldType*>(value); static_cast<CameraComponent*>(instance)->dirty = true;
                },
                [](void* instance) -> void* {
                    return &(static_cast<CameraComponent*>(instance)->type);
                },
                []() -> const char* { return "CameraComponent"; },
                []() -> const char* { return "type"; },
                []() -> const char* { return "CameraType"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<CameraComponent*>(instance)->zoom)>>;
                    static_cast<CameraComponent*>(instance)->setZoom(*static_cast<FieldType*>(value));
                },
                [](void* instance) -> void* {
                    return &(static_cast<CameraComponent*>(instance)->zoom);
                },
                []() -> const char* { return "CameraComponent"; },
                []() -> const char* { return "zoom"; },
                []() -> const char* { return "float"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::F32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "Zoom");
                    out.emplace_back("CSharpType", "float");
                    out.emplace_back("Enable", "");
                    out.emplace_back("Lua", "auto");
                    out.emplace_back("Python", "auto");
                    out.emplace_back("Setter", "setZoom");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<CameraComponent*>(instance)->ortho_size)>>;
                    static_cast<CameraComponent*>(instance)->ortho_size = *static_cast<FieldType*>(value); static_cast<CameraComponent*>(instance)->dirty = true;
                },
                [](void* instance) -> void* {
                    return &(static_cast<CameraComponent*>(instance)->ortho_size);
                },
                []() -> const char* { return "CameraComponent"; },
                []() -> const char* { return "ortho_size"; },
                []() -> const char* { return "float"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::F32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "OrthoSize");
                    out.emplace_back("CSharpType", "float");
                    out.emplace_back("Enable", "");
                    out.emplace_back("Lua", "auto");
                    out.emplace_back("MarkDirty", "true");
                    out.emplace_back("Python", "auto");
                    out.emplace_back("Range", "0.001,100000");
                    out.emplace_back("Tooltip", "Orthographic half-height in world units");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<CameraComponent*>(instance)->fov)>>;
                    static_cast<CameraComponent*>(instance)->fov = *static_cast<FieldType*>(value); static_cast<CameraComponent*>(instance)->dirty = true;
                },
                [](void* instance) -> void* {
                    return &(static_cast<CameraComponent*>(instance)->fov);
                },
                []() -> const char* { return "CameraComponent"; },
                []() -> const char* { return "fov"; },
                []() -> const char* { return "float"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::F32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "Fov");
                    out.emplace_back("CSharpType", "float");
                    out.emplace_back("Enable", "");
                    out.emplace_back("Lua", "auto");
                    out.emplace_back("MarkDirty", "true");
                    out.emplace_back("Python", "auto");
                    out.emplace_back("Range", "1,179");
                    out.emplace_back("Tooltip", "Vertical field of view in degrees");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<CameraComponent*>(instance)->near_plane)>>;
                    static_cast<CameraComponent*>(instance)->near_plane = *static_cast<FieldType*>(value); static_cast<CameraComponent*>(instance)->dirty = true;
                },
                [](void* instance) -> void* {
                    return &(static_cast<CameraComponent*>(instance)->near_plane);
                },
                []() -> const char* { return "CameraComponent"; },
                []() -> const char* { return "near_plane"; },
                []() -> const char* { return "float"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::F32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "NearPlane");
                    out.emplace_back("CSharpType", "float");
                    out.emplace_back("Enable", "");
                    out.emplace_back("Lua", "auto");
                    out.emplace_back("MarkDirty", "true");
                    out.emplace_back("Python", "auto");
                    out.emplace_back("Range", "0.001,1000");
                    out.emplace_back("Tooltip", "Near clipping distance");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<CameraComponent*>(instance)->far_plane)>>;
                    static_cast<CameraComponent*>(instance)->far_plane = *static_cast<FieldType*>(value); static_cast<CameraComponent*>(instance)->dirty = true;
                },
                [](void* instance) -> void* {
                    return &(static_cast<CameraComponent*>(instance)->far_plane);
                },
                []() -> const char* { return "CameraComponent"; },
                []() -> const char* { return "far_plane"; },
                []() -> const char* { return "float"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::F32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "FarPlane");
                    out.emplace_back("CSharpType", "float");
                    out.emplace_back("Enable", "");
                    out.emplace_back("Lua", "auto");
                    out.emplace_back("MarkDirty", "true");
                    out.emplace_back("Python", "auto");
                    out.emplace_back("Range", "1,100000");
                    out.emplace_back("Tooltip", "Far clipping distance");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<CameraComponent*>(instance)->background)>>;
                    static_cast<CameraComponent*>(instance)->background = *static_cast<FieldType*>(value); static_cast<CameraComponent*>(instance)->dirty = true;
                },
                [](void* instance) -> void* {
                    return &(static_cast<CameraComponent*>(instance)->background);
                },
                []() -> const char* { return "CameraComponent"; },
                []() -> const char* { return "background"; },
                []() -> const char* { return "Color"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Color; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "Background");
                    out.emplace_back("CSharpType", "Color");
                    out.emplace_back("Enable", "");
                    out.emplace_back("Lua", "auto");
                    out.emplace_back("MarkDirty", "true");
                    out.emplace_back("Python", "auto");
                }
            )
        );

        

        
    }
};

inline void RegisterAllCameraComponentReflection() {
    TypeCameraComponentOperator::Register();
        dodoe::TypeMetaRegisterInterface::register2enummap(
            "CameraType",
            dodoe::EnumValueList{
                { "None", 0 },
                { "Perspective", 1 },
                { "Orthographic", 2 },
            });
}

} // namespace dodoe::TypeFieldReflectionOperator


