// do@Redlive

#include "dopch.h"

#include "MaterialEditor.h"

#include "presentation/assets/MaterialViewModel.h"
#include "ui/common/EditorWorkspaceContext.h"
#include "ui/common/QtStringInterop.h"

#include <QBrush>
#include <QColorDialog>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFileInfo>
#include <QFormLayout>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QRadialGradient>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStringList>
#include <QVBoxLayout>

namespace cakery {

class MaterialSpherePreview : public QWidget {
public:
    QColor color = QColor(255, 255, 255);
    QColor emissive = QColor(0, 0, 0);
    double metallic = 0.0;
    double roughness = 1.0;

    explicit MaterialSpherePreview(QWidget* parent = nullptr) : QWidget(parent) {
        setObjectName(QStringLiteral("materialPreview"));
        setMinimumSize(240, 240);
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.fillRect(rect(), QColor(0x19, 0x1a, 0x21));

        const double side = static_cast<double>(qMin(width(), height())) - 28.0;
        const QPointF center(width() * 0.5, height() * 0.5);
        const double radius = side * 0.5;

        const QColor base = color;
        const auto scaledColor = [](const QColor& c, double factor) {
            return QColor(
                qBound(0, static_cast<int>(c.red() * factor), 255),
                qBound(0, static_cast<int>(c.green() * factor), 255),
                qBound(0, static_cast<int>(c.blue() * factor), 255));
        };

        // Soft ground shadow
        QRadialGradient shadow(center + QPointF(0, radius * 0.92), radius * 0.75);
        shadow.setColorAt(0.0, QColor(0, 0, 0, 120));
        shadow.setColorAt(1.0, QColor(0, 0, 0, 0));
        painter.setPen(Qt::NoPen);
        painter.setBrush(QBrush(shadow));
        painter.drawEllipse(center + QPointF(0, radius * 0.92), radius * 0.75, radius * 0.22);

        // Base sphere
        const QPointF lightPos = center + QPointF(-radius * 0.35, -radius * 0.4);
        QRadialGradient gradient(lightPos, radius * 1.6);
        const double ambient = 0.28 + 0.22 * (1.0 - metallic);
        gradient.setColorAt(0.0, scaledColor(base, 1.15));
        gradient.setColorAt(0.35, base);
        gradient.setColorAt(1.0, scaledColor(base, ambient));
        painter.setBrush(QBrush(gradient));
        painter.drawEllipse(center, radius, radius);

        // Roughness-dependent specular highlight
        const double gloss = qBound(0.0, 1.0 - roughness, 1.0);
        const double highlightAlpha = 40.0 + gloss * 190.0;
        const QColor highlightTint = metallic > 0.5 ? scaledColor(base, 1.25) : QColor(255, 255, 255);
        const double highlightRadius = radius * (0.16 + 0.24 * gloss);
        QRadialGradient highlight(lightPos, highlightRadius * 2.4);
        highlight.setColorAt(0.0, QColor(highlightTint.red(), highlightTint.green(), highlightTint.blue(),
                                         static_cast<int>(highlightAlpha)));
        highlight.setColorAt(1.0, QColor(255, 255, 255, 0));
        painter.setBrush(QBrush(highlight));
        painter.drawEllipse(lightPos, highlightRadius * 1.4, highlightRadius * 1.1);

        // Fresnel rim
        const double rimAlpha = 30.0 + 80.0 * (1.0 - roughness);
        QRadialGradient rim(center, radius);
        rim.setColorAt(0.72, QColor(base.red(), base.green(), base.blue(), 0));
        rim.setColorAt(1.0, QColor(base.lighter(130).red(), base.lighter(130).green(),
                                   base.lighter(130).blue(), static_cast<int>(rimAlpha)));
        painter.setBrush(QBrush(rim));
        painter.drawEllipse(center, radius, radius);

        // Emissive glow
        if (emissive.red() + emissive.green() + emissive.blue() > 0) {
            QRadialGradient glow(center, radius * 1.05);
            glow.setColorAt(0.0, QColor(emissive.red(), emissive.green(), emissive.blue(), 70));
            glow.setColorAt(0.65, QColor(emissive.red(), emissive.green(), emissive.blue(), 25));
            glow.setColorAt(1.0, QColor(emissive.red(), emissive.green(), emissive.blue(), 0));
            painter.setBrush(QBrush(glow));
            painter.drawEllipse(center, radius * 1.05, radius * 1.05);
        }
    }
};

namespace {

QColor ColorFromFloats(const Float* channels, bool withAlpha)
{
    const auto channel = [](Float value) {
        return qBound(0.0, static_cast<double>(value), 1.0);
    };
    return QColor::fromRgbF(channel(channels[0]), channel(channels[1]), channel(channels[2]),
                            withAlpha ? channel(channels[3]) : 1.0);
}

} // namespace

MaterialEditor::MaterialEditor(Scope<AssetEditorViewModel> viewModel,
                               EditorWorkspaceContext& context, QWidget* parent)
    : AssetEditorPanel(std::move(viewModel), parent),
      m_context(context),
      m_viewModel(*static_cast<MaterialViewModel*>(this->viewModel()))
{
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(8, 8, 8, 8);
    root->setSpacing(6);

    auto* header = new QHBoxLayout();
    auto* title = new QLabel(QFileInfo(assetPath()).fileName(), this);
    title->setObjectName(QStringLiteral("assetEditorTitle"));
    m_statusLabel = new QLabel(tr("Material"), this);
    m_statusLabel->setObjectName(QStringLiteral("assetEditorHint"));
    auto* saveButton = new QPushButton(tr("Save"), this);
    saveButton->setObjectName(QStringLiteral("projectPrimaryButton"));
    connect(saveButton, &QPushButton::clicked, this, [this]() {
        if (!save()) {
            setStatus(m_viewModel.lastError().empty()
                ? tr("Save failed")
                : ToQString(m_viewModel.lastError()));
            return;
        }
        setStatus(tr("Saved"));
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
    m_preview = new MaterialSpherePreview(left);
    leftLayout->addWidget(m_preview, 1);
    auto* swatchRow = new QHBoxLayout();
    m_colorButton = new QPushButton(left);
    m_colorButton->setObjectName(QStringLiteral("materialColorButton"));
    m_colorButton->setMinimumHeight(28);
    connect(m_colorButton, &QPushButton::clicked, this, [this]() {
        const QColor current = ColorFromFloats(m_viewModel.snapshot().baseColor, true);
        const QColor picked = QColorDialog::getColor(current, this, tr("Base Color"),
                                                     QColorDialog::ShowAlphaChannel);
        if (!picked.isValid()) return;
        m_viewModel.setBaseColor(static_cast<Float>(picked.redF()),
                                 static_cast<Float>(picked.greenF()),
                                 static_cast<Float>(picked.blueF()),
                                 static_cast<Float>(picked.alphaF()));
    });
    m_emissiveButton = new QPushButton(left);
    m_emissiveButton->setObjectName(QStringLiteral("materialColorButton"));
    m_emissiveButton->setMinimumHeight(28);
    connect(m_emissiveButton, &QPushButton::clicked, this, [this]() {
        const QColor current = ColorFromFloats(m_viewModel.snapshot().emissive, false);
        const QColor picked = QColorDialog::getColor(current, this, tr("Emissive"));
        if (!picked.isValid()) return;
        m_viewModel.setEmissive(static_cast<Float>(picked.redF()),
                                static_cast<Float>(picked.greenF()),
                                static_cast<Float>(picked.blueF()));
    });
    swatchRow->addWidget(m_colorButton);
    swatchRow->addWidget(m_emissiveButton);
    leftLayout->addLayout(swatchRow);
    splitter->addWidget(left);

    auto* scroll = new QScrollArea(splitter);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto* content = new QWidget(scroll);
    auto* layout = new QVBoxLayout(content);
    layout->setContentsMargins(4, 4, 4, 4);
    layout->setSpacing(8);

    auto* surfaceGroup = new QGroupBox(tr("Surface"), content);
    surfaceGroup->setObjectName(QStringLiteral("assetEditorSection"));
    auto* surfaceForm = new QFormLayout(surfaceGroup);
    surfaceForm->setHorizontalSpacing(8);
    surfaceForm->setVerticalSpacing(6);
    m_metallicSpin = new QDoubleSpinBox(surfaceGroup);
    m_metallicSpin->setRange(0.0, 1.0);
    m_metallicSpin->setSingleStep(0.01);
    m_metallicSpin->setDecimals(3);
    connect(m_metallicSpin, &QDoubleSpinBox::valueChanged, this, [this](double value) {
        if (m_syncing) return;
        m_viewModel.setMetallic(static_cast<Float>(value));
    });
    surfaceForm->addRow(tr("Metallic"), m_metallicSpin);
    m_roughnessSpin = new QDoubleSpinBox(surfaceGroup);
    m_roughnessSpin->setRange(0.0, 1.0);
    m_roughnessSpin->setSingleStep(0.01);
    m_roughnessSpin->setDecimals(3);
    connect(m_roughnessSpin, &QDoubleSpinBox::valueChanged, this, [this](double value) {
        if (m_syncing) return;
        m_viewModel.setRoughness(static_cast<Float>(value));
    });
    surfaceForm->addRow(tr("Roughness"), m_roughnessSpin);
    layout->addWidget(surfaceGroup);

    auto* textureGroup = new QGroupBox(tr("Textures"), content);
    textureGroup->setObjectName(QStringLiteral("assetEditorSection"));
    auto* textureForm = new QFormLayout(textureGroup);
    textureForm->setHorizontalSpacing(8);
    textureForm->setVerticalSpacing(6);
    const auto makeSlot = [&](TextureSlot& slot, MaterialTextureSlot binding,
                              const QString& label) {
        slot.binding = binding;
        slot.combo = new QComboBox(textureGroup);
        connect(slot.combo, &QComboBox::currentIndexChanged, this, [this, &slot](int index) {
            if (m_syncing || index < 0) return;
            const UInt64 assetId =
                static_cast<UInt64>(slot.combo->itemData(index, Qt::UserRole).toULongLong());
            m_viewModel.setTexture(slot.binding, assetId);
        });
        textureForm->addRow(label, slot.combo);
    };
    makeSlot(m_baseColorSlot, MaterialTextureSlot::BaseColor, tr("Base Color"));
    makeSlot(m_normalSlot, MaterialTextureSlot::Normal, tr("Normal"));
    makeSlot(m_metallicRoughnessSlot, MaterialTextureSlot::MetallicRoughness,
             tr("Metallic Roughness"));
    makeSlot(m_emissiveSlot, MaterialTextureSlot::Emissive, tr("Emissive"));
    layout->addWidget(textureGroup);
    layout->addStretch();
    scroll->setWidget(content);
    splitter->addWidget(scroll);
    splitter->setStretchFactor(0, 2);
    splitter->setStretchFactor(1, 3);
    splitter->setSizes({360, 480});
    root->addWidget(splitter, 1);

    m_viewModelSubscription = ScopedConnection(m_viewModel.changed,
        m_viewModel.changed.connect([this]() { refreshFromViewModel(); }));

    const bool loaded = m_viewModel.load();
    refreshFromViewModel();
    if (!loaded) {
        setStatus(tr("Load failed"));
    }
}

void MaterialEditor::setStatus(const QString& text)
{
    if (m_statusLabel) {
        m_statusLabel->setText(text);
    }
}

void MaterialEditor::refreshFromViewModel()
{
    const MaterialSnapshot& snapshot = m_viewModel.snapshot();
    {
        QSignalBlocker metallicBlocker(m_metallicSpin);
        QSignalBlocker roughnessBlocker(m_roughnessSpin);
        m_metallicSpin->setValue(snapshot.metallic);
        m_roughnessSpin->setValue(snapshot.roughness);
    }
    refreshColorButton();
    refreshEmissiveButton();
    syncTextureCombo(m_baseColorSlot, snapshot.baseColorTexture.assetId);
    syncTextureCombo(m_normalSlot, snapshot.normalTexture.assetId);
    syncTextureCombo(m_metallicRoughnessSlot, snapshot.metallicRoughnessTexture.assetId);
    syncTextureCombo(m_emissiveSlot, snapshot.emissiveTexture.assetId);
    updatePreview();
}

void MaterialEditor::updatePreview()
{
    if (!m_preview) return;
    const MaterialSnapshot& snapshot = m_viewModel.snapshot();
    m_preview->color = ColorFromFloats(snapshot.baseColor, true);
    m_preview->emissive = ColorFromFloats(snapshot.emissive, false);
    m_preview->metallic = snapshot.metallic;
    m_preview->roughness = snapshot.roughness;
    m_preview->update();
}

void MaterialEditor::refreshColorButton()
{
    if (!m_colorButton) return;
    const QColor color = ColorFromFloats(m_viewModel.snapshot().baseColor, true);
    const QString style = QStringLiteral(
        "background-color: rgba(%1, %2, %3, %4); border: 1px solid #44475a; border-radius: 5px;")
        .arg(color.red()).arg(color.green()).arg(color.blue())
        .arg(QString::number(color.alphaF(), 'f', 2));
    m_colorButton->setText(tr("Base Color  (RGBA %1, %2, %3, %4)")
        .arg(QString::number(color.redF(), 'f', 2))
        .arg(QString::number(color.greenF(), 'f', 2))
        .arg(QString::number(color.blueF(), 'f', 2))
        .arg(QString::number(color.alphaF(), 'f', 2)));
    const bool bright = color.lightnessF() > 0.5;
    m_colorButton->setStyleSheet(style + (bright
        ? QStringLiteral(" color: #191a21;")
        : QStringLiteral(" color: #f8f8f2;")));
}

void MaterialEditor::refreshEmissiveButton()
{
    if (!m_emissiveButton) return;
    const QColor emissive = ColorFromFloats(m_viewModel.snapshot().emissive, false);
    const QString style = QStringLiteral(
        "background-color: rgb(%1, %2, %3); border: 1px solid #44475a; border-radius: 5px;")
        .arg(emissive.red()).arg(emissive.green()).arg(emissive.blue());
    m_emissiveButton->setStyleSheet(style + (emissive.lightnessF() > 0.5
        ? QStringLiteral(" color: #191a21;")
        : QStringLiteral(" color: #f8f8f2;")));
    m_emissiveButton->setText(tr("Emissive  (RGB %1, %2, %3)")
        .arg(QString::number(emissive.redF(), 'f', 2))
        .arg(QString::number(emissive.greenF(), 'f', 2))
        .arg(QString::number(emissive.blueF(), 'f', 2)));
}

void MaterialEditor::syncTextureCombo(TextureSlot& slot, UInt64 assetId)
{
    if (!slot.combo) return;
    const QSignalBlocker blocker(slot.combo);
    const qulonglong target = static_cast<qulonglong>(assetId);
    for (int i = 0; i < slot.combo->count(); ++i) {
        if (slot.combo->itemData(i, Qt::UserRole).toULongLong() == target) {
            slot.combo->setCurrentIndex(i);
            return;
        }
    }
    repopulateTextureCombo(slot);
}

void MaterialEditor::repopulateTextureCombo(TextureSlot& slot)
{
    if (!slot.combo) return;
    const QSignalBlocker blocker(slot.combo);
    const UInt64 assetId =
        slot.binding == MaterialTextureSlot::BaseColor ? m_viewModel.snapshot().baseColorTexture.assetId
        : slot.binding == MaterialTextureSlot::Normal ? m_viewModel.snapshot().normalTexture.assetId
        : slot.binding == MaterialTextureSlot::MetallicRoughness
            ? m_viewModel.snapshot().metallicRoughnessTexture.assetId
            : m_viewModel.snapshot().emissiveTexture.assetId;
    slot.combo->clear();
    slot.combo->addItem(tr("None"), QVariant::fromValue<qulonglong>(0));
    bool found = assetId == 0;
    DynamicArray<AssetBrowserEntry> entries;
    m_context.assets().listAssets(entries);
    for (const AssetBrowserEntry& entry : entries) {
        const QString suffix = !entry.extension.isEmpty()
            ? QString(entry.extension).remove(QLatin1Char('.'))
            : QFileInfo(ToQString(entry.path)).suffix();
        if (!MaterialViewModel::IsTextureAssetExtension(ToDodoeString(suffix))) continue;
        slot.combo->addItem(ToQString(entry.path),
                            QVariant::fromValue<qulonglong>(static_cast<qulonglong>(entry.uuid)));
        if (static_cast<qulonglong>(entry.uuid) == static_cast<qulonglong>(assetId)) {
            slot.combo->setCurrentIndex(slot.combo->count() - 1);
            found = true;
        }
    }
    if (!found) {
        slot.combo->addItem(tr("Missing (%1)").arg(static_cast<qulonglong>(assetId)),
                            QVariant::fromValue<qulonglong>(static_cast<qulonglong>(assetId)));
        slot.combo->setCurrentIndex(slot.combo->count() - 1);
    }
}

} // namespace cakery
