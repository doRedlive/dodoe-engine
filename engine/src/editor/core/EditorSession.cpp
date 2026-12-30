// do@Redlive

#include "dopch.h"
#include "core/document/DefaultScene.h"

#include "EditorSession.h"

#include "backend/RuntimeBackend.h"
#include "scene/TilemapEditController.h"
#include "core/console/AICommandBridge.h"
#include "core/console/CommandRegistry.h"
#include "core/console/ExecutionRecorder.h"
#include "core/console/McpServer.h"
#include "core/console/WorkflowTemplate.h"
#include "core/commands/CompositeCommand.h"
#include "core/document/EditorDocumentSerializer.h"
#include "runtime/core/debug/instrumentor.h"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace cakery {

namespace {

template <typename JsonNode>
JsonNode* ResolveJsonNode(JsonNode& root, const String& path)
{
    JsonNode* node = &root;
    Size_t start = 0;
    while (start <= path.size()) {
        const Size_t dot = path.find('.', start);
        const Size_t end = dot == String::npos ? path.size() : dot;
        const String key = path.substr(start, end - start);
        if (node->is_array()) {
            if (key.empty() || key.find_first_not_of("0123456789") != String::npos) return nullptr;
            const auto index = std::strtoull(key.c_str(), nullptr, 10);
            if (index >= node->size()) return nullptr;
            node = &(*node)[static_cast<Size_t>(index)];
        } else if (node->is_object()) {
            const auto it = node->find(key);
            if (it == node->end()) return nullptr;
            node = &(*it);
        } else {
            return nullptr;
        }
        if (dot == String::npos) {
            break;
        }
        start = dot + 1;
    }
    return node;
}

const Json* FindJsonPath(const Json& root, const String& path)
{
    return ResolveJsonNode(root, path);
}

Json* ResolveJsonPath(Json& root, const String& path)
{
    return ResolveJsonNode(root, path);
}

DynamicArray<ScriptDiagnostic> ParseScriptBuildDiagnostics(const String& output)
{
    DynamicArray<ScriptDiagnostic> diagnostics;
    const std::string text(output.data(), output.size());
    size_t pos = 0;
    while (pos <= text.size()) {
        const size_t lineEnd = text.find('\n', pos);
        std::string line = text.substr(pos, lineEnd == std::string::npos ? std::string::npos : lineEnd - pos);
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        pos = lineEnd == std::string::npos ? text.size() + 1 : lineEnd + 1;

        size_t marker = line.find(": error ");
        ScriptDiagnosticSeverity severity = ScriptDiagnosticSeverity::Error;
        if (marker == std::string::npos) {
            marker = line.find(": warning ");
            severity = ScriptDiagnosticSeverity::Warning;
        }
        if (marker == std::string::npos) {
            marker = line.find(": info ");
            severity = ScriptDiagnosticSeverity::Info;
        }
        if (marker == std::string::npos || marker + 9 > line.size()) {
            continue;
        }

        ScriptDiagnostic diagnostic;
        diagnostic.severity = severity;
        const std::string prefix = line.substr(0, marker);
        const size_t open = prefix.rfind('(');
        const size_t close = prefix.rfind(')');
        if (open != std::string::npos && close != std::string::npos && close > open) {
            const std::string inside = prefix.substr(open + 1, close - open - 1);
            const size_t comma = inside.find(',');
            if (comma != std::string::npos) {
                try {
                    diagnostic.line = std::stoi(inside.substr(0, comma));
                    diagnostic.column = std::stoi(inside.substr(comma + 1));
                    const std::string file = prefix.substr(0, open);
                    diagnostic.file = String(file.c_str(), file.size());
                } catch (const std::exception&) {
                    diagnostic.line = 0;
                    diagnostic.column = 0;
                }
            }
        }

        std::string rest = line.substr(marker + 2);
        const size_t severitySpace = rest.find(' ');
        if (severitySpace != std::string::npos) {
            std::string after = rest.substr(severitySpace + 1);
            const size_t colon = after.find(':');
            if (colon != std::string::npos) {
                std::string code = after.substr(0, colon);
                while (!code.empty() && (code.back() == ' ' || code.back() == '\t')) {
                    code.pop_back();
                }
                diagnostic.code = String(code.c_str(), code.size());
                std::string message = after.substr(colon + 1);
                if (!message.empty() && message.front() == ' ') {
                    message.erase(message.begin());
                }
                if (!message.empty() && message.back() == ']') {
                    const size_t bracket = message.rfind(" [");
                    if (bracket != std::string::npos) {
                        message.erase(bracket);
                    }
                }
                diagnostic.message = String(message.c_str(), message.size());
            } else {
                diagnostic.message = String(after.c_str(), after.size());
            }
        } else {
            diagnostic.message = String(rest.c_str(), rest.size());
        }
        if (diagnostic.file.empty() && diagnostic.message.empty()) {
            continue;
        }
        diagnostics.push_back(std::move(diagnostic));
    }

    if (diagnostics.empty() && !output.empty()) {
        std::string tail = text;
        while (!tail.empty() && (tail.back() == '\n' || tail.back() == '\r' || tail.back() == ' ')) {
            tail.pop_back();
        }
        size_t start = tail.size() > 2000 ? tail.size() - 2000 : 0;
        if (start > 0) {
            const size_t newline = tail.find('\n', start);
            if (newline != std::string::npos) {
                start = newline + 1;
            }
        }
        ScriptDiagnostic diagnostic;
        diagnostic.severity = ScriptDiagnosticSeverity::Error;
        diagnostic.message = String(tail.substr(start).c_str(), tail.size() - start);
        diagnostics.push_back(std::move(diagnostic));
    }
    return diagnostics;
}

Json MergeComponentSchema(const Json& defaults, const Json& previous)
{
    if (defaults.is_object()) {
        Json merged = defaults;
        if (previous.is_object()) {
            for (auto& [name, value] : merged.items()) {
                if (previous.contains(name)) value = MergeComponentSchema(value, previous.at(name));
            }
        }
        return merged;
    }
    if (defaults.is_number_float() && previous.is_number()) return previous.get<double>();
    if (defaults.is_number_integer() && previous.is_number_integer()) return previous;
    return defaults.is_null() || defaults.type() == previous.type() ? previous : defaults;
}

} // namespace

EditorSession::EditorSession()
    : m_commands(create_scope<CommandRegistry>()),
      m_tilemapEdit(create_scope<TilemapEditController>(*this)),
      m_backend(create_scope<RuntimeBackend>(*this)),
      m_mcp(create_scope<McpServer>()),
      m_recorder(create_scope<ExecutionRecorder>()),
      m_aiBridge(create_scope<AICommandBridge>()),
      m_workflows(create_scope<WorkflowLibrary>()),
      m_commandBus(*this, m_events)
{
    if (!m_backend) {
        return;
    }
    m_backend->setEventCallback([this](const BackendEventMessage& event) {
        handleBackendEvent(event);
    });
    m_tilemapEdit->setPublisher([this](const BackendEventMessage& event) {
        handleBackendEvent(event);
    });

    m_editHistory.changed.connect([this]() {
        notifyDocumentChanged();
    });
    m_playDocumentSubscription = m_documentModel.subscribe([this]() {
        if (m_playState == PlayState::Playing || m_playState == PlayState::Paused) {
            m_playDocumentEdited = true;
        }
    });
    m_selectionSubscription = m_selection.subscribe([this]() {
        if (!m_backend || (m_state != EditorSessionState::Ready &&
                           m_state != EditorSessionState::Degraded)) {
            return;
        }
        const UInt64 uuid = m_selection.target() == EditorSelection::Target::Entity
            ? m_selection.selected() : 0;
        m_backend->execute(SelectionChangedCommand{uuid});
    });

    m_eventRepublishConnections.push_back(m_documentModel.subscribe([this]() {
        if (m_transformDragging) {
            return;
        }
        m_events.publish(DocumentChangedEvent{String(m_documentModel.path().string())});
    }));
    m_eventRepublishConnections.push_back(m_selection.subscribe([this]() {
        m_events.publish(SelectionChangedEvent{});
    }));
    m_eventRepublishConnections.push_back(ScopedConnection(
        playStateChanged,
        playStateChanged.connect([this](PlayState state) {
            m_events.publish(PlayStateChangedEvent{state});
        })));
    m_eventRepublishConnections.push_back(m_history.subscribe([this]() {
        m_events.publish(HistoryChangedEvent{});
    }));
    m_eventRepublishConnections.push_back(ScopedConnection(
        m_editHistory.changed,
        m_editHistory.changed.connect([this]() {
            m_events.publish(HistoryChangedEvent{});
        })));
    m_eventRepublishConnections.push_back(ScopedConnection(
        assetDatabaseChanged,
        assetDatabaseChanged.connect([this]() {
            m_events.publish(AssetCatalogChangedEvent{});
        })));
    m_eventRepublishConnections.push_back(ScopedConnection(
        m_recorder->changed,
        m_recorder->changed.connect([this]() {
            m_events.publish(ExecutionRecordedEvent{});
        })));
    m_eventRepublishConnections.push_back(ScopedConnection(
        tileEditModeChanged,
        tileEditModeChanged.connect([this](bool active) {
            m_events.publish(TileEditModeChangedEvent{active});
        })));
}

EditorSession::~EditorSession()
{
    shutdown();
}

bool EditorSession::openProject(ProjectDescriptor project)
{
    if (!m_backend || project.rootPath.empty()) {
        m_state = EditorSessionState::Failed;
        return false;
    }

    m_state = EditorSessionState::OpeningProject;
    m_project = std::move(project);
    if (!m_backend->openProject(m_project)) {
        m_state = EditorSessionState::Failed;
        return false;
    }

    const BackendCapabilities backendCapabilities = m_backend->capabilities();
    m_state = backendCapabilities.documentRead || backendCapabilities.documentWrite ||
              backendCapabilities.scenePreview || backendCapabilities.simulation
        ? EditorSessionState::Ready
        : EditorSessionState::Degraded;
    const String startScenePath = m_backend->startScenePath();
    if (!startScenePath.empty()) {
        if (!openDocument(startScenePath)) {
            m_backend->shutdown();
            m_state = EditorSessionState::Failed;
            return false;
        }
    }
    return true;
}

bool EditorSession::openDocument(const String& documentPath)
{
    if (!m_backend || (m_state != EditorSessionState::Ready &&
                       m_state != EditorSessionState::Degraded)) {
        return false;
    }
    // Swapping documents while Play is running would desync the play snapshot used on Stop.
    if (m_playState != PlayState::Edit) {
        return false;
    }
    if (!m_documentModel.load(documentPath)) {
        return false;
    }
    m_selection.clear();
    m_history.clear();
    if (!m_backend->openDocument(documentPath)) {
        m_documentModel.close();
        m_selection.clear();
        m_history.clear();
        return false;
    }
    refreshManagedComponentSchema();
    return true;
}

bool EditorSession::saveDocument(const String& documentPath)
{
    if (!m_documentModel.hasDocument()) {
        return false;
    }
    const String target = documentPath.empty()
        ? String(m_documentModel.path().string().c_str()) : documentPath;
    if (target.empty()) {
        return false;
    }
    return m_documentModel.save(target);
}

bool EditorSession::restoreRecoveredDocument(const String& documentPath, const EditorDocument& document)
{
    if (m_state != EditorSessionState::Ready && m_state != EditorSessionState::Degraded) {
        return false;
    }
    if (m_playState != PlayState::Edit) {
        return false;
    }
    if (documentPath.empty()) {
        return false;
    }
    m_documentModel.restoreRecoveredDocument(document, FsPath(documentPath.c_str()), true);
    m_selection.clear();
    m_history.clear();
    refreshManagedComponentSchema();
    notifyDocumentChanged();
    return true;
}

bool EditorSession::setStartScene(const String& path)
{
    return m_backend && m_backend->setStartScene(path);
}

String EditorSession::startScenePath() const
{
    return m_backend ? m_backend->startScenePath() : String();
}

bool EditorSession::execute(EditorOperation command)
{
    if (!m_backend || (m_state != EditorSessionState::Ready &&
                       m_state != EditorSessionState::Degraded)) {
        return false;
    }
    const bool blocked_while_playing = std::visit([](const auto& typed) {
        using T = std::decay_t<decltype(typed)>;
        return std::is_same_v<T, AssetSaveAllCommand>
            || std::is_same_v<T, AssetRefreshCommand>
            || std::is_same_v<T, AssetImportCommand>
            || std::is_same_v<T, AssetReimportCommand>
            || std::is_same_v<T, AssetUpdateSettingsCommand>
            || std::is_same_v<T, SceneImportAssetCommand>
            || std::is_same_v<T, PrefabExportCommand>
            || std::is_same_v<T, TilemapCreateCommand>
            || std::is_same_v<T, TilemapSelectionDeleteCommand>
            || std::is_same_v<T, TilemapSelectionPasteCommand>
            || std::is_same_v<T, TilemapBrushCommand>
            || std::is_same_v<T, TilemapEditTilesetCommand>
            || std::is_same_v<T, TilemapAddTilesetCommand>
            || std::is_same_v<T, TilemapRemoveTilesetCommand>
            || std::is_same_v<T, TilemapResizeCommand>
            || std::is_same_v<T, TilemapLayerAddCommand>
            || std::is_same_v<T, TilemapLayerRemoveCommand>
            || std::is_same_v<T, TilemapLayerMoveCommand>
            || std::is_same_v<T, TilemapLayerActiveCommand>
            || std::is_same_v<T, TilemapLayerVisibleCommand>
            || std::is_same_v<T, TilemapLayerOpacityCommand>
            || std::is_same_v<T, TilemapLayerRenameCommand>;
    }, command);
    if (blocked_while_playing && m_playState != PlayState::Edit) {
        return false;
    }
    return std::visit([this](const auto& typedCommand) {
        if constexpr (requires { m_tilemapEdit->handleCommand(typedCommand); }) {
            return m_tilemapEdit->handleCommand(typedCommand);
        } else {
            return m_backend->execute(typedCommand);
        }
    }, command);
}

bool EditorSession::inspectComponent(const String& typeName,
                                     DynamicArray<InspectorFieldMetadata>& fields) const
{
    fields.clear();
    return m_backend && m_backend->inspectComponent(typeName, fields);
}

bool EditorSession::listAssets(DynamicArray<AssetBrowserEntry>& entries) const
{
    entries.clear();
    return m_backend && m_backend->listAssets(entries);
}

bool EditorSession::queryTilemapState(const String& tilemapUuid, Json& out) const
{
    if (!m_tilemapEdit) {
        out = nullptr;
        return false;
    }
    return m_tilemapEdit->queryState(tilemapUuid, out);
}

bool EditorSession::queryAssetThumbnail(const String& path, int size, Json& out) const
{
    if (!m_backend) {
        out = nullptr;
        return false;
    }
    return m_backend->queryAssetThumbnail(path, size, out);
}

bool EditorSession::queryFrameStats(Json& out) const
{
    if (!m_backend) {
        out = nullptr;
        return false;
    }
    return m_backend->queryFrameStats(out);
}

bool EditorSession::queryLatestFrame(dodoe::FrameTelemetry& frame) const
{
    return m_backend && m_backend->queryLatestFrame(frame);
}

bool EditorSession::queryFps(int& out) const
{
    out = 0;
    if (!m_backend) {
        return false;
    }
    return m_backend->queryFps(out);
}

bool EditorSession::queryRenderGraphSnapshot(Json& out) const
{
    if (!m_backend) {
        out = nullptr;
        return false;
    }
    return m_backend->queryRenderGraphSnapshot(out);
}

bool EditorSession::queryRenderSettings(Json& out) const
{
    if (!m_backend) {
        out = nullptr;
        return false;
    }
    return m_backend->queryRenderSettings(out);
}

bool EditorSession::getAssetImportSettings(const String& path, AssetImportSettings& settings) const
{
    settings = AssetImportSettings{};
    return m_backend && m_backend->getAssetImportSettings(path, settings);
}

bool EditorSession::attachSceneSurface(SceneSurfaceDescriptor surface)
{
    if (!m_backend || surface.nativeHandle == 0 ||
        (m_state != EditorSessionState::Ready && m_state != EditorSessionState::Degraded)) {
        return false;
    }
    if (surface.logicalWidth > 0 && surface.logicalHeight > 0 &&
        surface.pixelWidth > 0 && surface.pixelHeight > 0) {
        ViewportMetrics metrics;
        metrics.logicalWidth = surface.logicalWidth;
        metrics.logicalHeight = surface.logicalHeight;
        metrics.devicePixelRatio = surface.devicePixelRatio;
        metrics.pixelWidth = surface.pixelWidth;
        metrics.pixelHeight = surface.pixelHeight;
        metrics.nativeHandle = surface.nativeHandle;
        if (metrics.sequence <= m_lastViewportSequence) {
            metrics.sequence = m_lastViewportSequence + 1;
        }
        submitViewportMetrics(metrics);
    }
    m_surfaceAttached = m_backend->attachSceneSurface(surface);
    if (m_surfaceAttached && m_hasPendingViewportMetrics) {
        m_backend->requestSceneSurfaceResize(m_pendingViewportMetrics);
        m_hasPendingViewportMetrics = false;
    }
    return m_surfaceAttached;
}

bool EditorSession::bootEngine()
{
    if (!m_backend || (m_state != EditorSessionState::Ready &&
                       m_state != EditorSessionState::Degraded)) {
        return false;
    }
    if (!m_backend->bootEngine()) return false;
    refreshManagedComponentSchema();
    return true;
}

bool EditorSession::applyRenderSettingsOverlay(const Json& renderSettings)
{
    if (!m_backend) {
        return false;
    }
    return m_backend->applyRenderSettingsOverlay(renderSettings);
}

bool EditorSession::runBenchmark(int frames, Json& out)
{
    if (!m_backend) {
        out = nullptr;
        return false;
    }
    return m_backend->runBenchmark(frames, out);
}

bool EditorSession::queryBenchmarkComparison(Json& out) const
{
    if (!m_backend) {
        out = nullptr;
        return false;
    }
    return m_backend->queryBenchmarkComparison(out);
}

void EditorSession::submitViewportMetrics(ViewportMetrics metrics)
{
    if (!m_backend || m_state == EditorSessionState::Closing || m_state == EditorSessionState::Closed) {
        return;
    }
    if (metrics.logicalWidth < 1 || metrics.logicalHeight < 1 ||
        metrics.pixelWidth < 1 || metrics.pixelHeight < 1 ||
        metrics.sequence <= m_lastViewportSequence) {
        return;
    }

    m_lastViewportSequence = metrics.sequence;
    m_pendingViewportMetrics = metrics;
    m_hasPendingViewportMetrics = true;
}

void EditorSession::tick()
{
    DO_PROFILE_SCOPE_CATEGORY("Cakery::sessionTick", "frame");
    m_frameDeferred = false;
    if (m_mcp) {
        m_mcp->drain();
    }
    if (m_benchmark.active()) {
        const bool ready = m_backend && (m_state == EditorSessionState::Ready ||
                                         m_state == EditorSessionState::Degraded);
        m_benchmark.tick(ready ? m_backend.get() : nullptr);
        return;
    }
    if (m_backend && (m_state == EditorSessionState::Ready || m_state == EditorSessionState::Degraded)) {
        if (m_surfaceAttached && m_hasPendingViewportMetrics) {
            m_backend->requestSceneSurfaceResize(m_pendingViewportMetrics);
            m_hasPendingViewportMetrics = false;
        }
        m_frameDeferred = !m_backend->tickAtSafePoint(/*allowDeferral=*/true);
    }
}

bool EditorSession::startBenchmark(int frames, std::function<void(bool, Json)> onFinished,
                                   std::function<void(int, int)> onProgress)
{
    if (!m_backend ||
        (m_state != EditorSessionState::Ready && m_state != EditorSessionState::Degraded)) {
        return false;
    }
    return m_benchmark.start(*m_backend, frames, std::move(onFinished), std::move(onProgress));
}

void EditorSession::shutdown()
{
    if (m_mcp) {
        m_mcp->stop();
    }
    m_benchmark.reset();
    if (!m_backend || m_state == EditorSessionState::Closed) {
        return;
    }

    m_state = EditorSessionState::Closing;
    m_surfaceAttached = false;
    m_backend->detachSceneSurface();
    m_documentModel.close();
    m_selection.clear();
    m_history.clear();
    m_backend->shutdown();
    handleBackendEvent(BackendEventMessage{"script_reload_status", "idle"});
    m_scriptDiagnostics.clear();
    m_state = EditorSessionState::Closed;
}

EditorSessionState EditorSession::state() const
{
    return m_state;
}

const ProjectDescriptor& EditorSession::project() const
{
    return m_project;
}

FsPath EditorSession::assetRoot() const
{
    if (m_state != EditorSessionState::Ready && m_state != EditorSessionState::Degraded) {
        return {};
    }
    FsPath projectFile(m_project.projectFile);
    if (projectFile.empty()) {
        const FsPath root(m_project.rootPath);
        std::error_code ec;
        for (auto it = std::filesystem::directory_iterator(root, ec);
             it != std::filesystem::directory_iterator(); it.increment(ec)) {
            if (ec) {
                ec.clear();
                continue;
            }
            if (it->is_regular_file(ec) && it->path().extension().string() == ".doproj") {
                projectFile = it->path();
                break;
            }
        }
    }
    FsPath projectDir = projectFile.parent_path();
    if (projectDir.empty()) {
        projectDir = m_project.rootPath;
    }
    String assetDirName = "Assets";
    if (!projectFile.empty()) {
        std::ifstream file(projectFile);
        if (file.is_open()) {
            try {
                Json root;
                file >> root;
                if (root.contains("Project") && root["Project"].is_object() &&
                    root["Project"].contains("AssetDirectory") &&
                    root["Project"]["AssetDirectory"].is_string()) {
                    assetDirName = root["Project"]["AssetDirectory"].get<String>();
                }
            } catch (const Json::exception&) {
            }
        }
    }
    return projectDir / assetDirName;
}

bool EditorSession::newScene(const FsPath& directory, const String& name)
{
    if (m_state != EditorSessionState::Ready && m_state != EditorSessionState::Degraded) {
        return false;
    }
    if (m_playState != PlayState::Edit) {
        return false;
    }
    if (directory.empty()) {
        return false;
    }
    std::error_code ec;
    std::filesystem::create_directories(directory, ec);
    if (ec) {
        return false;
    }
    const String sceneName = name.empty() ? String("New Scene") : name;
    FsPath path = directory / (sceneName + ".doscn");
    int counter = 1;
    while (std::filesystem::exists(path)) {
        path = directory / (sceneName + " " + ToString(counter) + ".doscn");
        ++counter;
    }
    const EditorDocument document = makeDefaultScene(sceneName, m_cameraMode == "2d");
    if (!EditorDocumentSerializer::save(document, path)) {
        return false;
    }
    return openDocument(path.string().c_str());
}

BackendCapabilities EditorSession::capabilities() const
{
    return m_backend ? m_backend->capabilities() : BackendCapabilities{};
}

BackendStatus EditorSession::status() const
{
    return m_backend ? m_backend->status() : BackendStatus{BackendState::Failed, "No editor backend is available."};
}

String EditorSession::diagnostic() const
{
    return m_backend ? m_backend->diagnostic() : "No editor backend is available.";
}

bool EditorSession::recentLogs(UInt64& revision, DynamicArray<BackendLogEntry>& entries) const
{
    return m_backend && m_backend->recentLogs(revision, entries);
}

bool EditorSession::listLogs(DynamicArray<BackendLogEntry>& entries) const
{
    if (!m_backend) {
        entries.clear();
        return false;
    }
    return m_backend->listLogs(entries);
}

bool EditorSession::clearLogs()
{
    return m_backend && m_backend->clearLogs();
}

bool EditorSession::listToolActions(DynamicArray<String>& actions) const
{
    if (!m_backend) {
        actions.clear();
        return false;
    }
    return m_backend->listToolActions(actions);
}

dodoe::PluginSnapshot EditorSession::pluginSnapshot() const
{
    return m_backend ? m_backend->pluginSnapshot() : dodoe::PluginSnapshot{};
}

Bool EditorSession::rescanPlugins(String& error)
{
    return m_backend && m_backend->rescanPlugins(error);
}

Bool EditorSession::setPluginEnabled(const String& id, Bool enabled, String& error)
{
    return m_backend && m_backend->setPluginEnabled(id, enabled, error);
}

bool EditorSession::invokeToolAction(const String& path)
{
    return m_backend && m_backend->invokeToolAction(path);
}

bool EditorSession::getCustomInspectorUI(const String& typeName, Json& out) const
{
    if (!m_backend) {
        out = nullptr;
        return false;
    }
    return m_backend->getCustomInspectorUI(typeName, out);
}

bool EditorSession::listEditorWindows(DynamicArray<Pair<String, String>>& out) const
{
    if (!m_backend) {
        out.clear();
        return false;
    }
    return m_backend->listEditorWindows(out);
}

bool EditorSession::getEditorWindowUI(const String& id, Json& out) const
{
    if (!m_backend) {
        out = nullptr;
        return false;
    }
    return m_backend->getEditorWindowUI(id, out);
}

bool EditorSession::dispatchEditorEvent(const String& owner, const String& ownerId,
                                        const String& controlId, const String& eventName,
                                        const Json& value)
{
    return m_backend && m_backend->dispatchEditorEvent(owner, ownerId, controlId, eventName, value);
}

void EditorSession::attachInspectorConfig(const Json* inspectors)
{
    if (m_backend) {
        m_backend->setInspectorConfig(inspectors);
    }
}

bool EditorSession::canEditDocument() const
{
    return m_documentModel.hasDocument() && m_playState == PlayState::Edit &&
           (m_state == EditorSessionState::Ready || m_state == EditorSessionState::Degraded);
}

UInt64 EditorSession::createEntity(const String& name)
{
    if (!canEditDocument()) {
        return 0;
    }
    m_history.execute(create_scope<CreateEntityCommand>(name), m_documentModel);
    notifyDocumentChanged();
    const DynamicArray<EditorEntity>& entities = m_documentModel.entities();
    const UInt64 uuid = entities.empty() ? 0 : entities.back().uuid;
    m_selection.set(uuid);
    return uuid;
}

bool EditorSession::deleteEntity(UInt64 uuid)
{
    if (!canEditDocument() || !m_documentModel.findEntity(uuid)) {
        return false;
    }
    m_history.execute(create_scope<DeleteEntityCommand>(uuid), m_documentModel);
    for (const UInt64 selected : m_selection.selectedAll()) {
        if (!m_documentModel.findEntity(selected)) {
            m_selection.remove(selected);
        }
    }
    notifyDocumentChanged();
    return true;
}

bool EditorSession::deleteEntities(const DynamicArray<UInt64>& uuids)
{
    if (!canEditDocument() || uuids.empty()) {
        return false;
    }
    DynamicArray<UInt64> targets;
    for (const UInt64 uuid : uuids) {
        if (!m_documentModel.findEntity(uuid)) {
            continue;
        }
        bool covered = false;
        for (const UInt64 other : uuids) {
            if (other != uuid && m_documentModel.isDescendantOf(uuid, other)) {
                covered = true;
                break;
            }
        }
        if (!covered) {
            targets.push_back(uuid);
        }
    }
    if (targets.empty()) {
        return false;
    }
    if (targets.size() == 1) {
        return deleteEntity(targets.front());
    }
    auto composite = create_scope<CompositeCommand>();
    for (const UInt64 uuid : targets) {
        composite->addCommand(create_scope<DeleteEntityCommand>(uuid));
    }
    if (!m_history.execute(std::move(composite), m_documentModel)) {
        return false;
    }
    for (const UInt64 selected : m_selection.selectedAll()) {
        if (!m_documentModel.findEntity(selected)) {
            m_selection.remove(selected);
        }
    }
    notifyDocumentChanged();
    return true;
}

DynamicArray<EditorEntity> EditorSession::snapshotEntitySubtrees(
    const DynamicArray<UInt64>& roots) const
{
    DynamicArray<UInt64> topMost;
    for (const UInt64 uuid : roots) {
        if (!m_documentModel.findEntity(uuid)) {
            continue;
        }
        bool covered = false;
        for (const UInt64 other : roots) {
            if (other != uuid && m_documentModel.isDescendantOf(uuid, other)) {
                covered = true;
                break;
            }
        }
        if (!covered) {
            topMost.push_back(uuid);
        }
    }
    if (topMost.empty()) {
        return {};
    }

    UnorderedSet<UInt64> subtree;
    DynamicArray<UInt64> stack = topMost;
    while (!stack.empty()) {
        const UInt64 uuid = stack.back();
        stack.pop_back();
        if (!subtree.insert(uuid).second) {
            continue;
        }
        for (const EditorEntity& entity : m_documentModel.entities()) {
            if (entity.parent == uuid) {
                stack.push_back(entity.uuid);
            }
        }
    }

    DynamicArray<EditorEntity> snapshot;
    for (const EditorEntity& entity : m_documentModel.entities()) {
        if (subtree.contains(entity.uuid)) {
            snapshot.push_back(entity);
        }
    }
    return snapshot;
}

DynamicArray<EditorEntity> EditorSession::remapEntityClones(
    const DynamicArray<EditorEntity>& snapshot, bool keepExternalParent) const
{
    UnorderedMap<UInt64, UInt64> uuidMap;
    uuidMap.reserve(snapshot.size());
    for (const EditorEntity& entity : snapshot) {
        UInt64 uuid = m_documentModel.generateEntityUuid();
        while (uuidMap.contains(uuid) || uuid == 0) {
            uuid = m_documentModel.generateEntityUuid();
        }
        uuidMap.emplace(entity.uuid, uuid);
    }

    DynamicArray<EditorEntity> clones;
    clones.reserve(snapshot.size());
    for (const EditorEntity& source : snapshot) {
        EditorEntity clone = source;
        clone.uuid = uuidMap.at(source.uuid);
        const auto parentIt = uuidMap.find(source.parent);
        clone.parent = parentIt != uuidMap.end()
            ? parentIt->second
            : (keepExternalParent ? source.parent : 0);
        for (EditorComponent& component : clone.nativeComponents) {
            if (component.typeName == "IDComponent") {
                component.value["id"] = clone.uuid;
            }
        }
        clones.push_back(std::move(clone));
    }
    return clones;
}

bool EditorSession::copyEntities(const DynamicArray<UInt64>& uuids)
{
    if (!canEditDocument() || uuids.empty()) {
        return false;
    }
    m_clipboard = snapshotEntitySubtrees(uuids);
    return !m_clipboard.empty();
}

bool EditorSession::cutEntities(const DynamicArray<UInt64>& uuids)
{
    return copyEntities(uuids) && deleteEntities(uuids);
}

bool EditorSession::pasteEntities()
{
    if (!canEditDocument() || m_clipboard.empty()) {
        return false;
    }
    DynamicArray<EditorEntity> clones = remapEntityClones(m_clipboard, false);
    DynamicArray<UInt64> inserted;
    inserted.reserve(clones.size());
    for (const EditorEntity& clone : clones) {
        inserted.push_back(clone.uuid);
    }
    if (!m_history.execute(create_scope<InsertEntitiesCommand>(std::move(clones)), m_documentModel)) {
        return false;
    }
    m_selection.selectMany(std::move(inserted));
    notifyDocumentChanged();
    return true;
}

bool EditorSession::duplicateEntities(const DynamicArray<UInt64>& uuids)
{
    if (!canEditDocument() || uuids.empty()) {
        return false;
    }
    DynamicArray<EditorEntity> clones = remapEntityClones(snapshotEntitySubtrees(uuids), true);
    if (clones.empty()) {
        return false;
    }
    DynamicArray<UInt64> inserted;
    inserted.reserve(clones.size());
    for (const EditorEntity& clone : clones) {
        inserted.push_back(clone.uuid);
    }
    if (!m_history.execute(create_scope<InsertEntitiesCommand>(std::move(clones)), m_documentModel)) {
        return false;
    }
    m_selection.selectMany(std::move(inserted));
    notifyDocumentChanged();
    return true;
}

bool EditorSession::renameEntity(UInt64 uuid, const String& name)
{
    if (!canEditDocument() || !m_documentModel.findEntity(uuid)) {
        return false;
    }
    const String effective = name.empty() ? String("GameObject") : name;
    const EditorEntity* current = m_documentModel.findEntity(uuid);
    if (current->name == effective) {
        return true;
    }
    if (!m_history.execute(create_scope<RenameEntityCommand>(uuid, name), m_documentModel)) {
        return false;
    }
    notifyDocumentChanged();
    return true;
}

bool EditorSession::reparentEntity(UInt64 uuid, UInt64 newParent)
{
    if (!canEditDocument() || !m_documentModel.findEntity(uuid)) {
        return false;
    }
    if (newParent != 0 && !m_documentModel.findEntity(newParent)) {
        return false;
    }
    auto command = create_scope<ReparentDocumentCommand>(uuid, newParent);
    if (!m_history.execute(std::move(command), m_documentModel)) {
        return false;
    }
    notifyDocumentChanged();
    return true;
}

bool EditorSession::addComponent(UInt64 uuid, const EditorComponent& component)
{
    if (!canEditDocument() || !m_documentModel.findEntity(uuid)) {
        return false;
    }
    if (!m_history.execute(create_scope<AddComponentCommand>(uuid, component), m_documentModel)) {
        return false;
    }
    notifyDocumentChanged();
    return true;
}

bool EditorSession::listNativeComponentTypes(DynamicArray<String>& out) const
{
    out.clear();
    return m_backend && m_backend->listNativeComponentTypes(out);
}

bool EditorSession::isNativeComponentAddable(const String& typeName) const
{
    return m_backend && m_backend->isNativeComponentAddable(typeName);
}

bool EditorSession::getNativeComponentDefault(const String& typeName, Json& out) const
{
    return m_backend && m_backend->getNativeComponentDefault(typeName, out);
}

bool EditorSession::listManagedComponentTypes(DynamicArray<String>& out) const
{
    out.clear();
    return m_backend && m_backend->listManagedComponentTypes(out);
}

bool EditorSession::getManagedComponentDefaults(const String& typeName, Json& out) const
{
    return m_backend && m_backend->getManagedComponentDefaults(typeName, out);
}

bool EditorSession::readRuntimeInspectorEntity(UInt64 uuid, EditorEntity& out) const
{
    return m_backend && m_backend->readRuntimeInspectorEntity(uuid, out);
}

bool EditorSession::addManagedComponent(UInt64 uuid, const String& typeName)
{
    const auto* entity = m_documentModel.findEntity(uuid);
    if (!canEditDocument() || !entity) return false;
    for (const auto& component : entity->managedComponents) {
        if (component.typeName == typeName) return false;
    }
    Json defaults;
    if (!getManagedComponentDefaults(typeName, defaults)) return false;
    Json script;
    if (m_backend) m_backend->getManagedComponentScript(typeName, script);
    if (!m_history.execute(create_scope<AddComponentCommand>(
            uuid, EditorComponent{typeName, defaults, script}, true), m_documentModel)) return false;
    notifyDocumentChanged();
    return true;
}

bool EditorSession::moveComponent(UInt64 uuid, Size_t nativeIndex, int delta)
{
    if (!canEditDocument() || delta == 0) {
        return false;
    }
    const EditorEntity* entity = m_documentModel.findEntity(uuid);
    if (!entity || nativeIndex >= entity->nativeComponents.size()) {
        return false;
    }
    const long target = static_cast<long>(nativeIndex) + delta;
    if (target < 0 || target >= static_cast<long>(entity->nativeComponents.size())) {
        return false;
    }
    if (!m_history.execute(
            create_scope<MoveComponentCommand>(uuid, nativeIndex, static_cast<Size_t>(target)),
            m_documentModel)) {
        return false;
    }
    notifyDocumentChanged();
    return true;
}

bool EditorSession::removeComponent(UInt64 uuid, Size_t nativeIndex)
{
    if (!canEditDocument()) {
        return false;
    }
    const EditorEntity* entity = m_documentModel.findEntity(uuid);
    if (!entity || nativeIndex >= entity->nativeComponents.size()) {
        return false;
    }
    if (!m_history.execute(create_scope<RemoveComponentCommand>(uuid, nativeIndex), m_documentModel)) return false;
    notifyDocumentChanged();
    return true;
}

bool EditorSession::updateComponent(UInt64 uuid, Size_t nativeIndex, const Json& value)
{
    if (!canEditDocument()) {
        return false;
    }
    const EditorEntity* entity = m_documentModel.findEntity(uuid);
    if (!entity || nativeIndex >= entity->nativeComponents.size()) {
        return false;
    }
    const UInt64 revisionBefore = m_documentModel.revision();
    const auto* command = m_history.execute(
        create_scope<UpdateComponentCommand>(uuid, nativeIndex, value), m_documentModel);
    if (!command) {
        return m_documentModel.revision() == revisionBefore;
    }
    notifyDocumentChanged();
    return true;
}

bool EditorSession::updateComponentOnEntities(const DynamicArray<UInt64>& uuids,
                                              const String& typeName,
                                              const Json& value,
                                              bool managed)
{
    if (!canEditDocument() || uuids.empty() || typeName.empty()) {
        return false;
    }
    auto composite = create_scope<CompositeCommand>();
    for (const UInt64 uuid : uuids) {
        const EditorEntity* entity = m_documentModel.findEntity(uuid);
        if (!entity) {
            continue;
        }
        const DynamicArray<EditorComponent>& components =
            managed ? entity->managedComponents : entity->nativeComponents;
        for (Size_t i = 0; i < components.size(); ++i) {
            if (components[i].typeName != typeName) {
                continue;
            }
            if (managed) {
                composite->addCommand(create_scope<UpdateManagedComponentCommand>(uuid, i, value));
            } else {
                composite->addCommand(create_scope<UpdateComponentCommand>(uuid, i, value));
            }
            break;
        }
    }
    if (composite->empty()) {
        return false;
    }
    const UInt64 revisionBefore = m_documentModel.revision();
    if (!m_history.execute(std::move(composite), m_documentModel)) {
        return m_documentModel.revision() == revisionBefore;
    }
    notifyDocumentChanged();
    return true;
}

bool EditorSession::updateComponentFieldOnEntities(const DynamicArray<UInt64>& uuids,
                                                   const String& typeName,
                                                   const String& fieldPath,
                                                   const Json& value,
                                                   bool managed)
{
    if (!canEditDocument() || uuids.empty() || typeName.empty() || fieldPath.empty()) {
        return false;
    }
    const Json* leaf = FindJsonPath(value, fieldPath);
    if (!leaf) {
        return false;
    }
    auto composite = create_scope<CompositeCommand>();
    for (const UInt64 uuid : uuids) {
        const EditorEntity* entity = m_documentModel.findEntity(uuid);
        if (!entity) {
            continue;
        }
        const DynamicArray<EditorComponent>& components =
            managed ? entity->managedComponents : entity->nativeComponents;
        for (Size_t i = 0; i < components.size(); ++i) {
            if (components[i].typeName != typeName) {
                continue;
            }
            Json merged = components[i].value;
            if (Json* target = ResolveJsonPath(merged, fieldPath)) {
                *target = *leaf;
                if (managed) {
                    composite->addCommand(create_scope<UpdateManagedComponentCommand>(uuid, i, merged));
                } else {
                    composite->addCommand(create_scope<UpdateComponentCommand>(uuid, i, merged));
                }
            }
            break;
        }
    }
    if (composite->empty()) {
        return false;
    }
    if (!m_history.execute(std::move(composite), m_documentModel)) {
        return true;
    }
    notifyDocumentChanged();
    return true;
}

bool EditorSession::removeManagedComponent(UInt64 uuid, Size_t index)
{
    if (!canEditDocument()) {
        return false;
    }
    const EditorEntity* entity = m_documentModel.findEntity(uuid);
    if (!entity || index >= entity->managedComponents.size()) {
        return false;
    }
    if (!m_history.execute(create_scope<RemoveManagedComponentCommand>(uuid, index), m_documentModel)) return false;
    notifyDocumentChanged();
    return true;
}

bool EditorSession::updateManagedComponent(UInt64 uuid, Size_t index,
                                            const Json& value)
{
    if (!canEditDocument()) {
        return false;
    }
    const EditorEntity* entity = m_documentModel.findEntity(uuid);
    if (!entity || index >= entity->managedComponents.size()) {
        return false;
    }
    const auto* command = m_history.execute(
        create_scope<UpdateManagedComponentCommand>(uuid, index, value), m_documentModel);
    if (!command) {
        return true;
    }
    notifyDocumentChanged();
    return true;
}

bool EditorSession::undo()
{
    if (!canEditDocument() || !m_history.undo(m_documentModel)) {
        return false;
    }
    notifyDocumentChanged();
    return true;
}

bool EditorSession::redo()
{
    if (!canEditDocument() || !m_history.redo(m_documentModel)) {
        return false;
    }
    notifyDocumentChanged();
    return true;
}

void EditorSession::notifyDocumentChanged()
{
    if (!m_backend) {
        return;
    }
    EditorDocument snapshot;
    snapshot.name = m_documentModel.name();
    snapshot.entities = m_documentModel.entities();
    m_backend->execute(DocumentChangedCommand{EditorDocumentSerializer::toJson(snapshot)});
}

void EditorSession::requestScriptReload()
{
    if (m_backend) {
        m_backend->requestScriptReload();
    } else {
        handleBackendEvent(BackendEventMessage{"script_reload_status", "unavailable"});
    }
}

void EditorSession::refreshManagedComponentSchema()
{
    if (!m_documentModel.hasDocument()) return;
    EditorDocument updated = m_documentModel.document();
    bool changed = false;
    for (auto& entity : updated.entities) {
        for (auto& component : entity.managedComponents) {
            if (m_backend) {
                String resolvedType;
                Json resolvedScript;
                if (m_backend->resolveManagedComponent(component.script, component.typeName,
                                                       resolvedType, resolvedScript)) {
                    if (!resolvedType.empty() && resolvedType != component.typeName) {
                        component.typeName = std::move(resolvedType);
                        changed = true;
                    }
                    if (resolvedScript.is_object() && resolvedScript != component.script) {
                        component.script = std::move(resolvedScript);
                        changed = true;
                    }
                }
            }
            Json defaults;
            if (!getManagedComponentDefaults(component.typeName, defaults)) continue;
            Json merged = MergeComponentSchema(defaults, component.value);
            changed = changed || merged != component.value;
            component.value = std::move(merged);
        }
    }
    if (changed) m_documentModel.replaceDocument(updated);
    else m_documentModel.notifyChanged();
    notifyDocumentChanged();
}

void EditorSession::handleBackendEvent(const BackendEventMessage& event)
{
    if (event.name == "script_reload_status") {
        m_scriptReloadState = event.payload;
        if (event.payload == "succeeded") refreshManagedComponentSchema();
        m_events.publish(ScriptReloadStatusEvent{m_scriptReloadState});
        return;
    }
    if (event.name == "script_build_diagnostics") {
        m_scriptDiagnostics = ParseScriptBuildDiagnostics(event.payload);
        m_events.publish(ScriptDiagnosticsEvent{m_scriptDiagnostics});
        return;
    }
    if (event.name == "transform_drag_begin") {
        m_history.beginMerge();
        m_transformDragging = true;
        return;
    }
    if (event.name == "transform_drag_end") {
        m_history.endMerge();
        m_transformDragging = false;
        notifyDocumentChanged();
        m_events.publish(DocumentChangedEvent{String(m_documentModel.path().string())});
        return;
    }
    if (event.name == "selection_changed" || event.name == "selection_toggle" || event.name == "selection_add") {
        const UInt64 uuid = event.payload.empty()
            ? 0
            : static_cast<UInt64>(std::strtoull(event.payload.c_str(), nullptr, 10));
        if (event.name != "selection_changed" && uuid != 0) {
            if (m_selection.target() != EditorSelection::Target::Entity) {
                m_selection.set(uuid);
            } else if (event.name == "selection_toggle") {
                m_selection.toggle(uuid);
            } else {
                m_selection.add(uuid);
            }
        } else if (event.name == "selection_changed") {
            m_selection.set(uuid);
        }
        return;
    }
    if (event.name == "transform_changed") {
        try {
            const Json payload = Json::parse(event.payload);
            if (payload.contains("entities") && payload["entities"].is_array()) {
                if (!canEditDocument()) return;
                auto composite = create_scope<CompositeCommand>();
                for (const auto& entry : payload["entities"]) {
                    const UInt64 uuid = entry.value("uuid", UInt64(0));
                    const EditorEntity* entity = m_documentModel.findEntity(uuid);
                    if (!entity) continue;
                    for (Size_t i = 0; i < entity->nativeComponents.size(); ++i) {
                        if (entity->nativeComponents[i].typeName == "TransformComponent") {
                            composite->addCommand(create_scope<UpdateComponentCommand>(uuid, i,
                                entry.value("value", Json::object())));
                            break;
                        }
                    }
                }
                if (!composite->empty()) m_history.execute(std::move(composite), m_documentModel);
            } else {
                applyTransformChange(
                    payload.value("uuid", UInt64(0)),
                    payload.value("value", Json::object()));
            }
            if (!m_transformDragging) {
                notifyDocumentChanged();
            }
        } catch (const Json::exception&) {
        }
        return;
    }
    if (event.name == "camera_mode_changed") {
        m_cameraMode = event.payload.empty() ? "3d" : event.payload;
        cameraModeChanged.fire(m_cameraMode);
        return;
    }
    if (event.name == "gizmo_mode_changed") {
        m_gizmoMode = event.payload.empty() ? String("none") : event.payload;
        gizmoModeChanged.fire(m_gizmoMode);
        return;
    }
    if (event.name == "gizmo_pivot_changed") {
        m_gizmoPivot = event.payload.empty() ? String("pivot") : event.payload;
        gizmoPivotChanged.fire(m_gizmoPivot);
        return;
    }
    if (event.name == "gizmo_space_changed") {
        m_gizmoSpace = event.payload.empty() ? String("world") : event.payload;
        gizmoSpaceChanged.fire(m_gizmoSpace);
        return;
    }
    if (event.name == "tilemap_edit_mode") {
        const bool active = event.payload == "1";
        tileEditModeChanged.fire(active);
        return;
    }
    if (event.name == "asset_database_changed") {
        assetDatabaseChanged.fire();
        return;
    }
    if (event.name == "play_state_changed") {
        onPlayStateChanged(event.payload);
        return;
    }
    if (event.name == "asset_references_missing") {
        Size_t count = 0;
        try {
            const Json payload = Json::parse(event.payload);
            count = payload.is_array() ? payload.size() : payload.get<Size_t>();
        } catch (const Json::exception&) {
            count = 0;
        }
        missingAssetReferencesDetected.fire(count);
        return;
    }
}

bool EditorSession::findMissingAssetReferences(DynamicArray<UInt64>& out) const
{
    out.clear();
    return m_backend && m_backend->findMissingAssetReferences(out);
}

bool EditorSession::stopPlay(bool keepPlayChanges)
{
    if (!m_backend) {
        return false;
    }
    if (m_playState == PlayState::Edit) {
        return true;
    }
    m_pendingStopKeep = keepPlayChanges;
    return execute(PlayActionCommand{PlayAction::Stop});
}

void EditorSession::onPlayStateChanged(const String& state)
{
    const PlayState previous = m_playState;
    PlayState next = PlayState::Edit;
    if (state == "playing") {
        next = PlayState::Playing;
    } else if (state == "paused") {
        next = PlayState::Paused;
    }
    m_playState = next;

    if (next == PlayState::Playing && previous == PlayState::Edit) {
        m_hasPlaySnapshot = m_documentModel.hasDocument();
        if (m_hasPlaySnapshot) {
            m_playSnapshot = m_documentModel.document();
            m_playSnapshotDirty = m_documentModel.isDirty();
        }
        m_playDocumentEdited = false;
    }

    if (next == PlayState::Edit && previous != PlayState::Edit && m_hasPlaySnapshot) {
        const bool keepPlayChanges = m_pendingStopKeep;
        m_hasPlaySnapshot = false;
        m_playDocumentEdited = false;
        if (keepPlayChanges) {
            notifyDocumentChanged();
        } else {
            m_documentModel.restoreDocument(m_playSnapshot, m_playSnapshotDirty);
            m_history.clear();
            notifyDocumentChanged();
        }
    }
    m_pendingStopKeep = false;
    playStateChanged.fire(m_playState);
}

bool EditorSession::isAssetRefreshPending() const
{
    return m_backend->assetRefreshPending();
}

void EditorSession::assetRefreshProgress(Size_t& done, Size_t& total) const
{
    m_backend->assetRefreshProgress(done, total);
}

void EditorSession::applyTransformChange(UInt64 uuid, const Json& value)
{
    if (!canEditDocument()) {
        return;
    }
    EditorEntity* entity = m_documentModel.findEntity(uuid);
    if (!entity) {
        return;
    }
    for (Size_t i = 0; i < entity->nativeComponents.size(); ++i) {
        if (entity->nativeComponents[i].typeName != "TransformComponent") {
            continue;
        }
        m_history.execute(create_scope<UpdateComponentCommand>(uuid, i, value), m_documentModel);
        return;
    }
}

} // namespace cakery
