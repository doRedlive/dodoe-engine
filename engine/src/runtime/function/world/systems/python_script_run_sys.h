// do@Redlive

#pragma once

#include "runtime/function/world/systems/system.h"
#include "runtime/function/world/entity.h"

namespace dodoe {

    class PythonScriptExtension;

    struct PythonScriptInstanceState {
        Entity entity{};
        FsPath path{};
        std::filesystem::file_time_type modified{};
        UInt64 size{0};
        bool exists{false};
        bool loaded{false};
        bool started{false};
    };

    class PythonScriptRunSystem final : public System {
    public:
        ~PythonScriptRunSystem() override = default;

        [[nodiscard]] SystemAccess getAccess() const override;
        void start(Registry& registry) override;
        void update(Registry& registry, float dt) override;
        void fixedUpdate(float fixed_dt) override;
        void finalize(Registry& registry) override;

    private:
        void synchronizeRegistry(Registry& registry, bool poll_file_changes);
        void synchronizeScript(Entity entity,
                               bool poll_file_changes,
                               DynamicArray<Entity>& active_entities);
        void startScripts(Registry& registry);
        void updateScripts(Registry& registry, float dt);
        void dispatchAnimationEvents(Registry& registry);
        void finalizeRegistry(Registry& registry);
        void removeInactiveScripts(Scene& scene, const DynamicArray<Entity>& active_entities);
        [[nodiscard]] static FsPath resolveScriptPath(const String& script_path);
        [[nodiscard]] static PythonScriptInstanceState getScriptSignature(const FsPath& path);
        [[nodiscard]] static UInt64 getInstanceKey(Entity entity);
        [[nodiscard]] PythonScriptExtension* getExtension() const;

        DynamicArray<PythonScriptInstanceState> m_instances{};
        float m_reload_poll_elapsed{0.0f};
    };

} // namespace dodoe
