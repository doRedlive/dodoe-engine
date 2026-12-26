// do@Redlive

#include "dopch.h"

#include "AssetEditorPanel.h"

#include "ui/common/QtStringInterop.h"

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
