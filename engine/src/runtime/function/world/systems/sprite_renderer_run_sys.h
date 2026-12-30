// do@Redlive

#pragma once

#include "dopch.h"

#include "system.h"
#include "runtime/function/world/entity.h"
#include "runtime/function/world/components.h"

namespace dodoe {

    class SpriteRendererRunSystem : public System {
        struct SubmittedSprite {
            UInt64 last_seen;
            UInt32 transform_revision;
            UInt32 sorting_key;
            Float depth;
        };

        UnorderedMap<UUID, SubmittedSprite> m_submitted_sprites;
        UInt64 m_scan{0};
        UInt64 m_sprite_metadata_revision{0};

    public:
        ~SpriteRendererRunSystem() override;

        [[nodiscard]] SystemAccess getAccess() const override;

        void update(Registry& reg, float dt) override;

    private:
        static bool syncSpriteRenderer(UUID id, const TransformComponent& transform,
                                       const SpriteRendererComponent& sr, UInt32 sorting_key);
        void pruneRemovedSprites();
    };

} // dodoe
