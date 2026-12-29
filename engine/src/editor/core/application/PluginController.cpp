// do@Redlive

#include "PluginController.h"
#include "core/EditorSession.h"
#include "services/PluginInstallService.h"

namespace cakery {

dodoe::PluginSnapshot PluginController::snapshot() const
{
    return m_session.pluginSnapshot();
}

Result PluginController::rescan()
{
    String error;
    if (!m_session.rescanPlugins(error)) return Result::failure("Cannot scan plugins", error);
    return Result::success();
}

Result PluginController::setEnabled(const String& id, Bool enabled)
{
    String error;
    if (!m_session.setPluginEnabled(id, enabled, error)) {
        return Result::failure("Cannot change plugin state", error);
    }
    return Result::success();
}

Result PluginController::install(const FsPath& source)
{
    const auto state = snapshot();
    if (!state.available || state.running) return Result::failure("Open a project and stop Play mode.");
    auto result = PluginInstallService::Install(source, state.directory);
    if (!result.ok) return result;
    return rescan();
}

Result PluginController::prepareDirectory() const
{
    const auto state = snapshot();
    if (!state.available) return Result::failure("No project open.");
    return PluginInstallService::EnsureDirectory(state.directory);
}

} // namespace cakery
