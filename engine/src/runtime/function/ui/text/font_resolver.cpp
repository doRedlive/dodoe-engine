// do@Redlive
#include "font_resolver.h"

#include "runtime/core/project/project.h"
#include "runtime/resource/file/file_system.h"
#include "runtime/function/ui/text/font.h"

#include <atomic>
#include <cmath>
#include <cstdlib>
#include <fstream>

#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_ADVANCES_H

namespace dodoe::ui_text {

    struct FontFace::Impl {
        DynamicArray<UInt8> bytes;
        FT_Library library{};
        UInt32 id{};
        FT_Face handle{};
        Int line_units{};
    };

    FontFace::FontFace() : m_impl(create_scope<Impl>()) {}

    FontFace::~FontFace() {
        if (m_impl->handle) FT_Done_Face(m_impl->handle);
        if (m_impl->library) FT_Done_FreeType(m_impl->library);
    }

    UInt32 FontFace::getId() const { return m_impl->id; }

    Int FontFace::getLineUnits() const { return m_impl->line_units; }

    void* FontFace::getHandle() const { return m_impl->handle; }

    Ref<FontFace> FontFace::Load(const FsPath& path) {
        std::ifstream file(path, std::ios::binary | std::ios::ate);
        if (!file.is_open()) return {};
        const std::streamoff length = file.tellg();
        if (length < 16 || length > 64 * 1024 * 1024) return {};
        DynamicArray<UInt8> bytes;
        bytes.resize(static_cast<Size_t>(length));
        file.seekg(0);
        if (!file.read(reinterpret_cast<char*>(bytes.data()), length)) return {};
        return Load(std::move(bytes));
    }

    Ref<FontFace> FontFace::Load(DynamicArray<UInt8> bytes) {
        if (bytes.size() < 16 || bytes.size() > 64 * 1024 * 1024) return {};
        auto face = create_ref<FontFace>();
        auto& impl = *face->m_impl;
        impl.bytes = std::move(bytes);
        if (FT_Init_FreeType(&impl.library) ||
            FT_New_Memory_Face(impl.library, impl.bytes.data(),
                               static_cast<FT_Long>(impl.bytes.size()), 0, &impl.handle) ||
            !FT_IS_SCALABLE(impl.handle) || FT_Select_Charmap(impl.handle, FT_ENCODING_UNICODE))
            return {};
        impl.line_units = impl.handle->ascender - impl.handle->descender;
        if (impl.line_units <= 0) return {};
        static std::atomic<UInt32> s_next_id{1};
        impl.id = s_next_id++;
        return face;
    }

    namespace {
        using FacePtr = Ref<FontFace>;

        Optional<Glyph> ResolveGlyph(const FacePtr& face, UInt32 codepoint, Int size) {
            if (!face) return std::nullopt;
            const auto handle = static_cast<FT_Face>(face->getHandle());
            const auto index = FT_Get_Char_Index(handle, codepoint);
            FT_Fixed advance{};
            if (!index || FT_Get_Advance(handle, index, FT_LOAD_NO_SCALE, &advance)) return std::nullopt;
            return Glyph{face, index,
                         static_cast<Float>(advance) * static_cast<Float>(size) /
                             static_cast<Float>(face->getLineUnits())};
        }

        FacePtr CachedFace(const FsPath& path) {
            static thread_local UnorderedMap<FsPath, FacePtr> s_face_cache;
            if (auto found = s_face_cache.find(path); found != s_face_cache.end()) return found->second;
            auto face = FontFace::Load(path);
            if (s_face_cache.size() >= 12) s_face_cache.clear();
            s_face_cache.emplace(path, face);
            return face;
        }

        FacePtr CachedFontFace(const Font& font) {
            const InstanceID id = font.getInstanceID();
            if (id == 0) return FontFace::Load(font.getBytes());
            static thread_local UnorderedMap<InstanceID, FacePtr> s_font_face_cache;
            if (auto found = s_font_face_cache.find(id); found != s_font_face_cache.end())
                return found->second;
            auto face = FontFace::Load(font.getBytes());
            if (s_font_face_cache.size() >= 12) s_font_face_cache.clear();
            s_font_face_cache.emplace(id, face);
            return face;
        }

        FsPath ProjectFont(const String& name) {
            if (!Project::ActiveProject()) return {};
            FsPath path;
            try {
                path = name.empty() ? FsPath("Fonts/Default.ttf") :
                    std::filesystem::u8path(name.begin(), name.end()).lexically_normal();
            } catch (const std::filesystem::filesystem_error&) {
                return {};
            }
            if (path.has_root_path() || path.empty() || *path.begin() == "..") return {};
            auto extension = path.extension().u8string();
            for (auto& ch : extension) if (ch >= 'A' && ch <= 'Z') ch += 'a' - 'A';
            if (extension != u8".ttf" && extension != u8".otf" && extension != u8".ttc") return {};
            return Project::AssetDirectory() / path;
        }
    }

    FontResolver::FontResolver(const String& project_path) {
        if (auto path = ProjectFont(project_path); !path.empty()) m_paths.push_back(std::move(path));
        addFallbackPaths();
    }

    FontResolver::FontResolver(const Font& font) {
        m_primary_face = CachedFontFace(font);
        addFallbackPaths();
    }

    void FontResolver::addFallbackPaths() {
        m_paths.push_back(FileSystem::GetEngineResPath() / "fonts" / "VonwaonBitmap-16px.ttf");
#ifdef _WIN32
        if (const auto* windows = _wgetenv(L"WINDIR")) {
            const auto folder = FsPath(windows) / "Fonts";
            for (auto name : {"msyh.ttc", "simsun.ttc", "simhei.ttf", "arial.ttf"})
                m_paths.push_back(folder / name);
        }
#else
        m_paths.emplace_back("/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc");
        m_paths.emplace_back("/usr/share/fonts/truetype/wqy/wqy-zenhei.ttc");
        m_paths.emplace_back("/System/Library/Fonts/PingFang.ttc");
        m_paths.emplace_back("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf");
#endif
        m_faces.resize(m_paths.size());
    }

    Optional<Glyph> FontResolver::find(UInt32 codepoint, Int size) {
        if (auto glyph = ResolveGlyph(m_primary_face, codepoint, size)) return glyph;
        for (Size_t i = 0; i < m_faces.size(); ++i) {
            if (i == m_loaded) {
                m_faces[i] = CachedFace(m_paths[i]);
                ++m_loaded;
            }
            if (auto glyph = ResolveGlyph(m_faces[i], codepoint, size)) return glyph;
        }
        return std::nullopt;
    }

    Glyph FontResolver::resolve(UInt32 codepoint, Int size) {
        if (auto glyph = find(codepoint, size)) return *glyph;
        if (codepoint == ' ') return {{}, 0, static_cast<Float>(size) * 0.5f};
        if (auto glyph = find(0xfffd, size)) return *glyph;
        if (auto glyph = find('?', size)) return *glyph;
        return {{}, 1, static_cast<Float>(size)};
    }

    UInt64 Glyph::cacheKey(Int pixels) const {
        return (static_cast<UInt64>(face ? face->getId() : 0) << 32) |
               (static_cast<UInt64>(pixels) << 16) | static_cast<UInt64>(index);
    }

    GlyphBitmap Glyph::rasterize(Int pixels) const {
        GlyphBitmap result;
        if (!face) {
            if (index == 0) return {};
            result.size = {pixels, pixels};
            result.coverage.resize(static_cast<Size_t>(pixels) * static_cast<Size_t>(pixels));
            for (Int y = 0; y < pixels; ++y) {
                auto* row = result.coverage.data() + static_cast<Size_t>(y) * static_cast<Size_t>(pixels);
                if (y == 0 || y == pixels - 1) std::fill_n(row, pixels, 255);
                else row[0] = row[pixels - 1] = 255;
            }
            return result;
        }

        auto font = static_cast<FT_Face>(face->getHandle());
        const auto em = FT_MulDiv(pixels * 64, font->units_per_EM, face->getLineUnits());
        if (FT_Set_Char_Size(font, 0, em, 72, 72) ||
            FT_Load_Glyph(font, static_cast<FT_UInt>(index),
                          FT_LOAD_RENDER | FT_LOAD_NO_HINTING | FT_LOAD_NO_BITMAP))
            return {};
        const auto slot = font->glyph;
        const auto& bitmap = slot->bitmap;
        if (!bitmap.buffer || !bitmap.width || !bitmap.rows ||
            bitmap.width > 1024 || bitmap.rows > 1024 || bitmap.pixel_mode != FT_PIXEL_MODE_GRAY) return {};
        const Int baseline = static_cast<Int>(std::round(
            static_cast<Float>(font->ascender) * static_cast<Float>(pixels) /
            static_cast<Float>(face->getLineUnits())));
        result.offset = {slot->bitmap_left, baseline - slot->bitmap_top};
        result.size = {static_cast<Int>(bitmap.width), static_cast<Int>(bitmap.rows)};
        result.coverage.resize(static_cast<Size_t>(bitmap.width) * static_cast<Size_t>(bitmap.rows));
        const auto* top = bitmap.buffer;
        if (bitmap.pitch < 0) top -= (static_cast<Int>(bitmap.rows) - 1) * bitmap.pitch;
        for (Int y = 0; y < result.size.y; ++y)
            std::copy_n(top + y * bitmap.pitch, bitmap.width,
                        result.coverage.data() + static_cast<Size_t>(y) * bitmap.width);
        return result;
    }

} // namespace dodoe::ui_text
