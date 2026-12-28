// do@Redlive
#include "font_asset.h"

#include "runtime/core/project/project.h"
#include "runtime/resource/file/file_system.h"

#include <atomic>
#include <cmath>
#include <cstdlib>
#include <fstream>

#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_ADVANCES_H

namespace dodoe::ui_text {

    // Each cached face owns its FreeType context and the bytes backing the memory face.
    class FontFace {
        std::vector<UInt8> m_bytes;
        FT_Library m_library{};
    public:
        UInt32 id{};
        FT_Face handle{};
        int line_units{};

        FontFace() = default;
        FontFace(const FontFace&) = delete;
        FontFace& operator=(const FontFace&) = delete;
        ~FontFace() {
            if (handle) FT_Done_Face(handle);
            if (m_library) FT_Done_FreeType(m_library);
        }

        static std::shared_ptr<const FontFace> load(const FsPath& path) {
            std::ifstream file(path, std::ios::binary | std::ios::ate);
            const std::streamoff length = file.tellg();
            if (length < 16 || length > 64 * 1024 * 1024) return {};
            auto face = std::make_shared<FontFace>();
            auto& bytes = face->m_bytes;
            bytes.resize(static_cast<size_t>(length));
            file.seekg(0);
            if (!file.read(reinterpret_cast<char*>(bytes.data()), length)) return {};
            if (FT_Init_FreeType(&face->m_library) ||
                FT_New_Memory_Face(face->m_library, bytes.data(), static_cast<FT_Long>(length), 0, &face->handle) ||
                !FT_IS_SCALABLE(face->handle) || FT_Select_Charmap(face->handle, FT_ENCODING_UNICODE)) return {};
            face->line_units = face->handle->ascender - face->handle->descender;
            if (face->line_units <= 0) return {};
            static std::atomic<UInt32> next_id{1};
            face->id = next_id++;
            return face;
        }
    };

    namespace {
        using FacePtr = std::shared_ptr<const FontFace>;

        FacePtr cachedFace(const FsPath& path) {
            static thread_local std::unordered_map<FsPath, FacePtr> cache;
            if (auto found = cache.find(path); found != cache.end()) return found->second;
            auto face = FontFace::load(path);
            if (cache.size() >= 12) cache.clear();
            cache.emplace(path, face);
            return face;
        }

        FsPath projectFont(const String& name) {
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

    FontAsset::FontAsset(const String& project_path) {
        if (auto path = projectFont(project_path); !path.empty()) m_paths.push_back(std::move(path));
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

    std::optional<Glyph> FontAsset::find(unsigned codepoint, int size) {
        for (Size_t i = 0; i < m_faces.size(); ++i) {
            if (i == m_loaded) {
                m_faces[i] = cachedFace(m_paths[i]);
                ++m_loaded;
            }
            const auto& face = m_faces[i];
            if (!face) continue;
            const auto index = FT_Get_Char_Index(face->handle, codepoint);
            FT_Fixed advance{};
            if (!index || FT_Get_Advance(face->handle, index, FT_LOAD_NO_SCALE, &advance)) continue;
            return Glyph{face, index, float(advance) * size / face->line_units};
        }
        return std::nullopt;
    }

    Glyph FontAsset::resolve(unsigned codepoint, int size) {
        if (auto glyph = find(codepoint, size)) return *glyph;
        if (codepoint == ' ') return {{}, 0, size * 0.5f};
        if (auto glyph = find(0xfffd, size)) return *glyph;
        if (auto glyph = find('?', size)) return *glyph;
        return {{}, 1, float(size)}; // Visible placeholder even when all files are absent.
    }

    UInt64 Glyph::cacheKey(int pixels) const {
        // A TrueType glyph index occupies 16 bits. The face id changes on reload.
        return (UInt64(face ? face->id : 0) << 32) | (UInt64(pixels) << 16) | UInt64(index);
    }

    GlyphBitmap Glyph::rasterize(int pixels) const {
        GlyphBitmap result;
        if (!face) {
            if (index == 0) return {};
            result.size = {pixels, pixels};
            result.coverage.resize(pixels * pixels);
            for (int y = 0; y < pixels; ++y) {
                auto* row = result.coverage.data() + y * pixels;
                if (y == 0 || y == pixels - 1) std::fill_n(row, pixels, 255);
                else row[0] = row[pixels - 1] = 255;
            }
            return result;
        }

        auto font = face->handle;
        // Match the logical ascender-to-descender height used during measurement.
        const auto em = FT_MulDiv(pixels * 64, font->units_per_EM, face->line_units);
        if (FT_Set_Char_Size(font, 0, em, 72, 72) ||
            FT_Load_Glyph(font, index, FT_LOAD_RENDER | FT_LOAD_NO_HINTING | FT_LOAD_NO_BITMAP)) return {};
        const auto slot = font->glyph;
        const auto& bitmap = slot->bitmap;
        if (!bitmap.buffer || !bitmap.width || !bitmap.rows ||
            bitmap.width > 1024 || bitmap.rows > 1024 || bitmap.pixel_mode != FT_PIXEL_MODE_GRAY) return {};
        const int baseline = int(std::round(float(font->ascender) * pixels / face->line_units));
        result.offset = {slot->bitmap_left, baseline - slot->bitmap_top};
        result.size = {int(bitmap.width), int(bitmap.rows)};
        result.coverage.resize(bitmap.width * bitmap.rows);
        const auto* top = bitmap.buffer;
        if (bitmap.pitch < 0) top -= (int(bitmap.rows) - 1) * bitmap.pitch;
        for (int y = 0; y < result.size.y; ++y)
            std::copy_n(top + y * bitmap.pitch, bitmap.width, result.coverage.data() + y * bitmap.width);
        return result;
    }

} // namespace dodoe::ui_text
