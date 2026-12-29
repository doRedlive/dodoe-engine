// do@Redlive

#include "dopch.h"

#include "AnimatorControllerEditor.h"

#include "presentation/assets/AnimatorControllerViewModel.h"
#include "ui/common/EditorWorkspaceContext.h"
#include "ui/common/QtStringInterop.h"

#include <QAbstractItemView>
#include <QBrush>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFileInfo>
#include <QFont>
#include <QFormLayout>
#include <QGraphicsItem>
#include <QGraphicsPathItem>
#include <QGraphicsPolygonItem>
#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QGraphicsSceneMouseEvent>
#include <QGraphicsSimpleTextItem>
#include <QGraphicsView>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPainterPath>
#include <QPalette>
#include <QPen>
#include <QPolygonF>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStringList>
#include <QTableWidget>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <functional>

namespace cakery {

namespace {

constexpr double kNodeWidth = 150.0;
constexpr double kNodeHeight = 56.0;

class AnimatorStateItem final : public QGraphicsRectItem {
public:
    AnimatorStateItem(int index, const QRectF& rect)
        : QGraphicsRectItem(rect), m_index(index) {
        setFlag(QGraphicsItem::ItemIsMovable, true);
        setFlag(QGraphicsItem::ItemIsSelectable, true);
        setFlag(QGraphicsItem::ItemSendsGeometryChanges, true);
        setZValue(1.0);
    }

    int stateIndex() const { return m_index; }
    std::function<void(int, QPointF)> onMoved;
    std::function<void(int)> onPressed;

protected:
    QVariant itemChange(GraphicsItemChange change, const QVariant& value) override {
        if (change == ItemPositionHasChanged && onMoved) {
            onMoved(m_index, value.toPointF());
        }
        return QGraphicsRectItem::itemChange(change, value);
    }
    void mousePressEvent(QGraphicsSceneMouseEvent* event) override {
        if (event->button() == Qt::LeftButton && onPressed) {
            onPressed(m_index);
        }
        QGraphicsRectItem::mousePressEvent(event);
    }

private:
    int m_index = -1;
};

QString ConditionSummary(const QString& parameter, int mode, double threshold)
{
    const QString modeName = [mode]() {
        switch (mode) {
        case 0: return QStringLiteral("==");
        case 1: return QStringLiteral("!=");
        case 2: return QStringLiteral(">");
        case 3: return QStringLiteral("<");
        case 4: return QStringLiteral("If");
        case 5: return QStringLiteral("IfNot");
        default: return QStringLiteral("==");
        }
    }();
    if (mode == 4 || mode == 5) {
        return QStringLiteral("%1 %2").arg(parameter, modeName);
    }
    return QStringLiteral("%1 %2 %3").arg(parameter, modeName)
        .arg(threshold, 0, 'f', 2);
}

const QString kModeNames[] = {
    QStringLiteral("Equals"), QStringLiteral("NotEqual"), QStringLiteral("Greater"),
    QStringLiteral("Less"), QStringLiteral("If"), QStringLiteral("IfNot"),
};

const QString kTypeNames[] = {
    QStringLiteral("Float"), QStringLiteral("Int"), QStringLiteral("Bool"),
    QStringLiteral("Trigger"),
};

} // namespace

AnimatorControllerEditor::AnimatorControllerEditor(Scope<AssetEditorViewModel> viewModel,
                                                   EditorWorkspaceContext& context, QWidget* parent)
    : AssetEditorPanel(std::move(viewModel), parent),
      m_context(context),
      m_viewModel(*static_cast<AnimatorControllerViewModel*>(this->viewModel()))
{
    m_viewModel.load();
}

void AnimatorControllerEditor::buildEditor()
{
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(8, 8, 8, 8);
    root->setSpacing(6);

    auto* header = new QHBoxLayout();
    createHeaderTitle(header);
    m_statusLabel = createHeaderStatus(tr("Animator Controller"), header);
    createHeaderSaveButton(header);
    root->addLayout(header);

    auto* splitter = new QSplitter(Qt::Horizontal, this);
    splitter->setObjectName(QStringLiteral("assetEditorSplitter"));
    splitter->addWidget(buildCanvasPane());
    splitter->addWidget(buildInspectorPane());
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 2);
    splitter->setSizes({640, 420});
    root->addWidget(splitter, 1);

    m_viewModelSubscription = ScopedConnection(m_viewModel.changed,
        m_viewModel.changed.connect([this]() {
            if (m_suppressViewModelRefresh) {
                return;
            }
            scheduleRefresh();
        }));
    m_layoutSubscription = ScopedConnection(m_viewModel.layoutChanged,
        m_viewModel.layoutChanged.connect([this]() { updateTransitionEdges(); }));

    const bool loaded = m_viewModel.isLoaded();
    refreshFromViewModel();
    if (!loaded) {
        if (m_statusLabel) {
            m_statusLabel->setText(m_viewModel.lastError().empty()
                ? tr("Load failed")
                : ToQString(m_viewModel.lastError()));
        }
    }
}

QWidget* AnimatorControllerEditor::buildCanvasPane()
{
    m_scene = new QGraphicsScene(this);
    m_scene->setSceneRect(-40, -40, 1200, 800);
    m_view = new QGraphicsView(m_scene, this);
    m_view->setObjectName(QStringLiteral("animatorGraphView"));
    m_view->setRenderHint(QPainter::Antialiasing, true);
    m_view->setBackgroundBrush(QColor(0x19, 0x1a, 0x21));
    m_view->setFrameShape(QFrame::NoFrame);
    return m_view;
}

QWidget* AnimatorControllerEditor::buildInspectorPane()
{
    auto* scroll = new QScrollArea(this);
    scroll->setObjectName(QStringLiteral("assetEditorInspector"));
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    auto* content = new QWidget(scroll);
    auto* layout = new QVBoxLayout(content);
    layout->setContentsMargins(4, 4, 4, 4);
    layout->setSpacing(8);
    layout->addWidget(buildStateSection());
    layout->addWidget(buildParameterSection());
    layout->addWidget(buildTransitionSection());
    layout->addStretch();
    scroll->setWidget(content);
    return scroll;
}

QWidget* AnimatorControllerEditor::buildStateSection()
{
    auto* group = new QGroupBox(tr("State"), this);
    group->setObjectName(QStringLiteral("assetEditorSection"));
    auto* layout = new QVBoxLayout(group);
    layout->setSpacing(6);

    m_stateHint = new QLabel(tr("No state selected"), group);
    m_stateHint->setObjectName(QStringLiteral("assetEditorHint"));
    layout->addWidget(m_stateHint);

    auto* form = new QFormLayout();
    form->setHorizontalSpacing(8);
    form->setVerticalSpacing(4);

    m_stateName = new QLineEdit(group);
    connect(m_stateName, &QLineEdit::editingFinished, this, [this]() {
        if (m_syncing || m_selectedState < 0
            || m_selectedState >= static_cast<int>(m_viewModel.states().size())) {
            return;
        }
        const QString name = m_stateName->text().trimmed();
        if (name.isEmpty()) {
            refreshStateInspector();
            return;
        }
        m_suppressViewModelRefresh = true;
        const bool changed = m_viewModel.setStateName(m_selectedState, ToDodoeString(name));
        m_suppressViewModelRefresh = false;
        if (changed) {
            rebuildCanvas();
            refreshTransitionTable();
            refreshTransitionInspector();
        }
    });
    form->addRow(tr("Name"), m_stateName);

    m_stateLoop = new QCheckBox(tr("Loop"), group);
    connect(m_stateLoop, &QCheckBox::toggled, this, [this](bool checked) {
        if (m_syncing || m_selectedState < 0
            || m_selectedState >= static_cast<int>(m_viewModel.states().size())) {
            return;
        }
        m_suppressViewModelRefresh = true;
        m_viewModel.setStateLoop(m_selectedState, checked);
        m_suppressViewModelRefresh = false;
    });
    form->addRow(QString(), m_stateLoop);

    m_stateSpeed = new QDoubleSpinBox(group);
    m_stateSpeed->setRange(0.0, 100.0);
    m_stateSpeed->setSingleStep(0.1);
    m_stateSpeed->setDecimals(3);
    connect(m_stateSpeed, &QDoubleSpinBox::valueChanged, this, [this](double value) {
        if (m_syncing || m_selectedState < 0
            || m_selectedState >= static_cast<int>(m_viewModel.states().size())) {
            return;
        }
        m_suppressViewModelRefresh = true;
        m_viewModel.setStateSpeed(m_selectedState, static_cast<Float>(value));
        m_suppressViewModelRefresh = false;
    });
    form->addRow(tr("Speed"), m_stateSpeed);

    m_clipCombo = new QComboBox(group);
    connect(m_clipCombo, &QComboBox::currentIndexChanged, this, [this](int index) {
        if (m_syncing || m_selectedState < 0 || index < 0
            || m_selectedState >= static_cast<int>(m_viewModel.states().size())) {
            return;
        }
        const UInt64 assetId =
            static_cast<UInt64>(m_clipCombo->itemData(index, Qt::UserRole).toULongLong());
        m_suppressViewModelRefresh = true;
        const bool changed = m_viewModel.setStateClipAsset(m_selectedState, assetId);
        m_suppressViewModelRefresh = false;
        if (changed) {
            rebuildCanvas();
        }
    });
    form->addRow(tr("Clip"), m_clipCombo);
    layout->addLayout(form);

    auto* buttons = new QHBoxLayout();
    m_setDefaultButton = new QPushButton(tr("Set as Default"), group);
    connect(m_setDefaultButton, &QPushButton::clicked, this, [this]() {
        if (m_selectedState < 0
            || m_selectedState >= static_cast<int>(m_viewModel.states().size())) {
            return;
        }
        if (m_viewModel.defaultState() == m_selectedState) {
            return;
        }
        m_suppressViewModelRefresh = true;
        const bool changed = m_viewModel.setDefaultState(m_selectedState);
        m_suppressViewModelRefresh = false;
        if (changed) {
            rebuildCanvas();
            refreshStateInspector();
            refreshTransitionTable();
        }
    });
    m_removeStateButton = new QPushButton(tr("Remove State"), group);
    connect(m_removeStateButton, &QPushButton::clicked, this,
            &AnimatorControllerEditor::removeSelectedState);
    buttons->addWidget(m_setDefaultButton);
    buttons->addWidget(m_removeStateButton);
    layout->addLayout(buttons);

    auto* addButton = new QPushButton(tr("+ State"), group);
    connect(addButton, &QPushButton::clicked, this, &AnimatorControllerEditor::addState);
    layout->addWidget(addButton);
    return group;
}

QWidget* AnimatorControllerEditor::buildParameterSection()
{
    auto* group = new QGroupBox(tr("Parameters"), this);
    group->setObjectName(QStringLiteral("assetEditorSection"));
    auto* layout = new QVBoxLayout(group);
    layout->setSpacing(6);

    m_parameterTable = new QTableWidget(0, 3, group);
    m_parameterTable->setObjectName(QStringLiteral("animatorParameterTable"));
    m_parameterTable->setHorizontalHeaderLabels({tr("Name"), tr("Type"), tr("Default")});
    m_parameterTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_parameterTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_parameterTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_parameterTable->verticalHeader()->setVisible(false);
    m_parameterTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_parameterTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_parameterTable->setMinimumHeight(120);
    m_parameterTable->setMaximumHeight(200);
    connect(m_parameterTable, &QTableWidget::currentCellChanged, this,
            [this](int row, int, int, int) {
        if (m_removeParameterButton) {
            m_removeParameterButton->setEnabled(
                row >= 0 && row < static_cast<int>(m_viewModel.parameters().size()));
        }
    });
    connect(m_parameterTable, &QTableWidget::itemChanged, this,
            [this](QTableWidgetItem* item) {
        if (m_syncing || !item) return;
        const int row = item->row();
        if (row < 0 || row >= static_cast<int>(m_viewModel.parameters().size())
            || item->column() != 0) {
            return;
        }
        const QString name = item->text().trimmed();
        if (name.isEmpty()) return;
        m_suppressViewModelRefresh = true;
        m_viewModel.setParameterName(row, ToDodoeString(name));
        m_suppressViewModelRefresh = false;
    });
    layout->addWidget(m_parameterTable);

    auto* buttons = new QHBoxLayout();
    auto* addButton = new QPushButton(tr("+ Parameter"), group);
    connect(addButton, &QPushButton::clicked, this, &AnimatorControllerEditor::addParameter);
    m_removeParameterButton = new QPushButton(tr("- Parameter"), group);
    m_removeParameterButton->setEnabled(false);
    connect(m_removeParameterButton, &QPushButton::clicked, this,
            &AnimatorControllerEditor::removeSelectedParameter);
    buttons->addWidget(addButton);
    buttons->addWidget(m_removeParameterButton);
    layout->addLayout(buttons);
    return group;
}

QWidget* AnimatorControllerEditor::buildTransitionSection()
{
    auto* group = new QGroupBox(tr("Transitions"), this);
    group->setObjectName(QStringLiteral("assetEditorSection"));
    auto* layout = new QVBoxLayout(group);
    layout->setSpacing(6);

    m_transitionTable = new QTableWidget(0, 5, group);
    m_transitionTable->setObjectName(QStringLiteral("animatorTransitionTable"));
    m_transitionTable->setHorizontalHeaderLabels(
        {tr("From"), tr("To"), tr("Conditions"), tr("Exit Time"), tr("Duration")});
    m_transitionTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_transitionTable->verticalHeader()->setVisible(false);
    m_transitionTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_transitionTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_transitionTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_transitionTable->setMinimumHeight(120);
    m_transitionTable->setMaximumHeight(200);
    connect(m_transitionTable, &QTableWidget::currentCellChanged, this,
            [this](int row, int, int, int) {
        if (m_syncing) return;
        if (row != m_selectedTransition) {
            setSelectedTransition(row);
        } else if (m_removeTransitionButton) {
            m_removeTransitionButton->setEnabled(
                row >= 0 && row < static_cast<int>(m_viewModel.transitions().size()));
        }
    });
    layout->addWidget(m_transitionTable);

    auto* buttons = new QHBoxLayout();
    auto* addButton = new QPushButton(tr("+ Transition"), group);
    connect(addButton, &QPushButton::clicked, this, &AnimatorControllerEditor::addTransition);
    m_removeTransitionButton = new QPushButton(tr("- Transition"), group);
    m_removeTransitionButton->setEnabled(false);
    connect(m_removeTransitionButton, &QPushButton::clicked, this,
            &AnimatorControllerEditor::removeSelectedTransition);
    buttons->addWidget(addButton);
    buttons->addWidget(m_removeTransitionButton);
    layout->addLayout(buttons);

    auto* detail = new QGroupBox(tr("Transition Settings"), group);
    auto* detailLayout = new QVBoxLayout(detail);
    detailLayout->setSpacing(6);
    auto* form = new QFormLayout();
    form->setHorizontalSpacing(8);
    form->setVerticalSpacing(4);

    m_transitionFrom = new QComboBox(detail);
    connect(m_transitionFrom, &QComboBox::currentIndexChanged, this, [this](int index) {
        if (m_syncing || index < 0 || m_selectedTransition < 0
            || m_selectedTransition >= static_cast<int>(m_viewModel.transitions().size())) {
            return;
        }
        m_suppressViewModelRefresh = true;
        const bool changed = m_viewModel.setTransitionFrom(m_selectedTransition, index);
        m_suppressViewModelRefresh = false;
        if (changed) {
            updateTransitionEdges();
            refreshTransitionTable();
        }
    });
    form->addRow(tr("From"), m_transitionFrom);

    m_transitionTo = new QComboBox(detail);
    connect(m_transitionTo, &QComboBox::currentIndexChanged, this, [this](int index) {
        if (m_syncing || index < 0 || m_selectedTransition < 0
            || m_selectedTransition >= static_cast<int>(m_viewModel.transitions().size())) {
            return;
        }
        m_suppressViewModelRefresh = true;
        const bool changed = m_viewModel.setTransitionTo(m_selectedTransition, index);
        m_suppressViewModelRefresh = false;
        if (changed) {
            updateTransitionEdges();
            refreshTransitionTable();
        }
    });
    form->addRow(tr("To"), m_transitionTo);

    m_transitionAnyState = new QCheckBox(tr("Any State"), detail);
    connect(m_transitionAnyState, &QCheckBox::toggled, this, [this](bool checked) {
        if (m_syncing || m_selectedTransition < 0
            || m_selectedTransition >= static_cast<int>(m_viewModel.transitions().size())) {
            return;
        }
        m_suppressViewModelRefresh = true;
        const bool changed = m_viewModel.setTransitionAnyState(m_selectedTransition, checked);
        m_suppressViewModelRefresh = false;
        if (changed) {
            refreshTransitionTable();
            updateTransitionEdges();
            refreshTransitionInspector();
        }
    });
    form->addRow(QString(), m_transitionAnyState);

    m_exitTimeCheck = new QCheckBox(tr("Has Exit Time"), detail);
    connect(m_exitTimeCheck, &QCheckBox::toggled, this, [this](bool checked) {
        if (m_syncing || m_selectedTransition < 0
            || m_selectedTransition >= static_cast<int>(m_viewModel.transitions().size())) {
            return;
        }
        m_suppressViewModelRefresh = true;
        const bool changed = m_viewModel.setTransitionHasExitTime(m_selectedTransition, checked);
        m_suppressViewModelRefresh = false;
        if (changed) {
            refreshTransitionTable();
            updateTransitionEdges();
        }
    });
    form->addRow(QString(), m_exitTimeCheck);

    m_exitTimeSpin = new QDoubleSpinBox(detail);
    m_exitTimeSpin->setRange(0.0, 10.0);
    m_exitTimeSpin->setSingleStep(0.05);
    m_exitTimeSpin->setDecimals(3);
    connect(m_exitTimeSpin, &QDoubleSpinBox::valueChanged, this, [this](double value) {
        if (m_syncing || m_selectedTransition < 0
            || m_selectedTransition >= static_cast<int>(m_viewModel.transitions().size())) {
            return;
        }
        m_suppressViewModelRefresh = true;
        const bool changed = m_viewModel.setTransitionExitTime(
            m_selectedTransition, static_cast<Float>(value));
        m_suppressViewModelRefresh = false;
        if (changed) {
            refreshTransitionTable();
        }
    });
    form->addRow(tr("Exit Time"), m_exitTimeSpin);

    m_durationSpin = new QDoubleSpinBox(detail);
    m_durationSpin->setRange(0.0, 10.0);
    m_durationSpin->setSingleStep(0.05);
    m_durationSpin->setDecimals(3);
    connect(m_durationSpin, &QDoubleSpinBox::valueChanged, this, [this](double value) {
        if (m_syncing || m_selectedTransition < 0
            || m_selectedTransition >= static_cast<int>(m_viewModel.transitions().size())) {
            return;
        }
        m_suppressViewModelRefresh = true;
        const bool changed = m_viewModel.setTransitionDuration(
            m_selectedTransition, static_cast<Float>(value));
        m_suppressViewModelRefresh = false;
        if (changed) {
            refreshTransitionTable();
        }
    });
    form->addRow(tr("Duration"), m_durationSpin);
    detailLayout->addLayout(form);

    auto* conditionLabel = new QLabel(tr("Conditions"), detail);
    detailLayout->addWidget(conditionLabel);
    m_conditionTable = new QTableWidget(0, 3, detail);
    m_conditionTable->setObjectName(QStringLiteral("animatorConditionTable"));
    m_conditionTable->setHorizontalHeaderLabels({tr("Parameter"), tr("Mode"), tr("Threshold")});
    m_conditionTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_conditionTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_conditionTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_conditionTable->verticalHeader()->setVisible(false);
    m_conditionTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_conditionTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_conditionTable->setMinimumHeight(90);
    m_conditionTable->setMaximumHeight(150);
    connect(m_conditionTable, &QTableWidget::currentCellChanged, this,
            [this](int row, int, int, int) {
        m_selectedCondition = row;
        if (m_removeConditionButton) {
            const int transitionIndex = m_selectedTransition;
            m_removeConditionButton->setEnabled(
                row >= 0 && transitionIndex >= 0
                && transitionIndex < static_cast<int>(m_viewModel.transitions().size())
                && row < static_cast<int>(
                    m_viewModel.transitions()[static_cast<size_t>(transitionIndex)].conditions.size()));
        }
    });
    detailLayout->addWidget(m_conditionTable);

    auto* conditionButtons = new QHBoxLayout();
    auto* addConditionButton = new QPushButton(tr("+ Condition"), detail);
    connect(addConditionButton, &QPushButton::clicked, this,
            &AnimatorControllerEditor::addCondition);
    m_removeConditionButton = new QPushButton(tr("- Condition"), detail);
    m_removeConditionButton->setEnabled(false);
    connect(m_removeConditionButton, &QPushButton::clicked, this,
            &AnimatorControllerEditor::removeSelectedCondition);
    conditionButtons->addWidget(addConditionButton);
    conditionButtons->addWidget(m_removeConditionButton);
    detailLayout->addLayout(conditionButtons);
    layout->addWidget(detail);
    return group;
}

void AnimatorControllerEditor::scheduleRefresh()
{
    if (m_refreshScheduled) {
        return;
    }
    m_refreshScheduled = true;
    QTimer::singleShot(0, this, [this]() {
        m_refreshScheduled = false;
        refreshFromViewModel();
    });
}

void AnimatorControllerEditor::refreshFromViewModel()
{
    const DynamicArray<AnimatorStateModel>& states = m_viewModel.states();
    const DynamicArray<AnimatorTransitionModel>& transitions = m_viewModel.transitions();
    if (states.empty()) {
        m_selectedState = -1;
    } else if (m_selectedState < 0 || m_selectedState >= static_cast<int>(states.size())) {
        m_selectedState = std::clamp(m_selectedState, 0, static_cast<int>(states.size()) - 1);
    }
    if (transitions.empty()) {
        m_selectedTransition = -1;
        m_selectedCondition = -1;
    } else if (m_selectedTransition < 0
               || m_selectedTransition >= static_cast<int>(transitions.size())) {
        m_selectedTransition = std::clamp(m_selectedTransition, 0,
                                          static_cast<int>(transitions.size()) - 1);
    }
    if (m_selectedTransition >= 0
        && m_selectedCondition >= static_cast<int>(
            transitions[static_cast<size_t>(m_selectedTransition)].conditions.size())) {
        m_selectedCondition = -1;
    }
    refreshStateInspector();
    refreshParameterTable();
    refreshTransitionTable();
    refreshTransitionInspector();
    rebuildCanvas();
}

void AnimatorControllerEditor::rebuildCanvas()
{
    if (!m_scene) return;
    m_scene->clear();
    m_edgeItems.clear();
    m_stateItems.clear();

    const QColor borderColor = palette().color(QPalette::Mid);
    const QColor selectedColor = QColor(0xbd, 0x93, 0xf9);
    const QColor fillColor = QColor(0x28, 0x2a, 0x36);
    const QColor textColor = QColor(0xf8, 0xf8, 0xf2);
    const DynamicArray<AnimatorStateModel>& states = m_viewModel.states();
    const int defaultState = m_viewModel.defaultState();

    QRectF bounds(0, 0, 800, 600);
    for (int i = 0; i < static_cast<int>(states.size()); ++i) {
        const AnimatorStateModel& state = states[static_cast<size_t>(i)];
        auto* item = new AnimatorStateItem(i, QRectF(0, 0, kNodeWidth, kNodeHeight));
        item->setPos(state.editorX, state.editorY);
        const bool isDefault = i == defaultState;
        const bool selected = i == m_selectedState;
        item->setBrush(QBrush(fillColor));
        item->setPen(QPen(selected ? selectedColor : borderColor, selected ? 2.4 : 1.4));
        item->onPressed = [this](int index) { setSelectedState(index); };
        item->onMoved = [this](int index, QPointF position) {
            m_viewModel.setStatePosition(index, static_cast<Float>(position.x()),
                                         static_cast<Float>(position.y()));
        };
        m_scene->addItem(item);
        m_stateItems.insert(i, item);

        const QString stateName = ToQString(state.name);
        const QString title = isDefault
            ? QStringLiteral("\u2605 %1").arg(stateName.isEmpty() ? tr("State") : stateName)
            : (stateName.isEmpty() ? tr("State") : stateName);
        auto* label = new QGraphicsSimpleTextItem(title, item);
        label->setBrush(QBrush(textColor));
        QFont font = label->font();
        font.setBold(isDefault || selected);
        label->setFont(font);
        const QRectF textRect = label->boundingRect();
        label->setPos((kNodeWidth - textRect.width()) * 0.5, 8.0);
        if (isDefault) {
            auto* sub = new QGraphicsSimpleTextItem(tr("Default"), item);
            sub->setBrush(QBrush(QColor(0x9b, 0x9d, 0xb4)));
            const QRectF subRect = sub->boundingRect();
            sub->setPos((kNodeWidth - subRect.width()) * 0.5, 30.0);
        }
        bounds = bounds.united(item->sceneBoundingRect());
    }
    m_scene->setSceneRect(bounds.adjusted(-120, -120, 120, 120));
    updateTransitionEdges();
}

void AnimatorControllerEditor::updateTransitionEdges()
{
    if (!m_scene) return;
    for (QGraphicsItem* item : m_edgeItems) {
        if (item && item->scene()) {
            m_scene->removeItem(item);
        }
        delete item;
    }
    m_edgeItems.clear();

    const DynamicArray<AnimatorStateModel>& states = m_viewModel.states();
    const DynamicArray<AnimatorTransitionModel>& transitions = m_viewModel.transitions();
    const QColor edgeColor = QColor(0x62, 0x72, 0xa4);
    const QColor selectedColor = QColor(0xbd, 0x93, 0xf9);
    for (int i = 0; i < static_cast<int>(transitions.size()); ++i) {
        const AnimatorTransitionModel& transition = transitions[static_cast<size_t>(i)];
        if (transition.anyState) {
            continue;
        }
        if (transition.from < 0 || transition.from >= static_cast<int>(states.size())
            || transition.to < 0 || transition.to >= static_cast<int>(states.size())) {
            continue;
        }
        const QPointF fromPos(states[static_cast<size_t>(transition.from)].editorX,
                              states[static_cast<size_t>(transition.from)].editorY);
        const QPointF toPos(states[static_cast<size_t>(transition.to)].editorX,
                            states[static_cast<size_t>(transition.to)].editorY);
        const QColor color = i == m_selectedTransition ? selectedColor : edgeColor;
        const QPen pen(color, i == m_selectedTransition ? 2.0 : 1.4);

        QPointF start;
        QPointF end;
        if (transition.from == transition.to) {
            start = fromPos + QPointF(kNodeWidth * 0.5, 0.0);
            end = start;
        } else {
            start = fromPos + QPointF(kNodeWidth * 0.5, kNodeHeight * 0.5);
            end = toPos + QPointF(kNodeWidth * 0.5, kNodeHeight * 0.5);
            const QPointF direction = end - start;
            const double length = std::hypot(direction.x(), direction.y());
            if (length > 1.0) {
                const QPointF unit = direction / length;
                end -= unit * (kNodeWidth * 0.5);
                start += unit * (kNodeWidth * 0.5);
            }
        }

        auto* pathItem = new QGraphicsPathItem();
        QPainterPath path;
        if (transition.from == transition.to) {
            path.moveTo(start);
            path.cubicTo(start + QPointF(0, -60), start + QPointF(70, -60), start + QPointF(60, -20));
        } else {
            path.moveTo(start);
            path.lineTo(end);
        }
        pathItem->setPath(path);
        pathItem->setPen(pen);
        pathItem->setZValue(0.5);
        m_scene->addItem(pathItem);
        m_edgeItems.push_back(pathItem);

        if (transition.from != transition.to) {
            const QPointF direction = end - start;
            const double length = std::hypot(direction.x(), direction.y());
            if (length > 1.0) {
                const QPointF unit = direction / length;
                const QPointF normal(-unit.y(), unit.x());
                QPolygonF arrow;
                arrow << end << (end - unit * 12.0 + normal * 5.0) << (end - unit * 12.0 - normal * 5.0);
                auto* arrowItem = new QGraphicsPolygonItem(arrow);
                arrowItem->setBrush(QBrush(color));
                arrowItem->setPen(QPen(color));
                arrowItem->setZValue(0.6);
                m_scene->addItem(arrowItem);
                m_edgeItems.push_back(arrowItem);
            }
        }

        QString summary;
        for (const AnimatorConditionModel& condition : transition.conditions) {
            if (!summary.isEmpty()) summary += QStringLiteral(" & ");
            summary += ConditionSummary(ToQString(condition.parameter), condition.mode,
                                        condition.threshold);
        }
        if (transition.hasExitTime) {
            if (!summary.isEmpty()) summary += QStringLiteral(" & ");
            summary += QStringLiteral("ExitTime");
        }
        if (!summary.isEmpty()) {
            auto* label = new QGraphicsSimpleTextItem(summary);
            label->setBrush(QBrush(color.lighter(130)));
            const QPointF mid = (start + end) * 0.5;
            label->setPos(mid + QPointF(4.0, -14.0));
            label->setZValue(0.7);
            m_scene->addItem(label);
            m_edgeItems.push_back(label);
        }
    }
}

void AnimatorControllerEditor::refreshStateInspector()
{
    const DynamicArray<AnimatorStateModel>& states = m_viewModel.states();
    const bool hasSelection = m_selectedState >= 0
        && m_selectedState < static_cast<int>(states.size());
    if (m_stateName) m_stateName->setEnabled(hasSelection);
    if (m_stateLoop) m_stateLoop->setEnabled(hasSelection);
    if (m_stateSpeed) m_stateSpeed->setEnabled(hasSelection);
    if (m_clipCombo) m_clipCombo->setEnabled(hasSelection);
    if (m_setDefaultButton) m_setDefaultButton->setEnabled(hasSelection);
    if (m_removeStateButton) m_removeStateButton->setEnabled(hasSelection);
    if (!hasSelection) {
        if (m_stateHint) m_stateHint->setText(tr("No state selected"));
        m_syncing = true;
        refreshClipCombo();
        m_syncing = false;
        return;
    }
    const AnimatorStateModel& state = states[static_cast<size_t>(m_selectedState)];
    m_syncing = true;
    {
        const QSignalBlocker nameBlocker(m_stateName);
        const QSignalBlocker loopBlocker(m_stateLoop);
        const QSignalBlocker speedBlocker(m_stateSpeed);
        if (m_stateName) m_stateName->setText(ToQString(state.name));
        if (m_stateLoop) m_stateLoop->setChecked(state.loop);
        if (m_stateSpeed) m_stateSpeed->setValue(state.speed);
    }
    refreshClipCombo();
    m_syncing = false;
    if (m_stateHint) {
        m_stateHint->setText(m_selectedState == m_viewModel.defaultState()
            ? tr("Default state")
            : tr("State %1 of %2").arg(m_selectedState + 1).arg(states.size()));
    }
}

void AnimatorControllerEditor::refreshClipCombo()
{
    if (!m_clipCombo) return;
    const QSignalBlocker blocker(m_clipCombo);
    m_clipCombo->clear();
    m_clipCombo->addItem(tr("None"), QVariant::fromValue<qulonglong>(0));
    const DynamicArray<AnimatorStateModel>& states = m_viewModel.states();
    if (m_selectedState < 0 || m_selectedState >= static_cast<int>(states.size())) return;
    const UInt64 currentId = states[static_cast<size_t>(m_selectedState)].clipAssetId;
    bool found = currentId == 0;
    DynamicArray<AssetBrowserEntry> entries;
    m_context.assets().listAssets(entries);
    for (const AssetBrowserEntry& asset : entries) {
        String extension = asset.extension;
        if (extension.empty()) {
            extension = ToDodoeString(QFileInfo(ToQString(asset.path)).suffix());
        }
        if (!AnimatorControllerViewModel::IsClipAssetExtension(extension)) {
            continue;
        }
        m_clipCombo->addItem(ToQString(asset.path),
                             QVariant::fromValue<qulonglong>(static_cast<qulonglong>(asset.uuid)));
        if (static_cast<quint64>(asset.uuid) == static_cast<quint64>(currentId)) {
            m_clipCombo->setCurrentIndex(m_clipCombo->count() - 1);
            found = true;
        }
    }
    if (!found) {
        m_clipCombo->addItem(tr("Missing (%1)").arg(static_cast<qulonglong>(currentId)),
                             QVariant::fromValue<qulonglong>(static_cast<qulonglong>(currentId)));
        m_clipCombo->setCurrentIndex(m_clipCombo->count() - 1);
    }
}

void AnimatorControllerEditor::refreshParameterTable()
{
    if (!m_parameterTable) return;
    m_syncing = true;
    const DynamicArray<AnimatorParameterModel>& parameters = m_viewModel.parameters();
    {
        const QSignalBlocker blocker(m_parameterTable);
        m_parameterTable->setRowCount(static_cast<int>(parameters.size()));
        for (int i = 0; i < static_cast<int>(parameters.size()); ++i) {
            const AnimatorParameterModel& parameter = parameters[static_cast<size_t>(i)];
            auto* nameItem = new QTableWidgetItem(ToQString(parameter.name));
            m_parameterTable->setItem(i, 0, nameItem);

            auto* typeCombo = new QComboBox(m_parameterTable);
            for (int t = 0; t < 4; ++t) {
                typeCombo->addItem(kTypeNames[t]);
            }
            typeCombo->setCurrentIndex(qBound(0, parameter.type, 3));
            connect(typeCombo, &QComboBox::currentIndexChanged, this, [this, i](int index) {
                if (m_syncing || i < 0 || i >= static_cast<int>(m_viewModel.parameters().size())) {
                    return;
                }
                m_viewModel.setParameterType(i, index);
            });
            m_parameterTable->setCellWidget(i, 1, typeCombo);

            auto* defaultEdit = new QLineEdit(m_parameterTable);
            if (parameter.type == 0) {
                defaultEdit->setText(QString::number(static_cast<double>(parameter.defaultFloat)));
            } else if (parameter.type == 1) {
                defaultEdit->setText(QString::number(parameter.defaultInt));
            } else if (parameter.type == 2) {
                defaultEdit->setText(parameter.defaultBool
                    ? QStringLiteral("true") : QStringLiteral("false"));
            } else {
                defaultEdit->setText(QStringLiteral("\u2014"));
                defaultEdit->setEnabled(false);
            }
            connect(defaultEdit, &QLineEdit::editingFinished, this, [this, i, defaultEdit]() {
                if (m_syncing || i < 0
                    || i >= static_cast<int>(m_viewModel.parameters().size())) {
                    return;
                }
                const AnimatorParameterModel& current =
                    m_viewModel.parameters()[static_cast<size_t>(i)];
                const QString text = defaultEdit->text().trimmed();
                m_suppressViewModelRefresh = true;
                if (current.type == 0) {
                    bool ok = false;
                    const double value = text.toDouble(&ok);
                    if (ok) m_viewModel.setParameterDefaultFloat(i, static_cast<Float>(value));
                } else if (current.type == 1) {
                    bool ok = false;
                    const int value = text.toInt(&ok);
                    if (ok) m_viewModel.setParameterDefaultInt(i, value);
                } else if (current.type == 2) {
                    const bool value =
                        text.compare(QStringLiteral("true"), Qt::CaseInsensitive) == 0;
                    m_viewModel.setParameterDefaultBool(i, value);
                }
                m_suppressViewModelRefresh = false;
            });
            m_parameterTable->setCellWidget(i, 2, defaultEdit);
        }
    }
    m_syncing = false;
    if (m_removeParameterButton) {
        const int row = m_parameterTable->currentRow();
        m_removeParameterButton->setEnabled(
            row >= 0 && row < static_cast<int>(parameters.size()));
    }
}

void AnimatorControllerEditor::refreshTransitionTable()
{
    if (!m_transitionTable) return;
    m_syncing = true;
    const DynamicArray<AnimatorStateModel>& states = m_viewModel.states();
    const DynamicArray<AnimatorTransitionModel>& transitions = m_viewModel.transitions();
    {
        const QSignalBlocker blocker(m_transitionTable);
        m_transitionTable->setRowCount(static_cast<int>(transitions.size()));
        for (int i = 0; i < static_cast<int>(transitions.size()); ++i) {
            const AnimatorTransitionModel& transition = transitions[static_cast<size_t>(i)];
            const QString fromName = transition.anyState
                ? QStringLiteral("Any State")
                : transition.from >= 0 && transition.from < static_cast<int>(states.size())
                    ? ToQString(states[static_cast<size_t>(transition.from)].name)
                    : QStringLiteral("?");
            const QString toName = transition.to >= 0
                    && transition.to < static_cast<int>(states.size())
                ? ToQString(states[static_cast<size_t>(transition.to)].name)
                : QStringLiteral("?");
            QStringList conditions;
            for (const AnimatorConditionModel& condition : transition.conditions) {
                conditions << ConditionSummary(ToQString(condition.parameter), condition.mode,
                                               condition.threshold);
            }
            m_transitionTable->setItem(i, 0, new QTableWidgetItem(fromName));
            m_transitionTable->setItem(i, 1, new QTableWidgetItem(toName));
            m_transitionTable->setItem(i, 2, new QTableWidgetItem(conditions.join(QStringLiteral(", "))));
            m_transitionTable->setItem(i, 3, new QTableWidgetItem(
                transition.hasExitTime
                    ? QString::number(static_cast<double>(transition.exitTime))
                    : QStringLiteral("\u2014")));
            m_transitionTable->setItem(i, 4, new QTableWidgetItem(
                QString::number(static_cast<double>(transition.duration))));
        }
        if (m_selectedTransition >= 0
            && m_selectedTransition < static_cast<int>(transitions.size())) {
            m_transitionTable->setCurrentCell(m_selectedTransition, 0);
        }
    }
    m_syncing = false;
    if (m_removeTransitionButton) {
        const int row = m_transitionTable->currentRow();
        m_removeTransitionButton->setEnabled(
            row >= 0 && row < static_cast<int>(transitions.size()));
    }
}

void AnimatorControllerEditor::refreshTransitionInspector()
{
    const DynamicArray<AnimatorStateModel>& states = m_viewModel.states();
    const DynamicArray<AnimatorParameterModel>& parameters = m_viewModel.parameters();
    const DynamicArray<AnimatorTransitionModel>& transitions = m_viewModel.transitions();
    const bool hasTransition = m_selectedTransition >= 0
        && m_selectedTransition < static_cast<int>(transitions.size());
    if (m_transitionFrom) m_transitionFrom->setEnabled(hasTransition);
    if (m_transitionTo) m_transitionTo->setEnabled(hasTransition);
    if (m_transitionAnyState) m_transitionAnyState->setEnabled(hasTransition);
    if (m_exitTimeCheck) m_exitTimeCheck->setEnabled(hasTransition);
    if (m_exitTimeSpin) m_exitTimeSpin->setEnabled(hasTransition);
    if (m_durationSpin) m_durationSpin->setEnabled(hasTransition);
    if (m_conditionTable) m_conditionTable->setEnabled(hasTransition);
    if (!hasTransition) {
        if (m_transitionAnyState) {
            const QSignalBlocker anyStateReset(m_transitionAnyState);
            m_transitionAnyState->setChecked(false);
        }
        if (m_removeConditionButton) m_removeConditionButton->setEnabled(false);
        return;
    }
    const AnimatorTransitionModel& transition = transitions[static_cast<size_t>(m_selectedTransition)];
    if (m_transitionFrom) m_transitionFrom->setEnabled(!transition.anyState);
    m_syncing = true;
    {
        const QSignalBlocker fromBlocker(m_transitionFrom);
        const QSignalBlocker toBlocker(m_transitionTo);
        const QSignalBlocker anyStateBlocker(m_transitionAnyState);
        const QSignalBlocker exitBlocker(m_exitTimeCheck);
        const QSignalBlocker exitSpinBlocker(m_exitTimeSpin);
        const QSignalBlocker durationBlocker(m_durationSpin);
        const auto fillStateCombo = [&](QComboBox* combo, int selected) {
            if (!combo) return;
            combo->clear();
            for (int i = 0; i < static_cast<int>(states.size()); ++i) {
                const QString name = ToQString(states[static_cast<size_t>(i)].name);
                combo->addItem(name.isEmpty() ? tr("State %1").arg(i + 1) : name);
            }
            if (selected >= 0 && selected < combo->count()) {
                combo->setCurrentIndex(selected);
            }
        };
        fillStateCombo(m_transitionFrom, transition.from);
        fillStateCombo(m_transitionTo, transition.to);
        if (m_transitionAnyState) m_transitionAnyState->setChecked(transition.anyState);
        if (m_exitTimeCheck) m_exitTimeCheck->setChecked(transition.hasExitTime);
        if (m_exitTimeSpin) m_exitTimeSpin->setValue(transition.exitTime);
        if (m_durationSpin) m_durationSpin->setValue(transition.duration);

        if (m_conditionTable) {
            const QSignalBlocker tableBlocker(m_conditionTable);
            m_conditionTable->setRowCount(static_cast<int>(transition.conditions.size()));
            for (int i = 0; i < static_cast<int>(transition.conditions.size()); ++i) {
                const AnimatorConditionModel& condition = transition.conditions[static_cast<size_t>(i)];
                auto* parameterCombo = new QComboBox(m_conditionTable);
                int selectedParameter = -1;
                for (int p = 0; p < static_cast<int>(parameters.size()); ++p) {
                    const QString name = ToQString(parameters[static_cast<size_t>(p)].name);
                    parameterCombo->addItem(name);
                    if (ToQString(condition.parameter) == name) {
                        selectedParameter = p;
                    }
                }
                if (selectedParameter < 0 && !condition.parameter.empty()) {
                    parameterCombo->addItem(ToQString(condition.parameter));
                    selectedParameter = parameterCombo->count() - 1;
                }
                if (selectedParameter >= 0) {
                    parameterCombo->setCurrentIndex(selectedParameter);
                }
                m_conditionTable->setCellWidget(i, 0, parameterCombo);

                auto* modeCombo = new QComboBox(m_conditionTable);
                for (int m = 0; m < 6; ++m) {
                    modeCombo->addItem(kModeNames[m]);
                }
                modeCombo->setCurrentIndex(qBound(0, condition.mode, 5));
                m_conditionTable->setCellWidget(i, 1, modeCombo);

                auto* thresholdSpin = new QDoubleSpinBox(m_conditionTable);
                thresholdSpin->setRange(-100000.0, 100000.0);
                thresholdSpin->setDecimals(3);
                thresholdSpin->setValue(condition.threshold);
                thresholdSpin->setEnabled(condition.mode != 4 && condition.mode != 5);
                m_conditionTable->setCellWidget(i, 2, thresholdSpin);

                connect(parameterCombo, &QComboBox::currentIndexChanged, this,
                        [this, i, parameterCombo](int index) {
                    if (m_syncing || index < 0 || m_selectedTransition < 0) return;
                    const QString name = parameterCombo->itemText(index);
                    m_suppressViewModelRefresh = true;
                    const bool changed = m_viewModel.setConditionParameter(
                        m_selectedTransition, i, ToDodoeString(name));
                    m_suppressViewModelRefresh = false;
                    if (changed) {
                        refreshTransitionTable();
                        updateTransitionEdges();
                    }
                });
                connect(modeCombo, &QComboBox::currentIndexChanged, this,
                        [this, i, thresholdSpin](int index) {
                    if (m_syncing || index < 0 || m_selectedTransition < 0) return;
                    m_suppressViewModelRefresh = true;
                    const bool changed = m_viewModel.setConditionMode(
                        m_selectedTransition, i, index);
                    m_suppressViewModelRefresh = false;
                    if (changed) {
                        thresholdSpin->setEnabled(index != 4 && index != 5);
                        refreshTransitionTable();
                        updateTransitionEdges();
                    }
                });
                connect(thresholdSpin, &QDoubleSpinBox::valueChanged, this,
                        [this, i](double value) {
                    if (m_syncing || m_selectedTransition < 0) return;
                    m_suppressViewModelRefresh = true;
                    const bool changed = m_viewModel.setConditionThreshold(
                        m_selectedTransition, i, static_cast<Float>(value));
                    m_suppressViewModelRefresh = false;
                    if (changed) {
                        refreshTransitionTable();
                        updateTransitionEdges();
                    }
                });
            }
        }
    }
    m_syncing = false;
    if (m_removeConditionButton) {
        const int row = m_conditionTable ? m_conditionTable->currentRow() : -1;
        m_removeConditionButton->setEnabled(
            row >= 0 && row < static_cast<int>(transition.conditions.size()));
    }
}

void AnimatorControllerEditor::setSelectedState(int index)
{
    if (m_selectedState == index) return;
    m_selectedState = index;
    rebuildCanvas();
    refreshStateInspector();
}

void AnimatorControllerEditor::setSelectedTransition(int index)
{
    m_selectedTransition = index;
    m_selectedCondition = -1;
    refreshTransitionInspector();
    updateTransitionEdges();
    if (m_removeTransitionButton) {
        m_removeTransitionButton->setEnabled(
            index >= 0 && index < static_cast<int>(m_viewModel.transitions().size()));
    }
}

void AnimatorControllerEditor::addState()
{
    m_selectedState = m_viewModel.addState();
}

void AnimatorControllerEditor::removeSelectedState()
{
    const int removed = m_selectedState;
    if (!m_viewModel.removeState(removed)) {
        return;
    }
    const int stateCount = static_cast<int>(m_viewModel.states().size());
    m_selectedState = stateCount == 0 ? -1 : qMin(removed, stateCount - 1);
    const int transitionCount = static_cast<int>(m_viewModel.transitions().size());
    m_selectedTransition = transitionCount == 0
        ? -1 : qMin(m_selectedTransition, transitionCount - 1);
}

void AnimatorControllerEditor::addParameter()
{
    m_viewModel.addParameter();
}

void AnimatorControllerEditor::removeSelectedParameter()
{
    if (!m_parameterTable) return;
    const int row = m_parameterTable->currentRow();
    m_viewModel.removeParameter(row);
}

void AnimatorControllerEditor::addTransition()
{
    const int index = m_viewModel.addTransition(m_selectedState);
    if (index >= 0) {
        m_selectedTransition = index;
        m_selectedCondition = -1;
    }
}

void AnimatorControllerEditor::removeSelectedTransition()
{
    if (!m_viewModel.removeTransition(m_selectedTransition)) {
        return;
    }
    m_selectedCondition = -1;
    const int count = static_cast<int>(m_viewModel.transitions().size());
    m_selectedTransition = count == 0 ? -1 : qMin(m_selectedTransition, count - 1);
}

void AnimatorControllerEditor::addCondition()
{
    const int index = m_viewModel.addCondition(m_selectedTransition);
    if (index >= 0) {
        m_selectedCondition = index;
    }
}

void AnimatorControllerEditor::removeSelectedCondition()
{
    if (!m_conditionTable) return;
    const int row = m_conditionTable->currentRow();
    if (m_viewModel.removeCondition(m_selectedTransition, row)) {
        m_selectedCondition = -1;
    }
}

} // namespace cakery
