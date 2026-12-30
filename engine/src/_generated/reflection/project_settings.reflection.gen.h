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
class TypeScene2DSettingsOperator {
public:
    static const char* TypeName() { return "Scene2DSettings"; }

    static int GetBaseClassReflectionInstanceList(dodoe::ReflectionInstance*& out_list, void* instance) {
        
        out_list = nullptr;
        return 0;
    }

    static void* ConstructorWithJson(const dodoe::Json& json_context) {
        auto* obj = new Scene2DSettings();
        if (json_context.is_object()) {
            if (json_context.contains("default_pixels_per_unit")) {
                
                dodoe::Serializer::read(json_context.at("default_pixels_per_unit"), obj->default_pixels_per_unit);
                
            }
        }
        return obj;
    }

    static dodoe::Json WriteJsonByName(void* instance) {
        auto* obj = static_cast<Scene2DSettings*>(instance);
        dodoe::Json j = dodoe::Json::object();
        j["default_pixels_per_unit"] = dodoe::Serializer::write(obj->default_pixels_per_unit);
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<Scene2DSettings*>(instance)->default_pixels_per_unit)>>;
                    static_cast<Scene2DSettings*>(instance)->default_pixels_per_unit = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<Scene2DSettings*>(instance)->default_pixels_per_unit);
                },
                []() -> const char* { return "Scene2DSettings"; },
                []() -> const char* { return "default_pixels_per_unit"; },
                []() -> const char* { return "Float"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::F32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                    out.emplace_back("Range", "1, 10000");
                    out.emplace_back("Tooltip", "Pixels per world unit for new textures, sprites and tilemaps");
                }
            )
        );

        

        
    }
};
class TypeApplicationSettingsOperator {
public:
    static const char* TypeName() { return "ApplicationSettings"; }

    static int GetBaseClassReflectionInstanceList(dodoe::ReflectionInstance*& out_list, void* instance) {
        
        out_list = nullptr;
        return 0;
    }

    static void* ConstructorWithJson(const dodoe::Json& json_context) {
        auto* obj = new ApplicationSettings();
        if (json_context.is_object()) {
            if (json_context.contains("name")) {
                
                dodoe::Serializer::read(json_context.at("name"), obj->name);
                
            }
            if (json_context.contains("app_mode")) {
                
                dodoe::Serializer::read(json_context.at("app_mode"), obj->app_mode);
                
            }
            if (json_context.contains("engine_mode")) {
                
                dodoe::Serializer::read(json_context.at("engine_mode"), obj->engine_mode);
                
            }
            if (json_context.contains("enable_script_system")) {
                
                dodoe::Serializer::read(json_context.at("enable_script_system"), obj->enable_script_system);
                
            }
        }
        return obj;
    }

    static dodoe::Json WriteJsonByName(void* instance) {
        auto* obj = static_cast<ApplicationSettings*>(instance);
        dodoe::Json j = dodoe::Json::object();
        j["name"] = dodoe::Serializer::write(obj->name);
        j["app_mode"] = dodoe::Serializer::write(obj->app_mode);
        j["engine_mode"] = dodoe::Serializer::write(obj->engine_mode);
        j["enable_script_system"] = dodoe::Serializer::write(obj->enable_script_system);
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ApplicationSettings*>(instance)->name)>>;
                    static_cast<ApplicationSettings*>(instance)->name = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ApplicationSettings*>(instance)->name);
                },
                []() -> const char* { return "ApplicationSettings"; },
                []() -> const char* { return "name"; },
                []() -> const char* { return "String"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::String; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ApplicationSettings*>(instance)->app_mode)>>;
                    static_cast<ApplicationSettings*>(instance)->app_mode = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ApplicationSettings*>(instance)->app_mode);
                },
                []() -> const char* { return "ApplicationSettings"; },
                []() -> const char* { return "app_mode"; },
                []() -> const char* { return "AppMode"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ApplicationSettings*>(instance)->engine_mode)>>;
                    static_cast<ApplicationSettings*>(instance)->engine_mode = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ApplicationSettings*>(instance)->engine_mode);
                },
                []() -> const char* { return "ApplicationSettings"; },
                []() -> const char* { return "engine_mode"; },
                []() -> const char* { return "EngineMode"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ApplicationSettings*>(instance)->enable_script_system)>>;
                    static_cast<ApplicationSettings*>(instance)->enable_script_system = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ApplicationSettings*>(instance)->enable_script_system);
                },
                []() -> const char* { return "ApplicationSettings"; },
                []() -> const char* { return "enable_script_system"; },
                []() -> const char* { return "Bool"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Bool; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );

        

        
    }
};
class TypeWindowSettingsOperator {
public:
    static const char* TypeName() { return "WindowSettings"; }

    static int GetBaseClassReflectionInstanceList(dodoe::ReflectionInstance*& out_list, void* instance) {
        
        out_list = nullptr;
        return 0;
    }

    static void* ConstructorWithJson(const dodoe::Json& json_context) {
        auto* obj = new WindowSettings();
        if (json_context.is_object()) {
            if (json_context.contains("width")) {
                
                dodoe::Serializer::read(json_context.at("width"), obj->width);
                
            }
            if (json_context.contains("height")) {
                
                dodoe::Serializer::read(json_context.at("height"), obj->height);
                
            }
            if (json_context.contains("resizeable")) {
                
                dodoe::Serializer::read(json_context.at("resizeable"), obj->resizeable);
                
            }
        }
        return obj;
    }

    static dodoe::Json WriteJsonByName(void* instance) {
        auto* obj = static_cast<WindowSettings*>(instance);
        dodoe::Json j = dodoe::Json::object();
        j["width"] = dodoe::Serializer::write(obj->width);
        j["height"] = dodoe::Serializer::write(obj->height);
        j["resizeable"] = dodoe::Serializer::write(obj->resizeable);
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<WindowSettings*>(instance)->width)>>;
                    static_cast<WindowSettings*>(instance)->width = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<WindowSettings*>(instance)->width);
                },
                []() -> const char* { return "WindowSettings"; },
                []() -> const char* { return "width"; },
                []() -> const char* { return "UInt32"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::U32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                    out.emplace_back("Range", "320, 7680");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<WindowSettings*>(instance)->height)>>;
                    static_cast<WindowSettings*>(instance)->height = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<WindowSettings*>(instance)->height);
                },
                []() -> const char* { return "WindowSettings"; },
                []() -> const char* { return "height"; },
                []() -> const char* { return "UInt32"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::U32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                    out.emplace_back("Range", "240, 4320");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<WindowSettings*>(instance)->resizeable)>>;
                    static_cast<WindowSettings*>(instance)->resizeable = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<WindowSettings*>(instance)->resizeable);
                },
                []() -> const char* { return "WindowSettings"; },
                []() -> const char* { return "resizeable"; },
                []() -> const char* { return "Bool"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Bool; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );

        

        
    }
};

inline void RegisterAllProjectSettingsReflection() {
    TypePhysicsSettingsOperator::Register();
    TypeScene2DSettingsOperator::Register();
    TypeApplicationSettingsOperator::Register();
    TypeWindowSettingsOperator::Register();
        dodoe::TypeMetaRegisterInterface::register2enummap(
            "AppMode",
            dodoe::EnumValueList{
                { "Game", 0 },
                { "Sandbox", 1 },
                { "Editor", 2 },
                { "Server", 3 },
            });
        dodoe::TypeMetaRegisterInterface::register2enummap(
            "EngineMode",
            dodoe::EnumValueList{
                { "Full", 0 },
                { "TwoD", 1 },
                { "GUI", 2 },
            });
}

} // namespace dodoe::TypeFieldReflectionOperator


