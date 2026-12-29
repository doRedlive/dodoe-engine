// do@Redlive

#include "python_script_run_sys.h"

#include "runtime/core/context/system_context.h"
#include "runtime/core/project/project.h"
#include "runtime/function/world/components/id_component.h"
#include "runtime/function/world/components/python_script_component.h"
#include "runtime/function/world/components/animator_component.h"
#include "runtime/function/world/entity.h"
#include "runtime/function/world/scene.h"
#include "runtime/function/world/world.h"
#include "runtime/function/script/script_system.h"

#if defined(DODOE_PYTHON_ENABLED)
#include "runtime/function/script/python/python_script_extension.h"
#endif

namespace dodoe {

    SystemAccess PythonScriptRunSystem::getAccess() const {
        return SystemAccessBuilder{}
            .writesComponents<PythonScriptComponent>()
            .hasStructuralChanges()
            .build();
    }

    void PythonScriptRunSystem::start(Registry& registry) {
#if defined(DODOE_PYTHON_ENABLED)
        // Drop cached project modules so every Play run imports the latest scripts.
        if (PythonScriptExtension* extension = getExtension()) {
            extension->clearProjectModules();
        }
        synchronizeRegistry(registry, true);
        startScripts(registry);
#else
        (void)registry;
#endif
    }

    void PythonScriptRunSystem::update(Registry& registry, const float dt) {
#if defined(DODOE_PYTHON_ENABLED)
        m_reload_poll_elapsed += std::max(0.0f, dt);
        const bool poll_file_changes = m_reload_poll_elapsed >= 0.5f;
        if (poll_file_changes) m_reload_poll_elapsed = 0.0f;
        synchronizeRegistry(registry, poll_file_changes);
        startScripts(registry);
        updateScripts(registry, dt);
        dispatchAnimationEvents(registry);
#else
        (void)registry;
        (void)dt;
#endif
    }

    void PythonScriptRunSystem::fixedUpdate(const float fixed_dt) {
#if defined(DODOE_PYTHON_ENABLED)
        World* world = GetWorld();
        PythonScriptExtension* extension = getExtension();
        if (!world || !extension) return;
        for (const PythonScriptInstanceState& instance : m_instances) {
            if (!instance.loaded || !instance.started || !instance.entity.valid()) continue;
            Scene* scene = instance.entity.getScene();
            if (!scene || !world->containsScene(scene) ||
                !scene->registry().valid(instance.entity.handle())) continue;
            extension->invokeEntityBehaviour(getInstanceKey(instance.entity), "onFixedUpdate", fixed_dt, true);
        }
#else
        (void)fixed_dt;
#endif
    }

    void PythonScriptRunSystem::finalize(Registry& registry) {
#if defined(DODOE_PYTHON_ENABLED)
        finalizeRegistry(registry);
#else
        (void)registry;
#endif
    }

    void PythonScriptRunSystem::synchronizeRegistry(Registry& registry, const bool poll_file_changes) {
#if defined(DODOE_PYTHON_ENABLED)
        World* world = GetWorld();
        for (auto instance = m_instances.begin(); instance != m_instances.end();) {
            Scene* scene = instance->entity.getScene();
            if (!world || !scene || !world->containsScene(scene)) {
                if (PythonScriptExtension* extension = getExtension()) {
                    extension->unloadEntityBehaviour(getInstanceKey(instance->entity), true);
                }
                instance = m_instances.erase(instance);
            } else {
                ++instance;
            }
        }

        Scene* scene = registry.scene_context;
        if (!scene) return;

        DynamicArray<Entity> active_entities;
        DynamicArray<Entity> script_entities;
        for (Entity entity : registry.view<IDComponent, PythonScriptComponent>()) {
            script_entities.push_back(entity);
        }
        for (Entity entity : script_entities) {
            if (registry.valid(entity.handle())) {
                synchronizeScript(entity, poll_file_changes, active_entities);
            }
        }
        removeInactiveScripts(*scene, active_entities);
#else
        (void)registry;
        (void)poll_file_changes;
#endif
    }

    void PythonScriptRunSystem::synchronizeScript(
        Entity entity,
        const bool poll_file_changes,
        DynamicArray<Entity>& active_entities) {
#if defined(DODOE_PYTHON_ENABLED)
        const PythonScriptComponent component = entity.getComponent<PythonScriptComponent>();
        if (!component.enabled || component.script_path.empty()) return;

        active_entities.push_back(entity);
        const FsPath path = resolveScriptPath(component.script_path);
        auto instance = std::find_if(m_instances.begin(), m_instances.end(), [&entity](const auto& candidate) {
            return candidate.entity == entity;
        });
        const bool path_changed = instance == m_instances.end() || instance->path != path;

        PythonScriptInstanceState signature{};
        if (path_changed || poll_file_changes) {
            signature = getScriptSignature(path);
        } else {
            signature = *instance;
        }

        if (!path_changed && signature.exists == instance->exists &&
            signature.size == instance->size && signature.modified == instance->modified) return;

        const UInt64 instance_key = getInstanceKey(entity);
        PythonScriptExtension* extension = getExtension();
        if (instance != m_instances.end()) {
            if (extension) extension->unloadEntityBehaviour(instance_key, true);
            m_instances.erase(instance);
        }

        signature.entity = entity;
        signature.path = path;
        if (extension) {
            signature.loaded = extension->loadEntityBehaviour(instance_key, entity, path);
        } else {
            static bool warned_python_unavailable = false;
            if (!warned_python_unavailable) {
                DO_WARN("PythonScriptRunSystem: Python extension is unavailable or disabled");
                warned_python_unavailable = true;
            }
        }
        m_instances.push_back(std::move(signature));
#else
        (void)entity;
        (void)poll_file_changes;
        (void)active_entities;
#endif
    }

    void PythonScriptRunSystem::startScripts(Registry& registry) {
#if defined(DODOE_PYTHON_ENABLED)
        Scene* scene = registry.scene_context;
        PythonScriptExtension* extension = getExtension();
        if (!scene || !extension) return;
        for (PythonScriptInstanceState& instance : m_instances) {
            if (instance.entity.getScene() != scene || !instance.loaded || instance.started ||
                !registry.valid(instance.entity.handle())) continue;
            extension->invokeEntityBehaviour(getInstanceKey(instance.entity), "onStart");
            instance.started = true;
        }
#else
        (void)registry;
#endif
    }

    void PythonScriptRunSystem::updateScripts(Registry& registry, const float dt) {
#if defined(DODOE_PYTHON_ENABLED)
        Scene* scene = registry.scene_context;
        PythonScriptExtension* extension = getExtension();
        if (!scene || !extension) return;
        for (PythonScriptInstanceState& instance : m_instances) {
            if (instance.entity.getScene() == scene && instance.loaded && instance.started &&
                registry.valid(instance.entity.handle())) {
                extension->invokeEntityBehaviour(getInstanceKey(instance.entity), "onUpdate", dt, true);
            }
        }
#else
        (void)registry;
        (void)dt;
#endif
    }

    void PythonScriptRunSystem::dispatchAnimationEvents(Registry& registry) {
#if defined(DODOE_PYTHON_ENABLED)
        Scene* scene = registry.scene_context;
        PythonScriptExtension* extension = getExtension();
        if (!scene || !extension) return;
        for (const PythonScriptInstanceState& instance : m_instances) {
            if (instance.entity.getScene() != scene || !instance.loaded || !instance.started) continue;
            if (!registry.valid(instance.entity.handle())) continue;
            if (!instance.entity.hasComponent<AnimatorComponent>()) continue;
            const auto& animator = instance.entity.getComponent<AnimatorComponent>();
            const AnimatorInstance* runtime = FindAnimatorInstance(animator);
            if (!runtime) continue;
            for (const String& event_name : runtime->pending_events) {
                if (event_name.empty()) continue;
                extension->invokeEntityBehaviour(getInstanceKey(instance.entity), event_name.c_str());
            }
        }
#else
        (void)registry;
#endif
    }

    void PythonScriptRunSystem::finalizeRegistry(Registry& registry) {
#if defined(DODOE_PYTHON_ENABLED)
        Scene* scene = registry.scene_context;
        if (!scene) return;
        PythonScriptExtension* extension = getExtension();
        for (auto instance = m_instances.begin(); instance != m_instances.end();) {
            if (instance->entity.getScene() != scene) {
                ++instance;
                continue;
            }
            if (extension) extension->unloadEntityBehaviour(getInstanceKey(instance->entity), true);
            instance = m_instances.erase(instance);
        }
#else
        (void)registry;
#endif
    }

    void PythonScriptRunSystem::removeInactiveScripts(
        Scene& scene,
        const DynamicArray<Entity>& active_entities) {
#if defined(DODOE_PYTHON_ENABLED)
        PythonScriptExtension* extension = getExtension();
        for (auto instance = m_instances.begin(); instance != m_instances.end();) {
            if (instance->entity.getScene() != &scene ||
                std::find(active_entities.begin(), active_entities.end(), instance->entity) != active_entities.end()) {
                ++instance;
                continue;
            }
            if (extension) extension->unloadEntityBehaviour(getInstanceKey(instance->entity), true);
            instance = m_instances.erase(instance);
        }
#else
        (void)scene;
        (void)active_entities;
#endif
    }

    FsPath PythonScriptRunSystem::resolveScriptPath(const String& script_path) {
        FsPath path(script_path);
        if (path.is_relative()) {
            path = Project::ActiveProject()
                ? Project::AssetDirectory() / path
                : std::filesystem::absolute(path);
        }
        return path.lexically_normal();
    }

    PythonScriptInstanceState PythonScriptRunSystem::getScriptSignature(const FsPath& path) {
        PythonScriptInstanceState signature{};
        signature.path = path;
        std::error_code error;
        if (!std::filesystem::is_regular_file(path, error) || error) return signature;
        signature.modified = std::filesystem::last_write_time(path, error);
        if (error) return {};
        signature.size = static_cast<UInt64>(std::filesystem::file_size(path, error));
        if (error) return {};
        signature.exists = true;
        return signature;
    }

    UInt64 PythonScriptRunSystem::getInstanceKey(const Entity entity) {
        return static_cast<UInt64>(entity.uuid());
    }

    PythonScriptExtension* PythonScriptRunSystem::getExtension() const {
#if defined(DODOE_PYTHON_ENABLED)
        if (ScriptSystem* script_system = GetScriptSystem()) {
            return script_system->getExtension<PythonScriptExtension>();
        }
#endif
        return nullptr;
    }

} // namespace dodoe
