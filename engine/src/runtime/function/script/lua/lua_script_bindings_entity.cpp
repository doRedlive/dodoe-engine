// do@Redlive

#include "lua_script_bindings.h"

#if defined(DODOE_LUA_ENABLED)

#include "runtime/function/world/components/hierarchy_component.h"
#include "runtime/function/world/components/id_component.h"
#include "runtime/function/world/components/transform_component.h"
#include "runtime/function/world/prefab.h"
#include "runtime/function/world/scene.h"
#include "runtime/resource/file/file_id.h"
#include "runtime/resource/resource_manager.h"
#include "runtime/service/world/scene_importer.h"
#include <sol/sol.hpp>
#include <algorithm>
#include <string>

namespace dodoe {

    namespace {

        bool AttachLuaChild(Entity parent, Entity child) {
            if (!IsLuaEntityAlive(parent) || !IsLuaEntityAlive(child)) return false;
            if (parent.getScene() != child.getScene()) return false;
            if (!parent.hasComponent<HierarchyComponent>()) parent.addComponent<HierarchyComponent>();
            if (!child.hasComponent<HierarchyComponent>()) child.addComponent<HierarchyComponent>();
            auto& parent_hierarchy = parent.getComponent<HierarchyComponent>();
            auto& child_hierarchy = child.getComponent<HierarchyComponent>();
            if (child_hierarchy.parent.valid() && child_hierarchy.parent != parent &&
                child_hierarchy.parent.hasComponent<HierarchyComponent>()) {
                auto& old_parent = child_hierarchy.parent.getComponent<HierarchyComponent>();
                old_parent.children.erase(std::remove(old_parent.children.begin(), old_parent.children.end(), child),
                                          old_parent.children.end());
                old_parent.child_count = static_cast<int>(old_parent.children.size());
                old_parent.dirty = true;
            }
            child_hierarchy.parent = parent;
            child_hierarchy.parent_uuid = parent.uuid();
            child_hierarchy.dirty = true;
            if (std::find(parent_hierarchy.children.begin(), parent_hierarchy.children.end(), child) ==
                parent_hierarchy.children.end()) {
                parent_hierarchy.children.push_back(child);
            }
            parent_hierarchy.child_count = static_cast<int>(parent_hierarchy.children.size());
            parent_hierarchy.dirty = true;
            if (child.hasComponent<TransformComponent>()) {
                child.getComponent<TransformComponent>().markChanged();
            }
            return true;
        }

    }

    void LuaScriptBindings::registerEntityBindings(sol::state_view lua) {
        lua.new_usertype<ComponentType>("ComponentType", sol::no_constructor,
            "name", sol::readonly(&ComponentType::name));
        lua.new_usertype<Entity>("Entity", sol::no_constructor,
            "isValid", [](const Entity& entity) {
                return IsLuaEntityAlive(entity);
            },
            "setActive", [](Entity entity, bool active) {
                if (!IsLuaEntityAlive(entity)) return false;
                entity.setActive(active);
                return true;
            },
            "getName", [](Entity entity) {
                return IsLuaEntityAlive(entity) && entity.hasComponent<IDComponent>()
                    ? std::string(entity.name())
                    : std::string{};
            },
            "getId", [](Entity entity) {
                return IsLuaEntityAlive(entity) && entity.hasComponent<IDComponent>()
                    ? std::to_string(static_cast<UInt64>(entity.uuid()))
                    : std::string{};
            },
            "setParent", [](const Entity& child, const Entity& parent) {
                return AttachLuaChild(parent, child);
            },
            "instantiatePrefab", [this](const Entity& parent, const std::string& path) -> sol::object {
                sol::state_view state(m_state);
                if (!IsLuaEntityAlive(parent) || path.empty()) {
                    return sol::make_object(state, sol::lua_nil);
                }
                Prefab* prefab = ResourceManager::Self().loadSyncByPath<Prefab>(FileID(String(path)));
                if (!prefab) {
                    DO_WARN("Lua: instantiatePrefab could not load '{}'", path);
                    return sol::make_object(state, sol::lua_nil);
                }
                Entity root = SceneImporter::InstantiatePrefab(PPtr<Prefab>(prefab), parent.getScene());
                if (!root.valid() || root.getScene() != parent.getScene()) {
                    return sol::make_object(state, sol::lua_nil);
                }
                if (!AttachLuaChild(parent, root)) {
                    root.getScene()->destroyEntity(root);
                    return sol::make_object(state, sol::lua_nil);
                }
                return wrapEntity(root);
            },
            "getComponent", [this](const Entity& entity, const ComponentType& type) {
                return getComponent(entity, type);
            },
            "addComponent", [this](const Entity& entity, const ComponentType& type) {
                return addComponent(entity, type);
            },
            "removeComponent", [this](const Entity& entity, const ComponentType& type) {
                return removeComponent(entity, type);
            },
            "hasComponent", [this](const Entity& entity, const ComponentType& type) {
                return hasComponent(entity, type);
            },
            "destroy", [](Entity entity) {
                if (!IsLuaEntityAlive(entity) || !entity.hasComponent<IDComponent>()) return false;
                if (entity.hasComponent<HierarchyComponent>()) {
                    auto& hierarchy = entity.getComponent<HierarchyComponent>();
                    if (hierarchy.parent.valid() && hierarchy.parent.hasComponent<HierarchyComponent>()) {
                        auto& parent = hierarchy.parent.getComponent<HierarchyComponent>();
                        parent.children.erase(
                            std::remove(parent.children.begin(), parent.children.end(), entity),
                            parent.children.end());
                        parent.child_count = static_cast<int>(parent.children.size());
                        parent.dirty = true;
                    }
                }
                entity.getScene()->destroyEntity(entity);
                return true;
            });
    }

} // namespace dodoe

#endif
