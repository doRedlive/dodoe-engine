#include <gtest/gtest.h>
#include "runtime/function/world/camera_2d.h"

namespace {
    TEST(Camera2D, LogicalInputUsesFramebufferAspect) {
        const dodoe::Camera2DViewport viewport{{800, 500}, {1920, 1080}};
        const Vector2f center{12, -30};
        const auto corner = viewport.screenToWorld({0, 0}, center, 2);
        EXPECT_FLOAT_EQ(corner.x, -148);
        EXPECT_FLOAT_EQ(corner.y, 60);
        EXPECT_TRUE(viewport.contains({0, 0}));
        EXPECT_FALSE(viewport.contains({800, 500}));
        EXPECT_FALSE(dodoe::Camera2DViewport{}.valid());
        for (float zoom : {0.5f, 1.0f, 2.0f}) {
            for (auto p : {Vector2f(400, 250), Vector2f(123, 456), Vector2f(-100, 620)}) {
                const auto world = viewport.screenToWorld(p, center, zoom);
                const auto roundtrip = viewport.worldToScreen(world, center, zoom);
                EXPECT_NEAR(p.x, roundtrip.x, 0.001f);
                EXPECT_NEAR(p.y, roundtrip.y, 0.001f);
            }
        }
    }
}
