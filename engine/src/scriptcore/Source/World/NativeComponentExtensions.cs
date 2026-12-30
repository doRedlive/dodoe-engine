namespace GreenCake;

using System;

public static class NativeComponentExtensions
{
    public static GameObject GetGameObject(this NativeComponent c)
    {
        if (c?.Entity == null) return null!;
        return SceneManager.ActiveScene?.FindByID(c.Entity.ID)!;
    }

    public static Vector2f? ScreenToWorld(this CameraComponent c, Vector2f point)
    {
        if (c?.Entity == null) return null;
        return NativeCalls.CameraComponent_ScreenToWorld(c.Entity.ID, point.x, point.y, out float x, out float y)
            ? new Vector2f(x, y)
            : null;
    }

    public static Vector2f? WorldToScreen(this CameraComponent c, Vector2f point)
    {
        if (c?.Entity == null) return null;
        return NativeCalls.CameraComponent_WorldToScreen(c.Entity.ID, point.x, point.y, out float x, out float y)
            ? new Vector2f(x, y)
            : null;
    }

    public static Vector4f GetViewportRect(this CameraComponent c)
    {
        if (c?.Entity == null) return new Vector4f(0f, 0f, 0f, 0f);
        NativeCalls.CameraComponent_GetViewportRect(c.Entity.ID, out float x, out float y, out float w, out float h);
        return new Vector4f(x, y, w, h);
    }

    public static float GetAspect(this CameraComponent c)
    {
        if (c?.Entity == null) return 16f / 9f;
        return NativeCalls.CameraComponent_GetAspect(c.Entity.ID);
    }

    public static Vector2f GetWorldSize(this CameraComponent c)
    {
        if (c?.Entity == null) return Vector2f.Zero;
        NativeCalls.CameraComponent_GetWorldSize(c.Entity.ID, out float w, out float h);
        return new Vector2f(w, h);
    }

    public static bool IsPointerInViewport(this CameraComponent c)
    {
        if (c?.Entity == null) return false;
        return NativeCalls.CameraComponent_IsPointerInViewport(c.Entity.ID);
    }

    public static bool GetIsSensor(this BoxCollider2DComponent c)
    {
        if (c?.Entity == null) return false;
        return NativeCalls.BoxCollider2DComponent_IsSensor_Get(c.Entity.ID);
    }

    public static void SetIsSensor(this BoxCollider2DComponent c, bool v)
    {
        if (c?.Entity == null) return;
        NativeCalls.BoxCollider2DComponent_IsSensor_Set(c.Entity.ID, v);
    }

    public static uint GetLayer(this BoxCollider2DComponent c)
    {
        if (c?.Entity == null) return 0u;
        return NativeCalls.BoxCollider2DComponent_Layer_Get(c.Entity.ID);
    }

    public static void SetLayer(this BoxCollider2DComponent c, uint v)
    {
        if (c?.Entity == null) return;
        NativeCalls.BoxCollider2DComponent_Layer_Set(c.Entity.ID, v);
    }

    public static uint GetMask(this BoxCollider2DComponent c)
    {
        if (c?.Entity == null) return 0u;
        return NativeCalls.BoxCollider2DComponent_Mask_Get(c.Entity.ID);
    }

    public static void SetMask(this BoxCollider2DComponent c, uint v)
    {
        if (c?.Entity == null) return;
        NativeCalls.BoxCollider2DComponent_Mask_Set(c.Entity.ID, v);
    }

    public static bool GetEnabled(this BoxCollider2DComponent c)
    {
        return c != null;
    }

    public static void SetEnabled(this BoxCollider2DComponent c, bool v)
    {
    }

    public static bool GetIsSensor(this CircleCollider2DComponent c)
    {
        if (c?.Entity == null) return false;
        return NativeCalls.CircleCollider2DComponent_IsSensor_Get(c.Entity.ID);
    }

    public static void SetIsSensor(this CircleCollider2DComponent c, bool v)
    {
        if (c?.Entity == null) return;
        NativeCalls.CircleCollider2DComponent_IsSensor_Set(c.Entity.ID, v);
    }

    public static uint GetLayer(this CircleCollider2DComponent c)
    {
        if (c?.Entity == null) return 0u;
        return NativeCalls.CircleCollider2DComponent_Layer_Get(c.Entity.ID);
    }

    public static void SetLayer(this CircleCollider2DComponent c, uint v)
    {
        if (c?.Entity == null) return;
        NativeCalls.CircleCollider2DComponent_Layer_Set(c.Entity.ID, v);
    }

    public static uint GetMask(this CircleCollider2DComponent c)
    {
        if (c?.Entity == null) return 0u;
        return NativeCalls.CircleCollider2DComponent_Mask_Get(c.Entity.ID);
    }

    public static void SetMask(this CircleCollider2DComponent c, uint v)
    {
        if (c?.Entity == null) return;
        NativeCalls.CircleCollider2DComponent_Mask_Set(c.Entity.ID, v);
    }

    public static bool GetEnabled(this CircleCollider2DComponent c)
    {
        return c != null;
    }

    public static void SetEnabled(this CircleCollider2DComponent c, bool v)
    {
    }

    public static RigidbodyType2D GetBodyType(this Rigidbody2DComponent c)
    {
        if (c?.Entity == null) return RigidbodyType2D.Static;
        return (RigidbodyType2D)NativeCalls.Rigidbody2DComponent_Type_Get(c.Entity.ID);
    }

    public static void SetBodyType(this Rigidbody2DComponent c, RigidbodyType2D v)
    {
        if (c?.Entity == null) return;
        NativeCalls.Rigidbody2DComponent_Type_Set(c.Entity.ID, (int)v);
    }

    public static Vector2f GetVelocity(this Rigidbody2DComponent c)
    {
        if (c?.Entity == null) return Vector2f.Zero;
        return NativeCalls.Rigidbody2DComponent_Velocity_Get(c.Entity.ID);
    }

    public static void SetVelocity(this Rigidbody2DComponent c, Vector2f v)
    {
        if (c?.Entity == null) return;
        NativeCalls.Rigidbody2DComponent_SetVelocity(c.Entity.ID, v.x, v.y);
    }

    public static void MovePosition(this Rigidbody2DComponent c, Vector2f pos)
    {
        if (c?.Entity == null) return;
        NativeCalls.Rigidbody2DComponent_MovePosition(c.Entity.ID, pos.x, pos.y);
    }

    public static void ApplyForce(this Rigidbody2DComponent c, Vector2f force)
    {
        if (c?.Entity == null) return;
        NativeCalls.Rigidbody2DComponent_ApplyForce(c.Entity.ID, force.x, force.y);
    }

    public static void ApplyImpulse(this Rigidbody2DComponent c, Vector2f impulse)
    {
        if (c?.Entity == null) return;
        NativeCalls.Rigidbody2DComponent_ApplyImpulse(c.Entity.ID, impulse.x, impulse.y);
    }

    public static bool GetVisible(this SpriteRendererComponent c)
    {
        return c != null;
    }

    public static void SetVisible(this SpriteRendererComponent c, bool v)
    {
    }

    public static void Play(this AnimatorComponent c, string stateName)
    {
        if (c?.Entity == null) return;
        NativeCalls.Native_Animator_Play(c.Entity.ID, stateName ?? "");
    }

    public static void Stop(this AnimatorComponent c)
    {
        if (c?.Entity == null) return;
        NativeCalls.Native_Animator_Stop(c.Entity.ID);
    }

    public static void Resume(this AnimatorComponent c)
    {
        if (c?.Entity == null) return;
        NativeCalls.Native_Animator_Resume(c.Entity.ID);
    }

    public static void CrossFade(this AnimatorComponent c, string stateName, float duration)
    {
        if (c?.Entity == null) return;
        NativeCalls.Native_Animator_CrossFade(c.Entity.ID, stateName ?? "", duration);
    }

    public static void SetFloat(this AnimatorComponent c, string name, float value)
    {
        if (c?.Entity == null) return;
        NativeCalls.Native_Animator_SetFloat(c.Entity.ID, name, value);
    }

    public static float GetFloat(this AnimatorComponent c, string name)
    {
        if (c?.Entity == null) return 0f;
        return NativeCalls.Native_Animator_GetFloat(c.Entity.ID, name);
    }

    public static void SetInt(this AnimatorComponent c, string name, int value)
    {
        c.SetFloat(name, value);
    }

    public static int GetInt(this AnimatorComponent c, string name)
    {
        return (int)c.GetFloat(name);
    }

    public static void SetBool(this AnimatorComponent c, string name, bool value)
    {
        c.SetFloat(name, value ? 1f : 0f);
    }

    public static bool GetBool(this AnimatorComponent c, string name)
    {
        return c.GetFloat(name) != 0f;
    }

    public static void SetTrigger(this AnimatorComponent c, string name)
    {
        c.SetFloat(name, 1f);
    }

    public static void ResetTrigger(this AnimatorComponent c, string name)
    {
        c.SetFloat(name, 0f);
    }

    public static void Play(this AudioSourceComponent c)
    {
        if (c?.Entity == null) return;
        NativeCalls.Native_AudioSource_Play(c.Entity.ID);
    }

    public static void Stop(this AudioSourceComponent c)
    {
        if (c?.Entity == null) return;
        NativeCalls.Native_AudioSource_Stop(c.Entity.ID);
    }

    public static void Pause(this AudioSourceComponent c)
    {
        if (c?.Entity == null) return;
        NativeCalls.Native_AudioSource_Pause(c.Entity.ID);
    }

    public static void UnPause(this AudioSourceComponent c)
    {
        if (c?.Entity == null) return;
        NativeCalls.Native_AudioSource_UnPause(c.Entity.ID);
    }

    public static bool GetIsPlaying(this AudioSourceComponent c)
    {
        if (c?.Entity == null) return false;
        return NativeCalls.Native_AudioSource_IsPlaying(c.Entity.ID);
    }

    public static int GetInstanceCount(this InstancedMeshRendererComponent c)
    {
        if (c?.Entity == null) return 0;
        return NativeCalls.InstancedMeshRendererComponent_InstanceCount_Get(c.Entity.ID);
    }

    public static InstancedMeshRendererInstance[] GetInstances(this InstancedMeshRendererComponent c)
    {
        if (c?.Entity == null) return Array.Empty<InstancedMeshRendererInstance>();
        var count = NativeCalls.InstancedMeshRendererComponent_InstanceCount_Get(c.Entity.ID);
        var instances = new InstancedMeshRendererInstance[count];
        for (int i = 0; i < count; ++i)
        {
            instances[i] = NativeCalls.InstancedMeshRendererComponent_Instance_Get(c.Entity.ID, i);
        }
        return instances;
    }

    public static void SetInstances(this InstancedMeshRendererComponent c, InstancedMeshRendererInstance[] instances)
    {
        if (c?.Entity == null) return;
        NativeCalls.InstancedMeshRendererComponent_SetInstances(c.Entity.ID, instances);
    }

    public static void ClearInstances(this InstancedMeshRendererComponent c)
    {
        if (c?.Entity == null) return;
        NativeCalls.InstancedMeshRendererComponent_ClearInstances(c.Entity.ID);
    }
}
