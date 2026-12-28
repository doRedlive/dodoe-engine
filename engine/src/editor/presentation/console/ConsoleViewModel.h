// do@Redlive
#pragma once
#include "dopch.h"

#include "core/EditorSession.h"
#include "presentation/ViewModel.h"

namespace cakery {

enum class ConsoleEntryLevel {
    Trace,
    Debug,
    Info,
    Warning,
    Error,
    Critical,
};

struct ConsoleEntry {
    ConsoleEntryLevel level = ConsoleEntryLevel::Info;
    String message;
    String source;
    UInt64 sequence = 0;
};

class ConsoleViewModel : public ViewModel {
public:
    explicit ConsoleViewModel(EditorSession& session);

    const DynamicArray<ConsoleEntry>& localEntries() const { return m_local; }
    const DynamicArray<ConsoleEntry>& backendEntries() const { return m_backend; }

    void append(ConsoleEntryLevel level, const String& message, const String& source);
    void pollBackend();
    void clear();

private:
    void onNotification(const NotificationEvent& event);

    EditorSession& m_session;
    UInt64 m_logRevision = 0;
    UInt64 m_localSequence = 0;
    DynamicArray<ConsoleEntry> m_local;
    DynamicArray<ConsoleEntry> m_backend;
    ScopedConnection m_notificationSubscription;
};

} // namespace cakery
