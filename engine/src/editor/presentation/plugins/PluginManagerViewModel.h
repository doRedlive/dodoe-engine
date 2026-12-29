// do@Redlive
#pragma once
#include "presentation/ViewModel.h"
#include "core/application/PluginController.h"

namespace cakery {

class PluginManagerViewModel final : public ViewModel {
    PluginController& m_controller;
    dodoe::PluginSnapshot m_snapshot;
    Bool m_modified{false};

public:
    explicit PluginManagerViewModel(PluginController& controller);

    [[nodiscard]] const dodoe::PluginSnapshot& snapshot() const { return m_snapshot; }
    [[nodiscard]] Bool canEdit() const { return m_snapshot.available && !m_snapshot.running; }
    [[nodiscard]] Bool modified() const { return m_modified; }
    [[nodiscard]] Result rescan();
    [[nodiscard]] Result setEnabled(const String& id, Bool enabled);
    [[nodiscard]] Result install(const FsPath& source);
    [[nodiscard]] Result prepareDirectory() const;

private:
    Result refresh(Result result);
};

} // namespace cakery
