// do@Redlive

#include "dopch.h"

#include "AssetEditorFactories.h"

#include "AssetEditorRegistry.h"
#include "UIDocumentEditor.h"
#include "presentation/assets/UIDocumentViewModel.h"
#include "Anim2DClipEditor.h"
#include "AnimatorControllerEditor.h"
#include "MaterialEditor.h"
#include "ParticleEffectEditor.h"
#include "presentation/assets/Anim2DClipViewModel.h"
#include "presentation/assets/AnimatorControllerViewModel.h"
#include "presentation/assets/MaterialViewModel.h"
#include "presentation/assets/ParticleEffectViewModel.h"
#include "runtime/resource/asset/asset_type_registry.h"

namespace cakery {

void RegisterBuiltinAssetEditors(AssetEditorRegistry& registry)
{
    registry.registerEditor(QStringLiteral("doui"),
        [](EditorWorkspaceContext&, const String& path) -> Scope<AssetEditorViewModel> {
            return create_scope<UIDocumentViewModel>(path);
        },
        [](Scope<AssetEditorViewModel> model, EditorWorkspaceContext&, QWidget* parent) -> AssetEditorPanel* {
            return new UIDocumentEditor(std::move(model), parent);
        });
    registry.registerEditor(QString::fromLatin1(dodoe::Asset::assetTypeToExtension(dodoe::AssetType::AnimatorController)).mid(1),
        [](EditorWorkspaceContext&, const String& path) -> Scope<AssetEditorViewModel> {
            return create_scope<AnimatorControllerViewModel>(path);
        },
        [](Scope<AssetEditorViewModel> viewModel, EditorWorkspaceContext& context,
           QWidget* parent) -> AssetEditorPanel* {
            return new AnimatorControllerEditor(std::move(viewModel), context, parent);
        });
    registry.registerEditor(QString::fromLatin1(dodoe::Asset::assetTypeToExtension(dodoe::AssetType::Anim2DClip)).mid(1),
        [](EditorWorkspaceContext&, const String& path) -> Scope<AssetEditorViewModel> {
            return create_scope<Anim2DClipViewModel>(path);
        },
        [](Scope<AssetEditorViewModel> viewModel, EditorWorkspaceContext& context,
           QWidget* parent) -> AssetEditorPanel* {
            return new Anim2DClipEditor(std::move(viewModel), context, parent);
        });
    registry.registerEditor(QString::fromLatin1(dodoe::Asset::assetTypeToExtension(dodoe::AssetType::Material)).mid(1),
        [](EditorWorkspaceContext&, const String& path) -> Scope<AssetEditorViewModel> {
            return create_scope<MaterialViewModel>(path);
        },
        [](Scope<AssetEditorViewModel> viewModel, EditorWorkspaceContext& context,
           QWidget* parent) -> AssetEditorPanel* {
            return new MaterialEditor(std::move(viewModel), context, parent);
        });
    registry.registerEditor(QString::fromLatin1(dodoe::Asset::assetTypeToExtension(dodoe::AssetType::ParticleEffect)).mid(1),
        [](EditorWorkspaceContext&, const String& path) -> Scope<AssetEditorViewModel> {
            return create_scope<ParticleEffectViewModel>(path);
        },
        [](Scope<AssetEditorViewModel> viewModel, EditorWorkspaceContext& context,
           QWidget* parent) -> AssetEditorPanel* {
            return new ParticleEffectEditor(std::move(viewModel), context, parent);
        });
}

} // namespace cakery
