// do@Redlive

#include "dopch.h"

#include "MaterialViewModel.h"

#include <algorithm>
#include <cmath>
#include <cctype>

namespace cakery {

namespace {

Float ReadNumber(const Json& object, const char* key, Float fallback)
{
    if (!object.is_object() || !object.contains(key) || !object.at(key).is_number()) {
        return fallback;
    }
    return static_cast<Float>(object.at(key).get<double>());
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

void ReadColor(const Json& root, const char* key, Float* out, size_t count, bool useAlpha)
{
    if (!root.contains(key) || !root.at(key).is_array()) {
        return;
    }
    const auto& array = root.at(key);
    if (array.size() < 3) {
        return;
    }
    const auto channel = [](const Json& value) {
        if (!value.is_number()) {
            return 0.0f;
        }
        return std::clamp(static_cast<Float>(value.get<double>()), 0.0f, 1.0f);
    };
    out[0] = channel(array[0]);
    out[1] = channel(array[1]);
    out[2] = channel(array[2]);
    if (count >= 4) {
        out[3] = useAlpha && array.size() >= 4 ? channel(array[3]) : 1.0f;
    }
}

Json ColorToArray(const Float* color, size_t count)
{
    Json array = Json::array();
    for (size_t i = 0; i < count; ++i) {
        array.push_back(color[i]);
    }
    return array;
}

MaterialTextureRef ReadTextureRef(const Json& root, const char* key)
{
    MaterialTextureRef ref;
    if (!root.contains(key) || !root.at(key).is_object()) {
        return ref;
    }
    const auto& slot = root.at(key);
    ref.assetId = ReadU64(slot, "asset_id");
    ref.subObjectId = ReadU64(slot, "sub_object_id");
    return ref;
}

Json TextureRefToJson(const MaterialTextureRef& ref)
{
    return Json{{"asset_id", ref.assetId}, {"sub_object_id", ref.subObjectId}};
}

Float NormalizeUnit(Float value)
{
    if (!std::isfinite(value)) {
        return 0.0f;
    }
    return std::clamp(value, 0.0f, 1.0f);
}

bool NearlyEqual(Float a, Float b)
{
    return std::fabs(a - b) <= 1.0e-6f;
}

} // namespace

MaterialViewModel::MaterialViewModel(String assetPath)
    : AssetEditorViewModel(std::move(assetPath))
{
}

MaterialTextureRef& MaterialViewModel::textureRef(MaterialTextureSlot slot)
{
    switch (slot) {
    case MaterialTextureSlot::BaseColor: return m_snapshot.baseColorTexture;
    case MaterialTextureSlot::Normal: return m_snapshot.normalTexture;
    case MaterialTextureSlot::MetallicRoughness: return m_snapshot.metallicRoughnessTexture;
    case MaterialTextureSlot::Emissive: return m_snapshot.emissiveTexture;
    }
    return m_snapshot.baseColorTexture;
}

const MaterialTextureRef& MaterialViewModel::textureRef(MaterialTextureSlot slot) const
{
    switch (slot) {
    case MaterialTextureSlot::BaseColor: return m_snapshot.baseColorTexture;
    case MaterialTextureSlot::Normal: return m_snapshot.normalTexture;
    case MaterialTextureSlot::MetallicRoughness: return m_snapshot.metallicRoughnessTexture;
    case MaterialTextureSlot::Emissive: return m_snapshot.emissiveTexture;
    }
    return m_snapshot.baseColorTexture;
}

bool MaterialViewModel::parseDocument(const Json& root)
{
    MaterialSnapshot next;
    ReadColor(root, "color", next.baseColor, 4, true);
    ReadColor(root, "emissive", next.emissive, 3, false);
    next.metallic = NormalizeUnit(ReadNumber(root, "metallic", 0.0f));
    next.roughness = NormalizeUnit(ReadNumber(root, "roughness", 1.0f));
    next.baseColorTexture = ReadTextureRef(root, "base_color_texture");
    next.normalTexture = ReadTextureRef(root, "normal_texture");
    next.metallicRoughnessTexture = ReadTextureRef(root, "metallic_roughness_texture");
    next.emissiveTexture = ReadTextureRef(root, "emissive_texture");
    m_snapshot = next;
    return true;
}

Json MaterialViewModel::serializeDocument() const
{
    Json root = Json::object();
    root["color"] = ColorToArray(m_snapshot.baseColor, 4);
    root["emissive"] = ColorToArray(m_snapshot.emissive, 3);
    root["metallic"] = m_snapshot.metallic;
    root["roughness"] = m_snapshot.roughness;
    root["base_color_texture"] = TextureRefToJson(m_snapshot.baseColorTexture);
    root["normal_texture"] = TextureRefToJson(m_snapshot.normalTexture);
    root["metallic_roughness_texture"] = TextureRefToJson(m_snapshot.metallicRoughnessTexture);
    root["emissive_texture"] = TextureRefToJson(m_snapshot.emissiveTexture);
    return root;
}

void MaterialViewModel::validateDocument(DynamicArray<String>& outMessages) const
{
    if (m_snapshot.metallic < 0.0f || m_snapshot.metallic > 1.0f) {
        outMessages.push_back("metallic must be within [0, 1]");
    }
    if (m_snapshot.roughness < 0.0f || m_snapshot.roughness > 1.0f) {
        outMessages.push_back("roughness must be within [0, 1]");
    }
}

bool MaterialViewModel::setBaseColor(Float r, Float g, Float b, Float a)
{
    const Float next[4] = {NormalizeUnit(r), NormalizeUnit(g), NormalizeUnit(b), NormalizeUnit(a)};
    bool changed = false;
    for (size_t i = 0; i < 4; ++i) {
        if (!NearlyEqual(m_snapshot.baseColor[i], next[i])) {
            changed = true;
            break;
        }
    }
    if (!changed) {
        return false;
    }
    for (size_t i = 0; i < 4; ++i) {
        m_snapshot.baseColor[i] = next[i];
    }
    markDirty();
    notifyChanged();
    return true;
}

bool MaterialViewModel::setEmissive(Float r, Float g, Float b)
{
    const Float next[3] = {NormalizeUnit(r), NormalizeUnit(g), NormalizeUnit(b)};
    bool changed = false;
    for (size_t i = 0; i < 3; ++i) {
        if (!NearlyEqual(m_snapshot.emissive[i], next[i])) {
            changed = true;
            break;
        }
    }
    if (!changed) {
        return false;
    }
    for (size_t i = 0; i < 3; ++i) {
        m_snapshot.emissive[i] = next[i];
    }
    markDirty();
    notifyChanged();
    return true;
}

bool MaterialViewModel::setMetallic(Float value)
{
    const Float next = NormalizeUnit(value);
    if (NearlyEqual(m_snapshot.metallic, next)) {
        return false;
    }
    m_snapshot.metallic = next;
    markDirty();
    notifyChanged();
    return true;
}

bool MaterialViewModel::setRoughness(Float value)
{
    const Float next = NormalizeUnit(value);
    if (NearlyEqual(m_snapshot.roughness, next)) {
        return false;
    }
    m_snapshot.roughness = next;
    markDirty();
    notifyChanged();
    return true;
}

bool MaterialViewModel::setTexture(MaterialTextureSlot slot, UInt64 assetId)
{
    MaterialTextureRef& ref = textureRef(slot);
    if (ref.assetId == assetId) {
        return false;
    }
    ref.assetId = assetId;
    ref.subObjectId = 0;
    markDirty();
    notifyChanged();
    return true;
}

bool MaterialViewModel::setTextureSubObject(MaterialTextureSlot slot, UInt64 subObjectId)
{
    MaterialTextureRef& ref = textureRef(slot);
    if (ref.subObjectId == subObjectId) {
        return false;
    }
    ref.subObjectId = subObjectId;
    markDirty();
    notifyChanged();
    return true;
}

bool MaterialViewModel::IsTextureAssetExtension(const String& extension)
{
    std::string suffix(extension.c_str(), extension.size());
    if (!suffix.empty() && suffix.front() == '.') {
        suffix.erase(suffix.begin());
    }
    std::transform(suffix.begin(), suffix.end(), suffix.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    static const char* kExtensions[] = {"png", "jpg", "jpeg", "bmp", "gif", "tga", "webp", "hdr"};
    for (const char* candidate : kExtensions) {
        if (suffix == candidate) {
            return true;
        }
    }
    return false;
}

} // namespace cakery
