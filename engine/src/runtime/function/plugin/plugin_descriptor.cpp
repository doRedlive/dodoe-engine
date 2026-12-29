// do@Redlive

#include "plugin_descriptor.h"
#include "plugin_dependency_resolver.h"

#include <stdexcept>

namespace dodoe {

    String PluginPathString(const FsPath& path) {
        const auto bytes = path.generic_u8string();
        return String(reinterpret_cast<const char*>(bytes.data()), bytes.size());
    }

    PluginModuleDesc PluginModuleDesc::Read(const Json& data, const FsPath& root) {
        PluginModuleDesc module;
        const auto& type = data.at("type");
        const auto& language = data.at("language");
        if (type == "Editor") module.type = PluginModuleType::Editor;
        else if (type != "Runtime") throw std::runtime_error("Unsupported module type");
        if (language == "CSharp") module.language = PluginLanguage::Managed;
        else if (language != "Cpp") throw std::runtime_error("Unsupported module language");

        const String file = data.at("entry").get<String>();
        const FsPath path = std::filesystem::u8path(file.begin(), file.end());
        if (file.find('\0') != String::npos || path.has_root_path() || path.extension() != ".dll" ||
            std::find(path.begin(), path.end(), FsPath("..")) != path.end()) {
            throw std::runtime_error("Invalid module path");
        }
        module.path = path.lexically_normal();
        std::error_code error;
        module.modified = std::filesystem::last_write_time(root / module.path, error);
        return module;
    }

    PluginDescriptor PluginDescriptor::Read(const FsPath& directory, Bool engine) {
        std::ifstream input(directory / "plugin.json", std::ios::binary);
        if (!input) throw std::runtime_error("Cannot read plugin.json");
        const Json data = Json::parse(input);
        if (data.at("apiVersion") != 1) throw std::runtime_error("Unsupported apiVersion");

        PluginDescriptor desc;
        desc.directory = directory;
        desc.engine = engine;
        desc.enabled_by_default = engine && data.value("enabledByDefault", false);
        desc.id = data.at("id").get<String>();
        desc.name = data.at("name").get<String>();
        desc.description = data.value("description", String{});
        desc.version = data.at("version").get<String>();
        (void)PluginVersion::Parse(desc.version);
        if (desc.id.empty() || desc.id.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789.-_") != String::npos) {
            throw std::runtime_error("Invalid plugin id");
        }

        const auto& modules = data.at("modules");
        if (!modules.is_array() || modules.empty()) throw std::runtime_error("Expected modules array");
        for (const auto& spec : modules) {
            auto module = PluginModuleDesc::Read(spec, directory);
            for (const auto& existing : desc.modules) {
                if (existing.path == module.path) throw std::runtime_error("Duplicate module path");
            }
            desc.modules.push_back(std::move(module));
        }
        if (data.contains("dependencies")) {
            const auto& dependencies = data.at("dependencies");
            if (!dependencies.is_object()) throw std::runtime_error("Expected dependencies object");
            for (const auto& [id, value] : dependencies.items()) {
                const auto range = value.get<String>();
                (void)PluginVersion{}.matches(range);
                desc.dependencies.emplace(id, range);
            }
        }
        return desc;
    }

} // dodoe
