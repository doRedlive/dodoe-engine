// do@Redlive
#pragma once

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

class EditorViewRegistry {
public:
    void registerView(const EditorViewDescriptor& descriptor);
    void unregisterView(const QString& viewId);
    bool contains(const QString& viewId) const;
    const EditorViewDescriptor* find(const QString& viewId) const;
    const std::vector<EditorViewDescriptor>& views() const { return m_views; }

private:
    std::vector<EditorViewDescriptor> m_views;
};

} // namespace cakery
