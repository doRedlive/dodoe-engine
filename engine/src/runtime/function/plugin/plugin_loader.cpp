// do@Redlive

#include "plugin_loader.h"
#include "managed_plugin_loader.h"
#include "native_plugin_loader.h"

#include <stdexcept>

namespace dodoe {

    PluginLoader::PluginLoader(const PluginHost& host)
        : m_host(host), m_native_loader(create_scope<NativePluginLoader>()),
          m_managed_loader(create_scope<ManagedPluginLoader>(host.call)) {
        registerLoader(PluginLanguage::Native, *m_native_loader);
        registerLoader(PluginLanguage::Managed, *m_managed_loader);
    }

    PluginLoader::~PluginLoader() = default;

    UnorderedSet<String> PluginLoader::reservedTools() const {
        return m_host.editor ? m_managed_loader->scriptTools() : UnorderedSet<String>{};
    }

    void PluginLoader::registerLoader(PluginLanguage language, const PluginModuleLoader& loader) {
        m_loaders.insert_or_assign(language, &loader);
    }

    PluginModuleHandle PluginLoader::loadModule(const PluginDescriptor& descriptor,
                                               const PluginModuleDesc& spec) const {
        const auto it = m_loaders.find(spec.language);
        if (it == m_loaders.end()) throw std::runtime_error("Plugin loader unavailable");

        const auto root = std::filesystem::canonical(descriptor.directory);
        const auto file = std::filesystem::canonical(root / spec.path);
        const auto relative = file.lexically_relative(root);
        if (relative.empty() || *relative.begin() == ".." || !std::filesystem::is_regular_file(file)) {
            throw std::runtime_error("Invalid module: " + PluginPathString(spec.path));
        }
        return it->second->load({descriptor, m_host.project_directory, file, spec.type});
    }

    Scope<PluginInstance> PluginLoader::load(const PluginDescriptor& descriptor) const {
        auto instance = create_scope<PluginInstance>(descriptor);
        for (auto type : {PluginModuleType::Runtime, PluginModuleType::Editor}) {
            if (type == PluginModuleType::Editor && !m_host.editor) continue;
            for (const auto& spec : descriptor.modules) {
                if (spec.type == type) instance->addModule(loadModule(descriptor, spec));
            }
        }
        return instance;
    }

} // dodoe
