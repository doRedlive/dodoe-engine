// do@Redlive

#include "physics_world_impl.h"

#include <Jolt/Jolt.h>

#include <Jolt/Physics/Body/BodyInterface.h>
#include <Jolt/Physics/Body/BodyLock.h>
#include <Jolt/Physics/Constraints/DistanceConstraint.h>
#include <Jolt/Physics/Constraints/FixedConstraint.h>
#include <Jolt/Physics/Constraints/HingeConstraint.h>
#include <Jolt/Physics/Constraints/PointConstraint.h>
#include <Jolt/Physics/Constraints/SliderConstraint.h>
#include <Jolt/Physics/Constraints/SwingTwistConstraint.h>

#include <cfloat>
#include <cmath>

namespace dodoe {

    namespace {

        Bool ReadBodyTransform(PhysicsWorld::Impl& impl, const LogicalBody& body, JPH::RVec3& out_position, JPH::Quat& out_rotation) {
            if (!body.has_body) {
                return false;
            }
            impl.system.GetBodyInterface().GetPositionAndRotation(body.body_id, out_position, out_rotation);
            return true;
        }

        JPH::Vec3 NormalizedAxis(const JPH::Quat& rotation, const Vector3f& local_axis, const JPH::Vec3& fallback) {
            const JPH::Vec3 axis = rotation * jolt_util::ToVec3(local_axis);
            if (axis.LengthSq() < 1.0e-8f) {
                return fallback;
            }
            return axis.Normalized();
        }

        JPH::Vec3 OrthogonalAxis(const JPH::Vec3& axis, const JPH::Vec3& hint) {
            JPH::Vec3 result = hint - axis * hint.Dot(axis);
            if (result.LengthSq() < 1.0e-8f) {
                const JPH::Vec3 fallback = std::fabs(axis.GetY()) < 0.9f ? JPH::Vec3::sAxisY() : JPH::Vec3::sAxisX();
                result = fallback - axis * fallback.Dot(axis);
            }
            return result.Normalized();
        }

        JPH::TwoBodyConstraint* CreateConstraintInstance(const ConstraintCreateInfo& info,
                                                         const JPH::RVec3& point_a, const JPH::RVec3& point_b,
                                                         const JPH::Vec3& axis_a, const JPH::Vec3& axis_b,
                                                         const JPH::Vec3& normal_a, const JPH::Vec3& normal_b,
                                                         JPH::Body& body_a, JPH::Body& body_b) {
            switch (info.type) {
                case ConstraintType::Fixed: {
                    JPH::FixedConstraintSettings settings;
                    settings.mSpace = JPH::EConstraintSpace::WorldSpace;
                    settings.mPoint1 = point_a;
                    settings.mPoint2 = point_b;
                    settings.mAxisX1 = axis_a;
                    settings.mAxisY1 = normal_a;
                    settings.mAxisX2 = axis_b;
                    settings.mAxisY2 = normal_b;
                    return settings.Create(body_a, body_b);
                }
                case ConstraintType::Point: {
                    JPH::PointConstraintSettings settings;
                    settings.mSpace = JPH::EConstraintSpace::WorldSpace;
                    settings.mPoint1 = point_a;
                    settings.mPoint2 = point_b;
                    return settings.Create(body_a, body_b);
                }
                case ConstraintType::Distance: {
                    JPH::DistanceConstraintSettings settings;
                    settings.mSpace = JPH::EConstraintSpace::WorldSpace;
                    settings.mPoint1 = point_a;
                    settings.mPoint2 = point_b;
                    if (info.enable_limit) {
                        settings.mMinDistance = info.lower_limit;
                        settings.mMaxDistance = info.upper_limit;
                    }
                    if (info.spring_frequency > 0.0f) {
                        settings.mLimitsSpringSettings = JPH::SpringSettings(
                            JPH::ESpringMode::FrequencyAndDamping, info.spring_frequency, info.spring_damping);
                    }
                    return settings.Create(body_a, body_b);
                }
                case ConstraintType::Hinge: {
                    JPH::HingeConstraintSettings settings;
                    settings.mSpace = JPH::EConstraintSpace::WorldSpace;
                    settings.mPoint1 = point_a;
                    settings.mPoint2 = point_b;
                    settings.mHingeAxis1 = axis_a;
                    settings.mHingeAxis2 = axis_b;
                    settings.mNormalAxis1 = normal_a;
                    settings.mNormalAxis2 = normal_b;
                    if (info.enable_limit) {
                        settings.mLimitsMin = info.lower_limit;
                        settings.mLimitsMax = info.upper_limit;
                    } else {
                        settings.mLimitsMin = -JPH::JPH_PI;
                        settings.mLimitsMax = JPH::JPH_PI;
                    }
                    if (info.spring_frequency > 0.0f) {
                        settings.mLimitsSpringSettings = JPH::SpringSettings(
                            JPH::ESpringMode::FrequencyAndDamping, info.spring_frequency, info.spring_damping);
                    }
                    return settings.Create(body_a, body_b);
                }
                case ConstraintType::Slider: {
                    JPH::SliderConstraintSettings settings;
                    settings.mSpace = JPH::EConstraintSpace::WorldSpace;
                    settings.mAutoDetectPoint = false;
                    settings.mPoint1 = point_a;
                    settings.mPoint2 = point_b;
                    settings.mSliderAxis1 = axis_a;
                    settings.mSliderAxis2 = axis_b;
                    settings.mNormalAxis1 = normal_a;
                    settings.mNormalAxis2 = normal_b;
                    if (info.enable_limit) {
                        settings.mLimitsMin = info.lower_limit;
                        settings.mLimitsMax = info.upper_limit;
                    }
                    if (info.spring_frequency > 0.0f) {
                        settings.mLimitsSpringSettings = JPH::SpringSettings(
                            JPH::ESpringMode::FrequencyAndDamping, info.spring_frequency, info.spring_damping);
                    }
                    return settings.Create(body_a, body_b);
                }
                case ConstraintType::SwingTwist: {
                    JPH::SwingTwistConstraintSettings settings;
                    settings.mSpace = JPH::EConstraintSpace::WorldSpace;
                    settings.mPosition1 = point_a;
                    settings.mPosition2 = point_b;
                    settings.mTwistAxis1 = axis_a;
                    settings.mTwistAxis2 = axis_b;
                    settings.mPlaneAxis1 = normal_a;
                    settings.mPlaneAxis2 = normal_b;
                    settings.mSwingType = JPH::ESwingType::Cone;
                    if (info.enable_limit) {
                        settings.mNormalHalfConeAngle = info.cone_angle;
                        settings.mPlaneHalfConeAngle = info.cone_angle;
                        settings.mTwistMinAngle = info.lower_limit;
                        settings.mTwistMaxAngle = info.upper_limit;
                    } else {
                        settings.mNormalHalfConeAngle = JPH::JPH_PI;
                        settings.mPlaneHalfConeAngle = JPH::JPH_PI;
                        settings.mTwistMinAngle = -JPH::JPH_PI;
                        settings.mTwistMaxAngle = JPH::JPH_PI;
                    }
                    return settings.Create(body_a, body_b);
                }
                default:
                    return nullptr;
            }
        }

        void ApplyMotorConfiguration(const ConstraintCreateInfo& info, JPH::TwoBodyConstraint* constraint) {
            if (constraint == nullptr) {
                return;
            }
            const JPH::EMotorState state = info.enable_motor ? JPH::EMotorState::Velocity : JPH::EMotorState::Off;
            switch (info.type) {
                case ConstraintType::Hinge: {
                    auto* hinge = static_cast<JPH::HingeConstraint*>(constraint);
                    hinge->GetMotorSettings().SetTorqueLimit(info.motor_max_force > 0.0f ? info.motor_max_force : FLT_MAX);
                    hinge->SetTargetAngularVelocity(info.motor_velocity);
                    hinge->SetMotorState(state);
                    break;
                }
                case ConstraintType::Slider: {
                    auto* slider = static_cast<JPH::SliderConstraint*>(constraint);
                    slider->GetMotorSettings().SetForceLimit(info.motor_max_force > 0.0f ? info.motor_max_force : FLT_MAX);
                    slider->SetTargetVelocity(info.motor_velocity);
                    slider->SetMotorState(state);
                    break;
                }
                case ConstraintType::SwingTwist: {
                    auto* swing_twist = static_cast<JPH::SwingTwistConstraint*>(constraint);
                    swing_twist->GetTwistMotorSettings().SetTorqueLimit(info.motor_max_force > 0.0f ? info.motor_max_force : FLT_MAX);
                    swing_twist->SetTargetAngularVelocityCS(JPH::Vec3(info.motor_velocity, 0.0f, 0.0f));
                    swing_twist->SetTwistMotorState(state);
                    swing_twist->SetSwingMotorState(JPH::EMotorState::Off);
                    break;
                }
                default:
                    break;
            }
        }

        Float ConstraintImpulse(const JPH::Constraint& constraint) {
            switch (constraint.GetSubType()) {
                case JPH::EConstraintSubType::Fixed: {
                    const auto& fixed = static_cast<const JPH::FixedConstraint&>(constraint);
                    return std::max(fixed.GetTotalLambdaPosition().Length(), fixed.GetTotalLambdaRotation().Length());
                }
                case JPH::EConstraintSubType::Point: {
                    const auto& point = static_cast<const JPH::PointConstraint&>(constraint);
                    return point.GetTotalLambdaPosition().Length();
                }
                case JPH::EConstraintSubType::Distance: {
                    const auto& distance = static_cast<const JPH::DistanceConstraint&>(constraint);
                    return std::fabs(distance.GetTotalLambdaPosition());
                }
                case JPH::EConstraintSubType::Hinge: {
                    const auto& hinge = static_cast<const JPH::HingeConstraint&>(constraint);
                    const auto rotation = hinge.GetTotalLambdaRotation();
                    const Float rotation_impulse = std::sqrt(rotation[0] * rotation[0] + rotation[1] * rotation[1]);
                    return std::max(hinge.GetTotalLambdaPosition().Length(), rotation_impulse);
                }
                case JPH::EConstraintSubType::Slider: {
                    const auto& slider = static_cast<const JPH::SliderConstraint&>(constraint);
                    const auto position = slider.GetTotalLambdaPosition();
                    const Float position_impulse = std::sqrt(position[0] * position[0] + position[1] * position[1]);
                    return std::max(position_impulse, slider.GetTotalLambdaRotation().Length());
                }
                case JPH::EConstraintSubType::SwingTwist: {
                    const auto& swing_twist = static_cast<const JPH::SwingTwistConstraint&>(constraint);
                    const Float rotation_impulse = std::sqrt(
                        swing_twist.GetTotalLambdaTwist() * swing_twist.GetTotalLambdaTwist()
                        + swing_twist.GetTotalLambdaSwingY() * swing_twist.GetTotalLambdaSwingY()
                        + swing_twist.GetTotalLambdaSwingZ() * swing_twist.GetTotalLambdaSwingZ());
                    return std::max(swing_twist.GetTotalLambdaPosition().Length(), rotation_impulse);
                }
                default:
                    return 0.0f;
            }
        }

        Bool HasCollisionDisablingConstraint(const PhysicsWorld::Impl& impl, const UInt64 body_a, const UInt64 body_b) {
            for (const auto& [_, record] : impl.constraints) {
                if (!record.disables_collision) {
                    continue;
                }
                if ((record.body_a == body_a && record.body_b == body_b)
                    || (record.body_a == body_b && record.body_b == body_a)) {
                    return true;
                }
            }
            return false;
        }

        void EraseConstraintRecord(PhysicsWorld::Impl& impl, const UInt64 handle, const Bool mark_broken) {
            const auto it = impl.constraints.find(handle);
            if (it == impl.constraints.end()) {
                return;
            }
            const ConstraintRecord record = it->second;
            if (record.constraint) {
                impl.system.RemoveConstraint(record.constraint.GetPtr());
            }
            impl.constraints.erase(it);
            if (record.disables_collision) {
                if (!HasCollisionDisablingConstraint(impl, record.body_a, record.body_b)) {
                    impl.ignored_pairs.erase(jolt_util::MakePairKey(record.body_a, record.body_b));
                }
            }
            if (mark_broken) {
                impl.broken_constraints.push_back(handle);
            }
        }

    } // namespace

    namespace physics_internal {

        void DestroyConstraintsForBody(PhysicsWorld::Impl& impl, const UInt64 body_handle) {
            DynamicArray<UInt64> handles{};
            for (const auto& [handle, record] : impl.constraints) {
                if (record.body_a == body_handle || record.body_b == body_handle) {
                    handles.push_back(handle);
                }
            }
            for (const UInt64 handle : handles) {
                EraseConstraintRecord(impl, handle, false);
            }
        }

        void DestroyAllConstraints(PhysicsWorld::Impl& impl) {
            DynamicArray<UInt64> handles{};
            handles.reserve(impl.constraints.size());
            for (const auto& [handle, record] : impl.constraints) {
                (void)record;
                handles.push_back(handle);
            }
            for (const UInt64 handle : handles) {
                EraseConstraintRecord(impl, handle, false);
            }
        }

        void CheckBrokenConstraints(PhysicsWorld::Impl& impl) {
            DynamicArray<UInt64> broken{};
            for (const auto& [handle, record] : impl.constraints) {
                if (record.break_impulse <= 0.0f || !record.constraint) {
                    continue;
                }
                if (ConstraintImpulse(*record.constraint) > record.break_impulse) {
                    broken.push_back(handle);
                }
            }
            for (const UInt64 handle : broken) {
                EraseConstraintRecord(impl, handle, true);
            }
        }

    } // namespace physics_internal

    UInt64 PhysicsWorld::createConstraint(const ConstraintCreateInfo& info) {
        if (!m_impl || info.body_a == 0 || info.body_b == 0 || info.body_a == info.body_b) {
            return 0;
        }
        Impl& impl = *m_impl;
        LogicalBody* body_a = physics_internal::FindBody(impl, info.body_a);
        LogicalBody* body_b = physics_internal::FindBody(impl, info.body_b);
        if (!body_a || !body_b) {
            return 0;
        }

        JPH::RVec3 position_a;
        JPH::RVec3 position_b;
        JPH::Quat rotation_a;
        JPH::Quat rotation_b;
        if (!ReadBodyTransform(impl, *body_a, position_a, rotation_a) || !ReadBodyTransform(impl, *body_b, position_b, rotation_b)) {
            return 0;
        }

        const JPH::RVec3 point_a = position_a + rotation_a * jolt_util::ToVec3(info.anchor_a);
        const JPH::RVec3 point_b = position_b + rotation_b * jolt_util::ToVec3(info.anchor_b);
        const JPH::Vec3 axis_a = NormalizedAxis(rotation_a, info.axis_a, JPH::Vec3::sAxisX());
        const JPH::Vec3 axis_b = NormalizedAxis(rotation_b, info.axis_b, JPH::Vec3::sAxisX());
        const JPH::Vec3 normal_a = OrthogonalAxis(axis_a, rotation_a * jolt_util::ToVec3(info.normal_a));
        const JPH::Vec3 normal_b = OrthogonalAxis(axis_b, rotation_b * jolt_util::ToVec3(info.normal_b));

        JPH::Ref<JPH::Constraint> constraint;
        {
            JPH::BodyLockWrite lock_a(impl.system.GetBodyLockInterface(), body_a->body_id);
            JPH::BodyLockWrite lock_b(impl.system.GetBodyLockInterface(), body_b->body_id);
            if (!lock_a.Succeeded() || !lock_b.Succeeded()) {
                return 0;
            }
            JPH::TwoBodyConstraint* raw = CreateConstraintInstance(
                info, point_a, point_b, axis_a, axis_b, normal_a, normal_b, lock_a.GetBody(), lock_b.GetBody());
            if (raw == nullptr) {
                return 0;
            }
            ApplyMotorConfiguration(info, raw);
            constraint = JPH::Ref<JPH::Constraint>(raw);
        }

        impl.system.AddConstraint(constraint.GetPtr());

        const UInt64 handle = impl.next_constraint_handle++;
        ConstraintRecord record;
        record.handle = handle;
        record.body_a = info.body_a;
        record.body_b = info.body_b;
        record.constraint = constraint;
        record.break_impulse = info.break_impulse;
        record.disables_collision = !info.collide_bodies;
        impl.constraints.emplace(handle, std::move(record));
        if (!info.collide_bodies) {
            impl.ignored_pairs.insert(jolt_util::MakePairKey(info.body_a, info.body_b));
        }
        return handle;
    }

    void PhysicsWorld::destroyConstraint(const UInt64 constraint) {
        if (!m_impl) {
            return;
        }
        EraseConstraintRecord(*m_impl, constraint, false);
    }

    void PhysicsWorld::setConstraintMotor(const UInt64 constraint, const Bool enabled, const Float target_velocity, const Float max_force) {
        if (!m_impl) {
            return;
        }
        const auto it = m_impl->constraints.find(constraint);
        if (it == m_impl->constraints.end() || !it->second.constraint) {
            return;
        }
        const JPH::EMotorState state = enabled ? JPH::EMotorState::Velocity : JPH::EMotorState::Off;
        JPH::Constraint& raw = *it->second.constraint.GetPtr();
        switch (raw.GetSubType()) {
            case JPH::EConstraintSubType::Hinge: {
                auto& hinge = static_cast<JPH::HingeConstraint&>(raw);
                hinge.GetMotorSettings().SetTorqueLimit(max_force > 0.0f ? max_force : FLT_MAX);
                hinge.SetTargetAngularVelocity(target_velocity);
                hinge.SetMotorState(state);
                break;
            }
            case JPH::EConstraintSubType::Slider: {
                auto& slider = static_cast<JPH::SliderConstraint&>(raw);
                slider.GetMotorSettings().SetForceLimit(max_force > 0.0f ? max_force : FLT_MAX);
                slider.SetTargetVelocity(target_velocity);
                slider.SetMotorState(state);
                break;
            }
            case JPH::EConstraintSubType::SwingTwist: {
                auto& swing_twist = static_cast<JPH::SwingTwistConstraint&>(raw);
                swing_twist.GetTwistMotorSettings().SetTorqueLimit(max_force > 0.0f ? max_force : FLT_MAX);
                swing_twist.SetTargetAngularVelocityCS(JPH::Vec3(target_velocity, 0.0f, 0.0f));
                swing_twist.SetTwistMotorState(state);
                break;
            }
            default:
                break;
        }
    }

    void PhysicsWorld::takeBrokenConstraints(DynamicArray<UInt64>& out_constraints) {
        out_constraints.clear();
        if (!m_impl || m_impl->broken_constraints.empty()) {
            return;
        }
        out_constraints.swap(m_impl->broken_constraints);
    }

} // dodoe
