// do@Redlive

#include "camera_2d.h"

#include "runtime/core/context/system_context.h"
#include "runtime/core/math/math.h"
#include "runtime/function/input/input_manager.h"
#include "runtime/function/world/components/camera_component.h"
#include "runtime/function/world/components/hierarchy_component.h"
#include "runtime/function/world/components/transform_component.h"
#include "runtime/function/world/scene.h"
#include "runtime/function/world/systems/transform_update_run_sys.h"
#include "runtime/function/world/world.h"

namespace dodoe {

    Camera2D::Camera2D(const Entity& entity, const CameraComponent& camera)
        : m_entity(entity), m_camera(&camera), m_viewport(CameraViewport::getCurrent()) {
    }

    bool Camera2D::isOrthographic() const {
        return m_camera && m_camera->type == CameraType::Orthographic;
    }

    Vector4f Camera2D::getViewportRect() const {
        return Vector4f(0.0f, 0.0f, m_viewport.size.x, m_viewport.size.y);
    }

    float Camera2D::getAspect() const {
        return m_viewport.getAspect();
    }

    Vector2f Camera2D::getWorldSize() const {
        if (!isOrthographic() || !m_viewport.isValid()) return Vector2f(0.0f);
        const Vector2f half = m_viewport.getOrthoHalfExtent(m_camera->ortho_size, m_camera->zoom);
        return Vector2f(half.x * 2.0f, half.y * 2.0f);
    }

    bool Camera2D::resolveCenter(Vector2f& center) const {
        if (!m_entity.valid() || !m_entity.hasComponent<TransformComponent>()) return false;

        // Scripts can move the camera or its ancestors before this frame's transform pass.
        Entity current = m_entity;
        Vector4f position(current.getComponent<TransformComponent>().position, 1.0f);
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
            position = TransformUpdateRunSystem::BuildLocalMatrix(current.getComponent<TransformComponent>()) * position;
        }
        center = Vector2f(position.x, position.y);
        return true;
    }

    bool Camera2D::convertScreenToWorld(Vector2f point, Vector2f& out) const {
        if (!isOrthographic() || !m_viewport.isValid()) return false;
        Vector2f center;
        if (!resolveCenter(center)) return false;
        const Vector2f half = m_viewport.getOrthoHalfExtent(m_camera->ortho_size, m_camera->zoom);
        out = Vector2f(center.x + (2.0f * point.x / m_viewport.size.x - 1.0f) * half.x,
                       center.y + (1.0f - 2.0f * point.y / m_viewport.size.y) * half.y);
        return true;
    }

    bool Camera2D::convertWorldToScreen(Vector2f point, Vector2f& out) const {
        if (!isOrthographic() || !m_viewport.isValid()) return false;
        Vector2f center;
        if (!resolveCenter(center)) return false;
        const Vector2f half = m_viewport.getOrthoHalfExtent(m_camera->ortho_size, m_camera->zoom);
        out = Vector2f((1.0f + (point.x - center.x) / half.x) * m_viewport.size.x * 0.5f,
                       (1.0f - (point.y - center.y) / half.y) * m_viewport.size.y * 0.5f);
        return true;
    }

    bool Camera2D::isPointerInViewport() const {
        if (!isOrthographic() || !m_viewport.isValid()) return false;
        auto* input = GetInputManager();
        return input && m_viewport.contains(input->getMousePosition());
    }

    bool Camera2D::buildMatrices(Matrix4f& view, Matrix4f& projection) const {
        if (!isOrthographic()) return false;
        Vector2f center;
        if (!resolveCenter(center)) return false;
        view = Math::LookAt(Vector3f(center.x, center.y, 10.0f),
                            Vector3f(center.x, center.y, 0.0f),
                            Vector3f(0.0f, 1.0f, 0.0f));
        const Vector2f half = m_viewport.getOrthoHalfExtent(m_camera->ortho_size, m_camera->zoom);
        projection = Math::Ortho(-half.x, half.x, -half.y, half.y, m_camera->near_plane, m_camera->far_plane);
        return true;
    }

} // dodoe
