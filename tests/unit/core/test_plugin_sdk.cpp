// do@Redlive

#include "runtime/function/plugin/plugin_sdk.h"

#include <gtest/gtest.h>

#include <stdexcept>

namespace {
    using namespace dodoe::sdk;

    class TestEditorPlugin final : public EditorPlugin {
        int m_count{0};

    public:
        inline static int s_disabled{0};

    private:
        Bool increment() { return ++m_count == 1; }

        Bool fail() { throw std::runtime_error("Tool failed"); }

        Bool onEnable() override {
            static constexpr Tool kTools[] = {
                Bind<&TestEditorPlugin::increment>("Test/Increment"),
                Bind<&TestEditorPlugin::fail>("Test/Fail")
            };
            registerTools<kTools>();
            return true;
        }

        void onDisable() override { ++s_disabled; }
    };

    class TestRuntimePlugin final : public RuntimePlugin {
    public:
        inline static int s_steps{0};
        inline static Float s_elapsed{0};

    private:
        void onStart() override { s_steps = 1; }
        void onUpdate(Float dt) override { s_elapsed += dt; }
        void onFixedUpdate(Float) override { ++s_steps; }
        void onStop() override { ++s_steps; }
    };

    class FailingPlugin final : public RuntimePlugin {
    public:
        inline static int s_disabled{0};

    private:
        Bool onEnable() override { throw std::runtime_error("Enable failed"); }
        void onDisable() override { ++s_disabled; }
    };
}

DODOE_EXPORT_PLUGIN(TestEditorPlugin)

TEST(PluginSdk, RoutesBoundMethodsToTheOwningInstance) {
    TestEditorPlugin::s_disabled = 0;
    const DodoePluginHostV1 host{1, "test", ".", ".", 1, nullptr};
    DodoePluginV1 first{}, second{};
    ASSERT_EQ(DodoePluginEnableV1(&host, &first), 1);
    ASSERT_EQ(DodoePluginEnableV1(&host, &second), 1);
    ASSERT_EQ(first.tool_count, 2u);
    EXPECT_STREQ(first.tools[0].path, "Test/Increment");
    EXPECT_EQ(first.tools[0].invoke(first.instance), 1);
    EXPECT_EQ(first.tools[0].invoke(first.instance), 0);
    EXPECT_EQ(second.tools[0].invoke(second.instance), 1);
    EXPECT_EQ(first.tools[1].invoke(first.instance), 0);
    first.disable(first.instance);
    second.disable(second.instance);
    EXPECT_EQ(TestEditorPlugin::s_disabled, 2);
}

TEST(PluginSdk, RejectsWrongVersionAndModuleKind) {
    DodoePluginHostV1 host{2, "test", ".", ".", 1, nullptr};
    DodoePluginV1 api{};
    EXPECT_EQ(DodoePluginEnableV1(&host, &api), 0);
    host.api_version = 1;
    host.editor_module = 0;
    EXPECT_EQ(DodoePluginEnableV1(&host, &api), 0);
    EXPECT_EQ(api.instance, nullptr);
}

TEST(PluginSdk, RoutesRuntimeEvents) {
    const DodoePluginHostV1 host{1, "test", ".", ".", 0, nullptr};
    DodoePluginV1 api{};
    TestRuntimePlugin::s_elapsed = 0;
    ASSERT_EQ(dodoe::sdk::Plugin::Enable<TestRuntimePlugin>(&host, &api), 1);
    api.runtime_event(api.instance, DODOE_START, 0);
    api.runtime_event(api.instance, DODOE_UPDATE, 0.25f);
    api.runtime_event(api.instance, DODOE_FIXED_UPDATE, 0.02f);
    api.runtime_event(api.instance, DODOE_STOP, 0);
    EXPECT_EQ(TestRuntimePlugin::s_steps, 3);
    EXPECT_FLOAT_EQ(TestRuntimePlugin::s_elapsed, 0.25f);
    api.disable(api.instance);
}

TEST(PluginSdk, FailedEnableReleasesInstanceExactlyOnce) {
    FailingPlugin::s_disabled = 0;
    const DodoePluginHostV1 host{1, "test", ".", ".", 0, nullptr};
    DodoePluginV1 api{};
    EXPECT_EQ(dodoe::sdk::Plugin::Enable<FailingPlugin>(&host, &api), 0);
    EXPECT_EQ(api.instance, nullptr);
    EXPECT_EQ(api.disable, nullptr);
    EXPECT_EQ(FailingPlugin::s_disabled, 1);
}
