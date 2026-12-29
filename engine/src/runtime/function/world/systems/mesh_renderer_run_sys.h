// do@Redlive

#pragma once

#include "dopch.h"

#include "system.h"
#include "../components.h"
#include "runtime/function/render/render_scene/primitive_render_object.h"

namespace dodoe {

    class Mesh;

    class MeshRendererRunSystem : public System {
        struct SkinningSlot {
            UInt32 offset{0};
            UInt32 capacity{0};
        };
        UnorderedSet<UUID> m_submitted_objects{};
        UnorderedMap<UUID, ObjectHandle> m_submitted_meshes{};
        UnorderedMap<UUID, UInt32> m_transform_revisions{};
        UnorderedMap<UUID, SkinningSlot> m_skinning_slots{};
        DynamicArray<SkinningSlot> m_free_skinning_slots{};
        UInt32 m_skinning_matrix_capacity{0};
        DynamicArray<Matrix4f> m_skinning_staging{};

    public:
        ~MeshRendererRunSystem() override;

        [[nodiscard]] SystemAccess getAccess() const override;
        void update(Registry& reg, float dt) override;

    private:
        bool syncRenderObject(Entity entity);
        void pruneRemovedObjects(const UnorderedSet<UUID>& active_renderers);
        [[nodiscard]] UInt32 acquireSkinningSlot(const UUID& id, UInt32 required_matrices);
        void releaseSkinningSlot(const UUID& id);
        void copySkinningToStaging(const UUID& id, const DynamicArray<Matrix4f>& matrices);

        [[nodiscard]] bool needsRenderObjectSync(Entity entity) const;
        [[nodiscard]] bool needsTransformSync(Entity entity, const UnorderedSet<UUID>& submitted) const;
        [[nodiscard]] static Matrix4f buildWorldMatrix(Entity entity);
        [[nodiscard]] static Scope<PrimitiveRenderObject> buildRenderObject(const MeshRendererComponent& mesh, const Mesh* resolved_mesh, UInt32 skinning_offset);
    };

} // dodoe
