// do@Redlive
#pragma once
#include "dopch.h"

#include <QHash>
#include <QString>

namespace cakery {

class PanelStateStore {
public:
    PanelStateStore();

    bool isComponentExpanded(UInt64 entityUuid, bool managed, const String& typeName,
                             bool defaultValue = true) const;
    void setComponentExpanded(UInt64 entityUuid, bool managed, const String& typeName,
                              bool expanded);

    bool hierarchyExpanded(const QString& sceneKey, UInt64 uuid, bool& outExpanded) const;
    void setHierarchyExpanded(const QString& sceneKey, UInt64 uuid, bool expanded);

    const QString& filePath() const { return m_path; }

private:
    static QString componentKey(UInt64 entityUuid, bool managed, const String& typeName);
    void load();
    void save() const;

    QString m_path;
    QHash<QString, bool> m_componentExpanded;
    QHash<QString, QHash<UInt64, bool>> m_hierarchyExpanded;
};

} // namespace cakery
