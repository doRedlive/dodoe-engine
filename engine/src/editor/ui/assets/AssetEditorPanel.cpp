// do@Redlive

#include "dopch.h"

#include "AssetEditorPanel.h"
#include "presentation/assets/MaterialViewModel.h"
#include "presentation/assets/Anim2DClipViewModel.h"
#include "presentation/assets/AnimatorControllerViewModel.h"
#include "presentation/assets/ParticleEffectViewModel.h"
#include "ui/shell/FramelessChrome.h"
#include "ui/common/QtStringInterop.h"

#include <QColor>
#include <QGroupBox>
#include <QFormLayout>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QComboBox>
#include <QMessageBox>
#include <QSignalBlocker>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>

namespace cakery {

AssetEditorPanel::AssetEditorPanel(Scope<AssetEditorViewModel> viewModel, QWidget* parent)
    : QWidget(parent), m_viewModel(std::move(viewModel))
{
    setObjectName(QStringLiteral("assetEditorPanel"));
    if (m_viewModel) {
        m_changeSubscription = ScopedConnection(m_viewModel->changed,
            m_viewModel->changed.connect([this]() { emit propertiesChanged(); }));
        m_dirtySubscription = ScopedConnection(m_viewModel->dirtyChanged,
            m_viewModel->dirtyChanged.connect([this](bool dirty) { emit dirtyChanged(dirty); }));
        m_savedSubscription = ScopedConnection(m_viewModel->saved,
            m_viewModel->saved.connect([this]() { emit saved(); }));
    }
}

QString AssetEditorPanel::assetPath() const
{
    return m_viewModel ? ToQString(m_viewModel->assetPath()) : QString();
}

bool AssetEditorPanel::isDirty() const
{
    return m_viewModel != nullptr && m_viewModel->isDirty();
}

bool AssetEditorPanel::save()
{
    return m_viewModel != nullptr && m_viewModel->save();
}

void AssetEditorPanel::ensureEditor()
{
    if (m_editorReady) return;
    m_editorReady = true;
    buildEditor();
}

void AssetEditorPanel::showEvent(QShowEvent* event)
{
    ensureEditor();
    QWidget::showEvent(event);
}

QWidget* AssetEditorPanel::createInspector(QWidget* parent)
{
    auto* box = new QGroupBox(tr("Properties"), parent);
    ++m_inspectorCount;
    connect(box, &QObject::destroyed, this, [this]() {
        if (--m_inspectorCount == 0) emit lastInspectorClosed();
    });
    auto* form = new QFormLayout(box);
    form->setRowWrapPolicy(QFormLayout::WrapLongRows);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    auto* saveButton = new QPushButton(tr("Save Asset"), box);
    auto* openButton = new QPushButton(tr("Open Editor"), box);
    auto* actions = new QHBoxLayout();
    actions->addWidget(openButton);
    actions->addWidget(saveButton);
    form->addRow(actions);
    saveButton->setEnabled(isDirty());
    connect(this, &AssetEditorPanel::dirtyChanged, saveButton, &QWidget::setEnabled);
    connect(openButton, &QPushButton::clicked, this, &AssetEditorPanel::openRequested);
    connect(saveButton, &QPushButton::clicked, this, [this, box]() {
        if (!save()) QMessageBox::warning(box, tr("Save Asset"), ToQString(m_viewModel->lastError()));
    });
    if (!m_viewModel->isLoaded()) {
        auto* message = new QLabel(ToQString(m_viewModel->lastError()), box);
        message->setWordWrap(true);
        form->addRow(message);
        return box;
    }
    // Both surfaces edit the same model. Block feedback when the other view changes.
    const auto number = [this, form, box](const QString& label, double low, double high,
                                          auto read, auto write) {
        auto* spin = new QDoubleSpinBox(box);
        spin->setRange(low, high);
        spin->setDecimals(3);
        spin->setSingleStep(high == 1.0 ? 0.01 : 1.0);
        spin->setKeyboardTracking(false);
        spin->setValue(read());
        connect(spin, &QDoubleSpinBox::valueChanged, this, [write](double v) { write(static_cast<Float>(v)); });
        connect(this, &AssetEditorPanel::propertiesChanged, spin, [spin, read]() {
            QSignalBlocker block(spin);
            spin->setValue(read());
        });
        form->addRow(label, spin);
    };
    if (auto* model = dynamic_cast<MaterialViewModel*>(viewModel())) {
        const auto color = [this, form, box, model](const QString& label, bool base) {
            auto* swatch = new QPushButton(box);
            const auto read = [model, base]() {
                const auto* rgba = base ? model->snapshot().baseColor : model->snapshot().emissive;
                return QColor::fromRgbF(qBound(0.f, rgba[0], 1.f), qBound(0.f, rgba[1], 1.f),
                    qBound(0.f, rgba[2], 1.f), base ? qBound(0.f, rgba[3], 1.f) : 1.f);
            };
            const auto sync = [swatch, read]() {
                const QColor c = read();
                swatch->setText(c.name().toUpper());
                swatch->setStyleSheet(QStringLiteral("background:%1; color:%2;").arg(c.name(),
                    c.lightness() > 135 ? QStringLiteral("#171924") : QStringLiteral("#ffffff")));
            };
            sync();
            connect(this, &AssetEditorPanel::propertiesChanged, swatch, sync);
            connect(swatch, &QPushButton::clicked, this, [=]() {
                selectEditorColor(read(), swatch, label, [model, base](const QColor& c) {
                    if (base) model->setBaseColor(c.redF(), c.greenF(), c.blueF(), c.alphaF());
                    else model->setEmissive(c.redF(), c.greenF(), c.blueF());
                }, base);
            });
            form->addRow(label, swatch);
        };
        color(tr("Base Color"), true);
        color(tr("Emissive"), false);
        number(tr("Metallic"), 0, 1, [model]() { return model->snapshot().metallic; },
               [model](Float v) { model->setMetallic(v); });
        number(tr("Roughness"), 0, 1, [model]() { return model->snapshot().roughness; },
               [model](Float v) { model->setRoughness(v); });
    } else if (auto* model = dynamic_cast<Anim2DClipViewModel*>(viewModel())) {
        auto* loop = new QCheckBox(tr("Loop"), box);
        loop->setChecked(model->loop());
        connect(loop, &QCheckBox::toggled, this, [model](bool on) { model->setLoop(on); });
        connect(this, &AssetEditorPanel::propertiesChanged, loop, [loop, model]() {
            QSignalBlocker block(loop);
            loop->setChecked(model->loop());
        });
        form->addRow(loop);
        number(tr("Frame (ms)"), 1, 60000, [model]() { return model->frameMs(); },
               [model](Float v) { model->setFrameMs(v); });
    } else if (auto* model = dynamic_cast<AnimatorControllerViewModel*>(viewModel())) {
        auto* state = new QComboBox(box);
        const auto sync = [state, model]() {
            QSignalBlocker block(state);
            state->clear();
            for (const auto& item : model->states()) state->addItem(ToQString(item.name));
            state->setCurrentIndex(model->defaultState());
            state->setEnabled(state->count() > 0);
        };
        sync();
        connect(this, &AssetEditorPanel::propertiesChanged, state, sync);
        connect(state, &QComboBox::activated, this, [model](int i) { model->setDefaultState(i); });
        form->addRow(tr("Default state"), state);
    } else if (auto* model = dynamic_cast<ParticleEffectViewModel*>(viewModel())) {
        auto* emitter = new QComboBox(box);
        auto* rate = new QDoubleSpinBox(box);
        rate->setRange(0, 100000);
        rate->setDecimals(3);
        rate->setKeyboardTracking(false);
        const auto sync = [model, emitter, rate]() {
            QSignalBlocker block(emitter), blockRate(rate);
            const int previous = emitter->currentIndex();
            emitter->clear();
            for (int i = 0; i < model->emitterCount(); ++i) emitter->addItem(ToQString(model->emitterName(i)));
            const int i = qMin(qMax(0, previous), emitter->count() - 1);
            emitter->setCurrentIndex(i);
            rate->setEnabled(i >= 0);
            rate->setValue(i >= 0 ? model->emitterNumber(i, "emission_rate", 10.f) : 0.f);
        };
        sync();
        connect(this, &AssetEditorPanel::propertiesChanged, rate, sync);
        connect(emitter, &QComboBox::activated, rate, sync);
        connect(rate, &QDoubleSpinBox::valueChanged, this, [model, emitter](double v) {
            if (emitter->currentIndex() >= 0)
                model->setEmitterNumber(emitter->currentIndex(), "emission_rate", static_cast<Float>(v));
        });
        form->addRow(tr("Emitter"), emitter);
        form->addRow(tr("Emission rate"), rate);
    }
    return box;
}

QLabel* AssetEditorPanel::createHeaderTitle(QHBoxLayout* header)
{
    auto* title = new QLabel(QFileInfo(assetPath()).fileName(), this);
    title->setObjectName(QStringLiteral("assetEditorTitle"));
    if (header != nullptr) {
        header->addWidget(title);
    }
    return title;
}

QLabel* AssetEditorPanel::createHeaderStatus(const QString& placeholder, QHBoxLayout* header)
{
    auto* status = new QLabel(placeholder, this);
    status->setObjectName(QStringLiteral("assetEditorHint"));
    m_headerStatusLabel = status;
    if (header != nullptr) {
        header->addWidget(status, 1);
    }
    return status;
}

QPushButton* AssetEditorPanel::createHeaderSaveButton(QHBoxLayout* header)
{
    auto* saveButton = new QPushButton(tr("Save"), this);
    saveButton->setObjectName(QStringLiteral("projectPrimaryButton"));
    connect(saveButton, &QPushButton::clicked, this, [this]() {
        if (!save()) {
            const QString error = m_viewModel != nullptr
                ? ToQString(m_viewModel->lastError()) : QString();
            setHeaderStatus(error.isEmpty() ? tr("Save failed") : error);
            return;
        }
        setHeaderStatus(tr("Saved"));
    });
    if (header != nullptr) {
        header->addWidget(saveButton);
    }
    return saveButton;
}

void AssetEditorPanel::setHeaderStatus(const QString& text)
{
    if (m_headerStatusLabel != nullptr) {
        m_headerStatusLabel->setText(text);
    }
}

} // namespace cakery
