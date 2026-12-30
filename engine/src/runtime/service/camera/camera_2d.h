// do@Redlive
#pragma once

#include "dopch.h"
#include "camera_viewport.h"
#include "runtime/function/world/entity.h"

namespace dodoe {

    struct CameraComponent;

    class DODOE_API Camera2D {
        Entity m_entity;
        const CameraComponent* m_camera{nullptr};
        CameraViewport m_viewport{};
    public:
        Camera2D(const Entity& entity, const CameraComponent& camera);

        [[nodiscard]] Vector4f getViewportRect() const;
        [[nodiscard]] float getAspect() const;
        [[nodiscard]] Vector2f getWorldSize() const;
        [[nodiscard]] bool convertScreenToWorld(Vector2f point, Vector2f& out) const;
        [[nodiscard]] bool convertWorldToScreen(Vector2f point, Vector2f& out) const;
        [[nodiscard]] bool isPointerInViewport() const;
        [[nodiscard]] bool buildMatrices(Matrix4f& view, Matrix4f& projection) const;

    private:
        [[nodiscard]] bool isOrthographic() const;
        [[nodiscard]] bool resolveCenter(Vector2f& center) const;
    };

} // dodoe
