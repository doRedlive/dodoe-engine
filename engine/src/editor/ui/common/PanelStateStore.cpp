// do@Redlive

#include "dopch.h"

#include "PanelStateStore.h"

#include "ui/common/QtStringInterop.h"

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>

namespace cakery {

namespace {

constexpr int kPanelStateVersion = 1;

} // namespace

PanelStateStore::PanelStateStore()
{
    QString safeName = QApplication::applicationName().toLower();
    safeName.replace(QRegularExpression(QStringLiteral("[^a-z0-9]+")), QStringLiteral("_"));
    const QString appData = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    m_path = QDir(appData).filePath(safeName + QStringLiteral("_panel_state_v1.json"));
    load();
}

QString PanelStateStore::componentKey(UInt64 entityUuid, bool managed, const String& typeName)
{
    return QString::number(entityUuid) + (managed ? QStringLiteral("|m|") : QStringLiteral("|n|"))
        + ToQString(typeName);
}

bool PanelStateStore::isComponentExpanded(UInt64 entityUuid, bool managed,
                                          const String& typeName, bool defaultValue) const
{
    if (entityUuid == 0) {
        return defaultValue;
    }
    const auto it = m_componentExpanded.constFind(componentKey(entityUuid, managed, typeName));
    return it == m_componentExpanded.constEnd() ? defaultValue : it.value();
}

void PanelStateStore::setComponentExpanded(UInt64 entityUuid, bool managed,
                                           const String& typeName, bool expanded)
{
    if (entityUuid == 0) {
        return;
    }
    const QString key = componentKey(entityUuid, managed, typeName);
    const auto it = m_componentExpanded.constFind(key);
    if (it != m_componentExpanded.constEnd() && it.value() == expanded) {
        return;
    }
    m_componentExpanded.insert(key, expanded);
    save();
}

bool PanelStateStore::hierarchyExpanded(const QString& sceneKey, UInt64 uuid, bool& outExpanded) const
{
    const auto sceneIt = m_hierarchyExpanded.constFind(sceneKey);
    if (sceneIt == m_hierarchyExpanded.constEnd()) {
        return false;
    }
    const auto itemIt = sceneIt.value().constFind(uuid);
    if (itemIt == sceneIt.value().constEnd()) {
        return false;
    }
    outExpanded = itemIt.value();
    return true;
}

void PanelStateStore::setHierarchyExpanded(const QString& sceneKey, UInt64 uuid, bool expanded)
{
    if (sceneKey.isEmpty() || uuid == 0) {
        return;
    }
    auto& sceneState = m_hierarchyExpanded[sceneKey];
    const auto it = sceneState.constFind(uuid);
    if (it != sceneState.constEnd() && it.value() == expanded) {
        return;
    }
    sceneState.insert(uuid, expanded);
    save();
}

void PanelStateStore::load()
{
    m_componentExpanded.clear();
    m_hierarchyExpanded.clear();

    QFile file(m_path);
    if (!file.open(QIODevice::ReadOnly)) {
        return;
    }
    QJsonParseError error{};
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError || !document.isObject()) {
        return;
    }
    const QJsonObject root = document.object();
    if (root.value(QStringLiteral("version")).toInt() != kPanelStateVersion) {
        return;
    }

    const QJsonObject inspector = root.value(QStringLiteral("inspector")).toObject();
    for (auto it = inspector.constBegin(); it != inspector.constEnd(); ++it) {
        m_componentExpanded.insert(it.key(), it.value().toBool(true));
    }

    const QJsonObject hierarchy = root.value(QStringLiteral("hierarchy")).toObject();
    for (auto sceneIt = hierarchy.constBegin(); sceneIt != hierarchy.constEnd(); ++sceneIt) {
        const QJsonObject items = sceneIt.value().toObject();
        QHash<UInt64, bool> sceneState;
        for (auto itemIt = items.constBegin(); itemIt != items.constEnd(); ++itemIt) {
            bool ok = false;
            const UInt64 uuid = itemIt.key().toULongLong(&ok);
            if (ok && uuid != 0) {
                sceneState.insert(uuid, itemIt.value().toBool(true));
            }
        }
        if (!sceneState.isEmpty()) {
            m_hierarchyExpanded.insert(sceneIt.key(), sceneState);
        }
    }
}

void PanelStateStore::save() const
{
    QJsonObject inspector;
    for (auto it = m_componentExpanded.constBegin(); it != m_componentExpanded.constEnd(); ++it) {
        inspector.insert(it.key(), it.value());
    }

    QJsonObject hierarchy;
    for (auto sceneIt = m_hierarchyExpanded.constBegin();
         sceneIt != m_hierarchyExpanded.constEnd(); ++sceneIt) {
        QJsonObject items;
        for (auto itemIt = sceneIt.value().constBegin(); itemIt != sceneIt.value().constEnd();
             ++itemIt) {
            items.insert(QString::number(itemIt.key()), itemIt.value());
        }
        hierarchy.insert(sceneIt.key(), items);
    }

    QJsonObject root;
    root.insert(QStringLiteral("version"), kPanelStateVersion);
    root.insert(QStringLiteral("inspector"), inspector);
    root.insert(QStringLiteral("hierarchy"), hierarchy);

    QDir().mkpath(QFileInfo(m_path).absolutePath());
    QSaveFile file(m_path);
    if (!file.open(QIODevice::WriteOnly)) {
        return;
    }
    file.write(QJsonDocument(root).toJson(QJsonDocument::Compact));
    file.commit();
}

} // namespace cakery
