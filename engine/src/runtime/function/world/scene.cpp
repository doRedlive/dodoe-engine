// do@Redlive

#include "scene.h"

#include "world.h"
#include "entity.h"

#include "runtime/core/application.h"
#include "runtime/core/context/system_context.h"
#include "runtime/core/meta/component_db.h"
#include "runtime/core/project/project.h"
#include "runtime/core/utils/common.h"
#include "runtime/function/script/script_runtime.h"
#include "runtime/function/world/components.h"
#include "runtime/function/world/components/prefab_node_component.h"
#include "runtime/resource/resource_manager.h"
#include "runtime/resource/res_type/scene_res.h"
#include "runtime/service/world/scene_importer.h"

#include <algorithm>
#include <type_traits>

namespace dodoe {

    namespace {

        ScriptRuntime* GetScriptRuntime() {
            if (!GetScriptSystem()) {
                return nullptr;
            }
            return GetScriptSystem()->getScriptRuntime();
        }

        bool ParseJsonText(const String& json_text, Json& out_json) {
            try {
                out_json = Json::parse(json_text);
                return true;
            }
            catch (const Json::exception&) {
                return false;
            }
        }

        // Build once per snapshot, preserving ComponentDB order and skipping empty pools.
        class NativeComponentWriter {
            std::vector<const ComponentDB::Entry*> entries;

        public:
            explicit NativeComponentWriter(const Registry& reg) {
                for (const auto& entry : ComponentDB::self().entries()) {
                    const auto* pool = reg.raw().storage(entry.type);
                    if (entry.writeJson && pool && !pool->empty()) entries.push_back(&entry);
                }
            }

            template<typename Record = ComponentRes>
            std::vector<Record> write(Entity entity, const UnorderedSet<String>* only = nullptr) const {
                std::vector<Record> components;
                for (const auto* entry : entries) {
                    if (only && only->find(entry->name) == only->end()) continue;
                    void* ptr = entry->get(entity);
                    if (!ptr) continue;

                    auto& result = components.emplace_back();
                    result.m_type_name = entry->name;
                    if constexpr (std::is_same_v<Record, ComponentRes>) {
                        result.m_component = entry->writeJson(ptr).dump();
                    } else {
                        result.m_component = entry->writeJson(ptr);
                    }
                }
                return components;
            }
        };

        template<typename Record = ManagedComponentRes>
        std::vector<Record> SerializeManagedComponents(Entity entity) {
            std::vector<Record> components;
            ScriptRuntime* runtime = GetScriptRuntime();
            if (!runtime) {
                return components;
            }

            DynamicArray<Pair<String, Json>> managed_components;
            if (!runtime->getEntityManagedComponentFields(static_cast<uint64_t>(entity.uuid()), managed_components)) {
                return components;
            }

            components.reserve(managed_components.size());
            for (auto& [type_name, fields] : managed_components) {
                auto& result = components.emplace_back();
                const ObjectID script_id = runtime->getManagedComponentScript(type_name);
                if (script_id.isValid()) {
                    result.m_script = PPtr<CakeScript>(script_id);
                }
                result.m_type_name = std::move(type_name);
                if constexpr (std::is_same_v<Record, ManagedComponentRes>) {
                    result.m_component = fields.dump();
                } else {
                    result.m_component = std::move(fields);
                }
            }

            return components;
        }

        struct NativeComponentStep {
            Size_t index;
            const ComponentDB::Entry* entry;
            // File input outlives the plan. In-memory Play records bypass the text cache.
            const String* previous_text{ nullptr };
            Json parsed{};
        };

        const Json* NativeFields(const ScenePlaySnapshot::Component& record, NativeComponentStep&) {
            return &record.m_component;
        }

        const Json* NativeFields(const ComponentRes& component_res, NativeComponentStep& step) {
            auto& component_json = step.parsed;
            const auto& text = component_res.m_component;
            if (!step.previous_text || *step.previous_text != text) {
                step.previous_text = nullptr;
                if (!ParseJsonText(text, component_json)) return nullptr;
                step.previous_text = &text;
            }
            if (component_res.m_type_name == "UIDocumentComponent" &&
                component_json.is_object() && component_json.contains("layout_path") &&
                component_json["layout_path"].is_string() && !component_json.contains("document")) {
                // Legacy conversion depends on the asset manager and mutates the parsed JSON.
                step.previous_text = nullptr;
                Json document_ref = Json::object();
                const FsPath layout_path = Project::AssetDirectory()
                    / FsPath(component_json["layout_path"].get<String>());
                const ObjectID imported = ResourceManager::Self().getAssetManager()->ensureImported(
                    String(layout_path.lexically_normal().generic_string()));
                if (imported.isValid()) {
                    document_ref["asset_id"] = static_cast<UInt64>(imported.asset_id);
                }
                component_json["document"] = std::move(document_ref);
            }

            return &component_json;
        }

        template<typename Record>
        void DeserializeNativeComponent(const Record& record, Entity entity, NativeComponentStep& step) {
            const auto* entry = step.entry;
            if (!entry || !entry->readJson) return;
            void* component_ptr = entry->get(entity);
            if (!component_ptr && entry->add) {
                entry->add(entity);
                component_ptr = entry->get(entity);
            }
            if (!component_ptr) return;
            const Json* fields = NativeFields(record, step);
            if (!fields) return;
            (void)entry->readJson(component_ptr, *fields);
            if (entry->markDirty) entry->markDirty(entity);
        }

        template<typename Record>
        std::vector<NativeComponentStep> OrderNativeComponents(const std::vector<Record>& components,
                                                              ComponentDB& component_db) {
            std::vector<NativeComponentStep> nodes;
            nodes.reserve(components.size());
            UnorderedMap<const ComponentDB::Entry*, Size_t> node_by_entry;
            for (const auto& component_res : components) {
                const ComponentDB::Entry* entry = component_db.find(component_res.m_type_name);
                const Size_t index = nodes.size();
                nodes.push_back({ index, entry });
                if (entry) {
                    node_by_entry.emplace(entry, index);
                }
            }

            std::vector<Size_t> dependency_count(nodes.size(), 0);
            std::vector<std::vector<Size_t>> dependents(nodes.size());
            for (Size_t i = 0; i < nodes.size(); ++i) {
                if (!nodes[i].entry) {
                    continue;
                }
                for (const String& dependency_name : nodes[i].entry->dependencies) {
                    const ComponentDB::Entry* dependency = component_db.find(dependency_name);
                    if (!dependency) {
                        continue;
                    }
                    const auto it = node_by_entry.find(dependency);
                    if (it == node_by_entry.end() || it->second == i) {
                        continue;
                    }
                    dependents[it->second].push_back(i);
                    ++dependency_count[i];
                }
            }

            std::vector<bool> emitted(nodes.size(), false);
            std::vector<NativeComponentStep> ordered;
            ordered.reserve(nodes.size());
            for (Size_t emitted_count = 0; emitted_count < nodes.size(); ++emitted_count) {
                Size_t next = nodes.size();
                for (Size_t i = 0; i < nodes.size(); ++i) {
                    if (!emitted[i] && dependency_count[i] == 0) {
                        next = i;
                        break;
                    }
                }
                if (next == nodes.size()) {
                    for (Size_t i = 0; i < nodes.size(); ++i) {
                        if (!emitted[i]) {
                            next = i;
                            break;
                        }
                    }
                }
                emitted[next] = true;
                ordered.push_back(nodes[next]);
                for (const Size_t dependent : dependents[next]) {
                    if (dependency_count[dependent] > 0) {
                        --dependency_count[dependent];
                    }
                }
            }
            return ordered;
        }

        // Reuse ordering for adjacent entities with the same types. Always apply
        // fields to each entity, even when its serialized input matches the last one.
        struct NativeComponentPlan {
            std::vector<NativeComponentStep> steps;

            template<typename Record>
            void apply(const std::vector<Record>& components, Entity entity) {
                const bool matches = steps.size() == components.size() &&
                    std::all_of(steps.begin(), steps.end(), [&](const NativeComponentStep& step) {
                        return step.entry && step.entry->name == components[step.index].m_type_name;
                    });
                if (!matches) {
                    steps = OrderNativeComponents(components, ComponentDB::self());
                }
                for (auto& step : steps) {
                    DeserializeNativeComponent(components[step.index], entity, step);
                }
            }
        };

        template<typename Record>
        void DeserializeManagedComponents(const std::vector<Record>& components, Entity entity) {
            ScriptRuntime* runtime = GetScriptRuntime();
            if (!runtime) {
                return;
            }

            const uint64_t uuid = static_cast<uint64_t>(entity.uuid());
            for (const auto& component_res : components) {
                const String type_name = runtime->resolveManagedComponentClass(
                    component_res.m_script, component_res.m_type_name);
                if (type_name.empty()) {
                    continue;
                }
                runtime->addEntityManagedComponentFromManaged(uuid, type_name);

                if constexpr (std::is_same_v<Record, ManagedComponentRes>) {
                    if (component_res.m_component.empty()) continue;
                    Json fields;
                    if (!ParseJsonText(component_res.m_component, fields)) continue;
                    runtime->setEntityManagedComponentFields(uuid, type_name, fields);
                } else {
                    runtime->setEntityManagedComponentFields(uuid, type_name, component_res.m_component);
                }
            }
        }

        void CollectSubtree(Entity root, std::vector<Entity>& out) {
            out.push_back(root);
            if (!root.hasComponent<HierarchyComponent>()) {
                return;
            }
            for (Entity child : root.getComponent<HierarchyComponent>().children) {
                if (child.valid()) {
                    CollectSubtree(child, out);
                }
            }
        }

        void AttachHierarchyChild(Entity parent, Entity child) {
            auto& parent_hier = parent.getComponent<HierarchyComponent>();
            auto& child_hier = child.getComponent<HierarchyComponent>();
            child_hier.parent = parent;
            child_hier.parent_uuid = parent.uuid();
            child_hier.dirty = true;
            if (std::find(parent_hier.children.begin(), parent_hier.children.end(), child) == parent_hier.children.end()) {
                parent_hier.children.push_back(child);
            }
            parent_hier.child_count = static_cast<int>(parent_hier.children.size());
        }

        String SerializeInstanceOverrides(Entity root, const PrefabInstanceComponent& inst,
                                          const NativeComponentWriter& writer) {
            if (!root.hasComponent<PrefabNodeComponent>()) {
                return String{};
            }

            const SceneRes* tmpl = SceneImporter::ResolvePrefabSceneRes(inst.prefab);
            std::unordered_map<UUID, const EntityRes*> tmpl_by_uuid;
            if (tmpl) {
                for (const auto& er : tmpl->m_entities) {
                    tmpl_by_uuid.emplace(er.m_uuid, &er);
                }
            }

            std::vector<Entity> subtree;
            CollectSubtree(root, subtree);

            UnorderedMap<UUID, UUID> runtime_to_template;
            for (Entity entity : subtree) {
                UUID template_uuid = entity.uuid();
                if (entity.hasComponent<PrefabNodeComponent>()) {
                    template_uuid = entity.getComponent<PrefabNodeComponent>().template_uuid;
                }
                runtime_to_template.emplace(entity.uuid(), template_uuid);
            }

            SceneRes overrides;
            for (Entity entity : subtree) {
                const UUID template_uuid = runtime_to_template.at(entity.uuid());

                const EntityRes* te = nullptr;
                if (tmpl) {
                    const auto tit = tmpl_by_uuid.find(template_uuid);
                    if (tit != tmpl_by_uuid.end()) {
                        te = tit->second;
                    }
                }

                EntityRes er;
                er.m_uuid = template_uuid;
                er.m_name = entity.name();

                std::vector<ComponentRes> natives = writer.write(entity);
                for (auto& cr : natives) {
                    if (cr.m_type_name == "IDComponent" || cr.m_type_name == "PrefabInstanceComponent") {
                        continue;
                    }
                    if (cr.m_type_name == "HierarchyComponent") {
                        Json h;
                        if (ParseJsonText(cr.m_component, h) && h.contains("parent_uuid")) {
                            const UUID parent_uuid(static_cast<uint64_t>(h["parent_uuid"].get<uint64_t>()));
                            uint64_t out_uuid = 0;
                            if (parent_uuid.isValid()) {
                                const auto pit = runtime_to_template.find(parent_uuid);
                                if (pit != runtime_to_template.end()) {
                                    out_uuid = static_cast<uint64_t>(pit->second);
                                }
                            }
                            h["parent_uuid"] = out_uuid;
                            cr.m_component = h.dump();
                        }
                    }
                    if (te) {
                        const auto cit = std::find_if(te->m_native_components.begin(), te->m_native_components.end(),
                            [&cr](const ComponentRes& t) { return t.m_type_name == cr.m_type_name; });
                        if (cit != te->m_native_components.end() && cit->m_component == cr.m_component) {
                            continue;
                        }
                    }
                    er.m_native_components.push_back(std::move(cr));
                }

                std::vector<ManagedComponentRes> managed = SerializeManagedComponents(entity);
                for (auto& cr : managed) {
                    if (te) {
                        const auto cit = std::find_if(te->m_managed_components.begin(), te->m_managed_components.end(),
                            [&cr](const ManagedComponentRes& t) { return t.m_type_name == cr.m_type_name; });
                        if (cit != te->m_managed_components.end() && cit->m_component == cr.m_component &&
                            cit->m_script.getObjectID() == cr.m_script.getObjectID()) {
                            continue;
                        }
                    }
                    er.m_managed_components.push_back(std::move(cr));
                }

                overrides.m_entities.push_back(std::move(er));
            }

            if (overrides.m_entities.empty()) {
                return String{};
            }
            Json out = Serializer::write(overrides);
            return String(out.dump());
        }

        void ApplyOverrideComponents(const EntityRes& er, Entity entity) {
            std::vector<ComponentRes> natives;
            for (const auto& cr : er.m_native_components) {
                if (cr.m_type_name == "IDComponent" || cr.m_type_name == "PrefabInstanceComponent") {
                    continue;
                }
                natives.push_back(cr);
            }
            NativeComponentPlan{}.apply(natives, entity);
            DeserializeManagedComponents(er.m_managed_components, entity);
            if (entity.hasComponent<IDComponent>()) {
                entity.getComponent<IDComponent>().setName(er.m_name);
            }
        }

        void ApplyInstanceOverrides(Entity root, const String& overrides_text) {
            if (overrides_text.empty()) {
                return;
            }
            Scene* scene = root.getScene();
            if (!scene) {
                return;
            }

            Json parsed;
            if (!ParseJsonText(overrides_text, parsed)) {
                return;
            }
            SceneRes overrides;
            Serializer::read(parsed, overrides);
            if (overrides.m_entities.empty()) {
                return;
            }

            std::vector<Entity> subtree;
            CollectSubtree(root, subtree);
            UnorderedMap<UUID, Entity> by_template;
            for (Entity entity : subtree) {
                if (!entity.valid()) continue;
                if (entity.hasComponent<PrefabNodeComponent>()) {
                    by_template.emplace(entity.getComponent<PrefabNodeComponent>().template_uuid, entity);
                }
            }

            UnorderedSet<UUID> override_uuids;
            for (const auto& er : overrides.m_entities) {
                override_uuids.insert(er.m_uuid);
            }

            std::vector<Entity> remove_entities;
            UnorderedSet<UUID> remove_uuids;
            for (const auto& [template_uuid, entity] : by_template) {
                if (!entity.valid() || override_uuids.count(template_uuid)) {
                    continue;
                }
                std::vector<Entity> doomed;
                CollectSubtree(entity, doomed);
                for (Entity d : doomed) {
                    if (!d.valid()) continue;
                    if (remove_uuids.insert(d.uuid()).second) {
                        remove_entities.push_back(d);
                    }
                }
            }
            for (auto it = remove_entities.rbegin(); it != remove_entities.rend(); ++it) {
                scene->destroyEntity(*it);
            }

            std::vector<const EntityRes*> added;
            for (const auto& er : overrides.m_entities) {
                const auto it = by_template.find(er.m_uuid);
                if (it != by_template.end()) {
                    if (it->second.valid()) {
                        ApplyOverrideComponents(er, it->second);
                    }
                    continue;
                }
                added.push_back(&er);
            }

            UnorderedMap<UUID, Entity> added_by_template;
            for (const auto* er : added) {
                Entity entity = scene->createEntity(UUID(), er->m_name);
                entity.addComponent<PrefabNodeComponent>(er->m_uuid);
                ApplyOverrideComponents(*er, entity);
                added_by_template.emplace(er->m_uuid, entity);
            }

            for (const auto* er : added) {
                Entity entity = added_by_template.at(er->m_uuid);
                Entity parent{};
                for (const auto& cr : er->m_native_components) {
                    if (cr.m_type_name != "HierarchyComponent") continue;
                    Json h;
                    if (!ParseJsonText(cr.m_component, h) || !h.contains("parent_uuid")) continue;
                    const UUID parent_uuid(static_cast<uint64_t>(h["parent_uuid"].get<uint64_t>()));
                    if (!parent_uuid.isValid()) continue;
                    const auto pit = by_template.find(parent_uuid);
                    if (pit != by_template.end() && pit->second.valid()) {
                        parent = pit->second;
                    }
                    else {
                        const auto ait = added_by_template.find(parent_uuid);
                        if (ait != added_by_template.end() && ait->second.valid()) {
                            parent = ait->second;
                        }
                    }
                }
                if (parent.valid()) {
                    AttachHierarchyChild(parent, entity);
                }
            }

            std::vector<Entity> final_subtree;
            CollectSubtree(root, final_subtree);
            for (Entity entity : final_subtree) {
                if (!entity.valid() || !entity.hasComponent<HierarchyComponent>()) continue;
                auto& hier = entity.getComponent<HierarchyComponent>();
                const UUID pu = hier.parent_uuid;
                Entity parent{};
                if (pu.isValid()) {
                    const auto pit = by_template.find(pu);
                    if (pit != by_template.end() && pit->second.valid()) {
                        parent = pit->second;
                    }
                    else {
                        const auto ait = added_by_template.find(pu);
                        if (ait != added_by_template.end() && ait->second.valid()) {
                            parent = ait->second;
                        }
                    }
                }
                if (!parent.valid()) continue;
                const bool already_linked = hier.parent.valid() && hier.parent == parent;
                if (already_linked) continue;
                if (hier.parent.valid() && hier.parent.hasComponent<HierarchyComponent>()) {
                    auto& old = hier.parent.getComponent<HierarchyComponent>();
                    old.children.erase(std::remove(old.children.begin(), old.children.end(), entity), old.children.end());
                    old.child_count = static_cast<int>(old.children.size());
                }
                AttachHierarchyChild(parent, entity);
            }
        }

    } // namespace

    Scene::Scene(const SceneCreateInfo& info) : Scene(info.world, info.name) { }

    Scene::Scene(World& world, const String& name) : m_world(world), m_name(name), m_reg(this) { }

    void Scene::save() {
        DO_PROFILE_SCOPE_CATEGORY("Scene::save", "startup");
        const auto active_project = Project::ActiveProject();
        if (!active_project) {
            DO_ERROR("Cannot save scene '{}' without active project.", m_name);
            return;
        }

        auto* asset_manager = ResourceManager::Self().getAssetManager();

        const String asset_url((FsPath("Scenes") / (m_name + ".doscn")).generic_string().c_str());
        (void)asset_manager->saveAssetFile(serialize(), asset_url);
    }

    void Scene::onCreate() {

    }

    void Scene::onDelete() {

    }

    bool Scene::initialize(const SceneCreateInfo& info) {
        (void)info;
        auto entity = createEntity("Primary Camera"); 
        auto& camera = entity.addComponent<CameraComponent>();
        entity.getComponent<TagComponent>().setTag("PrimaryCamera");

        return true;
    }

    void Scene::shutdown() {
        m_reg.clear();
    }

    void Scene::onRuntimeStart() {
        if (m_runtime_started) return;
        m_runtime_started = true;
        m_world.onRuntimeStart(m_reg);
    }

    void Scene::onRuntimeUpdate(const float delta_time) {
        DO_PROFILE_SCOPE_CATEGORY("Scene::onRuntimeUpdate", "frame");
        m_world.onRuntimeUpdate(m_reg, delta_time);
    }

    void Scene::onRuntimeStop() {
        if (!m_runtime_started) return;
        m_runtime_started = false;
        m_world.onRuntimeFinalize(m_reg);
    }

    void Scene::onSimulationStart() {
        if (m_simulation_started) return;
        m_simulation_started = true;
        m_world.onSimulationStart(m_reg);
    }

    void Scene::onSimulationStop() {
        if (!m_simulation_started) return;
        m_simulation_started = false;
        m_world.onSimulationFinalize(m_reg);
    }

    void Scene::onSimulationUpdate(const float dt) {
        DO_PROFILE_SCOPE_CATEGORY("Scene::onSimulationUpdate", "frame");
        m_world.onSimulationUpdate(m_reg, dt);
    }

    SceneRes Scene::serialize() const {
        DO_PROFILE_SCOPE_CATEGORY("Scene::serialize", "startup");
        SceneRes scene_res;
        writeScene(scene_res);
        return scene_res;
    }

    ScenePlaySnapshot Scene::capturePlaySnapshot() const {
        DO_PROFILE_SCOPE_CATEGORY("Scene::capturePlaySnapshot", "startup");
        ScenePlaySnapshot snapshot;
        writeScene(snapshot);
        return snapshot;
    }

    template<typename SceneData>
    void Scene::writeScene(SceneData& scene_res) const {
        using Record = std::conditional_t<std::is_same_v<SceneData, SceneRes>, ComponentRes, ScenePlaySnapshot::Component>;
        using ManagedRecord = std::conditional_t<std::is_same_v<SceneData, SceneRes>,
                                                 ManagedComponentRes, ScenePlaySnapshot::ManagedComponent>;
        scene_res.m_name = getName();

        UnorderedSet<UUID> prefab_roots;
        UnorderedSet<UUID> prefab_internal;
        std::function<void(Entity)> collect_internal = [&](Entity entity) {
            if (!entity.valid() || !entity.hasComponent<HierarchyComponent>()) return;
            for (Entity child : entity.getComponent<HierarchyComponent>().children) {
                if (!child.valid()) continue;
                if (prefab_internal.insert(child.uuid()).second) {
                    collect_internal(child);
                }
            }
        };
        const auto entities = const_cast<Scene*>(this)->getEntities();
        for (Entity entity : entities) {
            if (entity.hasComponent<PrefabInstanceComponent>()) {
                prefab_roots.insert(entity.uuid());
                collect_internal(entity);
            }
        }

        const NativeComponentWriter writer(m_reg);
        scene_res.m_entities.reserve(entities.size());
        for (Entity entity : entities) {
            if (prefab_internal.find(entity.uuid()) != prefab_internal.end()) {
                continue;
            }

            auto& entity_res = scene_res.m_entities.emplace_back();
            entity_res.m_uuid = entity.uuid();
            entity_res.m_name = entity.name();
            if (prefab_roots.find(entity.uuid()) != prefab_roots.end()) {
                auto& inst = entity.getComponent<PrefabInstanceComponent>();
                if (entity.hasComponent<TransformComponent>()) {
                    const auto& tc = entity.getComponent<TransformComponent>();
                    inst.position = tc.position;
                    inst.rotation = tc.rotation;
                    inst.scale = tc.scale;
                }
                inst.overrides = SerializeInstanceOverrides(entity, inst, writer);
                static const UnorderedSet<String> marker_types{
                    String("IDComponent"), String("ActiveComponent"), String("PrefabInstanceComponent")};
                entity_res.m_native_components = writer.write<Record>(entity, &marker_types);
            } else {
                entity_res.m_native_components = writer.write<Record>(entity);
            }
            entity_res.m_managed_components = SerializeManagedComponents<ManagedRecord>(entity);
        }
    }

    SceneRes Scene::serializeSubtree(Entity root) const {
        SceneRes scene_res;
        if (!root.valid()) {
            return scene_res;
        }

        std::vector<Entity> subtree;
        CollectSubtree(root, subtree);

        std::unordered_set<UUID> in_subtree;
        in_subtree.reserve(subtree.size());
        for (Entity entity : subtree) {
            in_subtree.insert(entity.uuid());
        }

        scene_res.m_name = root.name();
        const NativeComponentWriter writer(root.getScene()->registry());
        scene_res.m_entities.reserve(subtree.size());
        for (Entity entity : subtree) {
            EntityRes entity_res;
            entity_res.m_uuid = entity.uuid();
            entity_res.m_name = entity.name();
            entity_res.m_native_components = writer.write(entity);
            entity_res.m_managed_components = SerializeManagedComponents(entity);

            if (entity.hasComponent<HierarchyComponent>()) {
                const auto& hier = entity.getComponent<HierarchyComponent>();
                if (hier.parent_uuid.isValid() && in_subtree.find(hier.parent_uuid) == in_subtree.end()) {
                    for (auto& component_res : entity_res.m_native_components) {
                        if (component_res.m_type_name != "HierarchyComponent") {
                            continue;
                        }
                        Json component_json;
                        if (ParseJsonText(component_res.m_component, component_json)) {
                            component_json["parent_uuid"] = 0;
                            component_res.m_component = component_json.dump();
                        }
                    }
                }
            }

            scene_res.m_entities.push_back(std::move(entity_res));
        }

        return scene_res;
    }

    void Scene::deserialize(const SceneRes& scene_res) {
        DO_PROFILE_SCOPE_CATEGORY("Scene::deserialize", "startup");
        readScene(scene_res);
    }

    void Scene::restorePlaySnapshot(const ScenePlaySnapshot& snapshot) {
        DO_PROFILE_SCOPE_CATEGORY("Scene::restorePlaySnapshot", "startup");
        readScene(snapshot);
    }

    template<typename SceneData>
    void Scene::readScene(const SceneData& scene_res) {
        const DynamicArray<Entity> entities = getEntities();
        for (Entity entity : entities) {
            destroyEntity(entity);
        }

        setName(scene_res.m_name);

        {
            DO_PROFILE_SCOPE_CATEGORY("Scene::restoreEntities", "startup");
            m_entity_umap.reserve(scene_res.m_entities.size());
            NativeComponentPlan plan;
            for (const auto& entity_res : scene_res.m_entities) {
                Entity entity = createEntity(entity_res.m_uuid, entity_res.m_name);
                plan.apply(entity_res.m_native_components, entity);
                if (!entity_res.m_managed_components.empty()) {
                    DeserializeManagedComponents(entity_res.m_managed_components, entity);
                }
            }
        }

        DynamicArray<Entity> prefab_markers;
        {
            DO_PROFILE_SCOPE_CATEGORY("Scene::restoreHierarchy", "startup");
            const auto loaded_entities = getEntities();
            // Clear all lists before linking. The entity map can yield a child before its parent.
            for (Entity entity : loaded_entities) {
                if (entity.hasComponent<PrefabInstanceComponent>()) {
                    prefab_markers.push_back(entity);
                }
                if (auto* hier = m_reg.try_get<HierarchyComponent>(entity)) {
                    hier->parent = Entity::NullEntity();
                    hier->children.clear();
                    hier->child_count = 0;
                }
            }
            for (Entity entity : loaded_entities) {
                auto* hier = m_reg.try_get<HierarchyComponent>(entity);
                if (!hier || !hier->parent_uuid.isValid()) continue;
                Entity parent = tryGetEntityByUUID(hier->parent_uuid);
                if (!parent.valid()) {
                    hier->parent_uuid = UUID{};
                    continue;
                }

                hier->parent = parent;
                // Each entity has one parent and occurs exactly once in the map.
                if (auto* parent_hier = m_reg.try_get<HierarchyComponent>(parent)) {
                    parent_hier->children.push_back(entity);
                    parent_hier->child_count = static_cast<int>(parent_hier->children.size());
                }
            }
        }
        for (Entity marker : prefab_markers) {
            const auto inst = marker.getComponent<PrefabInstanceComponent>();

            Entity root = SceneImporter::InstantiatePrefab(inst.prefab, this);
            if (!root.valid()) continue;

            if (root.hasComponent<TransformComponent>()) {
                auto& tc = root.getComponent<TransformComponent>();
                tc.setPosition(inst.position);
                tc.setRotation(inst.rotation);
                tc.setScale(inst.scale);
            }

            if (marker.hasComponent<ActiveComponent>() && root.hasComponent<ActiveComponent>()) {
                root.getComponent<ActiveComponent>().setActive(marker.activeSelf());
            }

            ApplyInstanceOverrides(root, inst.overrides);

            destroyEntity(marker);
        }

        m_reg.markAllTransformsDirty();
    }

    Entity Scene::createEntity(const String& name) {
        return createEntity(UUID(), name);
    }

    Entity Scene::createEntity(UUID uuid, const String& name) {
        auto entity = m_reg.create();
        auto id = entity.addComponent<IDComponent>(uuid, name);
        id.name = name.empty() ? "Entity" : name;
        entity.addComponent<TagComponent>();
        entity.addComponent<TransformComponent>();
        entity.addComponent<ActiveComponent>();

        m_entity_umap[uuid] = entity;

        return entity;
    }

    void Scene::addEntity(Entity entity) {
        if (!entity.hasComponent<IDComponent>()) {
            auto& id = entity.addComponent<IDComponent>();
            id.name = "Entity";
        }
        if (!entity.hasComponent<ActiveComponent>()) {
            entity.addComponent<ActiveComponent>();
        }

        const auto& id = entity.getComponent<IDComponent>();
        if (m_entity_umap.find(id.id) != m_entity_umap.end()) {
            DO_ERROR("The scene already has the entity!");
            return;
        }

        m_entity_umap[id.id] = entity;
    }

    void Scene::destroyEntity(Entity entity) {
        if (auto* runtime = GetScriptRuntime()) {
            runtime->removeEntityFromManagedWorld(static_cast<UInt64>(entity.uuid()));
        }
        m_entity_umap.erase(entity.uuid());
        m_reg.destroy(entity);
    }

    Entity Scene::tryGetEntityByName(const String& name) const {
        for (const auto& [_, stored_entity] : m_entity_umap) {
            Entity entity = stored_entity;
            if (!entity.valid() || !entity.hasComponent<IDComponent>()) continue;
            if (entity.name() == name) return entity;
        }
        return Entity();
    }

    Entity Scene::getEntityByTag(const String& tag) {
        for (auto entity : m_reg.view<TagComponent>()) {
            if (entity.getComponent<TagComponent>().tag == tag) {
                return entity;
            }
        }
        DO_ERROR("Not found entity has the tag {}.", tag);
        return Entity::NullEntity();
    }

    DynamicArray<Entity> Scene::getEntitiesByTag(const String& tag) {
        DynamicArray<Entity> result;
        for (auto entity : m_reg.view<TagComponent>()) {
            if (entity.getComponent<TagComponent>().tag == tag) {
                result.push_back(entity);
            }
        }
        return result;
    }

    Entity Scene::getEntity(const ui32 entity_id) {
        for (auto&[_, entity] : m_entity_umap) {
            if (static_cast<ui32>(entity) == entity_id) {
                return entity;
            }
        }
        DO_ERROR("Not found entity!");
        return Entity::NullEntity();
    }

    Entity Scene::tryGetEntityByUUID(const UUID uuid) const {
        if (auto it = m_entity_umap.find(uuid); it != m_entity_umap.end()) {
            return it->second;
        }
        return Entity();
    }

    Entity Scene::getEntityByUUID(const UUID uuid) {
        Entity entity = tryGetEntityByUUID(uuid);
        if (!entity.valid()) {
            DO_ERROR("Not found entity with UUID {}.", static_cast<uint64_t>(uuid));
        }
        return entity;
    }

    Entity Scene::getMainCamera() {
        for (auto entity : m_reg.view<CameraComponent>()) {
            if (!entity.valid() || !entity.activeInHierarchy()) continue;
            if (!entity.hasComponent<TagComponent>()) continue;
            if (entity.getComponent<TagComponent>().tag == "PrimaryCamera") return entity;
        }
        return Entity{};
    }

    DynamicArray<Entity> Scene::getEntities() {
        DynamicArray<Entity> entities;
        entities.reserve(m_entity_umap.size());
        for (const auto& [_, entity] : m_entity_umap) {
            entities.push_back(entity);
        }
        return entities;
    }

} // dodoe
