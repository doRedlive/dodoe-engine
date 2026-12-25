// do@Redlive

#include "dopch.h"

#include "ParticleEffectEditor.h"

#include "presentation/assets/ParticleEffectViewModel.h"
#include "ui/common/EditorWorkspaceContext.h"
#include "ui/common/QtStringInterop.h"

#include <QAbstractItemView>
#include <QBrush>
#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFileInfo>
#include <QFormLayout>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>
#include <QPolygonF>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QSplitter>
#include <QStringList>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <functional>

namespace cakery {

namespace {

QStringList SplitSuffixes(const char* csv)
{
    return QString::fromLatin1(csv).split(QLatin1Char(','), Qt::SkipEmptyParts);
}

} // namespace

class ParticleCurveWidget : public QWidget {
public:
    struct Key {
        double time = 0.0;
        double value = 1.0;
    };
    QVector<Key> keys;
    std::function<void()> onChanged;

    explicit ParticleCurveWidget(QWidget* parent = nullptr) : QWidget(parent) {
        setObjectName(QStringLiteral("particleCurveEditor"));
        setMinimumHeight(150);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.fillRect(rect(), QColor(0x19, 0x1a, 0x21));
        const QRectF plot = plotRect();
        painter.setPen(QPen(QColor(0x44, 0x47, 0x5a), 1.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(plot);
        for (int i = 1; i < 4; ++i) {
            const double ratio = i / 4.0;
            painter.setPen(QPen(QColor(0x2b, 0x2d, 0x39), 1.0));
            painter.drawLine(QPointF(plot.left() + ratio * plot.width(), plot.top()),
                             QPointF(plot.left() + ratio * plot.width(), plot.bottom()));
            painter.drawLine(QPointF(plot.left(), plot.top() + ratio * plot.height()),
                             QPointF(plot.right(), plot.top() + ratio * plot.height()));
        }
        if (keys.isEmpty()) {
            painter.setPen(QColor(0x9b, 0x9d, 0xb4));
            painter.drawText(rect(), Qt::AlignCenter, tr("Click to add curve keys"));
            return;
        }
        QVector<Key> sorted = keys;
        std::sort(sorted.begin(), sorted.end(),
                  [](const Key& a, const Key& b) { return a.time < b.time; });

        QPainterPath path;
        const int samples = 96;
        for (int i = 0; i <= samples; ++i) {
            const double t = static_cast<double>(i) / samples;
            const double v = SampleAt(sorted, t);
            const QPointF p = toScreen(t, v, plot);
            if (i == 0) path.moveTo(p);
            else path.lineTo(p);
        }
        painter.setPen(QPen(QColor(0xbd, 0x93, 0xf9), 1.8));
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(path);

        for (int i = 0; i < sorted.size(); ++i) {
            const QPointF p = toScreen(sorted[i].time, sorted[i].value, plot);
            const bool selected = i == m_dragKey;
            painter.setPen(QPen(selected ? QColor(0xff, 0xb8, 0x6c) : QColor(0xf8, 0xf8, 0xf2), 1.5));
            painter.setBrush(QBrush(selected ? QColor(0xff, 0xb8, 0x6c) : QColor(0x44, 0x47, 0x5a)));
            painter.drawEllipse(p, selected ? 5.5 : 4.5, selected ? 5.5 : 4.5);
        }
    }

    void mousePressEvent(QMouseEvent* event) override {
        if (event->button() == Qt::RightButton) {
            const int index = nearestKey(event->pos());
            if (index >= 0) {
                keys.removeAt(index);
                m_dragKey = -1;
                if (onChanged) onChanged();
                update();
            }
            return;
        }
        if (event->button() != Qt::LeftButton) return;
        const int index = nearestKey(event->pos());
        if (index >= 0) {
            m_dragKey = index;
            update();
            return;
        }
        const QRectF plot = plotRect();
        const double t = qBound(0.0, (event->pos().x() - plot.left()) / qMax(1.0, plot.width()), 1.0);
        const double v = qBound(0.0, (plot.bottom() - event->pos().y()) / qMax(1.0, plot.height()) * maxValue(), maxValue());
        keys.push_back({t, v});
        std::sort(keys.begin(), keys.end(), [](const Key& a, const Key& b) { return a.time < b.time; });
        m_dragKey = nearestKey(event->pos());
        if (onChanged) onChanged();
        update();
    }

    void mouseMoveEvent(QMouseEvent* event) override {
        if (m_dragKey < 0 || (event->buttons() & Qt::LeftButton) == 0 || m_dragKey >= keys.size()) return;
        const QRectF plot = plotRect();
        const double t = qBound(0.0, (event->pos().x() - plot.left()) / qMax(1.0, plot.width()), 1.0);
        const double v = qBound(0.0, (plot.bottom() - event->pos().y()) / qMax(1.0, plot.height()) * maxValue(), maxValue());
        const double lower = m_dragKey > 0 ? keys[m_dragKey - 1].time : 0.0;
        const double upper = m_dragKey + 1 < keys.size() ? keys[m_dragKey + 1].time : 1.0;
        keys[m_dragKey].time = qBound(lower, t, upper);
        keys[m_dragKey].value = v;
        if (onChanged) onChanged();
        update();
    }

    void mouseReleaseEvent(QMouseEvent*) override {
        m_dragKey = -1;
        update();
    }

private:
    double maxValue() const {
        double maxV = 1.0;
        for (const Key& key : keys) maxV = std::max(maxV, key.value);
        return maxV * 1.2;
    }
    QRectF plotRect() const {
        return QRectF(rect()).adjusted(16, 12, -12, -22);
    }
    QPointF toScreen(double t, double v, const QRectF& plot) const {
        return QPointF(plot.left() + t * plot.width(),
                       plot.bottom() - (v / maxValue()) * plot.height());
    }
    double SampleAt(const QVector<Key>& sorted, double t) const {
        if (sorted.isEmpty()) return 1.0;
        if (t <= sorted.first().time) return sorted.first().value;
        for (int i = 1; i < sorted.size(); ++i) {
            const Key& a = sorted[i - 1];
            const Key& b = sorted[i];
            if (t <= b.time) {
                const double span = b.time - a.time;
                if (span <= 1e-6) return b.value;
                const double u = (t - a.time) / span;
                return a.value + (b.value - a.value) * u;
            }
        }
        return sorted.last().value;
    }
    int nearestKey(const QPoint& pos) const {
        const QRectF plot = plotRect();
        int best = -1;
        double bestDist = 10.0;
        for (int i = 0; i < keys.size(); ++i) {
            const QPointF p = toScreen(keys[i].time, keys[i].value, plot);
            const double d = std::hypot(p.x() - pos.x(), p.y() - pos.y());
            if (d < bestDist) {
                bestDist = d;
                best = i;
            }
        }
        return best;
    }
    int m_dragKey = -1;
};

class ParticleGradientWidget : public QWidget {
public:
    struct Key {
        double time = 0.0;
        QColor color = QColor(255, 255, 255, 255);
    };
    QVector<Key> keys;
    int selected = -1;
    std::function<void()> onChanged;
    std::function<void(int)> onSelectionChanged;

    explicit ParticleGradientWidget(QWidget* parent = nullptr) : QWidget(parent) {
        setObjectName(QStringLiteral("particleGradientEditor"));
        setMinimumHeight(96);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }

    QColor SampleAt(double time) const {
        if (keys.isEmpty()) return QColor(255, 255, 255, 255);
        QVector<Key> sorted = keys;
        std::sort(sorted.begin(), sorted.end(), [](const Key& a, const Key& b) { return a.time < b.time; });
        if (time <= sorted.first().time) return sorted.first().color;
        for (int i = 1; i < sorted.size(); ++i) {
            const Key& a = sorted[i - 1];
            const Key& b = sorted[i];
            if (time <= b.time) {
                const double span = b.time - a.time;
                const double u = span <= 1e-6 ? 1.0 : (time - a.time) / span;
                return QColor::fromRgbF(
                    a.color.redF() + (b.color.redF() - a.color.redF()) * u,
                    a.color.greenF() + (b.color.greenF() - a.color.greenF()) * u,
                    a.color.blueF() + (b.color.blueF() - a.color.blueF()) * u,
                    a.color.alphaF() + (b.color.alphaF() - a.color.alphaF()) * u);
            }
        }
        return sorted.last().color;
    }

protected:
    QRectF barRect() const {
        return QRectF(rect()).adjusted(14, 14, -14, -40);
    }
    QPointF markerPos(const Key& key) const {
        const QRectF bar = barRect();
        return QPointF(bar.left() + qBound(0.0, key.time, 1.0) * bar.width(), bar.bottom() + 14.0);
    }
    int nearestKey(const QPoint& pos) const {
        int best = -1;
        double bestDist = 10.0;
        for (int i = 0; i < keys.size(); ++i) {
            const QPointF p = markerPos(keys[i]);
            const double d = std::abs(p.x() - pos.x());
            if (pos.y() >= p.y() - 12.0 && pos.y() <= p.y() + 12.0 && d < bestDist) {
                bestDist = d;
                best = i;
            }
        }
        return best;
    }

    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.fillRect(rect(), QColor(0x19, 0x1a, 0x21));
        const QRectF bar = barRect();
        painter.setPen(QPen(QColor(0x44, 0x47, 0x5a), 1.0));
        painter.setBrush(QBrush(QColor(0x28, 0x2a, 0x36)));
        painter.drawRect(bar);
        if (keys.isEmpty()) {
            painter.setPen(QColor(0x9b, 0x9d, 0xb4));
            painter.drawText(bar, Qt::AlignCenter, tr("Click to add gradient keys"));
        } else {
            const int width = static_cast<int>(bar.width());
            for (int x = 0; x < width; ++x) {
                const double t = width <= 1 ? 0.0 : static_cast<double>(x) / (width - 1);
                const QColor color = SampleAt(t);
                painter.setPen(color);
                painter.drawLine(QPointF(bar.left() + x, bar.top() + 1),
                                 QPointF(bar.left() + x, bar.bottom() - 1));
            }
        }
        painter.setPen(QPen(QColor(0x62, 0x72, 0xa4), 1.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(bar);

        for (int i = 0; i < keys.size(); ++i) {
            const QPointF p = markerPos(keys[i]);
            QPolygonF marker;
            marker << QPointF(p.x(), p.y() - 8.0) << QPointF(p.x() + 7.0, p.y())
                   << QPointF(p.x(), p.y() + 8.0) << QPointF(p.x() - 7.0, p.y());
            painter.setPen(QPen(i == selected ? QColor(0xbd, 0x93, 0xf9) : QColor(0xf8, 0xf8, 0xf2),
                                i == selected ? 2.0 : 1.2));
            painter.setBrush(QBrush(keys[i].color));
            painter.drawPolygon(marker);
        }
    }

    void mousePressEvent(QMouseEvent* event) override {
        const int near = nearestKey(event->pos());
        if (event->button() == Qt::RightButton) {
            if (near >= 0) {
                keys.removeAt(near);
                selected = -1;
                if (onSelectionChanged) onSelectionChanged(selected);
                if (onChanged) onChanged();
                update();
            }
            return;
        }
        if (event->button() != Qt::LeftButton) return;
        if (near >= 0) {
            selected = near;
            m_dragging = true;
            if (onSelectionChanged) onSelectionChanged(selected);
            update();
            return;
        }
        const QRectF bar = barRect();
        if (!bar.contains(event->pos())) return;
        const double t = qBound(0.0, (event->pos().x() - bar.left()) / qMax(1.0, bar.width()), 1.0);
        keys.push_back({t, SampleAt(t)});
        std::sort(keys.begin(), keys.end(), [](const Key& a, const Key& b) { return a.time < b.time; });
        selected = -1;
        for (int i = 0; i < keys.size(); ++i) {
            if (std::abs(keys[i].time - t) < 1e-6) {
                selected = i;
                break;
            }
        }
        if (onSelectionChanged) onSelectionChanged(selected);
        if (onChanged) onChanged();
        update();
    }

    void mouseMoveEvent(QMouseEvent* event) override {
        if (!m_dragging || selected < 0 || selected >= keys.size() || (event->buttons() & Qt::LeftButton) == 0) return;
        const QRectF bar = barRect();
        const double t = qBound(0.0, (event->pos().x() - bar.left()) / qMax(1.0, bar.width()), 1.0);
        const double lower = selected > 0 ? keys[selected - 1].time : 0.0;
        const double upper = selected + 1 < keys.size() ? keys[selected + 1].time : 1.0;
        keys[selected].time = qBound(lower, t, upper);
        if (onChanged) onChanged();
        update();
    }

    void mouseReleaseEvent(QMouseEvent*) override {
        m_dragging = false;
    }

private:
    bool m_dragging = false;
};

ParticleEffectEditor::ParticleEffectEditor(Scope<AssetEditorViewModel> viewModel,
                                           EditorWorkspaceContext& context, QWidget* parent)
    : AssetEditorPanel(std::move(viewModel), parent),
      m_context(context),
      m_viewModel(*static_cast<ParticleEffectViewModel*>(this->viewModel()))
{
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(8, 8, 8, 8);
    root->setSpacing(6);

    auto* header = new QHBoxLayout();
    auto* title = new QLabel(QFileInfo(assetPath()).fileName(), this);
    title->setObjectName(QStringLiteral("assetEditorTitle"));
    m_statusLabel = new QLabel(tr("Particle Effect"), this);
    m_statusLabel->setObjectName(QStringLiteral("assetEditorHint"));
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
    header->addWidget(saveButton);
    root->addLayout(header);

    auto* splitter = new QSplitter(Qt::Horizontal, this);
    splitter->setObjectName(QStringLiteral("assetEditorSplitter"));

    auto* left = new QWidget(splitter);
    auto* leftLayout = new QVBoxLayout(left);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(6);
    m_emitterList = new QListWidget(left);
    m_emitterList->setObjectName(QStringLiteral("particleEmitterList"));
    connect(m_emitterList, &QListWidget::currentRowChanged, this, [this](int row) {
        if (m_syncing) return;
        setSelectedEmitter(row);
    });
    leftLayout->addWidget(m_emitterList, 1);
    auto* emitterButtons1 = new QHBoxLayout();
    auto* addEmitterButton = new QPushButton(tr("+ Emitter"), left);
    connect(addEmitterButton, &QPushButton::clicked, this, &ParticleEffectEditor::addEmitter);
    auto* dupEmitterButton = new QPushButton(tr("Duplicate"), left);
    connect(dupEmitterButton, &QPushButton::clicked, this, &ParticleEffectEditor::duplicateEmitter);
    emitterButtons1->addWidget(addEmitterButton);
    emitterButtons1->addWidget(dupEmitterButton);
    leftLayout->addLayout(emitterButtons1);
    auto* removeEmitterButton = new QPushButton(tr("- Emitter"), left);
    connect(removeEmitterButton, &QPushButton::clicked, this, &ParticleEffectEditor::removeEmitter);
    leftLayout->addWidget(removeEmitterButton);
    splitter->addWidget(left);

    auto* scroll = new QScrollArea(splitter);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto* content = new QWidget(scroll);
    auto* layout = new QVBoxLayout(content);
    layout->setContentsMargins(4, 4, 4, 4);
    layout->setSpacing(8);

    auto* basicGroup = new QGroupBox(tr("Emitter"), content);
    basicGroup->setObjectName(QStringLiteral("assetEditorSection"));
    auto* basicForm = new QFormLayout(basicGroup);
    basicForm->setHorizontalSpacing(8);
    basicForm->setVerticalSpacing(4);
    m_nameEdit = new QLineEdit(basicGroup);
    connect(m_nameEdit, &QLineEdit::editingFinished, this, [this]() {
        if (m_syncing || m_selectedEmitter < 0) return;
        const QString name = m_nameEdit->text().trimmed();
        if (name.isEmpty()) return;
        m_suppressViewModelRefresh = true;
        const bool changed = m_viewModel.setEmitterName(m_selectedEmitter, ToDodoeString(name));
        m_suppressViewModelRefresh = false;
        if (changed) {
            populateEmitterList();
        }
    });
    basicForm->addRow(tr("Name"), m_nameEdit);
    basicForm->addRow(tr("Max Particles"), bindInt(QStringLiteral("max_particles"), 1, 1000000, 1024, basicGroup));
    basicForm->addRow(tr("Space"), bindCombo(QStringLiteral("space"),
        {tr("Local"), tr("World")}, 0, basicGroup));
    basicForm->addRow(tr("Shape"), bindCombo(QStringLiteral("shape"),
        {tr("Point"), tr("Circle"), tr("Sphere"), tr("Box"), tr("Cone")}, 0, basicGroup));
    basicForm->addRow(tr("Renderer"), bindCombo(QStringLiteral("renderer"),
        {tr("Sprite"), tr("Billboard"), tr("Mesh"), tr("Trail")}, 0, basicGroup));
    basicForm->addRow(QString(), bindBool(QStringLiteral("looping"), true, tr("Looping"), basicGroup));
    basicForm->addRow(tr("Duration"), bindNumber(QStringLiteral("duration"), 0.0, 10000.0, 3, 5.0, basicGroup));
    basicForm->addRow(tr("Emission Rate"), bindNumber(QStringLiteral("emission_rate"), 0.0, 100000.0, 3, 10.0, basicGroup));
    basicForm->addRow(tr("Prewarm"), bindNumber(QStringLiteral("prewarm_seconds"), 0.0, 1000.0, 3, 0.0, basicGroup));
    basicForm->addRow(tr("Shape Radius"), bindNumber(QStringLiteral("shape_radius"), 0.0, 1000.0, 3, 0.5, basicGroup));
    basicForm->addRow(tr("Cone Angle"), bindNumber(QStringLiteral("cone_angle_degrees"), 0.0, 180.0, 2, 25.0, basicGroup));
    {
        const VectorBinding binding = bindVector(QStringLiteral("shape_extent"), 0.5, basicGroup);
        auto* row = new QWidget(basicGroup);
        auto* rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(0, 0, 0, 0);
        rowLayout->setSpacing(4);
        for (int i = 0; i < 3; ++i) rowLayout->addWidget(binding.spins[i]);
        basicForm->addRow(tr("Shape Extent"), row);
    }
    basicForm->addRow(QString(), bindBool(QStringLiteral("align_to_velocity"), false, tr("Align To Velocity"), basicGroup));
    basicForm->addRow(QString(), bindBool(QStringLiteral("cast_shadows"), false, tr("Cast Shadows"), basicGroup));
    layout->addWidget(basicGroup);

    auto* motionGroup = new QGroupBox(tr("Ranges & Motion"), content);
    motionGroup->setObjectName(QStringLiteral("assetEditorSection"));
    auto* motionForm = new QFormLayout(motionGroup);
    motionForm->setHorizontalSpacing(8);
    motionForm->setVerticalSpacing(4);
    motionForm->addRow(tr("Lifetime Min"), bindNumber(QStringLiteral("lifetime.minimum"), 0.001, 10000.0, 3, 1.0, motionGroup));
    motionForm->addRow(tr("Lifetime Max"), bindNumber(QStringLiteral("lifetime.maximum"), 0.001, 10000.0, 3, 1.0, motionGroup));
    motionForm->addRow(tr("Speed Min"), bindNumber(QStringLiteral("speed.minimum"), 0.0, 10000.0, 3, 1.0, motionGroup));
    motionForm->addRow(tr("Speed Max"), bindNumber(QStringLiteral("speed.maximum"), 0.0, 10000.0, 3, 1.0, motionGroup));
    motionForm->addRow(tr("Size Min"), bindNumber(QStringLiteral("size.minimum"), 0.0, 10000.0, 3, 1.0, motionGroup));
    motionForm->addRow(tr("Size Max"), bindNumber(QStringLiteral("size.maximum"), 0.0, 10000.0, 3, 1.0, motionGroup));
    motionForm->addRow(tr("Rotation Min"), bindNumber(QStringLiteral("rotation_degrees.minimum"), -3600.0, 3600.0, 2, 0.0, motionGroup));
    motionForm->addRow(tr("Rotation Max"), bindNumber(QStringLiteral("rotation_degrees.maximum"), -3600.0, 3600.0, 2, 0.0, motionGroup));
    {
        const VectorBinding binding = bindVector(QStringLiteral("direction.minimum"), 0.0, motionGroup);
        auto* row = new QWidget(motionGroup);
        auto* rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(0, 0, 0, 0);
        rowLayout->setSpacing(4);
        for (int i = 0; i < 3; ++i) rowLayout->addWidget(binding.spins[i]);
        motionForm->addRow(tr("Direction Min"), row);
    }
    {
        const VectorBinding binding = bindVector(QStringLiteral("direction.maximum"), 0.0, motionGroup);
        auto* row = new QWidget(motionGroup);
        auto* rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(0, 0, 0, 0);
        rowLayout->setSpacing(4);
        for (int i = 0; i < 3; ++i) rowLayout->addWidget(binding.spins[i]);
        motionForm->addRow(tr("Direction Max"), row);
    }
    m_startColorButton = new QPushButton(motionGroup);
    m_startColorButton->setObjectName(QStringLiteral("materialColorButton"));
    m_startColorButton->setMinimumHeight(26);
    connect(m_startColorButton, &QPushButton::clicked, this, [this]() {
        if (m_selectedEmitter < 0) return;
        const QColor picked = QColorDialog::getColor(m_startColor, this, tr("Start Color"),
                                                     QColorDialog::ShowAlphaChannel);
        if (!picked.isValid()) return;
        m_suppressViewModelRefresh = true;
        const bool changed = m_viewModel.setEmitterColor(
            m_selectedEmitter, String("start_color"),
            static_cast<Float>(picked.redF()), static_cast<Float>(picked.greenF()),
            static_cast<Float>(picked.blueF()), static_cast<Float>(picked.alphaF()));
        m_suppressViewModelRefresh = false;
        if (changed) {
            refreshEmitterForm();
        }
    });
    motionForm->addRow(tr("Start Color"), m_startColorButton);
    {
        const VectorBinding binding = bindVector(QStringLiteral("gravity"), 0.0, motionGroup);
        auto* row = new QWidget(motionGroup);
        auto* rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(0, 0, 0, 0);
        rowLayout->setSpacing(4);
        for (int i = 0; i < 3; ++i) rowLayout->addWidget(binding.spins[i]);
        motionForm->addRow(tr("Gravity"), row);
    }
    motionForm->addRow(tr("Drag"), bindNumber(QStringLiteral("drag"), 0.0, 100.0, 3, 0.0, motionGroup));
    motionForm->addRow(tr("Restitution"), bindNumber(QStringLiteral("restitution"), 0.0, 1.0, 3, 0.5, motionGroup));
    motionForm->addRow(QString(), bindBool(QStringLiteral("collision_enabled"), false, tr("Collision Enabled"), motionGroup));
    motionForm->addRow(tr("Collision Plane Y"), bindNumber(QStringLiteral("collision_plane_y"), -10000.0, 10000.0, 3, 0.0, motionGroup));
    motionForm->addRow(tr("Sorting Layer"), bindInt(QStringLiteral("sorting_layer"), -1000, 1000, 0, motionGroup));
    motionForm->addRow(tr("Order In Layer"), bindInt(QStringLiteral("order_in_layer"), -1000, 1000, 0, motionGroup));
    layout->addWidget(motionGroup);

    auto* burstGroup = new QGroupBox(tr("Bursts"), content);
    burstGroup->setObjectName(QStringLiteral("assetEditorSection"));
    auto* burstLayout = new QVBoxLayout(burstGroup);
    m_burstTable = new QTableWidget(0, 3, burstGroup);
    m_burstTable->setObjectName(QStringLiteral("particleBurstTable"));
    m_burstTable->setHorizontalHeaderLabels({tr("Time"), tr("Count"), tr("Probability")});
    m_burstTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_burstTable->verticalHeader()->setVisible(false);
    m_burstTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_burstTable->setMinimumHeight(96);
    m_burstTable->setMaximumHeight(160);
    connect(m_burstTable, &QTableWidget::itemChanged, this, [this](QTableWidgetItem*) {
        if (m_syncing) return;
        syncBurstsFromTable();
    });
    burstLayout->addWidget(m_burstTable);
    auto* burstButtons = new QHBoxLayout();
    auto* addBurstButton = new QPushButton(tr("+ Burst"), burstGroup);
    connect(addBurstButton, &QPushButton::clicked, this, &ParticleEffectEditor::addBurst);
    auto* removeBurstButton = new QPushButton(tr("- Burst"), burstGroup);
    connect(removeBurstButton, &QPushButton::clicked, this, &ParticleEffectEditor::removeBurst);
    burstButtons->addWidget(addBurstButton);
    burstButtons->addWidget(removeBurstButton);
    burstLayout->addLayout(burstButtons);
    layout->addWidget(burstGroup);

    auto* curveGroup = new QGroupBox(tr("Size Over Life"), content);
    curveGroup->setObjectName(QStringLiteral("assetEditorSection"));
    auto* curveLayout = new QVBoxLayout(curveGroup);
    auto* curveHint = new QLabel(tr("Left click: add key  ·  Drag: move  ·  Right click: delete key"), curveGroup);
    curveHint->setObjectName(QStringLiteral("assetEditorHint"));
    curveLayout->addWidget(curveHint);
    m_curve = new ParticleCurveWidget(curveGroup);
    m_curve->onChanged = [this]() { pushCurveToViewModel(); };
    curveLayout->addWidget(m_curve);
    layout->addWidget(curveGroup);

    auto* gradientGroup = new QGroupBox(tr("Color Over Life"), content);
    gradientGroup->setObjectName(QStringLiteral("assetEditorSection"));
    auto* gradientLayout = new QVBoxLayout(gradientGroup);
    m_gradientHint = new QLabel(tr("Click bar: add key  ·  Drag marker: change time  ·  Right click: delete"), gradientGroup);
    m_gradientHint->setObjectName(QStringLiteral("assetEditorHint"));
    gradientLayout->addWidget(m_gradientHint);
    m_gradient = new ParticleGradientWidget(gradientGroup);
    m_gradient->onSelectionChanged = [this](int index) {
        m_selectedGradientKey = index;
        updateGradientKeyControls();
    };
    m_gradient->onChanged = [this]() {
        m_selectedGradientKey = m_gradient->selected;
        pushGradientToViewModel();
        updateGradientKeyControls();
    };
    gradientLayout->addWidget(m_gradient);
    auto* gradientKeyRow = new QHBoxLayout();
    m_gradientColorButton = new QPushButton(tr("Color"), gradientGroup);
    connect(m_gradientColorButton, &QPushButton::clicked, this, [this]() {
        if (m_selectedGradientKey < 0 || m_selectedGradientKey >= m_gradient->keys.size()) return;
        const QColor picked = QColorDialog::getColor(m_gradient->keys[m_selectedGradientKey].color,
                                                     this, tr("Gradient Key Color"),
                                                     QColorDialog::ShowAlphaChannel);
        if (!picked.isValid()) return;
        m_gradient->keys[m_selectedGradientKey].color = picked;
        m_gradient->update();
        pushGradientToViewModel();
        updateGradientKeyControls();
    });
    m_gradientTimeSpin = new QDoubleSpinBox(gradientGroup);
    m_gradientTimeSpin->setRange(0.0, 1.0);
    m_gradientTimeSpin->setSingleStep(0.01);
    m_gradientTimeSpin->setDecimals(3);
    m_gradientTimeSpin->setPrefix(tr("Time "));
    connect(m_gradientTimeSpin, &QDoubleSpinBox::valueChanged, this, [this](double value) {
        if (m_syncing || m_selectedGradientKey < 0 || m_selectedGradientKey >= m_gradient->keys.size()) return;
        const double lower = m_selectedGradientKey > 0 ? m_gradient->keys[m_selectedGradientKey - 1].time : 0.0;
        const double upper = m_selectedGradientKey + 1 < m_gradient->keys.size()
            ? m_gradient->keys[m_selectedGradientKey + 1].time : 1.0;
        m_gradient->keys[m_selectedGradientKey].time = qBound(lower, value, upper);
        m_gradient->update();
        pushGradientToViewModel();
    });
    m_gradientRemoveButton = new QPushButton(tr("Remove Key"), gradientGroup);
    connect(m_gradientRemoveButton, &QPushButton::clicked, this, [this]() {
        if (m_selectedGradientKey < 0 || m_selectedGradientKey >= m_gradient->keys.size()) return;
        m_gradient->keys.removeAt(m_selectedGradientKey);
        m_gradient->selected = -1;
        m_selectedGradientKey = -1;
        m_gradient->update();
        pushGradientToViewModel();
        updateGradientKeyControls();
    });
    gradientKeyRow->addWidget(m_gradientColorButton);
    gradientKeyRow->addWidget(m_gradientTimeSpin);
    gradientKeyRow->addWidget(m_gradientRemoveButton);
    gradientLayout->addLayout(gradientKeyRow);
    layout->addWidget(gradientGroup);

    auto* refGroup = new QGroupBox(tr("References"), content);
    refGroup->setObjectName(QStringLiteral("assetEditorSection"));
    auto* refForm = new QFormLayout(refGroup);
    refForm->setHorizontalSpacing(8);
    refForm->setVerticalSpacing(4);
    auto addRefRow = [&](const QString& path, const QStringList& extensions, const QString& label) {
        auto* combo = new QComboBox(refGroup);
        RefBinding binding;
        binding.combo = combo;
        binding.path = path;
        binding.extensions = extensions;
        m_refBindings.push_back(binding);
        connect(combo, &QComboBox::currentIndexChanged, this, [this, path](int index) {
            if (m_syncing || m_selectedEmitter < 0 || index < 0) return;
            for (const RefBinding& binding : m_refBindings) {
                if (binding.path != path || !binding.combo) continue;
                const int selected = binding.combo->currentIndex();
                if (selected < 0) return;
                const UInt64 assetId = static_cast<UInt64>(
                    binding.combo->itemData(selected, Qt::UserRole).toULongLong());
                m_suppressViewModelRefresh = true;
                m_viewModel.setEmitterRef(m_selectedEmitter, ToDodoeString(path), assetId);
                m_suppressViewModelRefresh = false;
                return;
            }
        });
        refForm->addRow(label, combo);
    };
    addRefRow(QStringLiteral("sprite"), SplitSuffixes("png,jpg,jpeg,bmp,gif,tga,webp"), tr("Sprite"));
    addRefRow(QStringLiteral("mesh"), SplitSuffixes("obj,fbx,gltf,glb"), tr("Mesh"));
    addRefRow(QStringLiteral("material"), SplitSuffixes("domat"), tr("Material"));
    layout->addWidget(refGroup);
    layout->addStretch();

    scroll->setWidget(content);
    splitter->addWidget(scroll);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 3);
    splitter->setSizes({200, 620});
    root->addWidget(splitter, 1);

    m_viewModelSubscription = ScopedConnection(m_viewModel.changed,
        m_viewModel.changed.connect([this]() {
            if (m_suppressViewModelRefresh) {
                return;
            }
            scheduleRefresh();
        }));

    const bool loaded = m_viewModel.load();
    populateEmitterList();
    setSelectedEmitter(m_viewModel.emitterCount() > 0 ? 0 : -1);
    if (!loaded) {
        if (m_statusLabel) {
            m_statusLabel->setText(m_viewModel.lastError().empty()
                ? tr("Load failed")
                : ToQString(m_viewModel.lastError()));
        }
    }
}

void ParticleEffectEditor::scheduleRefresh()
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

void ParticleEffectEditor::refreshFromViewModel()
{
    const int count = m_viewModel.emitterCount();
    if (count == 0) {
        m_selectedEmitter = -1;
    } else if (m_selectedEmitter < 0 || m_selectedEmitter >= count) {
        m_selectedEmitter = std::clamp(m_selectedEmitter, 0, count - 1);
    }
    populateEmitterList();
    refreshEmitterViews();
}

void ParticleEffectEditor::refreshEmitterViews()
{
    refreshEmitterForm();
    refreshBurstTable();
    refreshCurveFromEmitter();
    refreshGradientFromEmitter();
    refreshRefCombos();
    updateGradientKeyControls();
}

void ParticleEffectEditor::populateEmitterList()
{
    if (!m_emitterList) return;
    const QSignalBlocker blocker(m_emitterList);
    m_emitterList->clear();
    for (int i = 0; i < m_viewModel.emitterCount(); ++i) {
        const QString raw = ToQString(m_viewModel.emitterName(i));
        m_emitterList->addItem(raw.isEmpty() ? tr("Emitter %1").arg(i) : raw);
    }
    if (m_selectedEmitter >= 0 && m_selectedEmitter < m_emitterList->count()) {
        m_emitterList->setCurrentRow(m_selectedEmitter);
    }
}

void ParticleEffectEditor::setSelectedEmitter(int index)
{
    const int count = m_viewModel.emitterCount();
    if (index < -1 || index >= count) {
        index = count > 0 ? std::clamp(index, 0, count - 1) : -1;
    }
    m_selectedEmitter = index;
    populateEmitterList();
    refreshEmitterViews();
}

QDoubleSpinBox* ParticleEffectEditor::bindNumber(const QString& path, double minValue,
                                                 double maxValue, int decimals, double fallback,
                                                 QWidget* parent)
{
    auto* spin = new QDoubleSpinBox(parent);
    spin->setRange(minValue, maxValue);
    spin->setDecimals(decimals);
    spin->setSingleStep(decimals > 0 ? 0.05 : 1.0);
    connect(spin, &QDoubleSpinBox::valueChanged, this, [this, path](double value) {
        if (m_syncing || m_selectedEmitter < 0) return;
        m_suppressViewModelRefresh = true;
        m_viewModel.setEmitterNumber(m_selectedEmitter, ToDodoeString(path),
                                     static_cast<Float>(value));
        m_suppressViewModelRefresh = false;
    });
    m_numberBindings.push_back({spin, path, fallback});
    return spin;
}

QSpinBox* ParticleEffectEditor::bindInt(const QString& path, int minValue, int maxValue,
                                        int fallback, QWidget* parent)
{
    auto* spin = new QSpinBox(parent);
    spin->setRange(minValue, maxValue);
    connect(spin, &QSpinBox::valueChanged, this, [this, path](int value) {
        if (m_syncing || m_selectedEmitter < 0) return;
        m_suppressViewModelRefresh = true;
        m_viewModel.setEmitterInt(m_selectedEmitter, ToDodoeString(path), value);
        m_suppressViewModelRefresh = false;
    });
    m_intBindings.push_back({spin, path, fallback});
    return spin;
}

QCheckBox* ParticleEffectEditor::bindBool(const QString& path, bool fallback, const QString& label,
                                          QWidget* parent)
{
    auto* check = new QCheckBox(label, parent);
    connect(check, &QCheckBox::toggled, this, [this, path](bool checked) {
        if (m_syncing || m_selectedEmitter < 0) return;
        m_suppressViewModelRefresh = true;
        m_viewModel.setEmitterBool(m_selectedEmitter, ToDodoeString(path), checked);
        m_suppressViewModelRefresh = false;
    });
    m_boolBindings.push_back({check, path, fallback});
    return check;
}

QComboBox* ParticleEffectEditor::bindCombo(const QString& path, const QStringList& options,
                                           int fallback, QWidget* parent)
{
    auto* combo = new QComboBox(parent);
    combo->addItems(options);
    connect(combo, &QComboBox::currentIndexChanged, this, [this, path](int index) {
        if (m_syncing || index < 0 || m_selectedEmitter < 0) return;
        m_suppressViewModelRefresh = true;
        m_viewModel.setEmitterInt(m_selectedEmitter, ToDodoeString(path), index);
        m_suppressViewModelRefresh = false;
    });
    m_comboBindings.push_back({combo, path, fallback});
    return combo;
}

ParticleEffectEditor::VectorBinding ParticleEffectEditor::bindVector(const QString& path,
                                                                      double,
                                                                      QWidget* parent)
{
    VectorBinding binding;
    binding.path = path;
    for (int i = 0; i < 3; ++i) {
        auto* spin = new QDoubleSpinBox(parent);
        spin->setRange(-100000.0, 100000.0);
        spin->setDecimals(3);
        spin->setSingleStep(0.05);
        connect(spin, &QDoubleSpinBox::valueChanged, this, [this, path](double) {
            if (m_syncing || m_selectedEmitter < 0) return;
            for (const VectorBinding& vector : m_vectorBindings) {
                if (vector.path != path) continue;
                m_suppressViewModelRefresh = true;
                m_viewModel.setEmitterNumberArray(
                    m_selectedEmitter, ToDodoeString(path),
                    static_cast<Float>(vector.spins[0]->value()),
                    static_cast<Float>(vector.spins[1]->value()),
                    static_cast<Float>(vector.spins[2]->value()));
                m_suppressViewModelRefresh = false;
                return;
            }
        });
        binding.spins[i] = spin;
    }
    m_vectorBindings.push_back(binding);
    return binding;
}

void ParticleEffectEditor::refreshEmitterForm()
{
    const bool hasEmitter = m_selectedEmitter >= 0;
    m_syncing = true;
    {
        const QSignalBlocker nameBlocker(m_nameEdit);
        if (m_nameEdit) {
            m_nameEdit->setText(hasEmitter
                ? ToQString(m_viewModel.emitterName(m_selectedEmitter)) : QString());
            m_nameEdit->setEnabled(hasEmitter);
        }
    }
    for (NumberBinding& binding : m_numberBindings) {
        const double value = hasEmitter
            ? static_cast<double>(m_viewModel.emitterNumber(
                  m_selectedEmitter, ToDodoeString(binding.path),
                  static_cast<Float>(binding.fallback)))
            : binding.fallback;
        binding.spin->setValue(value);
    }
    for (IntBinding& binding : m_intBindings) {
        binding.spin->setValue(hasEmitter
            ? m_viewModel.emitterInt(m_selectedEmitter, ToDodoeString(binding.path), binding.fallback)
            : binding.fallback);
    }
    for (BoolBinding& binding : m_boolBindings) {
        binding.check->setChecked(hasEmitter
            ? m_viewModel.emitterBool(m_selectedEmitter, ToDodoeString(binding.path), binding.fallback)
            : binding.fallback);
    }
    for (ComboBinding& binding : m_comboBindings) {
        const int value = hasEmitter
            ? m_viewModel.emitterInt(m_selectedEmitter, ToDodoeString(binding.path), binding.fallback)
            : binding.fallback;
        binding.combo->setCurrentIndex(qBound(0, value, binding.combo->count() - 1));
    }
    for (VectorBinding& binding : m_vectorBindings) {
        Float values[3] = {0.0f, 0.0f, 0.0f};
        if (hasEmitter) {
            m_viewModel.emitterNumberArray(m_selectedEmitter, ToDodoeString(binding.path), values);
        }
        for (int i = 0; i < 3; ++i) {
            binding.spins[i]->setValue(static_cast<double>(values[i]));
        }
    }
    Float color[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    if (hasEmitter) {
        m_viewModel.emitterColor(m_selectedEmitter, String("start_color"), color);
    }
    m_startColor = QColor::fromRgbF(qBound(0.0, static_cast<double>(color[0]), 1.0),
                                    qBound(0.0, static_cast<double>(color[1]), 1.0),
                                    qBound(0.0, static_cast<double>(color[2]), 1.0),
                                    qBound(0.0, static_cast<double>(color[3]), 1.0));
    if (m_startColorButton) {
        m_startColorButton->setEnabled(hasEmitter);
        const QString style = QStringLiteral(
            "background-color: rgba(%1, %2, %3, %4); border: 1px solid #44475a; border-radius: 5px;")
            .arg(m_startColor.red()).arg(m_startColor.green()).arg(m_startColor.blue())
            .arg(QString::number(m_startColor.alphaF(), 'f', 2));
        m_startColorButton->setStyleSheet(style + (m_startColor.lightnessF() > 0.5
            ? QStringLiteral(" color: #191a21;") : QStringLiteral(" color: #f8f8f2;")));
        m_startColorButton->setText(tr("RGBA %1, %2, %3, %4")
            .arg(QString::number(m_startColor.redF(), 'f', 2))
            .arg(QString::number(m_startColor.greenF(), 'f', 2))
            .arg(QString::number(m_startColor.blueF(), 'f', 2))
            .arg(QString::number(m_startColor.alphaF(), 'f', 2)));
    }
    m_syncing = false;
}

void ParticleEffectEditor::refreshBurstTable()
{
    if (!m_burstTable) return;
    const QSignalBlocker blocker(m_burstTable);
    m_syncing = true;
    m_burstTable->setRowCount(0);
    if (m_selectedEmitter >= 0) {
        const DynamicArray<ParticleBurstModel> bursts = m_viewModel.bursts(m_selectedEmitter);
        m_burstTable->setRowCount(static_cast<int>(bursts.size()));
        for (int i = 0; i < static_cast<int>(bursts.size()); ++i) {
            m_burstTable->setItem(i, 0, new QTableWidgetItem(
                QString::number(static_cast<double>(bursts[static_cast<Size_t>(i)].time))));
            m_burstTable->setItem(i, 1, new QTableWidgetItem(
                QString::number(bursts[static_cast<Size_t>(i)].count)));
            m_burstTable->setItem(i, 2, new QTableWidgetItem(
                QString::number(static_cast<double>(bursts[static_cast<Size_t>(i)].probability))));
        }
    }
    m_syncing = false;
}

void ParticleEffectEditor::syncBurstsFromTable()
{
    if (m_selectedEmitter < 0 || !m_burstTable) return;
    DynamicArray<ParticleBurstModel> bursts;
    for (int i = 0; i < m_burstTable->rowCount(); ++i) {
        ParticleBurstModel burst;
        burst.time = m_burstTable->item(i, 0)
            ? static_cast<Float>(m_burstTable->item(i, 0)->text().toDouble()) : 0.0f;
        burst.count = m_burstTable->item(i, 1) ? m_burstTable->item(i, 1)->text().toInt() : 1;
        burst.probability = m_burstTable->item(i, 2)
            ? static_cast<Float>(m_burstTable->item(i, 2)->text().toDouble()) : 1.0f;
        bursts.push_back(burst);
    }
    m_suppressViewModelRefresh = true;
    m_viewModel.setBursts(m_selectedEmitter, std::move(bursts));
    m_suppressViewModelRefresh = false;
}

void ParticleEffectEditor::addBurst()
{
    if (m_selectedEmitter < 0) return;
    m_suppressViewModelRefresh = true;
    const bool changed = m_viewModel.addBurst(m_selectedEmitter);
    m_suppressViewModelRefresh = false;
    if (changed) {
        refreshBurstTable();
    }
}

void ParticleEffectEditor::removeBurst()
{
    if (!m_burstTable || m_selectedEmitter < 0) return;
    const int row = m_burstTable->currentRow();
    if (row < 0) return;
    m_suppressViewModelRefresh = true;
    const bool changed = m_viewModel.removeBurst(m_selectedEmitter, row);
    m_suppressViewModelRefresh = false;
    if (changed) {
        refreshBurstTable();
    }
}

void ParticleEffectEditor::refreshCurveFromEmitter()
{
    if (!m_curve) return;
    m_curve->keys.clear();
    if (m_selectedEmitter >= 0) {
        const DynamicArray<ParticleCurveKey> keys = m_viewModel.sizeOverLife(m_selectedEmitter);
        for (const ParticleCurveKey& key : keys) {
            ParticleCurveWidget::Key entry;
            entry.time = static_cast<double>(key.time);
            entry.value = static_cast<double>(key.value);
            m_curve->keys.push_back(entry);
        }
    }
    m_curve->update();
}

void ParticleEffectEditor::pushCurveToViewModel()
{
    if (m_selectedEmitter < 0 || !m_curve) return;
    DynamicArray<ParticleCurveKey> keys;
    keys.reserve(static_cast<Size_t>(m_curve->keys.size()));
    for (const ParticleCurveWidget::Key& key : m_curve->keys) {
        ParticleCurveKey entry;
        entry.time = static_cast<Float>(key.time);
        entry.value = static_cast<Float>(key.value);
        keys.push_back(entry);
    }
    m_suppressViewModelRefresh = true;
    m_viewModel.setSizeOverLife(m_selectedEmitter, std::move(keys));
    m_suppressViewModelRefresh = false;
}

void ParticleEffectEditor::refreshGradientFromEmitter()
{
    if (!m_gradient) return;
    m_gradient->keys.clear();
    m_gradient->selected = -1;
    m_selectedGradientKey = -1;
    if (m_selectedEmitter >= 0) {
        const DynamicArray<ParticleGradientKey> keys = m_viewModel.colorOverLife(m_selectedEmitter);
        for (const ParticleGradientKey& key : keys) {
            ParticleGradientWidget::Key entry;
            entry.time = static_cast<double>(key.time);
            entry.color = QColor::fromRgbF(
                qBound(0.0, static_cast<double>(key.r), 1.0),
                qBound(0.0, static_cast<double>(key.g), 1.0),
                qBound(0.0, static_cast<double>(key.b), 1.0),
                qBound(0.0, static_cast<double>(key.a), 1.0));
            m_gradient->keys.push_back(entry);
        }
    }
    m_gradient->update();
}

void ParticleEffectEditor::pushGradientToViewModel()
{
    if (m_selectedEmitter < 0 || !m_gradient) return;
    DynamicArray<ParticleGradientKey> keys;
    keys.reserve(static_cast<Size_t>(m_gradient->keys.size()));
    for (const ParticleGradientWidget::Key& key : m_gradient->keys) {
        ParticleGradientKey entry;
        entry.time = static_cast<Float>(key.time);
        entry.r = static_cast<Float>(key.color.redF());
        entry.g = static_cast<Float>(key.color.greenF());
        entry.b = static_cast<Float>(key.color.blueF());
        entry.a = static_cast<Float>(key.color.alphaF());
        keys.push_back(entry);
    }
    m_suppressViewModelRefresh = true;
    m_viewModel.setColorOverLife(m_selectedEmitter, std::move(keys));
    m_suppressViewModelRefresh = false;
}

void ParticleEffectEditor::updateGradientKeyControls()
{
    const bool hasKey = m_selectedGradientKey >= 0 && m_gradient
        && m_selectedGradientKey < m_gradient->keys.size();
    if (m_gradientColorButton) m_gradientColorButton->setEnabled(hasKey);
    if (m_gradientTimeSpin) m_gradientTimeSpin->setEnabled(hasKey);
    if (m_gradientRemoveButton) m_gradientRemoveButton->setEnabled(hasKey);
    if (m_gradientHint) {
        m_gradientHint->setText(hasKey
            ? tr("Key %1 of %2").arg(m_selectedGradientKey + 1).arg(m_gradient->keys.size())
            : tr("Click bar: add key  ·  Drag marker: change time  ·  Right click: delete"));
    }
    if (!hasKey) return;
    m_syncing = true;
    const QSignalBlocker blocker(m_gradientTimeSpin);
    if (m_gradientTimeSpin) m_gradientTimeSpin->setValue(m_gradient->keys[m_selectedGradientKey].time);
    if (m_gradientColorButton) {
        const QColor& color = m_gradient->keys[m_selectedGradientKey].color;
        m_gradientColorButton->setText(tr("Color  (%1, %2, %3, %4)")
            .arg(QString::number(color.redF(), 'f', 2))
            .arg(QString::number(color.greenF(), 'f', 2))
            .arg(QString::number(color.blueF(), 'f', 2))
            .arg(QString::number(color.alphaF(), 'f', 2)));
    }
    m_syncing = false;
}

void ParticleEffectEditor::refreshRefCombos()
{
    DynamicArray<AssetBrowserEntry> entries;
    m_context.assets().listAssets(entries);
    const bool hasEmitter = m_selectedEmitter >= 0;
    for (RefBinding& binding : m_refBindings) {
        if (!binding.combo) continue;
        const QSignalBlocker blocker(binding.combo);
        binding.combo->setEnabled(hasEmitter);
        binding.combo->clear();
        binding.combo->addItem(tr("None"), QVariant::fromValue<qulonglong>(0));
        const UInt64 currentId = hasEmitter
            ? m_viewModel.emitterRefAssetId(m_selectedEmitter, ToDodoeString(binding.path)) : 0;
        bool found = currentId == 0;
        for (const AssetBrowserEntry& entry : entries) {
            QString suffix = ToQString(entry.extension);
            if (suffix.isEmpty()) suffix = QFileInfo(ToQString(entry.path)).suffix();
            suffix.remove(QLatin1Char('.'));
            if (!binding.extensions.contains(suffix.toLower())) continue;
            binding.combo->addItem(ToQString(entry.path),
                                   QVariant::fromValue<qulonglong>(static_cast<qulonglong>(entry.uuid)));
            if (static_cast<quint64>(entry.uuid) == static_cast<quint64>(currentId)) {
                binding.combo->setCurrentIndex(binding.combo->count() - 1);
                found = true;
            }
        }
        if (!found) {
            binding.combo->addItem(tr("Missing (%1)").arg(static_cast<qulonglong>(currentId)),
                                   QVariant::fromValue<qulonglong>(static_cast<qulonglong>(currentId)));
            binding.combo->setCurrentIndex(binding.combo->count() - 1);
        }
    }
}

void ParticleEffectEditor::addEmitter()
{
    m_suppressViewModelRefresh = true;
    const int index = m_viewModel.addEmitter();
    m_suppressViewModelRefresh = false;
    if (index < 0) return;
    m_selectedEmitter = index;
    populateEmitterList();
    refreshEmitterViews();
}

void ParticleEffectEditor::duplicateEmitter()
{
    if (m_selectedEmitter < 0) return;
    m_suppressViewModelRefresh = true;
    const int index = m_viewModel.duplicateEmitter(m_selectedEmitter);
    m_suppressViewModelRefresh = false;
    if (index < 0) return;
    m_selectedEmitter = index;
    populateEmitterList();
    refreshEmitterViews();
}

void ParticleEffectEditor::removeEmitter()
{
    if (m_selectedEmitter < 0) return;
    const int removed = m_selectedEmitter;
    m_suppressViewModelRefresh = true;
    const bool changed = m_viewModel.removeEmitter(removed);
    m_suppressViewModelRefresh = false;
    if (!changed) return;
    const int count = m_viewModel.emitterCount();
    m_selectedEmitter = count == 0 ? -1 : qMin(removed, count - 1);
    populateEmitterList();
    refreshEmitterViews();
}

} // namespace cakery
