// do@Redlive

#include "dopch.h"

#include "CollapsibleSection.h"

#include "ui/common/EditorIcons.h"

#include <QHBoxLayout>
#include <QMenu>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>

namespace cakery {

CollapsibleSection::CollapsibleSection(const QString& title, bool expanded, QWidget* parent)
    : QWidget(parent), m_expanded(expanded)
{
    setObjectName(QStringLiteral("inspectorSection"));
    setAttribute(Qt::WA_StyledBackground, true);

    auto* sectionLayout = new QVBoxLayout(this);
    sectionLayout->setContentsMargins(4, 4, 4, 4);
    sectionLayout->setSpacing(0);

    auto* headerRow = new QWidget(this);
    headerRow->setObjectName(QStringLiteral("inspectorSectionHeaderRow"));
    m_headerRowLayout = new QHBoxLayout(headerRow);
    m_headerRowLayout->setContentsMargins(2, 1, 3, 1);
    m_headerRowLayout->setSpacing(0);

    m_header = new QPushButton(headerRow);
    m_header->setObjectName(QStringLiteral("inspectorSectionHeader"));
    m_header->setText(title);
    m_header->setIconSize(QSize(16, 16));
    m_header->setCheckable(true);
    m_header->setChecked(expanded);
    m_header->setFlat(true);
    m_headerRowLayout->addWidget(m_header, 1);
    sectionLayout->addWidget(headerRow);

    m_body = new QWidget(this);
    m_body->setObjectName(QStringLiteral("inspectorSectionBody"));
    m_bodyLayout = new QVBoxLayout(m_body);
    m_bodyLayout->setContentsMargins(7, 5, 5, 5);
    m_bodyLayout->setSpacing(4);
    sectionLayout->addWidget(m_body);
    updateHeader();

    connect(m_header, &QPushButton::toggled, this, [this](bool expanded) {
        if (m_expanded == expanded) {
            return;
        }
        m_expanded = expanded;
        updateHeader();
        emit expandedChanged(expanded);
    });
}

void CollapsibleSection::setTitle(const QString& title)
{
    m_header->setText(title);
}

QString CollapsibleSection::title() const
{
    return m_header->text();
}

void CollapsibleSection::setExpanded(bool expanded)
{
    if (m_expanded == expanded && m_header->isChecked() == expanded) {
        updateHeader();
        return;
    }
    m_expanded = expanded;
    m_header->setChecked(expanded);
    updateHeader();
}

void CollapsibleSection::setHeaderMenu(QMenu* menu)
{
    m_menu = menu;
    if (!m_menu) {
        return;
    }
    if (!m_menu->parent()) {
        m_menu->setParent(this);
    }
    if (!m_menuButton) {
        m_menuButton = new QToolButton(this);
        m_menuButton->setObjectName(QStringLiteral("inspectorSectionMenu"));
        m_menuButton->setIcon(editorIcon(QStringLiteral("ellipsis.svg")));
        m_menuButton->setIconSize(QSize(16, 16));
        m_menuButton->setToolTip(tr("Component options"));
        m_menuButton->setCursor(Qt::PointingHandCursor);
        m_headerRowLayout->addWidget(m_menuButton);
    }
    connect(m_menuButton, &QToolButton::clicked, this, [this]() {
        if (m_menu && m_menuButton) {
            m_menu->popup(m_menuButton->mapToGlobal(QPoint(0, m_menuButton->height())));
        }
    });
    m_header->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_header, &QWidget::customContextMenuRequested, this, [this](const QPoint& pos) {
        if (m_menu) {
            m_menu->popup(m_header->mapToGlobal(pos));
        }
    });
}

void CollapsibleSection::updateHeader()
{
    if (m_header) {
        m_header->setIcon(editorIcon(m_expanded ? QStringLiteral("chevron-down.svg")
                                                : QStringLiteral("chevron-right.svg")));
    }
    if (m_body) {
        m_body->setVisible(m_expanded);
    }
}

} // namespace cakery
