// do@Redlive

#include "camera_run_sys.h"
#include "runtime/function/world/camera_2d.h"
#include <algorithm>

#include "runtime/core/context/system_context.h"
#include "runtime/core/math/math.h"
#include "runtime/core/channel/camera_channel.h"
#include "runtime/core/utils/tags.h"
#include "runtime/function/render/render_settings.h"

namespace dodoe {

    CameraRunSystem::~CameraRunSystem() = default;

    Camera2DViewport GetCamera2DViewport() {
        auto* manager = GetWindowManager();
        auto* window = manager ? manager->getWindow() : nullptr;
        if (!window) return {};
        return {{static_cast<float>(window->getWidth()), static_cast<float>(window->getHeight())},
                window->getPixelSize()};
    }

    SystemAccess CameraRunSystem::getAccess() const {
        return SystemAccessBuilder{}
            .readsComponents<CameraComponent, TransformComponent, TagComponent, ActiveComponent, HierarchyComponent>()
            .build();
    }

    void CameraRunSystem::update(Registry& reg, float dt) {
        (void)dt;

        auto view = reg.view<CameraComponent, TransformComponent, TagComponent>();

        auto& registry = GetCameraRegistry();
        Size_t camera_index = 0;

        const auto viewport = GetCamera2DViewport();
        DynamicArray<Entity> cameras;
        for (auto entity : view) {
            if (entity.activeInHierarchy()) cameras.push_back(entity);
        }
        std::stable_sort(cameras.begin(), cameras.end(), [](const Entity& left, const Entity& right) {
            return left.getComponent<TagComponent>().tag == "PrimaryCamera"
                && right.getComponent<TagComponent>().tag != "PrimaryCamera";
        });
        for (auto entity : cameras) {
            if (!entity.activeInHierarchy()) {
                continue;
            }
            if (camera_index >= kMaxCameras) {
                break;
            }

            auto& cam = reg.get<CameraComponent>(entity);
            auto& tf  = reg.get<TransformComponent>(entity);

            const Vector3f pos = Vector3f(tf.world_matrix[3]);
            const auto rot = tf.rotation;

            if (cam.type == CameraType::Perspective) {
                const Vector3f eye(pos.x, pos.y, pos.z);
                const Vector3f center(pos.x + Math::Sin(Math::Radians(rot.y)) * Math::Cos(Math::Radians(rot.x)),
                                      pos.y + Math::Sin(Math::Radians(rot.x)),
                                      pos.z - Math::Cos(Math::Radians(rot.y)) * Math::Cos(Math::Radians(rot.x)));
                const Vector3f up(0.0f, 1.0f, 0.0f);
                cam.view_matrix = Math::LookAt(eye, center, up);
                cam.projection_matrix = Math::Perspective(Math::Radians(cam.fov), cam.aspect_ratio, cam.near_plane, cam.far_plane);
            } else {
                const Vector3f eye(pos.x, pos.y, 10.0f);
                const Vector3f center(pos.x, pos.y, 0.0f);
                cam.view_matrix = Math::LookAt(eye, center, Vector3f(0.0f, 1.0f, 0.0f));
                const auto half = viewport.halfExtent(cam.zoom);
                cam.projection_matrix = Math::Ortho(-half.x, half.x, -half.y, half.y, cam.near_plane, cam.far_plane);
            }

            registry.cameras[camera_index].view = cam.view_matrix;
            registry.cameras[camera_index].projection = cam.projection_matrix;
            registry.cameras[camera_index].background = cam.background.to_vec4();
            ++camera_index;

            cam.dirty = false;
        }

        registry.active_count = static_cast<UInt32>(camera_index);
    }

} // dodoe
