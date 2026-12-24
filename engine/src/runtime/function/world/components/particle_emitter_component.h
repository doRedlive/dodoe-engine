// do@Redlive

#pragma once

#include "runtime/core/meta/reflection/reflection.h"
#include "runtime/core/object/pptr.h"
#include "runtime/function/particle/particle_effect.h"
#include "runtime/resource/asset/types/particle_effect_asset.h"

REFLECTION_TYPE(ParticleEmitterComponent)

namespace dodoe {

    STRUCT(ParticleEmitterComponent, WhiteListFields, ScriptBind) {
        REFLECTION_BODY(ParticleEmitterComponent)

        META(Enable)
        PPtr<ParticleEffect> effect{};
        META(Enable)
        Bool play_on_awake{true};
        META(Enable)
        Float time_scale{1.0f};
        META(Enable)
        UInt32 seed{0};
        META(Enable)
        ParticleBackendPolicy backend{ParticleBackendPolicy::Auto};
        META(Enable)
        Bool simulate_when_hidden{true};

        Bool dirty{true};
    };

} // namespace dodoe
