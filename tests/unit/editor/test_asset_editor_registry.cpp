#include <gtest/gtest.h>

#include "ui/assets/AssetEditorRegistry.h"

#include "presentation/assets/AssetEditorViewModel.h"
#include "presentation/assets/UIDocumentViewModel.h"

TEST(UIDocumentViewModel, PreservesBindingsAndRejectsDuplicateNames) {
    cakery::UIDocumentViewModel model("menu.doui");
    const auto input = Json::parse(R"({
      "controller":"UI.Menu","version":3,
      "root":{"type":"Panel","id":"root","children":[
        {"type":"Button","id":"Play","props":{"label":"Play","custom":17},
         "events":{"onClick":[{"method":"play"}]}}]}})");
    ASSERT_TRUE(model.loadFromJson(input));
    EXPECT_EQ(model.toJson(), input);
    auto updated = model.toJson();
    updated["root"]["children"][0]["props"]["label"] = "Start";
    EXPECT_TRUE(model.replace(updated));
    EXPECT_TRUE(model.isDirty());
    auto invalid = updated;
    invalid["root"]["children"][0]["id"] = "root";
    EXPECT_FALSE(model.replace(invalid));
    EXPECT_EQ(model.toJson(), updated);
}

namespace {

class DummyViewModel final : public cakery::AssetEditorViewModel {
public:
    explicit DummyViewModel(String path) : AssetEditorViewModel(std::move(path)) {}
protected:
    bool parseDocument(const Json&) override { return true; }
    [[nodiscard]] Json serializeDocument() const override { return Json::object(); }
};

cakery::AssetEditorViewModelFactory MakeViewModelFactory()
{
    return [](cakery::EditorWorkspaceContext&, const String& path) -> Scope<cakery::AssetEditorViewModel> {
        return create_scope<DummyViewModel>(path);
    };
}

cakery::AssetEditorViewFactory MakeViewFactory()
{
    return [](Scope<cakery::AssetEditorViewModel>, cakery::EditorWorkspaceContext&, QWidget*) -> cakery::AssetEditorPanel* {
        return nullptr;
    };
}

} // namespace

TEST(AssetEditorRegistry, SuffixNormalizationAndLookup)
{
    cakery::AssetEditorRegistry registry;
    registry.registerEditor(QStringLiteral(".DOMAT"), MakeViewModelFactory(), MakeViewFactory());
    EXPECT_TRUE(registry.hasEditor(QStringLiteral("domat")));
    EXPECT_TRUE(registry.hasEditorForPath(QStringLiteral("C:/Project/Assets/Test.mat")) == false);
    EXPECT_TRUE(registry.hasEditorForPath(QStringLiteral("C:/Project/Assets/Test.domat")));
    EXPECT_FALSE(registry.hasEditor(QStringLiteral("dopfx")));
}

TEST(AssetEditorRegistry, MultipleSuffixesAndCaseInsensitivePaths)
{
    cakery::AssetEditorRegistry registry;
    registry.registerEditor(QStringList{QStringLiteral("doanim"), QStringLiteral("doaniclip")},
                            MakeViewModelFactory(), MakeViewFactory());
    EXPECT_TRUE(registry.hasEditorForPath(QStringLiteral("C:/Project/Assets/Run.doanim")));
    EXPECT_TRUE(registry.hasEditorForPath(QStringLiteral("C:/Project/Assets/Run.DOANICLIP")));

    const QString lower = registry.viewIdForPath(QStringLiteral("C:/Project/Assets/Run.doanim"));
#ifdef Q_OS_WIN
    const QString upper = registry.viewIdForPath(QStringLiteral("c:/project/assets/RUN.DOANIM"));
    EXPECT_EQ(lower, upper);
#endif
    EXPECT_FALSE(lower.isEmpty());
}

TEST(AssetEditorRegistry, RejectsEmptyRegistrations)
{
    cakery::AssetEditorRegistry registry;
    registry.registerEditor(QString(), MakeViewModelFactory(), MakeViewFactory());
    registry.registerEditor(QStringLiteral("domat"), {}, MakeViewFactory());
    registry.registerEditor(QStringLiteral("domat"), MakeViewModelFactory(), {});
    EXPECT_FALSE(registry.hasEditor(QStringLiteral("domat")));
}
