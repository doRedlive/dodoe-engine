// do@Redlive

#pragma once

#include "dopch.h"

#ifdef DODOE_EDITOR_ENABLED

#include "base_channel.h"
#include <mutex>

namespace dodoe {

    struct EditorPickRequest {
        Int32 x{-1};
        Int32 y{-1};
        UInt64 sequence{0};
    };

    struct EditorPickResult {
        UInt64 sequence{0};
        UInt64 entity_uuid{0};
        Bool handled{false};
    };

    struct PickChannelData {
        // The producer copies this request into each packet until it is resolved.
        EditorPickRequest request;

        void publishResult(EditorPickResult result) {
            std::lock_guard lock(m_mutex);
            m_result = result;
        }

        [[nodiscard]] EditorPickResult takeResult() {
            std::lock_guard lock(m_mutex);
            const auto result = m_result;
            m_result = {};
            return result;
        }

    private:
        std::mutex m_mutex;
        EditorPickResult m_result{};
    };

    using PickChannel = DataChannel<PickChannelData>;

    DODOE_API PickChannel& GetPickChannel();

} // namespace dodoe

#endif // DODOE_EDITOR_ENABLED
