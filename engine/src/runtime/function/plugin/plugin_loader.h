// do@Redlive

#pragma once

#include "plugin.h"
#include "runtime/function/script/script_command.h"

namespace dodoe {

    struct PluginHost {
        FsPath engine_directory;
        FsPath project_directory;
        ScriptCallFn call{nullptr};
        Bool editor{false};
    };

    struct PluginModuleContext {
        const PluginDescriptor& descriptor;
        const FsPath& project;
        FsPath file;
        PluginModuleType type;
    };

    class PluginModuleLoader {
    public:
        virtual ~PluginModuleLoader() = default;
        [[nodiscard]] virtual PluginModuleHandle load(const PluginModuleContext& context) const = 0;
    };

    class NativePluginLoader;
    class ManagedPluginLoader;

    class PluginLoader {
        const PluginHost& m_host;
        Scope<NativePluginLoader> m_native_loader;
        Scope<ManagedPluginLoader> m_managed_loader;
        OrderedMap<PluginLanguage, const PluginModuleLoader*> m_loaders;

    public:
        explicit PluginLoader(const PluginHost& host);
        ~PluginLoader();

        [[nodiscard]] UnorderedSet<String> reservedTools() const;
        [[nodiscard]] Scope<PluginInstance> load(const PluginDescriptor& descriptor) const;

    private:
        void registerLoader(PluginLanguage language, const PluginModuleLoader& loader);
        [[nodiscard]] PluginModuleHandle loadModule(const PluginDescriptor& descriptor,
                                                   const PluginModuleDesc& spec) const;
    };

} // dodoe
