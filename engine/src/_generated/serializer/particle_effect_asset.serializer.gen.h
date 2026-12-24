#pragma once

#include "runtime\resource\asset\types\particle_effect_asset.h"

#include "runtime/core/meta/serializer/serializer.h"

namespace dodoe {

template<>
Json Serializer::write(const ParticleFloatRange& instance);

template<>
ParticleFloatRange& Serializer::read(const Json& json_context, ParticleFloatRange& instance);
template<>
Json Serializer::write(const ParticleVector3Range& instance);

template<>
ParticleVector3Range& Serializer::read(const Json& json_context, ParticleVector3Range& instance);
template<>
Json Serializer::write(const ParticleColorKey& instance);

template<>
ParticleColorKey& Serializer::read(const Json& json_context, ParticleColorKey& instance);
template<>
Json Serializer::write(const ParticleFloatKey& instance);

template<>
ParticleFloatKey& Serializer::read(const Json& json_context, ParticleFloatKey& instance);
template<>
Json Serializer::write(const ParticleBurst& instance);

template<>
ParticleBurst& Serializer::read(const Json& json_context, ParticleBurst& instance);
template<>
Json Serializer::write(const ParticleEventBinding& instance);

template<>
ParticleEventBinding& Serializer::read(const Json& json_context, ParticleEventBinding& instance);
template<>
Json Serializer::write(const ParticleEmitterDefinition& instance);

template<>
ParticleEmitterDefinition& Serializer::read(const Json& json_context, ParticleEmitterDefinition& instance);
template<>
Json Serializer::write(const ParticleEffectDefinition& instance);

template<>
ParticleEffectDefinition& Serializer::read(const Json& json_context, ParticleEffectDefinition& instance);

} // namespace dodoe


