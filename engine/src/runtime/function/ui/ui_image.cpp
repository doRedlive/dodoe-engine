// do@Redlive

#include "ui_image.h"
#include "ui_render_batch.h"
#include "runtime/function/render/texture/texture.h"
#include "runtime/core/utils/util.h"
#include <algorithm>

namespace dodoe {

    void UIImage::setTexture(Texture2D* texture) {
        m_texture = texture ? texture->getHandle() : ObjectHandle{};
        invalidateLayout();
    }

    Vector2f UIImage::measureSize(Vector2f requested_size, Vector2f parent_size) const {
        (void)parent_size;
        if (!m_preserve_aspect) return requested_size;

        const Float uv_w = m_uv_rect.size.x;
        const Float uv_h = m_uv_rect.size.y;
        if (uv_w <= 0.0f || uv_h <= 0.0f) return requested_size;
        if (requested_size.x <= 0.0f || requested_size.y <= 0.0f) return requested_size;

        const auto* texture = m_texture.getAs<Texture2D>();
        const Float aspect = texture && texture->getWidth() > 0 && texture->getHeight() > 0
            ? (uv_w * texture->getWidth()) / (uv_h * texture->getHeight()) : uv_w / uv_h;
        if (requested_size.x / requested_size.y > aspect) {
            return {requested_size.y * aspect, requested_size.y};
        }
        return {requested_size.x, requested_size.x / aspect};
    }

    void UIImage::onCollectRenderData(UIRenderBatch& batch) {
        if (!isVisible()) return;

        Rect screen_rect = getScreenRect();

        UISceneInfo info;
        info.setPosition(screen_rect.pos);
        info.setSize(screen_rect.size);

        Float u0 = m_uv_rect.pos.x;
        Float v0 = m_uv_rect.pos.y;
        Float u1 = m_uv_rect.pos.x + m_uv_rect.size.x;
        Float v1 = m_uv_rect.pos.y + m_uv_rect.size.y;

        if (m_flip_h) std::swap(u0, u1);
        if (m_flip_v) std::swap(v0, v1);

        switch (m_fill_method) {
        case FillMethod::Horizontal:
            u1 = u0 + (u1 - u0) * m_fill_amount;
            info.setSize({screen_rect.size.x * m_fill_amount, screen_rect.size.y});
            break;
        case FillMethod::Vertical:
            v1 = v0 + (v1 - v0) * m_fill_amount;
            info.setSize({screen_rect.size.x, screen_rect.size.y * m_fill_amount});
            break;
        default:
            break;
        }

        info.setUV({u0, v0}, {u1, v1});
        info.setColor(getColor().to_rgba32());
        info.setTexture(m_texture);
        info.setDepth(getDepth());
        info.setFlags(0);
        info.setClipRect({});

        batch.addQuad(info);

        UIElement::onCollectRenderData(batch);
    }

} // namespace dodoe
