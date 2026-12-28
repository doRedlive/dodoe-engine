// do@Redlive

#include "dopch.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <windowsx.h>
#endif

#include "EditorWindow.h"

#include "FramelessChrome.h"
#include "GameViewPanel.h"
#include "SceneSurface.h"
#include "TagsAndLayersDialog.h"
#include "PhysicsSettingsDialog.h"

#include "presentation/shell/ShellViewModel.h"
#include "ui/shell/EditorLayoutController.h"
#include "ui/shell/EditorViewRegistry.h"
#include "ui/assets/AssetEditorFactories.h"
#include "ui/assets/AssetEditorPanel.h"
#include "ui/assets/AssetEditorRegistry.h"
#include "ui/common/DocumentRecovery.h"
#include "ui/common/QtStringInterop.h"
#include "core/document/EditorDocumentSerializer.h"
#include "runtime/core/async/task_scheduler.h"
#include "ui/common/EditorWorkspaceContext.h"
#include "ui/common/EditorIcons.h"
#include "core/document/EditorDocumentModel.h"
#include "ui/panels/ConsolePanel.h"
#include "ui/panels/HierarchyPanel.h"
#include "ui/panels/HistoryPanel.h"
#include "ui/panels/WorkflowPanel.h"
#include "ui/panels/InspectorPanel.h"
#include "ui/panels/ProjectPanel.h"
#include "ui/panels/SettingsPanel.h"
#include "ui/panels/TileLayersPanel.h"
#include "ui/panels/TilePalettePanel.h"
#include "ui/panels/ScriptPanel.h"
#include "ui/inspector/EditorRemoteWidget.h"

#include <algorithm>
#include <chrono>
#include <QDebug>
#include <functional>
#include <initializer_list>

#include <DockAreaWidget.h>
#include <DockAreaTitleBar.h>
#include <AutoHideDockContainer.h>
#include <DockContainerWidget.h>
#include <DockManager.h>
#include <DockWidget.h>
#include <DockWidgetTab.h>
#include <FloatingDockContainer.h>
#include <ElidingLabel.h>
#include <IconProvider.h>

#include <QAbstractButton>
#include <QApplication>
#include <QActionGroup>
#include <QBoxLayout>
#include <QCloseEvent>
#include <QComboBox>
#include <QCursor>
#include <QByteArray>
#include <QDir>
#include <QDialog>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QIcon>
#include <QInputDialog>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QList>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPaintEvent>
#include <QPixmap>
#include <QProgressDialog>
#include <QPushButton>
#include <QResizeEvent>
#include <QRegion>
#include <QRegularExpression>
#include <QScrollBar>
#include <QScrollArea>
#include <QScopedValueRollback>
#include <QShortcut>
#include <QSignalBlocker>
#include <QStyle>
#include <QGridLayout>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QToolTip>
#include <QStandardPaths>
#include <QUrl>
#include <QVariant>
#include <QVariantAnimation>
#include <QStringList>
#include <QVBoxLayout>
#include <QWheelEvent>
#include <QWidget>
#include <QWindow>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <array>
#include <filesystem>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace cakery {

namespace {

QWidget* unavailablePanel(const QString& title, const QString& detail, QWidget* parent)
{
    auto* body = new QWidget(parent);
    auto* layout = new QVBoxLayout(body);
    layout->setContentsMargins(12, 12, 12, 12);
    auto* label = new QLabel(title + "\n\n" + detail, body);
    label->setWordWrap(true);
    label->setObjectName(QStringLiteral("panelUnavailableHint"));
    layout->addWidget(label);
    layout->addStretch();
    return body;
}

QWidget* makeToolbarGroup(QWidget* parent)
{
    auto* group = new QWidget(parent);
    group->setObjectName(QStringLiteral("toolbarGroup"));
    group->setAttribute(Qt::WA_StyledBackground, true);
    auto* layout = new QHBoxLayout(group);
    layout->setContentsMargins(1, 1, 1, 1);
    layout->setSpacing(1);
    return group;
}

void addGroupWidget(QWidget* group, QWidget* widget)
{
    if (!group || !widget) return;
    if (auto* layout = qobject_cast<QBoxLayout*>(group->layout())) {
        layout->addWidget(widget, 0, Qt::AlignVCenter);
    }
}

QToolButton* makeGroupButton(QWidget* group, QAction* action, const QString& objectName)
{
    auto* button = new QToolButton(group);
    button->setObjectName(objectName);
    button->setDefaultAction(action);
    button->setToolButtonStyle(Qt::ToolButtonIconOnly);
    button->setIconSize(QSize(16, 16));
    button->setFixedSize(28, 28);
    button->setFocusPolicy(Qt::NoFocus);
    button->setAutoRaise(true);
    if (action && action->isCheckable()) {
        button->setCheckable(true);
    }
    addGroupWidget(group, button);
    return button;
}

QToolButton* makeMenuButton(QWidget* parent, const QString& iconName, const QString& tooltip,
                            const QString& objectName)
{
    auto* button = new QToolButton(parent);
    button->setObjectName(objectName);
    button->setIcon(editorThemedIcon(iconName));
    button->setIconSize(QSize(16, 16));
    button->setFixedSize(28, 28);
    button->setFocusPolicy(Qt::NoFocus);
    button->setAutoRaise(true);
    button->setPopupMode(QToolButton::InstantPopup);
    button->setToolTip(tooltip);
    return button;
}

QWidget* makeToolbarSeparator(QWidget* parent)
{
    auto* separator = new QWidget(parent);
    separator->setObjectName(QStringLiteral("toolbarSeparator"));
    separator->setFixedSize(1, 18);
    return separator;
}

QWidget* makeToolbarSpacer(QWidget* parent)
{
    auto* spacer = new QWidget(parent);
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    spacer->setAttribute(Qt::WA_TransparentForMouseEvents);
    return spacer;
}

} // namespace

EditorWindow::EditorWindow(EditorWorkspaceContext& context, QWidget* parent)
    : QMainWindow(parent),
      m_context(context),
      m_shellViewModel(create_scope<ShellViewModel>(
          context.documents(), context.playMode(), context.view(), context.tools(),
          context.scriptWindows(), context.assets(), context.runtime(),
          ToDodoeString(QApplication::applicationName())))
{
    setWindowTitle(QApplication::applicationName());
    setObjectName(QStringLiteral("editorWorkspace"));
    setProperty("editorWorkspace", true);
    setWindowFlags(Qt::FramelessWindowHint | Qt::Window);
    resize(1440, 900);
    setMinimumSize(900, 600);

    m_shellViewModel->setGizmoSnap(m_context.config().gridSnapEnabled());
    m_shellViewModel->setGizmoSnapStep(m_context.config().gridSize(), 15.0f, 0.1f);

    ads::CDockManager::setConfigFlag(ads::CDockManager::OpaqueSplitterResize, true);
    ads::CDockManager::setConfigFlag(ads::CDockManager::DisableStylesheet, true);
    ads::CDockManager::setConfigFlag(ads::CDockManager::AlwaysShowTabs, true);
    ads::CDockManager::setConfigFlag(ads::CDockManager::HideSingleCentralWidgetTitleBar, false);
    ads::CDockManager::setConfigFlag(ads::CDockManager::ActiveTabHasCloseButton, false);
    ads::CDockManager::setConfigFlag(ads::CDockManager::AllTabsHaveCloseButton, false);
    ads::CDockManager::setConfigFlag(ads::CDockManager::MiddleMouseButtonClosesTab, true);
    ads::CDockManager::setConfigFlag(ads::CDockManager::DockAreaHasCloseButton, false);
    ads::CDockManager::setConfigFlag(ads::CDockManager::DockAreaCloseButtonClosesTab, true);
    ads::CDockManager::setConfigFlag(ads::CDockManager::DockAreaHasUndockButton, false);
    ads::CDockManager::setConfigFlag(ads::CDockManager::DockAreaHasTabsMenuButton, true);
    ads::CDockManager::setConfigFlag(ads::CDockManager::DockAreaHideDisabledButtons, true);
    ads::CDockManager::setConfigFlag(ads::CDockManager::DockAreaDynamicTabsMenuButtonVisibility, true);
    ads::CDockManager::setConfigFlag(ads::CDockManager::DisableTabTextEliding, false);
    ads::CDockManager::setConfigFlag(ads::CDockManager::RetainTabSizeWhenCloseButtonHidden, false);
    ads::CDockManager::iconProvider().registerCustomIcon(
        ads::DockAreaMenuIcon, editorThemedIcon(QStringLiteral("chevron-down.svg")));
    ads::CDockManager::iconProvider().registerCustomIcon(
        ads::DockAreaCloseIcon, editorThemedIcon(QStringLiteral("x.svg")));
    ads::CDockManager::iconProvider().registerCustomIcon(
        ads::TabCloseIcon, editorThemedIcon(QStringLiteral("x.svg")));
    ads::CDockManager::iconProvider().registerCustomIcon(ads::AutoHideIcon, editorDockPinIcon());
    ads::CDockManager::setAutoHideConfigFlag(ads::CDockManager::AutoHideFeatureEnabled, true);
    ads::CDockManager::setAutoHideConfigFlag(ads::CDockManager::DockAreaHasAutoHideButton, true);
    ads::CDockManager::setAutoHideConfigFlag(ads::CDockManager::AutoHideButtonCheckable, true);
    ads::CDockManager::setAutoHideConfigFlag(ads::CDockManager::AutoHideCloseOnOutsideMouseClick, true);
    m_dockManager = new ads::CDockManager(this);
    m_dockManager->setContentsMargins(4, 4, 4, 3);
    connect(m_dockManager, &ads::CDockManager::floatingWidgetCreated,
            this, &EditorWindow::setupFloatingDockWindow);
    connect(m_dockManager, &ads::CDockManager::dockAreaCreated,
            this, &EditorWindow::setupDockAreaTitleBar);
    qApp->installEventFilter(this);

    m_assetEditorRegistry = create_scope<AssetEditorRegistry>();
    RegisterBuiltinAssetEditors(*m_assetEditorRegistry);

    createTitleBar();
    createMenus();
    createToolbar();
    createDocks();
    createPanels();
    registerViews();
    setupDrawers();
    createWindowMenu();
    auto* maximizeShortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Space), this);
    maximizeShortcut->setAutoRepeat(false);
    connect(maximizeShortcut, &QShortcut::activated, this, &EditorWindow::toggleMaximizeActiveView);

    const QString safeName = QApplication::applicationName().toLower().replace(
        QRegularExpression(QStringLiteral("[^a-z0-9]+")), QStringLiteral("_"));
    m_layoutController = create_scope<EditorLayoutController>(m_dockManager, safeName);
    m_layoutController->captureDefault();
    restoreWorkspaceLayout();
    startSafePointTimer();

    m_layoutAutosaveTimer = new QTimer(this);
    m_layoutAutosaveTimer->setInterval(3000);
    connect(m_layoutAutosaveTimer, &QTimer::timeout, this, &EditorWindow::maybeAutoSaveWorkspace);
    m_layoutAutosaveTimer->start();

    m_documentRecovery = create_scope<DocumentRecovery>();
    m_draftAutosaveTimer = new QTimer(this);
    m_draftAutosaveTimer->setInterval(10000);
    connect(m_draftAutosaveTimer, &QTimer::timeout, this, &EditorWindow::maybeAutoSaveDraft);
    m_draftAutosaveTimer->start();

    m_assetImportTimer = new QTimer(this);
    m_assetImportTimer->setInterval(100);
    connect(m_assetImportTimer, &QTimer::timeout, this, &EditorWindow::updateAssetImportProgress);
    m_assetImportTimer->start();

    m_historyViewSubscription = ScopedConnection(
        m_shellViewModel->historyChanged,
        m_shellViewModel->historyChanged.connect([this]() { refreshUndoRedoActions(); }));
    m_runtimeViewSubscription = ScopedConnection(
        m_shellViewModel->runtimeChanged,
        m_shellViewModel->runtimeChanged.connect([this]() {
            updateRuntimeControls();
            refreshUndoRedoActions();
        }));
    m_cameraViewSubscription = ScopedConnection(
        m_shellViewModel->cameraChanged,
        m_shellViewModel->cameraChanged.connect([this]() { updateCameraAction(); }));
    m_gizmoViewSubscription = ScopedConnection(
        m_shellViewModel->gizmoChanged,
        m_shellViewModel->gizmoChanged.connect([this](GizmoMode mode) {
            updateGizmoActions(mode);
        }));
    m_gizmoPivotViewSubscription = ScopedConnection(
        m_shellViewModel->gizmoPivotChanged,
        m_shellViewModel->gizmoPivotChanged.connect([this]() { updateGizmoHandleActions(); }));
    m_gizmoSpaceViewSubscription = ScopedConnection(
        m_shellViewModel->gizmoSpaceChanged,
        m_shellViewModel->gizmoSpaceChanged.connect([this]() { updateGizmoHandleActions(); }));
    m_documentViewSubscription = ScopedConnection(
        m_shellViewModel->documentChanged,
        m_shellViewModel->documentChanged.connect([this]() {
            updateWindowTitle();
            updateWorkspaceTabTitles();
            maybeClearDraft();
        }));
    connect(m_scriptPanel, &ScriptPanel::dirtyChanged, this, &EditorWindow::updateWorkspaceTabTitles);
    m_missingRefsViewSubscription = ScopedConnection(
        m_shellViewModel->missingAssetReferences,
        m_shellViewModel->missingAssetReferences.connect([this](Size_t count) {
            showMissingAssetReferences(count);
        }));
    m_scriptDiagnosticsSubscription = m_context.events().subscribe<ScriptDiagnosticsEvent>(
        [this](const ScriptDiagnosticsEvent& event) {
            if (!m_console || event.diagnostics.empty()) {
                return;
            }
            for (const ScriptDiagnostic& diagnostic : event.diagnostics) {
                const QString file = ToQString(diagnostic.file);
                const QString location = diagnostic.line > 0
                    ? QStringLiteral("%1(%2,%3)").arg(QFileInfo(file).fileName())
                          .arg(diagnostic.line).arg(diagnostic.column)
                    : file;
                QString message = location.isEmpty() ? QString() : location + QStringLiteral(": ");
                if (!diagnostic.code.empty()) {
                    message += ToQString(diagnostic.code) + QStringLiteral(": ");
                }
                message += ToQString(diagnostic.message);
                m_console->append(diagnostic.severity == ScriptDiagnosticSeverity::Error ? ConsoleLogLevel::Error
                                      : diagnostic.severity == ScriptDiagnosticSeverity::Warning ? ConsoleLogLevel::Warning
                                                                 : ConsoleLogLevel::Info,
                                  message, QStringLiteral("Scripts"));
            }
            // Background diagnostics update counts without opening a drawer
            // or stealing the active script tab.
        });

    m_context.confirmUnsavedChanges = [this]() { return promptUnsavedChanges(); };

    refreshUndoRedoActions();
    updateRuntimeControls();
    updateCameraAction();
    updateGizmoActions(m_shellViewModel->gizmoMode());
    updateGizmoHandleActions();
    updateWindowTitle();
    updateWorkspaceTabTitles();
}

EditorWindow::~EditorWindow()
{
    finishDraftWrite();
    m_context.confirmUnsavedChanges = {};
    qApp->removeEventFilter(this);
    if (m_layoutAutosaveTimer) {
        m_layoutAutosaveTimer->stop();
    }
    if (m_draftAutosaveTimer) {
        m_draftAutosaveTimer->stop();
    }
    if (m_safePointTimer) {
        m_safePointTimer->stop();
    }
}

void EditorWindow::createMenus()
{
    const auto configuredShortcut = [this](const char* key, const QKeySequence& fallback) {
        const String configured = m_context.config().shortcut(String(key));
        return configured.empty() ? fallback : QKeySequence(ToQString(configured));
    };
    auto* file = m_menuBar->addMenu(tr("File"));
    auto* open = file->addAction(tr("Open Project..."));
    connect(open, &QAction::triggered, this, [this]() {
        const QString path = QFileDialog::getExistingDirectory(this, tr("Open Project"));
        if (!path.isEmpty()) enterWorkspace(path);
    });

    auto* save = file->addAction(tr("Save"));
    save->setShortcut(configuredShortcut("scene.save", QKeySequence(QKeySequence::Save)));
    connect(save, &QAction::triggered, this, [this]() {
        // Route Save to a focused property sheet or the active asset tab.
        const auto* focus = focusWidget();
        auto* sheet = focus;
        while (sheet && sheet->objectName() != QStringLiteral("assetProperties"))
            sheet = sheet->parentWidget();
        for (auto* editor : m_assetEditors) {
            if (!editor) continue;
            if ((sheet && sheet->property("assetPath").toString() == editor->assetPath())
                || (!sheet && editor->isVisible() && focus && editor->isAncestorOf(focus))) {
                if (editor->isEnabled() && editor->isDirty() && !editor->save())
                    QMessageBox::warning(this, tr("Save Asset"), ToQString(editor->viewModel()->lastError()));
                return;
            }
        }
        if (!m_shellViewModel->hasDocument()) {
            return;
        }
        if (!m_shellViewModel->saveDocument(String())) {
            QMessageBox::warning(this, tr("Save Scene"),
                                 tr("Could not save the scene to '%1'.")
                                     .arg(ToQString(m_shellViewModel->documentPath())));
        }
    });

    auto* saveAs = file->addAction(tr("Save Scene As..."));
    saveAs->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_S));
    connect(saveAs, &QAction::triggered, this, [this]() {
        if (!m_shellViewModel->hasDocument()) {
            return;
        }
        const QString path = QFileDialog::getSaveFileName(
            this, tr("Save Scene As"), QString(), tr("Dodoe Scene (*.doscn)"));
        if (path.isEmpty()) {
            return;
        }
        if (!m_shellViewModel->saveDocument(ToDodoeString(path))) {
            QMessageBox::warning(this, tr("Save Scene"),
                                 tr("Could not save the scene to '%1'.").arg(path));
        }
    });

    file->addSeparator();
    auto* chooseStartScene = file->addAction(tr("Set Start Scene..."));
    connect(chooseStartScene, &QAction::triggered, this, [this]() {
        const QString current = ToQString(m_context.session().startScenePath());
        const QString path = QFileDialog::getOpenFileName(this, tr("Set Start Scene"),
            current.isEmpty() ? ToQString((m_context.session().assetRoot() / "Scenes").string()) : current,
            tr("Dodoe Scene (*.doscn)"));
        if (path.isEmpty()) return;
        if (!m_context.session().setStartScene(ToDodoeString(path))) {
            QMessageBox::warning(this, tr("Set Start Scene"),
                tr("Choose a saved scene inside this project's Assets/Scenes folder while in Edit mode."));
            return;
        }
        QToolTip::showText(QCursor::pos(), tr("Start scene: %1").arg(path), this, QRect(), 3000);
    });
    auto* useCurrentScene = file->addAction(tr("Use Current Scene as Start Scene"));
    connect(useCurrentScene, &QAction::triggered, this, [this]() {
        const auto& model = m_context.documentModel();
        if (!model.hasDocument() || model.path().empty()
            || !m_context.session().setStartScene(String(model.path().string()))) {
            QMessageBox::warning(this, tr("Set Start Scene"),
                tr("Save the current scene inside Assets/Scenes first, then set it as the start scene in Edit mode."));
            return;
        }
        QToolTip::showText(QCursor::pos(), tr("Start scene: %1").arg(ToQString(model.path().string())),
                           this, QRect(), 3000);
    });
    file->addSeparator();
    auto* back = file->addAction(tr("Return to Project Manager"));
    connect(back, &QAction::triggered, this, &EditorWindow::returnToProjectManagerRequested);

    auto* close = file->addAction(tr("Close"));
    connect(close, &QAction::triggered, this, &QWidget::close);

    auto* edit = m_menuBar->addMenu(tr("Edit"));
    m_undoAction = edit->addAction(tr("Undo"));
    m_undoAction->setShortcut(configuredShortcut("edit.undo", QKeySequence(QKeySequence::Undo)));
    connect(m_undoAction, &QAction::triggered, this, [this]() { m_shellViewModel->undo(); });
    m_redoAction = edit->addAction(tr("Redo"));
    m_redoAction->setShortcut(configuredShortcut("edit.redo", QKeySequence(QKeySequence::Redo)));
    connect(m_redoAction, &QAction::triggered, this, [this]() { m_shellViewModel->redo(); });

    auto* gameObject = m_menuBar->addMenu(tr("GameObject"));
    auto* createEmpty = gameObject->addAction(tr("Create Empty"));
    createEmpty->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_N));
    connect(createEmpty, &QAction::triggered, this, [this]() {
        createGameObject(tr("GameObject"));
    });
    gameObject->addSeparator();
    const auto addGameObjectAction = [this, gameObject](const QString& label, const QString& name,
                                                        const QString& componentType) {
        auto* action = gameObject->addAction(label);
        connect(action, &QAction::triggered, this, [this, name, componentType]() {
            createGameObject(name, componentType);
        });
        return action;
    };
    addGameObjectAction(tr("Create Camera"), QStringLiteral("Camera"),
                        QStringLiteral("CameraComponent"));
    addGameObjectAction(tr("Create Point Light"), QStringLiteral("Point Light"),
                        QStringLiteral("PointLightComponent"));
    addGameObjectAction(tr("Create Directional Light"), QStringLiteral("Directional Light"),
                        QStringLiteral("DirectionalLightComponent"));
    addGameObjectAction(tr("Create Sprite"), QStringLiteral("Sprite"),
                        QStringLiteral("SpriteRendererComponent"));
    addGameObjectAction(tr("Create Particle Emitter"), QStringLiteral("Particle Emitter"),
                        QStringLiteral("ParticleEmitterComponent"));
    addGameObjectAction(tr("Create Audio Source"), QStringLiteral("Audio Source"),
                        QStringLiteral("AudioSourceComponent"));

    auto* runtime = m_menuBar->addMenu(tr("Runtime"));
    m_runtimeMenuActions[0] = runtime->addAction(tr("Play"));
    m_runtimeMenuActions[0]->setShortcut(QKeySequence(Qt::Key_F5));
    connect(m_runtimeMenuActions[0], &QAction::triggered, this, [this]() {
        m_shellViewModel->play();
    });
    m_runtimeMenuActions[1] = runtime->addAction(tr("Pause"));
    m_runtimeMenuActions[1]->setShortcut(QKeySequence(Qt::Key_F6));
    connect(m_runtimeMenuActions[1], &QAction::triggered, this, [this]() {
        m_shellViewModel->pauseOrResume();
    });
    m_runtimeMenuActions[2] = runtime->addAction(tr("Stop"));
    m_runtimeMenuActions[2]->setShortcut(QKeySequence(Qt::SHIFT | Qt::Key_F5));
    connect(m_runtimeMenuActions[2], &QAction::triggered, this, &EditorWindow::stopPlayWithPrompt);

    m_restartAction = runtime->addAction(tr("Restart"));
    m_restartAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_F5));
    connect(m_restartAction, &QAction::triggered, this, [this]() {
        m_shellViewModel->restartPlay();
    });

    m_stepAction = runtime->addAction(tr("Step"));
    m_stepAction->setShortcut(QKeySequence(Qt::Key_F10));
    connect(m_stepAction, &QAction::triggered, this, [this]() {
        m_shellViewModel->stepPlay();
    });

    m_settingsMenu = m_menuBar->addMenu(tr("Settings"));
    auto* tagsAndLayers = m_settingsMenu->addAction(tr("Tags and Layers..."));
    connect(tagsAndLayers, &QAction::triggered, this, [this]() {
        TagsAndLayersDialog dialog(this);
        dialog.exec();
        if (m_inspector) m_inspector->refresh();
        if (m_hierarchy) m_hierarchy->refresh();
    });
    auto* physicsSettings = m_settingsMenu->addAction(tr("Physics..."));
    connect(physicsSettings, &QAction::triggered, this, [this]() {
        PhysicsSettingsDialog dialog(this);
        dialog.exec();
    });
    createToolsMenu();
}

void EditorWindow::createToolsMenu()
{
    m_toolsMenu = m_menuBar->addMenu(tr("Tools"));
    connect(m_toolsMenu, &QMenu::aboutToShow, this, [this]() { refreshToolsMenu(); });
}

void EditorWindow::refreshToolsMenu()
{
    if (!m_toolsMenu) {
        return;
    }
    m_toolsMenu->clear();

    DynamicArray<String> paths;
    if (!m_shellViewModel->listToolActions(paths)) {
        auto* unavailable = m_toolsMenu->addAction(tr("No script tools available"));
        unavailable->setEnabled(false);
        return;
    }

    struct Node {
        OrderedMap<QString, Node> children;
        DynamicArray<QString> leaves;
    };
    Node root;
    for (const String& rawPath : paths) {
        const QString path = ToQString(rawPath);
        const QStringList segments = path.split(QLatin1Char('/'));
        Node* node = &root;
        for (int i = 0; i + 1 < segments.size(); ++i) {
            node = &node->children[segments.at(i)];
        }
        node->leaves.push_back(segments.constLast());
    }

    const auto buildMenu = [&](const auto& self, QMenu* parent, Node& node,
                               const QString& prefix) -> void {
        for (auto& [name, child] : node.children) {
            const QString childPrefix = prefix.isEmpty() ? name : prefix + QLatin1Char('/') + name;
            QMenu* submenu = parent->addMenu(name);
            self(self, submenu, child, childPrefix);
        }
        for (const QString& leaf : node.leaves) {
            const QString fullPath = prefix.isEmpty() ? leaf : prefix + QLatin1Char('/') + leaf;
            auto* action = parent->addAction(leaf);
            connect(action, &QAction::triggered, this, [this, fullPath]() {
                if (!m_shellViewModel->invokeToolAction(ToDodoeString(fullPath))) {
                    if (m_console) {
                        m_console->append(ConsoleLogLevel::Error,
                                          QStringLiteral("Tool action failed: %1").arg(fullPath),
                                          QStringLiteral("Tools"));
                    }
                }
            });
        }
    };
    buildMenu(buildMenu, m_toolsMenu, root, QString());
}

void EditorWindow::createWindowMenu()
{
    m_windowMenu = m_menuBar->addMenu(tr("Window"));

    m_layoutMenu = m_windowMenu->addMenu(tr("Layout"));
    connect(m_layoutMenu, &QMenu::aboutToShow, this, &EditorWindow::refreshLayoutMenu);

    m_themeMenu = m_windowMenu->addMenu(tr("Theme"));
    const StaticArray<Pair<const char*, const char*>, 3> themeChoices = {{
        {"cakery-light", QT_TR_NOOP("Light")},
        {"cakery-dark", QT_TR_NOOP("Dark")},
        {"cakery-color", QT_TR_NOOP("Dracula")},
    }};
    auto* themeGroup = new QActionGroup(m_themeMenu);
    themeGroup->setExclusive(true);
    const String activeTheme = m_context.config().themeName();
    for (const auto& [themeName, themeLabel] : themeChoices) {
        auto* action = m_themeMenu->addAction(tr(themeLabel));
        action->setCheckable(true);
        action->setChecked(activeTheme == themeName);
        themeGroup->addAction(action);
        connect(action, &QAction::triggered, this, [this, themeName]() {
            m_context.config().setThemeName(themeName);
            m_context.theme().apply(String(themeName));
        });
    }
    m_editorWindowsMenu = m_windowMenu->addMenu(tr("Editor Windows"));
    connect(m_editorWindowsMenu, &QMenu::aboutToShow, this, [this]() {
        refreshEditorWindowsMenu();
    });

    m_editorWindowTimer = new QTimer(this);
    m_editorWindowTimer->setInterval(150);
    connect(m_editorWindowTimer, &QTimer::timeout, this, &EditorWindow::refreshEditorWindows);
    m_editorWindowTimer->start();

    populatePanelMenus();
}

void EditorWindow::populatePanelMenus()
{
    if (m_windowMenu && m_themeMenu) {
        const auto addSection = [this](std::initializer_list<ads::CDockWidget*> docks) {
            for (auto* dock : docks) {
                if (!dock) continue;
                setupPanelToggle(dock);
                m_windowMenu->insertAction(m_themeMenu->menuAction(), dock->toggleViewAction());
            }
            m_windowMenu->insertSeparator(m_themeMenu->menuAction());
        };
        addSection({m_hierarchyDock, m_inspectorDock, m_projectDock});
        addSection({m_scriptDock, m_explorerDock, m_outlineDock, m_problemsDock});
        addSection({m_consoleDock, m_historyDock, m_workflowDock, m_terminalDock});
        addSection({m_tilePaletteDock, m_tileLayersDock, m_gameSettingsDock, m_engineSettingsDock});
    }
    if (m_settingsMenu) {
        if (m_gameSettingsDock) m_settingsMenu->addAction(m_gameSettingsDock->toggleViewAction());
        if (m_engineSettingsDock) m_settingsMenu->addAction(m_engineSettingsDock->toggleViewAction());
    }
}

void EditorWindow::refreshEditorWindowsMenu()
{
    if (!m_editorWindowsMenu) {
        return;
    }
    m_editorWindowsMenu->clear();

    DynamicArray<Pair<String, String>> windows;
    if (!m_shellViewModel->listEditorWindows(windows) || windows.empty()) {
        auto* unavailable = m_editorWindowsMenu->addAction(tr("No script windows available"));
        unavailable->setEnabled(false);
        return;
    }

    for (const auto& [id, title] : windows) {
        auto* action = m_editorWindowsMenu->addAction(ToQString(title));
        connect(action, &QAction::triggered, this, [this, id, title]() {
            openEditorWindow(ToQString(id), ToQString(title));
        });
    }
}

void EditorWindow::openEditorWindow(const QString& id, const QString& title)
{
    for (auto& [existingId, dock] : m_editorWindowDocks) {
        if (existingId == id && dock) {
            dock->toggleView(true);
            return;
        }
    }

    auto* dock = new ads::CDockWidget(title);
    dock->setObjectName(QStringLiteral("ScriptWindow_") + id);
    const String windowId = ToDodoeString(id);
    auto* remote = new EditorRemoteWidget(
        [this, windowId](Json& out) {
            return m_shellViewModel->getEditorWindowUI(windowId, out);
        },
        [this, windowId](const String& controlId, const String& eventName,
                         const Json& value) {
            m_shellViewModel->dispatchEditorEvent("window", windowId, controlId, eventName, value);
        },
        dock);
    auto* scroll = new QScrollArea(dock);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setWidget(remote);
    dock->setWidget(scroll, ads::CDockWidget::ForceNoScrollArea);
    dock->setFeature(ads::CDockWidget::DockWidgetPinnable,
                     m_layoutMode == WorkspaceLayoutMode::Collapsible);
    m_dockManager->addDockWidget(ads::RightDockWidgetArea, dock);
    m_editorWindowDocks.emplace_back(id, dock);

    connect(dock, &QObject::destroyed, this, [this, id]() {
        m_editorWindowDocks.erase(
            std::remove_if(m_editorWindowDocks.begin(), m_editorWindowDocks.end(),
                           [&id](const Pair<QString, ads::CDockWidget*>& entry) {
                               return entry.first == id;
                           }),
            m_editorWindowDocks.end());
    });
}

void EditorWindow::refreshEditorWindows()
{
    for (auto& [id, dock] : m_editorWindowDocks) {
        if (!dock) {
            continue;
        }
        auto* remote = qobject_cast<EditorRemoteWidget*>(dock->widget());
        if (remote) {
            remote->rebuildIfChanged();
        }
    }
}

void EditorWindow::setupPanelToggle(ads::CDockWidget* dock)
{
    QAction* action = dock->toggleViewAction();
    const QIcon checkIcon = editorThemedIcon(QStringLiteral("check.svg"));
    QPixmap blankPixmap(16, 16);
    blankPixmap.fill(Qt::transparent);
    const QIcon blankIcon(blankPixmap);
    const auto applyIcon = [action, checkIcon, blankIcon](bool checked) {
        action->setIcon(checked ? checkIcon : blankIcon);
    };
    applyIcon(action->isChecked());
    connect(dock, &ads::CDockWidget::viewToggled, this, applyIcon);
}

void EditorWindow::setupFloatingDockWindow(ads::CFloatingDockContainer* floating)
{
    if (!floating || floating->property("cakeryCustomTitleBar").toBool()) {
        return;
    }

    floating->setProperty("cakeryCustomTitleBar", true);
    floating->setProperty("editorWorkspace", true);
}

void EditorWindow::resetLayout()
{
    if (!m_layoutController || m_inWorkspaceStateApply) {
        return;
    }
    if (!m_maximizedViewId.isEmpty()) {
        restoreMaximizedView();
    }
    m_currentPresetName.clear();
    const QByteArray defaultState = m_layoutController->defaultState();
    if (!defaultState.isEmpty()) {
        applyWorkspaceLayoutState(defaultState, QString(), m_layoutMode);
        saveWorkspaceNow();
    }
}

void EditorWindow::registerViews()
{
    m_viewRegistry = create_scope<EditorViewRegistry>();
    m_viewDocks.clear();

    EditorViewDescriptor scene;
    scene.viewId = QStringLiteral("scene");
    scene.title = tr("Scene");
    scene.kind = EditorViewKind::Document;
    scene.closable = false;
    scene.movable = false;
    scene.floatable = false;
    scene.pinnable = false;
    scene.autoHideable = false;
    scene.maximizable = true;
    registerView(scene, m_sceneDock);

    if (m_gameDock) {
        EditorViewDescriptor game;
        game.viewId = QStringLiteral("game");
        game.title = tr("Game");
        game.kind = EditorViewKind::Document;
        game.closable = false;
        game.movable = false;
        game.floatable = false;
        game.pinnable = false;
        game.autoHideable = false;
        game.maximizable = true;
        registerView(game, m_gameDock);
    }

    const auto addTool = [this](const QString& viewId, const QString& title, ads::CDockWidget* dock) {
        EditorViewDescriptor descriptor;
        descriptor.viewId = viewId;
        descriptor.title = title;
        descriptor.kind = EditorViewKind::Tool;
        descriptor.autoHideable = true;
        registerView(descriptor, dock);
    };
    addTool(QStringLiteral("hierarchy"), tr("Hierarchy"), m_hierarchyDock);
    addTool(QStringLiteral("inspector"), tr("Inspector"), m_inspectorDock);
    addTool(QStringLiteral("project"), tr("Project"), m_projectDock);
    addTool(QStringLiteral("scriptExplorer"), tr("Script Explorer"), m_explorerDock);
    addTool(QStringLiteral("scriptOutline"), tr("Outline"), m_outlineDock);
    addTool(QStringLiteral("problems"), tr("Problems"), m_problemsDock);
    addTool(QStringLiteral("console"), tr("Console"), m_consoleDock);
    addTool(QStringLiteral("terminal"), tr("Terminal"), m_terminalDock);
    addTool(QStringLiteral("history"), tr("History"), m_historyDock);
    addTool(QStringLiteral("workflow"), tr("Workflow"), m_workflowDock);
    addTool(QStringLiteral("tilePalette"), tr("Tile Palette"), m_tilePaletteDock);
    addTool(QStringLiteral("tileLayers"), tr("Tile Layers"), m_tileLayersDock);
    addTool(QStringLiteral("gameSettings"), tr("Game Settings"), m_gameSettingsDock);
    addTool(QStringLiteral("engineSettings"), tr("Engine Settings"), m_engineSettingsDock);

    EditorViewDescriptor script;
    script.viewId = QStringLiteral("script");
    script.title = tr("Script");
    script.kind = EditorViewKind::Document;
    script.closable = true;
    script.movable = true;
    script.floatable = true;
    script.pinnable = false;
    script.autoHideable = false;
    script.maximizable = true;
    registerView(script, m_scriptDock);
}

void EditorWindow::registerView(const EditorViewDescriptor& descriptor, ads::CDockWidget* dock)
{
    if (!m_viewRegistry || descriptor.viewId.isEmpty() || !dock) {
        return;
    }
    m_viewRegistry->registerView(descriptor);
    m_viewDocks.insert(descriptor.viewId, dock);
    dock->setProperty("cakeryViewId", descriptor.viewId);
    if (!descriptor.iconName.isEmpty()) {
        dock->setIcon(editorThemedIcon(descriptor.iconName));
    }
    dock->setFeature(ads::CDockWidget::DockWidgetClosable, descriptor.closable);
    dock->setFeature(ads::CDockWidget::DockWidgetMovable, descriptor.movable);
    dock->setFeature(ads::CDockWidget::DockWidgetFloatable, descriptor.floatable);
    dock->setFeature(ads::CDockWidget::DockWidgetPinnable,
                     descriptor.pinnable && m_layoutMode == WorkspaceLayoutMode::Collapsible);
    setupDockTabContextMenu(dock);

    if (descriptor.kind == EditorViewKind::Document && descriptor.closable) {
        dock->setFeature(ads::CDockWidget::CustomCloseHandling, true);
        const QString viewId = descriptor.viewId;
        connect(dock, &ads::CDockWidget::closeRequested, this, [this, viewId]() {
            closeView(viewId);
        });
    }
}

ads::CDockWidget* EditorWindow::dockForView(const QString& viewId) const
{
    return m_viewDocks.value(viewId, nullptr);
}

QString EditorWindow::viewIdForDock(const ads::CDockWidget* dock) const
{
    if (!dock) {
        return QString();
    }
    for (auto it = m_viewDocks.constBegin(); it != m_viewDocks.constEnd(); ++it) {
        if (it.value() == dock) {
            return it.key();
        }
    }
    return QString();
}

void EditorWindow::setupDockTabContextMenu(ads::CDockWidget* dock)
{
    if (!dock) {
        return;
    }
    ads::CDockWidgetTab* tab = dock->tabWidget();
    if (!tab) {
        return;
    }
    tab->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(tab, &QWidget::customContextMenuRequested, this, [this, dock, tab](const QPoint& pos) {
        showTabContextMenu(dock, tab->mapToGlobal(pos));
    });
}

void EditorWindow::showTabContextMenu(ads::CDockWidget* dock, const QPoint& globalPos)
{
    if (!dock || !m_dockManager) {
        return;
    }
    const QString viewId = viewIdForDock(dock);
    const EditorViewDescriptor* descriptor = (m_viewRegistry && !viewId.isEmpty())
        ? m_viewRegistry->find(viewId)
        : nullptr;

    QMenu menu(this);
    if (!viewId.isEmpty() && isAutoHideAvailable(viewId)
        && dock->features().testFlag(ads::CDockWidget::DockWidgetPinnable)) {
        auto* autoHideAction = menu.addAction(dock->isAutoHide() ? tr("Pin") : tr("Auto Hide"));
        connect(autoHideAction, &QAction::triggered, this, [this, viewId]() {
            toggleAutoHideView(viewId);
        });
        auto* edge = menu.addMenu(tr("Move to Drawer"));
        const auto addEdge = [dock, edge](const QString& name, ads::SideBarLocation location) {
            edge->addAction(name, dock, [dock, location]() {
                dock->setPreferredAutoHideSideBarLocation(location);
                dock->setAutoHide(true, location);
            });
        };
        addEdge(tr("Left"), ads::SideBarLeft);
        addEdge(tr("Right"), ads::SideBarRight);
        addEdge(tr("Bottom"), ads::SideBarBottom);
    }

    const bool closable = !descriptor || descriptor->closable;
    if (closable) {
        if (!menu.isEmpty()) menu.addSeparator();
        auto* closeAction = menu.addAction(tr("Close"));
        connect(closeAction, &QAction::triggered, this, [this, dock, viewId]() {
            if (!viewId.isEmpty()) {
                closeView(viewId);
            } else if (dock->features().testFlag(ads::CDockWidget::DockWidgetClosable)) {
                dock->closeDockWidget();
            }
        });

        if (ads::CDockAreaWidget* area = dock->dockAreaWidget()) {
            const auto isClosableTab = [this](ads::CDockWidget* other) {
                if (!other || other->isClosed()) {
                    return false;
                }
                const QString otherId = viewIdForDock(other);
                const EditorViewDescriptor* otherDesc = (m_viewRegistry && !otherId.isEmpty())
                    ? m_viewRegistry->find(otherId)
                    : nullptr;
                if (otherDesc) {
                    return otherDesc->closable;
                }
                return other->features().testFlag(ads::CDockWidget::DockWidgetClosable);
            };
            int closableOthers = 0;
            int closableTabs = 0;
            for (ads::CDockWidget* other : area->dockWidgets()) {
                if (!isClosableTab(other)) {
                    continue;
                }
                ++closableTabs;
                if (other != dock) {
                    ++closableOthers;
                }
            }
            if (closableOthers > 0) {
                auto* closeOthersAction = menu.addAction(tr("Close Others"));
                connect(closeOthersAction, &QAction::triggered, this, [this, dock, area]() {
                    const QList<ads::CDockWidget*> docks = area->dockWidgets();
                    for (ads::CDockWidget* other : docks) {
                        if (!other || other == dock || other->isClosed()) {
                            continue;
                        }
                        const QString otherId = viewIdForDock(other);
                        if (!otherId.isEmpty()) {
                            closeView(otherId);
                        } else if (other->features().testFlag(ads::CDockWidget::DockWidgetClosable)) {
                            other->closeDockWidget();
                        }
                    }
                });
            }
            if (closableTabs > 0) {
                auto* closeAllAction = menu.addAction(tr("Close All"));
                connect(closeAllAction, &QAction::triggered, this, [this, area]() {
                    const QList<ads::CDockWidget*> docks = area->dockWidgets();
                    for (ads::CDockWidget* other : docks) {
                        if (!other || other->isClosed()) {
                            continue;
                        }
                        const QString otherId = viewIdForDock(other);
                        if (!otherId.isEmpty()) {
                            closeView(otherId);
                        } else if (other->features().testFlag(ads::CDockWidget::DockWidgetClosable)) {
                            other->closeDockWidget();
                        }
                    }
                });
            }
        }
    }

    if (!menu.isEmpty()) {
        menu.exec(globalPos);
    }
}

bool EditorWindow::openView(const QString& viewId)
{
    ads::CDockWidget* dock = dockForView(viewId);
    if (!dock) {
        return false;
    }
    if (!m_maximizedViewId.isEmpty()) {
        if (m_maximizedViewId != viewId) {
            maximizeView(viewId);
        }
        return true;
    }
    dock->toggleView(true);
    dock->setAsCurrentTab();
    dock->raise();
    QTimer::singleShot(0, this, [this]() { updateViewportHostGeometry(); });
    return true;
}

bool EditorWindow::closeView(const QString& viewId)
{
    ads::CDockWidget* dock = dockForView(viewId);
    if (!dock || dock->isClosed()) {
        return false;
    }
    const EditorViewDescriptor* descriptor = m_viewRegistry ? m_viewRegistry->find(viewId) : nullptr;
    if (descriptor && !descriptor->closable) {
        return false;
    }
    if (viewId == QStringLiteral("script") && m_scriptPanel && m_scriptPanel->hasUnsavedChanges()) {
        if (!promptUnsavedScripts()) {
            return false;
        }
    }
    if (AssetEditorPanel* editor = m_assetEditors.value(viewId, nullptr)) {
        if (editor->isDirty()) {
            UnsavedChangesDialog dialog(this);
            dialog.setWindowTitle(tr("Close Asset Editor"));
            dialog.setMessage(tr("\"%1\" has unsaved changes.")
                                  .arg(QFileInfo(editor->assetPath()).fileName()));
            dialog.adjustSize();
            dialog.move(frameGeometry().center() - dialog.rect().center());
            dialog.exec();
            const auto choice = dialog.result();
            if (choice == QMessageBox::Save) {
                if (!editor->save()) {
                    QMessageBox::warning(this, tr("Save Asset"),
                        tr("Could not save \"%1\".").arg(editor->assetPath()));
                    return false;
                }
            } else if (choice != QMessageBox::Discard) {
                return false;
            }
        }
    }
    if (m_maximizedViewId == viewId) {
        restoreMaximizedView();
    }
    const bool isAssetEditor = m_assetEditors.contains(viewId);
    dock->closeDockWidget();
    if (isAssetEditor) {
        m_assetEditors.remove(viewId);
        m_viewDocks.remove(viewId);
        if (m_viewRegistry) {
            m_viewRegistry->unregisterView(viewId);
        }
        dock->deleteDockWidget();
        if (m_inspector) m_inspector->refresh();
    }
    QTimer::singleShot(0, this, [this]() { updateViewportHostGeometry(); });
    return true;
}

bool EditorWindow::openAssetEditor(const QString& path)
{
    if (!m_assetEditorRegistry || !m_assetEditorRegistry->hasEditorForPath(path)) {
        return false;
    }
    // Asset edits bypass the document command path, so block them explicitly while Play is active.
    if (m_shellViewModel && m_shellViewModel->playState() != PlayState::Edit) {
        QToolTip::showText(QCursor::pos(), tr("Stop Play Mode before editing assets."), this, QRect(), 2500);
        return false;
    }
    const QString viewId = m_assetEditorRegistry->viewIdForPath(path);
    if (m_viewDocks.contains(viewId)) {
        return openView(viewId);
    }
    auto* editor = assetEditorFor(path);
    if (!editor) {
        return false;
    }
    editor->ensureEditor();
    const QString title = QFileInfo(path).fileName();
    ads::CDockWidget* dock = openDocumentTab(viewId, title, QString(), editor);
    if (!dock) return false;
    editor->show();
    setDocumentDirty(viewId, editor->isDirty());
    return true;
}

AssetEditorPanel* EditorWindow::assetEditorFor(const QString& path)
{
    if (!m_assetEditorRegistry->hasEditorForPath(path) || !QFileInfo(path).isFile()) return nullptr;
    const auto viewId = m_assetEditorRegistry->viewIdForPath(path);
    if (auto* existing = m_assetEditors.value(viewId, nullptr)) return existing;
    auto* editor = m_assetEditorRegistry->createEditor(path, m_context, this);
    if (!editor) return nullptr;
    editor->hide();
    editor->setEnabled(m_shellViewModel->playState() == PlayState::Edit);
    m_assetEditors.insert(viewId, editor);
    connect(editor, &AssetEditorPanel::openRequested, this, [this, path]() { openAssetEditor(path); });
    connect(editor, &AssetEditorPanel::dirtyChanged, this, [this, viewId](bool dirty) {
        setDocumentDirty(viewId, dirty);
    });
    connect(editor, &AssetEditorPanel::saved, this, [this, viewId]() {
        setDocumentDirty(viewId, false);
        if (m_projectPanel) {
            m_projectPanel->refresh();
        }
    });
    return editor;
}

QWidget* EditorWindow::assetProperties(const QString& path, QWidget* parent)
{
    auto* editor = assetEditorFor(path);
    if (!editor) return nullptr;
    const QString id = m_assetEditorRegistry->viewIdForPath(path);
    auto* box = editor->createInspector(parent);
    box->setObjectName(QStringLiteral("assetProperties"));
    box->setProperty("assetPath", editor->assetPath());
    box->setEnabled(m_shellViewModel->playState() == PlayState::Edit);
    // Inspector rebuilds can overlap until the next event turn. Only evict
    // a clean, tabless editor when its last property sheet goes away.
    editor->setProperty("propertySheets", editor->property("propertySheets").toInt() + 1);
    connect(box, &QObject::destroyed, this, [this, id, editor]() {
        if (m_assetEditors.value(id) != editor) return;
        const int count = editor->property("propertySheets").toInt() - 1;
        editor->setProperty("propertySheets", count);
        if (!count && !editor->isDirty() && !m_viewDocks.contains(id)) {
            m_assetEditors.remove(id);
            editor->deleteLater();
        }
    });
    return box;
}

void EditorWindow::hideView(const QString& viewId)
{
    if (ads::CDockWidget* dock = dockForView(viewId)) {
        dock->toggleView(false);
    }
}

void EditorWindow::toggleAutoHideView(const QString& viewId)
{
    if (!isAutoHideAvailable(viewId)) {
        return;
    }
    if (ads::CDockWidget* dock = dockForView(viewId)) {
        dock->toggleAutoHide();
    }
}

bool EditorWindow::isAutoHideAvailable(const QString& viewId) const
{
    if (m_layoutMode != WorkspaceLayoutMode::Collapsible) {
        return false;
    }
    const EditorViewDescriptor* descriptor = (m_viewRegistry && !viewId.isEmpty())
        ? m_viewRegistry->find(viewId)
        : nullptr;
    return descriptor && descriptor->autoHideable;
}

void EditorWindow::setLayoutMode(WorkspaceLayoutMode mode)
{
    if (m_layoutMode == mode) {
        return;
    }
    if (!m_maximizedViewId.isEmpty()) restoreMaximizedView();
    m_layoutMode = mode;
    m_currentPresetName.clear();
    applyLayoutModeCapabilities();
    if (mode == WorkspaceLayoutMode::Collapsible) {
        setupDrawers();
    } else {
        for (auto* dock : {m_hierarchyDock, m_inspectorDock, m_consoleDock})
            if (!dock->isClosed()) dock->setAsCurrentTab();
    }
    m_scriptWorkspaceActive = false;
    syncScriptWorkspace();
    if (m_console) {
        m_console->append(ConsoleLogLevel::Info,
            mode == WorkspaceLayoutMode::Collapsible
                ? tr("Workspace layout mode: Collapsible (UE-style)")
                : tr("Workspace layout mode: Classic (Unity-style)"),
            QStringLiteral("Workspace"));
    }
    saveWorkspaceNow();
}

void EditorWindow::applyLayoutModeCapabilities()
{
    const bool collapsible = m_layoutMode == WorkspaceLayoutMode::Collapsible;
    ads::CDockManager::setAutoHideConfigFlag(ads::CDockManager::DockAreaHasAutoHideButton, collapsible);

    const auto applyToDock = [collapsible](ads::CDockWidget* dock, bool pinnable) {
        if (!dock) {
            return;
        }
        if (auto* drawer = dock->autoHideDockContainer()) {
            dock->setPreferredAutoHideSideBarLocation(drawer->sideBarLocation());
        }
        if (!collapsible && dock->isAutoHide()) {
            if (ads::CDockAreaWidget* area = dock->dockAreaWidget()) {
                area->setAutoHide(false);
            }
        }
        dock->setFeature(ads::CDockWidget::DockWidgetPinnable, collapsible && pinnable);
    };
    for (auto it = m_viewDocks.constBegin(); it != m_viewDocks.constEnd(); ++it) {
        const EditorViewDescriptor* descriptor = m_viewRegistry ? m_viewRegistry->find(it.key()) : nullptr;
        applyToDock(it.value(), descriptor ? descriptor->pinnable : true);
    }
    for (auto& [id, dock] : m_editorWindowDocks) {
        Q_UNUSED(id);
        applyToDock(dock, true);
    }

    if (!m_dockManager) {
        return;
    }
    const QList<ads::CDockContainerWidget*> containers = m_dockManager->dockContainers();
    for (ads::CDockContainerWidget* container : containers) {
        if (!container) {
            continue;
        }
        const bool containerFloating = container->isFloating();
        const QList<ads::CDockAreaWidget*> areas = container->openedDockAreas();
        for (ads::CDockAreaWidget* area : areas) {
            if (!area || !area->titleBar()) {
                continue;
            }
            ads::CTitleBarButton* button = area->titleBar()->button(ads::TitleBarButtonAutoHide);
            if (!button) {
                continue;
            }
            const bool topLevel = area->isTopLevelArea();
            const bool show = collapsible && (area->isAutoHide() || !(topLevel && containerFloating));
            button->setVisible(show);
        }
    }
}

void EditorWindow::toggleMaximizeView(const QString& viewId)
{
    if (!m_maximizedViewId.isEmpty() && m_maximizedViewId == viewId) {
        restoreMaximizedView();
    } else if (!viewId.isEmpty()) {
        maximizeView(viewId);
    } else {
        toggleMaximizeActiveView();
    }
}

void EditorWindow::toggleMaximizeActiveView()
{
    if (!m_maximizedViewId.isEmpty()) {
        restoreMaximizedView();
        return;
    }
    QString target = QStringLiteral("scene");
    if (m_dockManager) {
        const QString focusedId = viewIdForDock(m_dockManager->focusedDockWidget());
        if (!focusedId.isEmpty()) {
            target = focusedId;
        }
    }
    maximizeView(target);
}

void EditorWindow::hideAllViewsExcept(const QString& keepViewId)
{
    for (auto it = m_viewDocks.constBegin(); it != m_viewDocks.constEnd(); ++it) {
        ads::CDockWidget* dock = it.value();
        if (!dock || it.key() == keepViewId || dock->isClosed()) {
            continue;
        }
        dock->toggleView(false);
    }
    for (auto& [id, dock] : m_editorWindowDocks) {
        Q_UNUSED(id);
        if (dock && !dock->isClosed()) {
            dock->toggleView(false);
        }
    }
}

void EditorWindow::maximizeView(const QString& viewId)
{
    if (!m_dockManager || m_inWorkspaceStateApply) {
        return;
    }
    ads::CDockWidget* target = dockForView(viewId);
    if (!target) {
        return;
    }
    const EditorViewDescriptor* descriptor = m_viewRegistry ? m_viewRegistry->find(viewId) : nullptr;
    if (descriptor && !descriptor->maximizable) {
        return;
    }
    if (!m_maximizedViewId.isEmpty() && m_maximizedViewId == viewId) {
        return;
    }

    if (m_maximizedViewId.isEmpty()) {
        m_preMaximizeState = m_dockManager->saveState(1);
    } else {
        m_inWorkspaceStateApply = true;
        m_dockManager->restoreState(m_preMaximizeState, 1);
        m_inWorkspaceStateApply = false;
        applyLayoutModeCapabilities();
    }

    m_inWorkspaceStateApply = true;
    if (target->autoHideDockContainer()) {
        target->toggleAutoHide();
    }
    hideAllViewsExcept(viewId);
    target->toggleView(true);
    target->setAsCurrentTab();
    target->raise();
    m_maximizedViewId = viewId;
    m_inWorkspaceStateApply = false;
    updateViewportHostGeometry();
    QTimer::singleShot(0, this, [this]() { updateViewportHostGeometry(); });
}

void EditorWindow::restoreMaximizedView()
{
    if (m_maximizedViewId.isEmpty() || !m_dockManager) {
        return;
    }
    const QByteArray snapshot = m_preMaximizeState;
    m_maximizedViewId.clear();
    m_preMaximizeState.clear();
    if (!snapshot.isEmpty()) {
        m_inWorkspaceStateApply = true;
        m_dockManager->restoreState(snapshot, 1);
        m_inWorkspaceStateApply = false;
        applyLayoutModeCapabilities();
    }
    updateViewportHostGeometry();
    QTimer::singleShot(0, this, [this]() { updateViewportHostGeometry(); });
}

void EditorWindow::setupDockAreaTitleBar(ads::CDockAreaWidget* area)
{
    if (!area || area->property("cakeryDockAreaConfigured").toBool()) {
        return;
    }
    ads::CDockAreaTitleBar* titleBar = area->titleBar();
    if (!titleBar) {
        return;
    }
    area->setProperty("cakeryDockAreaConfigured", true);
    applyRoundedCorners(area, 8);
    // The edge tab already names an open drawer. Keep the title bar's
    // drag area and pin controls, without repeating the same text.
    titleBar->autoHideTitleLabel()->setFixedWidth(0);
    // Keep the real draggable tabs below bottom tools. Mixed groups and
    // floating windows retain the standard title bar at the top.
    const auto syncTabs = [area]() {
        auto* layout = qobject_cast<QBoxLayout*>(area->layout());
        if (!layout) return;
        const auto docks = area->openedDockWidgets();
        bool bottom = !docks.isEmpty() && !area->isAutoHide();
        for (const auto* dock : docks) {
            if (dock->preferredAutoHideSideBarLocation() != ads::SideBarBottom
                || dock->isInFloatingContainer()) {
                bottom = false;
                break;
            }
        }
        layout->setDirection(bottom ? QBoxLayout::BottomToTop : QBoxLayout::TopToBottom);
    };
    connect(area, &ads::CDockAreaWidget::currentChanged, area, syncTabs, Qt::QueuedConnection);
    connect(area, &ads::CDockAreaWidget::viewToggled, area, syncTabs, Qt::QueuedConnection);
    connect(m_dockManager, &ads::CDockManager::stateRestored, area, syncTabs, Qt::QueuedConnection);
}

ads::CDockWidget* EditorWindow::openDocumentTab(const QString& viewId, const QString& title,
                                                const QString& iconName, QWidget* content)
{
    if (viewId.isEmpty() || !m_dockManager || !m_sceneDock) {
        return nullptr;
    }
    if (ads::CDockWidget* existing = dockForView(viewId)) {
        openView(viewId);
        return existing;
    }
    if (!m_viewRegistry) {
        m_viewRegistry = create_scope<EditorViewRegistry>();
    }

    auto* dock = new ads::CDockWidget(m_dockManager, title);
    dock->setObjectName(QStringLiteral("Document_") + viewId);
    if (content) {
        dock->setWidget(content, ads::CDockWidget::ForceNoScrollArea);
    }
    dock->setFeature(ads::CDockWidget::DockWidgetFocusable, true);

    EditorViewDescriptor descriptor;
    descriptor.viewId = viewId;
    descriptor.title = title;
    descriptor.iconName = iconName;
    descriptor.kind = EditorViewKind::Document;
    descriptor.closable = true;
    descriptor.movable = true;
    descriptor.floatable = true;
    descriptor.pinnable = false;
    descriptor.autoHideable = false;
    descriptor.maximizable = true;
    registerView(descriptor, dock);

    m_dockManager->addDockWidgetTabToArea(dock, m_sceneDock->dockAreaWidget());
    openView(viewId);
    return dock;
}

void EditorWindow::setDocumentDirty(const QString& viewId, bool dirty)
{
    ads::CDockWidget* dock = dockForView(viewId);
    const EditorViewDescriptor* descriptor = m_viewRegistry ? m_viewRegistry->find(viewId) : nullptr;
    if (!dock || !descriptor) {
        return;
    }
    const QString title = descriptor->title + (dirty ? QStringLiteral(" *") : QString());
    if (dock->windowTitle() != title) {
        dock->setWindowTitle(title);
    }
}

void EditorWindow::updateWorkspaceTabTitles()
{
    setDocumentDirty(QStringLiteral("scene"),
                     m_shellViewModel && m_shellViewModel->hasDocument() && m_shellViewModel->isDirty());
    setDocumentDirty(QStringLiteral("script"),
                     m_scriptPanel && m_scriptPanel->hasUnsavedChanges());
}

void EditorWindow::refreshLayoutMenu()
{
    if (!m_layoutMenu || !m_layoutController) {
        return;
    }
    populateLayoutMenu(m_layoutMenu);
}

void EditorWindow::populateLayoutMenu(QMenu* menu)
{
    if (!menu || !m_layoutController) {
        return;
    }
    menu->clear();

    auto* defaultLayoutAction = menu->addAction(tr("Default Layout"));
    connect(defaultLayoutAction, &QAction::triggered, this, [this]() {
        if (!m_maximizedViewId.isEmpty()) restoreMaximizedView();
        m_layoutMode = WorkspaceLayoutMode::Collapsible;
        resetLayout();
    });

    menu->addSeparator();
    auto* modeMenu = menu->addMenu(tr("Layout Mode"));
    auto* classicModeAction = modeMenu->addAction(tr("Classic (Unity-style)"));
    classicModeAction->setCheckable(true);
    classicModeAction->setChecked(m_layoutMode == WorkspaceLayoutMode::Classic);
    connect(classicModeAction, &QAction::triggered, this, [this]() {
        setLayoutMode(WorkspaceLayoutMode::Classic);
    });
    auto* collapsibleModeAction = modeMenu->addAction(tr("Collapsible (UE-style)"));
    collapsibleModeAction->setCheckable(true);
    collapsibleModeAction->setChecked(m_layoutMode == WorkspaceLayoutMode::Collapsible);
    connect(collapsibleModeAction, &QAction::triggered, this, [this]() {
        setLayoutMode(WorkspaceLayoutMode::Collapsible);
    });

    const QStringList presetNames = m_layoutController->listPresetNames();
    if (!presetNames.isEmpty()) {
        menu->addSeparator();
        for (const QString& name : presetNames) {
            auto* presetAction = menu->addAction(name);
            presetAction->setCheckable(true);
            presetAction->setChecked(name == m_currentPresetName);
            connect(presetAction, &QAction::triggered, this, [this, name]() {
                loadLayoutPreset(name);
            });
        }
    }

    menu->addSeparator();
    auto* saveAsAction = menu->addAction(tr("Save Layout As..."));
    connect(saveAsAction, &QAction::triggered, this, &EditorWindow::saveLayoutPresetAs);

    auto* resetAction = menu->addAction(tr("Reset Layout"));
    connect(resetAction, &QAction::triggered, this, [this]() {
        m_currentPresetName.clear();
        resetLayout();
    });
}

void EditorWindow::saveLayoutPresetAs()
{
    if (!m_layoutController) {
        return;
    }
    bool accepted = false;
    const QString name = requestEditorText(this, tr("Save Layout"), tr("Layout name:"),
                                           m_currentPresetName, &accepted).trimmed();
    if (!accepted || name.isEmpty()) {
        return;
    }
    if (!EditorLayoutController::isValidPresetName(name)) {
        QMessageBox::warning(this, tr("Save Layout"),
            tr("Layout names cannot be empty, longer than 48 characters, or contain \\ / : * ? \" < > |"));
        return;
    }
    const QByteArray state = captureWorkspaceAdsState();
    if (state.isEmpty()
        || !m_layoutController->savePreset(name, state, m_maximizedViewId, m_layoutMode)) {
        QMessageBox::warning(this, tr("Save Layout"),
                             tr("Could not save the layout preset '%1'.").arg(name));
        return;
    }
    m_currentPresetName = name;
    QToolTip::showText(QCursor::pos(), tr("Layout saved: %1").arg(name), this, QRect(), 3000);
}

bool EditorWindow::loadLayoutPreset(const QString& name)
{
    if (!m_layoutController) {
        return false;
    }
    QByteArray state;
    QString maximizedView;
    WorkspaceLayoutMode mode = WorkspaceLayoutMode::Classic;
    if (!m_layoutController->loadPreset(name, state, maximizedView, mode)) {
        QMessageBox::warning(this, tr("Load Layout"),
                             tr("Could not load the layout preset '%1'.").arg(name));
        return false;
    }
    m_currentPresetName = name;
    applyWorkspaceLayoutState(state, maximizedView, mode);
    saveWorkspaceNow();
    return true;
}

void EditorWindow::restoreWorkspaceLayout()
{
    if (!m_layoutController) {
        return;
    }
    QByteArray adsState;
    QString maximizedView;
    WorkspaceLayoutMode mode = WorkspaceLayoutMode::Classic;
    if (m_layoutController->loadLast(adsState, maximizedView, mode)) {
        applyWorkspaceLayoutState(adsState, maximizedView, mode);
    } else {
        m_layoutMode = WorkspaceLayoutMode::Collapsible;
        applyLayoutModeCapabilities();
    }
    m_lastSavedWorkspaceState = captureWorkspaceAdsState();
    m_lastSavedMaximizedView = m_maximizedViewId;
    m_lastSavedLayoutMode = m_layoutMode;
}

void EditorWindow::reloadProjectWorkspaceLayout()
{
    if (!m_layoutController) {
        return;
    }
    QByteArray adsState;
    QString maximizedView;
    WorkspaceLayoutMode mode = WorkspaceLayoutMode::Classic;
    if (!m_layoutController->loadLast(adsState, maximizedView, mode)) {
        return;
    }
    if (adsState == captureWorkspaceAdsState() && maximizedView == m_maximizedViewId
        && mode == m_layoutMode) {
        return;
    }
    applyWorkspaceLayoutState(adsState, maximizedView, mode);
    m_lastSavedWorkspaceState = captureWorkspaceAdsState();
    m_lastSavedMaximizedView = m_maximizedViewId;
    m_lastSavedLayoutMode = m_layoutMode;
}

void EditorWindow::applyWorkspaceLayoutState(const QByteArray& adsState, const QString& maximizedView,
                                             WorkspaceLayoutMode mode)
{
    if (!m_dockManager || adsState.isEmpty() || m_inWorkspaceStateApply) {
        return;
    }
    m_inWorkspaceStateApply = true;
    m_maximizedViewId.clear();
    m_preMaximizeState.clear();
    m_scriptWorkspaceActive = false;
    m_previousLeft.clear();
    m_previousRight.clear();
    m_layoutMode = mode;
    ads::CDockManager::setAutoHideConfigFlag(ads::CDockManager::DockAreaHasAutoHideButton,
                                             mode == WorkspaceLayoutMode::Collapsible);
    const bool restored = m_dockManager->restoreState(adsState, 1);
    m_inWorkspaceStateApply = false;

    if (!restored) {
        if (m_layoutController) {
            const QByteArray defaultState = m_layoutController->defaultState();
            if (!defaultState.isEmpty() && adsState != defaultState) {
                applyWorkspaceLayoutState(defaultState, QString(), WorkspaceLayoutMode::Collapsible);
            } else if (!defaultState.isEmpty()) {
                m_inWorkspaceStateApply = true;
                m_layoutMode = WorkspaceLayoutMode::Classic;
                ads::CDockManager::setAutoHideConfigFlag(
                    ads::CDockManager::DockAreaHasAutoHideButton, false);
                m_dockManager->restoreState(defaultState, 1);
                m_inWorkspaceStateApply = false;
                applyLayoutModeCapabilities();
            }
        }
        applyLayoutModeCapabilities();
        return;
    }

    // Layouts saved before the script tools existed have no areas for them.
    const auto restoreTool = [this](ads::CDockWidget* dock, ads::CDockWidget* anchor,
                                    ads::DockWidgetArea edge) {
        if (dock->dockAreaWidget()) return;
        if (anchor->dockAreaWidget() && !anchor->isAutoHide())
            m_dockManager->addDockWidgetTabToArea(dock, anchor->dockAreaWidget());
        else
            m_dockManager->addDockWidget(edge, dock);
        dock->toggleView(false);
    };
    restoreTool(m_explorerDock, m_hierarchyDock, ads::LeftDockWidgetArea);
    restoreTool(m_outlineDock, m_inspectorDock, ads::RightDockWidgetArea);
    restoreTool(m_problemsDock, m_consoleDock, ads::BottomDockWidgetArea);
    applyLayoutModeCapabilities();
    if (!maximizedView.isEmpty()) {
        const EditorViewDescriptor* descriptor = m_viewRegistry ? m_viewRegistry->find(maximizedView) : nullptr;
        if (descriptor && descriptor->maximizable) {
            maximizeView(maximizedView);
        }
    }
    updateWorkspaceTabTitles();
    QTimer::singleShot(0, this, [this]() {
        syncScriptWorkspace();
        updateViewportHostGeometry();
    });
}

void EditorWindow::updateViewportHostGeometry()
{
    if (!m_sceneSurface || !m_sceneDock) {
        return;
    }
    ads::CDockAreaWidget* area = m_sceneDock->dockAreaWidget();
    ads::CDockWidget* current = area ? area->currentDockWidget() : nullptr;
    QWidget* placeholder = nullptr;
    bool gameActive = false;
    if (current == m_sceneDock && m_sceneDock->widget() && !m_sceneDock->isClosed()) {
        placeholder = m_sceneViewportHost;
    } else if (m_gameDock && m_gamePanel && current == m_gameDock && !m_gameDock->isClosed()) {
        placeholder = m_gamePanel->viewportHost();
        gameActive = true;
    }
    if (!placeholder || !placeholder->isVisible() || placeholder->window() != this) {
        m_sceneSurface->hide();
        return;
    }
    QRect target = placeholder->rect();
    if (gameActive) {
        const double aspect = m_gamePanel->aspectRatio();
        if (aspect > 0.0 && target.width() > 0 && target.height() > 0) {
            int fitWidth = target.width();
            int fitHeight = static_cast<int>(std::lround(static_cast<double>(target.width()) / aspect));
            if (fitHeight > target.height()) {
                fitHeight = target.height();
                fitWidth = static_cast<int>(std::lround(static_cast<double>(target.height()) * aspect));
            }
            fitWidth = qMax(1, fitWidth);
            fitHeight = qMax(1, fitHeight);
            target = QRect((target.width() - fitWidth) / 2, (target.height() - fitHeight) / 2,
                           fitWidth, fitHeight);
        }
    }
    const QPoint topLeft = placeholder->mapTo(this, QPoint(0, 0));
    const QRect hostRect(topLeft.x() + target.x(), topLeft.y() + target.y(),
                         qMax(1, target.width()), qMax(1, target.height()));
    if (m_sceneSurface->geometry() != hostRect) {
        m_sceneSurface->setGeometry(hostRect);
    }
    setViewportPresentation(gameActive);
    if (!m_sceneSurface->isVisible()) {
        m_sceneSurface->show();
    }
    m_sceneSurface->raise();
    updateViewportMask();
}

// The native render surface is a sibling of the ADS host. Carve out exposed
// drawers so that both painting and hit testing reach the tool underneath.
void EditorWindow::updateViewportMask()
{
    if (!m_sceneSurface || !m_sceneSurface->isVisible() || !m_dockManager || !m_sceneDock) return;
    const QRect surface = m_sceneSurface->geometry();
    QRegion visible(surface);
    // The native surface is not a child of the masked dock area.
    if (auto* area = m_sceneDock->dockAreaWidget(); area && !area->mask().isEmpty()
        && area->window() == this) {
        visible &= area->mask().translated(area->mapTo(this, QPoint()));
    }
    for (auto* drawer : m_dockManager->autoHideWidgets()) {
        if (!drawer->isVisible() || drawer->window() != this) continue;
        const auto region = drawer->mask().isEmpty() ? QRegion(drawer->rect()) : drawer->mask();
        visible -= region.translated(drawer->mapTo(this, QPoint()));
    }
    if (visible == QRegion(surface)) {
        if (!m_sceneSurface->mask().isEmpty()) m_sceneSurface->clearMask();
    } else {
        // An empty QWidget mask means unrestricted, even on full occlusion.
        const QRegion clip = visible.isEmpty() ? QRegion(-2, -2, 1, 1)
                                              : visible.translated(-surface.topLeft());
        if (clip != m_sceneSurface->mask()) m_sceneSurface->setMask(clip);
    }
}

void EditorWindow::setViewportPresentation(bool gameView)
{
    if (m_gamePresentationActive == gameView) {
        return;
    }
    m_gamePresentationActive = gameView;
    if (m_sceneSurface) {
        m_sceneSurface->setGamePresentation(gameView);
    }
    m_context.session().execute(ViewportPresentationCommand{gameView});
}

QByteArray EditorWindow::captureWorkspaceAdsState() const
{
    if (!m_dockManager) {
        return QByteArray();
    }
    if (!m_maximizedViewId.isEmpty() && !m_preMaximizeState.isEmpty()) {
        return m_preMaximizeState;
    }
    return m_dockManager->saveState(1);
}

void EditorWindow::maybeAutoSaveWorkspace()
{
    if (!m_layoutController || m_inWorkspaceStateApply) {
        return;
    }
    const QByteArray state = captureWorkspaceAdsState();
    if (state.isEmpty()) {
        return;
    }
    if (state == m_lastSavedWorkspaceState && m_maximizedViewId == m_lastSavedMaximizedView
        && m_layoutMode == m_lastSavedLayoutMode) {
        return;
    }
    if (m_layoutController->saveLast(state, m_maximizedViewId, m_layoutMode)) {
        m_lastSavedWorkspaceState = state;
        m_lastSavedMaximizedView = m_maximizedViewId;
        m_lastSavedLayoutMode = m_layoutMode;
    }
}

void EditorWindow::saveWorkspaceNow()
{
    if (!m_layoutController || m_inWorkspaceStateApply) {
        return;
    }
    const QByteArray state = captureWorkspaceAdsState();
    if (state.isEmpty()) {
        return;
    }
    if (m_layoutController->saveLast(state, m_maximizedViewId, m_layoutMode)) {
        m_lastSavedWorkspaceState = state;
        m_lastSavedMaximizedView = m_maximizedViewId;
        m_lastSavedLayoutMode = m_layoutMode;
    }
}

void EditorWindow::finishDraftWrite()
{
    if (!m_draftWrite.valid()) return;
    try {
        if (m_draftWrite.get()) return;
    } catch (const std::exception& error) {
        qWarning() << "Draft autosave failed:" << error.what();
    }
    m_draftRevision.reset(); // Retry on the next timer even without another edit.
}

void EditorWindow::maybeAutoSaveDraft()
{
    if (!m_documentRecovery || !m_shellViewModel || m_suppressDraftCleanup) {
        return;
    }
    const auto& model = m_context.documentModel();
    if (!model.hasDocument() || !model.isDirty()) {
        return;
    }
    if (m_shellViewModel->playState() != PlayState::Edit) {
        return;
    }
    const QString projectRoot = ToQString(m_context.session().project().rootPath);
    const QString documentPath = ToQString(m_shellViewModel->documentPath());
    if (projectRoot.isEmpty() || documentPath.isEmpty()) {
        return;
    }
    if (m_draftWrite.valid() &&
        m_draftWrite.wait_for(std::chrono::seconds(0)) != std::future_status::ready) {
        return;
    }
    finishDraftWrite();
    if (m_draftRevision == model.revision()) return;
    try {
        // Take an owning snapshot here. The worker must never access the live model or Qt widgets.
        m_draftWrite = dodoe::TaskScheduler::Self().async(
            [recovery = *m_documentRecovery, projectRoot, documentPath, snapshot = model.document()] {
                return recovery.saveDraft(projectRoot, documentPath, EditorDocumentSerializer::toJson(snapshot));
            });
        m_draftRevision = model.revision();
    } catch (const std::exception& error) {
        qWarning() << "Could not schedule draft autosave:" << error.what();
    }
}

void EditorWindow::maybeClearDraft()
{
    if (m_suppressDraftCleanup || !m_documentRecovery || !m_shellViewModel) {
        return;
    }
    if (!m_shellViewModel->hasDocument() || m_shellViewModel->isDirty()) {
        return;
    }
    removeCurrentDraft();
}

void EditorWindow::removeCurrentDraft()
{
    // A late QSaveFile commit must not recreate a discarded draft.
    finishDraftWrite();
    m_draftRevision.reset();
    if (!m_documentRecovery || !m_shellViewModel) {
        return;
    }
    const QString projectRoot = ToQString(m_context.session().project().rootPath);
    const QString documentPath = ToQString(m_shellViewModel->documentPath());
    if (!projectRoot.isEmpty() && !documentPath.isEmpty()) {
        m_documentRecovery->removeDraft(projectRoot, documentPath);
    }
}

void EditorWindow::recoverProjectDrafts(const QString& projectRoot)
{
    if (!m_documentRecovery || projectRoot.isEmpty()) {
        return;
    }
    const QList<DocumentDraftInfo> drafts = m_documentRecovery->listDrafts(projectRoot);
    for (const DocumentDraftInfo& draft : drafts) {
        if (draft.documentPath.isEmpty()) {
            continue;
        }
        QMessageBox box(this);
        box.setIcon(QMessageBox::Question);
        box.setWindowTitle(tr("Recover Unsaved Scene"));
        box.setText(tr("Cakery found unsaved changes for \"%1\".")
                        .arg(QFileInfo(draft.documentPath).fileName()));
        box.setInformativeText(tr("Draft saved at %1. Recover the scene?").arg(draft.savedAt));
        QPushButton* recover = box.addButton(tr("Recover"), QMessageBox::AcceptRole);
        QPushButton* discard = box.addButton(tr("Discard"), QMessageBox::DestructiveRole);
        box.setDefaultButton(recover);
        box.exec();
        if (box.clickedButton() == recover) {
            Json documentJson;
            EditorDocument document;
            const bool parsed = m_documentRecovery->loadDraftDocument(draft, documentJson)
                && EditorDocumentSerializer::fromJson(documentJson, document);
            if (!parsed || !m_context.session().restoreRecoveredDocument(
                    ToDodoeString(draft.documentPath), document)) {
                if (m_console) {
                    m_console->append(ConsoleLogLevel::Warning,
                                      tr("Could not recover the draft for \"%1\".").arg(draft.documentPath),
                                      QStringLiteral("Recovery"));
                }
                continue;
            }
            if (m_console) {
                m_console->append(ConsoleLogLevel::Info,
                                  tr("Recovered unsaved scene \"%1\" from draft.").arg(draft.documentPath),
                                  QStringLiteral("Recovery"));
            }
        } else if (box.clickedButton() == discard) {
            m_documentRecovery->removeDraft(projectRoot, draft.documentPath);
        } else {
            break;
        }
    }
}

void EditorWindow::createTitleBar()
{
    m_titleBar = new QWidget(this);
    m_titleBar->setObjectName(QStringLiteral("editorTitleBar"));
    setMenuWidget(m_titleBar);
    m_titleBar->installEventFilter(this);

    auto* titleBarLayout = new QHBoxLayout(m_titleBar);
    titleBarLayout->setContentsMargins(10, 2, 0, 2);
    titleBarLayout->setSpacing(4);

    auto* titleIcon = new QLabel(m_titleBar);
    titleIcon->setObjectName(QStringLiteral("editorTitleIcon"));
    titleIcon->setFixedSize(22, 22);
    titleIcon->setAlignment(Qt::AlignCenter);
    titleIcon->setAttribute(Qt::WA_TransparentForMouseEvents);
    titleIcon->setPixmap(windowIcon().pixmap(QSize(18, 18)));
    if (windowIcon().isNull()) titleIcon->setText(QStringLiteral("C"));
    titleBarLayout->addWidget(titleIcon);

    m_menuBar = new QMenuBar(m_titleBar);
    m_menuBar->installEventFilter(this);
    titleBarLayout->addWidget(m_menuBar);

    titleBarLayout->addStretch();

    m_projectLabel = new ads::CElidingLabel(tr("No project open"), m_titleBar);
    m_projectLabel->setObjectName(QStringLiteral("workspaceProjectChip"));
    m_projectLabel->setElideMode(Qt::ElideMiddle);
    m_projectLabel->setMaximumWidth(220);
    m_projectLabel->setMinimumWidth(60);
    m_projectLabel->setFixedHeight(20);
    m_projectLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_projectLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
    titleBarLayout->addWidget(m_projectLabel);
    m_sceneLabel = new ads::CElidingLabel(m_titleBar);
    m_sceneLabel->setObjectName(QStringLiteral("workspaceSceneName"));
    m_sceneLabel->setElideMode(Qt::ElideMiddle);
    m_sceneLabel->setMinimumWidth(0);
    m_sceneLabel->setMaximumWidth(260);
    m_sceneLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
    titleBarLayout->addWidget(m_sceneLabel);

    auto* minButton = new QToolButton(m_titleBar);
    minButton->setObjectName(QStringLiteral("windowMinButton"));
    minButton->setIcon(editorIcon(QStringLiteral("minus.svg")));
    minButton->setIconSize(QSize(16, 16));
    minButton->setToolTip(tr("Minimize"));
    connect(minButton, &QToolButton::clicked, this, &QWidget::showMinimized);
    titleBarLayout->addWidget(minButton);

    m_maxButton = new QToolButton(m_titleBar);
    m_maxButton->setObjectName(QStringLiteral("windowMaxButton"));
    m_maxButton->setIcon(editorIcon(QStringLiteral("maximize-2.svg")));
    m_maxButton->setIconSize(QSize(16, 16));
    m_maxButton->setToolTip(tr("Maximize"));
    connect(m_maxButton, &QToolButton::clicked, this, &EditorWindow::toggleMaximize);
    titleBarLayout->addWidget(m_maxButton);

    auto* closeButton = new QToolButton(m_titleBar);
    closeButton->setObjectName(QStringLiteral("windowCloseButton"));
    closeButton->setIcon(editorIcon(QStringLiteral("x.svg")));
    closeButton->setIconSize(QSize(16, 16));
    closeButton->setToolTip(tr("Close"));
    connect(closeButton, &QToolButton::clicked, this, &QWidget::close);
    titleBarLayout->addWidget(closeButton);
}

void EditorWindow::createTransformToolActions()
{
    auto* toolGroup = new QActionGroup(this);
    toolGroup->setExclusive(true);
    struct SceneTool {
        QString tooltip;
        QString icon;
        GizmoMode mode;
    };
    const SceneTool sceneTools[] = {
        {tr("Hand (Q)"), QStringLiteral("hand.svg"), GizmoMode::None},
        {tr("Move (W)"), QStringLiteral("move-3d.svg"), GizmoMode::Translate},
        {tr("Rotate (E)"), QStringLiteral("rotate-3d.svg"), GizmoMode::Rotate},
        {tr("Scale (R)"), QStringLiteral("scale-3d.svg"), GizmoMode::Scale},
    };
    int toolIndex = 0;
    for (const SceneTool& sceneTool : sceneTools) {
        auto* action = new QAction(editorThemedIcon(sceneTool.icon), sceneTool.tooltip, this);
        action->setCheckable(true);
        action->setToolTip(sceneTool.tooltip);
        action->setProperty("sceneTool", QString::fromLatin1(gizmoModeName(sceneTool.mode)));
        toolGroup->addAction(action);
        if (toolIndex < 4) {
            m_sceneToolActions[toolIndex] = action;
        }
        if (sceneTool.mode == GizmoMode::Translate) action->setChecked(true);
        connect(action, &QAction::triggered, this, [this, mode = sceneTool.mode]() {
            m_shellViewModel->setGizmoMode(mode);
            if (m_sceneSurface) m_sceneSurface->setFocus(Qt::OtherFocusReason);
        });
        ++toolIndex;
    }
}

void EditorWindow::buildSnapMenu()
{
    auto* menu = qobject_cast<QMenu*>(sender());
    if (!menu) {
        return;
    }
    menu->clear();
    auto* enabled = menu->addAction(tr("Snap Enabled"));
    enabled->setCheckable(true);
    enabled->setChecked(m_shellViewModel->isGizmoSnapEnabled());
    connect(enabled, &QAction::triggered, this, [this](bool checked) {
        if (m_gridSnapAction) m_gridSnapAction->setChecked(checked);
        m_shellViewModel->setGizmoSnap(checked);
    });
    menu->addSeparator();
    const auto addStepSubmenu = [this, menu](const QString& title, const QList<float>& values,
                                             float current, const QString& suffix,
                                             const std::function<void(float)>& apply) {
        auto* submenu = menu->addMenu(title);
        auto* group = new QActionGroup(submenu);
        group->setExclusive(true);
        for (const float value : values) {
            QString label = QString::number(value, 'g', 4);
            if (!suffix.isEmpty()) label += suffix;
            auto* action = submenu->addAction(label);
            action->setCheckable(true);
            action->setChecked(std::abs(current - value) < 1e-4f);
            group->addAction(action);
            connect(action, &QAction::triggered, this, [this, value, apply]() {
                if (apply) {
                    apply(value);
                } else {
                    m_shellViewModel->setGizmoSnapStep(
                        value, m_shellViewModel->gizmoSnapRotate(), m_shellViewModel->gizmoSnapScale());
                }
            });
        }
    };
    addStepSubmenu(tr("Move Step"), {0.1f, 0.25f, 0.5f, 1.0f, 2.0f},
                   m_shellViewModel->gizmoSnapTranslate(), QString(),
                   [this](float value) {
                       m_shellViewModel->setGizmoSnapStep(
                           value, m_shellViewModel->gizmoSnapRotate(), m_shellViewModel->gizmoSnapScale());
                   });
    addStepSubmenu(tr("Rotate Step"), {5.0f, 15.0f, 30.0f, 45.0f, 90.0f},
                   m_shellViewModel->gizmoSnapRotate(), QStringLiteral("\u00b0"),
                   [this](float value) {
                       m_shellViewModel->setGizmoSnapStep(
                           m_shellViewModel->gizmoSnapTranslate(), value, m_shellViewModel->gizmoSnapScale());
                   });
    addStepSubmenu(tr("Scale Step"), {0.05f, 0.1f, 0.25f, 0.5f},
                   m_shellViewModel->gizmoSnapScale(), QString(),
                   [this](float value) {
                       m_shellViewModel->setGizmoSnapStep(
                           m_shellViewModel->gizmoSnapTranslate(), m_shellViewModel->gizmoSnapRotate(), value);
                   });
}

void EditorWindow::updateGizmoHandleActions()
{
    const bool center = m_shellViewModel->isPivotCenter();
    const bool local = m_shellViewModel->isLocalSpace();
    if (m_pivotAction) {
        QSignalBlocker blocker(m_pivotAction);
        m_pivotAction->setChecked(!center);
    }
    if (m_centerAction) {
        QSignalBlocker blocker(m_centerAction);
        m_centerAction->setChecked(center);
    }
    if (m_worldAction) {
        QSignalBlocker blocker(m_worldAction);
        m_worldAction->setChecked(!local);
    }
    if (m_localAction) {
        QSignalBlocker blocker(m_localAction);
        m_localAction->setChecked(local);
    }
}

void EditorWindow::createToolbar()
{
    m_editorToolbar = addToolBar(tr("Tools"));
    m_editorToolbar->setObjectName(QStringLiteral("editorToolbar"));
    m_editorToolbar->setMovable(false);
    m_editorToolbar->setFloatable(false);
    m_editorToolbar->setIconSize(QSize(16, 16));
    m_editorToolbar->setMinimumHeight(36);

    // Native insets keep the end widgets clear of the frameless window edges.
    const auto addInset = [this]() {
        auto* inset = new QWidget(m_editorToolbar);
        inset->setFixedSize(8, 1);
        m_editorToolbar->addWidget(inset);
    };
    addInset();

    createTransformToolActions();

    // Transform tools group (Hand / Move / Rotate / Scale).
    auto* toolsGroup = makeToolbarGroup(m_editorToolbar);
    for (QAction* action : m_sceneToolActions) {
        if (!action) continue;
        QToolButton* button = makeGroupButton(toolsGroup, action, QStringLiteral("toolbarToolButton"));
        button->setProperty("sceneTool", action->property("sceneTool"));
    }
    m_editorToolbar->addWidget(toolsGroup);
    m_editorToolbar->addWidget(makeToolbarSeparator(m_editorToolbar));

    // Handle group (Pivot / Center and World / Local).
    auto* handleGroup = makeToolbarGroup(m_editorToolbar);
    auto* pivotGroup = new QActionGroup(this);
    pivotGroup->setExclusive(true);
    m_pivotAction = new QAction(editorThemedIcon(QStringLiteral("pivot.svg")), tr("Pivot"), this);
    m_pivotAction->setCheckable(true);
    m_pivotAction->setChecked(true);
    m_pivotAction->setToolTip(tr("Transform around the object's pivot"));
    connect(m_pivotAction, &QAction::triggered, this, [this]() {
        m_shellViewModel->setGizmoPivotCenter(false);
    });
    pivotGroup->addAction(m_pivotAction);
    m_centerAction = new QAction(editorThemedIcon(QStringLiteral("center.svg")), tr("Center"), this);
    m_centerAction->setCheckable(true);
    m_centerAction->setToolTip(tr("Transform around the selection center"));
    connect(m_centerAction, &QAction::triggered, this, [this]() {
        m_shellViewModel->setGizmoPivotCenter(true);
    });
    pivotGroup->addAction(m_centerAction);
    makeGroupButton(handleGroup, m_pivotAction, QStringLiteral("toolbarToolButton"));
    makeGroupButton(handleGroup, m_centerAction, QStringLiteral("toolbarToolButton"));

    auto* spaceGroup = new QActionGroup(this);
    spaceGroup->setExclusive(true);
    m_worldAction = new QAction(editorThemedIcon(QStringLiteral("world.svg")), tr("World"), this);
    m_worldAction->setCheckable(true);
    m_worldAction->setChecked(true);
    m_worldAction->setToolTip(tr("Transform in world space"));
    connect(m_worldAction, &QAction::triggered, this, [this]() {
        m_shellViewModel->setGizmoLocalSpace(false);
    });
    spaceGroup->addAction(m_worldAction);
    m_localAction = new QAction(editorThemedIcon(QStringLiteral("local.svg")), tr("Local"), this);
    m_localAction->setCheckable(true);
    m_localAction->setToolTip(tr("Transform in local space"));
    connect(m_localAction, &QAction::triggered, this, [this]() {
        m_shellViewModel->setGizmoLocalSpace(true);
    });
    spaceGroup->addAction(m_localAction);
    makeGroupButton(handleGroup, m_worldAction, QStringLiteral("toolbarToolButton"));
    makeGroupButton(handleGroup, m_localAction, QStringLiteral("toolbarToolButton"));
    m_editorToolbar->addWidget(handleGroup);
    m_editorToolbar->addWidget(makeToolbarSeparator(m_editorToolbar));

    // Snap group (snap toggle + snap step menu).
    auto* snapGroup = makeToolbarGroup(m_editorToolbar);
    m_gridSnapAction = new QAction(editorThemedIcon(QStringLiteral("magnet.svg")), tr("Snap"), this);
    m_gridSnapAction->setCheckable(true);
    m_gridSnapAction->setChecked(m_shellViewModel->isGizmoSnapEnabled());
    m_gridSnapAction->setToolTip(tr("Toggle snapping (hold Ctrl while dragging to snap temporarily)"));
    connect(m_gridSnapAction, &QAction::triggered, this, [this](bool checked) {
        m_shellViewModel->setGizmoSnap(checked);
    });
    makeGroupButton(snapGroup, m_gridSnapAction, QStringLiteral("toolbarToolButton"));
    auto* snapMenu = new QMenu(this);
    connect(snapMenu, &QMenu::aboutToShow, this, &EditorWindow::buildSnapMenu);
    QToolButton* snapMenuButton = makeMenuButton(snapGroup, QStringLiteral("chevron-down.svg"),
        tr("Snap step settings"), QStringLiteral("toolbarMenuButton"));
    snapMenuButton->setMenu(snapMenu);
    m_editorToolbar->addWidget(snapGroup);

    // The runtime group is positioned independently of the tool widths.
    m_editorToolbar->addWidget(makeToolbarSpacer(m_editorToolbar));

    auto* playGroup = makeToolbarGroup(m_editorToolbar);
    playGroup->setObjectName(QStringLiteral("runtimeGroup"));
    struct RuntimeButton {
        QString tooltip;
        QString icon;
        PlayAction action;
        const char* name;
    };
    const RuntimeButton runtimeButtons[] = {
        {tr("Play (F5)"), QStringLiteral("play.svg"), PlayAction::Play, "play"},
        {tr("Pause (F6)"), QStringLiteral("pause.svg"), PlayAction::Pause, "pause"},
        {tr("Step (F10)"), QStringLiteral("step-forward.svg"), PlayAction::Step, "step"},
        {tr("Restart (Ctrl+F5)"), QStringLiteral("refresh-ccw.svg"), PlayAction::Restart, "restart"},
        {tr("Stop (Shift+F5)"), QStringLiteral("square.svg"), PlayAction::Stop, "stop"},
    };
    for (const RuntimeButton& runtimeButton : runtimeButtons) {
        auto* button = new QToolButton(playGroup);
        button->setObjectName(QStringLiteral("runtimeToolButton"));
        button->setProperty("runtimeCommand", QString::fromLatin1(runtimeButton.name));
        button->setIcon(editorThemedIcon(runtimeButton.icon));
        button->setCheckable(runtimeButton.action == PlayAction::Play || runtimeButton.action == PlayAction::Pause);
        button->setFocusPolicy(Qt::NoFocus);
        button->setAccessibleName(runtimeButton.tooltip);
        button->setIconSize(QSize(18, 18));
        button->setFixedSize(30, 28);
        button->setAutoRaise(true);
        button->setToolTip(runtimeButton.tooltip);
        connect(button, &QToolButton::clicked, this, [this, action = runtimeButton.action]() {
            if (action == PlayAction::Stop) {
                stopPlayWithPrompt();
                updateRuntimeControls();
                return;
            }
            if (action == PlayAction::Pause) {
                m_shellViewModel->pauseOrResume();
                updateRuntimeControls();
                return;
            }
            if (action == PlayAction::Step) {
                m_shellViewModel->stepPlay();
                updateRuntimeControls();
                return;
            }
            if (action == PlayAction::Restart) {
                m_shellViewModel->restartPlay();
                updateRuntimeControls();
                return;
            }
            m_shellViewModel->play();
            updateRuntimeControls();
        });
        if (runtimeButton.action == PlayAction::Play) {
            m_playButton = button;
        } else if (runtimeButton.action == PlayAction::Pause) {
            m_pauseButton = button;
        } else if (runtimeButton.action == PlayAction::Step) {
            m_stepButton = button;
        } else if (runtimeButton.action == PlayAction::Restart) {
            m_restartButton = button;
        } else {
            m_stopButton = button;
        }
        addGroupWidget(playGroup, button);
    }
    playGroup->adjustSize();
    playGroup->show();

    // Right side: layout menu and settings menu.
    m_toolbarLayoutMenu = new QMenu(this);
    connect(m_toolbarLayoutMenu, &QMenu::aboutToShow, this, [this]() {
        populateLayoutMenu(m_toolbarLayoutMenu);
    });
    QToolButton* layoutButton = makeMenuButton(m_editorToolbar, QStringLiteral("grid.svg"),
        tr("Panels and workspace layout"), QStringLiteral("workspaceToolbarButton"));
    layoutButton->setMenu(m_toolbarLayoutMenu);
    m_editorToolbar->addWidget(layoutButton);

    m_toolbarSettingsMenu = new QMenu(this);
    auto* gameSettingsEntry = m_toolbarSettingsMenu->addAction(tr("Game Settings"));
    connect(gameSettingsEntry, &QAction::triggered, this, [this]() {
        if (m_gameSettingsDock) {
            m_gameSettingsDock->toggleView(true);
            m_gameSettingsDock->raise();
        }
    });
    auto* engineSettingsEntry = m_toolbarSettingsMenu->addAction(tr("Engine Settings"));
    connect(engineSettingsEntry, &QAction::triggered, this, [this]() {
        if (m_engineSettingsDock) {
            m_engineSettingsDock->toggleView(true);
            m_engineSettingsDock->raise();
        }
    });
    m_toolbarSettingsMenu->addSeparator();
    auto* tagsAndLayersEntry = m_toolbarSettingsMenu->addAction(tr("Tags and Layers..."));
    connect(tagsAndLayersEntry, &QAction::triggered, this, [this]() {
        TagsAndLayersDialog dialog(this);
        dialog.exec();
        if (m_inspector) m_inspector->refresh();
        if (m_hierarchy) m_hierarchy->refresh();
    });
    auto* physicsSettingsEntry = m_toolbarSettingsMenu->addAction(tr("Physics..."));
    connect(physicsSettingsEntry, &QAction::triggered, this, [this]() {
        PhysicsSettingsDialog dialog(this);
        dialog.exec();
    });
    QToolButton* settingsButton = makeMenuButton(m_editorToolbar, QStringLiteral("settings.svg"),
        tr("Project settings"), QStringLiteral("workspaceToolbarButton"));
    settingsButton->setMenu(m_toolbarSettingsMenu);
    m_editorToolbar->addWidget(settingsButton);

    addInset();
}

void EditorWindow::showInspector()
{
    if (!m_inspectorDock || m_inspectorDock->isVisible()) return;
    if (m_inspectorDock->isAutoHide() && m_projectDock && m_projectDock->isAutoHide()
        && m_projectDock->isVisible()) return;
    m_inspectorDock->toggleView(true);
    m_inspectorDock->setAsCurrentTab();
    if (m_inspectorDock->isInFloatingContainer()) m_inspectorDock->window()->raise();
}

void EditorWindow::toggleMaximize()
{
    if (windowState().testFlag(Qt::WindowMaximized) || isFullScreen()) {
        showNormal();
    } else {
        showMaximized();
    }
}

void EditorWindow::updateMaximizeButton()
{
    if (!m_maxButton) {
        return;
    }
    const bool restore = isMaximized() || isFullScreen();
    m_maxButton->setIcon(editorIcon(restore ? QStringLiteral("minimize-2.svg")
                                             : QStringLiteral("maximize-2.svg")));
    m_maxButton->setToolTip(restore ? tr("Restore Down") : tr("Maximize"));
}

void EditorWindow::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::WindowStateChange && m_safePointTimer && !isMinimized()) {
        m_safePointTimer->setInterval(16);
    }
    if (event->type() == QEvent::WindowStateChange && m_maxButton) {
        updateMaximizeButton();
        applyWindowsFrameAttributes(this);
    }
    QMainWindow::changeEvent(event);
}

bool EditorWindow::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_editorToolbar && m_playButton
        && (event->type() == QEvent::Resize || event->type() == QEvent::Show
            || event->type() == QEvent::LayoutRequest)) {
        auto* group = m_playButton->parentWidget();
        group->adjustSize();
        group->move((m_editorToolbar->width() - group->width()) / 2,
                    (m_editorToolbar->height() - group->height()) / 2);
        group->raise();
    }
    if (event->type() == QEvent::Resize || event->type() == QEvent::Move
        || event->type() == QEvent::Show || event->type() == QEvent::Hide) {
        if (watched == m_sceneViewportHost
            || (m_gamePanel && watched == m_gamePanel->viewportHost())
            || (watched == this && event->type() != QEvent::Hide)) {
            updateViewportHostGeometry();
        }
    }
    if (event->type() == QEvent::MouseButtonDblClick
        && static_cast<QMouseEvent*>(event)->button() == Qt::LeftButton) {
        if (auto* tab = qobject_cast<ads::CDockWidgetTab*>(watched)) {
            const auto id = viewIdForDock(tab->dockWidget());
            if (!id.isEmpty()) {
                QTimer::singleShot(0, this, [this, id]() { toggleMaximizeView(id); });
                return true;
            }
        }
    }
    if (event->type() == QEvent::Show || event->type() == QEvent::Hide
        || event->type() == QEvent::Move || event->type() == QEvent::Resize) {
        if (auto* drawer = qobject_cast<ads::CAutoHideDockContainer*>(watched);
            drawer && drawer->window() == this) {
            if (event->type() == QEvent::Show && !m_inWorkspaceStateApply) {
                for (auto* other : m_dockManager->autoHideWidgets()) {
                    if (other != drawer && other->isVisible()) other->collapseView(true);
                }
                auto* reveal = new QVariantAnimation(drawer);
                reveal->setObjectName(QStringLiteral("drawerReveal"));
                reveal->setDuration(115);
                reveal->setStartValue(0.0);
                reveal->setEndValue(1.0);
                reveal->setEasingCurve(QEasingCurve::OutCubic);
                connect(reveal, &QVariantAnimation::valueChanged, this, [this, drawer](const QVariant& v) {
                    QRect clip = drawer->rect();
                    const int w = qMax(1, qRound(clip.width() * v.toDouble()));
                    const int h = qMax(1, qRound(clip.height() * v.toDouble()));
                    switch (drawer->sideBarLocation()) {
                    case ads::SideBarLeft: clip.setWidth(w); break;
                    case ads::SideBarRight: clip.setLeft(clip.width() - w); break;
                    case ads::SideBarBottom: clip.setTop(clip.height() - h); break;
                    default: clip.setHeight(h); break;
                    }
                    if (v.toDouble() >= 1.0) drawer->clearMask();
                    else drawer->setMask(QRegion(clip));
                    updateViewportMask();
                });
                drawer->setMask(QRegion(-2, -2, 1, 1));
                reveal->start(QAbstractAnimation::DeleteWhenStopped);
            } else if (event->type() == QEvent::Hide) {
                for (auto* anim : drawer->findChildren<QVariantAnimation*>(QStringLiteral("drawerReveal")))
                    anim->stop();
                drawer->clearMask();
            }
            updateViewportMask();
        }
    }

    if (event->type() == QEvent::Show) {
        if (auto* menu = qobject_cast<QMenu*>(watched);
            menu && isAncestorOf(menu) && !menu->property("editorMenuMask").toBool()) {
            menu->setProperty("editorMenuMask", true);
            applyRoundedCorners(menu, 8);
        }
        if (auto* messageBox = qobject_cast<QMessageBox*>(watched)) {
            setupFramelessMessageBox(messageBox);
        }
    }

    if (event->type() == QEvent::MouseButtonPress) {
        auto* watchedWidget = qobject_cast<QWidget*>(watched);
        // ADS only handles clicks inside its own hierarchy. The native scene,
        // main toolbar and status strip live outside that tree.
        if (watchedWidget && watchedWidget->window() == this && watchedWidget != m_dockManager
            && !m_dockManager->isAncestorOf(watchedWidget)) {
            for (auto* drawer : m_dockManager->autoHideWidgets())
                if (drawer->isVisible()) drawer->collapseView(true);
        }
        auto* mouse = static_cast<QMouseEvent*>(event);
        if (watchedWidget && watchedWidget->window() == this
            && mouse->button() == Qt::LeftButton) {
            QWidget* focus = focusWidget();
            QWidget* target = QApplication::widgetAt(mouse->globalPosition().toPoint());
            bool clickedInsideFocus = false;
            bool clickedFocusable = false;
            for (QWidget* ancestor = target; ancestor; ancestor = ancestor->parentWidget()) {
                if (ancestor == focus)
                    clickedInsideFocus = true;
                if (ancestor->focusPolicy() != Qt::NoFocus
                    || qobject_cast<QAbstractButton*>(ancestor)
                    || qobject_cast<QLineEdit*>(ancestor)
                    || qobject_cast<QComboBox*>(ancestor)) {
                    clickedFocusable = true;
                    break;
                }
            }
            if (focus && !clickedInsideFocus && !clickedFocusable)
                focus->clearFocus();
        }
        auto* floating = floatingWindowAncestor(watched);
        if (floating && mouse->button() == Qt::LeftButton && floating->windowHandle()
            && !floating->isMaximized()) {
            const QPoint pos = floating->mapFromGlobal(mouse->globalPosition().toPoint());
            constexpr int border = 6;
            Qt::Edges edges;
            if (pos.x() < border) edges |= Qt::LeftEdge;
            if (pos.x() >= floating->width() - border) edges |= Qt::RightEdge;
            if (pos.y() >= floating->height() - border) edges |= Qt::BottomEdge;
            if (edges != Qt::Edges() && floating->windowHandle()->startSystemResize(edges)) {
                return true;
            }
        }
    }

    const bool dragSurface = (watched == m_titleBar);
    const bool menuSurface = qobject_cast<QMenuBar*>(watched) != nullptr;
    if (event->type() == QEvent::MouseButtonPress) {
        auto* mouse = static_cast<QMouseEvent*>(event);
        const bool draggable = dragSurface
            || (menuSurface && !overMenuAction(qobject_cast<QMenuBar*>(watched), mouse->pos()));
        if (draggable && mouse->button() == Qt::LeftButton && windowHandle()) {
            windowHandle()->startSystemMove();
            return true;
        }
    } else if (event->type() == QEvent::MouseButtonDblClick) {
        auto* mouse = static_cast<QMouseEvent*>(event);
        const bool draggable = dragSurface
            || (menuSurface && !overMenuAction(qobject_cast<QMenuBar*>(watched), mouse->pos()));
        if (draggable && mouse->button() == Qt::LeftButton) {
            toggleMaximize();
            return true;
        }
    }
    return QMainWindow::eventFilter(watched, event);
}

bool EditorWindow::nativeEvent(const QByteArray& eventType, void* message, qintptr* result)
{
#ifdef _WIN32
    if (eventType == "windows_generic_MSG" || eventType == "windows_dispatcher_MSG") {
        MSG* msg = static_cast<MSG*>(message);
        if (msg->message == WM_NCHITTEST) {
            const int x = GET_X_LPARAM(msg->lParam);
            const int y = GET_Y_LPARAM(msg->lParam);
            const qreal dpr = devicePixelRatioF();
            const QPoint pos = mapFromGlobal(QPoint(
                static_cast<int>(std::lround(static_cast<qreal>(x) / dpr)),
                static_cast<int>(std::lround(static_cast<qreal>(y) / dpr))));
            const int border = 6;
            const bool resizable = !isMaximized() && !isFullScreen();
            const bool left = pos.x() < border;
            const bool right = pos.x() >= width() - border;
            const bool top = pos.y() < border;
            const bool bottom = pos.y() >= height() - border;
            if (resizable) {
                if (top && left) { *result = HTTOPLEFT; return true; }
                if (top && right) { *result = HTTOPRIGHT; return true; }
                if (bottom && left) { *result = HTBOTTOMLEFT; return true; }
                if (bottom && right) { *result = HTBOTTOMRIGHT; return true; }
                if (left) { *result = HTLEFT; return true; }
                if (right) { *result = HTRIGHT; return true; }
                if (top) { *result = HTTOP; return true; }
                if (bottom) { *result = HTBOTTOM; return true; }
            }
            const bool inTopArea = (m_titleBar && m_titleBar->geometry().contains(pos));
            if (inTopArea && !overInteractiveChild(pos)) {
                *result = HTCAPTION;
                return true;
            }
        } else if (msg->message == WM_GETMINMAXINFO) {
            MINMAXINFO* mmi = reinterpret_cast<MINMAXINFO*>(msg->lParam);
            RECT work{0, 0, 0, 0};
            SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
            mmi->ptMaxPosition.x = work.left;
            mmi->ptMaxPosition.y = work.top;
            mmi->ptMaxSize.x = work.right - work.left;
            mmi->ptMaxSize.y = work.bottom - work.top;
            *result = 0;
            return true;
        }
    }
#endif
    return QMainWindow::nativeEvent(eventType, message, result);
}

bool EditorWindow::overInteractiveChild(const QPoint& pos) const
{
    QWidget* child = childAt(pos);
    while (child && child != this) {
        if (qobject_cast<QAbstractButton*>(child)) {
            return true;
        }
        if (auto* menuBar = qobject_cast<QMenuBar*>(child)) {
            return overMenuAction(menuBar, menuBar->mapFrom(this, pos));
        }
        child = child->parentWidget();
    }
    return false;
}

bool EditorWindow::overMenuAction(QMenuBar* menuBar, const QPoint& localPos) const
{
    for (QAction* action : menuBar->actions()) {
        if (menuBar->actionGeometry(action).contains(localPos)) {
            return true;
        }
    }
    return false;
}


void EditorWindow::createDocks()
{
    auto* sceneDock = new ads::CDockWidget(tr("Scene"));
    sceneDock->setObjectName(QStringLiteral("Scene"));
    m_sceneDock = sceneDock;
    auto* sceneBody = new QWidget(sceneDock);
    auto* sceneLayout = new QVBoxLayout(sceneBody);
    sceneLayout->setContentsMargins(0, 0, 0, 0);
    sceneLayout->setSpacing(0);

    m_sceneSurface = new SceneSurface(m_context, this);
    m_sceneSurface->hide();

    // ADS recreates title buttons on tab changes. The actions and menu
    // belong to the scene dock so they also survive layout restoration.
    const auto sceneAction = [sceneDock](const QString& icon, const QString& text) {
        auto* action = new QAction(editorThemedIcon(icon), text, sceneDock);
        action->setObjectName(QStringLiteral("sceneToolButton"));
        return action;
    };
    m_camera2DAction = sceneAction(QStringLiteral("viewport-3d.svg"), tr("2D view"));
    m_camera2DAction->setCheckable(true);
    m_camera2DAction->setChecked(false);
    m_camera2DAction->setToolTip(tr("Switch to 2D view (orthographic)"));
    connect(m_camera2DAction, &QAction::triggered, this, [this](bool checked) {
        m_shellViewModel->setCamera2D(checked);
    });

    auto* frameAction = sceneAction(QStringLiteral("frame.svg"), tr("Frame selected"));
    frameAction->setToolTip(tr("Frame selected (F)"));
    connect(frameAction, &QAction::triggered, this, [this]() {
        m_context.session().execute(SceneKeyCommand{Qt::Key_F, true});
        if (m_sceneSurface) m_sceneSurface->setFocus(Qt::OtherFocusReason);
    });
    auto* overlays = sceneAction(QStringLiteral("grid.svg"), tr("Scene overlays"));
    auto* menu = new QMenu(sceneDock);
    overlays->setMenu(menu);
    const auto overlay = [menu](const QString& label) {
        auto* action = menu->addAction(label);
        action->setCheckable(true);
        action->setChecked(true);
        return action;
    };
    auto* grid = overlay(tr("Grid"));
    auto* axes = overlay(tr("World axes"));
    auto* gizmos = overlay(tr("Gizmos"));
    connect(menu, &QMenu::triggered, this, [this, grid, axes, gizmos](QAction*) {
        m_context.session().execute(SceneOverlayCommand{
            grid->isChecked(), axes->isChecked(), gizmos->isChecked()});
    });
    sceneDock->setTitleBarActions({m_camera2DAction, frameAction, overlays});

    m_sceneViewportHost = new QWidget(sceneBody);
    m_sceneViewportHost->setObjectName(QStringLiteral("sceneViewportHost"));
    m_sceneViewportHost->setAttribute(Qt::WA_StyledBackground, true);
    m_sceneViewportHost->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_sceneViewportHost->setMinimumSize(280, 200);
    sceneLayout->addWidget(m_sceneViewportHost, 1);
    sceneDock->setWidget(sceneBody, ads::CDockWidget::ForceNoScrollArea);
    // Scene is the single central work area. Tool panels may be moved or
    // pinned, but the scene itself must never turn into a floating island.
    sceneDock->setFeature(ads::CDockWidget::DockWidgetClosable, false);
    sceneDock->setFeature(ads::CDockWidget::DockWidgetFloatable, false);
    sceneDock->setFeature(ads::CDockWidget::DockWidgetMovable, false);
    sceneDock->setFeature(ads::CDockWidget::DockWidgetPinnable, false);
    auto* sceneArea = m_dockManager->setCentralWidget(sceneDock);
    sceneArea->setDockAreaFlag(ads::CDockAreaWidget::HideSingleWidgetTitleBar, false);

    m_gameDock = new ads::CDockWidget(tr("Game"));
    m_gameDock->setObjectName(QStringLiteral("Game"));
    m_gamePanel = new GameViewPanel(m_context, m_gameDock);
    m_gameDock->setWidget(m_gamePanel, ads::CDockWidget::ForceNoScrollArea);
    m_gameDock->setFeature(ads::CDockWidget::DockWidgetClosable, false);
    m_gameDock->setFeature(ads::CDockWidget::DockWidgetFloatable, false);
    m_gameDock->setFeature(ads::CDockWidget::DockWidgetMovable, false);
    m_gameDock->setFeature(ads::CDockWidget::DockWidgetPinnable, false);
    m_dockManager->addDockWidgetTabToArea(m_gameDock, sceneArea);
    sceneDock->setAsCurrentTab();
    connect(m_gamePanel, &GameViewPanel::aspectChanged, this, [this]() {
        updateViewportHostGeometry();
    });
    connect(sceneArea, &ads::CDockAreaWidget::currentChanged, this, [this](int) {
        updateViewportHostGeometry();
    });
    connect(m_sceneDock, &ads::CDockWidget::viewToggled, this, [this](bool) {
        QTimer::singleShot(0, this, [this]() { updateViewportHostGeometry(); });
    });
    connect(m_gameDock, &ads::CDockWidget::viewToggled, this, [this](bool) {
        QTimer::singleShot(0, this, [this]() { updateViewportHostGeometry(); });
    });
}

void EditorWindow::createPanels()
{
    m_hierarchyDock = new ads::CDockWidget(tr("Hierarchy"));
    m_hierarchyDock->setObjectName(QStringLiteral("Hierarchy"));
    m_hierarchy = new HierarchyPanel(m_context, m_hierarchyDock);
    m_hierarchyDock->setWidget(m_hierarchy, ads::CDockWidget::ForceNoScrollArea);
    m_hierarchyDock->setFeature(ads::CDockWidget::DockWidgetPinnable, true);
    m_dockManager->addDockWidget(ads::LeftDockWidgetArea, m_hierarchyDock);

    m_inspectorDock = new ads::CDockWidget(tr("Inspector"));
    m_inspectorDock->setObjectName(QStringLiteral("Inspector"));
    m_inspector = new InspectorPanel(m_context, m_inspectorDock);
    m_inspector->setAssetProperties([this](const QString& path, QWidget* parent) {
        return assetProperties(path, parent);
    });
    m_inspectorDock->setWidget(m_inspector, ads::CDockWidget::ForceNoScrollArea);
    m_inspectorDock->setFeature(ads::CDockWidget::DockWidgetPinnable, true);
    m_dockManager->addDockWidget(ads::RightDockWidgetArea, m_inspectorDock);
    m_selectionSubscription = m_context.selection().subscribe([this]() {
        if (m_context.selection().hasSelection()) showInspector();
    });

    m_projectDock = new ads::CDockWidget(tr("Project"));
    m_projectDock->setObjectName(QStringLiteral("Project"));
    m_projectPanel = new ProjectPanel(m_context, m_projectDock);
    m_projectDock->setWidget(m_projectPanel, ads::CDockWidget::ForceNoScrollArea);
    connect(m_projectPanel, &ProjectPanel::assetPathSelected, m_inspector, &InspectorPanel::inspectPath);
    connect(m_projectPanel, &ProjectPanel::assetPathSelected, this, [this](const QString& path) {
        if (!path.isEmpty()) showInspector();
    });
    connect(m_hierarchy, &HierarchyPanel::inspectSelectionRequested, this, &EditorWindow::showInspector);
    m_projectDock->setFeature(ads::CDockWidget::DockWidgetPinnable, true);
    m_dockManager->addDockWidgetTabToArea(m_projectDock, m_hierarchyDock->dockAreaWidget());
    connect(m_hierarchy, &HierarchyPanel::frameSelectionRequested, this, [this]() {
        m_context.session().execute(SceneKeyCommand{Qt::Key_F, true});
        m_sceneSurface->setFocus(Qt::OtherFocusReason);
    });

    m_scriptDock = new ads::CDockWidget(tr("Script"));
    m_scriptDock->setObjectName(QStringLiteral("Script"));
    m_scriptPanel = new ScriptPanel(m_context, m_scriptDock);
    m_scriptDock->setWidget(m_scriptPanel, ads::CDockWidget::ForceNoScrollArea);
    m_scriptDock->setFeature(ads::CDockWidget::DockWidgetClosable, true);
    m_scriptDock->setFeature(ads::CDockWidget::DockWidgetFloatable, true);
    m_scriptDock->setFeature(ads::CDockWidget::DockWidgetMovable, true);
    m_scriptDock->setFeature(ads::CDockWidget::DockWidgetPinnable, true);
    m_dockManager->addDockWidgetTabToArea(m_scriptDock, m_sceneDock->dockAreaWidget());
    m_scriptDock->toggleView(false);
    const auto scriptTool = [this](const QString& id, const QString& title, QWidget* body,
                                   ads::CDockWidget* anchor) {
        auto* dock = new ads::CDockWidget(title);
        dock->setObjectName(id);
        dock->setWidget(body, ads::CDockWidget::ForceNoScrollArea);
        m_dockManager->addDockWidgetTabToArea(dock, anchor->dockAreaWidget());
        dock->toggleView(false);
        return dock;
    };
    m_explorerDock = scriptTool(QStringLiteral("ScriptExplorer"), tr("Script Explorer"),
                                m_scriptPanel->explorerPanel(), m_hierarchyDock);
    m_outlineDock = scriptTool(QStringLiteral("ScriptOutline"), tr("Outline"),
                               m_scriptPanel->outlinePanel(), m_inspectorDock);
    connect(m_scriptPanel, &ScriptPanel::editorRequested, this, [this]() {
        if (!m_scriptDock->isVisible()) openView(QStringLiteral("script"));
        if (auto* drawer = m_problemsDock->autoHideDockContainer(); drawer && drawer->isVisible())
            drawer->collapseView(true);
    });
    connect(m_scriptDock, &ads::CDockWidget::visibilityChanged, this, [this](bool) {
        QTimer::singleShot(0, this, &EditorWindow::syncScriptWorkspace);
    });
    connect(m_projectPanel, &ProjectPanel::scriptOpenRequested, this, [this](const QString& path) {
        m_scriptDock->toggleView(true);
        m_scriptDock->raise();
        m_scriptPanel->openFile(path);
    });
    connect(m_projectPanel, &ProjectPanel::assetOpenRequested, this, [this](const QString& path) {
        openAssetEditor(path);
    });

    m_consoleDock = new ads::CDockWidget(tr("Console"));
    m_consoleDock->setObjectName(QStringLiteral("Console"));
    m_console = new ConsolePanel(m_context, m_consoleDock);
    m_console->append(ConsoleLogLevel::Info, tr("Editor console ready"),
                      QStringLiteral("Cakery"));
    m_console->append(ConsoleLogLevel::Info, ToQString(m_shellViewModel->diagnostic()),
                      QStringLiteral("Backend"));
    m_consoleDock->setWidget(m_console, ads::CDockWidget::ForceNoScrollArea);
    m_consoleDock->setFeature(ads::CDockWidget::DockWidgetPinnable, true);
    m_dockManager->addDockWidget(ads::BottomDockWidgetArea, m_consoleDock);

    m_problemsDock = scriptTool(QStringLiteral("ScriptProblems"), tr("Problems"),
                                m_scriptPanel->problemsPanel(), m_consoleDock);
    m_terminalDock = new ads::CDockWidget(tr("Terminal"));
    m_terminalDock->setObjectName(QStringLiteral("Terminal"));
    m_terminalDock->setWidget(unavailablePanel(tr("Terminal unavailable"),
        tr("The runtime terminal panel is not implemented yet."), m_terminalDock),
        ads::CDockWidget::ForceNoScrollArea);
    m_terminalDock->setFeature(ads::CDockWidget::DockWidgetPinnable, true);
    m_dockManager->addDockWidgetTabToArea(m_terminalDock, m_consoleDock->dockAreaWidget());
    m_terminalDock->toggleView(false);

    m_historyDock = new ads::CDockWidget(tr("History"));
    m_historyDock->setObjectName(QStringLiteral("History"));
    m_historyPanel = new HistoryPanel(m_context, m_historyDock);
    m_historyDock->setWidget(m_historyPanel, ads::CDockWidget::ForceNoScrollArea);
    m_historyDock->setFeature(ads::CDockWidget::DockWidgetPinnable, true);
    m_dockManager->addDockWidgetTabToArea(m_historyDock, m_consoleDock->dockAreaWidget());

    m_workflowDock = new ads::CDockWidget(tr("Workflow"));
    m_workflowDock->setObjectName(QStringLiteral("Workflow"));
    m_workflowPanel = new WorkflowPanel(m_context, m_workflowDock);
    m_workflowDock->setWidget(m_workflowPanel, ads::CDockWidget::ForceNoScrollArea);
    m_workflowDock->setFeature(ads::CDockWidget::DockWidgetClosable, true);
    m_workflowDock->setFeature(ads::CDockWidget::DockWidgetFloatable, true);
    m_workflowDock->setFeature(ads::CDockWidget::DockWidgetMovable, true);
    m_workflowDock->setFeature(ads::CDockWidget::DockWidgetPinnable, true);
    m_dockManager->addDockWidgetTabToArea(m_workflowDock, m_consoleDock->dockAreaWidget());
    m_workflowDock->toggleView(false);

    m_tilePaletteDock = new ads::CDockWidget(tr("Tile Palette"));
    m_tilePaletteDock->setObjectName(QStringLiteral("Tile Palette"));
    m_tilePalette = new TilePalettePanel(m_context, m_tilePaletteDock);
    m_tilePaletteDock->setWidget(m_tilePalette, ads::CDockWidget::ForceNoScrollArea);
    m_tilePaletteDock->setFeature(ads::CDockWidget::DockWidgetClosable, true);
    m_tilePaletteDock->setFeature(ads::CDockWidget::DockWidgetFloatable, true);
    m_tilePaletteDock->setFeature(ads::CDockWidget::DockWidgetMovable, true);
    m_tilePaletteDock->setFeature(ads::CDockWidget::DockWidgetPinnable, true);
    m_dockManager->addDockWidgetTabToArea(m_tilePaletteDock, m_consoleDock->dockAreaWidget());
    m_tilePaletteDock->toggleView(false);

    m_tileLayersDock = new ads::CDockWidget(tr("Tile Layers"));
    m_tileLayersDock->setObjectName(QStringLiteral("Tile Layers"));
    m_tileLayers = new TileLayersPanel(m_context, m_tileLayersDock);
    m_tileLayersDock->setWidget(m_tileLayers, ads::CDockWidget::ForceNoScrollArea);
    m_tileLayersDock->setFeature(ads::CDockWidget::DockWidgetClosable, true);
    m_tileLayersDock->setFeature(ads::CDockWidget::DockWidgetFloatable, true);
    m_tileLayersDock->setFeature(ads::CDockWidget::DockWidgetMovable, true);
    m_tileLayersDock->setFeature(ads::CDockWidget::DockWidgetPinnable, true);
    m_dockManager->addDockWidgetTabToArea(m_tileLayersDock, m_hierarchyDock->dockAreaWidget());
    m_tileLayersDock->toggleView(false);

    if (m_hierarchy && m_tilePalette) {
        connect(m_hierarchy, &HierarchyPanel::newTilemapRequested,
                m_tilePalette, &TilePalettePanel::onNewTilemap);
    }

    m_gameSettingsPanel = new SettingsPanel(nullptr);
    m_gameSettingsPanel->setHeader(tr("Game Settings"),
        tr("Application mode, render backend and pipeline options."));
    m_gameSettingsDock = new ads::CDockWidget(tr("Game Settings"));
    m_gameSettingsDock->setObjectName(QStringLiteral("Game Settings"));
    m_gameSettingsDock->setWidget(m_gameSettingsPanel, ads::CDockWidget::ForceNoScrollArea);
    m_gameSettingsDock->setFeature(ads::CDockWidget::DockWidgetPinnable, true);
    m_dockManager->addDockWidgetTabToArea(m_gameSettingsDock, m_inspectorDock->dockAreaWidget());
    m_gameSettingsDock->toggleView(false);
    connect(m_gameSettingsPanel, &SettingsPanel::saved, this, [this]() {
        const auto& config = m_gameSettingsPanel->value();
        const auto renderIt = config.find("render_settings");
        if (renderIt == config.end() || !renderIt->is_object()) {
            return;
        }
        m_shellViewModel->applyRenderSettingsOverlay(*renderIt);
    });

    m_engineSettingsPanel = new SettingsPanel(nullptr);
    m_engineSettingsPanel->setHeader(tr("Engine Settings"),
        tr("Editor appearance, script font and workspace preferences."));
    m_engineSettingsDock = new ads::CDockWidget(tr("Engine Settings"));
    m_engineSettingsDock->setObjectName(QStringLiteral("Engine Settings"));
    m_engineSettingsDock->setWidget(m_engineSettingsPanel, ads::CDockWidget::ForceNoScrollArea);
    m_engineSettingsDock->setFeature(ads::CDockWidget::DockWidgetPinnable, true);
    m_dockManager->addDockWidgetTabToArea(m_engineSettingsDock, m_inspectorDock->dockAreaWidget());
    m_engineSettingsDock->toggleView(false);
    connect(m_engineSettingsPanel, &SettingsPanel::saved, this, [this]() {
        auto& config = m_context.config();
        const auto& value = m_engineSettingsPanel->value();
        config.reload();
        config.setScriptFont(value.value("scriptFontFamily", config.scriptFontFamily()),
                             value.value("scriptFontSize", config.scriptFontPointSize()),
                             value.value("scriptFontWeight", config.scriptFontWeight()));
        m_context.theme().apply(config.themeName());
    });

    // Establish the single-Scene authoring layout before the user resizes any dock.
    m_dockManager->setSplitterSizes(m_inspectorDock->dockAreaWidget(), QList<int>{270, 790, 350});
    // ADS uses preferred locations when pinning to merge peers into a tab
    // group instead of adding a splitter for every drawer.
    for (auto* dock : {m_hierarchyDock, m_projectDock, m_explorerDock})
        dock->setPreferredAutoHideSideBarLocation(ads::SideBarLeft);
    for (auto* dock : {m_inspectorDock, m_tileLayersDock, m_outlineDock,
                       m_engineSettingsDock, m_gameSettingsDock})
        dock->setPreferredAutoHideSideBarLocation(ads::SideBarRight);
    for (auto* dock : {m_consoleDock, m_problemsDock, m_historyDock, m_workflowDock,
                       m_terminalDock, m_tilePaletteDock})
        dock->setPreferredAutoHideSideBarLocation(ads::SideBarBottom);
    m_dockManager->setSplitterSizes(m_consoleDock->dockAreaWidget(), QList<int>{570, 220});
    m_hierarchyDock->raise();
    m_inspectorDock->raise();
    m_consoleDock->raise();
}

void EditorWindow::setupDrawers()
{
    const auto place = [](ads::CDockWidget* dock, ads::SideBarLocation edge, int size) {
        if (!dock->dockAreaWidget() || dock->isInFloatingContainer() || dock->isAutoHide()) return;
        dock->toggleView(true);
        dock->setPreferredAutoHideSideBarLocation(edge);
        dock->setAutoHide(true, edge);
        if (auto* drawer = dock->autoHideDockContainer()) {
            drawer->setSize(size);
            drawer->collapseView(true);
        }
    };
    place(m_projectDock, ads::SideBarLeft, 320);
    place(m_tileLayersDock, ads::SideBarRight, 300);
    for (auto* dock : {m_consoleDock, m_problemsDock, m_historyDock, m_workflowDock,
                       m_tilePaletteDock}) {
        place(dock, ads::SideBarBottom, 240);
    }
}

void EditorWindow::syncScriptWorkspace()
{
    if (m_inWorkspaceStateApply || !m_maximizedViewId.isEmpty() || !isVisible() || isMinimized()) return;
    const bool editing = m_scriptDock->isVisible() && !m_scriptDock->isInFloatingContainer();
    if (editing == m_scriptWorkspaceActive) return;
    m_scriptWorkspaceActive = editing;
    const auto switchTool = [this, editing](ads::CDockWidget* tool, ads::CDockWidget* anchor,
                                            QString& previous) {
        auto* area = tool->dockAreaWidget();
        // Respect a tool that the user detached, moved or placed in a drawer.
        if (!area || area != anchor->dockAreaWidget() || tool->isAutoHide()
            || tool->isInFloatingContainer()) return;
        if (editing) {
            previous = viewIdForDock(area->currentDockWidget());
            tool->toggleView(true);
            tool->setAsCurrentTab();
        } else {
            auto* target = dockForView(previous);
            if (!target || target == tool) target = anchor;
            if (area->currentDockWidget() == tool && target->dockAreaWidget() == area
                && !target->isClosed()) target->setAsCurrentTab();
            tool->toggleView(false);
            previous.clear();
        }
    };
    switchTool(m_explorerDock, m_hierarchyDock, m_previousLeft);
    switchTool(m_outlineDock, m_inspectorDock, m_previousRight);
}

void EditorWindow::startSafePointTimer()
{
    m_safePointTimer = new QTimer(this);
    m_safePointTimer->setInterval(16);
    connect(m_safePointTimer, &QTimer::timeout, this, [this]() {
        const bool idle = isMinimized() && m_shellViewModel->playState() == PlayState::Edit
            && !m_context.session().benchmarkActive();
        const int interval = idle ? 100 : 16;
        if (m_safePointTimer->interval() != interval) m_safePointTimer->setInterval(interval);
        m_shellViewModel->tick();
    });
    m_safePointTimer->start();
}

void EditorWindow::stopPlayWithPrompt()
{
    if (m_shellViewModel->playState() == PlayState::Edit) {
        return;
    }
    bool keepPlayChanges = false;
    if (m_shellViewModel->playDocumentEdited()) {
        QMessageBox box(this);
        box.setIcon(QMessageBox::Question);
        box.setWindowTitle(tr("Stop Play Mode"));
        box.setText(tr("The scene was modified while playing."));
        box.setInformativeText(tr("Discard runtime changes or keep them in the scene?"));
        QPushButton* discard = box.addButton(tr("Discard"), QMessageBox::DestructiveRole);
        QPushButton* keep = box.addButton(tr("Keep"), QMessageBox::AcceptRole);
        box.addButton(tr("Cancel"), QMessageBox::RejectRole);
        box.setDefaultButton(keep);
        box.exec();
        if (box.clickedButton() == discard) {
            keepPlayChanges = false;
        } else if (box.clickedButton() == keep) {
            keepPlayChanges = true;
        } else {
            return;
        }
    }
    m_shellViewModel->stopPlay(keepPlayChanges);
}

void EditorWindow::updateRuntimeControls()
{
    const PlayState state = m_shellViewModel->playState();
    if (m_playButton) {
        m_playButton->setEnabled(state == PlayState::Edit);
        m_playButton->setChecked(state != PlayState::Edit);
        m_playButton->setToolTip(tr("Play (F5)"));
    }
    if (m_pauseButton) {
        const bool paused = state == PlayState::Paused;
        m_pauseButton->setEnabled(state != PlayState::Edit);
        m_pauseButton->setChecked(paused);
        m_pauseButton->setIcon(editorThemedIcon(QStringLiteral("pause.svg")));
        m_pauseButton->setToolTip(paused ? tr("Resume (F6)") : tr("Pause (F6)"));
    }
    if (m_stopButton) {
        m_stopButton->setEnabled(state != PlayState::Edit);
        m_stopButton->setChecked(false);
        m_stopButton->setToolTip(tr("Stop (Shift+F5)"));
    }
    if (m_runtimeMenuActions[0]) {
        m_runtimeMenuActions[0]->setEnabled(state == PlayState::Edit);
    }
    if (m_runtimeMenuActions[1]) {
        const bool paused = state == PlayState::Paused;
        m_runtimeMenuActions[1]->setText(paused ? tr("Resume") : tr("Pause"));
        m_runtimeMenuActions[1]->setEnabled(state != PlayState::Edit);
    }
    if (m_runtimeMenuActions[2]) {
        m_runtimeMenuActions[2]->setEnabled(state != PlayState::Edit);
    }
    if (m_stepButton) {
        m_stepButton->setEnabled(state == PlayState::Paused);
    }
    if (m_restartButton) {
        m_restartButton->setEnabled(state != PlayState::Edit);
    }
    if (m_restartAction) {
        m_restartAction->setEnabled(state != PlayState::Edit);
    }
    if (m_stepAction) {
        m_stepAction->setEnabled(state == PlayState::Paused);
    }
    const QString playProperty = state == PlayState::Edit ? QStringLiteral("edit")
        : state == PlayState::Paused ? QStringLiteral("paused") : QStringLiteral("playing");
    const auto applyPlayState = [&playProperty](QWidget* host) {
        if (!host) return;
        if (host->property("playState").toString() == playProperty) return;
        host->setProperty("playState", playProperty);
        host->style()->unpolish(host);
        host->style()->polish(host);
        host->update();
    };
    applyPlayState(m_sceneViewportHost);
    if (m_gamePanel) applyPlayState(m_gamePanel->viewportHost());
    if (m_inspector) {
        for (auto* sheet : m_inspector->findChildren<QWidget*>(QStringLiteral("assetProperties")))
            sheet->setEnabled(state == PlayState::Edit);
    }
    for (AssetEditorPanel* editor : m_assetEditors) {
        if (editor) {
            editor->setEnabled(state == PlayState::Edit);
        }
    }
    updateViewportHostGeometry();
}

void EditorWindow::updateCameraAction()
{
    const bool is2d = m_shellViewModel->is2D();
    if (!m_camera2DAction) {
        return;
    }
    m_camera2DAction->setChecked(is2d);
    m_camera2DAction->setIcon(editorThemedIcon(
        is2d ? QStringLiteral("viewport-2d.svg") : QStringLiteral("viewport-3d.svg")));
    m_camera2DAction->setToolTip(is2d
        ? tr("Switch to 3D view (perspective)")
        : tr("Switch to 2D view (orthographic)"));
}

void EditorWindow::updateGizmoActions(GizmoMode mode)
{
    const StaticArray<GizmoMode, 4> modes = {
        GizmoMode::None, GizmoMode::Translate, GizmoMode::Rotate, GizmoMode::Scale};
    for (Size_t i = 0; i < modes.size(); ++i) {
        if (m_sceneToolActions[i]) {
            QSignalBlocker blocker(m_sceneToolActions[i]);
            m_sceneToolActions[i]->setChecked(modes[i] == mode);
        }
    }
}

void EditorWindow::showMissingAssetReferences(Size_t count)
{
    if (count == 0 || !m_console) {
        return;
    }
    m_console->append(ConsoleLogLevel::Warning,
                      tr("%1 scene asset reference(s) could not be resolved. "
                         "Check the Inspector for missing references.").arg(count),
                      QStringLiteral("Assets"));
}

void EditorWindow::updateWindowTitle()
{
    setWindowTitle(ToQString(m_shellViewModel->windowTitle()));
    if (m_sceneLabel) {
        const QString path = ToQString(m_shellViewModel->documentPath());
        m_sceneLabel->setText(QStringLiteral(" /  ") + (path.isEmpty() ? tr("Untitled Scene") : QFileInfo(path).fileName())
            + (m_shellViewModel->isDirty() ? QStringLiteral(" *") : QString()));
        m_sceneLabel->setToolTip(path);
    }
}

bool EditorWindow::promptUnsavedChanges()
{
    if (m_shellViewModel->hasDocument() && m_shellViewModel->isDirty()) {
        UnsavedChangesDialog dialog(this);
        dialog.adjustSize();
        dialog.move(frameGeometry().center() - dialog.rect().center());
        dialog.exec();
        const auto choice = dialog.result();
        if (choice == QMessageBox::Cancel) {
            return false;
        }
        if (choice == QMessageBox::Save) {
            String target;
            if (m_shellViewModel->documentPath().empty()) {
                const QString path = QFileDialog::getSaveFileName(
                    this, tr("Save Scene As"), QString(), tr("Dodoe Scene (*.doscn)"));
                if (path.isEmpty()) {
                    return false;
                }
                target = ToDodoeString(path);
            }
            if (!m_shellViewModel->saveDocument(target)) {
                QMessageBox::warning(this, tr("Save Scene"),
                                     tr("Could not save the scene to '%1'.")
                                         .arg(ToQString(m_shellViewModel->documentPath())));
                return false;
            }
        }
    }
    if (!promptUnsavedScripts()) return false;
    const auto ids = m_assetEditors.keys();
    QStringList discarded;
    for (const auto& id : ids) {
        auto* editor = m_assetEditors.value(id, nullptr);
        if (!editor || !editor->isDirty()) continue;
        const auto choice = QMessageBox::question(this, tr("Unsaved Asset"),
            tr("Save changes to %1?").arg(QFileInfo(editor->assetPath()).fileName()),
            QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Save);
        if (choice == QMessageBox::Cancel) return false;
        if (choice == QMessageBox::Discard) {
            discarded.push_back(id);
        } else if (!editor->save()) {
            QMessageBox::warning(this, tr("Save Asset"), ToQString(editor->viewModel()->lastError()));
            return false;
        }
    }
    for (const auto& id : discarded) {
        if (auto* editor = m_assetEditors.value(id, nullptr)) editor->viewModel()->load();
    }
    return true;
}

bool EditorWindow::promptUnsavedScripts()
{
    if (!m_scriptPanel || !m_scriptPanel->hasUnsavedChanges()) {
        return true;
    }
    QMessageBox box(this);
    box.setIcon(QMessageBox::Question);
    box.setWindowTitle(tr("Unsaved Scripts"));
    box.setText(tr("Open scripts have unsaved changes. Save them before continuing?"));
    QPushButton* save = box.addButton(tr("Save All"), QMessageBox::AcceptRole);
    QPushButton* discard = box.addButton(tr("Discard"), QMessageBox::DestructiveRole);
    QPushButton* cancel = box.addButton(tr("Cancel"), QMessageBox::RejectRole);
    box.exec();
    if (box.clickedButton() == cancel || box.clickedButton() == nullptr) {
        return false;
    }
    if (box.clickedButton() == save) {
        m_scriptPanel->saveAll();
    } else if (box.clickedButton() == discard) {
        m_scriptPanel->discardAll();
    }
    return true;
}

void EditorWindow::refreshUndoRedoActions()
{
    const bool editable = m_shellViewModel->playState() == PlayState::Edit;
    if (m_undoAction) {
        const String& label = m_shellViewModel->undoLabel();
        m_undoAction->setText(label.empty() ? tr("Undo") : tr("Undo %1").arg(ToQString(label)));
        m_undoAction->setEnabled(editable && m_shellViewModel->canUndo());
    }
    if (m_redoAction) {
        const String& label = m_shellViewModel->redoLabel();
        m_redoAction->setText(label.empty() ? tr("Redo") : tr("Redo %1").arg(ToQString(label)));
        m_redoAction->setEnabled(editable && m_shellViewModel->canRedo());
    }
}

UInt64 EditorWindow::createGameObject(const QString& name, const QString& componentType)
{
    const UInt64 uuid = componentType.isEmpty()
        ? m_context.documents().createEntity(ToDodoeString(name))
        : m_context.documents().createEntityWithComponent(ToDodoeString(name),
                                                          ToDodoeString(componentType));
    if (uuid != 0) {
        m_context.selection().set(uuid);
        if (m_hierarchyDock) {
            m_hierarchyDock->toggleView(true);
        }
    } else if (m_shellViewModel->playState() != PlayState::Edit) {
        QToolTip::showText(QCursor::pos(), tr("Cannot create GameObjects while in Play mode"), this, QRect(), 2500);
    }
    return uuid;
}

void EditorWindow::updateAssetImportProgress()
{
    const bool pending = m_shellViewModel->assetRefreshPending();
    Size_t done = 0;
    Size_t total = 0;
    m_shellViewModel->assetRefreshProgress(done, total);

    if (!pending) {
        if (m_assetImportDialog) {
            m_assetImportDialog->close();
            m_assetImportDialog->deleteLater();
            m_assetImportDialog = nullptr;
        }
        return;
    }

    if (!m_assetImportDialog) {
        m_assetImportDialog = new QProgressDialog(tr("Importing assets..."), QString(), 0, 100, this);
        m_assetImportDialog->setWindowModality(Qt::WindowModal);
        m_assetImportDialog->setWindowTitle(tr("Importing Assets"));
        m_assetImportDialog->setCancelButton(nullptr);
        m_assetImportDialog->setAutoClose(false);
        m_assetImportDialog->setAutoReset(false);
        m_assetImportDialog->setMinimumDuration(400);
        m_assetImportDialog->setMinimumWidth(320);
    }
    if (total > 0) {
        m_assetImportDialog->setMaximum(static_cast<int>(total));
        m_assetImportDialog->setValue(static_cast<int>(std::min(done, total)));
    }
}

bool EditorWindow::enterWorkspace(const QString& projectPath)
{
    ProjectDescriptor project;
    const QFileInfo projectInfo(projectPath);
    project.rootPath = projectInfo.isDir()
        ? ToDodoeString(projectPath)
        : ToDodoeString(projectInfo.absolutePath());
    if (projectInfo.isFile()) {
        project.projectFile = ToDodoeString(projectPath);
    }
    finishDraftWrite();
    m_draftRevision.reset();
    m_suppressDraftCleanup = true;
    if (!m_shellViewModel->openProject(project)) {
        m_suppressDraftCleanup = false;
        return false;
    }
    m_context.resources().setProjectRoot(FsPath(project.rootPath));
    if (m_layoutController) {
        m_layoutController->setProjectRoot(ToQString(project.rootPath));
        reloadProjectWorkspaceLayout();
    }
    if (m_projectLabel) {
        m_projectLabel->setText(QFileInfo(ToQString(project.rootPath)).fileName());
        m_projectLabel->setToolTip(ToQString(project.rootPath));
    }
    if (m_gameSettingsPanel) {
        m_gameSettingsPanel->setFilePath(
            QDir(ToQString(project.rootPath)).filePath(QStringLiteral("app_config.json")));
    }
    if (m_engineSettingsPanel) {
        m_engineSettingsPanel->setFallback([this]() {
            const auto& config = m_context.config();
            Json value = config.editorJson();
            value["scriptFontFamily"] = config.scriptFontFamily();
            value["scriptFontSize"] = config.scriptFontPointSize();
            value["scriptFontWeight"] = config.scriptFontWeight();
            return value;
        });
        m_engineSettingsPanel->setFilePath(
            QDir(ToQString(project.rootPath))
                .filePath(QStringLiteral("ProjectSettings/Editor/editor.json")));
    }
    if (m_console) {
        m_console->append(ConsoleLogLevel::Info, ToQString(m_shellViewModel->diagnostic()),
                          QStringLiteral("Backend"));
    }
    if (m_sceneSurface) {
        if (m_sceneDock) {
            m_sceneDock->setAsCurrentTab();
        }
        updateViewportHostGeometry();
        if (!m_sceneSurface->isVisible() && m_sceneViewportHost) {
            const QRect fallback(m_sceneViewportHost->mapTo(this, QPoint(0, 0)),
                                 m_sceneViewportHost->size());
            if (fallback.width() > 1 && fallback.height() > 1) {
                m_sceneSurface->setGeometry(fallback);
                m_sceneSurface->show();
                m_sceneSurface->raise();
                setViewportPresentation(false);
            }
        }
        m_sceneSurface->attach();
        if (!m_shellViewModel->bootEngine()) {
            if (m_console) {
                m_console->append(ConsoleLogLevel::Error,
                                  ToQString(m_shellViewModel->diagnostic()),
                                  QStringLiteral("Backend"));
            }
            m_suppressDraftCleanup = false;
            return false;
        }
    }
    if (m_projectPanel) {
        m_projectPanel->refresh();
    }
    if (m_scriptPanel) {
        m_scriptPanel->reopenProject();
    }
    recoverProjectDrafts(ToQString(project.rootPath));
    m_suppressDraftCleanup = false;
    QTimer::singleShot(0, this, [this]() { updateViewportHostGeometry(); });
    return true;
}

void EditorWindow::showEvent(QShowEvent* event)
{
    QMainWindow::showEvent(event);
    applyWindowsFrameAttributes(this);
    updateViewportHostGeometry();
    QTimer::singleShot(0, this, [this]() { updateViewportHostGeometry(); });
}

void EditorWindow::closeEvent(QCloseEvent* event)
{
    if (m_closed) {
        event->accept();
        return;
    }
    if (!promptUnsavedChanges()) {
        event->ignore();
        return;
    }
    m_closed = true;
    if (m_layoutAutosaveTimer) {
        m_layoutAutosaveTimer->stop();
    }
    if (m_draftAutosaveTimer) {
        m_draftAutosaveTimer->stop();
    }
    saveWorkspaceNow();
    removeCurrentDraft();
    if (m_safePointTimer) {
        m_safePointTimer->stop();
    }
    m_shellViewModel->shutdown();
    QMainWindow::closeEvent(event);
}

} // namespace cakery
