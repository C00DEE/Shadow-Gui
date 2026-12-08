# ✨ Shadow Gui

基于 **C++23** 开发，适用于 **多种图形后端** 的 **IMGUI**

## 效果展示
<details open>
<summary>❄️DX9 图形后端</summary>
<img width="1920" height="1080" alt="image" src="https://github.com/user-attachments/assets/c23ce0f0-25b0-47ff-9297-256d6fc1a5aa" />
</details>

<details open>
<summary>❄️DX11 图形后端</summary>
<img width="1920" height="1080" alt="image" src="https://github.com/user-attachments/assets/0163376a-41c0-4c97-8880-b154124710bd" />
</details>

<details open>
<summary>❄️DX12 图形后端</summary>
<img width="1920" height="1080" alt="image" src="https://github.com/user-attachments/assets/bb4c4634-6e3b-4ad2-8c48-93fbde2b12ba" />
</details>

<details open>
<summary>❄️UCanvas 图形后端</summary>
<img width="1920" height="1080" alt="image" src="https://github.com/user-attachments/assets/fda09ffa-b4c0-4bff-a8fc-045b6e14d2e5" />
</details>

---

## Credits

* [ocornut/imgui](https://github.com/ocornut/imgui)
* [Encryqed/Dumper-7](https://github.com/Encryqed/Dumper-7)
* [nothings/stb](https://github.com/nothings/stb)
* [Google AI Studio](https://aistudio.google.com/)
* [仓耳字体](https://tsanger.cn/)

---

## 使用方法

Shadow GUI 采用 **平台后端 + 图形后端** 分离架构：

### 平台后端
* **Win32 平台后端 (`Platform_Win32.h`)**：负责 Win32 输入事件转发、剪贴板、`DisplaySize` / `DeltaTime` 更新以及鼠标光标可见性与样式管理。
* **Win32 光标 Hook 扩展 (`Platform_Win32_MinHook.h`，可选)**：面向 DLL 注入场景，搭配 `MinHook` 拦截游戏对 `SetCursor` / `ShowCursor` / `ClipCursor` / `SetCursorPos` 的调用，防止菜单打开时出现光标闪烁、样式混乱等问题，并在菜单关闭时恢复光标状态。

### 图形后端
* **UE 原生工程后端 (`Backend_Native.h`)**：直接编译打包进虚幻引擎项目，适用于游戏开发。集成方法请参考 [ZClientViewport.cpp](https://github.com/zetsr/Shadow-Gui/blob/main/Shadow-Gui/ZClientViewport.cpp)、[ZClientViewport.h](https://github.com/zetsr/Shadow-Gui/blob/main/Shadow-Gui/ZClientViewport.h)
* **Dumper-7 后端 (`Backend_Dumper7.h`)**：搭配 `Dumper-7` 生成的 `CppSDK` 使用，适用于 DLL 注入、Mod 开发等场景。集成方法请参考 [dllmain_Dumper7.cpp](https://github.com/zetsr/Shadow-Gui/blob/main/Shadow-Gui/dllmain_Dumper7.cpp)
* **DX9 后端 (`Backend_DX9.h`)**：适用于使用该图形 API 的项目，集成方法请参考 [dllmain_DX9.cpp](https://github.com/zetsr/Shadow-Gui/blob/main/Shadow-Gui/dllmain_DX9.cpp)
* **DX11 后端 (`Backend_DX11.h`)**：适用于使用该图形 API 的项目，集成方法请参考 [dllmain_DX11.cpp](https://github.com/zetsr/Shadow-Gui/blob/main/Shadow-Gui/dllmain_DX11.cpp)
* **DX12 后端 (`Backend_DX12.h`)**：适用于使用该图形 API 的项目，集成方法请参考 [dllmain_DX12.cpp](https://github.com/zetsr/Shadow-Gui/blob/main/Shadow-Gui/dllmain_DX12.cpp)
* **Vulkan 后端 (`Backend_Vulkan.h`)**：适用于使用该图形 API 的项目，集成方法请参考 [dllmain_Vulkan.cpp](https://github.com/zetsr/Shadow-Gui/blob/main/Shadow-Gui/dllmain_Vulkan.cpp)

---

## 快速开始

### 包含文件
* `#include "src/Shadow.h"`
* `#include "src/Platform_Win32.h"` // 平台后端（必须引入，或通过 Shadow::Add*Event 手动接入自定义平台）
* `#include "src/Platform_Win32_MinHook.h"` // 可选：DLL 注入时用于接管游戏鼠标光标状态
* `#include "src/Backend_<后端名称>.h"` // 替换为需要使用的图形后端
* `#include "src/Shadow_Nav.h"` // 如果需要 Nav UI
* `#include "src/Shadow_Demo.h"` // 如果需要 Demo Menu

> [!NOTE]
> 在 **UE Native** 工程中，`Backend_Native.h` 必须在 `Platform_Win32.h` 之前包含（`Backend_Native.h` 会定义 `SHADOW_USE_UE_NATIVE`，使 `Platform_Win32.h` 自动包裹 UE 的 `AllowWindowsPlatformTypes.h` / `HideWindowsPlatformTypes.h`）。  
> 在 **Vulkan** 动态加载（未链接 `vulkan-1.lib`）场景中，必须在 `#include <vulkan/vulkan.h>` 前定义 `#define VK_NO_PROTOTYPES`，并向 `Shadow::Vulkan_Init` 传入自定义 `customLoader`。

### 初始化与卸载
首次初始化时分别初始化平台后端与图形后端：
```cpp
// 1. （可选）DLL 注入在 MH_Initialize() 之后安装光标 Hook
Shadow::Win32_InstallCursorHooks();

// 2. 初始化平台后端
Shadow::Win32_Init(hWnd);
// UE Native 环境下使用 void* 窗口句柄：
// Shadow::Win32_InitWithHandle(WindowHandle);

// 3. 初始化对应的图形后端
// Shadow::DX9_Init(pDevice);
// Shadow::DX11_Init(pDevice, pContext);
// Shadow::DX12_Init(pDevice, pCommandQueue, numFramesInFlight, rtvFormat);
// Shadow::Vulkan_Init(instance, physicalDevice, device, queue, queueFamily, renderPass, numFramesInFlight, swapchainFormat, &CustomLoader, device);
// （Dumper-7 与 Native 无需额外 Init）
```

卸载清理时按逆序释放：
```cpp
Shadow::Win32_UninstallCursorHooks(); // 若启用了 MinHook 光标接管
Shadow::<图形后端>_Shutdown();         // DX9 / DX11 / DX12 / Vulkan
Shadow::Win32_Shutdown();
```

### 每帧调用顺序
在各个引擎对应的渲染事件（比如 PostRender、Present、QueuePresentKHR）中调用：
```cpp
// 菜单关闭时关闭光标接管，避免影响游戏原生光标；菜单打开时自动接管样式与可见性
if (bShowMenu || currentAlpha > MIN_VISIBLE_ALPHA) {
    Shadow::GetIO().ConfigFlags &= ~Shadow::ShadowConfigFlags_NoMouseCursorChange;
}
else {
    Shadow::GetIO().ConfigFlags |= Shadow::ShadowConfigFlags_NoMouseCursorChange;
}

Shadow::Win32_NewFrame();
Shadow::<图形后端>_NewFrame(...);
Shadow::NewFrame();
Shadow::UpdateAllHotkeyStates();

// 在这里绘制所有内容

Shadow::Render();
Shadow::<图形后端>_RenderDrawData(Shadow::GetDrawData(), ...);
```

---

## 绑定热键

> [!WARNING]
> `Shadow::HotKey`、`Shadow::RegisterHotkey`、`Shadow::IsHotkeyRegistered`、`Shadow::GetKeyName` 以及 `Shadow_Nav` 现已完全脱离 Win32 虚拟键码（`VK_*`），改用平台无关的 **`Shadow::ShadowKey_*`** 枚举（例如 `Shadow::ShadowKey_A`、`Shadow::ShadowKey_F1`、`Shadow::ShadowKey_Space`）。此前传入的 `0x41`、`VK_F1` 等数值**不再对应原按键**，必须替换为 `Shadow::ShadowKey_*`。

<details>
<summary>Show code</summary>

```cpp
// 例如：g_Config::kTestKey 初始值应使用 Shadow::ShadowKey_*（如 Shadow::ShadowKey_F2），而非 VK_F2
// 初始化 Shadow GUI 的时候需要先 RegisterHotkey，否则在上下文执行到 Shadow::HotKey 之前无法使用对应热键
Shadow::RegisterHotkey(&g_Config::kTestKey, &g_Config::eTestKey, &g_Config::bTestKey);

// 与 RegisterHotkey 保持一致，正常声明即可
Shadow::HotKey("TestKey", &g_Config::kTestKey, &g_Config::bTestKey, &g_Config::eTestKey);
```
</details>

---

## 输入处理

<details>
<summary>Show code</summary>

```cpp
LRESULT APIENTRY WndProcHook(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    // 始终处理全局热键（菜单打开或关闭都需要）
    Shadow::Win32_ProcessGlobalHotkeys(hwnd, uMsg, wParam, lParam);

    // 菜单切换键处理（如果正在分配热键，则不切换菜单）
    if (uMsg == WM_KEYDOWN && wParam == keyMenu && !Shadow::g_Ctx.AssigningHotkey) {
        bool isFirstPress = ((HIWORD(lParam) & KF_REPEAT) == 0);
        if (isFirstPress) {
            bShowMenu = !bShowMenu;
        }
    }

    if (bShowMenu || currentAlpha > MIN_VISIBLE_ALPHA) {
        // 光标样式与可见性控制
        if (uMsg == WM_SETCURSOR) {
            if (Shadow::Win32_Input(hwnd, uMsg, wParam, lParam)) {
                return TRUE;
            }
            Shadow::ScopedWin32CursorBypass cursorBypass;
            return CallWindowProc(oWndProc, hwnd, uMsg, wParam, lParam);
        }

        // 窗口线程状态唤醒、焦点及输入法语言变更消息
        if (uMsg == WM_NULL || uMsg == WM_SETFOCUS || uMsg == WM_KILLFOCUS || uMsg == WM_INPUTLANGCHANGE) {
            Shadow::Win32_Input(hwnd, uMsg, wParam, lParam);
            return CallWindowProc(oWndProc, hwnd, uMsg, wParam, lParam);
        }

        // IME 输入法消息：输入框聚焦时交由系统默认过程处理，避免被游戏原窗口过程吞掉
        if (Shadow::IsImeMessage(uMsg)) {
            Shadow::Win32_Input(hwnd, uMsg, wParam, lParam);
            if (Shadow::g_Ctx.ActiveInputId != 0) {
                return Shadow::Win32_DefWindowProc(hwnd, uMsg, wParam, lParam);
            }
            return CallWindowProc(oWndProc, hwnd, uMsg, wParam, lParam);
        }

        // 键盘虚拟键消息处理
        if (uMsg == WM_KEYDOWN || uMsg == WM_KEYUP || uMsg == WM_SYSKEYDOWN || uMsg == WM_SYSKEYUP) {
            const int vk = static_cast<int>(wParam);

            // 始终放行 ALT+F4 系统关闭快捷键
            if ((uMsg == WM_SYSKEYDOWN || uMsg == WM_SYSKEYUP) && vk == VK_F4 && (HIWORD(lParam) & KF_ALTDOWN) != 0) {
                return CallWindowProc(oWndProc, hwnd, uMsg, wParam, lParam);
            }

            // 如果是切换键本身，放行给游戏（防止菜单无法关闭）
            if (vk == keyMenu) {
                return CallWindowProc(oWndProc, hwnd, uMsg, wParam, lParam);
            }

            // 如果是已注册的全局热键，放行给游戏（热键状态已在 ProcessGlobalHotkeys 中更新）
            if (Shadow::g_Ctx.ActiveInputId == 0 && Shadow::Win32_IsHotkeyRegistered(wParam, lParam)) {
                return CallWindowProc(oWndProc, hwnd, uMsg, wParam, lParam);
            }

            // 先让框架处理按键（更新 KeyPressed, KeyStates 等）
            Shadow::Win32_Input(hwnd, uMsg, wParam, lParam);

            // 如果是允许放行的按键，再转发给游戏（输入框聚焦时拦截，防止打字或选词误触游戏）
            if (Shadow::g_Ctx.ActiveInputId == 0 && Shadow::IsKeyAllowed(vk)) {
                // 注意：这里不能再次调用 Shadow::Win32_Input，因为上面已经调用过了
                return CallWindowProc(oWndProc, hwnd, uMsg, wParam, lParam);
            }

            // 非允许按键，被菜单吃掉
            return 0;
        }

        // 字符输入消息（WM_CHAR 的 wParam 为字符码而非 VK 虚拟键码，需单独处理）
        if (uMsg == WM_CHAR || uMsg == WM_UNICHAR) {
            return Shadow::Win32_Input(hwnd, uMsg, wParam, lParam);
        }

        // 仅拦截真正属于鼠标的消息，非鼠标系统消息（WM_PAINT/WM_CLOSE/WM_SYSCOMMAND/WM_ACTIVATE 等）必须放行
        if (Shadow::IsMouseMessage(uMsg)) {
            Shadow::Win32_Input(hwnd, uMsg, wParam, lParam);

            // 如果是鼠标消息，且不在白名单里，直接阻塞
            if (!Shadow::IsMouseMsgAllowed(uMsg)) {
                if (uMsg == WM_INPUT) {
                    return DefWindowProc(hwnd, uMsg, wParam, lParam);
                }
                return 0;
            }

            // 鼠标消息在白名单里，也需要先处理，再放行
            return CallWindowProc(oWndProc, hwnd, uMsg, wParam, lParam);
        }

        return CallWindowProc(oWndProc, hwnd, uMsg, wParam, lParam);
    }

    // 菜单关闭时，也要处理输入以更新全局鼠标状态
    Shadow::Win32_Input(hwnd, uMsg, wParam, lParam);
    return CallWindowProc(oWndProc, hwnd, uMsg, wParam, lParam);
}
```

</details>

---

### 注意事项

> [!IMPORTANT]
> 与 Dear ImGui 不同，Shadow GUI 的所有压栈操作都必须在作用域之外出栈。

示例：
<details>
<summary>Show code</summary>

```cpp
// 正确
if (Shadow::TreeNode("TEST_TreeNode")) {
    Shadow::Text("Yes");
}
Shadow::TreePop(); // 正确

// 错误
if (Shadow::TreeNode("TEST_TreeNode")) {
    Shadow::Text("No");
    Shadow::TreePop(); // 错误
}
// Missing TreePop();
```

</details>

---

> [!IMPORTANT]
已过时：仅限 `UCanvas 后端` 且即将发生改变
~~> LoadTextureFromBuffer、LoadTextureFromFile、LoadFontFromBuffer、LoadFontFromFile 必须每帧调用~~

示例：
<details>
<summary>Show code</summary>

```cpp
void DrawLogoFromBuffer()
    {
        // 不要对 LoadTextureFromBuffer / LoadTextureFromFile 返回的指针进行跨帧保存。因为引擎GC会导致旧的指针得到一个损坏的UObject从而导致崩溃。
        // 每帧调用函数更新该指针即可，库内部会自动管理UObject的生命周期。
        Shadow::ShadowTexture Texture = Shadow::LoadTextureFromBuffer(Example_Texture::Logo, sizeof(Example_Texture::Logo));

        if (Texture)
        {
            Shadow::GetBackgroundDrawList()->AddTexture({ 100.f, 100.f }, { 480.f, 173.f }, { 1.f, 1.f, 1.f, 1.f }, Texture);
        }
    }

    void DrawLogoFromFile()
    {
        Shadow::ShadowTexture Texture = Shadow::LoadTextureFromFile(L"C:\\Example_Texture.png");

        if (Texture)
        {
            Shadow::GetBackgroundDrawList()->AddTexture({ 100.f, 100.f }, { 480.f, 173.f }, { 1.f, 1.f, 1.f, 1.f }, Texture);
        }
    }

    void DrawCustomText()
    {
        // 内存
        Shadow::ShadowFont Icon = Shadow::LoadFontFromBuffer(Example_Font::Icon, sizeof(Example_Font::Icon));

        // 文件
        Shadow::ShadowFont msyh = Shadow::LoadFontFromFile(L"C:\\Windows\\Fonts\\msyh.ttc");
		Shadow::ShadowFont tahoma_bold = Shadow::LoadFontFromFile(L"C:\\Windows\\Fonts\\tahomabd.ttf");
		Shadow::ShadowFont verdana_bold = Shadow::LoadFontFromFile(L"C:\\Windows\\Fonts\\verdanab.ttf");
    }
```

</details>

---

### 示例

#### 画一个性能统计窗口

<details>
<summary>Show code</summary>

```cpp
if (Shadow::Begin("stat", Shadow::ShadowWindowFlags_NoScrollbar)) {
    Shadow::Text(std::format("fps: {:.0f}", 1.f / dt));
    Shadow::Text(std::format("Delta Time: {:.3f} ms", dt));
    Shadow::Text(std::format("Frame Time: {:.1f} ms", dt * 1000.0f));
}
Shadow::End();
```

</details>

<img width="406" height="231" alt="image" src="https://github.com/user-attachments/assets/84019cc9-e48f-41af-b876-db996180e4ec" />

---

#### 画一个简单的窗口

<details>
<summary>Show code</summary>

```cpp
if (Shadow::Begin(U8("测试菜单 / Demo Menu##main_window"), Shadow::ShadowWindowFlags_TextAlignCenter)) {

    if (Shadow::BeginTabBar("MainTabs##tabs", Shadow::ShadowTabBarFlags_NoScrollbar)) {

        if (Shadow::BeginTabItem(U8("设置 / Settings##tab0"))) {

            Shadow::Switch(U8("测试开关 / Test Switch"), &bTest); 
            Shadow::SameLine(); 
            Shadow::ColorPicker(U8("测试开关 / Test Switch"), 
                &cTest.r, &cTest.g, &cTest.b, &cTest.a, 
                Shadow::ShadowColorPickerFlags_NoText | Shadow::ShadowColorPickerFlags_NoRightAlign
            );

        }
        Shadow::EndTabItem();

    }
    Shadow::EndTabBar();
}
Shadow::End();
```

</details>

<img width="576" height="433" alt="1" src="https://github.com/user-attachments/assets/29bbf19e-d53d-41b3-8b64-985293be887c" />

---

#### 画一个列表窗口

<details>
<summary>Show code</summary>

```cpp
if (Shadow::Begin(U8("测试菜单 / Demo Menu##main_window"), Shadow::ShadowWindowFlags_TextAlignCenter)) {

    if (Shadow::BeginTabBar("MainTabs##tabs", Shadow::ShadowTabBarFlags_NoScrollbar)) {

        if (Shadow::BeginTabItem(U8("设置 / Settings##tab0"))) {
            static std::string input_buffer = U8("");      
            static std::vector<std::string> item_list = { 
                U8("默认项目 1"),
                U8("默认项目 2")
            };
            static int selected_index = -1;
            static std::string input_str = U8("输入要新建的项目名称...");

            Shadow::InputTextWithHint(U8("##ItemInput"), input_str, input_buffer, Shadow::ShadowInputTextFlags_NoName, { Shadow::MeasureTextSize(input_str).x + Shadow::g_Ctx.Style.WindowPadding.x });

            if (Shadow::Button(U8("创建"))) {
                if (!input_buffer.empty()) {
                    item_list.push_back(input_buffer); 
                    input_buffer.clear();              
                }
            }

            Shadow::SameLine();
            if (Shadow::Button(U8("删除"))) {
                if (selected_index >= 0 && selected_index < static_cast<int>(item_list.size())) {
                    item_list.erase(item_list.begin() + selected_index);

                    selected_index = -1;
                }
            }

            if (Shadow::BeginListBox(U8("##DynamicItemListBox"), { 300.f, 180.f })) {
                for (int i = 0; i < static_cast<int>(item_list.size()); ++i) {
                    bool is_selected = (selected_index == i);

                    if (Shadow::Selectable(item_list[i], &is_selected)) {
                        selected_index = i;
                    }
                }
            }
            Shadow::EndListBox();

            if (selected_index >= 0 && selected_index < static_cast<int>(item_list.size())) {
                Shadow::TextColored({ 0.4f, 0.8f, 1.0f, 1.0f }, U8("当前选中: ") + item_list[selected_index]);
            }
            else {
                Shadow::TextDisabled(U8("当前未选中任何项目"));
            }
        }
        Shadow::EndTabItem();

    }
    Shadow::EndTabBar();
}
Shadow::End();
```

</details>

<img width="501" height="400" alt="1" src="https://github.com/user-attachments/assets/83729fff-26a0-4f24-ab87-2c4d1462e0bd" />

---

#### 加载自定义字体

<details>
<summary>Show code</summary>

```cpp
// 内存
Shadow::ShadowFont Icon = Shadow::LoadFontFromBuffer(Example_Font::Icon, sizeof(Example_Font::Icon));

// 文件
Shadow::ShadowFont msyh = Shadow::LoadFontFromFile(L"C:\\Windows\\Fonts\\msyh.ttc");

Shadow::ShadowFont tahoma_bold = Shadow::LoadFontFromFile(L"C:\\Windows\\Fonts\\tahomabd.ttf");

Shadow::ShadowFont verdana_bold = Shadow::LoadFontFromFile(L"C:\\Windows\\Fonts\\verdanab.ttf");

if (Icon)
{
    Shadow::Color Color = { 1.f, 1.f, 1.f, 0.75f };

    Shadow::PushFont(Icon, 2.f);
    Shadow::GetBackgroundDrawList()->AddText({ 0.f, 50.f }, Color, "A");
    Shadow::GetBackgroundDrawList()->AddText({ 0.f, 100.f }, Color, "B");
    Shadow::GetBackgroundDrawList()->AddText({ 0.f, 150.f }, Color, "C");
    Shadow::GetBackgroundDrawList()->AddText({ 0.f, 200.f }, Color, "D");
    Shadow::GetBackgroundDrawList()->AddText({ 0.f, 250.f }, Color, "E");

    Shadow::PushTextOutline(Shadow::Color(0.f, 0.f, 0.f, 0.75f));
    Shadow::GetBackgroundDrawList()->AddText({ 50.f, 50.f }, Color, "A");
    Shadow::GetBackgroundDrawList()->AddText({ 50.f, 100.f }, Color, "B");
    Shadow::GetBackgroundDrawList()->AddText({ 50.f, 150.f }, Color, "C");
    Shadow::GetBackgroundDrawList()->AddText({ 50.f, 200.f }, Color, "D");
    Shadow::GetBackgroundDrawList()->AddText({ 50.f, 250.f }, Color, "E");
    Shadow::PopTextOutline();
    Shadow::PopFont();
}

if (msyh)
{
    Shadow::Color Color = { 1.f, 1.f, 1.f, 1.f };
    Shadow::PushFont(msyh, 2.f);
    Shadow::PushTextOutline(Shadow::Color(0.f, 0.f, 0.f, 1.f));
    Shadow::GetBackgroundDrawList()->AddText({ 0.f, 300.f }, Color, "This is a test message using the msyh.ttc font.");
    Shadow::PopTextOutline();
    Shadow::PopFont();
}

if (tahoma_bold)
{
	Shadow::Color Color = { 1.f, 1.f, 0.f, 1.f };
	Shadow::PushFont(tahoma_bold, 2.f);
	Shadow::PushTextOutline(Shadow::Color(0.f, 0.f, 0.f, 1.f));
	Shadow::GetBackgroundDrawList()->AddText({ 0.f, 350.f }, Color, "This is a test message using the tahomabd.ttf font.");
	Shadow::PopTextOutline();
	Shadow::PopFont();
}

if (verdana_bold)
{
	Shadow::Color Color = { 0.f, 1.f, 1.f, 1.f };
	Shadow::PushFont(verdana_bold, 2.f);
	Shadow::PushTextOutline(Shadow::Color(0.f, 0.f, 0.f, 1.f));
	Shadow::GetBackgroundDrawList()->AddText({ 0.f, 400.f }, Color, "This is a test message using the verdanab.ttf font.");
	Shadow::PopTextOutline();
	Shadow::PopFont();
}
```

</details>

<img width="696" height="423" alt="image" src="https://github.com/user-attachments/assets/f209c716-07bf-4266-992d-0101b472b5d6" />

---
