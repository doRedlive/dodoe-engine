// do@Redlive

#pragma once

#include "dopch.h"

#include "runtime/function/render/render_scene/ui_scene_info.h"
#include "text/font_atlas.h"

namespace dodoe {

    class UIRenderBatch {
    private:
        struct GlyphBinding {
            Size_t quad{}, page{};
        };

        DynamicArray<UISceneInfo> m_infos{};
        DynamicArray<Size_t> m_layer_starts{};
        ui_text::FontAtlas m_font_atlas;
        DynamicArray<GlyphBinding> m_glyph_bindings;
        DynamicArray<Rect> m_clip_stack{};
        Vector2f m_canvas_scale{1.0f, 1.0f};
        Bool m_pixel_snap{true};

    public:
        void addQuad(UISceneInfo info);
        void beginLayer() { m_layer_starts.push_back(m_infos.size()); }
        void addGlyph(const ui_text::Glyph& glyph, Int font_size, Vector2f origin, UInt32 color, Float depth);
        void addNineSlice(UISceneInfo info, const NineSliceMargins& margins);

        void setCanvasScale(const Vector2f& scale);
        [[nodiscard]] const Vector2f& getCanvasScale() const { return m_canvas_scale; }
        void setPixelSnap(Bool enable) { m_pixel_snap = enable; }
        [[nodiscard]] Bool isPixelSnapEnabled() const { return m_pixel_snap; }

        void pushClipRect(const Rect& clip);
        void popClipRect() { if (!m_clip_stack.empty()) m_clip_stack.pop_back(); }

        void clear() {
            m_infos.clear();
            m_layer_starts.clear();
            m_clip_stack.clear();
            m_glyph_bindings.clear();
            m_font_atlas.beginFrame();
        }

        [[nodiscard]] const DynamicArray<UISceneInfo>& getInfos() const { return m_infos; }
        [[nodiscard]] Size_t getCount() const { return m_infos.size(); }

        void submit();

    private:
        [[nodiscard]] static Bool IntersectRects(const Rect& lhs, const Rect& rhs, Rect& result);
        static void FitBorders(Float& first, Float& second, Float extent);
    };

} // namespace dodoe
