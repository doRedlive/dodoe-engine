// do@Redlive
#pragma once
#include "dopch.h"

#include "presentation/assets/MaterialViewModel.h"
#include "ui/assets/AssetEditorPanel.h"

#include <QColor>
#include <QString>

class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QPushButton;

namespace cakery {

class EditorWorkspaceContext;
class MaterialSpherePreview;

class MaterialEditor : public AssetEditorPanel {
    Q_OBJECT
public:
    MaterialEditor(Scope<AssetEditorViewModel> viewModel, EditorWorkspaceContext& context,
                   QWidget* parent = nullptr);

private:
    void buildEditor() override;
    struct TextureSlot {
        QComboBox* combo = nullptr;
        MaterialTextureSlot binding = MaterialTextureSlot::BaseColor;
    };

    void refreshFromViewModel();
    void syncTextureCombo(TextureSlot& slot, UInt64 assetId);
    void repopulateTextureCombo(TextureSlot& slot);
    void refreshColorButton();
    void refreshEmissiveButton();
    void updatePreview();
    void setStatus(const QString& text);

    EditorWorkspaceContext& m_context;
    MaterialViewModel& m_viewModel;
    ScopedConnection m_viewModelSubscription;
    bool m_syncing = false;

    MaterialSpherePreview* m_preview = nullptr;
    QPushButton* m_colorButton = nullptr;
    QPushButton* m_emissiveButton = nullptr;
    QDoubleSpinBox* m_metallicSpin = nullptr;
    QDoubleSpinBox* m_roughnessSpin = nullptr;
    QLabel* m_statusLabel = nullptr;

    TextureSlot m_baseColorSlot;
    TextureSlot m_normalSlot;
    TextureSlot m_metallicRoughnessSlot;
    TextureSlot m_emissiveSlot;
};

} // namespace cakery
