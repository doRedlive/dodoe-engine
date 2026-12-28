// do@Redlive

#include "dopch.h"

#include "ConsoleViewModel.h"

#include "core/bridge/EditorTypes.h"

#include <utility>

namespace cakery {

ConsoleViewModel::ConsoleViewModel(EditorSession& session)
    : m_session(session)
{
    m_notificationSubscription = m_session.events().subscribe<NotificationEvent>(
        [this](const NotificationEvent& event) { onNotification(event); });
}

void ConsoleViewModel::onNotification(const NotificationEvent& event)
{
    ConsoleEntryLevel level = ConsoleEntryLevel::Info;
    if (event.level == "error") {
        level = ConsoleEntryLevel::Error;
    } else if (event.level == "warning") {
        level = ConsoleEntryLevel::Warning;
    }
    String message = event.message;
    if (!event.source.empty()) {
        message = message + " (" + event.source + ")";
    }
    append(level, message, "Bus");
}

void ConsoleViewModel::append(ConsoleEntryLevel level, const String& message, const String& source)
{
    if (message.empty()) {
        return;
    }
    // Drop in blocks to amortize the cost of rotating long-running sessions.
    if (m_local.size() >= 5000) m_local.erase(m_local.begin(), m_local.begin() + 500);
    m_local.push_back({level, message, source, ++m_localSequence});
    notifyChanged();
}

void ConsoleViewModel::pollBackend()
{
    DynamicArray<BackendLogEntry> logs;
    if (!m_session.recentLogs(m_logRevision, logs)) {
        return;
    }
    DynamicArray<ConsoleEntry> next;
    next.reserve(logs.size());
    for (const BackendLogEntry& log : logs) {
        ConsoleEntryLevel level = ConsoleEntryLevel::Info;
        switch (log.level) {
        case BackendLogLevel::Trace: level = ConsoleEntryLevel::Trace; break;
        case BackendLogLevel::Debug: level = ConsoleEntryLevel::Debug; break;
        case BackendLogLevel::Info: level = ConsoleEntryLevel::Info; break;
        case BackendLogLevel::Warning: level = ConsoleEntryLevel::Warning; break;
        case BackendLogLevel::Error: level = ConsoleEntryLevel::Error; break;
        case BackendLogLevel::Critical: level = ConsoleEntryLevel::Critical; break;
        }
        String message = log.message;
        if (log.repeatCount > 1) {
            message = message + " (x" + ToString(log.repeatCount) + ")";
        }
        next.push_back({level, std::move(message), log.source, log.sequence});
    }

    m_backend = std::move(next);
    notifyChanged();
}

void ConsoleViewModel::clear()
{
    m_local.clear();
    m_backend.clear();
    m_session.clearLogs();
    notifyChanged();
}

} // namespace cakery
