#define WIN32_LEAN_AND_MEAN
#define VK_NO_PROTOTYPES
#include <windows.h>
#include <vulkan/vulkan.h>
#include <vulkan/vulkan_win32.h>

#include <algorithm>
#include <atomic>
#include <cstring>
#include <mutex>
#include <unordered_map>
#include <vector>
#include <cstdarg>
#include <cstdio>
#include <string_view>

#include "../../external/MinHook/include/MinHook.h"
#include "../../src/Shadow.h"
#include "../../src/Platform_Win32.h"
#include "../../src/Platform_Win32_MinHook.h"
#include "../../src/Backend_Vulkan.h"
#include "../../src/Shadow_Demo.h"
#include "../../examples/legacy/Example_Nav.h"
#include "../../misc/fonts/CangErShuYuanTi_W03.h"

namespace VulkanHook {
    void LogDebug(const char* fmt, ...) {
        char buf[512]{};
        va_list args;
        va_start(args, fmt);
        vsnprintf(buf, sizeof(buf) - 1, fmt, args);
        va_end(args);
        OutputDebugStringA(buf);
    }

    // 菜单开闭与交互配置
    constexpr int TOGGLE_MENU_KEY = VK_F1;
    constexpr float MENU_FADE_SPEED = 5.0f;
    constexpr float MIN_VISIBLE_ALPHA = 0.001f;
    constexpr int32_t FONT_SIZE_DEFAULT = 24;
    constexpr size_t MAX_ICDS = 4;
    constexpr uint32_t MAX_SETUP_FAILURES = 5;
    constexpr int SUBOPTIMAL_PRESENTS_LIMIT = 30;

    std::atomic<bool> g_ShowMenu{ true };
    float g_CurrentAlpha = 0.0f;
    HWND g_Hwnd = nullptr;
    WNDPROC g_OriginalWndProc = nullptr;

    constexpr int TOGGLE_SECONDARY_MENU_KEY = VK_F2;
    std::atomic<bool> g_ShowSecondaryMenu{ true };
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

    enum HookId {
        kGetDeviceQueue,
        kGetDeviceQueue2,
        kCreateSwapchainKHR,
        kDestroySwapchainKHR,
        kAcquireNextImageKHR,
        kAcquireNextImage2KHR,
        kQueuePresentKHR,
        kDestroyDevice,
        kHookCount
    };

    constexpr const char* kHookNames[kHookCount] = {
        "vkGetDeviceQueue",
        "vkGetDeviceQueue2",
        "vkCreateSwapchainKHR",
        "vkDestroySwapchainKHR",
        "vkAcquireNextImageKHR",
        "vkAcquireNextImage2KHR",
        "vkQueuePresentKHR",
        "vkDestroyDevice"
    };

    struct DeviceFunctions {
        PFN_vkDestroyDevice             vkDestroyDevice = nullptr;
        PFN_vkGetDeviceQueue            vkGetDeviceQueue = nullptr;
        PFN_vkQueueWaitIdle             vkQueueWaitIdle = nullptr;
        PFN_vkCreateRenderPass          vkCreateRenderPass = nullptr;
        PFN_vkDestroyRenderPass         vkDestroyRenderPass = nullptr;
        PFN_vkCreateImageView           vkCreateImageView = nullptr;
        PFN_vkDestroyImageView          vkDestroyImageView = nullptr;
        PFN_vkCreateFramebuffer         vkCreateFramebuffer = nullptr;
        PFN_vkDestroyFramebuffer        vkDestroyFramebuffer = nullptr;
        PFN_vkCreateCommandPool         vkCreateCommandPool = nullptr;
        PFN_vkDestroyCommandPool        vkDestroyCommandPool = nullptr;
        PFN_vkAllocateCommandBuffers    vkAllocateCommandBuffers = nullptr;
        PFN_vkCreateFence               vkCreateFence = nullptr;
        PFN_vkDestroyFence              vkDestroyFence = nullptr;
        PFN_vkWaitForFences             vkWaitForFences = nullptr;
        PFN_vkResetFences               vkResetFences = nullptr;
        PFN_vkCreateSemaphore           vkCreateSemaphore = nullptr;
        PFN_vkDestroySemaphore          vkDestroySemaphore = nullptr;
        PFN_vkBeginCommandBuffer        vkBeginCommandBuffer = nullptr;
        PFN_vkEndCommandBuffer          vkEndCommandBuffer = nullptr;
        PFN_vkResetCommandBuffer        vkResetCommandBuffer = nullptr;
        PFN_vkCmdBeginRenderPass        vkCmdBeginRenderPass = nullptr;
        PFN_vkCmdEndRenderPass          vkCmdEndRenderPass = nullptr;
        PFN_vkQueueSubmit               vkQueueSubmit = nullptr;
        PFN_vkGetSwapchainImagesKHR     vkGetSwapchainImagesKHR = nullptr;

        void Load(PFN_vkGetDeviceProcAddr getProcAddr, VkDevice device) {
#define LOAD_DEV_FN(name) name = reinterpret_cast<PFN_##name>(getProcAddr(device, #name));
            LOAD_DEV_FN(vkDestroyDevice);
            LOAD_DEV_FN(vkGetDeviceQueue);
            LOAD_DEV_FN(vkQueueWaitIdle);
            LOAD_DEV_FN(vkCreateRenderPass);
            LOAD_DEV_FN(vkDestroyRenderPass);
            LOAD_DEV_FN(vkCreateImageView);
            LOAD_DEV_FN(vkDestroyImageView);
            LOAD_DEV_FN(vkCreateFramebuffer);
            LOAD_DEV_FN(vkDestroyFramebuffer);
            LOAD_DEV_FN(vkCreateCommandPool);
            LOAD_DEV_FN(vkDestroyCommandPool);
            LOAD_DEV_FN(vkAllocateCommandBuffers);
            LOAD_DEV_FN(vkCreateFence);
            LOAD_DEV_FN(vkDestroyFence);
            LOAD_DEV_FN(vkWaitForFences);
            LOAD_DEV_FN(vkResetFences);
            LOAD_DEV_FN(vkCreateSemaphore);
            LOAD_DEV_FN(vkDestroySemaphore);
            LOAD_DEV_FN(vkBeginCommandBuffer);
            LOAD_DEV_FN(vkEndCommandBuffer);
            LOAD_DEV_FN(vkResetCommandBuffer);
            LOAD_DEV_FN(vkCmdBeginRenderPass);
            LOAD_DEV_FN(vkCmdEndRenderPass);
            LOAD_DEV_FN(vkQueueSubmit);
            LOAD_DEV_FN(vkGetSwapchainImagesKHR);
#undef LOAD_DEV_FN
        }
    };

    struct Icd {
        VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
        VkDevice dummyDevice = VK_NULL_HANDLE;
        DeviceFunctions fn;
        void* targets[kHookCount]{};
        void* originals[kHookCount]{};
    };

    struct SwapchainInfo {
        VkDevice device = VK_NULL_HANDLE;
        VkFormat format = VK_FORMAT_UNDEFINED;
        VkExtent2D extent{};
        HWND window = nullptr;
    };

    struct QueueInfo {
        VkDevice device = VK_NULL_HANDLE;
        uint32_t family = UINT32_MAX;
    };

    struct FrameRing {
        VkCommandBuffer commandBuffer = VK_NULL_HANDLE;
        VkFence fence = VK_NULL_HANDLE;
        bool pending = false;
    };

    struct VulkanState {
        VkDevice device = VK_NULL_HANDLE;
        VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
        DeviceFunctions fn;
        VkQueue queue = VK_NULL_HANDLE;
        uint32_t family = 0;
        VkFormat format = VK_FORMAT_UNDEFINED;
        uint32_t imageCount = 0;
        VkRenderPass renderPass = VK_NULL_HANDLE;
        VkCommandPool commandPool = VK_NULL_HANDLE;
        std::vector<FrameRing> frames;
        uint32_t frameIndex = 0;

        bool shadowReady = false;

        VkSwapchainKHR swapchain = VK_NULL_HANDLE;
        VkExtent2D extent{};
        std::vector<VkImage> images;
        std::vector<VkImageView> views;
        std::vector<VkFramebuffer> framebuffers;
        std::vector<VkSemaphore> semaphores;
    };

    HMODULE g_VulkanModule = nullptr;
    PFN_vkGetInstanceProcAddr g_GetInstanceProcAddr = nullptr;
    PFN_vkGetDeviceProcAddr g_GetDeviceProcAddr = nullptr;
    VkInstance g_Instance = VK_NULL_HANDLE;

    PFN_vkDestroyInstance g_vkDestroyInstance = nullptr;
    PFN_vkEnumeratePhysicalDevices g_vkEnumeratePhysicalDevices = nullptr;
    PFN_vkGetPhysicalDeviceProperties g_vkGetPhysicalDeviceProperties = nullptr;
    PFN_vkGetPhysicalDeviceQueueFamilyProperties g_vkGetPhysicalDeviceQueueFamilyProperties = nullptr;
    PFN_vkEnumerateDeviceExtensionProperties g_vkEnumerateDeviceExtensionProperties = nullptr;
    PFN_vkCreateDevice g_vkCreateDevice = nullptr;

    PFN_vkCreateDevice g_oCreateDevice = nullptr;
    PFN_vkCreateWin32SurfaceKHR g_oCreateWin32SurfaceKHR = nullptr;
    PFN_vkDestroySurfaceKHR g_oDestroySurfaceKHR = nullptr;

    std::vector<Icd> g_Icds;
    std::mutex g_Mutex;
    std::unordered_map<VkSwapchainKHR, SwapchainInfo> g_Swapchains;
    std::unordered_map<VkQueue, QueueInfo> g_Queues;
    std::unordered_map<VkDevice, VkPhysicalDevice> g_Devices;
    std::unordered_map<VkDevice, size_t> g_DeviceIcd;
    std::unordered_map<VkSurfaceKHR, HWND> g_Surfaces;

    VulkanState g_Renderer;
    uint32_t g_SetupFailures = 0;

    // -------------------------------------------------------------------------
    // 窗口查找与 WndProc Hook
    // -------------------------------------------------------------------------
    struct WindowSearchCtx {
        DWORD pid;
        uint32_t targetW;
        uint32_t targetH;
        HWND bestExact;
        HWND bestFallback;
    };

    BOOL CALLBACK EnumWindowsProc(HWND hwnd, LPARAM lParam) {
        auto* ctx = reinterpret_cast<WindowSearchCtx*>(lParam);
        DWORD pid = 0;
        GetWindowThreadProcessId(hwnd, &pid);
        if (pid != ctx->pid) return TRUE;
        if (!IsWindowVisible(hwnd) || IsIconic(hwnd) || GetWindow(hwnd, GW_OWNER) != nullptr) return TRUE;

        RECT r{};
        if (!GetClientRect(hwnd, &r)) return TRUE;
        uint32_t w = static_cast<uint32_t>(std::max<LONG>(0, r.right - r.left));
        uint32_t h = static_cast<uint32_t>(std::max<LONG>(0, r.bottom - r.top));
        if (w == 0 || h == 0) return TRUE;

        if (!ctx->bestFallback) {
            ctx->bestFallback = hwnd;
        }
        if (ctx->targetW > 0 && ctx->targetH > 0 && w == ctx->targetW && h == ctx->targetH) {
            ctx->bestExact = hwnd;
            return FALSE;
        }
        return TRUE;
    }

    HWND FindProcessWindow(uint32_t targetW = 0, uint32_t targetH = 0) {
        WindowSearchCtx ctx{ GetCurrentProcessId(), targetW, targetH, nullptr, nullptr };
        EnumWindows(EnumWindowsProc, reinterpret_cast<LPARAM>(&ctx));
        return ctx.bestExact ? ctx.bestExact : ctx.bestFallback;
    }

    LRESULT APIENTRY WndProcHook(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
        DispatchWin32GlobalHotkeys(hwnd, uMsg, wParam, lParam);

        const bool assigningHotkey = IsAnyContextAssigningHotkey();

        if (uMsg == WM_KEYDOWN && wParam == TOGGLE_MENU_KEY && !assigningHotkey) {
            bool isFirstPress = ((HIWORD(lParam) & KF_REPEAT) == 0);
            if (isFirstPress) {
                g_ShowMenu.store(!g_ShowMenu.load(std::memory_order_relaxed), std::memory_order_relaxed);
            }
        }
        if (uMsg == WM_KEYDOWN && wParam == TOGGLE_SECONDARY_MENU_KEY && !assigningHotkey) {
            bool isFirstPress = ((HIWORD(lParam) & KF_REPEAT) == 0);
            if (isFirstPress) {
                g_ShowSecondaryMenu.store(!g_ShowSecondaryMenu.load(std::memory_order_relaxed), std::memory_order_relaxed);
            }
        }

        const bool primaryVisible = g_ShowMenu.load(std::memory_order_relaxed) || g_CurrentAlpha > MIN_VISIBLE_ALPHA;
        const bool secondaryVisible = g_ShowSecondaryMenu.load(std::memory_order_relaxed) || g_SecondaryAlpha > MIN_VISIBLE_ALPHA;

        if (primaryVisible || secondaryVisible) {
            if (uMsg == WM_SETCURSOR) {
                Shadow::GuiContext* prev = Shadow::GetCurrentContext();
                bool handled = false;
                if (g_PrimaryCtx && primaryVisible &&
                    (g_PrimaryCtx->HoveredWindowId != 0 || !g_PrimaryCtx->ActivePopups.empty())) {
                    Shadow::SetCurrentContext(g_PrimaryCtx);
                    handled = Shadow::Win32_Input(hwnd, uMsg, wParam, lParam) != 0;
                }
                if (!handled && g_SecondaryCtx && secondaryVisible) {
                    Shadow::SetCurrentContext(g_SecondaryCtx);
                    handled = Shadow::Win32_Input(hwnd, uMsg, wParam, lParam) != 0;
                }
                if (!handled && g_PrimaryCtx && primaryVisible) {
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

    void UnbindWindow() {
        if (g_Hwnd && g_OriginalWndProc) {
            if (IsWindow(g_Hwnd)) {
                SetWindowLongPtr(g_Hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(g_OriginalWndProc));
            }
            g_OriginalWndProc = nullptr;
            g_Hwnd = nullptr;
        }
    }

    bool BindWindow(HWND window) {
        if (!window || !IsWindow(window)) return false;
        if (g_Hwnd == window && g_OriginalWndProc != nullptr) return true;
        UnbindWindow();
        g_Hwnd = window;
        g_OriginalWndProc = reinterpret_cast<WNDPROC>(SetWindowLongPtr(g_Hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(WndProcHook)));
        return g_OriginalWndProc != nullptr;
    }

    // -------------------------------------------------------------------------
    // ICD 查找与无层驱动函数调度（不依赖 SEH）
    // -------------------------------------------------------------------------
    size_t IcdForDevice(VkDevice device) {
        {
            std::lock_guard<std::mutex> lock(g_Mutex);
            auto it = g_DeviceIcd.find(device);
            if (it != g_DeviceIcd.end()) {
                return it->second;
            }
        }

        size_t match = 0;
        if (g_Icds.size() > 1) {
            void* targets[kHookCount]{};
            for (int i = 0; i < kHookCount; ++i) {
                targets[i] = reinterpret_cast<void*>(g_GetDeviceProcAddr(device, kHookNames[i]));
            }
            while (match < g_Icds.size() && !std::equal(targets, targets + kHookCount, g_Icds[match].targets)) {
                ++match;
            }
            if (match >= g_Icds.size()) {
                match = 0;
            }
        }

        std::lock_guard<std::mutex> lock(g_Mutex);
        g_DeviceIcd[device] = match;
        return match;
    }

    DeviceFunctions DeviceFunctionsFor(VkDevice device) {
        DeviceFunctions fn;
        fn.Load(g_GetDeviceProcAddr, device);
        return fn;
    }

    PFN_vkVoidFunction ShadowVulkanLoader(const char* name, void* userData) {
        if (name && std::string_view(name).rfind("vkGetPhysicalDevice", 0) == 0) {
            if (g_Instance) {
                return g_GetInstanceProcAddr(g_Instance, name);
            }
            return nullptr;
        }
        if (userData) {
            if (PFN_vkVoidFunction fn = g_GetDeviceProcAddr(static_cast<VkDevice>(userData), name)) {
                return fn;
            }
        }
        if (g_Instance) {
            if (PFN_vkVoidFunction fn = g_GetInstanceProcAddr(g_Instance, name)) {
                return fn;
            }
        }
        return nullptr;
    }

    // -------------------------------------------------------------------------
    // 渲染管线资源管理与逐帧渲染
    // -------------------------------------------------------------------------
    void WaitForFrames() {
        VulkanState& r = g_Renderer;
        for (FrameRing& frame : r.frames) {
            if (frame.pending && frame.fence) {
                r.fn.vkWaitForFences(r.device, 1, &frame.fence, VK_TRUE, UINT64_MAX);
                frame.pending = false;
            }
        }
    }

    void ReleaseSwapchainResources() {
        VulkanState& r = g_Renderer;
        if (r.swapchain == VK_NULL_HANDLE) return;
        WaitForFrames();
        for (VkSemaphore sem : r.semaphores) {
            if (sem) r.fn.vkDestroySemaphore(r.device, sem, nullptr);
        }
        for (VkFramebuffer fb : r.framebuffers) {
            if (fb) r.fn.vkDestroyFramebuffer(r.device, fb, nullptr);
        }
        for (VkImageView view : r.views) {
            if (view) r.fn.vkDestroyImageView(r.device, view, nullptr);
        }
        r.semaphores.clear();
        r.framebuffers.clear();
        r.views.clear();
        r.images.clear();
        r.swapchain = VK_NULL_HANDLE;
    }

    void Teardown() {
        VulkanState& r = g_Renderer;
        if (r.device == VK_NULL_HANDLE) return;

        WaitForFrames();
        if (r.queue && r.fn.vkQueueWaitIdle) {
            r.fn.vkQueueWaitIdle(r.queue);
        }
        ReleaseSwapchainResources();

        if (r.shadowReady) {
            if (g_PrimaryCtx) {
                Shadow::SetCurrentContext(g_PrimaryCtx);
            }
            Shadow::Vulkan_Shutdown();
            Shadow::Win32_Shutdown();
            Shadow::DestroyContext(g_SecondaryCtx);
            g_SecondaryCtx = nullptr;
            Shadow::DestroyContext(g_PrimaryCtx);
            g_PrimaryCtx = nullptr;
            r.shadowReady = false;
        }

        UnbindWindow();

        for (VkSemaphore sem : r.semaphores) {
            if (sem) r.fn.vkDestroySemaphore(r.device, sem, nullptr);
        }
        for (FrameRing& frame : r.frames) {
            if (frame.fence) r.fn.vkDestroyFence(r.device, frame.fence, nullptr);
        }
        if (r.commandPool) r.fn.vkDestroyCommandPool(r.device, r.commandPool, nullptr);
        if (r.renderPass) r.fn.vkDestroyRenderPass(r.device, r.renderPass, nullptr);

        g_Renderer = VulkanState{};
    }

    uint32_t FindQueueFamily(VkDevice device, VkQueue queue, VkPhysicalDevice physicalDevice, const DeviceFunctions& fn) {
        uint32_t count = 0;
        g_vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &count, nullptr);
        std::vector<VkQueueFamilyProperties> families(count);
        g_vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &count, families.data());

        uint32_t fallback = UINT32_MAX;
        for (uint32_t family = 0; family < count; ++family) {
            if (!(families[family].queueFlags & VK_QUEUE_GRAPHICS_BIT) || families[family].queueCount == 0) continue;
            if (fallback == UINT32_MAX) fallback = family;
            VkQueue candidate = VK_NULL_HANDLE;
            fn.vkGetDeviceQueue(device, family, 0, &candidate);
            if (candidate == queue) return family;
        }
        return fallback;
    }

    bool CreateDeviceResources(
        VkDevice device,
        VkQueue queue,
        uint32_t family,
        VkPhysicalDevice physicalDevice,
        VkFormat format,
        uint32_t imageCount,
        HWND window)
    {
        VulkanState& r = g_Renderer;
        r.device = device;
        r.physicalDevice = physicalDevice;
        r.fn = DeviceFunctionsFor(device);
        r.queue = queue;
        r.family = family;
        r.format = format;
        r.imageCount = imageCount;

        VkAttachmentDescription attachment{};
        attachment.format = format;
        attachment.samples = VK_SAMPLE_COUNT_1_BIT;
        attachment.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
        attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        attachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        attachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        attachment.initialLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        attachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

        VkAttachmentReference colorRef{ 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };

        VkSubpassDescription subpass{};
        subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
        subpass.colorAttachmentCount = 1;
        subpass.pColorAttachments = &colorRef;

        VkSubpassDependency deps[2]{};
        deps[0].srcSubpass = VK_SUBPASS_EXTERNAL;
        deps[0].dstSubpass = 0;
        deps[0].srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        deps[0].dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        deps[0].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        deps[0].dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

        deps[1].srcSubpass = 0;
        deps[1].dstSubpass = VK_SUBPASS_EXTERNAL;
        deps[1].srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        deps[1].dstStageMask = VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT;
        deps[1].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        deps[1].dstAccessMask = 0;

        VkRenderPassCreateInfo rpInfo{};
        rpInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
        rpInfo.attachmentCount = 1;
        rpInfo.pAttachments = &attachment;
        rpInfo.subpassCount = 1;
        rpInfo.pSubpasses = &subpass;
        rpInfo.dependencyCount = 2;
        rpInfo.pDependencies = deps;
        VkResult res = r.fn.vkCreateRenderPass(device, &rpInfo, nullptr, &r.renderPass);
        if (res != VK_SUCCESS) {
            LogDebug("[ShadowVulkan] vkCreateRenderPass failed: %d\n", static_cast<int>(res));
            return false;
        }

        VkCommandPoolCreateInfo cpInfo{};
        cpInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
        cpInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        cpInfo.queueFamilyIndex = family;
        res = r.fn.vkCreateCommandPool(device, &cpInfo, nullptr, &r.commandPool);
        if (res != VK_SUCCESS) {
            LogDebug("[ShadowVulkan] vkCreateCommandPool failed: %d\n", static_cast<int>(res));
            return false;
        }

        r.frames.resize(imageCount);
        std::vector<VkCommandBuffer> cmdBuffers(imageCount, VK_NULL_HANDLE);
        VkCommandBufferAllocateInfo allocInfo{};
        allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        allocInfo.commandPool = r.commandPool;
        allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        allocInfo.commandBufferCount = imageCount;
        res = r.fn.vkAllocateCommandBuffers(device, &allocInfo, cmdBuffers.data());
        if (res != VK_SUCCESS) {
            LogDebug("[ShadowVulkan] vkAllocateCommandBuffers failed: %d\n", static_cast<int>(res));
            return false;
        }

        VkFenceCreateInfo fenceInfo{};
        fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;

        for (uint32_t i = 0; i < imageCount; ++i) {
            r.frames[i].commandBuffer = cmdBuffers[i];
            res = r.fn.vkCreateFence(device, &fenceInfo, nullptr, &r.frames[i].fence);
            if (res != VK_SUCCESS) {
                LogDebug("[ShadowVulkan] vkCreateFence failed: %d\n", static_cast<int>(res));
                return false;
            }
        }

        if (!BindWindow(window)) {
            LogDebug("[ShadowVulkan] BindWindow failed: hwnd=%p\n", window);
            return false;
        }

        Shadow::VK_SetLogCallback([](const char* msg) { OutputDebugStringA(msg); });
        if (!g_PrimaryCtx) {
            g_PrimaryCtx = Shadow::CreateContext();
        }
        Shadow::SetCurrentContext(g_PrimaryCtx);
        Shadow::Win32_Init(window);

        r.shadowReady = Shadow::Vulkan_Init(
            g_Instance,
            physicalDevice,
            device,
            queue,
            family,
            r.renderPass,
            imageCount,
            format,
            &ShadowVulkanLoader,
            device
        );
        if (!r.shadowReady) {
            Shadow::Win32_Shutdown();
            Shadow::DestroyContext(g_SecondaryCtx);
            g_SecondaryCtx = nullptr;
            Shadow::DestroyContext(g_PrimaryCtx);
            g_PrimaryCtx = nullptr;
            LogDebug("[ShadowVulkan] Shadow::Vulkan_Init failed\n");
        }
        else {
            if (!g_SecondaryCtx) {
                g_SecondaryCtx = Shadow::CreateContext(g_PrimaryCtx);
                Shadow::SetCurrentContext(g_SecondaryCtx);
                Shadow::StyleColorsAmethyst();
                Shadow::SetCurrentContext(g_PrimaryCtx);
            }
            else {
                Shadow::CopyBackendBindings(g_SecondaryCtx, g_PrimaryCtx);
            }
        }

        return r.shadowReady;
    }

    bool CreateSwapchainResources(VkSwapchainKHR swapchain, VkExtent2D extent) {
        VulkanState& r = g_Renderer;
        uint32_t count = 0;
        if (r.fn.vkGetSwapchainImagesKHR(r.device, swapchain, &count, nullptr) != VK_SUCCESS || count == 0) {
            return false;
        }
        std::vector<VkImage> images(count);
        if (r.fn.vkGetSwapchainImagesKHR(r.device, swapchain, &count, images.data()) != VK_SUCCESS) {
            return false;
        }

        r.swapchain = swapchain;
        r.extent = extent;
        r.images = std::move(images);
        r.views.resize(count, VK_NULL_HANDLE);
        r.framebuffers.resize(count, VK_NULL_HANDLE);
        r.semaphores.resize(count, VK_NULL_HANDLE);

        VkSemaphoreCreateInfo semInfo{};
        semInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

        for (uint32_t i = 0; i < count; ++i) {
            VkImageViewCreateInfo viewInfo{};
            viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
            viewInfo.image = r.images[i];
            viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
            viewInfo.format = r.format;
            viewInfo.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
            if (r.fn.vkCreateImageView(r.device, &viewInfo, nullptr, &r.views[i]) != VK_SUCCESS) {
                return false;
            }

            VkFramebufferCreateInfo fbInfo{};
            fbInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
            fbInfo.renderPass = r.renderPass;
            fbInfo.attachmentCount = 1;
            fbInfo.pAttachments = &r.views[i];
            fbInfo.width = extent.width;
            fbInfo.height = extent.height;
            fbInfo.layers = 1;
            if (r.fn.vkCreateFramebuffer(r.device, &fbInfo, nullptr, &r.framebuffers[i]) != VK_SUCCESS) {
                return false;
            }

            if (r.fn.vkCreateSemaphore(r.device, &semInfo, nullptr, &r.semaphores[i]) != VK_SUCCESS) {
                return false;
            }
        }
        return true;
    }

    VkExtent2D WindowExtent(HWND window) {
        RECT rect{};
        if (window && GetClientRect(window, &rect)) {
            return {
                static_cast<uint32_t>(std::max<LONG>(rect.right - rect.left, 1)),
                static_cast<uint32_t>(std::max<LONG>(rect.bottom - rect.top, 1))
            };
        }
        return { 1, 1 };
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
            Shadow::Text("Independent Vulkan Context");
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

    bool Setup(VkDevice device, VkQueue queue, VkSwapchainKHR swapchain) {
        SwapchainInfo swapchainInfo{};
        QueueInfo queueInfo{};
        VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
        {
            std::lock_guard<std::mutex> lock(g_Mutex);
            auto scIt = g_Swapchains.find(swapchain);
            if (scIt != g_Swapchains.end()) swapchainInfo = scIt->second;
            auto qIt = g_Queues.find(queue);
            if (qIt != g_Queues.end()) queueInfo = qIt->second;
            auto dIt = g_Devices.find(device);
            if (dIt != g_Devices.end()) physicalDevice = dIt->second;
        }

        if (physicalDevice == VK_NULL_HANDLE) {
            physicalDevice = g_Icds[IcdForDevice(device)].physicalDevice;
        }
        if (physicalDevice == VK_NULL_HANDLE || swapchainInfo.format == VK_FORMAT_UNDEFINED) {
            LogDebug("[ShadowVulkan] Setup aborted: pd=%p format=%d\n", physicalDevice, static_cast<int>(swapchainInfo.format));
            ++g_SetupFailures;
            return false;
        }

        if (!swapchainInfo.window || !IsWindow(swapchainInfo.window)) {
            swapchainInfo.window = FindProcessWindow(swapchainInfo.extent.width, swapchainInfo.extent.height);
        }
        if (!swapchainInfo.window) {
            LogDebug("[ShadowVulkan] Setup aborted: FindProcessWindow returned null\n");
            ++g_SetupFailures;
            return false;
        }
        if (swapchainInfo.extent.width == 0 || swapchainInfo.extent.height == 0) {
            swapchainInfo.extent = WindowExtent(swapchainInfo.window);
        }

        DeviceFunctions fn = DeviceFunctionsFor(device);
        uint32_t imageCount = 0;
        VkResult res = fn.vkGetSwapchainImagesKHR(device, swapchain, &imageCount, nullptr);
        if (res != VK_SUCCESS || imageCount == 0) {
            LogDebug("[ShadowVulkan] vkGetSwapchainImagesKHR failed: res=%d count=%u\n", static_cast<int>(res), imageCount);
            ++g_SetupFailures;
            return false;
        }
        imageCount = std::clamp<uint32_t>(imageCount, 2u, Shadow::VK_MAX_FRAME_CONTEXTS);

        VulkanState& r = g_Renderer;
        if (r.device && (r.device != device || r.queue != queue || r.format != swapchainInfo.format || r.imageCount != imageCount)) {
            Teardown();
        }
        ReleaseSwapchainResources();

        if (!r.device) {
            uint32_t family = (queueInfo.family != UINT32_MAX) ? queueInfo.family : FindQueueFamily(device, queue, physicalDevice, fn);
            if (family == UINT32_MAX || !CreateDeviceResources(device, queue, family, physicalDevice, swapchainInfo.format, imageCount, swapchainInfo.window)) {
                Teardown();
                ++g_SetupFailures;
                return false;
            }
        }
        else if (!BindWindow(swapchainInfo.window)) {
            LogDebug("[ShadowVulkan] BindWindow failed on reuse\n");
            ++g_SetupFailures;
            return false;
        }
        else if (Shadow::g_Win32_Hwnd != swapchainInfo.window) {
            if (g_PrimaryCtx) {
                Shadow::SetCurrentContext(g_PrimaryCtx);
            }
            Shadow::Win32_Init(swapchainInfo.window);
            if (g_SecondaryCtx && g_PrimaryCtx) {
                Shadow::CopyBackendBindings(g_SecondaryCtx, g_PrimaryCtx);
            }
        }

        if (!CreateSwapchainResources(swapchain, swapchainInfo.extent)) {
            LogDebug("[ShadowVulkan] CreateSwapchainResources failed\n");
            ReleaseSwapchainResources();
            ++g_SetupFailures;
            return false;
        }

        LogDebug("[ShadowVulkan] Setup succeeded: hwnd=%p extent=%ux%u format=%d images=%u\n",
            swapchainInfo.window, swapchainInfo.extent.width, swapchainInfo.extent.height,
            static_cast<int>(swapchainInfo.format), imageCount);
        g_SetupFailures = 0;
        return true;
    }

    const VkPresentInfoKHR* Render(VkQueue queue, VkDevice device, const VkPresentInfoKHR* info, VkPresentInfoKHR& patched) {
        VkSwapchainKHR swapchain = info->pSwapchains[0];
        uint32_t imageIndex = info->pImageIndices[0];
        VulkanState& r = g_Renderer;

        if (r.swapchain != swapchain || r.device != device || r.queue != queue) {
            if (g_SetupFailures >= MAX_SETUP_FAILURES || !Setup(device, queue, swapchain)) {
                return info;
            }
        }
        if (imageIndex >= r.framebuffers.size() || imageIndex >= r.semaphores.size() || !r.shadowReady || !g_PrimaryCtx) {
            return info;
        }

        FrameRing& frame = r.frames[r.frameIndex];
        if (frame.pending) {
            r.fn.vkWaitForFences(device, 1, &frame.fence, VK_TRUE, UINT64_MAX);
            frame.pending = false;
        }
        r.fn.vkResetFences(device, 1, &frame.fence);

        Shadow::ShadowDrawData mergedDrawData{};

        const bool primaryVisible = g_ShowMenu.load(std::memory_order_relaxed) || g_CurrentAlpha > MIN_VISIBLE_ALPHA;
        const bool secondaryHovered = g_SecondaryCtx && (g_ShowSecondaryMenu.load(std::memory_order_relaxed) || g_SecondaryAlpha > MIN_VISIBLE_ALPHA) &&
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
        Shadow::Vulkan_NewFrame();
        Shadow::NewFrame();
        Shadow::UpdateAllHotkeyStates();

        float dt = Shadow::GetIO().DeltaTime;
        if (g_ShowMenu.load(std::memory_order_relaxed)) {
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
            // Example_Nav::DrawGUI();

            Shadow::PopTextPixelSnap();
            Shadow::PopFont();
        }

        Shadow::PopStyleVar();
        Shadow::Render();
        AppendDrawData(mergedDrawData, Shadow::GetDrawData());

        // ---- 上下文 2：独立辅助面板 ----
        if (g_SecondaryCtx) {
            Shadow::SetCurrentContext(g_SecondaryCtx);
            const bool secondaryVisible = g_ShowSecondaryMenu.load(std::memory_order_relaxed) || g_SecondaryAlpha > MIN_VISIBLE_ALPHA;
            if (secondaryVisible && (!primaryVisible || secondaryHovered)) {
                Shadow::GetIO().ConfigFlags &= ~Shadow::ShadowConfigFlags_NoMouseCursorChange;
            }
            else {
                Shadow::GetIO().ConfigFlags |= Shadow::ShadowConfigFlags_NoMouseCursorChange;
            }

            Shadow::Win32_NewFrame();
            Shadow::Vulkan_NewFrame();
            Shadow::NewFrame();
            Shadow::UpdateAllHotkeyStates();

            float dt2 = Shadow::GetIO().DeltaTime;
            if (g_ShowSecondaryMenu.load(std::memory_order_relaxed)) {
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

        VkCommandBufferBeginInfo beginInfo{};
        beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        r.fn.vkResetCommandBuffer(frame.commandBuffer, 0);
        if (r.fn.vkBeginCommandBuffer(frame.commandBuffer, &beginInfo) != VK_SUCCESS) {
            return info;
        }

        Shadow::ShadowDrawData* drawData = mergedDrawData.Valid ? &mergedDrawData : nullptr;

        // 在 RenderPass 之外无阻塞录制字体/纹理上传命令
        Shadow::Vulkan_RecordUploads(drawData, frame.commandBuffer, r.frameIndex);

        VkRenderPassBeginInfo rpInfo{};
        rpInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        rpInfo.renderPass = r.renderPass;
        rpInfo.framebuffer = r.framebuffers[imageIndex];
        rpInfo.renderArea.extent = r.extent;
        r.fn.vkCmdBeginRenderPass(frame.commandBuffer, &rpInfo, VK_SUBPASS_CONTENTS_INLINE);

        Shadow::Vulkan_RenderDrawData(drawData, frame.commandBuffer, r.frameIndex);

        r.fn.vkCmdEndRenderPass(frame.commandBuffer);
        if (r.fn.vkEndCommandBuffer(frame.commandBuffer) != VK_SUCCESS) {
            return info;
        }

        uint32_t waitCount = (info->pWaitSemaphores && info->waitSemaphoreCount > 0) ? info->waitSemaphoreCount : 0;
        std::vector<VkPipelineStageFlags> waitStages(waitCount, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT);
        VkSubmitInfo submit{};
        submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submit.waitSemaphoreCount = waitCount;
        submit.pWaitSemaphores = (waitCount > 0) ? info->pWaitSemaphores : nullptr;
        submit.pWaitDstStageMask = (waitCount > 0) ? waitStages.data() : nullptr;
        submit.commandBufferCount = 1;
        submit.pCommandBuffers = &frame.commandBuffer;
        submit.signalSemaphoreCount = 1;
        submit.pSignalSemaphores = &r.semaphores[imageIndex];

        VkResult submitRes = r.fn.vkQueueSubmit(queue, 1, &submit, frame.fence);
        if (submitRes != VK_SUCCESS) {
            LogDebug("[ShadowVulkan] vkQueueSubmit failed: %d\n", static_cast<int>(submitRes));
            return info;
        }

        static bool s_LoggedFirstSubmit = false;
        if (!s_LoggedFirstSubmit) {
            s_LoggedFirstSubmit = true;
            LogDebug("[ShadowVulkan] First frame submitted: display=%.0fx%.0f cmdLists=%zu\n",
                drawData ? drawData->DisplaySize.x : 0.0f,
                drawData ? drawData->DisplaySize.y : 0.0f,
                drawData ? drawData->CmdLists.size() : 0);
        }

        frame.pending = true;
        r.frameIndex = (r.frameIndex + 1) % static_cast<uint32_t>(r.frames.size());

        patched = *info;
        patched.waitSemaphoreCount = 1;
        patched.pWaitSemaphores = &r.semaphores[imageIndex];
        return &patched;
    }

    // -------------------------------------------------------------------------
    // Vulkan Hook 回调实现
    // -------------------------------------------------------------------------
    VkDevice DeviceForQueue(VkQueue queue, VkSwapchainKHR swapchain) {
        std::lock_guard<std::mutex> lock(g_Mutex);
        auto qIt = g_Queues.find(queue);
        if (qIt != g_Queues.end()) return qIt->second.device;
        auto scIt = g_Swapchains.find(swapchain);
        if (scIt == g_Swapchains.end()) return VK_NULL_HANDLE;
        g_Queues[queue] = { scIt->second.device, UINT32_MAX };
        return scIt->second.device;
    }

    bool FormatKnown(VkSwapchainKHR swapchain) {
        std::lock_guard<std::mutex> lock(g_Mutex);
        auto it = g_Swapchains.find(swapchain);
        return it != g_Swapchains.end() && it->second.format != VK_FORMAT_UNDEFINED;
    }

    void RecordQueue(size_t icd, VkDevice device, uint32_t family, VkQueue queue) {
        if (!queue) return;
        std::lock_guard<std::mutex> lock(g_Mutex);
        g_Queues[queue] = { device, family };
        g_DeviceIcd[device] = icd;
    }

    void OnSwapchainCreated(size_t icd, VkDevice device, const VkSwapchainCreateInfoKHR& info, VkSwapchainKHR swapchain) {
        HWND window = nullptr;
        {
            std::lock_guard<std::mutex> lock(g_Mutex);
            auto sIt = g_Surfaces.find(info.surface);
            if (sIt != g_Surfaces.end()) {
                window = sIt->second;
            }
        }
        if (!window) {
            window = FindProcessWindow(info.imageExtent.width, info.imageExtent.height);
        }

        std::lock_guard<std::mutex> lock(g_Mutex);
        g_DeviceIcd[device] = icd;
        g_Swapchains[swapchain] = { device, info.imageFormat, info.imageExtent, window };
        g_SetupFailures = 0;
    }

    void OnSwapchainDestroyed(VkSwapchainKHR swapchain) {
        if (swapchain != VK_NULL_HANDLE && g_Renderer.swapchain == swapchain) {
            ReleaseSwapchainResources();
        }
        std::lock_guard<std::mutex> lock(g_Mutex);
        g_Swapchains.erase(swapchain);
    }

    void OnImageAcquired(size_t icd, VkDevice device, VkSwapchainKHR swapchain) {
        std::lock_guard<std::mutex> lock(g_Mutex);
        g_DeviceIcd[device] = icd;
        g_Swapchains[swapchain].device = device;
    }

    void OnDeviceDestroyed(VkDevice device) {
        if (g_Renderer.device == device) {
            Teardown();
        }
        std::lock_guard<std::mutex> lock(g_Mutex);
        g_Devices.erase(device);
        g_DeviceIcd.erase(device);
        for (auto it = g_Queues.begin(); it != g_Queues.end();) {
            it = (it->second.device == device) ? g_Queues.erase(it) : std::next(it);
        }
        for (auto it = g_Swapchains.begin(); it != g_Swapchains.end();) {
            it = (it->second.device == device) ? g_Swapchains.erase(it) : std::next(it);
        }
    }

    template <typename Fn>
    Fn Original(size_t icd, HookId id) {
        return reinterpret_cast<Fn>(g_Icds[icd].originals[id]);
    }

    template <size_t N>
    struct IcdHooks {
        static void VKAPI_CALL GetDeviceQueue(VkDevice device, uint32_t family, uint32_t index, VkQueue* queue) {
            Original<PFN_vkGetDeviceQueue>(N, kGetDeviceQueue)(device, family, index, queue);
            if (queue) RecordQueue(N, device, family, *queue);
        }

        static void VKAPI_CALL GetDeviceQueue2(VkDevice device, const VkDeviceQueueInfo2* info, VkQueue* queue) {
            Original<PFN_vkGetDeviceQueue2>(N, kGetDeviceQueue2)(device, info, queue);
            if (queue && info) RecordQueue(N, device, info->queueFamilyIndex, *queue);
        }

        static VkResult VKAPI_CALL CreateSwapchainKHR(
            VkDevice device,
            const VkSwapchainCreateInfoKHR* info,
            const VkAllocationCallbacks* allocator,
            VkSwapchainKHR* swapchain)
        {
            auto create = Original<PFN_vkCreateSwapchainKHR>(N, kCreateSwapchainKHR);
            VkSwapchainCreateInfoKHR drawable{};
            if (info) {
                drawable = *info;
                drawable.imageUsage |= VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
            }
            VkResult result = create(device, info ? &drawable : nullptr, allocator, swapchain);
            if (result == VK_SUCCESS && info && swapchain) {
                OnSwapchainCreated(N, device, drawable, *swapchain);
            }
            return result;
        }

        static void VKAPI_CALL DestroySwapchainKHR(VkDevice device, VkSwapchainKHR swapchain, const VkAllocationCallbacks* allocator) {
            OnSwapchainDestroyed(swapchain);
            Original<PFN_vkDestroySwapchainKHR>(N, kDestroySwapchainKHR)(device, swapchain, allocator);
        }

        static VkResult VKAPI_CALL AcquireNextImageKHR(
            VkDevice device,
            VkSwapchainKHR swapchain,
            uint64_t timeout,
            VkSemaphore semaphore,
            VkFence fence,
            uint32_t* index)
        {
            OnImageAcquired(N, device, swapchain);
            return Original<PFN_vkAcquireNextImageKHR>(N, kAcquireNextImageKHR)(device, swapchain, timeout, semaphore, fence, index);
        }

        static VkResult VKAPI_CALL AcquireNextImage2KHR(
            VkDevice device,
            const VkAcquireNextImageInfoKHR* info,
            uint32_t* index)
        {
            if (info) OnImageAcquired(N, device, info->swapchain);
            return Original<PFN_vkAcquireNextImage2KHR>(N, kAcquireNextImage2KHR)(device, info, index);
        }

        static VkResult VKAPI_CALL QueuePresentKHR(VkQueue queue, const VkPresentInfoKHR* info) {
            const VkPresentInfoKHR* forward = info;
            VkPresentInfoKHR patched{};
            bool unknownFormat = false;
            bool outOfDate = false;

            if (info && info->swapchainCount > 0 && info->pSwapchains && info->pImageIndices) {
                VkSwapchainKHR swapchain = info->pSwapchains[0];
                VkDevice device = DeviceForQueue(queue, swapchain);
                if (device != VK_NULL_HANDLE) {
                    {
                        std::lock_guard<std::mutex> lock(g_Mutex);
                        g_DeviceIcd[device] = N;
                    }
                    if (FormatKnown(swapchain)) {
                        forward = Render(queue, device, info, patched);
                    }
                    else {
                        // 运行时注入且交换链早于 Hook 创建时，引导宿主重建交换链以获取精确 Format 与 Extent
                        static VkSwapchainKHR s_ReportedSwapchain = VK_NULL_HANDLE;
                        static int s_SuboptimalCount = 0;
                        if (s_ReportedSwapchain != swapchain) {
                            s_ReportedSwapchain = swapchain;
                            s_SuboptimalCount = 0;
                        }
                        unknownFormat = true;
                        outOfDate = (++s_SuboptimalCount > SUBOPTIMAL_PRESENTS_LIMIT);
                    }
                }
            }

            VkResult result = Original<PFN_vkQueuePresentKHR>(N, kQueuePresentKHR)(queue, forward);
            if (unknownFormat && (result == VK_SUCCESS || result == VK_SUBOPTIMAL_KHR)) {
                VkResult recreate = outOfDate ? VK_ERROR_OUT_OF_DATE_KHR : VK_SUBOPTIMAL_KHR;
                if (info->pResults && info->pResults[0] >= VK_SUCCESS) {
                    info->pResults[0] = recreate;
                }
                return recreate;
            }
            return result;
        }

        static void VKAPI_CALL DestroyDevice(VkDevice device, const VkAllocationCallbacks* allocator) {
            OnDeviceDestroyed(device);
            Original<PFN_vkDestroyDevice>(N, kDestroyDevice)(device, allocator);
        }

        static void* const* Detours() {
            static void* const table[kHookCount] = {
                reinterpret_cast<void*>(GetDeviceQueue),
                reinterpret_cast<void*>(GetDeviceQueue2),
                reinterpret_cast<void*>(CreateSwapchainKHR),
                reinterpret_cast<void*>(DestroySwapchainKHR),
                reinterpret_cast<void*>(AcquireNextImageKHR),
                reinterpret_cast<void*>(AcquireNextImage2KHR),
                reinterpret_cast<void*>(QueuePresentKHR),
                reinterpret_cast<void*>(DestroyDevice)
            };
            return table;
        }
    };

    void* const* DetourTable(size_t icd) {
        switch (icd) {
        case 0: return IcdHooks<0>::Detours();
        case 1: return IcdHooks<1>::Detours();
        case 2: return IcdHooks<2>::Detours();
        default: return IcdHooks<3>::Detours();
        }
    }

    VkResult VKAPI_CALL hkCreateDevice(
        VkPhysicalDevice physicalDevice,
        const VkDeviceCreateInfo* info,
        const VkAllocationCallbacks* allocator,
        VkDevice* device)
    {
        VkResult result = g_oCreateDevice(physicalDevice, info, allocator, device);
        if (result == VK_SUCCESS && device) {
            std::lock_guard<std::mutex> lock(g_Mutex);
            g_Devices[*device] = physicalDevice;
        }
        return result;
    }

    VkResult VKAPI_CALL hkCreateWin32SurfaceKHR(
        VkInstance instance,
        const VkWin32SurfaceCreateInfoKHR* info,
        const VkAllocationCallbacks* allocator,
        VkSurfaceKHR* surface)
    {
        VkResult result = g_oCreateWin32SurfaceKHR(instance, info, allocator, surface);
        if (result == VK_SUCCESS && info && surface) {
            std::lock_guard<std::mutex> lock(g_Mutex);
            g_Surfaces[*surface] = info->hwnd;
        }
        return result;
    }

    void VKAPI_CALL hkDestroySurfaceKHR(VkInstance instance, VkSurfaceKHR surface, const VkAllocationCallbacks* allocator) {
        {
            std::lock_guard<std::mutex> lock(g_Mutex);
            g_Surfaces.erase(surface);
        }
        g_oDestroySurfaceKHR(instance, surface, allocator);
    }

    bool SupportsSwapchain(VkPhysicalDevice physicalDevice) {
        uint32_t count = 0;
        g_vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &count, nullptr);
        std::vector<VkExtensionProperties> extensions(count);
        g_vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &count, extensions.data());
        for (const auto& ext : extensions) {
            if (strcmp(ext.extensionName, VK_KHR_SWAPCHAIN_EXTENSION_NAME) == 0) {
                return true;
            }
        }
        return false;
    }

    VkDevice CreateDummyDevice(VkPhysicalDevice physicalDevice) {
        if (!SupportsSwapchain(physicalDevice)) return VK_NULL_HANDLE;

        uint32_t count = 0;
        g_vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &count, nullptr);
        std::vector<VkQueueFamilyProperties> families(count);
        g_vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &count, families.data());

        uint32_t family = 0;
        while (family < count && !(families[family].queueFlags & VK_QUEUE_GRAPHICS_BIT)) {
            ++family;
        }
        if (family == count) return VK_NULL_HANDLE;

        float priority = 1.0f;
        VkDeviceQueueCreateInfo queueInfo{};
        queueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queueInfo.queueFamilyIndex = family;
        queueInfo.queueCount = 1;
        queueInfo.pQueuePriorities = &priority;

        const char* extensions[] = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };
        VkDeviceCreateInfo devInfo{};
        devInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        devInfo.queueCreateInfoCount = 1;
        devInfo.pQueueCreateInfos = &queueInfo;
        devInfo.enabledExtensionCount = 1;
        devInfo.ppEnabledExtensionNames = extensions;

        VkDevice device = VK_NULL_HANDLE;
        if (g_vkCreateDevice(physicalDevice, &devInfo, nullptr, &device) != VK_SUCCESS) {
            return VK_NULL_HANDLE;
        }
        return device;
    }

    bool HookVulkan() {
        g_VulkanModule = LoadLibraryW(L"vulkan-1.dll");
        if (!g_VulkanModule) return false;

        g_GetInstanceProcAddr = reinterpret_cast<PFN_vkGetInstanceProcAddr>(GetProcAddress(g_VulkanModule, "vkGetInstanceProcAddr"));
        g_GetDeviceProcAddr = reinterpret_cast<PFN_vkGetDeviceProcAddr>(GetProcAddress(g_VulkanModule, "vkGetDeviceProcAddr"));
        if (!g_GetInstanceProcAddr || !g_GetDeviceProcAddr) return false;

        auto createInstance = reinterpret_cast<PFN_vkCreateInstance>(g_GetInstanceProcAddr(VK_NULL_HANDLE, "vkCreateInstance"));
        if (!createInstance) return false;

        VkApplicationInfo appInfo{};
        appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
        appInfo.pApplicationName = "ShadowVulkan";
        appInfo.apiVersion = VK_API_VERSION_1_0;

        const char* instanceExts[] = {
            VK_KHR_SURFACE_EXTENSION_NAME,
            VK_KHR_WIN32_SURFACE_EXTENSION_NAME
        };

        VkInstanceCreateInfo instInfo{};
        instInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        instInfo.pApplicationInfo = &appInfo;
        instInfo.enabledExtensionCount = 2;
        instInfo.ppEnabledExtensionNames = instanceExts;

        if (createInstance(&instInfo, nullptr, &g_Instance) != VK_SUCCESS) {
            return false;
        }

        g_vkDestroyInstance = reinterpret_cast<PFN_vkDestroyInstance>(g_GetInstanceProcAddr(g_Instance, "vkDestroyInstance"));
        g_vkEnumeratePhysicalDevices = reinterpret_cast<PFN_vkEnumeratePhysicalDevices>(g_GetInstanceProcAddr(g_Instance, "vkEnumeratePhysicalDevices"));
        g_vkGetPhysicalDeviceProperties = reinterpret_cast<PFN_vkGetPhysicalDeviceProperties>(g_GetInstanceProcAddr(g_Instance, "vkGetPhysicalDeviceProperties"));
        g_vkGetPhysicalDeviceQueueFamilyProperties = reinterpret_cast<PFN_vkGetPhysicalDeviceQueueFamilyProperties>(g_GetInstanceProcAddr(g_Instance, "vkGetPhysicalDeviceQueueFamilyProperties"));
        g_vkEnumerateDeviceExtensionProperties = reinterpret_cast<PFN_vkEnumerateDeviceExtensionProperties>(g_GetInstanceProcAddr(g_Instance, "vkEnumerateDeviceExtensionProperties"));
        g_vkCreateDevice = reinterpret_cast<PFN_vkCreateDevice>(g_GetInstanceProcAddr(g_Instance, "vkCreateDevice"));

        if (!g_vkDestroyInstance || !g_vkEnumeratePhysicalDevices ||
            !g_vkGetPhysicalDeviceQueueFamilyProperties || !g_vkEnumerateDeviceExtensionProperties || !g_vkCreateDevice) {
            return false;
        }

        uint32_t gpuCount = 0;
        g_vkEnumeratePhysicalDevices(g_Instance, &gpuCount, nullptr);
        std::vector<VkPhysicalDevice> gpus(gpuCount);
        g_vkEnumeratePhysicalDevices(g_Instance, &gpuCount, gpus.data());

        for (VkPhysicalDevice pd : gpus) {
            Icd icd;
            icd.physicalDevice = pd;
            icd.dummyDevice = CreateDummyDevice(pd);
            if (icd.dummyDevice == VK_NULL_HANDLE) continue;

            icd.fn.Load(g_GetDeviceProcAddr, icd.dummyDevice);

            for (int i = 0; i < kHookCount; ++i) {
                icd.targets[i] = reinterpret_cast<void*>(g_GetDeviceProcAddr(icd.dummyDevice, kHookNames[i]));
            }

            if (icd.fn.vkDestroyDevice) {
                icd.fn.vkDestroyDevice(icd.dummyDevice, nullptr);
                icd.dummyDevice = VK_NULL_HANDLE;
            }

            bool duplicate = false;
            for (Icd& existing : g_Icds) {
                if (std::equal(icd.targets, icd.targets + kHookCount, existing.targets)) {
                    if (g_vkGetPhysicalDeviceProperties) {
                        VkPhysicalDeviceProperties existingProps{};
                        VkPhysicalDeviceProperties newProps{};
                        g_vkGetPhysicalDeviceProperties(existing.physicalDevice, &existingProps);
                        g_vkGetPhysicalDeviceProperties(pd, &newProps);
                        if (existingProps.deviceType != VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU &&
                            newProps.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
                            existing.physicalDevice = pd;
                        }
                    }
                    duplicate = true;
                    break;
                }
            }
            if (duplicate) continue;

            if (g_Icds.size() >= MAX_ICDS) {
                continue;
            }

            g_Icds.push_back(icd);
        }

        if (g_Icds.empty()) return false;

        bool hooked = false;
        for (size_t n = 0; n < g_Icds.size(); ++n) {
            Icd& icd = g_Icds[n];
            for (int i = 0; i < kHookCount; ++i) {
                if (!icd.targets[i]) continue;
                for (size_t m = 0; m < n; ++m) {
                    if (g_Icds[m].targets[i] == icd.targets[i]) {
                        icd.originals[i] = g_Icds[m].originals[i];
                        break;
                    }
                }
                if (!icd.originals[i]) {
                    if (MH_CreateHook(icd.targets[i], DetourTable(n)[i], &icd.originals[i]) == MH_OK) {
                        MH_EnableHook(icd.targets[i]);
                        hooked = true;
                    }
                }
            }
        }

        if (void* target = reinterpret_cast<void*>(g_GetInstanceProcAddr(g_Instance, "vkCreateDevice"))) {
            if (MH_CreateHook(target, reinterpret_cast<void*>(&hkCreateDevice), reinterpret_cast<void**>(&g_oCreateDevice)) == MH_OK) {
                MH_EnableHook(target);
            }
        }
        if (void* target = reinterpret_cast<void*>(g_GetInstanceProcAddr(g_Instance, "vkCreateWin32SurfaceKHR"))) {
            if (MH_CreateHook(target, reinterpret_cast<void*>(&hkCreateWin32SurfaceKHR), reinterpret_cast<void**>(&g_oCreateWin32SurfaceKHR)) == MH_OK) {
                MH_EnableHook(target);
            }
        }
        if (void* target = reinterpret_cast<void*>(g_GetInstanceProcAddr(g_Instance, "vkDestroySurfaceKHR"))) {
            if (MH_CreateHook(target, reinterpret_cast<void*>(&hkDestroySurfaceKHR), reinterpret_cast<void**>(&g_oDestroySurfaceKHR)) == MH_OK) {
                MH_EnableHook(target);
            }
        }

        return hooked;
    }

    void ShutdownVulkanHook() {
        Teardown();

        for (Icd& icd : g_Icds) {
            if (icd.dummyDevice && icd.fn.vkDestroyDevice) {
                icd.fn.vkDestroyDevice(icd.dummyDevice, nullptr);
            }
        }
        g_Icds.clear();

        if (g_Instance && g_vkDestroyInstance) {
            g_vkDestroyInstance(g_Instance, nullptr);
            g_Instance = VK_NULL_HANDLE;
        }

        std::lock_guard<std::mutex> lock(g_Mutex);
        g_Swapchains.clear();
        g_Queues.clear();
        g_Devices.clear();
        g_DeviceIcd.clear();
        g_Surfaces.clear();

        if (g_VulkanModule) {
            FreeLibrary(g_VulkanModule);
            g_VulkanModule = nullptr;
        }
    }
} // namespace VulkanHook

DWORD WINAPI InitializationThread(LPVOID lpParam) {
    if (MH_Initialize() != MH_OK) return 0;
    Shadow::Win32_InstallCursorHooks();
    VulkanHook::HookVulkan();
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