#include <gtest/gtest.h>
#include "runtime/core/project/save_store.h"

#include <chrono>
#include <fstream>
#include <limits>

namespace {
    using dodoe::SaveStore;
    using Status = SaveStore::Status;

    class SaveStoreTest : public testing::Test {
    protected:
        FsPath directory = std::filesystem::temp_directory_path() /
            ("dodoe-slots-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        SaveStore store{directory};

        void TearDown() override {
            std::error_code ec;
            std::filesystem::remove_all(directory, ec);
        }
    };

    TEST_F(SaveStoreTest, IsolatesSlotsAndKeepsLastValidBackup) {
        const Json first = {{"name", "营地"}, {"inventory", {1, 2, 3}}, {"id", 7164028000000003LL}};
        const Json second = {{"level", 2}};
        Json out;
        EXPECT_EQ(store.readSlot("auto", out), Status::NotFound);
        ASSERT_EQ(store.writeSlot("auto", first), Status::Ok);
        ASSERT_EQ(store.writeSlot("auto", second), Status::Ok);
        EXPECT_EQ(SaveStore(directory).readSlot("auto", out), Status::Ok);
        EXPECT_EQ(out, second);
        EXPECT_EQ(store.readSlot("auto", out, true), Status::Ok);
        EXPECT_EQ(out, first);
        EXPECT_EQ(store.exists("other"), Status::NotFound);
        std::ofstream(directory / "slot-auto.json") << "{";
        EXPECT_EQ(store.readSlot("auto", out), Status::Corrupt);
        ASSERT_EQ(store.writeSlot("auto", second), Status::Ok);
        EXPECT_EQ(store.readSlot("auto", out, true), Status::Ok);
        EXPECT_EQ(out, first);
        EXPECT_EQ(store.deleteSlot("auto"), Status::Ok);
        EXPECT_EQ(store.readSlot("auto", out, true), Status::NotFound);
        EXPECT_EQ(store.exists("auto"), Status::NotFound);
    }

    TEST_F(SaveStoreTest, RejectsInvalidNamesAndPreservesDataOnFailure) {
        for (const auto* slot : {"", ".", "../x", "a/b", "c:", "a.b", "a b", "a\\b"}) {
            EXPECT_EQ(store.writeSlot(slot, 1), Status::InvalidSlot);
            EXPECT_EQ(store.deleteSlot(slot), Status::InvalidSlot);
        }
        EXPECT_EQ(store.writeSlot(std::string(65, 'a'), 1), Status::InvalidSlot);
        ASSERT_EQ(store.writeSlot("slot_1", false), Status::Ok);
        EXPECT_EQ(store.writeSlot("slot_1", std::numeric_limits<double>::infinity()), Status::InvalidData);
        EXPECT_EQ(store.writeSlot("slot_1", std::string(SaveStore::MaxBytes, 'x')), Status::TooLarge);
        Json nested = 0;
        for (int i = 0; i <= SaveStore::MaxDepth; ++i) nested = Json::array({nested});
        EXPECT_EQ(store.writeSlot("slot_1", nested), Status::InvalidData);
        Json out;
        EXPECT_EQ(store.readSlot("slot_1", out), Status::Ok);
        EXPECT_EQ(out, false);
    }
}
