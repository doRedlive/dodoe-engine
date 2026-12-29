// do@Redlive

#include "managed_plugin_loader.h"

#include <combaseapi.h>
#include <stdexcept>

namespace dodoe {

    namespace {
        class ScriptResult {
            void* m_data{nullptr};

        public:
            ScriptResult() = default;
            ScriptResult(const ScriptResult&) = delete;
            ScriptResult& operator=(const ScriptResult&) = delete;
            ~ScriptResult() { CoTaskMemFree(m_data); }

            [[nodiscard]] Json request(ScriptCallFn call, ScriptCommand command, String payload = {}) {
                if (!call) throw std::runtime_error("C# host unavailable");
                void* args[] = {payload.data()};
                if (call(command, args, &m_data) != 1 || !m_data) {
                    throw std::runtime_error("Plugin request failed");
                }
                return Json::parse(static_cast<const char*>(m_data));
            }
        };
    }

    class ManagedPluginModule final : public PluginModule {
        ScriptCallFn m_call;
        Int32 m_handle{0};

    public:
        ManagedPluginModule(PluginModuleType type, ScriptCallFn call) : PluginModule(type), m_call(call) {}

        ~ManagedPluginModule() override {
            if (!m_handle) return;
            void* args[] = {handle()};
            m_call(ScriptCommand::UnloadPlugin, args, nullptr);
        }

        void enable(const PluginModuleContext& context) {
            const auto& desc = context.descriptor;
            Json dependencies = Json::object();
            for (const auto& [id, version] : desc.dependencies) dependencies[id.c_str()] = version;
            const Json request = {
                {"id", desc.id}, {"file", PluginPathString(context.file)}, {"directory", PluginPathString(desc.directory)},
                {"project", PluginPathString(context.project)}, {"editor", context.type == PluginModuleType::Editor},
                {"dependencies", dependencies}
            };
            const auto result = ScriptResult{}.request(m_call, ScriptCommand::LoadPlugin, ToString(request));
            if (result.contains("error")) throw std::runtime_error(result.at("error").get<String>());
            m_handle = result.at("handle").get<Int32>();
            if (!m_handle) throw std::runtime_error("Missing managed plugin handle");
            for (const auto& path : result.at("tools")) registerTool(path.get<String>());
        }

        [[nodiscard]] Bool dependsOnAssembly() const override { return true; }

        [[nodiscard]] Bool invokeTool(Size_t index) const override {
            if (index >= tools().size()) return false;
            const auto& path = tools()[index];
            try {
                const auto result = ScriptResult{}.request(m_call, ScriptCommand::InvokeToolAction, path);
                if (result.value("ok", false)) return true;
                DO_ERROR("Plugin tool '{}': {}", path, result.value("error", String{}));
            } catch (const std::exception& ex) {
                DO_ERROR("Plugin tool '{}': {}", path, ex.what());
            }
            return false;
        }

    private:
        [[nodiscard]] void* handle() const {
            return reinterpret_cast<void*>(static_cast<Size_t>(m_handle));
        }

        void onRuntimeEvent(PluginEvent event, Float dt) override {
            Int32 kind = static_cast<Int32>(event);
            void* args[] = {handle(), &kind, &dt};
            m_call(ScriptCommand::PluginEvent, args, nullptr);
        }
    };

    PluginModuleHandle ManagedPluginLoader::load(const PluginModuleContext& context) const {
        auto module = create_scope<ManagedPluginModule>(context.type, m_call);
        module->enable(context);
        return PluginModuleHandle(std::move(module));
    }

    UnorderedSet<String> ManagedPluginLoader::scriptTools() const {
        UnorderedSet<String> paths;
        if (m_call) {
            for (const auto& path : ScriptResult{}.request(m_call, ScriptCommand::ListToolActions)) {
                paths.insert(path.get<String>());
            }
        }
        return paths;
    }

} // dodoe
