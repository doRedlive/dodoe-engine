#pragma once

#include "runtime\function\world\components\particle_emitter_component.h"

#include "runtime/core/meta/serializer/serializer.h"

namespace dodoe {

template<>
Json Serializer::write(const ParticleEmitterComponent& instance);

template<>
ParticleEmitterComponent& Serializer::read(const Json& json_context, ParticleEmitterComponent& instance);

} // namespace dodoe


