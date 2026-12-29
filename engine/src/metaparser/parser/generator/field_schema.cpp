#include "common/precompiled.h"
#include "generator/field_schema.h"
#include "language_types/class.h"

#include <cctype>

namespace Generator
{
    bool isArrayType(const std::string& type)
    {
        return type.rfind("std::vector<", 0) == 0 || type.rfind("DynamicArray<", 0) == 0;
    }

    static std::string mapFieldTypeToken(const std::string& type_name)
    {
        static const std::map<std::string, std::string> scalar_map = {
            {"bool", "Bool"},
            {"Bool", "Bool"},
            {"int", "I32"},
            {"int32_t", "I32"},
            {"Int32", "I32"},
            {"uint32_t", "U32"},
            {"UInt32", "U32"},
            {"float", "F32"},
            {"Float", "F32"},
            {"double", "F64"},
            {"Double", "F64"},
            {"String", "String"},
            {"std::string", "String"},
            {"Vector2f", "Vec2"},
            {"Vector2i", "Vec2i"},
            {"Vector3f", "Vec3"},
            {"Vector3i", "Vec3i"},
            {"Vector4f", "Vec4"},
            {"Vector4i", "Vec4i"},
            {"Color", "Color"},
        };

        if (isArrayType(type_name))
        {
            return "Array";
        }
        if (type_name.rfind("PPtr<", 0) == 0)
        {
            return "Ptr";
        }
        if (g_enum_table.find(type_name) != g_enum_table.end())
        {
            return "Enum";
        }
        auto it = scalar_map.find(type_name);
        if (it != scalar_map.end())
        {
            return it->second;
        }
        return "Struct";
    }

    static std::string snakeToPascal(const std::string& snake)
    {
        std::string result;
        bool upper = true;
        for (size_t i = 0; i < snake.size(); ++i) {
            const auto c = static_cast<unsigned char>(snake[i]);
            if (c == '_') { upper = true; continue; }
            result += upper ? static_cast<char>(std::toupper(c)) : static_cast<char>(std::tolower(c));
            upper = false;
        }
        return result;
    }

    static std::string resolveCsType(const std::string& cppType, std::string& outCppType)
    {
        std::string t = cppType;
        if (t.find("const ") == 0) t = t.substr(6);
        while (!t.empty() && t.back() == '&') t.pop_back();
        while (!t.empty() && t.back() == ' ') t.pop_back();
        outCppType = t;

        if (t.find("PPtr<") == 0) {
            size_t s = 5, e = t.rfind('>');
            if (e != std::string::npos && e > s)
                return t.substr(s, e - s);
            return "";
        }
        if (t.find('<') != std::string::npos) return "";

        if (t == "float")  return "float";
        if (t == "int" || t == "int32_t" || t == "Int32")  return "int";
        if (t == "uint32_t" || t == "UInt32" || t == "unsigned int") return "uint";
        if (t == "uint64_t" || t == "UInt64" || t == "unsigned long long") return "ulong";
        if (t == "bool" || t == "Bool") return "bool";
        if (t == "Vector2i") return "Vector2i";
        if (t == "Vector2f") return "Vector2f";
        if (t == "Vector3i") return "Vector3i";
        if (t == "Vector3f") return "Vector3f";
        if (t == "Vector4i") return "Vector4i";
        if (t == "Vector4f") return "Vector4f";
        if (t == "Color") return "Color";
        if (t == "std::string" || t == "String") return "string";
        if (t == "Float")  return "float";
        if (t == "UUID") return "ulong";
        return "";
    }

    bool isComponentClass(const std::string& name)
    {
        const std::string suffix = "Component";
        return name.size() > suffix.size() &&
               name.compare(name.size() - suffix.size(), suffix.size(), suffix) == 0;
    }

    std::string FieldSchema::read(const std::string& receiver) const
    {
        return receiver + (getter.empty() ? name : getter + "()");
    }

    std::string FieldSchema::write(const std::string& receiver, const std::string& value) const
    {
        if (!setter.empty()) return receiver + setter + "(" + value + ");";
        const auto assign = receiver + name + " = " + value + ";";
        if (markDirty) return assign + " " + receiver + "dirty = true;";
        return assign;
    }

    FieldSchema describeField(const Field& field)
    {
        FieldSchema result;
        result.name = field.m_name;
        result.cppType = field.m_type;
        result.reflectionType = mapFieldTypeToken(field.m_type);
        result.attributes = field.getMetaData().getProperties();
        auto* owner = field.m_parent;
        if (!owner) return result;

        result.csName = snakeToPascal(field.m_name);
        const bool component = isComponentClass(owner->getClassName());
        if (component || owner->shouldScriptBind()) {
            for (const auto& method : owner->m_methods) {
                if (method->m_name == "get" + result.csName) result.getter = method->m_name;
                if (method->m_name == "set" + result.csName) result.setter = method->m_name;
            }
            if (component && result.setter.empty() && result.name != "dirty") {
                for (const auto& member : owner->m_fields) {
                    if (member->m_name == "dirty" && (member->m_type == "bool" || member->m_type == "Bool"))
                        result.markDirty = true;
                }
            }
        }

        auto& attrs = result.attributes;
        if (!result.setter.empty()) attrs["Setter"] = result.setter;
        if (result.markDirty) attrs["MarkDirty"] = "true";
        if (!owner->shouldScriptBind() || attrs.count("NoScript")) return result;

        result.csType = resolveCsType(field.m_type, result.cppType);
        const bool automatic = !result.csType.empty() && result.cppType != "UUID"
            && result.cppType.rfind("PPtr<", 0) != 0;
        result.autoLua = automatic && !attrs.count("LuaCustom");
        result.autoPython = automatic && !attrs.count("PythonCustom");
        if (!component) return result;
        if (result.autoLua || attrs.count("LuaCustom")) attrs["Lua"] = result.autoLua ? "auto" : "custom";
        if (result.autoPython || attrs.count("PythonCustom")) attrs["Python"] = result.autoPython ? "auto" : "custom";
        if (!result.csType.empty()) {
            attrs["CSharp"] = result.csName;
            attrs["CSharpType"] = result.csType;
        }
        return result;
    }
}
