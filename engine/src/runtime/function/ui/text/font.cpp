// do@Redlive

#include "font.h"

#include "runtime/resource/asset/types/font_asset.h"

namespace dodoe {

    namespace {
        UnorderedMap<InstanceID, Scope<Font>> s_font_cache{};
    }

    Font* Font::Create(const ObjectID& id, const FontAsset& asset) {
        if (!id.isValid() || id.local_id != 0 || !asset.isValid()) {
            return nullptr;
        }
        if (const InstanceID existing = Object::FindInstanceID(id); existing != 0) {
            if (auto* obj = Object::FindObjectFromInstanceID(existing)) {
                return static_cast<Font*>(obj);
            }
        }
        auto font = create_scope<Font>(id);
        Font* font_raw = font.get();
        font_raw->setName(asset.getName());
        font_raw->setBytes(asset.getBytes());
        s_font_cache.emplace(font_raw->getInstanceID(), std::move(font));
        return font_raw;
    }

    void Font::Shutdown() {
        s_font_cache.clear();
    }

}
