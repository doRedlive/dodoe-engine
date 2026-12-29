// do@Redlive

#include "plugin_registry.h"

#include <stdexcept>

namespace dodoe {

    PluginRegistry::~PluginRegistry() {
        clear();
    }

    Bool PluginRegistry::contains(const String& id) const {
        for (const auto& instance : m_instances) {
            if (instance->id() == id) return true;
        }
        return false;
    }

    String PluginRegistry::dependentOf(const String& id) const {
        for (const auto& instance : m_instances) {
            if (instance->dependsOn(id)) return instance->id();
        }
        return {};
    }

    Optional<Bool> PluginRegistry::invokeTool(const String& path) const {
        for (const auto& instance : m_instances) {
            if (const auto result = instance->invokeTool(path)) return result;
        }
        return {};
    }

    void PluginRegistry::appendTools(DynamicArray<String>& paths) const {
        UnorderedSet<String> seen(paths.begin(), paths.end());
        DynamicArray<String> tools;
        for (const auto& instance : m_instances) instance->appendTools(tools);
        for (const auto& path : tools) {
            if (seen.insert(path).second) paths.push_back(path);
        }
    }

    void PluginRegistry::add(Scope<PluginInstance> instance, const UnorderedSet<String>& script_tools) {
        DynamicArray<String> paths;
        for (const auto& active : m_instances) active->appendTools(paths);
        const UnorderedSet<String> registered(paths.begin(), paths.end());
        paths.clear();
        instance->appendTools(paths);
        for (const auto& path : paths) {
            if (script_tools.contains(path) || registered.contains(path)) {
                throw std::runtime_error("Duplicate tool: " + path);
            }
        }
        m_instances.push_back(std::move(instance));
    }

    void PluginRegistry::remove(const String& id) {
        const auto it = std::find_if(m_instances.begin(), m_instances.end(), [&](const auto& instance) {
            return instance->id() == id;
        });
        if (it != m_instances.end()) m_instances.erase(it);
    }

    void PluginRegistry::reconcile(const PluginEntries& entries, Bool invalidate_managed) {
        UnorderedSet<String> retired;
        for (const auto& instance : m_instances) {
            const auto& desc = instance->descriptor();
            const auto it = entries.find(desc.id);
            if (it == entries.end() || !it->second.enabled || !it->second.valid ||
                !it->second.error.empty() || it->second.descriptor != desc) {
                retired.insert(desc.id);
                continue;
            }
            if (invalidate_managed && instance->dependsOnAssembly()) retired.insert(desc.id);
            for (const auto& [id, range] : desc.dependencies) {
                if (retired.contains(id)) retired.insert(desc.id);
            }
        }
        for (Size_t i = m_instances.size(); i > 0; --i) {
            if (retired.contains(m_instances[i - 1]->id())) m_instances.erase(m_instances.begin() + i - 1);
        }
    }

    void PluginRegistry::clear() {
        while (!m_instances.empty()) m_instances.pop_back();
    }

    void PluginRegistry::dispatch(PluginEvent event, Float dt) {
        if (event == PluginEvent::Stop) {
            for (auto it = m_instances.rbegin(); it != m_instances.rend(); ++it) (*it)->dispatch(event, dt);
        } else {
            for (const auto& instance : m_instances) instance->dispatch(event, dt);
        }
    }

} // dodoe
