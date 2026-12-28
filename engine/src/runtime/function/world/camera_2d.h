// do@Redlive
#pragma once

#include "dopch.h"
#include <cmath>

namespace dodoe {

    // Input is in window-local logical units. Projection uses the framebuffer aspect.
    struct Camera2DViewport {
        Vector2f size{};
        Vector2i pixels{};

        [[nodiscard]] bool valid() const {
            return size.x > 0 && size.y > 0 && pixels.x > 0 && pixels.y > 0;
        }

        [[nodiscard]] bool contains(Vector2f point) const {
            return valid() && point.x >= 0 && point.y >= 0 && point.x < size.x && point.y < size.y;
        }

        [[nodiscard]] Vector2f halfExtent(float zoom) const {
            const float half_height = 180.0f / (zoom > 0 && std::isfinite(zoom) ? zoom : 1.0f);
            const float aspect = pixels.x > 0 && pixels.y > 0
                ? static_cast<float>(pixels.x) / pixels.y : 16.0f / 9.0f;
            return {half_height * aspect, half_height};
        }

        [[nodiscard]] Vector2f screenToWorld(Vector2f point, Vector2f center, float zoom) const {
            const auto half = halfExtent(zoom);
            return {center.x + (2.0f * point.x / size.x - 1.0f) * half.x,
                    center.y + (1.0f - 2.0f * point.y / size.y) * half.y};
        }

        [[nodiscard]] Vector2f worldToScreen(Vector2f point, Vector2f center, float zoom) const {
            const auto half = halfExtent(zoom);
            return {(1.0f + (point.x - center.x) / half.x) * size.x * 0.5f,
                    (1.0f - (point.y - center.y) / half.y) * size.y * 0.5f};
        }
    };

    Camera2DViewport GetCamera2DViewport();

} // namespace dodoe
