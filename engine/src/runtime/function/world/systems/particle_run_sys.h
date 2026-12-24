// do@Redlive

#pragma once

#include "runtime/function/world/systems/system.h"
#include "runtime/function/world/components.h"

#include <array>
#include <variant>

namespace dodoe {

    struct ParticleHandle {
        UUID id{};
        [[nodiscard]] Bool isValid() const { return id.isValid(); }
    };

    enum class ParticlePlaybackState : UInt8 { Pending, Playing, Paused, Stopping, Finished, Failed };
    enum class ParticleStopMode : UInt8 { StopEmission, Clear };
    using ParticleValue = std::variant<Float, Vector3f, Vector4f>;

    struct ParticlePlayOptions {
        Bool override_seed{false};
        UInt32 seed{0};
        Float time_scale{1.0f};
        ParticleBackendPolicy backend{ParticleBackendPolicy::Auto};
    };

    struct ParticleStats {
        UInt32 alive_particles{0};
        UInt32 emitted_particles{0};
        UInt32 dropped_particles{0};
        UInt32 render_batches{0};
        Float simulation_ms{0.0f};
        ParticlePlaybackState state{ParticlePlaybackState::Pending};
    };

    class ParticleRunSystem final : public System {
        struct ParticleTrailHistory {
            std::array<Vector3f, 12> points{};
            Size_t count{0};
        };

        struct ParticlePool {
            DynamicArray<Vector3f> position;
            DynamicArray<Vector3f> velocity;
            DynamicArray<Float> age;
            DynamicArray<Float> lifetime;
            DynamicArray<Float> base_size;
            DynamicArray<Float> rotation;
            DynamicArray<Vector4f> base_color;
            DynamicArray<ParticleTrailHistory> trail_history;
            Bool has_trails{false};
        };

        struct EmitterRuntime {
            ParticleEmitterDefinition definition;
            ParticlePool pool;
            DynamicArray<Bool> burst_fired;
            Float emission_accumulator{0.0f};
            Float elapsed{0.0f};
            Float cycle_time{0.0f};
            UInt64 rng_state{1};
            UInt32 pending_burst{0};
            UUID render_batch_id{};
            ParticleRendererKind submitted_renderer{ParticleRendererKind::Sprite};
            Bool render_batch_submitted{false};
        };

        struct EffectRuntime {
            ParticleHandle handle;
            UUID entity_id{};
            ObjectID effect_id{};
            ParticlePlaybackState state{ParticlePlaybackState::Pending};
            Float time_scale{1.0f};
            Float fixed_accumulator{0.0f};
            UInt32 seed{1};
            UInt32 emitted_particles{0};
            UInt32 dropped_particles{0};
            ParticleBackendPolicy backend{ParticleBackendPolicy::Auto};
            DynamicArray<EmitterRuntime> emitters;
            ParticleStats stats{};
        };

        enum class CommandKind : UInt8 { Play, Pause, Resume, Stop, Restart, Burst, SetParameter };
        enum class InstanceInitResult : UInt8 { Initialized, WaitingForResource, Failed };
        struct Command {
            CommandKind kind{CommandKind::Play};
            ParticleHandle handle{};
            UUID entity_id{};
            ParticlePlayOptions options{};
            ParticleStopMode stop_mode{ParticleStopMode::StopEmission};
            UInt32 burst_count{0};
            String parameter;
            ParticleValue value{0.0f};
        };

        DynamicArray<Command> m_commands;
        UnorderedMap<UUID, EffectRuntime> m_instances;
        UnorderedMap<UUID, ParticleHandle> m_auto_handles;
        Float m_fixed_step{1.0f / 60.0f};
        UInt32 m_max_steps_per_frame{8};

    public:
        [[nodiscard]] SystemAccess getAccess() const override;
        void start(Registry& reg) override;
        void update(Registry& reg, float dt) override;
        void finalize(Registry& reg) override;

        [[nodiscard]] ParticleHandle play(UUID entity_id, const ParticlePlayOptions& options = {});
        void pause(ParticleHandle handle);
        void resume(ParticleHandle handle);
        void stop(ParticleHandle handle, ParticleStopMode mode = ParticleStopMode::StopEmission);
        void restart(ParticleHandle handle);
        void emitBurst(ParticleHandle handle, UInt32 count);
        Bool setParameter(ParticleHandle handle, String name, ParticleValue value);
        [[nodiscard]] ParticlePlaybackState state(ParticleHandle handle) const;
        [[nodiscard]] ParticleStats stats(ParticleHandle handle) const;

    private:
        void enqueue(Command command);
        void consumeCommands(Registry& reg);
        InstanceInitResult initializeInstance(Registry& reg, const Command& command);
        void updateInstance(EffectRuntime& instance, const Matrix4f& world_transform, Float dt);
        void simulateStep(EffectRuntime& instance, const Matrix4f& world_transform, Float dt);
        void emitParticle(EffectRuntime& instance, EmitterRuntime& emitter, const Matrix4f& world_transform);
        void submitEmitter(EffectRuntime& instance, EmitterRuntime& emitter, const Matrix4f& world_transform);
        void submitSpriteEmitter(EffectRuntime& instance, EmitterRuntime& emitter, const Matrix4f& world_transform);
        void submitMeshEmitter(EmitterRuntime& emitter, const Matrix4f& world_transform);
        void removeInstance(EffectRuntime& instance);
        static Vector3f TransformPoint(const Matrix4f& matrix, const Vector3f& point);
        static Vector3f TransformVector(const Matrix4f& matrix, const Vector3f& vector);
        static UInt32 PackColor(const Vector4f& color);
        static Vector4f EvaluateColor(const DynamicArray<ParticleColorKey>& keys, Float time, const Vector4f& fallback);
        static Float EvaluateSize(const DynamicArray<ParticleFloatKey>& keys, Float time);
        static Float Random01(EmitterRuntime& emitter);
        static Float RandomRange(EmitterRuntime& emitter, const ParticleFloatRange& range);
        static void SwapRemove(ParticlePool& pool, Size_t index);
        static void RemoveEmitterBatch(EmitterRuntime& emitter);
    };

} // namespace dodoe
