// do@Redlive
#pragma once

#include "dopch.h"

namespace dodoe {

    // Input is in window-local logical units. Projection uses the framebuffer aspect.
    struct DODOE_API CameraViewport {
        Vector2f size{};
        Vector2i pixels{};

        [[nodiscard]] bool isValid() const;
        [[nodiscard]] float getAspect() const;
        [[nodiscard]] bool contains(Vector2f point) const;
        [[nodiscard]] Vector2f getOrthoHalfExtent(float ortho_size, float zoom) const;
        [[nodiscard]] static CameraViewport getCurrent();
    };

} // dodoe
