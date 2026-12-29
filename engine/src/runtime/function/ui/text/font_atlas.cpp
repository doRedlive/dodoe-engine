// do@Redlive
#include "font_atlas.h"
#include "runtime/function/render/render_command_queue.h"

namespace dodoe::ui_text {

    Bool FontAtlas::Page::pack(Vector2i size, Vector2i& origin) {
        const Int w = size.x + 2 * kPadding;
        const Int h = size.y + 2 * kPadding;
        const Bool wrap = x + w > kEdge;
        const Int top = wrap ? y + row_height : y;
        if (top + h > kEdge || w > kEdge) return false;
        if (wrap) {
            x = row_height = 0;
            y = top;
        }
        origin = {x + kPadding, y + kPadding};
        x += w;
        row_height = std::max(row_height, h);
        return true;
    }

    void FontAtlas::Page::reset() {
        coverage.assign(static_cast<Size_t>(kEdge) * static_cast<Size_t>(kEdge), 0);
        glyphs.clear();
        x = y = row_height = 0;
        dirty = true;
    }

    Optional<Size_t> FontAtlas::allocate(Vector2i size, Vector2i& origin) {
        if (size.x > kEdge - 2 * kPadding || size.y > kEdge - 2 * kPadding) return std::nullopt;
        for (Size_t i = 0; i < m_pages.size(); ++i)
            if (m_pages[i].pack(size, origin)) return i;

        Size_t slot = m_pages.size();
        if (slot < kMaxPages) {
            m_pages.emplace_back();
        } else {
            // UVs already referenced by this frame cannot move. Older packets own their
            // upload bytes and are ordered before any new writes to the same texture.
            auto oldest = std::min_element(m_pages.begin(), m_pages.end(),
                [](const Page& a, const Page& b) { return a.last_used < b.last_used; });
            if (oldest->last_used == m_frame) return std::nullopt;
            slot = static_cast<Size_t>(oldest - m_pages.begin());
        }
        auto& page = m_pages[slot];
        page.reset();
        if (!page.pack(size, origin)) return std::nullopt;
        return slot;
    }

    Optional<AtlasGlyph> FontAtlas::lookup(const Glyph& glyph, Int pixels) {
        const auto key = glyph.cacheKey(pixels);
        for (auto& page : m_pages) {
            if (auto it = page.glyphs.find(key); it != page.glyphs.end()) {
                page.last_used = m_frame;
                return it->second;
            }
        }
        const auto bitmap = glyph.rasterize(pixels);
        if (bitmap.coverage.empty()) return std::nullopt;
        const auto size = bitmap.size;
        Vector2i origin;
        const auto slot = allocate(size, origin);
        if (!slot) {
            DO_WARN("UI glyph atlas is full for this frame");
            return std::nullopt;
        }
        auto& page = m_pages[*slot];
        for (Int y = 0; y < size.y; ++y) {
            std::copy_n(bitmap.coverage.data() + static_cast<Size_t>(y) * size.x, size.x,
                        page.coverage.data() + static_cast<Size_t>(origin.y + y) * kEdge + origin.x);
        }
        page.last_used = m_frame;
        page.dirty = true;

        const AtlasGlyph entry{
            Vector2f(origin) / static_cast<Float>(kEdge),
            Vector2f(origin + size) / static_cast<Float>(kEdge),
            Vector2f(bitmap.offset), Vector2f(size), *slot};
        page.glyphs.emplace(key, entry);
        return entry;
    }

    void FontAtlas::flush() {
        for (auto& page : m_pages) {
            if (page.last_used != m_frame || (!page.dirty && page.texture.isValid())) continue;
            page.texture = RenderResourceQueue::UploadMask(page.texture, kEdge, page.coverage);
            page.dirty = !page.texture.isValid();
        }
    }

} // namespace dodoe::ui_text
