namespace GreenCake.TiledImporter;

using System;
using System.IO;
using System.Linq;
using GreenCake;
using GreenCake.Editor;
using GreenCake.Plugins;

public sealed class TiledImporter : EditorPlugin
{
    private static string? s_projectDirectory;

    public override void OnEnable(PluginContext context)
    {
        s_projectDirectory = context.ProjectDirectory;
        string assetDirectory = TiledPrefabConverter.ResolveAssetDirectory(ResolveProjectDirectory());
        if (string.IsNullOrEmpty(assetDirectory))
            return;

        string mapsDirectory = Path.Combine(assetDirectory, "Maps");
        if (!Directory.Exists(mapsDirectory))
            return;

        foreach (string mapPath in Directory.EnumerateFiles(mapsDirectory, "*.tmj", SearchOption.TopDirectoryOnly)
                     .OrderBy(path => path, StringComparer.Ordinal))
        {
            string relativePath = Path.GetRelativePath(assetDirectory, mapPath).Replace('\\', '/');
            string fileName = Path.GetFileName(mapPath);
            context.AddMenu($"Tiled/Convert {fileName} to Prefab", () => ConvertMapToPrefab(relativePath));
        }
    }

    public override void OnDisable()
    {
        s_projectDirectory = null;
    }

    public static bool ConvertMapToPrefab(string mapPath, string? prefabPath = null)
    {
        try
        {
            string assetDirectory = TiledPrefabConverter.ResolveAssetDirectory(ResolveProjectDirectory());
            TiledPrefabConverter.Convert(mapPath, prefabPath, assetDirectory);
            return true;
        }
        catch (Exception ex)
        {
            Debug.LogError($"[TiledImporter] Conversion failed: {ex.Message}");
            return false;
        }
    }

    private static string ResolveProjectDirectory()
    {
        if (!string.IsNullOrWhiteSpace(s_projectDirectory))
            return s_projectDirectory!;
        return EditorApplication.ProjectRoot;
    }
}
