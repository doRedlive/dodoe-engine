// do@Redlive
#include "save_store.h"
#include "project.h"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <cmath>

namespace dodoe {
    namespace {
        namespace fs = std::filesystem;
        using Status = SaveStore::Status;

        bool validData(const Json& value, int depth = 0) {
            if (depth > SaveStore::MaxDepth || value.is_discarded() || value.is_binary()) return false;
            if (value.is_number_float()) return std::isfinite(value.get<double>());
            if (value.is_structured()) {
                for (const auto& child : value) if (!validData(child, depth + 1)) return false;
            }
            return true;
        }

        Status readFile(const FsPath& path, Json& data) {
            std::error_code ec;
            auto size = fs::file_size(path, ec);
            if (ec == std::errc::no_such_file_or_directory) return Status::NotFound;
            if (ec) return Status::IoError;
            if (size > SaveStore::MaxBytes) return Status::TooLarge;
            std::ifstream file(path, std::ios::binary);
            std::string bytes(static_cast<size_t>(size), '\0');
            if (!file.read(bytes.data(), static_cast<std::streamsize>(size))) return Status::IoError;
            try {
                auto parsed = Json::parse(bytes, [](int depth, Json::parse_event_t, Json&) {
                    if (depth > SaveStore::MaxDepth + 2) throw Status::Corrupt;
                    return true;
                });
                if (!parsed.is_object() || !parsed.contains("version") || parsed["version"] != 1 ||
                    !parsed.contains("data") || !validData(parsed["data"])) return Status::Corrupt;
                data = std::move(parsed["data"]);
                return Status::Ok;
            } catch (const Json::exception&) {
                return Status::Corrupt;
            } catch (Status status) {
                return status;
            }
        }

        Status replaceFile(const FsPath& path, const std::string& bytes) {
            FsPath temp = path;
            temp += ".tmp";
            std::error_code ec;
            fs::remove(temp, ec);
            if (ec) return Status::IoError;
            std::ofstream out(temp, std::ios::binary | std::ios::trunc);
            out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
            out.close();
            if (out) {
                fs::rename(temp, path, ec);
                if (!ec) return Status::Ok;
            }
            fs::remove(temp, ec);
            return Status::IoError;
        }
    }

    SaveStore SaveStore::ForActiveProject() {
        auto project = Project::ActiveProject();
        if (!project || project->config().project_path.empty()) return SaveStore(FsPath{});
        FsPath root;
#ifdef _WIN32
        if (const auto* dir = _wgetenv(L"LOCALAPPDATA")) root = dir;
#else
        if (const auto* dir = std::getenv("XDG_DATA_HOME")) root = dir;
        if (!root.is_absolute()) {
            if (const auto* home = std::getenv("HOME")) root = FsPath(home) / ".local" / "share";
        }
#endif
        if (!root.is_absolute()) return SaveStore(FsPath{});
        std::error_code ec;
        const auto path = fs::weakly_canonical(project->config().project_path, ec);
        if (ec) return SaveStore(FsPath{});
        // Project names need not be unique. Keep the folder stable across process restarts.
        UInt64 id = 14695981039346656037ull;
        for (auto byte : path.generic_u8string()) id = (id ^ static_cast<unsigned char>(byte)) * 1099511628211ull;
        return SaveStore(root / "Dodoe" / "Saves" / std::to_string(id));
    }

    const char* SaveStore::Message(Status status) {
        switch (status) {
        case Status::Ok: return "ok";
        case Status::InvalidSlot: return "invalid_slot";
        case Status::Unavailable: return "unavailable";
        case Status::NotFound: return "not_found";
        case Status::Corrupt: return "corrupt";
        case Status::TooLarge: return "too_large";
        case Status::InvalidData: return "invalid_data";
        default: return "io_error";
        }
    }

    SaveStore::Status SaveStore::resolve(const std::string& slot, FsPath& path) const {
        if (slot.empty() || slot.size() > 64 || !std::all_of(slot.begin(), slot.end(), [](char c) {
            return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                   (c >= '0' && c <= '9') || c == '_' || c == '-';
        })) return Status::InvalidSlot;
        if (m_directory.empty()) return Status::Unavailable;
        path = m_directory / ("slot-" + slot + ".json");
        return Status::Ok;
    }

    SaveStore::Status SaveStore::exists(const std::string& slot) const {
        FsPath path;
        if (auto s = resolve(slot, path); s != Status::Ok) return s;
        std::error_code ec;
        if (fs::is_regular_file(path, ec)) return Status::Ok;
        return !ec || ec == std::errc::no_such_file_or_directory ? Status::NotFound : Status::IoError;
    }

    SaveStore::Status SaveStore::readSlot(const std::string& slot, Json& data, bool backup) const {
        FsPath path;
        if (auto s = resolve(slot, path); s != Status::Ok) return s;
        if (backup) path += ".bak";
        return readFile(path, data);
    }

    SaveStore::Status SaveStore::writeSlot(const std::string& slot, const Json& data) const {
        FsPath path;
        if (auto s = resolve(slot, path); s != Status::Ok) return s;
        if (!validData(data)) return Status::InvalidData;
        std::string bytes;
        try {
            bytes = Json{{"version", 1}, {"data", data}}.dump();
        } catch (const Json::exception&) {
            return Status::InvalidData;
        }
        if (bytes.size() > MaxBytes) return Status::TooLarge;

        std::error_code ec;
        fs::create_directories(m_directory, ec);
        if (ec) return Status::IoError;
        Json previous;
        const auto status = readFile(path, previous);
        if (status == Status::IoError) return status;
        if (status == Status::Ok) {
            FsPath backup = path;
            backup += ".bak";
            if (auto s = replaceFile(backup, Json{{"version", 1}, {"data", previous}}.dump()); s != Status::Ok) return s;
        }
        return replaceFile(path, bytes);
    }

    SaveStore::Status SaveStore::deleteSlot(const std::string& slot) const {
        FsPath path;
        if (auto s = resolve(slot, path); s != Status::Ok) return s;
        std::error_code ec;
        FsPath backup = path;
        backup += ".bak";
        const bool had_backup = fs::remove(backup, ec);
        if (ec) return Status::IoError;
        const bool removed = fs::remove(path, ec);
        if (ec) return Status::IoError;
        return removed || had_backup ? Status::Ok : Status::NotFound;
    }
}
