#include "script_runtime.h"

#include "script_engine.h"
#include "runtime/core/utils/json.h"
#include "runtime/function/script/cake_script.h"
#include "runtime/resource/asset/asset_manager.h"
#include "runtime/resource/asset/types/cake_script_asset.h"
#include "runtime/resource/resource_manager.h"

#include <combaseapi.h>
#include <algorithm>
#include <cctype>

namespace dodoe {

    namespace {
        using json = Json;

        class CoTaskMemResult {
        public:
            explicit CoTaskMemResult(void* ptr) : m_ptr(ptr) {}
            ~CoTaskMemResult() { if (m_ptr) CoTaskMemFree(m_ptr); }
            CoTaskMemResult(const CoTaskMemResult&) = delete;
            CoTaskMemResult& operator=(const CoTaskMemResult&) = delete;
            const char* get() const { return static_cast<const char*>(m_ptr); }
        private:
            void* m_ptr{nullptr};
        };

        struct CSharpToken {
            bool identifier{false};
            String text{};
        };

        struct CSharpClassDecl {
            String name{};
            String ns{};
            String bases{};
        };

        String FileNameStem(const String& path) {
            size_t start = path.find_last_of("/\\");
            start = start == String::npos ? 0 : start + 1;
            size_t end = path.rfind('.');
            if (end == String::npos || end < start) end = path.size();
            return path.substr(start, end - start);
        }

        DynamicArray<CSharpToken> TokenizeCSharp(const String& source) {
            DynamicArray<CSharpToken> tokens;
            const size_t n = source.size();
            size_t i = 0;
            bool line_start = true;
            const auto skip_quoted = [&source, n](size_t pos) -> size_t {
                size_t i = pos + 1;
                while (i < n) {
                    if (source[i] == '\\') { i += 2; continue; }
                    if (source[i] == '"') return i + 1;
                    if (source[i] == '\n') return i + 1;
                    ++i;
                }
                return n;
            };
            const auto skip_verbatim = [&source, n](size_t pos) -> size_t {
                size_t i = pos + 1;
                while (i < n) {
                    if (source[i] == '"') {
                        if (i + 1 < n && source[i + 1] == '"') { i += 2; continue; }
                        return i + 1;
                    }
                    ++i;
                }
                return n;
            };
            while (i < n) {
                const char c = source[i];
                if (c == '\n') { line_start = true; ++i; continue; }
                if (c == ' ' || c == '\t' || c == '\r') { ++i; continue; }
                if (line_start && c == '#') {
                    while (i < n && source[i] != '\n') ++i;
                    continue;
                }
                if (c == '/' && i + 1 < n && source[i + 1] == '/') {
                    while (i < n && source[i] != '\n') ++i;
                    continue;
                }
                if (c == '/' && i + 1 < n && source[i + 1] == '*') {
                    i += 2;
                    while (i + 1 < n && !(source[i] == '*' && source[i + 1] == '/')) ++i;
                    i = i + 1 < n ? i + 2 : n;
                    continue;
                }
                if (c == '@' && i + 1 < n && source[i + 1] == '"') { i = skip_verbatim(i); line_start = false; continue; }
                if (c == '@' && i + 2 < n && source[i + 1] == '$' && source[i + 2] == '"') { i = skip_verbatim(i + 1); line_start = false; continue; }
                if (c == '$' && i + 1 < n && source[i + 1] == '@' && i + 2 < n && source[i + 2] == '"') { i = skip_verbatim(i + 2); line_start = false; continue; }
                if (c == '$' && i + 1 < n && source[i + 1] == '"') { i = skip_quoted(i + 1); line_start = false; continue; }
                if (c == '"') { i = skip_quoted(i); line_start = false; continue; }
                if (c == '\'') {
                    ++i;
                    while (i < n) {
                        if (source[i] == '\\') { i += 2; continue; }
                        if (source[i] == '\'' || source[i] == '\n') { ++i; break; }
                        ++i;
                    }
                    line_start = false;
                    continue;
                }
                line_start = false;
                const unsigned char uc = static_cast<unsigned char>(c);
                if (std::isalpha(uc) || c == '_' || uc >= 0x80) {
                    size_t j = i + 1;
                    while (j < n) {
                        const unsigned char next = static_cast<unsigned char>(source[j]);
                        if (!(std::isalnum(next) || source[j] == '_' || next >= 0x80)) break;
                        ++j;
                    }
                    tokens.push_back({true, source.substr(i, j - i)});
                    i = j;
                    continue;
                }
                if (c == '{' || c == '}' || c == ';' || c == ':' || c == '.' || c == '<' || c == '>') {
                    tokens.push_back({false, String(1, c)});
                }
                ++i;
            }
            return tokens;
        }

        DynamicArray<CSharpClassDecl> ScanCSharpClasses(const String& source) {
            const DynamicArray<CSharpToken> tokens = TokenizeCSharp(source);
            DynamicArray<CSharpClassDecl> result;
            int depth = 0;
            std::vector<std::pair<int, String>> block_namespaces;
            String file_namespace;
            size_t i = 0;
            while (i < tokens.size()) {
                const CSharpToken& token = tokens[i];
                if (token.identifier && token.text == "namespace") {
                    size_t j = i + 1;
                    String ns;
                    if (j < tokens.size() && tokens[j].identifier) {
                        ns = tokens[j].text;
                        ++j;
                        while (j + 1 < tokens.size() && !tokens[j].identifier && tokens[j].text == "." &&
                               tokens[j + 1].identifier) {
                            ns += ".";
                            ns += tokens[j + 1].text;
                            j += 2;
                        }
                    }
                    if (j < tokens.size() && !tokens[j].identifier && tokens[j].text == "{") {
                        ++depth;
                        block_namespaces.emplace_back(depth, ns);
                        i = j + 1;
                        continue;
                    }
                    if (j < tokens.size() && !tokens[j].identifier && tokens[j].text == ";") {
                        file_namespace = ns;
                        i = j + 1;
                        continue;
                    }
                    i = j > i ? j : i + 1;
                    continue;
                }
                if (!token.identifier && token.text == "{") { ++depth; ++i; continue; }
                if (!token.identifier && token.text == "}") {
                    --depth;
                    if (depth < 0) depth = 0;
                    while (!block_namespaces.empty() && block_namespaces.back().first > depth) {
                        block_namespaces.pop_back();
                    }
                    ++i;
                    continue;
                }
                if (token.identifier && token.text == "class" && i + 1 < tokens.size() && tokens[i + 1].identifier) {
                    const String name = tokens[i + 1].text;
                    size_t j = i + 2;
                    int angles = 0;
                    bool in_base = false;
                    bool in_where = false;
                    String bases;
                    while (j < tokens.size()) {
                        const CSharpToken& header = tokens[j];
                        if (!header.identifier && header.text == "<") { ++angles; ++j; continue; }
                        if (!header.identifier && header.text == ">") { if (angles > 0) --angles; ++j; continue; }
                        if (angles > 0) { ++j; continue; }
                        if (!header.identifier && (header.text == "{" || header.text == ";")) break;
                        if (header.identifier && header.text == "where") { in_where = true; ++j; continue; }
                        if (!header.identifier && header.text == ":") { in_base = true; ++j; continue; }
                        if (in_base && !in_where) {
                            if (header.identifier) {
                                if (!bases.empty()) bases += " ";
                                bases += header.text;
                            } else if (header.text == ".") {
                                bases += ".";
                            }
                        }
                        ++j;
                    }
                    String ns = file_namespace;
                    for (const auto& [ns_depth, blocked] : block_namespaces) {
                        (void)ns_depth;
                        if (blocked.empty()) continue;
                        if (!ns.empty()) ns += ".";
                        ns += blocked;
                    }
                    result.push_back({name, ns, bases});
                    i = j < tokens.size() ? j : tokens.size();
                    continue;
                }
                ++i;
            }
            return result;
        }
    }

    bool ScriptRuntime::initialize(const ScriptRuntimeCreateInfo &info) {
        m_script_engine = info.script_engine;
        m_call = m_script_engine->getCallFn();
        m_invoke_start = m_script_engine->getInvokeStartFn();
        m_invoke_update = m_script_engine->getInvokeUpdateFn();
        m_invoke_fixed_update = m_script_engine->getInvokeFixedUpdateFn();
        m_invoke_finalize = m_script_engine->getInvokeFinalizeFn();

        if (!m_call) {
            DO_ERROR("ScriptRuntime: ScriptHub_Call not available");
            return false;
        }

        m_call(ScriptCommand::ResetState, nullptr, nullptr);

        loadAssemblyClasses();

        return true;
    }

    void ScriptRuntime::shutdown() {

    }

    void ScriptRuntime::loadAssemblyClasses() {
        m_system_class_umap.clear();
        m_component_class_umap.clear();
        m_component_script_umap.clear();
        m_script_component_umap.clear();
        m_script_map_valid = false;

        if (!m_call) return;

        auto* alc = m_script_engine->getAlcHandle();
        void* args[1] = { alc };
        void* result = nullptr;
        m_call(ScriptCommand::ScanTypes, args, &result);
        if (!result) return;

        const CoTaskMemResult owned_result(result);
        String json_str(owned_result.get());

        try {
            json types = json::parse(json_str);
            for (const auto& t : types) {
                String ns = String(t.value("ns", ""));
                String name = String(t.value("name", ""));
                String base_ns = String(t.value("baseNs", ""));
                String base_name = String(t.value("baseName", ""));
                String full_name = t.value("fullName", ns.empty() ? name : ns + "." + name);

                if (t.value("isComponent", false)) {
                    m_component_class_umap[full_name] = {full_name, ns, name};
                }
                if (base_ns == "GreenCake" && base_name == "CakeSystem") {
                    m_system_class_umap[full_name] = {full_name, ns, name};
                }
            }
        } catch (const std::exception& e) {
            DO_ERROR("ScriptRuntime: failed to parse scan_types JSON: {}", e.what());
        }

        if (m_system_class_umap.find("GreenCake.CakeBehaviourSystem") == m_system_class_umap.end()) {
            m_system_class_umap["GreenCake.CakeBehaviourSystem"] = {"GreenCake.CakeBehaviourSystem", "GreenCake", "CakeBehaviourSystem"};
        }
    }

    void ScriptRuntime::ensureManagedComponentScriptMap() {
        if (m_script_map_valid) return;
        AssetManager* assets = ResourceManager::Self().getAssetManager();
        if (!assets) return;
        m_script_map_valid = true;
        m_component_script_umap.clear();
        m_script_component_umap.clear();
        if (m_component_class_umap.empty()) return;

        struct Candidate {
            ObjectID id{};
            int score{0};
            String path{};
        };
        UnorderedMap<String, DynamicArray<Candidate>> candidates;
        for (const AssetHandle<CakeScriptAsset>& handle : assets->getAllAssetsOfType<CakeScriptAsset>()) {
            const ObjectID asset_id = handle.getObjectID();
            CakeScriptAsset* asset = assets->loadAssetSync<CakeScriptAsset>(asset_id.asset_id);
            if (!asset) continue;
            const String stem = FileNameStem(asset->getSourcePath());
            const String path = asset->getSourcePath();
            for (const CSharpClassDecl& decl : ScanCSharpClasses(asset->getSource())) {
                String full = decl.name;
                if (!decl.ns.empty()) {
                    full = decl.ns + "." + decl.name;
                }
                const auto class_it = m_component_class_umap.find(full);
                if (class_it == m_component_class_umap.end()) continue;
                int score = 0;
                if (decl.bases.find("CakeBehaviour") != String::npos ||
                    decl.bases.find("CakeComponent") != String::npos) {
                    score += 4;
                }
                if (stem == class_it->second.name) score += 2;
                candidates[full].push_back({asset_id, score, path});
            }
        }

        for (const auto& [full, info] : m_component_class_umap) {
            (void)info;
            const auto candidate_it = candidates.find(full);
            if (candidate_it == candidates.end() || candidate_it->second.empty()) continue;
            const Candidate* best = nullptr;
            for (const Candidate& candidate : candidate_it->second) {
                if (!best || candidate.score > best->score ||
                    (candidate.score == best->score && candidate.path < best->path)) {
                    best = &candidate;
                }
            }
            if (!best) continue;
            m_component_script_umap[full] = best->id;
            m_script_component_umap[best->id].push_back(full);
        }
        for (auto& [script_id, classes] : m_script_component_umap) {
            (void)script_id;
            std::sort(classes.begin(), classes.end());
        }
    }

    ObjectID ScriptRuntime::getManagedComponentScript(const String& full_name) {
        ensureManagedComponentScriptMap();
        const auto it = m_component_script_umap.find(full_name);
        return it == m_component_script_umap.end() ? ObjectID{} : it->second;
    }

    String ScriptRuntime::resolveManagedComponentType(const ObjectID& script_id, const String& preferred_type) {
        ensureManagedComponentScriptMap();
        if (script_id.isValid()) {
            const auto it = m_script_component_umap.find(script_id);
            if (it != m_script_component_umap.end() && !it->second.empty()) {
                if (!preferred_type.empty()) {
                    if (std::find(it->second.begin(), it->second.end(), preferred_type) != it->second.end()) {
                        return preferred_type;
                    }
                    if (it->second.size() == 1) {
                        return it->second.front();
                    }
                    return preferred_type;
                }
                return it->second.front();
            }
        }
        return preferred_type;
    }

    String ScriptRuntime::resolveManagedComponentClass(const PPtr<CakeScript>& script,
                                                       const String& preferred_type) {
        if (!script.isAssigned()) return preferred_type;
        const ObjectID id = script.getObjectID();
        (void)ResourceManager::Self().loadSync<CakeScript>(id);
        return resolveManagedComponentType(id, preferred_type);
    }

    DynamicArray<String> ScriptRuntime::getManagedComponentClassesForScript(const ObjectID& script_id) {
        ensureManagedComponentScriptMap();
        const auto it = m_script_component_umap.find(script_id);
        return it == m_script_component_umap.end() ? DynamicArray<String>{} : it->second;
    }

    void ScriptRuntime::createSystemInstances() {
        if (!m_call) return;

        for (const auto& [full_name, type_info] : m_system_class_umap) {
            void* args[2] = {
                (void*)type_info.ns.c_str(),
                (void*)type_info.name.c_str()
            };
            void* result = nullptr;
            int rc = m_call(ScriptCommand::CreateInstance, args, &result);
            if (rc == 1) {
                m_system_instance_handles[full_name] = reinterpret_cast<i64>(result);
            }
        }

        DO_DEBUG("create system instances: {}", m_system_instance_handles.size());
    }

    void ScriptRuntime::clearRuntimeState() {
        m_component_class_umap.clear();
        m_system_class_umap.clear();
        m_component_script_umap.clear();
        m_script_component_umap.clear();
        m_script_map_valid = false;
        m_system_instance_handles.clear();
        if (m_call) {
            m_call(ScriptCommand::ResetState, nullptr, nullptr);
        }
    }

    void ScriptRuntime::snapshotFields() {
        m_field_snapshot.clear();
        if (!m_call) return;

        void* result = nullptr;
        m_call(ScriptCommand::Snapshot, nullptr, &result);
        if (!result) return;

        const CoTaskMemResult owned_result(result);
        String json_str(owned_result.get());
        try {
            json snapshot = json::parse(json_str);
            for (auto& [entityStr, fields_obj] : snapshot.items()) {
                ui64 entity_uuid = std::stoull(entityStr);
                auto& snapshots = m_field_snapshot[entity_uuid];
                for (auto& [fieldName, fieldValue] : fields_obj.items()) {
                    snapshots.emplace_back(fieldName, fieldValue.dump());
                }
            }
        } catch (const std::exception& e) {
            DO_ERROR("ScriptRuntime: failed to parse snapshot JSON: {}", e.what());
        }
    }

    void ScriptRuntime::restoreFields() {
        if (!m_call) return;

        void* args[1] = { nullptr };
        String json_str = "{}";
        if (!m_field_snapshot.empty()) {
            json restoreJson = json::object();
            for (const auto& [entity_uuid, snapshots] : m_field_snapshot) {
                json fields_obj = json::object();
                for (const auto& [key, value] : snapshots) {
                    fields_obj[key] = value;
                }
                restoreJson[std::to_string(entity_uuid)] = fields_obj;
            }
            json_str = restoreJson.dump();
        }

        args[0] = (void*)json_str.c_str();
        m_call(ScriptCommand::Restore, args, nullptr);
    }

    void ScriptRuntime::reloadAssemblyClasses() {
        m_component_class_umap.clear();
        m_system_class_umap.clear();
        m_system_instance_handles.clear();

        if (!m_call) {
            DO_ERROR("ScriptRuntime: ScriptHub_Call not available");
            return;
        }

        loadAssemblyClasses();
        createSystemInstances();
    }

    bool ScriptRuntime::listToolActions(DynamicArray<String>& out_actions) {
        out_actions.clear();
        if (!m_call) return false;

        void* result = nullptr;
        int rc = m_call(ScriptCommand::ListToolActions, nullptr, &result);
        if (!result) return false;
        const CoTaskMemResult owned_result(result);
        if (rc != 1) return false;
        String json_str(owned_result.get());
        try {
            json actions = json::parse(json_str);
            if (!actions.is_array()) return false;
            for (const auto& action : actions) {
                if (!action.is_string()) continue;
                out_actions.emplace_back(action.get<std::string>().c_str());
            }
            return true;
        } catch (const std::exception& e) {
            DO_ERROR("ScriptRuntime: failed to parse list_tool_actions JSON: {}", e.what());
            return false;
        }
    }

    bool ScriptRuntime::invokeToolAction(const String& action_name, String& out_error) {
        out_error.clear();
        if (!m_call) return false;

        void* args[1] = { (void*)action_name.c_str() };
        void* result = nullptr;
        int rc = m_call(ScriptCommand::InvokeToolAction, args, &result);
        if (!result) return false;
        const CoTaskMemResult owned_result(result);
        if (rc != 1) return false;
        String json_str(owned_result.get());
        try {
            json response = json::parse(json_str);
            if (!response.value("ok", false)) {
                out_error = String(response.value("error", ""));
                return false;
            }
            return true;
        } catch (const std::exception& e) {
            out_error = String(e.what());
            return false;
        }
    }

    bool ScriptRuntime::fetchScriptGcInfo(ScriptGcInfo& out_info) {
        out_info = {};
        if (!m_call) return false;

        void* result = nullptr;
        const int rc = m_call(ScriptCommand::GcInfo, nullptr, &result);
        if (rc != 1 || !result) return false;

        const CoTaskMemResult owned_result(result);
        try {
            const Json info = Json::parse(owned_result.get());
            out_info.heap_allocated_bytes = info.value("heapAllocatedBytes", 0ull);
            out_info.heap_size_bytes = info.value("heapSizeBytes", 0ull);
            out_info.memory_load_bytes = info.value("memoryLoadBytes", 0ull);
            out_info.gen0_collections = info.value("gen0Collections", 0u);
            out_info.gen1_collections = info.value("gen1Collections", 0u);
            out_info.gen2_collections = info.value("gen2Collections", 0u);
            out_info.assembly_count = info.value("assemblyCount", 0u);
            out_info.object_registry_count = info.value("objectRegistryCount", 0ull);
            out_info.instance_type_cache_count = info.value("instanceTypeCacheCount", 0ull);
            out_info.entity_handle_total = info.value("entityHandleTotal", 0ull);
        }
        catch (const Json::exception& e) {
            DO_ERROR("ScriptRuntime: failed to parse gc_info: {}", e.what());
            return false;
        }
        return true;
    }

    void ScriptRuntime::loadEntityManagedComponentsFromManaged(uint64_t entity_uuid) {
        if (!m_call) return;

        void* args[1] = { &entity_uuid };
        void* result = nullptr;
        m_call(ScriptCommand::GetEntityComponents, args, &result);
        const CoTaskMemResult owned_result(result);
    }

    bool ScriptRuntime::getEntityManagedComponentFields(
        uint64_t entity_uuid, DynamicArray<Pair<String, Json>>& out_components) {
        out_components.clear();
        if (!m_call) return false;

        void* args[1] = { &entity_uuid };
        void* result = nullptr;
        const int rc = m_call(ScriptCommand::GetEntityComponentData, args, &result);
        if (!result) return false;
        const CoTaskMemResult owned_result(result);
        if (rc <= 0) return false;
        try {
            const Json data = Json::parse(owned_result.get());
            if (!data.is_object()) return false;
            for (const auto& [type_name, fields] : data.items()) {
                out_components.emplace_back(String(type_name), fields);
            }
        }
        catch (const Json::exception& e) {
            DO_ERROR("ScriptRuntime: failed to parse managed component data: {}", e.what());
            out_components.clear();
            return false;
        }
        return true;
    }

    bool ScriptRuntime::getManagedComponentDefaults(const String& full_name, Json& out) {
        out = Json::object();
        if (!m_call || !m_component_class_umap.contains(full_name)) return false;
        void* args[1] = { (void*)full_name.c_str() };
        void* result = nullptr;
        const int rc = m_call(ScriptCommand::GetComponentDefaults, args, &result);
        const CoTaskMemResult owned_result(result);
        if (rc != 1 || !result) return false;
        out = Json::parse(owned_result.get(), nullptr, false);
        return out.is_object();
    }

    bool ScriptRuntime::getManagedComponentMetadata(const String& full_name, Json& out) {
        if (!m_call || !m_component_class_umap.contains(full_name)) return false;
        void* args[1] = { (void*)full_name.c_str() };
        void* result = nullptr;
        const int rc = m_call(ScriptCommand::GetComponentMetadata, args, &result);
        const CoTaskMemResult owned_result(result);
        if (rc != 1 || !result) return false;
        out = Json::parse(owned_result.get(), nullptr, false);
        return out.is_array();
    }

    bool ScriptRuntime::setEntityManagedComponentFields(
        uint64_t entity_uuid, const String& full_name, const Json& fields) {
        if (!m_call || !fields.is_object()) return false;

        const String json_str = fields.dump().c_str();
        void* args[3] = { &entity_uuid, (void*)full_name.c_str(), (void*)json_str.c_str() };
        return m_call(ScriptCommand::SetEntityComponentData, args, nullptr) == 1;
    }

    bool ScriptRuntime::addEntityManagedComponentFromManaged(uint64_t entity_uuid, const String& full_name) {
        if (!m_call) return false;

        void* args[2] = { &entity_uuid, (void*)full_name.c_str() };
        void* result = nullptr;
        int rc = m_call(ScriptCommand::AddEntityComponent, args, &result);
        return rc == 1;
    }

    bool ScriptRuntime::removeEntityManagedComponentFromManaged(uint64_t entity_uuid, const String& full_name) {
        if (!m_call) return false;

        void* args[2] = { &entity_uuid, (void*)full_name.c_str() };
        void* result = nullptr;
        int rc = m_call(ScriptCommand::RemoveEntityComponent, args, &result);
        return rc == 1;
    }

    void ScriptRuntime::removeEntityFromManagedWorld(uint64_t entity_uuid) {
        if (!m_call) return;

        void* args[1] = { &entity_uuid };
        m_call(ScriptCommand::RemoveEntity, args, nullptr);
    }

    void ScriptRuntime::onRuntimeStart() {
        DO_PROFILE_SCOPE_CATEGORY("ScriptRuntime::onRuntimeStart", "script");
        if (m_invoke_start) {
            m_invoke_start();
        } else if (m_call) {
            m_call(ScriptCommand::InvokeStart, nullptr, nullptr);
        }
    }

    void ScriptRuntime::onRuntimeUpdate() {
        DO_PROFILE_SCOPE_CATEGORY("ScriptRuntime::onRuntimeUpdate", "script");
        if (m_invoke_update) {
            m_invoke_update();
        } else if (m_call) {
            m_call(ScriptCommand::InvokeUpdate, nullptr, nullptr);
        }
    }

    void ScriptRuntime::onRuntimeFixedUpdate() {
        DO_PROFILE_SCOPE_CATEGORY("ScriptRuntime::onRuntimeFixedUpdate", "script");
        if (m_invoke_fixed_update) {
            m_invoke_fixed_update();
        } else if (m_call) {
            m_call(ScriptCommand::InvokeFixedUpdate, nullptr, nullptr);
        }
    }

    void ScriptRuntime::onRuntimeFinalize() {
        DO_PROFILE_SCOPE_CATEGORY("ScriptRuntime::onRuntimeFinalize", "script");
        if (m_invoke_finalize) {
            m_invoke_finalize();
        } else if (m_call) {
            m_call(ScriptCommand::InvokeFinalize, nullptr, nullptr);
        }
    }

} // dodoe
