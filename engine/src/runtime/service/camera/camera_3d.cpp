// do@Redlive

#include "camera_3d.h"

#include "runtime/core/context/system_context.h"
#include "runtime/core/math/math.h"
#include "runtime/function/input/input_manager.h"
#include "runtime/function/world/components/camera_component.h"
#include "runtime/function/world/components/hierarchy_component.h"
#include "runtime/function/world/components/transform_component.h"
#include "runtime/function/world/scene.h"
#include "runtime/function/world/systems/transform_update_run_sys.h"
#include "runtime/function/world/world.h"

#include <cmath>

namespace dodoe {

    Camera3D::Camera3D(const Entity& entity, const CameraComponent& camera)
        : m_entity(entity), m_camera(&camera), m_viewport(CameraViewport::getCurrent()) {
    }

    bool Camera3D::isPerspective() const {
        return m_camera && m_camera->type == CameraType::Perspective;
    }

    Vector4f Camera3D::getViewportRect() const {
        return Vector4f(0.0f, 0.0f, m_viewport.size.x, m_viewport.size.y);
    }

    float Camera3D::getAspect() const {
        return m_viewport.getAspect();
    }

    bool Camera3D::resolveWorldPosition(Vector3f& position) const {
        if (!m_entity.valid() || !m_entity.hasComponent<TransformComponent>()) return false;

        Entity current = m_entity;
        Vector4f world_position(current.getComponent<TransformComponent>().position, 1.0f);
        int depth = 0;
        while (current.hasComponent<HierarchyComponent>()) {
            current = current.getComponent<HierarchyComponent>().parent;
            if (!current.valid()) break;
            if (++depth > 256 || !current.hasComponent<TransformComponent>()) return false;
            Scene* scene = current.getScene();
            World* world = GetWorld();
            if (!scene || !world || !world->containsScene(scene) || !scene->registry().valid(current.handle())) {
                return false;
            }
            world_position = TransformUpdateRunSystem::BuildLocalMatrix(current.getComponent<TransformComponent>()) * world_position;
        }
        position = Vector3f(world_position.x, world_position.y, world_position.z);
        return true;
    }

    bool Camera3D::resolvePose(Vector3f& eye, Vector3f& forward, Vector3f& up) const {
        if (!isPerspective() || !resolveWorldPosition(eye)) return false;
        if (!m_entity.hasComponent<TransformComponent>()) return false;
        const Vector3f rotation = m_entity.getComponent<TransformComponent>().rotation;
        const float pitch = Math::Radians(rotation.x);
        const float yaw = Math::Radians(rotation.y);
        forward = Vector3f(Math::Sin(yaw) * Math::Cos(pitch),
                           Math::Sin(pitch),
                           -Math::Cos(yaw) * Math::Cos(pitch));
        up = Vector3f(0.0f, 1.0f, 0.0f);
        return true;
    }

    bool Camera3D::buildMatrices(Matrix4f& view, Matrix4f& projection) const {
        Vector3f eye;
        Vector3f forward;
        Vector3f up;
        if (!resolvePose(eye, forward, up)) return false;
        view = Math::LookAt(eye, eye + forward, up);
        projection = Math::Perspective(Math::Radians(m_camera->fov), getAspect(),
                                       m_camera->near_plane, m_camera->far_plane);
        return true;
    }

    bool Camera3D::convertWorldToScreen(const Vector3f& point, Vector2f& out) const {
        if (!isPerspective() || !m_viewport.isValid()) return false;
        Matrix4f view;
        Matrix4f projection;
        if (!buildMatrices(view, projection)) return false;
        const Vector4f clip = projection * view * Vector4f(point, 1.0f);
        if (clip.w <= 1e-6f) return false;
        const float ndc_x = clip.x / clip.w;
        const float ndc_y = clip.y / clip.w;
        out = Vector2f((ndc_x * 0.5f + 0.5f) * m_viewport.size.x,
                       (0.5f - ndc_y * 0.5f) * m_viewport.size.y);
        return true;
    }

    bool Camera3D::convertScreenToWorld(Vector2f point, float depth, Vector3f& out) const {
        if (!isPerspective() || !m_viewport.isValid() || depth <= 0.0f || !std::isfinite(depth)) return false;
        Vector3f eye;
        Vector3f forward;
        Vector3f world_up;
        if (!resolvePose(eye, forward, world_up)) return false;
        const Vector3f right = Math::Normalize(Math::Cross(forward, world_up));
        const Vector3f up = Math::Cross(right, forward);
        const float ndc_x = 2.0f * point.x / m_viewport.size.x - 1.0f;
        const float ndc_y = 1.0f - 2.0f * point.y / m_viewport.size.y;
        const float tan_half_fov = std::tan(Math::Radians(m_camera->fov) * 0.5f);
        out = eye + forward * depth
            + right * (ndc_x * tan_half_fov * getAspect() * depth)
            + up * (ndc_y * tan_half_fov * depth);
        return true;
    }

    bool Camera3D::isPointerInViewport() const {
        if (!isPerspective() || !m_viewport.isValid()) return false;
        auto* input = GetInputManager();
        return input && m_viewport.contains(input->getMousePosition());
    }

} // dodoe
