// do@Redlive

#include "dopch.h"

#include "HierarchyPanel.h"

#include "presentation/hierarchy/HierarchyViewModel.h"
#include "core/document/EditorDocumentModel.h"
#include "ui/common/EditorWorkspaceContext.h"
#include "ui/common/QtStringInterop.h"
#include "ui/common/EditorIcons.h"
#include "ui/common/EntityIcon.h"

#include <QAbstractItemView>
#include <QDir>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QPen>
#include <QScrollBar>
#include <QShortcut>
#include <QSignalBlocker>
#include <QStyle>
#include <QStyleOptionViewItem>
#include <QStyledItemDelegate>
#include <QTimer>
#include <QMouseEvent>
#include <QCursor>
#include <QPersistentModelIndex>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QToolButton>

#include <algorithm>
#include <filesystem>
#include <functional>
#include <system_error>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace cakery {

namespace {

void DrawTreeBranchIndicator(const QTreeWidget* tree, QPainter* painter, const QRect& rect,
                             const QModelIndex& index)
{
    painter->save();
    painter->fillRect(rect, tree->palette().color(QPalette::Base));
    if (!tree->model()->hasChildren(index)) {
        painter->restore();
        return;
    }

    const int centerX = rect.right() - tree->indentation() / 2;
    const int centerY = rect.center().y();
    QPainterPath path;
    if (tree->isExpanded(index)) {
        path.moveTo(centerX - 4, centerY - 2);
        path.lineTo(centerX, centerY + 2);
        path.lineTo(centerX + 4, centerY - 2);
    } else {
        path.moveTo(centerX - 2, centerY - 4);
        path.lineTo(centerX + 2, centerY);
        path.lineTo(centerX - 2, centerY + 4);
    }
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(QPen(tree->palette().color(QPalette::Text), 1.5,
                         Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter->drawPath(path);
    painter->restore();
}

UInt64 ItemUuid(QTreeWidgetItem* item) {
    return item ? item->data(0, Qt::UserRole).toString().toULongLong() : 0;
}

class HierarchyItemDelegate final : public QStyledItemDelegate {
public:
    explicit HierarchyItemDelegate(QObject* parent) : QStyledItemDelegate(parent) {}
    QPersistentModelIndex hovered;

    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override
    {
        QStyleOptionViewItem item(option);
        item.state &= ~QStyle::State_HasFocus;
        item.state.setFlag(QStyle::State_MouseOver, hovered == index);
        QStyledItemDelegate::paint(painter, item, index);
    }
};

class HierarchyTree final : public QTreeWidget {
public:
    using ReparentCallback = std::function<void(UInt64, UInt64)>;

    explicit HierarchyTree(ReparentCallback callback, QWidget* parent = nullptr)
        : QTreeWidget(parent), m_reparentCallback(std::move(callback))
    {
        m_delegate = new HierarchyItemDelegate(this);
        setItemDelegate(m_delegate);
    }

protected:
    void mouseMoveEvent(QMouseEvent* event) override
    {
        trackHover(event->position().toPoint());
        QTreeWidget::mouseMoveEvent(event);
    }

    bool viewportEvent(QEvent* event) override
    {
        if (event->type() == QEvent::Leave) trackHover(QPoint(-1, -1));
        if (event->type() == QEvent::Enter) trackHover(viewport()->mapFromGlobal(QCursor::pos()));
        return QTreeWidget::viewportEvent(event);
    }

    void scrollContentsBy(int dx, int dy) override
    {
        QTreeWidget::scrollContentsBy(dx, dy);
        // A stationary mouse generates no mouseMove when rows scroll beneath it.
        if (viewport()->underMouse()) trackHover(viewport()->mapFromGlobal(QCursor::pos()));
    }

    void drawBranches(QPainter* painter, const QRect& rect, const QModelIndex& index) const override
    {
        DrawTreeBranchIndicator(this, painter, rect, index);
    }

    void dropEvent(QDropEvent* event) override
    {
        const QList<QTreeWidgetItem*> selected = selectedItems();
        QTreeWidgetItem* source = selected.isEmpty() ? nullptr : selected.first();
        QTreeWidgetItem* target = itemAt(event->position().toPoint());
        if (!source || source == target) {
            event->ignore();
            return;
        }
        const UInt64 child = ItemUuid(source);
        const UInt64 parent = ItemUuid(target);
        if (child == 0) {
            event->ignore();
            return;
        }
        event->setDropAction(Qt::MoveAction);
        event->accept();
        if (m_reparentCallback) {
            const ReparentCallback callback = m_reparentCallback;
            QTimer::singleShot(0, this, [callback, child, parent]() {
                callback(child, parent);
            });
        }
    }

private:
    void trackHover(const QPoint& pos)
    {
        const QModelIndex next = indexAt(pos);
        if (!m_delegate || m_delegate->hovered == next) return;
        auto& hovered = m_delegate->hovered;
        if (hovered.isValid()) viewport()->update(visualRect(hovered));
        hovered = next;
        if (hovered.isValid()) viewport()->update(visualRect(hovered));
    }
    HierarchyItemDelegate* m_delegate = nullptr;
    ReparentCallback m_reparentCallback;
};

} // namespace

HierarchyPanel::HierarchyPanel(EditorWorkspaceContext& context, QWidget* parent)
    : QWidget(parent),
      m_context(context),
      m_viewModel(create_scope<HierarchyViewModel>(
          context.documents(), context.selection(), context.assets(), context.events()))
{
    auto* layout = new QVBoxLayout(this);
    setObjectName(QStringLiteral("hierarchyPanel"));
    layout->setContentsMargins(6, 6, 6, 4);
    layout->setSpacing(4);

    m_filter = new QLineEdit(this);
    m_filter->setObjectName(QStringLiteral("hierarchySearch"));
    m_filter->setPlaceholderText(tr("Search hierarchy..."));
    m_filter->setClearButtonEnabled(true);
    auto* searchRow = new QHBoxLayout();
    searchRow->setSpacing(6);
    searchRow->addWidget(m_filter, 1);
    auto* create = new QToolButton(this);
    create->setIcon(editorThemedIcon(QStringLiteral("plus.svg")));
    create->setToolTip(tr("Create GameObject"));
    connect(create, &QToolButton::clicked, this, &HierarchyPanel::onCreateEntity);
    searchRow->addWidget(create);
    layout->addLayout(searchRow);

    m_tree = new HierarchyTree(
        [this](UInt64 uuid, UInt64 parent) { onReparentEntity(uuid, parent); }, this);
    m_tree->setHeaderHidden(true);
    m_tree->setObjectName(QStringLiteral("hierarchyTree"));
    m_tree->setIndentation(14);
    m_tree->setIconSize(QSize(16, 16));
    m_tree->setUniformRowHeights(true);
    m_tree->setMouseTracking(true);
    m_tree->viewport()->setAttribute(Qt::WA_Hover);
    m_tree->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_tree->setEditTriggers(QAbstractItemView::EditKeyPressed);
    m_tree->setContextMenuPolicy(Qt::CustomContextMenu);
    m_tree->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_tree->setDragEnabled(true);
    m_tree->setAcceptDrops(true);
    m_tree->setDropIndicatorShown(true);
    m_tree->setDragDropMode(QAbstractItemView::InternalMove);
    m_tree->setRootIsDecorated(true);
    layout->addWidget(m_tree);

    connect(m_tree, &QTreeWidget::itemSelectionChanged, this, &HierarchyPanel::onTreeSelectionChanged);
    connect(m_tree, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem*, int) {
        emit inspectSelectionRequested();
    });
    connect(m_tree, &QTreeWidget::itemChanged, this, &HierarchyPanel::onItemEdited);
    connect(m_tree, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem*, int) {
        emit frameSelectionRequested();
    });
    connect(m_tree, &QTreeWidget::customContextMenuRequested, this, &HierarchyPanel::onContextMenu);
    connect(m_filter, &QLineEdit::textChanged, this, [this](const QString&) { applyFilter(); });
    connect(m_tree, &QTreeWidget::itemExpanded, this, [this](QTreeWidgetItem* item) {
        if (item) {
            m_context.panelState().setHierarchyExpanded(sceneStateKey(), ItemUuid(item), true);
        }
    });
    connect(m_tree, &QTreeWidget::itemCollapsed, this, [this](QTreeWidgetItem* item) {
        if (item) {
            m_context.panelState().setHierarchyExpanded(sceneStateKey(), ItemUuid(item), false);
        }
    });

    const auto addShortcut = [this](const QKeySequence& key, auto&& slot) {
        auto* shortcut = new QShortcut(key, m_tree);
        shortcut->setContext(Qt::WidgetShortcut);
        connect(shortcut, &QShortcut::activated, this, slot);
    };
    addShortcut(Qt::Key_Delete, &HierarchyPanel::onDeleteEntity);
    addShortcut(Qt::Key_F2, &HierarchyPanel::onRenameSelected);
    addShortcut(QKeySequence::Copy, &HierarchyPanel::onCopyEntities);
    addShortcut(QKeySequence::Cut, &HierarchyPanel::onCutEntities);
    addShortcut(QKeySequence::Paste, &HierarchyPanel::onPasteEntities);
    addShortcut(Qt::CTRL | Qt::Key_D, &HierarchyPanel::onDuplicateEntities);
    addShortcut(QKeySequence::SelectAll, &HierarchyPanel::onSelectAll);
    addShortcut(Qt::Key_F, [this]() { emit frameSelectionRequested(); });

    m_viewModelSubscription = ScopedConnection(
        m_viewModel->changed, m_viewModel->changed.connect([this]() { refresh(); }));
    m_selectionSubscription = ScopedConnection(
        m_viewModel->selectionChanged, m_viewModel->selectionChanged.connect([this]() {
            refreshSelection();
        }));
    refresh();
}

HierarchyPanel::~HierarchyPanel() = default;

QString HierarchyPanel::sceneStateKey() const
{
    const auto& documents = m_context.documentModel();
    if (documents.hasDocument() && !documents.path().empty()) {
        return ToQString(documents.path().string());
    }
    return QStringLiteral("untitled");
}

void HierarchyPanel::refresh()
{
    const int scrollPosition = m_tree->verticalScrollBar()->value();
    const QString sceneKey = sceneStateKey();

    UnorderedSet<UInt64> expanded;
    UnorderedMap<UInt64, QTreeWidgetItem*> existing;
    for (QTreeWidgetItemIterator it(m_tree); *it; ++it) {
        const UInt64 uuid = ItemUuid(*it);
        existing[uuid] = *it;
        if ((*it)->isExpanded()) {
            expanded.insert(uuid);
        }
    }

    QSignalBlocker blocker(m_tree);
    m_items.clear();
    UnorderedSet<UInt64> seen;
    QHash<EntityKind, QIcon> icons;

    const auto detachItem = [this](QTreeWidgetItem* item) {
        if (!item) {
            return;
        }
        if (QTreeWidgetItem* parent = item->parent()) {
            const int index = parent->indexOfChild(item);
            if (index >= 0) {
                parent->takeChild(index);
            }
        } else {
            const int index = m_tree->indexOfTopLevelItem(item);
            if (index >= 0) {
                m_tree->takeTopLevelItem(index);
            }
        }
    };

    const std::function<void(const HierarchyNode&, QTreeWidgetItem*, int)> syncNode =
        [&](const HierarchyNode& node, QTreeWidgetItem* parentItem, int index) {
            seen.insert(node.uuid);
            QTreeWidgetItem* item = nullptr;
            const auto found = existing.find(node.uuid);
            const bool created = found == existing.end();
            if (!created) {
                item = found->second;
            } else {
                item = parentItem ? new QTreeWidgetItem() : new QTreeWidgetItem(m_tree);
                item->setData(0, Qt::UserRole, QString::number(node.uuid));
                item->setFlags(item->flags() | Qt::ItemIsEditable | Qt::ItemIsDragEnabled | Qt::ItemIsDropEnabled);
                item->setSelected(m_viewModel->isSelected(node.uuid));
            }

            // Move the item to the correct parent and position.
            if ((!created && item->parent() != parentItem)
                || (created && parentItem && item->parent() != parentItem)) {
                detachItem(item);
            }
            if (parentItem) {
                const int currentIndex = parentItem->indexOfChild(item);
                if (currentIndex != index) {
                    if (currentIndex >= 0) {
                        parentItem->takeChild(currentIndex);
                    }
                    parentItem->insertChild(qBound(0, index, parentItem->childCount()), item);
                }
            } else {
                const int currentIndex = m_tree->indexOfTopLevelItem(item);
                if (currentIndex != index) {
                    if (currentIndex >= 0) {
                        m_tree->takeTopLevelItem(currentIndex);
                    }
                    m_tree->insertTopLevelItem(qBound(0, index, m_tree->topLevelItemCount()), item);
                }
            }

            auto& icon = icons[node.kind];
            if (icon.isNull()) icon = entityIcon(node.kind);
            if (created || item->icon(0).cacheKey() != icon.cacheKey()) {
                item->setIcon(0, icon);
            }
            m_items.insert(node.uuid, item);
            if (item->text(0) != ToQString(node.name)) {
                item->setText(0, ToQString(node.name));
            }
            bool nodeExpanded = expanded.contains(node.uuid);
            bool storedExpanded = false;
            if (m_context.panelState().hierarchyExpanded(sceneKey, node.uuid, storedExpanded)) {
                nodeExpanded = storedExpanded;
            }
            if (item->isExpanded() != nodeExpanded) {
                item->setExpanded(nodeExpanded);
            }

            for (int i = 0; i < static_cast<int>(node.children.size()); ++i) {
                syncNode(node.children[static_cast<Size_t>(i)], item, i);
            }
        };

    const DynamicArray<HierarchyNode>& roots = m_viewModel->snapshot().roots;
    for (int i = 0; i < static_cast<int>(roots.size()); ++i) {
        syncNode(roots[static_cast<Size_t>(i)], nullptr, i);
    }

    // Delete stale items deepest-first so parents still have valid pointers.
    DynamicArray<QTreeWidgetItem*> stale;
    for (auto it = existing.begin(); it != existing.end(); ++it) {
        if (!seen.contains(it->first)) {
            stale.push_back(it->second);
        }
    }
    const auto itemDepth = [](QTreeWidgetItem* item) {
        int depth = 0;
        while (item && item->parent()) {
            item = item->parent();
            ++depth;
        }
        return depth;
    };
    std::sort(stale.begin(), stale.end(), [&itemDepth](QTreeWidgetItem* a, QTreeWidgetItem* b) {
        return itemDepth(a) > itemDepth(b);
    });
    for (QTreeWidgetItem* item : stale) {
        detachItem(item);
        delete item;
    }

    refreshSelection();
    blocker.unblock();

    applyFilter();
    m_tree->verticalScrollBar()->setValue(scrollPosition);
}

void HierarchyPanel::applyFilter()
{
    const QString needle = m_filter ? m_filter->text().trimmed() : QString();
    QSignalBlocker blocker(m_tree);
    for (int i = 0; i < m_tree->topLevelItemCount(); ++i) {
        filterItem(m_tree->topLevelItem(i), needle);
    }
}

bool HierarchyPanel::filterItem(QTreeWidgetItem* item, const QString& needle)
{
    if (!item) {
        return false;
    }
    bool childVisible = false;
    for (int i = 0; i < item->childCount(); ++i) {
        childVisible = filterItem(item->child(i), needle) || childVisible;
    }
    const bool visible = needle.isEmpty() ||
        item->text(0).contains(needle, Qt::CaseInsensitive) || childVisible;
    item->setHidden(!visible);
    if (childVisible && !needle.isEmpty()) {
        item->setExpanded(true);
    }
    return visible;
}

void HierarchyPanel::refreshSelection()
{
    QSignalBlocker blocker(m_tree);
    QTreeWidgetItem* firstSelected = nullptr;
    for (auto* item : m_tree->selectedItems()) {
        if (!m_viewModel->isSelected(ItemUuid(item))) item->setSelected(false);
    }
    for (const auto uuid : m_viewModel->selection()) {
        auto* item = m_items.value(uuid, nullptr);
        if (!item) continue;
        if (!item->isSelected()) item->setSelected(true);
        if (!firstSelected) firstSelected = item;
    }
    if (firstSelected && !m_tree->hasFocus()) m_tree->scrollToItem(firstSelected, QAbstractItemView::EnsureVisible);
    blocker.unblock();
}

void HierarchyPanel::onTreeSelectionChanged()
{
    QList<QTreeWidgetItem*> items = m_tree->selectedItems();
    if (items.isEmpty()) {
        m_viewModel->clearSelection();
        return;
    }
    DynamicArray<UInt64> selected;
    selected.reserve(static_cast<Size_t>(items.size()));
    for (QTreeWidgetItem* item : items) {
        const UInt64 uuid = ItemUuid(item);
        if (uuid != 0) {
            selected.push_back(uuid);
        }
    }
    m_viewModel->select(selected);
}

void HierarchyPanel::onSelectAll()
{
    QSignalBlocker blocker(m_tree);
    for (QTreeWidgetItemIterator it(m_tree); *it; ++it) {
        if (!(*it)->isHidden()) {
            (*it)->setSelected(true);
        }
    }
    blocker.unblock();
    onTreeSelectionChanged();
}

void HierarchyPanel::onItemEdited(QTreeWidgetItem* item, int column)
{
    if (column != 0 || !item) {
        return;
    }
    const UInt64 uuid = ItemUuid(item);
    const QString name = item->text(0);
    QTimer::singleShot(0, this, [this, uuid, name]() {
        m_viewModel->renameEntity(uuid, ToDodoeString(name));
    });
}

void HierarchyPanel::onContextMenu(const QPoint& pos)
{
    QTreeWidgetItem* item = m_tree->itemAt(pos);
    if (item) {
        if (!item->isSelected()) {
            m_tree->clearSelection();
            m_tree->setCurrentItem(item);
            item->setSelected(true);
        }
    } else {
        m_tree->clearSelection();
        m_tree->setCurrentItem(nullptr);
    }
    QMenu menu(this);
    QAction* create = menu.addAction(tr("Create GameObject"));
    QAction* newTilemap = menu.addAction(tr("New Tilemap..."));
    QAction* createChild = nullptr;
    QAction* cut = nullptr;
    QAction* copy = nullptr;
    QAction* paste = nullptr;
    QAction* duplicate = nullptr;
    QAction* saveAsPrefab = nullptr;
    QAction* rename = nullptr;
    QAction* remove = nullptr;
    QAction* moveToRoot = nullptr;
    if (item) {
        menu.addSeparator();
        createChild = menu.addAction(tr("Create Child GameObject"));
        menu.addSeparator();
        cut = menu.addAction(tr("Cut"));
        copy = menu.addAction(tr("Copy"));
        duplicate = menu.addAction(tr("Duplicate"));
        menu.addSeparator();
        saveAsPrefab = menu.addAction(tr("Save As Prefab..."));
        rename = menu.addAction(tr("Rename"));
        moveToRoot = menu.addAction(tr("Move to Root"));
        remove = menu.addAction(tr("Delete"));
    }
    if (m_viewModel->hasClipboard()) {
        if (!item) {
            menu.addSeparator();
        }
        paste = menu.addAction(tr("Paste"));
    }

    QAction* chosen = menu.exec(m_tree->viewport()->mapToGlobal(pos));
    if (!chosen) {
        return;
    }
    if (chosen == create) {
        onCreateEntity();
    } else if (chosen == newTilemap) {
        emit newTilemapRequested();
    } else if (chosen == createChild) {
        onCreateChildEntity(ItemUuid(item));
    } else if (chosen == cut) {
        onCutEntities();
    } else if (chosen == copy) {
        onCopyEntities();
    } else if (chosen == paste) {
        onPasteEntities();
    } else if (chosen == duplicate) {
        onDuplicateEntities();
    } else if (chosen == saveAsPrefab) {
        onSaveAsPrefab();
    } else if (chosen == rename) {
        onRenameSelected();
    } else if (chosen == moveToRoot) {
        onMoveToRoot();
    } else if (chosen == remove) {
        onDeleteEntity();
    }
}

void HierarchyPanel::onCreateEntity()
{
    m_viewModel->createEntity(ToDodoeString(tr("New GameObject")));
}

void HierarchyPanel::onCreateChildEntity(UInt64 parentUuid)
{
    m_viewModel->createChildEntity(ToDodoeString(tr("New GameObject")), parentUuid);
}

void HierarchyPanel::onDeleteEntity()
{
    QList<QTreeWidgetItem*> items = m_tree->selectedItems();
    if (items.isEmpty()) {
        return;
    }
    DynamicArray<UInt64> uuids;
    uuids.reserve(static_cast<Size_t>(items.size()));
    for (QTreeWidgetItem* item : items) {
        const UInt64 uuid = ItemUuid(item);
        if (uuid != 0) uuids.push_back(uuid);
    }
    m_viewModel->deleteEntities(uuids);
}

void HierarchyPanel::onMoveToRoot()
{
    DynamicArray<UInt64> uuids;
    for (QTreeWidgetItem* item : m_tree->selectedItems()) {
        const UInt64 uuid = ItemUuid(item);
        if (uuid != 0) uuids.push_back(uuid);
    }
    m_viewModel->moveToRoot(uuids);
}

void HierarchyPanel::onRenameSelected()
{
    QTreeWidgetItem* current = m_tree->currentItem();
    if (current) {
        m_tree->editItem(current, 0);
    }
}

void HierarchyPanel::onCopyEntities()
{
    DynamicArray<UInt64> uuids;
    for (QTreeWidgetItem* item : m_tree->selectedItems()) {
        const UInt64 uuid = ItemUuid(item);
        if (uuid != 0) uuids.push_back(uuid);
    }
    m_viewModel->copyEntities(uuids);
}

void HierarchyPanel::onCutEntities()
{
    DynamicArray<UInt64> uuids;
    for (QTreeWidgetItem* item : m_tree->selectedItems()) {
        const UInt64 uuid = ItemUuid(item);
        if (uuid != 0) uuids.push_back(uuid);
    }
    m_viewModel->cutEntities(uuids);
}

void HierarchyPanel::onPasteEntities()
{
    m_viewModel->pasteEntities();
}

void HierarchyPanel::onDuplicateEntities()
{
    DynamicArray<UInt64> uuids;
    for (QTreeWidgetItem* item : m_tree->selectedItems()) {
        const UInt64 uuid = ItemUuid(item);
        if (uuid != 0) uuids.push_back(uuid);
    }
    m_viewModel->duplicateEntities(uuids);
}

void HierarchyPanel::onSaveAsPrefab()
{
    QTreeWidgetItem* current = m_tree->currentItem();
    const UInt64 uuid = ItemUuid(current);
    if (uuid == 0) {
        return;
    }
    const FsPath assetRoot = m_viewModel->assetRoot();
    QString suggested;
    if (!assetRoot.empty()) {
        suggested = QDir(ToQString(assetRoot.string())).filePath(
            current->text(0) + QStringLiteral(".prefab"));
    }
    const QString path = QFileDialog::getSaveFileName(
        this, tr("Save As Prefab"), suggested, tr("Prefab (*.prefab)"));
    if (path.isEmpty()) {
        return;
    }
    if (!m_viewModel->exportPrefab(uuid, ToDodoeString(path))) {
        QMessageBox::warning(this, tr("Save As Prefab"),
                             tr("Could not export the selected GameObject as a prefab."));
    }
}

void HierarchyPanel::onReparentEntity(UInt64 uuid, UInt64 newParent)
{
    m_viewModel->reparentEntity(uuid, newParent);
}

} // namespace cakery
