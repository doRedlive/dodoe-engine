namespace GreenCake.Editor;

public static class SceneTools
{
    public static void ImportModel(string path) => NativeCalls.Native_SceneImportModel(path);
    public static void ImportPrefab(string path) => NativeCalls.Native_SceneImportPrefab(path);
    public static bool ExportPrefab(ulong root, string path) => NativeCalls.Native_SceneExportPrefab(root, path);
    public static string HierarchyJson() => NativeCalls.Native_SceneDumpHierarchy();
    public static void DestroyEntity(ulong id) => NativeCalls.Native_DestroyEntity(id);
    public static bool SaveActiveScene() => NativeCalls.Native_WorldSaveActiveScene();

    public static void SetTransform(ulong id, float x, float y, float z, float rx, float ry, float rz,
                                    float sx, float sy, float sz)
    {
        NativeCalls.TransformComponent_SetPosition(id, x, y, z);
        NativeCalls.TransformComponent_SetRotation(id, rx, ry, rz);
        NativeCalls.TransformComponent_SetScale(id, sx, sy, sz);
    }
}
