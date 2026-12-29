// do@Redlive
#pragma once
#include "core/application/Result.h"
#include "runtime/function/plugin/plugin_descriptor.h"

namespace cakery {

class EditorSession;

class PluginController {
    EditorSession& m_session;

public:
    explicit PluginController(EditorSession& session) : m_session(session) {}

    [[nodiscard]] dodoe::PluginSnapshot snapshot() const;
    [[nodiscard]] Result rescan();
    [[nodiscard]] Result setEnabled(const String& id, Bool enabled);
    [[nodiscard]] Result install(const FsPath& source);
    [[nodiscard]] Result prepareDirectory() const;
};

} // namespace cakery
