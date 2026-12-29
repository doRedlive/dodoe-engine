// do@Redlive

#pragma once

#include "dopch.h"

#include "runtime/core/object/object.h"

namespace dodoe {

    class FontAsset;

    class DODOE_API Font final : public Object {
        DynamicArray<UInt8> m_bytes{};

    public:
        Font() = default;
        explicit Font(const ObjectID& id)
            : Object(id) {}

        [[nodiscard]] const char* getObjectTypeName() const override { return "Font"; }
        [[nodiscard]] const DynamicArray<UInt8>& getBytes() const { return m_bytes; }
        [[nodiscard]] Bool isValid() const { return !m_bytes.empty(); }
        void setBytes(const DynamicArray<UInt8>& bytes) { m_bytes = bytes; }

        [[nodiscard]] static Font* Create(const ObjectID& id, const FontAsset& asset);
        static void Shutdown();
    };

}
