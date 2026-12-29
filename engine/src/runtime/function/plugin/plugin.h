// do@Redlive

#pragma once

#include "plugin_descriptor.h"

namespace dodoe {

    enum class PluginEvent : Int32 { Start = 1, Update, FixedUpdate, Stop };

    class PluginModule {
        PluginModuleType m_type;
        DynamicArray<String> m_tools;

    public:
        explicit PluginModule(PluginModuleType type) : m_type(type) {}
        virtual ~PluginModule() = default;
        PluginModule(const PluginModule&) = delete;
        PluginModule& operator=(const PluginModule&) = delete;

        [[nodiscard]] const DynamicArray<String>& tools() const { return m_tools; }
        [[nodiscard]] virtual Bool dependsOnAssembly() const = 0;
        [[nodiscard]] virtual Bool invokeTool(Size_t index) const = 0;
        void dispatch(PluginEvent event, Float dt);

    protected:
        void registerTool(const String& path);
        virtual void onRuntimeEvent(PluginEvent event, Float dt) = 0;
    };

    class PluginModuleHandle {
        PluginModule* m_module;
        void (*m_destroy)(PluginModule*);

    public:
        template <typename T>
        explicit PluginModuleHandle(Scope<T>&& module)
            : m_module(module.release()), m_destroy([](PluginModule* value) {
                Scope<T> owned(static_cast<T*>(value));
            }) {}

        PluginModuleHandle(PluginModuleHandle&& other) noexcept
            : m_module(std::exchange(other.m_module, nullptr)), m_destroy(other.m_destroy) {}
        PluginModuleHandle(const PluginModuleHandle&) = delete;
        PluginModuleHandle& operator=(const PluginModuleHandle&) = delete;
        ~PluginModuleHandle() { if (m_module) m_destroy(m_module); }

        [[nodiscard]] PluginModule* get() const { return m_module; }
        [[nodiscard]] PluginModule* operator->() const { return m_module; }
    };

    class PluginInstance {
        struct Tool {
            const PluginModule* owner;
            Size_t index;
        };

        PluginDescriptor m_descriptor;
        DynamicArray<PluginModuleHandle> m_modules;
        OrderedMap<String, Tool> m_tools;

    public:
        explicit PluginInstance(const PluginDescriptor& descriptor) : m_descriptor(descriptor) {}
        ~PluginInstance();

        [[nodiscard]] const PluginDescriptor& descriptor() const { return m_descriptor; }
        [[nodiscard]] const String& id() const { return m_descriptor.id; }
        [[nodiscard]] Bool isEmpty() const { return m_modules.empty(); }
        [[nodiscard]] Bool dependsOn(const String& id) const;
        [[nodiscard]] Bool dependsOnAssembly() const;
        [[nodiscard]] Optional<Bool> invokeTool(const String& path) const;
        void appendTools(DynamicArray<String>& paths) const;
        void addModule(PluginModuleHandle module);
        void dispatch(PluginEvent event, Float dt);
    };

} // dodoe
