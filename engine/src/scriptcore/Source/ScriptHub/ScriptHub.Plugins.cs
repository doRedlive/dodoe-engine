namespace GreenCake;

using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Runtime.Loader;
using System.Text.Json;
using GreenCake.Plugins;

public static partial class ScriptHub
{
    private static IEnumerable<Assembly> AppAssemblies() =>
        AppDomain.CurrentDomain.GetAssemblies().Where(asm =>
            AssemblyLoadContext.GetLoadContext(asm) is not PluginLoadContext &&
            (AssemblyLoadContext.GetLoadContext(asm) is not ScriptAssemblyLoadContext alc || alc == AppAlc));

    private sealed class PluginLoadContext : AssemblyLoadContext
    {
        private readonly AssemblyDependencyResolver _resolver;
        private readonly string _directory;
        private readonly List<Assembly> _shared;

        internal string PluginId { get; }

        internal PluginLoadContext(string id, string file, List<Assembly> shared) : base(file, isCollectible: true)
        {
            PluginId = id;
            _resolver = new AssemblyDependencyResolver(file);
            _directory = Path.GetDirectoryName(file)!;
            _shared = shared;
        }

        internal Assembly Read(string file)
        {
            using var stream = File.OpenRead(file);
            return LoadFromStream(stream);
        }

        protected override Assembly? Load(AssemblyName name)
        {
            var shared = _shared.FirstOrDefault(a => AssemblyName.ReferenceMatchesDefinition(name, a.GetName()));
            if (shared != null) return shared;
            var file = _resolver.ResolveAssemblyToPath(name) ?? Path.Combine(_directory, name.Name + ".dll");
            return File.Exists(file) ? Read(file) : null;
        }

        protected override IntPtr LoadUnmanagedDll(string name)
        {
            var path = _resolver.ResolveUnmanagedDllToPath(name);
            return path == null ? IntPtr.Zero : LoadUnmanagedDllFromPath(path);
        }
    }

    private sealed class LoadedPlugin
    {
        private readonly PluginLoadContext _loader;
        private readonly List<Plugin> _instances = new();
        private bool _faulted;

        internal PluginContext Context { get; }
        internal Assembly Assembly { get; }

        internal LoadedPlugin(PluginLoadContext loader, PluginContext context, Assembly assembly)
        {
            _loader = loader;
            Context = context;
            Assembly = assembly;
        }

        internal bool Dispatch(RuntimeEvent kind, float dt)
        {
            if (kind == RuntimeEvent.Start) _faulted = false;
            if (_faulted && kind != RuntimeEvent.Stop) return false;

            for (int i = 0; i < _instances.Count; ++i)
            {
                int index = kind == RuntimeEvent.Stop ? _instances.Count - i - 1 : i;
                if (_instances[index] is not RuntimePlugin plugin) continue;
                try
                {
                    switch (kind)
                    {
                        case RuntimeEvent.Start: plugin.OnStart(); break;
                        case RuntimeEvent.Update: plugin.OnUpdate(dt); break;
                        case RuntimeEvent.FixedUpdate: plugin.OnFixedUpdate(dt); break;
                        case RuntimeEvent.Stop: plugin.OnStop(); break;
                    }
                }
                catch (Exception ex)
                {
                    _faulted = true;
                    Debug.LogError($"[{Context.Id}] {kind}: {ex.Message}");
                    if (kind != RuntimeEvent.Stop) return false;
                }
            }
            return true;
        }

        internal void Disable()
        {
            if (Context.IsEditorModule) RemovePluginEditors(Assembly);
            for (int i = _instances.Count - 1; i >= 0; --i)
            {
                try { _instances[i].OnDisable(); }
                catch (Exception ex) { Debug.LogError($"[{Context.Id}] OnDisable: {ex.Message}"); }
            }
            _instances.Clear();
            Context.Clear();
            _loader.Unload();
        }

        internal void Enable()
        {
            var types = Assembly.GetTypes().OrderBy(t => t.FullName, StringComparer.Ordinal).ToArray();
            foreach (var type in types)
            {
                if (!type.IsAbstract && typeof(Plugin).IsAssignableFrom(type))
                {
                    if (typeof(EditorPlugin).IsAssignableFrom(type) && !Context.IsEditorModule ||
                        typeof(RuntimePlugin).IsAssignableFrom(type) && Context.IsEditorModule)
                        throw new InvalidOperationException($"Wrong module type for {type.FullName}");
                    var instance = (Plugin)Activator.CreateInstance(type)!;
                    _instances.Add(instance);
                    instance.OnEnable(Context);
                }
                if (!Context.IsEditorModule) continue;
                foreach (var method in type.GetMethods(BindingFlags.Static | BindingFlags.Public |
                                                       BindingFlags.NonPublic | BindingFlags.DeclaredOnly))
                {
                    var attribute = method.GetCustomAttribute<ToolMenuItemAttribute>();
                    if (attribute == null) continue;
                    var parameters = method.GetParameters();
                    if (method.ContainsGenericParameters || parameters.Length > 1 ||
                        parameters.Length == 1 && parameters[0].ParameterType != typeof(string))
                        throw new InvalidOperationException($"Invalid tool method: {method.Name}");
                    Context.AddMenu(attribute.Path, () => method.Invoke(null,
                        parameters.Length == 0 ? null : new object[] { attribute.Path }));
                }
            }
            Context.Seal();
            if (Context.IsEditorModule) RegisterPluginEditors(types, _loader.PluginId);
            if (!Context.IsEditorModule && _instances.Count == 0)
                throw new InvalidOperationException("Runtime module requires a Plugin subclass.");
        }
    }

    private static readonly Dictionary<int, LoadedPlugin> Modules = new();
    private static int NextModule;

    private static unsafe int LoadPlugin(void** args, void** result)
    {
        if (args == null || args[0] == null || result == null) return 0;
        PluginLoadContext? loader = null;
        LoadedPlugin? module = null;
        int handle = ++NextModule;
        try
        {
            using var doc = JsonDocument.Parse(Marshal.PtrToStringUTF8((IntPtr)args[0])!);
            var data = doc.RootElement;
            var file = data.GetProperty("file").GetString()!;
            var context = new PluginContext(data.GetProperty("id").GetString()!,
                data.GetProperty("directory").GetString()!, data.GetProperty("project").GetString()!,
                data.GetProperty("editor").GetBoolean());
            var shared = new List<Assembly> { typeof(ScriptHub).Assembly };
            if (AppAlc != null) shared.AddRange(AppAlc.Assemblies);
            var dependencies = data.GetProperty("dependencies");
            foreach (var other in Modules.Values)
                if ((other.Context.Id == context.Id || dependencies.TryGetProperty(other.Context.Id, out _)) &&
                    (context.IsEditorModule || !other.Context.IsEditorModule))
                    shared.Add(other.Assembly);

            loader = new PluginLoadContext(context.Id, file, shared);
            module = new LoadedPlugin(loader, context, loader.Read(file));
            module.Enable();
            var json = JsonSerializer.Serialize(new { handle, tools = context.ToolPaths.ToArray() });
            Modules.Add(handle, module);

            *result = (void*)Marshal.StringToCoTaskMemUTF8(json);
        }
        catch (Exception ex)
        {
            Modules.Remove(handle);
            if (module != null) module.Disable();
            else loader?.Unload();
            var error = ex is ReflectionTypeLoadException load
                ? string.Join(", ", load.LoaderExceptions.Select(e => e?.Message)) : ex.GetBaseException().Message;
            *result = (void*)Marshal.StringToCoTaskMemUTF8(JsonSerializer.Serialize(new { error }));
        }
        return 1;
    }

    private static unsafe int UnloadPlugin(void** args)
    {
        if (args == null || !Modules.Remove((int)(nint)args[0], out var module)) return 0;

        module.Disable();
        return 1;
    }

    private enum RuntimeEvent { Start = 1, Update, FixedUpdate, Stop }

    private static unsafe int PluginEvent(void** args)
    {
        if (args == null || !Modules.TryGetValue((int)(nint)args[0], out var module)) return 0;
        var kind = *(RuntimeEvent*)args[1];
        float dt = *(float*)args[2];
        return module.Dispatch(kind, dt) ? 1 : 0;
    }
}
