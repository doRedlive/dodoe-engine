// do@Redlive
#pragma once
#include "dopch.h"

#include <QMainWindow>
#include <QByteArray>
#include <QHash>
#include <QString>

#include <utility>
#include <future>
#include <optional>
#include <vector>

#include "core/Signal.h"
#include "EditorViewRegistry.h"

class QAction;
class QEvent;
class QMenu;
class QMenuBar;
class QPoint;
class QProgressDialog;
class QShowEvent;
class QTimer;
class QToolBar;
class QToolButton;

namespace ads {
class CDockAreaWidget;
class CDockManager;
class CDockWidget;
class CFloatingDockContainer;
class CElidingLabel;
}

namespace cakery {

enum class GizmoMode;

struct EditorViewDescriptor;
class AssetEditorPanel;
class AssetEditorRegistry;
class DocumentRecovery;
class EditorLayoutController;
class EditorViewRegistry;
class EditorWorkspaceContext;
class GameViewPanel;
class ShellViewModel;
class ConsolePanel;
class HierarchyPanel;
class HistoryPanel;
class InspectorPanel;
class ProjectPanel;
class SceneSurface;
class ScriptPanel;
class SettingsPanel;
class TileLayersPanel;
class TilePalettePanel;
class WorkflowPanel;

class EditorWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit EditorWindow(EditorWorkspaceContext& context, QWidget* parent = nullptr);
    ~EditorWindow() override;

    bool enterWorkspace(const QString& projectPath);

    bool openView(const QString& viewId);
    bool closeView(const QString& viewId);
    void hideView(const QString& viewId);
    void toggleAutoHideView(const QString& viewId);
    WorkspaceLayoutMode layoutMode() const { return m_layoutMode; }
    void setLayoutMode(WorkspaceLayoutMode mode);
    void toggleMaximizeView(const QString& viewId);
    void maximizeView(const QString& viewId);
    void restoreMaximizedView();
    QString maximizedViewId() const { return m_maximizedViewId; }

    ads::CDockWidget* openDocumentTab(const QString& viewId, const QString& title,
                                      const QString& iconName, QWidget* content);
    void setDocumentDirty(const QString& viewId, bool dirty);
    bool openAssetEditor(const QString& path);

signals:
    void returnToProjectManagerRequested();

protected:
    void showEvent(QShowEvent* event) override;
    void closeEvent(QCloseEvent* event) override;
    void changeEvent(QEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;
    bool nativeEvent(const QByteArray& eventType, void* message, qintptr* result) override;

private:
    void createTitleBar();
    void createToolbar();
    void createTransformToolActions();
    void buildSnapMenu();
    void populateLayoutMenu(QMenu* menu);
    void updateGizmoHandleActions();
    void showInspector();
    AssetEditorPanel* assetEditorFor(const QString& path);
    QWidget* assetProperties(const QString& path, QWidget* parent);
    void createMenus();
    void createToolsMenu();
    void refreshToolsMenu();
    void createDocks();
    void createPanels();
    void setupDrawers();
    void syncScriptWorkspace();
    void updateViewportMask();
    void createWindowMenu();
    void populatePanelMenus();
    void refreshEditorWindowsMenu();
    void openEditorWindow(const QString& id, const QString& title);
    void refreshEditorWindows();
    void setupPanelToggle(ads::CDockWidget* dock);
    void setupFloatingDockWindow(ads::CFloatingDockContainer* floating);
    void startSafePointTimer();
    void stopPlayWithPrompt();
    void updateRuntimeControls();
    void updateCameraAction();
    void updateGizmoActions(GizmoMode mode);
    void updateWindowTitle();
    void showMissingAssetReferences(Size_t count);
    bool promptUnsavedChanges();
    bool promptUnsavedScripts();
    UInt64 createGameObject(const QString& name, const QString& componentType = QString());
    void updateViewportHostGeometry();
    void setViewportPresentation(bool gameView);
    void updateAssetImportProgress();
    void refreshUndoRedoActions();
    void resetLayout();
    void registerViews();
    void registerView(const EditorViewDescriptor& descriptor, ads::CDockWidget* dock);
    ads::CDockWidget* dockForView(const QString& viewId) const;
    QString viewIdForDock(const ads::CDockWidget* dock) const;
    void setupDockTabContextMenu(ads::CDockWidget* dock);
    void showTabContextMenu(ads::CDockWidget* dock, const QPoint& globalPos);
    void hideAllViewsExcept(const QString& keepViewId);
    void toggleMaximizeActiveView();
    void setupDockAreaTitleBar(ads::CDockAreaWidget* area);
    void updateWorkspaceTabTitles();
    void refreshLayoutMenu();
    void saveLayoutPresetAs();
    bool loadLayoutPreset(const QString& name);
    void restoreWorkspaceLayout();
    void reloadProjectWorkspaceLayout();
    void applyWorkspaceLayoutState(const QByteArray& adsState, const QString& maximizedView,
                                   WorkspaceLayoutMode mode);
    void applyLayoutModeCapabilities();
    bool isAutoHideAvailable(const QString& viewId) const;
    QByteArray captureWorkspaceAdsState() const;
    void maybeAutoSaveWorkspace();
    void saveWorkspaceNow();
    void maybeAutoSaveDraft();
    void finishDraftWrite();
    void maybeClearDraft();
    void removeCurrentDraft();
    void recoverProjectDrafts(const QString& projectRoot);
    void toggleMaximize();
    void updateMaximizeButton();
    bool overInteractiveChild(const QPoint& pos) const;
    bool overMenuAction(QMenuBar* menuBar, const QPoint& localPos) const;

    EditorWorkspaceContext& m_context;
    Scope<ShellViewModel> m_shellViewModel;
    Scope<EditorLayoutController> m_layoutController;
    Scope<EditorViewRegistry> m_viewRegistry;
    Scope<AssetEditorRegistry> m_assetEditorRegistry;
    Scope<DocumentRecovery> m_documentRecovery;
    std::future<bool> m_draftWrite;
    std::optional<UInt64> m_draftRevision;
    QHash<QString, ads::CDockWidget*> m_viewDocks;
    QHash<QString, AssetEditorPanel*> m_assetEditors;
    ads::CDockManager* m_dockManager = nullptr;
    ads::CDockWidget* m_sceneDock = nullptr;
    ads::CDockWidget* m_gameDock = nullptr;
    ads::CDockWidget* m_hierarchyDock = nullptr;
    ads::CDockWidget* m_inspectorDock = nullptr;
    ads::CDockWidget* m_projectDock = nullptr;
    ads::CDockWidget* m_consoleDock = nullptr;
    ads::CDockWidget* m_terminalDock = nullptr;
    ads::CDockWidget* m_historyDock = nullptr;
    ads::CDockWidget* m_workflowDock = nullptr;
    ads::CDockWidget* m_gameSettingsDock = nullptr;
    ads::CDockWidget* m_engineSettingsDock = nullptr;
    ads::CDockWidget* m_tilePaletteDock = nullptr;
    ads::CDockWidget* m_tileLayersDock = nullptr;
    ads::CDockWidget* m_scriptDock = nullptr;
    ads::CDockWidget* m_explorerDock = nullptr;
    ads::CDockWidget* m_outlineDock = nullptr;
    ads::CDockWidget* m_problemsDock = nullptr;
    QString m_previousLeft;
    QString m_previousRight;
    bool m_scriptWorkspaceActive = false;
    SceneSurface* m_sceneSurface = nullptr;
    GameViewPanel* m_gamePanel = nullptr;
    QWidget* m_sceneViewportHost = nullptr;
    bool m_gamePresentationActive = false;
    HierarchyPanel* m_hierarchy = nullptr;
    HistoryPanel* m_historyPanel = nullptr;
    WorkflowPanel* m_workflowPanel = nullptr;
    InspectorPanel* m_inspector = nullptr;
    ProjectPanel* m_projectPanel = nullptr;
    ConsolePanel* m_console = nullptr;
    SettingsPanel* m_gameSettingsPanel = nullptr;
    SettingsPanel* m_engineSettingsPanel = nullptr;
    TilePalettePanel* m_tilePalette = nullptr;
    TileLayersPanel* m_tileLayers = nullptr;
    ScriptPanel* m_scriptPanel = nullptr;
    QWidget* m_titleBar = nullptr;
    QToolBar* m_editorToolbar = nullptr;
    QMenuBar* m_menuBar = nullptr;
    QMenu* m_settingsMenu = nullptr;
    QMenu* m_windowMenu = nullptr;
    QMenu* m_layoutMenu = nullptr;
    QMenu* m_toolbarLayoutMenu = nullptr;
    QMenu* m_toolbarSettingsMenu = nullptr;
    QMenu* m_themeMenu = nullptr;
    QMenu* m_toolsMenu = nullptr;
    QMenu* m_editorWindowsMenu = nullptr;
    QTimer* m_editorWindowTimer = nullptr;
    DynamicArray<Pair<QString, ads::CDockWidget*>> m_editorWindowDocks;

    QTimer* m_layoutAutosaveTimer = nullptr;
    QTimer* m_draftAutosaveTimer = nullptr;
    QString m_maximizedViewId;
    QByteArray m_preMaximizeState;
    QString m_currentPresetName;
    QByteArray m_lastSavedWorkspaceState;
    QString m_lastSavedMaximizedView;
    WorkspaceLayoutMode m_layoutMode = WorkspaceLayoutMode::Collapsible;
    WorkspaceLayoutMode m_lastSavedLayoutMode = WorkspaceLayoutMode::Classic;
    bool m_inWorkspaceStateApply = false;
    bool m_suppressDraftCleanup = false;
    QToolButton* m_maxButton = nullptr;
    QAction* m_undoAction = nullptr;
    QAction* m_redoAction = nullptr;
    QAction* m_camera2DAction = nullptr;
    QAction* m_sceneToolActions[4] = {nullptr, nullptr, nullptr, nullptr};
    QAction* m_gridSnapAction = nullptr;
    QAction* m_pivotAction = nullptr;
    QAction* m_centerAction = nullptr;
    QAction* m_worldAction = nullptr;
    QAction* m_localAction = nullptr;

    QAction* m_runtimeMenuActions[3] = {nullptr, nullptr, nullptr};
    QAction* m_restartAction = nullptr;
    QAction* m_stepAction = nullptr;
    QToolButton* m_playButton = nullptr;
    QToolButton* m_pauseButton = nullptr;
    QToolButton* m_stopButton = nullptr;
    QToolButton* m_restartButton = nullptr;
    QToolButton* m_stepButton = nullptr;
    ads::CElidingLabel* m_projectLabel = nullptr;
    ads::CElidingLabel* m_sceneLabel = nullptr;
    QTimer* m_safePointTimer = nullptr;
    QTimer* m_assetImportTimer = nullptr;
    QProgressDialog* m_assetImportDialog = nullptr;
    bool m_closed = false;
    ScopedConnection m_selectionSubscription;
    ScopedConnection m_historyViewSubscription;
    ScopedConnection m_cameraViewSubscription;
    ScopedConnection m_gizmoViewSubscription;
    ScopedConnection m_gizmoPivotViewSubscription;
    ScopedConnection m_gizmoSpaceViewSubscription;
    ScopedConnection m_runtimeViewSubscription;
    ScopedConnection m_documentViewSubscription;
    ScopedConnection m_missingRefsViewSubscription;
    ScopedConnection m_scriptDiagnosticsSubscription;
};

} // namespace cakery
