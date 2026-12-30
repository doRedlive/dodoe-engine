// do@Redlive

#include "sprite_manager.h"

#include "runtime/core/utils/common.h"
#include "runtime/resource/asset/importer/import_settings_io.h"
#include "runtime/resource/asset/types/texture_asset.h"
#include "runtime/resource/resource_manager.h"

namespace dodoe {

    Scope<Sprite> SpriteManager::s_fallback{};
    UnorderedMap<InstanceID, Scope<Sprite>> SpriteManager::s_sprite_manager{};
    UnorderedMap<ObjectID, Sprite*> SpriteManager::s_sprite_by_ref{};
    UInt64 SpriteManager::s_metadata_revision{0};
    UnorderedMap<UUID, UInt64> SpriteManager::s_atlas_revisions{};

    void SpriteManager::CreateFallback() {
        auto sprite_scope = create_scope<Sprite>(ObjectID{UUID(0), kFallbackObjectLocalId});
        Sprite* sprite = sprite_scope.get();
        sprite->setUVRect(0.0f, 0.0f, 1.0f, 1.0f);
        sprite->setPixelsPerUnit(kDefaultPixelsPerUnit);
        s_fallback = std::move(sprite_scope);
    }

    void SpriteManager::Initialize() {
        (void)GetFallback();
    }

    static void ApplySpriteMetadata(Sprite& sprite, const SpriteMeta& sprite_meta) {
        Float u0 = 0.0f;
        Float v0 = 0.0f;
        Float u1 = 1.0f;
        Float v1 = 1.0f;

        const auto* texture = sprite.getTexture().getAs<Texture2D>();
        if (texture && texture->getWidth() > 0 && texture->getHeight() > 0) {
            u0 = sprite_meta.slice_left / static_cast<Float>(texture->getWidth());
            u1 = sprite_meta.slice_right / static_cast<Float>(texture->getWidth());
            v0 = sprite_meta.slice_bottom / static_cast<Float>(texture->getHeight());
            v1 = sprite_meta.slice_top / static_cast<Float>(texture->getHeight());
        }

        sprite.setUVRect(u0, v0, u1, v1);
        sprite.setPixelsPerUnit(sprite_meta.ppu);
        sprite.setPivot(Vector2f(sprite_meta.pivot_x, sprite_meta.pivot_y));
    }

    void SpriteManager::RefreshAtlases(const AssetManager& assets, const UnorderedSet<UUID>& changed) {
        UnorderedMap<UUID, const TextureAsset*> textures;
        for (const auto& id : changed) {
            if (const auto* texture = assets.findAsset<TextureAsset>(id)) textures.emplace(id, texture);
        }
        bool refreshed = false;
        for (const auto& [id, sprite] : s_sprite_by_ref) {
            if (const auto it = textures.find(id.asset_id); it != textures.end()) {
                ApplySpriteMetadata(*sprite, it->second->getSpriteIndex().lookup(id.local_id));
                refreshed = true;
            }
        }
        if (refreshed) {
            ++s_metadata_revision;
            for (const auto& id : changed) s_atlas_revisions[id] = s_metadata_revision;
        }
    }

    bool SpriteManager::AtlasChangedSince(const UUID& id, UInt64 revision) {
        const auto it = s_atlas_revisions.find(id);
        return it != s_atlas_revisions.end() && it->second > revision;
    }

    Sprite* SpriteManager::Create(const ObjectID& ref, const SpriteMeta& sprite_meta) {
        const ObjectID sprite_ref{ref.asset_id, ref.local_id == 0u ? 1u : ref.local_id};
        const auto cached = s_sprite_by_ref.find(sprite_ref);
        if (cached != s_sprite_by_ref.end()) return cached->second;

        Texture2D* texture = ResourceManager::Self().loadSync<Texture2D>(ObjectID{ref.asset_id, 0});
        if (!texture) return nullptr;
        auto sprite = create_scope<Sprite>(sprite_ref);
        Sprite* sprite_raw = sprite.get();
        sprite_raw->setTexture(texture->getHandle());
        ApplySpriteMetadata(*sprite_raw, sprite_meta);
        const InstanceID instance_id = sprite_raw->getInstanceID();
        s_sprite_manager.emplace(instance_id, std::move(sprite));
        s_sprite_by_ref.emplace(sprite_ref, sprite_raw);
        return sprite_raw;
    }

    Sprite* SpriteManager::GetFallback() {
        if (!s_fallback) {
            CreateFallback();
        }
        return s_fallback.get();
    }

    void SpriteManager::Shutdown() {
        s_atlas_revisions.clear();
        s_metadata_revision = 0;
        s_sprite_manager.clear();
        s_sprite_by_ref.clear();
        s_fallback = {};
    }

} // dodoe
