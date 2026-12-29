// do@Redlive
#pragma once
#include "presentation/plugins/PluginManagerViewModel.h"

#include <QDialog>

class QLineEdit;
class QLabel;
class QTreeWidget;
class QPushButton;

namespace cakery {

class PluginManagerDialog final : public QDialog {
    PluginManagerViewModel m_model;
    ScopedConnection m_connection;
    QLineEdit* m_search;
    QTreeWidget* m_table;
    QLabel* m_details;
    QLabel* m_notes;
    QPushButton* m_scan;
    QPushButton* m_install;
    QPushButton* m_open;

public:
    explicit PluginManagerDialog(PluginController& controller, QWidget* parent);
    [[nodiscard]] Bool changed() const { return m_model.modified(); }

private:
    void refresh();
    void addPlugin(const dodoe::PluginStatus& plugin);
    void filterRows();
    void installFolder();
    void openFolder();
    void showError(const Result& result);
};

} // namespace cakery
