// do@Redlive

#include <gtest/gtest.h>

#include "runtime/function/plugin/plugin_manager.h"
#include "runtime/function/plugin/plugin_dependency_resolver.h"

#include <chrono>
#include <combaseapi.h>
#include <cstring>

namespace {
    using namespace dodoe;

    DynamicArray<String> s_calls;

    Int32 FakeScriptCall(ScriptCommand command, void** args, void** result) {
        Json response;
        if (command == ScriptCommand::ListToolActions) {
            response = Json::array({"Builtin/Hello"});
        } else if (command == ScriptCommand::LoadPlugin) {
            const auto request = Json::parse(static_cast<const char*>(args[0]));
            const String id = request.at("id").get<String>();
            s_calls.push_back("load:" + id);
            if (request.at("editor").get<Bool>()) {
                response = {{"handle", id == "a" ? 1 : 2},
                            {"tools", Json::array({id == "duplicate" ? "Builtin/Hello" : id.c_str()})}};
            } else {
                response = {{"handle", 3}, {"tools", Json::array()}};
            }
        } else if (command == ScriptCommand::InvokeToolAction) {
            s_calls.emplace_back(String("invoke:") + static_cast<const char*>(args[0]));
            response = {{"ok", true}};
        } else if (command == ScriptCommand::PluginEvent) {
            s_calls.emplace_back("event:" + std::to_string(reinterpret_cast<Size_t>(args[0])) +
                                 ":" + std::to_string(*static_cast<Int32*>(args[1])));
            return 1;
        } else if (command == ScriptCommand::UnloadPlugin) {
            s_calls.push_back("unload:" + std::to_string(reinterpret_cast<Size_t>(args[0])));
            return 1;
        } else {
            return 0;
        }
        const auto text = response.dump();
        *result = CoTaskMemAlloc(text.size() + 1);
        std::memcpy(*result, text.c_str(), text.size() + 1);
        return 1;
    }

    class PluginCatalogTest : public testing::Test {
    protected:
        FsPath m_root = std::filesystem::temp_directory_path() /
            ("dodoe-plugins-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        PluginCatalog m_catalog;
        Scope<PluginManager> m_manager;

        void TearDown() override {
            PluginManager::Destroy(m_manager);
            s_calls.clear();
            std::error_code ignored;
            std::filesystem::remove_all(m_root, ignored);
        }

        void write(const FsPath& name, const Json& data) {
            std::filesystem::create_directories((m_root / name).parent_path());
            std::ofstream(m_root / name) << data.dump();
        }

        Json package(const String& id) {
            return {{"id", id}, {"name", id}, {"version", "1.10.0"}, {"apiVersion", 1},
                    {"enabledByDefault", true},
                    {"modules", Json::array({{{"type", "Editor"}, {"language", "CSharp"}, {"entry", "Editor/Test.dll"}}})}};
        }

        void install(const String& id, const Json& dependencies = Json::object()) {
            auto data = package(id);
            data["dependencies"] = dependencies;
            const auto path = FsPath("Plugins") / id.c_str();
            write(path / "plugin.json", data);
            write(path / "Editor/Test.dll", nullptr);
        }

        void installMixed(Bool include_editor) {
            auto data = package("mixed");
            data["modules"].push_back({{"type", "Runtime"}, {"language", "CSharp"}, {"entry", "Runtime/Test.dll"}});
            write("Plugins/mixed/plugin.json", data);
            write("Plugins/mixed/Runtime/Test.dll", nullptr);
            if (include_editor) write("Plugins/mixed/Editor/Test.dll", nullptr);
        }

        void openHost() {
            m_manager = PluginManager::Create({m_root, m_root, &FakeScriptCall, true});
            ASSERT_TRUE(m_manager);
            String error;
            ASSERT_TRUE(m_manager->rescan(error)) << error;
        }
    };

    TEST_F(PluginCatalogTest, ProjectPackagesRequireExplicitOptIn) {
        install("a");
        write("engine/Plugins/B/plugin.json", package("b"));
        m_catalog.scan(m_root, m_root);
        ASSERT_EQ(m_catalog.entries().size(), 2u);
        EXPECT_FALSE(m_catalog.entries().at("a").enabled);
        EXPECT_TRUE(m_catalog.entries().at("b").enabled);
    }

    TEST_F(PluginCatalogTest, RejectsDuplicateIdsUnsafeEntriesAndFutureApi) {
        install("same");
        write("engine/Plugins/B/plugin.json", package("same"));
        auto invalid = package("invalid");
        invalid["modules"][0]["entry"] = "../escape.dll";
        write("Plugins/C/plugin.json", invalid);
        invalid = package("future");
        invalid["apiVersion"] = 2;
        write("Plugins/D/plugin.json", invalid);
        m_catalog.scan(m_root, m_root);
        ASSERT_EQ(m_catalog.entries().size(), 1u);
        EXPECT_FALSE(m_catalog.entries().at("same").valid);
        EXPECT_EQ(m_catalog.errors().size(), 2u);
        EXPECT_TRUE(PluginDependencyResolver(m_catalog.entries()).resolve().empty());
    }

    TEST_F(PluginCatalogTest, OrdersDependenciesAndIsolatesCycles) {
        install("a", {{"z", ">=1.9.0"}});
        install("b", {{"c", "*"}});
        install("c", {{"b", "*"}});
        install("z");
        install("missing", {{"absent", "*"}});
        install("future", {{"z", ">=2.0.0"}});
        m_catalog.scan(m_root, m_root);
        auto& entries = m_catalog.entries();
        for (auto& [id, entry] : entries) entry.enabled = true;
        EXPECT_EQ(PluginDependencyResolver(entries).resolve(), (DynamicArray<String>{"z", "a"}));
        for (auto id : {"b", "c", "missing", "future"}) EXPECT_FALSE(entries.at(id).error.empty());
        entries.at("z").enabled = false;
        EXPECT_TRUE(PluginDependencyResolver(entries).resolve().empty());
        EXPECT_FALSE(entries.at("a").error.empty());
    }

    TEST_F(PluginCatalogTest, InvalidSettingsFailClosed) {
        write("ProjectSettings/Plugins.json", {{"plugins", {{"a", "yes"}}}});
        write("engine/Plugins/A/plugin.json", package("a"));
        m_catalog.scan(m_root, m_root);
        EXPECT_FALSE(m_catalog.isWritable());
        EXPECT_FALSE(m_catalog.entries().at("a").enabled);
        EXPECT_FALSE(m_catalog.errors().empty());
    }

    TEST_F(PluginCatalogTest, ProjectOverridesEngineDefaults) {
        write("ProjectSettings/Plugins.json", {{"plugins", {{"a", true}, {"b", false}}}});
        install("a");
        write("engine/Plugins/B/plugin.json", package("b"));
        m_catalog.scan(m_root, m_root);
        EXPECT_TRUE(m_catalog.entries().at("a").enabled);
        EXPECT_FALSE(m_catalog.entries().at("b").enabled);
    }

    TEST_F(PluginCatalogTest, ToggleAndRescanPreserveUnrelatedInstances) {
        install("a");
        install("b");
        openHost();
        String error;
        ASSERT_TRUE(m_manager->setEnabled("a", true, error));
        ASSERT_TRUE(m_manager->setEnabled("b", true, error));
        ASSERT_TRUE(m_manager->rescan(error));
        ASSERT_TRUE(m_manager->setEnabled("a", false, error));
        EXPECT_EQ(s_calls, (DynamicArray<String>{"load:a", "load:b", "unload:1"}));
        EXPECT_TRUE(m_manager->snapshot().plugins.at(1).active);
    }

    TEST_F(PluginCatalogTest, DuplicateToolRollsBackBeforePersisting) {
        install("duplicate");
        openHost();
        String error;
        EXPECT_FALSE(m_manager->setEnabled("duplicate", true, error));
        EXPECT_EQ(s_calls, (DynamicArray<String>{"load:duplicate", "unload:2"}));
        EXPECT_FALSE(std::filesystem::exists(m_root / "ProjectSettings/Plugins.json"));
    }

    TEST_F(PluginCatalogTest, RejectsDisablingActiveDependencyAndReleasesInReverseOrder) {
        install("a");
        install("b", {{"a", "*"}});
        openHost();
        String error;
        EXPECT_FALSE(m_manager->setEnabled("b", true, error));
        ASSERT_TRUE(m_manager->setEnabled("a", true, error));
        ASSERT_TRUE(m_manager->setEnabled("b", true, error));
        EXPECT_FALSE(m_manager->setEnabled("a", false, error));
        PluginManager::Destroy(m_manager);
        EXPECT_EQ(s_calls, (DynamicArray<String>{"load:a", "load:b", "unload:2", "unload:1"}));
    }

    TEST_F(PluginCatalogTest, ExternalSettingsChangeRollsBackNewInstance) {
        install("a");
        openHost();
        write("ProjectSettings/Plugins.json", {{"plugins", {{"other", true}}}});
        String error;
        EXPECT_FALSE(m_manager->setEnabled("a", true, error));
        EXPECT_EQ(s_calls, (DynamicArray<String>{"load:a", "unload:1"}));
        EXPECT_FALSE(m_manager->snapshot().plugins.front().active);
    }

    TEST_F(PluginCatalogTest, RoutesToolsOnceAndUnregistersOnDisable) {
        install("a");
        openHost();
        String error;
        ASSERT_TRUE(m_manager->setEnabled("a", true, error));
        DynamicArray<String> tools{"Builtin/Hello", "a"};
        m_manager->appendTools(tools);
        EXPECT_EQ(tools, (DynamicArray<String>{"Builtin/Hello", "a"}));
        EXPECT_FALSE(m_manager->invokeTool("Builtin/Hello").has_value());
        EXPECT_TRUE(m_manager->invokeTool("a").value_or(false));
        ASSERT_TRUE(m_manager->setEnabled("a", false, error));
        EXPECT_FALSE(m_manager->invokeTool("a").has_value());
        EXPECT_EQ(s_calls, (DynamicArray<String>{"load:a", "invoke:a", "unload:1"}));
    }

    TEST_F(PluginCatalogTest, MixedPackageDispatchesOnlyToRuntimeAndUnloadsInReverse) {
        installMixed(true);
        openHost();
        String error;
        ASSERT_TRUE(m_manager->setEnabled("mixed", true, error));
        m_manager->onRuntimeStart();
        m_manager->onRuntimeUpdate(0.016f);
        m_manager->onRuntimeFixedUpdate(0.02f);
        EXPECT_FALSE(m_manager->setEnabled("mixed", false, error));
        m_manager->onRuntimeFinalize();
        ASSERT_TRUE(m_manager->setEnabled("mixed", false, error));
        EXPECT_EQ(s_calls, (DynamicArray<String>{"load:mixed", "load:mixed", "event:3:1", "event:3:2",
                                               "event:3:3", "event:3:4", "unload:2", "unload:3"}));
    }

    TEST_F(PluginCatalogTest, MissingSecondModuleReleasesFirstModule) {
        installMixed(false);
        openHost();
        String error;
        EXPECT_FALSE(m_manager->setEnabled("mixed", true, error));
        EXPECT_EQ(s_calls, (DynamicArray<String>{"load:mixed", "unload:3"}));
        EXPECT_FALSE(m_manager->snapshot().plugins.front().active);
        EXPECT_FALSE(std::filesystem::exists(m_root / "ProjectSettings/Plugins.json"));
    }

    TEST(PluginVersions, AcceptsExactMinimumAndWildcardOnly) {
        EXPECT_TRUE(PluginVersion::Parse("2.1.5").matches("2.1.5"));
        EXPECT_TRUE(PluginVersion::Parse("1.10.0").matches(">=1.9.9"));
        EXPECT_FALSE(PluginVersion::Parse("1.9.9").matches(">=1.10.0"));
        EXPECT_TRUE(PluginVersion::Parse("0.0.1").matches("*"));
        for (auto bad : {"", "1", "1.0", "1.0.x", "-1.0.0", "1.0.0.1", "1.0.0-beta"}) {
            EXPECT_THROW((void)PluginVersion::Parse(bad), std::runtime_error);
        }
    }
}
