// do@Redlive

#include "particle_run_sys.h"

#include "runtime/core/math/math.h"
#include "runtime/function/render/material/material.h"
#include "runtime/function/render/render_command_queue.h"
#include "runtime/function/render/render_scene/instanced_mesh_render_object.h"
#include "runtime/function/render/render_scene/sprite_render_object.h"
#include "runtime/function/render/mesh_draw/mesh.h"
#include "runtime/resource/resource_manager.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <limits>

namespace dodoe {
    Vector3f ParticleRunSystem::TransformPoint(const Matrix4f& matrix, const Vector3f& point) {
        const Vector4f transformed = matrix * Vector4f(point, 1.0f);
        return Vector3f(transformed.x, transformed.y, transformed.z);
    }

    Vector3f ParticleRunSystem::TransformVector(const Matrix4f& matrix, const Vector3f& vector) {
        const Vector4f transformed = matrix * Vector4f(vector, 0.0f);
        return Vector3f(transformed.x, transformed.y, transformed.z);
    }

    UInt32 ParticleRunSystem::PackColor(const Vector4f& color) {
        const auto channel = [](Float value) -> UInt32 {
            return static_cast<UInt32>(Math::Clamp(value, 0.0f, 1.0f) * 255.0f + 0.5f);
        };
        return (channel(color.x) << 24u) | (channel(color.y) << 16u) | (channel(color.z) << 8u) | channel(color.w);
    }

    Vector4f ParticleRunSystem::EvaluateColor(const DynamicArray<ParticleColorKey>& keys, Float time, const Vector4f& fallback) {
        if (keys.empty()) return fallback;
        if (time <= keys.front().time) return keys.front().color;
        for (Size_t i = 1; i < keys.size(); ++i) {
            if (time <= keys[i].time) {
                const ParticleColorKey& a = keys[i - 1];
                const ParticleColorKey& b = keys[i];
                const Float span = b.time - a.time;
                const Float t = span > 0.0f ? (time - a.time) / span : 0.0f;
                return Math::Mix(a.color, b.color, t);
            }
        }
        return keys.back().color;
    }

    Float ParticleRunSystem::EvaluateSize(const DynamicArray<ParticleFloatKey>& keys, Float time) {
        if (keys.empty()) return 1.0f;
        if (time <= keys.front().time) return keys.front().value;
        for (Size_t i = 1; i < keys.size(); ++i) {
            if (time <= keys[i].time) {
                const ParticleFloatKey& a = keys[i - 1];
                const ParticleFloatKey& b = keys[i];
                const Float span = b.time - a.time;
                const Float t = span > 0.0f ? (time - a.time) / span : 0.0f;
                return Math::Mix(a.value, b.value, t);
            }
        }
        return keys.back().value;
    }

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
                    for (EmitterRuntime& emitter : instance.emitters) RemoveEmitterBatch(emitter);
                    instance.stats.render_batches = 0;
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
                if (initializeInstance(reg, command) == InstanceInitResult::Initialized) m_auto_handles[id.id] = command.handle;
            }

            for (auto& [handle_id, instance] : m_instances) {
                (void)handle_id;
                if (instance.entity_id != id.id) continue;
                if (instance.effect_id != component.effect.getObjectID()) {
                    removeInstance(instance);
                    instance.state = ParticlePlaybackState::Failed;
                    instance.stats.alive_particles = 0;
                    instance.stats.render_batches = 0;
                    instance.stats.state = instance.state;
                    continue;
                }
                if (instance.state == ParticlePlaybackState::Finished || instance.state == ParticlePlaybackState::Failed) continue;
                if (instance.state == ParticlePlaybackState::Paused) {
                    updateInstance(instance, transform.world_matrix, 0.0f);
                    continue;
                }
                updateInstance(instance, transform.world_matrix, Math::Max(dt, 0.0f));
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
        if ((name != "time_scale" && name != "emission_rate") || !std::holds_alternative<Float>(value)) return false;
        Command command; command.kind = CommandKind::SetParameter; command.handle = handle;
        command.parameter = std::move(name); command.value = std::move(value); enqueue(std::move(command));
        return true;
    }

    ParticlePlaybackState ParticleRunSystem::state(ParticleHandle handle) const {
        const auto it = m_instances.find(handle.id);
        if (it != m_instances.end()) return it->second.state;
        for (const Command& command : m_commands) {
            if (command.kind == CommandKind::Play && command.handle.id == handle.id) return ParticlePlaybackState::Pending;
        }
        return ParticlePlaybackState::Failed;
    }

    ParticleStats ParticleRunSystem::stats(ParticleHandle handle) const {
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
        m_commands.push_back(std::move(command));
    }

    void ParticleRunSystem::consumeCommands(Registry& reg) {
        DynamicArray<Command> commands;
        commands.swap(m_commands);
        for (const Command& command : commands) {
            if (command.kind == CommandKind::Play) {
                if (initializeInstance(reg, command) == InstanceInitResult::WaitingForResource) {
                    m_commands.push_back(command);
                }
                continue;
            }
            auto it = m_instances.find(command.handle.id);
            if (it == m_instances.end()) {
                const Bool has_pending_play = std::any_of(m_commands.begin(), m_commands.end(), [&command](const Command& pending) {
                    return pending.kind == CommandKind::Play && pending.handle.id == command.handle.id;
                });
                if (has_pending_play) m_commands.push_back(command);
                continue;
            }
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
                        instance.stats.alive_particles = 0;
                        instance.stats.render_batches = 0;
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
                    if (initializeInstance(reg, restart_command) == InstanceInitResult::WaitingForResource) {
                        m_commands.push_back(std::move(restart_command));
                    }
                    break;
                }
                case CommandKind::Burst:
                    if (!instance.emitters.empty()) instance.emitters.front().pending_burst += command.burst_count;
                    break;
                case CommandKind::SetParameter:
                    if (const auto* value = std::get_if<Float>(&command.value)) {
                        if (command.parameter == "time_scale") instance.time_scale = Math::Max(*value, 0.0f);
                        else if (command.parameter == "emission_rate") {
                            for (EmitterRuntime& emitter : instance.emitters) emitter.definition.emission_rate = Math::Max(*value, 0.0f);
                        }
                    }
                    break;
                case CommandKind::Play:
                    break;
            }
            instance.stats.state = instance.state;
        }
    }

    ParticleRunSystem::InstanceInitResult ParticleRunSystem::initializeInstance(Registry& reg, const Command& command) {
        auto view = reg.view<IDComponent, ParticleEmitterComponent>();
        for (auto entity : view) {
            const auto& id = entity.getComponent<IDComponent>();
            if (id.id != command.entity_id) continue;
            const auto& component = entity.getComponent<ParticleEmitterComponent>();
            const ObjectID effect_id = component.effect.getObjectID();
            if (!effect_id.isValid()) return InstanceInitResult::Failed;

            const ParticleBackendPolicy backend = command.options.backend == ParticleBackendPolicy::Auto ? component.backend : command.options.backend;
            if (backend == ParticleBackendPolicy::ForceGPU) {
                DO_ERROR("Particle GPU simulation backend is not available yet; refusing to silently run this effect on CPU");
                return InstanceInitResult::Failed;
            }

            ResourceManager& resources = ResourceManager::Self();
            ParticleEffect* effect = resources.findLoaded<ParticleEffect>(effect_id);
            if (!effect) {
                resources.requestLoad<ParticleEffect>(effect_id);
                return InstanceInitResult::WaitingForResource;
            }

            auto existing = m_instances.find(command.handle.id);
            if (existing != m_instances.end()) removeInstance(existing->second);

            EffectRuntime instance;
            instance.handle = command.handle;
            instance.entity_id = id.id;
            instance.effect_id = effect_id;
            instance.state = ParticlePlaybackState::Playing;
            instance.time_scale = Math::Max(command.options.time_scale, 0.0f);
            instance.backend = backend;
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
                emitter.pool.has_trails = definition.renderer == ParticleRendererKind::Trail;
                if (emitter.pool.has_trails) emitter.pool.trail_history.reserve(definition.max_particles);
                emitter.burst_fired.resize(definition.bursts.size(), false);
                instance.emitters.push_back(std::move(emitter));
            }
            instance.stats.state = instance.state;
            m_instances[command.handle.id] = std::move(instance);
            return InstanceInitResult::Initialized;
        }
        return InstanceInitResult::Failed;
    }

    void ParticleRunSystem::updateInstance(EffectRuntime& instance, const Matrix4f& world_transform, Float dt) {
        const auto simulation_start = std::chrono::steady_clock::now();
        if (instance.state == ParticlePlaybackState::Playing || instance.state == ParticlePlaybackState::Stopping) {
            instance.fixed_accumulator += Math::Min(dt * instance.time_scale, 0.25f);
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
        const Float simulation_ms = std::chrono::duration<Float, std::milli>(
            std::chrono::steady_clock::now() - simulation_start).count();

        UInt32 alive = 0;
        Bool all_finished = true;
        UInt32 batches = 0;
        for (EmitterRuntime& emitter : instance.emitters) {
            submitEmitter(instance, emitter, world_transform);
            alive += static_cast<UInt32>(emitter.pool.position.size());
            if (!emitter.pool.position.empty() || (instance.state == ParticlePlaybackState::Playing &&
                (emitter.definition.looping || emitter.elapsed < emitter.definition.duration))) all_finished = false;
            if (emitter.render_batch_submitted) ++batches;
        }
        if ((instance.state == ParticlePlaybackState::Stopping || all_finished) && alive == 0) {
            instance.state = ParticlePlaybackState::Finished;
        }
        instance.stats.simulation_ms = simulation_ms;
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
                        if (Random01(emitter) <= burst.probability) spawn_count += burst.count;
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
                    SwapRemove(pool, i);
                    continue;
                }
                pool.velocity[i] += definition.gravity * dt;
                pool.velocity[i] *= Math::Max(0.0f, 1.0f - definition.drag * dt);
                pool.position[i] += pool.velocity[i] * dt;
                if (definition.collision_enabled && pool.position[i].y < definition.collision_plane_y && pool.velocity[i].y < 0.0f) {
                    pool.position[i].y = definition.collision_plane_y;
                    pool.velocity[i].y = -pool.velocity[i].y * definition.restitution;
                }
                if (definition.renderer == ParticleRendererKind::Trail) {
                    ParticleTrailHistory& history = pool.trail_history[i];
                    const Vector3f& last_point = history.points[history.count - 1];
                    if (Math::Length(pool.position[i] - last_point) > 0.0001f) {
                        if (history.count < history.points.size()) {
                            history.points[history.count++] = pool.position[i];
                        } else {
                            for (Size_t point_index = 1; point_index < history.points.size(); ++point_index) {
                                history.points[point_index - 1] = history.points[point_index];
                            }
                            history.points.back() = pool.position[i];
                        }
                    }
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
            (definition.direction.maximum - definition.direction.minimum) * Random01(emitter);
        if (Math::Length(direction) <= 0.00001f) direction = Vector3f(0.0f, 1.0f, 0.0f);
        direction = Math::Normalize(direction);

        switch (definition.shape) {
            case ParticleShape::Circle: {
                const Float angle = Random01(emitter) * 2.0f * Math::PI;
                const Float radius = definition.shape_radius * std::sqrt(Random01(emitter));
                position = Vector3f(Math::Cos(angle) * radius, Math::Sin(angle) * radius, 0.0f);
                break;
            }
            case ParticleShape::Sphere: {
                const Float z = Random01(emitter) * 2.0f - 1.0f;
                const Float angle = Random01(emitter) * 2.0f * Math::PI;
                const Float radius = definition.shape_radius * std::cbrt(Random01(emitter));
                const Float planar = std::sqrt(Math::Max(0.0f, 1.0f - z * z));
                position = Vector3f(planar * Math::Cos(angle), planar * Math::Sin(angle), z) * radius;
                break;
            }
            case ParticleShape::Box:
                position = Vector3f((Random01(emitter) * 2.0f - 1.0f) * definition.shape_extent.x,
                                    (Random01(emitter) * 2.0f - 1.0f) * definition.shape_extent.y,
                                    (Random01(emitter) * 2.0f - 1.0f) * definition.shape_extent.z);
                break;
            case ParticleShape::Cone: {
                const Float angle = Random01(emitter) * 2.0f * Math::PI;
                const Float cone = Math::Radians(definition.cone_angle_degrees);
                direction = Math::Normalize(Vector3f(Math::Sin(cone) * Math::Cos(angle), Math::Cos(cone), Math::Sin(cone) * Math::Sin(angle)));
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
            if (Math::Length(direction) > 0.00001f) direction = Math::Normalize(direction);
        }

        const Float lifetime = RandomRange(emitter, definition.lifetime);
        const Float speed = RandomRange(emitter, definition.speed);
        pool.position.push_back(position);
        pool.velocity.push_back(direction * speed);
        pool.age.push_back(0.0f);
        pool.lifetime.push_back(Math::Max(lifetime, 0.001f));
        pool.base_size.push_back(RandomRange(emitter, definition.size));
        pool.rotation.push_back(Math::Radians(RandomRange(emitter, definition.rotation_degrees)));
        pool.base_color.push_back(definition.start_color);
        if (pool.has_trails) {
            ParticleTrailHistory history;
            history.points[0] = position;
            history.count = 1;
            pool.trail_history.push_back(history);
        }
        ++instance.emitted_particles;
    }

    void ParticleRunSystem::submitEmitter(EffectRuntime& instance, EmitterRuntime& emitter, const Matrix4f& world_transform) {
        if (emitter.render_batch_submitted &&
            (emitter.submitted_renderer == ParticleRendererKind::Mesh) != (emitter.definition.renderer == ParticleRendererKind::Mesh)) {
            RemoveEmitterBatch(emitter);
        }
        switch (emitter.definition.renderer) {
            case ParticleRendererKind::Mesh:
                submitMeshEmitter(emitter, world_transform);
                return;
            case ParticleRendererKind::Sprite:
            case ParticleRendererKind::Billboard:
            case ParticleRendererKind::Trail:
                submitSpriteEmitter(instance, emitter, world_transform);
                return;
        }
        RemoveEmitterBatch(emitter);
    }

    void ParticleRunSystem::submitSpriteEmitter(EffectRuntime& instance, EmitterRuntime& emitter, const Matrix4f& world_transform) {
        if (emitter.pool.position.empty()) {
            RemoveEmitterBatch(emitter);
            return;
        }
        const ObjectID sprite_id = emitter.definition.sprite.getObjectID();
        if (!sprite_id.isValid()) {
            RemoveEmitterBatch(emitter);
            return;
        }
        auto& resources = ResourceManager::Self();
        resources.requestLoad<Sprite>(sprite_id);
        Sprite* sprite = resources.findLoaded<Sprite>(sprite_id);
        if (!sprite) {
            RemoveEmitterBatch(emitter);
            return;
        }

        DynamicArray<SpriteInstance> instances;
        instances.reserve(emitter.pool.position.size());
        Vector3f bounds_min(std::numeric_limits<Float>::max());
        Vector3f bounds_max(std::numeric_limits<Float>::lowest());
        const Vector2f natural_size = sprite->getNaturalSize();
        const UInt32 sorting_key = MakeSpriteSortingKey(emitter.definition.sorting_layer, emitter.definition.order_in_layer);
        const auto append_instance = [&](const Vector3f& position, Float scale_x, Float scale_y, Float rotation, const Vector4f& color, UInt32 flags) {
            SpriteInstance instance_data;
            instance_data.position_x = position.x;
            instance_data.position_y = position.y;
            instance_data.scale_x = scale_x;
            instance_data.scale_y = scale_y;
            instance_data.rotation = rotation;
            instance_data.position_z = position.z;
            instance_data.atlas_index = 0;
            instance_data.uv_min_x = sprite->getUVMinX();
            instance_data.uv_min_y = sprite->getUVMinY();
            instance_data.uv_max_x = sprite->getUVMaxX();
            instance_data.uv_max_y = sprite->getUVMaxY();
            instance_data.color = PackColor(color);
            instance_data.sorting_key = sorting_key;
            instance_data.flags = flags;
            instances.push_back(instance_data);

            const Float radius = Math::Max(Math::Abs(scale_x), Math::Abs(scale_y)) * 0.5f;
            bounds_min = Math::Min(bounds_min, position - Vector3f(radius));
            bounds_max = Math::Max(bounds_max, position + Vector3f(radius));
        };

        for (Size_t i = 0; i < emitter.pool.position.size(); ++i) {
            const Float normalized_age = Math::Clamp(emitter.pool.age[i] / emitter.pool.lifetime[i], 0.0f, 1.0f);
            const Float particle_size = emitter.pool.base_size[i] * EvaluateSize(emitter.definition.size_over_life, normalized_age);
            const Vector4f color = emitter.pool.base_color[i] * EvaluateColor(emitter.definition.color_over_life, normalized_age, Vector4f(1.0f));
            if (emitter.definition.renderer != ParticleRendererKind::Trail) {
                const Vector3f position = emitter.definition.space == ParticleSimulationSpace::Local
                    ? TransformPoint(world_transform, emitter.pool.position[i]) : emitter.pool.position[i];
                const UInt32 flags = emitter.definition.renderer == ParticleRendererKind::Billboard ? kSpriteFlagBillboard : 0u;
                append_instance(position, natural_size.x * particle_size, natural_size.y * particle_size, emitter.pool.rotation[i], color, flags);
                continue;
            }

            const ParticleTrailHistory& history = emitter.pool.trail_history[i];
            const Size_t segment_count = history.count > 1 ? history.count - 1 : 0;
            for (Size_t segment_index = 0; segment_index < segment_count; ++segment_index) {
                Vector3f start = history.points[segment_index];
                Vector3f end = history.points[segment_index + 1];
                if (emitter.definition.space == ParticleSimulationSpace::Local) {
                    start = TransformPoint(world_transform, start);
                    end = TransformPoint(world_transform, end);
                }
                const Vector3f delta = end - start;
                const Float segment_length = Math::Length(Vector2f(delta.x, delta.y));
                if (segment_length <= 0.00001f) continue;
                const Float segment_progress = static_cast<Float>(segment_index + 1) / static_cast<Float>(segment_count);
                const Float segment_width = particle_size * Math::Mix(0.2f, 1.0f, segment_progress);
                Vector4f segment_color = color;
                segment_color.a *= segment_progress;
                const Vector3f center = (start + end) * 0.5f;
                const Float rotation = std::atan2(delta.y, delta.x) - Math::PI * 0.5f;
                append_instance(center, natural_size.x * segment_width, segment_length, rotation, segment_color, 0u);
            }
        }

        if (instances.empty()) {
            RemoveEmitterBatch(emitter);
            return;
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
        emitter.submitted_renderer = emitter.definition.renderer;
        emitter.render_batch_submitted = true;
        (void)instance;
    }

    void ParticleRunSystem::submitMeshEmitter(EmitterRuntime& emitter, const Matrix4f& world_transform) {
        if (emitter.pool.position.empty()) {
            RemoveEmitterBatch(emitter);
            return;
        }

        const ObjectID mesh_id = emitter.definition.mesh.getObjectID();
        if (!mesh_id.isValid()) {
            RemoveEmitterBatch(emitter);
            return;
        }
        ResourceManager& resources = ResourceManager::Self();
        resources.requestLoad<Mesh>(mesh_id);
        Mesh* mesh = resources.findLoaded<Mesh>(mesh_id);
        if (!mesh || mesh->getLODData().empty() || !mesh->getLODData().front().isValid()) {
            RemoveEmitterBatch(emitter);
            return;
        }

        Material* override_material = nullptr;
        const ObjectID material_id = emitter.definition.material.getObjectID();
        if (material_id.isValid()) {
            resources.requestLoad<Material>(material_id);
            override_material = resources.findLoaded<Material>(material_id);
            if (!override_material) {
                RemoveEmitterBatch(emitter);
                return;
            }
        }

        DynamicArray<ObjectHandle> override_materials;
        if (override_material) {
            override_materials.resize(mesh->getLODData().front().sub_meshes.size(), override_material->getHandle());
        }

        DynamicArray<InstancedMeshRenderInstanceData> instances;
        instances.reserve(emitter.pool.position.size());
        Bool transparent = override_material && override_material->getColor().a < 0.999f;
        if (!override_material) {
            for (const SubMesh& section : mesh->getLODData().front().sub_meshes) {
                if (Material* material = section.material.getAs<Material>()) {
                    transparent = transparent || material->getColor().a < 0.999f;
                }
            }
        }
        for (Size_t i = 0; i < emitter.pool.position.size(); ++i) {
            const Float normalized_age = Math::Clamp(emitter.pool.age[i] / emitter.pool.lifetime[i], 0.0f, 1.0f);
            const Float particle_size = emitter.pool.base_size[i] * EvaluateSize(emitter.definition.size_over_life, normalized_age);
            const Vector4f color = emitter.pool.base_color[i] * EvaluateColor(emitter.definition.color_over_life, normalized_age, Vector4f(1.0f));
            const Float material_alpha = override_material ? override_material->getColor().a : 1.0f;
            transparent = transparent || color.a * material_alpha < 0.999f;

            InstancedMeshRenderInstanceData instance;
            instance.transform = Math::Translate(Matrix4f(1.0f), emitter.pool.position[i]);
            instance.transform = Math::Rotate(instance.transform, emitter.pool.rotation[i], Vector3f(0.0f, 0.0f, 1.0f));
            instance.transform = Math::Scale(instance.transform, Vector3f(particle_size));
            instance.color_tint = color;
            instances.push_back(instance);
        }

        auto render_object = create_scope<InstancedMeshRenderObject>();
        render_object->setUUID(emitter.render_batch_id);
        render_object->setMesh(mesh);
        render_object->setOverrideMaterials(override_materials);
        render_object->setMobility(PrimitiveMobility::Movable);
        render_object->setVisible(true);
        render_object->setCastShadow(emitter.definition.cast_shadows && !transparent);
        render_object->setTransparent(transparent);
        render_object->setInstances(instances);
        render_object->setWorldTransform(emitter.definition.space == ParticleSimulationSpace::Local
            ? world_transform : Matrix4f(1.0f));
        RenderCommandQueue::AddPrimitive(std::move(render_object));
        emitter.submitted_renderer = ParticleRendererKind::Mesh;
        emitter.render_batch_submitted = true;
    }

    void ParticleRunSystem::RemoveEmitterBatch(EmitterRuntime& emitter) {
        if (!emitter.render_batch_submitted || !emitter.render_batch_id.isValid()) return;
        if (emitter.submitted_renderer == ParticleRendererKind::Mesh) {
            RenderCommandQueue::RemovePrimitive(emitter.render_batch_id);
        } else {
            RenderCommandQueue::RemoveSprite(emitter.render_batch_id);
        }
        emitter.render_batch_submitted = false;
    }

    void ParticleRunSystem::removeInstance(EffectRuntime& instance) {
        for (EmitterRuntime& emitter : instance.emitters) {
            RemoveEmitterBatch(emitter);
            emitter.pool.position.clear();
            emitter.pool.velocity.clear();
            emitter.pool.age.clear();
            emitter.pool.lifetime.clear();
            emitter.pool.base_size.clear();
            emitter.pool.rotation.clear();
            emitter.pool.base_color.clear();
            emitter.pool.trail_history.clear();
        }
    }

    Float ParticleRunSystem::Random01(EmitterRuntime& emitter) {
        UInt64 value = emitter.rng_state;
        value ^= value >> 12;
        value ^= value << 25;
        value ^= value >> 27;
        emitter.rng_state = value;
        const UInt64 result = value * 2685821657736338717ull;
        return static_cast<Float>((result >> 40) * (1.0 / 16777216.0));
    }

    Float ParticleRunSystem::RandomRange(EmitterRuntime& emitter, const ParticleFloatRange& range) {
        return range.minimum + (range.maximum - range.minimum) * Random01(emitter);
    }

    void ParticleRunSystem::SwapRemove(ParticlePool& pool, Size_t index) {
        const Size_t last = pool.position.size() - 1;
        if (index != last) {
            pool.position[index] = pool.position[last];
            pool.velocity[index] = pool.velocity[last];
            pool.age[index] = pool.age[last];
            pool.lifetime[index] = pool.lifetime[last];
            pool.base_size[index] = pool.base_size[last];
            pool.rotation[index] = pool.rotation[last];
            pool.base_color[index] = pool.base_color[last];
            if (pool.has_trails) pool.trail_history[index] = pool.trail_history[last];
        }
        pool.position.pop_back();
        pool.velocity.pop_back();
        pool.age.pop_back();
        pool.lifetime.pop_back();
        pool.base_size.pop_back();
        pool.rotation.pop_back();
        pool.base_color.pop_back();
        if (pool.has_trails) pool.trail_history.pop_back();
    }

} // namespace dodoe
