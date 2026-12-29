#pragma once

#include "runtime/core/meta/reflection/reflection.h"
#include "runtime/core/utils/json.h"
#include "runtime/core/meta/serializer/serializer.h"

#include "runtime\function\world\components\particle_emitter_component.h"

namespace dodoe::TypeFieldReflectionOperator {

class TypeParticleEmitterComponentOperator {
public:
    static const char* TypeName() { return "ParticleEmitterComponent"; }

    static int GetBaseClassReflectionInstanceList(dodoe::ReflectionInstance*& out_list, void* instance) {
        
        out_list = nullptr;
        return 0;
    }

    static void* ConstructorWithJson(const dodoe::Json& json_context) {
        auto* obj = new ParticleEmitterComponent();
        if (json_context.is_object()) {
            if (json_context.contains("effect")) {
                
                dodoe::Serializer::read(json_context.at("effect"), obj->effect);
                obj->dirty = true;
            }
            if (json_context.contains("play_on_awake")) {
                
                dodoe::Serializer::read(json_context.at("play_on_awake"), obj->play_on_awake);
                obj->dirty = true;
            }
            if (json_context.contains("time_scale")) {
                
                dodoe::Serializer::read(json_context.at("time_scale"), obj->time_scale);
                obj->dirty = true;
            }
            if (json_context.contains("seed")) {
                
                dodoe::Serializer::read(json_context.at("seed"), obj->seed);
                obj->dirty = true;
            }
            if (json_context.contains("backend")) {
                
                dodoe::Serializer::read(json_context.at("backend"), obj->backend);
                obj->dirty = true;
            }
            if (json_context.contains("simulate_when_hidden")) {
                
                dodoe::Serializer::read(json_context.at("simulate_when_hidden"), obj->simulate_when_hidden);
                obj->dirty = true;
            }
        }
        return obj;
    }

    static dodoe::Json WriteJsonByName(void* instance) {
        auto* obj = static_cast<ParticleEmitterComponent*>(instance);
        dodoe::Json j = dodoe::Json::object();
        j["effect"] = dodoe::Serializer::write(obj->effect);
        j["play_on_awake"] = dodoe::Serializer::write(obj->play_on_awake);
        j["time_scale"] = dodoe::Serializer::write(obj->time_scale);
        j["seed"] = dodoe::Serializer::write(obj->seed);
        j["backend"] = dodoe::Serializer::write(obj->backend);
        j["simulate_when_hidden"] = dodoe::Serializer::write(obj->simulate_when_hidden);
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterComponent*>(instance)->effect)>>;
                    static_cast<ParticleEmitterComponent*>(instance)->effect = *static_cast<FieldType*>(value); static_cast<ParticleEmitterComponent*>(instance)->dirty = true;
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterComponent*>(instance)->effect);
                },
                []() -> const char* { return "ParticleEmitterComponent"; },
                []() -> const char* { return "effect"; },
                []() -> const char* { return "PPtr<ParticleEffect>"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Ptr; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "Effect");
                    out.emplace_back("CSharpType", "ParticleEffect");
                    out.emplace_back("Enable", "");
                    out.emplace_back("MarkDirty", "true");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterComponent*>(instance)->play_on_awake)>>;
                    static_cast<ParticleEmitterComponent*>(instance)->play_on_awake = *static_cast<FieldType*>(value); static_cast<ParticleEmitterComponent*>(instance)->dirty = true;
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterComponent*>(instance)->play_on_awake);
                },
                []() -> const char* { return "ParticleEmitterComponent"; },
                []() -> const char* { return "play_on_awake"; },
                []() -> const char* { return "Bool"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Bool; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "PlayOnAwake");
                    out.emplace_back("CSharpType", "bool");
                    out.emplace_back("Enable", "");
                    out.emplace_back("Lua", "auto");
                    out.emplace_back("MarkDirty", "true");
                    out.emplace_back("Python", "auto");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterComponent*>(instance)->time_scale)>>;
                    static_cast<ParticleEmitterComponent*>(instance)->time_scale = *static_cast<FieldType*>(value); static_cast<ParticleEmitterComponent*>(instance)->dirty = true;
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterComponent*>(instance)->time_scale);
                },
                []() -> const char* { return "ParticleEmitterComponent"; },
                []() -> const char* { return "time_scale"; },
                []() -> const char* { return "Float"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::F32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "TimeScale");
                    out.emplace_back("CSharpType", "float");
                    out.emplace_back("Enable", "");
                    out.emplace_back("Lua", "auto");
                    out.emplace_back("MarkDirty", "true");
                    out.emplace_back("Python", "auto");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterComponent*>(instance)->seed)>>;
                    static_cast<ParticleEmitterComponent*>(instance)->seed = *static_cast<FieldType*>(value); static_cast<ParticleEmitterComponent*>(instance)->dirty = true;
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterComponent*>(instance)->seed);
                },
                []() -> const char* { return "ParticleEmitterComponent"; },
                []() -> const char* { return "seed"; },
                []() -> const char* { return "UInt32"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::U32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "Seed");
                    out.emplace_back("CSharpType", "uint");
                    out.emplace_back("Enable", "");
                    out.emplace_back("Lua", "auto");
                    out.emplace_back("MarkDirty", "true");
                    out.emplace_back("Python", "auto");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterComponent*>(instance)->backend)>>;
                    static_cast<ParticleEmitterComponent*>(instance)->backend = *static_cast<FieldType*>(value); static_cast<ParticleEmitterComponent*>(instance)->dirty = true;
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterComponent*>(instance)->backend);
                },
                []() -> const char* { return "ParticleEmitterComponent"; },
                []() -> const char* { return "backend"; },
                []() -> const char* { return "ParticleBackendPolicy"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterComponent*>(instance)->simulate_when_hidden)>>;
                    static_cast<ParticleEmitterComponent*>(instance)->simulate_when_hidden = *static_cast<FieldType*>(value); static_cast<ParticleEmitterComponent*>(instance)->dirty = true;
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterComponent*>(instance)->simulate_when_hidden);
                },
                []() -> const char* { return "ParticleEmitterComponent"; },
                []() -> const char* { return "simulate_when_hidden"; },
                []() -> const char* { return "Bool"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Bool; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "SimulateWhenHidden");
                    out.emplace_back("CSharpType", "bool");
                    out.emplace_back("Enable", "");
                    out.emplace_back("Lua", "auto");
                    out.emplace_back("MarkDirty", "true");
                    out.emplace_back("Python", "auto");
                }
            )
        );

        

        
    }
};

inline void RegisterAllParticleEmitterComponentReflection() {
    TypeParticleEmitterComponentOperator::Register();
        dodoe::TypeMetaRegisterInterface::register2enummap(
            "ParticleBackendPolicy",
            dodoe::EnumValueList{
                { "Auto", 0 },
                { "ForceCPU", 1 },
                { "ForceGPU", 2 },
            });
}

} // namespace dodoe::TypeFieldReflectionOperator


