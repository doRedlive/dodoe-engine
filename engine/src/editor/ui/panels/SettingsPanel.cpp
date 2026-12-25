// do@Redlive

#include "ui/common/QtStringInterop.h"

#include "dopch.h"

#include "SettingsPanel.h"

#include "ui/inspector/EditorJsonWidget.h"

#include "runtime/function/render/render_settings.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <utility>
#include <vector>

namespace cakery {

namespace {

constexpr int kBaselineRenderPathChoice = 100;
constexpr int kBaselinePipelineValue = static_cast<int>(dodoe::RenderingPipelineType::Deferred);

InspectorFieldMetadata MakeEnumField(
    const char* path, std::initializer_list<Pair<const char*, int>> values)
{
    InspectorFieldMetadata metadata;
    metadata.name = path;
    metadata.kind = InspectorFieldKind::Enum;
    for (const auto& [name, value] : values) {
        metadata.enumValues.push_back({name, value});
    }
    return metadata;
}

InspectorFieldMetadata MakeBoolField(const char* path)
{
    InspectorFieldMetadata metadata;
    metadata.name = path;
    metadata.kind = InspectorFieldKind::Bool;
    return metadata;
}

InspectorFieldMetadata MakeHiddenField(const char* path)
{
    InspectorFieldMetadata metadata;
    metadata.name = path;
    metadata.hidden = true;
    return metadata;
}

Json EncodeRenderPathForDisplay(Json value)
{
    if (!value.is_object()) {
        return value;
    }
    auto renderIt = value.find("render_settings");
    if (renderIt == value.end() || !renderIt->is_object()) {
        return value;
    }
    Json renderSettings = std::move(*renderIt);
    const auto baselineIt = renderSettings.find("enable_baseline_renderer");
    if (baselineIt != renderSettings.end() && baselineIt->is_boolean() && baselineIt->get<bool>()) {
        renderSettings["pipeline"] = kBaselineRenderPathChoice;
    }
    value["render_settings"] = std::move(renderSettings);
    return value;
}

Json DecodeRenderPathFromDisplay(Json value)
{
    if (!value.is_object()) {
        return value;
    }
    auto renderIt = value.find("render_settings");
    if (renderIt == value.end() || !renderIt->is_object()) {
        return value;
    }
    Json renderSettings = std::move(*renderIt);
    const auto pipelineIt = renderSettings.find("pipeline");
    if (pipelineIt != renderSettings.end() && pipelineIt->is_number_integer() &&
        pipelineIt->get<int>() == kBaselineRenderPathChoice) {
        renderSettings["pipeline"] = kBaselinePipelineValue;
        renderSettings["enable_baseline_renderer"] = true;
    } else if (renderSettings.contains("enable_baseline_renderer")) {
        renderSettings["enable_baseline_renderer"] = false;
    }
    value["render_settings"] = std::move(renderSettings);
    return value;
}

DynamicArray<InspectorFieldMetadata> SettingsFieldMetadata()
{
    DynamicArray<InspectorFieldMetadata> fields = {
        MakeEnumField("app_mode", {
            {"Game", 0}, {"Sandbox", 1}, {"Editor", 2},
        }),
        MakeEnumField("render_settings.api", {
            {"None", 0}, {"OpenGL", 1}, {"Vulkan", 2}, {"D3D12", 3},
        }),
        MakeEnumField("render_settings.pipeline", {
            {"Baseline", kBaselineRenderPathChoice},
            {"Forward", static_cast<int>(dodoe::RenderingPipelineType::Forward)},
            {"Deferred", static_cast<int>(dodoe::RenderingPipelineType::Deferred)},
            {"Only 2D", static_cast<int>(dodoe::RenderingPipelineType::Only2D)},
            {"Only GUI", static_cast<int>(dodoe::RenderingPipelineType::OnlyGUI)},
        }),
        MakeHiddenField("render_settings.enable_baseline_renderer"),
        MakeEnumField("render_settings.present_mode", {
            {"VSync", 0}, {"Mailbox", 1}, {"Immediate", 2},
        }),
        MakeEnumField("render_settings.aa_mode", {
            {"None", 0}, {"MSAA", 1}, {"FXAA", 2}, {"TAA", 3},
        }),
        MakeEnumField("render_settings.msaa_sample_count", {
            {"1x", 1}, {"2x", 2}, {"4x", 4}, {"8x", 8},
        }),
    };
#ifdef DODOE_DEBUG_ENABLED
    fields.push_back(MakeBoolField("render_settings.enable_single_thread"));
#endif
    return fields;
}

} // namespace

SettingsPanel::SettingsPanel(QWidget* parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("settingsPanel"));
    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    m_header = new QWidget(this);
    m_header->setObjectName(QStringLiteral("settingsPanelHeader"));
    m_header->setAttribute(Qt::WA_StyledBackground, true);
    auto* headerLayout = new QVBoxLayout(m_header);
    headerLayout->setContentsMargins(16, 14, 16, 8);
    headerLayout->setSpacing(3);
    m_titleLabel = new QLabel(m_header);
    m_titleLabel->setObjectName(QStringLiteral("settingsPanelTitle"));
    m_descriptionLabel = new QLabel(m_header);
    m_descriptionLabel->setObjectName(QStringLiteral("settingsPanelDescription"));
    m_descriptionLabel->setWordWrap(true);
    headerLayout->addWidget(m_titleLabel);
    headerLayout->addWidget(m_descriptionLabel);
    m_header->hide();
    outer->addWidget(m_header);

    auto* scroll = new QScrollArea(this);
    scroll->setObjectName(QStringLiteral("settingsPanelScroll"));
    scroll->setWidgetResizable(true);
    scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    scroll->setFrameShape(QFrame::NoFrame);
    auto* viewportHost = new QWidget(scroll);
    viewportHost->setObjectName(QStringLiteral("settingsPanelViewport"));
    auto* viewportLayout = new QVBoxLayout(viewportHost);
    viewportLayout->setContentsMargins(16, 12, 16, 16);
    viewportLayout->setSpacing(0);
    auto* container = new QWidget(viewportHost);
    container->setObjectName(QStringLiteral("settingsPanelCard"));
    container->setAttribute(Qt::WA_StyledBackground, true);
    auto* content = new QVBoxLayout(container);
    content->setContentsMargins(14, 14, 14, 14);
    content->setSpacing(8);
    m_editor = new EditorJsonWidget(Json::object(), SettingsFieldMetadata(), {}, container);
    content->addWidget(m_editor);
    viewportLayout->addWidget(container);
    viewportLayout->addStretch(1);
    scroll->setWidget(viewportHost);
    outer->addWidget(scroll, 1);

    auto* footer = new QWidget(this);
    footer->setObjectName(QStringLiteral("settingsPanelFooter"));
    footer->setAttribute(Qt::WA_StyledBackground, true);
    auto* footerLayout = new QHBoxLayout(footer);
    footerLayout->setContentsMargins(12, 8, 12, 8);
    footerLayout->setSpacing(8);

    footerLayout->addStretch();

    auto* reloadButton = new QPushButton(tr("Reload"), footer);
    reloadButton->setObjectName(QStringLiteral("settingsPanelReloadButton"));
    connect(reloadButton, &QPushButton::clicked, this, [this]() { reload(); });
    footerLayout->addWidget(reloadButton);

    auto* saveButton = new QPushButton(tr("Save"), footer);
    saveButton->setObjectName(QStringLiteral("projectPrimaryButton"));
    saveButton->setCursor(Qt::PointingHandCursor);
    connect(saveButton, &QPushButton::clicked, this, [this]() { save(); });
    footerLayout->addWidget(saveButton);

    outer->addWidget(footer);
}

void SettingsPanel::setHeader(const QString& title, const QString& description)
{
    if (!m_header || !m_titleLabel || !m_descriptionLabel) {
        return;
    }
    m_titleLabel->setText(title);
    m_descriptionLabel->setText(description);
    m_descriptionLabel->setVisible(!description.isEmpty());
    m_header->setVisible(!title.isEmpty());
}

void SettingsPanel::setFilePath(const QString& path)
{
    m_filePath = path;
    reload();
}

void SettingsPanel::setFallback(std::function<Json()> fallback)
{
    m_fallback = std::move(fallback);
}

Json SettingsPanel::value() const
{
    return DecodeRenderPathFromDisplay(m_editor->value());
}

void SettingsPanel::reload()
{
    Json value;
    if (!m_filePath.isEmpty()) {
        std::ifstream file(ToDodoeString(m_filePath).c_str());
        if (file.is_open()) {
            try {
                file >> value;
            } catch (const std::exception&) {
                value = Json();
            }
        }
    }
    if (m_fallback) {
        Json fallbackValue = m_fallback();
        if (fallbackValue.is_object()) {
            if (value.is_object()) {
                fallbackValue.merge_patch(value);
            }
            value = std::move(fallbackValue);
        }
    }
    if (value.is_null()) {
        value = Json::object();
    }
    m_editor->setValue(EncodeRenderPathForDisplay(std::move(value)));
}

void SettingsPanel::save()
{
    if (m_filePath.isEmpty()) {
        return;
    }
    FsPath target(ToDodoeString(m_filePath));
    if (!target.parent_path().empty()) {
        std::filesystem::create_directories(target.parent_path());
    }
    std::ofstream file(target);
    if (!file.is_open()) {
        return;
    }
    file << DecodeRenderPathFromDisplay(m_editor->value()).dump(4) << '\n';
    emit saved();
}

} // namespace cakery
