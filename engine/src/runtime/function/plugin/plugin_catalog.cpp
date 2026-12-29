// do@Redlive

#include "plugin_catalog.h"

#include <chrono>
#include <stdexcept>

namespace dodoe {

    namespace {
        Json ReadSettings(const FsPath& file) {
            if (!std::filesystem::exists(file)) return Json::object();
            std::ifstream input(file, std::ios::binary);
            if (!input) throw std::runtime_error("Cannot read Plugins.json");
            auto data = Json::parse(input);
            const auto& plugins = data.at("plugins");
            if (!plugins.is_object()) throw std::runtime_error("Expected plugins object");
            for (const auto& value : plugins) {
                if (!value.is_boolean()) throw std::runtime_error("Expected boolean plugin switches");
            }
            return data;
        }
    }

    void PluginCatalog::scan(const FsPath& engine_directory, const FsPath& project_directory) {
        m_entries.clear();
        m_errors.clear();
        m_settings_path = project_directory / "ProjectSettings" / "Plugins.json";
        readSettings();
        discover(engine_directory / "engine" / "Plugins", true);
        discover(project_directory / "Plugins", false);
    }

    void PluginCatalog::readSettings() {
        try {
            m_settings = ReadSettings(m_settings_path);
            m_writable = true;
        } catch (const std::exception& ex) {
            m_settings = Json::object();
            m_writable = false;
            m_errors.emplace_back(String("Plugins.json: ") + ex.what());
        }
    }

    void PluginCatalog::discover(const FsPath& directory, Bool engine) {
        try {
            if (!std::filesystem::exists(directory)) return;
            for (const auto& item : std::filesystem::directory_iterator(directory)) {
                try {
                    if (!item.is_directory() || PluginPathString(item.path().filename()).starts_with(".install-")) continue;
                    if (std::filesystem::exists(item.path() / "plugin.json")) addPackage(item.path(), engine);
                } catch (const std::exception& ex) {
                    m_errors.emplace_back(PluginPathString(item.path()) + ": " + ex.what());
                }
            }
        } catch (const std::exception& ex) {
            m_errors.emplace_back(PluginPathString(directory) + ": " + ex.what());
        }
    }

    void PluginCatalog::addPackage(const FsPath& directory, Bool engine) {
        auto desc = PluginDescriptor::Read(directory, engine);
        auto [it, inserted] = m_entries.try_emplace(desc.id);
        auto& entry = it->second;
        if (!inserted) {
            entry.valid = false;
            entry.error = "Duplicate id in " + PluginPathString(entry.descriptor.directory) +
                          " and " + PluginPathString(directory);
            return;
        }
        entry.enabled = m_writable && (m_settings.contains("plugins")
            ? m_settings.at("plugins").value(desc.id.c_str(), desc.enabled_by_default)
            : desc.enabled_by_default);
        entry.descriptor = std::move(desc);
    }

    Bool PluginCatalog::saveEnabled(const String& id, Bool enabled, String& error) {
        auto temp = m_settings_path;
        temp += "." + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".tmp";
        try {
            if (!m_writable || !m_entries.at(id).valid) throw std::runtime_error("Invalid plugin configuration");
            if (ReadSettings(m_settings_path) != m_settings) throw std::runtime_error("Plugins.json changed. Rescan first.");
            auto settings = m_settings;
            settings["plugins"][id.c_str()] = enabled;
            std::filesystem::create_directories(m_settings_path.parent_path());
            std::ofstream stream;
            stream.exceptions(std::ios::failbit | std::ios::badbit);
            stream.open(temp, std::ios::binary | std::ios::trunc);
            stream << settings.dump(2) << '\n';
            stream.close();
            std::filesystem::rename(temp, m_settings_path);
            m_settings = std::move(settings);
            m_entries.at(id).enabled = enabled;
            return true;
        } catch (const std::exception& ex) {
            std::error_code ignored;
            std::filesystem::remove(temp, ignored);
            error = ex.what();
            return false;
        }
    }

} // dodoe
