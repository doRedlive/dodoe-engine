namespace GreenCake.Plugins;

using System;
using System.Collections.Generic;

public sealed class PluginContext
{
    private readonly Dictionary<string, Action> _tools = new(StringComparer.Ordinal);
    private bool _sealed;

    public string Id { get; }
    public string Directory { get; }
    public string ProjectDirectory { get; }
    public bool IsEditorModule { get; }
    internal IEnumerable<string> ToolPaths => _tools.Keys;

    internal PluginContext(string id, string directory, string project, bool editor)
    {
        Id = id;
        Directory = directory;
        ProjectDirectory = project;
        IsEditorModule = editor;
    }

    public void AddMenu(string path, Action action)
    {
        if (!IsEditorModule || _sealed)
            throw new InvalidOperationException("Register menus during editor OnEnable only.");
        ArgumentNullException.ThrowIfNull(action);
        if (string.IsNullOrWhiteSpace(path) || Array.Exists(path.Split('/'), string.IsNullOrWhiteSpace))
            throw new ArgumentException("Invalid menu path", nameof(path));
        if (!_tools.TryAdd(path, action))
            throw new InvalidOperationException($"Duplicate menu path: {path}");
    }

    internal void Seal() => _sealed = true;

    internal void Clear()
    {
        _sealed = true;
        _tools.Clear();
    }

    internal bool TryInvokeTool(string path)
    {
        if (!_tools.TryGetValue(path, out var action)) return false;
        action();
        return true;
    }
}

public abstract class Plugin
{
    public virtual void OnEnable(PluginContext context) { }
    public virtual void OnDisable() { }
}

public abstract class EditorPlugin : Plugin { }

public abstract class RuntimePlugin : Plugin
{
    public virtual void OnStart() { }
    public virtual void OnUpdate(float deltaTime) { }
    public virtual void OnFixedUpdate(float deltaTime) { }
    public virtual void OnStop() { }
}
