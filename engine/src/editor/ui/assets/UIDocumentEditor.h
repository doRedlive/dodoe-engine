// do@Redlive
#pragma once
#include "AssetEditorPanel.h"

class QScrollArea;
class QTreeWidget;
class QTreeWidgetItem;

namespace cakery {
class UIDocumentViewModel;
class DocumentCanvas;

class UIDocumentEditor final : public AssetEditorPanel {
public:
    UIDocumentEditor(Scope<AssetEditorViewModel> model, QWidget* parent);
private:
    UIDocumentViewModel& m_model;
    QTreeWidget* m_tree{};
    DocumentCanvas* m_canvas{};
    QScrollArea* m_inspector{};
    QString m_assets;
    std::string m_path{"/root"};

    void buildEditor() override;
    void rebuildTree();
    void inspect();
    void select(const std::string& path);
    void change(const std::function<void(Json&)>& edit, bool structure = false);
    void addChild(const QString& type);
    void deleteNode();
};
}
