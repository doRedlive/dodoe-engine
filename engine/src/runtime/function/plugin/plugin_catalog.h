// do@Redlive

#pragma once

#include "plugin_descriptor.h"

namespace dodoe {

    class PluginCatalog {
        PluginEntries m_entries;
        DynamicArray<String> m_errors;
        FsPath m_settings_path;
        Json m_settings = Json::object();
        Bool m_writable{true};

    public:
        DODOE_API void scan(const FsPath& engine_directory, const FsPath& project_directory);
        [[nodiscard]] PluginEntries& entries() { return m_entries; }
        [[nodiscard]] const PluginEntries& entries() const { return m_entries; }
        [[nodiscard]] const DynamicArray<String>& errors() const { return m_errors; }
        [[nodiscard]] Bool isWritable() const { return m_writable; }
        [[nodiscard]] DODOE_API Bool saveEnabled(const String& id, Bool enabled, String& error);

    private:
        void readSettings();
        void discover(const FsPath& directory, Bool engine);
        void addPackage(const FsPath& directory, Bool engine);
    };

} // dodoe
