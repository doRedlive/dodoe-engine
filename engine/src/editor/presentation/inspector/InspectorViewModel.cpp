// do@Redlive

#include "dopch.h"

#include "InspectorViewModel.h"

#include "core/application/AssetController.h"
#include "core/application/DocumentController.h"
#include "core/application/SelectionController.h"
#include "core/document/EditorDocumentModel.h"

#include <algorithm>
#include <utility>

namespace cakery {

InspectorViewModel::InspectorViewModel(DocumentController& documents,
                                       SelectionController& selection,
                                       AssetController& assets, DomainEventBus& events)
    : m_documents(documents), m_selection(selection), m_assets(assets), m_events(events)
{
    m_documentSubscription = m_events.subscribe<DocumentChangedEvent>(
        [this](const DocumentChangedEvent&) { rebuild(); });
    m_selectionSubscription = m_events.subscribe<SelectionChangedEvent>(
        [this](const SelectionChangedEvent&) { endInteractiveEdit(); rebuild(); });
    m_assetSubscription = m_events.subscribe<AssetCatalogChangedEvent>(
        [this](const AssetCatalogChangedEvent&) {
            m_assetCache.reset();
            if (m_selection.target() == EditorSelection::Target::Asset) rebuild();
        });
    m_scriptSubscription = m_events.subscribe<ScriptReloadStatusEvent>(
        [this](const ScriptReloadStatusEvent& event) {
            if (event.state == "succeeded") {
                m_fieldMetadataCache.clear();
                m_customUICache.clear();
                rebuild();
            }
        });
    m_playSubscription = m_events.subscribe<PlayStateChangedEvent>(
        [this](const PlayStateChangedEvent&) { rebuild(); });
    m_projectSubscription = m_events.subscribe<ProjectOpenedEvent>(
        [this](const ProjectOpenedEvent&) {
            m_assetCache.reset();
            m_fieldMetadataCache.clear();
            m_customUICache.clear();
        });
    rebuild();
}

InspectorViewModel::~InspectorViewModel() { endInteractiveEdit(); }

void InspectorViewModel::beginInteractiveEdit()
{
    if (m_interactiveEdit) return;
    m_interactiveEdit = true;
    m_documents.history().beginMerge();
}

void InspectorViewModel::endInteractiveEdit()
{
    if (!m_interactiveEdit) return;
    m_interactiveEdit = false;
    m_documents.history().endMerge();
}

DynamicArray<String> InspectorViewModel::componentTypes() const
{
    DynamicArray<String> types;
    m_documents.listNativeComponentTypes(types);
    DynamicArray<String> managed;
    m_documents.listManagedComponentTypes(managed);
    for (const String& typeName : managed) {
        if (std::find(types.begin(), types.end(), typeName) == types.end()) {
            types.push_back(typeName);
        }
    }
    return types;
}

bool InspectorViewModel::defaultComponentValue(const String& typeName, Json& out) const
{
    if (m_documents.getNativeComponentDefault(typeName, out)) {
        return true;
    }
    return m_documents.getManagedComponentDefaults(typeName, out);
}

void InspectorViewModel::renameEntity(const String& name)
{
    const UInt64 uuid = m_selection.selected();
    if (uuid != 0) {
        const auto* entity = m_documents.documentModel().findEntity(uuid);
        if (entity && entity->name == name) return;
        m_documents.renameEntity(uuid, name);
    }
}

void InspectorViewModel::deleteSelectedEntity()
{
    const UInt64 uuid = m_selection.selected();
    if (uuid != 0) {
        m_documents.deleteEntity(uuid);
    }
}

void InspectorViewModel::addComponent(const String& typeName)
{
    const UInt64 uuid = m_selection.selected();
    if (uuid == 0) {
        return;
    }
    const EditorEntity* entity = m_documents.documentModel().findEntity(uuid);
    if (!entity) {
        return;
    }
    for (const EditorComponent& component : entity->nativeComponents) {
        if (component.typeName == typeName) {
            return;
        }
    }
    Json defaultValue;
    if (m_documents.isNativeComponentAddable(typeName)
        && m_documents.getNativeComponentDefault(typeName, defaultValue)) {
        m_documents.addComponent(uuid, EditorComponent{typeName, defaultValue});
    } else {
        m_documents.addManagedComponent(uuid, typeName);
    }
}

bool InspectorViewModel::moveComponent(Size_t index, int delta)
{
    const UInt64 uuid = m_selection.selected();
    if (uuid == 0) {
        return false;
    }
    return m_documents.moveComponent(uuid, index, delta);
}

void InspectorViewModel::removeComponent(Size_t index, bool managed)
{
    const UInt64 uuid = m_selection.selected();
    if (uuid == 0) {
        return;
    }
    if (managed) {
        m_documents.removeManagedComponent(uuid, index);
    } else {
        m_documents.removeComponent(uuid, index);
    }
}

void InspectorViewModel::commitComponentValue(Size_t index, bool managed, const Json& value,
                                              const String& fieldPath)
{
    const UInt64 uuid = m_selection.selected();
    if (uuid == 0) {
        return;
    }
    const DynamicArray<InspectorComponentModel>& models =
        managed ? m_entity.managedComponents : m_entity.nativeComponents;
    const String modelType = index < models.size() ? models[index].typeName : String();
    const EditorEntity* primary = m_documents.documentModel().findEntity(uuid);
    Size_t primaryIndex = index;
    if (primary && !modelType.empty()) {
        const DynamicArray<EditorComponent>& components =
            managed ? primary->managedComponents : primary->nativeComponents;
        if (index >= components.size() || components[index].typeName != modelType) {
            primaryIndex = components.size();
            for (Size_t i = 0; i < components.size(); ++i) {
                if (components[i].typeName == modelType) {
                    primaryIndex = i;
                    break;
                }
            }
        }
    }
    if (m_selection.selectedAll().size() > 1 && primary) {
        const DynamicArray<EditorComponent>& components =
            managed ? primary->managedComponents : primary->nativeComponents;
        const String typeName = !modelType.empty()
            ? modelType
            : (primaryIndex < components.size() ? components[primaryIndex].typeName : String());
        if (!fieldPath.empty()) {
            m_documents.updateComponentFieldOnEntities(
                m_selection.selectedAll(), typeName, fieldPath, value, managed);
        } else {
            m_documents.updateComponentOnEntities(
                m_selection.selectedAll(), typeName, value, managed);
        }
    } else if (primary && primaryIndex < (managed ? primary->managedComponents.size() : primary->nativeComponents.size())) {
        if (managed) {
            m_documents.updateManagedComponent(uuid, primaryIndex, value);
        } else {
            m_documents.updateComponent(uuid, primaryIndex, value);
        }
    }
}

void InspectorViewModel::applyAssetSettings(const Json& settings)
{
    if (!m_asset.valid) {
        return;
    }
    if (m_assets.updateImportSettings(m_asset.asset.path, settings)) {
        rebuild();
    }
}

bool InspectorViewModel::getCustomInspectorUI(const String& typeName, Json& out) const
{
    return m_documents.getCustomInspectorUI(typeName, out);
}

void InspectorViewModel::dispatchInspectorEvent(const String& typeName, const String& controlId,
                                                const String& eventName, const Json& value)
{
    m_documents.dispatchEditorEvent("inspector", typeName, controlId, eventName, value);
}

void InspectorViewModel::refreshRuntimeValues()
{
    if (m_interactiveEdit || !m_entity.valid) return;
    EditorEntity runtime;
    if (!m_documents.readRuntimeInspectorEntity(m_entity.uuid, runtime)) return;
    const auto changed = [](const auto& values, const auto& models) {
        if (values.size() != models.size()) return true;
        for (Size_t i = 0; i < values.size(); ++i) {
            if (values[i].typeName != models[i].typeName || values[i].value != models[i].value) return true;
        }
        return false;
    };
    if (changed(runtime.nativeComponents, m_entity.nativeComponents)
        || changed(runtime.managedComponents, m_entity.managedComponents)) rebuild();
}

void InspectorViewModel::rebuild()
{
    m_entity = InspectorEntityModel{};
    m_asset = InspectorAssetModel{};
    rebuildAsset();
    if (!m_asset.valid) {
        rebuildEntity();
    }
    notifyChanged();
}

void InspectorViewModel::rebuildAsset()
{
    const SelectionController& selection = m_selection;
    if (selection.target() != EditorSelection::Target::Asset) {
        return;
    }
    const UInt64 uuid = selection.selected();
    if (uuid == 0) {
        return;
    }
    const auto catalog = assetCatalog();
    for (const AssetBrowserEntry& entry : *catalog) {
        if (entry.uuid != uuid) {
            continue;
        }
        m_asset.valid = true;
        m_asset.asset = entry;
        AssetImportSettings settings;
        if (m_assets.getImportSettings(entry.path, settings)) {
            m_asset.hasImportSettings = true;
            m_asset.importSettings = settings;
        }
        return;
    }
}

void InspectorViewModel::rebuildEntity()
{
    const SelectionController& selection = m_selection;
    if (selection.target() != EditorSelection::Target::Entity) {
        return;
    }
    const UInt64 uuid = selection.selected();
    if (uuid == 0) {
        return;
    }
    const EditorDocumentModel& model = m_documents.documentModel();
    const EditorEntity* entity = model.findEntity(uuid);
    if (!entity) {
        return;
    }
    EditorEntity runtime;
    if (m_documents.readRuntimeInspectorEntity(uuid, runtime)) entity = &runtime;

    m_entity.valid = true;
    m_entity.uuid = uuid;
    m_entity.name = entity->name;
    m_entity.kind = entityKind(*entity);
    if (m_entity.kind == EntityKind::Entity) {
        const auto& entities = model.entities();
        if (std::any_of(entities.begin(), entities.end(), [uuid](const EditorEntity& other) {
                return other.parent == uuid;
            })) {
            m_entity.kind = EntityKind::Group;
        }
    }

    for (UInt64 selectedUuid : selection.selectedAll()) {
        if (selectedUuid != uuid && model.findEntity(selectedUuid)) {
            m_entity.multiSelection.push_back(selectedUuid);
        }
    }

    if (!m_entity.multiSelection.empty()) {
        const auto collectCommonTypes = [&](const DynamicArray<EditorComponent>& components,
                                            bool managed, DynamicArray<String>& target) {
            for (const EditorComponent& component : components) {
                bool common = true;
                for (UInt64 otherUuid : m_entity.multiSelection) {
                    const EditorEntity* other = model.findEntity(otherUuid);
                    if (!other) {
                        common = false;
                        break;
                    }
                    const DynamicArray<EditorComponent>& otherComponents =
                        managed ? other->managedComponents : other->nativeComponents;
                    bool found = false;
                    for (const EditorComponent& otherComponent : otherComponents) {
                        if (otherComponent.typeName == component.typeName) {
                            found = true;
                            break;
                        }
                    }
                    if (!found) {
                        common = false;
                        break;
                    }
                }
                if (common) {
                    target.push_back(component.typeName);
                }
            }
        };
        collectCommonTypes(entity->nativeComponents, false, m_entity.commonNativeTypes);
        collectCommonTypes(entity->managedComponents, true, m_entity.commonManagedTypes);
    }

    const auto collectMixedPaths = [](const auto& self, const Json& primary, const Json& other,
                                      const String& prefix, DynamicArray<String>& out) -> void {
        if (primary == other) {
            return;
        }
        const String key = prefix;
        if (primary.is_object() && other.is_object()) {
            for (auto it = primary.begin(); it != primary.end(); ++it) {
                const String child = key.empty() ? String(it.key()) : key + "." + String(it.key());
                if (!other.contains(it.key())) {
                    out.push_back(child);
                } else {
                    self(self, it.value(), other.at(it.key()), child, out);
                }
            }
            return;
        }
        if (primary.is_array() && other.is_array() && primary.size() == other.size()) {
            for (Size_t i = 0; i < primary.size(); ++i) {
                const String child = key + "." + ToString(static_cast<long long>(i));
                self(self, primary[i], other[i], child, out);
            }
            return;
        }
        if (!key.empty()) {
            out.push_back(key);
        }
    };
    const auto buildComponents = [this, &model, &collectMixedPaths](const DynamicArray<EditorComponent>& source, bool managed,
                                                DynamicArray<InspectorComponentModel>& target) {
        target.reserve(source.size());
        for (const EditorComponent& component : source) {
            InspectorComponentModel entry;
            entry.typeName = component.typeName;
            entry.value = component.value;
            entry.managed = managed;
            if (!m_entity.multiSelection.empty() && component.value.is_object()) {
                for (const UInt64 otherUuid : m_entity.multiSelection) {
                    const EditorEntity* other = model.findEntity(otherUuid);
                    if (!other) {
                        for (auto it = component.value.begin(); it != component.value.end(); ++it) {
                            collectMixedPaths(collectMixedPaths, it.value(), Json(), String(it.key()), entry.mixedFields);
                        }
                        continue;
                    }
                    const DynamicArray<EditorComponent>& otherComponents =
                        managed ? other->managedComponents : other->nativeComponents;
                    bool found = false;
                    for (const EditorComponent& otherComponent : otherComponents) {
                        if (otherComponent.typeName != component.typeName) {
                            continue;
                        }
                        found = true;
                        if (otherComponent.value.is_object()) {
                            for (auto it = component.value.begin(); it != component.value.end(); ++it) {
                                if (!otherComponent.value.contains(it.key())) {
                                    collectMixedPaths(collectMixedPaths, it.value(), Json(), String(it.key()), entry.mixedFields);
                                } else {
                                    collectMixedPaths(collectMixedPaths, it.value(), otherComponent.value.at(it.key()),
                                                      String(it.key()), entry.mixedFields);
                                }
                            }
                        } else {
                            for (auto it = component.value.begin(); it != component.value.end(); ++it) {
                                entry.mixedFields.push_back(String(it.key()));
                            }
                        }
                        break;
                    }
                    if (!found) {
                        for (auto it = component.value.begin(); it != component.value.end(); ++it) {
                            collectMixedPaths(collectMixedPaths, it.value(), Json(), String(it.key()), entry.mixedFields);
                        }
                    }
                }
                std::sort(entry.mixedFields.begin(), entry.mixedFields.end());
                entry.mixedFields.erase(
                    std::unique(entry.mixedFields.begin(), entry.mixedFields.end()),
                    entry.mixedFields.end());
            }
            const auto fieldIt = m_fieldMetadataCache.find(component.typeName);
            if (fieldIt == m_fieldMetadataCache.end()) {
                m_documents.inspectComponent(component.typeName, entry.reflectedFields);
                Json customUI;
                const bool hasCustomUI =
                    m_documents.getCustomInspectorUI(component.typeName, customUI);
                m_fieldMetadataCache.emplace(component.typeName, entry.reflectedFields);
                m_customUICache.emplace(component.typeName, hasCustomUI);
                entry.hasCustomUI = hasCustomUI;
            } else {
                entry.reflectedFields = fieldIt->second;
                const auto uiIt = m_customUICache.find(component.typeName);
                entry.hasCustomUI = uiIt != m_customUICache.end() && uiIt->second;
            }
            target.push_back(std::move(entry));
        }
    };
    buildComponents(entity->nativeComponents, false, m_entity.nativeComponents);
    buildComponents(entity->managedComponents, true, m_entity.managedComponents);

    bool needsAssets = false;
    const auto requiresAssets = [&needsAssets](const DynamicArray<InspectorComponentModel>& components) {
        for (const InspectorComponentModel& component : components) {
            if (component.hasCustomUI) continue;
            for (const InspectorFieldMetadata& field : component.reflectedFields) {
                if (field.kind == InspectorFieldKind::AssetHandle) {
                    needsAssets = true;
                    return;
                }
            }
        }
    };
    requiresAssets(m_entity.nativeComponents);
    if (!needsAssets) requiresAssets(m_entity.managedComponents);
    m_entity.assets = needsAssets ? assetCatalog()
                                  : std::shared_ptr<const DynamicArray<AssetBrowserEntry>>();

    const auto requiresEntityRefs = [](const DynamicArray<InspectorComponentModel>& components) {
        for (const InspectorComponentModel& component : components) {
            if (!component.value.is_object()) {
                continue;
            }
            if (component.value.contains("target_entity")
                || component.value.contains("parent_uuid")) {
                return true;
            }
        }
        return false;
    };
    const bool needsEntities = requiresEntityRefs(m_entity.nativeComponents)
        || requiresEntityRefs(m_entity.managedComponents);
    if (needsEntities) {
        auto refs = std::make_shared<DynamicArray<EditorEntityRef>>();
        for (const EditorEntity& entry : model.entities()) {
            refs->push_back(EditorEntityRef{entry.uuid, entry.name});
        }
        m_entity.entities = std::move(refs);
    } else {
        m_entity.entities.reset();
    }
}

std::shared_ptr<const DynamicArray<AssetBrowserEntry>> InspectorViewModel::assetCatalog()
{
    if (!m_assetCache) {
        auto catalog = std::make_shared<DynamicArray<AssetBrowserEntry>>();
        m_assets.listAssets(*catalog);
        m_assetCache = std::move(catalog);
    }
    return m_assetCache;
}

} // namespace cakery
