// do@Redlive

#include "dopch.h"

#include "EditorLayoutController.h"

#include <DockManager.h>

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

constexpr int kWorkspaceEnvelopeVersion = 4;
constexpr int kAdsStateVersion = 1;

} // namespace

EditorLayoutController::EditorLayoutController(ads::CDockManager* dockManager,
                                               const QString& fileBaseName)
    : m_dockManager(dockManager)
{
    const QString appData = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QDir dir(appData);
    m_lastStatePath = dir.filePath(fileBaseName + QStringLiteral("_workspace_v4.json"));
    m_presetsDirPath = dir.filePath(fileBaseName + QStringLiteral("_workspace_presets"));
}

void EditorLayoutController::setProjectRoot(const QString& projectRoot)
{
    m_projectRoot = projectRoot.trimmed();
    if (m_projectRoot.isEmpty()) {
        m_projectLastStatePath.clear();
        m_projectPresetsDirPath.clear();
        return;
    }
    const QDir root(m_projectRoot);
    m_projectLastStatePath = root.filePath(
        QStringLiteral("ProjectSettings/Editor/Workspace/layout_v1.json"));
    m_projectPresetsDirPath = root.filePath(
        QStringLiteral("ProjectSettings/Editor/Workspace/presets"));
}

void EditorLayoutController::captureDefault()
{
    if (m_dockManager) {
        m_defaultState = m_dockManager->saveState(kAdsStateVersion);
    }
}

bool EditorLayoutController::loadLast(QByteArray& outAdsState, QString& outMaximizedView,
                                      WorkspaceLayoutMode& outMode) const
{
    outAdsState.clear();
    outMaximizedView.clear();
    outMode = WorkspaceLayoutMode::Classic;

    QByteArray data;
    if (!m_projectLastStatePath.isEmpty() && readFile(m_projectLastStatePath, data)) {
        if (decodeEnvelope(data, outAdsState, outMaximizedView, outMode)
            && !outAdsState.isEmpty()) {
            return true;
        }
    }
    if (readFile(m_lastStatePath, data)) {
        if (decodeEnvelope(data, outAdsState, outMaximizedView, outMode)
            && !outAdsState.isEmpty()) {
            return true;
        }
    }
    return false;
}

bool EditorLayoutController::saveLast(const QByteArray& adsState, const QString& maximizedView,
                                      WorkspaceLayoutMode mode) const
{
    if (adsState.isEmpty()) {
        return false;
    }
    const QByteArray envelope = encodeEnvelope(adsState, maximizedView, mode);
    const bool userSaved = writeFileAtomically(m_lastStatePath, envelope);
    bool projectSaved = true;
    if (!m_projectLastStatePath.isEmpty()) {
        projectSaved = writeFileAtomically(m_projectLastStatePath, envelope);
    }
    return userSaved && projectSaved;
}

QStringList EditorLayoutController::listPresetNames() const
{
    QStringList names;
    const auto collect = [&names](const QString& dirPath) {
        const QDir dir(dirPath);
        if (!dir.exists()) {
            return;
        }
        const QStringList files = dir.entryList(QStringList{QStringLiteral("*.json")},
                                                QDir::Files, QDir::Name);
        for (const QString& file : files) {
            const QString name = QFileInfo(file).completeBaseName();
            if (!name.isEmpty() && !names.contains(name)) {
                names.push_back(name);
            }
        }
    };
    collect(m_projectPresetsDirPath);
    collect(m_presetsDirPath);
    return names;
}

bool EditorLayoutController::loadPreset(const QString& name, QByteArray& outAdsState,
                                        QString& outMaximizedView, WorkspaceLayoutMode& outMode) const
{
    outAdsState.clear();
    outMaximizedView.clear();
    outMode = WorkspaceLayoutMode::Classic;
    if (!isValidPresetName(name)) {
        return false;
    }
    QByteArray data;
    if (!m_projectPresetsDirPath.isEmpty()
        && readFile(QDir(m_projectPresetsDirPath).filePath(sanitizePresetName(name) + QStringLiteral(".json")),
                    data)) {
        if (decodeEnvelope(data, outAdsState, outMaximizedView, outMode)
            && !outAdsState.isEmpty()) {
            return true;
        }
    }
    if (!readFile(presetFilePath(name), data)) {
        return false;
    }
    return decodeEnvelope(data, outAdsState, outMaximizedView, outMode)
        && !outAdsState.isEmpty();
}

bool EditorLayoutController::savePreset(const QString& name, const QByteArray& adsState,
                                        const QString& maximizedView, WorkspaceLayoutMode mode) const
{
    if (!isValidPresetName(name) || adsState.isEmpty()) {
        return false;
    }
    const QString fileName = sanitizePresetName(name) + QStringLiteral(".json");
    const QString targetDir = m_projectPresetsDirPath.isEmpty()
        ? m_presetsDirPath
        : m_projectPresetsDirPath;
    return writeFileAtomically(QDir(targetDir).filePath(fileName),
                               encodeEnvelope(adsState, maximizedView, mode));
}

bool EditorLayoutController::deletePreset(const QString& name) const
{
    if (!isValidPresetName(name)) {
        return false;
    }
    const QString fileName = sanitizePresetName(name) + QStringLiteral(".json");
    bool removed = QFile::remove(QDir(m_presetsDirPath).filePath(fileName));
    if (!m_projectPresetsDirPath.isEmpty()) {
        removed = QFile::remove(QDir(m_projectPresetsDirPath).filePath(fileName)) || removed;
    }
    return removed;
}

bool EditorLayoutController::isValidPresetName(const QString& name)
{
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty() || trimmed.size() > 48) {
        return false;
    }
    return sanitizePresetName(trimmed) == trimmed;
}

QString EditorLayoutController::sanitizePresetName(const QString& name)
{
    QString cleaned = name.trimmed();
    static const QRegularExpression invalidChars(QStringLiteral("[\\\\/:*?\"<>|]"));
    cleaned.replace(invalidChars, QStringLiteral("_"));
    if (cleaned.size() > 48) {
        cleaned.truncate(48);
    }
    return cleaned;
}

QString EditorLayoutController::presetFilePath(const QString& name) const
{
    return QDir(m_presetsDirPath).filePath(sanitizePresetName(name) + QStringLiteral(".json"));
}

QString EditorLayoutController::layoutModeKey(WorkspaceLayoutMode mode)
{
    return mode == WorkspaceLayoutMode::Collapsible
        ? QStringLiteral("collapsible")
        : QStringLiteral("classic");
}

WorkspaceLayoutMode EditorLayoutController::layoutModeFromKey(const QString& key)
{
    return key.compare(QStringLiteral("collapsible"), Qt::CaseInsensitive) == 0
        ? WorkspaceLayoutMode::Collapsible
        : WorkspaceLayoutMode::Classic;
}

QByteArray EditorLayoutController::encodeEnvelope(const QByteArray& adsState,
                                                  const QString& maximizedView,
                                                  WorkspaceLayoutMode mode)
{
    QJsonObject object;
    object.insert(QStringLiteral("version"), kWorkspaceEnvelopeVersion);
    object.insert(QStringLiteral("adsState"), QString::fromLatin1(adsState.toBase64()));
    object.insert(QStringLiteral("maximizedView"), maximizedView);
    object.insert(QStringLiteral("layoutMode"), layoutModeKey(mode));
    return QJsonDocument(object).toJson(QJsonDocument::Compact);
}

bool EditorLayoutController::decodeEnvelope(const QByteArray& data, QByteArray& outAdsState,
                                            QString& outMaximizedView, WorkspaceLayoutMode& outMode)
{
    outAdsState.clear();
    outMaximizedView.clear();
    outMode = WorkspaceLayoutMode::Classic;
    QJsonParseError error{};
    const QJsonDocument document = QJsonDocument::fromJson(data, &error);
    if (error.error != QJsonParseError::NoError || !document.isObject()) {
        return false;
    }
    const QJsonObject object = document.object();
    const int version = object.value(QStringLiteral("version")).toInt();
    if (version != kWorkspaceEnvelopeVersion) {
        return false;
    }
    const QByteArray encoded = object.value(QStringLiteral("adsState")).toString().toLatin1();
    outAdsState = QByteArray::fromBase64(encoded);
    outMaximizedView = object.value(QStringLiteral("maximizedView")).toString();
    outMode = layoutModeFromKey(object.value(QStringLiteral("layoutMode")).toString());
    return !outAdsState.isEmpty();
}

bool EditorLayoutController::writeFileAtomically(const QString& path, const QByteArray& data)
{
    if (path.isEmpty()) {
        return false;
    }
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }
    if (file.write(data) != data.size()) {
        file.cancelWriting();
        return false;
    }
    return file.commit();
}

bool EditorLayoutController::readFile(const QString& path, QByteArray& outData)
{
    outData.clear();
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }
    outData = file.readAll();
    return !outData.isEmpty();
}

} // namespace cakery
