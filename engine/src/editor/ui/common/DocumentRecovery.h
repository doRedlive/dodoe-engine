// do@Redlive
#pragma once
#include "dopch.h"

#include <QList>
#include <QString>

namespace cakery {

struct DocumentDraftInfo {
    QString filePath;
    QString documentPath;
    QString projectRoot;
    QString savedAt;
};

class DocumentRecovery {
public:
    DocumentRecovery();

    bool saveDraft(const QString& projectRoot, const QString& documentPath,
                   const Json& document) const;
    bool removeDraft(const QString& projectRoot, const QString& documentPath) const;
    QList<DocumentDraftInfo> listDrafts(const QString& projectRoot) const;
    bool loadDraftDocument(const DocumentDraftInfo& info, Json& outDocument) const;

private:
    QString draftFilePath(const QString& projectRoot, const QString& documentPath) const;
    bool loadEnvelope(const QString& filePath, DocumentDraftInfo& outInfo,
                      Json* outDocument) const;

    QString m_dirPath;
};

} // namespace cakery
