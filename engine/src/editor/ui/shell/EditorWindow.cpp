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
#include "SceneSurface.h"
#include "TagsAndLayersDialog.h"

#include "presentation/shell/ShellViewModel.h"
#include "ui/shell/EditorLayoutController.h"
#include "ui/shell/EditorViewRegistry.h"
#include "ui/common/DocumentRecovery.h"
#include "ui/common/QtStringInterop.h"
#include "core/document/EditorDocumentSerializer.h"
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

#include <DockAreaWidget.h>
#include <DockAreaTitleBar.h>
#include <AutoHideDockContainer.h>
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
#include <QSignalBlocker>
#include <QStyle>
#include <QGridLayout>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QStandardPaths>
#include <QStatusBar>
#include <QUrl>
#include <QVariant>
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
    label->setStyleSheet(QStringLiteral("color: #A0A0A0;"));
    layout->addWidget(label);
    layout->addStretch();
    return body;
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

    ads::CDockManager::setConfigFlag(ads::CDockManager::OpaqueSplitterResize, true);
    ads::CDockManager::setConfigFlag(ads::CDockManager::DisableStylesheet, true);
    ads::CDockManager::setConfigFlag(ads::CDockManager::AlwaysShowTabs, true);
    ads::CDockManager::setConfigFlag(ads::CDockManager::HideSingleCentralWidgetTitleBar, false);
    ads::CDockManager::setConfigFlag(ads::CDockManager::ActiveTabHasCloseButton, false);
    ads::CDockManager::setConfigFlag(ads::CDockManager::AllTabsHaveCloseButton, true);
    ads::CDockManager::setConfigFlag(ads::CDockManager::MiddleMouseButtonClosesTab, true);
    ads::CDockManager::setConfigFlag(ads::CDockManager::DockAreaHasCloseButton, true);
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
    m_dockManager->setContentsMargins(8, 8, 8, 8);
    connect(m_dockManager, &ads::CDockManager::floatingWidgetCreated,
            this, &EditorWindow::setupFloatingDockWindow);
    connect(m_dockManager, &ads::CDockManager::dockAreaCreated,
            this, &EditorWindow::setupDockAreaTitleBar);
    qApp->installEventFilter(this);

    createTitleBar();
    createMenus();
    createToolbar();
    createDocks();
    createPanels();
    registerViews();
    createWindowMenu();
    createStatusBar();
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
        m_shellViewModel->runtimeChanged.connect([this]() { updateRuntimeControls(); }));
    m_cameraViewSubscription = ScopedConnection(
        m_shellViewModel->cameraChanged,
        m_shellViewModel->cameraChanged.connect([this]() { updateCameraAction(); }));
    m_gizmoViewSubscription = ScopedConnection(
        m_shellViewModel->gizmoChanged,
        m_shellViewModel->gizmoChanged.connect([this](GizmoMode mode) {
            updateGizmoActions(mode);
        }));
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

    m_context.confirmUnsavedChanges = [this]() { return promptUnsavedChanges(); };

    refreshUndoRedoActions();
    updateRuntimeControls();
    updateCameraAction();
    updateGizmoActions(m_shellViewModel->gizmoMode());
    updateWindowTitle();
    updateWorkspaceTabTitles();
}

EditorWindow::~EditorWindow()
{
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
    auto* file = m_menuBar->addMenu(tr("File"));
    auto* open = file->addAction(tr("Open Project..."));
    connect(open, &QAction::triggered, this, [this]() {
        const QString path = QFileDialog::getExistingDirectory(this, tr("Open Project"));
        if (!path.isEmpty()) enterWorkspace(path);
    });

    auto* save = file->addAction(tr("Save Scene"));
    save->setShortcut(QKeySequence::Save);
    connect(save, &QAction::triggered, this, [this]() {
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
        } else statusBar()->showMessage(tr("Start scene: %1").arg(path), 5000);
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
        statusBar()->showMessage(tr("Start scene: %1").arg(ToQString(model.path().string())), 5000);
    });
    file->addSeparator();
    auto* back = file->addAction(tr("Return to Project Manager"));
    connect(back, &QAction::triggered, this, &EditorWindow::returnToProjectManagerRequested);

    auto* close = file->addAction(tr("Close"));
    connect(close, &QAction::triggered, this, &QWidget::close);

    auto* edit = m_menuBar->addMenu(tr("Edit"));
    m_undoAction = edit->addAction(tr("Undo"));
    m_undoAction->setShortcut(QKeySequence::Undo);
    connect(m_undoAction, &QAction::triggered, this, [this]() { m_shellViewModel->undo(); });
    m_redoAction = edit->addAction(tr("Redo"));
    m_redoAction->setShortcut(QKeySequence::Redo);
    connect(m_redoAction, &QAction::triggered, this, [this]() { m_shellViewModel->redo(); });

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

    m_settingsMenu = m_menuBar->addMenu(tr("Settings"));
    auto* tagsAndLayers = m_settingsMenu->addAction(tr("Tags and Layers..."));
    connect(tagsAndLayers, &QAction::triggered, this, [this]() {
        TagsAndLayersDialog dialog(this);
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

    m_maximizeViewAction = m_windowMenu->addAction(tr("Maximize View"));
    m_maximizeViewAction->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Space));
    connect(m_maximizeViewAction, &QAction::triggered, this, &EditorWindow::toggleMaximizeActiveView);
    m_windowMenu->addSeparator();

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
    const StaticArray<ads::CDockWidget*, 12> panelDocks = {
        m_hierarchyDock, m_inspectorDock, m_projectDock, m_consoleDock,
        m_terminalDock, m_historyDock, m_workflowDock, m_gameSettingsDock,
        m_engineSettingsDock, m_tilePaletteDock, m_tileLayersDock, m_scriptDock,
    };
    QList<QAction*> toggleActions;
    for (ads::CDockWidget* dock : panelDocks) {
        if (!dock) {
            continue;
        }
        setupPanelToggle(dock);
        toggleActions.push_back(dock->toggleViewAction());
    }
    if (m_windowMenu && m_themeMenu) {
        m_windowMenu->insertActions(m_themeMenu->menuAction(), toggleActions);
        m_windowMenu->insertSeparator(m_themeMenu->menuAction());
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
    dock->setFeature(ads::CDockWidget::DockWidgetPinnable, true);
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
        applyWorkspaceLayoutState(defaultState, QString());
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
    scene.mainStackHome = true;
    registerView(scene, m_sceneDock);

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
    script.pinnable = true;
    script.autoHideable = false;
    script.maximizable = true;
    script.mainStackHome = true;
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
    dock->setFeature(ads::CDockWidget::DockWidgetPinnable, descriptor.pinnable);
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
    const bool isMaximized = !m_maximizedViewId.isEmpty() && m_maximizedViewId == viewId;

    auto* maximizeAction = menu.addAction(isMaximized ? tr("Restore View") : tr("Maximize View"));
    maximizeAction->setEnabled(!descriptor || descriptor->maximizable);
    connect(maximizeAction, &QAction::triggered, this, [this, viewId]() {
        if (viewId.isEmpty()) {
            toggleMaximizeActiveView();
        } else {
            toggleMaximizeView(viewId);
        }
    });

    if (!viewId.isEmpty() && descriptor && descriptor->autoHideable
        && dock->features().testFlag(ads::CDockWidget::DockWidgetPinnable)) {
        auto* autoHideAction = menu.addAction(tr("Auto Hide"));
        connect(autoHideAction, &QAction::triggered, this, [this, viewId]() {
            toggleAutoHideView(viewId);
        });
    }

    const bool closable = !descriptor || descriptor->closable;
    if (closable) {
        menu.addSeparator();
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
    if (auto* autoHide = dock->autoHideDockContainer()) {
        autoHide->collapseView(false);
    }
    dock->raise();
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
    if (m_maximizedViewId == viewId) {
        restoreMaximizedView();
    }
    dock->closeDockWidget();
    return true;
}

void EditorWindow::hideView(const QString& viewId)
{
    if (ads::CDockWidget* dock = dockForView(viewId)) {
        dock->toggleView(false);
    }
}

void EditorWindow::toggleAutoHideView(const QString& viewId)
{
    if (ads::CDockWidget* dock = dockForView(viewId)) {
        dock->toggleAutoHide();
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
    updateMaximizeViewAction();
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
    }
    updateMaximizeViewAction();
}

void EditorWindow::setupDockAreaTitleBar(ads::CDockAreaWidget* area)
{
    if (!area || area->property("cakeryMaximizeButtonInstalled").toBool()) {
        return;
    }
    ads::CDockAreaTitleBar* titleBar = area->titleBar();
    if (!titleBar) {
        return;
    }
    area->setProperty("cakeryMaximizeButtonInstalled", true);
    auto* button = new QToolButton(titleBar);
    button->setObjectName(QStringLiteral("dockAreaMaximizeButton"));
    button->setIcon(editorThemedIcon(QStringLiteral("maximize-2.svg")));
    button->setIconSize(QSize(12, 12));
    button->setToolTip(tr("Maximize View"));
    button->setAutoRaise(true);
    button->setProperty("cakeryDockArea", QVariant::fromValue<qulonglong>(
        static_cast<qulonglong>(reinterpret_cast<quintptr>(area))));

    int insertIndex = -1;
    if (ads::CTitleBarButton* closeButton = titleBar->button(ads::TitleBarButtonClose)) {
        insertIndex = titleBar->indexOf(closeButton);
    }
    titleBar->insertWidget(insertIndex, button);

    connect(button, &QToolButton::clicked, this, [this, area]() {
        ads::CDockWidget* current = area ? area->currentDockWidget() : nullptr;
        const QString viewId = viewIdForDock(current);
        if (!viewId.isEmpty()) {
            toggleMaximizeView(viewId);
        } else if (!m_maximizedViewId.isEmpty()) {
            restoreMaximizedView();
        } else {
            maximizeView(QStringLiteral("scene"));
        }
    });
    connect(area, &ads::CDockAreaWidget::currentChanged, button, [this, button, area](int) {
        if (!area || !button) {
            return;
        }
        const QString viewId = viewIdForDock(area->currentDockWidget());
        const bool maximized = !viewId.isEmpty() && m_maximizedViewId == viewId;
        button->setIcon(editorThemedIcon(maximized ? QStringLiteral("minimize-2.svg")
                                                    : QStringLiteral("maximize-2.svg")));
        button->setToolTip(maximized ? tr("Restore View") : tr("Maximize View"));
    });
}

void EditorWindow::updateDockAreaMaximizeButtons()
{
    const QList<QToolButton*> buttons = findChildren<QToolButton*>(
        QStringLiteral("dockAreaMaximizeButton"));
    for (QToolButton* button : buttons) {
        if (!button) {
            continue;
        }
        const qulonglong rawArea = button->property("cakeryDockArea").value<qulonglong>();
        auto* area = reinterpret_cast<ads::CDockAreaWidget*>(static_cast<quintptr>(rawArea));
        if (!area) {
            continue;
        }
        const QString viewId = viewIdForDock(area->currentDockWidget());
        const bool maximized = !viewId.isEmpty() && m_maximizedViewId == viewId;
        button->setIcon(editorThemedIcon(maximized ? QStringLiteral("minimize-2.svg")
                                                    : QStringLiteral("maximize-2.svg")));
        button->setToolTip(maximized ? tr("Restore View") : tr("Maximize View"));
    }
}

void EditorWindow::updateMaximizeViewAction()
{
    if (m_maximizeViewAction) {
        m_maximizeViewAction->setText(m_maximizedViewId.isEmpty() ? tr("Maximize View") : tr("Restore View"));
    }
    updateDockAreaMaximizeButtons();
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
    descriptor.pinnable = true;
    descriptor.autoHideable = false;
    descriptor.maximizable = true;
    descriptor.mainStackHome = true;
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
    m_layoutMenu->clear();

    auto* defaultLayoutAction = m_layoutMenu->addAction(tr("Default Layout"));
    connect(defaultLayoutAction, &QAction::triggered, this, [this]() {
        m_currentPresetName.clear();
        resetLayout();
    });

    const QStringList presetNames = m_layoutController->listPresetNames();
    if (!presetNames.isEmpty()) {
        m_layoutMenu->addSeparator();
        for (const QString& name : presetNames) {
            auto* presetAction = m_layoutMenu->addAction(name);
            presetAction->setCheckable(true);
            presetAction->setChecked(name == m_currentPresetName);
            connect(presetAction, &QAction::triggered, this, [this, name]() {
                loadLayoutPreset(name);
            });
        }
    }

    m_layoutMenu->addSeparator();
    auto* saveAsAction = m_layoutMenu->addAction(tr("Save Layout As..."));
    connect(saveAsAction, &QAction::triggered, this, &EditorWindow::saveLayoutPresetAs);

    m_resetLayoutAction = m_layoutMenu->addAction(tr("Reset Layout"));
    connect(m_resetLayoutAction, &QAction::triggered, this, [this]() {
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
    const QString name = QInputDialog::getText(this, tr("Save Layout"), tr("Layout name:"),
                                               QLineEdit::Normal, m_currentPresetName,
                                               &accepted).trimmed();
    if (!accepted || name.isEmpty()) {
        return;
    }
    if (!EditorLayoutController::isValidPresetName(name)) {
        QMessageBox::warning(this, tr("Save Layout"),
            tr("Layout names cannot be empty, longer than 48 characters, or contain \\ / : * ? \" < > |"));
        return;
    }
    const QByteArray state = captureWorkspaceAdsState();
    if (state.isEmpty() || !m_layoutController->savePreset(name, state, m_maximizedViewId)) {
        QMessageBox::warning(this, tr("Save Layout"),
                             tr("Could not save the layout preset '%1'.").arg(name));
        return;
    }
    m_currentPresetName = name;
    statusBar()->showMessage(tr("Layout saved: %1").arg(name), 3000);
}

bool EditorWindow::loadLayoutPreset(const QString& name)
{
    if (!m_layoutController) {
        return false;
    }
    QByteArray state;
    QString maximizedView;
    if (!m_layoutController->loadPreset(name, state, maximizedView)) {
        QMessageBox::warning(this, tr("Load Layout"),
                             tr("Could not load the layout preset '%1'.").arg(name));
        return false;
    }
    m_currentPresetName = name;
    applyWorkspaceLayoutState(state, maximizedView);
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
    if (m_layoutController->loadLast(adsState, maximizedView)) {
        applyWorkspaceLayoutState(adsState, maximizedView);
    }
    m_lastSavedWorkspaceState = captureWorkspaceAdsState();
    m_lastSavedMaximizedView = m_maximizedViewId;
}

void EditorWindow::reloadProjectWorkspaceLayout()
{
    if (!m_layoutController) {
        return;
    }
    QByteArray adsState;
    QString maximizedView;
    if (!m_layoutController->loadLast(adsState, maximizedView)) {
        return;
    }
    if (adsState == captureWorkspaceAdsState() && maximizedView == m_maximizedViewId) {
        return;
    }
    applyWorkspaceLayoutState(adsState, maximizedView);
    m_lastSavedWorkspaceState = captureWorkspaceAdsState();
    m_lastSavedMaximizedView = m_maximizedViewId;
}

void EditorWindow::applyWorkspaceLayoutState(const QByteArray& adsState, const QString& maximizedView)
{
    if (!m_dockManager || adsState.isEmpty() || m_inWorkspaceStateApply) {
        return;
    }
    m_inWorkspaceStateApply = true;
    m_maximizedViewId.clear();
    m_preMaximizeState.clear();
    const bool restored = m_dockManager->restoreState(adsState, 1);
    m_inWorkspaceStateApply = false;

    if (!restored) {
        if (m_layoutController) {
            const QByteArray defaultState = m_layoutController->defaultState();
            if (!defaultState.isEmpty() && adsState != defaultState) {
                applyWorkspaceLayoutState(defaultState, QString());
            } else if (!defaultState.isEmpty()) {
                m_inWorkspaceStateApply = true;
                m_dockManager->restoreState(defaultState, 1);
                m_inWorkspaceStateApply = false;
            }
        }
        updateMaximizeViewAction();
        return;
    }

    if (!maximizedView.isEmpty()) {
        const EditorViewDescriptor* descriptor = m_viewRegistry ? m_viewRegistry->find(maximizedView) : nullptr;
        if (descriptor && descriptor->maximizable) {
            maximizeView(maximizedView);
        }
    }
    updateMaximizeViewAction();
    updateWorkspaceTabTitles();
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
    if (state == m_lastSavedWorkspaceState && m_maximizedViewId == m_lastSavedMaximizedView) {
        return;
    }
    if (m_layoutController->saveLast(state, m_maximizedViewId)) {
        m_lastSavedWorkspaceState = state;
        m_lastSavedMaximizedView = m_maximizedViewId;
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
    if (m_layoutController->saveLast(state, m_maximizedViewId)) {
        m_lastSavedWorkspaceState = state;
        m_lastSavedMaximizedView = m_maximizedViewId;
    }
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
    try {
        const Json document = EditorDocumentSerializer::toJson(model.document());
        m_documentRecovery->saveDraft(projectRoot, documentPath, document);
    } catch (const std::exception&) {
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

void EditorWindow::createToolbar()
{
    m_editorToolbar = addToolBar(tr("Tools"));
    m_editorToolbar->setObjectName(QStringLiteral("editorToolbar"));
    m_editorToolbar->setMovable(false);
    m_editorToolbar->setFloatable(false);
    m_editorToolbar->setIconSize(QSize(16, 16));
    m_editorToolbar->setMinimumHeight(44);

    // Native insets keep the end widgets clear of the frameless window edges.
    const auto addInset = [this]() {
        auto* inset = new QWidget(m_editorToolbar);
        inset->setFixedSize(8, 1);
        m_editorToolbar->addWidget(inset);
    };
    addInset();
    auto* brand = new QLabel(QApplication::applicationName(), m_editorToolbar);
    brand->setObjectName(QStringLiteral("editorBrand"));
    brand->setTextFormat(Qt::PlainText);
    brand->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    brand->setMinimumWidth(64);
    brand->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    brand->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_editorToolbar->addWidget(brand);
    m_editorToolbar->addSeparator();

    struct RuntimeButton {
        QString tooltip;
        QString icon;
        PlayAction action;
        const char* name;
    };
    const RuntimeButton runtimeButtons[] = {
        {tr("Play (F5)"), QStringLiteral("play.svg"), PlayAction::Play, "play"},
        {tr("Pause (F6)"), QStringLiteral("pause.svg"), PlayAction::Pause, "pause"},
        {tr("Stop (Shift+F5)"), QStringLiteral("square.svg"), PlayAction::Stop, "stop"},
    };
    for (const RuntimeButton& runtimeButton : runtimeButtons) {
        auto* button = new QToolButton(m_editorToolbar);
        button->setObjectName(QStringLiteral("runtimeToolButton"));
        button->setProperty("runtimeCommand", QString::fromLatin1(runtimeButton.name));
        button->setIcon(editorThemedIcon(runtimeButton.icon));
        button->setCheckable(true);
        button->setFocusPolicy(Qt::NoFocus);
        button->setAccessibleName(runtimeButton.tooltip);
        button->setIconSize(QSize(18, 18));
        button->setFixedSize(34, 34);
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
            m_shellViewModel->play();
            updateRuntimeControls();
        });
        if (runtimeButton.action == PlayAction::Play) {
            m_playButton = button;
        } else if (runtimeButton.action == PlayAction::Pause) {
            m_pauseButton = button;
        } else {
            m_stopButton = button;
        }
        m_editorToolbar->addWidget(button);
    }

    auto* trailingSpacer = new QWidget(m_editorToolbar);
    trailingSpacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    trailingSpacer->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_editorToolbar->addWidget(trailingSpacer);

    m_projectLabel = new ads::CElidingLabel(tr("No project open"), m_editorToolbar);
    m_projectLabel->setObjectName(QStringLiteral("workspaceProjectChip"));
    m_projectLabel->setElideMode(Qt::ElideMiddle);
    m_projectLabel->setMaximumWidth(180);
    m_projectLabel->setMinimumWidth(90);
    m_projectLabel->setFixedHeight(28);
    m_projectLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_editorToolbar->addWidget(m_projectLabel);

    auto* layoutButton = new QToolButton(m_editorToolbar);
    layoutButton->setObjectName(QStringLiteral("workspaceToolbarButton"));
    layoutButton->setIconSize(QSize(16, 16));
    layoutButton->setFixedSize(28, 28);
    layoutButton->setAutoRaise(true);
    layoutButton->setIcon(editorThemedIcon(QStringLiteral("grid.svg")));
    layoutButton->setToolTip(tr("Panels and workspace layout"));
    connect(layoutButton, &QToolButton::clicked, this, [this, layoutButton]() {
        if (m_windowMenu) m_windowMenu->popup(layoutButton->mapToGlobal(QPoint(0, layoutButton->height())));
    });
    m_editorToolbar->addWidget(layoutButton);

    auto* settingsButton = new QToolButton(m_editorToolbar);
    settingsButton->setObjectName(QStringLiteral("workspaceToolbarButton"));
    settingsButton->setIconSize(QSize(16, 16));
    settingsButton->setFixedSize(28, 28);
    settingsButton->setAutoRaise(true);
    settingsButton->setIcon(editorThemedIcon(QStringLiteral("settings.svg")));
    settingsButton->setToolTip(tr("Project settings"));
    connect(settingsButton, &QToolButton::clicked, this, [this]() {
        m_gameSettingsDock->toggleView(true);
        m_gameSettingsDock->raise();
    });
    m_editorToolbar->addWidget(settingsButton);
    addInset();
}

void EditorWindow::showInspector()
{
    if (!m_inspectorDock) return;
    m_inspectorDock->toggleView(true);
    m_inspectorDock->setAsCurrentTab();
    if (m_inspectorDock->isInFloatingContainer()) m_inspectorDock->window()->raise();
    if (auto* autoHide = m_inspectorDock->autoHideDockContainer()) {
        autoHide->collapseView(false);
    }
}

void EditorWindow::createStatusBar()
{
    auto* bar = statusBar();
    bar->setObjectName(QStringLiteral("workspaceStatusBar"));
    bar->setSizeGripEnabled(false);
    auto* panelButtons = new QWidget(bar);
    panelButtons->setObjectName(QStringLiteral("workspacePanelButtons"));
    auto* panelLayout = new QHBoxLayout(panelButtons);
    // Keep the button backgrounds inside the rounded window edge.
    panelLayout->setContentsMargins(8, 4, 8, 4);
    panelLayout->setSpacing(4);
    for (ads::CDockWidget* dock : {m_consoleDock, m_historyDock, m_terminalDock}) {
        auto* button = new QToolButton(panelButtons);
        button->setObjectName(QStringLiteral("workspacePanelButton"));
        button->setText(dock->windowTitle());
        button->setToolTip(tr("Show / hide %1").arg(dock->windowTitle()));
        button->setCheckable(true);
        button->setFocusPolicy(Qt::NoFocus);
        const auto sync = [button, dock]() {
            const QSignalBlocker blocker(button);
            button->setChecked(!dock->isClosed() && dock->isCurrentTab());
        };
        connect(button, &QToolButton::clicked, this, [dock]() {
            if (!dock->isClosed() && dock->isCurrentTab()) {
                dock->toggleView(false);
            } else {
                dock->toggleView(true);
                dock->raise();
            }
        });
        connect(dock, &ads::CDockWidget::visibilityChanged, button, [sync](bool) { sync(); });
        connect(dock, &ads::CDockWidget::viewToggled, button, [sync](bool) { sync(); });
        sync();
        panelLayout->addWidget(button);
    }
    bar->addWidget(panelButtons);
    m_runtimeStatus = new QLabel(bar);
    m_runtimeStatus->setObjectName(QStringLiteral("workspaceRuntimeStatus"));
    bar->addPermanentWidget(m_runtimeStatus);
    auto* counts = new QToolButton(bar);
    counts->setObjectName(QStringLiteral("workspaceLogCounts"));
    counts->setToolTip(tr("Open Console"));
    const auto updateCounts = [counts](int warnings, int errors) {
        counts->setText(tr("%1 warnings  /  %2 errors").arg(warnings).arg(errors));
        counts->setProperty("severity", errors > 0 ? QStringLiteral("error")
            : warnings > 0 ? QStringLiteral("warning") : QStringLiteral("none"));
        counts->style()->unpolish(counts);
        counts->style()->polish(counts);
    };
    connect(m_console, &ConsolePanel::messageCountsChanged, counts, updateCounts);
    updateCounts(m_console->warningCount(), m_console->errorCount());
    connect(counts, &QToolButton::clicked, this, [this]() {
        m_consoleDock->toggleView(true);
        m_consoleDock->raise();
    });
    bar->addPermanentWidget(counts);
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
    if (event->type() == QEvent::WindowStateChange && m_maxButton) {
        updateMaximizeButton();
        applyWindowsFrameAttributes(this);
    }
    QMainWindow::changeEvent(event);
}

bool EditorWindow::eventFilter(QObject* watched, QEvent* event)
{
    if (event->type() == QEvent::Show || event->type() == QEvent::Resize) {
        if (auto* area = qobject_cast<ads::CDockAreaWidget*>(watched);
            area && area->dockManager() == m_dockManager) {
            // Stylesheet radii do not clip child viewports or native-painted backgrounds.
            QPainterPath outline;
            outline.addRoundedRect(QRectF(area->rect()), 8, 8);
            area->setMask(QRegion(outline.toFillPolygon().toPolygon()));
        }
    }

    if (event->type() == QEvent::Show) {
        if (auto* messageBox = qobject_cast<QMessageBox*>(watched)) {
            setupFramelessMessageBox(messageBox);
        }
    }

    if (event->type() == QEvent::MouseButtonPress) {
        auto* watchedWidget = qobject_cast<QWidget*>(watched);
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
    sceneLayout->setContentsMargins(1, 0, 1, 8);
    sceneLayout->setSpacing(0);

    auto* sceneToolbar = new QWidget(sceneBody);
    sceneToolbar->setObjectName(QStringLiteral("sceneToolbar"));
    sceneToolbar->setAttribute(Qt::WA_StyledBackground);
    sceneToolbar->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Maximum);
    auto* sceneToolsLayout = new QHBoxLayout(sceneToolbar);
    sceneToolsLayout->setContentsMargins(8, 5, 8, 5);
    sceneToolsLayout->setSpacing(4);
    const auto addSceneAction = [sceneToolbar, sceneToolsLayout](const QIcon& icon, const QString& tool) {
        auto* action = new QAction(icon, QString(), sceneToolbar);
        auto* button = new QToolButton(sceneToolbar);
        button->setObjectName(QStringLiteral("sceneToolButton"));
        button->setProperty("sceneTool", tool);
        button->setDefaultAction(action);
        button->setIconSize(QSize(16, 16));
        button->setToolButtonStyle(Qt::ToolButtonIconOnly);
        button->setFocusPolicy(Qt::NoFocus);
        button->setAutoRaise(true);
        button->setMinimumSize(28, 28);
        button->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        sceneToolsLayout->addWidget(button, 0, Qt::AlignVCenter);
        return action;
    };

    m_camera2DAction = addSceneAction(
        editorThemedIcon(QStringLiteral("viewport-3d.svg")), QStringLiteral("camera"));
    m_camera2DAction->setCheckable(true);
    m_camera2DAction->setChecked(false);
    m_camera2DAction->setToolTip(tr("Switch to 2D view (orthographic)"));
    connect(m_camera2DAction, &QAction::triggered, this, [this](bool checked) {
        m_shellViewModel->setCamera2D(checked);
    });

    auto* toolGroup = new QActionGroup(sceneToolbar);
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
        auto* action = addSceneAction(editorThemedIcon(sceneTool.icon),
            QString::fromLatin1(gizmoModeName(sceneTool.mode)));
        action->setCheckable(true);
        action->setToolTip(sceneTool.tooltip);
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

    auto* separator = new QWidget(sceneToolbar);
    separator->setObjectName(QStringLiteral("sceneToolSeparator"));
    separator->setFixedSize(1, 18);
    sceneToolsLayout->addWidget(separator, 0, Qt::AlignVCenter);

    auto* snapAction = addSceneAction(editorThemedIcon(QStringLiteral("grid.svg")), QStringLiteral("snap"));
    snapAction->setCheckable(true);
    snapAction->setToolTip(tr("Toggle snapping (hold Ctrl while dragging to snap temporarily)"));
    connect(snapAction, &QAction::triggered, this, [this](bool checked) {
        m_shellViewModel->setGizmoSnap(checked);
    });

    sceneToolsLayout->addStretch();
    m_sceneLabel = new ads::CElidingLabel(sceneToolbar);
    m_sceneLabel->setObjectName(QStringLiteral("workspaceSceneName"));
    m_sceneLabel->setElideMode(Qt::ElideMiddle);
    m_sceneLabel->setMinimumWidth(0);
    m_sceneLabel->setMaximumWidth(180);
    sceneToolsLayout->addWidget(m_sceneLabel, 0, Qt::AlignVCenter);

    sceneLayout->addWidget(sceneToolbar);

    m_sceneSurface = new SceneSurface(m_context, sceneBody);
    sceneLayout->addWidget(m_sceneSurface, 1);
    sceneDock->setWidget(sceneBody, ads::CDockWidget::ForceNoScrollArea);
    // Scene is the single central work area. Tool panels may be moved or
    // pinned, but the scene itself must never turn into a floating island.
    sceneDock->setFeature(ads::CDockWidget::DockWidgetClosable, false);
    sceneDock->setFeature(ads::CDockWidget::DockWidgetFloatable, false);
    sceneDock->setFeature(ads::CDockWidget::DockWidgetMovable, false);
    sceneDock->setFeature(ads::CDockWidget::DockWidgetPinnable, false);
    auto* sceneArea = m_dockManager->setCentralWidget(sceneDock);
    sceneArea->setDockAreaFlag(ads::CDockAreaWidget::HideSingleWidgetTitleBar, false);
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
    connect(m_projectPanel, &ProjectPanel::scriptOpenRequested, this, [this](const QString& path) {
        m_scriptDock->toggleView(true);
        m_scriptDock->raise();
        m_scriptPanel->openFile(path);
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
    m_dockManager->addDockWidget(ads::BottomDockWidgetArea, m_consoleDock, m_sceneDock->dockAreaWidget());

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
    m_dockManager->setSplitterSizes(m_consoleDock->dockAreaWidget(), QList<int>{570, 220});
    m_hierarchyDock->raise();
    m_inspectorDock->raise();
    m_consoleDock->raise();
}

void EditorWindow::startSafePointTimer()
{
    m_safePointTimer = new QTimer(this);
    m_safePointTimer->setInterval(16);
    connect(m_safePointTimer, &QTimer::timeout, this, [this]() {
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
        m_pauseButton->setIcon(editorThemedIcon(
            paused ? QStringLiteral("play.svg") : QStringLiteral("pause.svg")));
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
    if (m_runtimeStatus) {
        m_runtimeStatus->setText(state == PlayState::Edit ? tr("Ready")
            : state == PlayState::Paused ? tr("Paused") : tr("Playing"));
        m_runtimeStatus->setProperty("runtimeState", state == PlayState::Paused ? QStringLiteral("paused")
            : state == PlayState::Edit ? QStringLiteral("edit") : QStringLiteral("playing"));
        m_runtimeStatus->style()->unpolish(m_runtimeStatus);
        m_runtimeStatus->style()->polish(m_runtimeStatus);
    }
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
        m_sceneLabel->setText((path.isEmpty() ? tr("Untitled Scene") : QFileInfo(path).fileName())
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
    if (!promptUnsavedScripts()) {
        return false;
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
    if (m_undoAction) m_undoAction->setEnabled(m_shellViewModel->canUndo());
    if (m_redoAction) m_redoAction->setEnabled(m_shellViewModel->canRedo());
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
    return true;
}

void EditorWindow::showEvent(QShowEvent* event)
{
    QMainWindow::showEvent(event);
    applyWindowsFrameAttributes(this);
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
