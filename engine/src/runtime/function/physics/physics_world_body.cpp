// do@Redlive

#include "physics_world_impl.h"

#include <Jolt/Jolt.h>

#include <Jolt/Physics/Body/BodyInterface.h>
#include <Jolt/Physics/Body/BodyLock.h>
#include <Jolt/Physics/Body/MotionProperties.h>

namespace dodoe {

    namespace {

        template <typename Fn>
        void WithJoltBody(PhysicsWorld::Impl& impl, const LogicalBody& body, Fn&& fn) {
            if (!body.has_body) {
                return;
            }
            fn(impl.system.GetBodyInterface(), body.body_id);
        }

        template <typename Fn>
        void WithJoltBodyLocked(PhysicsWorld::Impl& impl, const LogicalBody& body, Fn&& fn) {
            if (!body.has_body) {
                return;
            }
            JPH::BodyLockWrite lock(impl.system.GetBodyLockInterface(), body.body_id);
            if (lock.Succeeded()) {
                fn(lock.GetBody());
            }
        }

    } // namespace

    void PhysicsWorld::setBodyEnabled(const UInt64 body_handle, const Bool enabled) {
        LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body || body->enabled == enabled) {
            return;
        }
        body->enabled = enabled;
        if (!body->has_body) {
            return;
        }
        JPH::BodyInterface& body_interface = m_impl->system.GetBodyInterface();
        if (enabled) {
            if (!body_interface.IsAdded(body->body_id)) {
                body_interface.AddBody(body->body_id, JPH::EActivation::Activate);
            }
        } else {
            physics_internal::CacheBodyTransform(*m_impl, *body);
            if (body_interface.IsAdded(body->body_id)) {
                body_interface.RemoveBody(body->body_id);
            }
        }
    }

    void PhysicsWorld::setBodyType(const UInt64 body_handle, const RigidBodyType type) {
        LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body || body->type == type) {
            return;
        }
        body->type = type;
        WithJoltBody(*m_impl, *body, [&type](JPH::BodyInterface& body_interface, const JPH::BodyID& body_id) {
            body_interface.SetMotionType(body_id, jolt_util::ToJoltMotionType(type), JPH::EActivation::Activate);
        });
    }

    void PhysicsWorld::setGravityScale(const UInt64 body_handle, const Float scale) {
        LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body) {
            return;
        }
        body->gravity_scale = scale;
        WithJoltBody(*m_impl, *body, [&scale](JPH::BodyInterface& body_interface, const JPH::BodyID& body_id) {
            body_interface.SetGravityFactor(body_id, scale);
        });
    }

    void PhysicsWorld::setLinearDamping(const UInt64 body_handle, const Float damping) {
        LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body) {
            return;
        }
        body->linear_damping = damping;
        WithJoltBodyLocked(*m_impl, *body, [&damping](JPH::Body& jolt_body) {
            if (JPH::MotionProperties* motion_properties = jolt_body.GetMotionPropertiesUnchecked()) {
                motion_properties->SetLinearDamping(damping);
            }
        });
    }

    void PhysicsWorld::setAngularDamping(const UInt64 body_handle, const Float damping) {
        LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body) {
            return;
        }
        body->angular_damping = damping;
        WithJoltBodyLocked(*m_impl, *body, [body, &damping](JPH::Body& jolt_body) {
            if (JPH::MotionProperties* motion_properties = jolt_body.GetMotionPropertiesUnchecked()) {
                motion_properties->SetAngularDamping(damping + body->rolling_friction);
            }
        });
    }

    void PhysicsWorld::setFixedRotation(const UInt64 body_handle, const Bool fixed) {
        LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body) {
            return;
        }
        const UInt32 flags = fixed ? (body->lock_flags | body_lock::kRotation) : (body->lock_flags & ~body_lock::kRotation);
        if (flags == body->lock_flags) {
            return;
        }
        body->lock_flags = flags;
        WithJoltBodyLocked(*m_impl, *body, [body](JPH::Body& jolt_body) {
            physics_internal::ApplyBodyMassAndDofs(jolt_body, *body);
        });
    }

    void PhysicsWorld::setBodyMotionLocks(const UInt64 body_handle, const UInt32 lock_flags) {
        LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body || body->lock_flags == lock_flags) {
            return;
        }
        body->lock_flags = lock_flags;
        WithJoltBodyLocked(*m_impl, *body, [body](JPH::Body& jolt_body) {
            physics_internal::ApplyBodyMassAndDofs(jolt_body, *body);
        });
    }

    UInt32 PhysicsWorld::getBodyMotionLocks(const UInt64 body_handle) const {
        const LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        return body ? body->lock_flags : 0u;
    }

    void PhysicsWorld::setBullet(const UInt64 body_handle, const Bool bullet) {
        LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body) {
            return;
        }
        body->is_bullet = bullet;
        WithJoltBody(*m_impl, *body, [&bullet](JPH::BodyInterface& body_interface, const JPH::BodyID& body_id) {
            body_interface.SetMotionQuality(body_id, bullet ? JPH::EMotionQuality::LinearCast : JPH::EMotionQuality::Discrete);
        });
    }

    void PhysicsWorld::setMassOverride(const UInt64 body_handle, const Float mass) {
        LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body) {
            return;
        }
        body->mass_override = mass;
        WithJoltBodyLocked(*m_impl, *body, [body](JPH::Body& jolt_body) {
            physics_internal::ApplyBodyMassAndDofs(jolt_body, *body);
        });
    }

    Float PhysicsWorld::getBodyMass(const UInt64 body_handle) const {
        const LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body || !body->has_body) {
            return 0.0f;
        }
        JPH::BodyLockRead lock(m_impl->system.GetBodyLockInterface(), body->body_id);
        if (!lock.Succeeded()) {
            return 0.0f;
        }
        const JPH::MotionProperties* motion_properties = lock.GetBody().GetMotionPropertiesUnchecked();
        if (!motion_properties) {
            return 0.0f;
        }
        const Float inverse_mass = motion_properties->GetInverseMassUnchecked();
        return inverse_mass > 0.0f ? 1.0f / inverse_mass : 0.0f;
    }

    Vector3f PhysicsWorld::getBodyCenterOfMass(const UInt64 body_handle) const {
        const LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body || !body->has_body) {
            return {};
        }
        return jolt_util::ToVector3(m_impl->system.GetBodyInterface().GetCenterOfMassPosition(body->body_id));
    }

    Vector3f PhysicsWorld::getBodyInertia(const UInt64 body_handle) const {
        const LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body || !body->has_body) {
            return {};
        }
        JPH::BodyLockRead lock(m_impl->system.GetBodyLockInterface(), body->body_id);
        if (!lock.Succeeded()) {
            return {};
        }
        if (!lock.GetBody().IsDynamic()) {
            return {};
        }
        const JPH::MotionProperties* motion_properties = lock.GetBody().GetMotionPropertiesUnchecked();
        if (!motion_properties) {
            return {};
        }
        const JPH::Vec3 inverse_inertia = motion_properties->GetInverseInertiaDiagonal();
        return Vector3f(
            inverse_inertia.GetX() > 0.0f ? 1.0f / inverse_inertia.GetX() : 0.0f,
            inverse_inertia.GetY() > 0.0f ? 1.0f / inverse_inertia.GetY() : 0.0f,
            inverse_inertia.GetZ() > 0.0f ? 1.0f / inverse_inertia.GetZ() : 0.0f);
    }

    void PhysicsWorld::teleportBody(const UInt64 body_handle, const Vector3f& position, const Quaternion& rotation) {
        LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body) {
            return;
        }
        body->position = position;
        body->rotation = rotation;
        WithJoltBody(*m_impl, *body, [&position, &rotation](JPH::BodyInterface& body_interface, const JPH::BodyID& body_id) {
            body_interface.SetPositionAndRotation(body_id, jolt_util::ToVec3(position), jolt_util::ToQuat(rotation),
                                                  JPH::EActivation::Activate);
        });
    }

    Vector3f PhysicsWorld::getBodyPosition(const UInt64 body_handle) const {
        const LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body) {
            return {};
        }
        if (!body->has_body) {
            return body->position;
        }
        return jolt_util::ToVector3(m_impl->system.GetBodyInterface().GetPosition(body->body_id));
    }

    Quaternion PhysicsWorld::getBodyRotation(const UInt64 body_handle) const {
        const LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body) {
            return Quaternion(1.0f, 0.0f, 0.0f, 0.0f);
        }
        if (!body->has_body) {
            return body->rotation;
        }
        return jolt_util::FromQuat(m_impl->system.GetBodyInterface().GetRotation(body->body_id));
    }

    void PhysicsWorld::setBodyLinearVelocity(const UInt64 body_handle, const Vector3f& velocity) {
        const LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body) {
            return;
        }
        WithJoltBody(*m_impl, *body, [&velocity](JPH::BodyInterface& body_interface, const JPH::BodyID& body_id) {
            body_interface.SetLinearVelocity(body_id, jolt_util::ToVec3(velocity));
        });
    }

    Vector3f PhysicsWorld::getBodyLinearVelocity(const UInt64 body_handle) const {
        const LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body || !body->has_body) {
            return {};
        }
        return jolt_util::ToVector3(m_impl->system.GetBodyInterface().GetLinearVelocity(body->body_id));
    }

    void PhysicsWorld::setBodyAngularVelocity(const UInt64 body_handle, const Vector3f& velocity) {
        const LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body) {
            return;
        }
        WithJoltBody(*m_impl, *body, [&velocity](JPH::BodyInterface& body_interface, const JPH::BodyID& body_id) {
            body_interface.SetAngularVelocity(body_id, jolt_util::ToVec3(velocity));
        });
    }

    Vector3f PhysicsWorld::getBodyAngularVelocity(const UInt64 body_handle) const {
        const LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body || !body->has_body) {
            return {};
        }
        return jolt_util::ToVector3(m_impl->system.GetBodyInterface().GetAngularVelocity(body->body_id));
    }

    void PhysicsWorld::applyBodyForce(const UInt64 body_handle, const Vector3f& force) {
        const LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body) {
            return;
        }
        WithJoltBody(*m_impl, *body, [&force](JPH::BodyInterface& body_interface, const JPH::BodyID& body_id) {
            body_interface.AddForce(body_id, jolt_util::ToVec3(force));
        });
    }

    void PhysicsWorld::applyBodyForceAtPoint(const UInt64 body_handle, const Vector3f& force, const Vector3f& point) {
        const LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body) {
            return;
        }
        WithJoltBody(*m_impl, *body, [&force, &point](JPH::BodyInterface& body_interface, const JPH::BodyID& body_id) {
            body_interface.AddForce(body_id, jolt_util::ToVec3(force), jolt_util::ToVec3(point));
        });
    }

    void PhysicsWorld::applyBodyTorque(const UInt64 body_handle, const Vector3f& torque) {
        const LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body) {
            return;
        }
        WithJoltBody(*m_impl, *body, [&torque](JPH::BodyInterface& body_interface, const JPH::BodyID& body_id) {
            body_interface.AddTorque(body_id, jolt_util::ToVec3(torque));
        });
    }

    void PhysicsWorld::applyBodyImpulse(const UInt64 body_handle, const Vector3f& impulse) {
        const LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body) {
            return;
        }
        WithJoltBody(*m_impl, *body, [&impulse](JPH::BodyInterface& body_interface, const JPH::BodyID& body_id) {
            body_interface.AddImpulse(body_id, jolt_util::ToVec3(impulse));
        });
    }

    void PhysicsWorld::applyBodyImpulseAtPoint(const UInt64 body_handle, const Vector3f& impulse, const Vector3f& point) {
        const LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body) {
            return;
        }
        WithJoltBody(*m_impl, *body, [&impulse, &point](JPH::BodyInterface& body_interface, const JPH::BodyID& body_id) {
            body_interface.AddImpulse(body_id, jolt_util::ToVec3(impulse), jolt_util::ToVec3(point));
        });
    }

    void PhysicsWorld::applyBodyAngularImpulse(const UInt64 body_handle, const Vector3f& impulse) {
        const LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body) {
            return;
        }
        WithJoltBody(*m_impl, *body, [&impulse](JPH::BodyInterface& body_interface, const JPH::BodyID& body_id) {
            body_interface.AddAngularImpulse(body_id, jolt_util::ToVec3(impulse));
        });
    }

    void PhysicsWorld::wakeBody(const UInt64 body_handle) {
        const LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body || !body->has_body || !body->enabled) {
            return;
        }
        m_impl->system.GetBodyInterface().ActivateBody(body->body_id);
    }

    void PhysicsWorld::sleepBody(const UInt64 body_handle) {
        const LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body || !body->has_body || !body->enabled) {
            return;
        }
        JPH::BodyInterface& body_interface = m_impl->system.GetBodyInterface();
        if (body_interface.IsAdded(body->body_id)) {
            body_interface.DeactivateBody(body->body_id);
        }
    }

    Bool PhysicsWorld::isBodyActive(const UInt64 body_handle) const {
        const LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body || !body->has_body) {
            return false;
        }
        return m_impl->system.GetBodyInterface().IsActive(body->body_id);
    }

    UInt64 PhysicsWorld::getBodyUserData(const UInt64 body_handle) const {
        const LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        return body ? body->user_data : 0;
    }

    void PhysicsWorld::setBodyUserData(const UInt64 body_handle, const UInt64 user_data) {
        LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body) {
            return;
        }
        body->user_data = user_data;
        WithJoltBodyLocked(*m_impl, *body, [user_data](JPH::Body& jolt_body) {
            jolt_body.SetUserData(user_data);
        });
    }

    void PhysicsWorld::setBodyEmitEvents(const UInt64 body_handle, const Bool emit) {
        LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body || body->emit_contact_events == emit) {
            return;
        }
        body->emit_contact_events = emit;
        if (body->group_filter) {
            static_cast<EntityGroupFilter*>(body->group_filter.GetPtr())->setEmitEvents(emit);
        }
    }

} // dodoe
