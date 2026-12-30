// do@Redlive

#include "cake_script.h"

#include "runtime/resource/asset/types/cake_script_asset.h"

namespace dodoe {

    namespace {

        UnorderedMap<InstanceID, Scope<CakeScript>> s_cake_script_cache{};

    }

    CakeScript* CakeScript::Create(const ObjectID& id, const CakeScriptAsset& asset) {
        if (!id.isValid() || id.local_id != 0) {
            return nullptr;
        }
        if (const InstanceID existing = Object::FindInstanceID(id); existing != 0) {
            if (auto* obj = Object::FindObjectFromInstanceID(existing)) {
                return static_cast<CakeScript*>(obj);
            }
        }
        auto script = create_scope<CakeScript>(id);
        CakeScript* script_raw = script.get();
        script_raw->setName(asset.getName());
        script_raw->setSourcePath(asset.getSourcePath());
        script_raw->setSource(asset.getSource());
        s_cake_script_cache.emplace(script_raw->getInstanceID(), std::move(script));
        return script_raw;
    }

    void CakeScript::Shutdown() {
        s_cake_script_cache.clear();
    }

}
