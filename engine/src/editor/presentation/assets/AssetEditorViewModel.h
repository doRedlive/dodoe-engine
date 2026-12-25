// do@Redlive
#pragma once
#include "dopch.h"

#include "presentation/ViewModel.h"

namespace cakery {

class AssetEditorViewModel : public ViewModel {
public:
    explicit AssetEditorViewModel(String assetPath);
    ~AssetEditorViewModel() override = default;

    [[nodiscard]] const String& assetPath() const { return m_assetPath; }
    [[nodiscard]] bool isDirty() const { return m_dirty; }
    [[nodiscard]] bool isLoaded() const { return m_loaded; }
    [[nodiscard]] const String& lastError() const { return m_lastError; }

    bool load();
    bool save();
    bool loadFromJson(const Json& root);
    [[nodiscard]] Json toJson() const;
    [[nodiscard]] bool validate(DynamicArray<String>& outMessages) const;

    Signal<bool> dirtyChanged;
    Signal<> saved;

protected:
    virtual bool parseDocument(const Json& root) = 0;
    [[nodiscard]] virtual Json serializeDocument() const = 0;
    virtual void validateDocument(DynamicArray<String>& outMessages) const {
        (void)outMessages;
    }

    void markDirty();
    void setDirty(bool dirty);
    void setError(const String& error);
    void clearError();

    // Keeps fields written by the runtime or newer editor versions that this editor does not know about.
    [[nodiscard]] Json mergeWithPreserved(const Json& generated) const;

private:
    String m_assetPath;
    bool m_dirty = false;
    bool m_loaded = false;
    String m_lastError;
    Json m_preserved_root{};
};

} // namespace cakery
