// do@Redlive

#include "dopch.h"

#include "ParticleEffectViewModel.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <limits>

namespace cakery {

namespace {

Json* ResolveOrCreatePath(Json& root, const String& path)
{
    Json* node = &root;
    Size_t start = 0;
    while (start <= path.size()) {
        const Size_t dot = path.find('.', start);
        const Size_t end = dot == String::npos ? path.size() : dot;
        if (end > start) {
            const std::string segment(path.c_str() + start, end - start);
            if (!node->is_object()) {
                *node = Json::object();
            }
            node = &((*node)[segment]);
        }
        if (dot == String::npos) {
            break;
        }
        start = dot + 1;
    }
    return node;
}

const Json* ResolvePath(const Json& root, const String& path)
{
    const Json* node = &root;
    Size_t start = 0;
    while (start <= path.size()) {
        const Size_t dot = path.find('.', start);
        const Size_t end = dot == String::npos ? path.size() : dot;
        if (end > start) {
            const std::string segment(path.c_str() + start, end - start);
            if (!node->is_object() || !node->contains(segment)) {
                return nullptr;
            }
            node = &node->at(segment);
        }
        if (dot == String::npos) {
            break;
        }
        start = dot + 1;
    }
    return node;
}

Float ReadNumber(const Json& node, const char* key, Float fallback)
{
    if (!node.is_object() || !node.contains(key) || !node.at(key).is_number()) {
        return fallback;
    }
    return static_cast<Float>(node.at(key).get<double>());
}

Float NodeNumber(const Json* node, Float fallback)
{
    return node && node->is_number() ? static_cast<Float>(node->get<double>()) : fallback;
}

int ReadInt(const Json& node, const char* key, int fallback)
{
    if (!node.is_object() || !node.contains(key)) {
        return fallback;
    }
    if (node.at(key).is_number_unsigned()) {
        return static_cast<int>(node.at(key).get<unsigned long long>());
    }
    if (node.at(key).is_number_integer()) {
        return node.at(key).get<int>();
    }
    if (node.at(key).is_number_float()) {
        return static_cast<int>(node.at(key).get<double>());
    }
    return fallback;
}

Float Unit(Float value)
{
    return std::isfinite(value) ? std::clamp(value, 0.0f, 1.0f) : 0.0f;
}

bool NearlyEqual(Float a, Float b)
{
    return std::fabs(a - b) <= 1.0e-6f;
}

String Trimmed(const String& value)
{
    Size_t begin = 0;
    Size_t end = value.size();
    while (begin < end && std::isspace(static_cast<unsigned char>(value[begin]))) {
        ++begin;
    }
    while (end > begin && std::isspace(static_cast<unsigned char>(value[end - 1]))) {
        --end;
    }
    return value.substr(begin, end - begin);
}

bool SortByTime(Json& array)
{
    if (!array.is_array()) {
        return false;
    }
    std::stable_sort(array.begin(), array.end(), [](const Json& a, const Json& b) {
        const double ta = a.is_object() && a.contains("time") && a.at("time").is_number()
            ? a.at("time").get<double>() : 0.0;
        const double tb = b.is_object() && b.contains("time") && b.at("time").is_number()
            ? b.at("time").get<double>() : 0.0;
        return ta < tb;
    });
    return true;
}

} // namespace

ParticleEffectViewModel::ParticleEffectViewModel(String assetPath)
    : AssetEditorViewModel(std::move(assetPath))
{
}

int ParticleEffectViewModel::emitterCount() const
{
    if (!m_root.is_object() || !m_root.contains("emitters") || !m_root.at("emitters").is_array()) {
        return 0;
    }
    return static_cast<int>(m_root.at("emitters").size());
}

Json* ParticleEffectViewModel::emitterAt(int emitterIndex)
{
    if (!m_root.is_object() || !m_root.contains("emitters") || !m_root.at("emitters").is_array()) {
        return nullptr;
    }
    auto& emitters = m_root["emitters"];
    if (emitterIndex < 0 || emitterIndex >= static_cast<int>(emitters.size())) {
        return nullptr;
    }
    return &emitters.at(static_cast<Size_t>(emitterIndex));
}

const Json* ParticleEffectViewModel::emitterAt(int emitterIndex) const
{
    if (!m_root.is_object() || !m_root.contains("emitters") || !m_root.at("emitters").is_array()) {
        return nullptr;
    }
    const auto& emitters = m_root.at("emitters");
    if (emitterIndex < 0 || emitterIndex >= static_cast<int>(emitters.size())) {
        return nullptr;
    }
    return &emitters.at(static_cast<Size_t>(emitterIndex));
}

bool ParticleEffectViewModel::ensureEmittersArray()
{
    if (!m_root.is_object()) {
        m_root = Json::object();
    }
    if (!m_root.contains("version") || !m_root.at("version").is_number()) {
        m_root["version"] = 1;
    }
    if (!m_root.contains("emitters") || !m_root.at("emitters").is_array()) {
        m_root["emitters"] = Json::array();
    }
    return true;
}

bool ParticleEffectViewModel::parseDocument(const Json& root)
{
    m_root = root;
    ensureEmittersArray();
    return true;
}

bool ParticleEffectViewModel::emitterIdInUse(const UInt64 id) const
{
    if (!m_root.is_object() || !m_root.contains("emitters") || !m_root.at("emitters").is_array()) {
        return false;
    }
    for (const auto& emitter : m_root.at("emitters")) {
        if (!emitter.is_object() || !emitter.contains("id")) {
            continue;
        }
        const Json& value = emitter.at("id");
        if (value.is_number_unsigned() && value.get<unsigned long long>() == id) {
            return true;
        }
        if (value.is_number_integer()) {
            const long long raw = value.get<long long>();
            if (raw > 0 && static_cast<UInt64>(raw) == id) {
                return true;
            }
        }
    }
    return false;
}

UInt64 ParticleEffectViewModel::nextFreeEmitterId(const UInt64 start) const
{
    UInt64 candidate = start;
    while (emitterIdInUse(candidate)) {
        ++candidate;
    }
    return candidate;
}

Json ParticleEffectViewModel::serializeDocument() const
{
    Json root = m_root.is_object() ? m_root : Json::object();
    root["version"] = 1;
    if (!root.contains("emitters") || !root.at("emitters").is_array()) {
        root["emitters"] = Json::array();
    }
    for (auto& emitter : root["emitters"]) {
        if (!emitter.is_object()) {
            continue;
        }
        if (emitter.contains("bursts")) {
            SortByTime(emitter["bursts"]);
        }
        if (emitter.contains("color_over_life")) {
            SortByTime(emitter["color_over_life"]);
        }
        if (emitter.contains("size_over_life")) {
            SortByTime(emitter["size_over_life"]);
        }
    }
    return root;
}

void ParticleEffectViewModel::validateDocument(DynamicArray<String>& outMessages) const
{
    const auto* emitters = m_root.is_object() && m_root.contains("emitters")
        && m_root.at("emitters").is_array() ? &m_root.at("emitters") : nullptr;
    if (!emitters) {
        outMessages.push_back("emitters array is missing");
        return;
    }
    for (Size_t i = 0; i < emitters->size(); ++i) {
        const Json& emitter = (*emitters)[i];
        const String prefix = "emitter " + ToString(static_cast<long long>(i)) + ": ";
        if (!emitter.is_object()) {
            outMessages.push_back(prefix + "not an object");
            continue;
        }
        const Json* name = emitter.contains("name") ? &emitter.at("name") : nullptr;
        if (!name || !name->is_string() || name->get<std::string>().empty()) {
            outMessages.push_back(prefix + "name is empty");
        }
        if (emitter.contains("bursts") && emitter.at("bursts").is_array()) {
            for (const auto& burst : emitter.at("bursts")) {
                if (!burst.is_object()) {
                    continue;
                }
                if (ReadInt(burst, "count", 0) <= 0) {
                    outMessages.push_back(prefix + "burst count must be positive");
                }
                const Float probability = ReadNumber(burst, "probability", 1.0f);
                if (probability < 0.0f || probability > 1.0f) {
                    outMessages.push_back(prefix + "burst probability outside [0, 1]");
                }
            }
        }
        if (emitter.contains("size_over_life") && emitter.at("size_over_life").is_array()) {
            for (const auto& key : emitter.at("size_over_life")) {
                if (!key.is_object()) {
                    continue;
                }
                const Float time = ReadNumber(key, "time", 0.0f);
                const Float value = ReadNumber(key, "value", 1.0f);
                if (time < 0.0f || time > 1.0f) {
                    outMessages.push_back(prefix + "size_over_life time outside [0, 1]");
                }
                if (value < 0.0f) {
                    outMessages.push_back(prefix + "size_over_life value is negative");
                }
            }
        }
    }
}

String ParticleEffectViewModel::emitterName(int emitterIndex) const
{
    const Json* emitter = emitterAt(emitterIndex);
    if (!emitter || !emitter->is_object() || !emitter->contains("name")
        || !emitter->at("name").is_string()) {
        return {};
    }
    return String(emitter->at("name").get<std::string>());
}

bool ParticleEffectViewModel::setEmitterName(int emitterIndex, const String& name)
{
    Json* emitter = emitterAt(emitterIndex);
    if (!emitter || !emitter->is_object()) {
        return false;
    }
    const String trimmed = Trimmed(name);
    if (trimmed.empty()) {
        return false;
    }
    if (emitter->contains("name") && emitter->at("name").is_string()
        && emitter->at("name").get<std::string>() == std::string(trimmed.c_str(), trimmed.size())) {
        return false;
    }
    (*emitter)["name"] = std::string(trimmed.c_str(), trimmed.size());
    markDirty();
    notifyChanged();
    return true;
}

int ParticleEffectViewModel::addEmitter()
{
    ensureEmittersArray();
    const int index = emitterCount();
    Json emitter = Json::object();
    emitter["id"] = nextFreeEmitterId(static_cast<UInt64>(0x790000000000000000ULL) + static_cast<UInt64>(index + 1));
    const String emitterName = String("Emitter ") + ToString(static_cast<long long>(index + 1));
    emitter["name"] = std::string(emitterName.c_str(), emitterName.size());
    emitter["max_particles"] = 1024;
    emitter["space"] = 0;
    emitter["shape"] = 0;
    emitter["renderer"] = 0;
    emitter["looping"] = true;
    emitter["duration"] = 5.0f;
    emitter["emission_rate"] = 10.0f;
    emitter["prewarm_seconds"] = 0.0f;
    emitter["bursts"] = Json::array();
    emitter["shape_extent"] = Json::array({0.5f, 0.5f, 0.5f});
    emitter["shape_radius"] = 0.5f;
    emitter["cone_angle_degrees"] = 25.0f;
    emitter["lifetime"] = Json{{"minimum", 1.0f}, {"maximum", 1.0f}};
    emitter["speed"] = Json{{"minimum", 1.0f}, {"maximum", 1.0f}};
    emitter["size"] = Json{{"minimum", 1.0f}, {"maximum", 1.0f}};
    emitter["rotation_degrees"] = Json{{"minimum", 0.0f}, {"maximum", 0.0f}};
    emitter["direction"] = Json{{"minimum", Json::array({0.0f, 1.0f, 0.0f})},
                                {"maximum", Json::array({0.0f, 1.0f, 0.0f})}};
    emitter["start_color"] = Json::array({1.0f, 1.0f, 1.0f, 1.0f});
    emitter["gravity"] = Json::array({0.0f, -9.81f, 0.0f});
    emitter["drag"] = 0.0f;
    emitter["restitution"] = 0.5f;
    emitter["collision_plane_y"] = 0.0f;
    emitter["collision_enabled"] = false;
    emitter["color_over_life"] = Json::array();
    emitter["size_over_life"] = Json::array();
    emitter["events"] = Json::array();
    emitter["sprite"] = Json{{"asset_id", 0}, {"sub_object_id", 0}};
    emitter["mesh"] = Json{{"asset_id", 0}, {"sub_object_id", 0}};
    emitter["material"] = Json{{"asset_id", 0}, {"sub_object_id", 0}};
    emitter["sorting_layer"] = 0;
    emitter["order_in_layer"] = 0;
    emitter["align_to_velocity"] = false;
    emitter["cast_shadows"] = false;
    m_root["emitters"].push_back(std::move(emitter));
    markDirty();
    notifyChanged();
    return index;
}

int ParticleEffectViewModel::duplicateEmitter(int emitterIndex)
{
    Json* source = emitterAt(emitterIndex);
    if (!source || !source->is_object()) {
        return -1;
    }
    Json copy = *source;
    UInt64 baseId = static_cast<UInt64>(0x790000000000000000ULL) + static_cast<UInt64>(emitterCount() + 1);
    if (source->contains("id")) {
        const Json& id = source->at("id");
        if (id.is_number_unsigned()) {
            baseId = static_cast<UInt64>(id.get<unsigned long long>()) + 1;
        } else if (id.is_number_integer()) {
            const long long value = id.get<long long>();
            baseId = (value > 0 ? static_cast<UInt64>(value) : 0) + 1;
        }
    }
    // Ids must stay unique across save/reload cycles, so probe against every emitter already in the document.
    copy["id"] = nextFreeEmitterId(baseId);
    if (copy.contains("name") && copy.at("name").is_string()) {
        copy["name"] = copy.at("name").get<std::string>() + " Copy";
    }
    m_root["emitters"].push_back(std::move(copy));
    markDirty();
    notifyChanged();
    return emitterCount() - 1;
}

bool ParticleEffectViewModel::removeEmitter(int emitterIndex)
{
    if (!m_root.is_object() || !m_root.contains("emitters") || !m_root.at("emitters").is_array()) {
        return false;
    }
    auto& emitters = m_root["emitters"];
    if (emitterIndex < 0 || emitterIndex >= static_cast<int>(emitters.size())) {
        return false;
    }
    emitters.erase(emitters.begin() + static_cast<std::ptrdiff_t>(emitterIndex));
    markDirty();
    notifyChanged();
    return true;
}

Float ParticleEffectViewModel::emitterNumber(int emitterIndex, const String& path,
                                             Float fallback) const
{
    const Json* emitter = emitterAt(emitterIndex);
    if (!emitter || !emitter->is_object()) {
        return fallback;
    }
    return NodeNumber(ResolvePath(*emitter, path), fallback);
}

bool ParticleEffectViewModel::setEmitterPath(int emitterIndex, const String& path,
                                             const Json& value)
{
    Json* emitter = emitterAt(emitterIndex);
    if (!emitter || !emitter->is_object()) {
        return false;
    }
    Json* node = ResolveOrCreatePath(*emitter, path);
    if (node && *node == value) {
        return false;
    }
    *node = value;
    markDirty();
    notifyChanged();
    return true;
}

bool ParticleEffectViewModel::setEmitterNumber(int emitterIndex, const String& path, Float value)
{
    if (!std::isfinite(value)) {
        return false;
    }
    const Json* emitter = emitterAt(emitterIndex);
    if (!emitter || !emitter->is_object()) {
        return false;
    }
    const Float current = NodeNumber(ResolvePath(*emitter, path), std::numeric_limits<Float>::quiet_NaN());
    if (NearlyEqual(current, value)) {
        return false;
    }
    return setEmitterPath(emitterIndex, path, Json(value));
}

int ParticleEffectViewModel::emitterInt(int emitterIndex, const String& path, int fallback) const
{
    const Json* emitter = emitterAt(emitterIndex);
    if (!emitter || !emitter->is_object()) {
        return fallback;
    }
    const Json* node = ResolvePath(*emitter, path);
    if (!node) {
        return fallback;
    }
    if (node->is_number_unsigned()) {
        return static_cast<int>(node->get<unsigned long long>());
    }
    if (node->is_number_integer()) {
        return node->get<int>();
    }
    if (node->is_number_float()) {
        return static_cast<int>(node->get<double>());
    }
    return fallback;
}

bool ParticleEffectViewModel::setEmitterInt(int emitterIndex, const String& path, int value)
{
    const Json* emitter = emitterAt(emitterIndex);
    if (!emitter || !emitter->is_object()) {
        return false;
    }
    const Json* node = ResolvePath(*emitter, path);
    if (node && node->is_number_integer() && node->get<int>() == value) {
        return false;
    }
    return setEmitterPath(emitterIndex, path, Json(value));
}

bool ParticleEffectViewModel::emitterBool(int emitterIndex, const String& path, bool fallback) const
{
    const Json* emitter = emitterAt(emitterIndex);
    if (!emitter || !emitter->is_object()) {
        return fallback;
    }
    const Json* node = ResolvePath(*emitter, path);
    return node && node->is_boolean() ? node->get<bool>() : fallback;
}

bool ParticleEffectViewModel::setEmitterBool(int emitterIndex, const String& path, bool value)
{
    const Json* emitter = emitterAt(emitterIndex);
    if (!emitter || !emitter->is_object()) {
        return false;
    }
    const Json* node = ResolvePath(*emitter, path);
    if (node && node->is_boolean() && node->get<bool>() == value) {
        return false;
    }
    return setEmitterPath(emitterIndex, path, Json(value));
}

bool ParticleEffectViewModel::emitterNumberArray(int emitterIndex, const String& path,
                                                 Float out[3]) const
{
    const Json* emitter = emitterAt(emitterIndex);
    if (!emitter || !emitter->is_object()) {
        return false;
    }
    const Json* node = ResolvePath(*emitter, path);
    if (!node || !node->is_array()) {
        return false;
    }
    for (Size_t i = 0; i < 3; ++i) {
        out[i] = i < node->size() && (*node)[i].is_number()
            ? static_cast<Float>((*node)[i].get<double>()) : 0.0f;
    }
    return true;
}

bool ParticleEffectViewModel::setEmitterNumberArray(int emitterIndex, const String& path,
                                                    Float x, Float y, Float z)
{
    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) {
        return false;
    }
    const Json* emitter = emitterAt(emitterIndex);
    if (!emitter || !emitter->is_object()) {
        return false;
    }
    const Json updated = Json::array({x, y, z});
    const Json* current = ResolvePath(*emitter, path);
    if (current && *current == updated) {
        return false;
    }
    return setEmitterPath(emitterIndex, path, updated);
}

bool ParticleEffectViewModel::emitterColor(int emitterIndex, const String& path,
                                           Float out[4]) const
{
    const Json* emitter = emitterAt(emitterIndex);
    if (!emitter || !emitter->is_object()) {
        return false;
    }
    const Json* node = ResolvePath(*emitter, path);
    if (!node || !node->is_array() || node->size() < 3) {
        return false;
    }
    for (Size_t i = 0; i < 3; ++i) {
        out[i] = (*node)[i].is_number()
            ? Unit(static_cast<Float>((*node)[i].get<double>())) : 0.0f;
    }
    out[3] = node->size() >= 4 && (*node)[3].is_number()
        ? Unit(static_cast<Float>((*node)[3].get<double>())) : 1.0f;
    return true;
}

bool ParticleEffectViewModel::setEmitterColor(int emitterIndex, const String& path,
                                              Float r, Float g, Float b, Float a)
{
    const Json updated = Json::array({Unit(r), Unit(g), Unit(b), Unit(a)});
    const Json* emitter = emitterAt(emitterIndex);
    if (!emitter || !emitter->is_object()) {
        return false;
    }
    const Json* current = ResolvePath(*emitter, path);
    if (current && *current == updated) {
        return false;
    }
    return setEmitterPath(emitterIndex, path, updated);
}

UInt64 ParticleEffectViewModel::emitterRefAssetId(int emitterIndex, const String& refPath) const
{
    const Json* emitter = emitterAt(emitterIndex);
    if (!emitter || !emitter->is_object()) {
        return 0;
    }
    const Json* ref = ResolvePath(*emitter, refPath);
    if (!ref || !ref->is_object() || !ref->contains("asset_id")) {
        return 0;
    }
    const Json& id = ref->at("asset_id");
    if (id.is_number_unsigned()) {
        return static_cast<UInt64>(id.get<unsigned long long>());
    }
    if (id.is_number_integer()) {
        const long long value = id.get<long long>();
        return value > 0 ? static_cast<UInt64>(value) : 0;
    }
    return 0;
}

bool ParticleEffectViewModel::setEmitterRef(int emitterIndex, const String& refPath, UInt64 assetId)
{
    Json* emitter = emitterAt(emitterIndex);
    if (!emitter || !emitter->is_object()) {
        return false;
    }
    Json* node = ResolveOrCreatePath(*emitter, refPath);
    if (node && node->is_object() && node->contains("asset_id")
        && node->at("asset_id").is_number_unsigned()
        && node->at("asset_id").get<unsigned long long>() == static_cast<unsigned long long>(assetId)) {
        return false;
    }
    *node = Json{{"asset_id", assetId}, {"sub_object_id", 0}};
    markDirty();
    notifyChanged();
    return true;
}

DynamicArray<ParticleBurstModel> ParticleEffectViewModel::bursts(int emitterIndex) const
{
    DynamicArray<ParticleBurstModel> result;
    const Json* emitter = emitterAt(emitterIndex);
    if (!emitter || !emitter->is_object() || !emitter->contains("bursts")
        || !emitter->at("bursts").is_array()) {
        return result;
    }
    for (const auto& entry : emitter->at("bursts")) {
        if (!entry.is_object()) {
            continue;
        }
        ParticleBurstModel burst;
        burst.time = ReadNumber(entry, "time", 0.0f);
        burst.count = ReadInt(entry, "count", 1);
        burst.probability = ReadNumber(entry, "probability", 1.0f);
        result.push_back(burst);
    }
    return result;
}

bool ParticleEffectViewModel::setBursts(int emitterIndex, DynamicArray<ParticleBurstModel> bursts)
{
    Json* emitter = emitterAt(emitterIndex);
    if (!emitter || !emitter->is_object()) {
        return false;
    }
    Json array = Json::array();
    for (const ParticleBurstModel& burst : bursts) {
        array.push_back(Json{{"time", std::max(0.0f, burst.time)},
                             {"count", static_cast<unsigned int>(std::max(0, burst.count))},
                             {"probability", Unit(burst.probability)}});
    }
    SortByTime(array);
    if (emitter->contains("bursts") && emitter->at("bursts") == array) {
        return false;
    }
    (*emitter)["bursts"] = std::move(array);
    markDirty();
    notifyChanged();
    return true;
}

bool ParticleEffectViewModel::addBurst(int emitterIndex)
{
    Json* emitter = emitterAt(emitterIndex);
    if (!emitter || !emitter->is_object()) {
        return false;
    }
    if (!emitter->contains("bursts") || !emitter->at("bursts").is_array()) {
        (*emitter)["bursts"] = Json::array();
    }
    emitter->at("bursts").push_back(Json{{"time", 0.0f}, {"count", 1u}, {"probability", 1.0f}});
    markDirty();
    notifyChanged();
    return true;
}

bool ParticleEffectViewModel::removeBurst(int emitterIndex, int burstIndex)
{
    Json* emitter = emitterAt(emitterIndex);
    if (!emitter || !emitter->is_object() || !emitter->contains("bursts")
        || !emitter->at("bursts").is_array()) {
        return false;
    }
    auto& array = emitter->at("bursts");
    if (burstIndex < 0 || burstIndex >= static_cast<int>(array.size())) {
        return false;
    }
    array.erase(array.begin() + static_cast<std::ptrdiff_t>(burstIndex));
    markDirty();
    notifyChanged();
    return true;
}

DynamicArray<ParticleCurveKey> ParticleEffectViewModel::sizeOverLife(int emitterIndex) const
{
    DynamicArray<ParticleCurveKey> result;
    const Json* emitter = emitterAt(emitterIndex);
    if (!emitter || !emitter->is_object() || !emitter->contains("size_over_life")
        || !emitter->at("size_over_life").is_array()) {
        return result;
    }
    for (const auto& entry : emitter->at("size_over_life")) {
        if (!entry.is_object()) {
            continue;
        }
        ParticleCurveKey key;
        key.time = ReadNumber(entry, "time", 0.0f);
        key.value = ReadNumber(entry, "value", 1.0f);
        result.push_back(key);
    }
    std::stable_sort(result.begin(), result.end(),
                     [](const ParticleCurveKey& a, const ParticleCurveKey& b) {
                         return a.time < b.time;
                     });
    return result;
}

bool ParticleEffectViewModel::setSizeOverLife(int emitterIndex, DynamicArray<ParticleCurveKey> keys)
{
    Json* emitter = emitterAt(emitterIndex);
    if (!emitter || !emitter->is_object()) {
        return false;
    }
    for (ParticleCurveKey& key : keys) {
        key.time = Unit(key.time);
        key.value = std::isfinite(key.value) ? std::max(0.0f, key.value) : 0.0f;
    }
    std::stable_sort(keys.begin(), keys.end(),
                     [](const ParticleCurveKey& a, const ParticleCurveKey& b) {
                         return a.time < b.time;
                     });
    Json array = Json::array();
    for (const ParticleCurveKey& key : keys) {
        array.push_back(Json{{"time", key.time}, {"value", key.value}});
    }
    if (emitter->contains("size_over_life") && emitter->at("size_over_life") == array) {
        return false;
    }
    (*emitter)["size_over_life"] = std::move(array);
    markDirty();
    notifyChanged();
    return true;
}

DynamicArray<ParticleGradientKey> ParticleEffectViewModel::colorOverLife(int emitterIndex) const
{
    DynamicArray<ParticleGradientKey> result;
    const Json* emitter = emitterAt(emitterIndex);
    if (!emitter || !emitter->is_object() || !emitter->contains("color_over_life")
        || !emitter->at("color_over_life").is_array()) {
        return result;
    }
    for (const auto& entry : emitter->at("color_over_life")) {
        if (!entry.is_object()) {
            continue;
        }
        ParticleGradientKey key;
        key.time = ReadNumber(entry, "time", 0.0f);
        if (entry.contains("color") && entry.at("color").is_array()
            && entry.at("color").size() >= 3) {
            const auto& color = entry.at("color");
            key.r = Unit(static_cast<Float>(color[0].get<double>()));
            key.g = Unit(static_cast<Float>(color[1].get<double>()));
            key.b = Unit(static_cast<Float>(color[2].get<double>()));
            key.a = color.size() >= 4 ? Unit(static_cast<Float>(color[3].get<double>())) : 1.0f;
        }
        result.push_back(key);
    }
    std::stable_sort(result.begin(), result.end(),
                     [](const ParticleGradientKey& a, const ParticleGradientKey& b) {
                         return a.time < b.time;
                     });
    return result;
}

bool ParticleEffectViewModel::setColorOverLife(int emitterIndex,
                                               DynamicArray<ParticleGradientKey> keys)
{
    Json* emitter = emitterAt(emitterIndex);
    if (!emitter || !emitter->is_object()) {
        return false;
    }
    for (ParticleGradientKey& key : keys) {
        key.time = Unit(key.time);
        key.r = Unit(key.r);
        key.g = Unit(key.g);
        key.b = Unit(key.b);
        key.a = Unit(key.a);
    }
    std::stable_sort(keys.begin(), keys.end(),
                     [](const ParticleGradientKey& a, const ParticleGradientKey& b) {
                         return a.time < b.time;
                     });
    Json array = Json::array();
    for (const ParticleGradientKey& key : keys) {
        array.push_back(Json{{"time", key.time},
                             {"color", Json::array({key.r, key.g, key.b, key.a})}});
    }
    if (emitter->contains("color_over_life") && emitter->at("color_over_life") == array) {
        return false;
    }
    (*emitter)["color_over_life"] = std::move(array);
    markDirty();
    notifyChanged();
    return true;
}

} // namespace cakery
