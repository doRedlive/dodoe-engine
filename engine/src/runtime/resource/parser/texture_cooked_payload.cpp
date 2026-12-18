// do@Redlive

#include "texture_cooked_payload.h"

#include "runtime/core/math/math.h"
#include "runtime/core/utils/uuid.h"

#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>

namespace dodoe {

    namespace {
        constexpr UInt32 kPayloadMagic = 0x58455444u;
        constexpr UInt16 kPayloadVersion = 3;
        constexpr UInt16 kMipGeneratorVersion = 2;
        constexpr UInt32 kMaxMipCount = 32;
        constexpr UInt64 kMaxPayloadBytes = 8ull * 1024ull * 1024ull * 1024ull;
        constexpr UInt64 kFnvOffsetBasis = 14695981039346656037ull;
        constexpr UInt64 kFnvPrime = 1099511628211ull;

        class PayloadStream {
        public:
            explicit PayloadStream(std::istream& stream) : m_input(&stream) {}
            explicit PayloadStream(std::ostream& stream) : m_output(&stream) {}

            template<typename T>
            Bool read(T& value) {
                m_input->read(reinterpret_cast<char*>(&value), static_cast<std::streamsize>(sizeof(T)));
                return m_input->good();
            }

            template<typename T>
            Bool write(const T& value) {
                m_output->write(reinterpret_cast<const char*>(&value), static_cast<std::streamsize>(sizeof(T)));
                return m_output->good();
            }

            Bool readBytes(DynamicArray<UByte>& bytes, const Size_t size) {
                if (size > static_cast<Size_t>((std::numeric_limits<std::streamsize>::max)())) return false;
                bytes.resize(size);
                if (size != 0) m_input->read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(size));
                return size == 0 || m_input->good();
            }

            Bool writeBytes(const UByte* bytes, const Size_t size) {
                if (size > static_cast<Size_t>((std::numeric_limits<std::streamsize>::max)())) return false;
                if (size != 0) m_output->write(reinterpret_cast<const char*>(bytes), static_cast<std::streamsize>(size));
                return size == 0 || m_output->good();
            }

            Bool atEnd() {
                return m_input->peek() == std::char_traits<char>::eof();
            }

        private:
            std::istream* m_input{nullptr};
            std::ostream* m_output{nullptr};
        };

        Bool CalculateByteSize(const UInt32 width, const UInt32 height, const UInt32 bytes_per_pixel,
                               Size_t& out_size) {
            if (width == 0 || height == 0 || bytes_per_pixel == 0) return false;
            constexpr Size_t max_size = (std::numeric_limits<Size_t>::max)();
            const Size_t w = static_cast<Size_t>(width);
            const Size_t h = static_cast<Size_t>(height);
            if (w > max_size / h || w * h > max_size / bytes_per_pixel) return false;
            out_size = w * h * bytes_per_pixel;
            return true;
        }

        UInt32 FullMipCount(UInt32 width, UInt32 height) {
            UInt32 count = 1;
            while (width > 1 || height > 1) {
                width = Math::Max(width / 2u, 1u);
                height = Math::Max(height / 2u, 1u);
                ++count;
            }
            return count;
        }

        Bool CalculatePayloadSize(const UInt32 width, const UInt32 height, const UInt32 bytes_per_pixel,
                                  const UInt32 mip_count, UInt64& out_size) {
            constexpr UInt64 header_size = sizeof(UInt32) + sizeof(UInt16) * 2u + sizeof(UInt32) * 4u +
                sizeof(UInt8) * 2u + sizeof(UInt64) * 4u;
            Size_t level_size = 0;
            if (!CalculateByteSize(width, height, bytes_per_pixel, level_size)) return false;
            out_size = header_size + static_cast<UInt64>(level_size);
            if (out_size > kMaxPayloadBytes) return false;
            UInt32 mip_width = width;
            UInt32 mip_height = height;
            for (UInt32 mip = 1; mip < mip_count; ++mip) {
                mip_width = Math::Max(mip_width / 2u, 1u);
                mip_height = Math::Max(mip_height / 2u, 1u);
                if (!CalculateByteSize(mip_width, mip_height, bytes_per_pixel, level_size) ||
                    static_cast<UInt64>(level_size) > kMaxPayloadBytes - out_size) return false;
                out_size += static_cast<UInt64>(level_size);
            }
            return true;
        }

        void UpdatePayloadHash(UInt64& hash, const UByte* bytes, const Size_t size) {
            for (Size_t index = 0; index < size; ++index) {
                hash ^= bytes[index];
                hash *= kFnvPrime;
            }
        }

        UInt64 HashText(const String& value) {
            UInt64 hash = kFnvOffsetBasis;
            for (const unsigned char byte : value) {
                hash ^= byte;
                hash *= kFnvPrime;
            }
            return hash;
        }

        Bool ReadHeader(PayloadStream& stream, UInt32& magic, UInt16& version, UInt16& mip_generator_version,
                        UInt32& width, UInt32& height, UInt32& channels, UInt8& is_hdr,
                        UInt8& flip_vertical, UInt32& mip_count, UInt64& source_size,
                        UInt64& source_write_time, UInt64& import_signature, UInt64& payload_hash) {
            return stream.read(magic) && stream.read(version) && stream.read(mip_generator_version) &&
                stream.read(width) && stream.read(height) && stream.read(channels) && stream.read(is_hdr) &&
                stream.read(flip_vertical) && stream.read(mip_count) && stream.read(source_size) &&
                stream.read(source_write_time) && stream.read(import_signature) && stream.read(payload_hash);
        }

        Bool IsHeaderCompatible(const UInt32 magic, const UInt16 version, const UInt16 mip_generator_version,
                                const UInt32 width, const UInt32 height, const UInt32 channels,
                                const UInt8 is_hdr, const UInt8 cached_flip_vertical, const UInt32 mip_count,
                                const UInt64 cached_source_size, const UInt64 cached_source_write_time,
                                const UInt64 cached_signature, const UInt64 payload_file_size,
                                const TextureCookedSourceStamp& source_stamp, const Bool flip_vertical,
                                const Bool generate_mipmaps, const UInt64 import_signature) {
            if (magic != kPayloadMagic || version != kPayloadVersion ||
                mip_generator_version != kMipGeneratorVersion || width == 0 || height == 0 ||
                width > static_cast<UInt32>((std::numeric_limits<Int32>::max)()) ||
                height > static_cast<UInt32>((std::numeric_limits<Int32>::max)()) ||
                channels == 0 || channels > 4 || is_hdr > 1 || cached_flip_vertical > 1 ||
                mip_count == 0 || mip_count > kMaxMipCount ||
                mip_count != (generate_mipmaps ? FullMipCount(width, height) : 1u) ||
                cached_source_size != source_stamp.file_size ||
                cached_source_write_time != source_stamp.write_time ||
                cached_signature != import_signature) return false;

            UInt64 expected_size = 0;
            return CalculatePayloadSize(width, height, is_hdr ? 16u : 4u, mip_count, expected_size) &&
                payload_file_size == expected_size &&
                cached_flip_vertical == static_cast<UInt8>(flip_vertical);
        }

        Bool ReadCompatibleHeader(const TextureCookedSourceStamp& source_stamp,
                                  const FsPath& payload_path, const Bool flip_vertical,
                                  const Bool generate_mipmaps, const UInt64 import_signature, PayloadStream& stream,
                                  UInt64& payload_file_size, UInt32& width, UInt32& height,
                                  UInt32& channels, UInt8& is_hdr, UInt32& mip_count,
                                  UInt64& expected_payload_hash) {
            std::error_code ec;
            const UInt64 file_size = static_cast<UInt64>(std::filesystem::file_size(payload_path, ec));
            if (ec || file_size > kMaxPayloadBytes) return false;

            UInt32 magic = 0;
            UInt16 version = 0;
            UInt16 mip_generator_version = 0;
            UInt8 cached_flip_vertical = 0;
            UInt64 cached_source_size = 0;
            UInt64 cached_source_write_time = 0;
            UInt64 cached_signature = 0;
            if (!ReadHeader(stream, magic, version, mip_generator_version, width, height, channels, is_hdr,
                            cached_flip_vertical, mip_count, cached_source_size, cached_source_write_time,
                            cached_signature, expected_payload_hash) ||
                !IsHeaderCompatible(magic, version, mip_generator_version, width, height, channels, is_hdr,
                                    cached_flip_vertical, mip_count, cached_source_size, cached_source_write_time,
                                    cached_signature, file_size, source_stamp, flip_vertical,
                                    generate_mipmaps, import_signature)) return false;
            payload_file_size = file_size;
            return true;
        }
    }

    FsPath TextureCookedPayloadFile::GetPath(const String& absolute_source_path, const FsPath& derived_data_root) {
        const String normalized_path(FsPath(absolute_source_path).lexically_normal().generic_string());
        return derived_data_root / (std::to_string(HashText(normalized_path)) + ".dctex");
    }

    UInt64 TextureCookedPayloadFile::ComputeSignature(const Json& settings, const String& importer) {
        String payload(settings.dump());
        payload.push_back('\0');
        payload.append(importer.data(), importer.size());
        return HashText(payload);
    }

    Bool TextureCookedPayloadFile::CaptureSourceStamp(const String& absolute_source_path,
                                                       TextureCookedSourceStamp& out_stamp) {
        std::error_code ec;
        const FsPath source_path(absolute_source_path);
        const UInt64 file_size = static_cast<UInt64>(std::filesystem::file_size(source_path, ec));
        if (ec) return false;
        const auto write_time = std::filesystem::last_write_time(source_path, ec);
        if (ec) return false;
        out_stamp.file_size = file_size;
        out_stamp.write_time = static_cast<UInt64>(write_time.time_since_epoch().count());
        return true;
    }

    Bool TextureCookedPayloadFile::HasCompatibleMetadata(const String& absolute_source_path,
                                                          const FsPath& payload_path,
                                                          const Bool flip_vertical,
                                                          const Bool generate_mipmaps,
                                                          const UInt64 import_signature) {
        TextureCookedSourceStamp source_stamp{};
        if (!CaptureSourceStamp(absolute_source_path, source_stamp)) return false;
        std::ifstream file(payload_path, std::ios::binary);
        if (!file.is_open()) return false;
        PayloadStream stream(file);
        UInt64 payload_file_size = 0;
        UInt32 width = 0;
        UInt32 height = 0;
        UInt32 channels = 0;
        UInt8 is_hdr = 0;
        UInt32 mip_count = 0;
        UInt64 payload_hash = 0;
        const Bool compatible = ReadCompatibleHeader(source_stamp, payload_path, flip_vertical,
            generate_mipmaps, import_signature, stream, payload_file_size, width, height,
            channels, is_hdr, mip_count, payload_hash);
        return compatible;
    }

    Bool TextureCookedPayloadFile::Load(const String& absolute_source_path, const FsPath& payload_path,
                                         const Bool flip_vertical, const Bool generate_mipmaps,
                                         const UInt64 import_signature, TextureCookedPayload& out_payload) {
        DO_PROFILE_SCOPE_CATEGORY("TextureCookedPayloadFile::Load", "asset");
        const auto miss = [] {
            TextureBlob::RecordCacheResult(false, 0);
            return false;
        };
        TextureCookedSourceStamp initial_source_stamp{};
        if (!CaptureSourceStamp(absolute_source_path, initial_source_stamp)) return miss();
        std::ifstream file(payload_path, std::ios::binary);
        if (!file.is_open()) return miss();
        PayloadStream stream(file);
        UInt64 payload_file_size = 0;
        UInt32 width = 0;
        UInt32 height = 0;
        UInt32 channels = 0;
        UInt8 is_hdr = 0;
        UInt32 mip_count = 0;
        UInt64 expected_payload_hash = 0;
        if (!ReadCompatibleHeader(initial_source_stamp, payload_path, flip_vertical, generate_mipmaps,
                                 import_signature, stream, payload_file_size, width, height,
                                 channels, is_hdr, mip_count, expected_payload_hash)) return miss();

        const UInt32 bytes_per_pixel = is_hdr ? 16u : 4u;
        Size_t base_size = 0;
        if (!CalculateByteSize(width, height, bytes_per_pixel, base_size)) return miss();
        DynamicArray<UByte> base_pixels{};
        if (!stream.readBytes(base_pixels, base_size)) return miss();
        UInt64 actual_hash = kFnvOffsetBasis;
        UpdatePayloadHash(actual_hash, base_pixels.data(), base_pixels.size());

        DynamicArray<DynamicArray<UByte>> mip_levels{};
        mip_levels.reserve(mip_count - 1u);
        UInt32 mip_width = width;
        UInt32 mip_height = height;
        for (UInt32 mip = 1; mip < mip_count; ++mip) {
            mip_width = Math::Max(mip_width / 2u, 1u);
            mip_height = Math::Max(mip_height / 2u, 1u);
            Size_t mip_size = 0;
            if (!CalculateByteSize(mip_width, mip_height, bytes_per_pixel, mip_size)) return miss();
            DynamicArray<UByte> mip_bytes{};
            if (!stream.readBytes(mip_bytes, mip_size)) return miss();
            UpdatePayloadHash(actual_hash, mip_bytes.data(), mip_bytes.size());
            mip_levels.push_back(std::move(mip_bytes));
        }
        if (!stream.atEnd() || actual_hash != expected_payload_hash) return miss();

        TextureCookedSourceStamp final_source_stamp{};
        if (!CaptureSourceStamp(absolute_source_path, final_source_stamp) ||
            final_source_stamp.file_size != initial_source_stamp.file_size ||
            final_source_stamp.write_time != initial_source_stamp.write_time) return miss();
        out_payload.base_level.loadOwnedPixels(static_cast<Int32>(width), static_cast<Int32>(height),
                                               static_cast<Int32>(channels), is_hdr != 0,
                                               std::move(base_pixels));
        if (!out_payload.base_level.isValid()) return miss();
        out_payload.mip_levels = std::move(mip_levels);
        out_payload.mip_count = mip_count;
        TextureBlob::RecordCacheResult(true, payload_file_size);
        return true;
    }

    Bool TextureCookedPayloadFile::Save(const String& absolute_source_path, const FsPath& payload_path,
                                         const Bool flip_vertical, const UInt64 import_signature,
                                         const TextureCookedSourceStamp& decode_source_stamp,
                                         const TextureCookedPayload& payload) {
        DO_PROFILE_SCOPE_CATEGORY("TextureCookedPayloadFile::Save", "asset");
        const TextureBlob& base_level = payload.base_level;
        const UInt32 mip_count = payload.mip_count;
        if (!base_level.isValid() || base_level.width <= 0 || base_level.height <= 0 ||
            mip_count == 0 || mip_count > kMaxMipCount || mip_count != payload.mip_levels.size() + 1u ||
            mip_count != (payload.mip_levels.empty() ? 1u : FullMipCount(
                static_cast<UInt32>(base_level.width), static_cast<UInt32>(base_level.height)))) return false;

        TextureCookedSourceStamp current_stamp{};
        if (!CaptureSourceStamp(absolute_source_path, current_stamp) ||
            current_stamp.file_size != decode_source_stamp.file_size ||
            current_stamp.write_time != decode_source_stamp.write_time) return false;

        const UInt32 width = static_cast<UInt32>(base_level.width);
        const UInt32 height = static_cast<UInt32>(base_level.height);
        const UInt32 channels = static_cast<UInt32>(base_level.channels);
        const UInt32 bytes_per_pixel = base_level.is_hdr ? 16u : 4u;
        Size_t base_size = 0;
        UInt64 expected_file_size = 0;
        if (!CalculateByteSize(width, height, bytes_per_pixel, base_size) ||
            !CalculatePayloadSize(width, height, bytes_per_pixel, mip_count, expected_file_size)) return false;

        UInt64 payload_hash = kFnvOffsetBasis;
        UpdatePayloadHash(payload_hash, static_cast<const UByte*>(base_level.pixels), base_size);
        UInt32 mip_width = width;
        UInt32 mip_height = height;
        for (UInt32 mip = 1; mip < mip_count; ++mip) {
            mip_width = Math::Max(mip_width / 2u, 1u);
            mip_height = Math::Max(mip_height / 2u, 1u);
            Size_t expected_mip_size = 0;
            if (!CalculateByteSize(mip_width, mip_height, bytes_per_pixel, expected_mip_size) ||
                payload.mip_levels[mip - 1u].size() != expected_mip_size) return false;
            UpdatePayloadHash(payload_hash, payload.mip_levels[mip - 1u].data(), expected_mip_size);
        }

        std::error_code ec;
        std::filesystem::create_directories(payload_path.parent_path(), ec);
        if (ec) return false;
        const UInt64 temp_suffix = static_cast<UInt64>(UUID::Generate());
        const FsPath temp_path(payload_path.string() + ".tmp." + std::to_string(temp_suffix));
        std::ofstream file(temp_path, std::ios::binary | std::ios::trunc);
        if (!file.is_open()) return false;
        PayloadStream stream(file);
        const UInt32 magic = kPayloadMagic;
        const UInt16 version = kPayloadVersion;
        const UInt16 mip_generator_version = kMipGeneratorVersion;
        const UInt8 is_hdr = base_level.is_hdr ? 1u : 0u;
        const UInt8 cached_flip_vertical = flip_vertical ? 1u : 0u;
        Bool write_ok = stream.write(magic) && stream.write(version) && stream.write(mip_generator_version) &&
            stream.write(width) && stream.write(height) && stream.write(channels) && stream.write(is_hdr) &&
            stream.write(cached_flip_vertical) && stream.write(mip_count) &&
            stream.write(decode_source_stamp.file_size) && stream.write(decode_source_stamp.write_time) &&
            stream.write(import_signature) && stream.write(payload_hash) &&
            stream.writeBytes(static_cast<const UByte*>(base_level.pixels), base_size);
        for (UInt32 mip = 1; write_ok && mip < mip_count; ++mip) {
            write_ok = stream.writeBytes(payload.mip_levels[mip - 1u].data(), payload.mip_levels[mip - 1u].size());
        }
        file.flush();
        write_ok = write_ok && file.good();
        file.close();
        write_ok = write_ok && !file.fail();
        if (!write_ok) {
            std::filesystem::remove(temp_path, ec);
            return false;
        }

        if (!CaptureSourceStamp(absolute_source_path, current_stamp) ||
            current_stamp.file_size != decode_source_stamp.file_size ||
            current_stamp.write_time != decode_source_stamp.write_time) {
            std::filesystem::remove(temp_path, ec);
            return false;
        }
        const UInt64 actual_file_size = static_cast<UInt64>(std::filesystem::file_size(temp_path, ec));
        if (ec || actual_file_size != expected_file_size) {
            std::filesystem::remove(temp_path, ec);
            return false;
        }

        std::filesystem::rename(temp_path, payload_path, ec);
        if (ec && std::filesystem::exists(payload_path)) {
            const FsPath backup_path(payload_path.string() + ".bak." + std::to_string(temp_suffix));
            std::error_code backup_error;
            std::filesystem::rename(payload_path, backup_path, backup_error);
            if (!backup_error) {
                ec.clear();
                std::filesystem::rename(temp_path, payload_path, ec);
                if (ec) {
                    std::error_code restore_error;
                    std::filesystem::rename(backup_path, payload_path, restore_error);
                } else {
                    std::error_code remove_error;
                    std::filesystem::remove(backup_path, remove_error);
                }
            }
        }
        if (ec) {
            std::filesystem::remove(temp_path, ec);
            return false;
        }
        TextureBlob::RecordCacheWrite(actual_file_size);
        return true;
    }

} // namespace dodoe