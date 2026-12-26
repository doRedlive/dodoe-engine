// do@Redlive
#pragma once
#include "dopch.h"

#include <QDialog>
#include <QWidget>
#include <QStringList>

#include <QMessageBox>
#include <functional>

class QLabel;
class QColor;
class QToolButton;
class QFrame;
class QVBoxLayout;
class QHBoxLayout;

namespace ads {
class CFloatingDockContainer;
}

namespace cakery {

class FloatingWindowTitleBar final : public QWidget {
public:
    explicit FloatingWindowTitleBar(QWidget* window, bool allowMaximize = true);

protected:
    void mousePressEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;

private:
    void toggleMaximize();
    void updateMaximizeButton();

    QWidget* m_window = nullptr;
    QLabel* m_title = nullptr;
    QToolButton* m_maxButton = nullptr;
    bool m_allowMaximize = true;
};

class EditorDialog : public QDialog {
    Q_OBJECT
public:
    explicit EditorDialog(QWidget* parent = nullptr, int preferredWidth = 520);
    ~EditorDialog() override;

    QVBoxLayout* bodyLayout() const { return m_bodyLayout; }
    void buildHead(const QString& title, const QString& desc = QString());
    QHBoxLayout* buildFoot(const QString& note = QString());
    void setAutoFitSize(bool enabled) { m_autoFitSize = enabled; }
    void setBodyMinimumHeight(int height);

protected:
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    QFrame* m_shell = nullptr;
    QVBoxLayout* m_shellLayout = nullptr;
    QVBoxLayout* m_bodyLayout = nullptr;
    QWidget* m_head = nullptr;
    QWidget* m_scroll = nullptr;
    bool m_positioned = false;
    bool m_autoFitSize = true;
};

class UnsavedChangesDialog final : public EditorDialog {
public:
    explicit UnsavedChangesDialog(QWidget* parent);

    void setMessage(const QString& message);
    QMessageBox::StandardButton result() const;

private:
    QMessageBox::StandardButton m_result = QMessageBox::Cancel;
};

void setupFramelessMessageBox(QMessageBox* messageBox);
QString requestEditorText(QWidget* parent, const QString& title, const QString& label,
                          const QString& initial, bool* accepted);
QString requestEditorMultilineText(QWidget* parent, const QString& title, const QString& label,
                                   const QString& initial, bool* accepted);
QString requestEditorChoice(QWidget* parent, const QString& title, const QString& label,
                            const QStringList& items, int initialIndex, bool* accepted);
void selectEditorColor(const QColor& initial, QWidget* owner, const QString& title,
                       std::function<void(const QColor&)> onSelected, bool showAlpha = false);
ads::CFloatingDockContainer* floatingWindowAncestor(QObject* object);
void applyWindowsFrameAttributes(QWidget* widget);
void applyRoundedCorners(QWidget* widget, int radius);

} // namespace cakery
