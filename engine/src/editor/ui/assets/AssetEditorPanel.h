// do@Redlive
#pragma once
#include "dopch.h"

#include <QWidget>

#include "presentation/assets/AssetEditorViewModel.h"

namespace cakery {

class AssetEditorPanel : public QWidget {
    Q_OBJECT
public:
    explicit AssetEditorPanel(Scope<AssetEditorViewModel> viewModel, QWidget* parent = nullptr);
    ~AssetEditorPanel() override = default;

    [[nodiscard]] AssetEditorViewModel* viewModel() const { return m_viewModel.get(); }
    [[nodiscard]] QString assetPath() const;
    [[nodiscard]] bool isDirty() const;
    bool save();

signals:
    void dirtyChanged(bool dirty);
    void saved();

private:
    Scope<AssetEditorViewModel> m_viewModel;
    ScopedConnection m_dirtySubscription;
    ScopedConnection m_savedSubscription;
};

} // namespace cakery
