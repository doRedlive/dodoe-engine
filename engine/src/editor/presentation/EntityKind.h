// do@Redlive
#pragma once

#include "core/document/EditorDocument.h"

#include <string_view>

namespace cakery {

// Ordered by icon priority, lowest first. Document component order is irrelevant.
enum class EntityKind {
    Entity, Group, Script, Physics, Animator, Audio, Shape, Sprite, Tilemap, Mesh,
    Particles, UI, SkyLight, PointLight, SpotLight, DirectionalLight, Camera, Prefab
};

inline EntityKind entityComponentKind(std::string_view type)
{
    using Kind = EntityKind;
    if (type == "IDComponent" || type == "TagComponent" || type == "TransformComponent"
        || type == "ActiveComponent" || type == "HierarchyComponent") return Kind::Entity;
    if (type == "CameraComponent") return Kind::Camera;
    if (type == "DirectionalLightComponent") return Kind::DirectionalLight;
    if (type == "PointLightComponent") return Kind::PointLight;
    if (type == "SpotLightComponent") return Kind::SpotLight;
    if (type == "SkyLightComponent") return Kind::SkyLight;
    if (type == "MeshRendererComponent" || type == "InstancedMeshRendererComponent"
        || type == "FoliageRendererComponent") return Kind::Mesh;
    if (type == "SpriteRendererComponent" || type == "DecalRendererComponent") return Kind::Sprite;
    if (type == "RectRendererComponent" || type == "CircleRendererComponent"
        || type == "LineRendererComponent") return Kind::Shape;
    if (type == "TilemapComponent" || type == "TileLayerComponent") return Kind::Tilemap;
    if (type == "LuaScriptComponent" || type == "PythonScriptComponent") return Kind::Script;
    if (type == "UIDocumentComponent") return Kind::UI;
    if (type == "AudioSourceComponent" || type == "AudioListenerComponent") return Kind::Audio;
    if (type == "ParticleEmitterComponent") return Kind::Particles;
    if (type == "AnimatorComponent") return Kind::Animator;
    if (type == "PrefabInstanceComponent") return Kind::Prefab;
    if (type.find("Collider") != std::string_view::npos || type.find("Rigidbody") == 0
        || type.find("Joint") != std::string_view::npos) return Kind::Physics;
    return Kind::Entity;
}

inline EntityKind entityKind(const EditorEntity& entity)
{
    auto kind = entity.managedComponents.empty() ? EntityKind::Entity : EntityKind::Script;
    for (const auto& component : entity.nativeComponents) {
        const auto& type = component.typeName;
        const auto candidate = entityComponentKind({type.data(), type.size()});
        if (candidate > kind) kind = candidate;
    }
    return kind;
}

} // namespace cakery
