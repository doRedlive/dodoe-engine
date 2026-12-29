// do@Redlive

#pragma once

#include "plugin.h"

namespace dodoe {

    class PluginRegistry {
        DynamicArray<Scope<PluginInstance>> m_instances;

    public:
        ~PluginRegistry();
        [[nodiscard]] Bool contains(const String& id) const;
        [[nodiscard]] String dependentOf(const String& id) const;
        [[nodiscard]] Optional<Bool> invokeTool(const String& path) const;
        void appendTools(DynamicArray<String>& paths) const;
        void add(Scope<PluginInstance> instance, const UnorderedSet<String>& script_tools);
        void remove(const String& id);
        void reconcile(const PluginEntries& entries, Bool invalidate_managed);
        void clear();
        void dispatch(PluginEvent event, Float dt = 0);
    };

} // dodoe
