#pragma once

#include "dopch.h"

#include "system.h"
#include "../components.h"
#include "runtime/function/render/render_scene/primitive_render_object.h"

namespace dodoe {

    class Mesh;

    class InstancedMeshRendererRunSystem : public System {
        UnorderedSet<UUID> m_submitted_objects{};
        UnorderedMap<UUID, ObjectHandle> m_submitted_meshes{};
        UnorderedMap<UUID, UInt32> m_transform_revisions{};

    public:
        ~InstancedMeshRendererRunSystem() override;

        [[nodiscard]] SystemAccess getAccess() const override;
        void update(Registry& reg, float dt) override;

    private:
        bool syncRenderObject(Entity entity);
        void pruneRemovedObjects(const UnorderedSet<UUID>& active_objects);

        [[nodiscard]] bool needsRenderObjectSync(Entity entity) const;
        [[nodiscard]] static Matrix4f buildLocalMatrix(const InstancedMeshRendererInstance& instance);
        [[nodiscard]] static Scope<PrimitiveRenderObject> buildRenderObject(
            const InstancedMeshRendererComponent& component, const Mesh* resolved_mesh);
    };

} // namespace dodoe
