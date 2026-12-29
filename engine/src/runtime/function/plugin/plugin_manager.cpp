// do@Redlive

#include "plugin_manager.h"
#include "plugin_dependency_resolver.h"

namespace dodoe {

    PluginManager::PluginManager() = default;
    PluginManager::~PluginManager() = default;

    Bool PluginManager::initialize(const PluginHost& host) {
        m_host = host;
        m_loader = create_scope<PluginLoader>(m_host);
        if (!host.editor) synchronize();
        return true;
    }

    void PluginManager::shutdown() {
        onRuntimeFinalize();
        m_registry.clear();
        m_loader.reset();
    }

    PluginSnapshot PluginManager::snapshot() const {
        PluginSnapshot result;
        result.available = true;
        result.directory = m_host.project_directory / "Plugins";
        result.errors = m_catalog.errors();
        result.writable = m_catalog.isWritable();
        result.running = m_running;
        for (const auto& [id, entry] : m_catalog.entries()) {
            result.plugins.push_back(entry);
            result.plugins.back().active = m_registry.contains(id);
        }
        return result;
    }

    Bool PluginManager::activate(PluginStatus& entry) {
        const auto& desc = entry.descriptor;
        for (const auto& [id, range] : desc.dependencies) {
            if (!m_registry.contains(id)) {
                entry.error = "Unavailable dependency: " + id;
                return false;
            }
        }

        try {
            const auto tools = m_loader->reservedTools();
            auto instance = m_loader->load(desc);
            if (instance->isEmpty()) return false;
            m_registry.add(std::move(instance), tools);
            entry.error.clear();
            return true;
        } catch (const std::exception& ex) {
            entry.error = ex.what();
            return false;
        }
    }

    void PluginManager::synchronize() {
        m_catalog.scan(m_host.engine_directory, m_host.project_directory);
        auto& entries = m_catalog.entries();
        const auto order = PluginDependencyResolver(entries).resolve();
        m_registry.reconcile(entries, false);
        for (const auto& id : order) {
            if (!m_registry.contains(id)) activate(entries.at(id));
        }
        for (const auto& message : m_catalog.errors()) DO_ERROR("Plugins: {}", message);
        for (const auto& [id, entry] : entries) {
            if (!entry.error.empty()) DO_ERROR("Plugin '{}': {}", id, entry.error);
        }
    }

    Bool PluginManager::rescan(String& error) {
        error.clear();
        if (m_running) {
            error = "Stop Play mode before changing plugins.";
            return false;
        }
        synchronize();
        return true;
    }

    Bool PluginManager::setEnabled(const String& id, Bool enabled, String& error) {
        error.clear();
        auto& entries = m_catalog.entries();
        const auto found = entries.find(id);
        if (m_running || !m_catalog.isWritable() || found == entries.end() || !found->second.valid) {
            error = "Cannot change this plugin. Check Play mode and plugin configuration.";
            return false;
        }
        auto& entry = found->second;
        if (!enabled) {
            const auto dependent = m_registry.dependentOf(id);
            if (!dependent.empty()) {
                error = "Disable dependent first: " + dependent;
                return false;
            }
            if (!m_catalog.saveEnabled(id, false, error)) return false;
            m_registry.remove(id);
            entry.error.clear();
            return true;
        }
        if (m_registry.contains(id)) return true;

        auto proposed = entries;
        proposed.at(id).enabled = true;
        (void)PluginDependencyResolver(proposed).resolve();
        error = proposed.at(id).error;
        if (!error.empty()) return false;
        if (!activate(entry)) {
            error = entry.error;
            return false;
        }
        if (!m_catalog.saveEnabled(id, true, error)) {
            m_registry.remove(id);
            return false;
        }
        return true;
    }

    void PluginManager::appendTools(DynamicArray<String>& paths) const {
        m_registry.appendTools(paths);
    }

    Optional<Bool> PluginManager::invokeTool(const String& path) const {
        return m_registry.invokeTool(path);
    }

    void PluginManager::onRuntimeStart() {
        if (m_running) return;
        m_running = true;
        m_registry.dispatch(PluginEvent::Start);
    }

    void PluginManager::onRuntimeUpdate(Float dt) {
        if (m_running) m_registry.dispatch(PluginEvent::Update, dt);
    }

    void PluginManager::onRuntimeFixedUpdate(Float dt) {
        if (m_running) m_registry.dispatch(PluginEvent::FixedUpdate, dt);
    }

    void PluginManager::onRuntimeFinalize() {
        if (!m_running) return;
        m_registry.dispatch(PluginEvent::Stop);
        m_running = false;
    }

    void PluginManager::beforeAssemblyReload() {
        if (m_running) m_registry.dispatch(PluginEvent::Stop);
        m_registry.reconcile(m_catalog.entries(), true);
    }

    void PluginManager::afterAssemblyReload() {
        synchronize();
        if (m_running) m_registry.dispatch(PluginEvent::Start);
    }

} // dodoe
