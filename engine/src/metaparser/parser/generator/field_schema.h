#pragma once

#include <string>
#include <unordered_map>

class Field;

namespace Generator
{
    // A script field can have a native proxy, automatic bindings, or custom adapters.
    struct FieldSchema
    {
        std::string name, cppType, reflectionType, csName, csType;
        std::string getter, setter;
        bool autoLua = false;
        bool autoPython = false;
        bool markDirty = false;
        std::unordered_map<std::string, std::string> attributes;

        std::string read(const std::string& receiver) const;
        std::string write(const std::string& receiver, const std::string& value) const;
    };

    bool isArrayType(const std::string& type);
    bool isComponentClass(const std::string& name);
    FieldSchema describeField(const Field& field);
}
