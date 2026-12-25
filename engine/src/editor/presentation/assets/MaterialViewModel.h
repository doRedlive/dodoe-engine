// do@Redlive
#pragma once
#include "dopch.h"

#include "presentation/assets/AssetEditorViewModel.h"

namespace cakery {

enum class MaterialTextureSlot {
    BaseColor,
    Normal,
    MetallicRoughness,
    Emissive,
};

struct MaterialTextureRef {
    UInt64 assetId = 0;
    UInt64 subObjectId = 0;
};

struct MaterialSnapshot {
    Float baseColor[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    Float emissive[3] = {0.0f, 0.0f, 0.0f};
    Float metallic = 0.0f;
    Float roughness = 1.0f;
    MaterialTextureRef baseColorTexture;
    MaterialTextureRef normalTexture;
    MaterialTextureRef metallicRoughnessTexture;
    MaterialTextureRef emissiveTexture;
};

class MaterialViewModel final : public AssetEditorViewModel {
public:
    explicit MaterialViewModel(String assetPath);

    [[nodiscard]] const MaterialSnapshot& snapshot() const { return m_snapshot; }

    bool setBaseColor(Float r, Float g, Float b, Float a);
    bool setEmissive(Float r, Float g, Float b);
    bool setMetallic(Float value);
    bool setRoughness(Float value);
    bool setTexture(MaterialTextureSlot slot, UInt64 assetId);
    bool setTextureSubObject(MaterialTextureSlot slot, UInt64 subObjectId);

    [[nodiscard]] static bool IsTextureAssetExtension(const String& extension);

protected:
    bool parseDocument(const Json& root) override;
    [[nodiscard]] Json serializeDocument() const override;
    void validateDocument(DynamicArray<String>& outMessages) const override;

private:
    MaterialTextureRef& textureRef(MaterialTextureSlot slot);
    [[nodiscard]] const MaterialTextureRef& textureRef(MaterialTextureSlot slot) const;

    MaterialSnapshot m_snapshot;
};

} // namespace cakery
