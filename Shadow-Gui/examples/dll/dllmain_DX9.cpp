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
        Shadow::Win32_ProcessGlobalHotkeys(hwnd, uMsg, wParam, lParam);

        if (uMsg == WM_KEYDOWN && wParam == TOGGLE_MENU_KEY && !Shadow::g_Ctx.AssigningHotkey) {
            bool isFirstPress = ((HIWORD(lParam) & KF_REPEAT) == 0);
            if (isFirstPress) {
                g_ShowMenu = !g_ShowMenu;
            }
        }

        if (g_ShowMenu || g_CurrentAlpha > MIN_VISIBLE_ALPHA) {
            if (uMsg == WM_SETCURSOR) {
                if (Shadow::Win32_Input(hwnd, uMsg, wParam, lParam)) {
                    return TRUE;
                }
                Shadow::ScopedWin32CursorBypass cursorBypass;
                return CallWindowProc(g_OriginalWndProc, hwnd, uMsg, wParam, lParam);
            }

            if (uMsg == WM_NULL || uMsg == WM_SETFOCUS || uMsg == WM_KILLFOCUS || uMsg == WM_INPUTLANGCHANGE) {
                Shadow::Win32_Input(hwnd, uMsg, wParam, lParam);
                return CallWindowProc(g_OriginalWndProc, hwnd, uMsg, wParam, lParam);
            }

            if (Shadow::IsImeMessage(uMsg)) {
                Shadow::Win32_Input(hwnd, uMsg, wParam, lParam);
                if (Shadow::g_Ctx.ActiveInputId != 0) {
                    return Shadow::Win32_DefWindowProc(hwnd, uMsg, wParam, lParam);
                }
                return CallWindowProc(g_OriginalWndProc, hwnd, uMsg, wParam, lParam);
            }

            if (uMsg == WM_KEYDOWN || uMsg == WM_KEYUP || uMsg == WM_SYSKEYDOWN || uMsg == WM_SYSKEYUP) {
                const int vk = static_cast<int>(wParam);

                if ((uMsg == WM_SYSKEYDOWN || uMsg == WM_SYSKEYUP) && vk == VK_F4 && (HIWORD(lParam) & KF_ALTDOWN) != 0) {
                    return CallWindowProc(g_OriginalWndProc, hwnd, uMsg, wParam, lParam);
                }
                if (vk == TOGGLE_MENU_KEY) {
                    return CallWindowProc(g_OriginalWndProc, hwnd, uMsg, wParam, lParam);
                }
                if (Shadow::g_Ctx.ActiveInputId == 0 && Shadow::Win32_IsHotkeyRegistered(wParam, lParam)) {
                    return CallWindowProc(g_OriginalWndProc, hwnd, uMsg, wParam, lParam);
                }

                Shadow::Win32_Input(hwnd, uMsg, wParam, lParam);

                if (Shadow::g_Ctx.ActiveInputId == 0 && Shadow::IsKeyAllowed(vk)) {
                    return CallWindowProc(g_OriginalWndProc, hwnd, uMsg, wParam, lParam);
                }
                return 0;
            }

            if (uMsg == WM_CHAR || uMsg == WM_UNICHAR) {
                return Shadow::Win32_Input(hwnd, uMsg, wParam, lParam);
            }

            if (Shadow::IsMouseMessage(uMsg)) {
                Shadow::Win32_Input(hwnd, uMsg, wParam, lParam);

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

        Shadow::Win32_Input(hwnd, uMsg, wParam, lParam);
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

            Shadow::Win32_Init(g_Hwnd);
            Shadow::DX9_Init(g_Device);
        }

        // 保存游戏原本的渲染状态
        if (!g_StateBlock) {
            pDevice->CreateStateBlock(D3DSBT_ALL, &g_StateBlock);
        }
        if (g_StateBlock) {
            g_StateBlock->Capture();
        }

        if (g_ShowMenu || g_CurrentAlpha > MIN_VISIBLE_ALPHA) {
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
            pDevice->EndScene();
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
    switch (ul_reason_for_call) {
    case DLL_PROCESS_ATTACH:
        DisableThreadLibraryCalls(hModule);
        if (HANDLE hThread = CreateThread(nullptr, 0, reinterpret_cast<LPTHREAD_START_ROUTINE>(InitializationThread), hModule, 0, nullptr)) {
            CloseHandle(hThread);
        }
        break;
        /*
        case DLL_PROCESS_DETACH:
            if (DX9Hook::g_Hwnd && DX9Hook::g_OriginalWndProc) {
                SetWindowLongPtr(DX9Hook::g_Hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(DX9Hook::g_OriginalWndProc));
            }
            MH_DisableHook(MH_ALL_HOOKS);
            MH_Uninitialize();

            if (DX9Hook::g_StateBlock) {
                DX9Hook::g_StateBlock->Release();
                DX9Hook::g_StateBlock = nullptr;
            }

            Shadow::DX9_Shutdown();
            break;
        }
        */
    }
    return TRUE;
}