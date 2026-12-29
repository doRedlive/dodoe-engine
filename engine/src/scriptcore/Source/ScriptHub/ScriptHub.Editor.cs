namespace GreenCake;

using System;
using System.Collections.Generic;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Linq;
using System.Text.Json;
using GreenCake.Editor;

public static partial class ScriptHub
{
    private sealed class EditorWindowEntry
    {
        public string Id = string.Empty;
        public string Title = string.Empty;
        public Type? Type;
    }

    private static readonly object EditorRegistryLock = new();
    private static bool s_editorRegistryLoaded;
    private static readonly Dictionary<string, Type> s_inspectorEditors = new();
    private static readonly List<EditorWindowEntry> s_editorWindows = new();
    private static readonly Dictionary<Type, object> s_editorInstances = new();

    private static void ClearEditorRegistry()
    {
        lock (EditorRegistryLock)
        {
            s_editorRegistryLoaded = false;
            s_inspectorEditors.Clear();
            s_editorWindows.Clear();
        }
        DisposeEditorInstances(null);
    }

    private static void DisposeEditorInstances(Assembly? owner)
    {
        var retired = new List<IDisposable>();
        lock (EditorRegistryLock)
        {
            foreach (var type in s_editorInstances.Keys.ToArray())
            {
                if (owner != null && type.Assembly != owner) continue;
                if (s_editorInstances.Remove(type, out var instance) && instance is IDisposable disposable)
                    retired.Add(disposable);
            }
        }
        foreach (var disposable in retired)
        {
            try { disposable.Dispose(); }
            catch (Exception ex) { Debug.LogError($"Editor cleanup failed: {ex.Message}"); }
        }
    }

    private static void RemovePluginEditors(Assembly owner)
    {
        lock (EditorRegistryLock)
        {
            s_editorWindows.RemoveAll(window => window.Type?.Assembly == owner);
            foreach (var (key, type) in s_inspectorEditors.ToArray())
                if (type.Assembly == owner) s_inspectorEditors.Remove(key);
        }
        DisposeEditorInstances(owner);
    }

    private static void RegisterPluginEditors(Type[] types, string pluginId)
    {
        EnsureEditorRegistry();
        lock (EditorRegistryLock)
        {
            foreach (var type in types)
                RegisterEditorType(type, pluginId);
        }
    }

    private static void RegisterEditorType(Type type, string? pluginId)
    {
        if (type.IsAbstract) return;
        var custom = type.GetCustomAttribute<CustomEditorAttribute>();
        if (custom != null && typeof(global::GreenCake.Editor.Editor).IsAssignableFrom(type))
        {
            var target = custom.TargetType;
            var key = target.FullName ?? target.Name;
            if (!s_inspectorEditors.TryAdd(key, type) && pluginId != null)
                throw new InvalidOperationException($"Inspector already registered for {key}");
            s_inspectorEditors.TryAdd(target.Name, type);
            return;
        }

        var window = type.GetCustomAttribute<EditorWindowAttribute>();
        if (window == null || !typeof(EditorWindow).IsAssignableFrom(type)) return;
        var id = type.FullName ?? type.Name;
        if (pluginId != null) id = $"{pluginId}/{type.Assembly.GetName().Name}/{id}";
        if (s_editorWindows.Exists(entry => entry.Id == id))
            throw new InvalidOperationException($"Window already registered: {id}");
        s_editorWindows.Add(new EditorWindowEntry
        {
            Id = id,
            Title = string.IsNullOrEmpty(window.Title) ? type.Name : window.Title,
            Type = type
        });
    }

    private static void EnsureEditorRegistry()
    {
        lock (EditorRegistryLock)
        {
            if (s_editorRegistryLoaded) return;
            var assemblies = AppAlc?.Assemblies.ToList() ?? new List<Assembly>();
            assemblies.Add(typeof(ScriptHub).Assembly);
            foreach (var assembly in assemblies.Distinct())
            {
                IEnumerable<Type> types;
                try { types = EnumerateTypes(assembly); }
                catch (Exception) { continue; }
                foreach (var type in types)
                {
                    try { RegisterEditorType(type, null); }
                    catch (Exception ex) { Debug.LogError($"Editor {type.Name}: {ex.Message}"); }
                }
            }
            s_editorRegistryLoaded = true;
        }
    }

    private static object GetEditorInstance(Type type)
    {
        if (s_editorInstances.TryGetValue(type, out var existing))
            return existing;
        var instance = Activator.CreateInstance(type)!;
        s_editorInstances[type] = instance;
        return instance;
    }

    private static string? GetInspectorJson(string? typeName)
    {
        if (string.IsNullOrEmpty(typeName))
            return null;
        EnsureEditorRegistry();
        if (!s_inspectorEditors.TryGetValue(typeName, out var type))
            return null;
        try
        {
            var editor = (global::GreenCake.Editor.Editor)GetEditorInstance(type);
            var gui = new EditorGUI();
            editor.OnInspectorGUI(gui);
            return gui.ToJson();
        }
        catch (Exception ex)
        {
            Debug.LogError($"Custom editor for '{typeName}' failed: {ex.Message}");
            return null;
        }
    }

    private static string ListWindowsJson()
    {
        EnsureEditorRegistry();
        var windows = new List<Dictionary<string, object?>>();
        foreach (var window in s_editorWindows)
        {
            windows.Add(new Dictionary<string, object?>
            {
                ["id"] = window.Id,
                ["title"] = window.Title,
            });
        }
        return JsonSerializer.Serialize(new Dictionary<string, object?> { ["windows"] = windows });
    }

    private static string? GetWindowJson(string? id)
    {
        if (string.IsNullOrEmpty(id))
            return null;
        EnsureEditorRegistry();
        foreach (var window in s_editorWindows)
        {
            if (window.Id != id || window.Type == null)
                continue;
            try
            {
                var instance = (EditorWindow)GetEditorInstance(window.Type);
                var gui = new EditorGUI();
                instance.OnGUI(gui);
                return gui.ToJson();
            }
            catch (Exception ex)
            {
                Debug.LogError($"Editor window '{id}' failed: {ex.Message}");
                return null;
            }
        }
        return null;
    }

    private static void DispatchEditorEvent(string? owner, string? ownerId, string? controlId,
                                            string? eventName, string? valueJson)
    {
        EnsureEditorRegistry();
        var editorEvent = new EditorEvent(owner ?? string.Empty, ownerId ?? string.Empty,
            controlId ?? string.Empty, eventName ?? string.Empty, valueJson ?? string.Empty);
        try
        {
            if (owner == "inspector")
            {
                if (ownerId != null && s_inspectorEditors.TryGetValue(ownerId, out var type))
                    ((global::GreenCake.Editor.Editor)GetEditorInstance(type)).OnEvent(editorEvent);
            }
            else if (owner == "window")
            {
                foreach (var window in s_editorWindows)
                {
                    if (window.Id == ownerId && window.Type != null)
                    {
                        ((EditorWindow)GetEditorInstance(window.Type)).OnEvent(editorEvent);
                        break;
                    }
                }
            }
        }
        catch (Exception ex)
        {
            Debug.LogError($"Editor event '{eventName}' failed: {ex.Message}");
        }
    }

    private static unsafe int EditorGetInspectorUI(void** args, void** result)
    {
        if (result == null)
            return 0;
        var typeName = args != null && args[0] != null
            ? Marshal.PtrToStringUTF8((IntPtr)args[0])
            : null;
        var json = GetInspectorJson(typeName);
        if (json == null)
            return 0;
        *result = (void*)Marshal.StringToCoTaskMemUTF8(json);
        return 1;
    }

    private static unsafe int EditorListWindows(void** args, void** result)
    {
        if (result == null)
            return 0;
        var json = ListWindowsJson();
        *result = (void*)Marshal.StringToCoTaskMemUTF8(json);
        return 1;
    }

    private static unsafe int EditorGetWindowUI(void** args, void** result)
    {
        if (result == null)
            return 0;
        var id = args != null && args[0] != null
            ? Marshal.PtrToStringUTF8((IntPtr)args[0])
            : null;
        var json = GetWindowJson(id);
        if (json == null)
            return 0;
        *result = (void*)Marshal.StringToCoTaskMemUTF8(json);
        return 1;
    }

    private static unsafe int EditorDispatchEvent(void** args, void** result)
    {
        string? owner = args != null && args[0] != null ? Marshal.PtrToStringUTF8((IntPtr)args[0]) : null;
        string? ownerId = args != null && args[1] != null ? Marshal.PtrToStringUTF8((IntPtr)args[1]) : null;
        string? controlId = args != null && args[2] != null ? Marshal.PtrToStringUTF8((IntPtr)args[2]) : null;
        string? eventName = args != null && args[3] != null ? Marshal.PtrToStringUTF8((IntPtr)args[3]) : null;
        string? valueJson = args != null && args[4] != null ? Marshal.PtrToStringUTF8((IntPtr)args[4]) : null;
        DispatchEditorEvent(owner, ownerId, controlId, eventName, valueJson);
        return 1;
    }
}
