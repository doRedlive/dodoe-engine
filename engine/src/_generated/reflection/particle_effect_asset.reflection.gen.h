#pragma once

#include "runtime/core/meta/reflection/reflection.h"
#include "runtime/core/utils/json.h"
#include "runtime/core/meta/serializer/serializer.h"

#include "runtime\resource\asset\types\particle_effect_asset.h"

namespace dodoe::TypeFieldReflectionOperator {

class TypeParticleFloatRangeOperator {
public:
    static const char* TypeName() { return "ParticleFloatRange"; }

    static int GetBaseClassReflectionInstanceList(dodoe::ReflectionInstance*& out_list, void* instance) {
        
        out_list = nullptr;
        return 0;
    }

    static void* ConstructorWithJson(const dodoe::Json& json_context) {
        auto* obj = new ParticleFloatRange();
        if (json_context.is_object()) {
            if (json_context.contains("minimum")) {
                
                dodoe::Serializer::read(json_context.at("minimum"), obj->minimum);
                
            }
            if (json_context.contains("maximum")) {
                
                dodoe::Serializer::read(json_context.at("maximum"), obj->maximum);
                
            }
        }
        return obj;
    }

    static dodoe::Json WriteJsonByName(void* instance) {
        auto* obj = static_cast<ParticleFloatRange*>(instance);
        dodoe::Json j = dodoe::Json::object();
        j["minimum"] = dodoe::Serializer::write(obj->minimum);
        j["maximum"] = dodoe::Serializer::write(obj->maximum);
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleFloatRange*>(instance)->minimum)>>;
                    static_cast<ParticleFloatRange*>(instance)->minimum = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleFloatRange*>(instance)->minimum);
                },
                []() -> const char* { return "ParticleFloatRange"; },
                []() -> const char* { return "minimum"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleFloatRange*>(instance)->maximum)>>;
                    static_cast<ParticleFloatRange*>(instance)->maximum = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleFloatRange*>(instance)->maximum);
                },
                []() -> const char* { return "ParticleFloatRange"; },
                []() -> const char* { return "maximum"; },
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
class TypeParticleVector3RangeOperator {
public:
    static const char* TypeName() { return "ParticleVector3Range"; }

    static int GetBaseClassReflectionInstanceList(dodoe::ReflectionInstance*& out_list, void* instance) {
        
        out_list = nullptr;
        return 0;
    }

    static void* ConstructorWithJson(const dodoe::Json& json_context) {
        auto* obj = new ParticleVector3Range();
        if (json_context.is_object()) {
            if (json_context.contains("minimum")) {
                
                dodoe::Serializer::read(json_context.at("minimum"), obj->minimum);
                
            }
            if (json_context.contains("maximum")) {
                
                dodoe::Serializer::read(json_context.at("maximum"), obj->maximum);
                
            }
        }
        return obj;
    }

    static dodoe::Json WriteJsonByName(void* instance) {
        auto* obj = static_cast<ParticleVector3Range*>(instance);
        dodoe::Json j = dodoe::Json::object();
        j["minimum"] = dodoe::Serializer::write(obj->minimum);
        j["maximum"] = dodoe::Serializer::write(obj->maximum);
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleVector3Range*>(instance)->minimum)>>;
                    static_cast<ParticleVector3Range*>(instance)->minimum = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleVector3Range*>(instance)->minimum);
                },
                []() -> const char* { return "ParticleVector3Range"; },
                []() -> const char* { return "minimum"; },
                []() -> const char* { return "Vector3f"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Vec3; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleVector3Range*>(instance)->maximum)>>;
                    static_cast<ParticleVector3Range*>(instance)->maximum = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleVector3Range*>(instance)->maximum);
                },
                []() -> const char* { return "ParticleVector3Range"; },
                []() -> const char* { return "maximum"; },
                []() -> const char* { return "Vector3f"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Vec3; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );

        

        
    }
};
class TypeParticleColorKeyOperator {
public:
    static const char* TypeName() { return "ParticleColorKey"; }

    static int GetBaseClassReflectionInstanceList(dodoe::ReflectionInstance*& out_list, void* instance) {
        
        out_list = nullptr;
        return 0;
    }

    static void* ConstructorWithJson(const dodoe::Json& json_context) {
        auto* obj = new ParticleColorKey();
        if (json_context.is_object()) {
            if (json_context.contains("time")) {
                
                dodoe::Serializer::read(json_context.at("time"), obj->time);
                
            }
            if (json_context.contains("color")) {
                
                dodoe::Serializer::read(json_context.at("color"), obj->color);
                
            }
        }
        return obj;
    }

    static dodoe::Json WriteJsonByName(void* instance) {
        auto* obj = static_cast<ParticleColorKey*>(instance);
        dodoe::Json j = dodoe::Json::object();
        j["time"] = dodoe::Serializer::write(obj->time);
        j["color"] = dodoe::Serializer::write(obj->color);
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleColorKey*>(instance)->time)>>;
                    static_cast<ParticleColorKey*>(instance)->time = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleColorKey*>(instance)->time);
                },
                []() -> const char* { return "ParticleColorKey"; },
                []() -> const char* { return "time"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleColorKey*>(instance)->color)>>;
                    static_cast<ParticleColorKey*>(instance)->color = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleColorKey*>(instance)->color);
                },
                []() -> const char* { return "ParticleColorKey"; },
                []() -> const char* { return "color"; },
                []() -> const char* { return "Vector4f"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Vec4; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );

        

        
    }
};
class TypeParticleFloatKeyOperator {
public:
    static const char* TypeName() { return "ParticleFloatKey"; }

    static int GetBaseClassReflectionInstanceList(dodoe::ReflectionInstance*& out_list, void* instance) {
        
        out_list = nullptr;
        return 0;
    }

    static void* ConstructorWithJson(const dodoe::Json& json_context) {
        auto* obj = new ParticleFloatKey();
        if (json_context.is_object()) {
            if (json_context.contains("time")) {
                
                dodoe::Serializer::read(json_context.at("time"), obj->time);
                
            }
            if (json_context.contains("value")) {
                
                dodoe::Serializer::read(json_context.at("value"), obj->value);
                
            }
        }
        return obj;
    }

    static dodoe::Json WriteJsonByName(void* instance) {
        auto* obj = static_cast<ParticleFloatKey*>(instance);
        dodoe::Json j = dodoe::Json::object();
        j["time"] = dodoe::Serializer::write(obj->time);
        j["value"] = dodoe::Serializer::write(obj->value);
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleFloatKey*>(instance)->time)>>;
                    static_cast<ParticleFloatKey*>(instance)->time = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleFloatKey*>(instance)->time);
                },
                []() -> const char* { return "ParticleFloatKey"; },
                []() -> const char* { return "time"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleFloatKey*>(instance)->value)>>;
                    static_cast<ParticleFloatKey*>(instance)->value = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleFloatKey*>(instance)->value);
                },
                []() -> const char* { return "ParticleFloatKey"; },
                []() -> const char* { return "value"; },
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
class TypeParticleBurstOperator {
public:
    static const char* TypeName() { return "ParticleBurst"; }

    static int GetBaseClassReflectionInstanceList(dodoe::ReflectionInstance*& out_list, void* instance) {
        
        out_list = nullptr;
        return 0;
    }

    static void* ConstructorWithJson(const dodoe::Json& json_context) {
        auto* obj = new ParticleBurst();
        if (json_context.is_object()) {
            if (json_context.contains("time")) {
                
                dodoe::Serializer::read(json_context.at("time"), obj->time);
                
            }
            if (json_context.contains("count")) {
                
                dodoe::Serializer::read(json_context.at("count"), obj->count);
                
            }
            if (json_context.contains("probability")) {
                
                dodoe::Serializer::read(json_context.at("probability"), obj->probability);
                
            }
        }
        return obj;
    }

    static dodoe::Json WriteJsonByName(void* instance) {
        auto* obj = static_cast<ParticleBurst*>(instance);
        dodoe::Json j = dodoe::Json::object();
        j["time"] = dodoe::Serializer::write(obj->time);
        j["count"] = dodoe::Serializer::write(obj->count);
        j["probability"] = dodoe::Serializer::write(obj->probability);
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleBurst*>(instance)->time)>>;
                    static_cast<ParticleBurst*>(instance)->time = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleBurst*>(instance)->time);
                },
                []() -> const char* { return "ParticleBurst"; },
                []() -> const char* { return "time"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleBurst*>(instance)->count)>>;
                    static_cast<ParticleBurst*>(instance)->count = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleBurst*>(instance)->count);
                },
                []() -> const char* { return "ParticleBurst"; },
                []() -> const char* { return "count"; },
                []() -> const char* { return "UInt32"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::U32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleBurst*>(instance)->probability)>>;
                    static_cast<ParticleBurst*>(instance)->probability = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleBurst*>(instance)->probability);
                },
                []() -> const char* { return "ParticleBurst"; },
                []() -> const char* { return "probability"; },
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
class TypeParticleEventBindingOperator {
public:
    static const char* TypeName() { return "ParticleEventBinding"; }

    static int GetBaseClassReflectionInstanceList(dodoe::ReflectionInstance*& out_list, void* instance) {
        
        out_list = nullptr;
        return 0;
    }

    static void* ConstructorWithJson(const dodoe::Json& json_context) {
        auto* obj = new ParticleEventBinding();
        if (json_context.is_object()) {
            if (json_context.contains("event")) {
                
                dodoe::Serializer::read(json_context.at("event"), obj->event);
                
            }
            if (json_context.contains("target_emitter")) {
                
                dodoe::Serializer::read(json_context.at("target_emitter"), obj->target_emitter);
                
            }
            if (json_context.contains("burst_count")) {
                
                dodoe::Serializer::read(json_context.at("burst_count"), obj->burst_count);
                
            }
        }
        return obj;
    }

    static dodoe::Json WriteJsonByName(void* instance) {
        auto* obj = static_cast<ParticleEventBinding*>(instance);
        dodoe::Json j = dodoe::Json::object();
        j["event"] = dodoe::Serializer::write(obj->event);
        j["target_emitter"] = dodoe::Serializer::write(obj->target_emitter);
        j["burst_count"] = dodoe::Serializer::write(obj->burst_count);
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEventBinding*>(instance)->event)>>;
                    static_cast<ParticleEventBinding*>(instance)->event = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEventBinding*>(instance)->event);
                },
                []() -> const char* { return "ParticleEventBinding"; },
                []() -> const char* { return "event"; },
                []() -> const char* { return "ParticleEventKind"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEventBinding*>(instance)->target_emitter)>>;
                    static_cast<ParticleEventBinding*>(instance)->target_emitter = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEventBinding*>(instance)->target_emitter);
                },
                []() -> const char* { return "ParticleEventBinding"; },
                []() -> const char* { return "target_emitter"; },
                []() -> const char* { return "UUID"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Struct; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEventBinding*>(instance)->burst_count)>>;
                    static_cast<ParticleEventBinding*>(instance)->burst_count = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEventBinding*>(instance)->burst_count);
                },
                []() -> const char* { return "ParticleEventBinding"; },
                []() -> const char* { return "burst_count"; },
                []() -> const char* { return "UInt32"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::U32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );

        

        
    }
};
class TypeParticleEmitterDefinitionOperator {
public:
    static const char* TypeName() { return "ParticleEmitterDefinition"; }

    static int GetBaseClassReflectionInstanceList(dodoe::ReflectionInstance*& out_list, void* instance) {
        
        out_list = nullptr;
        return 0;
    }

    static void* ConstructorWithJson(const dodoe::Json& json_context) {
        auto* obj = new ParticleEmitterDefinition();
        if (json_context.is_object()) {
            if (json_context.contains("id")) {
                
                dodoe::Serializer::read(json_context.at("id"), obj->id);
                
            }
            if (json_context.contains("name")) {
                
                dodoe::Serializer::read(json_context.at("name"), obj->name);
                
            }
            if (json_context.contains("max_particles")) {
                
                dodoe::Serializer::read(json_context.at("max_particles"), obj->max_particles);
                
            }
            if (json_context.contains("space")) {
                
                dodoe::Serializer::read(json_context.at("space"), obj->space);
                
            }
            if (json_context.contains("shape")) {
                
                dodoe::Serializer::read(json_context.at("shape"), obj->shape);
                
            }
            if (json_context.contains("renderer")) {
                
                dodoe::Serializer::read(json_context.at("renderer"), obj->renderer);
                
            }
            if (json_context.contains("looping")) {
                
                dodoe::Serializer::read(json_context.at("looping"), obj->looping);
                
            }
            if (json_context.contains("duration")) {
                
                dodoe::Serializer::read(json_context.at("duration"), obj->duration);
                
            }
            if (json_context.contains("emission_rate")) {
                
                dodoe::Serializer::read(json_context.at("emission_rate"), obj->emission_rate);
                
            }
            if (json_context.contains("prewarm_seconds")) {
                
                dodoe::Serializer::read(json_context.at("prewarm_seconds"), obj->prewarm_seconds);
                
            }
            if (json_context.contains("bursts")) {
                
                dodoe::Serializer::read(json_context.at("bursts"), obj->bursts);
                
            }
            if (json_context.contains("shape_extent")) {
                
                dodoe::Serializer::read(json_context.at("shape_extent"), obj->shape_extent);
                
            }
            if (json_context.contains("shape_radius")) {
                
                dodoe::Serializer::read(json_context.at("shape_radius"), obj->shape_radius);
                
            }
            if (json_context.contains("cone_angle_degrees")) {
                
                dodoe::Serializer::read(json_context.at("cone_angle_degrees"), obj->cone_angle_degrees);
                
            }
            if (json_context.contains("lifetime")) {
                
                dodoe::Serializer::read(json_context.at("lifetime"), obj->lifetime);
                
            }
            if (json_context.contains("speed")) {
                
                dodoe::Serializer::read(json_context.at("speed"), obj->speed);
                
            }
            if (json_context.contains("size")) {
                
                dodoe::Serializer::read(json_context.at("size"), obj->size);
                
            }
            if (json_context.contains("rotation_degrees")) {
                
                dodoe::Serializer::read(json_context.at("rotation_degrees"), obj->rotation_degrees);
                
            }
            if (json_context.contains("direction")) {
                
                dodoe::Serializer::read(json_context.at("direction"), obj->direction);
                
            }
            if (json_context.contains("start_color")) {
                
                dodoe::Serializer::read(json_context.at("start_color"), obj->start_color);
                
            }
            if (json_context.contains("gravity")) {
                
                dodoe::Serializer::read(json_context.at("gravity"), obj->gravity);
                
            }
            if (json_context.contains("drag")) {
                
                dodoe::Serializer::read(json_context.at("drag"), obj->drag);
                
            }
            if (json_context.contains("restitution")) {
                
                dodoe::Serializer::read(json_context.at("restitution"), obj->restitution);
                
            }
            if (json_context.contains("collision_plane_y")) {
                
                dodoe::Serializer::read(json_context.at("collision_plane_y"), obj->collision_plane_y);
                
            }
            if (json_context.contains("collision_enabled")) {
                
                dodoe::Serializer::read(json_context.at("collision_enabled"), obj->collision_enabled);
                
            }
            if (json_context.contains("color_over_life")) {
                
                dodoe::Serializer::read(json_context.at("color_over_life"), obj->color_over_life);
                
            }
            if (json_context.contains("size_over_life")) {
                
                dodoe::Serializer::read(json_context.at("size_over_life"), obj->size_over_life);
                
            }
            if (json_context.contains("events")) {
                
                dodoe::Serializer::read(json_context.at("events"), obj->events);
                
            }
            if (json_context.contains("sprite")) {
                
                dodoe::Serializer::read(json_context.at("sprite"), obj->sprite);
                
            }
            if (json_context.contains("mesh")) {
                
                dodoe::Serializer::read(json_context.at("mesh"), obj->mesh);
                
            }
            if (json_context.contains("material")) {
                
                dodoe::Serializer::read(json_context.at("material"), obj->material);
                
            }
            if (json_context.contains("sorting_layer")) {
                
                dodoe::Serializer::read(json_context.at("sorting_layer"), obj->sorting_layer);
                
            }
            if (json_context.contains("order_in_layer")) {
                
                dodoe::Serializer::read(json_context.at("order_in_layer"), obj->order_in_layer);
                
            }
            if (json_context.contains("align_to_velocity")) {
                
                dodoe::Serializer::read(json_context.at("align_to_velocity"), obj->align_to_velocity);
                
            }
            if (json_context.contains("cast_shadows")) {
                
                dodoe::Serializer::read(json_context.at("cast_shadows"), obj->cast_shadows);
                
            }
        }
        return obj;
    }

    static dodoe::Json WriteJsonByName(void* instance) {
        auto* obj = static_cast<ParticleEmitterDefinition*>(instance);
        dodoe::Json j = dodoe::Json::object();
        j["id"] = dodoe::Serializer::write(obj->id);
        j["name"] = dodoe::Serializer::write(obj->name);
        j["max_particles"] = dodoe::Serializer::write(obj->max_particles);
        j["space"] = dodoe::Serializer::write(obj->space);
        j["shape"] = dodoe::Serializer::write(obj->shape);
        j["renderer"] = dodoe::Serializer::write(obj->renderer);
        j["looping"] = dodoe::Serializer::write(obj->looping);
        j["duration"] = dodoe::Serializer::write(obj->duration);
        j["emission_rate"] = dodoe::Serializer::write(obj->emission_rate);
        j["prewarm_seconds"] = dodoe::Serializer::write(obj->prewarm_seconds);
        j["bursts"] = dodoe::Serializer::write(obj->bursts);
        j["shape_extent"] = dodoe::Serializer::write(obj->shape_extent);
        j["shape_radius"] = dodoe::Serializer::write(obj->shape_radius);
        j["cone_angle_degrees"] = dodoe::Serializer::write(obj->cone_angle_degrees);
        j["lifetime"] = dodoe::Serializer::write(obj->lifetime);
        j["speed"] = dodoe::Serializer::write(obj->speed);
        j["size"] = dodoe::Serializer::write(obj->size);
        j["rotation_degrees"] = dodoe::Serializer::write(obj->rotation_degrees);
        j["direction"] = dodoe::Serializer::write(obj->direction);
        j["start_color"] = dodoe::Serializer::write(obj->start_color);
        j["gravity"] = dodoe::Serializer::write(obj->gravity);
        j["drag"] = dodoe::Serializer::write(obj->drag);
        j["restitution"] = dodoe::Serializer::write(obj->restitution);
        j["collision_plane_y"] = dodoe::Serializer::write(obj->collision_plane_y);
        j["collision_enabled"] = dodoe::Serializer::write(obj->collision_enabled);
        j["color_over_life"] = dodoe::Serializer::write(obj->color_over_life);
        j["size_over_life"] = dodoe::Serializer::write(obj->size_over_life);
        j["events"] = dodoe::Serializer::write(obj->events);
        j["sprite"] = dodoe::Serializer::write(obj->sprite);
        j["mesh"] = dodoe::Serializer::write(obj->mesh);
        j["material"] = dodoe::Serializer::write(obj->material);
        j["sorting_layer"] = dodoe::Serializer::write(obj->sorting_layer);
        j["order_in_layer"] = dodoe::Serializer::write(obj->order_in_layer);
        j["align_to_velocity"] = dodoe::Serializer::write(obj->align_to_velocity);
        j["cast_shadows"] = dodoe::Serializer::write(obj->cast_shadows);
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterDefinition*>(instance)->id)>>;
                    static_cast<ParticleEmitterDefinition*>(instance)->id = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterDefinition*>(instance)->id);
                },
                []() -> const char* { return "ParticleEmitterDefinition"; },
                []() -> const char* { return "id"; },
                []() -> const char* { return "UUID"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Struct; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterDefinition*>(instance)->name)>>;
                    static_cast<ParticleEmitterDefinition*>(instance)->name = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterDefinition*>(instance)->name);
                },
                []() -> const char* { return "ParticleEmitterDefinition"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterDefinition*>(instance)->max_particles)>>;
                    static_cast<ParticleEmitterDefinition*>(instance)->max_particles = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterDefinition*>(instance)->max_particles);
                },
                []() -> const char* { return "ParticleEmitterDefinition"; },
                []() -> const char* { return "max_particles"; },
                []() -> const char* { return "UInt32"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::U32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterDefinition*>(instance)->space)>>;
                    static_cast<ParticleEmitterDefinition*>(instance)->space = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterDefinition*>(instance)->space);
                },
                []() -> const char* { return "ParticleEmitterDefinition"; },
                []() -> const char* { return "space"; },
                []() -> const char* { return "ParticleSimulationSpace"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterDefinition*>(instance)->shape)>>;
                    static_cast<ParticleEmitterDefinition*>(instance)->shape = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterDefinition*>(instance)->shape);
                },
                []() -> const char* { return "ParticleEmitterDefinition"; },
                []() -> const char* { return "shape"; },
                []() -> const char* { return "ParticleShape"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterDefinition*>(instance)->renderer)>>;
                    static_cast<ParticleEmitterDefinition*>(instance)->renderer = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterDefinition*>(instance)->renderer);
                },
                []() -> const char* { return "ParticleEmitterDefinition"; },
                []() -> const char* { return "renderer"; },
                []() -> const char* { return "ParticleRendererKind"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterDefinition*>(instance)->looping)>>;
                    static_cast<ParticleEmitterDefinition*>(instance)->looping = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterDefinition*>(instance)->looping);
                },
                []() -> const char* { return "ParticleEmitterDefinition"; },
                []() -> const char* { return "looping"; },
                []() -> const char* { return "Bool"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Bool; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterDefinition*>(instance)->duration)>>;
                    static_cast<ParticleEmitterDefinition*>(instance)->duration = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterDefinition*>(instance)->duration);
                },
                []() -> const char* { return "ParticleEmitterDefinition"; },
                []() -> const char* { return "duration"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterDefinition*>(instance)->emission_rate)>>;
                    static_cast<ParticleEmitterDefinition*>(instance)->emission_rate = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterDefinition*>(instance)->emission_rate);
                },
                []() -> const char* { return "ParticleEmitterDefinition"; },
                []() -> const char* { return "emission_rate"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterDefinition*>(instance)->prewarm_seconds)>>;
                    static_cast<ParticleEmitterDefinition*>(instance)->prewarm_seconds = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterDefinition*>(instance)->prewarm_seconds);
                },
                []() -> const char* { return "ParticleEmitterDefinition"; },
                []() -> const char* { return "prewarm_seconds"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterDefinition*>(instance)->bursts)>>;
                    static_cast<ParticleEmitterDefinition*>(instance)->bursts = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterDefinition*>(instance)->bursts);
                },
                []() -> const char* { return "ParticleEmitterDefinition"; },
                []() -> const char* { return "bursts"; },
                []() -> const char* { return "DynamicArray<ParticleBurst>"; },
                []() -> bool { return true; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Array; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterDefinition*>(instance)->shape_extent)>>;
                    static_cast<ParticleEmitterDefinition*>(instance)->shape_extent = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterDefinition*>(instance)->shape_extent);
                },
                []() -> const char* { return "ParticleEmitterDefinition"; },
                []() -> const char* { return "shape_extent"; },
                []() -> const char* { return "Vector3f"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Vec3; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterDefinition*>(instance)->shape_radius)>>;
                    static_cast<ParticleEmitterDefinition*>(instance)->shape_radius = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterDefinition*>(instance)->shape_radius);
                },
                []() -> const char* { return "ParticleEmitterDefinition"; },
                []() -> const char* { return "shape_radius"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterDefinition*>(instance)->cone_angle_degrees)>>;
                    static_cast<ParticleEmitterDefinition*>(instance)->cone_angle_degrees = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterDefinition*>(instance)->cone_angle_degrees);
                },
                []() -> const char* { return "ParticleEmitterDefinition"; },
                []() -> const char* { return "cone_angle_degrees"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterDefinition*>(instance)->lifetime)>>;
                    static_cast<ParticleEmitterDefinition*>(instance)->lifetime = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterDefinition*>(instance)->lifetime);
                },
                []() -> const char* { return "ParticleEmitterDefinition"; },
                []() -> const char* { return "lifetime"; },
                []() -> const char* { return "ParticleFloatRange"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Struct; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterDefinition*>(instance)->speed)>>;
                    static_cast<ParticleEmitterDefinition*>(instance)->speed = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterDefinition*>(instance)->speed);
                },
                []() -> const char* { return "ParticleEmitterDefinition"; },
                []() -> const char* { return "speed"; },
                []() -> const char* { return "ParticleFloatRange"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Struct; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterDefinition*>(instance)->size)>>;
                    static_cast<ParticleEmitterDefinition*>(instance)->size = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterDefinition*>(instance)->size);
                },
                []() -> const char* { return "ParticleEmitterDefinition"; },
                []() -> const char* { return "size"; },
                []() -> const char* { return "ParticleFloatRange"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Struct; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterDefinition*>(instance)->rotation_degrees)>>;
                    static_cast<ParticleEmitterDefinition*>(instance)->rotation_degrees = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterDefinition*>(instance)->rotation_degrees);
                },
                []() -> const char* { return "ParticleEmitterDefinition"; },
                []() -> const char* { return "rotation_degrees"; },
                []() -> const char* { return "ParticleFloatRange"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Struct; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterDefinition*>(instance)->direction)>>;
                    static_cast<ParticleEmitterDefinition*>(instance)->direction = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterDefinition*>(instance)->direction);
                },
                []() -> const char* { return "ParticleEmitterDefinition"; },
                []() -> const char* { return "direction"; },
                []() -> const char* { return "ParticleVector3Range"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Struct; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterDefinition*>(instance)->start_color)>>;
                    static_cast<ParticleEmitterDefinition*>(instance)->start_color = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterDefinition*>(instance)->start_color);
                },
                []() -> const char* { return "ParticleEmitterDefinition"; },
                []() -> const char* { return "start_color"; },
                []() -> const char* { return "Vector4f"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Vec4; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterDefinition*>(instance)->gravity)>>;
                    static_cast<ParticleEmitterDefinition*>(instance)->gravity = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterDefinition*>(instance)->gravity);
                },
                []() -> const char* { return "ParticleEmitterDefinition"; },
                []() -> const char* { return "gravity"; },
                []() -> const char* { return "Vector3f"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Vec3; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterDefinition*>(instance)->drag)>>;
                    static_cast<ParticleEmitterDefinition*>(instance)->drag = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterDefinition*>(instance)->drag);
                },
                []() -> const char* { return "ParticleEmitterDefinition"; },
                []() -> const char* { return "drag"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterDefinition*>(instance)->restitution)>>;
                    static_cast<ParticleEmitterDefinition*>(instance)->restitution = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterDefinition*>(instance)->restitution);
                },
                []() -> const char* { return "ParticleEmitterDefinition"; },
                []() -> const char* { return "restitution"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterDefinition*>(instance)->collision_plane_y)>>;
                    static_cast<ParticleEmitterDefinition*>(instance)->collision_plane_y = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterDefinition*>(instance)->collision_plane_y);
                },
                []() -> const char* { return "ParticleEmitterDefinition"; },
                []() -> const char* { return "collision_plane_y"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterDefinition*>(instance)->collision_enabled)>>;
                    static_cast<ParticleEmitterDefinition*>(instance)->collision_enabled = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterDefinition*>(instance)->collision_enabled);
                },
                []() -> const char* { return "ParticleEmitterDefinition"; },
                []() -> const char* { return "collision_enabled"; },
                []() -> const char* { return "Bool"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Bool; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterDefinition*>(instance)->color_over_life)>>;
                    static_cast<ParticleEmitterDefinition*>(instance)->color_over_life = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterDefinition*>(instance)->color_over_life);
                },
                []() -> const char* { return "ParticleEmitterDefinition"; },
                []() -> const char* { return "color_over_life"; },
                []() -> const char* { return "DynamicArray<ParticleColorKey>"; },
                []() -> bool { return true; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Array; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterDefinition*>(instance)->size_over_life)>>;
                    static_cast<ParticleEmitterDefinition*>(instance)->size_over_life = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterDefinition*>(instance)->size_over_life);
                },
                []() -> const char* { return "ParticleEmitterDefinition"; },
                []() -> const char* { return "size_over_life"; },
                []() -> const char* { return "DynamicArray<ParticleFloatKey>"; },
                []() -> bool { return true; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Array; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterDefinition*>(instance)->events)>>;
                    static_cast<ParticleEmitterDefinition*>(instance)->events = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterDefinition*>(instance)->events);
                },
                []() -> const char* { return "ParticleEmitterDefinition"; },
                []() -> const char* { return "events"; },
                []() -> const char* { return "DynamicArray<ParticleEventBinding>"; },
                []() -> bool { return true; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Array; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterDefinition*>(instance)->sprite)>>;
                    static_cast<ParticleEmitterDefinition*>(instance)->sprite = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterDefinition*>(instance)->sprite);
                },
                []() -> const char* { return "ParticleEmitterDefinition"; },
                []() -> const char* { return "sprite"; },
                []() -> const char* { return "PPtr<Sprite>"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Ptr; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterDefinition*>(instance)->mesh)>>;
                    static_cast<ParticleEmitterDefinition*>(instance)->mesh = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterDefinition*>(instance)->mesh);
                },
                []() -> const char* { return "ParticleEmitterDefinition"; },
                []() -> const char* { return "mesh"; },
                []() -> const char* { return "PPtr<Mesh>"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Ptr; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterDefinition*>(instance)->material)>>;
                    static_cast<ParticleEmitterDefinition*>(instance)->material = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterDefinition*>(instance)->material);
                },
                []() -> const char* { return "ParticleEmitterDefinition"; },
                []() -> const char* { return "material"; },
                []() -> const char* { return "PPtr<Material>"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Ptr; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterDefinition*>(instance)->sorting_layer)>>;
                    static_cast<ParticleEmitterDefinition*>(instance)->sorting_layer = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterDefinition*>(instance)->sorting_layer);
                },
                []() -> const char* { return "ParticleEmitterDefinition"; },
                []() -> const char* { return "sorting_layer"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterDefinition*>(instance)->order_in_layer)>>;
                    static_cast<ParticleEmitterDefinition*>(instance)->order_in_layer = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterDefinition*>(instance)->order_in_layer);
                },
                []() -> const char* { return "ParticleEmitterDefinition"; },
                []() -> const char* { return "order_in_layer"; },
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterDefinition*>(instance)->align_to_velocity)>>;
                    static_cast<ParticleEmitterDefinition*>(instance)->align_to_velocity = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterDefinition*>(instance)->align_to_velocity);
                },
                []() -> const char* { return "ParticleEmitterDefinition"; },
                []() -> const char* { return "align_to_velocity"; },
                []() -> const char* { return "Bool"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Bool; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEmitterDefinition*>(instance)->cast_shadows)>>;
                    static_cast<ParticleEmitterDefinition*>(instance)->cast_shadows = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEmitterDefinition*>(instance)->cast_shadows);
                },
                []() -> const char* { return "ParticleEmitterDefinition"; },
                []() -> const char* { return "cast_shadows"; },
                []() -> const char* { return "Bool"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Bool; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );

        dodoe::TypeMetaRegisterInterface::register2arraymap(
            "DynamicArray<ParticleBurst>",
            new dodoe::ArrayFuncTuple(
                [](int index, void* instance, void* element_value) {
                    auto* vec = static_cast<DynamicArray<ParticleBurst>*>(instance);
                    (*vec)[index] = *static_cast<ParticleBurst*>(element_value);
                },
                [](int index, void* instance) -> void* {
                    auto* vec = static_cast<DynamicArray<ParticleBurst>*>(instance);
                    return &((*vec)[index]);
                },
                [](void* instance) -> int {
                    auto* vec = static_cast<DynamicArray<ParticleBurst>*>(instance);
                    return static_cast<int>(vec->size());
                },
                []() -> const char* { return "DynamicArray<ParticleBurst>"; },
                []() -> const char* { return "ParticleBurst"; }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2arraymap(
            "DynamicArray<ParticleColorKey>",
            new dodoe::ArrayFuncTuple(
                [](int index, void* instance, void* element_value) {
                    auto* vec = static_cast<DynamicArray<ParticleColorKey>*>(instance);
                    (*vec)[index] = *static_cast<ParticleColorKey*>(element_value);
                },
                [](int index, void* instance) -> void* {
                    auto* vec = static_cast<DynamicArray<ParticleColorKey>*>(instance);
                    return &((*vec)[index]);
                },
                [](void* instance) -> int {
                    auto* vec = static_cast<DynamicArray<ParticleColorKey>*>(instance);
                    return static_cast<int>(vec->size());
                },
                []() -> const char* { return "DynamicArray<ParticleColorKey>"; },
                []() -> const char* { return "ParticleColorKey"; }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2arraymap(
            "DynamicArray<ParticleEventBinding>",
            new dodoe::ArrayFuncTuple(
                [](int index, void* instance, void* element_value) {
                    auto* vec = static_cast<DynamicArray<ParticleEventBinding>*>(instance);
                    (*vec)[index] = *static_cast<ParticleEventBinding*>(element_value);
                },
                [](int index, void* instance) -> void* {
                    auto* vec = static_cast<DynamicArray<ParticleEventBinding>*>(instance);
                    return &((*vec)[index]);
                },
                [](void* instance) -> int {
                    auto* vec = static_cast<DynamicArray<ParticleEventBinding>*>(instance);
                    return static_cast<int>(vec->size());
                },
                []() -> const char* { return "DynamicArray<ParticleEventBinding>"; },
                []() -> const char* { return "ParticleEventBinding"; }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2arraymap(
            "DynamicArray<ParticleFloatKey>",
            new dodoe::ArrayFuncTuple(
                [](int index, void* instance, void* element_value) {
                    auto* vec = static_cast<DynamicArray<ParticleFloatKey>*>(instance);
                    (*vec)[index] = *static_cast<ParticleFloatKey*>(element_value);
                },
                [](int index, void* instance) -> void* {
                    auto* vec = static_cast<DynamicArray<ParticleFloatKey>*>(instance);
                    return &((*vec)[index]);
                },
                [](void* instance) -> int {
                    auto* vec = static_cast<DynamicArray<ParticleFloatKey>*>(instance);
                    return static_cast<int>(vec->size());
                },
                []() -> const char* { return "DynamicArray<ParticleFloatKey>"; },
                []() -> const char* { return "ParticleFloatKey"; }
            )
        );

        
    }
};
class TypeParticleEffectDefinitionOperator {
public:
    static const char* TypeName() { return "ParticleEffectDefinition"; }

    static int GetBaseClassReflectionInstanceList(dodoe::ReflectionInstance*& out_list, void* instance) {
        
        out_list = nullptr;
        return 0;
    }

    static void* ConstructorWithJson(const dodoe::Json& json_context) {
        auto* obj = new ParticleEffectDefinition();
        if (json_context.is_object()) {
            if (json_context.contains("version")) {
                
                dodoe::Serializer::read(json_context.at("version"), obj->version);
                
            }
            if (json_context.contains("emitters")) {
                
                dodoe::Serializer::read(json_context.at("emitters"), obj->emitters);
                
            }
        }
        return obj;
    }

    static dodoe::Json WriteJsonByName(void* instance) {
        auto* obj = static_cast<ParticleEffectDefinition*>(instance);
        dodoe::Json j = dodoe::Json::object();
        j["version"] = dodoe::Serializer::write(obj->version);
        j["emitters"] = dodoe::Serializer::write(obj->emitters);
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEffectDefinition*>(instance)->version)>>;
                    static_cast<ParticleEffectDefinition*>(instance)->version = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEffectDefinition*>(instance)->version);
                },
                []() -> const char* { return "ParticleEffectDefinition"; },
                []() -> const char* { return "version"; },
                []() -> const char* { return "UInt32"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::U32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<ParticleEffectDefinition*>(instance)->emitters)>>;
                    static_cast<ParticleEffectDefinition*>(instance)->emitters = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<ParticleEffectDefinition*>(instance)->emitters);
                },
                []() -> const char* { return "ParticleEffectDefinition"; },
                []() -> const char* { return "emitters"; },
                []() -> const char* { return "DynamicArray<ParticleEmitterDefinition>"; },
                []() -> bool { return true; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Array; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );

        dodoe::TypeMetaRegisterInterface::register2arraymap(
            "DynamicArray<ParticleEmitterDefinition>",
            new dodoe::ArrayFuncTuple(
                [](int index, void* instance, void* element_value) {
                    auto* vec = static_cast<DynamicArray<ParticleEmitterDefinition>*>(instance);
                    (*vec)[index] = *static_cast<ParticleEmitterDefinition*>(element_value);
                },
                [](int index, void* instance) -> void* {
                    auto* vec = static_cast<DynamicArray<ParticleEmitterDefinition>*>(instance);
                    return &((*vec)[index]);
                },
                [](void* instance) -> int {
                    auto* vec = static_cast<DynamicArray<ParticleEmitterDefinition>*>(instance);
                    return static_cast<int>(vec->size());
                },
                []() -> const char* { return "DynamicArray<ParticleEmitterDefinition>"; },
                []() -> const char* { return "ParticleEmitterDefinition"; }
            )
        );

        
    }
};

inline void RegisterAllParticleEffectAssetReflection() {
    TypeParticleFloatRangeOperator::Register();
    TypeParticleVector3RangeOperator::Register();
    TypeParticleColorKeyOperator::Register();
    TypeParticleFloatKeyOperator::Register();
    TypeParticleBurstOperator::Register();
    TypeParticleEventBindingOperator::Register();
    TypeParticleEmitterDefinitionOperator::Register();
    TypeParticleEffectDefinitionOperator::Register();
        dodoe::TypeMetaRegisterInterface::register2enummap(
            "ParticleEventKind",
            dodoe::EnumValueList{
                { "Birth", 0 },
                { "Death", 1 },
                { "Collision", 2 },
            });
        dodoe::TypeMetaRegisterInterface::register2enummap(
            "ParticleRendererKind",
            dodoe::EnumValueList{
                { "Sprite", 0 },
                { "Billboard", 1 },
                { "Mesh", 2 },
                { "Trail", 3 },
            });
        dodoe::TypeMetaRegisterInterface::register2enummap(
            "ParticleShape",
            dodoe::EnumValueList{
                { "Point", 0 },
                { "Circle", 1 },
                { "Sphere", 2 },
                { "Box", 3 },
                { "Cone", 4 },
            });
        dodoe::TypeMetaRegisterInterface::register2enummap(
            "ParticleSimulationSpace",
            dodoe::EnumValueList{
                { "Local", 0 },
                { "World", 1 },
            });
}

} // namespace dodoe::TypeFieldReflectionOperator


