// do@Redlive

#include "lua_script_object_model.h"

#if defined(DODOE_LUA_ENABLED)
#include <sol/sol.hpp>

namespace dodoe {

    void RegisterLuaScriptObjectModel(sol::state_view lua) {
        const sol::protected_function_result result = lua.safe_script(R"(
            local entityStore = setmetatable({}, { __mode = "k" })

            GameObject = {}
            GameObject.__index = GameObject

            function GameObject.new(entity)
                if not entity or not entity:isValid() then
                    return nil
                end
                local gameObject = setmetatable({}, GameObject)
                entityStore[gameObject] = entity
                return gameObject
            end

            function GameObject:isValid()
                local entity = entityStore[self]
                return entity ~= nil and entity:isValid()
            end

            function GameObject:getName()
                local entity = entityStore[self]
                return entity and entity:getName() or ""
            end

            function GameObject:getId()
                local entity = entityStore[self]
                return entity and entity:getId() or ""
            end

            function GameObject:instantiatePrefab(path)
                local entity = entityStore[self]
                if not entity then
                    return nil
                end
                return entity:instantiatePrefab(path)
            end

            function GameObject:setParent(parent)
                local entity = entityStore[self]
                local parentEntity = parent and entityStore[parent]
                if not entity or not parentEntity then
                    return false
                end
                return entity:setParent(parentEntity)
            end

            function GameObject:setActive(active)
                local entity = entityStore[self]
                return entity ~= nil and entity:setActive(active)
            end

            function GameObject:getComponent(componentType)
                local entity = entityStore[self]
                return entity and entity:getComponent(componentType) or nil
            end

            function GameObject:getTransform()
                return self:getComponent(dodoe.components.TransformComponent)
            end

            function GameObject:addComponent(componentType)
                local entity = entityStore[self]
                if not entity then
                    return nil
                end
                return entity:addComponent(componentType)
            end

            function GameObject:removeComponent(componentType)
                local entity = entityStore[self]
                if not entity then
                    return false
                end
                return entity:removeComponent(componentType)
            end

            function GameObject:hasComponent(componentType)
                local entity = entityStore[self]
                return entity ~= nil and entity:hasComponent(componentType)
            end

            function GameObject:destroy()
                local entity = entityStore[self]
                if not entity then
                    return false
                end
                entityStore[self] = nil
                return entity:destroy()
            end

            dodoe.GameObject = GameObject

            ScriptBehaviour = {}
            ScriptBehaviour.__index = ScriptBehaviour

            function ScriptBehaviour:extend()
                local class = {}
                class.__index = class
                setmetatable(class, { __index = self })
                return class
            end

            function ScriptBehaviour.isDerived(class)
                if type(class) ~= "table" then
                    return false
                end
                local metatable = getmetatable(class)
                while type(metatable) == "table" do
                    local parent = rawget(metatable, "__index")
                    if parent == ScriptBehaviour then
                        return true
                    end
                    if type(parent) ~= "table" then
                        return false
                    end
                    metatable = getmetatable(parent)
                end
                return false
            end

            function ScriptBehaviour:new(entity)
                local instance = setmetatable({}, self)
                instance.gameObject = GameObject.new(entity)
                return instance
            end

            function ScriptBehaviour:onStart(_) end
            function ScriptBehaviour:onUpdate(_, _) end
            function ScriptBehaviour:onFixedUpdate(_, _) end
            function ScriptBehaviour:onFinalize(_) end

            dodoe.ScriptBehaviour = ScriptBehaviour

            local UIBehaviour = { extend = ScriptBehaviour.extend }
            UIBehaviour.__index = UIBehaviour
            dodoe.UIBehaviour = UIBehaviour

            function dodoe._createUIController(module, window, context)
                local class = require(module)
                assert(type(class) == "table" and class.__index == class, "Expected a UIBehaviour class")
                local parent = class
                local seen = {}
                while parent and parent ~= UIBehaviour do
                    assert(type(parent) == "table" and not seen[parent], "Invalid UIBehaviour inheritance")
                    seen[parent] = true
                    local mt = getmetatable(parent)
                    parent = mt and mt.__index
                end
                assert(parent == UIBehaviour, "Controller must extend dodoe.UIBehaviour")
                local instance = setmetatable({ window = window, context = context }, class)
                if instance.onOpen then instance:onOpen(context) end
                return instance
            end
        )", sol::script_pass_on_error);
        if (!result.valid()) {
            sol::error error = result;
            DO_ERROR("Lua script object model registration failed: {}", error.what());
        }
    }

} // namespace dodoe

#endif
