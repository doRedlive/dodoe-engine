// do@Redlive
#pragma once
#include "dopch.h"

#include <QString>
#include <QWidget>

class QHBoxLayout;
class QMenu;
class QPushButton;
class QToolButton;
class QVBoxLayout;

namespace cakery {

class CollapsibleSection : public QWidget {
    Q_OBJECT
public:
    explicit CollapsibleSection(const QString& title, bool expanded = true,
                                QWidget* parent = nullptr);

    void setTitle(const QString& title);
    QString title() const;
    bool isExpanded() const { return m_expanded; }
    void setExpanded(bool expanded);

    void setHeaderMenu(QMenu* menu);

    QWidget* body() const { return m_body; }
    QVBoxLayout* bodyLayout() const { return m_bodyLayout; }

signals:
    void expandedChanged(bool expanded);

private:
    void updateHeader();

    QHBoxLayout* m_headerRowLayout = nullptr;
    QPushButton* m_header = nullptr;
    QToolButton* m_menuButton = nullptr;
    QWidget* m_body = nullptr;
    QVBoxLayout* m_bodyLayout = nullptr;
    QMenu* m_menu = nullptr;
    bool m_expanded = true;
};

} // namespace cakery
