// do@Redlive

#include "particle_effect.h"

namespace dodoe::particle_effect_detail {

    UnorderedMap<InstanceID, Scope<ParticleEffect>> g_effect_cache{};

}

namespace dodoe {

    ParticleEffect* ParticleEffect::Create(const ObjectID& id, const ParticleEffectAsset& asset) {
        if (!id.isValid()) {
            DO_ERROR("ParticleEffect::Create: invalid object reference");
            return nullptr;
        }
        auto effect = create_scope<ParticleEffect>(id);
        ParticleEffect* raw = effect.get();
        raw->setName(asset.getName());
        raw->setDefinition(asset.getDefinition());
        particle_effect_detail::g_effect_cache.emplace(raw->getInstanceID(), std::move(effect));
        return raw;
    }

    void ParticleEffect::Shutdown() {
        particle_effect_detail::g_effect_cache.clear();
    }

} // namespace dodoe
