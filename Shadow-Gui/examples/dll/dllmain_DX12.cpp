#include <windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <atomic>

#include "../../external/MinHook/include/MinHook.h"
#include "../../src/Shadow.h"
#include "../../src/Platform_Win32.h"
#include "../../src/Platform_Win32_MinHook.h"
#include "../../src/Backend_DX12.h"
#include "../../src/Shadow_Demo.h"
#include "../../misc/fonts/CangErShuYuanTi_W03.h"

#pragma comment(lib, "d3d12.lib")
#pragma comment(lib, "dxgi.lib")

namespace DX12Hook {
    // 菜单开闭与交互配置
    constexpr int TOGGLE_MENU_KEY = VK_F1;
    constexpr float MENU_FADE_SPEED = 5.0f;
    constexpr float MIN_VISIBLE_ALPHA = 0.001f;
    constexpr int32_t FONT_SIZE_DEFAULT = 24;
    constexpr uint32_t NUM_BACK_BUFFERS = 3;
    constexpr uint32_t MAX_FRAME_CONTEXTS = Shadow::MAX_FRAME_CONTEXTS;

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

    void AppendDrawData(Shadow::ShadowDrawData& dst, const Shadow::ShadowDrawData* src) {
        if (!src || !src->Valid) return;
        dst.Valid = true;
        if (dst.DisplaySize.x <= 0.0f || dst.DisplaySize.y <= 0.0f) {
            dst.DisplaySize = src->DisplaySize;
        }
        dst.CmdLists.insert(dst.CmdLists.end(), src->CmdLists.begin(), src->CmdLists.end());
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
            Shadow::Text("Independent DX12 Context");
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

    ID3D12Device* g_Device = nullptr;
    std::atomic<ID3D12CommandQueue*> g_CommandQueue{ nullptr };
    DXGI_FORMAT g_ActualRtvFormat = DXGI_FORMAT_R8G8B8A8_UNORM;

    ID3D12DescriptorHeap* g_RtvDescriptorHeap = nullptr;
    UINT g_RtvDescriptorSize = 0;
    // 动态适应 BackBuffer 数量与严格单调递增 Fence
    UINT g_ActualBufferCount = 0;
    ID3D12Resource* g_RenderTargetResources[MAX_FRAME_CONTEXTS]{};
    ID3D12CommandAllocator* g_CommandAllocators[MAX_FRAME_CONTEXTS]{};
    ID3D12GraphicsCommandList* g_CommandList = nullptr;

    ID3D12Fence* g_Fence = nullptr;
    HANDLE g_FenceEvent = nullptr;
    UINT64 g_CurrentFenceValue = 0;
    UINT64 g_FrameFenceValues[MAX_FRAME_CONTEXTS]{};
    std::atomic<DWORD> g_SelfExecuteThreadId{ 0 };

    typedef HRESULT(__fastcall* tPresent)(IDXGISwapChain* pSwapChain, UINT SyncInterval, UINT Flags);
    tPresent oPresent = nullptr;

    typedef HRESULT(__fastcall* tResizeBuffers)(IDXGISwapChain* pSwapChain, UINT BufferCount, UINT Width, UINT Height, DXGI_FORMAT NewFormat, UINT SwapChainFlags);
    tResizeBuffers oResizeBuffers = nullptr;

    typedef void(__fastcall* tExecuteCommandLists)(ID3D12CommandQueue* pQueue, UINT NumCommandLists, ID3D12CommandList* const* ppCommandLists);
    tExecuteCommandLists oExecuteCommandLists = nullptr;

    // 阻塞刷新等待 GPU 全部任务执行完成 (单调递增，绝无死锁)
    void FlushGPU() {
        ID3D12CommandQueue* queue = g_CommandQueue.load(std::memory_order_acquire);
        if (!queue || !g_Fence || !g_FenceEvent) return;
        g_CurrentFenceValue++;
        queue->Signal(g_Fence, g_CurrentFenceValue);
        if (g_Fence->GetCompletedValue() < g_CurrentFenceValue) {
            g_Fence->SetEventOnCompletion(g_CurrentFenceValue, g_FenceEvent);
            WaitForSingleObject(g_FenceEvent, INFINITE);
        }
    }

    void CreateRenderTarget(IDXGISwapChain* pSwapChain) {
        if (!g_Device || !g_RtvDescriptorHeap || g_ActualBufferCount == 0) return;

        D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = g_RtvDescriptorHeap->GetCPUDescriptorHandleForHeapStart();
        for (UINT i = 0; i < g_ActualBufferCount; ++i) {
            if (SUCCEEDED(pSwapChain->GetBuffer(i, IID_PPV_ARGS(&g_RenderTargetResources[i])))) {
                g_Device->CreateRenderTargetView(g_RenderTargetResources[i], nullptr, rtvHandle);
                rtvHandle.ptr += g_RtvDescriptorSize;
            }
        }
    }

    void CleanupRenderTarget() {
        FlushGPU();
        for (UINT i = 0; i < MAX_FRAME_CONTEXTS; ++i) {
            if (g_RenderTargetResources[i]) {
                g_RenderTargetResources[i]->Release();
                g_RenderTargetResources[i] = nullptr;
            }
        }
    }

    LRESULT APIENTRY WndProcHook(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
        auto CallOriginal = [&](HWND h, UINT m, WPARAM w, LPARAM l) -> LRESULT {
            WNDPROC orig = g_OriginalWndProc;
            return orig ? CallWindowProc(orig, h, m, w, l) : DefWindowProc(h, m, w, l);
            };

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
                return CallOriginal(hwnd, uMsg, wParam, lParam);
            }

            if (uMsg == WM_NULL || uMsg == WM_SETFOCUS || uMsg == WM_KILLFOCUS || uMsg == WM_INPUTLANGCHANGE) {
                DispatchWin32Input(hwnd, uMsg, wParam, lParam);
                return CallOriginal(hwnd, uMsg, wParam, lParam);
            }

            if (Shadow::IsImeMessage(uMsg)) {
                DispatchWin32Input(hwnd, uMsg, wParam, lParam);
                if (IsAnyContextActiveInput()) {
                    return Shadow::Win32_DefWindowProc(hwnd, uMsg, wParam, lParam);
                }
                return CallOriginal(hwnd, uMsg, wParam, lParam);
            }

            if (uMsg == WM_KEYDOWN || uMsg == WM_KEYUP || uMsg == WM_SYSKEYDOWN || uMsg == WM_SYSKEYUP) {
                const int vk = static_cast<int>(wParam);

                if ((uMsg == WM_SYSKEYDOWN || uMsg == WM_SYSKEYUP) && vk == VK_F4 && (HIWORD(lParam) & KF_ALTDOWN) != 0) {
                    return CallOriginal(hwnd, uMsg, wParam, lParam);
                }
                if (vk == TOGGLE_MENU_KEY || vk == TOGGLE_SECONDARY_MENU_KEY) {
                    return CallOriginal(hwnd, uMsg, wParam, lParam);
                }
                if (!IsAnyContextActiveInput() && IsAnyContextHotkeyRegistered(wParam, lParam)) {
                    return CallOriginal(hwnd, uMsg, wParam, lParam);
                }

                DispatchWin32Input(hwnd, uMsg, wParam, lParam);

                if (!IsAnyContextActiveInput() && Shadow::IsKeyAllowed(vk)) {
                    return CallOriginal(hwnd, uMsg, wParam, lParam);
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

                return CallOriginal(hwnd, uMsg, wParam, lParam);
            }

            return CallOriginal(hwnd, uMsg, wParam, lParam);
        }

        DispatchWin32Input(hwnd, uMsg, wParam, lParam);
        return CallOriginal(hwnd, uMsg, wParam, lParam);
    }

    void __fastcall hkExecuteCommandLists(ID3D12CommandQueue* pQueue, UINT NumCommandLists, ID3D12CommandList* const* ppCommandLists) {
        // 持续追踪最新驱动主画面的 DIRECT 渲染队列，避开自身提交与 UE5 流送辅助队列
        if (g_SelfExecuteThreadId.load(std::memory_order_acquire) != ::GetCurrentThreadId() &&
            pQueue && pQueue->GetDesc().Type == D3D12_COMMAND_LIST_TYPE_DIRECT) {
            g_CommandQueue.store(pQueue, std::memory_order_release);
        }
        oExecuteCommandLists(pQueue, NumCommandLists, ppCommandLists);
    }

    HRESULT __fastcall hkPresent(IDXGISwapChain* pSwapChain, UINT SyncInterval, UINT Flags) {
        // 如果渲染队列尚未被 ExecuteCommandLists 捕获，安全放行给游戏，绝不过早初始化触发死锁
        ID3D12CommandQueue* currentQueue = g_CommandQueue.load(std::memory_order_acquire);
        if (!currentQueue) {
            return oPresent(pSwapChain, SyncInterval, Flags);
        }

        if (!g_Device) {
            if (FAILED(pSwapChain->GetDevice(IID_PPV_ARGS(&g_Device)))) {
                return oPresent(pSwapChain, SyncInterval, Flags);
            }

            DXGI_SWAP_CHAIN_DESC desc;
            pSwapChain->GetDesc(&desc);
            g_Hwnd = desc.OutputWindow;
            g_ActualBufferCount = std::clamp(desc.BufferCount, 1u, MAX_FRAME_CONTEXTS);

            // 获取游戏真实后台缓冲区的物理格式 (完美支持 R10G10B10A2_UNORM、B8G8R8A8_UNORM 等)
            ID3D12Resource* pFirstBuffer = nullptr;
            if (SUCCEEDED(pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pFirstBuffer)))) {
                g_ActualRtvFormat = pFirstBuffer->GetDesc().Format;
                pFirstBuffer->Release();
            }

            D3D12_DESCRIPTOR_HEAP_DESC rtvHeapDesc{};
            rtvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
            rtvHeapDesc.NumDescriptors = g_ActualBufferCount;
            rtvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
            g_Device->CreateDescriptorHeap(&rtvHeapDesc, IID_PPV_ARGS(&g_RtvDescriptorHeap));
            g_RtvDescriptorSize = g_Device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

            for (UINT i = 0; i < g_ActualBufferCount; ++i) {
                g_Device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&g_CommandAllocators[i]));
            }
            g_Device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, g_CommandAllocators[0], nullptr, IID_PPV_ARGS(&g_CommandList));
            g_CommandList->Close();

            g_Device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&g_Fence));
            g_FenceEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
            g_CurrentFenceValue = 0;
            for (UINT i = 0; i < MAX_FRAME_CONTEXTS; ++i) {
                g_FrameFenceValues[i] = 0;
            }

            CreateRenderTarget(pSwapChain);

            g_PrimaryCtx = Shadow::CreateContext();
            Shadow::SetCurrentContext(g_PrimaryCtx);
            Shadow::Win32_Init(g_Hwnd);
            Shadow::DX12_Init(g_Device, currentQueue, g_ActualBufferCount, g_ActualRtvFormat);

            g_SecondaryCtx = Shadow::CreateContext(g_PrimaryCtx);
            Shadow::SetCurrentContext(g_SecondaryCtx);
            Shadow::StyleColorsAmethyst();
            Shadow::SetCurrentContext(g_PrimaryCtx);

            g_OriginalWndProc = reinterpret_cast<WNDPROC>(GetWindowLongPtr(g_Hwnd, GWLP_WNDPROC));
            if (WNDPROC prevProc = reinterpret_cast<WNDPROC>(SetWindowLongPtr(g_Hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(WndProcHook)))) {
                g_OriginalWndProc = prevProc;
            }
        }

        if (!g_RenderTargetResources[0]) {
            CreateRenderTarget(pSwapChain);
        }

        if (currentQueue && g_RenderTargetResources[0] && g_PrimaryCtx) {
            IDXGISwapChain3* pSwapChain3 = nullptr;
            pSwapChain->QueryInterface(IID_PPV_ARGS(&pSwapChain3));
            UINT backBufferIdx = pSwapChain3 ? pSwapChain3->GetCurrentBackBufferIndex() : 0;
            if (pSwapChain3) pSwapChain3->Release();

            if (backBufferIdx >= g_ActualBufferCount) {
                backBufferIdx = 0;
            }

            // 单调递增等待当前槽位上一轮的 GPU 工作完成 (绝不死锁)
            if (g_Fence->GetCompletedValue() < g_FrameFenceValues[backBufferIdx]) {
                g_Fence->SetEventOnCompletion(g_FrameFenceValues[backBufferIdx], g_FenceEvent);
                WaitForSingleObject(g_FenceEvent, INFINITE);
            }

            Shadow::ShadowDrawData mergedDrawData{};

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
            Shadow::DX12_NewFrame();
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
            AppendDrawData(mergedDrawData, Shadow::GetDrawData());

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
                Shadow::DX12_NewFrame();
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
                AppendDrawData(mergedDrawData, Shadow::GetDrawData());
            }

            Shadow::SetCurrentContext(g_PrimaryCtx);

            // 录制渲染命令
            ID3D12CommandAllocator* cmdAlloc = g_CommandAllocators[backBufferIdx];
            cmdAlloc->Reset();
            g_CommandList->Reset(cmdAlloc, nullptr);

            D3D12_RESOURCE_BARRIER barrier{};
            barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
            barrier.Transition.pResource = g_RenderTargetResources[backBufferIdx];
            barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
            barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
            barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
            g_CommandList->ResourceBarrier(1, &barrier);

            D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = g_RtvDescriptorHeap->GetCPUDescriptorHandleForHeapStart();
            rtvHandle.ptr += static_cast<SIZE_T>(backBufferIdx) * g_RtvDescriptorSize;
            g_CommandList->OMSetRenderTargets(1, &rtvHandle, FALSE, nullptr);

            // 传入当前严格同步的 backBufferIdx
            Shadow::DX12_RenderDrawData(mergedDrawData.Valid ? &mergedDrawData : nullptr, g_CommandList, backBufferIdx);

            barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
            barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
            g_CommandList->ResourceBarrier(1, &barrier);

            g_CommandList->Close();

            // 动态确保后端队列与当前帧真实的渲染队列绝对一致
            Shadow::g_DX12_CommandQueue = currentQueue;

            // 开启防重入保护，避免自身提交污染队列捕获
            g_SelfExecuteThreadId.store(::GetCurrentThreadId(), std::memory_order_release);
            ID3D12CommandList* ppCommandLists[] = { g_CommandList };
            currentQueue->ExecuteCommandLists(1, ppCommandLists);
            g_SelfExecuteThreadId.store(0, std::memory_order_release);

            // 全局 FenceValue 严格单调递增并记录到槽位
            g_CurrentFenceValue++;
            currentQueue->Signal(g_Fence, g_CurrentFenceValue);
            g_FrameFenceValues[backBufferIdx] = g_CurrentFenceValue;
        }

        return oPresent(pSwapChain, SyncInterval, Flags);
    }

    HRESULT __fastcall hkResizeBuffers(IDXGISwapChain* pSwapChain, UINT BufferCount, UINT Width, UINT Height, DXGI_FORMAT NewFormat, UINT SwapChainFlags) {
        CleanupRenderTarget();
        HRESULT hr = oResizeBuffers(pSwapChain, BufferCount, Width, Height, NewFormat, SwapChainFlags);
        CreateRenderTarget(pSwapChain);
        return hr;
    }

    void HookDX12() {
        WNDCLASSEX wc{ sizeof(WNDCLASSEX), CS_CLASSDC, DefWindowProc, 0L, 0L, GetModuleHandle(nullptr), nullptr, nullptr, nullptr, nullptr, L"TempDX12Window", nullptr };
        RegisterClassEx(&wc);
        HWND hWnd = CreateWindow(wc.lpszClassName, L"", WS_OVERLAPPEDWINDOW, 0, 0, 100, 100, nullptr, nullptr, wc.hInstance, nullptr);

        ID3D12Device* pDummyDevice = nullptr;
        if (FAILED(D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&pDummyDevice)))) {
            DestroyWindow(hWnd);
            UnregisterClass(wc.lpszClassName, wc.hInstance);
            return;
        }

        D3D12_COMMAND_QUEUE_DESC queueDesc{};
        queueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
        ID3D12CommandQueue* pDummyQueue = nullptr;
        if (FAILED(pDummyDevice->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&pDummyQueue))) || !pDummyQueue) {
            pDummyDevice->Release();
            DestroyWindow(hWnd);
            UnregisterClass(wc.lpszClassName, wc.hInstance);
            return;
        }

        IDXGIFactory4* pFactory = nullptr;
        if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&pFactory))) || !pFactory) {
            pDummyQueue->Release();
            pDummyDevice->Release();
            DestroyWindow(hWnd);
            UnregisterClass(wc.lpszClassName, wc.hInstance);
            return;
        }

        DXGI_SWAP_CHAIN_DESC scd{};
        scd.BufferCount = 2;
        scd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        scd.OutputWindow = hWnd;
        scd.SampleDesc.Count = 1;
        scd.Windowed = TRUE;
        scd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;

        IDXGISwapChain* pDummySwapChain = nullptr;
        if (FAILED(pFactory->CreateSwapChain(pDummyQueue, &scd, &pDummySwapChain)) || !pDummySwapChain) {
            pFactory->Release();
            pDummyQueue->Release();
            pDummyDevice->Release();
            DestroyWindow(hWnd);
            UnregisterClass(wc.lpszClassName, wc.hInstance);
            return;
        }

        void** pVMTQueue = *reinterpret_cast<void***>(pDummyQueue);
        void** pVMTSwapChain = *reinterpret_cast<void***>(pDummySwapChain);

        void* targetExecuteCommandLists = pVMTQueue[10];
        void* targetPresent = pVMTSwapChain[8];
        void* targetResizeBuffers = pVMTSwapChain[13];

        bool hookQueueOk = (MH_CreateHook(targetExecuteCommandLists, reinterpret_cast<void*>(&hkExecuteCommandLists), reinterpret_cast<void**>(&oExecuteCommandLists)) == MH_OK);
        bool hookResizeOk = (MH_CreateHook(targetResizeBuffers, reinterpret_cast<void*>(&hkResizeBuffers), reinterpret_cast<void**>(&oResizeBuffers)) == MH_OK);
        bool hookPresentOk = (MH_CreateHook(targetPresent, reinterpret_cast<void*>(&hkPresent), reinterpret_cast<void**>(&oPresent)) == MH_OK);

        pDummySwapChain->Release();
        pFactory->Release();
        pDummyQueue->Release();
        pDummyDevice->Release();
        DestroyWindow(hWnd);
        UnregisterClass(wc.lpszClassName, wc.hInstance);

        if (hookQueueOk) {
            MH_EnableHook(targetExecuteCommandLists);
        }
        if (hookResizeOk) {
            MH_EnableHook(targetResizeBuffers);
        }
        if (hookPresentOk) {
            MH_EnableHook(targetPresent);
        }
    }
} // namespace DX12Hook

DWORD WINAPI InitializationThread(LPVOID lpParam) {
    (void)lpParam;
    if (MH_Initialize() != MH_OK) return 0;
    Shadow::Win32_InstallCursorHooks();
    DX12Hook::HookDX12();
    return 0;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
    if (ul_reason_for_call == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);

        if (HANDLE hThread = CreateThread(nullptr, 0, InitializationThread, hModule, 0, nullptr)) {
            CloseHandle(hThread);
        }
    }

    return TRUE;
}