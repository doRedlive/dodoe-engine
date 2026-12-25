// do@Redlive

#include "physics_world_impl.h"

#include <Jolt/Jolt.h>

#include <Jolt/Physics/Body/BodyInterface.h>
#include <Jolt/Physics/Body/BodyLock.h>

namespace dodoe {

    namespace physics_internal {

        Bool RebuildBodyShape(PhysicsWorld::Impl& impl, LogicalBody& body) {
            if (body.shapes.empty()) {
                DestroyJoltBody(impl, body);
                return true;
            }

            const PhysicsShapeRecord& primary = body.shapes.front();
            body.filter_layer = primary.layer;
            body.filter_mask = primary.mask;
            body.rolling_friction = primary.rolling_friction;
            if (body.group_filter) {
                static_cast<EntityGroupFilter*>(body.group_filter.GetPtr())->updateFilter(primary.layer, primary.mask);
            }

            JPH::ShapeRefC compound = PhysicsShapeBuilder::BuildCompound(body.shapes);
            if (!compound) {
                return false;
            }

            if (!body.has_body) {
                return CreateJoltBody(impl, body);
            }

            JPH::BodyInterface& body_interface = impl.system.GetBodyInterface();
            body_interface.SetShape(
                body.body_id,
                compound.GetPtr(),
                true,
                body.enabled ? JPH::EActivation::Activate : JPH::EActivation::DontActivate);
            {
                JPH::BodyLockWrite lock(impl.system.GetBodyLockInterface(), body.body_id);
                if (lock.Succeeded()) {
                    JPH::Body& jolt_body = lock.GetBody();
                    ApplyBodyMassAndDofs(jolt_body, body);
                    jolt_body.SetFriction(primary.friction);
                    jolt_body.SetRestitution(primary.restitution);
                    if (JPH::MotionProperties* motion_properties = jolt_body.GetMotionPropertiesUnchecked()) {
                        motion_properties->SetAngularDamping(body.angular_damping + body.rolling_friction);
                    }
                }
            }
            return true;
        }

    } // namespace physics_internal

    namespace {

        PhysicsShapeRecord* FindShapeRecord(LogicalBody& body, const UInt64 shape_handle) {
            for (PhysicsShapeRecord& record : body.shapes) {
                if (record.handle == shape_handle) {
                    return &record;
                }
            }
            return nullptr;
        }

        UInt64 RegisterShapeRecord(PhysicsWorld::Impl& impl, LogicalBody& body, PhysicsShapeRecord&& record) {
            record.handle = impl.next_shape_handle++;
            const UInt64 handle = record.handle;
            body.shapes.push_back(std::move(record));
            impl.shape_to_body.emplace(handle, body.handle);
            if (!physics_internal::RebuildBodyShape(impl, body)) {
                body.shapes.pop_back();
                impl.shape_to_body.erase(handle);
                return 0;
            }
#ifdef DODOE_PERF_ENABLED
            const Size_t shape_count = physics_perf::s_physics_shape_count.fetch_add(1, std::memory_order_relaxed) + 1;
            physics_perf::RecordPeak(physics_perf::s_physics_shape_peak, shape_count);
#endif
            return handle;
        }

        Bool UpdateShapeRecord(PhysicsWorld::Impl& impl, LogicalBody& body, const UInt64 shape_handle,
                               PhysicsShapeRecord&& updated) {
            PhysicsShapeRecord* record = FindShapeRecord(body, shape_handle);
            if (!record) {
                return false;
            }
            PhysicsShapeRecord previous = *record;
            const UInt64 handle = record->handle;
            updated.handle = handle;
            *record = std::move(updated);
            if (!physics_internal::RebuildBodyShape(impl, body)) {
                *record = std::move(previous);
                return false;
            }
            return true;
        }

        UInt64 ResolveEntityKey(const ShapeCreateInfo& info, const LogicalBody& body) {
            return info.user_data != 0 ? info.user_data : body.user_data;
        }

        PhysicsShapeRecord MakeShapeRecord(const ShapeCreateInfo& info, const UInt64 entity_key, JPH::ShapeRefC shape) {
            PhysicsShapeRecord record;
            record.shape = std::move(shape);
            record.offset = info.offset;
            record.rotation_euler = info.rotation;
            record.rotation = Quaternion(info.rotation);
            record.is_sensor = info.is_sensor;
            record.layer = info.layer;
            record.mask = info.mask;
            record.density = info.density;
            record.friction = info.friction;
            record.restitution = info.restitution;
            record.rolling_friction = info.rolling_friction;
            record.user_data = entity_key;
            return record;
        }

    } // namespace

    UInt64 PhysicsWorld::createBoxShape(const UInt64 body_handle, const BoxShapeCreateInfo& info) {
        if (!m_impl) return 0;
        LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body) {
            return 0;
        }
        const UInt64 entity_key = ResolveEntityKey(info, *body);
        JPH::ShapeRefC shape = PhysicsShapeBuilder::CreateBox(info, entity_key);
        if (!shape) {
            return 0;
        }
        return RegisterShapeRecord(*m_impl, *body, MakeShapeRecord(info, entity_key, std::move(shape)));
    }

    Bool PhysicsWorld::addBoxCompoundShape(const UInt64 body_handle, const DynamicArray<BoxShapeCreateInfo>& infos) {
        if (!m_impl || infos.empty()) {
            return false;
        }
        LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body) {
            return false;
        }

        const Size_t previous_size = body->shapes.size();
        body->shapes.reserve(previous_size + infos.size());
        for (const BoxShapeCreateInfo& info : infos) {
            const UInt64 entity_key = ResolveEntityKey(info, *body);
            JPH::ShapeRefC shape = PhysicsShapeBuilder::CreateBox(info, entity_key);
            if (!shape) {
                continue;
            }
            PhysicsShapeRecord record = MakeShapeRecord(info, entity_key, std::move(shape));
            record.handle = m_impl->next_shape_handle++;
            const UInt64 handle = record.handle;
            body->shapes.push_back(std::move(record));
            m_impl->shape_to_body.emplace(handle, body->handle);
#ifdef DODOE_PERF_ENABLED
            const Size_t shape_count = physics_perf::s_physics_shape_count.fetch_add(1, std::memory_order_relaxed) + 1;
            physics_perf::RecordPeak(physics_perf::s_physics_shape_peak, shape_count);
#endif
        }
        if (body->shapes.size() == previous_size) {
            return false;
        }
        if (!physics_internal::RebuildBodyShape(*m_impl, *body)) {
            while (body->shapes.size() > previous_size) {
                m_impl->shape_to_body.erase(body->shapes.back().handle);
                body->shapes.pop_back();
#ifdef DODOE_PERF_ENABLED
                physics_perf::s_physics_shape_count.fetch_sub(1, std::memory_order_relaxed);
#endif
            }
            return false;
        }
        return true;
    }

    UInt64 PhysicsWorld::createSphereShape(const UInt64 body_handle, const SphereShapeCreateInfo& info) {
        if (!m_impl) return 0;
        LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body) {
            return 0;
        }
        const UInt64 entity_key = ResolveEntityKey(info, *body);
        JPH::ShapeRefC shape = PhysicsShapeBuilder::CreateSphere(info, entity_key);
        if (!shape) {
            return 0;
        }
        return RegisterShapeRecord(*m_impl, *body, MakeShapeRecord(info, entity_key, std::move(shape)));
    }

    UInt64 PhysicsWorld::createCapsuleShape(const UInt64 body_handle, const CapsuleShapeCreateInfo& info) {
        if (!m_impl) return 0;
        LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body) {
            return 0;
        }
        const UInt64 entity_key = ResolveEntityKey(info, *body);
        JPH::ShapeRefC shape = PhysicsShapeBuilder::CreateCapsule(info, entity_key);
        if (!shape) {
            return 0;
        }
        return RegisterShapeRecord(*m_impl, *body, MakeShapeRecord(info, entity_key, std::move(shape)));
    }

    UInt64 PhysicsWorld::createCylinderShape(const UInt64 body_handle, const CylinderShapeCreateInfo& info) {
        if (!m_impl) return 0;
        LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body) {
            return 0;
        }
        const UInt64 entity_key = ResolveEntityKey(info, *body);
        JPH::ShapeRefC shape = PhysicsShapeBuilder::CreateCylinder(info, entity_key);
        if (!shape) {
            return 0;
        }
        return RegisterShapeRecord(*m_impl, *body, MakeShapeRecord(info, entity_key, std::move(shape)));
    }

    UInt64 PhysicsWorld::createConvexHullShape(const UInt64 body_handle, const ConvexHullShapeCreateInfo& info) {
        if (!m_impl) return 0;
        LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body) {
            return 0;
        }
        const UInt64 entity_key = ResolveEntityKey(info, *body);
        JPH::ShapeRefC shape = PhysicsShapeBuilder::CreateConvexHull(info, entity_key);
        if (!shape) {
            return 0;
        }
        return RegisterShapeRecord(*m_impl, *body, MakeShapeRecord(info, entity_key, std::move(shape)));
    }

    UInt64 PhysicsWorld::createTriangleMeshShape(const UInt64 body_handle, const TriangleMeshShapeCreateInfo& info) {
        if (!m_impl) return 0;
        LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body) {
            return 0;
        }
        const UInt64 entity_key = ResolveEntityKey(info, *body);
        JPH::ShapeRefC shape = PhysicsShapeBuilder::CreateTriangleMesh(info, entity_key);
        if (!shape) {
            return 0;
        }
        return RegisterShapeRecord(*m_impl, *body, MakeShapeRecord(info, entity_key, std::move(shape)));
    }

    UInt64 PhysicsWorld::createHeightFieldShape(const UInt64 body_handle, const HeightFieldShapeCreateInfo& info) {
        if (!m_impl) return 0;
        LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body) {
            return 0;
        }
        const UInt64 entity_key = ResolveEntityKey(info, *body);
        JPH::ShapeRefC shape = PhysicsShapeBuilder::CreateHeightField(info, entity_key);
        if (!shape) {
            return 0;
        }
        return RegisterShapeRecord(*m_impl, *body, MakeShapeRecord(info, entity_key, std::move(shape)));
    }

    Bool PhysicsWorld::updateBoxShape(const UInt64 body_handle, const UInt64 shape, const BoxShapeCreateInfo& info) {
        if (!m_impl) return false;
        LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body) {
            return false;
        }
        const UInt64 entity_key = ResolveEntityKey(info, *body);
        JPH::ShapeRefC new_shape = PhysicsShapeBuilder::CreateBox(info, entity_key);
        if (!new_shape) {
            return false;
        }
        return UpdateShapeRecord(*m_impl, *body, shape, MakeShapeRecord(info, entity_key, std::move(new_shape)));
    }

    Bool PhysicsWorld::updateSphereShape(const UInt64 body_handle, const UInt64 shape, const SphereShapeCreateInfo& info) {
        if (!m_impl) return false;
        LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body) {
            return false;
        }
        const UInt64 entity_key = ResolveEntityKey(info, *body);
        JPH::ShapeRefC new_shape = PhysicsShapeBuilder::CreateSphere(info, entity_key);
        if (!new_shape) {
            return false;
        }
        return UpdateShapeRecord(*m_impl, *body, shape, MakeShapeRecord(info, entity_key, std::move(new_shape)));
    }

    Bool PhysicsWorld::updateCapsuleShape(const UInt64 body_handle, const UInt64 shape, const CapsuleShapeCreateInfo& info) {
        if (!m_impl) return false;
        LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body) {
            return false;
        }
        const UInt64 entity_key = ResolveEntityKey(info, *body);
        JPH::ShapeRefC new_shape = PhysicsShapeBuilder::CreateCapsule(info, entity_key);
        if (!new_shape) {
            return false;
        }
        return UpdateShapeRecord(*m_impl, *body, shape, MakeShapeRecord(info, entity_key, std::move(new_shape)));
    }

    Bool PhysicsWorld::updateCylinderShape(const UInt64 body_handle, const UInt64 shape, const CylinderShapeCreateInfo& info) {
        if (!m_impl) return false;
        LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body) {
            return false;
        }
        const UInt64 entity_key = ResolveEntityKey(info, *body);
        JPH::ShapeRefC new_shape = PhysicsShapeBuilder::CreateCylinder(info, entity_key);
        if (!new_shape) {
            return false;
        }
        return UpdateShapeRecord(*m_impl, *body, shape, MakeShapeRecord(info, entity_key, std::move(new_shape)));
    }

    Bool PhysicsWorld::updateConvexHullShape(const UInt64 body_handle, const UInt64 shape, const ConvexHullShapeCreateInfo& info) {
        if (!m_impl) return false;
        LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body) {
            return false;
        }
        const UInt64 entity_key = ResolveEntityKey(info, *body);
        JPH::ShapeRefC new_shape = PhysicsShapeBuilder::CreateConvexHull(info, entity_key);
        if (!new_shape) {
            return false;
        }
        return UpdateShapeRecord(*m_impl, *body, shape, MakeShapeRecord(info, entity_key, std::move(new_shape)));
    }

    Bool PhysicsWorld::updateTriangleMeshShape(const UInt64 body_handle, const UInt64 shape, const TriangleMeshShapeCreateInfo& info) {
        if (!m_impl) return false;
        LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body) {
            return false;
        }
        const UInt64 entity_key = ResolveEntityKey(info, *body);
        JPH::ShapeRefC new_shape = PhysicsShapeBuilder::CreateTriangleMesh(info, entity_key);
        if (!new_shape) {
            return false;
        }
        return UpdateShapeRecord(*m_impl, *body, shape, MakeShapeRecord(info, entity_key, std::move(new_shape)));
    }

    Bool PhysicsWorld::updateHeightFieldShape(const UInt64 body_handle, const UInt64 shape, const HeightFieldShapeCreateInfo& info) {
        if (!m_impl) return false;
        LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (!body) {
            return false;
        }
        const UInt64 entity_key = ResolveEntityKey(info, *body);
        JPH::ShapeRefC new_shape = PhysicsShapeBuilder::CreateHeightField(info, entity_key);
        if (!new_shape) {
            return false;
        }
        return UpdateShapeRecord(*m_impl, *body, shape, MakeShapeRecord(info, entity_key, std::move(new_shape)));
    }

    void PhysicsWorld::destroyShape(const UInt64 shape) {
        if (!m_impl) return;
        const auto shape_it = m_impl->shape_to_body.find(shape);
        if (shape_it == m_impl->shape_to_body.end()) {
            return;
        }
        const UInt64 body_handle = shape_it->second;
        m_impl->shape_to_body.erase(shape_it);

        LogicalBody* body = physics_internal::FindBody(*m_impl, body_handle);
        if (body) {
            const auto record_it = std::find_if(
                body->shapes.begin(), body->shapes.end(),
                [shape](const PhysicsShapeRecord& record) { return record.handle == shape; });
            if (record_it != body->shapes.end()) {
                body->shapes.erase(record_it);
                physics_internal::RebuildBodyShape(*m_impl, *body);
            }
        }
#ifdef DODOE_PERF_ENABLED
        physics_perf::s_physics_shape_count.fetch_sub(1, std::memory_order_relaxed);
#endif
    }

} // dodoe
