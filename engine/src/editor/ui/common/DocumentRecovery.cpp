// do@Redlive

#include "dopch.h"

#include "DocumentRecovery.h"

#include "ui/common/QtStringInterop.h"

#include <QApplication>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>

#include <algorithm>
#include <exception>
#include <utility>

namespace cakery {

namespace {

constexpr int kDraftEnvelopeVersion = 1;

QString sanitizeAppName()
{
    QString safeName = QApplication::applicationName().toLower();
    safeName.replace(QRegularExpression(QStringLiteral("[^a-z0-9]+")), QStringLiteral("_"));
    if (safeName.isEmpty()) {
        safeName = QStringLiteral("cakery");
    }
    return safeName;
}

} // namespace

DocumentRecovery::DocumentRecovery()
{
    const QString appData = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    m_dirPath = QDir(appData).filePath(sanitizeAppName() + QStringLiteral("_recovery"));
}

bool DocumentRecovery::saveDraft(const QString& projectRoot, const QString& documentPath,
                                 Json document) const
{
    if (projectRoot.isEmpty() || documentPath.isEmpty() || !document.is_object()) {
        return false;
    }
    try {
        Json envelope;
        envelope["version"] = kDraftEnvelopeVersion;
        envelope["documentPath"] = ToDodoeString(documentPath);
        envelope["projectRoot"] = ToDodoeString(projectRoot);
        envelope["savedAt"] = ToDodoeString(QDateTime::currentDateTime().toString(Qt::ISODate));
        envelope["document"] = std::move(document);

        const QString path = draftFilePath(projectRoot, documentPath);
        QDir().mkpath(QFileInfo(path).absolutePath());
        QSaveFile file(path);
        if (!file.open(QIODevice::WriteOnly)) {
            return false;
        }
        const std::string dumped = envelope.dump();
        if (file.write(dumped.data(), static_cast<qint64>(dumped.size()))
            != static_cast<qint64>(dumped.size())) {
            file.cancelWriting();
            return false;
        }
        return file.commit();
    } catch (const std::exception&) {
        return false;
    }
}

bool DocumentRecovery::removeDraft(const QString& projectRoot, const QString& documentPath) const
{
    if (projectRoot.isEmpty() || documentPath.isEmpty()) {
        return false;
    }
    return QFile::remove(draftFilePath(projectRoot, documentPath));
}

bool DocumentRecovery::loadDraftDocument(const DocumentDraftInfo& info, Json& outDocument) const
{
    DocumentDraftInfo parsed;
    if (!loadEnvelope(info.filePath, parsed, &outDocument)) {
        return false;
    }
    return true;
}

QList<DocumentDraftInfo> DocumentRecovery::listDrafts(const QString& projectRoot) const
{
    QList<DocumentDraftInfo> drafts;
    if (projectRoot.isEmpty()) {
        return drafts;
    }
    const QDir dir(m_dirPath);
    if (!dir.exists()) {
        return drafts;
    }
    const QStringList files = dir.entryList(QStringList{QStringLiteral("*.json")},
                                            QDir::Files, QDir::Name);
    for (const QString& file : files) {
        const QString filePath = dir.filePath(file);
        DocumentDraftInfo info;
        if (!loadEnvelope(filePath, info, nullptr)) {
            continue;
        }
        if (info.projectRoot == projectRoot) {
            drafts.push_back(info);
        }
    }
    std::sort(drafts.begin(), drafts.end(), [](const DocumentDraftInfo& a, const DocumentDraftInfo& b) {
        return a.savedAt > b.savedAt;
    });
    return drafts;
}

QString DocumentRecovery::draftFilePath(const QString& projectRoot, const QString& documentPath) const
{
    const QByteArray key = (projectRoot + QLatin1Char('|') + documentPath).toUtf8();
    const QString hash = QString::fromLatin1(
        QCryptographicHash::hash(key, QCryptographicHash::Sha1).toHex());
    return QDir(m_dirPath).filePath(hash + QStringLiteral(".json"));
}

bool DocumentRecovery::loadEnvelope(const QString& filePath, DocumentDraftInfo& outInfo,
                                    Json* outDocument) const
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }
    const QByteArray data = file.readAll();
    if (data.isEmpty()) {
        return false;
    }
    try {
        const Json envelope = Json::parse(std::string(data.constData(),
                                                      static_cast<Size_t>(data.size())));
        if (!envelope.is_object()) {
            return false;
        }
        const auto versionIt = envelope.find("version");
        if (versionIt == envelope.end() || !versionIt->is_number_integer()
            || versionIt->get<int>() != kDraftEnvelopeVersion) {
            return false;
        }
        const auto docPathIt = envelope.find("documentPath");
        const auto rootIt = envelope.find("projectRoot");
        if (docPathIt == envelope.end() || !docPathIt->is_string()
            || rootIt == envelope.end() || !rootIt->is_string()) {
            return false;
        }
        outInfo = DocumentDraftInfo{};
        outInfo.filePath = filePath;
        outInfo.documentPath = ToQString(docPathIt->get<String>());
        outInfo.projectRoot = ToQString(rootIt->get<String>());
        const auto savedAtIt = envelope.find("savedAt");
        if (savedAtIt != envelope.end() && savedAtIt->is_string()) {
            outInfo.savedAt = ToQString(savedAtIt->get<String>());
        }
        if (outDocument) {
            const auto documentIt = envelope.find("document");
            if (documentIt == envelope.end() || !documentIt->is_object()) {
                return false;
            }
            *outDocument = *documentIt;
        }
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

} // namespace cakery
