// do@Redlive

#pragma once

#include "dopch.h"

namespace dodoe {

    enum class PluginModuleType { Runtime, Editor };
    enum class PluginLanguage { Native, Managed };

    struct PluginModuleDesc {
        PluginModuleType type{};
        PluginLanguage language{};
        FsPath path;
        std::filesystem::file_time_type modified{};

        [[nodiscard]] static PluginModuleDesc Read(const Json& data, const FsPath& root);
        Bool operator==(const PluginModuleDesc&) const = default;
    };

    struct PluginDescriptor {
        String id;
        String name;
        String version;
        String description;
        FsPath directory;
        OrderedMap<String, String> dependencies;
        DynamicArray<PluginModuleDesc> modules;
        Bool engine{false};
        Bool enabled_by_default{false};

        [[nodiscard]] static DODOE_API PluginDescriptor Read(const FsPath& directory, Bool engine);
        Bool operator==(const PluginDescriptor&) const = default;
    };

    struct PluginStatus {
        PluginDescriptor descriptor;
        String error;
        Bool valid{true};
        Bool enabled{false};
        Bool active{false};
    };

    struct PluginSnapshot {
        FsPath directory;
        DynamicArray<PluginStatus> plugins;
        DynamicArray<String> errors;
        Bool available{false};
        Bool writable{false};
        Bool running{false};
    };

    using PluginEntries = OrderedMap<String, PluginStatus>;

    [[nodiscard]] DODOE_API String PluginPathString(const FsPath& path);

} // dodoe
