// do@Redlive

#include "runtime/function/plugin/native_plugin_loader.h"

#include <windows.h>
#include <stdexcept>

namespace dodoe {

    DodoePluginEnableFn NativePluginLoader::ResolveEntry(const FsPath& file) {
        HMODULE library = LoadLibraryExW(file.c_str(), nullptr,
            LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
        if (!library) throw std::runtime_error("Cannot open " + PluginPathString(file));

        auto enable = reinterpret_cast<DodoePluginEnableFn>(GetProcAddress(library, "DodoePluginEnableV1"));
        HMODULE resident = nullptr;
        const Bool pinned = enable && GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
            GET_MODULE_HANDLE_EX_FLAG_PIN, reinterpret_cast<LPCWSTR>(library), &resident);
        FreeLibrary(library);
        if (!enable) throw std::runtime_error("Missing DodoePluginEnableV1");
        if (!pinned) throw std::runtime_error("Cannot retain native plugin");
        return enable;
    }

} // dodoe
