// do@Redlive

#pragma once

#include "plugin_loader.h"

namespace dodoe {

    class ManagedPluginLoader final : public PluginModuleLoader {
        ScriptCallFn m_call;

    public:
        explicit ManagedPluginLoader(ScriptCallFn call) : m_call(call) {}

        [[nodiscard]] PluginModuleHandle load(const PluginModuleContext& context) const override;
        [[nodiscard]] UnorderedSet<String> scriptTools() const;
    };

} // dodoe
