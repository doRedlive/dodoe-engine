// do@Redlive

#pragma once

#include "dopch.h"

namespace dodoe {

    class PhysicsLayerTable {
        String m_names[32]{};
        UInt32 m_masks[32]{};

        PhysicsLayerTable();

    public:
        static PhysicsLayerTable& Self();

        void reset();

        void setLayerName(Int32 layer, const String& name);
        [[nodiscard]] const String& getLayerName(Int32 layer) const;

        void setLayerCollision(Int32 layer_a, Int32 layer_b, Bool collide);
        [[nodiscard]] Bool getLayerCollision(Int32 layer_a, Int32 layer_b) const;

        [[nodiscard]] UInt32 getCollisionMask(UInt32 layer_bits) const;
        [[nodiscard]] UInt32 resolveMask(UInt32 layer_bits, UInt32 mask) const {
            return mask & getCollisionMask(layer_bits);
        }

        [[nodiscard]] Bool loadFromJson(const String& absolute_path);
        [[nodiscard]] Bool saveToJson(const String& absolute_path) const;
    };

} // dodoe
