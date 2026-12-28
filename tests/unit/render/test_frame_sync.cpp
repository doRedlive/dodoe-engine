#include <gtest/gtest.h>

#include "runtime/core/thread/render_thread.h"
#include "runtime/core/thread/wait_group.h"
#include "runtime/core/channel/pick_channel.h"
#include "runtime/function/render/render_frame/frame_telemetry.h"
#include "runtime/function/render/render_view/render_viewport.h"

#include <atomic>
#include <future>
#include <thread>
#include <vector>

namespace {
    using namespace dodoe;

    TEST(FrameSync, InlineSubmissionRunsOnCallerAndStopsCleanly) {
        RenderThread consumer;
        EXPECT_FALSE(consumer.canSubmitFrame());
        consumer.start(false);
        std::thread::id caller;
        ASSERT_TRUE(consumer.canSubmitFrame());
        ASSERT_TRUE(consumer.submitFrame(RenderFrameTask([&] { caller = std::this_thread::get_id(); })));
        EXPECT_EQ(caller, std::this_thread::get_id());
        consumer.stop();
        EXPECT_FALSE(consumer.canSubmitFrame());
        EXPECT_FALSE(consumer.submitFrame(RenderFrameTask([] {})));
    }

    TEST(FrameSync, RunningFrameAndQueuedFrameUseBothSlots) {
        std::promise<void> entered, release;
        auto gate = release.get_future();
        std::vector<int> order;
        RenderThread consumer;
        consumer.start(true);
        ASSERT_TRUE(consumer.submitFrame(RenderFrameTask([&] {
            entered.set_value();
            gate.wait();
            order.push_back(1);
        })));
        entered.get_future().wait();
        EXPECT_TRUE(consumer.canSubmitFrame());
        EXPECT_TRUE(consumer.submitFrame(RenderFrameTask([&] { order.push_back(2); })));
        EXPECT_FALSE(consumer.canSubmitFrame());
        release.set_value();
        consumer.waitIdle();
        EXPECT_TRUE(consumer.canSubmitFrame());
        EXPECT_EQ(order, (std::vector<int>{1, 2}));
    }

    TEST(FrameSync, GroupPublishesResultsEvenWhenWorkersFinishFirst) {
        WaitGroup empty(0);
        empty.wait();
        WaitGroup alreadyDone(1);
        alreadyDone.done();
        alreadyDone.wait();
        for (int i = 0; i < 32; ++i) {
            int first = 0, second = 0;
            WaitGroup group(2);
            std::thread a([&] { first = 2; group.done(); });
            std::thread b([&] { second = 3; group.done(); });
            group.wait();
            EXPECT_EQ(first + second, 5);
            a.join();
            b.join();
        }
    }

    TEST(FrameSync, ResizeCannotChangeSubmittedViewport) {
        RenderViewport live({800.0f, 600.0f}, {800, 600}, {1600, 1200});
        const auto first = live.takeFrameSnapshot();
        live.setLogicalSize({320.0f, 200.0f});
        live.resize({320, 200}, {640, 400});
        const auto second = live.takeFrameSnapshot();
        EXPECT_EQ(first.getPixelSize().x, 1600);
        EXPECT_EQ(first.getLogicalSize().y, 600.0f);
        EXPECT_EQ(second.getViewportSize().x, 640.0f);
        EXPECT_EQ(second.getLogicalSize().y, 200.0f);
    }

#ifdef DODOE_EDITOR_ENABLED
    TEST(FrameSync, PickResultIsConsumedOnceWithoutMutatingNewRequest) {
        PickChannelData channel;
        channel.request = {10, 20, 12};
        channel.publishResult({11, 42, true});
        const auto previous = channel.takeResult();
        EXPECT_TRUE(previous.handled);
        EXPECT_EQ(previous.sequence, 11u);
        EXPECT_EQ(previous.entity_uuid, 42u);
        EXPECT_FALSE(channel.takeResult().handled);
        EXPECT_EQ(channel.request.sequence, 12u);
    }
#endif

    TEST(FrameSync, HistorySurvivesWrapAndConcurrentReads) {
        FrameTelemetryCollector history;
        EXPECT_TRUE(history.snapshot().empty());
        const auto capacity = history.getCapacity();
        std::atomic<bool> done{false};
        std::thread writer([&] {
            for (Size_t i = 1; i <= capacity * 8; ++i) {
                FrameTelemetry sample{};
                sample.frame_number = i;
                sample.deferred_ticks = static_cast<UInt32>(i);
                history.record(sample);
            }
            done.store(true);
        });
        do {
            const auto frames = history.snapshot();
            for (Size_t i = 0; i < frames.size(); ++i) {
                EXPECT_EQ(frames[i].deferred_ticks, frames[i].frame_number);
                if (i) EXPECT_EQ(frames[i].frame_number, frames[i - 1].frame_number + 1);
            }
        } while (!done.load());
        writer.join();
        const auto frames = history.snapshot();
        ASSERT_EQ(frames.size(), capacity);
        EXPECT_EQ(frames.front().frame_number, capacity * 7 + 1);
        EXPECT_EQ(frames.back().frame_number, history.current().frame_number);
        EXPECT_EQ(history.previous(1).frame_number, capacity * 8 - 1);
        EXPECT_EQ(history.previous(static_cast<UInt32>(capacity)).frame_number, 0u);
    }
}
