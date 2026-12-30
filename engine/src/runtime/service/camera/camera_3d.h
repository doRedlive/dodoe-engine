// do@Redlive
#pragma once

#include "dopch.h"
#include "camera_viewport.h"
#include "runtime/function/world/entity.h"

namespace dodoe {

    struct CameraComponent;

    class DODOE_API Camera3D {
    public:
        Camera3D(const Entity& entity, const CameraComponent& camera);

        [[nodiscard]] Vector4f getViewportRect() const;
        [[nodiscard]] float getAspect() const;
        [[nodiscard]] bool buildMatrices(Matrix4f& view, Matrix4f& projection) const;
        [[nodiscard]] bool convertWorldToScreen(const Vector3f& point, Vector2f& out) const;
        [[nodiscard]] bool convertScreenToWorld(Vector2f point, float depth, Vector3f& out) const;
        [[nodiscard]] bool isPointerInViewport() const;

    private:
        [[nodiscard]] bool isPerspective() const;
        [[nodiscard]] bool resolveWorldPosition(Vector3f& position) const;
        [[nodiscard]] bool resolvePose(Vector3f& eye, Vector3f& forward, Vector3f& up) const;

        Entity m_entity;
        const CameraComponent* m_camera{nullptr};
        CameraViewport m_viewport{};
    };

} // dodoe
