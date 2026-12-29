#pragma once

#include "runtime/core/meta/reflection/reflection.h"
#include "runtime/core/utils/json.h"
#include "runtime/core/meta/serializer/serializer.h"

#include "runtime\function\world\components\tag_component.h"

namespace dodoe::TypeFieldReflectionOperator {

class TypeTagComponentOperator {
public:
    static const char* TypeName() { return "TagComponent"; }

    static int GetBaseClassReflectionInstanceList(dodoe::ReflectionInstance*& out_list, void* instance) {
        
        out_list = nullptr;
        return 0;
    }

    static void* ConstructorWithJson(const dodoe::Json& json_context) {
        auto* obj = new TagComponent();
        if (json_context.is_object()) {
            if (json_context.contains("tag")) {
                auto value = obj->tag;
                dodoe::Serializer::read(json_context.at("tag"), value);
                obj->setTag(value);
                
            }
        }
        return obj;
    }

    static dodoe::Json WriteJsonByName(void* instance) {
        auto* obj = static_cast<TagComponent*>(instance);
        dodoe::Json j = dodoe::Json::object();
        j["tag"] = dodoe::Serializer::write(obj->tag);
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
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<TagComponent*>(instance)->tag)>>;
                    static_cast<TagComponent*>(instance)->setTag(*static_cast<FieldType*>(value));
                },
                [](void* instance) -> void* {
                    return &(static_cast<TagComponent*>(instance)->tag);
                },
                []() -> const char* { return "TagComponent"; },
                []() -> const char* { return "tag"; },
                []() -> const char* { return "String"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::String; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("CSharp", "Tag");
                    out.emplace_back("CSharpType", "string");
                    out.emplace_back("Enable", "");
                    out.emplace_back("Lua", "auto");
                    out.emplace_back("Python", "auto");
                    out.emplace_back("Setter", "setTag");
                    out.emplace_back("Tooltip", "Changing the tag also updates its hash");
                }
            )
        );

        

        
    }
};

inline void RegisterAllTagComponentReflection() {
    TypeTagComponentOperator::Register();

}

} // namespace dodoe::TypeFieldReflectionOperator


