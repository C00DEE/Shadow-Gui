#include <windows.h>
#include <d3d9.h>

#include "../../external/MinHook/include/MinHook.h"
#include "../../src/Shadow.h"
#include "../../src/Platform_Win32.h"
#include "../../src/Platform_Win32_MinHook.h"
#include "../../src/Backend_DX9.h"
#include "../../src/Shadow_Demo.h"
#include "../../misc/fonts/CangErShuYuanTi_W03.h"

#pragma comment(lib, "d3d9.lib")

namespace DX9Hook {
    // 菜单开闭与快捷键配置常量
    constexpr int TOGGLE_MENU_KEY = VK_F1;
    constexpr float MENU_FADE_SPEED = 5.0f;
    constexpr float MIN_VISIBLE_ALPHA = 0.001f;
    constexpr int32_t FONT_SIZE_DEFAULT = 24;

    constexpr int TOGGLE_SECONDARY_MENU_KEY = VK_F2;
    bool g_ShowSecondaryMenu = true;
    float g_SecondaryAlpha = 0.0f;
    Shadow::GuiContext* g_PrimaryCtx = nullptr;
    Shadow::GuiContext* g_SecondaryCtx = nullptr;

    bool IsAnyContextAssigningHotkey() {
        return (g_PrimaryCtx && g_PrimaryCtx->AssigningHotkey != nullptr) ||
            (g_SecondaryCtx && g_SecondaryCtx->AssigningHotkey != nullptr);
    }

    bool IsAnyContextActiveInput() {
        return (g_PrimaryCtx && g_PrimaryCtx->ActiveInputId != 0) ||
            (g_SecondaryCtx && g_SecondaryCtx->ActiveInputId != 0);
    }

    bool IsAnyContextHotkeyRegistered(WPARAM wParam, LPARAM lParam) {
        Shadow::GuiContext* prev = Shadow::GetCurrentContext();
        bool registered = false;
        for (Shadow::GuiContext* ctx : { g_PrimaryCtx, g_SecondaryCtx }) {
            if (!ctx) continue;
            Shadow::SetCurrentContext(ctx);
            if (Shadow::Win32_IsHotkeyRegistered(wParam, lParam)) {
                registered = true;
                break;
            }
        }
        Shadow::SetCurrentContext(prev);
        return registered;
    }

    void DispatchWin32GlobalHotkeys(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
        Shadow::GuiContext* prev = Shadow::GetCurrentContext();
        for (Shadow::GuiContext* ctx : { g_PrimaryCtx, g_SecondaryCtx }) {
            if (!ctx) continue;
            Shadow::SetCurrentContext(ctx);
            Shadow::Win32_ProcessGlobalHotkeys(hwnd, uMsg, wParam, lParam);
        }
        Shadow::SetCurrentContext(prev);
    }

    LRESULT DispatchWin32Input(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
        Shadow::GuiContext* prev = Shadow::GetCurrentContext();
        LRESULT result = 0;
        for (Shadow::GuiContext* ctx : { g_PrimaryCtx, g_SecondaryCtx }) {
            if (!ctx) continue;
            Shadow::SetCurrentContext(ctx);
            if (Shadow::Win32_Input(hwnd, uMsg, wParam, lParam)) {
                result = TRUE;
            }
        }
        Shadow::SetCurrentContext(prev);
        return result;
    }

    void RenderSecondaryContextUI(Shadow::ShadowFont font) {
        static bool s_EnableOverlay = true;
        static float s_Opacity = 0.85f;
        static int s_PresetIndex = 0;
        static std::string s_LabelText = "Context #2";
        static const std::vector<std::string> s_Presets = { "Amethyst", "Balanced", "Minimal" };

        Shadow::PushFont(font);
        Shadow::PushTextPixelSnap();
        Shadow::SetNextWindowPos({ 660.f, 100.f }, Shadow::ShadowCond_Once);
        Shadow::SetNextWindowSize({ 340.f, 260.f }, Shadow::ShadowCond_Once);
        if (Shadow::Begin("Secondary Context (F2)##Ctx2")) {
            Shadow::Text("Independent DX9 Context");
            Shadow::TextColored({ 0.7f, 0.55f, 1.0f, 1.0f }, std::format("Context: 0x{:X}", reinterpret_cast<uintptr_t>(Shadow::GetCurrentContext())));
            Shadow::Separator();
            Shadow::Checkbox("Enable Feature", &s_EnableOverlay);
            Shadow::Slider("Intensity", &s_Opacity, 0.0f, 1.0f, 0.01f);
            Shadow::Combo("Preset", &s_PresetIndex, s_Presets);
            Shadow::InputText("Tag", s_LabelText);
        }
        Shadow::End();
        Shadow::PopTextPixelSnap();
        Shadow::PopFont();
    }

    bool g_ShowMenu = true;
    float g_CurrentAlpha = 0.0f;
    HWND g_Hwnd = nullptr;
    WNDPROC g_OriginalWndProc = nullptr;

    IDirect3DDevice9* g_Device = nullptr;
    IDirect3DStateBlock9* g_StateBlock = nullptr;

    // x86 必须使用 APIENTRY (__stdcall)，严禁使用 __fastcall
    typedef HRESULT(APIENTRY* tPresent)(IDirect3DDevice9* pDevice, const RECT* pSourceRect, const RECT* pDestRect, HWND hDestWindowOverride, const RGNDATA* pDirtyRegion);
    tPresent oPresent = nullptr;

    typedef HRESULT(APIENTRY* tReset)(IDirect3DDevice9* pDevice, D3DPRESENT_PARAMETERS* pPresentationParameters);
    tReset oReset = nullptr;

    BOOL CALLBACK EnumWindowsCallback(HWND hwnd, LPARAM lParam) {
        DWORD processId = 0;
        GetWindowThreadProcessId(hwnd, &processId);
        if (processId == GetCurrentProcessId()) {
            if (IsWindowVisible(hwnd) && GetWindow(hwnd, GW_OWNER) == nullptr) {
                *reinterpret_cast<HWND*>(lParam) = hwnd;
                return FALSE;
            }
        }
        return TRUE;
    }

    HWND GetProcessMainWindow() {
        HWND hwnd = nullptr;
        EnumWindows(EnumWindowsCallback, reinterpret_cast<LPARAM>(&hwnd));
        return hwnd;
    }

    LRESULT APIENTRY WndProcHook(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
        DispatchWin32GlobalHotkeys(hwnd, uMsg, wParam, lParam);

        const bool assigningHotkey = IsAnyContextAssigningHotkey();

        if (uMsg == WM_KEYDOWN && wParam == TOGGLE_MENU_KEY && !assigningHotkey) {
            bool isFirstPress = ((HIWORD(lParam) & KF_REPEAT) == 0);
            if (isFirstPress) {
                g_ShowMenu = !g_ShowMenu;
            }
        }
        if (uMsg == WM_KEYDOWN && wParam == TOGGLE_SECONDARY_MENU_KEY && !assigningHotkey) {
            bool isFirstPress = ((HIWORD(lParam) & KF_REPEAT) == 0);
            if (isFirstPress) {
                g_ShowSecondaryMenu = !g_ShowSecondaryMenu;
            }
        }

        const bool anyVisible = (g_ShowMenu || g_CurrentAlpha > MIN_VISIBLE_ALPHA) ||
            (g_ShowSecondaryMenu || g_SecondaryAlpha > MIN_VISIBLE_ALPHA);

        if (anyVisible) {
            if (uMsg == WM_SETCURSOR) {
                Shadow::GuiContext* prev = Shadow::GetCurrentContext();
                bool handled = false;
                if (g_PrimaryCtx && (g_ShowMenu || g_CurrentAlpha > MIN_VISIBLE_ALPHA) &&
                    (g_PrimaryCtx->HoveredWindowId != 0 || !g_PrimaryCtx->ActivePopups.empty())) {
                    Shadow::SetCurrentContext(g_PrimaryCtx);
                    handled = Shadow::Win32_Input(hwnd, uMsg, wParam, lParam) != 0;
                }
                if (!handled && g_SecondaryCtx && (g_ShowSecondaryMenu || g_SecondaryAlpha > MIN_VISIBLE_ALPHA)) {
                    Shadow::SetCurrentContext(g_SecondaryCtx);
                    handled = Shadow::Win32_Input(hwnd, uMsg, wParam, lParam) != 0;
                }
                if (!handled && g_PrimaryCtx && (g_ShowMenu || g_CurrentAlpha > MIN_VISIBLE_ALPHA)) {
                    Shadow::SetCurrentContext(g_PrimaryCtx);
                    handled = Shadow::Win32_Input(hwnd, uMsg, wParam, lParam) != 0;
                }
                Shadow::SetCurrentContext(prev);
                if (handled) {
                    return TRUE;
                }
                Shadow::ScopedWin32CursorBypass cursorBypass;
                return CallWindowProc(g_OriginalWndProc, hwnd, uMsg, wParam, lParam);
            }

            if (uMsg == WM_NULL || uMsg == WM_SETFOCUS || uMsg == WM_KILLFOCUS || uMsg == WM_INPUTLANGCHANGE) {
                DispatchWin32Input(hwnd, uMsg, wParam, lParam);
                return CallWindowProc(g_OriginalWndProc, hwnd, uMsg, wParam, lParam);
            }

            if (Shadow::IsImeMessage(uMsg)) {
                DispatchWin32Input(hwnd, uMsg, wParam, lParam);
                if (IsAnyContextActiveInput()) {
                    return Shadow::Win32_DefWindowProc(hwnd, uMsg, wParam, lParam);
                }
                return CallWindowProc(g_OriginalWndProc, hwnd, uMsg, wParam, lParam);
            }

            if (uMsg == WM_KEYDOWN || uMsg == WM_KEYUP || uMsg == WM_SYSKEYDOWN || uMsg == WM_SYSKEYUP) {
                const int vk = static_cast<int>(wParam);

                if ((uMsg == WM_SYSKEYDOWN || uMsg == WM_SYSKEYUP) && vk == VK_F4 && (HIWORD(lParam) & KF_ALTDOWN) != 0) {
                    return CallWindowProc(g_OriginalWndProc, hwnd, uMsg, wParam, lParam);
                }
                if (vk == TOGGLE_MENU_KEY || vk == TOGGLE_SECONDARY_MENU_KEY) {
                    return CallWindowProc(g_OriginalWndProc, hwnd, uMsg, wParam, lParam);
                }
                if (!IsAnyContextActiveInput() && IsAnyContextHotkeyRegistered(wParam, lParam)) {
                    return CallWindowProc(g_OriginalWndProc, hwnd, uMsg, wParam, lParam);
                }

                DispatchWin32Input(hwnd, uMsg, wParam, lParam);

                if (!IsAnyContextActiveInput() && Shadow::IsKeyAllowed(vk)) {
                    return CallWindowProc(g_OriginalWndProc, hwnd, uMsg, wParam, lParam);
                }
                return 0;
            }

            if (uMsg == WM_CHAR || uMsg == WM_UNICHAR) {
                Shadow::GuiContext* prev = Shadow::GetCurrentContext();
                Shadow::GuiContext* target = (g_SecondaryCtx && g_SecondaryCtx->ActiveInputId != 0) ? g_SecondaryCtx : g_PrimaryCtx;
                LRESULT res = 0;
                if (target) {
                    Shadow::SetCurrentContext(target);
                    res = Shadow::Win32_Input(hwnd, uMsg, wParam, lParam);
                }
                Shadow::SetCurrentContext(prev);
                return res;
            }

            if (Shadow::IsMouseMessage(uMsg)) {
                DispatchWin32Input(hwnd, uMsg, wParam, lParam);

                if (!Shadow::IsMouseMsgAllowed(uMsg)) {
                    if (uMsg == WM_INPUT) {
                        return DefWindowProc(hwnd, uMsg, wParam, lParam);
                    }
                    return 0;
                }

                return CallWindowProc(g_OriginalWndProc, hwnd, uMsg, wParam, lParam);
            }

            return CallWindowProc(g_OriginalWndProc, hwnd, uMsg, wParam, lParam);
        }

        DispatchWin32Input(hwnd, uMsg, wParam, lParam);
        return CallWindowProc(g_OriginalWndProc, hwnd, uMsg, wParam, lParam);
    }

    HRESULT APIENTRY hkPresent(IDirect3DDevice9* pDevice, const RECT* pSourceRect, const RECT* pDestRect, HWND hDestWindowOverride, const RGNDATA* pDirtyRegion) {
        if (!g_Device) {
            g_Device = pDevice;

            D3DDEVICE_CREATION_PARAMETERS cp{};
            if (SUCCEEDED(pDevice->GetCreationParameters(&cp))) {
                g_Hwnd = cp.hFocusWindow;
            }

            if (!g_Hwnd) {
                g_Hwnd = GetProcessMainWindow();
            }

            if (g_Hwnd) {
                g_OriginalWndProc = reinterpret_cast<WNDPROC>(SetWindowLongPtr(g_Hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(WndProcHook)));
            }

            g_PrimaryCtx = Shadow::CreateContext();
            Shadow::SetCurrentContext(g_PrimaryCtx);

            Shadow::Win32_Init(g_Hwnd);
            Shadow::DX9_Init(g_Device);

            g_SecondaryCtx = Shadow::CreateContext(g_PrimaryCtx);
            Shadow::SetCurrentContext(g_SecondaryCtx);
            Shadow::StyleColorsAmethyst();
            Shadow::SetCurrentContext(g_PrimaryCtx);
        }

        // 保存游戏原本的渲染状态
        if (!g_StateBlock) {
            pDevice->CreateStateBlock(D3DSBT_ALL, &g_StateBlock);
        }
        if (g_StateBlock) {
            g_StateBlock->Capture();
        }

        if (g_PrimaryCtx) {
            const bool primaryVisible = (g_ShowMenu || g_CurrentAlpha > MIN_VISIBLE_ALPHA);
            const bool secondaryHovered = g_SecondaryCtx && (g_ShowSecondaryMenu || g_SecondaryAlpha > MIN_VISIBLE_ALPHA) &&
                (g_SecondaryCtx->HoveredWindowId != 0 || !g_SecondaryCtx->ActivePopups.empty());

            // ---- 上下文 1：主菜单 ----
            Shadow::SetCurrentContext(g_PrimaryCtx);
            if (primaryVisible && !secondaryHovered) {
                Shadow::GetIO().ConfigFlags &= ~Shadow::ShadowConfigFlags_NoMouseCursorChange;
            }
            else {
                Shadow::GetIO().ConfigFlags |= Shadow::ShadowConfigFlags_NoMouseCursorChange;
            }

            Shadow::SetAllowedKeys({ 'W', 'A', 'S', 'D', VK_SPACE });
            Shadow::Win32_NewFrame();
            Shadow::DX9_NewFrame();
            Shadow::NewFrame();
            Shadow::UpdateAllHotkeyStates();

            float dt = Shadow::GetIO().DeltaTime;
            if (g_ShowMenu) {
                g_CurrentAlpha += MENU_FADE_SPEED * dt;
                if (g_CurrentAlpha > 1.0f) g_CurrentAlpha = 1.0f;
            }
            else {
                g_CurrentAlpha -= MENU_FADE_SPEED * dt;
                if (g_CurrentAlpha < 0.0f) g_CurrentAlpha = 0.0f;
            }

            Shadow::PushStyleVar(Shadow::GuiStyleVar_Alpha, g_CurrentAlpha);

            if (g_CurrentAlpha > MIN_VISIBLE_ALPHA) {
                Shadow::ShadowFont font = Shadow::LoadFontFromBuffer(
                    g_Fonts::CangErShuYuanTi_W03,
                    sizeof(g_Fonts::CangErShuYuanTi_W03),
                    FONT_SIZE_DEFAULT
                );
                Shadow::PushFont(font);
                Shadow::PushTextPixelSnap();

                Shadow::ShowDemoWindow();

                Shadow::PopTextPixelSnap();
                Shadow::PopFont();
            }

            Shadow::PopStyleVar();

            Shadow::Render();

            // D3D9 绘制必须由 BeginScene 与 EndScene 包裹
            if (SUCCEEDED(pDevice->BeginScene())) {
                Shadow::DX9_RenderDrawData(Shadow::GetDrawData());

                // ---- 上下文 2：独立辅助面板 ----
                if (g_SecondaryCtx) {
                    Shadow::SetCurrentContext(g_SecondaryCtx);
                    const bool secondaryVisible = (g_ShowSecondaryMenu || g_SecondaryAlpha > MIN_VISIBLE_ALPHA);
                    if (secondaryVisible && (!primaryVisible || secondaryHovered)) {
                        Shadow::GetIO().ConfigFlags &= ~Shadow::ShadowConfigFlags_NoMouseCursorChange;
                    }
                    else {
                        Shadow::GetIO().ConfigFlags |= Shadow::ShadowConfigFlags_NoMouseCursorChange;
                    }

                    Shadow::Win32_NewFrame();
                    Shadow::DX9_NewFrame();
                    Shadow::NewFrame();
                    Shadow::UpdateAllHotkeyStates();

                    float dt2 = Shadow::GetIO().DeltaTime;
                    if (g_ShowSecondaryMenu) {
                        g_SecondaryAlpha += MENU_FADE_SPEED * dt2;
                        if (g_SecondaryAlpha > 1.0f) g_SecondaryAlpha = 1.0f;
                    }
                    else {
                        g_SecondaryAlpha -= MENU_FADE_SPEED * dt2;
                        if (g_SecondaryAlpha < 0.0f) g_SecondaryAlpha = 0.0f;
                    }

                    Shadow::PushStyleVar(Shadow::GuiStyleVar_Alpha, g_SecondaryAlpha);
                    if (g_SecondaryAlpha > MIN_VISIBLE_ALPHA) {
                        Shadow::ShadowFont secFont = Shadow::LoadFontFromBuffer(
                            g_Fonts::CangErShuYuanTi_W03,
                            sizeof(g_Fonts::CangErShuYuanTi_W03),
                            FONT_SIZE_DEFAULT
                        );
                        RenderSecondaryContextUI(secFont);
                    }
                    Shadow::PopStyleVar();

                    Shadow::Render();
                    Shadow::DX9_RenderDrawData(Shadow::GetDrawData());
                }

                pDevice->EndScene();
            }

            Shadow::SetCurrentContext(g_PrimaryCtx);
        }

        // 完整恢复游戏原有的渲染状态
        if (g_StateBlock) {
            g_StateBlock->Apply();
        }

        return oPresent(pDevice, pSourceRect, pDestRect, hDestWindowOverride, pDirtyRegion);
    }

    HRESULT APIENTRY hkReset(IDirect3DDevice9* pDevice, D3DPRESENT_PARAMETERS* pPresentationParameters) {
        if (g_StateBlock) {
            g_StateBlock->Release();
            g_StateBlock = nullptr;
        }

        // 彻底释放全部 D3DPOOL_DEFAULT 显存资源
        Shadow::DX9_InvalidateDeviceObjects();

        HRESULT hr = oReset(pDevice, pPresentationParameters);

        if (SUCCEEDED(hr)) {
            // 重新恢复设备资源
            Shadow::DX9_CreateDeviceObjects();
        }

        return hr;
    }

    void HookDX9() {
        // 创建临时窗口与临时设备以获取 IDirect3DDevice9 虚表
        WNDCLASSEX wc{ sizeof(WNDCLASSEX), CS_CLASSDC, DefWindowProc, 0L, 0L, GetModuleHandle(nullptr), nullptr, nullptr, nullptr, nullptr, L"TempDX9Window", nullptr };
        RegisterClassEx(&wc);
        HWND hWnd = CreateWindow(wc.lpszClassName, L"", WS_OVERLAPPEDWINDOW, 0, 0, 100, 100, nullptr, nullptr, wc.hInstance, nullptr);

        IDirect3D9* pD3D = Direct3DCreate9(D3D_SDK_VERSION);
        if (pD3D) {
            D3DPRESENT_PARAMETERS d3dpp{};
            d3dpp.Windowed = TRUE;
            d3dpp.SwapEffect = D3DSWAPEFFECT_DISCARD;
            d3dpp.hDeviceWindow = hWnd;

            IDirect3DDevice9* pDummyDevice = nullptr;
            if (SUCCEEDED(pD3D->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hWnd, D3DCREATE_SOFTWARE_VERTEXPROCESSING, &d3dpp, &pDummyDevice))) {
                void** pVMT = *reinterpret_cast<void***>(pDummyDevice);

                void* targetReset = pVMT[16];   // IDirect3DDevice9::Reset
                void* targetPresent = pVMT[17]; // IDirect3DDevice9::Present

                if (MH_CreateHook(targetReset, reinterpret_cast<void*>(&hkReset), reinterpret_cast<void**>(&oReset)) == MH_OK) {
                    MH_EnableHook(targetReset);
                }

                if (MH_CreateHook(targetPresent, reinterpret_cast<void*>(&hkPresent), reinterpret_cast<void**>(&oPresent)) == MH_OK) {
                    MH_EnableHook(targetPresent);
                }

                pDummyDevice->Release();
            }
            pD3D->Release();
        }

        DestroyWindow(hWnd);
        UnregisterClass(wc.lpszClassName, wc.hInstance);
    }
} // namespace DX9Hook

void InitializationThread(LPVOID lpParam) {
    if (MH_Initialize() != MH_OK) return;
    Shadow::Win32_InstallCursorHooks();
    DX9Hook::HookDX9();
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
    if (ul_reason_for_call == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);

        if (HANDLE hThread = CreateThread(nullptr, 0, reinterpret_cast<LPTHREAD_START_ROUTINE>(InitializationThread), hModule, 0, nullptr)) {
            CloseHandle(hThread);
        }
    }

    return TRUE;
}