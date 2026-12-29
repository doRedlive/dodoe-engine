// do@Redlive
#pragma once
#include "core/application/Result.h"

namespace cakery {

class PluginInstallService {
public:
    [[nodiscard]] static Result Install(const FsPath& source, const FsPath& directory);
    [[nodiscard]] static Result EnsureDirectory(const FsPath& directory);
};

} // namespace cakery
