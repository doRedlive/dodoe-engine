// do@Redlive
#pragma once

#include "presentation/EntityKind.h"
#include "ui/common/EditorIcons.h"

namespace cakery {

inline QIcon entityIcon(EntityKind kind)
{
    switch (kind) {
    case EntityKind::Entity: return editorThemedIcon(QStringLiteral("entity.svg"));
    case EntityKind::Group: return editorThemedIcon(QStringLiteral("folder.svg"));
    case EntityKind::Script: return editorThemedIcon(QStringLiteral("code.svg"));
    case EntityKind::Physics: return editorThemedIcon(QStringLiteral("physics.svg"));
    case EntityKind::Animator: return editorThemedIcon(QStringLiteral("animation.svg"));
    case EntityKind::Audio: return editorThemedIcon(QStringLiteral("audio.svg"));
    case EntityKind::Shape: return editorThemedIcon(QStringLiteral("shapes.svg"));
    case EntityKind::Sprite: return editorThemedIcon(QStringLiteral("image.svg"));
    case EntityKind::Tilemap: return editorThemedIcon(QStringLiteral("map.svg"));
    case EntityKind::Mesh: return editorThemedIcon(QStringLiteral("box.svg"));
    case EntityKind::Particles: return editorThemedIcon(QStringLiteral("particles.svg"));
    case EntityKind::UI: return editorThemedIcon(QStringLiteral("ui-layout.svg"));
    case EntityKind::SkyLight: return editorThemedIcon(QStringLiteral("sky-light.svg"));
    case EntityKind::PointLight: return editorThemedIcon(QStringLiteral("bulb.svg"));
    case EntityKind::SpotLight: return editorThemedIcon(QStringLiteral("spot-light.svg"));
    case EntityKind::DirectionalLight: return editorThemedIcon(QStringLiteral("sun.svg"));
    case EntityKind::Camera: return editorThemedIcon(QStringLiteral("camera.svg"));
    case EntityKind::Prefab: return editorThemedIcon(QStringLiteral("prefab.svg"));
    }
    return {};
}

} // namespace cakery
