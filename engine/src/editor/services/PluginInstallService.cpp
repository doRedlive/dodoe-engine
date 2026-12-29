// do@Redlive

#include "PluginInstallService.h"
#include "runtime/function/plugin/plugin_descriptor.h"

#include <chrono>
#include <stdexcept>

namespace cakery {
namespace fs = std::filesystem;

namespace {

void CopyPackage(const FsPath& source, const FsPath& staging)
{
    for (const auto& item : fs::recursive_directory_iterator(source)) {
        if (item.is_symlink() || fs::canonical(item.path()) != item.path()) {
            throw std::runtime_error("Linked files are not supported.");
        }
        const auto target = staging / item.path().lexically_relative(source);
        if (item.is_directory()) fs::create_directory(target);
        else if (item.is_regular_file()) fs::copy_file(item.path(), target);
        else throw std::runtime_error("Unsupported file in plugin folder.");
    }
}

}

Result PluginInstallService::EnsureDirectory(const FsPath& directory)
{
    std::error_code error;
    fs::create_directories(directory, error);
    if (error) return Result::failure("Cannot open plugin directory", error.message());
    return Result::success();
}

Result PluginInstallService::Install(const FsPath& source, const FsPath& directory)
{
    FsPath staging;
    try {
        const auto root = fs::canonical(source);
        const auto desc = dodoe::PluginDescriptor::Read(root, false);
        for (const auto& module : desc.modules) {
            if (!fs::is_regular_file(root / module.path)) {
                return Result::failure("Missing plugin module", dodoe::PluginPathString(module.path));
            }
        }
        fs::create_directories(directory);
        const auto target = fs::canonical(directory);
        for (FsPath parent = target; !parent.empty(); parent = parent.parent_path()) {
            if (fs::equivalent(parent, root)) return Result::failure("Choose a folder outside the destination.");
            if (parent == parent.root_path()) break;
        }
        const auto destination = target / root.filename();
        if (fs::exists(destination)) return Result::failure("Plugin folder already exists.");
        const auto temp = target / (".install-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        if (!fs::create_directory(temp)) return Result::failure("Cannot create staging folder.");
        staging = temp;
        CopyPackage(root, staging);
        fs::rename(staging, destination);
        return Result::success();
    } catch (const std::exception& ex) {
        std::error_code ignored;
        if (!staging.empty()) fs::remove_all(staging, ignored);
        return Result::failure("Cannot install plugin", ex.what());
    }
}

} // namespace cakery
