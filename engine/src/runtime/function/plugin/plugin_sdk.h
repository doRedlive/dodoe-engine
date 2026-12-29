// do@Redlive

#pragma once

#include "plugin_api.h"
#include <stddef.h>

namespace dodoe {

    namespace sdk {
        using Bool = bool;
        using Float = float;
        using Size_t = size_t;

        class Plugin {
            const DodoePluginHostV1* m_host{nullptr};

        public:
            Plugin() = default;
            virtual ~Plugin() = default;
            Plugin(const Plugin&) = delete;
            Plugin& operator=(const Plugin&) = delete;

            template <typename T>
            static int Enable(const DodoePluginHostV1* host, DodoePluginV1* out) noexcept {
                if (!out) return 0;
                *out = {};
                if (!host || host->api_version != 1 || (host->editor_module != 0) != T::kEditorModule) return 0;

                Plugin* plugin = nullptr;
                try {
                    plugin = new T();
                    plugin->m_host = host;
                    if (plugin->onEnable()) {
                        out->instance = plugin;
                        out->disable = &Disable;
                        plugin->bind(*out);
                        return 1;
                    }
                } catch (...) {
                    if (plugin) plugin->log("Plugin enable failed");
                }
                if (plugin) Disable(plugin);
                return 0;
            }

        protected:
            [[nodiscard]] const char* id() const { return m_host->id; }
            [[nodiscard]] const char* directory() const { return m_host->directory; }
            [[nodiscard]] const char* projectDirectory() const { return m_host->project_directory; }

            void log(const char* message) const noexcept {
                if (m_host && m_host->log) m_host->log(message);
            }

            virtual Bool onEnable() { return true; }
            virtual void onDisable() {}

        private:
            virtual void bind(DodoePluginV1& api) const noexcept = 0;

            static void Disable(void* instance) noexcept {
                auto* plugin = static_cast<Plugin*>(instance);
                try {
                    plugin->onDisable();
                } catch (...) {
                    plugin->log("Plugin disable failed");
                }
                delete plugin;
            }
        };

        class EditorPlugin : public Plugin {
            const DodoePluginToolV1* m_tools{nullptr};
            uint32_t m_count{0};

        public:
            static constexpr Bool kEditorModule = true;

        protected:
            using Tool = DodoePluginToolV1;

            template <auto Method>
            static constexpr Tool Bind(const char* path) {
                return {path, [](void* instance) noexcept -> int {
                    auto* plugin = static_cast<Plugin*>(instance);
                    try {
                        return Invoke(plugin, Method) ? 1 : 0;
                    } catch (...) {
                        static_cast<EditorPlugin*>(plugin)->log("Plugin tool failed");
                        return 0;
                    }
                }};
            }

            template <auto& Tools>
            void registerTools() {
                setTools(Tools);
            }

        private:
            template <Size_t Count>
            void setTools(const Tool (&tools)[Count]) {
                static_assert(Count <= UINT32_MAX);
                m_tools = tools;
                m_count = static_cast<uint32_t>(Count);
            }

            template <typename T>
            static Bool Invoke(Plugin* plugin, Bool (T::*method)()) {
                auto* target = dynamic_cast<T*>(plugin);
                return target && (target->*method)();
            }

            void bind(DodoePluginV1& api) const noexcept final {
                api.tools = m_tools;
                api.tool_count = m_count;
            }
        };

        class RuntimePlugin : public Plugin {
        public:
            static constexpr Bool kEditorModule = false;

        protected:
            virtual void onStart() {}
            virtual void onUpdate(Float) {}
            virtual void onFixedUpdate(Float) {}
            virtual void onStop() {}

        private:
            void bind(DodoePluginV1& api) const noexcept final {
                api.runtime_event = &Dispatch;
            }

            static void Dispatch(void* instance, int event, Float dt) noexcept {
                auto* plugin = static_cast<RuntimePlugin*>(static_cast<Plugin*>(instance));
                try {
                    switch (event) {
                        case DODOE_START: plugin->onStart(); break;
                        case DODOE_UPDATE: plugin->onUpdate(dt); break;
                        case DODOE_FIXED_UPDATE: plugin->onFixedUpdate(dt); break;
                        case DODOE_STOP: plugin->onStop(); break;
                    }
                } catch (...) {
                    plugin->log("Plugin runtime callback failed");
                }
            }
        };
    }

} // dodoe

#define DODOE_EXPORT_PLUGIN(Type) \
    extern "C" DODOE_PLUGIN_EXPORT int DodoePluginEnableV1(const DodoePluginHostV1* host, DodoePluginV1* out) { \
        return ::dodoe::sdk::Plugin::Enable<Type>(host, out); \
    }
