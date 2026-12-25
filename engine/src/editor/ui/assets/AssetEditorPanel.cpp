// do@Redlive

#include "dopch.h"

#include "AssetEditorPanel.h"

#include "ui/common/QtStringInterop.h"

namespace cakery {

AssetEditorPanel::AssetEditorPanel(Scope<AssetEditorViewModel> viewModel, QWidget* parent)
    : QWidget(parent), m_viewModel(std::move(viewModel))
{
    if (m_viewModel) {
        m_dirtySubscription = ScopedConnection(m_viewModel->dirtyChanged,
            m_viewModel->dirtyChanged.connect([this](bool dirty) { emit dirtyChanged(dirty); }));
        m_savedSubscription = ScopedConnection(m_viewModel->saved,
            m_viewModel->saved.connect([this]() { emit saved(); }));
    }
}

QString AssetEditorPanel::assetPath() const
{
    return m_viewModel ? ToQString(m_viewModel->assetPath()) : QString();
}

bool AssetEditorPanel::isDirty() const
{
    return m_viewModel != nullptr && m_viewModel->isDirty();
}

bool AssetEditorPanel::save()
{
    return m_viewModel != nullptr && m_viewModel->save();
}

} // namespace cakery
