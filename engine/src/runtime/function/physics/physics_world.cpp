// do@Redlive

#include "physics_world_impl.h"

#include "physics_jolt_context.h"

#include <Jolt/Jolt.h>

#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Body/BodyInterface.h>
#include <Jolt/Physics/Body/BodyManager.h>
#include <Jolt/Physics/Collision/CollisionGroup.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>

#include <cmath>

namespace dodoe {

    namespace {

        Float CombineModeValues(const Float a, const Float b, const CombineMode mode) {
            switch (mode) {
                case CombineMode::Average: return (a + b) * 0.5f;
                case CombineMode::Minimum: return std::min(a, b);
                case CombineMode::Maximum: return std::max(a, b);
                case CombineMode::Multiply: return a * b;
                case CombineMode::GeometricMean:
                default: return std::sqrt(a * b);
            }
        }

        Float CombineFrictionCallback(const JPH::Body& body1, const JPH::SubShapeID& sub_shape1,
                                      const JPH::Body& body2, const JPH::SubShapeID& sub_shape2) {
            const PhysicsMaterialImpl* material1 = jolt_util::GetShapeMaterialImpl(body1.GetShape(), sub_shape1);
            const PhysicsMaterialImpl* material2 = jolt_util::GetShapeMaterialImpl(body2.GetShape(), sub_shape2);
            const Float friction1 = material1 ? material1->friction() : body1.GetFriction();
            const Float friction2 = material2 ? material2->friction() : body2.GetFriction();
            CombineMode mode = CombineMode::GeometricMean;
            if (material1 && material1->frictionCombine() != CombineMode::GeometricMean) {
                mode = material1->frictionCombine();
            } else if (material2 && material2->frictionCombine() != CombineMode::GeometricMean) {
                mode = material2->frictionCombine();
            }
            return CombineModeValues(friction1, friction2, mode);
        }

        Float CombineRestitutionCallback(const JPH::Body& body1, const JPH::SubShapeID& sub_shape1,
                                         const JPH::Body& body2, const JPH::SubShapeID& sub_shape2) {
            const PhysicsMaterialImpl* material1 = jolt_util::GetShapeMaterialImpl(body1.GetShape(), sub_shape1);
            const PhysicsMaterialImpl* material2 = jolt_util::GetShapeMaterialImpl(body2.GetShape(), sub_shape2);
            const Float restitution1 = material1 ? material1->restitution() : body1.GetRestitution();
            const Float restitution2 = material2 ? material2->restitution() : body2.GetRestitution();
            CombineMode mode = CombineMode::Maximum;
            if (material1) {
                mode = material1->restitutionCombine();
            } else if (material2) {
                mode = material2->restitutionCombine();
            }
            return CombineModeValues(restitution1, restitution2, mode);
        }

    } // namespace

    namespace physics_internal {

        LogicalBody* FindBody(PhysicsWorld::Impl& impl, const UInt64 body_handle) {
            const auto it = impl.bodies.find(body_handle);
            return it == impl.bodies.end() ? nullptr : &it->second;
        }

        const LogicalBody* FindBody(const PhysicsWorld::Impl& impl, const UInt64 body_handle) {
            const auto it = impl.bodies.find(body_handle);
            return it == impl.bodies.end() ? nullptr : &it->second;
        }

        void RegisterJoltBody(PhysicsWorld::Impl& impl, const JPH::BodyID& body_id, const UInt64 body_handle) {
            impl.jolt_to_body[body_id.GetIndexAndSequenceNumber()] = body_handle;
        }

        void UnregisterJoltBody(PhysicsWorld::Impl& impl, const JPH::BodyID& body_id) {
            impl.jolt_to_body.erase(body_id.GetIndexAndSequenceNumber());
        }

        UInt64 JoltBodyToLogicalHandle(const PhysicsWorld::Impl& impl, const UInt64 jolt_body_id) {
            const auto it = impl.jolt_to_body.find(jolt_body_id);
            return it == impl.jolt_to_body.end() ? 0 : it->second;
        }

        void CacheBodyTransform(PhysicsWorld::Impl& impl, LogicalBody& body) {
            if (!body.has_body) {
                return;
            }
            JPH::RVec3 position;
            JPH::Quat rotation;
            impl.system.GetBodyInterface().GetPositionAndRotation(body.body_id, position, rotation);
            body.position = jolt_util::ToVector3(position);
            body.rotation = jolt_util::FromQuat(rotation);
        }

        void ApplyBodyMassAndDofs(JPH::Body& jolt_body, const LogicalBody& body) {
            JPH::MotionProperties* motion_properties = jolt_body.GetMotionPropertiesUnchecked();
            if (!motion_properties) {
                return;
            }
            JPH::MassProperties mass_properties = jolt_body.GetShape()->GetMassProperties();
            if (body.mass_override > 0.0f) {
                mass_properties.ScaleToMass(body.mass_override);
            }
            motion_properties->SetMassProperties(jolt_util::MakeAllowedDofs(body.lock_flags), mass_properties);
        }

        Bool CreateJoltBody(PhysicsWorld::Impl& impl, LogicalBody& body) {
            if (body.has_body) {
                return true;
            }
            if (body.shapes.empty()) {
                return false;
            }
            JPH::ShapeRefC compound = PhysicsShapeBuilder::BuildCompound(body.shapes);
            if (!compound) {
                return false;
            }

            const PhysicsShapeRecord& primary = body.shapes.front();
            JPH::BodyCreationSettings settings(
                compound.GetPtr(),
                jolt_util::ToVec3(body.position),
                jolt_util::ToQuat(body.rotation),
                jolt_util::ToJoltMotionType(body.type),
                jolt_util::kDefaultObjectLayer);
            settings.mUserData = body.user_data;
            settings.mGravityFactor = body.gravity_scale;
            settings.mLinearDamping = body.linear_damping;
            settings.mAngularDamping = body.angular_damping + primary.rolling_friction;
            settings.mFriction = primary.friction;
            settings.mRestitution = primary.restitution;
            settings.mMotionQuality = body.is_bullet ? JPH::EMotionQuality::LinearCast : JPH::EMotionQuality::Discrete;
            settings.mAllowDynamicOrKinematic = true;
            settings.mAllowSleeping = true;
            settings.mAllowedDOFs = jolt_util::MakeAllowedDofs(body.lock_flags);
            if (body.mass_override > 0.0f) {
                settings.mOverrideMassProperties = JPH::EOverrideMassProperties::CalculateInertia;
                settings.mMassPropertiesOverride.mMass = body.mass_override;
            }
            settings.mCollisionGroup = JPH::CollisionGroup(body.group_filter.GetPtr(), 0, 0);

            JPH::BodyInterface& body_interface = impl.system.GetBodyInterface();
            JPH::Body* jolt_body = body_interface.CreateBody(settings);
            if (jolt_body == nullptr) {
                DO_ERROR("Failed to create Jolt body for logical handle {}", body.handle);
                return false;
            }

            body.body_id = jolt_body->GetID();
            body.has_body = true;
            RegisterJoltBody(impl, body.body_id, body.handle);
            if (body.enabled) {
                body_interface.AddBody(body.body_id, JPH::EActivation::Activate);
            }
            return true;
        }

        void DestroyJoltBody(PhysicsWorld::Impl& impl, LogicalBody& body) {
            if (!body.has_body) {
                return;
            }
            CacheBodyTransform(impl, body);
            JPH::BodyInterface& body_interface = impl.system.GetBodyInterface();
            if (body_interface.IsAdded(body.body_id)) {
                body_interface.RemoveBody(body.body_id);
            }
            UnregisterJoltBody(impl, body.body_id);
            body_interface.DestroyBody(body.body_id);
            body.body_id = JPH::BodyID();
            body.has_body = false;
        }

    } // namespace physics_internal

    PhysicsWorld::Impl::Impl(const PhysicsWorldCreateInfo& info)
        : allocator(16 * 1024 * 1024),
          job_system(2048, 8, info.worker_threads > 0 ? info.worker_threads : -1) {
        fixed_dt = info.fixed_dt;
        max_sub_steps = info.max_sub_steps;
        sub_step_count = info.sub_step_count > 0 ? info.sub_step_count : 1;
    }

    PhysicsWorld::~PhysicsWorld() {
        shutdown();
    }

#ifdef DODOE_PERF_ENABLED
    PhysicsWorld::MemoryStats PhysicsWorld::QueryMemoryStats() {
        MemoryStats stats;
        stats.world_count = physics_perf::s_physics_world_count.load(std::memory_order_relaxed);
        stats.temp_allocator_bytes = physics_perf::s_physics_temp_allocator_bytes.load(std::memory_order_relaxed);
        stats.peak_temp_allocator_bytes = physics_perf::s_physics_temp_allocator_peak.load(std::memory_order_relaxed);
        stats.body_count = physics_perf::s_physics_body_count.load(std::memory_order_relaxed);
        stats.peak_body_count = physics_perf::s_physics_body_peak.load(std::memory_order_relaxed);
        stats.shape_count = physics_perf::s_physics_shape_count.load(std::memory_order_relaxed);
        stats.peak_shape_count = physics_perf::s_physics_shape_peak.load(std::memory_order_relaxed);
        return stats;
    }
#endif

    Bool PhysicsWorld::initialize(const PhysicsWorldCreateInfo& create_info) {
        DO_PROFILE_SCOPE_CATEGORY("PhysicsWorld::initialize", "startup");
        JoltContext::Acquire();
        m_impl = create_own_ptr<Impl>(create_info);
        m_impl->system.Init(65536, 0, 65536, 10240,
                            m_impl->broad_phase, m_impl->object_vs_broad_phase, m_impl->object_layer_pair);
        m_impl->system.SetGravity(jolt_util::ToVec3(create_info.gravity));
        m_impl->system.SetContactListener(&m_impl->contact_listener);
        m_impl->system.SetCombineFriction(&CombineFrictionCallback);
        m_impl->system.SetCombineRestitution(&CombineRestitutionCallback);
        JPH::PhysicsSettings physics_settings = m_impl->system.GetPhysicsSettings();
        physics_settings.mMinVelocityForRestitution = 0.0001f;
        m_impl->system.SetPhysicsSettings(physics_settings);
        m_impl->contact_listener.setHitSpeedThreshold(create_info.hit_event_speed_threshold);
        {
            JPH::BoxShapeSettings box_settings(JPH::Vec3(0.5f, 0.5f, 0.5f));
            JPH::ShapeSettings::ShapeResult box_result = box_settings.Create();
            if (box_result.IsValid()) {
                m_impl->unit_box_shape = box_result.Get();
            }
            JPH::SphereShapeSettings sphere_settings(0.5f);
            JPH::ShapeSettings::ShapeResult sphere_result = sphere_settings.Create();
            if (sphere_result.IsValid()) {
                m_impl->unit_sphere_shape = sphere_result.Get();
            }
        }
        m_impl->debugger = PhysicsDebugger::Create({});
        m_impl->debug_renderer = create_scope<JoltDebugRendererImpl>(m_impl->debugger.get());
#ifdef DODOE_PERF_ENABLED
        physics_perf::s_physics_world_count.fetch_add(1, std::memory_order_relaxed);
        const UInt64 temp_bytes = physics_perf::s_physics_temp_allocator_bytes.fetch_add(16ull * 1024ull * 1024ull, std::memory_order_relaxed)
            + (16ull * 1024ull * 1024ull);
        physics_perf::RecordPeak(physics_perf::s_physics_temp_allocator_peak, temp_bytes);
#endif
        return true;
    }

    void PhysicsWorld::shutdown() {
        DO_PROFILE_SCOPE_CATEGORY("PhysicsWorld::shutdown", "shutdown");
        if (!m_impl) {
            return;
        }
#ifdef DODOE_PERF_ENABLED
        const Size_t body_count = m_impl->bodies.size();
        Size_t shape_count = 0;
        for (const auto& [handle, body] : m_impl->bodies) {
            (void)handle;
            shape_count += body.shapes.size();
        }
#endif
        physics_internal::DestroyAllConstraints(*m_impl);
        JPH::BodyInterface& body_interface = m_impl->system.GetBodyInterface();
        for (auto& [handle, body] : m_impl->bodies) {
            (void)handle;
            if (!body.has_body) {
                continue;
            }
            if (body_interface.IsAdded(body.body_id)) {
                body_interface.RemoveBody(body.body_id);
            }
            body_interface.DestroyBody(body.body_id);
        }
        m_impl->bodies.clear();
        m_impl->shape_to_body.clear();
        m_impl->jolt_to_body.clear();
        m_impl->ignored_pairs.clear();
        m_impl->constraints.clear();
        m_impl->broken_constraints.clear();
        m_impl->debug_renderer.reset();
        PhysicsDebugger::Destroy(m_impl->debugger);
        m_impl.reset();
        JoltContext::Release();
#ifdef DODOE_PERF_ENABLED
        if (body_count > 0) {
            physics_perf::s_physics_body_count.fetch_sub(body_count, std::memory_order_relaxed);
        }
        if (shape_count > 0) {
            physics_perf::s_physics_shape_count.fetch_sub(shape_count, std::memory_order_relaxed);
        }
        physics_perf::s_physics_world_count.fetch_sub(1, std::memory_order_relaxed);
        physics_perf::s_physics_temp_allocator_bytes.fetch_sub(16ull * 1024ull * 1024ull, std::memory_order_relaxed);
#endif
    }

    void PhysicsWorld::simulate(const Float dt) {
        DO_PROFILE_SCOPE_CATEGORY("PhysicsWorld::step", "physics");
        if (!m_impl) {
            return;
        }
        Impl& impl = *m_impl;
        impl.system.Update(dt, impl.sub_step_count, &impl.allocator, &impl.job_system);
        physics_internal::CheckBrokenConstraints(impl);
        impl.last_step_count = 1;
        if (impl.debug_enabled && impl.debug_renderer && impl.debugger) {
            JPH::BodyManager::DrawSettings settings;
            settings.mDrawShape = true;
            settings.mDrawShapeWireframe = false;
            settings.mDrawShapeColor = JPH::BodyManager::EShapeColor::MotionTypeColor;
            impl.system.DrawBodies(settings, impl.debug_renderer.get());
            impl.debugger->flush();
        }
    }

    void PhysicsWorld::step(const Float dt) {
        if (!m_impl) {
            return;
        }
        Impl& impl = *m_impl;
        impl.accumulator += dt;
        impl.last_step_count = 0;
        const Int max_steps = impl.max_sub_steps > 0 ? impl.max_sub_steps : 1;
        while (impl.accumulator >= impl.fixed_dt && impl.last_step_count < max_steps) {
            impl.system.Update(impl.fixed_dt, impl.sub_step_count, &impl.allocator, &impl.job_system);
            physics_internal::CheckBrokenConstraints(impl);
            impl.accumulator -= impl.fixed_dt;
            ++impl.last_step_count;
        }
        if (impl.last_step_count == max_steps && impl.accumulator >= impl.fixed_dt) {
            impl.accumulator = std::fmod(impl.accumulator, impl.fixed_dt);
        }
        if (impl.debug_enabled && impl.debug_renderer && impl.debugger) {
            JPH::BodyManager::DrawSettings settings;
            settings.mDrawShape = true;
            settings.mDrawShapeWireframe = false;
            settings.mDrawShapeColor = JPH::BodyManager::EShapeColor::MotionTypeColor;
            impl.system.DrawBodies(settings, impl.debug_renderer.get());
            impl.debugger->flush();
        }
    }

    void PhysicsWorld::resetAccumulator() {
        if (!m_impl) {
            return;
        }
        m_impl->accumulator = 0.0f;
        m_impl->last_step_count = 0;
    }

    void PhysicsWorld::takeContactEvents(DynamicArray<ContactEvent>& out_events) {
        DO_PROFILE_SCOPE_CATEGORY("PhysicsWorld::takeContactEvents", "physics");
        out_events.clear();
        if (!m_impl) {
            return;
        }
        DynamicArray<RawContactEvent> raw_events{};
        m_impl->contact_listener.takeEvents(raw_events);
        out_events.reserve(raw_events.size());
        for (const RawContactEvent& raw : raw_events) {
            const UInt64 body_a = physics_internal::JoltBodyToLogicalHandle(*m_impl, raw.body_a);
            const UInt64 body_b = physics_internal::JoltBodyToLogicalHandle(*m_impl, raw.body_b);
            if (body_a == 0 || body_b == 0) {
                continue;
            }
            ContactEvent event;
            event.body_a = body_a;
            event.body_b = body_b;
            event.point = raw.point;
            event.normal = raw.normal;
            event.relative_speed = raw.relative_speed;
            event.phase = raw.phase;
            out_events.push_back(event);
        }
    }

    void PhysicsWorld::setGravity(const Vector3f& gravity) {
        if (!m_impl) {
            return;
        }
        m_impl->system.SetGravity(jolt_util::ToVec3(gravity));
    }

    Vector3f PhysicsWorld::getGravity() const {
        if (!m_impl) {
            return {};
        }
        return jolt_util::ToVector3(m_impl->system.GetGravity());
    }

    void PhysicsWorld::ignoreCollision(const UInt64 body_a, const UInt64 body_b, const Bool ignore) {
        if (!m_impl || body_a == 0 || body_b == 0 || body_a == body_b) {
            return;
        }
        const UInt64 pair_key = jolt_util::MakePairKey(body_a, body_b);
        if (ignore) {
            m_impl->ignored_pairs.insert(pair_key);
        } else {
            m_impl->ignored_pairs.erase(pair_key);
        }
    }

    UInt64 PhysicsWorld::createBody(const BodyCreateInfo& info) {
        DO_PROFILE_SCOPE_CATEGORY("PhysicsWorld::createBody", "physics");
        if (!m_impl) {
            return 0;
        }
        Impl& impl = *m_impl;
        const UInt64 handle = impl.next_body_handle++;
        LogicalBody& body = impl.bodies[handle];
        body.handle = handle;
        body.type = info.type;
        body.enabled = info.enabled;
        body.position = info.position;
        body.rotation = info.rotation;
        body.gravity_scale = info.gravity_scale;
        body.linear_damping = info.linear_damping;
        body.angular_damping = info.angular_damping;
        body.lock_flags = info.motion_lock_flags | (info.lock_rotation ? body_lock::kRotation : 0u);
        body.is_bullet = info.is_bullet;
        body.mass_override = info.mass_override;
        body.user_data = info.user_data;
        body.emit_contact_events = info.emit_contact_events;
        body.group_filter = DODOE_NEW(EntityGroupFilter, AllocCategory::Object, handle, 1u, 0xFFFFFFFFu, &impl.ignored_pairs);
#ifdef DODOE_PERF_ENABLED
        const Size_t body_count = physics_perf::s_physics_body_count.fetch_add(1, std::memory_order_relaxed) + 1;
        physics_perf::RecordPeak(physics_perf::s_physics_body_peak, body_count);
#endif
        return handle;
    }

    void PhysicsWorld::destroyBody(const UInt64 body_handle) {
        DO_PROFILE_SCOPE_CATEGORY("PhysicsWorld::destroyBody", "physics");
        if (!m_impl) {
            return;
        }
        Impl& impl = *m_impl;
        const auto it = impl.bodies.find(body_handle);
        if (it == impl.bodies.end()) {
            return;
        }
        LogicalBody& body = it->second;
        physics_internal::DestroyConstraintsForBody(impl, body_handle);
        const Size_t shape_count = body.shapes.size();
        for (const PhysicsShapeRecord& shape : body.shapes) {
            impl.shape_to_body.erase(shape.handle);
        }
        physics_internal::DestroyJoltBody(impl, body);
        impl.bodies.erase(it);
#ifdef DODOE_PERF_ENABLED
        if (shape_count > 0) {
            physics_perf::s_physics_shape_count.fetch_sub(shape_count, std::memory_order_relaxed);
        }
        physics_perf::s_physics_body_count.fetch_sub(1, std::memory_order_relaxed);
#endif
    }

} // dodoe
