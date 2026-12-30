// do@Redlive
#pragma once

#include "dopch.h"

#include "runtime/resource/asset/asset.h"

#include <cctype>

namespace dodoe {

    struct AssetTypeDescriptor {
        AssetType type{AssetType::Unknown};
        const char* name{"Unknown"};
        const char* extension{".asset"};
        const char* importer{""};
        Bool importable{false};
        Bool read_only{true};
    };

    inline constexpr AssetTypeDescriptor kAssetTypeDescriptors[] = {
        {AssetType::Texture, "Texture", ".png", "", true, true},
        {AssetType::Sprite, "Sprite", ".png", "", true, true},
        {AssetType::Mesh, "Mesh", ".obj", "", true, true},
        {AssetType::Material, "Material", ".domat", "MaterialImporter", false, false},
        {AssetType::Anim2DClip, "Anim2DClip", ".doaniclip", "Anim2DClipImporter", false, false},
        {AssetType::AnimatorController, "AnimatorController", ".doanim", "AnimatorControllerImporter", false, false},
        {AssetType::Scene, "Scene", ".doscn", "SceneImporter", false, false},
        {AssetType::Shader, "Shader", ".shader", "", false, true},
        {AssetType::CakeScript, "CakeScript", ".cs", "CakeScriptImporter", false, true},
        {AssetType::Tileset, "Tileset", ".tsx", "TilesetImporter", false, false},
        {AssetType::Prefab, "Prefab", ".prefab", "PrefabImporter", false, false},
        {AssetType::Audio, "Audio", ".wav", "", true, true},
        {AssetType::InputAction, "InputAction", ".doinput", "InputActionImporter", false, false},
        {AssetType::TiledMap, "TiledMap", ".tmj", "", true, true},
        {AssetType::Cubemap, "Cubemap", ".docubemap", "CubemapImporter", true, false},
        {AssetType::UIDocument, "UIDocument", ".doui", "UIDocumentImporter", true, true},
        {AssetType::ParticleEffect, "ParticleEffect", ".dopfx", "ParticleEffectImporter", false, false},
        {AssetType::PhysicsMaterial, "PhysicsMaterial", ".dopmat", "PhysicsMaterialImporter", false, false},
        {AssetType::Font, "Font", ".ttf", "FontImporter", true, true},
        {AssetType::LuaScript, "LuaScript", ".lua", "LuaScriptImporter", false, true},
    };

    inline String NormalizeAssetExtension(const String& extension) {
        String ext = extension;
        if (!ext.empty() && ext.front() != '.') {
            ext.insert(ext.begin(), '.');
        }
        for (Char& ch : ext) {
            ch = static_cast<Char>(std::tolower(static_cast<unsigned char>(ch)));
        }
        return ext;
    }

    inline const AssetTypeDescriptor* FindAssetTypeDescriptor(const AssetType type) {
        for (const auto& descriptor : kAssetTypeDescriptors) {
            if (descriptor.type == type) {
                return &descriptor;
            }
        }
        return nullptr;
    }

    inline const AssetTypeDescriptor* FindAssetTypeDescriptorByExtension(const String& extension) {
        const String ext = NormalizeAssetExtension(extension);
        if (ext == ".ui") {
            return FindAssetTypeDescriptor(AssetType::UIDocument);
        }
        for (const auto& descriptor : kAssetTypeDescriptors) {
            if (ext == descriptor.extension) {
                return &descriptor;
            }
        }
        return nullptr;
    }

    inline AssetType AssetTypeFromExtension(const String& extension) {
        const AssetTypeDescriptor* descriptor = FindAssetTypeDescriptorByExtension(extension);
        return descriptor != nullptr ? descriptor->type : AssetType::Unknown;
    }

    inline Bool IsKnownAssetExtension(const String& extension) {
        return FindAssetTypeDescriptorByExtension(extension) != nullptr;
    }

} // dodoe
