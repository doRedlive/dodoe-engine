#include "transform_update_run_sys.h"

#include "runtime/core/math/math.h"
#include "runtime/function/world/components.h"
#include "runtime/function/world/scene.h"

#include <algorithm>

namespace dodoe {

    TransformUpdateRunSystem::~TransformUpdateRunSystem() = default;

    SystemAccess TransformUpdateRunSystem::getAccess() const {
        return SystemAccessBuilder{}
            .readsComponents<TransformComponent, HierarchyComponent>()
            .writesComponents<TransformComponent, HierarchyComponent>()
            .build();
    }

    Matrix4f TransformUpdateRunSystem::buildLocalMatrix(const TransformComponent& transform) {
        Matrix4f local(1.0f);
        local = Math::Translate(local, transform.position);
        if (transform.rotation.x != 0.0f)
            local = Math::Rotate(local, Math::Radians(transform.rotation.x), Vector3f(1.0f, 0.0f, 0.0f));
        if (transform.rotation.y != 0.0f)
            local = Math::Rotate(local, Math::Radians(transform.rotation.y), Vector3f(0.0f, 1.0f, 0.0f));
        if (transform.rotation.z != 0.0f)
            local = Math::Rotate(local, Math::Radians(transform.rotation.z), Vector3f(0.0f, 0.0f, 1.0f));
        local = Math::Scale(local, transform.scale);
        return local;
    }

    void TransformUpdateRunSystem::update(Registry& reg, float dt) {
        (void)dt;

        if (!m_initialized) {
            reg.markAllTransformsDirty();
            m_initialized = true;
        }

        const DynamicArray<Entity> dirty_entities = reg.dirtyTransformEntities();
        DO_PROFILE_COUNTER("Transforms dirty", dirty_entities.size());
        if (!dirty_entities.empty()) {
            DynamicArray<Entity> roots;
            {
                DO_PROFILE_SCOPE_CATEGORY("TransformUpdateRunSystem::findRoots", "ecs");
                roots.reserve(dirty_entities.size());
                // The registry already deduplicates the queue. A queued parent will
                // traverse this subtree, so only the top of each dirty chain is a root.
                for (const Entity entity : dirty_entities) {
                    if (!reg.all_of<TransformComponent>(entity)) continue;
                    if (const auto* hierarchy = reg.try_get<HierarchyComponent>(entity)) {
                        const Entity parent = hierarchy->parent;
                        if (parent.valid() && reg.isTransformQueued(parent.handle()) &&
                            reg.valid(parent) && reg.all_of<TransformComponent>(parent)) continue;
                    }
                    roots.push_back(entity);
                }
            }

            {
                DO_PROFILE_SCOPE_CATEGORY("TransformUpdateRunSystem::updateRoots", "ecs");
                for (const Entity root : roots) {
                    updateRoot(reg, root);
                }
            }
        }
        reg.clearTransformDirtyQueue();

#if !defined(DODOE_SHIPPING) || !DODOE_SHIPPING
        validateCache(reg);
#endif
    }

    void TransformUpdateRunSystem::updateRoot(Registry& reg, const Entity root) {
        if (!reg.valid(root) || !reg.all_of<TransformComponent>(root)) {
            return;
        }

        struct WorkItem {
            Entity entity{};
            Matrix4f parent_world{1.0f};
            UInt32 parent_revision{0};
            Size_t depth{0};
        };

        Matrix4f parent_world(1.0f);
        UInt32 parent_revision = 0;
        Size_t parent_depth = 0;

        auto* root_hierarchy = reg.try_get<HierarchyComponent>(root);
        if (root_hierarchy) {
            const Entity parent = root_hierarchy->parent;
            if (parent.valid() && reg.valid(parent) && reg.all_of<TransformComponent>(parent)) {
                const auto& parent_transform = parent.getComponent<TransformComponent>();
                parent_world = parent_transform.world_matrix;
                parent_revision = parent_transform.world_revision;
                parent_depth = 1;
            }
        }

        auto update_matrix = [this, &reg](const WorkItem& item) -> const TransformComponent& {
            auto& transform = reg.get<TransformComponent>(item.entity);
            transform.world_matrix = item.parent_world * buildLocalMatrix(transform);
            transform.parent_world_revision = item.parent_revision;
            if (++m_world_revision == 0) m_world_revision = 1;
            transform.world_revision = m_world_revision;
            transform.dirty = false;
            return transform;
        };

        const WorkItem first{root, parent_world, parent_revision, parent_depth};
        if (!root_hierarchy || root_hierarchy->children.empty()) {
            update_matrix(first);
            if (root_hierarchy) root_hierarchy->dirty = false;
            return;
        }

        DynamicArray<WorkItem> pending{first};
        UnorderedSet<entt::entity> visited;
        for (Size_t cursor = 0; cursor < pending.size(); ++cursor) {
            const WorkItem item = pending[cursor];
            if (!reg.valid(item.entity) || !reg.all_of<TransformComponent>(item.entity) ||
                !visited.insert(item.entity.handle()).second) continue;
            if (item.depth > kMaxHierarchyDepth) {
                DO_WARN("Transform hierarchy depth exceeded {}", kMaxHierarchyDepth);
                continue;
            }

            const auto& transform = update_matrix(item);
            auto* hierarchy = reg.try_get<HierarchyComponent>(item.entity);
            if (!hierarchy) continue;
            hierarchy->dirty = false;
            for (const Entity child : hierarchy->children) {
                if (!child.valid() || !reg.valid(child)) {
                    continue;
                }
                pending.push_back(WorkItem{child, transform.world_matrix, transform.world_revision, item.depth + 1});
            }
        }
    }

    void TransformUpdateRunSystem::validateCache(Registry& reg) {
        DO_PROFILE_SCOPE_CATEGORY("TransformUpdateRunSystem::validateCache", "ecs");
        // Spread one full validation pass over 60 updates instead of stalling one frame.
        const auto& transforms = reg.raw().storage<TransformComponent>();
        const Size_t size = transforms.size();
        const Size_t budget = (size + 59) / 60;
        const auto* hierarchies = static_cast<const Registry&>(reg).raw().storage<HierarchyComponent>();
        const TransformComponent* chain[kMaxHierarchyDepth];
        for (Size_t i = 0; i < budget; ++i) {
            if (m_validation_cursor >= size) m_validation_cursor = 0;
            const Entity entity(reg.scene_context, transforms.data()[m_validation_cursor++]);
            if (!reg.valid(entity)) continue;

            Size_t depth = 0;
            auto current = entity.handle();
            while (depth < kMaxHierarchyDepth && transforms.contains(current)) {
                const auto* transform = &transforms.get(current);
                if (std::find(chain, chain + depth, transform) != chain + depth) break;
                chain[depth++] = transform;
                if (!hierarchies || !hierarchies->contains(current)) break;
                const auto parent = hierarchies->get(current).parent;
                if (!parent.valid() || !reg.valid(parent)) break;
                current = parent.handle();
            }
            if (!depth) continue;

            Matrix4f expected(1.0f);
            for (Size_t index = depth; index > 0; --index) {
                expected = expected * buildLocalMatrix(*chain[index - 1]);
            }
            const auto& actual = chain[0]->world_matrix;
            if (expected != actual) {
                DO_WARN("Transform world matrix cache mismatch for entity {}", static_cast<UInt32>(entity));
                reg.markTransformDirty(entity);
                break;
            }
        }
    }

} // namespace dodoe
