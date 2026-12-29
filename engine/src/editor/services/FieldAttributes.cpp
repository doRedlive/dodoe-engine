// do@Redlive

#include "dopch.h"

#include "FieldAttributes.h"
#include "runtime/core/meta/reflection/reflection.h"
#include "runtime/core/utils/json.h"

namespace cakery {

FieldAttributeRegistry::FieldAttributeRegistry() = default;

void FieldAttributeRegistry::applyTo(dodoe::TypeMeta& meta, const String& typeName,
                                     const dodoe::Json& inspectors) {
    if (!inspectors.contains("fieldAttributes")) {
        return;
    }
    auto& attrs = inspectors["fieldAttributes"];
    for (auto it = attrs.begin(); it != attrs.end(); ++it) {
        const String prefix = typeName + ".";
        if (it.key().rfind(prefix, 0) != 0 || !it.value().is_object()) {
            continue;
        }
        const String fieldName(it.key().substr(prefix.size()).c_str());
        const auto& fa = it.value();
        if (fa.contains("Hidden") && fa["Hidden"].is_boolean() && fa["Hidden"].get<bool>()) {
            meta.set_field_attribute(fieldName.c_str(), "Hidden", "true");
        }
        if (fa.contains("Tooltip") && fa["Tooltip"].is_string()) {
            const String tooltip = fa["Tooltip"].get<String>();
            meta.set_field_attribute(fieldName.c_str(), "Tooltip", tooltip.c_str());
        }
        if (fa.contains("Range") && fa["Range"].is_array() && fa["Range"].size() == 2 &&
            fa["Range"][0].is_number() && fa["Range"][1].is_number()) {
            const String rangeStr = ToString(fa["Range"][0].get<float>()) + "," +
                                          ToString(fa["Range"][1].get<float>());
            meta.set_field_attribute(fieldName.c_str(), "Range", rangeStr.c_str());
        }
        if (fa.contains("ReadOnly") && fa["ReadOnly"].is_boolean() && fa["ReadOnly"].get<bool>()) {
            meta.set_field_attribute(fieldName.c_str(), "ReadOnly", "true");
        }
    }
}

} // namespace cakery
