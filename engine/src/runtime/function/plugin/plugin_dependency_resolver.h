// do@Redlive

#pragma once

#include "plugin_descriptor.h"

namespace dodoe {

    class PluginVersion {
        StaticArray<UInt32, 3> m_parts{};

    public:
        [[nodiscard]] static DODOE_API PluginVersion Parse(StringView text);
        [[nodiscard]] DODOE_API Bool matches(StringView requirement) const;
    };

    class PluginDependencyResolver {
        enum class VisitState { Visiting, Ready, Failed };

        PluginEntries& m_entries;
        OrderedMap<String, VisitState> m_states;
        DynamicArray<String> m_order;

    public:
        explicit PluginDependencyResolver(PluginEntries& entries) : m_entries(entries) {}
        [[nodiscard]] DODOE_API DynamicArray<String> resolve();

    private:
        Bool visit(PluginStatus& entry);
        Bool checkDependency(PluginStatus& entry, const String& id, const String& range);
    };

} // dodoe
