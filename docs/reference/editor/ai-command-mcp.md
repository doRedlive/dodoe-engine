# AI 命令面与 MCP Server

[AI 任务与验收流程](../../ai.md) · [命令注册表](../../../engine/src/editor/core/commands/builtin_commands.cpp) · [命令解析](../../../engine/src/editor/core/console/CommandRegistry.cpp)

> **当前状态**　[McpServer.cpp](../../../engine/src/editor/core/console/McpServer.cpp) 中两个平台分支的 `McpServer::start` 都直接返回 `false`。`mcp.start` 的报错可能提到端口，当前实现更换端口也无法启动服务。请用 [工程文件与源码工作流](../../ai.md)。下面的配置、网络示例和会话展示接口设计，只有接入可用服务和桥接会话后才能按协议使用。

[EditorApplication](../../../engine/src/editor/app/EditorApplication.cpp) 会注册内置命令。命令处理、执行记录与对外连接是三个独立环节。可直接查 `CommandRegistry`、`builtin_commands.cpp` 和 [WorkflowViewModel](../../../engine/src/editor/presentation/workflow/WorkflowViewModel.cpp) 的调用路径。文中的行式命令表示注册表输入格式，不保证当前 UI 提供命令输入框。

```
AI Client (Claude / opencode / 任意 MCP 客户端)
    │ JSON-RPC 2.0 (Streamable HTTP, 127.0.0.1)
    ▼
McpServer (engine/src/editor/core/console/McpServer.cpp)
    │ 主线程命令队列(EditorSession::tick / drain)
    ▼
AICommandBridge(白名单/拒绝列表/事务会话)
    ▼
CommandRegistry(executeStructured + 参数校验)
    ▼
EditorSession / EditHistory(文档编辑与历史)
    │
    ▼
ExecutionRecorder(记录 → WorkflowPanel / workflow.graph)
```

## 1. 三层职责

| 层 | 文件 | 职责 |
|---|---|---|
| CommandRegistry | `core/console/CommandRegistry.*`、`core/commands/builtin_commands.cpp` | 注册命令、行式/结构化执行、参数校验、`toolSchema()` |
| ExecutionRecorder | `core/console/ExecutionRecorder.*` | 每次执行的 author/session/mutating/耗时记录,`toJSON`/`toGraphJSON` |
| AICommandBridge | `core/console/AICommandBridge.*` | AI 身份(author=ai)、allowlist/denylist、事务会话(checkpoint/revert) |
| McpServer | `core/console/McpServer.*`、`core/console/mcp/McpHttp.h`、`mcp/McpRpc.h` | 内置 MCP Server:Streamable HTTP + JSON-RPC 2.0,tools/resources/prompts |

协议层负责分发，命令处理器负责具体操作。一次调用可以产生执行记录，能否撤销取决于它操作的对象与编辑历史覆盖范围。

## 2. MCP Server

### 启动参数与配置约定

- Console 命令:`mcp.start [port]`(默认 7800,`0` 自动选口)、`mcp.stop`、`mcp.status`
- 编辑器配置 `editor.json`:

```json
{
  "mcp": {
    "autostart": true,
    "port": 7800
  }
}
```

- 命令行:`Cakery.exe --mcp-port 7800`(优先级高于配置文件)

以下示例假设另有可用的本地服务，地址为 `127.0.0.1`。

### 客户端配置示意（需可用服务）

opencode(`~/.config/opencode/opencode.json`):

```json
{
  "mcp": {
    "cakery": {
      "type": "remote",
      "url": "http://127.0.0.1:7800/mcp",
      "enabled": true
    }
  }
}
```

Claude Desktop(`claude_desktop_config.json`):

```json
{
  "mcpServers": {
    "cakery": {
      "type": "http",
      "url": "http://127.0.0.1:7800/mcp"
    }
  }
}
```

curl 手工调试:

```bash
# initialize(响应头会带 Mcp-Session-Id,后续请求需原样带回)
curl -i -X POST http://127.0.0.1:7800/mcp \
  -H 'Content-Type: application/json' \
  -d '{"jsonrpc":"2.0","id":1,"method":"initialize","params":{"protocolVersion":"2025-06-18"}}'

# 工具调用
curl -X POST http://127.0.0.1:7800/mcp \
  -H 'Content-Type: application/json' \
  -H 'Mcp-Session-Id: <上一步返回的 id>' \
  -d '{"jsonrpc":"2.0","id":2,"method":"tools/call","params":{"name":"query.entities","arguments":{}}}'
```

### 协议面

| 方法 | 说明 |
|---|---|
| `initialize` | 协议版本协商(2024-11-05 / 2025-03-26 / 2025-06-18),返回 `Mcp-Session-Id` |
| `tools/list` | `CommandRegistry::toolSchema()` 自动转换(`parameters` → `inputSchema`),无需为单个工具写适配 |
| `tools/call` | 入队 → 主线程执行 → 同步返回;`tools/call` 走 SSE 流,执行中可推送 `notifications/message`、`notifications/progress` |
| `resources/list` / `resources/read` | `cakery://scene/current`(场景 JSON)、`cakery://recorder/records`(执行记录)、`cakery://workflow-template/<name>` |
| `prompts/list` / `prompts/get` | `optimize_scene`、`summarize_workflow`、`inspect_entity` |
| `ping` / `notifications/*` | 空响应 / 202 |

工具执行错误以 `result.isError=true` + 文本 JSON 返回;协议错误(未知工具等)走 JSON-RPC error。

### 长任务与进度

`benchmark.run` 是 cooperative 异步命令:调用立即入队,主线程每 tick 泵 4 帧(编辑器不冻结),进度经 SSE 推送 `notifications/progress`(需要客户端在请求 `_meta.progressToken` 里提供 token),完成后同一连接返回 summary。300s 无完成则返回超时,且**未执行的超时调用会被取消,不会在之后悄悄生效**。

## 3. 安全模型

[AICommandBridge::isAllowed](../../../engine/src/editor/core/console/AICommandBridge.cpp) 先匹配拒绝列表，再看允许列表。名称可以精确匹配，也可以按点分隔的前缀匹配。允许列表为空时，未被拒绝的命令可通过这一层检查。使用前核对当前会话的实际限制，不能假定保存或脚本执行命令已被屏蔽。

命令注册表提供 `mcp.deny <prefix>` 和 `mcp.allow <prefix>` 调整拒绝列表。AI 只在已有授权范围内使用工具。执行记录中的 `author` 和 `session` 可用于核对操作来源。

## 4. AI 事务会话

前提是 `AICommandBridge::attach` 已关联有效的 EditorSession。当前仓库的默认启动流程未见这个调用。以下为行式调用的顺序示意，**每一步必须检查返回值**。如果 begin 返回 `No editor session attached` 或没有 session ID，立即停止，切勿继续创建实体。检查点有效时才可用测试文档演练，并在结束后按 UUID 核对结果。

```
query.entities
ai.begin_session goal=Probe
entity.create name=Probe
query.entities
ai.end_session false
query.entities
```

**行式命令用位置参数 `ai.end_session false`。** 行式解析把 `keep=false` 读成字符串，处理器只接受布尔型命名参数，否则可能采用默认值 true。MCP 结构化调用使用 `{"name":"ai.end_session","arguments":{"keep":false}}`，检查返回的 `kept` 和实际文档。

[AICommandBridge](../../../engine/src/editor/core/console/AICommandBridge.cpp) 在 begin 时创建文档快照。再次 begin 会先保留上一会话。回滚范围是编辑历史中的文档状态，不能据此撤回已保存文件、工具脚本副作用或玩家存档。`workflow.graph` 可查看执行记录，通过 `CommandRegistry::execute` 输入的行式命令按 user 记录。

## 5. 观测工具

| 命令 | 内容 |
|---|---|
| `query.entities` / `query.components` / `query.assets` | 场景/组件/资产查询 |
| `component.schema CameraComponent` | 按类型查询字段、范围、枚举、脚本绑定及可用的默认数据，见[组件开发指南](../../guides/field-schema.md) |
| `query.perf.frame_stats` | 帧遥测(CPU 线程耗时、draw call、`gpu_frame_ms` — RHI timer query) |
| `query.perf.passes` | render graph 拓扑 + 每 pass CPU 耗时(`cpu_ms`) |
| `query.logs` | 引擎日志(级别/数量过滤) |
| `query.history` | undo/redo 栈状态与标签 |
| `workflow.list` / `workflow.graph` / `workflow.capture` / `workflow.run` | 执行记录与模板回放(UUID 重绑定) |

`gpu_frame_ms` 由 `RenderSystem` 用 cutie-rhi 的 `createTimerQuery/beginTimerQuery/pollTimerQuery` 测量(GPU 帧耗时,毫秒);后端不支持 timer query 时保持 0。

## 6. 测试

`tests/unit/editor/test_console.cpp`(命令校验、执行记录、模板捕获/过滤)、`tests/unit/editor/test_mcp_protocol.cpp`(HTTP 解析、JSON-RPC 形状、协议协商、工具目录映射)。

## 7. 已知边界

- `component.set` 嵌套字段用点路径(`Transform.position.x`),不支持数组下标路径
- 视口截图需要 RHI readback API(尚无),未实现
- overdraw heat map、RenderDoc 集成属于渲染 Phase 4,未实现
- MCP Server 每请求一条连接(`Connection: close`),`tools/call` 除外(SSE)
