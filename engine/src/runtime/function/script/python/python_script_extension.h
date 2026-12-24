// do@Redlive

#pragma once

#include "runtime/function/script/script_extension.h"
#include "runtime/function/world/entity.h"

namespace dodoe {

    class PythonScriptExtension final : public ScriptExtension {
    public:
        ~PythonScriptExtension() override;

        Bool initialize() override;
        void shutdown() override;
        void onRuntimeStart() override;
        void onRuntimeUpdate(float dt) override;
        void onRuntimeFixedUpdate(float fixed_dt) override;
        void onRuntimeFinalize() override;

        Bool executeFile(const FsPath& path);
        Bool loadEntityBehaviour(UInt64 instance_key, Entity entity, const FsPath& path);
        void invokeEntityBehaviour(UInt64 instance_key, const char* callback_name, float dt = 0.0f, bool pass_dt = false);
        void unloadEntityBehaviour(UInt64 instance_key, bool invoke_finalize = true);
        void clearProjectModules();

    private:
        struct PythonState;
        void ensureProjectPaths();
        void loadMainScript();
        Bool invokeMainCallback(const char* callback_name, float dt = 0.0f, bool pass_dt = false);

        PythonState* m_state{nullptr};
        Bool m_main_loaded{false};
        Bool m_main_started{false};
        UnorderedSet<String> m_failed_callbacks{};
    };

} // namespace dodoe
