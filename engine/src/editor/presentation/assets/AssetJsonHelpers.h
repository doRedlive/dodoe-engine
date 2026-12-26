// do@Redlive
#pragma once

#include "dopch.h"

#include "runtime/core/utils/json.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <initializer_list>

namespace cakery {

inline bool NearlyEqual(Float a, Float b)
{
    return std::fabs(a - b) <= 1.0e-5f;
}

inline Float ReadNumber(const Json& object, const char* key, Float fallback)
{
    if (!object.is_object() || !object.contains(key) || !object.at(key).is_number()) {
        return fallback;
    }
    return static_cast<Float>(object.at(key).get<double>());
}

inline int ReadInt(const Json& object, const char* key, int fallback)
{
    if (!object.is_object() || !object.contains(key)) {
        return fallback;
    }
    if (object.at(key).is_number_unsigned()) {
        return static_cast<int>(object.at(key).get<unsigned long long>());
    }
    if (object.at(key).is_number_integer()) {
        return object.at(key).get<int>();
    }
    if (object.at(key).is_number_float()) {
        return static_cast<int>(object.at(key).get<double>());
    }
    return fallback;
}

inline bool ReadBool(const Json& object, const char* key, bool fallback)
{
    if (!object.is_object() || !object.contains(key) || !object.at(key).is_boolean()) {
        return fallback;
    }
    return object.at(key).get<bool>();
}

inline String ReadString(const Json& object, const char* key)
{
    if (!object.is_object() || !object.contains(key) || !object.at(key).is_string()) {
        return {};
    }
    return String(object.at(key).get<std::string>());
}

inline UInt64 ReadU64(const Json& object, const char* key)
{
    if (!object.is_object() || !object.contains(key)) {
        return 0;
    }
    if (object.at(key).is_number_unsigned()) {
        return static_cast<UInt64>(object.at(key).get<unsigned long long>());
    }
    if (object.at(key).is_number_integer()) {
        const long long value = object.at(key).get<long long>();
        return value > 0 ? static_cast<UInt64>(value) : 0;
    }
    return 0;
}

inline std::string NormalizedExtension(const String& extension)
{
    std::string suffix(extension.c_str(), extension.size());
    if (!suffix.empty() && suffix.front() == '.') {
        suffix.erase(suffix.begin());
    }
    std::transform(suffix.begin(), suffix.end(), suffix.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return suffix;
}

inline bool ExtensionMatches(const String& extension, std::initializer_list<const char*> candidates)
{
    const std::string suffix = NormalizedExtension(extension);
    for (const char* candidate : candidates) {
        if (suffix == candidate) {
            return true;
        }
    }
    return false;
}

} // namespace cakery
