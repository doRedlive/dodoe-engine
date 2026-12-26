// do@Redlive

#include "physics3d_backend.h"

#include "physics_layer_table.h"
#include "physics_material.h"
#include "runtime/core/context/system_context.h"
#include "runtime/function/render/mesh_draw/mesh.h"
#include "runtime/function/world/scene.h"
#include "runtime/resource/resource_manager.h"
#include "runtime/resource/asset/asset_manager.h"
#include "runtime/resource/asset/types/physics_material_asset.h"

namespace dodoe {

    namespace {

        struct ResolvedPhysicsMaterial {
            Float friction{ 0.5f };
            Float restitution{ 0.0f };
            CombineMode friction_combine{ CombineMode::GeometricMean };
            CombineMode restitution_combine{ CombineMode::Maximum };
            Float restitution_threshold{ 1.0f };
            Float rolling_friction{ 0.0f };
            PPtr<PhysicsMaterial> ref{};
            Bool applied{ false };
        };

        ResolvedPhysicsMaterial ResolvePhysicsMaterial(const PPtr<PhysicsMaterial>& material_ref, const Float default_friction, const Float default_restitution) {
            ResolvedPhysicsMaterial result;
            result.friction = default_friction;
            result.restitution = default_restitution;
            const ObjectID material_id = material_ref.getObjectID();
            if (!material_ref.isAssigned() || !material_id.isValid()) {
                return result;
            }
            const PhysicsMaterial* material = ResourceManager::Self().findLoaded<PhysicsMaterial>(material_id);
            if (!material) {
                AssetManager* asset_manager = ResourceManager::Self().getAssetManager();
                if (asset_manager && asset_manager->findAsset<PhysicsMaterialAsset>(material_id.asset_id)) {
                    result.ref = material_ref;
                    ResourceManager::Self().requestLoad<PhysicsMaterial>(material_id);
                }
                return result;
            }
            result.ref = material_ref;
            result.friction = material->getFriction();
            result.restitution = material->getRestitution();
            result.friction_combine = material->getFrictionCombine();
            result.restitution_combine = material->getRestitutionCombine();
            result.restitution_threshold = material->getRestitutionThreshold();
            result.rolling_friction = material->getRollingFriction();
            result.applied = true;
            return result;
        }

        void ApplyMaterial(ShapeCreateInfo& info, const ResolvedPhysicsMaterial& material) {
            info.friction = material.friction;
            info.restitution = material.restitution;
            info.friction_combine = material.friction_combine;
            info.restitution_combine = material.restitution_combine;
            info.restitution_threshold = material.restitution_threshold;
            info.rolling_friction = material.rolling_friction;
        }

        void ApplyLayerMask(ShapeCreateInfo& info, const UInt32 layer, const UInt32 mask) {
            info.layer = layer;
            info.mask = PhysicsLayerTable::Self().resolveMask(layer, mask);
        }

        BoxShapeCreateInfo MakeBoxShapeInfo(Registry& registry, const Entity& entity, const UInt32 key) {
            auto& transform = registry.get<TransformComponent>(entity);
            auto& bc = registry.get<BoxColliderComponent>(entity);

            BoxShapeCreateInfo info;
            info.offset = bc.offset;
            info.rotation = bc.rotation;
            info.half_extents = Vector3f(bc.size.x * transform.scale.x, bc.size.y * transform.scale.y, bc.size.z * transform.scale.z) * 0.5f;
            info.is_sensor = bc.is_sensor;
            ApplyLayerMask(info, bc.layer, bc.mask);
            info.density = bc.density;
            ApplyMaterial(info, ResolvePhysicsMaterial(bc.material, bc.friction, bc.restitution));
            info.user_data = key;
            return info;
        }

        SphereShapeCreateInfo MakeSphereShapeInfo(Registry& registry, const Entity& entity, const UInt32 key) {
            auto& transform = registry.get<TransformComponent>(entity);
            auto& sc = registry.get<SphereColliderComponent>(entity);

            const Float uniform_scale = Math::Max(Math::Abs(transform.scale.x),
                                                  Math::Max(Math::Abs(transform.scale.y), Math::Abs(transform.scale.z)));

            SphereShapeCreateInfo info;
            info.offset = sc.offset;
            info.rotation = sc.rotation;
            info.radius = sc.radius * uniform_scale;
            info.is_sensor = sc.is_sensor;
            ApplyLayerMask(info, sc.layer, sc.mask);
            info.density = sc.density;
            ApplyMaterial(info, ResolvePhysicsMaterial(sc.material, sc.friction, sc.restitution));
            info.user_data = key;
            return info;
        }

        CapsuleShapeCreateInfo MakeCapsuleShapeInfo(Registry& registry, const Entity& entity, const UInt32 key) {
            auto& transform = registry.get<TransformComponent>(entity);
            auto& cc = registry.get<CapsuleColliderComponent>(entity);

            const Float uniform_scale = Math::Max(Math::Abs(transform.scale.y),
                                                  Math::Max(Math::Abs(transform.scale.x), Math::Abs(transform.scale.z)));

            CapsuleShapeCreateInfo info;
            info.offset = cc.offset;
            info.rotation = cc.rotation;
            info.radius = cc.radius * uniform_scale;
            info.half_height = cc.half_height * uniform_scale;
            info.is_sensor = cc.is_sensor;
            ApplyLayerMask(info, cc.layer, cc.mask);
            info.density = cc.density;
            ApplyMaterial(info, ResolvePhysicsMaterial(cc.material, cc.friction, cc.restitution));
            info.user_data = key;
            return info;
        }

        CylinderShapeCreateInfo MakeCylinderShapeInfo(Registry& registry, const Entity& entity, const UInt32 key) {
            auto& transform = registry.get<TransformComponent>(entity);
            auto& cc = registry.get<CylinderColliderComponent>(entity);

            const Float uniform_scale = Math::Max(Math::Abs(transform.scale.y),
                                                  Math::Max(Math::Abs(transform.scale.x), Math::Abs(transform.scale.z)));

            CylinderShapeCreateInfo info;
            info.offset = cc.offset;
            info.rotation = cc.rotation;
            info.radius = cc.radius * uniform_scale;
            info.half_height = cc.half_height * uniform_scale;
            info.is_sensor = cc.is_sensor;
            ApplyLayerMask(info, cc.layer, cc.mask);
            info.density = cc.density;
            ApplyMaterial(info, ResolvePhysicsMaterial(cc.material, cc.friction, cc.restitution));
            info.user_data = key;
            return info;
        }

        ConvexHullShapeCreateInfo MakeConvexHullShapeInfo(Registry& registry, const Entity& entity, const UInt32 key) {
            auto& transform = registry.get<TransformComponent>(entity);
            auto& cc = registry.get<ConvexHullColliderComponent>(entity);

            ConvexHullShapeCreateInfo info;
            info.offset = cc.offset;
            info.rotation = cc.rotation;
            info.points.reserve(cc.points.size());
            for (const Vector3f& point : cc.points) {
                info.points.push_back(Vector3f(point.x * transform.scale.x, point.y * transform.scale.y, point.z * transform.scale.z));
            }
            info.is_sensor = cc.is_sensor;
            ApplyLayerMask(info, cc.layer, cc.mask);
            info.density = cc.density;
            ApplyMaterial(info, ResolvePhysicsMaterial(cc.material, cc.friction, cc.restitution));
            info.user_data = key;
            return info;
        }

        enum class MeshShapeBuildResult {
            Built,
            PendingLoad,
            Failed
        };

        Bool MakeMeshShapeInfo(Registry& registry, const Entity& entity, const UInt32 key,
                               Bool& out_convex, ConvexHullShapeCreateInfo& out_convex_info,
                               TriangleMeshShapeCreateInfo& out_mesh_info,
                               MeshShapeBuildResult& out_result, String& out_error) {
            auto& mc = registry.get<MeshColliderComponent>(entity);
            const ObjectID mesh_id = mc.mesh.getObjectID();
            if (!mesh_id.isValid()) {
                out_result = MeshShapeBuildResult::Failed;
                out_error = "MeshColliderComponent has no mesh assigned";
                return false;
            }
            const Mesh* mesh = ResourceManager::Self().findLoaded<Mesh>(mesh_id);
            if (!mesh) {
                out_result = MeshShapeBuildResult::PendingLoad;
                out_error = "mesh resource is not loaded yet";
                return false;
            }
            const Ref<MeshData>& source = mesh->getSourceData();
            if (!source || source->vertices.empty() || source->indices.empty()) {
                out_result = MeshShapeBuildResult::Failed;
                out_error = "mesh resource has no vertices or indices";
                return false;
            }
            Vector3f scale(1.0f, 1.0f, 1.0f);
            if (registry.all_of<TransformComponent>(entity)) {
                scale = registry.get<TransformComponent>(entity).scale;
            }
            const ResolvedPhysicsMaterial material = ResolvePhysicsMaterial(mc.material, mc.friction, mc.restitution);
            out_convex = mc.convex;
            if (mc.convex) {
                ConvexHullShapeCreateInfo& info = out_convex_info;
                info.offset = mc.offset;
                info.rotation = mc.rotation;
                info.points.reserve(source->vertices.size());
                for (const MeshVertex& vertex : source->vertices) {
                    info.points.push_back(Vector3f(
                        vertex.position.x * scale.x, vertex.position.y * scale.y, vertex.position.z * scale.z));
                }
                info.is_sensor = mc.is_sensor;
                ApplyLayerMask(info, mc.layer, mc.mask);
                info.density = mc.density;
                ApplyMaterial(info, material);
                info.user_data = key;
            } else {
                TriangleMeshShapeCreateInfo& info = out_mesh_info;
                info.offset = mc.offset;
                info.rotation = mc.rotation;
                info.vertices.reserve(source->vertices.size());
                for (const MeshVertex& vertex : source->vertices) {
                    info.vertices.push_back(Vector3f(
                        vertex.position.x * scale.x, vertex.position.y * scale.y, vertex.position.z * scale.z));
                }
                info.indices = source->indices;
                info.is_sensor = mc.is_sensor;
                ApplyLayerMask(info, mc.layer, mc.mask);
                info.density = mc.density;
                ApplyMaterial(info, material);
                info.user_data = key;
            }
            out_result = MeshShapeBuildResult::Built;
            out_error.clear();
            return true;
        }

        MeshShape3dSnapshot MakeMeshSnapshot(Registry& registry, const Entity& entity) {
            const auto& mc = registry.get<MeshColliderComponent>(entity);
            const ResolvedPhysicsMaterial material = ResolvePhysicsMaterial(mc.material, mc.friction, mc.restitution);
            MeshShape3dSnapshot snapshot;
            snapshot.mesh = mc.mesh;
            snapshot.convex = mc.convex;
            snapshot.offset = mc.offset;
            snapshot.rotation = mc.rotation;
            snapshot.density = mc.density;
            snapshot.friction = mc.friction;
            snapshot.restitution = mc.restitution;
            snapshot.is_sensor = mc.is_sensor;
            snapshot.layer = mc.layer;
            snapshot.mask = mc.mask;
            snapshot.material = material.ref;
            snapshot.material_applied = material.applied;
            return snapshot;
        }

        // Non-convex triangle meshes can live on static or kinematic bodies (Jolt only rejects dynamic bodies).
        Bool MeshColliderAllowed(Registry& registry, const Entity& entity) {
            const auto* mesh_collider = registry.try_get<MeshColliderComponent>(entity);
            if (!mesh_collider || mesh_collider->convex) {
                return true;
            }
            const auto* rb = registry.try_get<RigidbodyComponent>(entity);
            return rb != nullptr && rb->type != RigidbodyComponent::BodyType::Dynamic;
        }

    } // namespace

    UInt64 Physics3DBackend::createBody(State& state, Registry& registry, const Entity& entity) {
        auto* world = GetPhysicsSystem()->getWorld3d();
        if (!world) {
            return 0;
        }

        auto& transform = registry.get<TransformComponent>(entity);
        auto& rb = registry.get<RigidbodyComponent>(entity);

        BodyCreateInfo info;
        info.type = RigidbodyTypeToJoltType(rb.type);
        info.position = transform.position;
        info.rotation = Quaternion(transform.rotation);
        info.gravity_scale = rb.gravity_scale;
        info.linear_damping = rb.linear_damping;
        info.angular_damping = rb.angular_damping;
        info.lock_rotation = rb.lock_rotation;
        info.is_bullet = rb.is_bullet;
        info.mass_override = rb.mass_override;
        info.enabled = rb.enabled;
        info.user_data = physics_body_tag::makeEntityUserData(static_cast<UInt32>(entity));
        info.motion_lock_flags = rb.motion_lock_flags;
        info.emit_contact_events = rb.emit_contact_events;

        const UInt64 body = world->createBody(info);
        if (body == 0) {
            DO_ERROR("Created Jolt body failed!");
            return 0;
        }

        const UInt32 key = static_cast<UInt32>(entity);
        EntityPhysicsState& entity_state = state.entities[key];
        entity_state.body = body;
        entity_state.scale = transform.scale;
        entity_state.last_transform = { transform.position, transform.rotation };
        entity_state.body_snapshot = {
            rb.type, rb.gravity_scale, rb.linear_damping, rb.angular_damping,
            rb.mass_override, rb.lock_rotation, rb.is_bullet, rb.enabled,
            rb.motion_lock_flags, rb.emit_contact_events
        };
        return body;
    }

    void Physics3DBackend::destroyBody(State& state, const Entity& entity) {
        const UInt32 key = static_cast<UInt32>(entity);
        const auto it = state.entities.find(key);
        if (it == state.entities.end()) {
            return;
        }
        if (it->second.body != 0) {
            auto* world = GetPhysicsSystem()->getWorld3d();
            if (world) {
                world->destroyBody(it->second.body);
            }
        }
        state.entities.erase(it);
    }

    void Physics3DBackend::destroyBoxShape(State& state, const Entity& entity) {
        const UInt32 key = static_cast<UInt32>(entity);
        const auto it = state.entities.find(key);
        if (it == state.entities.end() || it->second.box_shape == 0) {
            return;
        }
        auto* world = GetPhysicsSystem()->getWorld3d();
        if (world) {
            world->destroyShape(it->second.box_shape);
        }
        it->second.box_shape = 0;
    }

    void Physics3DBackend::destroySphereShape(State& state, const Entity& entity) {
        const UInt32 key = static_cast<UInt32>(entity);
        const auto it = state.entities.find(key);
        if (it == state.entities.end() || it->second.sphere_shape == 0) {
            return;
        }
        auto* world = GetPhysicsSystem()->getWorld3d();
        if (world) {
            world->destroyShape(it->second.sphere_shape);
        }
        it->second.sphere_shape = 0;
    }

    void Physics3DBackend::destroyCapsuleShape(State& state, const Entity& entity) {
        const UInt32 key = static_cast<UInt32>(entity);
        const auto it = state.entities.find(key);
        if (it == state.entities.end() || it->second.capsule_shape == 0) {
            return;
        }
        auto* world = GetPhysicsSystem()->getWorld3d();
        if (world) {
            world->destroyShape(it->second.capsule_shape);
        }
        it->second.capsule_shape = 0;
    }

    void Physics3DBackend::destroyCylinderShape(State& state, const Entity& entity) {
        const UInt32 key = static_cast<UInt32>(entity);
        const auto it = state.entities.find(key);
        if (it == state.entities.end() || it->second.cylinder_shape == 0) {
            return;
        }
        auto* world = GetPhysicsSystem()->getWorld3d();
        if (world) {
            world->destroyShape(it->second.cylinder_shape);
        }
        it->second.cylinder_shape = 0;
    }

    void Physics3DBackend::destroyConvexHullShape(State& state, const Entity& entity) {
        const UInt32 key = static_cast<UInt32>(entity);
        const auto it = state.entities.find(key);
        if (it == state.entities.end() || it->second.convex_hull_shape == 0) {
            return;
        }
        auto* world = GetPhysicsSystem()->getWorld3d();
        if (world) {
            world->destroyShape(it->second.convex_hull_shape);
        }
        it->second.convex_hull_shape = 0;
    }

    void Physics3DBackend::destroyMeshShape(State& state, const Entity& entity) {
        const UInt32 key = static_cast<UInt32>(entity);
        const auto it = state.entities.find(key);
        if (it == state.entities.end() || it->second.mesh_shape == 0) {
            return;
        }
        it->second.mesh_attempt_snapshot = MeshShape3dSnapshot{};
        it->second.mesh_status = MeshShapeStatus::None;
        auto* world = GetPhysicsSystem()->getWorld3d();
        if (world) {
            world->destroyShape(it->second.mesh_shape);
        }
        it->second.mesh_shape = 0;
    }

    void Physics3DBackend::destroyShapes(State& state, const Entity& entity) {
        destroyBoxShape(state, entity);
        destroySphereShape(state, entity);
        destroyCapsuleShape(state, entity);
        destroyCylinderShape(state, entity);
        destroyConvexHullShape(state, entity);
        destroyMeshShape(state, entity);
    }

    void Physics3DBackend::createBoxShape(State& state, Registry& registry, const Entity& entity) {
        const UInt32 key = static_cast<UInt32>(entity);
        const auto it = state.entities.find(key);
        if (it == state.entities.end() || it->second.body == 0) {
            return;
        }
        auto* world = GetPhysicsSystem()->getWorld3d();
        if (!world) {
            return;
        }
        const BoxShapeCreateInfo info = MakeBoxShapeInfo(registry, entity, key);
        const UInt64 shape = world->createBoxShape(it->second.body, info);
        if (shape != 0) {
            it->second.box_shape = shape;
            auto& bc = registry.get<BoxColliderComponent>(entity);
            const ResolvedPhysicsMaterial material = ResolvePhysicsMaterial(bc.material, bc.friction, bc.restitution);
            it->second.box_snapshot = BoxShape3dSnapshot{
                bc.offset, bc.rotation, bc.size, bc.density, bc.friction,
                bc.restitution, bc.is_sensor, bc.layer, bc.mask,
                material.ref, material.applied
            };
        }
    }

    void Physics3DBackend::createSphereShape(State& state, Registry& registry, const Entity& entity) {
        const UInt32 key = static_cast<UInt32>(entity);
        const auto it = state.entities.find(key);
        if (it == state.entities.end() || it->second.body == 0) {
            return;
        }
        auto* world = GetPhysicsSystem()->getWorld3d();
        if (!world) {
            return;
        }
        const SphereShapeCreateInfo info = MakeSphereShapeInfo(registry, entity, key);
        const UInt64 shape = world->createSphereShape(it->second.body, info);
        if (shape != 0) {
            it->second.sphere_shape = shape;
            auto& sc = registry.get<SphereColliderComponent>(entity);
            const ResolvedPhysicsMaterial material = ResolvePhysicsMaterial(sc.material, sc.friction, sc.restitution);
            it->second.sphere_snapshot = SphereShape3dSnapshot{
                sc.offset, sc.rotation, sc.radius, sc.density, sc.friction,
                sc.restitution, sc.is_sensor, sc.layer, sc.mask,
                material.ref, material.applied
            };
        }
    }

    void Physics3DBackend::createCapsuleShape(State& state, Registry& registry, const Entity& entity) {
        const UInt32 key = static_cast<UInt32>(entity);
        const auto it = state.entities.find(key);
        if (it == state.entities.end() || it->second.body == 0) {
            return;
        }
        auto* world = GetPhysicsSystem()->getWorld3d();
        if (!world) {
            return;
        }
        const CapsuleShapeCreateInfo info = MakeCapsuleShapeInfo(registry, entity, key);
        const UInt64 shape = world->createCapsuleShape(it->second.body, info);
        if (shape != 0) {
            it->second.capsule_shape = shape;
            auto& cc = registry.get<CapsuleColliderComponent>(entity);
            const ResolvedPhysicsMaterial material = ResolvePhysicsMaterial(cc.material, cc.friction, cc.restitution);
            it->second.capsule_snapshot = CapsuleShape3dSnapshot{
                cc.offset, cc.rotation, cc.radius, cc.half_height, cc.density, cc.friction,
                cc.restitution, cc.is_sensor, cc.layer, cc.mask,
                material.ref, material.applied
            };
        }
    }

    void Physics3DBackend::createCylinderShape(State& state, Registry& registry, const Entity& entity) {
        const UInt32 key = static_cast<UInt32>(entity);
        const auto it = state.entities.find(key);
        if (it == state.entities.end() || it->second.body == 0) {
            return;
        }
        auto* world = GetPhysicsSystem()->getWorld3d();
        if (!world) {
            return;
        }
        const CylinderShapeCreateInfo info = MakeCylinderShapeInfo(registry, entity, key);
        const UInt64 shape = world->createCylinderShape(it->second.body, info);
        if (shape != 0) {
            it->second.cylinder_shape = shape;
            auto& cc = registry.get<CylinderColliderComponent>(entity);
            const ResolvedPhysicsMaterial material = ResolvePhysicsMaterial(cc.material, cc.friction, cc.restitution);
            it->second.cylinder_snapshot = CylinderShape3dSnapshot{
                cc.offset, cc.rotation, cc.radius, cc.half_height, cc.density, cc.friction,
                cc.restitution, cc.is_sensor, cc.layer, cc.mask,
                material.ref, material.applied
            };
        }
    }

    void Physics3DBackend::createConvexHullShape(State& state, Registry& registry, const Entity& entity) {
        const UInt32 key = static_cast<UInt32>(entity);
        const auto it = state.entities.find(key);
        if (it == state.entities.end() || it->second.body == 0) {
            return;
        }
        auto* world = GetPhysicsSystem()->getWorld3d();
        if (!world) {
            return;
        }
        const ConvexHullShapeCreateInfo info = MakeConvexHullShapeInfo(registry, entity, key);
        const UInt64 shape = world->createConvexHullShape(it->second.body, info);
        if (shape != 0) {
            it->second.convex_hull_shape = shape;
            auto& cc = registry.get<ConvexHullColliderComponent>(entity);
            const ResolvedPhysicsMaterial material = ResolvePhysicsMaterial(cc.material, cc.friction, cc.restitution);
            it->second.convex_hull_snapshot = ConvexHullShape3dSnapshot{
                cc.offset, cc.rotation, cc.points, cc.density, cc.friction,
                cc.restitution, cc.is_sensor, cc.layer, cc.mask,
                material.ref, material.applied
            };
        }
    }

    void Physics3DBackend::createMeshShape(State& state, Registry& registry, const Entity& entity) {
        const UInt32 key = static_cast<UInt32>(entity);
        const auto it = state.entities.find(key);
        if (it == state.entities.end() || it->second.body == 0 || it->second.mesh_shape != 0) {
            return;
        }
        auto* world = GetPhysicsSystem()->getWorld3d();
        if (!world) {
            return;
        }
        it->second.mesh_attempt_snapshot = MakeMeshSnapshot(registry, entity);
        const auto fail_mesh = [&](const MeshShapeStatus status, const String& reason) {
            it->second.mesh_status = status;
            if (it->second.mesh_failure != reason) {
                it->second.mesh_failure = reason;
                DO_WARN("MeshColliderComponent on entity {}: {}; collider skipped.", key, reason.c_str());
            }
        };
        if (!MeshColliderAllowed(registry, entity)) {
            fail_mesh(MeshShapeStatus::Disallowed, "needs a Static or Kinematic Rigidbody for non-convex meshes");
            return;
        }
        Bool convex = false;
        ConvexHullShapeCreateInfo convex_info{};
        TriangleMeshShapeCreateInfo mesh_info{};
        MeshShapeBuildResult build_result = MeshShapeBuildResult::Failed;
        String error{};
        if (!MakeMeshShapeInfo(registry, entity, key, convex, convex_info, mesh_info, build_result, error)) {
            if (build_result == MeshShapeBuildResult::PendingLoad) {
                it->second.mesh_status = MeshShapeStatus::PendingLoad;
                const ObjectID mesh_id = registry.get<MeshColliderComponent>(entity).mesh.getObjectID();
                if (mesh_id.isValid()) {
                    ResourceManager::Self().requestLoad<Mesh>(mesh_id);
                }
                return;
            }
            fail_mesh(MeshShapeStatus::Failed, error);
            return;
        }
        const UInt64 shape = convex
            ? world->createConvexHullShape(it->second.body, convex_info)
            : world->createTriangleMeshShape(it->second.body, mesh_info);
        if (shape != 0) {
            it->second.mesh_shape = shape;
            it->second.mesh_snapshot = it->second.mesh_attempt_snapshot;
            it->second.mesh_status = MeshShapeStatus::Built;
            it->second.mesh_failure.clear();
        } else {
            fail_mesh(MeshShapeStatus::Failed, "physics world rejected the mesh shape");
        }
    }

    void Physics3DBackend::rebuildShapes(State& state, Registry& registry, const Entity& entity) {
        destroyShapes(state, entity);
        if (registry.all_of<BoxColliderComponent>(entity)) {
            createBoxShape(state, registry, entity);
        }
        if (registry.all_of<SphereColliderComponent>(entity)) {
            createSphereShape(state, registry, entity);
        }
        if (registry.all_of<CapsuleColliderComponent>(entity)) {
            createCapsuleShape(state, registry, entity);
        }
        if (registry.all_of<CylinderColliderComponent>(entity)) {
            createCylinderShape(state, registry, entity);
        }
        if (registry.all_of<ConvexHullColliderComponent>(entity)) {
            createConvexHullShape(state, registry, entity);
        }
        if (registry.all_of<MeshColliderComponent>(entity)) {
            createMeshShape(state, registry, entity);
        }
    }

    void Physics3DBackend::updateRuntimeParams(State& state, Registry& registry) {
        auto* world = GetPhysicsSystem()->getWorld3d();
        if (!world) {
            return;
        }

        for (auto entity : registry.view<RigidbodyComponent>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            const auto it = state.entities.find(key);
            if (it == state.entities.end() || it->second.body == 0) {
                continue;
            }

            auto& rb = registry.get<RigidbodyComponent>(entity);
            const Bool body_enabled = rb.enabled && Entity::activeInHierarchy(registry, entity);
            const Body3dSnapshot snapshot{
                rb.type, rb.gravity_scale, rb.linear_damping, rb.angular_damping,
                rb.mass_override, rb.lock_rotation, rb.is_bullet, body_enabled,
                rb.motion_lock_flags, rb.emit_contact_events
            };
            if (it->second.body_snapshot == snapshot) {
                continue;
            }

            const UInt64 body = it->second.body;
            world->setBodyType(body, RigidbodyTypeToJoltType(rb.type));
            world->setGravityScale(body, rb.gravity_scale);
            world->setLinearDamping(body, rb.linear_damping);
            world->setAngularDamping(body, rb.angular_damping);
            world->setBodyMotionLocks(body, rb.motion_lock_flags | (rb.lock_rotation ? body_lock::kRotation : 0u));
            world->setBullet(body, rb.is_bullet);
            world->setMassOverride(body, rb.mass_override);
            world->setBodyEnabled(body, body_enabled);
            world->setBodyEmitEvents(body, rb.emit_contact_events);
            it->second.body_snapshot = snapshot;
        }

        for (auto entity : registry.view<BoxColliderComponent>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            const auto it = state.entities.find(key);
            if (it == state.entities.end() || it->second.body == 0) {
                continue;
            }

            auto& bc = registry.get<BoxColliderComponent>(entity);
            const ResolvedPhysicsMaterial material = ResolvePhysicsMaterial(bc.material, bc.friction, bc.restitution);
            const BoxShape3dSnapshot snapshot{
                bc.offset, bc.rotation, bc.size, bc.density, bc.friction,
                bc.restitution, bc.is_sensor, bc.layer, bc.mask,
                material.ref, material.applied
            };
            if (it->second.box_shape != 0 && it->second.box_snapshot == snapshot) {
                continue;
            }

            if (it->second.box_shape != 0) {
                if (!world->updateBoxShape(it->second.body, it->second.box_shape, MakeBoxShapeInfo(registry, entity, key))) {
                    destroyBoxShape(state, entity);
                }
            } else {
                createBoxShape(state, registry, entity);
            }
            it->second.box_snapshot = snapshot;
        }

        for (auto entity : registry.view<SphereColliderComponent>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            const auto it = state.entities.find(key);
            if (it == state.entities.end() || it->second.body == 0) {
                continue;
            }

            auto& sc = registry.get<SphereColliderComponent>(entity);
            const ResolvedPhysicsMaterial material = ResolvePhysicsMaterial(sc.material, sc.friction, sc.restitution);
            const SphereShape3dSnapshot snapshot{
                sc.offset, sc.rotation, sc.radius, sc.density, sc.friction,
                sc.restitution, sc.is_sensor, sc.layer, sc.mask,
                material.ref, material.applied
            };
            if (it->second.sphere_shape != 0 && it->second.sphere_snapshot == snapshot) {
                continue;
            }

            if (it->second.sphere_shape != 0) {
                if (!world->updateSphereShape(it->second.body, it->second.sphere_shape, MakeSphereShapeInfo(registry, entity, key))) {
                    destroySphereShape(state, entity);
                }
            } else {
                createSphereShape(state, registry, entity);
            }
            it->second.sphere_snapshot = snapshot;
        }

        for (auto entity : registry.view<CapsuleColliderComponent>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            const auto it = state.entities.find(key);
            if (it == state.entities.end() || it->second.body == 0) {
                continue;
            }

            auto& cc = registry.get<CapsuleColliderComponent>(entity);
            const ResolvedPhysicsMaterial material = ResolvePhysicsMaterial(cc.material, cc.friction, cc.restitution);
            const CapsuleShape3dSnapshot snapshot{
                cc.offset, cc.rotation, cc.radius, cc.half_height, cc.density, cc.friction,
                cc.restitution, cc.is_sensor, cc.layer, cc.mask,
                material.ref, material.applied
            };
            if (it->second.capsule_shape != 0 && it->second.capsule_snapshot == snapshot) {
                continue;
            }

            if (it->second.capsule_shape != 0) {
                if (!world->updateCapsuleShape(it->second.body, it->second.capsule_shape, MakeCapsuleShapeInfo(registry, entity, key))) {
                    destroyCapsuleShape(state, entity);
                }
            } else {
                createCapsuleShape(state, registry, entity);
            }
            it->second.capsule_snapshot = snapshot;
        }

        for (auto entity : registry.view<CylinderColliderComponent>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            const auto it = state.entities.find(key);
            if (it == state.entities.end() || it->second.body == 0) {
                continue;
            }

            auto& cc = registry.get<CylinderColliderComponent>(entity);
            const ResolvedPhysicsMaterial material = ResolvePhysicsMaterial(cc.material, cc.friction, cc.restitution);
            const CylinderShape3dSnapshot snapshot{
                cc.offset, cc.rotation, cc.radius, cc.half_height, cc.density, cc.friction,
                cc.restitution, cc.is_sensor, cc.layer, cc.mask,
                material.ref, material.applied
            };
            if (it->second.cylinder_shape != 0 && it->second.cylinder_snapshot == snapshot) {
                continue;
            }

            if (it->second.cylinder_shape != 0) {
                if (!world->updateCylinderShape(it->second.body, it->second.cylinder_shape, MakeCylinderShapeInfo(registry, entity, key))) {
                    destroyCylinderShape(state, entity);
                }
            } else {
                createCylinderShape(state, registry, entity);
            }
            it->second.cylinder_snapshot = snapshot;
        }

        for (auto entity : registry.view<ConvexHullColliderComponent>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            const auto it = state.entities.find(key);
            if (it == state.entities.end() || it->second.body == 0) {
                continue;
            }

            auto& cc = registry.get<ConvexHullColliderComponent>(entity);
            const ResolvedPhysicsMaterial material = ResolvePhysicsMaterial(cc.material, cc.friction, cc.restitution);
            const ConvexHullShape3dSnapshot snapshot{
                cc.offset, cc.rotation, cc.points, cc.density, cc.friction,
                cc.restitution, cc.is_sensor, cc.layer, cc.mask,
                material.ref, material.applied
            };
            if (it->second.convex_hull_shape != 0 && it->second.convex_hull_snapshot == snapshot) {
                continue;
            }

            if (it->second.convex_hull_shape != 0) {
                if (!world->updateConvexHullShape(it->second.body, it->second.convex_hull_shape, MakeConvexHullShapeInfo(registry, entity, key))) {
                    destroyConvexHullShape(state, entity);
                }
            } else {
                createConvexHullShape(state, registry, entity);
            }
            it->second.convex_hull_snapshot = snapshot;
        }

        for (auto entity : registry.view<MeshColliderComponent>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            const auto it = state.entities.find(key);
            if (it == state.entities.end() || it->second.body == 0) {
                continue;
            }

            const MeshShape3dSnapshot snapshot = MakeMeshSnapshot(registry, entity);
            if (!MeshColliderAllowed(registry, entity)) {
                if (it->second.mesh_shape != 0) {
                    destroyMeshShape(state, entity);
                }
                it->second.mesh_attempt_snapshot = snapshot;
                it->second.mesh_status = MeshShapeStatus::Disallowed;
                const String reason = "needs a Static or Kinematic Rigidbody for non-convex meshes";
                if (it->second.mesh_failure != reason) {
                    it->second.mesh_failure = reason;
                    DO_WARN("MeshColliderComponent on entity {}: {}; collider skipped.", key, reason.c_str());
                }
                continue;
            }
            if (it->second.mesh_shape != 0 && it->second.mesh_snapshot == snapshot) {
                continue;
            }
            if (it->second.mesh_shape == 0 && it->second.mesh_status == MeshShapeStatus::Failed &&
                it->second.mesh_attempt_snapshot == snapshot) {
                continue;
            }

            if (it->second.mesh_shape != 0) {
                destroyMeshShape(state, entity);
            }
            createMeshShape(state, registry, entity);
        }
    }

    void Physics3DBackend::applyRequests(State& state, Registry& registry) {
        auto* world = GetPhysicsSystem()->getWorld3d();
        if (!world) {
            return;
        }

        for (auto entity : registry.view<RigidbodyComponent, SetVelocityRequest>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            const auto it = state.entities.find(key);
            if (it == state.entities.end() || it->second.body == 0) {
                continue;
            }
            world->setBodyLinearVelocity(it->second.body, registry.get<SetVelocityRequest>(entity).velocity);
        }
        registry.clear<SetVelocityRequest>();

        for (auto entity : registry.view<RigidbodyComponent, SetAngularVelocityRequest>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            const auto it = state.entities.find(key);
            if (it == state.entities.end() || it->second.body == 0) {
                continue;
            }
            world->setBodyAngularVelocity(it->second.body, registry.get<SetAngularVelocityRequest>(entity).angular_velocity);
        }
        registry.clear<SetAngularVelocityRequest>();

        for (auto entity : registry.view<RigidbodyComponent, ApplyForceRequest>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            const auto it = state.entities.find(key);
            if (it == state.entities.end() || it->second.body == 0) {
                continue;
            }
            world->applyBodyForce(it->second.body, registry.get<ApplyForceRequest>(entity).force);
        }
        registry.clear<ApplyForceRequest>();

        for (auto entity : registry.view<RigidbodyComponent, ApplyForceAtPointRequest>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            const auto it = state.entities.find(key);
            if (it == state.entities.end() || it->second.body == 0) {
                continue;
            }
            const auto& request = registry.get<ApplyForceAtPointRequest>(entity);
            world->applyBodyForceAtPoint(it->second.body, request.force, request.point);
        }
        registry.clear<ApplyForceAtPointRequest>();

        for (auto entity : registry.view<RigidbodyComponent, ApplyTorqueRequest>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            const auto it = state.entities.find(key);
            if (it == state.entities.end() || it->second.body == 0) {
                continue;
            }
            world->applyBodyTorque(it->second.body, registry.get<ApplyTorqueRequest>(entity).torque);
        }
        registry.clear<ApplyTorqueRequest>();

        for (auto entity : registry.view<RigidbodyComponent, ApplyImpulseRequest>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            const auto it = state.entities.find(key);
            if (it == state.entities.end() || it->second.body == 0) {
                continue;
            }
            world->applyBodyImpulse(it->second.body, registry.get<ApplyImpulseRequest>(entity).impulse);
        }
        registry.clear<ApplyImpulseRequest>();

        for (auto entity : registry.view<RigidbodyComponent, ApplyImpulseAtPointRequest>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            const auto it = state.entities.find(key);
            if (it == state.entities.end() || it->second.body == 0) {
                continue;
            }
            const auto& request = registry.get<ApplyImpulseAtPointRequest>(entity);
            world->applyBodyImpulseAtPoint(it->second.body, request.impulse, request.point);
        }
        registry.clear<ApplyImpulseAtPointRequest>();

        for (auto entity : registry.view<RigidbodyComponent, ApplyAngularImpulseRequest>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            const auto it = state.entities.find(key);
            if (it == state.entities.end() || it->second.body == 0) {
                continue;
            }
            world->applyBodyAngularImpulse(it->second.body, registry.get<ApplyAngularImpulseRequest>(entity).angular_impulse);
        }
        registry.clear<ApplyAngularImpulseRequest>();

        for (auto entity : registry.view<RigidbodyComponent, TeleportRequest>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            const auto it = state.entities.find(key);
            if (it == state.entities.end() || it->second.body == 0) {
                continue;
            }
            const auto& request = registry.get<TeleportRequest>(entity);
            world->teleportBody(it->second.body, request.position, request.rotation);
        }
        registry.clear<TeleportRequest>();
    }

    void Physics3DBackend::syncTransform(State& state, Registry& registry) {
        auto* world = GetPhysicsSystem()->getWorld3d();
        if (!world) {
            return;
        }

        for (auto entity : registry.view<RigidbodyComponent, TransformComponent>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            const auto it = state.entities.find(key);
            if (it == state.entities.end() || it->second.body == 0) {
                continue;
            }

            auto& transform = registry.get<TransformComponent>(entity);
            auto& rb = registry.get<RigidbodyComponent>(entity);

            const Bool scale_changed = it->second.scale != transform.scale;
            if (scale_changed) {
                it->second.scale = transform.scale;
                rebuildShapes(state, registry, entity);
            }

            if (rb.type == RigidbodyComponent::BodyType::Dynamic) {
                transform.setPosition(world->getBodyPosition(it->second.body));
                transform.setRotation(Math::EulerAngles(world->getBodyRotation(it->second.body)));
            } else {
                if (it->second.last_transform.position != transform.position
                    || it->second.last_transform.rotation != transform.rotation) {
                    world->teleportBody(it->second.body, transform.position, Quaternion(transform.rotation));
                    it->second.last_transform = { transform.position, transform.rotation };
                }
            }
        }
    }

    void Physics3DBackend::syncBoneAttachments(State& state, Registry& registry) {
        auto* world = GetPhysicsSystem()->getWorld3d();
        if (!world) {
            return;
        }

        for (auto entity : registry.view<AnimationPoseComponent, BoneAttachmentComponent, RigidbodyComponent, MeshRendererComponent>()) {
            const UInt32 key = static_cast<UInt32>(entity);
            const auto it = state.entities.find(key);
            if (it == state.entities.end() || it->second.body == 0) {
                continue;
            }

            const auto& rb = registry.get<RigidbodyComponent>(entity);
            if (rb.type != RigidbodyComponent::BodyType::Kinematic) {
                continue;
            }

            if (registry.all_of<AnimationDriveModeComponent>(entity)) {
                const auto mode = registry.get<AnimationDriveModeComponent>(entity).mode;
                if (mode == AnimationDriveModeComponent::DriveMode::Ragdoll
                    || mode == AnimationDriveModeComponent::DriveMode::Partial) {
                    continue;
                }
            }

            const auto& pose = registry.get<AnimationPoseComponent>(entity);
            if (pose.world_matrices.empty()) {
                continue;
            }

            const auto& mesh = registry.get<MeshRendererComponent>(entity);
            if (!mesh.skeleton) {
                continue;
            }

            const auto& attachment = registry.get<BoneAttachmentComponent>(entity);
            const Int32 bone = mesh.skeleton->findNode(attachment.bone_name);
            if (bone < 0 || bone >= static_cast<Int32>(pose.world_matrices.size())) {
                continue;
            }

            const Matrix4f& bone_matrix = pose.world_matrices[static_cast<Size_t>(bone)];
            const Quaternion bone_rotation = glm::quat_cast(bone_matrix);
            const Vector3f bone_position = Vector3f(bone_matrix[3]);
            const Vector3f target_position = bone_position + bone_rotation * attachment.local_offset;
            const Quaternion target_rotation = attachment.follow_rotation ? bone_rotation : Quaternion(1.0f, 0.0f, 0.0f, 0.0f);

            world->teleportBody(it->second.body, target_position, target_rotation);
        }
    }

} // dodoe
