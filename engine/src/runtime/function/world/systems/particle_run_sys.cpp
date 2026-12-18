// do@Redlive

#include "particle_run_sys.h"

#include "runtime/function/render/render_command_queue.h"
#include "runtime/function/render/render_scene/sprite_render_object.h"
#include "runtime/resource/resource_manager.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace dodoe::particle_detail {
        constexpr Float kPi = 3.14159265358979323846f;

        Vector3f TransformPoint(const Matrix4f& matrix, const Vector3f& point) {
            const Vector4f transformed = matrix * Vector4f(point, 1.0f);
            return Vector3f(transformed.x, transformed.y, transformed.z);
        }

        Vector3f TransformVector(const Matrix4f& matrix, const Vector3f& vector) {
            const Vector4f transformed = matrix * Vector4f(vector, 0.0f);
            return Vector3f(transformed.x, transformed.y, transformed.z);
        }

        UInt32 PackColor(const Vector4f& color) {
            const auto channel = [](Float value) -> UInt32 {
                return static_cast<UInt32>(std::clamp(value, 0.0f, 1.0f) * 255.0f + 0.5f);
            };
            return channel(color.x) | (channel(color.y) << 8u) | (channel(color.z) << 16u) | (channel(color.w) << 24u);
        }

        Vector4f EvaluateColor(const DynamicArray<ParticleColorKey>& keys, Float time, const Vector4f& fallback) {
            if (keys.empty()) return fallback;
            if (time <= keys.front().time) return keys.front().color;
            for (Size_t i = 1; i < keys.size(); ++i) {
                if (time <= keys[i].time) {
                    const ParticleColorKey& a = keys[i - 1];
                    const ParticleColorKey& b = keys[i];
                    const Float span = b.time - a.time;
                    const Float t = span > 0.0f ? (time - a.time) / span : 0.0f;
                    return a.color + (b.color - a.color) * t;
                }
            }
            return keys.back().color;
        }

        Float EvaluateSize(const DynamicArray<ParticleFloatKey>& keys, Float time) {
            if (keys.empty()) return 1.0f;
            if (time <= keys.front().time) return keys.front().value;
            for (Size_t i = 1; i < keys.size(); ++i) {
                if (time <= keys[i].time) {
                    const ParticleFloatKey& a = keys[i - 1];
                    const ParticleFloatKey& b = keys[i];
                    const Float span = b.time - a.time;
                    const Float t = span > 0.0f ? (time - a.time) / span : 0.0f;
                    return a.value + (b.value - a.value) * t;
                }
            }
            return keys.back().value;
        }

} // namespace dodoe::particle_detail

namespace dodoe {
    using namespace particle_detail;

    SystemAccess ParticleRunSystem::getAccess() const {
        return SystemAccessBuilder{}
            .readsComponents<IDComponent, TransformComponent, ParticleEmitterComponent, ActiveComponent, HierarchyComponent>()
            .build();
    }

    void ParticleRunSystem::start(Registry& reg) {
        ResourceManager& resources = ResourceManager::Self();
        auto view = reg.view<ParticleEmitterComponent>();
        for (auto entity : view) {
            const ObjectID& effect_id = entity.getComponent<ParticleEmitterComponent>().effect.getObjectID();
            if (effect_id.isValid()) {
                (void)resources.loadSync<ParticleEffect>(effect_id);
            }
        }
    }

    void ParticleRunSystem::update(Registry& reg, float dt) {
        std::lock_guard lock(m_mutex);
        consumeCommands(reg);

        UnorderedSet<UUID> present_entities;
        auto view = reg.view<IDComponent, TransformComponent, ParticleEmitterComponent>();
        for (auto entity : view) {
            auto& id = entity.getComponent<IDComponent>();
            auto& transform = entity.getComponent<TransformComponent>();
            auto& component = entity.getComponent<ParticleEmitterComponent>();
            present_entities.insert(id.id);
            if (!entity.activeInHierarchy()) {
                for (auto& [handle_id, instance] : m_instances) {
                    (void)handle_id;
                    if (instance.entity_id != id.id) continue;
                    for (EmitterRuntime& emitter : instance.emitters) {
                        RenderCommandQueue::RemoveSprite(emitter.render_batch_id);
                    }
                }
                continue;
            }

            if (component.play_on_awake && m_auto_handles.find(id.id) == m_auto_handles.end()) {
                Command command;
                command.kind = CommandKind::Play;
                command.entity_id = id.id;
                command.handle = ParticleHandle{UUID::Generate()};
                command.options.seed = component.seed;
                command.options.override_seed = component.seed != 0;
                command.options.time_scale = component.time_scale;
                command.options.backend = component.backend;
                if (initializeInstance(reg, command)) m_auto_handles[id.id] = command.handle;
            }

            for (auto& [handle_id, instance] : m_instances) {
                (void)handle_id;
                if (instance.entity_id != id.id) continue;
                if (instance.effect_id != component.effect.getObjectID()) {
                    removeInstance(instance);
                    instance.state = ParticlePlaybackState::Failed;
                    continue;
                }
                if (instance.state == ParticlePlaybackState::Finished || instance.state == ParticlePlaybackState::Failed) continue;
                if (instance.state == ParticlePlaybackState::Paused) {
                    for (EmitterRuntime& emitter : instance.emitters) submitEmitter(instance, emitter, transform.world_matrix);
                    continue;
                }
                updateInstance(instance, transform.world_matrix, std::max(dt, 0.0f));
            }
        }

        for (auto it = m_instances.begin(); it != m_instances.end();) {
            if (present_entities.find(it->second.entity_id) == present_entities.end()) {
                removeInstance(it->second);
                it = m_instances.erase(it);
            } else {
                ++it;
            }
        }
        for (auto it = m_auto_handles.begin(); it != m_auto_handles.end();) {
            if (present_entities.find(it->first) == present_entities.end()) it = m_auto_handles.erase(it);
            else ++it;
        }
    }

    void ParticleRunSystem::finalize(Registry& reg) {
        (void)reg;
        std::lock_guard lock(m_mutex);
        for (auto& [handle, instance] : m_instances) {
            (void)handle;
            removeInstance(instance);
        }
        m_instances.clear();
        m_auto_handles.clear();
        m_commands.clear();
    }

    ParticleHandle ParticleRunSystem::play(UUID entity_id, const ParticlePlayOptions& options) {
        Command command;
        command.kind = CommandKind::Play;
        command.entity_id = entity_id;
        command.handle = ParticleHandle{UUID::Generate()};
        command.options = options;
        const ParticleHandle handle = command.handle;
        enqueue(std::move(command));
        return handle;
    }

    void ParticleRunSystem::pause(ParticleHandle handle) {
        Command command; command.kind = CommandKind::Pause; command.handle = handle; enqueue(std::move(command));
    }
    void ParticleRunSystem::resume(ParticleHandle handle) {
        Command command; command.kind = CommandKind::Resume; command.handle = handle; enqueue(std::move(command));
    }
    void ParticleRunSystem::stop(ParticleHandle handle, ParticleStopMode mode) {
        Command command; command.kind = CommandKind::Stop; command.handle = handle; command.stop_mode = mode; enqueue(std::move(command));
    }
    void ParticleRunSystem::restart(ParticleHandle handle) {
        Command command; command.kind = CommandKind::Restart; command.handle = handle; enqueue(std::move(command));
    }
    void ParticleRunSystem::emitBurst(ParticleHandle handle, UInt32 count) {
        Command command; command.kind = CommandKind::Burst; command.handle = handle; command.burst_count = count; enqueue(std::move(command));
    }
    Bool ParticleRunSystem::setParameter(ParticleHandle handle, String name, ParticleValue value) {
        Command command; command.kind = CommandKind::SetParameter; command.handle = handle;
        command.parameter = std::move(name); command.value = std::move(value); enqueue(std::move(command));
        return true;
    }

    ParticlePlaybackState ParticleRunSystem::state(ParticleHandle handle) const {
        std::lock_guard lock(m_mutex);
        const auto it = m_instances.find(handle.id);
        if (it != m_instances.end()) return it->second.state;
        for (const Command& command : m_commands) {
            if (command.kind == CommandKind::Play && command.handle.id == handle.id) return ParticlePlaybackState::Pending;
        }
        return ParticlePlaybackState::Failed;
    }

    ParticleStats ParticleRunSystem::stats(ParticleHandle handle) const {
        std::lock_guard lock(m_mutex);
        const auto it = m_instances.find(handle.id);
        if (it != m_instances.end()) return it->second.stats;
        for (const Command& command : m_commands) {
            if (command.kind == CommandKind::Play && command.handle.id == handle.id) {
                return ParticleStats{0, 0, 0, 0, 0.0f, ParticlePlaybackState::Pending};
            }
        }
        return ParticleStats{0, 0, 0, 0, 0.0f, ParticlePlaybackState::Failed};
    }

    void ParticleRunSystem::enqueue(Command command) {
        std::lock_guard lock(m_mutex);
        m_commands.push_back(std::move(command));
    }

    void ParticleRunSystem::consumeCommands(Registry& reg) {
        DynamicArray<Command> commands;
        commands.swap(m_commands);
        for (const Command& command : commands) {
            if (command.kind == CommandKind::Play) {
                (void)initializeInstance(reg, command);
                continue;
            }
            auto it = m_instances.find(command.handle.id);
            if (it == m_instances.end()) continue;
            EffectRuntime& instance = it->second;
            switch (command.kind) {
                case CommandKind::Pause:
                    if (instance.state == ParticlePlaybackState::Playing) instance.state = ParticlePlaybackState::Paused;
                    break;
                case CommandKind::Resume:
                    if (instance.state == ParticlePlaybackState::Paused) instance.state = ParticlePlaybackState::Playing;
                    break;
                case CommandKind::Stop:
                    if (command.stop_mode == ParticleStopMode::Clear) {
                        removeInstance(instance);
                        instance.state = ParticlePlaybackState::Finished;
                    } else {
                        instance.state = ParticlePlaybackState::Stopping;
                    }
                    break;
                case CommandKind::Restart: {
                    Command restart_command;
                    restart_command.kind = CommandKind::Play;
                    restart_command.entity_id = instance.entity_id;
                    restart_command.handle = instance.handle;
                    restart_command.options.seed = instance.seed;
                    restart_command.options.override_seed = true;
                    restart_command.options.time_scale = instance.time_scale;
                    restart_command.options.backend = instance.backend;
                    (void)initializeInstance(reg, restart_command);
                    break;
                }
                case CommandKind::Burst:
                    if (!instance.emitters.empty()) instance.emitters.front().pending_burst += command.burst_count;
                    break;
                case CommandKind::SetParameter:
                    if (const auto* value = std::get_if<Float>(&command.value)) {
                        if (command.parameter == "time_scale") instance.time_scale = std::max(*value, 0.0f);
                        else if (command.parameter == "emission_rate") {
                            for (EmitterRuntime& emitter : instance.emitters) emitter.definition.emission_rate = std::max(*value, 0.0f);
                        }
                    }
                    break;
                case CommandKind::Play:
                    break;
            }
        }
    }

    Bool ParticleRunSystem::initializeInstance(Registry& reg, const Command& command) {
        auto view = reg.view<IDComponent, ParticleEmitterComponent>();
        for (auto entity : view) {
            const auto& id = entity.getComponent<IDComponent>();
            if (id.id != command.entity_id) continue;
            const auto& component = entity.getComponent<ParticleEmitterComponent>();
            const ObjectID effect_id = component.effect.getObjectID();
            if (!effect_id.isValid()) return false;

            ResourceManager& resources = ResourceManager::Self();
            ParticleEffect* effect = resources.findLoaded<ParticleEffect>(effect_id);
            if (!effect) {
                resources.requestLoad<ParticleEffect>(effect_id);
                return false;
            }

            auto existing = m_instances.find(command.handle.id);
            if (existing != m_instances.end()) removeInstance(existing->second);

            EffectRuntime instance;
            instance.handle = command.handle;
            instance.entity_id = id.id;
            instance.effect_id = effect_id;
            instance.state = ParticlePlaybackState::Playing;
            instance.time_scale = std::max(command.options.time_scale, 0.0f);
            instance.backend = command.options.backend == ParticleBackendPolicy::Auto ? component.backend : command.options.backend;
            if (instance.backend == ParticleBackendPolicy::ForceGPU) {
                DO_ERROR("Particle GPU simulation backend is not available yet; refusing to silently run this effect on CPU");
                return false;
            }
            instance.seed = command.options.override_seed ? command.options.seed :
                static_cast<UInt32>(static_cast<UInt64>(id.id) ^ 0x9E3779B9u);
            if (instance.seed == 0) instance.seed = 1;
            instance.emitters.reserve(effect->getDefinition().emitters.size());

            UInt32 emitter_seed = instance.seed;
            for (const ParticleEmitterDefinition& definition : effect->getDefinition().emitters) {
                EmitterRuntime emitter;
                emitter.definition = definition;
                emitter.render_batch_id = UUID::Generate();
                emitter.rng_state = static_cast<UInt64>(emitter_seed) + 0x9E3779B97F4A7C15ull;
                if (emitter.rng_state == 0) emitter.rng_state = 1;
                emitter_seed = emitter_seed * 1664525u + 1013904223u;
                emitter.pool.position.reserve(definition.max_particles);
                emitter.pool.velocity.reserve(definition.max_particles);
                emitter.pool.age.reserve(definition.max_particles);
                emitter.pool.lifetime.reserve(definition.max_particles);
                emitter.pool.base_size.reserve(definition.max_particles);
                emitter.pool.rotation.reserve(definition.max_particles);
                emitter.pool.base_color.reserve(definition.max_particles);
                emitter.burst_fired.resize(definition.bursts.size(), false);
                instance.emitters.push_back(std::move(emitter));
            }
            instance.stats.state = instance.state;
            m_instances[command.handle.id] = std::move(instance);
            return true;
        }
        return false;
    }

    void ParticleRunSystem::updateInstance(EffectRuntime& instance, const Matrix4f& world_transform, Float dt) {
        if (instance.state == ParticlePlaybackState::Playing || instance.state == ParticlePlaybackState::Stopping) {
            instance.fixed_accumulator += std::min(dt * instance.time_scale, 0.25f);
            UInt32 steps = 0;
            while (instance.fixed_accumulator >= m_fixed_step && steps < m_max_steps_per_frame) {
                simulateStep(instance, world_transform, m_fixed_step);
                instance.fixed_accumulator -= m_fixed_step;
                ++steps;
            }
            if (steps == m_max_steps_per_frame && instance.fixed_accumulator >= m_fixed_step) {
                instance.fixed_accumulator = std::fmod(instance.fixed_accumulator, m_fixed_step);
            }
        }

        UInt32 alive = 0;
        Bool all_finished = true;
        UInt32 batches = 0;
        for (EmitterRuntime& emitter : instance.emitters) {
            submitEmitter(instance, emitter, world_transform);
            alive += static_cast<UInt32>(emitter.pool.position.size());
            if (!emitter.pool.position.empty() || (instance.state == ParticlePlaybackState::Playing &&
                (emitter.definition.looping || emitter.elapsed < emitter.definition.duration))) all_finished = false;
            if (!emitter.pool.position.empty() && emitter.definition.renderer == ParticleRendererKind::Sprite) ++batches;
        }
        if ((instance.state == ParticlePlaybackState::Stopping || all_finished) && alive == 0) {
            instance.state = ParticlePlaybackState::Finished;
        }
        instance.stats.alive_particles = alive;
        instance.stats.emitted_particles = instance.emitted_particles;
        instance.stats.dropped_particles = instance.dropped_particles;
        instance.stats.render_batches = batches;
        instance.stats.state = instance.state;
    }

    void ParticleRunSystem::simulateStep(EffectRuntime& instance, const Matrix4f& world_transform, Float dt) {
        Bool any_emitting = false;
        for (EmitterRuntime& emitter : instance.emitters) {
            ParticleEmitterDefinition& definition = emitter.definition;
            if (instance.state == ParticlePlaybackState::Playing && (definition.looping || emitter.elapsed < definition.duration)) {
                any_emitting = true;
                emitter.cycle_time += dt;
                emitter.elapsed += dt;
                emitter.emission_accumulator += definition.emission_rate * dt;
                const UInt32 rate_count = static_cast<UInt32>(emitter.emission_accumulator);
                emitter.emission_accumulator -= static_cast<Float>(rate_count);
                UInt32 spawn_count = rate_count + emitter.pending_burst;
                emitter.pending_burst = 0;

                for (Size_t i = 0; i < definition.bursts.size(); ++i) {
                    const ParticleBurst& burst = definition.bursts[i];
                    if (!emitter.burst_fired[i] && emitter.cycle_time >= burst.time) {
                        emitter.burst_fired[i] = true;
                        if (random01(emitter) <= burst.probability) spawn_count += burst.count;
                    }
                }
                for (UInt32 i = 0; i < spawn_count; ++i) emitParticle(instance, emitter, world_transform);

                if (emitter.cycle_time >= definition.duration) {
                    if (definition.looping && definition.duration > 0.0f) {
                        emitter.cycle_time = std::fmod(emitter.cycle_time, definition.duration);
                        std::fill(emitter.burst_fired.begin(), emitter.burst_fired.end(), false);
                    } else {
                        emitter.cycle_time = definition.duration;
                    }
                }
            }

            ParticlePool& pool = emitter.pool;
            for (Size_t i = 0; i < pool.position.size();) {
                pool.age[i] += dt;
                if (pool.age[i] >= pool.lifetime[i]) {
                    swapRemove(pool, i);
                    continue;
                }
                pool.velocity[i] += definition.gravity * dt;
                pool.velocity[i] *= std::max(0.0f, 1.0f - definition.drag * dt);
                pool.position[i] += pool.velocity[i] * dt;
                if (definition.collision_enabled && pool.position[i].y < definition.collision_plane_y && pool.velocity[i].y < 0.0f) {
                    pool.position[i].y = definition.collision_plane_y;
                    pool.velocity[i].y = -pool.velocity[i].y * definition.restitution;
                }
                ++i;
            }
        }
        if (instance.state == ParticlePlaybackState::Stopping && !any_emitting) {
            for (EmitterRuntime& emitter : instance.emitters) emitter.pending_burst = 0;
        }
    }

    void ParticleRunSystem::emitParticle(EffectRuntime& instance, EmitterRuntime& emitter, const Matrix4f& world_transform) {
        const ParticleEmitterDefinition& definition = emitter.definition;
        ParticlePool& pool = emitter.pool;
        if (pool.position.size() >= definition.max_particles) {
            ++instance.dropped_particles;
            return;
        }

        Vector3f position(0.0f);
        Vector3f direction = definition.direction.minimum +
            (definition.direction.maximum - definition.direction.minimum) * random01(emitter);
        if (glm::length(direction) <= 0.00001f) direction = Vector3f(0.0f, 1.0f, 0.0f);
        direction = glm::normalize(direction);

        switch (definition.shape) {
            case ParticleShape::Circle: {
                const Float angle = random01(emitter) * 2.0f * kPi;
                const Float radius = definition.shape_radius * std::sqrt(random01(emitter));
                position = Vector3f(std::cos(angle) * radius, std::sin(angle) * radius, 0.0f);
                break;
            }
            case ParticleShape::Sphere: {
                const Float z = random01(emitter) * 2.0f - 1.0f;
                const Float angle = random01(emitter) * 2.0f * kPi;
                const Float radius = definition.shape_radius * std::cbrt(random01(emitter));
                const Float planar = std::sqrt(std::max(0.0f, 1.0f - z * z));
                position = Vector3f(planar * std::cos(angle), planar * std::sin(angle), z) * radius;
                break;
            }
            case ParticleShape::Box:
                position = Vector3f((random01(emitter) * 2.0f - 1.0f) * definition.shape_extent.x,
                                    (random01(emitter) * 2.0f - 1.0f) * definition.shape_extent.y,
                                    (random01(emitter) * 2.0f - 1.0f) * definition.shape_extent.z);
                break;
            case ParticleShape::Cone: {
                const Float angle = random01(emitter) * 2.0f * kPi;
                const Float cone = definition.cone_angle_degrees * kPi / 180.0f;
                direction = glm::normalize(Vector3f(std::sin(cone) * std::cos(angle), std::cos(cone), std::sin(cone) * std::sin(angle)));
                position = Vector3f(0.0f);
                break;
            }
            case ParticleShape::Point:
            default:
                break;
        }

        if (definition.space == ParticleSimulationSpace::World) {
            position = TransformPoint(world_transform, position);
            direction = TransformVector(world_transform, direction);
            if (glm::length(direction) > 0.00001f) direction = glm::normalize(direction);
        }

        const Float lifetime = randomRange(emitter, definition.lifetime);
        const Float speed = randomRange(emitter, definition.speed);
        pool.position.push_back(position);
        pool.velocity.push_back(direction * speed);
        pool.age.push_back(0.0f);
        pool.lifetime.push_back(std::max(lifetime, 0.001f));
        pool.base_size.push_back(randomRange(emitter, definition.size));
        pool.rotation.push_back(randomRange(emitter, definition.rotation_degrees) * kPi / 180.0f);
        pool.base_color.push_back(definition.start_color);
        ++instance.emitted_particles;
    }

    void ParticleRunSystem::submitEmitter(EffectRuntime& instance, EmitterRuntime& emitter, const Matrix4f& world_transform) {
        if (emitter.definition.renderer != ParticleRendererKind::Sprite || emitter.pool.position.empty()) {
            if (emitter.render_batch_id.isValid()) RenderCommandQueue::RemoveSprite(emitter.render_batch_id);
            return;
        }

        const ObjectID sprite_id = emitter.definition.sprite.getObjectID();
        if (!sprite_id.isValid()) {
            if (emitter.render_batch_id.isValid()) RenderCommandQueue::RemoveSprite(emitter.render_batch_id);
            return;
        }
        auto& resources = ResourceManager::Self();
        resources.requestLoad<Sprite>(sprite_id);
        Sprite* sprite = resources.findLoaded<Sprite>(sprite_id);
        if (!sprite) return;

        DynamicArray<SpriteInstance> instances;
        instances.reserve(emitter.pool.position.size());
        Vector3f bounds_min(std::numeric_limits<Float>::max());
        Vector3f bounds_max(std::numeric_limits<Float>::lowest());
        const Vector2f natural_size = sprite->getNaturalSize();
        const UInt32 sorting_key = MakeSpriteSortingKey(emitter.definition.sorting_layer, emitter.definition.order_in_layer);

        for (Size_t i = 0; i < emitter.pool.position.size(); ++i) {
            const Float normalized_age = std::clamp(emitter.pool.age[i] / emitter.pool.lifetime[i], 0.0f, 1.0f);
            const Vector3f position = emitter.definition.space == ParticleSimulationSpace::Local
                ? TransformPoint(world_transform, emitter.pool.position[i]) : emitter.pool.position[i];
            const Float particle_size = emitter.pool.base_size[i] * EvaluateSize(emitter.definition.size_over_life, normalized_age);
            const Vector4f color = emitter.pool.base_color[i] * EvaluateColor(emitter.definition.color_over_life, normalized_age, Vector4f(1.0f));

            SpriteInstance instance_data;
            instance_data.position_x = position.x;
            instance_data.position_y = position.y;
            instance_data.scale_x = natural_size.x * particle_size;
            instance_data.scale_y = natural_size.y * particle_size;
            instance_data.rotation = emitter.pool.rotation[i];
            instance_data.position_z = position.z;
            instance_data.atlas_index = 0;
            instance_data.uv_min_x = sprite->getUVMinX();
            instance_data.uv_min_y = sprite->getUVMinY();
            instance_data.uv_max_x = sprite->getUVMaxX();
            instance_data.uv_max_y = sprite->getUVMaxY();
            instance_data.color = PackColor(color);
            instance_data.sorting_key = sorting_key;
            instances.push_back(instance_data);

            const Float radius = particle_size * std::max(natural_size.x, natural_size.y) * 0.5f;
            bounds_min = glm::min(bounds_min, position - Vector3f(radius));
            bounds_max = glm::max(bounds_max, position + Vector3f(radius));
        }

        auto render_object = create_scope<SpriteRenderObject>();
        render_object->setUUID(emitter.render_batch_id);
        render_object->setBatchInstances(std::move(instances));
        DynamicArray<ObjectHandle> atlases;
        atlases.push_back(sprite->getTexture());
        render_object->setBatchAtlases(std::move(atlases));
        render_object->setBounds((bounds_min + bounds_max) * 0.5f, (bounds_max - bounds_min) * 0.5f);
        render_object->setSortingKey(sorting_key);
        render_object->setVisible(true);
        RenderCommandQueue::AddSprite(std::move(render_object));
        (void)instance;
    }

    void ParticleRunSystem::removeInstance(EffectRuntime& instance) {
        for (EmitterRuntime& emitter : instance.emitters) {
            if (emitter.render_batch_id.isValid()) RenderCommandQueue::RemoveSprite(emitter.render_batch_id);
            emitter.pool.position.clear();
            emitter.pool.velocity.clear();
            emitter.pool.age.clear();
            emitter.pool.lifetime.clear();
            emitter.pool.base_size.clear();
            emitter.pool.rotation.clear();
            emitter.pool.base_color.clear();
        }
    }

    Float ParticleRunSystem::random01(EmitterRuntime& emitter) {
        UInt64 value = emitter.rng_state;
        value ^= value >> 12;
        value ^= value << 25;
        value ^= value >> 27;
        emitter.rng_state = value;
        const UInt64 result = value * 2685821657736338717ull;
        return static_cast<Float>((result >> 40) * (1.0 / 16777216.0));
    }

    Float ParticleRunSystem::randomRange(EmitterRuntime& emitter, const ParticleFloatRange& range) {
        return range.minimum + (range.maximum - range.minimum) * random01(emitter);
    }

    void ParticleRunSystem::swapRemove(ParticlePool& pool, Size_t index) {
        const Size_t last = pool.position.size() - 1;
        if (index != last) {
            pool.position[index] = pool.position[last];
            pool.velocity[index] = pool.velocity[last];
            pool.age[index] = pool.age[last];
            pool.lifetime[index] = pool.lifetime[last];
            pool.base_size[index] = pool.base_size[last];
            pool.rotation[index] = pool.rotation[last];
            pool.base_color[index] = pool.base_color[last];
        }
        pool.position.pop_back();
        pool.velocity.pop_back();
        pool.age.pop_back();
        pool.lifetime.pop_back();
        pool.base_size.pop_back();
        pool.rotation.pop_back();
        pool.base_color.pop_back();
    }

} // namespace dodoe
