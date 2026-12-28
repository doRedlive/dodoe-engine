// do@Redlive
#pragma once

#include "AssetEditorViewModel.h"
#include "runtime/function/ui/ui_document_schema.h"

namespace cakery {

class UIDocumentViewModel final : public AssetEditorViewModel {
    Json m_document;

    bool parseDocument(const Json& document) override {
        if (!dodoe::ui_document::validate(document).empty()) return false;
        m_document = document;
        return true;
    }
    Json serializeDocument() const override { return m_document; }
    void validateDocument(DynamicArray<String>& errors) const override {
        auto message = dodoe::ui_document::validate(m_document);
        if (!message.empty()) errors.push_back(message);
    }

public:
    using AssetEditorViewModel::AssetEditorViewModel;
    bool replace(Json document) {
        if (auto error = dodoe::ui_document::validate(document); !error.empty()) {
            setError(error);
            return false;
        }
        clearError();
        if (m_document != document) {
            m_document = std::move(document);
            markDirty();
            notifyChanged();
        }
        return true;
    }
};

} // namespace cakery
