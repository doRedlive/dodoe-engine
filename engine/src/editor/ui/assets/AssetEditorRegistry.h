// do@Redlive
#pragma once
#include "dopch.h"

#include <QHash>
#include <QString>
#include <QStringList>

#include <functional>

#include "presentation/assets/AssetEditorViewModel.h"

class QWidget;

namespace cakery {

class AssetEditorPanel;
class EditorWorkspaceContext;

using AssetEditorViewModelFactory = std::function<Scope<AssetEditorViewModel>(
    EditorWorkspaceContext& context, const String& path)>;
using AssetEditorViewFactory = std::function<AssetEditorPanel*(
    Scope<AssetEditorViewModel> viewModel, EditorWorkspaceContext& context, QWidget* parent)>;

class AssetEditorRegistry {
public:
    void registerEditor(const QString& suffix, AssetEditorViewModelFactory viewModelFactory,
                        AssetEditorViewFactory viewFactory);
    void registerEditor(const QStringList& suffixes, AssetEditorViewModelFactory viewModelFactory,
                        AssetEditorViewFactory viewFactory);
    bool hasEditor(const QString& suffix) const;
    bool hasEditorForPath(const QString& path) const;
    AssetEditorPanel* createEditor(const QString& path, EditorWorkspaceContext& context,
                                   QWidget* parent) const;
    QString viewIdForPath(const QString& path) const;

    static QString normalizedSuffix(const QString& path);

private:
    struct Registration {
        AssetEditorViewModelFactory viewModelFactory;
        AssetEditorViewFactory viewFactory;
    };
    QHash<QString, Registration> m_factories;
};

} // namespace cakery
