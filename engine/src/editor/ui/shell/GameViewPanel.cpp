// do@Redlive

#include "dopch.h"

#include "GameViewPanel.h"

#include "ui/common/EditorIcons.h"
#include "ui/common/EditorWorkspaceContext.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QToolButton>
#include <QVBoxLayout>

namespace cakery {

GameViewPanel::GameViewPanel(EditorWorkspaceContext& context, QWidget* parent)
    : QWidget(parent), m_context(context)
{
    setObjectName(QStringLiteral("gameViewPanel"));
    setAttribute(Qt::WA_StyledBackground, true);
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto* toolbar = new QWidget(this);
    toolbar->setObjectName(QStringLiteral("gameViewToolbar"));
    toolbar->setAttribute(Qt::WA_StyledBackground, true);
    auto* toolbarLayout = new QHBoxLayout(toolbar);
    toolbarLayout->setContentsMargins(8, 3, 8, 3);
    toolbarLayout->setSpacing(4);

    auto* aspectLabel = new QLabel(tr("Aspect"), toolbar);
    aspectLabel->setObjectName(QStringLiteral("gameViewHint"));
    toolbarLayout->addWidget(aspectLabel);
    m_aspectCombo = new QComboBox(toolbar);
    m_aspectCombo->setObjectName(QStringLiteral("gameViewAspectCombo"));
    m_aspectCombo->addItem(tr("Free Aspect"));
    m_aspectCombo->addItem(QStringLiteral("16:9"));
    m_aspectCombo->addItem(QStringLiteral("4:3"));
    m_aspectCombo->addItem(QStringLiteral("1:1"));
    connect(m_aspectCombo, &QComboBox::currentIndexChanged, this, [this](int) {
        emit aspectChanged();
    });
    toolbarLayout->addWidget(m_aspectCombo);
    toolbarLayout->addStretch();

    m_stateLabel = new QLabel(toolbar);
    m_stateLabel->setObjectName(QStringLiteral("gameViewHint"));
    toolbarLayout->addWidget(m_stateLabel);
    root->addWidget(toolbar);

    m_viewportHost = new QWidget(this);
    m_viewportHost->setObjectName(QStringLiteral("gameViewportHost"));
    m_viewportHost->setAttribute(Qt::WA_StyledBackground, true);
    m_viewportHost->setAutoFillBackground(true);
    m_viewportHost->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_viewportHost->setMinimumSize(280, 200);
    root->addWidget(m_viewportHost, 1);

    m_playSubscription = m_context.events().subscribe<PlayStateChangedEvent>(
        [this](const PlayStateChangedEvent&) { refreshControls(); });
    refreshControls();
}

double GameViewPanel::aspectRatio() const
{
    if (!m_aspectCombo) {
        return 0.0;
    }
    switch (m_aspectCombo->currentIndex()) {
    case 1: return 16.0 / 9.0;
    case 2: return 4.0 / 3.0;
    case 3: return 1.0;
    default: return 0.0;
    }
}

void GameViewPanel::refreshControls()
{
    const PlayState state = m_context.playMode().state();
    const bool editing = state == PlayState::Edit;
    const bool paused = state == PlayState::Paused;
    if (m_stateLabel) {
        m_stateLabel->setText(editing ? tr("Edit") : paused ? tr("Paused") : tr("Playing"));
    }
}

} // namespace cakery
