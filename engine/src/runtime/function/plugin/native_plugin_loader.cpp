// do@Redlive

#include "native_plugin_loader.h"

#include <stdexcept>

namespace dodoe {

    static_assert(static_cast<Int32>(PluginEvent::Start) == DODOE_START);
    static_assert(static_cast<Int32>(PluginEvent::Update) == DODOE_UPDATE);
    static_assert(static_cast<Int32>(PluginEvent::FixedUpdate) == DODOE_FIXED_UPDATE);
    static_assert(static_cast<Int32>(PluginEvent::Stop) == DODOE_STOP);

    class NativePluginModule final : public PluginModule {
        String m_id;
        String m_directory;
        String m_project;
        DodoePluginHostV1 m_host{};
        DodoePluginV1 m_api{};

    public:
        explicit NativePluginModule(PluginModuleType type) : PluginModule(type) {}

        ~NativePluginModule() override {
            if (m_api.disable) m_api.disable(m_api.instance);
        }

        void enable(const PluginModuleContext& context, DodoePluginEnableFn entry) {
            m_id = context.descriptor.id;
            m_directory = PluginPathString(context.descriptor.directory);
            m_project = PluginPathString(context.project);
            m_host = {1, m_id.c_str(), m_directory.c_str(), m_project.c_str(),
                      context.type == PluginModuleType::Editor, &LogMessage};
            if (entry(&m_host, &m_api) != 1) throw std::runtime_error("Native enable failed");

            if (m_api.tool_count && (!m_host.editor_module || !m_api.tools)) {
                throw std::runtime_error("Invalid native tool table");
            }
            for (UInt32 i = 0; i < m_api.tool_count; ++i) {
                const auto& tool = m_api.tools[i];
                if (!tool.path || !tool.invoke) throw std::runtime_error("Invalid native tool");
                registerTool(tool.path);
            }
        }

        [[nodiscard]] Bool dependsOnAssembly() const override { return false; }

        [[nodiscard]] Bool invokeTool(Size_t index) const override {
            return index < m_api.tool_count && m_api.tools[index].invoke(m_api.instance) == 1;
        }

    private:
        static void LogMessage(const char* message) {
            if (message) DO_INFO("[Plugin] {}", message);
        }

        void onRuntimeEvent(PluginEvent event, Float dt) override {
            if (m_api.runtime_event) m_api.runtime_event(m_api.instance, static_cast<Int32>(event), dt);
        }
    };

    PluginModuleHandle NativePluginLoader::load(const PluginModuleContext& context) const {
        const auto entry = ResolveEntry(context.file);
        auto module = create_scope<NativePluginModule>(context.type);
        module->enable(context, entry);
        return PluginModuleHandle(std::move(module));
    }

} // dodoe
