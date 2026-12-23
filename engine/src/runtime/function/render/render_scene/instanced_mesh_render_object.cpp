// do@Redlive

#include "instanced_mesh_render_object.h"

#include "runtime/core/math/math.h"
#include "runtime/function/render/mesh_draw/mesh.h"

#include <limits>

namespace dodoe {

    namespace {
        void ExpandBounds(const Vector3f& point, Vector3f& bounds_min, Vector3f& bounds_max) {
            bounds_min = Math::Min(bounds_min, point);
            bounds_max = Math::Max(bounds_max, point);
        }
    }

    UInt32 InstancedMeshRenderObject::getInstanceCount() const {
        const auto* lod = activeLOD();
        return lod && lod->isValid() ? static_cast<UInt32>(m_instances.size()) : 0u;
    }

    void InstancedMeshRenderObject::appendInstanceSceneData(
        DynamicArray<InstanceSceneData>& out_instance_scene_data,
        const Matrix4f& world_transform) const
    {
        const UInt32 instance_count = getInstanceCount();
        out_instance_scene_data.reserve(out_instance_scene_data.size() + instance_count);
        for (Size_t index = 0; index < instance_count; ++index) {
            const auto& instance = m_instances[index];
            InstanceSceneData scene_instance{};
            scene_instance.model = world_transform * instance.transform;
            scene_instance.prev_model = scene_instance.model;
            scene_instance.color_tint = instance.color_tint;
            scene_instance.params = instance.params;
            out_instance_scene_data.push_back(scene_instance);
        }
    }

    RenderObjectDirtyFlags InstancedMeshRenderObject::diff(const RenderObject& previous) const {
        const RenderObjectDirtyFlags base_dirty_flags = PrimitiveRenderObject::diff(previous);
        if (getRenderObjectType() != previous.getRenderObjectType()) return base_dirty_flags;

        const auto& previous_instanced = static_cast<const InstancedMeshRenderObject&>(previous);
        if (m_instances.size() != previous_instanced.m_instances.size()) {
            return base_dirty_flags | RenderObjectDirtyFlags::ProxyData;
        }
        for (Size_t index = 0; index < m_instances.size(); ++index) {
            const auto& current = m_instances[index];
            const auto& old = previous_instanced.m_instances[index];
            if (current.transform != old.transform || current.color_tint != old.color_tint || current.params != old.params) {
                return base_dirty_flags | RenderObjectDirtyFlags::ProxyData;
            }
        }
        return base_dirty_flags;
    }

    DynamicArray<MeshBatch> InstancedMeshRenderObject::buildMeshBatches(
        const RenderId primitive_id,
        const DynamicArray<ObjectHandle>& resolved_materials,
        const UInt32 first_instance) const
    {
        (void)resolved_materials;
        DynamicArray<MeshBatch> batches{};
        const auto* lod = activeLOD();
        const UInt32 instance_count = getInstanceCount();
        if (!lod || !lod->isValid() || instance_count == 0) return batches;

        Vector3f bounds_min(0.0f);
        Vector3f bounds_max(0.0f);
        computeLocalBounds(bounds_min, bounds_max);
        batches.reserve(lod->sub_meshes.size());
        for (Size_t section_index = 0; section_index < lod->sub_meshes.size(); ++section_index) {
            if (m_section_index >= 0 && static_cast<Int32>(section_index) != m_section_index) continue;
            const auto& mesh_section = lod->sub_meshes[section_index];
            MeshBatch batch{};
            batch.setPrimitiveId(primitive_id);
            batch.setMaterialIndex(static_cast<UInt32>(section_index));
            batch.setRelevant(MeshPassType::Opaque, m_visible && !m_transparent);
            batch.setRelevant(MeshPassType::Transparent, m_visible && m_transparent);
            batch.setRelevant(MeshPassType::Shadow, m_visible && m_cast_shadow && !m_transparent);
            batch.setCustomBounds(bounds_min, bounds_max);
            if (mesh_section.index_count > 0) {
                MeshBatchElement element{};
                element.index_count = mesh_section.index_count;
                element.index_offset = mesh_section.index_offset;
                element.vertex_offset = mesh_section.vertex_offset;
                element.section_index = mesh_section.section_index;
                element.uses_instance_range = true;
                element.first_instance = first_instance;
                element.instance_count = instance_count;
                element.vertex_buffer = lod->buffers.vertex_buffer;
                element.index_buffer = lod->buffers.index_buffer;
                batch.addElement(std::move(element));
            }
            batches.push_back(std::move(batch));
        }
        return batches;
    }

    PrimitiveSceneInfo InstancedMeshRenderObject::buildSceneInfo(
        const RenderId primitive_id,
        const Matrix4f& world_transform,
        const Vector3f& bounds_min,
        const Vector3f& bounds_max) const
    {
        (void)bounds_min;
        (void)bounds_max;
        Vector3f local_bounds_min(0.0f);
        Vector3f local_bounds_max(0.0f);
        computeLocalBounds(local_bounds_min, local_bounds_max);
        return PrimitiveRenderObject::buildSceneInfo(primitive_id, world_transform, local_bounds_min, local_bounds_max);
    }

    void InstancedMeshRenderObject::computeLocalBounds(Vector3f& out_bounds_min, Vector3f& out_bounds_max) const {
        const auto* lod = activeLOD();
        if (!m_mesh || !lod || !lod->isValid() || m_instances.empty()) {
            out_bounds_min = Vector3f(0.0f);
            out_bounds_max = Vector3f(0.0f);
            return;
        }

        const Vector3f mesh_min = m_mesh->getBoundsMin();
        const Vector3f mesh_max = m_mesh->getBoundsMax();
        out_bounds_min = Vector3f(std::numeric_limits<Float>::max());
        out_bounds_max = Vector3f(std::numeric_limits<Float>::lowest());
        for (const auto& instance : m_instances) {
            for (UInt32 corner = 0; corner < 8; ++corner) {
                const Vector3f point(
                    (corner & 1u) ? mesh_max.x : mesh_min.x,
                    (corner & 2u) ? mesh_max.y : mesh_min.y,
                    (corner & 4u) ? mesh_max.z : mesh_min.z);
                const Vector3f transformed(instance.transform * Vector4f(point, 1.0f));
                ExpandBounds(transformed, out_bounds_min, out_bounds_max);
            }
        }
    }

} // namespace dodoe