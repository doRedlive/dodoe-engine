// do@Redlive

#pragma once

#include "dopch.h"

#include "runtime/function/graphics/gfx.h"
#include "runtime/core/object/object_id.h"
#include "render_scene/render_scene.h"
#include "render_scene/light_scene_info.h"
#include "render_view/render_view.h"

namespace dodoe {

    class DODOE_API RenderCommandQueue {
    public:
        RenderCommandQueue() = delete;

        static void AddPrimitive(Scope<PrimitiveRenderObject> primitive);
        static void RemovePrimitive(UUID id);
        static void UpdatePrimitiveTransform(UUID id, const Matrix4f& world_transform);
        static void UpdatePrimitiveMaterials(UUID id);

        static void AddLight(LightSceneInfo&& info);
        static void RemoveLight(UUID id);
        static void UpdateLightTransform(UUID id, const Matrix4f& world_transform);

        static void AddSprite(Scope<SpriteRenderObject> sprite);
        static void RemoveSprite(UUID id);
        static void UpdateSpriteTransform(UUID id, const Matrix4f& world_transform);

        static void AddDecal(Scope<DecalRenderObject> decal);
        static void UpdateDecal(Scope<DecalRenderObject> decal);
        static void RemoveDecal(UUID id);

        static void SubmitUI(DynamicArray<UISceneInfo> instances);
        static void UpdateSkinning(DynamicArray<Matrix4f> matrices);
    };

    class DODOE_API RenderResourceQueue {
    public:
        RenderResourceQueue() = delete;

        // Registers a page on first use and snapshots the whole mask into this frame's packet.
        static ObjectHandle UploadMask(const ObjectHandle& previous, UInt32 edge, const DynamicArray<UInt8>& pixels);

        static GfxBufferHandle CreateBuffer(const GfxBufferDesc& desc, const void* data = nullptr, Size_t data_size = 0);
    };

} // dodoe
