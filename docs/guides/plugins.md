# Dodoe 插件开发

## 试用内置插件

在 Cakery 打开项目，选择 **Edit → Plugins…**。内置的 Tiled Importer 默认启用，可在列表下方查看包 ID、路径、依赖和错误，也可以在这里关闭或重新启用它。

Tiled Importer 在 **Tools → Tiled** 中把项目 `Maps/*.tmj` 转换为 `Prefabs/<地图名>.prefab`，转换只写出 Prefab 与 tileset 资源，不会把内容导入当前场景。源码见 [TiledImporter](../../engine/src/scriptcore/Plugins/TiledImporter/Source/TiledImporter.cs)。

- **Install folder…** 将带有 `plugin.json` 的本地包复制到项目的 `Plugins/<包目录>/`，同名目录不会被覆盖。
- **Project folder** 打开当前项目的 `Plugins` 目录。也可以手动放置插件包，再点 **Rescan**。
- 引擎包从可执行文件旁的 `engine/Plugins` 读取。项目包默认关闭，只有引擎包可用 `enabledByDefault` 声明初始状态。
- 项目开关保存在 `ProjectSettings/Plugins.json`。已保存的开关按 ID 生效，重新放入曾启用的同 ID 插件也会生效。插件与宿主在同一进程内执行，请只安装可信来源的包，打开外部项目时检查它的开关和代码。
- 先停止 Play 再调整插件。切换开关只影响目标插件。重新扫描会按清单和入口文件的修改时间识别变更，并重载受影响的依赖方。原生 DLL 会驻留到退出进程，更换文件前请关闭宿主。

## 最小 C# 编辑器包

在项目目录下准备以下文件。可参考 [TiledImporter 清单](../../engine/src/scriptcore/Plugins/TiledImporter/plugin.json) 和 [源码](../../engine/src/scriptcore/Plugins/TiledImporter/Source/TiledImporter.cs)。

```text
Plugins/Example/
├── plugin.json
└── Editor/
    └── Example.dll
```

```json
{
  "id": "org.example.tools",
  "name": "Example Tools",
  "version": "1.0.0",
  "apiVersion": 1,
  "description": "A menu action and a window",
  "modules": [
    { "type": "Editor", "language": "CSharp", "entry": "Editor/Example.dll" }
  ],
  "dependencies": {}
}
```

使用 .NET 10 类库，引用宿主的 GreenCake.dll。包内使用相对路径，私有依赖放在模块旁边。模块共享宿主的 GreenCake、项目脚本和已加载的直接依赖模块。

```csharp
using GreenCake;
using GreenCake.Editor;
using GreenCake.Plugins;

public sealed class ExampleTools : EditorPlugin
{
    public override void OnEnable(PluginContext context)
    {
        context.AddMenu("Example/Hello", () => Debug.Log(context.ProjectDirectory));
    }
}

[EditorWindow("Example")]
public sealed class ExampleWindow : EditorWindow
{
    public override void OnGUI(EditorGUI gui) => gui.Label("Hello, Dodoe!");
}
```

菜单也可以写成带 `[ToolMenuItem("Example/Hello")]` 的静态方法，接受零个参数或一个字符串路径。两种方式任选其一。菜单路径重复会使后加载的包回滚。Inspector 扩展沿用 `[CustomEditor(typeof(MyComponent))]` 和 `GreenCake.Editor.Editor`。窗口和 Inspector 使用无参构造函数，可以实现 `IDisposable` 释放资源。

## 运行时与依赖

把运行时逻辑放在独立的 `Runtime` 模块中，继承 [RuntimePlugin](../../engine/src/scriptcore/Source/Plugin/Plugin.cs)。编辑器会先加载 Runtime 再加载 Editor，游戏只加载 Runtime。模块入口类需要公开的无参构造函数。

| 时机 | 回调 |
|---|---|
| 模块启用 | `OnEnable(PluginContext)` |
| 开始运行 | `OnStart()` |
| 帧更新、固定步进 | `OnUpdate(float)`、`OnFixedUpdate(float)` |
| 停止运行 | `OnStop()` |
| 模块禁用 | `OnDisable()` |

宿主按依赖顺序启用，逆序关闭。菜单、窗口和 Inspector 注册由宿主回收。插件自己创建的线程、定时器和外部事件订阅需要在 `OnDisable` 中清理。运行时插件通过以上回调工作，当前没有向项目 ECS 注入组件类型的接口。

清单 ID 使用小写字母、数字、点、下划线或连字符。版本采用三段数字。依赖可写为 `{"org.example.base": ">=1.2.0"}`，也可指定精确版本或 `*`。先启用依赖，再启用依赖它的包。存在重复 ID、缺失依赖、版本冲突或依赖环时，打开管理器查看错误。修复后重新扫描即可重试。

## Windows 原生模块

在清单中指定 `"language": "Cpp"`，每个 DLL 用一次 `DODOE_EXPORT_PLUGIN` 导出入口。插件类使用公开的无参构造函数。原生 SDK 只需要 [plugin_sdk.h](../../engine/src/runtime/function/plugin/plugin_sdk.h) 和同目录的 [plugin_api.h](../../engine/src/runtime/function/plugin/plugin_api.h)。

### 编辑器工具

将模块类型设为 `Editor`，继承 `dodoe::sdk::EditorPlugin`。工具表和路径字符串需在插件启用期间保持有效。工具成员函数中可以直接读写当前实例的状态，返回值表示操作是否成功。

```cpp
#include "runtime/function/plugin/plugin_sdk.h"

class HelloPlugin final : public dodoe::sdk::EditorPlugin {
    bool hello() {
        log(projectDirectory());
        return true;
    }

    bool onEnable() override {
        static constexpr Tool kTools[] = {
            Bind<&HelloPlugin::hello>("Example/Native Hello")
        };
        registerTools<kTools>();
        return true;
    }
};

DODOE_EXPORT_PLUGIN(HelloPlugin)
```

### 运行时模块

将模块类型设为 `Runtime`，继承 `dodoe::sdk::RuntimePlugin`。每次开始运行时触发 `onStart`，停止时触发 `onStop`。需要时重写 `onFixedUpdate(float dt)` 处理固定步进。

```cpp
#include "runtime/function/plugin/plugin_sdk.h"

class TimerPlugin final : public dodoe::sdk::RuntimePlugin {
    float m_elapsed{0};

    void onStart() override { m_elapsed = 0; }
    void onUpdate(float dt) override { m_elapsed += dt; }
    void onStop() override { log("Timer stopped"); }
};

DODOE_EXPORT_PLUGIN(TimerPlugin)
```

两种插件都能重写 `onEnable`、`onDisable`，并访问 `id()`、`directory()`、`projectDirectory()`。启用返回失败或抛出异常时，SDK 仍会调用一次 `onDisable`，清理代码需要兼容只完成部分初始化的情况。

已有 C 插件可继续直接实现 `DodoePluginEnableV1`。所有字符串使用 UTF-8，回调中必须自行处理异常。
