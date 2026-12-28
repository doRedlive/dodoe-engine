// do@Redlive
#pragma once

#include "dopch.h"
#include "runtime/core/utils/json.h"

namespace dodoe {

    // Synchronous, per-user storage. A slot is a name, never a path.
    class DODOE_API SaveStore {
    public:
        enum class Status { Ok, InvalidSlot, Unavailable, NotFound, Corrupt, TooLarge, InvalidData, IoError };
        static constexpr size_t MaxBytes = 8 * 1024 * 1024;
        static constexpr int MaxDepth = 64;

        explicit SaveStore(FsPath directory) : m_directory(std::move(directory)) {}
        [[nodiscard]] static SaveStore ForActiveProject();
        [[nodiscard]] bool isValid() const { return !m_directory.empty(); }
        [[nodiscard]] static const char* Message(Status status);
        [[nodiscard]] Status readSlot(const std::string& slot, Json& data, bool backup = false) const;
        [[nodiscard]] Status writeSlot(const std::string& slot, const Json& data) const;
        [[nodiscard]] Status deleteSlot(const std::string& slot) const;
        [[nodiscard]] Status exists(const std::string& slot) const;

    private:
        Status resolve(const std::string& slot, FsPath& path) const;
        FsPath m_directory;
    };
}
