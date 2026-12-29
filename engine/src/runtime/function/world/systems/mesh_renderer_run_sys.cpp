// do@Redlive

#include "mesh_renderer_run_sys.h"

#include "runtime/core/context/system_context.h"
#include "runtime/function/render/render_command_queue.h"
#include "runtime/function/render/render_pipeline/renderer.h"
#include "runtime/function/render/render_scene/static_mesh_render_object.h"
#include "runtime/function/render/mesh_draw/mesh.h"
#include "runtime/function/render/material/material.h"
#include "runtime/resource/resource_manager.h"
#include "runtime/resource/file/file_id.h"

#include "runtime/core/math/math.h"

#include <algorithm>
#include <cstddef>
#include <cstring>

namespace dodoe {

    namespace {
        constexpr Size_t kMaxHierarchyDepth = 256;
        constexpr UInt32 kDefaultSkinningMatrices = 256;
    }

    MeshRendererRunSystem::~MeshRendererRunSystem() = default;

    SystemAccess MeshRendererRunSystem::getAccess() const {
        return SystemAccessBuilder{}
            .readsComponents<TransformComponent, ActiveComponent>()
            .writesComponents<IDComponent, MeshRendererComponent, HierarchyComponent, AnimationPoseComponent>()
            .build();
    }

    void MeshRendererRunSystem::update(Registry& reg, float dt) {
        (void)dt;
        if (!GetRenderSystem()) { return; }
        auto mesh_view = reg.view<IDComponent, TransformComponent, MeshRendererComponent>();
        UnorderedSet<UUID> active_renderers{};

        for (auto entity : mesh_view) {
            if (!entity.activeInHierarchy()) {
                continue;
            }
            auto& id = entity.getComponent<IDComponent>();
            auto& transform = entity.getComponent<TransformComponent>();
            auto& mesh = entity.getComponent<MeshRendererComponent>();
            active_renderers.insert(id.id);

            const Bool needs_sync = needsRenderObjectSync(entity);
            const Bool sync_completed = syncRenderObject(entity);
            if (needs_sync && !sync_completed) continue;
            m_transform_revisions[id.id] = transform.world_revision;

            if (entity.hasComponent<HierarchyComponent>()) {
                entity.getComponent<HierarchyComponent>().dirty = false;
            }
            id.dirty = false;
            mesh.dirty = false;
            if (entity.hasComponent<AnimationPoseComponent>()) {
                auto& pose = entity.getComponent<AnimationPoseComponent>();
                if (pose.dirty) {
                    mesh.skinning_matrices = pose.skinning_matrices;
                    pose.dirty = false;
                    if (!mesh.skinning_matrices.empty()) {
                        copySkinningToStaging(id.id, mesh.skinning_matrices);
                    }
                }
            }
        }

        if (!m_skinning_staging.empty()) {
            RenderCommandQueue::UpdateSkinning(m_skinning_staging);
        }

        pruneRemovedObjects(active_renderers);
    }

    UInt32 MeshRendererRunSystem::acquireSkinningSlot(const UUID& id, const UInt32 required_matrices) {
        const UInt32 capacity = required_matrices > 0 ? required_matrices : 1;
        const auto it = m_skinning_slots.find(id);
        if (it != m_skinning_slots.end()) {
            if (it->second.capacity >= capacity) {
                return it->second.offset;
            }
            releaseSkinningSlot(id);
        }
        for (Size_t i = 0; i < m_free_skinning_slots.size(); ++i) {
            if (m_free_skinning_slots[i].capacity >= capacity) {
                const SkinningSlot slot = m_free_skinning_slots[i];
                m_free_skinning_slots.erase(m_free_skinning_slots.begin() + static_cast<std::ptrdiff_t>(i));
                for (UInt32 matrix_index = 0; matrix_index < slot.capacity; ++matrix_index) {
                    m_skinning_staging[static_cast<Size_t>(slot.offset) + matrix_index] = Matrix4f(1.0f);
                }
                m_skinning_slots.emplace(id, slot);
                return slot.offset;
            }
        }
        const SkinningSlot slot{m_skinning_matrix_capacity, capacity};
        m_skinning_matrix_capacity += capacity;
        m_skinning_staging.resize(static_cast<Size_t>(m_skinning_matrix_capacity), Matrix4f(1.0f));
        m_skinning_slots.emplace(id, slot);
        return slot.offset;
    }

    void MeshRendererRunSystem::releaseSkinningSlot(const UUID& id) {
        const auto it = m_skinning_slots.find(id);
        if (it == m_skinning_slots.end()) {
            return;
        }
        m_free_skinning_slots.push_back(it->second);
        m_skinning_slots.erase(id);
    }

    void MeshRendererRunSystem::copySkinningToStaging(const UUID& id, const DynamicArray<Matrix4f>& matrices) {
        const auto it = m_skinning_slots.find(id);
        if (it == m_skinning_slots.end()) {
            return;
        }
        const SkinningSlot& slot = it->second;
        const Size_t count = std::min(matrices.size(), static_cast<Size_t>(slot.capacity));
        if (count == 0 || static_cast<Size_t>(slot.offset) + count > m_skinning_staging.size()) {
            return;
        }
        std::memcpy(m_skinning_staging.data() + slot.offset, matrices.data(), count * sizeof(Matrix4f));
    }

    bool MeshRendererRunSystem::syncRenderObject(Entity entity) {
        auto& id = entity.getComponent<IDComponent>();
        auto& mesh = entity.getComponent<MeshRendererComponent>();

        if (!needsRenderObjectSync(entity)) {
            if (needsTransformSync(entity, m_submitted_objects)) {
                RenderCommandQueue::UpdatePrimitiveTransform(id.id, buildWorldMatrix(entity));
                return true;
            }
            return false;
        }

        auto& resources = ResourceManager::Self();
        const ObjectID mesh_id = mesh.mesh.getObjectID();
        if (!mesh_id.isValid()) {
            RenderCommandQueue::RemovePrimitive(id.id);
            m_submitted_objects.erase(id.id);
            m_submitted_meshes.erase(id.id);
            releaseSkinningSlot(id.id);
            return true;
        }
        resources.requestLoad<Mesh>(mesh_id);
        Mesh* resolved = resources.findLoaded<Mesh>(mesh_id);
        if (!resolved) return false;
        const ObjectHandle mesh_handle = resolved->getHandle();

        for (const auto& material_ref : mesh.override_materials) {
            const ObjectID material_id = material_ref.getObjectID();
            if (!material_id.isValid()) continue;
            resources.requestLoad<Material>(material_id);
            if (!resources.findLoaded<Material>(material_id)) return false;
        }

        UInt32 skinning_offset = kInvalidSkinningOffset;
        if (resolved->isSkinned()) {
            UInt32 required_matrices = kDefaultSkinningMatrices;
            if (const Skeleton* skeleton = mesh.skeleton.get()) {
                if (skeleton->getNodeCount() > 0) {
                    required_matrices = static_cast<UInt32>(skeleton->getNodeCount());
                }
            }
            else if (const Skeleton* mesh_skeleton = resolved->getSkeleton().getAs<Skeleton>()) {
                if (mesh_skeleton->getNodeCount() > 0) {
                    required_matrices = static_cast<UInt32>(mesh_skeleton->getNodeCount());
                }
            }
            skinning_offset = acquireSkinningSlot(id.id, required_matrices);
        }
        else {
            releaseSkinningSlot(id.id);
        }

        auto render_object = buildRenderObject(mesh, resolved, skinning_offset);
        render_object->setUUID(id.id);
        render_object->setWorldTransform(buildWorldMatrix(entity));
        RenderCommandQueue::AddPrimitive(std::move(render_object));
        m_submitted_objects.insert(id.id);
        m_submitted_meshes[id.id] = mesh_handle;
        return true;
    }

    void MeshRendererRunSystem::pruneRemovedObjects(const UnorderedSet<UUID>& active_renderers) {
        for (auto it = m_submitted_objects.begin(); it != m_submitted_objects.end();) {
            if (active_renderers.find(*it) == active_renderers.end()) {
                RenderCommandQueue::RemovePrimitive(*it);
                m_transform_revisions.erase(*it);
                m_submitted_meshes.erase(*it);
                releaseSkinningSlot(*it);
                it = m_submitted_objects.erase(it);
                continue;
            }
            ++it;
        }
    }

    bool MeshRendererRunSystem::needsRenderObjectSync(Entity entity) const {
        const auto& id = entity.getComponent<IDComponent>();
        const auto& mesh = entity.getComponent<MeshRendererComponent>();
        auto& resources = ResourceManager::Self();
        const ObjectID mesh_id = mesh.mesh.getObjectID();
        if (!mesh_id.isValid()) {
            return m_submitted_objects.contains(id.id) || id.dirty || mesh.dirty;
        }
        resources.requestLoad<Mesh>(mesh_id);
        Mesh* loaded_mesh = resources.findLoaded<Mesh>(mesh_id);
        const ObjectHandle mesh_handle = loaded_mesh ? loaded_mesh->getHandle() : ObjectHandle{};
        const auto submitted_mesh = m_submitted_meshes.find(id.id);
        if (mesh_id.isValid()) {
            for (const auto& material_ref : mesh.override_materials) {
                const ObjectID material_id = material_ref.getObjectID();
                if (!material_id.isValid()) continue;
                resources.requestLoad<Material>(material_id);
                if (!resources.findLoaded<Material>(material_id)) return true;
            }
        }
        return !m_submitted_objects.contains(id.id) ||
            submitted_mesh == m_submitted_meshes.end() ||
            submitted_mesh->second != mesh_handle ||
            id.dirty ||
            mesh.dirty;
    }

    bool MeshRendererRunSystem::needsTransformSync(Entity entity, const UnorderedSet<UUID>& submitted) const {
        const auto& id = entity.getComponent<IDComponent>();
        const auto& transform = entity.getComponent<TransformComponent>();
        const bool hierarchy_dirty = entity.hasComponent<HierarchyComponent>() && entity.getComponent<HierarchyComponent>().dirty;

        const auto revision_it = m_transform_revisions.find(id.id);
        return submitted.contains(id.id) &&
            (revision_it == m_transform_revisions.end() ||
             revision_it->second != transform.world_revision || hierarchy_dirty);
    }

    Matrix4f MeshRendererRunSystem::buildWorldMatrix(Entity entity) {
        return entity.getComponent<TransformComponent>().world_matrix;
    }

    Scope<PrimitiveRenderObject> MeshRendererRunSystem::buildRenderObject(const MeshRendererComponent& mesh, const Mesh* resolved_mesh, const UInt32 skinning_offset) {
        auto render_object = create_scope<StaticMeshRenderObject>();
        render_object->setMesh(resolved_mesh, mesh.section_index);

        DynamicArray<ObjectHandle> override_materials{};
        override_materials.reserve(mesh.override_materials.size());
        for (const auto& override_material : mesh.override_materials) {
            const auto* material = ResourceManager::Self().findLoaded<Material>(override_material.getObjectID());
            override_materials.push_back(material ? material->getHandle() : ObjectHandle{});
        }
        render_object->setOverrideMaterials(override_materials);
        render_object->setMobility(mesh.mobility);
        render_object->setVisible(mesh.visible);
        render_object->setCastShadow(mesh.cast_shadow);
        render_object->setSkinningOffset(skinning_offset);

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

} // dodoe
