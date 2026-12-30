// do@Redlive

#include "resource_manager.h"

#include "runtime/core/meta/component_db.h"
#include "runtime/core/meta/reflection/reflection.h"
#include "runtime/core/utils/common.h"
#include "runtime/function/world/entity.h"
#include "runtime/function/world/scene.h"
#include "runtime/function/render/material/material.h"
#include "runtime/function/render/mesh_draw/mesh.h"
#include "runtime/function/animation/animation.h"
#include "runtime/function/animation/anim_clip.h"
#include "runtime/function/animation/skeleton.h"
#include "runtime/function/animation/animator_controller.h"
#include "runtime/function/render/pixel2d/tileset.h"
#include "runtime/function/render/pixel2d/sprite_manager.h"
#include "runtime/function/world/prefab.h"
#include "runtime/function/particle/particle_effect.h"
#include "runtime/function/physics/physics_material.h"
#include "runtime/function/render/texture/texture.h"
#include "runtime/function/render/texture/texture_manager.h"
#include "runtime/function/render/render_service/shared_render_service.h"
#include "runtime/core/context/system_context.h"
#include "runtime/function/ui/ui_document.h"
#include "runtime/function/ui/text/font.h"
#include "runtime/function/script/cake_script.h"
#include "runtime/function/script/lua/lua_script.h"
#include "runtime/resource/asset/types/audio_clip_asset.h"
#include "runtime/resource/asset/types/anim2d_clip_asset.h"
#include "runtime/resource/asset/types/animator_controller_asset.h"
#include "runtime/resource/asset/types/cubemap_asset.h"
#include "runtime/resource/asset/types/font_asset.h"
#include "runtime/resource/asset/types/cake_script_asset.h"
#include "runtime/resource/asset/types/lua_script_asset.h"
#include "runtime/resource/asset/types/material_asset.h"
#include "runtime/resource/asset/types/mesh_asset.h"
#include "runtime/resource/asset/types/prefab_asset.h"
#include "runtime/resource/asset/types/physics_material_asset.h"
#include "runtime/resource/asset/types/texture_asset.h"
#include "runtime/resource/asset/types/tileset_asset.h"
#include "runtime/resource/asset/types/ui_document_asset.h"

#include <memory>

namespace dodoe {

    template<typename T>
    static Bool ResolvePPtrReference(void* field_ptr) {
        auto* reference = static_cast<PPtr<T>*>(field_ptr);
        const ObjectID id = reference->getObjectID();
        if (!id.isValid()) {
            return true;
        }
        return ResourceManager::Self().loadSync<T>(id) != nullptr;
    }

    template<typename T>
    static Bool ResolvePPtrArrayReference(void* field_ptr) {
        auto* references = static_cast<DynamicArray<PPtr<T>>*>(field_ptr);
        Bool resolved = true;
        for (const auto& reference : *references) {
            const ObjectID id = reference.getObjectID();
            if (!id.isValid()) {
                continue;
            }
            if (!ResourceManager::Self().loadSync<T>(id)) {
                resolved = false;
            }
        }
        return resolved;
    }

    ResourceManager& ResourceManager::Self() {
        static ResourceManager instance;
        return instance;
    }

    void ResourceManager::enqueueResourceRequest(const ObjectID& id, const FileID& path,
                                                const ResourceKind kind, const Bool by_path) {
        std::unique_lock<std::shared_mutex> lock(m_resource_mutex);
        for (const auto& request : m_pending_requests) {
            if (request.kind != kind || request.by_path != by_path) continue;
            if (by_path ? request.path == path : request.id == id) return;
        }
        m_pending_requests.push_back({id, path, kind, by_path});
    }

    void ResourceManager::publishLoadedResource(const ObjectID& id, ObjectHandle handle) {
        std::unique_lock<std::shared_mutex> lock(m_resource_mutex);
        m_loaded_resources.insert_or_assign(id, std::move(handle));
    }

    void ResourceManager::publishLoadedPath(const FileID& path, ObjectHandle handle) {
        std::unique_lock<std::shared_mutex> lock(m_resource_mutex);
        m_loaded_paths.insert_or_assign(path, std::move(handle));
    }

    void ResourceManager::processPendingResourceRequests() {
        DO_PROFILE_SCOPE_CATEGORY("ResourceManager::processPendingResourceRequests", "resource");
        const Bool on_game_thread = std::this_thread::get_id() == m_game_thread_id;
        DO_ASSERT(on_game_thread, "Resource requests must be fulfilled on the GameThread");
        if (!on_game_thread) return;
        if (m_asset_manager->hasSpriteChanges()) {
            DO_PROFILE_SCOPE_CATEGORY("ResourceManager::refreshSpriteAtlases", "resource");
            const auto changed = m_asset_manager->takeChangedSpriteAtlases();
            // Render packets can still be reading UVs from existing sprite handles.
            if (auto* render = GetRenderSystem()) render->waitForRenderIdle();
            SpriteManager::RefreshAtlases(*m_asset_manager, changed);
            // A path without an explicit slice may now point to a different first entry.
            std::unique_lock lock(m_resource_mutex);
            std::erase_if(m_loaded_paths, [&](const auto& item) {
                const auto* object = item.second.get();
                return object && object->getID().local_id != 0 && changed.contains(object->getID().asset_id);
            });
        }
        DynamicArray<ResourceRequest> requests;
        {
            std::unique_lock<std::shared_mutex> lock(m_resource_mutex);
            requests.swap(m_pending_requests);
        }
        DO_PROFILE_COUNTER("Resource requests", requests.size());
        if (requests.empty()) return;
        for (const auto& request : requests) {
            ObjectID id = request.id;
            if (request.by_path) {
                if (request.kind == ResourceKind::Sprite) id = m_asset_manager->resolveSubObjectRef(request.path, 0);
                else id = m_asset_manager->resolvePathToRef(request.path);
            }
            if (!id.isValid()) continue;

            ObjectHandle loaded_handle;
            auto load = [this, &id]<typename T>() {
                T* object = loadSync<T>(id);
                return object ? object->getHandle() : ObjectHandle{};
            };
            switch (request.kind) {
                case ResourceKind::Texture2D: loaded_handle = load.template operator()<Texture2D>(); break;
                case ResourceKind::TextureCubemap: loaded_handle = load.template operator()<TextureCubemap>(); break;
                case ResourceKind::Sprite: loaded_handle = load.template operator()<Sprite>(); break;
                case ResourceKind::Material: loaded_handle = load.template operator()<Material>(); break;
                case ResourceKind::Anim2DClip: loaded_handle = load.template operator()<Anim2DClip>(); break;
                case ResourceKind::Skeleton: loaded_handle = load.template operator()<Skeleton>(); break;
                case ResourceKind::AnimClip: loaded_handle = load.template operator()<AnimClip>(); break;
                case ResourceKind::AnimatorController: loaded_handle = load.template operator()<AnimatorController>(); break;
                case ResourceKind::Tileset: loaded_handle = load.template operator()<Tileset>(); break;
                case ResourceKind::Mesh: loaded_handle = load.template operator()<Mesh>(); break;
                case ResourceKind::AudioClip: loaded_handle = load.template operator()<AudioClip>(); break;
                case ResourceKind::Prefab: loaded_handle = load.template operator()<Prefab>(); break;
                case ResourceKind::UIDocument: loaded_handle = load.template operator()<UIDocument>(); break;
                case ResourceKind::ParticleEffect: loaded_handle = load.template operator()<ParticleEffect>(); break;
                case ResourceKind::PhysicsMaterial: loaded_handle = load.template operator()<PhysicsMaterial>(); break;
                case ResourceKind::Font: loaded_handle = load.template operator()<Font>(); break;
                case ResourceKind::CakeScript: loaded_handle = load.template operator()<CakeScript>(); break;
                case ResourceKind::LuaScript: loaded_handle = load.template operator()<LuaScript>(); break;
            }
            if (request.by_path && loaded_handle.isAssigned()) publishLoadedPath(request.path, loaded_handle);
        }
    }

    void ResourceManager::resolveRuntimeReferences(Registry& reg) {
        DO_PROFILE_SCOPE_CATEGORY("ResourceManager::resolveRuntimeReferences", "resource");
        static const UnorderedMap<String, Bool (*)(void*)> reference_resolvers = {
            {"PPtr<AnimatorController>", &ResolvePPtrReference<AnimatorController>},
            {"PPtr<AudioClip>", &ResolvePPtrReference<AudioClip>},
            {"PPtr<Material>", &ResolvePPtrReference<Material>},
            {"PPtr<Mesh>", &ResolvePPtrReference<Mesh>},
            {"PPtr<Prefab>", &ResolvePPtrReference<Prefab>},
            {"PPtr<ParticleEffect>", &ResolvePPtrReference<ParticleEffect>},
            {"PPtr<PhysicsMaterial>", &ResolvePPtrReference<PhysicsMaterial>},
            {"PPtr<Skeleton>", &ResolvePPtrReference<Skeleton>},
            {"PPtr<Sprite>", &ResolvePPtrReference<Sprite>},
            {"PPtr<Texture2D>", &ResolvePPtrReference<Texture2D>},
            {"PPtr<TextureCubemap>", &ResolvePPtrReference<TextureCubemap>},
            {"PPtr<Tileset>", &ResolvePPtrReference<Tileset>},
            {"PPtr<UIDocument>", &ResolvePPtrReference<UIDocument>},
            {"PPtr<Font>", &ResolvePPtrReference<Font>},
            {"PPtr<CakeScript>", &ResolvePPtrReference<CakeScript>},
            {"PPtr<LuaScript>", &ResolvePPtrReference<LuaScript>},
            {"DynamicArray<PPtr<Material>>", &ResolvePPtrArrayReference<Material>},
            {"DynamicArray<PPtr<Tileset>>", &ResolvePPtrArrayReference<Tileset>}
        };

        Scene* scene = reg.scene_context;
        if (!scene) {
            return;
        }
        for (const ComponentDB::Entry& entry : ComponentDB::self().entries()) {
            auto* storage = reg.raw().storage(entry.type);
            if (!entry.getPtr || !storage || storage->empty()) {
                continue;
            }
            TypeMeta meta = TypeMeta::newMetaFromName(entry.name);
            FieldAccessor* raw_fields = nullptr;
            const int field_count = meta.get_field_list(raw_fields);
            if (field_count <= 0 || !raw_fields) {
                delete[] raw_fields;
                continue;
            }
            const std::unique_ptr<FieldAccessor[]> fields(raw_fields);
            for (int field_index = 0; field_index < field_count; ++field_index) {
                FieldAccessor& field = fields[field_index];
                const auto resolver_it = reference_resolvers.find(String(field.getFieldTypeName()));
                if (resolver_it == reference_resolvers.end()) {
                    continue;
                }
                DO_PROFILE_SCOPE_CATEGORY(entry.name.c_str(), "resource");
                for (const auto handle : *storage) {
                    if (handle == entt::tombstone || !reg.valid(handle)) {
                        continue;
                    }
                    void* component = storage->value(handle);
                    if (!component) {
                        continue;
                    }
                    void* field_ptr = field.get(component);
                    if (field_ptr) {
                        (void)resolver_it->second(field_ptr);
                    }
                }
            }
        }
    }

    void ResourceManager::initialize(const ResourceManagerInitInfo& info) {
        DO_PROFILE_SCOPE_CATEGORY("ResourceManager::initialize", "startup");
        m_game_thread_id = std::this_thread::get_id();
        m_asset_manager = AssetManager::Create({});
        SpriteManager::Initialize();
    }

    void ResourceManager::shutdown() {
        DO_PROFILE_SCOPE_CATEGORY("ResourceManager::shutdown", "shutdown");
        SpriteManager::Shutdown();
        Material::Shutdown();
        PhysicsMaterial::Shutdown();
        Mesh::Shutdown();
        Anim2DClip::Shutdown();
        Skeleton::Shutdown();
        AnimClip::Shutdown();
        AnimatorController::Shutdown();
        Tileset::Shutdown();
        Prefab::Shutdown();
        UIDocument::Shutdown();
        Font::Shutdown();
        CakeScript::Shutdown();
        LuaScript::Shutdown();
        ParticleEffect::Shutdown();
        {
            std::unique_lock<std::shared_mutex> lock(m_resource_mutex);
            m_pending_requests.clear();
            m_loaded_resources.clear();
            m_loaded_paths.clear();
        }
        m_game_thread_id = {};
        AssetManager::Destroy(m_asset_manager);
    }

    Bool ResourceManager::loadAssets() {
        DO_PROFILE_SCOPE_CATEGORY("ResourceManager::loadAssets", "startup");
        return m_asset_manager->loadAssets();
    }

    Texture2D* ResourceManager::loadTexture2D(const ObjectID& id) {
        TextureAsset* asset = m_asset_manager->loadAssetSync<TextureAsset>(id.asset_id);
        if (!asset) {
            DO_WARN("ResourceManager: texture asset not loadable (asset_id={})", static_cast<UInt64>(id.asset_id));
            return nullptr;
        }
        auto* render_system = GetRenderSystem();
        auto* render_service = render_system ? render_system->getSharedRenderService() : nullptr;
        auto* texture_manager = render_service ? render_service->getTextureManager() : nullptr;
        if (!texture_manager) {
            DO_WARN("ResourceManager: TextureManager unavailable while creating Texture2D");
            return nullptr;
        }
        return texture_manager->createTexture2D(id, *asset);
    }

    Sprite* ResourceManager::loadSprite(const ObjectID& id) {
        DO_PROFILE_SCOPE_CATEGORY("ResourceManager::loadSprite", "resource");
        const auto* texture = m_asset_manager->loadAssetSync<TextureAsset>(id.asset_id);
        if (!texture) {
            DO_WARN("ResourceManager: sprite texture not loadable (asset_id={}, local_id={})",
                static_cast<UInt64>(id.asset_id), id.local_id);
            return nullptr;
        }
        return SpriteManager::Create(id, texture->getSpriteIndex().lookup(id.local_id));
    }

    Material* ResourceManager::loadMaterial(const ObjectID& id) {
        MaterialAsset* asset = m_asset_manager->loadAssetSync<MaterialAsset>(id.asset_id);
        if (!asset) {
            DO_WARN("ResourceManager: material asset not loadable (asset_id={})", static_cast<UInt64>(id.asset_id));
            return nullptr;
        }
        return Material::Create(id, *asset);
    }

    PhysicsMaterial* ResourceManager::loadPhysicsMaterial(const ObjectID& id) {
        PhysicsMaterialAsset* asset = m_asset_manager->loadAssetSync<PhysicsMaterialAsset>(id.asset_id);
        if (!asset) {
            DO_WARN("ResourceManager: physics material asset not loadable (asset_id={})", static_cast<UInt64>(id.asset_id));
            return nullptr;
        }
        return PhysicsMaterial::Create(id, *asset);
    }

    Anim2DClip* ResourceManager::loadAnim2DClip(const ObjectID& id) {
        Anim2DClipAsset* asset = m_asset_manager->loadAssetSync<Anim2DClipAsset>(id.asset_id);
        if (!asset) {
            return nullptr;
        }
        return Anim2DClip::Create(id, *asset);
    }

    Skeleton* ResourceManager::loadSkeleton(const ObjectID& id) {
        Skeleton* skeleton = Skeleton::Create(id);
        if (!skeleton) {
            return nullptr;
        }
        if (skeleton->getNodeCount() > 0) {
            return skeleton;
        }
        if (id.local_id != Skeleton::kLocalId) {
            return skeleton;
        }
        if (!m_asset_manager->loadAssetSync<MeshAsset>(id.asset_id)) {
            DO_WARN("ResourceManager: skeleton asset not loadable (asset_id={})", static_cast<UInt64>(id.asset_id));
            return skeleton;
        }
        return Skeleton::Create(id);
    }

    AnimClip* ResourceManager::loadAnimClip(const ObjectID& id) {
        AnimClip* clip = AnimClip::Create(id);
        if (!clip) {
            return nullptr;
        }
        if (!clip->channels.empty() || clip->duration > 0.0f) {
            return clip;
        }
        if (!m_asset_manager->loadAssetSync<MeshAsset>(id.asset_id)) {
            DO_WARN("ResourceManager: anim clip asset not loadable (asset_id={})", static_cast<UInt64>(id.asset_id));
            return clip;
        }
        return AnimClip::Create(id);
    }

    AnimatorController* ResourceManager::loadAnimatorController(const ObjectID& id) {
        AnimatorControllerAsset* asset = m_asset_manager->loadAssetSync<AnimatorControllerAsset>(id.asset_id);
        if (!asset) {
            return nullptr;
        }
        AnimatorController* controller = AnimatorController::Create(id, *asset);
        if (!controller) {
            return nullptr;
        }
        const auto preload_clip = [this](const AnimatorClipRef& clip_ref) {
            if (clip_ref.type == AnimatorClipType::Clip2D && clip_ref.clip_2d.getObjectID().isValid()) {
                (void)loadSync<Anim2DClip>(clip_ref.clip_2d.getObjectID());
            } else if (clip_ref.type == AnimatorClipType::Clip3D && clip_ref.clip_3d.getObjectID().isValid()) {
                (void)loadSync<AnimClip>(clip_ref.clip_3d.getObjectID());
            }
        };
        for (Size_t i = 0; i < controller->getStateCount(); ++i) {
            const AnimatorState& state = controller->getState(i);
            preload_clip(state.clip);
            if (state.use_blend_tree) {
                for (const AnimatorBlendTreeChild& child : state.blend_tree.children) {
                    preload_clip(child.clip);
                }
            }
        }
        return controller;
    }

    Tileset* ResourceManager::loadTileset(const ObjectID& id) {
        TilesetAsset* asset = m_asset_manager->loadAssetSync<TilesetAsset>(id.asset_id);
        if (!asset) {
            return nullptr;
        }
        return Tileset::Create(id, *asset);
    }

    Mesh* ResourceManager::loadMesh(const ObjectID& id) {
        MeshAsset* asset = m_asset_manager->loadAssetSync<MeshAsset>(id.asset_id);
        if (!asset) {
            return nullptr;
        }
        return Mesh::Create(id, *asset);
    }

    AudioClip* ResourceManager::loadAudioClip(const ObjectID& id) {
        Asset* asset = m_asset_manager->findAsset(id.asset_id);
        if (!asset || asset->getType() != AssetType::Audio) {
            return nullptr;
        }
        auto* clip_asset = static_cast<AudioClipAsset*>(asset);
        return clip_asset->getClip();
    }

    Prefab* ResourceManager::loadPrefab(const ObjectID& id) {
        PrefabAsset* asset = m_asset_manager->loadAssetSync<PrefabAsset>(id.asset_id);
        if (!asset) {
            return nullptr;
        }
        return Prefab::Create(id, *asset);
    }

    TextureCubemap* ResourceManager::loadCubemapTexture(const ObjectID& id) {
        CubemapAsset* asset = m_asset_manager->loadAssetSync<CubemapAsset>(id.asset_id);
        if (!asset) {
            return nullptr;
        }
        auto* render_system = GetRenderSystem();
        auto* render_service = render_system ? render_system->getSharedRenderService() : nullptr;
        auto* texture_manager = render_service ? render_service->getTextureManager() : nullptr;
        if (!texture_manager) {
            DO_WARN("ResourceManager: TextureManager unavailable while creating TextureCubemap");
            return nullptr;
        }
        return texture_manager->createTextureCubemap(id, *asset);
    }

    Font* ResourceManager::loadFont(const ObjectID& id) {
        if (!m_asset_manager) {
            return nullptr;
        }
        FontAsset* asset = m_asset_manager->loadAssetSync<FontAsset>(id.asset_id);
        if (!asset) {
            return nullptr;
        }
        return Font::Create(id, *asset);
    }

    UIDocument* ResourceManager::loadUIDocument(const ObjectID& id) {
        UIDocumentAsset* asset = m_asset_manager->loadAssetSync<UIDocumentAsset>(id.asset_id);
        if (!asset) {
            return nullptr;
        }
        return UIDocument::Create(id, *asset);
    }

    LuaScript* ResourceManager::loadLuaScript(const ObjectID& id) {
        if (!m_asset_manager) {
            return nullptr;
        }
        LuaScriptAsset* asset = m_asset_manager->loadAssetSync<LuaScriptAsset>(id.asset_id);
        if (!asset) {
            return nullptr;
        }
        return LuaScript::Create(id, *asset);
    }

    CakeScript* ResourceManager::loadCakeScript(const ObjectID& id) {
        if (!m_asset_manager) {
            return nullptr;
        }
        CakeScriptAsset* asset = m_asset_manager->loadAssetSync<CakeScriptAsset>(id.asset_id);
        if (!asset) {
            return nullptr;
        }
        return CakeScript::Create(id, *asset);
    }

    ParticleEffect* ResourceManager::loadParticleEffect(const ObjectID& id) {
        ParticleEffectAsset* asset = m_asset_manager->loadAssetSync<ParticleEffectAsset>(id.asset_id);
        if (!asset) return nullptr;
        return ParticleEffect::Create(id, *asset);
    }

} // dodoe
