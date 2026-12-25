// do@Redlive
#pragma once
#include "dopch.h"

#include "presentation/assets/AssetEditorViewModel.h"

namespace cakery {

struct ParticleBurstModel {
    Float time = 0.0f;
    int count = 1;
    Float probability = 1.0f;
};

struct ParticleCurveKey {
    Float time = 0.0f;
    Float value = 1.0f;
};

struct ParticleGradientKey {
    Float time = 0.0f;
    Float r = 1.0f;
    Float g = 1.0f;
    Float b = 1.0f;
    Float a = 1.0f;
};

class ParticleEffectViewModel final : public AssetEditorViewModel {
public:
    explicit ParticleEffectViewModel(String assetPath);

    [[nodiscard]] int emitterCount() const;
    [[nodiscard]] String emitterName(int emitterIndex) const;

    bool setEmitterName(int emitterIndex, const String& name);
    int addEmitter();
    int duplicateEmitter(int emitterIndex);
    bool removeEmitter(int emitterIndex);

    [[nodiscard]] Float emitterNumber(int emitterIndex, const String& path, Float fallback) const;
    bool setEmitterNumber(int emitterIndex, const String& path, Float value);
    [[nodiscard]] int emitterInt(int emitterIndex, const String& path, int fallback) const;
    bool setEmitterInt(int emitterIndex, const String& path, int value);
    [[nodiscard]] bool emitterBool(int emitterIndex, const String& path, bool fallback) const;
    bool setEmitterBool(int emitterIndex, const String& path, bool value);
    [[nodiscard]] bool emitterNumberArray(int emitterIndex, const String& path,
                                          Float out[3]) const;
    bool setEmitterNumberArray(int emitterIndex, const String& path, Float x, Float y, Float z);
    [[nodiscard]] bool emitterColor(int emitterIndex, const String& path, Float out[4]) const;
    bool setEmitterColor(int emitterIndex, const String& path, Float r, Float g, Float b, Float a);
    [[nodiscard]] UInt64 emitterRefAssetId(int emitterIndex, const String& refPath) const;
    bool setEmitterRef(int emitterIndex, const String& refPath, UInt64 assetId);

    [[nodiscard]] DynamicArray<ParticleBurstModel> bursts(int emitterIndex) const;
    bool setBursts(int emitterIndex, DynamicArray<ParticleBurstModel> bursts);
    bool addBurst(int emitterIndex);
    bool removeBurst(int emitterIndex, int burstIndex);

    [[nodiscard]] DynamicArray<ParticleCurveKey> sizeOverLife(int emitterIndex) const;
    bool setSizeOverLife(int emitterIndex, DynamicArray<ParticleCurveKey> keys);

    [[nodiscard]] DynamicArray<ParticleGradientKey> colorOverLife(int emitterIndex) const;
    bool setColorOverLife(int emitterIndex, DynamicArray<ParticleGradientKey> keys);

protected:
    bool parseDocument(const Json& root) override;
    [[nodiscard]] Json serializeDocument() const override;
    void validateDocument(DynamicArray<String>& outMessages) const override;

private:
    Json* emitterAt(int emitterIndex);
    [[nodiscard]] const Json* emitterAt(int emitterIndex) const;
    bool setEmitterPath(int emitterIndex, const String& path, const Json& value);
    bool ensureEmittersArray();
    [[nodiscard]] bool emitterIdInUse(UInt64 id) const;
    [[nodiscard]] UInt64 nextFreeEmitterId(UInt64 start) const;

    Json m_root = Json::object();
};

} // namespace cakery
