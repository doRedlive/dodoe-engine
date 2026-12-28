// do@Redlive
#pragma once
#include "dopch.h"

#include <QColor>
#include <QString>
#include <QWidget>

#include "core/Signal.h"

#include <vector>

class QComboBox;
class QLineEdit;
class QLabel;
class QListView;
class QTimer;

namespace cakery {

class EditorWorkspaceContext;
class ConsoleViewModel;
class ConsoleRows;

enum class ConsoleLogLevel {
    Trace,
    Debug,
    Info,
    Warning,
    Error,
    Critical,
};

class ConsolePanel : public QWidget {
    Q_OBJECT
public:
    explicit ConsolePanel(EditorWorkspaceContext& context, QWidget* parent = nullptr);
    ~ConsolePanel() override;

    void append(ConsoleLogLevel level, const QString& message, const QString& source = {});

private:
    friend class ConsoleRows;
    void onViewModelChanged();
    void refresh();
    void syncBackendLogs();
    void copySelection();
    void clearEntries();
    static QString levelName(ConsoleLogLevel level);
    static QColor levelColor(ConsoleLogLevel level);

    QLineEdit* m_search = nullptr;
    QComboBox* m_levelFilter = nullptr;
    QListView* m_list = nullptr;
    ConsoleRows* m_rows = nullptr;
    bool m_refreshPending = false;
    QLabel* m_detail = nullptr;
    Scope<ConsoleViewModel> m_viewModel;
    ScopedConnection m_viewModelConnection;
    QTimer* m_refreshTimer = nullptr;
};

} // namespace cakery
