// do@Redlive
#pragma once
#include "dopch.h"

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

    bool loadLast(QByteArray& outAdsState, QString& outMaximizedView) const;
    bool saveLast(const QByteArray& adsState, const QString& maximizedView) const;

    QStringList listPresetNames() const;
    bool loadPreset(const QString& name, QByteArray& outAdsState, QString& outMaximizedView) const;
    bool savePreset(const QString& name, const QByteArray& adsState, const QString& maximizedView) const;
    bool deletePreset(const QString& name) const;
    static bool isValidPresetName(const QString& name);

private:
    static QString sanitizePresetName(const QString& name);
    static QByteArray encodeEnvelope(const QByteArray& adsState, const QString& maximizedView);
    static bool decodeEnvelope(const QByteArray& data, QByteArray& outAdsState, QString& outMaximizedView);
    static bool writeFileAtomically(const QString& path, const QByteArray& data);
    static bool readFile(const QString& path, QByteArray& outData);
    QString presetFilePath(const QString& name) const;

    ads::CDockManager* m_dockManager = nullptr;
    QByteArray m_defaultState;
    QString m_lastStatePath;
    QString m_legacyStatePath;
    QString m_presetsDirPath;
    QString m_projectRoot;
    QString m_projectLastStatePath;
    QString m_projectPresetsDirPath;
};

} // namespace cakery
