#include "generator/field_schema.h"
#include "common/precompiled.h"

#include "generator/generator.h"
#include "language_types/class.h"
#include "language_types/enum_def.h"

#include <cctype>

namespace Generator
{
    void GeneratorInterface::prepareStatus(std::string path)
    {
        if (!fs::exists(path))
        {
            fs::create_directories(path);
        }
    }
    void GeneratorInterface::genClassRenderData(std::shared_ptr<Class> class_temp, Mustache::data& class_def)
    {
        class_def.set("class_name", class_temp->getClassName());
        class_def.set("class_base_class_size", std::to_string(class_temp->m_base_classes.size()));
        class_def.set("class_need_register", true);

        if (class_temp->m_base_classes.size() > 0)
        {
            Mustache::data class_base_class_defines(Mustache::data::type::list);
            class_def.set("class_has_base", true);
            for (int index = 0; index < class_temp->m_base_classes.size(); ++index)
            {
                Mustache::data class_base_class_def;
                class_base_class_def.set("class_base_class_name", class_temp->m_base_classes[index]->name);
                class_base_class_def.set("class_base_class_index", std::to_string(index));
                class_base_class_defines.push_back(class_base_class_def);
            }
            class_def.set("class_base_class_defines", class_base_class_defines);
        }

        Mustache::data class_field_defines = Mustache::data::type::list;
        genClassFieldRenderData(class_temp, class_field_defines);
        class_def.set("class_field_defines", class_field_defines);

        
        Mustache::data class_method_defines = Mustache::data::type::list;
        genClassMethodRenderData(class_temp, class_method_defines);
        class_def.set("class_method_defines", class_method_defines);
    }
    static std::string escapeStringLiteral(const std::string& input)
    {
        std::string out;
        out.reserve(input.size());
        for (char c : input)
        {
            if (c == '\\' || c == '"')
            {
                out.push_back('\\');
            }
            out.push_back(c);
        }
        return out;
    }

    void GeneratorInterface::genClassFieldRenderData(std::shared_ptr<Class> class_temp, Mustache::data& feild_defs)
    {
        for (auto& field : class_temp->m_fields)
        {
            if (!field->shouldCompile())
                continue;
            Mustache::data filed_define;

            filed_define.set("class_field_name", field->m_name);
            filed_define.set("class_field_type", field->m_type);
            const auto descriptor = describeField(*field);
            filed_define.set("field_setter", descriptor.setter);
            filed_define.set("field_has_setter", !descriptor.setter.empty());
            filed_define.set("field_mark_dirty", descriptor.markDirty);
            filed_define.set("class_field_write", descriptor.write(
                "static_cast<" + class_temp->getClassName() + "*>(instance)->", "*static_cast<FieldType*>(value)"));
            filed_define.set("class_field_display_name", field->m_display_name);
            filed_define.set("class_field_is_vector", descriptor.reflectionType == "Array");
            filed_define.set("class_field_type_token", descriptor.reflectionType);

            Mustache::data attr_defines(Mustache::data::type::list);
            const auto& properties = descriptor.attributes;
            std::vector<std::string> property_keys;
            property_keys.reserve(properties.size());
            for (const auto& [key, value] : properties)
            {
                property_keys.emplace_back(key);
            }
            std::sort(property_keys.begin(), property_keys.end());
            for (const auto& key : property_keys)
            {
                Mustache::data attr_def;
                attr_def.set("attr_key", key);
                attr_def.set("attr_value", escapeStringLiteral(properties.at(key)));
                attr_defines.push_back(attr_def);
            }
            filed_define.set("class_field_attr_defines", attr_defines);

            feild_defs.push_back(filed_define);
        }
    }

    void GeneratorInterface::genClassMethodRenderData(std::shared_ptr<Class> class_temp, Mustache::data& method_defs)
    {
       for (auto& method : class_temp->m_methods)
        {
            if (!method->shouldCompile())
                continue;
            Mustache::data method_define;

            method_define.set("class_method_name", method->m_name);   
            method_defs.push_back(method_define);
        }
    }
} // namespace Generator
