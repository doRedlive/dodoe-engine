// do@Redlive

#pragma once

#include "runtime/resource/asset/importer/import_settings_io.h"

namespace dodoe {

    // A texture owns its slice descriptions independently of pixel and GPU residency.
    class TextureSpriteIndex {
        UnorderedMap<UInt32, SpriteMeta> m_slices;
        UInt32 m_first_id{0};
        SpriteMeta m_fallback{};

    public:
        bool operator==(const TextureSpriteIndex&) const = default;

        void setDefaultPPU(Float ppu) { m_fallback.ppu = ppu; }

        void rebuild(const DynamicArray<SpriteMeta>& sprites, Float default_ppu) {
            m_slices.clear();
            m_first_id = sprites.empty() ? 0u : sprites.front().local_id;
            m_fallback.ppu = default_ppu;
            m_slices.reserve(sprites.size());
            for (const auto& sprite : sprites) {
                // Match the first entry in the file if a duplicate ID is present.
                m_slices.try_emplace(sprite.local_id, sprite);
            }
        }

        // Path lookups historically fall back to the first slice in file order.
        [[nodiscard]] UInt32 resolveLocalId(UInt32 requested) const {
            return m_slices.contains(requested) ? requested : m_first_id;
        }

        // Direct object references use 1 as the default and never substitute another slice.
        [[nodiscard]] const SpriteMeta& lookup(UInt32 local_id) const {
            const auto it = m_slices.find(local_id == 0 ? 1u : local_id);
            return it == m_slices.end() ? m_fallback : it->second;
        }
    };

} // namespace dodoe
