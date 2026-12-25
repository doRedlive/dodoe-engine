// do@Redlive

#pragma once

#include "dopch.h"

#include "runtime/function/render/render_scene/ui_scene_info.h"

namespace dodoe {

    class UIRenderBatch {
    private:
        [[nodiscard]] static Bool IntersectRects(const Rect& lhs, const Rect& rhs, Rect& result);
        static void FitBorders(Float& first, Float& second, Float extent);

        DynamicArray<UISceneInfo> m_infos{};
        DynamicArray<Rect> m_clip_stack{};
        Vector2f m_canvas_scale{1.0f, 1.0f};
        Bool m_pixel_snap{true};

    public:
        void addQuad(UISceneInfo info);
        void addNineSlice(UISceneInfo info, const NineSliceMargins& margins);

        void setCanvasScale(const Vector2f& scale);
        [[nodiscard]] const Vector2f& getCanvasScale() const { return m_canvas_scale; }
        void setPixelSnap(Bool enable) { m_pixel_snap = enable; }
        [[nodiscard]] Bool isPixelSnapEnabled() const { return m_pixel_snap; }

        void pushClipRect(const Rect& clip);
        void popClipRect() { if (!m_clip_stack.empty()) m_clip_stack.pop_back(); }

        void clear() { m_infos.clear(); m_clip_stack.clear(); }

        [[nodiscard]] const DynamicArray<UISceneInfo>& getInfos() const { return m_infos; }
        [[nodiscard]] Size_t getCount() const { return m_infos.size(); }

        void submit();
    };

} // namespace dodoe
