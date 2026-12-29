// do@Redlive
#pragma once
#include "dopch.h"

namespace dodoe::ui_document {

    inline constexpr const char* kEvents[] = {
        "onClick", "onPointerEnter", "onPointerExit", "onPointerDown", "onPointerUp", "onValueChanged"
    };

    // Shared by the editor and the runtime. Validate before creating any controls.
    inline String Validate(const Json& document) {
        if (!document.contains("root")) return "Missing UI root";
        if (document.contains("controller") && !document["controller"].is_string())
            return "Expected a Lua module name for controller";
        UnorderedSet<String> ids;
        auto visit = [&](auto&& self, const Json& node) -> String {
            if (!node.contains("type") || !node["type"].is_string()) return "Missing control type";
            const String type = node["type"].get<String>();
            if (type != "Panel" && type != "Label" && type != "Button" && type != "Image" &&
                type != "StackLayout" && type != "GridLayout") return "Unknown UI control: " + type;
            if (node.contains("id") && !node["id"].is_string()) return "Invalid control ID";
            const String id = node.value("id", String{});
            if (!id.empty() && !ids.insert(id).second) return "Duplicate control ID: " + id;
            for (auto key : {"position", "size", "anchor_min", "anchor_max", "pivot"}) {
                if (!node.contains(key)) continue;
                const auto& v = node[key];
                if (!v.is_array() || v.size() != 2 || !v[0].is_number() || !v[1].is_number())
                    return "Invalid vector on " + id + ": " + key;
            }
            if (node.contains("props") && !node["props"].is_object()) return "Invalid properties on " + id;
            if (node.contains("events")) {
                const auto& events = node["events"];
                if (!events.is_object()) return "Invalid events on " + id;
                for (const auto& [name, listeners] : events.items()) {
                    if (id.empty() || (type != "Button" && type != "Image" && type != "Label") ||
                        !listeners.is_array() ||
                        std::find(std::begin(kEvents), std::end(kEvents), name) == std::end(kEvents))
                        return "Invalid UI event " + name + " on " + id;
                    if (name == "onValueChanged" && type != "Button") return "Value events require a button";
                    for (const auto& entry : listeners)
                        if (!entry.contains("method") || !entry["method"].is_string() ||
                            entry["method"].get<String>().empty()) return "Missing event method on " + id;
                }
            }
            if (node.contains("children")) {
                if (!node["children"].is_array()) return "Invalid children on " + id;
                for (const auto& child : node["children"])
                    if (auto error = self(self, child); !error.empty()) return error;
            }
            return {};
        };
        return visit(visit, document["root"]);
    }

} // namespace dodoe::ui_document
