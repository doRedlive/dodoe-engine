// do@Redlive

#include "particle_effect_asset.h"

#include "_generated/serializer/all_serializer.h"
#include "runtime/core/meta/serializer/serializer.h"

#include <algorithm>
#include <fstream>
#include <functional>
#include <unordered_map>

namespace dodoe {

    Bool ParticleEffectAsset::loadFromSource(const String& absolute_source_path) {
        std::ifstream file(absolute_source_path.c_str());
        if (!file.is_open()) return false;

        Json json;
        try {
            json = Json::parse(file);
        }
        catch (const Json::exception&) {
            return false;
        }
        if (!json.is_object()) return false;

        ParticleEffectDefinition definition;
        try {
            Serializer::read(json, definition);
        }
        catch (const Json::exception&) {
            return false;
        }
        if (definition.version == 0) definition.version = 1;
        if (definition.version > 1) return false;

        m_definition = std::move(definition);
        m_meta.source_path = absolute_source_path;
        DynamicArray<String> errors;
        return validate(errors);
    }

    void ParticleEffectAsset::unloadRuntime() {
        m_definition = ParticleEffectDefinition{};
    }

    Bool ParticleEffectAsset::saveToSource(const String& absolute_path) const {
        DynamicArray<String> errors;
        if (!validate(errors)) return false;

        std::ofstream file(absolute_path.c_str());
        if (!file.is_open()) return false;
        file << Serializer::write(m_definition).dump(4);
        file.flush();
        return file.good();
    }

    Bool ParticleEffectAsset::validate(DynamicArray<String>& errors) const {
        errors.clear();
        if (m_definition.version != 1) errors.emplace_back("Unsupported particle effect version.");

        std::unordered_map<UInt64, Size_t> emitter_indices;
        for (Size_t i = 0; i < m_definition.emitters.size(); ++i) {
            const ParticleEmitterDefinition& emitter = m_definition.emitters[i];
            if (!emitter.id.isValid()) errors.emplace_back("Every particle emitter requires a stable ID.");
            else if (!emitter_indices.emplace(static_cast<UInt64>(emitter.id), i).second) errors.emplace_back("Emitter IDs must be unique.");

            if (emitter.max_particles == 0) errors.emplace_back("Emitter max_particles must be greater than zero.");
            if (emitter.duration < 0.0f || emitter.prewarm_seconds < 0.0f) errors.emplace_back("Emitter duration and prewarm must be non-negative.");
            if (emitter.emission_rate < 0.0f || emitter.drag < 0.0f) errors.emplace_back("Emitter rate and drag must be non-negative.");
            if (emitter.lifetime.minimum <= 0.0f || emitter.lifetime.maximum < emitter.lifetime.minimum) errors.emplace_back("Particle lifetime range must be positive and ordered.");
            if (emitter.size.minimum < 0.0f || emitter.size.maximum < emitter.size.minimum) errors.emplace_back("Particle size range must be non-negative and ordered.");
            if (emitter.speed.maximum < emitter.speed.minimum || emitter.rotation_degrees.maximum < emitter.rotation_degrees.minimum) errors.emplace_back("Particle ranges must be ordered.");
            if (emitter.shape_radius < 0.0f) errors.emplace_back("Emitter radius must be non-negative.");
            if (emitter.cone_angle_degrees < 0.0f || emitter.cone_angle_degrees > 180.0f) errors.emplace_back("Cone angle must be between 0 and 180 degrees.");
            if (!std::is_sorted(emitter.bursts.begin(), emitter.bursts.end(), [](const ParticleBurst& a, const ParticleBurst& b) { return a.time < b.time; })) {
                errors.emplace_back("Particle bursts must be sorted by time.");
            }
            for (const ParticleBurst& burst : emitter.bursts) {
                if (burst.time < 0.0f || burst.time > emitter.duration || burst.probability < 0.0f || burst.probability > 1.0f) {
                    errors.emplace_back("Burst time/probability is outside its valid range.");
                }
            }
            if (!std::is_sorted(emitter.color_over_life.begin(), emitter.color_over_life.end(), [](const ParticleColorKey& a, const ParticleColorKey& b) { return a.time < b.time; })) {
                errors.emplace_back("Color curve keys must be sorted by time.");
            }
            if (!std::is_sorted(emitter.size_over_life.begin(), emitter.size_over_life.end(), [](const ParticleFloatKey& a, const ParticleFloatKey& b) { return a.time < b.time; })) {
                errors.emplace_back("Size curve keys must be sorted by time.");
            }
            for (const ParticleColorKey& key : emitter.color_over_life) {
                if (key.time < 0.0f || key.time > 1.0f) errors.emplace_back("Color curve key time must be in [0, 1].");
            }
            for (const ParticleFloatKey& key : emitter.size_over_life) {
                if (key.time < 0.0f || key.time > 1.0f || key.value < 0.0f) errors.emplace_back("Size curve keys require time in [0, 1] and non-negative values.");
            }
        }

        for (const ParticleEmitterDefinition& emitter : m_definition.emitters) {
            for (const ParticleEventBinding& binding : emitter.events) {
                if (!binding.target_emitter.isValid() || emitter_indices.find(static_cast<UInt64>(binding.target_emitter)) == emitter_indices.end()) {
                    errors.emplace_back("Particle event references a missing emitter.");
                }
            }
        }

        DynamicArray<UInt8> visit_state(m_definition.emitters.size(), 0);
        std::function<Bool(Size_t)> visit = [&](Size_t index) {
            if (visit_state[index] == 1) return false;
            if (visit_state[index] == 2) return true;
            visit_state[index] = 1;
            for (const ParticleEventBinding& binding : m_definition.emitters[index].events) {
                const auto target = emitter_indices.find(static_cast<UInt64>(binding.target_emitter));
                if (target != emitter_indices.end() && !visit(target->second)) return false;
            }
            visit_state[index] = 2;
            return true;
        };
        for (Size_t i = 0; i < m_definition.emitters.size(); ++i) {
            if (visit_state[i] == 0 && !visit(i)) {
                errors.emplace_back("Particle event graph contains a recursive emitter cycle.");
                break;
            }
        }

        return errors.empty();
    }

} // namespace dodoe
