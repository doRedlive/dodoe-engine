// do@Redlive
#pragma once
#include "dopch.h"

#include "ui/assets/AssetEditorPanel.h"

#include <QColor>
#include <QString>
#include <QStringList>
#include <QVector>

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QSpinBox;
class QTableWidget;

namespace cakery {

class EditorWorkspaceContext;
class ParticleCurveWidget;
class ParticleEffectViewModel;
class ParticleGradientWidget;

class ParticleEffectEditor : public AssetEditorPanel {
    Q_OBJECT
public:
    ParticleEffectEditor(Scope<AssetEditorViewModel> viewModel, EditorWorkspaceContext& context,
                         QWidget* parent = nullptr);

private:
    void buildEditor() override;
    struct NumberBinding {
        QDoubleSpinBox* spin = nullptr;
        QString path;
        double fallback = 0.0;
    };
    struct IntBinding {
        QSpinBox* spin = nullptr;
        QString path;
        int fallback = 0;
    };
    struct BoolBinding {
        QCheckBox* check = nullptr;
        QString path;
        bool fallback = false;
    };
    struct ComboBinding {
        QComboBox* combo = nullptr;
        QString path;
        int fallback = 0;
    };
    struct VectorBinding {
        QDoubleSpinBox* spins[3] = {nullptr, nullptr, nullptr};
        QString path;
    };
    struct RefBinding {
        QComboBox* combo = nullptr;
        QString path;
        QStringList extensions;
    };

    void scheduleRefresh();
    void refreshFromViewModel();
    void populateEmitterList();
    void setSelectedEmitter(int index);
    void refreshEmitterViews();
    void refreshEmitterForm();
    void refreshBurstTable();
    void refreshCurveFromEmitter();
    void refreshGradientFromEmitter();
    void pushCurveToViewModel();
    void pushGradientToViewModel();
    void updateGradientKeyControls();
    void refreshRefCombos();
    void addEmitter();
    void duplicateEmitter();
    void removeEmitter();
    void addBurst();
    void removeBurst();
    void syncBurstsFromTable();

    QDoubleSpinBox* bindNumber(const QString& path, double minValue, double maxValue,
                               int decimals, double fallback, QWidget* parent);
    QSpinBox* bindInt(const QString& path, int minValue, int maxValue, int fallback, QWidget* parent);
    QCheckBox* bindBool(const QString& path, bool fallback, const QString& label, QWidget* parent);
    QComboBox* bindCombo(const QString& path, const QStringList& options, int fallback,
                         QWidget* parent);
    VectorBinding bindVector(const QString& path, double fallback, QWidget* parent);

    EditorWorkspaceContext& m_context;
    ParticleEffectViewModel& m_viewModel;
    ScopedConnection m_viewModelSubscription;
    bool m_syncing = false;
    bool m_suppressViewModelRefresh = false;
    bool m_refreshScheduled = false;
    int m_selectedEmitter = -1;

    QListWidget* m_emitterList = nullptr;
    QLabel* m_statusLabel = nullptr;
    QLineEdit* m_nameEdit = nullptr;
    QPushButton* m_startColorButton = nullptr;
    QColor m_startColor = QColor(255, 255, 255, 255);
    QTableWidget* m_burstTable = nullptr;
    ParticleCurveWidget* m_curve = nullptr;
    ParticleGradientWidget* m_gradient = nullptr;
    QDoubleSpinBox* m_gradientTimeSpin = nullptr;
    QPushButton* m_gradientColorButton = nullptr;
    QPushButton* m_gradientRemoveButton = nullptr;
    QLabel* m_gradientHint = nullptr;
    int m_selectedGradientKey = -1;

    QVector<NumberBinding> m_numberBindings;
    QVector<IntBinding> m_intBindings;
    QVector<BoolBinding> m_boolBindings;
    QVector<ComboBinding> m_comboBindings;
    QVector<VectorBinding> m_vectorBindings;
    QVector<RefBinding> m_refBindings;
};

} // namespace cakery
