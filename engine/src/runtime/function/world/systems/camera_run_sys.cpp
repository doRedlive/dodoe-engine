// do@Redlive

#include "camera_run_sys.h"
#include "runtime/service/camera/camera_2d.h"
#include "runtime/service/camera/camera_3d.h"
#include <algorithm>

#include "runtime/core/context/system_context.h"
#include "runtime/core/math/math.h"
#include "runtime/core/channel/camera_channel.h"
#include "runtime/core/utils/tags.h"
#include "runtime/function/render/render_settings.h"

namespace dodoe {

    CameraRunSystem::~CameraRunSystem() = default;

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
            Matrix4f view(1.0f);
            Matrix4f projection(1.0f);
            if (cam.type == CameraType::Perspective) {
                Camera3D(entity, cam).buildMatrices(view, projection);
            } else {
                Camera2D(entity, cam).buildMatrices(view, projection);
            }
            cam.view_matrix = view;
            cam.projection_matrix = projection;

            registry.cameras[camera_index].view = cam.view_matrix;
            registry.cameras[camera_index].projection = cam.projection_matrix;
            registry.cameras[camera_index].background = cam.background.to_vec4();
            ++camera_index;

            cam.dirty = false;
        }

        registry.active_count = static_cast<UInt32>(camera_index);
    }

} // dodoe
