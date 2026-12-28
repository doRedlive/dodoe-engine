// do@Redlive
#pragma once
#include "dopch.h"

#include "ui/assets/AssetEditorPanel.h"

#include <QHash>
#include <QPixmap>
#include <QString>

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QListWidget;
class QPushButton;
class QTableWidget;
class QTimer;

namespace cakery {

class Anim2DClipViewModel;
class EditorWorkspaceContext;
class TimelineStrip;

class Anim2DClipEditor : public AssetEditorPanel {
    Q_OBJECT
public:
    Anim2DClipEditor(Scope<AssetEditorViewModel> viewModel, EditorWorkspaceContext& context,
                     QWidget* parent = nullptr);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void buildEditor() override;
    void refreshFromViewModel();
    void refreshFrameList();
    void refreshFrameInspector();
    void refreshSpriteCombo();
    void refreshEventTable();
    void refreshTimeline();
    void refreshPreview();
    void updateEventButtons();
    void setPlayhead(double timeMs, bool fromScrub);
    void setSelectedFrame(int index);
    void addFrame();
    void removeSelectedFrame();
    void moveSelectedFrame(int delta);
    void addEvent();
    void removeSelectedEvent();
    void assignSpriteToFrame(qulonglong assetId, const QString& assetPath);
    void togglePlayback();
    void advancePlayback();
    QPixmap spritePixmap(qulonglong assetId) const;

    EditorWorkspaceContext& m_context;
    Anim2DClipViewModel& m_viewModel;
    ScopedConnection m_viewModelSubscription;
    bool m_syncing = false;
    int m_selectedFrame = -1;
    int m_selectedEvent = -1;
    double m_playheadMs = 0.0;
    mutable QHash<qulonglong, QPixmap> m_pixmapCache;

    QLabel* m_preview = nullptr;
    TimelineStrip* m_timeline = nullptr;
    QCheckBox* m_loopCheck = nullptr;
    QDoubleSpinBox* m_frameMsSpin = nullptr;
    QPushButton* m_playButton = nullptr;
    QLabel* m_statusLabel = nullptr;
    QLabel* m_frameHint = nullptr;
    QListWidget* m_frameList = nullptr;
    QComboBox* m_spriteCombo = nullptr;
    QDoubleSpinBox* m_frameDurationSpin = nullptr;
    QPushButton* m_removeFrameButton = nullptr;
    QTableWidget* m_eventTable = nullptr;
    QPushButton* m_removeEventButton = nullptr;
    QTimer* m_playTimer = nullptr;
};

} // namespace cakery
