// do@Redlive
#pragma once
#include "dopch.h"

#include <QWidget>

#include "presentation/assets/AssetEditorViewModel.h"

class QHBoxLayout;
class QLabel;
class QPushButton;

namespace cakery {

class AssetEditorPanel : public QWidget {
    Q_OBJECT
public:
    explicit AssetEditorPanel(Scope<AssetEditorViewModel> viewModel, QWidget* parent = nullptr);
    ~AssetEditorPanel() override = default;

    [[nodiscard]] AssetEditorViewModel* viewModel() const { return m_viewModel.get(); }
    [[nodiscard]] QString assetPath() const;
    [[nodiscard]] bool isDirty() const;
    bool save();
    QWidget* createInspector(QWidget* parent);
    void ensureEditor();

signals:
    void openRequested();
    void lastInspectorClosed();
    void propertiesChanged();
    void dirtyChanged(bool dirty);
    void saved();

protected:
    void showEvent(QShowEvent* event) override;
    virtual void buildEditor() {}
    QLabel* createHeaderTitle(QHBoxLayout* header);
    QLabel* createHeaderStatus(const QString& placeholder, QHBoxLayout* header);
    QPushButton* createHeaderSaveButton(QHBoxLayout* header);
    void setHeaderStatus(const QString& text);
    [[nodiscard]] QLabel* headerStatus() const { return m_headerStatusLabel; }

private:
    int m_inspectorCount = 0;
    bool m_editorReady = false;
    Scope<AssetEditorViewModel> m_viewModel;
    ScopedConnection m_changeSubscription;
    ScopedConnection m_dirtySubscription;
    ScopedConnection m_savedSubscription;
    QLabel* m_headerStatusLabel = nullptr;
};

} // namespace cakery
