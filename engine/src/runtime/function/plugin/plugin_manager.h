// do@Redlive

#pragma once

#include "plugin_catalog.h"
#include "plugin_loader.h"
#include "plugin_registry.h"

namespace dodoe {

    class PluginManager : public Managed<PluginManager, PluginHost> {
        friend class Managed<PluginManager, PluginHost>;

        PluginHost m_host;
        Scope<PluginLoader> m_loader;
        PluginCatalog m_catalog;
        PluginRegistry m_registry;
        Bool m_running{false};

    public:
        DODOE_API PluginManager();
        DODOE_API ~PluginManager();
        [[nodiscard]] DODOE_API PluginSnapshot snapshot() const;
        [[nodiscard]] DODOE_API Bool setEnabled(const String& id, Bool enabled, String& error);
        [[nodiscard]] DODOE_API Bool rescan(String& error);
        [[nodiscard]] DODOE_API Optional<Bool> invokeTool(const String& path) const;
        DODOE_API void appendTools(DynamicArray<String>& paths) const;

        DODOE_API void onRuntimeStart();
        DODOE_API void onRuntimeUpdate(Float dt);
        DODOE_API void onRuntimeFixedUpdate(Float dt);
        DODOE_API void onRuntimeFinalize();
        void beforeAssemblyReload();
        void afterAssemblyReload();

    private:
        DODOE_API Bool initialize(const PluginHost& host);
        DODOE_API void shutdown();
        Bool activate(PluginStatus& entry);
        void synchronize();
    };

} // dodoe
