// do@Redlive

#include "dopch.h"

#include "AssetEditorRegistry.h"

#include "AssetEditorPanel.h"
#include "ui/common/QtStringInterop.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFileInfo>

namespace cakery {

QString AssetEditorRegistry::normalizedSuffix(const QString& path)
{
    return QFileInfo(path).suffix().toLower();
}

void AssetEditorRegistry::registerEditor(const QString& suffix,
                                         AssetEditorViewModelFactory viewModelFactory,
                                         AssetEditorViewFactory viewFactory)
{
    const QString key = suffix.toLower();
    if (key.isEmpty() || !viewModelFactory || !viewFactory) {
        return;
    }
    Registration registration;
    registration.viewModelFactory = std::move(viewModelFactory);
    registration.viewFactory = std::move(viewFactory);
    m_factories.insert(key, std::move(registration));
}

bool AssetEditorRegistry::hasEditor(const QString& suffix) const
{
    return m_factories.contains(suffix.toLower());
}

bool AssetEditorRegistry::hasEditorForPath(const QString& path) const
{
    return hasEditor(normalizedSuffix(path));
}

AssetEditorPanel* AssetEditorRegistry::createEditor(const QString& path, EditorWorkspaceContext& context,
                                                    QWidget* parent) const
{
    const auto it = m_factories.constFind(normalizedSuffix(path));
    if (it == m_factories.constEnd()) {
        return nullptr;
    }
    const Registration& registration = it.value();
    Scope<AssetEditorViewModel> viewModel =
        registration.viewModelFactory(context, ToDodoeString(path));
    if (!viewModel) {
        return nullptr;
    }
    return registration.viewFactory(std::move(viewModel), context, parent);
}

QString AssetEditorRegistry::viewIdForPath(const QString& path) const
{
    const QString normalized = QDir::cleanPath(QFileInfo(path).absoluteFilePath());
    const QString hash = QString::fromLatin1(
        QCryptographicHash::hash(normalized.toUtf8(), QCryptographicHash::Sha1).toHex());
    return QStringLiteral("asset.%1:%2").arg(normalizedSuffix(normalized), hash);
}

} // namespace cakery
