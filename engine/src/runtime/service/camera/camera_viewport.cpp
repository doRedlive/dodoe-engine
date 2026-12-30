// do@Redlive

#include "camera_viewport.h"

#include "runtime/core/context/system_context.h"
#include "runtime/function/window/window.h"
#include "runtime/function/window/window_manager.h"

#include <cmath>

namespace dodoe {

    bool CameraViewport::isValid() const {
        return size.x > 0.0f && size.y > 0.0f && pixels.x > 0 && pixels.y > 0;
    }

    float CameraViewport::getAspect() const {
        return pixels.x > 0 && pixels.y > 0
            ? static_cast<float>(pixels.x) / static_cast<float>(pixels.y)
            : 16.0f / 9.0f;
    }

    bool CameraViewport::contains(Vector2f point) const {
        return isValid() && point.x >= 0.0f && point.y >= 0.0f &&
               point.x < size.x && point.y < size.y;
    }

    Vector2f CameraViewport::getOrthoHalfExtent(float ortho_size, float zoom) const {
        const float half_height = (std::isfinite(ortho_size) && ortho_size > 0.0f ? ortho_size : 5.4f) /
            (zoom > 0.0f && std::isfinite(zoom) ? zoom : 1.0f);
        return {half_height * getAspect(), half_height};
    }

    CameraViewport CameraViewport::getCurrent() {
        auto* manager = GetWindowManager();
        auto* window = manager ? manager->getWindow() : nullptr;
        if (!window) return {};
        return {{static_cast<float>(window->getWidth()), static_cast<float>(window->getHeight())},
                window->getPixelSize()};
    }

} // dodoe
