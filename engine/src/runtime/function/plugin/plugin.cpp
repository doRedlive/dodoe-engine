// do@Redlive

#include "plugin.h"

#include <stdexcept>

namespace dodoe {

    void PluginModule::registerTool(const String& path) {
        if (path.empty() || path.front() == '/' || path.back() == '/' || path.find("//") != String::npos) {
            throw std::runtime_error("Invalid plugin tool path: " + path);
        }
        m_tools.push_back(path);
    }

    void PluginModule::dispatch(PluginEvent event, Float dt) {
        if (m_type == PluginModuleType::Runtime) onRuntimeEvent(event, dt);
    }

    PluginInstance::~PluginInstance() {
        m_tools.clear();
        while (!m_modules.empty()) m_modules.pop_back();
    }

    Bool PluginInstance::dependsOn(const String& id) const {
        return m_descriptor.dependencies.contains(id);
    }

    Bool PluginInstance::dependsOnAssembly() const {
        for (const auto& module : m_modules) {
            if (module->dependsOnAssembly()) return true;
        }
        return false;
    }

    Optional<Bool> PluginInstance::invokeTool(const String& path) const {
        const auto it = m_tools.find(path);
        if (it == m_tools.end()) return {};
        const auto& tool = it->second;
        return tool.owner->invokeTool(tool.index);
    }

    void PluginInstance::appendTools(DynamicArray<String>& paths) const {
        for (const auto& [path, tool] : m_tools) paths.push_back(path);
    }

    void PluginInstance::addModule(PluginModuleHandle module) {
        auto& owned = m_modules.emplace_back(std::move(module));
        const auto& tools = owned->tools();
        for (Size_t i = 0; i < tools.size(); ++i) {
            if (!m_tools.emplace(tools[i], Tool{owned.get(), i}).second) {
                throw std::runtime_error("Duplicate tool: " + tools[i]);
            }
        }
    }

    void PluginInstance::dispatch(PluginEvent event, Float dt) {
        if (event == PluginEvent::Stop) {
            for (auto it = m_modules.rbegin(); it != m_modules.rend(); ++it) (*it)->dispatch(event, dt);
        } else {
            for (const auto& module : m_modules) module->dispatch(event, dt);
        }
    }

} // dodoe
