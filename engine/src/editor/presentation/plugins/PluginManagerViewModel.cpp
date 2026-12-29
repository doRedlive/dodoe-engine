// do@Redlive

#include "PluginManagerViewModel.h"

namespace cakery {

PluginManagerViewModel::PluginManagerViewModel(PluginController& controller)
    : m_controller(controller), m_snapshot(controller.snapshot()) {}

Result PluginManagerViewModel::refresh(Result result)
{
    m_modified = m_modified || result.ok;
    m_snapshot = m_controller.snapshot();
    notifyChanged();
    return result;
}

Result PluginManagerViewModel::rescan()
{
    return refresh(m_controller.rescan());
}

Result PluginManagerViewModel::setEnabled(const String& id, Bool enabled)
{
    return refresh(m_controller.setEnabled(id, enabled));
}

Result PluginManagerViewModel::install(const FsPath& source)
{
    return refresh(m_controller.install(source));
}

Result PluginManagerViewModel::prepareDirectory() const
{
    return m_controller.prepareDirectory();
}

} // namespace cakery
