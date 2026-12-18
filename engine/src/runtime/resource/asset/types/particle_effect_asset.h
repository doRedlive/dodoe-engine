// do@Redlive

#pragma once

#include "runtime/core/math/math.h"
#include "runtime/core/meta/reflection/reflection.h"
#include "runtime/core/object/pptr.h"
#include "runtime/resource/asset/asset.h"

REFLECTION_TYPE(ParticleFloatRange)
REFLECTION_TYPE(ParticleVector3Range)
REFLECTION_TYPE(ParticleColorKey)
REFLECTION_TYPE(ParticleFloatKey)
REFLECTION_TYPE(ParticleBurst)
REFLECTION_TYPE(ParticleEventBinding)
REFLECTION_TYPE(ParticleEmitterDefinition)
REFLECTION_TYPE(ParticleEffectDefinition)

namespace dodoe {

    class Sprite;
    class Mesh;
    class Material;

    enum class ParticleSimulationSpace : UInt8 { Local, World };
    enum class ParticleShape : UInt8 { Point, Circle, Sphere, Box, Cone };
    enum class ParticleRendererKind : UInt8 { Sprite, Billboard, Mesh, Trail };
    enum class ParticleBackendPolicy : UInt8 { Auto, ForceCPU, ForceGPU };
    enum class ParticleEventKind : UInt8 { Birth, Death, Collision };

    STRUCT(ParticleFloatRange, WhiteListFields) {
        REFLECTION_BODY(ParticleFloatRange)
        META(Enable)
        Float minimum{0.0f};
        META(Enable)
        Float maximum{0.0f};
    };

    STRUCT(ParticleVector3Range, WhiteListFields) {
        REFLECTION_BODY(ParticleVector3Range)
        META(Enable)
        Vector3f minimum{0.0f};
        META(Enable)
        Vector3f maximum{0.0f};
    };

    STRUCT(ParticleColorKey, WhiteListFields) {
        REFLECTION_BODY(ParticleColorKey)
        META(Enable)
        Float time{0.0f};
        META(Enable)
        Vector4f color{1.0f};
    };

    STRUCT(ParticleFloatKey, WhiteListFields) {
        REFLECTION_BODY(ParticleFloatKey)
        META(Enable)
        Float time{0.0f};
        META(Enable)
        Float value{1.0f};
    };

    STRUCT(ParticleBurst, WhiteListFields) {
        REFLECTION_BODY(ParticleBurst)
        META(Enable)
        Float time{0.0f};
        META(Enable)
        UInt32 count{1};
        META(Enable)
        Float probability{1.0f};
    };

    STRUCT(ParticleEventBinding, WhiteListFields) {
        REFLECTION_BODY(ParticleEventBinding)
        META(Enable)
        ParticleEventKind event{ParticleEventKind::Death};
        META(Enable)
        UUID target_emitter{};
        META(Enable)
        UInt32 burst_count{1};
    };

    STRUCT(ParticleEmitterDefinition, WhiteListFields) {
        REFLECTION_BODY(ParticleEmitterDefinition)
        META(Enable)
        UUID id{};
        META(Enable)
        String name{"Emitter"};
        META(Enable)
        UInt32 max_particles{1024};
        META(Enable)
        ParticleSimulationSpace space{ParticleSimulationSpace::Local};
        META(Enable)
        ParticleShape shape{ParticleShape::Point};
        META(Enable)
        ParticleRendererKind renderer{ParticleRendererKind::Sprite};
        META(Enable)
        Bool looping{true};
        META(Enable)
        Float duration{5.0f};
        META(Enable)
        Float emission_rate{10.0f};
        META(Enable)
        Float prewarm_seconds{0.0f};
        META(Enable)
        DynamicArray<ParticleBurst> bursts{};
        META(Enable)
        Vector3f shape_extent{0.5f};
        META(Enable)
        Float shape_radius{0.5f};
        META(Enable)
        Float cone_angle_degrees{25.0f};
        META(Enable)
        ParticleFloatRange lifetime{1.0f, 1.0f};
        META(Enable)
        ParticleFloatRange speed{1.0f, 1.0f};
        META(Enable)
        ParticleFloatRange size{1.0f, 1.0f};
        META(Enable)
        ParticleFloatRange rotation_degrees{0.0f, 0.0f};
        META(Enable)
        ParticleVector3Range direction{{0.0f, 1.0f, 0.0f}, {0.0f, 1.0f, 0.0f}};
        META(Enable)
        Vector4f start_color{1.0f};
        META(Enable)
        Vector3f gravity{0.0f, -9.81f, 0.0f};
        META(Enable)
        Float drag{0.0f};
        META(Enable)
        Float restitution{0.5f};
        META(Enable)
        Float collision_plane_y{0.0f};
        META(Enable)
        Bool collision_enabled{false};
        META(Enable)
        DynamicArray<ParticleColorKey> color_over_life{};
        META(Enable)
        DynamicArray<ParticleFloatKey> size_over_life{};
        META(Enable)
        DynamicArray<ParticleEventBinding> events{};
        META(Enable)
        PPtr<Sprite> sprite{};
        META(Enable)
        PPtr<Mesh> mesh{};
        META(Enable)
        PPtr<Material> material{};
        META(Enable)
        Int32 sorting_layer{0};
        META(Enable)
        Int32 order_in_layer{0};
        META(Enable)
        Bool align_to_velocity{false};
        META(Enable)
        Bool cast_shadows{false};
    };

    STRUCT(ParticleEffectDefinition, WhiteListFields) {
        REFLECTION_BODY(ParticleEffectDefinition)
        META(Enable)
        UInt32 version{1};
        META(Enable)
        DynamicArray<ParticleEmitterDefinition> emitters{};
    };

    class ParticleEffectAsset final : public Asset {
        ParticleEffectDefinition m_definition{};

    public:
        static constexpr AssetType kStaticType = AssetType::ParticleEffect;

        ParticleEffectAsset() { m_meta.type = AssetType::ParticleEffect; }

        [[nodiscard]] Bool loadFromSource(const String& absolute_source_path) override;
        void unloadRuntime() override;
        [[nodiscard]] Bool isReadOnly() const override { return false; }
        [[nodiscard]] Bool saveToSource(const String& absolute_path) const override;

        [[nodiscard]] const ParticleEffectDefinition& getDefinition() const { return m_definition; }
        ParticleEffectDefinition& getDefinition() { return m_definition; }
        [[nodiscard]] Bool validate(DynamicArray<String>& errors) const;
    };

} // namespace dodoe
