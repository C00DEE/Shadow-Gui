#include <windows.h>
#include <iostream>
#include "../../external/AOBScan/AOBScan.hpp"
#include "../../external/MinHook/include/MinHook.h"
#include "../../external/CppSDK/SDK/Basic.hpp"
#include "../../external/CppSDK/SDK/CoreUObject_classes.hpp"
#include "../../external/CppSDK/SDK/Engine_classes.hpp"
#include "../../src/Shadow.h"
#include "../../src/Platform_Win32.h"
#include "../../src/Platform_Win32_MinHook.h"
#include "../../src/Backend_Dumper7.h"
#include "../../src/Shadow_Demo.h"
#include "../../examples/legacy/Example.h"
#include "../../examples/legacy/Example_Nav.h"
#include "../../misc/fonts/CangErShuYuanTi_W03.h"
#include "../../external/ezVMT/include/ezVMT.hpp"

namespace Hook {
    bool bShowMenu = true;
    int keyMenu = VK_F1;
    float currentAlpha = 0.f;
    float fadeSpeed = 5.0f;
    constexpr float MIN_VISIBLE_ALPHA = 0.001f;

    HWND g_hwnd = NULL;
    WNDPROC oWndProc = NULL;

    BOOL CALLBACK EnumWindowsProc(HWND hwnd, LPARAM lParam) {
        DWORD pid = 0;
        GetWindowThreadProcessId(hwnd, &pid);
        if (pid == GetCurrentProcessId()) {
            if (IsWindowVisible(hwnd) && GetWindow(hwnd, GW_OWNER) == NULL) {
                LONG style = GetWindowLongPtr(hwnd, GWL_STYLE);
                if ((style & WS_CAPTION) || (style & WS_POPUP)) {
                    g_hwnd = hwnd;
                    return FALSE;
                }
            }
        }
        return TRUE;
    }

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

    typedef void(__fastcall* tPostRender)(SDK::UGameViewportClient* _this, SDK::UCanvas* Canvas);
    tPostRender oPostRender = nullptr;

    void __fastcall hkPostRender(SDK::UGameViewportClient* rcx, SDK::UCanvas* canvas) {
        oPostRender(rcx, canvas);

        if (bShowMenu || currentAlpha > MIN_VISIBLE_ALPHA) {
            Shadow::GetIO().ConfigFlags &= ~Shadow::ShadowConfigFlags_NoMouseCursorChange;
        }
        else {
            Shadow::GetIO().ConfigFlags |= Shadow::ShadowConfigFlags_NoMouseCursorChange;
        }

        Shadow::SetAllowedKeys({ 'W', 'A', 'S', 'D', VK_SPACE }); // 放行常用移动按键
        Shadow::Win32_NewFrame();
        Shadow::Dumper7_NewFrame(canvas);
        Shadow::NewFrame();
        Shadow::UpdateAllHotkeyStates();

        float dt = Shadow::GetIO().DeltaTime;

        if (bShowMenu) {
            currentAlpha += fadeSpeed * dt;
            if (currentAlpha > 1.0f) currentAlpha = 1.0f;
        }
        else {
            currentAlpha -= fadeSpeed * dt;
            if (currentAlpha < 0.0f) currentAlpha = 0.0f;
        }

        Shadow::PushStyleVar(Shadow::GuiStyleVar_Alpha, currentAlpha);

        if (currentAlpha > 0.001f) {
            // static bool bInit = false;

            /*
            Shadow::ShadowFont font = Shadow::LoadFontFromBuffer(g_Fonts::CangErShuYuanTi_W03, sizeof(g_Fonts::CangErShuYuanTi_W03), 14);

            Shadow::PushFont(font);
            if (Shadow::Begin("Test")) {
                Shadow::Text("123呃呃呃");
            }
            Shadow::End();
            Shadow::PopFont();
            */

            /*
            if (!bInit) {
                Shadow::SetNextWindowPos({ 100.f, 100.f });
            }
            */

            /*
            Shadow::PushTextPixelSnap(true);
            Shadow::StyleColorsDark();
            Shadow::PushFont(Shadow::DefaultFont, G_SIZE);
            Example::DrawGUI(); // 不知道为啥在某些游戏会杀死FPS，不过标准控件并没有问题。
            Shadow::PopFont();

            if (!bInit) {
                Shadow::SetNextWindowPos({ 500.f, 100.f });
            }
            */

            Shadow::ShadowFont font = Shadow::LoadFontFromBuffer(g_Fonts::CangErShuYuanTi_W03, sizeof(g_Fonts::CangErShuYuanTi_W03), 10);

            // Shadow::StyleColorsOcean();
            // Shadow::PushFont(font, G_SIZE);
            // Shadow::DefaultFont = font;

            Shadow::SetNextWindowPos({ 100.f, 100.f }, Shadow::ShadowCond_Once);

            Shadow::PushFont(font);
            // Shadow::PushTextPixelSnap();
            Shadow::ShowDemoWindow();
            // Shadow::PopTextPixelSnap();
            Shadow::PopFont();

            // Shadow::PopFont();

            // Shadow::StyleColorsGrey();
            // Shadow::PushFont(Shadow::DefaultFont, G_SIZE);
            // Example_Nav::DrawGUI();
            // Shadow::PopFont();
            // Shadow::PopTextPixelSnap();

            // bInit = true;

            // auto drawList = Shadow::GetBackgroundDrawList();
            // 测试手动拼接圆角矩形
            /*
            drawList->AddCircleFilled({ 150.f, 200.f }, 50.f, { 1.f, 1.f, 1.f, 1.f }); // 1. 左半圆（实际画完整圆，靠矩形覆盖左半边或直接让它们重叠）
            drawList->AddCircleFilled({ 350.f, 200.f }, 50.f, { 1.f, 1.f, 1.f, 1.f }); // 2. 右半圆
            drawList->AddRectFilled({ 150.f, 150.f }, { 200.f, 100.f }, { 1.f, 1.f, 1.f, 1.f });   // 3. 中间矩形连接两端
            */

            // 圆角填充矩形和圆角矩形边框测试
            /*
            drawList->AddRectFilled({ 150.f, 150.f }, { 200.f, 100.f }, { 1.f, 1.f, 1.f, 0.5f }, 55.f, Shadow::ShadowDrawFlags_RoundCornersTop);
            drawList->AddRectFilled({ 550.f, 150.f }, { 200.f, 100.f }, { 1.f, 0.f, 0.f, 0.25f }, 25.f, Shadow::ShadowDrawFlags_RoundCornersLeft);
            drawList->AddRectFilled({ 1050.f, 150.f }, { 200.f, 100.f }, { 1.f, 0.f, 0.f, 1.f }, 5.f, Shadow::ShadowDrawFlags_RoundCornersBottom);
            drawList->AddRectFilled({ 1550.f, 150.f }, { 200.f, 100.f }, { 1.f, 0.f, 0.f, 1.f }, 10.f);

            drawList->AddRectFilled({ 150.f, 350.f }, { 200.f, 100.f }, { 1.f, 1.f, 1.f, 0.5f });
            drawList->AddRectFilled({ 550.f, 350.f }, { 200.f, 100.f }, { 1.f, 0.f, 0.f, 0.25f });
            drawList->AddRectFilled({ 1050.f, 350.f }, { 200.f, 100.f }, { 1.f, 0.f, 0.f, 1.f }, 0.f);

            drawList->AddRect({ 150.f, 550.f }, { 200.f, 100.f }, { 1.f, 1.f, 1.f, 0.5f }, 1.f, 55.f, Shadow::ShadowDrawFlags_RoundCornersTop);
            drawList->AddRect({ 550.f, 550.f }, { 200.f, 100.f }, { 1.f, 0.f, 0.f, 0.25f }, 1.f, 25.f, Shadow::ShadowDrawFlags_RoundCornersLeft);
            drawList->AddRect({ 1050.f, 550.f }, { 200.f, 100.f }, { 1.f, 0.f, 0.f, 1.f }, 1.f, 5.f, Shadow::ShadowDrawFlags_RoundCornersBottom);
            drawList->AddRect({ 1550.f, 550.f }, { 200.f, 100.f }, { 1.f, 0.f, 0.f, 1.f }, 1.f, 10.f);

            drawList->AddRect({ 150.f, 750.f }, { 200.f, 100.f }, { 1.f, 1.f, 1.f, 0.5f }, 1.f);
            drawList->AddRect({ 550.f, 750.f }, { 200.f, 100.f }, { 1.f, 0.f, 0.f, 0.25f }, 1.f);
            drawList->AddRect({ 1050.f, 750.f }, { 200.f, 100.f }, { 1.f, 0.f, 0.f, 1.f }, 1.f);
            */
        }

        Shadow::PopStyleVar();

        Shadow::Render();
        Shadow::Dumper7_RenderDrawData(Shadow::GetDrawData());
    }

    void FindPostRender() {
        while (true) {
            SDK::UEngine* Engine = SDK::UEngine::GetEngine();

            if (Engine && Engine->GameViewport) {
                ezVMT::CreateHook((void*)&hkPostRender, Engine->GameViewport, 118, (void**)&oPostRender, ezVMT::NO_Module_Stomping);
                ezVMT::EnableHook(ezVMT::All_Hooks);
                break;
            }

            Sleep(1);
        }
    }

    void HookWndProc() {
        EnumWindows(EnumWindowsProc, 0);
        if (g_hwnd) {
            Shadow::Win32_Init(g_hwnd);
            oWndProc = (WNDPROC)SetWindowLongPtr(g_hwnd, GWLP_WNDPROC, (LONG_PTR)WndProcHook);
        }
    }

    void StartAllHooks() {
        SDK::UWorld* pWorld = nullptr;
        while (!pWorld) {
            pWorld = SDK::UWorld::GetWorld();
            if (pWorld && pWorld->OwningGameInstance) break;
            Sleep(1);
        }

        if (pWorld) {
            Hook::HookWndProc();
            Hook::FindPostRender();
        }
    }
}

void MT(LPVOID lpParam) {
    if (MH_Initialize() != MH_OK) return;
    Shadow::Win32_InstallCursorHooks();
    Hook::StartAllHooks();
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
    switch (ul_reason_for_call) {
    case DLL_PROCESS_ATTACH:
        DisableThreadLibraryCalls(hModule);
        if (HANDLE h = CreateThread(nullptr, 0, (LPTHREAD_START_ROUTINE)MT, hModule, 0, nullptr)) {
            CloseHandle(h);
        }
        break;
    case DLL_PROCESS_DETACH:
        Shadow::Win32_UninstallCursorHooks();
        Shadow::Win32_Shutdown();
        if (Hook::g_hwnd && Hook::oWndProc) {
            SetWindowLongPtr(Hook::g_hwnd, GWLP_WNDPROC, (LONG_PTR)Hook::oWndProc);
        }
        MH_Uninitialize();
        break;
    }
    return TRUE;
}