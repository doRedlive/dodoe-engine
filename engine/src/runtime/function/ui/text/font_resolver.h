// do@Redlive
#pragma once

#include "dopch.h"

namespace dodoe {

    class Font;

}

namespace dodoe::ui_text {

    class FontFace {
        struct Impl;
        Scope<Impl> m_impl;

    public:
        FontFace();
        FontFace(const FontFace&) = delete;
        FontFace& operator=(const FontFace&) = delete;
        ~FontFace();

        [[nodiscard]] UInt32 getId() const;
        [[nodiscard]] Int getLineUnits() const;
        [[nodiscard]] void* getHandle() const;

        [[nodiscard]] static Ref<FontFace> Load(const FsPath& path);
        [[nodiscard]] static Ref<FontFace> Load(DynamicArray<UInt8> bytes);
    };

    struct GlyphBitmap {
        Vector2i offset{}, size{};
        DynamicArray<UInt8> coverage;
    };

    struct Glyph {
        Ref<FontFace> face;
        UInt32 index{};
        Float advance{};

        [[nodiscard]] UInt64 cacheKey(Int pixels) const;
        [[nodiscard]] GlyphBitmap rasterize(Int pixels) const;
    };

    class FontResolver {
        DynamicArray<FsPath> m_paths{};
        DynamicArray<Ref<FontFace>> m_faces{};
        Ref<FontFace> m_primary_face{};
        Size_t m_loaded{};

    public:
        explicit FontResolver(const String& project_path);
        explicit FontResolver(const Font& font);
        [[nodiscard]] Glyph resolve(UInt32 codepoint, Int size);

    private:
        [[nodiscard]] Optional<Glyph> find(UInt32 codepoint, Int size);
        void addFallbackPaths();
    };

} // namespace dodoe::ui_text
