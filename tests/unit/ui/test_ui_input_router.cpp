#include <gtest/gtest.h>

#include "runtime/function/ui/ui_button.h"
#include "runtime/function/ui/ui_input_router.h"
#include "runtime/function/ui/ui_label.h"
#include "runtime/function/ui/ui_render_batch.h"
#include "runtime/function/ui/ui_manager.h"
#include "runtime/function/ui/ui_document_schema.h"

namespace {
    using namespace dodoe;

    TEST(UIWindow, RoutesAssetEventsByInstanceAndReleasesCapture) {
        const auto doc = Json::parse(R"({
            "controller":"UI.Menu",
            "root":{"type":"Panel","id":"root","size":[400,300],"children":[
                {"type":"Button","id":"Auto","position":[10,10],"size":[120,40],
                 "props":{"label":"Auto","toggle":true},
                 "events":{"onClick":[{"method":"click"},{"method":"sound"}],
                           "onValueChanged":[{"method":"changed"}],
                           "onPointerEnter":[{"method":"enter"}]}}
            ]}})");
        auto ui = UIManager::Create({});
        auto lower = ui->open(doc);
        auto upper = ui->open(doc);
        ASSERT_TRUE(lower && upper);
        ASSERT_NE(lower->find("Auto"), upper->find("Auto"));
        auto lifetime = upper->find("Auto")->lifetime();
        EXPECT_EQ(upper->controller(), "UI.Menu");
        ui->onMouseMove({20,20});
        ui->onMouseDown({20,20});
        ui->onMouseUp({20,20});
        auto events = upper->takeEvents();
        ASSERT_EQ(events.size(), 4u);
        EXPECT_EQ(events[0].method, "enter");
        EXPECT_EQ(events[1].method, "changed");
        EXPECT_EQ(events[1].value, true);
        EXPECT_EQ(events[2].method, "click");
        EXPECT_EQ(events[3].method, "sound");
        EXPECT_EQ(events[3].source, "Auto");
        EXPECT_TRUE(lower->takeEvents().empty());
        EXPECT_TRUE(upper->takeEvents().empty());
        ui->onMouseDown({20,20});
        ui->setVisible(upper, false);
        ui->onMouseUp({20,20});
        EXPECT_TRUE(upper->takeEvents().empty());
        ui->onMouseDown({20,20});
        ui->onMouseUp({20,20});
        EXPECT_EQ(lower->takeEvents().size(), 3u);
        ui->setVisible(upper, true);
        ui->onMouseDown({20,20});
        ui->close(upper);
        ui->onMouseUp({20,20});
        EXPECT_TRUE(lifetime.expired());
        EXPECT_FALSE(upper->isValid());
        EXPECT_EQ(upper->find("Auto"), nullptr);
        EXPECT_TRUE(lower->isValid());
        EXPECT_TRUE(lower->takeEvents().empty());
        UIManager::Destroy(ui);
        EXPECT_FALSE(lower->isValid());
    }

    TEST(UIWindow, RejectsAmbiguousIdsAndInvalidBindings) {
        auto doc = Json::parse(R"({"root":{"type":"Panel","id":"A","children":[
            {"type":"Button","id":"A","events":{"onClick":[{"method":"go"}]}}]}})");
        EXPECT_FALSE(ui_document::validate(doc).empty());
        auto& child = doc["root"]["children"][0];
        child["id"] = "B";
        EXPECT_TRUE(ui_document::validate(doc).empty());
        child["events"]["onClick"][0]["method"] = "";
        EXPECT_FALSE(ui_document::validate(doc).empty());
        child["events"] = {{"onPressTypo",Json::array()}};
        EXPECT_FALSE(ui_document::validate(doc).empty());
    }

    TEST(UILabel, UsesBundledChineseFontAndReusesAtlasGlyphs) {
        UILabel label;
        label.setFontPath("Fonts/DoesNotExist.ttf");
        label.setFontSize(16);
        label.setText("中文 A1中\r\n文");
        const auto size = label.getLayoutSize();
        EXPECT_FLOAT_EQ(size.x, 72.0f);
        EXPECT_FLOAT_EQ(size.y, 32.0f);

        UIRenderBatch batch;
        UIElement& element = label;
        element.onCollectRenderData(batch);
        ASSERT_EQ(batch.getCount(), 6u);
        const auto& quads = batch.getInfos();
        EXPECT_EQ(quads[0].getFlags(), kUIFlagBitmapText);
        EXPECT_NE(quads[0].getUVMin(), quads[1].getUVMin());
        EXPECT_EQ(quads[0].getUVMin(), quads[4].getUVMin());
        EXPECT_EQ(quads[1].getUVMax(), quads[5].getUVMax());
        EXPECT_FLOAT_EQ(quads[5].getPosition().y - quads[1].getPosition().y, 16.0f);

        const auto old_uv = quads[0].getUVMin();
        batch.clear();
        label.setFontSize(32);
        element.onCollectRenderData(batch);
        ASSERT_EQ(batch.getCount(), 6u);
        EXPECT_NE(batch.getInfos()[0].getUVMin(), old_uv);
        EXPECT_FLOAT_EQ(label.getLayoutSize().x, 144.0f);
    }

    TEST(UIInputRouter, CaptionSizesAndForwardsClicksToButton) {
        UIButton button;
        button.setLabel("A");
        const auto first = button.getLayoutSize();
        button.setLabel("A1\nA");
        const auto second = button.getLayoutSize();
        EXPECT_GT(second.x, first.x);
        EXPECT_FLOAT_EQ(second.y, first.y * 2);
        UIInputRouter router;
        router.setRoot(&button);
        EXPECT_TRUE(router.processMouseDown({1, 1}));
        EXPECT_TRUE(router.processMouseUp({1, 1}));
        EXPECT_EQ(button.clickCount(), 1u);
        EXPECT_TRUE(button.pollClicked());
        EXPECT_FALSE(button.pollClicked());
        button.setInteractable(false);
        EXPECT_FALSE(router.processMouseDown({1, 1}));
    }

    TEST(UIInputRouter, RoutesClickAndReportsConsumption) {
        UIButton button;
        button.setSize(Vector2f(100.0f, 40.0f));
        UIInputRouter router;
        router.setRoot(&button);

        Int click_count = 0;
        button.on_click = [&click_count]() { ++click_count; };

        EXPECT_TRUE(router.processMouseMove(Vector2f(20.0f, 20.0f)));
        EXPECT_TRUE(router.processMouseDown(Vector2f(20.0f, 20.0f)));
        EXPECT_TRUE(router.processMouseUp(Vector2f(20.0f, 20.0f)));
        EXPECT_EQ(click_count, 1);
    }

    TEST(UIInputRouter, CapturesPressUntilReleaseOutsideWithoutClicking) {
        UIButton button;
        button.setSize(Vector2f(100.0f, 40.0f));
        UIInputRouter router;
        router.setRoot(&button);

        Int click_count = 0;
        button.on_click = [&click_count]() { ++click_count; };

        EXPECT_TRUE(router.processMouseDown(Vector2f(20.0f, 20.0f)));
        EXPECT_TRUE(router.processMouseMove(Vector2f(120.0f, 20.0f)));
        EXPECT_TRUE(router.processMouseUp(Vector2f(120.0f, 20.0f)));
        EXPECT_EQ(click_count, 0);
        EXPECT_FALSE(button.isPressed());
    }

    TEST(UIInputRouter, DoesNotConsumeEventsOutsideInteractiveElements) {
        UIButton button;
        button.setSize(Vector2f(100.0f, 40.0f));
        UIInputRouter router;
        router.setRoot(&button);

        EXPECT_FALSE(router.processMouseMove(Vector2f(120.0f, 20.0f)));
        EXPECT_FALSE(router.processMouseDown(Vector2f(120.0f, 20.0f)));
        EXPECT_FALSE(router.processMouseUp(Vector2f(120.0f, 20.0f)));
        EXPECT_FALSE(router.processScroll(Vector2f(120.0f, 20.0f), 1.0f));
    }
}
