// do@Redlive

#pragma once

#include "primitive_render_object.h"

namespace dodoe {

    struct InstancedMeshRenderInstanceData {
        Matrix4f transform{1.0f};
        Vector4f color_tint{1.0f, 1.0f, 1.0f, 1.0f};
        Vector4f params{0.0f};
    };

    class InstancedMeshRenderObject : public PrimitiveRenderObject {
    protected:
        DynamicArray<InstancedMeshRenderInstanceData> m_instances{};
        virtual void onInstancesChanged() { }

    public:
        [[nodiscard]] RenderObjectType getRenderObjectType() const override { return RenderObjectType::InstancedMesh; }
        void setInstances(const DynamicArray<InstancedMeshRenderInstanceData>& instances) {
            m_instances = instances;
            onInstancesChanged();
        }
        [[nodiscard]] const DynamicArray<InstancedMeshRenderInstanceData>& getInstances() const { return m_instances; }

        [[nodiscard]] UInt32 getInstanceCount() const override;
        void appendInstanceSceneData(DynamicArray<InstanceSceneData>& out_instance_scene_data, const Matrix4f& world_transform) const override;
        [[nodiscard]] RenderObjectDirtyFlags diff(const RenderObject& previous) const override;
        [[nodiscard]] DynamicArray<MeshBatch> buildMeshBatches(
            RenderId primitive_id,
            const DynamicArray<ObjectHandle>& resolved_materials,
            UInt32 first_instance) const override;
        [[nodiscard]] PrimitiveSceneInfo buildSceneInfo(
            RenderId primitive_id,
            const Matrix4f& world_transform,
            const Vector3f& bounds_min,
            const Vector3f& bounds_max) const override;

    private:
        void computeLocalBounds(Vector3f& out_bounds_min, Vector3f& out_bounds_max) const;
    };

} // namespace dodoe