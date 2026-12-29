// do@Redlive
#pragma once
#include "dopch.h"

#include "ui/assets/AssetEditorPanel.h"

#include <QHash>
#include <QVector>

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QGraphicsItem;
class QGraphicsScene;
class QGraphicsView;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;

namespace cakery {

class AnimatorControllerViewModel;
class EditorWorkspaceContext;

class AnimatorControllerEditor : public AssetEditorPanel {
    Q_OBJECT
public:
    AnimatorControllerEditor(Scope<AssetEditorViewModel> viewModel,
                             EditorWorkspaceContext& context, QWidget* parent = nullptr);

private:
    void buildEditor() override;
    QWidget* buildCanvasPane();
    QWidget* buildInspectorPane();
    QWidget* buildStateSection();
    QWidget* buildParameterSection();
    QWidget* buildTransitionSection();

    void refreshFromViewModel();
    void scheduleRefresh();
    void rebuildCanvas();
    void updateTransitionEdges();
    void refreshStateInspector();
    void refreshParameterTable();
    void refreshTransitionTable();
    void refreshTransitionInspector();
    void refreshClipCombo();

    void setSelectedState(int index);
    void setSelectedTransition(int index);
    void addState();
    void removeSelectedState();
    void addParameter();
    void removeSelectedParameter();
    void addTransition();
    void removeSelectedTransition();
    void addCondition();
    void removeSelectedCondition();

    EditorWorkspaceContext& m_context;
    AnimatorControllerViewModel& m_viewModel;
    ScopedConnection m_viewModelSubscription;
    ScopedConnection m_layoutSubscription;
    bool m_syncing = false;
    bool m_suppressViewModelRefresh = false;
    bool m_refreshScheduled = false;
    int m_selectedState = -1;
    int m_selectedTransition = -1;
    int m_selectedCondition = -1;

    QGraphicsScene* m_scene = nullptr;
    QGraphicsView* m_view = nullptr;
    QVector<QGraphicsItem*> m_edgeItems;
    QHash<int, QGraphicsItem*> m_stateItems;
    QLabel* m_statusLabel = nullptr;

    QLineEdit* m_stateName = nullptr;
    QCheckBox* m_stateLoop = nullptr;
    QDoubleSpinBox* m_stateSpeed = nullptr;
    QComboBox* m_clipCombo = nullptr;
    QPushButton* m_setDefaultButton = nullptr;
    QPushButton* m_removeStateButton = nullptr;
    QLabel* m_stateHint = nullptr;

    QTableWidget* m_parameterTable = nullptr;
    QPushButton* m_removeParameterButton = nullptr;

    QTableWidget* m_transitionTable = nullptr;
    QPushButton* m_removeTransitionButton = nullptr;
    QComboBox* m_transitionFrom = nullptr;
    QComboBox* m_transitionTo = nullptr;
    QCheckBox* m_transitionAnyState = nullptr;
    QCheckBox* m_exitTimeCheck = nullptr;
    QDoubleSpinBox* m_exitTimeSpin = nullptr;
    QDoubleSpinBox* m_durationSpin = nullptr;
    QTableWidget* m_conditionTable = nullptr;
    QPushButton* m_removeConditionButton = nullptr;
};

} // namespace cakery
