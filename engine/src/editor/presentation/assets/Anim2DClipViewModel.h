// do@Redlive
#pragma once
#include "dopch.h"

#include "presentation/assets/AssetEditorViewModel.h"

namespace cakery {

struct Anim2DClipFrame {
    UInt64 assetId = 0;
    UInt64 subObjectId = 0;
    Float duration = 100.0f;
};

struct Anim2DClipEvent {
    Float time = 0.0f;
    String functionName;
};

class Anim2DClipViewModel final : public AssetEditorViewModel {
public:
    explicit Anim2DClipViewModel(String assetPath);

    [[nodiscard]] const DynamicArray<Anim2DClipFrame>& frames() const { return m_frames; }
    [[nodiscard]] const DynamicArray<Anim2DClipEvent>& events() const { return m_events; }
    [[nodiscard]] bool loop() const { return m_loop; }
    [[nodiscard]] Float frameMs() const { return m_frameMs; }
    [[nodiscard]] Float totalDurationMs() const;
    [[nodiscard]] int frameIndexAt(Float timeMs) const;

    bool setLoop(bool loop);
    bool setFrameMs(Float value);

    int addFrame(int afterIndex);
    bool removeFrame(int index);
    bool moveFrame(int index, int delta);
    bool setFrameSprite(int index, UInt64 assetId);
    bool setFrameSubObject(int index, UInt64 subObjectId);
    bool setFrameDuration(int index, Float duration);
    int assignSprite(UInt64 assetId, int index);

    int addEvent(Float time, const String& functionName);
    bool removeEvent(int index);
    bool setEventTime(int index, Float time);
    bool setEventFunction(int index, const String& functionName);

    [[nodiscard]] static bool IsSpriteAssetExtension(const String& extension);

protected:
    bool parseDocument(const Json& root) override;
    [[nodiscard]] Json serializeDocument() const override;
    void validateDocument(DynamicArray<String>& outMessages) const override;

private:
    DynamicArray<Anim2DClipFrame> m_frames;
    DynamicArray<Anim2DClipEvent> m_events;
    bool m_loop = false;
    Float m_frameMs = 100.0f;
};

} // namespace cakery
