// do@Redlive

#include "dopch.h"

#include "Anim2DClipEditor.h"

#include "presentation/assets/Anim2DClipViewModel.h"
#include "ui/common/EditorWorkspaceContext.h"
#include "ui/common/QtStringInterop.h"

#include <QAbstractItemView>
#include <QBrush>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileInfo>
#include <QFormLayout>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QListWidget>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPolygonF>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStringList>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <functional>

namespace cakery {

class TimelineStrip : public QWidget {
public:
    double totalMs = 0.0;
    double playheadMs = 0.0;
    int selectedFrame = -1;
    QVector<QPair<double, double>> frames;
    QVector<QPair<double, QString>> events;
    std::function<void(double)> onScrub;
    std::function<void(int)> onSelectFrame;

    explicit TimelineStrip(QWidget* parent = nullptr) : QWidget(parent) {
        setObjectName(QStringLiteral("anim2dTimeline"));
        setMinimumHeight(130);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        setMouseTracking(true);
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        const QRectF area = rect().adjusted(12, 8, -12, -8);
        painter.fillRect(rect(), QColor(0x19, 0x1a, 0x21));
        const double total = qMax(1e-3, totalMs);
        const auto xForTime = [&](double time) {
            const double ratio = qBound(0.0, time / total, 1.0);
            return area.left() + ratio * area.width();
        };

        painter.setPen(QPen(QColor(0x44, 0x47, 0x5a), 1.0));
        painter.drawLine(area.left(), area.bottom(), area.right(), area.bottom());
        const double tickStep = total > 4000.0 ? 1000.0 : total > 1000.0 ? 250.0 : 100.0;
        for (double t = 0.0; t <= total + 0.001; t += tickStep) {
            const double x = xForTime(t);
            painter.drawLine(QPointF(x, area.top()), QPointF(x, area.bottom()));
            painter.setPen(QColor(0x9b, 0x9d, 0xb4));
            painter.drawText(QPointF(x + 2.0, area.bottom() - 2.0),
                             QStringLiteral("%1ms").arg(qRound(t)));
            painter.setPen(QPen(QColor(0x44, 0x47, 0x5a), 1.0));
        }

        const double blockTop = area.top() + 10.0;
        const double blockHeight = 40.0;
        for (int i = 0; i < frames.size(); ++i) {
            const double start = frames[i].first;
            const double duration = frames[i].second;
            const double x0 = xForTime(start);
            const double x1 = xForTime(start + duration);
            const QRectF block(x0 + 1.0, blockTop, qMax(2.0, x1 - x0 - 2.0), blockHeight);
            const QColor fill = i == selectedFrame ? QColor(0x44, 0x47, 0x5a)
                                                   : (i % 2 == 0 ? QColor(0x28, 0x2a, 0x36) : QColor(0x2b, 0x2d, 0x39));
            painter.setPen(QPen(i == selectedFrame ? QColor(0xbd, 0x93, 0xf9) : QColor(0x44, 0x47, 0x5a),
                                i == selectedFrame ? 1.8 : 1.0));
            painter.setBrush(QBrush(fill));
            painter.drawRoundedRect(block, 4.0, 4.0);
            painter.setPen(QColor(0xf8, 0xf8, 0xf2));
            painter.drawText(block.adjusted(4, 0, -2, 0), Qt::AlignVCenter | Qt::AlignLeft,
                             QStringLiteral("#%1").arg(i));
        }

        for (const auto& event : events) {
            const double x = xForTime(event.first);
            const QPointF center(x, blockTop + blockHeight + 16.0);
            QPolygonF diamond;
            diamond << QPointF(center.x(), center.y() - 6.0)
                    << QPointF(center.x() + 6.0, center.y())
                    << QPointF(center.x(), center.y() + 6.0)
                    << QPointF(center.x() - 6.0, center.y());
            painter.setPen(QPen(QColor(0xff, 0xb8, 0x6c), 1.2));
            painter.setBrush(QBrush(QColor(0xff, 0xb8, 0x6c)));
            painter.drawPolygon(diamond);
            painter.setPen(QColor(0x9b, 0x9d, 0xb4));
            painter.drawText(QPointF(x + 8.0, center.y() + 4.0), event.second);
        }

        const double playX = xForTime(playheadMs);
        painter.setPen(QPen(QColor(0xbd, 0x93, 0xf9), 1.6));
        painter.drawLine(QPointF(playX, area.top() - 4.0), QPointF(playX, area.bottom()));
    }

    void mousePressEvent(QMouseEvent* event) override {
        if (event->button() != Qt::LeftButton) return;
        scrubTo(event->pos().x());
    }
    void mouseMoveEvent(QMouseEvent* event) override {
        if ((event->buttons() & Qt::LeftButton) == 0) return;
        scrubTo(event->pos().x());
    }

private:
    void scrubTo(int x) {
        const QRectF area = rect().adjusted(12, 8, -12, -8);
        const double ratio = qBound(0.0, (static_cast<double>(x) - area.left()) / qMax(1.0, area.width()), 1.0);
        const double time = ratio * qMax(1e-3, totalMs);
        if (onScrub) onScrub(time);
        double cursor = 0.0;
        for (int i = 0; i < frames.size(); ++i) {
            const double end = cursor + frames[i].second;
            if (time <= end || i + 1 == frames.size()) {
                if (onSelectFrame) onSelectFrame(i);
                break;
            }
            cursor = end;
        }
    }
};

Anim2DClipEditor::Anim2DClipEditor(Scope<AssetEditorViewModel> viewModel,
                                   EditorWorkspaceContext& context, QWidget* parent)
    : AssetEditorPanel(std::move(viewModel), parent), m_context(context),
      m_viewModel(*static_cast<Anim2DClipViewModel*>(this->viewModel()))
{
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(8, 8, 8, 8);
    root->setSpacing(6);

    auto* header = new QHBoxLayout();
    auto* title = new QLabel(QFileInfo(assetPath()).fileName(), this);
    title->setObjectName(QStringLiteral("assetEditorTitle"));
    m_statusLabel = new QLabel(tr("2D Animation Clip"), this);
    m_statusLabel->setObjectName(QStringLiteral("assetEditorHint"));
    m_loopCheck = new QCheckBox(tr("Loop"), this);
    connect(m_loopCheck, &QCheckBox::toggled, this, [this](bool checked) {
        if (m_syncing) return;
        m_viewModel.setLoop(checked);
    });
    m_frameMsSpin = new QDoubleSpinBox(this);
    m_frameMsSpin->setRange(1.0, 10000.0);
    m_frameMsSpin->setDecimals(1);
    m_frameMsSpin->setSuffix(QStringLiteral(" ms"));
    m_frameMsSpin->setToolTip(tr("Default frame duration"));
    connect(m_frameMsSpin, &QDoubleSpinBox::valueChanged, this, [this](double value) {
        if (m_syncing) return;
        m_viewModel.setFrameMs(static_cast<Float>(value));
    });
    m_playButton = new QPushButton(tr("Play"), this);
    connect(m_playButton, &QPushButton::clicked, this, &Anim2DClipEditor::togglePlayback);
    auto* saveButton = new QPushButton(tr("Save"), this);
    saveButton->setObjectName(QStringLiteral("projectPrimaryButton"));
    connect(saveButton, &QPushButton::clicked, this, [this]() {
        if (!save()) {
            if (m_statusLabel) {
                m_statusLabel->setText(m_viewModel.lastError().empty()
                    ? tr("Save failed")
                    : ToQString(m_viewModel.lastError()));
            }
            return;
        }
        if (m_statusLabel) m_statusLabel->setText(tr("Saved"));
    });
    header->addWidget(title);
    header->addWidget(m_statusLabel, 1);
    header->addWidget(tr("Frame ms"));
    header->addWidget(m_frameMsSpin);
    header->addWidget(m_loopCheck);
    header->addWidget(m_playButton);
    header->addWidget(saveButton);
    root->addLayout(header);

    auto* splitter = new QSplitter(Qt::Horizontal, this);
    splitter->setObjectName(QStringLiteral("assetEditorSplitter"));

    auto* center = new QWidget(splitter);
    auto* centerLayout = new QVBoxLayout(center);
    centerLayout->setContentsMargins(0, 0, 0, 0);
    centerLayout->setSpacing(6);
    m_preview = new QLabel(center);
    m_preview->setObjectName(QStringLiteral("anim2dPreview"));
    m_preview->setAlignment(Qt::AlignCenter);
    m_preview->setMinimumHeight(260);
    m_preview->setText(tr("No frame selected"));
    centerLayout->addWidget(m_preview, 1);
    m_timeline = new TimelineStrip(center);
    centerLayout->addWidget(m_timeline);
    m_timeline->onScrub = [this](double time) { setPlayhead(time, true); };
    m_timeline->onSelectFrame = [this](int index) { setSelectedFrame(index); };
    splitter->addWidget(center);

    auto* scroll = new QScrollArea(splitter);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto* side = new QWidget(scroll);
    auto* sideLayout = new QVBoxLayout(side);
    sideLayout->setContentsMargins(4, 4, 4, 4);
    sideLayout->setSpacing(8);

    auto* frameGroup = new QGroupBox(tr("Frames"), side);
    frameGroup->setObjectName(QStringLiteral("assetEditorSection"));
    auto* frameLayout = new QVBoxLayout(frameGroup);
    m_frameHint = new QLabel(tr("Click the timeline to scrub. Drag a sprite from Project here to add a frame."), frameGroup);
    m_frameHint->setWordWrap(true);
    m_frameHint->setObjectName(QStringLiteral("assetEditorHint"));
    frameLayout->addWidget(m_frameHint);
    m_frameList = new QListWidget(frameGroup);
    m_frameList->setObjectName(QStringLiteral("anim2dFrameList"));
    m_frameList->setMinimumHeight(150);
    m_frameList->setAcceptDrops(true);
    m_frameList->installEventFilter(this);
    connect(m_frameList, &QListWidget::currentRowChanged, this, [this](int row) {
        if (m_syncing) return;
        if (row != m_selectedFrame) setSelectedFrame(row);
    });
    frameLayout->addWidget(m_frameList);
    auto* frameButtons = new QHBoxLayout();
    auto* addFrameButton = new QPushButton(tr("+ Frame"), frameGroup);
    connect(addFrameButton, &QPushButton::clicked, this, &Anim2DClipEditor::addFrame);
    m_removeFrameButton = new QPushButton(tr("- Frame"), frameGroup);
    connect(m_removeFrameButton, &QPushButton::clicked, this, &Anim2DClipEditor::removeSelectedFrame);
    auto* upButton = new QPushButton(tr("Up"), frameGroup);
    connect(upButton, &QPushButton::clicked, this, [this]() { moveSelectedFrame(-1); });
    auto* downButton = new QPushButton(tr("Down"), frameGroup);
    connect(downButton, &QPushButton::clicked, this, [this]() { moveSelectedFrame(1); });
    frameButtons->addWidget(addFrameButton);
    frameButtons->addWidget(m_removeFrameButton);
    frameButtons->addWidget(upButton);
    frameButtons->addWidget(downButton);
    frameLayout->addLayout(frameButtons);

    auto* frameForm = new QFormLayout();
    m_spriteCombo = new QComboBox(frameGroup);
    connect(m_spriteCombo, &QComboBox::currentIndexChanged, this, [this](int index) {
        if (m_syncing || m_selectedFrame < 0 || index < 0) return;
        if (m_selectedFrame >= static_cast<int>(m_viewModel.frames().size())) return;
        const UInt64 assetId =
            static_cast<UInt64>(m_spriteCombo->itemData(index, Qt::UserRole).toULongLong());
        m_viewModel.setFrameSprite(m_selectedFrame, assetId);
    });
    frameForm->addRow(tr("Sprite"), m_spriteCombo);
    m_frameDurationSpin = new QDoubleSpinBox(frameGroup);
    m_frameDurationSpin->setRange(1.0, 60000.0);
    m_frameDurationSpin->setDecimals(1);
    m_frameDurationSpin->setSuffix(QStringLiteral(" ms"));
    connect(m_frameDurationSpin, &QDoubleSpinBox::valueChanged, this, [this](double value) {
        if (m_syncing || m_selectedFrame < 0) return;
        m_viewModel.setFrameDuration(m_selectedFrame, static_cast<Float>(value));
    });
    frameForm->addRow(tr("Duration"), m_frameDurationSpin);
    frameLayout->addLayout(frameForm);
    sideLayout->addWidget(frameGroup);

    auto* eventGroup = new QGroupBox(tr("Events"), side);
    eventGroup->setObjectName(QStringLiteral("assetEditorSection"));
    auto* eventLayout = new QVBoxLayout(eventGroup);
    m_eventTable = new QTableWidget(0, 2, eventGroup);
    m_eventTable->setObjectName(QStringLiteral("anim2dEventTable"));
    m_eventTable->setHorizontalHeaderLabels({tr("Time (ms)"), tr("Function")});
    m_eventTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_eventTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_eventTable->verticalHeader()->setVisible(false);
    m_eventTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_eventTable->setMinimumHeight(110);
    m_eventTable->setMaximumHeight(180);
    connect(m_eventTable, &QTableWidget::currentCellChanged, this,
            [this](int row, int, int, int) {
        m_selectedEvent = row;
        updateEventButtons();
    });
    connect(m_eventTable, &QTableWidget::itemChanged, this, [this](QTableWidgetItem* item) {
        if (m_syncing || !item) return;
        const int row = item->row();
        const int column = item->column();
        const QString text = item->text();
        if (row < 0 || row >= static_cast<int>(m_viewModel.events().size())) return;
        QTimer::singleShot(0, this, [this, row, column, text]() {
            if (row < 0 || row >= static_cast<int>(m_viewModel.events().size())) return;
            if (column == 0) {
                bool ok = false;
                const double time = text.toDouble(&ok);
                if (ok) m_viewModel.setEventTime(row, static_cast<Float>(time));
            } else if (column == 1) {
                m_viewModel.setEventFunction(row, ToDodoeString(text));
            }
        });
    });
    eventLayout->addWidget(m_eventTable);
    auto* eventButtons = new QHBoxLayout();
    auto* addEventButton = new QPushButton(tr("+ Event"), eventGroup);
    connect(addEventButton, &QPushButton::clicked, this, &Anim2DClipEditor::addEvent);
    m_removeEventButton = new QPushButton(tr("- Event"), eventGroup);
    m_removeEventButton->setEnabled(false);
    connect(m_removeEventButton, &QPushButton::clicked, this, &Anim2DClipEditor::removeSelectedEvent);
    eventButtons->addWidget(addEventButton);
    eventButtons->addWidget(m_removeEventButton);
    eventLayout->addLayout(eventButtons);
    sideLayout->addWidget(eventGroup);
    sideLayout->addStretch();
    scroll->setWidget(side);
    splitter->addWidget(scroll);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 2);
    splitter->setSizes({640, 420});
    root->addWidget(splitter, 1);

    m_playTimer = new QTimer(this);
    m_playTimer->setInterval(33);
    connect(m_playTimer, &QTimer::timeout, this, &Anim2DClipEditor::advancePlayback);

    m_viewModelSubscription = ScopedConnection(m_viewModel.changed,
        m_viewModel.changed.connect([this]() { refreshFromViewModel(); }));

    const bool loaded = m_viewModel.load();
    refreshFromViewModel();
    if (!loaded) {
        if (m_statusLabel) {
            m_statusLabel->setText(m_viewModel.lastError().empty()
                ? tr("Load failed")
                : ToQString(m_viewModel.lastError()));
        }
    }
}

void Anim2DClipEditor::refreshFromViewModel()
{
    const DynamicArray<Anim2DClipFrame>& frames = m_viewModel.frames();
    const DynamicArray<Anim2DClipEvent>& events = m_viewModel.events();
    if (frames.empty()) {
        m_selectedFrame = -1;
    } else if (m_selectedFrame < 0 || m_selectedFrame >= static_cast<int>(frames.size())) {
        m_selectedFrame = std::clamp(m_selectedFrame, 0, static_cast<int>(frames.size()) - 1);
    }
    if (m_selectedEvent >= static_cast<int>(events.size())) {
        m_selectedEvent = -1;
    }

    m_syncing = true;
    {
        QSignalBlocker loopBlocker(m_loopCheck);
        m_loopCheck->setChecked(m_viewModel.loop());
        QSignalBlocker frameMsBlocker(m_frameMsSpin);
        m_frameMsSpin->setValue(m_viewModel.frameMs());
    }
    m_syncing = false;

    if (m_playheadMs > m_viewModel.totalDurationMs()) {
        m_playheadMs = m_viewModel.totalDurationMs();
    }
    refreshFrameList();
    refreshEventTable();
    refreshTimeline();
    refreshPreview();
}

void Anim2DClipEditor::setPlayhead(double timeMs, bool fromScrub)
{
    const double total = m_viewModel.totalDurationMs();
    if (fromScrub) {
        m_playheadMs = qBound(0.0, timeMs, qMax(total, 0.0));
    } else if (total > 0.0) {
        m_playheadMs = std::fmod(qMax(0.0, timeMs), total);
    } else {
        m_playheadMs = 0.0;
    }
    refreshTimeline();
    refreshPreview();
}

void Anim2DClipEditor::setSelectedFrame(int index)
{
    const int count = static_cast<int>(m_viewModel.frames().size());
    if (index < -1 || index >= count) index = -1;
    if (m_selectedFrame == index) return;
    m_selectedFrame = index;
    refreshFrameList();
    refreshFrameInspector();
    refreshTimeline();
}

void Anim2DClipEditor::refreshTimeline()
{
    if (!m_timeline) return;
    const DynamicArray<Anim2DClipFrame>& frames = m_viewModel.frames();
    const DynamicArray<Anim2DClipEvent>& events = m_viewModel.events();
    m_timeline->totalMs = m_viewModel.totalDurationMs();
    m_timeline->playheadMs = qBound(0.0, m_playheadMs, qMax(m_timeline->totalMs, 0.0));
    m_timeline->selectedFrame = m_selectedFrame;
    m_timeline->frames.clear();
    double cursor = 0.0;
    for (const Anim2DClipFrame& frame : frames) {
        const double duration = qMax(0.0, static_cast<double>(frame.duration));
        m_timeline->frames.push_back({cursor, duration});
        cursor += duration;
    }
    m_timeline->events.clear();
    for (const Anim2DClipEvent& event : events) {
        m_timeline->events.push_back({event.time, ToQString(event.functionName)});
    }
    m_timeline->update();
}

QPixmap Anim2DClipEditor::spritePixmap(qulonglong assetId) const
{
    if (assetId == 0) return QPixmap();
    const auto cached = m_pixmapCache.constFind(assetId);
    if (cached != m_pixmapCache.constEnd()) {
        return cached.value();
    }
    DynamicArray<AssetBrowserEntry> entries;
    m_context.assets().listAssets(entries);
    QPixmap pixmap;
    for (const AssetBrowserEntry& entry : entries) {
        if (static_cast<quint64>(entry.uuid) != static_cast<quint64>(assetId)) continue;
        pixmap.load(ToQString(entry.path));
        break;
    }
    m_pixmapCache.insert(assetId, pixmap);
    return pixmap;
}

void Anim2DClipEditor::refreshPreview()
{
    if (!m_preview) return;
    const DynamicArray<Anim2DClipFrame>& frames = m_viewModel.frames();
    const int index = m_viewModel.frameIndexAt(static_cast<Float>(m_playheadMs));
    if (index < 0 || index >= static_cast<int>(frames.size())) {
        m_preview->setPixmap(QPixmap());
        m_preview->setText(tr("No frames"));
        return;
    }
    const UInt64 assetId = frames[static_cast<Size_t>(index)].assetId;
    const QPixmap source = spritePixmap(static_cast<qulonglong>(assetId));
    if (source.isNull()) {
        m_preview->setPixmap(QPixmap());
        m_preview->setText(assetId == 0
            ? tr("Frame %1: no sprite").arg(index)
            : tr("Frame %1: sprite %2 (missing)").arg(index).arg(assetId));
        return;
    }
    const int maxSide = 256;
    const QPixmap scaled = source.scaled(maxSide, maxSide, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    m_preview->setPixmap(scaled);
}

void Anim2DClipEditor::refreshFrameList()
{
    if (!m_frameList) return;
    m_syncing = true;
    const DynamicArray<Anim2DClipFrame>& frames = m_viewModel.frames();
    {
        const QSignalBlocker blocker(m_frameList);
        m_frameList->clear();
        DynamicArray<AssetBrowserEntry> entries;
        if (!frames.empty()) {
            m_context.assets().listAssets(entries);
        }
        for (int i = 0; i < static_cast<int>(frames.size()); ++i) {
            const Anim2DClipFrame& frame = frames[static_cast<Size_t>(i)];
            QString spriteText = tr("None");
            if (frame.assetId != 0) {
                spriteText = tr("Missing (%1)").arg(static_cast<qulonglong>(frame.assetId));
                for (const AssetBrowserEntry& entry : entries) {
                    if (static_cast<quint64>(entry.uuid) == static_cast<quint64>(frame.assetId)) {
                        spriteText = ToQString(entry.name);
                        break;
                    }
                }
            }
            m_frameList->addItem(QStringLiteral("#%1  %2  (%3 ms)")
                .arg(i).arg(spriteText).arg(frame.duration, 0, 'f', 1));
        }
        if (m_selectedFrame >= 0 && m_selectedFrame < static_cast<int>(frames.size())) {
            m_frameList->setCurrentRow(m_selectedFrame);
        }
    }
    m_syncing = false;
    refreshFrameInspector();
}

void Anim2DClipEditor::refreshSpriteCombo()
{
    if (!m_spriteCombo) return;
    const QSignalBlocker blocker(m_spriteCombo);
    m_spriteCombo->clear();
    m_spriteCombo->addItem(tr("None"), QVariant::fromValue<qulonglong>(0));
    const DynamicArray<Anim2DClipFrame>& frames = m_viewModel.frames();
    if (m_selectedFrame < 0 || m_selectedFrame >= static_cast<int>(frames.size())) return;
    const UInt64 currentId = frames[static_cast<Size_t>(m_selectedFrame)].assetId;
    bool found = currentId == 0;
    DynamicArray<AssetBrowserEntry> entries;
    m_context.assets().listAssets(entries);
    for (const AssetBrowserEntry& entry : entries) {
        QString suffix = entry.extension.empty()
            ? QFileInfo(ToQString(entry.path)).suffix()
            : ToQString(entry.extension);
        suffix.remove(QLatin1Char('.'));
        if (!Anim2DClipViewModel::IsSpriteAssetExtension(ToDodoeString(suffix))) {
            continue;
        }
        m_spriteCombo->addItem(ToQString(entry.path),
                               QVariant::fromValue<qulonglong>(static_cast<qulonglong>(entry.uuid)));
        if (static_cast<quint64>(entry.uuid) == static_cast<quint64>(currentId)) {
            m_spriteCombo->setCurrentIndex(m_spriteCombo->count() - 1);
            found = true;
        }
    }
    if (!found) {
        m_spriteCombo->addItem(tr("Missing (%1)").arg(static_cast<qulonglong>(currentId)),
                               QVariant::fromValue<qulonglong>(static_cast<qulonglong>(currentId)));
        m_spriteCombo->setCurrentIndex(m_spriteCombo->count() - 1);
    }
}

void Anim2DClipEditor::refreshFrameInspector()
{
    const DynamicArray<Anim2DClipFrame>& frames = m_viewModel.frames();
    const bool hasFrame = m_selectedFrame >= 0 && m_selectedFrame < static_cast<int>(frames.size());
    if (m_spriteCombo) m_spriteCombo->setEnabled(hasFrame);
    if (m_frameDurationSpin) m_frameDurationSpin->setEnabled(hasFrame);
    if (m_removeFrameButton) m_removeFrameButton->setEnabled(hasFrame && frames.size() > 1);
    if (!hasFrame) {
        if (m_frameDurationSpin) {
            const QSignalBlocker blocker(m_frameDurationSpin);
            m_frameDurationSpin->setValue(m_viewModel.frameMs());
        }
        m_syncing = true;
        refreshSpriteCombo();
        m_syncing = false;
        return;
    }
    const Anim2DClipFrame& frame = frames[static_cast<Size_t>(m_selectedFrame)];
    m_syncing = true;
    if (m_frameDurationSpin) {
        const QSignalBlocker blocker(m_frameDurationSpin);
        m_frameDurationSpin->setValue(frame.duration);
    }
    refreshSpriteCombo();
    m_syncing = false;
}

void Anim2DClipEditor::updateEventButtons()
{
    if (!m_removeEventButton) return;
    const int row = m_eventTable ? m_eventTable->currentRow() : -1;
    m_removeEventButton->setEnabled(row >= 0 && row < static_cast<int>(m_viewModel.events().size()));
}

void Anim2DClipEditor::refreshEventTable()
{
    if (!m_eventTable) return;
    m_syncing = true;
    const DynamicArray<Anim2DClipEvent>& events = m_viewModel.events();
    {
        const QSignalBlocker blocker(m_eventTable);
        m_eventTable->setRowCount(static_cast<int>(events.size()));
        for (int i = 0; i < static_cast<int>(events.size()); ++i) {
            m_eventTable->setItem(i, 0, new QTableWidgetItem(
                QString::number(static_cast<double>(events[static_cast<Size_t>(i)].time))));
            m_eventTable->setItem(i, 1, new QTableWidgetItem(
                ToQString(events[static_cast<Size_t>(i)].functionName)));
        }
        if (m_selectedEvent >= 0 && m_selectedEvent < static_cast<int>(events.size())) {
            m_eventTable->setCurrentCell(m_selectedEvent, 0);
        }
    }
    m_syncing = false;
    updateEventButtons();
}

void Anim2DClipEditor::addFrame()
{
    const int newIndex = m_viewModel.addFrame(m_selectedFrame);
    if (newIndex >= 0) {
        m_selectedFrame = newIndex;
        refreshFromViewModel();
    }
}

void Anim2DClipEditor::removeSelectedFrame()
{
    if (m_selectedFrame < 0) return;
    const int oldIndex = m_selectedFrame;
    if (!m_viewModel.removeFrame(oldIndex)) return;
    const int count = static_cast<int>(m_viewModel.frames().size());
    m_selectedFrame = count == 0 ? -1 : qMin(oldIndex, count - 1);
    refreshFromViewModel();
}

void Anim2DClipEditor::moveSelectedFrame(int delta)
{
    if (!m_viewModel.moveFrame(m_selectedFrame, delta)) return;
    m_selectedFrame += delta;
    refreshFromViewModel();
}

void Anim2DClipEditor::addEvent()
{
    m_selectedEvent = m_viewModel.addEvent(
        static_cast<Float>(qRound(m_playheadMs)), String("OnEvent"));
    refreshFromViewModel();
}

void Anim2DClipEditor::removeSelectedEvent()
{
    if (!m_eventTable) return;
    const int row = m_eventTable->currentRow();
    if (!m_viewModel.removeEvent(row)) return;
    m_selectedEvent = -1;
    refreshFromViewModel();
}

void Anim2DClipEditor::assignSpriteToFrame(qulonglong assetId, const QString& assetPath)
{
    if (assetId == 0) return;
    const int index = m_viewModel.assignSprite(
        static_cast<UInt64>(assetId), m_selectedFrame);
    if (index < 0) return;
    m_selectedFrame = index;
    m_pixmapCache.remove(assetId);
    if (!assetPath.isEmpty()) {
        QPixmap pixmap;
        if (pixmap.load(assetPath)) {
            m_pixmapCache.insert(assetId, pixmap);
        }
    }
    refreshFromViewModel();
}

void Anim2DClipEditor::togglePlayback()
{
    if (!m_playTimer) return;
    if (m_playTimer->isActive()) {
        m_playTimer->stop();
        if (m_playButton) m_playButton->setText(tr("Play"));
        return;
    }
    if (m_viewModel.totalDurationMs() <= 0.0) return;
    if (!m_viewModel.loop() && m_playheadMs >= m_viewModel.totalDurationMs()) {
        m_playheadMs = 0.0;
    }
    m_playTimer->start();
    if (m_playButton) m_playButton->setText(tr("Pause"));
}

void Anim2DClipEditor::advancePlayback()
{
    const double total = m_viewModel.totalDurationMs();
    if (total <= 0.0) {
        m_playTimer->stop();
        if (m_playButton) m_playButton->setText(tr("Play"));
        return;
    }
    double next = m_playheadMs + 33.0;
    if (next >= total) {
        if (m_viewModel.loop()) {
            next = std::fmod(next, total);
        } else {
            next = total;
            m_playTimer->stop();
            if (m_playButton) m_playButton->setText(tr("Play"));
        }
    }
    setPlayhead(next, true);
}

bool Anim2DClipEditor::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_frameList) {
        if (event->type() == QEvent::DragEnter) {
            auto* drag = static_cast<QDragEnterEvent*>(event);
            if (drag->mimeData()->hasFormat(QStringLiteral("application/x-cakery-asset"))) {
                drag->acceptProposedAction();
                return true;
            }
        } else if (event->type() == QEvent::Drop) {
            auto* drop = static_cast<QDropEvent*>(event);
            const QMimeData* mime = drop->mimeData();
            if (mime->hasFormat(QStringLiteral("application/x-cakery-asset"))) {
                const QList<QByteArray> parts = mime->data(QStringLiteral("application/x-cakery-asset")).split('\n');
                if (parts.size() == 2) {
                    bool ok = false;
                    const qulonglong assetId = parts[0].toULongLong(&ok);
                    const QString path = QString::fromUtf8(parts[1]);
                    if (ok) {
                        assignSpriteToFrame(assetId, path);
                        drop->acceptProposedAction();
                        return true;
                    }
                }
            }
        }
    }
    return AssetEditorPanel::eventFilter(watched, event);
}

} // namespace cakery
