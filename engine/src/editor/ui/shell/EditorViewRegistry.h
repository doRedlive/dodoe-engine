// do@Redlive
#pragma once

#include <QHash>
#include <QObject>
#include <QString>

#include <vector>

namespace cakery {

enum class EditorViewKind {
    Tool,
    Document,
};

enum class WorkspaceLayoutMode {
    Classic,
    Collapsible,
};

struct EditorViewDescriptor {
    QString viewId;
    QString title;
    QString iconName;
    EditorViewKind kind = EditorViewKind::Tool;
    bool closable = true;
    bool movable = true;
    bool floatable = true;
    bool pinnable = true;
    bool autoHideable = true;
    bool maximizable = true;
};

class AssetEditorPanel;

class EditorViewRegistry : public QObject {
public:
    void registerView(const EditorViewDescriptor& descriptor);
    void unregisterView(const QString& viewId);
    void registerAssetEditor(const QString& viewId, AssetEditorPanel* editor);
    AssetEditorPanel* assetEditor(const QString& viewId) const { return m_assetEditors.value(viewId); }
    const QHash<QString, AssetEditorPanel*>& assetEditors() const { return m_assetEditors; }
    bool contains(const QString& viewId) const;
    const EditorViewDescriptor* find(const QString& viewId) const;
    const std::vector<EditorViewDescriptor>& views() const { return m_views; }

private:
    std::vector<EditorViewDescriptor> m_views;
    QHash<QString, AssetEditorPanel*> m_assetEditors;
};

} // namespace cakery
