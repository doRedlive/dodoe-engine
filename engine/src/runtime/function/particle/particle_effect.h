// do@Redlive

#pragma once

#include "runtime/core/object/object.h"
#include "runtime/resource/asset/types/particle_effect_asset.h"

namespace dodoe {

    class DODOE_API ParticleEffect final : public Object {
        ParticleEffectDefinition m_definition{};

    public:
        ParticleEffect() = default;
        explicit ParticleEffect(const ObjectID& id) : Object(id) {}

        [[nodiscard]] const char* getObjectTypeName() const override { return "ParticleEffect"; }
        [[nodiscard]] const ParticleEffectDefinition& getDefinition() const { return m_definition; }
        void setDefinition(const ParticleEffectDefinition& definition) { m_definition = definition; }

        [[nodiscard]] static ParticleEffect* Create(const ObjectID& id, const ParticleEffectAsset& asset);
        static void Shutdown();
    };

} // namespace dodoe
