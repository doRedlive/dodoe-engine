// do@Redlive

#include "dopch.h"

#include "ConsolePanel.h"

#include "presentation/console/ConsoleViewModel.h"

#include "ui/common/EditorIcons.h"
#include "ui/common/EditorWorkspaceContext.h"
#include "ui/common/QtStringInterop.h"

#include <QAbstractItemView>
#include <QClipboard>
#include <QComboBox>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLineEdit>
#include <QLabel>
#include <QItemSelectionModel>
#include <QListView>
#include <QAbstractListModel>
#include <QStyledItemDelegate>
#include <QBrush>
#include <QShortcut>
#include <QScrollBar>
#include <QToolButton>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>

namespace cakery {

namespace {

ConsoleLogLevel ToConsoleLogLevel(ConsoleEntryLevel level)
{
    switch (level) {
    case ConsoleEntryLevel::Trace: return ConsoleLogLevel::Trace;
    case ConsoleEntryLevel::Debug: return ConsoleLogLevel::Debug;
    case ConsoleEntryLevel::Info: return ConsoleLogLevel::Info;
    case ConsoleEntryLevel::Warning: return ConsoleLogLevel::Warning;
    case ConsoleEntryLevel::Error: return ConsoleLogLevel::Error;
    case ConsoleEntryLevel::Critical: return ConsoleLogLevel::Critical;
    }
    return ConsoleLogLevel::Info;
}

class ConsoleLineDelegate final : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override
    {
        QSize size = QStyledItemDelegate::sizeHint(option, index);
        size.setHeight(qMax(19, option.fontMetrics.height() + 4));
        return size;
    }
};

} // namespace

// Cache formatted rows separately from the producer. Local notifications
// precede backend logs, so a notification can insert into the middle.
class ConsoleRows final : public QAbstractListModel {
    struct Row {
        bool backend;
        UInt64 sequence;
        ConsoleEntryLevel level;
        QString message;
        QString display;
        bool operator==(const Row& rhs) const {
            return backend == rhs.backend && sequence == rhs.sequence;
        }
    };
    QList<Row> rows;
public:
    using QAbstractListModel::QAbstractListModel;
    int rowCount(const QModelIndex& parent = {}) const override {
        return parent.isValid() ? 0 : static_cast<int>(rows.size());
    }
    QVariant data(const QModelIndex& index, int role) const override {
        if (!index.isValid() || index.row() < 0 || index.row() >= rowCount()) return {};
        const auto& row = rows.at(index.row());
        if (role == Qt::DisplayRole) return row.display;
        if (role == Qt::EditRole)
            return ConsolePanel::levelName(ToConsoleLogLevel(row.level)) + QStringLiteral("  ") + row.message;
        if (role == Qt::UserRole || role == Qt::ToolTipRole) return row.message;
        if (role == Qt::ForegroundRole && row.level != ConsoleEntryLevel::Info)
            return QBrush(ConsolePanel::levelColor(ToConsoleLogLevel(row.level)));
        return {};
    }
    void sync(const ConsoleViewModel& source, const QString& needle, int filter) {
        QList<Row> next;
        next.reserve(static_cast<qsizetype>(source.localEntries().size() + source.backendEntries().size()));
        int cursor = 0;
        const auto collect = [&](const DynamicArray<ConsoleEntry>& entries, bool backend) {
            for (const auto& entry : entries) {
                const auto level = ToConsoleLogLevel(entry.level);
                if (filter >= 0 && filter != static_cast<int>(level)) continue;
                // A sequence changes when a repeated message is coalesced.
                // Reuse existing text even when a log falls off the front.
                while (cursor < rowCount() && ((!rows[cursor].backend && backend)
                       || (rows[cursor].backend == backend && rows[cursor].sequence < entry.sequence)))
                    ++cursor;
                if (cursor < rowCount() && rows[cursor].backend == backend
                    && rows[cursor].sequence == entry.sequence) {
                    const Row& cached = rows[cursor++];
                    if (needle.isEmpty() || cached.message.contains(needle, Qt::CaseInsensitive))
                        next.push_back(cached);
                    continue;
                }
                QString message = ToQString(entry.message);
                if (!entry.source.empty()) message.prepend(QStringLiteral("[%1] ").arg(ToQString(entry.source)));
                if (!needle.isEmpty() && !message.contains(needle, Qt::CaseInsensitive)) continue;
                // One preview line per record. The detail pane and Copy keep
                // the original whitespace, including multiline stack traces.
                QString preview = message;
                preview.replace(QLatin1Char('\r'), QLatin1Char(' '));
                preview.replace(QLatin1Char('\n'), QLatin1Char(' '));
                next.push_back({backend, entry.sequence, entry.level, message,
                                ConsolePanel::levelName(level) + QStringLiteral("  ") + preview});
            }
        };
        collect(source.localEntries(), false);
        collect(source.backendEntries(), true);
        int first = 0;
        int oldEnd = rowCount();
        int newEnd = static_cast<int>(next.size());
        while (first < oldEnd && first < newEnd && rows[first] == next[first]) ++first;
        // Preserve current/selected indexes when the bounded log rolls over.
        if (first < oldEnd && first < newEnd && rows[first].backend == next[first].backend
            && rows[first].sequence < next[first].sequence) {
            int keep = first;
            while (keep < oldEnd && rows[keep].backend == next[first].backend
                   && rows[keep].sequence < next[first].sequence) ++keep;
            if (keep < oldEnd && rows[keep] == next[first]) {
                beginRemoveRows({}, first, keep - 1);
                rows.remove(first, keep - first);
                endRemoveRows();
                oldEnd = rowCount();
                while (first < oldEnd && first < newEnd && rows[first] == next[first]) ++first;
            }
        }
        while (oldEnd > first && newEnd > first && rows[oldEnd-1] == next[newEnd-1]) {
            --oldEnd;
            --newEnd;
        }
        if (oldEnd > first) {
            beginRemoveRows({}, first, oldEnd - 1);
            rows.remove(first, oldEnd - first);
            endRemoveRows();
        }
        if (newEnd > first) {
            beginInsertRows({}, first, newEnd - 1);
            rows = std::move(next);
            endInsertRows();
        }
    }
};

ConsolePanel::~ConsolePanel() = default;

ConsolePanel::ConsolePanel(EditorWorkspaceContext& context, QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(6, 4, 6, 3);
    layout->setSpacing(3);

    auto* tools = new QWidget(this);
    tools->setObjectName(QStringLiteral("consoleToolbar"));
    auto* toolsLayout = new QHBoxLayout(tools);
    toolsLayout->setContentsMargins(0, 0, 0, 0);
    toolsLayout->setSpacing(6);

    m_search = new QLineEdit(tools);
    m_search->setObjectName(QStringLiteral("consoleSearch"));
    m_search->setPlaceholderText(tr("Search logs..."));
    m_search->setClearButtonEnabled(true);
    m_search->setMaximumWidth(380);
    m_search->setMinimumWidth(64);
    toolsLayout->addWidget(m_search, 1);

    m_levelFilter = new QComboBox(tools);
    m_levelFilter->setObjectName(QStringLiteral("consoleLevelFilter"));
    m_levelFilter->addItem(tr("All levels"), -1);
    for (int level = static_cast<int>(ConsoleLogLevel::Trace);
         level <= static_cast<int>(ConsoleLogLevel::Critical); ++level) {
        m_levelFilter->addItem(levelName(static_cast<ConsoleLogLevel>(level)), level);
    }
    toolsLayout->addWidget(m_levelFilter);
    toolsLayout->addStretch(2);

    auto* copy = new QToolButton(tools);
    copy->setObjectName(QStringLiteral("consoleToolButton"));
    copy->setIcon(editorThemedIcon(QStringLiteral("copy.svg")));
    copy->setToolTip(tr("Copy selected logs"));
    toolsLayout->addWidget(copy);

    auto* clear = new QToolButton(tools);
    clear->setObjectName(QStringLiteral("consoleToolButton"));
    clear->setIcon(editorThemedIcon(QStringLiteral("trash.svg")));
    clear->setToolTip(tr("Clear logs"));
    toolsLayout->addWidget(clear);
    layout->addWidget(tools);

    m_list = new QListView(this);
    m_rows = new ConsoleRows(m_list);
    m_list->setModel(m_rows);
    m_list->setItemDelegate(new ConsoleLineDelegate(m_list));
    m_list->setUniformItemSizes(true);
    m_list->setWordWrap(false);
    m_list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_list->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_list->setObjectName(QStringLiteral("consoleList"));
    m_list->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_list->setTextElideMode(Qt::ElideNone);
    layout->addWidget(m_list, 1);

    connect(m_search, &QLineEdit::textChanged, this, [this]() { refresh(); });
    connect(m_levelFilter, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this]() { refresh(); });
    connect(copy, &QToolButton::clicked, this, &ConsolePanel::copySelection);
    connect(clear, &QToolButton::clicked, this, &ConsolePanel::clearEntries);
    auto* copyShortcut = new QShortcut(QKeySequence::Copy, m_list);
    copyShortcut->setContext(Qt::WidgetWithChildrenShortcut);
    connect(copyShortcut, &QShortcut::activated, this, &ConsolePanel::copySelection);

    m_detail = new QLabel(this);
    m_detail->hide();
    m_detail->setObjectName(QStringLiteral("consoleDetail"));
    m_detail->setWordWrap(true);
    m_detail->setMaximumHeight(72);
    m_detail->setTextFormat(Qt::PlainText);
    m_detail->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(m_detail);
    const auto showDetails = [this]() {
        const auto index = m_list->currentIndex();
        const bool selected = index.isValid() && m_list->selectionModel()->isSelected(index);
        const auto message = selected ? index.data(Qt::UserRole).toString() : QString();
        m_detail->setText(message);
        m_detail->setVisible(!message.isEmpty());
    };
    connect(m_list->selectionModel(), &QItemSelectionModel::currentChanged, this, showDetails);
    connect(m_list->selectionModel(), &QItemSelectionModel::selectionChanged, this, showDetails);

    m_viewModel = create_scope<ConsoleViewModel>(context.session());
    m_viewModelConnection = ScopedConnection(
        m_viewModel->changed,
        m_viewModel->changed.connect([this]() { onViewModelChanged(); }));
    m_refreshTimer = new QTimer(this);
    m_refreshTimer->setInterval(250);
    connect(m_refreshTimer, &QTimer::timeout, this, &ConsolePanel::syncBackendLogs);
    m_refreshTimer->start();
    onViewModelChanged();
}

void ConsolePanel::onViewModelChanged()
{
    if (m_refreshPending) return;
    m_refreshPending = true;
    QTimer::singleShot(0, this, [this]() {
        m_refreshPending = false;
        refresh();
    });
}

void ConsolePanel::append(ConsoleLogLevel level, const QString& message, const QString& source)
{
    if (message.trimmed().isEmpty()) {
        return;
    }
    m_viewModel->append(static_cast<ConsoleEntryLevel>(level), ToDodoeString(message),
                        ToDodoeString(source));
}

void ConsolePanel::refresh()
{
    QScrollBar* scrollbar = m_list->verticalScrollBar();
    const bool atBottom = scrollbar->value() >= scrollbar->maximum() - 4;
    const int scrollPosition = scrollbar->value();

    const QString needle = m_search->text().trimmed();
    const int selectedLevel = m_levelFilter->currentData().toInt();
    m_rows->sync(*m_viewModel, needle, selectedLevel);

    if (atBottom) {
        QTimer::singleShot(0, this, [this]() {
            QScrollBar* bar = m_list->verticalScrollBar();
            bar->setValue(bar->maximum());
        });
    } else {
        scrollbar->setValue(scrollPosition);
    }
}

void ConsolePanel::syncBackendLogs()
{
    m_viewModel->pollBackend();
}

void ConsolePanel::copySelection()
{
    QStringList lines;
    auto selected = m_list->selectionModel()->selectedRows();
    std::sort(selected.begin(), selected.end(), [](const QModelIndex& a, const QModelIndex& b) {
        return a.row() < b.row();
    });
    for (const QModelIndex& item : selected) {
        lines.push_back(item.data(Qt::EditRole).toString());
    }
    if (!lines.isEmpty()) {
        QGuiApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    }
}

void ConsolePanel::clearEntries()
{
    m_viewModel->clear();
}

QString ConsolePanel::levelName(ConsoleLogLevel level)
{
    switch (level) {
    case ConsoleLogLevel::Trace: return QStringLiteral("TRACE");
    case ConsoleLogLevel::Debug: return QStringLiteral("DEBUG");
    case ConsoleLogLevel::Info: return QStringLiteral("INFO");
    case ConsoleLogLevel::Warning: return QStringLiteral("WARN");
    case ConsoleLogLevel::Error: return QStringLiteral("ERROR");
    case ConsoleLogLevel::Critical: return QStringLiteral("CRITICAL");
    }
    return QStringLiteral("LOG");
}

QColor ConsolePanel::levelColor(ConsoleLogLevel level)
{
    switch (level) {
    case ConsoleLogLevel::Trace: return QColor(QStringLiteral("#6272a4"));
    case ConsoleLogLevel::Debug: return QColor(QStringLiteral("#8be9fd"));
    case ConsoleLogLevel::Info: return QColor(QStringLiteral("#f8f8f2"));
    case ConsoleLogLevel::Warning: return QColor(QStringLiteral("#f1fa8c"));
    case ConsoleLogLevel::Error: return QColor(QStringLiteral("#ff5555"));
    case ConsoleLogLevel::Critical: return QColor(QStringLiteral("#ff79c6"));
    }
    return QColor(QStringLiteral("#f8f8f2"));
}

} // namespace cakery
