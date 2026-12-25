// do@Redlive
#pragma once
#include "dopch.h"

#include "EditorViewRegistry.h"

#include <QByteArray>
#include <QString>
#include <QStringList>

namespace ads {
class CDockManager;
}

namespace cakery {

class EditorLayoutController {
public:
    EditorLayoutController(ads::CDockManager* dockManager, const QString& fileBaseName);

    void setProjectRoot(const QString& projectRoot);
    bool hasProjectRoot() const { return !m_projectRoot.isEmpty(); }

    void captureDefault();
    QByteArray defaultState() const { return m_defaultState; }

    bool loadLast(QByteArray& outAdsState, QString& outMaximizedView,
                  WorkspaceLayoutMode& outMode) const;
    bool saveLast(const QByteArray& adsState, const QString& maximizedView,
                  WorkspaceLayoutMode mode) const;

    QStringList listPresetNames() const;
    bool loadPreset(const QString& name, QByteArray& outAdsState, QString& outMaximizedView,
                    WorkspaceLayoutMode& outMode) const;
    bool savePreset(const QString& name, const QByteArray& adsState,
                    const QString& maximizedView, WorkspaceLayoutMode mode) const;
    bool deletePreset(const QString& name) const;
    static bool isValidPresetName(const QString& name);
    static QString layoutModeKey(WorkspaceLayoutMode mode);
    static WorkspaceLayoutMode layoutModeFromKey(const QString& key);

private:
    static QString sanitizePresetName(const QString& name);
    static QByteArray encodeEnvelope(const QByteArray& adsState, const QString& maximizedView,
                                     WorkspaceLayoutMode mode);
    static bool decodeEnvelope(const QByteArray& data, QByteArray& outAdsState,
                               QString& outMaximizedView, WorkspaceLayoutMode& outMode);
    static bool writeFileAtomically(const QString& path, const QByteArray& data);
    static bool readFile(const QString& path, QByteArray& outData);
    QString presetFilePath(const QString& name) const;

    ads::CDockManager* m_dockManager = nullptr;
    QByteArray m_defaultState;
    QString m_lastStatePath;
    QString m_presetsDirPath;
    QString m_projectRoot;
    QString m_projectLastStatePath;
    QString m_projectPresetsDirPath;
};

} // namespace cakery
