// do@Redlive

#include "dopch.h"

#include "EditorViewRegistry.h"
#include "ui/assets/AssetEditorPanel.h"

#include <algorithm>

namespace cakery {

void EditorViewRegistry::registerView(const EditorViewDescriptor& descriptor)
{
    if (descriptor.viewId.isEmpty()) {
        return;
    }
    const auto existing = std::find_if(m_views.begin(), m_views.end(),
        [&descriptor](const EditorViewDescriptor& entry) {
            return entry.viewId == descriptor.viewId;
        });
    if (existing != m_views.end()) {
        *existing = descriptor;
        return;
    }
    m_views.push_back(descriptor);
}

void EditorViewRegistry::registerAssetEditor(const QString& viewId, AssetEditorPanel* editor)
{
    m_assetEditors.insert(viewId, editor);
    connect(editor, &AssetEditorPanel::lastInspectorClosed, this, [this, viewId, editor]() {
        if (m_assetEditors.value(viewId) != editor || contains(viewId) || editor->isDirty()) return;
        m_assetEditors.remove(viewId);
        editor->deleteLater();
    });
    connect(editor, &QObject::destroyed, this, [this, viewId, editor]() {
        if (m_assetEditors.value(viewId) == editor) m_assetEditors.remove(viewId);
    });
}

void EditorViewRegistry::unregisterView(const QString& viewId)
{
    m_assetEditors.remove(viewId);
    const auto existing = std::find_if(m_views.begin(), m_views.end(),
        [&viewId](const EditorViewDescriptor& entry) {
            return entry.viewId == viewId;
        });
    if (existing != m_views.end()) {
        m_views.erase(existing);
    }
}

bool EditorViewRegistry::contains(const QString& viewId) const
{
    return find(viewId) != nullptr;
}

const EditorViewDescriptor* EditorViewRegistry::find(const QString& viewId) const
{
    const auto existing = std::find_if(m_views.begin(), m_views.end(),
        [&viewId](const EditorViewDescriptor& entry) {
            return entry.viewId == viewId;
        });
    return existing == m_views.end() ? nullptr : &(*existing);
}

} // namespace cakery
