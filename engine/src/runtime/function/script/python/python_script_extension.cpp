// do@Redlive

#include "python_script_extension.h"

#include "runtime/core/project/project.h"

#ifdef DODOE_PYTHON_ENABLED
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <pybind11/embed.h>
#include "py_bindings.h"
#endif

namespace dodoe {

#ifdef DODOE_PYTHON_ENABLED
    struct PythonScriptExtension::PythonState {
        struct EntityBehaviour {
            FsPath path{};
            pybind11::dict globals{};
            pybind11::object instance{};
            UnorderedSet<String> failed_callbacks{};
        };

        pybind11::scoped_interpreter interpreter{};
        pybind11::dict main_script{};
        std::unordered_map<UInt64, EntityBehaviour> entity_behaviours{};
    };
#endif

    PythonScriptExtension::~PythonScriptExtension() {
        shutdown();
    }

    Bool PythonScriptExtension::initialize() {
#ifdef DODOE_PYTHON_ENABLED
        if (m_state) {
            return true;
        }
        try {
            m_state = new PythonState();
            pybind11::module_::import("dodoe");
            return true;
        } catch (const std::exception& error) {
            DO_ERROR("PythonScriptExtension: failed to initialize Python: {}", error.what());
            delete m_state;
            m_state = nullptr;
            return false;
        } catch (...) {
            DO_ERROR("PythonScriptExtension: failed to initialize Python (unknown error)");
            delete m_state;
            m_state = nullptr;
            return false;
        }
#else
        DO_WARN("PythonScriptExtension: Python support is disabled at build time");
        return false;
#endif
    }

    void PythonScriptExtension::shutdown() {
#ifdef DODOE_PYTHON_ENABLED
        if (m_state) {
            {
                pybind11::gil_scoped_acquire acquire;
                m_state->entity_behaviours.clear();
                m_state->main_script = pybind11::dict{};
            }
            py_bindings::Shutdown();
            delete m_state;
            m_state = nullptr;
        }
#endif
        m_main_loaded = false;
        m_main_started = false;
        m_failed_callbacks.clear();
    }

    void PythonScriptExtension::ensureProjectPaths() {
#ifdef DODOE_PYTHON_ENABLED
        if (!m_state || !Project::ActiveProject()) return;
        try {
            pybind11::object sys_path = pybind11::module_::import("sys").attr("path");
            const FsPath asset_dir = Project::AssetDirectory();
            const String project_paths[] = {(asset_dir / "Scripts").string(), asset_dir.string()};
            for (const String& path : project_paths) {
                if (pybind11::cast<bool>(sys_path.attr("__contains__")(pybind11::str(path)))) continue;
                sys_path.attr("insert")(0, pybind11::str(path));
            }
        } catch (const pybind11::error_already_set& error) {
            DO_ERROR("PythonScriptExtension: failed to extend sys.path: {}", error.what());
        } catch (const std::exception& error) {
            DO_ERROR("PythonScriptExtension: failed to extend sys.path: {}", error.what());
        }
#endif
    }

    void PythonScriptExtension::clearProjectModules() {
#ifdef DODOE_PYTHON_ENABLED
        if (!m_state || !Project::ActiveProject()) return;
        std::error_code path_error;
        FsPath root = std::filesystem::absolute(Project::AssetDirectory() / "Scripts", path_error);
        if (path_error) {
            path_error.clear();
            root = (Project::AssetDirectory() / "Scripts").lexically_normal();
        } else {
            root = root.lexically_normal();
        }
        String root_key = root.generic_string();
        std::transform(root_key.begin(), root_key.end(), root_key.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (!root_key.empty() && root_key.back() != '/') root_key.push_back('/');

        try {
            pybind11::gil_scoped_acquire acquire;
            pybind11::object sys_modules = pybind11::module_::import("sys").attr("modules");
            pybind11::dict modules = pybind11::reinterpret_borrow<pybind11::dict>(sys_modules);
            DynamicArray<String> to_remove;
            for (auto item : modules) {
                pybind11::handle module_name = item.first;
                pybind11::handle module = item.second;
                if (!pybind11::hasattr(module, "__file__")) continue;
                pybind11::object file_attr = module.attr("__file__");
                if (file_attr.is_none()) continue;
                String file;
                try {
                    file = pybind11::cast<String>(file_attr);
                } catch (...) {
                    continue;
                }
                if (file.empty()) continue;
                std::error_code file_error;
                FsPath file_path = std::filesystem::absolute(FsPath(std::string(file)), file_error);
                if (file_error) continue;
                String file_key = file_path.lexically_normal().generic_string();
                std::transform(file_key.begin(), file_key.end(), file_key.begin(),
                               [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                if (file_key.rfind(root_key, 0) != 0) continue;
                try {
                    to_remove.push_back(pybind11::cast<String>(module_name));
                } catch (...) {
                }
            }
            for (const String& name : to_remove) {
                modules.attr("pop")(pybind11::str(name), pybind11::none());
            }
        } catch (const pybind11::error_already_set& error) {
            DO_ERROR("PythonScriptExtension: failed to clear project modules: {}", error.what());
        } catch (const std::exception& error) {
            DO_ERROR("PythonScriptExtension: failed to clear project modules: {}", error.what());
        }
#endif
    }

    void PythonScriptExtension::onRuntimeStart() {
#ifdef DODOE_PYTHON_ENABLED
        if (!m_state) {
            DO_WARN("Python runtime start skipped: interpreter is not initialized");
            return;
        }
        pybind11::gil_scoped_acquire acquire;
        ensureProjectPaths();
        DO_INFO("Python runtime started; searching for project Scripts/main.py");
        loadMainScript();
        if (m_main_loaded) {
            m_main_started = invokeMainCallback("doStart");
        }
#endif
    }

    void PythonScriptExtension::onRuntimeUpdate(const float dt) {
#ifdef DODOE_PYTHON_ENABLED
        if (m_main_started) invokeMainCallback("doUpdate", dt, true);
#else
        (void)dt;
#endif
    }

    void PythonScriptExtension::onRuntimeFixedUpdate(const float fixed_dt) {
#ifdef DODOE_PYTHON_ENABLED
        if (m_main_started) invokeMainCallback("doFixedUpdate", fixed_dt, true);
#else
        (void)fixed_dt;
#endif
    }

    void PythonScriptExtension::onRuntimeFinalize() {
#ifdef DODOE_PYTHON_ENABLED
        if (m_main_started) invokeMainCallback("doFinalize");
        if (m_state) {
            DynamicArray<UInt64> instance_keys;
            instance_keys.reserve(m_state->entity_behaviours.size());
            for (const auto& [key, behaviour] : m_state->entity_behaviours) {
                (void)behaviour;
                instance_keys.push_back(key);
            }
            for (UInt64 key : instance_keys) unloadEntityBehaviour(key, true);
            pybind11::gil_scoped_acquire acquire;
            m_state->main_script = pybind11::dict{};
        }
#endif
        m_main_loaded = false;
        m_main_started = false;
        m_failed_callbacks.clear();
    }

    void PythonScriptExtension::loadMainScript() {
#ifdef DODOE_PYTHON_ENABLED
        pybind11::gil_scoped_acquire acquire;
        m_state->main_script = pybind11::dict{};
        m_main_loaded = false;
        m_main_started = false;
        m_failed_callbacks.clear();

        if (!Project::ActiveProject()) return;
        const FsPath path = (Project::AssetDirectory() / "Scripts" / "main.py").lexically_normal();
        std::error_code error;
        if (!std::filesystem::is_regular_file(path, error) || error) {
            DO_WARN("Python main.py was not found at '{}'", path.string());
            return;
        }

        try {
            m_state->main_script["dodoe"] = pybind11::module_::import("dodoe");
            pybind11::eval_file(path.string(), m_state->main_script);

            for (const char* callback_name : {"doStart", "doUpdate", "doFixedUpdate", "doFinalize"}) {
                const pybind11::str key(callback_name);
                if (!m_state->main_script.contains(key)) continue;
                const pybind11::object callback = m_state->main_script[key];
                if (!PyCallable_Check(callback.ptr())) {
                    DO_ERROR("Python main script '{}' callback '{}' must be callable", path.string(), callback_name);
                    m_state->main_script = pybind11::dict{};
                    return;
                }
            }
            m_main_loaded = true;
            DO_INFO("Python main script '{}' loaded", path.string());
        } catch (const pybind11::error_already_set& script_error) {
            DO_ERROR("Python main script '{}' failed to load: {}", path.string(), script_error.what());
        } catch (const std::exception& script_error) {
            DO_ERROR("Python main script '{}' failed to load: {}", path.string(), script_error.what());
        }
#endif
    }

    Bool PythonScriptExtension::invokeMainCallback(const char* callback_name, const float dt, const bool pass_dt) {
#ifdef DODOE_PYTHON_ENABLED
        if (!m_state || !m_main_loaded || m_failed_callbacks.find(callback_name) != m_failed_callbacks.end()) {
            return false;
        }

        try {
            pybind11::gil_scoped_acquire acquire;
            const pybind11::str key(callback_name);
            if (!m_state->main_script.contains(key)) return true;

            const pybind11::object callback = m_state->main_script[key];
            if (!PyCallable_Check(callback.ptr())) return false;
            if (pass_dt) callback(dt);
            else callback();
            return true;
        } catch (const pybind11::error_already_set& script_error) {
            DO_ERROR("Python main callback '{}' failed:\n{}", callback_name, script_error.what());
            m_failed_callbacks.emplace(callback_name);
            return false;
        } catch (const std::exception& script_error) {
            DO_ERROR("Python main callback '{}' failed: {}", callback_name, script_error.what());
            m_failed_callbacks.emplace(callback_name);
            return false;
        }
#else
        (void)callback_name;
        (void)dt;
        (void)pass_dt;
        return false;
#endif
    }

    Bool PythonScriptExtension::executeFile(const FsPath& path) {
#ifdef DODOE_PYTHON_ENABLED
        if (!m_state) {
            DO_ERROR("PythonScriptExtension::executeFile: interpreter is not initialized");
            return false;
        }
        try {
            pybind11::gil_scoped_acquire acquire;
            ensureProjectPaths();
            pybind11::eval_file(path.string(), pybind11::globals());
            return true;
        } catch (const pybind11::error_already_set& script_error) {
            DO_ERROR("Python tool script '{}' failed: {}", path.string(), script_error.what());
            return false;
        } catch (const std::exception& script_error) {
            DO_ERROR("Python tool script '{}' failed: {}", path.string(), script_error.what());
            return false;
        }
#else
        (void)path;
        return false;
#endif
    }

    Bool PythonScriptExtension::loadEntityBehaviour(
        const UInt64 instance_key,
        Entity entity,
        const FsPath& path) {
#ifdef DODOE_PYTHON_ENABLED
        if (!m_state || !entity.valid()) return false;
        try {
            pybind11::gil_scoped_acquire acquire;
            m_state->entity_behaviours.erase(instance_key);
            ensureProjectPaths();

            PythonState::EntityBehaviour behaviour{};
            behaviour.path = path;
            behaviour.globals = pybind11::dict();
            behaviour.globals["__builtins__"] = pybind11::module_::import("builtins").attr("__dict__");
            behaviour.globals["__file__"] = path.string();
            behaviour.globals["__name__"] = "dodoe_entity_" + std::to_string(instance_key);
            behaviour.globals["dodoe"] = pybind11::module_::import("dodoe");
            behaviour.globals["entity"] = pybind11::cast(entity);
            pybind11::eval_file(path.string(), behaviour.globals, behaviour.globals);

            pybind11::object behaviour_type = behaviour.globals["Behaviour"];
            pybind11::object script_behaviour = pybind11::module_::import("dodoe").attr("ScriptBehaviour");
            if (!PyType_Check(behaviour_type.ptr()) ||
                !pybind11::module_::import("builtins").attr("issubclass")(behaviour_type, script_behaviour).cast<bool>()) {
                DO_ERROR("Python behaviour '{}' must define Behaviour derived from dodoe.ScriptBehaviour", path.string());
                return false;
            }
            behaviour.instance = behaviour_type(behaviour.globals["entity"]);
            for (const char* callback_name : {"onStart", "onUpdate", "onFixedUpdate", "onFinalize"}) {
                if (pybind11::hasattr(behaviour.instance, callback_name) &&
                    !PyCallable_Check(behaviour.instance.attr(callback_name).ptr())) {
                    DO_ERROR("Python behaviour '{}' callback '{}' must be callable", path.string(), callback_name);
                    return false;
                }
            }
            m_state->entity_behaviours.emplace(instance_key, std::move(behaviour));
            return true;
        } catch (const pybind11::error_already_set& script_error) {
            DO_ERROR("Python behaviour '{}' failed to load: {}", path.string(), script_error.what());
        } catch (const std::exception& script_error) {
            DO_ERROR("Python behaviour '{}' failed to load: {}", path.string(), script_error.what());
        }
#else
        (void)instance_key;
        (void)entity;
        (void)path;
#endif
        return false;
    }

    void PythonScriptExtension::invokeEntityBehaviour(
        const UInt64 instance_key,
        const char* callback_name,
        const float dt,
        const bool pass_dt) {
#ifdef DODOE_PYTHON_ENABLED
        if (!m_state) return;
        pybind11::gil_scoped_acquire acquire;
        const auto found = m_state->entity_behaviours.find(instance_key);
        if (found == m_state->entity_behaviours.end() ||
            found->second.failed_callbacks.find(callback_name) != found->second.failed_callbacks.end() ||
            !pybind11::hasattr(found->second.instance, callback_name)) return;
        try {
            pybind11::object callback = found->second.instance.attr(callback_name);
            if (!PyCallable_Check(callback.ptr())) return;
            if (pass_dt) callback(dt);
            else callback();
        } catch (const pybind11::error_already_set& script_error) {
            DO_ERROR("Python behaviour '{}' callback '{}' failed:\n{}",
                     found->second.path.string(), callback_name, script_error.what());
            found->second.failed_callbacks.emplace(callback_name);
        } catch (const std::exception& script_error) {
            DO_ERROR("Python behaviour '{}' callback '{}' failed: {}",
                     found->second.path.string(), callback_name, script_error.what());
            found->second.failed_callbacks.emplace(callback_name);
        }
#else
        (void)instance_key;
        (void)callback_name;
        (void)dt;
        (void)pass_dt;
#endif
    }

    void PythonScriptExtension::unloadEntityBehaviour(const UInt64 instance_key, const bool invoke_finalize) {
#ifdef DODOE_PYTHON_ENABLED
        if (!m_state) return;
        if (invoke_finalize) invokeEntityBehaviour(instance_key, "onFinalize");
        pybind11::gil_scoped_acquire acquire;
        m_state->entity_behaviours.erase(instance_key);
#else
        (void)instance_key;
        (void)invoke_finalize;
#endif
    }

} // namespace dodoe
