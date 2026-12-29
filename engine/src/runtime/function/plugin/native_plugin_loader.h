// do@Redlive

#pragma once

#include "plugin_loader.h"

#define DODOE_PLUGIN_HOST
#include "plugin_api.h"
#undef DODOE_PLUGIN_HOST

namespace dodoe {

    class NativePluginLoader final : public PluginModuleLoader {
    public:
        [[nodiscard]] PluginModuleHandle load(const PluginModuleContext& context) const override;

    private:
        [[nodiscard]] static DodoePluginEnableFn ResolveEntry(const FsPath& file);
    };

} // dodoe
