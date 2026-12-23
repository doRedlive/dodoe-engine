#include "instanced_mesh_renderer_run_sys.h"

#include "runtime/core/context/system_context.h"
#include "runtime/function/render/render_command_queue.h"
#include "runtime/function/render/render_pipeline/renderer.h"
#include "runtime/function/render/render_scene/instanced_mesh_render_object.h"
#include "runtime/function/render/material/material.h"
#include "runtime/function/render/mesh_draw/mesh.h"
#include "runtime/resource/resource_manager.h"

#include "runtime/core/math/math.h"

namespace dodoe {

    InstancedMeshRendererRunSystem::~InstancedMeshRendererRunSystem() = default;

    SystemAccess InstancedMeshRendererRunSystem::getAccess() const {
        return SystemAccessBuilder{}
            .readsComponents<TransformComponent, ActiveComponent>()
            .writesComponents<IDComponent, InstancedMeshRendererComponent, HierarchyComponent>()
            .build();
    }

    void InstancedMeshRendererRunSystem::update(Registry& reg, float dt) {
        (void)dt;
        if (!GetRenderSystem()) { return; }

        auto renderer_view = reg.view<IDComponent, TransformComponent, InstancedMeshRendererComponent>();
        UnorderedSet<UUID> active_objects{};

        for (auto entity : renderer_view) {
            if (!entity.activeInHierarchy()) {
                continue;
            }
            auto& id = entity.getComponent<IDComponent>();
            auto& transform = entity.getComponent<TransformComponent>();
            auto& renderer = entity.getComponent<InstancedMeshRendererComponent>();
            active_objects.insert(id.id);

            const Bool needs_sync = needsRenderObjectSync(entity);
            const Bool sync_completed = syncRenderObject(entity);
            if (needs_sync && !sync_completed) continue;
            m_transform_revisions[id.id] = transform.world_revision;

            if (entity.hasComponent<HierarchyComponent>()) {
                entity.getComponent<HierarchyComponent>().dirty = false;
            }
            id.dirty = false;
            renderer.dirty = false;
        }

        pruneRemovedObjects(active_objects);
    }

    bool InstancedMeshRendererRunSystem::syncRenderObject(Entity entity) {
        auto& id = entity.getComponent<IDComponent>();
        auto& transform = entity.getComponent<TransformComponent>();
        auto& renderer = entity.getComponent<InstancedMeshRendererComponent>();

        if (!needsRenderObjectSync(entity)) {
            return false;
        }

        auto& resources = ResourceManager::Self();
        const ObjectID mesh_id = renderer.mesh.getObjectID();
        if (!mesh_id.isValid()) {
            RenderCommandQueue::RemovePrimitive(id.id);
            m_submitted_objects.erase(id.id);
            m_submitted_meshes.erase(id.id);
            return true;
        }
        resources.requestLoad<Mesh>(mesh_id);
        Mesh* resolved = resources.findLoaded<Mesh>(mesh_id);
        if (!resolved) return false;
        const ObjectHandle mesh_handle = resolved->getHandle();
        for (const auto& material_ref : renderer.override_materials) {
            const ObjectID material_id = material_ref.getObjectID();
            if (!material_id.isValid()) continue;
            resources.requestLoad<Material>(material_id);
            if (!resources.findLoaded<Material>(material_id)) return false;
        }

        auto render_object = buildRenderObject(renderer, resolved);
        render_object->setUUID(id.id);
        render_object->setWorldTransform(transform.world_matrix);
        RenderCommandQueue::AddPrimitive(std::move(render_object));
        m_submitted_objects.insert(id.id);
        m_submitted_meshes[id.id] = mesh_handle;
        return true;
    }

    void InstancedMeshRendererRunSystem::pruneRemovedObjects(const UnorderedSet<UUID>& active_objects) {
        for (auto it = m_submitted_objects.begin(); it != m_submitted_objects.end();) {
            if (!active_objects.contains(*it)) {
                RenderCommandQueue::RemovePrimitive(*it);
                m_transform_revisions.erase(*it);
                m_submitted_meshes.erase(*it);
                it = m_submitted_objects.erase(it);
                continue;
            }
            ++it;
        }
    }

    bool InstancedMeshRendererRunSystem::needsRenderObjectSync(Entity entity) const {
        const auto& id = entity.getComponent<IDComponent>();
        const auto& transform = entity.getComponent<TransformComponent>();
        const auto& renderer = entity.getComponent<InstancedMeshRendererComponent>();
        const bool hierarchy_dirty = entity.hasComponent<HierarchyComponent>() && entity.getComponent<HierarchyComponent>().dirty;

        auto& resources = ResourceManager::Self();
        const ObjectID mesh_id = renderer.mesh.getObjectID();
        if (!mesh_id.isValid()) {
            return m_submitted_objects.contains(id.id) || id.dirty || renderer.dirty;
        }
        resources.requestLoad<Mesh>(mesh_id);
        Mesh* loaded_mesh = resources.findLoaded<Mesh>(mesh_id);
        const ObjectHandle mesh_handle = loaded_mesh ? loaded_mesh->getHandle() : ObjectHandle{};
        const auto submitted_mesh = m_submitted_meshes.find(id.id);
        const auto revision_it = m_transform_revisions.find(id.id);
        const bool transform_changed = revision_it == m_transform_revisions.end() ||
            revision_it->second != transform.world_revision;
        if (mesh_id.isValid()) {
            for (const auto& material_ref : renderer.override_materials) {
                const ObjectID material_id = material_ref.getObjectID();
                if (!material_id.isValid()) continue;
                resources.requestLoad<Material>(material_id);
                if (!resources.findLoaded<Material>(material_id)) return true;
            }
        }
        return !m_submitted_objects.contains(id.id) ||
            submitted_mesh == m_submitted_meshes.end() ||
            submitted_mesh->second != mesh_handle ||
            transform_changed ||
            hierarchy_dirty ||
            id.dirty ||
            renderer.dirty;
    }

    Matrix4f InstancedMeshRendererRunSystem::buildLocalMatrix(const InstancedMeshRendererInstance& instance) {
        Matrix4f model(1.0f);
        model = Math::Translate(model, instance.position);
        model = Math::Rotate(model, Math::Radians(instance.rotation.x), Vector3f(1.0f, 0.0f, 0.0f));
        model = Math::Rotate(model, Math::Radians(instance.rotation.y), Vector3f(0.0f, 1.0f, 0.0f));
        model = Math::Rotate(model, Math::Radians(instance.rotation.z), Vector3f(0.0f, 0.0f, 1.0f));
        model = Math::Scale(model, instance.scale);
        return model;
    }

    Scope<PrimitiveRenderObject> InstancedMeshRendererRunSystem::buildRenderObject(
        const InstancedMeshRendererComponent& component, const Mesh* resolved_mesh) {
        auto render_object = create_scope<InstancedMeshRenderObject>();
        render_object->setMesh(resolved_mesh, component.section_index);

        DynamicArray<ObjectHandle> override_materials{};
        override_materials.reserve(component.override_materials.size());
        for (const auto& override_material : component.override_materials) {
            const auto* material = ResourceManager::Self().findLoaded<Material>(override_material.getObjectID());
            override_materials.push_back(material ? material->getHandle() : ObjectHandle{});
        }
        render_object->setOverrideMaterials(override_materials);
        render_object->setMobility(component.mobility);
        render_object->setVisible(component.visible);
        render_object->setCastShadow(component.cast_shadow);

        DynamicArray<InstancedMeshRenderInstanceData> instances{};
        instances.reserve(component.instances.size());
        for (const auto& instance : component.instances) {
            InstancedMeshRenderInstanceData render_instance{};
            render_instance.transform = buildLocalMatrix(instance);
            const Color& color = instance.color_tint;
            render_instance.color_tint = Vector4f(color.r, color.g, color.b, color.a);
            instances.push_back(render_instance);
        }
        render_object->setInstances(instances);

        DynamicArray<ObjectHandle> candidates = override_materials;
        if (candidates.empty() && resolved_mesh && !resolved_mesh->getLODData().empty()) {
            for (const auto& sub_mesh : resolved_mesh->getLODData()[0].sub_meshes) {
                candidates.push_back(sub_mesh.material);
            }
        }

        Bool transparent = false;
        Vector4f color_tint{1.0f, 1.0f, 1.0f, 1.0f};
        for (const auto& candidate : candidates) {
            Material* material = candidate.getAs<Material>();
            if (!material) {
                continue;
            }
            const Vector4f& color = material->getColor();
            if (color.a < 0.999f) {
                transparent = true;
                color_tint = color;
                break;
            }
        }

        render_object->setTransparent(transparent);
        render_object->setColorTint(color_tint);
        return render_object;
    }

} // namespace dodoe
