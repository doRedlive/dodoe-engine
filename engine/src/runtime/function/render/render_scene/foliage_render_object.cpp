// do@Redlive

#include "foliage_render_object.h"

#include "runtime/core/math/math.h"

namespace dodoe {

    namespace {
        struct ClusterKey {
            Int32 x{0};
            Int32 z{0};

            Bool operator==(const ClusterKey& other) const {
                return x == other.x && z == other.z;
            }
        };

        struct ClusterKeyHasher {
            Size_t operator()(const ClusterKey& key) const {
                return (static_cast<Size_t>(static_cast<UInt32>(key.x)) << 32) ^ static_cast<Size_t>(static_cast<UInt32>(key.z));
            }
        };

        struct ClusterBuildEntry {
            FoliageRenderObject::Cluster cluster{};
            DynamicArray<InstancedMeshRenderInstanceData> instances{};
        };

        Int32 computeClusterCoordinate(const Float value, const Float cluster_size) {
            return static_cast<Int32>(std::floor(value / cluster_size));
        }

        Matrix4f BuildLocalMatrix(const Vector3f& translation, const Vector3f& rotation, const Vector3f& scale) {
            Matrix4f model(1.0f);
            model = Math::Translate(model, translation);
            model = Math::Rotate(model, Math::Radians(rotation.x), Vector3f(1.0f, 0.0f, 0.0f));
            model = Math::Rotate(model, Math::Radians(rotation.y), Vector3f(0.0f, 1.0f, 0.0f));
            model = Math::Rotate(model, Math::Radians(rotation.z), Vector3f(0.0f, 0.0f, 1.0f));
            model = Math::Scale(model, scale);
            return model;
        }

    } // namespace

    void FoliageRenderObject::applyType(const FoliageRenderType& type) {
        setMesh(type.mesh);
        setOverrideMaterials(type.override_materials);
        setMobility(type.mobility);
        setVisible(type.visible);
        setCastShadow(type.cast_shadow);
        setInstanceBoundsExtent(type.instance_bounds_extent);
    }

    void FoliageRenderObject::setInstanceBoundsExtent(const Vector3f& instance_bounds_extent) {
        m_instance_bounds_extent = instance_bounds_extent;
        rebuildClusters();
    }

    void FoliageRenderObject::setInstances(const DynamicArray<FoliageRenderInstanceData>& instances) {
        DynamicArray<InstancedMeshRenderInstanceData> shared_instances;
        shared_instances.reserve(instances.size());
        for (const auto& foliage_instance : instances) {
            InstancedMeshRenderInstanceData instance{};
            instance.transform = BuildLocalMatrix(foliage_instance.position, foliage_instance.rotation, foliage_instance.scale);
            instance.color_tint = foliage_instance.color_tint;
            instance.params = Vector4f(foliage_instance.wind_phase, foliage_instance.variation, 1.0f, 1.0f);
            shared_instances.push_back(instance);
        }
        InstancedMeshRenderObject::setInstances(shared_instances);
    }

    RenderObjectDirtyFlags FoliageRenderObject::diff(const RenderObject& previous) const {
        const RenderObjectDirtyFlags base_dirty_flags = InstancedMeshRenderObject::diff(previous);
        if (getRenderObjectType() != previous.getRenderObjectType()) return base_dirty_flags;

        const auto& previous_foliage = static_cast<const FoliageRenderObject&>(previous);
        if (m_instance_bounds_extent != previous_foliage.m_instance_bounds_extent) {
            return base_dirty_flags | RenderObjectDirtyFlags::ProxyData;
        }
        return base_dirty_flags;
    }

    DynamicArray<MeshBatch> FoliageRenderObject::buildMeshBatches(
        const RenderId primitive_id,
        const DynamicArray<ObjectHandle>& resolved_materials,
        const UInt32 first_instance) const
    {
        (void)resolved_materials;
        const auto* lod = activeLOD();
        if (m_instances.empty() || !lod || !lod->isValid()) {
            return {};
        }

        DynamicArray<MeshBatch> batches{};
        batches.reserve(lod->sub_meshes.size() * (m_clusters.empty() ? 1 : m_clusters.size()));
        DynamicArray<Cluster> fallback_clusters{};
        if (m_clusters.empty()) {
            fallback_clusters.push_back(Cluster{0, static_cast<UInt32>(m_instances.size()), -m_instance_bounds_extent, m_instance_bounds_extent});
        }
        const DynamicArray<Cluster>& clusters = m_clusters.empty() ? fallback_clusters : m_clusters;

        for (Size_t section_index = 0; section_index < lod->sub_meshes.size(); section_index++) {
            const auto& mesh_section = lod->sub_meshes[section_index];
            if (mesh_section.index_count == 0) {
                continue;
            }

            for (const auto& cluster : clusters) {
                if (cluster.instance_count == 0) {
                    continue;
                }

                MeshBatchElement element{};
                element.index_count = mesh_section.index_count;
                element.index_offset = mesh_section.index_offset;
                element.vertex_offset = mesh_section.vertex_offset;
                element.section_index = static_cast<UInt32>(section_index);
                element.uses_instance_range = true;
                element.first_instance = first_instance + cluster.first_instance;
                element.instance_count = cluster.instance_count;
                element.vertex_buffer = lod->buffers.vertex_buffer;
                element.index_buffer = lod->buffers.index_buffer;

                MeshBatch batch{};
                batch.setPrimitiveId(primitive_id);
                batch.setMaterialIndex(static_cast<UInt32>(section_index));
                batch.setRelevant(MeshPassType::Opaque, m_visible && !m_transparent);
                batch.setRelevant(MeshPassType::Transparent, m_visible && m_transparent);
                batch.setRelevant(MeshPassType::Shadow, m_visible && m_cast_shadow && !m_transparent);
                batch.setCustomBounds(cluster.bounds_min, cluster.bounds_max);
                batch.addElement(std::move(element));
                batches.push_back(std::move(batch));
            }
        }
        return batches;
    }

    void FoliageRenderObject::rebuildClusters() {
        m_clusters.clear();
        if (m_instances.empty()) {
            return;
        }

        const Float cluster_size_x = (std::max)(m_cluster_grid_size.x, 1.0f);
        const Float cluster_size_z = (std::max)(m_cluster_grid_size.y, 1.0f);
        std::unordered_map<ClusterKey, ClusterBuildEntry, ClusterKeyHasher> cluster_map{};
        cluster_map.reserve(m_instances.size());

        for (const auto& instance : m_instances) {
            const Vector3f position(instance.transform[3]);
            const Matrix3f linear(instance.transform);
            const Matrix3f abs_linear(Math::Abs(linear[0]), Math::Abs(linear[1]), Math::Abs(linear[2]));
            const Vector3f extent = abs_linear * m_instance_bounds_extent;
            ClusterKey key{
                computeClusterCoordinate(position.x, cluster_size_x),
                computeClusterCoordinate(position.z, cluster_size_z)
            };
            auto& entry = cluster_map[key];
            const Vector3f instance_min = position - extent;
            const Vector3f instance_max = position + extent;
            if (entry.instances.empty()) {
                entry.cluster.bounds_min = instance_min;
                entry.cluster.bounds_max = instance_max;
            } else {
                entry.cluster.bounds_min = Vector3f(
                    (std::min)(entry.cluster.bounds_min.x, instance_min.x),
                    (std::min)(entry.cluster.bounds_min.y, instance_min.y),
                    (std::min)(entry.cluster.bounds_min.z, instance_min.z)
                );
                entry.cluster.bounds_max = Vector3f(
                    (std::max)(entry.cluster.bounds_max.x, instance_max.x),
                    (std::max)(entry.cluster.bounds_max.y, instance_max.y),
                    (std::max)(entry.cluster.bounds_max.z, instance_max.z)
                );
            }
            entry.instances.push_back(instance);
        }

        DynamicArray<ClusterBuildEntry> ordered_clusters{};
        ordered_clusters.reserve(cluster_map.size());
        for (auto& [key, entry] : cluster_map) {
            (void)key;
            ordered_clusters.push_back(std::move(entry));
        }
        std::sort(ordered_clusters.begin(), ordered_clusters.end(), [](const ClusterBuildEntry& lhs, const ClusterBuildEntry& rhs) {
            const Float lhs_key = lhs.cluster.bounds_min.x + lhs.cluster.bounds_min.z;
            const Float rhs_key = rhs.cluster.bounds_min.x + rhs.cluster.bounds_min.z;
            return lhs_key < rhs_key;
        });

        DynamicArray<InstancedMeshRenderInstanceData> ordered_instances{};
        ordered_instances.reserve(m_instances.size());
        UInt32 first_instance = 0;
        for (auto& entry : ordered_clusters) {
            entry.cluster.first_instance = first_instance;
            entry.cluster.instance_count = static_cast<UInt32>(entry.instances.size());
            first_instance += entry.cluster.instance_count;
            for (auto& instance : entry.instances) {
                ordered_instances.push_back(std::move(instance));
            }
            m_clusters.push_back(entry.cluster);
        }

        m_instances = std::move(ordered_instances);
    }

} // dodoe
