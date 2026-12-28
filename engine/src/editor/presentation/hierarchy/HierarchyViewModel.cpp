// do@Redlive

#include "dopch.h"

#include "HierarchyViewModel.h"

#include "core/application/AssetController.h"
#include "core/application/DocumentController.h"
#include "core/application/SelectionController.h"
#include "core/document/EditorDocumentModel.h"

#include <filesystem>
#include <system_error>
#include <utility>

namespace cakery {

namespace {

bool sameHierarchyNodes(const DynamicArray<HierarchyNode>& a, const DynamicArray<HierarchyNode>& b)
{
    if (a.size() != b.size()) {
        return false;
    }
    for (Size_t i = 0; i < a.size(); ++i) {
        if (a[i].uuid != b[i].uuid || a[i].name != b[i].name || a[i].kind != b[i].kind) {
            return false;
        }
        if (!sameHierarchyNodes(a[i].children, b[i].children)) {
            return false;
        }
    }
    return true;
}

} // namespace

HierarchyViewModel::HierarchyViewModel(DocumentController& documents,
                                       SelectionController& selection,
                                       AssetController& assets, DomainEventBus& events)
    : m_documents(documents), m_selection(selection), m_assets(assets), m_events(events)
{
    m_documentSubscription = m_events.subscribe<DocumentChangedEvent>(
        [this](const DocumentChangedEvent&) { rebuildSnapshot(); });
    m_selectionSubscription = m_events.subscribe<SelectionChangedEvent>(
        [this](const SelectionChangedEvent&) { selectionChanged.fire(); });
    rebuildSnapshot();
}

HierarchyViewModel::~HierarchyViewModel() = default;

bool HierarchyViewModel::isSelected(UInt64 uuid) const
{
    return m_selection.isSelected(uuid);
}

const DynamicArray<UInt64>& HierarchyViewModel::selection() const
{
    return m_selection.selectedAll();
}

void HierarchyViewModel::select(const DynamicArray<UInt64>& uuids)
{
    m_selection.selectMany(uuids);
}

void HierarchyViewModel::clearSelection()
{
    m_selection.clear();
}

UInt64 HierarchyViewModel::createEntity(const String& name)
{
    return m_documents.createEntity(name);
}

UInt64 HierarchyViewModel::createChildEntity(const String& name, UInt64 parentUuid)
{
    EditorDocumentModel& model = m_documents.documentModel();
    model.beginBatch();
    const UInt64 childUuid = m_documents.createEntity(name);
    if (childUuid != 0 && parentUuid != 0) {
        m_documents.reparentEntity(childUuid, parentUuid);
    }
    model.endBatch();
    return childUuid;
}

void HierarchyViewModel::deleteEntities(const DynamicArray<UInt64>& uuids)
{
    m_documents.deleteEntities(uuids);
}

void HierarchyViewModel::renameEntity(UInt64 uuid, const String& name)
{
    m_documents.renameEntity(uuid, name);
}

void HierarchyViewModel::reparentEntity(UInt64 uuid, UInt64 parentUuid)
{
    m_documents.reparentEntity(uuid, parentUuid);
}

void HierarchyViewModel::moveToRoot(const DynamicArray<UInt64>& uuids)
{
    if (uuids.empty()) {
        return;
    }
    EditorDocumentModel& model = m_documents.documentModel();
    model.beginBatch();
    for (UInt64 uuid : uuids) {
        m_documents.reparentEntity(uuid, 0);
    }
    model.endBatch();
}

void HierarchyViewModel::copyEntities(const DynamicArray<UInt64>& uuids)
{
    m_documents.copyEntities(uuids);
}

void HierarchyViewModel::cutEntities(const DynamicArray<UInt64>& uuids)
{
    m_documents.cutEntities(uuids);
}

void HierarchyViewModel::pasteEntities()
{
    m_documents.pasteEntities();
}

void HierarchyViewModel::duplicateEntities(const DynamicArray<UInt64>& uuids)
{
    m_documents.duplicateEntities(uuids);
}

bool HierarchyViewModel::hasClipboard() const
{
    return m_documents.hasEntityClipboard();
}

FsPath HierarchyViewModel::assetRoot() const
{
    return m_assets.projectRoot();
}

bool HierarchyViewModel::exportPrefab(UInt64 uuid, const String& path)
{
    const FsPath assetRoot = m_assets.projectRoot();
    String target = path;
    if (!assetRoot.empty()) {
        std::error_code ec;
        const FsPath relative = std::filesystem::relative(FsPath(path.c_str()), assetRoot, ec);
        if (!ec && !relative.empty() && !relative.generic_string().starts_with("..")) {
            target = relative.generic_string();
        }
    }
    return m_documents.exportPrefab(uuid, target);
}

void HierarchyViewModel::rebuildSnapshot()
{
    const EditorDocumentModel& model = m_documents.documentModel();
    const auto& entities = model.entities();

    UnorderedSet<UInt64> known;
    known.reserve(entities.size() * 2 + 1);
    for (const EditorEntity& entity : entities) {
        known.insert(entity.uuid);
    }

    UnorderedMap<UInt64, DynamicArray<const EditorEntity*>> children;
    DynamicArray<const EditorEntity*> roots;
    for (const EditorEntity& entity : entities) {
        if (entity.parent != 0 && known.contains(entity.parent)) {
            children[entity.parent].push_back(&entity);
        } else {
            roots.push_back(&entity);
        }
    }

    const auto build = [&children](auto&& self, const EditorEntity& entity) -> HierarchyNode {
        HierarchyNode node;
        node.uuid = entity.uuid;
        node.name = entity.name;
        const auto it = children.find(entity.uuid);
        node.kind = entityKind(entity);
        if (node.kind == EntityKind::Entity && it != children.end()) node.kind = EntityKind::Group;
        if (it != children.end()) {
            node.children.reserve(it->second.size());
            for (const EditorEntity* child : it->second) {
                node.children.push_back(self(self, *child));
            }
        }
        return node;
    };

    DynamicArray<HierarchyNode> newRoots;
    newRoots.reserve(roots.size());
    for (const EditorEntity* root : roots) {
        newRoots.push_back(build(build, *root));
    }
    const bool structureChanged = !sameHierarchyNodes(m_snapshot.roots, newRoots);
    if (structureChanged) {
        m_snapshot.roots = std::move(newRoots);
    }

    bool selectionPruned = false;
    const DynamicArray<UInt64> selected = m_selection.selectedAll();
    for (UInt64 uuid : selected) {
        if (!known.contains(uuid)) {
            m_selection.remove(uuid);
            selectionPruned = true;
        }
    }

    if (structureChanged || selectionPruned) {
        notifyChanged();
    }
}

} // namespace cakery
