// do@Redlive

#include "dopch.h"

#include "AssetEditorViewModel.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>

namespace cakery {

namespace {

std::filesystem::path ToPath(const String& value)
{
    const auto* begin = reinterpret_cast<const char8_t*>(value.c_str());
    return std::filesystem::path(std::u8string(begin, begin + value.size()));
}

bool WriteTextAtomically(const String& path, const std::string& content, String& outError)
{
    const std::filesystem::path target = ToPath(path);
    std::filesystem::path temp = target;
    temp += ".tmp";
    std::filesystem::path backup = target;
    backup += ".bak";
    std::error_code ec;

    {
        std::ofstream stream(temp, std::ios::binary | std::ios::trunc);
        if (!stream.is_open()) {
            outError = "Could not open temporary file for writing";
            return false;
        }
        stream.write(content.data(), static_cast<std::streamsize>(content.size()));
        stream.flush();
        if (!stream.good()) {
            outError = "Failed to write file contents";
            stream.close();
            std::filesystem::remove(temp, ec);
            return false;
        }
    }

    std::filesystem::remove(backup, ec);
    ec.clear();
    const bool existed = std::filesystem::exists(target, ec);
    if (existed) {
        ec.clear();
        std::filesystem::rename(target, backup, ec);
        if (ec) {
            outError = "Could not back up the existing file";
            std::filesystem::remove(temp, ec);
            return false;
        }
    }
    ec.clear();
    std::filesystem::rename(temp, target, ec);
    if (ec) {
        outError = "Could not replace the target file";
        std::error_code restoreError;
        if (existed && std::filesystem::exists(backup, restoreError)) {
            std::filesystem::rename(backup, target, restoreError);
        }
        std::filesystem::remove(temp, restoreError);
        return false;
    }
    // The replace succeeded; keeping the .bak would leak stray files into the Assets folder.
    std::error_code cleanupError;
    std::filesystem::remove(backup, cleanupError);
    return true;
}

} // namespace

AssetEditorViewModel::AssetEditorViewModel(String assetPath)
    : m_assetPath(std::move(assetPath))
{
}

bool AssetEditorViewModel::load()
{
    clearError();
    if (m_assetPath.empty()) {
        setError("Asset path is empty");
        return false;
    }
    std::ifstream stream(ToPath(m_assetPath), std::ios::binary);
    if (!stream.is_open()) {
        setError("Failed to open asset file");
        return false;
    }
    std::string text((std::istreambuf_iterator<char>(stream)),
                     std::istreambuf_iterator<char>());
    if (text.empty()) {
        setError("Asset file is empty");
        return false;
    }
    Json root;
    try {
        root = Json::parse(text);
    } catch (const Json::exception&) {
        setError("Asset file is not valid JSON");
        return false;
    }
    if (!root.is_object()) {
        setError("Asset root must be a JSON object");
        return false;
    }
    if (!parseDocument(root)) {
        setError("Asset document could not be parsed");
        return false;
    }
    m_preserved_root = root;
    m_loaded = true;
    setDirty(false);
    notifyChanged();
    return true;
}

bool AssetEditorViewModel::loadFromJson(const Json& root)
{
    clearError();
    if (!root.is_object()) {
        setError("Asset root must be a JSON object");
        return false;
    }
    if (!parseDocument(root)) {
        setError("Asset document could not be parsed");
        return false;
    }
    m_preserved_root = root;
    m_loaded = true;
    setDirty(false);
    notifyChanged();
    return true;
}

bool AssetEditorViewModel::save()
{
    clearError();
    if (m_assetPath.empty()) {
        setError("Asset path is empty");
        return false;
    }
    DynamicArray<String> messages;
    if (!validate(messages)) {
        setError(messages.empty() ? String("Asset document is invalid") : messages.front());
        return false;
    }
    Json root;
    try {
        root = mergeWithPreserved(serializeDocument());
    } catch (const Json::exception&) {
        setError("Failed to serialize asset document");
        return false;
    }
    const std::string dumped = root.dump(4);
    String error;
    if (!WriteTextAtomically(m_assetPath, dumped, error)) {
        setError(error);
        return false;
    }
    m_preserved_root = root;
    setDirty(false);
    saved.fire();
    notifyChanged();
    return true;
}

Json AssetEditorViewModel::toJson() const
{
    return serializeDocument();
}

Json AssetEditorViewModel::mergeWithPreserved(const Json& generated) const
{
    if (!m_preserved_root.is_object() || !generated.is_object()) {
        return generated;
    }
    Json merged = m_preserved_root;
    for (const auto& [key, value] : generated.items()) {
        merged[key] = value;
    }
    return merged;
}

bool AssetEditorViewModel::validate(DynamicArray<String>& outMessages) const
{
    outMessages.clear();
    validateDocument(outMessages);
    return outMessages.empty();
}

void AssetEditorViewModel::markDirty()
{
    if (m_dirty) {
        return;
    }
    m_dirty = true;
    dirtyChanged.fire(true);
}

void AssetEditorViewModel::setDirty(bool dirty)
{
    if (m_dirty == dirty) {
        return;
    }
    m_dirty = dirty;
    dirtyChanged.fire(m_dirty);
}

void AssetEditorViewModel::setError(const String& error)
{
    m_lastError = error;
}

void AssetEditorViewModel::clearError()
{
    m_lastError.clear();
}

} // namespace cakery
