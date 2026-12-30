// do@Redlive

#include "sprite_renderer_run_sys.h"

#include "runtime/core/context/system_context.h"
#include "runtime/function/render/render_command_queue.h"
#include "runtime/function/render/pixel2d/sprite_manager.h"
#include "runtime/function/render/render_pipeline/renderer.h"
#include "runtime/function/render/render_scene/sprite_render_object.h"
#include "runtime/resource/resource_manager.h"
#include "runtime/resource/file/file_id.h"

#include "runtime/core/math/math.h"

namespace dodoe {

    SpriteRendererRunSystem::~SpriteRendererRunSystem() = default;

    SystemAccess SpriteRendererRunSystem::getAccess() const {
        return SystemAccessBuilder{}
            .readsComponents<IDComponent, TransformComponent, SpriteRendererComponent, ActiveComponent, HierarchyComponent>()
            .build();
    }

    void SpriteRendererRunSystem::update(Registry& reg, float dt) {
        (void)dt;

        // Check activity before fetching the other components of a pooled sprite.
        auto sprites = reg.raw().view<SpriteRendererComponent>();
        auto& ids = reg.raw().storage<IDComponent>();
        const auto& transforms = reg.raw().storage<TransformComponent>();
        const auto& active = reg.raw().storage<ActiveComponent>();
        const auto& hierarchy = reg.raw().storage<HierarchyComponent>();
        ++m_scan;
        const UInt64 previous_revision = m_sprite_metadata_revision;
        m_sprite_metadata_revision = SpriteManager::MetadataRevision();
        Size_t seen = 0;
#if defined(DODOE_TRACY_ENABLED) && DODOE_TRACY_ENABLED
        Size_t active_count = 0;
        Size_t submitted = 0;
#endif
        {
            DO_PROFILE_SCOPE_CATEGORY("SpriteRendererRunSystem::scanAndSync", "ecs");
            for (const auto handle : sprites) {
                if (active.contains(handle) && !active.get(handle).isActiveSelf()) continue;
                if (!ids.contains(handle) || !transforms.contains(handle)) continue;
                if (hierarchy.contains(handle)) {
                    const Entity parent = hierarchy.get(handle).parent;
                    if (parent.valid() && !Entity::activeInHierarchy(reg, parent)) continue;
                }
#if defined(DODOE_TRACY_ENABLED) && DODOE_TRACY_ENABLED
                ++active_count;
#endif
                auto& id = ids.get(handle);
                const auto& transform = transforms.get(handle);
                auto& sr = sprites.get<SpriteRendererComponent>(handle);
                const UInt32 sorting_key = MakeSpriteSortingKey(sr.sorting_layer, sr.order_in_layer);
                const auto it = m_submitted_sprites.find(id.id);
                if (it != m_submitted_sprites.end()) {
                    auto& cached = it->second;
                    if (cached.last_seen != m_scan) ++seen;
                    cached.last_seen = m_scan;
                    if (!id.dirty && !sr.dirty && cached.transform_revision == transform.world_revision &&
                        cached.sorting_key == sorting_key && cached.depth == sr.depth) {
                        if (previous_revision == m_sprite_metadata_revision) continue;
                        const auto* animated = sr.animation_sprite_override.getAs<Sprite>();
                        const auto& atlas = animated ? animated->getID().asset_id : sr.sprite.getObjectID().asset_id;
                        if (!SpriteManager::AtlasChangedSince(atlas, previous_revision)) continue;
                    }
                }

                // Keep the last submission alive while a replacement asset is loading.
                if (!syncSpriteRenderer(id.id, transform, sr, sorting_key)) continue;
                const SubmittedSprite state{m_scan, transform.world_revision, sorting_key, sr.depth};
                if (it == m_submitted_sprites.end()) {
                    m_submitted_sprites.emplace(id.id, state);
                    ++seen;
                } else {
                    it->second = state;
                }
                id.dirty = false;
                sr.dirty = false;
#if defined(DODOE_TRACY_ENABLED) && DODOE_TRACY_ENABLED
                ++submitted;
#endif
            }
        }

        DO_PROFILE_COUNTER("Sprites active", active_count);
        DO_PROFILE_COUNTER("Sprites submitted", submitted);
        if (seen != m_submitted_sprites.size()) pruneRemovedSprites();
    }

    bool SpriteRendererRunSystem::syncSpriteRenderer(UUID id, const TransformComponent& transform,
                                                     const SpriteRendererComponent& sr, UInt32 sorting_key) {
        UInt32 flags = 0;
        if (sr.flip) {
            flags |= kSpriteFlagFlipX;
        }

        Sprite* resolved = sr.animation_sprite_override.getAs<Sprite>();
        ObjectHandle sprite_handle = sr.animation_sprite_override;
        if (!resolved) {
            const ObjectID sprite_id = sr.sprite.getObjectID();
            if (sprite_id.isValid()) {
                auto& resources = ResourceManager::Self();
                resolved = resources.findLoaded<Sprite>(sprite_id);
                if (!resolved) {
                    resources.requestLoad<Sprite>(sprite_id);
                    return false;
                }
                sprite_handle = resolved->getHandle();
            }
        }

        auto sprite_object = create_scope<SpriteRenderObject>();
        sprite_object->setUUID(id);
        Matrix4f world = transform.world_matrix;
        if (resolved) {
            sprite_object->setSprite(sprite_handle);
            const Vector2f natural = resolved->getNaturalSize();
            world = Math::Scale(world, Vector3f(natural.x, natural.y, 1.0f));
        } else {
            sprite_object->setUVRect(0.0f, 0.0f, 1.0f, 1.0f);
        }
        // Pivot is an offset from the quad centre in units of its natural size.
        sprite_object->setWorldTransform(Math::Translate(world, Vector3f(-sr.pivot.x, -sr.pivot.y, 0.0f)));

        sprite_object->setColor(sr.color.to_rgba32());
        sprite_object->setSortingKey(sorting_key);
        sprite_object->setPositionZ(transform.world_matrix[3].z + sr.depth);
        sprite_object->setFlags(flags);
        sprite_object->setVisible(true);

        RenderCommandQueue::AddSprite(std::move(sprite_object));
        return true;
    }

    void SpriteRendererRunSystem::pruneRemovedSprites() {
        DO_PROFILE_SCOPE_CATEGORY("SpriteRendererRunSystem::pruneRemovedSprites", "ecs");
        for (auto it = m_submitted_sprites.begin(); it != m_submitted_sprites.end();) {
            if (it->second.last_seen != m_scan) {
                RenderCommandQueue::RemoveSprite(it->first);
                it = m_submitted_sprites.erase(it);
            } else {
                ++it;
            }
        }
    }

} // dodoe
