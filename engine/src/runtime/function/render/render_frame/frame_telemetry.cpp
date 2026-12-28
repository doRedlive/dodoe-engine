// do@Redlive

#include "frame_telemetry.h"

#include <sstream>

namespace dodoe {

    String FrameTelemetry::toJSON() const {
        std::ostringstream ss;
        ss << "{";
        ss << "\"frame\":" << frame_number << ",";
        ss << "\"delta_ms\":" << delta_time_ms << ",";
        ss << "\"game_ms\":" << game_thread_ms << ",";
        ss << "\"ecs_wait_ms\":" << ecs_wait_ms << ",";
        ss << "\"queue_ms\":" << queue_ms << ",";
        ss << "\"deferred_ticks\":" << deferred_ticks << ",";
        ss << "\"gpu_wait_ms\":" << gpu_wait_ms << ",";
        ss << "\"render_ms\":" << render_thread_ms << ",";
        ss << "\"gpu_ms\":" << gpu_frame_ms << ",";
        ss << "\"upload_bytes\":" << upload_bytes << ",";
        ss << "\"upload_stall\":" << upload_stall_count << ",";
        ss << "\"upload_overflow\":" << upload_overflow_count << ",";
        ss << "\"arena_mb\":" << frame_arena_used_mb << ",";
        ss << "\"arena_peak_mb\":" << frame_arena_peak_mb << ",";
        ss << "\"draw_counters_available\":" << (draw_counters_available ? "true" : "false") << ",";
        ss << "\"draw_calls\":" << draw_call_count << ",";
        ss << "\"indirect_draws\":" << indirect_draw_call_count << ",";
        ss << "\"dispatches\":" << dispatch_count << ",";
        ss << "\"barriers\":" << barrier_count << ",";
        ss << "\"drawn_instances\":" << drawn_instance_count << ",";
        ss << "\"pending_deletions\":" << pending_deletion_count;
        ss << "}";
        return String(ss.str());
    }

#ifdef DODOE_PERF_ENABLED
    RenderFrameCounters& RenderFrameCounters::Self() {
        static RenderFrameCounters instance;
        return instance;
    }

    void RenderFrameCounters::reset() {
        m_draw_calls.store(0, std::memory_order_relaxed);
        m_indirect_draw_calls.store(0, std::memory_order_relaxed);
        m_dispatches.store(0, std::memory_order_relaxed);
        m_barriers.store(0, std::memory_order_relaxed);
        m_drawn_instances.store(0, std::memory_order_relaxed);
    }

    void RenderFrameCounters::addDrawCall(UInt32 instance_count) {
        m_draw_calls.fetch_add(1, std::memory_order_relaxed);
        m_drawn_instances.fetch_add(instance_count, std::memory_order_relaxed);
    }

    void RenderFrameCounters::addIndirectDrawCall(UInt32 draw_count) {
        m_indirect_draw_calls.fetch_add(draw_count, std::memory_order_relaxed);
    }

    void RenderFrameCounters::addDispatch() {
        m_dispatches.fetch_add(1, std::memory_order_relaxed);
    }

    void RenderFrameCounters::addBarrier() {
        m_barriers.fetch_add(1, std::memory_order_relaxed);
    }
#else
    RenderFrameCounters& RenderFrameCounters::Self() {
        static RenderFrameCounters instance;
        return instance;
    }
#endif

    void FrameTelemetryCollector::record(const FrameTelemetry& telemetry) {
        std::lock_guard lock(m_mutex);
        m_history[m_write_index] = telemetry;
        m_write_index = (m_write_index + 1) % kHistorySize;
        if (m_count < kHistorySize) {
            m_count++;
        }
    }

    FrameTelemetry FrameTelemetryCollector::current() const {
        return previous(0);
    }

    FrameTelemetry FrameTelemetryCollector::previous(UInt32 frames_ago) const {
        std::lock_guard lock(m_mutex);
        if (frames_ago >= m_count) return {};
        Size_t idx = (m_write_index + kHistorySize - 1 - frames_ago) % kHistorySize;
        return m_history[idx];
    }

    DynamicArray<FrameTelemetry> FrameTelemetryCollector::snapshot() const {
        DynamicArray<FrameTelemetry> result;
        result.reserve(kHistorySize);
        std::lock_guard lock(m_mutex);
        const Size_t first = (m_write_index + kHistorySize - m_count) % kHistorySize;
        for (Size_t i = 0; i < m_count; ++i) {
            result.push_back(m_history[(first + i) % kHistorySize]);
        }
        return result;
    }

} // namespace dodoe
