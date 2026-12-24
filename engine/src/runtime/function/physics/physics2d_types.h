// do@Redlive

#pragma once

#include "dopch.h"

#include "box2d/box2d.h"
#include "box2d/types.h"

namespace dodoe {

    struct Physics2DWorldCreateInfo {
        Float gravity{-9.8f};
        Int sub_step_count{4};
        Float fixed_dt{1.0f / 60.0f};
        Int max_sub_steps{4};
    };

    enum class Contact2DPhase {
        Begin = 0,
        End = 1,
        Hit = 2
    };

    struct Contact2DEvent {
        b2ShapeId shape_a{};
        b2ShapeId shape_b{};
        b2Vec2 point{};
        b2Vec2 normal{};
        Float relative_speed{0.0f};
        Contact2DPhase phase{Contact2DPhase::Begin};
    };

    struct Query2DFilter {
        UInt32 layer{1};
        UInt32 mask{0xFFFFFFFF};
        UInt32 exclude_entity{0};
    };

    struct Raycast2DHit {
        b2ShapeId shape{};
        Vector2f point{};
        Vector2f normal{};
        Float fraction{0.0f};
    };

} // dodoe
