namespace GreenCake;

using System.Runtime.InteropServices;

[StructLayout(LayoutKind.Sequential)]
public struct InstancedMeshRendererInstance
{
    public Vector3f Position;
    public Vector3f Rotation;
    public Vector3f Scale;
    public Color ColorTint;

    public InstancedMeshRendererInstance(Vector3f position, Vector3f rotation, Vector3f scale, Color colorTint)
    {
        Position = position;
        Rotation = rotation;
        Scale = scale;
        ColorTint = colorTint;
    }
}
