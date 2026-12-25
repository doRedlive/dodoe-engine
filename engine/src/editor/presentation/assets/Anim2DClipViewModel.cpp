// do@Redlive

#include "dopch.h"

#include "Anim2DClipViewModel.h"

#include <algorithm>
#include <cctype>
#include <cmath>

namespace cakery {

namespace {

Float ReadNumber(const Json& object, const char* key, Float fallback)
{
    if (!object.is_object() || !object.contains(key) || !object.at(key).is_number()) {
        return fallback;
    }
    return static_cast<Float>(object.at(key).get<double>());
}

bool ReadBool(const Json& object, const char* key, bool fallback)
{
    if (!object.is_object() || !object.contains(key) || !object.at(key).is_boolean()) {
        return fallback;
    }
    return object.at(key).get<bool>();
}

String ReadString(const Json& object, const char* key)
{
    if (!object.is_object() || !object.contains(key) || !object.at(key).is_string()) {
        return {};
    }
    return String(object.at(key).get<std::string>());
}

UInt64 ReadU64(const Json& object, const char* key)
{
    if (!object.is_object() || !object.contains(key)) {
        return 0;
    }
    if (object.at(key).is_number_unsigned()) {
        return static_cast<UInt64>(object.at(key).get<unsigned long long>());
    }
    if (object.at(key).is_number_integer()) {
        const long long value = object.at(key).get<long long>();
        return value > 0 ? static_cast<UInt64>(value) : 0;
    }
    return 0;
}

bool NearlyEqual(Float a, Float b)
{
    return std::fabs(a - b) <= 1.0e-4f;
}

} // namespace

Anim2DClipViewModel::Anim2DClipViewModel(String assetPath)
    : AssetEditorViewModel(std::move(assetPath))
{
}

Float Anim2DClipViewModel::totalDurationMs() const
{
    Float total = 0.0f;
    for (const Anim2DClipFrame& frame : m_frames) {
        total += std::max(0.0f, frame.duration);
    }
    return total;
}

int Anim2DClipViewModel::frameIndexAt(Float timeMs) const
{
    if (m_frames.empty()) {
        return -1;
    }
    Float cursor = 0.0f;
    const Float total = totalDurationMs();
    const Float time = total > 0.0f
        ? std::fmod(std::max(0.0f, timeMs), total)
        : 0.0f;
    for (Size_t i = 0; i < m_frames.size(); ++i) {
        cursor += std::max(0.0f, m_frames[i].duration);
        if (time < cursor) {
            return static_cast<int>(i);
        }
    }
    return static_cast<int>(m_frames.size()) - 1;
}

bool Anim2DClipViewModel::parseDocument(const Json& root)
{
    DynamicArray<Anim2DClipFrame> frames;
    if (root.contains("frames") && root.at("frames").is_array()) {
        for (const auto& entry : root.at("frames")) {
            Anim2DClipFrame frame;
            if (entry.is_object() && entry.contains("texture") && entry.at("texture").is_object()) {
                frame.assetId = ReadU64(entry.at("texture"), "asset_id");
                frame.subObjectId = ReadU64(entry.at("texture"), "sub_object_id");
            }
            frame.duration = ReadNumber(entry, "duration", 100.0f);
            frames.push_back(std::move(frame));
        }
    }
    DynamicArray<Anim2DClipEvent> events;
    if (root.contains("events") && root.at("events").is_array()) {
        for (const auto& entry : root.at("events")) {
            Anim2DClipEvent event;
            event.time = ReadNumber(entry, "time", 0.0f);
            event.functionName = ReadString(entry, "function_name");
            events.push_back(std::move(event));
        }
    }
    Float frameMs = ReadNumber(root, "frame_ms", 100.0f);
    if (frameMs <= 0.0f) {
        frameMs = 100.0f;
    }
    m_frames = std::move(frames);
    m_events = std::move(events);
    m_loop = ReadBool(root, "loop", false);
    m_frameMs = frameMs;
    return true;
}

Json Anim2DClipViewModel::serializeDocument() const
{
    Json root = Json::object();
    Json frames = Json::array();
    for (const Anim2DClipFrame& frame : m_frames) {
        Json entry = Json::object();
        entry["texture"] = Json{{"asset_id", frame.assetId},
                                {"sub_object_id", frame.subObjectId}};
        entry["duration"] = frame.duration;
        frames.push_back(std::move(entry));
    }
    root["frames"] = std::move(frames);

    DynamicArray<Anim2DClipEvent> sortedEvents = m_events;
    std::stable_sort(sortedEvents.begin(), sortedEvents.end(),
                     [](const Anim2DClipEvent& a, const Anim2DClipEvent& b) {
                         return a.time < b.time;
                     });
    Json events = Json::array();
    for (const Anim2DClipEvent& event : sortedEvents) {
        Json entry = Json::object();
        entry["time"] = event.time;
        entry["function_name"] = std::string(event.functionName.c_str(), event.functionName.size());
        events.push_back(std::move(entry));
    }
    root["events"] = std::move(events);
    root["loop"] = m_loop;
    root["frame_ms"] = m_frameMs;
    return root;
}

void Anim2DClipViewModel::validateDocument(DynamicArray<String>& outMessages) const
{
    for (Size_t i = 0; i < m_frames.size(); ++i) {
        if (m_frames[i].duration <= 0.0f) {
            outMessages.push_back("frame " + ToString(static_cast<long long>(i))
                + " has a non-positive duration");
        }
    }
    for (Size_t i = 0; i < m_events.size(); ++i) {
        if (m_events[i].time < 0.0f) {
            outMessages.push_back("event " + ToString(static_cast<long long>(i))
                + " has a negative time");
        }
        if (m_events[i].functionName.empty()) {
            outMessages.push_back("event " + ToString(static_cast<long long>(i))
                + " has an empty function name");
        }
    }
}

bool Anim2DClipViewModel::setLoop(bool loop)
{
    if (m_loop == loop) {
        return false;
    }
    m_loop = loop;
    markDirty();
    notifyChanged();
    return true;
}

bool Anim2DClipViewModel::setFrameMs(Float value)
{
    if (!std::isfinite(value)) {
        return false;
    }
    const Float next = std::clamp(value, 1.0f, 10000.0f);
    if (NearlyEqual(m_frameMs, next)) {
        return false;
    }
    m_frameMs = next;
    markDirty();
    notifyChanged();
    return true;
}

int Anim2DClipViewModel::addFrame(int afterIndex)
{
    Anim2DClipFrame frame;
    frame.duration = m_frameMs;
    if (afterIndex >= 0 && afterIndex < static_cast<int>(m_frames.size())) {
        frame = m_frames[static_cast<Size_t>(afterIndex)];
        frame.duration = m_frameMs;
        m_frames.insert(m_frames.begin() + static_cast<std::ptrdiff_t>(afterIndex) + 1, frame);
        markDirty();
        notifyChanged();
        return afterIndex + 1;
    }
    m_frames.push_back(frame);
    markDirty();
    notifyChanged();
    return static_cast<int>(m_frames.size()) - 1;
}

bool Anim2DClipViewModel::removeFrame(int index)
{
    if (index < 0 || index >= static_cast<int>(m_frames.size())) {
        return false;
    }
    m_frames.erase(m_frames.begin() + static_cast<std::ptrdiff_t>(index));
    markDirty();
    notifyChanged();
    return true;
}

bool Anim2DClipViewModel::moveFrame(int index, int delta)
{
    if (index < 0 || index >= static_cast<int>(m_frames.size()) || delta == 0) {
        return false;
    }
    const int target = index + delta;
    if (target < 0 || target >= static_cast<int>(m_frames.size())) {
        return false;
    }
    std::swap(m_frames[static_cast<Size_t>(index)], m_frames[static_cast<Size_t>(target)]);
    markDirty();
    notifyChanged();
    return true;
}

bool Anim2DClipViewModel::setFrameSprite(int index, UInt64 assetId)
{
    if (index < 0 || index >= static_cast<int>(m_frames.size())) {
        return false;
    }
    Anim2DClipFrame& frame = m_frames[static_cast<Size_t>(index)];
    if (frame.assetId == assetId) {
        return false;
    }
    frame.assetId = assetId;
    frame.subObjectId = 0;
    markDirty();
    notifyChanged();
    return true;
}

bool Anim2DClipViewModel::setFrameSubObject(int index, UInt64 subObjectId)
{
    if (index < 0 || index >= static_cast<int>(m_frames.size())) {
        return false;
    }
    Anim2DClipFrame& frame = m_frames[static_cast<Size_t>(index)];
    if (frame.subObjectId == subObjectId) {
        return false;
    }
    frame.subObjectId = subObjectId;
    markDirty();
    notifyChanged();
    return true;
}

bool Anim2DClipViewModel::setFrameDuration(int index, Float duration)
{
    if (index < 0 || index >= static_cast<int>(m_frames.size()) || !std::isfinite(duration)) {
        return false;
    }
    const Float next = std::clamp(duration, 1.0f, 60000.0f);
    Anim2DClipFrame& frame = m_frames[static_cast<Size_t>(index)];
    if (NearlyEqual(frame.duration, next)) {
        return false;
    }
    frame.duration = next;
    markDirty();
    notifyChanged();
    return true;
}

int Anim2DClipViewModel::assignSprite(UInt64 assetId, int index)
{
    if (assetId == 0) {
        return -1;
    }
    if (index < 0 || index >= static_cast<int>(m_frames.size())) {
        Anim2DClipFrame frame;
        frame.assetId = assetId;
        frame.duration = m_frameMs;
        m_frames.push_back(frame);
        markDirty();
        notifyChanged();
        return static_cast<int>(m_frames.size()) - 1;
    }
    Anim2DClipFrame& frame = m_frames[static_cast<Size_t>(index)];
    frame.assetId = assetId;
    frame.subObjectId = 0;
    markDirty();
    notifyChanged();
    return index;
}

int Anim2DClipViewModel::addEvent(Float time, const String& functionName)
{
    Anim2DClipEvent event;
    event.time = std::max(0.0f, time);
    event.functionName = functionName;
    m_events.push_back(event);
    markDirty();
    notifyChanged();
    return static_cast<int>(m_events.size()) - 1;
}

bool Anim2DClipViewModel::removeEvent(int index)
{
    if (index < 0 || index >= static_cast<int>(m_events.size())) {
        return false;
    }
    m_events.erase(m_events.begin() + static_cast<std::ptrdiff_t>(index));
    markDirty();
    notifyChanged();
    return true;
}

bool Anim2DClipViewModel::setEventTime(int index, Float time)
{
    if (index < 0 || index >= static_cast<int>(m_events.size()) || !std::isfinite(time)) {
        return false;
    }
    const Float next = std::max(0.0f, time);
    Anim2DClipEvent& event = m_events[static_cast<Size_t>(index)];
    if (NearlyEqual(event.time, next)) {
        return false;
    }
    event.time = next;
    markDirty();
    notifyChanged();
    return true;
}

bool Anim2DClipViewModel::setEventFunction(int index, const String& functionName)
{
    if (index < 0 || index >= static_cast<int>(m_events.size())) {
        return false;
    }
    Anim2DClipEvent& event = m_events[static_cast<Size_t>(index)];
    if (event.functionName == functionName) {
        return false;
    }
    event.functionName = functionName;
    markDirty();
    notifyChanged();
    return true;
}

bool Anim2DClipViewModel::IsSpriteAssetExtension(const String& extension)
{
    std::string suffix(extension.c_str(), extension.size());
    if (!suffix.empty() && suffix.front() == '.') {
        suffix.erase(suffix.begin());
    }
    std::transform(suffix.begin(), suffix.end(), suffix.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    static const char* kExtensions[] = {"png", "jpg", "jpeg", "bmp", "gif", "tga", "webp"};
    for (const char* candidate : kExtensions) {
        if (suffix == candidate) {
            return true;
        }
    }
    return false;
}

} // namespace cakery
