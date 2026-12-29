// do@Redlive

#pragma once

#include "dopch.h"

#include "runtime/core/math/math.h"

namespace dodoe {

    struct SetVelocity2DRequest {
        Vector2f velocity{ 0.0f, 0.0f };
    };

    struct ApplyForce2DRequest {
        Vector2f force{ 0.0f, 0.0f };
    };

    struct ApplyImpulse2DRequest {
        Vector2f impulse{ 0.0f, 0.0f };
    };

    struct SetAngularVelocity2DRequest {
        Float angular_velocity{ 0.0f };
    };

    struct ApplyTorque2DRequest {
        Float torque{ 0.0f };
    };

    struct ApplyAngularImpulse2DRequest {
        Float angular_impulse{ 0.0f };
    };

    struct ApplyForceAtPoint2DRequest {
        Vector2f force{ 0.0f, 0.0f };
        Vector2f point{ 0.0f, 0.0f };
    };

    struct ApplyImpulseAtPoint2DRequest {
        Vector2f impulse{ 0.0f, 0.0f };
        Vector2f point{ 0.0f, 0.0f };
    };

    struct SetVelocityRequest {
        Vector3f velocity{ 0.0f, 0.0f, 0.0f };
    };

    struct SetAngularVelocityRequest {
        Vector3f angular_velocity{ 0.0f, 0.0f, 0.0f };
    };

    struct ApplyForceRequest {
        Vector3f force{ 0.0f, 0.0f, 0.0f };
    };

    struct ApplyForceAtPointRequest {
        Vector3f force{ 0.0f, 0.0f, 0.0f };
        Vector3f point{ 0.0f, 0.0f, 0.0f };
    };

    struct ApplyTorqueRequest {
        Vector3f torque{ 0.0f, 0.0f, 0.0f };
    };

    struct ApplyImpulseRequest {
        Vector3f impulse{ 0.0f, 0.0f, 0.0f };
    };

    struct ApplyImpulseAtPointRequest {
        Vector3f impulse{ 0.0f, 0.0f, 0.0f };
        Vector3f point{ 0.0f, 0.0f, 0.0f };
    };

    struct ApplyAngularImpulseRequest {
        Vector3f angular_impulse{ 0.0f, 0.0f, 0.0f };
    };

    struct TeleportRequest {
        Vector3f position{ 0.0f, 0.0f, 0.0f };
        Quaternion rotation{ 1.0f, 0.0f, 0.0f, 0.0f };
    };

    struct PlayAnimationRequest {
        String name;
        Float fade{0.0f};
    };

    struct StopAnimationRequest {
    };

    struct ResumeAnimationRequest {
    };

} // dodoe
