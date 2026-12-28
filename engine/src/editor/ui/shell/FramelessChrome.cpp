// do@Redlive

#include "dopch.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "FramelessChrome.h"

#include "ui/common/EditorIcons.h"

#include <FloatingDockContainer.h>

#include <QAbstractButton>
#include <QApplication>
#include <QColor>
#include <QPainter>
#include <QPointer>
#include <QScreen>
#include <QShortcut>
#include <QSpinBox>
#include <QTimer>
#include <QComboBox>
#include <QEvent>
#include <QFrame>
#include <QGridLayout>
#include <QHideEvent>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QDialogButtonBox>
#include <QLineEdit>
#include <QListWidget>
#include <QMouseEvent>
#include <QPainterPath>
#include <QPixmap>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegion>
#include <QScrollArea>
#include <QShowEvent>
#include <QStyle>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWindow>

#include <vector>

namespace cakery {

namespace {

class RoundedCornerMask final : public QObject {
public:
    RoundedCornerMask(QWidget* target, int radius)
        : QObject(target), m_target(target), m_radius(radius)
    {
        m_target->installEventFilter(this);
        updateMask();
    }

protected:
    bool eventFilter(QObject* watched, QEvent* event) override
    {
        if (watched == m_target
            && (event->type() == QEvent::Resize || event->type() == QEvent::Show)) {
            updateMask();
        }
        return QObject::eventFilter(watched, event);
    }

private:
    void updateMask()
    {
        if (!m_target) {
            return;
        }
        const QSize size = m_target->size();
        if (size.width() <= 0 || size.height() <= 0 || size == m_lastSize) {
            return;
        }
        m_lastSize = size;
        QPainterPath path;
        path.addRoundedRect(QRectF(m_target->rect()), m_radius, m_radius);
        m_target->setMask(QRegion(path.toFillPolygon().toPolygon()));
    }

    QWidget* m_target = nullptr;
    int m_radius = 0;
    QSize m_lastSize;
};

} // namespace

void applyRoundedCorners(QWidget* widget, int radius)
{
    if (!widget || radius <= 0) {
        return;
    }
    new RoundedCornerMask(widget, radius);
}

EditorDialog::EditorDialog(QWidget* parent, int preferredWidth)
    : QDialog(parent)
{
    setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    setProperty("editorDialog", true);
    setAttribute(Qt::WA_StyledBackground);
    setAutoFillBackground(true);
    setModal(true);
    setMinimumWidth(preferredWidth);
    applyRoundedCorners(this, 8);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    m_shell = new QFrame(this);
    m_shell->setObjectName(QStringLiteral("pmDialogShell"));
    m_shell->setAttribute(Qt::WA_StyledBackground);
    root->addWidget(m_shell);

    m_shellLayout = new QVBoxLayout(m_shell);
    m_shellLayout->setContentsMargins(0, 0, 0, 0);
    m_shellLayout->setSpacing(0);

    m_head = new QWidget(m_shell);
    m_head->setObjectName(QStringLiteral("pmDlgHead"));
    m_head->installEventFilter(this);

    auto* scroll = new QScrollArea(m_shell);
    m_scroll = scroll;
    scroll->setObjectName(QStringLiteral("pmDlgScroll"));
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    if (preferredWidth >= 560) {
        scroll->setMinimumHeight(430);
    }

    auto* body = new QWidget;
    body->setObjectName(QStringLiteral("pmDlgBody"));
    m_bodyLayout = new QVBoxLayout(body);
    m_bodyLayout->setContentsMargins(22, 8, 22, 18);
    m_bodyLayout->setSpacing(14);
    scroll->setWidget(body);
    m_shellLayout->addWidget(scroll, 1);
}

EditorDialog::~EditorDialog()
{
    qApp->removeEventFilter(this);
}

void EditorDialog::setBodyMinimumHeight(int height)
{
    if (auto* scroll = qobject_cast<QScrollArea*>(m_scroll)) {
        scroll->setMinimumHeight(height);
    }
}

void EditorDialog::showEvent(QShowEvent* event)
{
    if (!m_positioned && parentWidget()) {
        m_positioned = true;
        if (m_autoFitSize) {
            adjustSize();
            const QRect avail = parentWidget()->geometry();
            const int targetWidth = qMin(width(), qMax(minimumWidth(), avail.width() - 64));
            const int targetHeight = qMin(height(), qMax(1, avail.height() - 64));
            resize(targetWidth, targetHeight);
        }
        const QRect avail = parentWidget()->geometry();
        move(avail.center() - QPoint(width() / 2, height() / 2));
    }
    QDialog::showEvent(event);
    qApp->installEventFilter(this);
    applyWindowsFrameAttributes(this);
}

void EditorDialog::hideEvent(QHideEvent* event)
{
    qApp->removeEventFilter(this);
    QDialog::hideEvent(event);
}

void EditorDialog::buildHead(const QString& title, const QString& desc)
{
    auto* headLayout = new QHBoxLayout(m_head);
    headLayout->setContentsMargins(22, 16, 14, 12);
    headLayout->setSpacing(12);

    auto* textColumn = new QVBoxLayout();
    textColumn->setSpacing(4);
    auto* titleLabel = new QLabel(title, m_head);
    titleLabel->setObjectName(QStringLiteral("pmDlgTitle"));
    textColumn->addWidget(titleLabel);
    if (!desc.isEmpty()) {
        auto* descLabel = new QLabel(desc, m_head);
        descLabel->setObjectName(QStringLiteral("pmDlgDesc"));
        descLabel->setWordWrap(true);
        textColumn->addWidget(descLabel);
    }
    headLayout->addLayout(textColumn);
    headLayout->addStretch();

    auto* close = new QPushButton(m_head);
    close->setObjectName(QStringLiteral("pmDlgClose"));
    close->setIcon(editorThemedIcon(QStringLiteral("x.svg")));
    close->setIconSize(QSize(14, 14));
    close->setToolTip(tr("Close"));
    close->setFixedSize(28, 28);
    close->setCursor(Qt::PointingHandCursor);
    connect(close, &QPushButton::clicked, this, &QDialog::reject);
    headLayout->addWidget(close, 0, Qt::AlignTop);

    m_shellLayout->insertWidget(0, m_head);
}

QHBoxLayout* EditorDialog::buildFoot(const QString& note)
{
    auto* foot = new QWidget(m_shell);
    foot->setObjectName(QStringLiteral("pmDlgFoot"));
    auto* footLayout = new QHBoxLayout(foot);
    footLayout->setContentsMargins(22, 12, 22, 14);
    footLayout->setSpacing(10);
    if (!note.isEmpty()) {
        auto* noteLabel = new QLabel(note, foot);
        noteLabel->setObjectName(QStringLiteral("pmFootNote"));
        footLayout->addWidget(noteLabel);
    }
    footLayout->addStretch();
    m_shellLayout->addWidget(foot);
    return footLayout;
}

bool EditorDialog::eventFilter(QObject* watched, QEvent* event)
{
    if (event->type() == QEvent::MouseButtonPress) {
        auto* mouse = static_cast<QMouseEvent*>(event);
        if (mouse->button() == Qt::LeftButton) {
            auto* target = QApplication::widgetAt(mouse->globalPosition().toPoint());
            bool owned = false;
            for (QWidget* window = target ? target->window() : nullptr;
                 window; window = window->parentWidget()) {
                if (window == this) {
                    owned = true;
                    break;
                }
            }
            if (owned) {
                QWidget* focus = focusWidget();
                bool clickedInsideFocus = false;
                bool clickedFocusable = false;
                for (QWidget* ancestor = target; ancestor; ancestor = ancestor->parentWidget()) {
                    if (ancestor == focus)
                        clickedInsideFocus = true;
                    if (ancestor->focusPolicy() != Qt::NoFocus
                        || qobject_cast<QAbstractButton*>(ancestor)
                        || qobject_cast<QLineEdit*>(ancestor)
                        || qobject_cast<QComboBox*>(ancestor)) {
                        clickedFocusable = true;
                        break;
                    }
                }
                if (focus && !clickedInsideFocus && !clickedFocusable)
                    focus->clearFocus();
            }
        }
    }
    if (watched == m_head && event->type() == QEvent::MouseButtonPress) {
        auto* mouse = static_cast<QMouseEvent*>(event);
        if (mouse->button() == Qt::LeftButton && windowHandle()) {
            windowHandle()->startSystemMove();
            event->accept();
            return true;
        }
    }
    return QDialog::eventFilter(watched, event);
}

FloatingWindowTitleBar::FloatingWindowTitleBar(QWidget* window, bool allowMaximize)
    : QWidget(window), m_window(window), m_allowMaximize(allowMaximize)
{
    setObjectName(QStringLiteral("editorTitleBar"));
    setAttribute(Qt::WA_StyledBackground, true);

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(10, 2, 0, 2);
    layout->setSpacing(4);

    m_title = new QLabel(window->windowTitle(), this);
    m_title->setObjectName(QStringLiteral("editorWindowTitle"));
    m_title->setAttribute(Qt::WA_TransparentForMouseEvents);
    layout->addWidget(m_title);
    layout->addStretch();

    auto addButton = [this, layout](const QString& objectName, const QString& icon,
                                    const QString& tooltip, auto callback) {
        auto* button = new QToolButton(this);
        button->setObjectName(objectName);
        button->setIcon(editorThemedIcon(icon));
        button->setIconSize(QSize(16, 16));
        button->setToolTip(tooltip);
        connect(button, &QToolButton::clicked, this, callback);
        layout->addWidget(button);
        return button;
    };

    if (m_allowMaximize) {
        addButton(QStringLiteral("windowMinButton"), QStringLiteral("minus.svg"),
                  tr("Minimize"), [this]() { m_window->showMinimized(); });
        m_maxButton = addButton(QStringLiteral("windowMaxButton"),
                                QStringLiteral("maximize-2.svg"), tr("Maximize"),
                                [this]() { toggleMaximize(); });
    }
    addButton(QStringLiteral("windowCloseButton"), QStringLiteral("x.svg"),
              tr("Close"), [this]() { m_window->close(); });

    connect(window, &QWidget::windowTitleChanged, this, [this](const QString& title) {
        m_title->setText(title);
    });
    connect(window, &QObject::destroyed, this, [this]() { m_window = nullptr; });
    updateMaximizeButton();
}

void FloatingWindowTitleBar::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && m_window && m_window->windowHandle()) {
        m_window->windowHandle()->startSystemMove();
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void FloatingWindowTitleBar::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (m_allowMaximize && event->button() == Qt::LeftButton) {
        toggleMaximize();
        event->accept();
        return;
    }
    QWidget::mouseDoubleClickEvent(event);
}

void FloatingWindowTitleBar::toggleMaximize()
{
    if (!m_window) {
        return;
    }
    if (m_window->windowState().testFlag(Qt::WindowMaximized) || m_window->isFullScreen()) {
        m_window->showNormal();
    } else {
        m_window->showMaximized();
    }
    updateMaximizeButton();
}

void FloatingWindowTitleBar::updateMaximizeButton()
{
    if (!m_maxButton || !m_window) {
        return;
    }
    const bool restore = m_window->isMaximized();
    m_maxButton->setIcon(editorThemedIcon(restore ? QStringLiteral("minimize-2.svg")
                                                  : QStringLiteral("maximize-2.svg")));
    m_maxButton->setToolTip(restore ? tr("Restore Down") : tr("Maximize"));
}

UnsavedChangesDialog::UnsavedChangesDialog(QWidget* parent)
    : EditorDialog(parent, 430)
{
    setWindowTitle(tr("Unsaved Changes"));
    buildHead(tr("Unsaved Changes"));

    auto* messageRow = new QHBoxLayout();
    messageRow->setSpacing(16);
    auto* icon = new QLabel(this);
    icon->setPixmap(style()->standardIcon(QStyle::SP_MessageBoxWarning).pixmap(QSize(36, 36)));
    icon->setFixedSize(36, 36);
    messageRow->addWidget(icon, 0, Qt::AlignTop);
    auto* message = new QLabel(tr("The current scene has unsaved changes."), this);
    message->setObjectName(QStringLiteral("unsavedChangesMessage"));
    message->setWordWrap(true);
    messageRow->addWidget(message, 1, Qt::AlignVCenter);
    bodyLayout()->addLayout(messageRow);

    auto* footLayout = buildFoot();
    auto addButton = [this, footLayout](const QString& text, QMessageBox::StandardButton result,
                                        const QString& objectName) {
        auto* button = new QPushButton(text, this);
        button->setObjectName(objectName);
        button->setMinimumWidth(76);
        button->setCursor(Qt::PointingHandCursor);
        connect(button, &QPushButton::clicked, this, [this, result]() {
            m_result = result;
            accept();
        });
        footLayout->addWidget(button);
    };
    addButton(tr("Cancel"), QMessageBox::Cancel, QStringLiteral("editorDialogSecondaryButton"));
    addButton(tr("Discard"), QMessageBox::Discard, QStringLiteral("editorDialogSecondaryButton"));
    addButton(tr("Save"), QMessageBox::Save, QStringLiteral("editorDialogPrimaryButton"));
}

void UnsavedChangesDialog::setMessage(const QString& message)
{
    if (auto* label = findChild<QLabel*>(QStringLiteral("unsavedChangesMessage"))) {
        label->setText(message);
    }
}

QMessageBox::StandardButton UnsavedChangesDialog::result() const
{
    return m_result;
}

void setupFramelessMessageBox(QMessageBox* messageBox)
{
    if (!messageBox || messageBox->property("cakeryCustomTitleBar").toBool()) {
        return;
    }

    auto* grid = qobject_cast<QGridLayout*>(messageBox->layout());
    if (!grid) {
        return;
    }

    struct GridItem {
        QLayoutItem* item = nullptr;
        int row = 0;
        int column = 0;
        int rowSpan = 1;
        int columnSpan = 1;
    };
    DynamicArray<GridItem> items;
    items.reserve(static_cast<Size_t>(grid->count()));
    int columnCount = 1;
    for (int index = 0; index < grid->count(); ++index) {
        int row = 0;
        int column = 0;
        int rowSpan = 1;
        int columnSpan = 1;
        grid->getItemPosition(index, &row, &column, &rowSpan, &columnSpan);
        items.push_back({nullptr, row, column, rowSpan, columnSpan});
        columnCount = qMax(columnCount, column + columnSpan);
    }
    for (int index = static_cast<int>(items.size()) - 1; index >= 0; --index) {
        items[static_cast<Size_t>(index)].item = grid->takeAt(index);
    }

    messageBox->setProperty("cakeryCustomTitleBar", true);
    messageBox->setProperty("editorDialog", true);
    messageBox->setAttribute(Qt::WA_TranslucentBackground, false);
    messageBox->setAttribute(Qt::WA_StyledBackground, true);
    messageBox->setAutoFillBackground(true);
    messageBox->setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    grid->addWidget(new FloatingWindowTitleBar(messageBox, false), 0, 0, 1, columnCount);
    for (const auto& entry : items) {
        grid->addItem(entry.item, entry.row + 1, entry.column,
                      entry.rowSpan, entry.columnSpan);
    }
    messageBox->show();
    applyWindowsFrameAttributes(messageBox);
}

QString requestEditorText(QWidget* parent, const QString& title, const QString& label,
                          const QString& initial, bool* accepted)
{
    EditorDialog dialog(parent, 380);
    dialog.buildHead(title);
    auto* body = dialog.bodyLayout();
    auto* labelWidget = new QLabel(label, &dialog);
    labelWidget->setObjectName(QStringLiteral("editorDialogLabel"));
    body->addWidget(labelWidget);
    auto* edit = new QLineEdit(initial, &dialog);
    body->addWidget(edit);
    auto* foot = dialog.buildFoot();
    auto* cancel = new QPushButton(QObject::tr("Cancel"), &dialog);
    cancel->setObjectName(QStringLiteral("editorDialogSecondaryButton"));
    auto* ok = new QPushButton(QObject::tr("OK"), &dialog);
    ok->setObjectName(QStringLiteral("editorDialogPrimaryButton"));
    ok->setDefault(true);
    foot->addWidget(cancel);
    foot->addWidget(ok);
    QObject::connect(cancel, &QPushButton::clicked, &dialog, &QDialog::reject);
    QObject::connect(ok, &QPushButton::clicked, &dialog, &QDialog::accept);
    edit->selectAll();
    edit->setFocus();
    const bool result = dialog.exec() == QDialog::Accepted;
    if (accepted) *accepted = result;
    return result ? edit->text() : QString();
}

QString requestEditorMultilineText(QWidget* parent, const QString& title, const QString& label,
                                   const QString& initial, bool* accepted)
{
    EditorDialog dialog(parent, 480);
    dialog.setBodyMinimumHeight(220);
    dialog.buildHead(title);
    auto* body = dialog.bodyLayout();
    auto* labelWidget = new QLabel(label, &dialog);
    labelWidget->setObjectName(QStringLiteral("editorDialogLabel"));
    body->addWidget(labelWidget);
    auto* edit = new QPlainTextEdit(initial, &dialog);
    edit->setObjectName(QStringLiteral("editorDialogTextEdit"));
    edit->setMinimumHeight(170);
    body->addWidget(edit);
    auto* foot = dialog.buildFoot();
    auto* cancel = new QPushButton(QObject::tr("Cancel"), &dialog);
    cancel->setObjectName(QStringLiteral("editorDialogSecondaryButton"));
    auto* ok = new QPushButton(QObject::tr("OK"), &dialog);
    ok->setObjectName(QStringLiteral("editorDialogPrimaryButton"));
    ok->setDefault(true);
    foot->addWidget(cancel);
    foot->addWidget(ok);
    QObject::connect(cancel, &QPushButton::clicked, &dialog, &QDialog::reject);
    QObject::connect(ok, &QPushButton::clicked, &dialog, &QDialog::accept);
    edit->setFocus();
    const bool result = dialog.exec() == QDialog::Accepted;
    if (accepted) *accepted = result;
    return result ? edit->toPlainText() : QString();
}

QString requestEditorChoice(QWidget* parent, const QString& title, const QString& label,
                            const QStringList& items, int initialIndex, bool* accepted)
{
    EditorDialog dialog(parent, 420);
    dialog.setBodyMinimumHeight(200);
    dialog.buildHead(title);
    auto* body = dialog.bodyLayout();
    if (!label.isEmpty()) {
        auto* labelWidget = new QLabel(label, &dialog);
        labelWidget->setObjectName(QStringLiteral("editorDialogLabel"));
        body->addWidget(labelWidget);
    }
    auto* list = new QListWidget(&dialog);
    list->setObjectName(QStringLiteral("editorDialogChoiceList"));
    list->addItems(items);
    if (initialIndex >= 0 && initialIndex < list->count()) {
        list->setCurrentRow(initialIndex);
    }
    body->addWidget(list, 1);
    auto* foot = dialog.buildFoot();
    auto* cancel = new QPushButton(QObject::tr("Cancel"), &dialog);
    cancel->setObjectName(QStringLiteral("editorDialogSecondaryButton"));
    auto* ok = new QPushButton(QObject::tr("OK"), &dialog);
    ok->setObjectName(QStringLiteral("editorDialogPrimaryButton"));
    ok->setDefault(true);
    foot->addWidget(cancel);
    foot->addWidget(ok);
    QObject::connect(cancel, &QPushButton::clicked, &dialog, &QDialog::reject);
    QObject::connect(ok, &QPushButton::clicked, &dialog, &QDialog::accept);
    QObject::connect(list, &QListWidget::itemDoubleClicked, &dialog, [&dialog](QListWidgetItem*) {
        dialog.accept();
    });
    list->setFocus();
    const bool result = dialog.exec() == QDialog::Accepted;
    if (accepted) *accepted = result;
    return (result && list->currentItem()) ? list->currentItem()->text() : QString();
}

namespace {

class ColorField final : public QWidget {
public:
    explicit ColorField(QWidget* parent) : QWidget(parent) {
        setFixedHeight(164);
        setCursor(Qt::CrossCursor);
    }
    QColor color;
    int hue = 0;
    std::function<void()> changed;

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        const int h = height() - 24;
        QLinearGradient saturation(0, 0, width(), 0);
        saturation.setColorAt(0, Qt::white);
        saturation.setColorAt(1, QColor::fromHsv(hue, 255, 255));
        p.fillRect(0, 0, width(), h, saturation);
        QLinearGradient value(0, 0, 0, h);
        value.setColorAt(0, Qt::transparent);
        value.setColorAt(1, Qt::black);
        p.fillRect(0, 0, width(), h, value);
        QLinearGradient rainbow(0, 0, width(), 0);
        for (int i = 0; i <= 6; ++i)
            rainbow.setColorAt(i / 6.0, QColor::fromHsv(i * 60 % 360, 255, 255));
        p.fillRect(0, h + 9, width(), 12, rainbow);
        p.setRenderHint(QPainter::Antialiasing);
        const QPointF cursor(color.hsvSaturationF() * (width() - 1),
                             (1 - color.valueF()) * (h - 1));
        const int x = qRound(hue * (width() - 1) / 359.0);
        for (int i = 0; i < 2; ++i) {
            p.setPen(QPen(i ? Qt::white : Qt::black, i ? 2 : 4));
            p.drawEllipse(cursor, 5.0, 5.0);
            p.drawRoundedRect(QRect(x - 3, h + 7, 6, 16), 2, 2);
        }
    }
    void mousePressEvent(QMouseEvent* e) override {
        if (e->button() != Qt::LeftButton) return;
        pickingHue = e->position().y() >= height() - 20;
        pick(e->position());
    }
    void mouseMoveEvent(QMouseEvent* e) override {
        if (e->buttons().testFlag(Qt::LeftButton)) pick(e->position());
    }
private:
    bool pickingHue = false;
    void pick(const QPointF& pos) {
        const double x = qBound(0.0, pos.x() / qMax(1, width() - 1), 1.0);
        const double y = qBound(0.0, pos.y() / (height() - 25), 1.0);
        if (pickingHue) hue = qRound(359 * x);
        color.setHsv(hue, pickingHue ? color.hsvSaturation() : qRound(x * 255),
                     pickingHue ? color.value() : qRound((1 - y) * 255), color.alpha());
        changed();
    }
};

class ColorPopup final : public QFrame {
public:
    ColorPopup(QWidget* owner, QColor initial, const QString& title, bool alpha,
               std::function<void(const QColor&)> accept)
        : QFrame(owner->window(), Qt::Popup | Qt::FramelessWindowHint),
          anchor(owner), original(initial), commit(std::move(accept)) {
        setObjectName(QStringLiteral("editorColorPopup"));
        setFixedWidth(298);
        setAttribute(Qt::WA_DeleteOnClose);
        setAttribute(Qt::WA_NoMouseReplay);
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(12, 12, 12, 12);
        layout->setSpacing(8);
        auto* heading = new QHBoxLayout();
        heading->addWidget(new QLabel(title, this), 1);
        preview = new QLabel(this);
        preview->setFixedSize(68, 22);
        heading->addWidget(preview);
        layout->addLayout(heading);
        field = new ColorField(this);
        field->color = initial;
        field->hue = qMax(0, initial.hsvHue());
        field->changed = [this]() { sync(); };
        layout->addWidget(field);
        auto* row = new QHBoxLayout();
        row->setSpacing(4);
        for (int i = 0; i < (alpha ? 4 : 3); ++i) {
            auto* spin = channels[i] = new QSpinBox(this);
            spin->setRange(0, 255);
            spin->setButtonSymbols(QAbstractSpinBox::NoButtons);
            spin->setPrefix(QStringLiteral("RGBA").mid(i, 1) + QStringLiteral(" "));
            spin->setMinimumWidth(0);
            row->addWidget(spin, 1);
            connect(spin, &QSpinBox::valueChanged, this, [this](int) {
                if (updating) return;
                field->color.setRgb(channels[0]->value(), channels[1]->value(), channels[2]->value(),
                                    channels[3] ? channels[3]->value() : 255);
                sync();
            });
        }
        layout->addLayout(row);
        auto* footer = new QHBoxLayout();
        hex = new QLineEdit(this);
        hex->setMaxLength(7);
        hex->setToolTip(tr("Hexadecimal RGB"));
        connect(hex, &QLineEdit::textEdited, this, [this](QString text) {
            if (text.startsWith(QLatin1Char('#'))) text.remove(0, 1);
            const QColor c(QStringLiteral("#") + text);
            if (text.size() != 6 || !c.isValid()) return;
            const int a = field->color.alpha();
            field->color = c;
            field->color.setAlpha(a);
            sync(false);
        });
        connect(hex, &QLineEdit::editingFinished, this, [this]() {
            hex->setText(field->color.name().toUpper());
        });
        auto* reset = new QPushButton(tr("Reset"), this);
        auto* done = new QPushButton(tr("Done"), this);
        done->setObjectName(QStringLiteral("projectPrimaryButton"));
        footer->addWidget(hex, 1);
        footer->addWidget(reset);
        footer->addWidget(done);
        layout->addLayout(footer);
        connect(reset, &QPushButton::clicked, this, [this]() { field->color = original; sync(); });
        connect(done, &QPushButton::clicked, this, &QWidget::close);
        connect(hex, &QLineEdit::returnPressed, this, &QWidget::close);
        auto* escape = new QShortcut(QKeySequence(Qt::Key_Escape), this);
        escape->setContext(Qt::WidgetWithChildrenShortcut);
        connect(escape, &QShortcut::activated, this, [this]() { commit = {}; close(); });
        connect(owner, &QObject::destroyed, this, [this]() { commit = {}; close(); });
        sync();
    }
protected:
    void hideEvent(QHideEvent* e) override {
        QFrame::hideEvent(e);
        // A single commit avoids rebuilding the inspector on every drag step.
        if (anchor && commit && original.rgba() != field->color.rgba()) {
            QTimer::singleShot(0, anchor.data(), [apply = std::move(commit), result = field->color]() {
                apply(result);
            });
        }
        deleteLater();
    }
private:
    void sync(bool updateHex = true) {
        updating = true;
        const auto& c = field->color;
        if (c.hsvHue() >= 0) field->hue = c.hsvHue();
        channels[0]->setValue(c.red());
        channels[1]->setValue(c.green());
        channels[2]->setValue(c.blue());
        if (channels[3]) channels[3]->setValue(c.alpha());
        if (updateHex) hex->setText(c.name().toUpper());
        QPixmap sample(preview->size());
        sample.fill(Qt::white);
        QPainter p(&sample);
        for (int y = 0; y < sample.height(); y += 5)
            for (int x = 0; x < sample.width(); x += 5)
                if ((x + y) % 10) p.fillRect(x, y, 5, 5, QColor(175, 175, 175));
        p.fillRect(0, 0, 34, 22, original);
        p.fillRect(34, 0, 34, 22, c);
        p.end();
        preview->setPixmap(sample);
        field->update();
        updating = false;
    }
    QPointer<QWidget> anchor;
    QColor original;
    std::function<void(const QColor&)> commit;
    ColorField* field = nullptr;
    QLabel* preview = nullptr;
    QLineEdit* hex = nullptr;
    QSpinBox* channels[4]{};
    bool updating = false;
};

} // namespace

void selectEditorColor(const QColor& initial, QWidget* owner, const QString& title,
                       std::function<void(const QColor&)> onSelected, bool showAlpha)
{
    if (!owner || !onSelected) return;
    auto* popup = new ColorPopup(owner, initial.isValid() ? initial : QColor(Qt::white),
                                 title, showAlpha, std::move(onSelected));
    popup->adjustSize();
    const QRect screen = owner->screen()->availableGeometry().adjusted(6, 6, -6, -6);
    QPoint pos = owner->mapToGlobal(QPoint(0, owner->height() + 4));
    if (pos.y() + popup->height() > screen.bottom())
        pos.setY(owner->mapToGlobal(QPoint()).y() - popup->height() - 4);
    pos.setX(qMax(screen.left(), qMin(pos.x(), screen.right() - popup->width() + 1)));
    pos.setY(qMax(screen.top(), qMin(pos.y(), screen.bottom() - popup->height() + 1)));
    applyRoundedCorners(popup, 7);
    popup->move(pos);
    popup->show();
}

ads::CFloatingDockContainer* floatingWindowAncestor(QObject* object)
{
    auto* widget = qobject_cast<QWidget*>(object);
    while (widget) {
        if (auto* floating = qobject_cast<ads::CFloatingDockContainer*>(widget)) {
            return floating;
        }
        widget = widget->parentWidget();
    }
    return nullptr;
}

void applyWindowsFrameAttributes(QWidget* widget)
{
#ifdef _WIN32
    using DwmSetWindowAttributeFn = HRESULT(WINAPI*)(HWND, DWORD, LPCVOID, DWORD);
    constexpr DWORD kDwmWindowCornerPreference = 33;
    constexpr DWORD kDwmBorderColor = 34;
    constexpr DWORD kDwmCornerDoNotRound = 1;
    constexpr DWORD kDwmCornerRound = 2;
    constexpr DWORD kDwmColorNone = 0xFFFFFFFE;

    static HMODULE dwmModule = LoadLibraryW(L"dwmapi.dll");
    if (!dwmModule) {
        return;
    }
    const auto setWindowAttribute = reinterpret_cast<DwmSetWindowAttributeFn>(
        GetProcAddress(dwmModule, "DwmSetWindowAttribute"));
    if (!setWindowAttribute) {
        return;
    }

    const bool edgeToEdge = widget->isMaximized() || widget->isFullScreen();
    const DWORD cornerPreference = edgeToEdge ? kDwmCornerDoNotRound : kDwmCornerRound;
    const DWORD borderColor = edgeToEdge ? kDwmColorNone : RGB(21, 21, 21);
    const HWND window = reinterpret_cast<HWND>(widget->winId());
    setWindowAttribute(window, kDwmWindowCornerPreference, &cornerPreference, sizeof(cornerPreference));
    setWindowAttribute(window, kDwmBorderColor, &borderColor, sizeof(borderColor));
#else
    (void)widget;
#endif
}

} // namespace cakery
