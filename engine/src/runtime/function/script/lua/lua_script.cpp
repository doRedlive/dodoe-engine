// do@Redlive

#include "lua_script.h"

#include "runtime/resource/asset/types/lua_script_asset.h"

namespace dodoe {

    namespace {

        UnorderedMap<InstanceID, Scope<LuaScript>> s_lua_script_cache{};

    }

    LuaScript* LuaScript::Create(const ObjectID& id, const LuaScriptAsset& asset) {
        if (!id.isValid() || id.local_id != 0) {
            return nullptr;
        }
        if (const InstanceID existing = Object::FindInstanceID(id); existing != 0) {
            if (auto* obj = Object::FindObjectFromInstanceID(existing)) {
                return static_cast<LuaScript*>(obj);
            }
        }
        auto script = create_scope<LuaScript>(id);
        LuaScript* script_raw = script.get();
        script_raw->setName(asset.getName());
        script_raw->setSourcePath(asset.getSourcePath());
        script_raw->setSource(asset.getSource());
        s_lua_script_cache.emplace(script_raw->getInstanceID(), std::move(script));
        return script_raw;
    }

    void LuaScript::Shutdown() {
        s_lua_script_cache.clear();
    }

}
