#pragma once
#include "Shadow.h"
#include "../misc/textures/Shadow_Titlebar.h"
#if defined(_WIN32)
#include <intrin.h>
#if defined(SHADOW_USE_UE_NATIVE)
#if !defined(_WINDOWS_)
#include "Windows/WindowsHWrapper.h"
#endif
#elif !defined(_WINDOWS_)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
#endif

namespace Shadow {
    // DrawList 圆角矩形自适应演示配置常量
    constexpr float ROUNDED_RECT_DEMO_PADDING_X = 16.0f;
    constexpr float ROUNDED_RECT_DEMO_PADDING_Y = 10.0f;
    constexpr float ROUNDED_RECT_DEMO_MIN_WIDTH = 90.0f;
    constexpr float ROUNDED_RECT_DEMO_MIN_HEIGHT = 44.0f;
    constexpr float ROUNDED_RECT_DEMO_ITEM_SPACING_X = 12.0f;
    constexpr float ROUNDED_RECT_DEMO_ITEM_SPACING_Y = 10.0f;
    constexpr float ROUNDED_RECT_DEMO_DEFAULT_ROUNDING = 12.0f;
    constexpr float ROUNDED_RECT_DEMO_MAX_ROUNDING = 30.0f;
    constexpr float ROUNDED_RECT_DEMO_DEFAULT_THICKNESS = 2.0f;
    constexpr float ROUNDED_RECT_DEMO_MAX_THICKNESS = 8.0f;

    // 全局 Demo 窗口伽马配置常量
    constexpr float GLOBAL_GAMMA_MIN = 0.1f;
    constexpr float GLOBAL_GAMMA_MAX = 5.0f;
    constexpr float GLOBAL_GAMMA_STEP = 0.01f;
    constexpr float GLOBAL_GAMMA_DEFAULT = 1.0f;

    constexpr float GAMMA_DEMO_MIN = 0.1f;
    constexpr float GAMMA_DEMO_MAX = 5.0f;
    constexpr float GAMMA_DEMO_STEP = 0.01f;
    constexpr float GAMMA_DEMO_DEFAULT = 2.2f;
    constexpr float GAMMA_DEMO_PREVIEW_WIDTH = 120.0f;
    constexpr float GAMMA_DEMO_PREVIEW_HEIGHT = 40.0f;

    inline std::string_view GetBackendRendererName(BackendRenderer renderer) {
        switch (renderer) {
        case BackendRenderer::Dumper7: return "Dumper-7";
        case BackendRenderer::Native:  return "Unreal Native";
        case BackendRenderer::DX9:     return "DirectX 9";
        case BackendRenderer::DX11:    return "DirectX 11";
        case BackendRenderer::DX12:    return "DirectX 12";
        case BackendRenderer::Vulkan:  return "Vulkan";
        default:                       return "None";
        }
    }

    inline std::string_view GetBackendPlatformName(BackendPlatform platform) {
        switch (platform) {
        case BackendPlatform::Win32: return "Win32";
        default:                     return "None";
        }
    }

    constexpr float SHADOW_DEMO_PI = 3.14159265358979323846f;
    constexpr float SHADOW_DEMO_TAU = 6.28318530717958647692f;

    inline Color DemoLerpColor(const Color& a, const Color& b, float t) noexcept {
        t = std::clamp(t, 0.0f, 1.0f);
        return {
            a.r + (b.r - a.r) * t,
            a.g + (b.g - a.g) * t,
            a.b + (b.b - a.b) * t,
            a.a + (b.a - a.a) * t
        };
    }

    inline Color DemoColorFromHSV(float h, float s, float v, float a = 1.0f) noexcept {
        float r = 1.f, g = 1.f, b = 1.f;
        Shadow::HSVtoRGB(h - std::floor(h), std::clamp(s, 0.f, 1.f), std::clamp(v, 0.f, 1.f), r, g, b);
        return { r, g, b, a };
    }

    inline void DemoAddCircleOutline(ShadowDrawList* dl, Vec2 center, float radius, Color col, int segments = 32, float thickness = 1.5f) {
        if (!dl || radius <= 0.0f || segments < 3) return;
        for (int i = 0; i < segments; ++i) {
            float a0 = (static_cast<float>(i) / static_cast<float>(segments)) * SHADOW_DEMO_TAU;
            float a1 = (static_cast<float>(i + 1) / static_cast<float>(segments)) * SHADOW_DEMO_TAU;
            Vec2 p0 = { center.x + std::cos(a0) * radius, center.y + std::sin(a0) * radius };
            Vec2 p1 = { center.x + std::cos(a1) * radius, center.y + std::sin(a1) * radius };
            dl->AddLine(p0, p1, col, thickness);
        }
    }

    inline void DemoAddArcOutline(ShadowDrawList* dl, Vec2 center, float radius, float startAngleRad, float endAngleRad, Color col, float thickness = 2.0f, int segments = 32) {
        if (!dl || radius <= 0.0f || segments < 1) return;
        float span = endAngleRad - startAngleRad;
        if (std::abs(span) < 0.0001f) return;
        for (int i = 0; i < segments; ++i) {
            float t0 = static_cast<float>(i) / static_cast<float>(segments);
            float t1 = static_cast<float>(i + 1) / static_cast<float>(segments);
            float a0 = startAngleRad + span * t0;
            float a1 = startAngleRad + span * t1;
            Vec2 p0 = { center.x + std::cos(a0) * radius, center.y + std::sin(a0) * radius };
            Vec2 p1 = { center.x + std::cos(a1) * radius, center.y + std::sin(a1) * radius };
            dl->AddLine(p0, p1, col, thickness);
        }
    }

    inline void DemoAddArcRibbonFilled(ShadowDrawList* dl, Vec2 center, float innerRadius, float outerRadius, float startAngleRad, float endAngleRad, Color col, int segments = 36, bool roundedCaps = false) {
        if (!dl || outerRadius <= innerRadius || segments < 1) return;
        float span = endAngleRad - startAngleRad;
        if (std::abs(span) < 0.0001f) return;

        for (int i = 0; i < segments; ++i) {
            float t0 = static_cast<float>(i) / static_cast<float>(segments);
            float t1 = static_cast<float>(i + 1) / static_cast<float>(segments);
            float a0 = startAngleRad + span * t0;
            float a1 = startAngleRad + span * t1;

            Vec2 in0 = { center.x + std::cos(a0) * innerRadius, center.y + std::sin(a0) * innerRadius };
            Vec2 out0 = { center.x + std::cos(a0) * outerRadius, center.y + std::sin(a0) * outerRadius };
            Vec2 in1 = { center.x + std::cos(a1) * innerRadius, center.y + std::sin(a1) * innerRadius };
            Vec2 out1 = { center.x + std::cos(a1) * outerRadius, center.y + std::sin(a1) * outerRadius };

            dl->AddTriangleFilled(in0, out0, out1, col);
            dl->AddTriangleFilled(in0, out1, in1, col);
        }

        if (roundedCaps) {
            float midR = (innerRadius + outerRadius) * 0.5f;
            float capR = (outerRadius - innerRadius) * 0.5f;
            dl->AddCircleFilled({ center.x + std::cos(startAngleRad) * midR, center.y + std::sin(startAngleRad) * midR }, capR, col);
            dl->AddCircleFilled({ center.x + std::cos(endAngleRad) * midR, center.y + std::sin(endAngleRad) * midR }, capR, col);
        }
    }

    inline void DemoAddPieSectorFilled(ShadowDrawList* dl, Vec2 center, float radius, float startAngleRad, float endAngleRad, Color col, int segments = 24) {
        if (!dl || radius <= 0.0f || segments < 1) return;
        float span = endAngleRad - startAngleRad;
        for (int i = 0; i < segments; ++i) {
            float a0 = startAngleRad + span * (static_cast<float>(i) / static_cast<float>(segments));
            float a1 = startAngleRad + span * (static_cast<float>(i + 1) / static_cast<float>(segments));
            Vec2 p0 = { center.x + std::cos(a0) * radius, center.y + std::sin(a0) * radius };
            Vec2 p1 = { center.x + std::cos(a1) * radius, center.y + std::sin(a1) * radius };
            dl->AddTriangleFilled(center, p0, p1, col);
        }
    }

    inline Vec2 DemoEvalBezierCubic(Vec2 p0, Vec2 p1, Vec2 p2, Vec2 p3, float t) noexcept {
        float u = 1.0f - t;
        float u2 = u * u;
        float t2 = t * t;
        return {
            u2 * u * p0.x + 3.0f * u2 * t * p1.x + 3.0f * u * t2 * p2.x + t2 * t * p3.x,
            u2 * u * p0.y + 3.0f * u2 * t * p1.y + 3.0f * u * t2 * p2.y + t2 * t * p3.y
        };
    }

    inline float DemoEvalCubicBezierEasingY(float x1, float y1, float x2, float y2, float targetX) noexcept {
        targetX = std::clamp(targetX, 0.0f, 1.0f);
        float lo = 0.0f;
        float hi = 1.0f;
        float u = targetX;
        for (int i = 0; i < 12; ++i) {
            u = 0.5f * (lo + hi);
            float inv = 1.0f - u;
            float x = 3.0f * inv * inv * u * x1 + 3.0f * inv * u * u * x2 + u * u * u;
            if (x < targetX) lo = u;
            else hi = u;
        }
        float inv = 1.0f - u;
        return 3.0f * inv * inv * u * y1 + 3.0f * inv * u * u * y2 + u * u * u;
    }

    inline void DemoAddBezierCubic(ShadowDrawList* dl, Vec2 p0, Vec2 p1, Vec2 p2, Vec2 p3, Color col, float thickness = 2.0f, int segments = 32) {
        if (!dl || segments < 1) return;
        Vec2 prev = p0;
        for (int i = 1; i <= segments; ++i) {
            float t = static_cast<float>(i) / static_cast<float>(segments);
            Vec2 cur = DemoEvalBezierCubic(p0, p1, p2, p3, t);
            dl->AddLine(prev, cur, col, thickness);
            prev = cur;
        }
    }

    inline void DemoAddGrid(ShadowDrawList* dl, Vec2 pos, Vec2 size, float step, Color col, float thickness = 1.0f) {
        if (!dl || step <= 2.0f) return;
        for (float x = pos.x + step; x < pos.x + size.x; x += step) {
            dl->AddLine({ x, pos.y }, { x, pos.y + size.y }, col, thickness);
        }
        for (float y = pos.y + step; y < pos.y + size.y; y += step) {
            dl->AddLine({ pos.x, y }, { pos.x + size.x, y }, col, thickness);
        }
    }

    struct DemoCanvasStroke {
        std::vector<Vec2> points;
        Color color = { 0.3f, 0.85f, 1.0f, 1.0f };
        float thickness = 3.0f;
    };

    struct DemoParticle {
        Vec2 relPos = { 0.f, 0.f };
        Vec2 vel = { 0.f, 0.f };
        float radius = 4.0f;
        float hue = 0.0f;
    };

    struct DemoSnakeState {
        int mode = 0; // 0: 自动寻食, 1: 跟随鼠标, 2: 李萨如路径
        int segmentCount = 24;
        float headRadius = 9.0f;
        float moveSpeed = 165.0f;
        bool rainbowMode = true;
        bool showPathGuide = true;
        Color customHeadColor = { 0.2f, 0.9f, 0.6f, 1.0f };
        Color customTailColor = { 0.1f, 0.3f, 0.9f, 1.0f };

        bool initialized = false;
        Vec2 headRelPos = { 100.f, 90.f };
        float headingAngle = 0.0f;
        Vec2 foodRelPos = { 240.f, 110.f };
        int eatenCount = 0;
        uint32_t rngState = 0x13579BDFu;
        std::vector<Vec2> segments;

        float NextRand01() noexcept {
            rngState ^= rngState << 13;
            rngState ^= rngState >> 17;
            rngState ^= rngState << 5;
            return static_cast<float>(rngState & 0x00FFFFFFu) / static_cast<float>(0x01000000u);
        }
    };

    struct DrawListAnimDemoState {
        bool anim_paused = false;
        float anim_speed = 1.0f;
        double anim_time = 0.0;

        DemoSnakeState snake;

        std::vector<DemoParticle> particles;
        bool particles_initialized = false;
        float particle_speed = 1.0f;
        float particle_gravity = 40.0f;

        bool bezier_animate_ctrl = true;
        bool bezier_show_decasteljau = true;
        int bezier_easing_preset = 0;
        float bezier_t_manual = 0.5f;
        float bezier_thickness = 2.5f;

        std::vector<DemoCanvasStroke> canvas_strokes;
        bool canvas_is_drawing = false;
        Color canvas_brush_color = { 0.25f, 0.85f, 1.0f, 1.0f };
        float canvas_brush_thickness = 3.0f;
        bool canvas_show_grid = true;
        bool canvas_snap_grid = false;
    };

    constexpr int PERF_HISTORY_SAMPLES = 60;
    constexpr double PERF_SAMPLE_INTERVAL_SEC = 1.0;

    struct CpuPerformanceState {
        bool hardware_initialized = false;
        bool paused = false;

        // 静态硬件规格
        std::string cpu_name = "Unknown CPU";
        uint32_t socket_count = 1;
        uint32_t physical_cores = 1;
        uint32_t logical_processors = 1;
        bool virtualization_enabled = false;
        float base_speed_ghz = 0.0f;
        uint64_t l1_cache_bytes = 0;
        uint64_t l2_cache_bytes = 0;
        uint64_t l3_cache_bytes = 0;

        // 实时动态指标
        float total_utilization = 0.0f;
        float current_speed_ghz = 0.0f;
        uint32_t process_count = 0;
        uint32_t thread_count = 0;
        uint32_t handle_count = 0;
        uint64_t uptime_ms = 0;

        // 每线程 60 秒使用率历史（外层为线程索引，内层为固定 60 个样本，最新在末尾）
        std::vector<std::deque<float>> thread_histories;
        std::vector<float> thread_current_usage;

        // 采样增量基准
        struct RawCoreTime {
            int64_t idle = 0;
            int64_t kernel = 0;
            int64_t user = 0;
        };
        std::vector<RawCoreTime> prev_core_times;
        bool has_prev_core_sample = false;
        bool has_first_live_sample = false;
        double last_sample_time = -10.0;
        float grid_scroll_phase = 0.0f;

#if defined(_WIN32)
        HMODULE mod_ntdll = nullptr;
        HMODULE mod_powrprof = nullptr;
        HMODULE mod_pdh = nullptr;
        void* pdh_query = nullptr;
        void* pdh_perf_counter = nullptr;
        bool pdh_primed = false;

        ~CpuPerformanceState() {
            if (pdh_query && mod_pdh) {
                using PfnPdhCloseQuery = LONG(WINAPI*)(void*);
                auto pClose = reinterpret_cast<PfnPdhCloseQuery>(GetProcAddress(mod_pdh, "PdhCloseQuery"));
                if (pClose) {
                    pClose(pdh_query);
                }
                pdh_query = nullptr;
                pdh_perf_counter = nullptr;
            }
        }
#endif
    };

    inline std::string FormatCacheSizeTaskMgr(uint64_t bytes) {
        if (bytes == 0) return "N/A";
        if (bytes >= 1024ULL * 1024ULL) {
            return std::format("{:.1f} MB", static_cast<double>(bytes) / (1024.0 * 1024.0));
        }
        return std::format("{:.0f} KB", static_cast<double>(bytes) / 1024.0);
    }

    inline std::string FormatUptimeTaskMgr(uint64_t ms) {
        uint64_t total_sec = ms / 1000ULL;
        uint64_t days = total_sec / 86400ULL;
        uint64_t hours = (total_sec % 86400ULL) / 3600ULL;
        uint64_t mins = (total_sec % 3600ULL) / 60ULL;
        uint64_t secs = total_sec % 60ULL;
        return std::format("{}:{:02}:{:02}:{:02}", days, hours, mins, secs);
    }

    inline void InitCpuHardwareInfo(CpuPerformanceState& perf) {
        if (perf.hardware_initialized) return;
        perf.hardware_initialized = true;

#if defined(_WIN32)
        // 1. CPU 品牌字符串 (CPUID 0x80000002 ~ 0x80000004)
        int cpuInfo[4] = { 0 };
        __cpuid(cpuInfo, static_cast<int>(0x80000000u));
        unsigned int maxExtId = static_cast<unsigned int>(cpuInfo[0]);
        if (maxExtId >= 0x80000004u) {
            char brand[49] = { 0 };
            __cpuid(reinterpret_cast<int*>(brand), static_cast<int>(0x80000002u));
            __cpuid(reinterpret_cast<int*>(brand + 16), static_cast<int>(0x80000003u));
            __cpuid(reinterpret_cast<int*>(brand + 32), static_cast<int>(0x80000004u));
            std::string name(brand);
            size_t first = name.find_first_not_of(' ');
            size_t last = name.find_last_not_of(" \0", std::string::npos, 2);
            if (first != std::string::npos && last != std::string::npos) {
                perf.cpu_name = name.substr(first, last - first + 1);
            }
            else if (!name.empty()) {
                perf.cpu_name = name;
            }
        }

        // 2. 插槽、物理核心、逻辑处理器、L1/L2/L3 缓存大小
        DWORD bufLen = 0;
        GetLogicalProcessorInformationEx(RelationAll, nullptr, &bufLen);
        if (bufLen > 0) {
            std::vector<uint8_t> buffer(bufLen);
            if (GetLogicalProcessorInformationEx(RelationAll, reinterpret_cast<PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX>(buffer.data()), &bufLen)) {
                uint32_t sockets = 0;
                uint32_t cores = 0;
                uint32_t logical = 0;
                uint64_t l1 = 0, l2 = 0, l3 = 0;

                DWORD offset = 0;
                while (offset < bufLen) {
                    auto* info = reinterpret_cast<PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX>(buffer.data() + offset);
                    if (info->Relationship == RelationProcessorPackage) {
                        sockets++;
                    }
                    else if (info->Relationship == RelationProcessorCore) {
                        cores++;
                        for (WORD g = 0; g < info->Processor.GroupCount; ++g) {
                            logical += static_cast<uint32_t>(std::popcount(static_cast<uint64_t>(info->Processor.GroupMask[g].Mask)));
                        }
                    }
                    else if (info->Relationship == RelationCache) {
                        if (info->Cache.Level == 1) l1 += info->Cache.CacheSize;
                        else if (info->Cache.Level == 2) l2 += info->Cache.CacheSize;
                        else if (info->Cache.Level == 3) l3 += info->Cache.CacheSize;
                    }
                    offset += info->Size;
                }

                perf.socket_count = std::max(1u, sockets);
                perf.physical_cores = std::max(1u, cores);
                perf.logical_processors = std::max(1u, logical);
                perf.l1_cache_bytes = l1;
                perf.l2_cache_bytes = l2;
                perf.l3_cache_bytes = l3;
            }
        }
        else {
            SYSTEM_INFO sysInfo{};
            GetSystemInfo(&sysInfo);
            perf.logical_processors = std::max(1u, static_cast<uint32_t>(sysInfo.dwNumberOfProcessors));
            perf.physical_cores = perf.logical_processors;
        }

        // 3. 虚拟化状态 (PF_VIRT_FIRMWARE_ENABLED = 21)
        constexpr DWORD SHADOW_PF_VIRT_FIRMWARE_ENABLED = 21;
        perf.virtualization_enabled = (IsProcessorFeaturePresent(SHADOW_PF_VIRT_FIRMWARE_ENABLED) != FALSE);

        // 4. 动态加载系统性能模块 (ntdll / powrprof / pdh)
        perf.mod_ntdll = GetModuleHandleA("ntdll.dll");
        perf.mod_powrprof = LoadLibraryA("powrprof.dll");
        perf.mod_pdh = LoadLibraryA("pdh.dll");

        if (perf.mod_powrprof) {
            struct ShadowProcessorPowerInfo {
                ULONG Number;
                ULONG MaxMhz;
                ULONG CurrentMhz;
                ULONG MhzLimit;
                ULONG MaxIdleState;
                ULONG CurrentIdleState;
            };
            using PfnCallNtPowerInfo = LONG(WINAPI*)(ULONG, PVOID, ULONG, PVOID, ULONG);
            auto pPower = reinterpret_cast<PfnCallNtPowerInfo>(GetProcAddress(perf.mod_powrprof, "CallNtPowerInformation"));
            if (pPower) {
                std::vector<ShadowProcessorPowerInfo> ppi(perf.logical_processors);
                ULONG sz = static_cast<ULONG>(ppi.size() * sizeof(ShadowProcessorPowerInfo));
                if (pPower(11 /* ProcessorInformation */, nullptr, 0, ppi.data(), sz) == 0 && !ppi.empty()) {
                    perf.base_speed_ghz = static_cast<float>(ppi[0].MaxMhz) / 1000.0f;
                    perf.current_speed_ghz = static_cast<float>(ppi[0].CurrentMhz) / 1000.0f;
                }
            }
        }

        // 若未获取到基准频率，回退至注册表 ~MHz
        if (perf.base_speed_ghz <= 0.0f) {
            HMODULE modAdv = GetModuleHandleA("advapi32.dll");
            if (!modAdv) modAdv = LoadLibraryA("advapi32.dll");
            if (modAdv) {
                using PfnRegOpen = LONG(WINAPI*)(HKEY, LPCSTR, DWORD, REGSAM, PHKEY);
                using PfnRegQuery = LONG(WINAPI*)(HKEY, LPCSTR, LPDWORD, LPDWORD, LPBYTE, LPDWORD);
                using PfnRegClose = LONG(WINAPI*)(HKEY);
                auto pOpen = reinterpret_cast<PfnRegOpen>(GetProcAddress(modAdv, "RegOpenKeyExA"));
                auto pQuery = reinterpret_cast<PfnRegQuery>(GetProcAddress(modAdv, "RegQueryValueExA"));
                auto pClose = reinterpret_cast<PfnRegClose>(GetProcAddress(modAdv, "RegCloseKey"));
                HKEY hKey = nullptr;
                if (pOpen && pQuery && pClose &&
                    pOpen(HKEY_LOCAL_MACHINE, "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", 0, KEY_READ, &hKey) == 0) {
                    DWORD mhz = 0;
                    DWORD mhzSize = sizeof(mhz);
                    if (pQuery(hKey, "~MHz", nullptr, nullptr, reinterpret_cast<LPBYTE>(&mhz), &mhzSize) == 0) {
                        perf.base_speed_ghz = static_cast<float>(mhz) / 1000.0f;
                        if (perf.current_speed_ghz <= 0.0f) perf.current_speed_ghz = perf.base_speed_ghz;
                    }
                    pClose(hKey);
                }
            }
        }

        // 初始化 PDH 用于读取任务管理器同款实时睿频 (% Processor Performance)
        if (perf.mod_pdh) {
            using PfnPdhOpenQueryW = LONG(WINAPI*)(LPCWSTR, ULONG_PTR, void**);
            using PfnPdhAddEnglishCounterW = LONG(WINAPI*)(void*, LPCWSTR, ULONG_PTR, void**);
            using PfnPdhCollectQueryData = LONG(WINAPI*)(void*);
            auto pOpen = reinterpret_cast<PfnPdhOpenQueryW>(GetProcAddress(perf.mod_pdh, "PdhOpenQueryW"));
            auto pAdd = reinterpret_cast<PfnPdhAddEnglishCounterW>(GetProcAddress(perf.mod_pdh, "PdhAddEnglishCounterW"));
            auto pCollect = reinterpret_cast<PfnPdhCollectQueryData>(GetProcAddress(perf.mod_pdh, "PdhCollectQueryData"));
            if (pOpen && pAdd && pCollect) {
                if (pOpen(nullptr, 0, &perf.pdh_query) == 0) {
                    if (pAdd(perf.pdh_query, L"\\Processor Information(_Total)\\% Processor Performance", 0, &perf.pdh_perf_counter) == 0) {
                        pCollect(perf.pdh_query);
                        perf.pdh_primed = true;
                    }
                }
            }
        }
#endif

        perf.thread_histories.assign(perf.logical_processors, std::deque<float>(PERF_HISTORY_SAMPLES, 0.0f));
        perf.thread_current_usage.assign(perf.logical_processors, 0.0f);
        perf.prev_core_times.resize(perf.logical_processors);
    }

    inline void SampleCpuPerformance(CpuPerformanceState& perf) {
        InitCpuHardwareInfo(perf);
        if (perf.paused) return;

        const double now = Shadow::g_Ctx.RealTimeSeconds;
        const double interval = perf.has_first_live_sample ? PERF_SAMPLE_INTERVAL_SEC : 0.20;
        if (perf.has_prev_core_sample && (now - perf.last_sample_time) < interval) {
            return;
        }
        perf.last_sample_time = now;

#if defined(_WIN32)
        // 1. 采集每线程 CPU 利用率 (NtQuerySystemInformation - SystemProcessorPerformanceInformation = 8)
        if (perf.mod_ntdll) {
            struct ShadowSystemProcessorPerfInfo {
                int64_t IdleTime;
                int64_t KernelTime;
                int64_t UserTime;
                int64_t DpcTime;
                int64_t InterruptTime;
                uint32_t InterruptCount;
                uint32_t Reserved;
            };
            using PfnNtQuerySysInfo = LONG(WINAPI*)(ULONG, PVOID, ULONG, PULONG);
            auto pNtQuery = reinterpret_cast<PfnNtQuerySysInfo>(GetProcAddress(perf.mod_ntdll, "NtQuerySystemInformation"));
            if (pNtQuery) {
                std::vector<ShadowSystemProcessorPerfInfo> curPerf(perf.logical_processors);
                ULONG retLen = 0;
                ULONG bufBytes = static_cast<ULONG>(curPerf.size() * sizeof(ShadowSystemProcessorPerfInfo));
                if (pNtQuery(8 /* SystemProcessorPerformanceInformation */, curPerf.data(), bufBytes, &retLen) == 0) {
                    uint32_t count = std::min(perf.logical_processors, static_cast<uint32_t>(retLen / sizeof(ShadowSystemProcessorPerfInfo)));
                    if (!perf.has_prev_core_sample) {
                        for (uint32_t i = 0; i < count; ++i) {
                            perf.prev_core_times[i] = { curPerf[i].IdleTime, curPerf[i].KernelTime, curPerf[i].UserTime };
                        }
                        perf.has_prev_core_sample = true;
                    }
                    else {
                        float sumUsage = 0.0f;
                        for (uint32_t i = 0; i < count; ++i) {
                            int64_t dIdle = curPerf[i].IdleTime - perf.prev_core_times[i].idle;
                            int64_t dKernel = curPerf[i].KernelTime - perf.prev_core_times[i].kernel;
                            int64_t dUser = curPerf[i].UserTime - perf.prev_core_times[i].user;
                            perf.prev_core_times[i] = { curPerf[i].IdleTime, curPerf[i].KernelTime, curPerf[i].UserTime };

                            int64_t dTotal = dKernel + dUser;
                            float usage = perf.thread_current_usage[i];
                            if (dTotal > 0) {
                                int64_t dBusy = std::max<int64_t>(0, dTotal - dIdle);
                                usage = std::clamp(static_cast<float>(100.0 * static_cast<double>(dBusy) / static_cast<double>(dTotal)), 0.0f, 100.0f);
                            }
                            perf.thread_current_usage[i] = usage;
                            if (perf.thread_histories[i].size() >= PERF_HISTORY_SAMPLES) {
                                perf.thread_histories[i].pop_front();
                            }
                            perf.thread_histories[i].push_back(usage);
                            sumUsage += usage;
                        }
                        perf.total_utilization = (count > 0) ? (sumUsage / static_cast<float>(count)) : 0.0f;
                        perf.has_first_live_sample = true;
                    }
                }
            }
        }

        // 2. 采集实时频率（PDH % Processor Performance * BaseSpeed，回退 CallNtPowerInformation）
        bool gotPdhSpeed = false;
        if (perf.pdh_query && perf.pdh_perf_counter && perf.mod_pdh && perf.base_speed_ghz > 0.0f) {
            using PfnPdhCollectQueryData = LONG(WINAPI*)(void*);
            using PfnPdhGetFormattedCounterValue = LONG(WINAPI*)(void*, DWORD, LPDWORD, void*);
            struct ShadowPdhFmtValue {
                DWORD CStatus;
                union {
                    LONG longValue;
                    double doubleValue;
                    int64_t largeValue;
                };
            };
            auto pCollect = reinterpret_cast<PfnPdhCollectQueryData>(GetProcAddress(perf.mod_pdh, "PdhCollectQueryData"));
            auto pGetVal = reinterpret_cast<PfnPdhGetFormattedCounterValue>(GetProcAddress(perf.mod_pdh, "PdhGetFormattedCounterValue"));
            if (pCollect && pGetVal) {
                pCollect(perf.pdh_query);
                ShadowPdhFmtValue val{};
                constexpr DWORD SHADOW_PDH_FMT_DOUBLE = 0x00000200u;
                if (pGetVal(perf.pdh_perf_counter, SHADOW_PDH_FMT_DOUBLE, nullptr, &val) == 0 && val.CStatus == 0 && val.doubleValue > 0.0) {
                    perf.current_speed_ghz = perf.base_speed_ghz * static_cast<float>(val.doubleValue / 100.0);
                    gotPdhSpeed = true;
                }
            }
        }
        if (!gotPdhSpeed && perf.mod_powrprof) {
            struct ShadowProcessorPowerInfo {
                ULONG Number;
                ULONG MaxMhz;
                ULONG CurrentMhz;
                ULONG MhzLimit;
                ULONG MaxIdleState;
                ULONG CurrentIdleState;
            };
            using PfnCallNtPowerInfo = LONG(WINAPI*)(ULONG, PVOID, ULONG, PVOID, ULONG);
            auto pPower = reinterpret_cast<PfnCallNtPowerInfo>(GetProcAddress(perf.mod_powrprof, "CallNtPowerInformation"));
            if (pPower) {
                std::vector<ShadowProcessorPowerInfo> ppi(perf.logical_processors);
                ULONG sz = static_cast<ULONG>(ppi.size() * sizeof(ShadowProcessorPowerInfo));
                if (pPower(11, nullptr, 0, ppi.data(), sz) == 0 && !ppi.empty()) {
                    perf.current_speed_ghz = static_cast<float>(ppi[0].CurrentMhz) / 1000.0f;
                }
            }
        }

        // 3. 采集进程数、线程数、句柄数
        struct ShadowPerformanceInformation {
            DWORD cb;
            SIZE_T CommitTotal;
            SIZE_T CommitLimit;
            SIZE_T CommitPeak;
            SIZE_T PhysicalTotal;
            SIZE_T PhysicalAvailable;
            SIZE_T SystemCache;
            SIZE_T KernelTotal;
            SIZE_T KernelPaged;
            SIZE_T KernelNonpaged;
            SIZE_T PageSize;
            DWORD HandleCount;
            DWORD ProcessCount;
            DWORD ThreadCount;
        };
        using PfnGetPerfInfo = BOOL(WINAPI*)(ShadowPerformanceInformation*, DWORD);
        PfnGetPerfInfo pGetPerf = nullptr;
        if (HMODULE modK32 = GetModuleHandleA("kernel32.dll")) {
            pGetPerf = reinterpret_cast<PfnGetPerfInfo>(GetProcAddress(modK32, "K32GetPerformanceInfo"));
        }
        if (!pGetPerf) {
            HMODULE modPsapi = GetModuleHandleA("psapi.dll");
            if (!modPsapi) modPsapi = LoadLibraryA("psapi.dll");
            if (modPsapi) {
                pGetPerf = reinterpret_cast<PfnGetPerfInfo>(GetProcAddress(modPsapi, "GetPerformanceInfo"));
            }
        }
        if (pGetPerf) {
            ShadowPerformanceInformation pi{};
            pi.cb = sizeof(pi);
            if (pGetPerf(&pi, sizeof(pi))) {
                perf.handle_count = pi.HandleCount;
                perf.process_count = pi.ProcessCount;
                perf.thread_count = pi.ThreadCount;
            }
        }

        // 4. 正常运行时间
        perf.uptime_ms = GetTickCount64();
#endif
    }

    struct DemoWindowState {
        std::string txt_standard = "";
        std::string txt_hint = "";
        std::string txt_decimal = "123";
        std::string txt_hexadecimal = "123";
        std::string txt_scientific = "123";
        std::string txt_uppercase = "123";
        std::string txt_noblank = "123";
        std::string txt_password = "secret";
        std::string txt_readonly = "secret";
        std::string txt_escape = "123";
        std::string txt_autoselect = "123";
        std::string txt_noname = "NoName";
        std::string txt_align = "Center";
        std::string txt_combo1 = "my_secret";
        std::string txt_combo2 = "12345";
        std::string txt_combo3 = "readonly";
        std::string txt_combo4 = "UPPER_NO_SPACE";

        std::string last_click_btn = "None";
        std::string clip_text = "Shadow Clipboard";
        std::string tex_path = "C:\\path\\to\\texture.png";
        std::string font_path = "C:\\path\\to\\font.ttf";
        std::vector<unsigned char> font_buffer;
        std::string popupName = "my_popup##my_popup";

        std::vector<Shadow::Color> customColors = {
            { 1.0f, 0.0f, 0.0f, 1.0f },
            { 0.0f, 1.0f, 0.0f, 1.0f },
            { 0.0f, 0.0f, 1.0f, 1.0f },
            { 1.0f, 1.0f, 0.0f, 1.0f },
            { 0.0f, 1.0f, 1.0f, 1.0f }
        };

        bool show_drawlist_anim_window = false;
        DrawListAnimDemoState drawlist_anim;

        bool show_perf_window = false;
        CpuPerformanceState perf_panel;
    };

    inline DemoWindowState g_DemoState;

    inline void RenderDrawListOrbitalArcs(DrawListAnimDemoState& anim) {
        const float t = static_cast<float>(anim.anim_time);
        ShadowDrawList* dl = Shadow::GetWindowDrawList();

        Vec2 boxPos = Shadow::GetCursorScreenPos();
        float boxW = std::max(260.f, Shadow::g_Ctx.WindowPos.x + Shadow::g_Ctx.WindowSize.x - Shadow::GetRightMargin() - boxPos.x);
        float boxH = 155.0f;
        Shadow::Dummy({ boxW, boxH });

        if (!Shadow::IsRectVisible(boxPos, { boxW, boxH })) return;

        dl->AddRectFilled(boxPos, { boxW, boxH }, Shadow::GetColor({ 0.02f, 0.03f, 0.06f, 0.90f }), 6.0f);
        dl->AddRect(boxPos, { boxW, boxH }, Shadow::GetColor(Shadow::GuiCol_Border), 1.0f, 6.0f);
        Shadow::PushClipRect(boxPos, { boxPos.x + boxW, boxPos.y + boxH });

        float colW = boxW / 3.0f;
        float cy = boxPos.y + boxH * 0.5f - 6.0f;

        // 子区 A: 多层同心弧线交替绕圈
        {
            Vec2 c = { boxPos.x + colW * 0.5f, cy };
            DemoAddCircleOutline(dl, c, 50.0f, Shadow::GetColor({ 0.25f, 0.45f, 0.70f, 0.25f }), 36, 1.0f);

            struct RingSpec { float rInner, rOuter, speed, span, hueOffset; };
            const RingSpec rings[] = {
                { 43.0f, 48.0f,  1.45f, 1.9f, 0.55f },
                { 33.0f, 38.0f, -2.10f, 2.5f, 0.72f },
                { 23.0f, 28.0f,  3.15f, 1.6f, 0.12f },
                { 13.0f, 17.0f, -4.00f, 2.2f, 0.35f }
            };
            for (const auto& rk : rings) {
                float aStart = t * rk.speed;
                float aEnd = aStart + rk.span;
                Color col = Shadow::GetColor(DemoColorFromHSV(rk.hueOffset + t * 0.08f, 0.85f, 1.0f, 0.95f));
                DemoAddArcRibbonFilled(dl, c, rk.rInner, rk.rOuter, aStart, aEnd, col, 28, true);

                float rMid = (rk.rInner + rk.rOuter) * 0.5f;
                dl->AddCircleFilled({ c.x + std::cos(aEnd) * rMid, c.y + std::sin(aEnd) * rMid }, 3.2f, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.95f }));
            }
            dl->AddCircleFilled(c, 5.0f, Shadow::GetColor(DemoColorFromHSV(t * 0.15f, 0.6f, 1.0f)));
            const char* lbl = "Concentric Orbit Arcs";
            Vec2 lsz = Shadow::MeasureTextSize(lbl);
            dl->AddText({ c.x - lsz.x * 0.5f, boxPos.y + boxH - 22.0f }, Shadow::GetColor(Shadow::GuiCol_Text), lbl);
        }

        // 子区 B: 呼吸扫角绕圈加载器
        {
            Vec2 c = { boxPos.x + colW * 1.5f, cy };
            DemoAddCircleOutline(dl, c, 44.0f, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.08f }), 36, 8.0f);

            float spinBase = t * 2.6f;
            float sweep = 0.65f + 2.45f * (0.5f + 0.5f * std::sin(t * 2.3f));
            float a0 = spinBase + std::sin(t * 2.3f) * 0.8f;
            float a1 = a0 + sweep;
            Color col = Shadow::GetColor(DemoColorFromHSV(0.54f + 0.12f * std::sin(t * 0.9f), 0.85f, 1.0f));
            DemoAddArcRibbonFilled(dl, c, 36.0f, 45.0f, a0, a1, col, 40, true);

            DemoAddArcOutline(dl, c, 25.0f, -t * 3.4f, -t * 3.4f + 2.2f, Shadow::GetColor({ 1.0f, 0.78f, 0.25f, 0.9f }), 2.5f, 24);
            DemoAddArcOutline(dl, c, 25.0f, -t * 3.4f + SHADOW_DEMO_PI, -t * 3.4f + SHADOW_DEMO_PI + 2.2f, Shadow::GetColor({ 1.0f, 0.45f, 0.55f, 0.9f }), 2.5f, 24);

            const char* lbl = "Breathing Sweep Spinner";
            Vec2 lsz = Shadow::MeasureTextSize(lbl);
            dl->AddText({ c.x - lsz.x * 0.5f, boxPos.y + boxH - 22.0f }, Shadow::GetColor(Shadow::GuiCol_Text), lbl);
        }

        // 子区 C: 径向进度环与旋转刻度盘
        {
            Vec2 c = { boxPos.x + colW * 2.5f, cy };
            float progress = 0.5f + 0.5f * std::sin(t * 1.15f - SHADOW_DEMO_PI * 0.5f);
            float startA = -SHADOW_DEMO_PI * 0.5f;
            float endA = startA + progress * SHADOW_DEMO_TAU;

            for (int k = 0; k < 24; ++k) {
                float ang = static_cast<float>(k) / 24.0f * SHADOW_DEMO_TAU + t * 0.35f;
                Vec2 p0 = { c.x + std::cos(ang) * 46.0f, c.y + std::sin(ang) * 46.0f };
                Vec2 p1 = { c.x + std::cos(ang) * ((k % 3 == 0) ? 52.0f : 49.0f), c.y + std::sin(ang) * ((k % 3 == 0) ? 52.0f : 49.0f) };
                dl->AddLine(p0, p1, Shadow::GetColor({ 0.45f, 0.75f, 1.0f, (k % 3 == 0) ? 0.8f : 0.35f }), 1.5f);
            }

            DemoAddArcRibbonFilled(dl, c, 32.0f, 40.0f, 0.0f, SHADOW_DEMO_TAU, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.07f }), 36, false);
            Color pCol = Shadow::GetColor(DemoLerpColor({ 0.2f, 0.65f, 1.0f, 1.0f }, { 0.2f, 1.0f, 0.55f, 1.0f }, progress));
            DemoAddArcRibbonFilled(dl, c, 32.0f, 40.0f, startA, endA, pCol, 40, true);

            std::string pct = std::format("{:.0f}%", progress * 100.0f);
            Vec2 psz = Shadow::MeasureTextSize(pct);
            dl->AddText({ c.x - psz.x * 0.5f, c.y - psz.y * 0.5f }, Shadow::GetColor(Shadow::GuiCol_TextHighlight), pct);

            const char* lbl = "Radial Progress & Ticks";
            Vec2 lsz = Shadow::MeasureTextSize(lbl);
            dl->AddText({ c.x - lsz.x * 0.5f, boxPos.y + boxH - 22.0f }, Shadow::GetColor(Shadow::GuiCol_Text), lbl);
        }

        Shadow::PopClipRect();
    }

    inline void RenderDrawListSnakeEffect(DrawListAnimDemoState& anim, float dt) {
        const float t = static_cast<float>(anim.anim_time);
        ShadowDrawList* dl = Shadow::GetWindowDrawList();
        auto& snk = anim.snake;

        static const std::vector<std::string> snakeModes = {
            "Auto-Chase Food", "Follow Mouse Cursor", "Lissajous Figure-8"
        };
        Shadow::Combo("Snake Mode##SnkMode", &snk.mode, snakeModes);
        Shadow::Slider("Head Radius##SnkRad", &snk.headRadius, 5.0f, 15.0f, 0.5f);

        float segCountF = static_cast<float>(snk.segmentCount);
        Shadow::Slider("Body Segments##SnkSegs", &segCountF, 8.0f, 60.0f, 1.0f);
        snk.segmentCount = static_cast<int>(segCountF);
        Shadow::Slider("Snake Speed##SnkSpd", &snk.moveSpeed, 40.0f, 360.0f, 5.0f);

        Shadow::Checkbox("Rainbow Gradient##SnkRain", &snk.rainbowMode);
        Shadow::SameLine(0.f, 18.f);
        Shadow::Checkbox("Show Path Guide##SnkGuide", &snk.showPathGuide);
        if (Shadow::Button("Respawn Snake & Food##SnkReset")) {
            snk.initialized = false;
            snk.eatenCount = 0;
        }

        if (!snk.rainbowMode) {
            Shadow::ColorPicker("Head Color##SnkHC", &snk.customHeadColor, Shadow::ShadowColorPickerFlags_NoRightAlign);
            Shadow::SameLine(0.f, 20.f);
            Shadow::ColorPicker("Tail Color##SnkTC", &snk.customTailColor, Shadow::ShadowColorPickerFlags_NoRightAlign);
        }

        Vec2 arenaPos = Shadow::GetCursorScreenPos();
        float arenaW = std::max(260.f, Shadow::g_Ctx.WindowPos.x + Shadow::g_Ctx.WindowSize.x - Shadow::GetRightMargin() - arenaPos.x);
        float arenaH = 210.0f;
        Shadow::Dummy({ arenaW, arenaH });

        const float margin = snk.headRadius + 10.0f;
        if (!snk.initialized || static_cast<int>(snk.segments.size()) != snk.segmentCount) {
            if (!snk.initialized) {
                snk.headRelPos = { arenaW * 0.3f, arenaH * 0.5f };
                snk.headingAngle = 0.0f;
                snk.foodRelPos = { arenaW * 0.72f, arenaH * 0.45f };
                snk.initialized = true;
            }
            snk.segments.resize(static_cast<size_t>(snk.segmentCount), snk.headRelPos);
            float spacing = snk.headRadius * 1.15f;
            for (size_t i = 1; i < snk.segments.size(); ++i) {
                snk.segments[i] = { snk.segments[i - 1].x - spacing, snk.segments[i - 1].y };
            }
        }

        if (dt > 0.0f) {
            Vec2 targetRel = snk.foodRelPos;
            if (snk.mode == 1) {
                if (Shadow::IsMouseHovering(arenaPos, { arenaW, arenaH })) {
                    targetRel = { Shadow::g_Ctx.MousePos.x - arenaPos.x, Shadow::g_Ctx.MousePos.y - arenaPos.y };
                }
                else {
                    targetRel = {
                        arenaW * 0.5f + std::cos(t * 1.1f) * (arenaW * 0.30f),
                        arenaH * 0.5f + std::sin(t * 1.7f) * (arenaH * 0.30f)
                    };
                }
            }
            else if (snk.mode == 2) {
                targetRel = {
                    arenaW * 0.5f + std::sin(t * 1.4f) * (arenaW * 0.38f),
                    arenaH * 0.5f + std::sin(t * 2.8f) * (arenaH * 0.34f)
                };
            }

            if (snk.mode == 2) {
                Vec2 prevHead = snk.headRelPos;
                snk.headRelPos = targetRel;
                float dx = snk.headRelPos.x - prevHead.x;
                float dy = snk.headRelPos.y - prevHead.y;
                if (dx * dx + dy * dy > 0.001f) {
                    snk.headingAngle = std::atan2(dy, dx);
                }
            }
            else {
                float dx = targetRel.x - snk.headRelPos.x;
                float dy = targetRel.y - snk.headRelPos.y;
                float dist = std::sqrt(dx * dx + dy * dy);
                if (dist > 1.0f) {
                    float desiredAngle = std::atan2(dy, dx);
                    float angleDiff = desiredAngle - snk.headingAngle;
                    while (angleDiff > SHADOW_DEMO_PI) angleDiff -= SHADOW_DEMO_TAU;
                    while (angleDiff < -SHADOW_DEMO_PI) angleDiff += SHADOW_DEMO_TAU;
                    float maxTurn = 6.5f * dt;
                    snk.headingAngle += std::clamp(angleDiff, -maxTurn, maxTurn);
                }

                snk.headRelPos.x += std::cos(snk.headingAngle) * snk.moveSpeed * dt;
                snk.headRelPos.y += std::sin(snk.headingAngle) * snk.moveSpeed * dt;

                if (snk.headRelPos.x < margin) {
                    snk.headRelPos.x = margin;
                    snk.headingAngle = SHADOW_DEMO_PI - snk.headingAngle;
                }
                else if (snk.headRelPos.x > arenaW - margin) {
                    snk.headRelPos.x = arenaW - margin;
                    snk.headingAngle = SHADOW_DEMO_PI - snk.headingAngle;
                }
                if (snk.headRelPos.y < margin) {
                    snk.headRelPos.y = margin;
                    snk.headingAngle = -snk.headingAngle;
                }
                else if (snk.headRelPos.y > arenaH - margin) {
                    snk.headRelPos.y = arenaH - margin;
                    snk.headingAngle = -snk.headingAngle;
                }

                if (snk.mode == 0) {
                    float fdx = snk.foodRelPos.x - snk.headRelPos.x;
                    float fdy = snk.foodRelPos.y - snk.headRelPos.y;
                    if (fdx * fdx + fdy * fdy < (snk.headRadius + 10.0f) * (snk.headRadius + 10.0f)) {
                        snk.eatenCount++;
                        float safeW = std::max(40.0f, arenaW - margin * 2.0f);
                        float safeH = std::max(40.0f, arenaH - margin * 2.0f);
                        snk.foodRelPos = {
                            margin + snk.NextRand01() * safeW,
                            margin + snk.NextRand01() * safeH
                        };
                    }
                }
            }

            snk.segments[0] = snk.headRelPos;
            const float spacing = snk.headRadius * 1.15f;
            for (size_t i = 1; i < snk.segments.size(); ++i) {
                Vec2 prev = snk.segments[i - 1];
                Vec2 cur = snk.segments[i];
                float dx = cur.x - prev.x;
                float dy = cur.y - prev.y;
                float len = std::sqrt(dx * dx + dy * dy);
                if (len > 0.0001f) {
                    snk.segments[i] = {
                        prev.x + (dx / len) * spacing,
                        prev.y + (dy / len) * spacing
                    };
                }
            }
        }

        if (!Shadow::IsRectVisible(arenaPos, { arenaW, arenaH })) return;

        dl->AddRectFilled(arenaPos, { arenaW, arenaH }, Shadow::GetColor({ 0.015f, 0.025f, 0.045f, 0.92f }), 6.0f);
        DemoAddGrid(dl, arenaPos, { arenaW, arenaH }, 28.0f, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.05f }), 1.0f);
        dl->AddRect(arenaPos, { arenaW, arenaH }, Shadow::GetColor(Shadow::GuiCol_Border), 1.0f, 6.0f);

        Shadow::PushClipRect(arenaPos, { arenaPos.x + arenaW, arenaPos.y + arenaH });

        if (snk.mode == 0) {
            Vec2 foodAbs = { arenaPos.x + snk.foodRelPos.x, arenaPos.y + snk.foodRelPos.y };
            float pulse = 1.0f + 0.25f * std::sin(t * 6.0f);
            dl->AddCircleFilled(foodAbs, 10.5f * pulse, Shadow::GetColor({ 1.0f, 0.78f, 0.15f, 0.22f }));
            dl->AddCircleFilled(foodAbs, 5.5f * pulse, Shadow::GetColor({ 1.0f, 0.85f, 0.20f, 1.0f }));
            dl->AddCircleFilled({ foodAbs.x - 1.5f, foodAbs.y - 1.5f }, 2.0f, Shadow::GetColor({ 1.0f, 1.0f, 0.85f, 0.9f }));

            if (snk.showPathGuide) {
                Vec2 headAbs = { arenaPos.x + snk.headRelPos.x, arenaPos.y + snk.headRelPos.y };
                dl->AddLine(headAbs, foodAbs, Shadow::GetColor({ 1.0f, 0.85f, 0.2f, 0.20f }), 1.0f);
            }
        }
        else if (snk.mode == 2 && snk.showPathGuide) {
            Vec2 prevP = { arenaPos.x + arenaW * 0.5f, arenaPos.y + arenaH * 0.5f };
            for (int k = 0; k <= 64; ++k) {
                float ang = static_cast<float>(k) / 64.0f * SHADOW_DEMO_TAU;
                Vec2 curP = {
                    arenaPos.x + arenaW * 0.5f + std::sin(ang) * (arenaW * 0.38f),
                    arenaPos.y + arenaH * 0.5f + std::sin(ang * 2.0f) * (arenaH * 0.34f)
                };
                if (k > 0) dl->AddLine(prevP, curP, Shadow::GetColor({ 0.4f, 0.8f, 1.0f, 0.16f }), 1.0f);
                prevP = curP;
            }
        }

        const int segN = static_cast<int>(snk.segments.size());
        for (int i = segN - 1; i >= 0; --i) {
            float u = (segN > 1) ? static_cast<float>(i) / static_cast<float>(segN - 1) : 0.0f;
            float wave = 1.0f + 0.12f * std::sin(t * 7.0f - static_cast<float>(i) * 0.55f);
            float rad = snk.headRadius * (1.0f - 0.58f * u) * wave;

            Color col = Shadow::GetColor(snk.rainbowMode
                ? DemoColorFromHSV(u * 0.75f - t * 0.22f, 0.85f, 1.0f - 0.18f * u, 0.96f)
                : DemoLerpColor(snk.customHeadColor, snk.customTailColor, u));

            Vec2 absC = { arenaPos.x + snk.segments[i].x, arenaPos.y + snk.segments[i].y };
            if (i == 0) {
                dl->AddCircleFilled(absC, rad + 3.5f, { col.r, col.g, col.b, col.a * 0.25f });
            }
            dl->AddCircleFilled(absC, rad, col);
        }

        if (!snk.segments.empty()) {
            Vec2 headAbs = { arenaPos.x + snk.segments[0].x, arenaPos.y + snk.segments[0].y };
            float fwdX = std::cos(snk.headingAngle);
            float fwdY = std::sin(snk.headingAngle);
            float sideX = -fwdY;
            float sideY = fwdX;
            float eyeFwd = snk.headRadius * 0.35f;
            float eyeSide = snk.headRadius * 0.42f;
            float eyeR = std::max(2.0f, snk.headRadius * 0.24f);

            Vec2 eyeL = { headAbs.x + fwdX * eyeFwd + sideX * eyeSide, headAbs.y + fwdY * eyeFwd + sideY * eyeSide };
            Vec2 eyeRPos = { headAbs.x + fwdX * eyeFwd - sideX * eyeSide, headAbs.y + fwdY * eyeFwd - sideY * eyeSide };
            dl->AddCircleFilled(eyeL, eyeR, Shadow::GetColor({ 1.f, 1.f, 1.f, 1.f }));
            dl->AddCircleFilled(eyeRPos, eyeR, Shadow::GetColor({ 1.f, 1.f, 1.f, 1.f }));
            dl->AddCircleFilled({ eyeL.x + fwdX * 0.8f, eyeL.y + fwdY * 0.8f }, eyeR * 0.5f, Shadow::GetColor({ 0.05f, 0.05f, 0.1f, 1.f }));
            dl->AddCircleFilled({ eyeRPos.x + fwdX * 0.8f, eyeRPos.y + fwdY * 0.8f }, eyeR * 0.5f, Shadow::GetColor({ 0.05f, 0.05f, 0.1f, 1.f }));
        }

        std::string hud = std::format("Mode: {} | Eaten: {} | Segments: {}",
            snakeModes[snk.mode], snk.eatenCount, segN);
        dl->AddText({ arenaPos.x + 10.f, arenaPos.y + 8.f }, Shadow::GetColor(Shadow::GuiCol_TextHighlight), hud);

        Shadow::PopClipRect();
    }

    inline void RenderDrawListRadarParticlesClock(DrawListAnimDemoState& anim, float dt) {
        const float t = static_cast<float>(anim.anim_time);
        ShadowDrawList* dl = Shadow::GetWindowDrawList();

        Vec2 rowPos = Shadow::GetCursorScreenPos();
        float rowW = std::max(260.f, Shadow::g_Ctx.WindowPos.x + Shadow::g_Ctx.WindowSize.x - Shadow::GetRightMargin() - rowPos.x);
        float rowH = 165.0f;
        Shadow::Dummy({ rowW, rowH });

        if (!anim.particles_initialized) {
            anim.particles_initialized = true;
            anim.particles.clear();
            for (int i = 0; i < 36; ++i) {
                float ang = static_cast<float>(i) * 0.7f;
                float spd = 45.0f + static_cast<float>((i * 19) % 90);
                anim.particles.push_back({
                    { 30.0f + static_cast<float>((i * 23) % 120), 30.0f + static_cast<float>((i * 17) % 80) },
                    { std::cos(ang) * spd, std::sin(ang) * spd },
                    3.0f + static_cast<float>(i % 4),
                    static_cast<float>(i) / 36.0f
                    });
            }
        }

        float colW = rowW / 3.0f;
        float partBoxW = std::max(80.0f, colW - 8.0f);
        if (dt > 0.0f) {
            for (auto& pt : anim.particles) {
                pt.vel.y += anim.particle_gravity * dt;
                pt.relPos.x += pt.vel.x * anim.particle_speed * dt;
                pt.relPos.y += pt.vel.y * anim.particle_speed * dt;
                if (pt.relPos.x < pt.radius) { pt.relPos.x = pt.radius; pt.vel.x = std::abs(pt.vel.x); }
                if (pt.relPos.x > partBoxW - pt.radius) { pt.relPos.x = partBoxW - pt.radius; pt.vel.x = -std::abs(pt.vel.x); }
                if (pt.relPos.y < pt.radius) { pt.relPos.y = pt.radius; pt.vel.y = std::abs(pt.vel.y); }
                if (pt.relPos.y > rowH - 26.0f - pt.radius) {
                    pt.relPos.y = rowH - 26.0f - pt.radius;
                    pt.vel.y = -std::abs(pt.vel.y) * 0.94f;
                    if (std::abs(pt.vel.y) < 30.0f) pt.vel.y = -95.0f;
                }
            }
        }

        if (!Shadow::IsRectVisible(rowPos, { rowW, rowH })) return;

        dl->AddRectFilled(rowPos, { rowW, rowH }, Shadow::GetColor({ 0.02f, 0.03f, 0.06f, 0.9f }), 6.0f);
        dl->AddRect(rowPos, { rowW, rowH }, Shadow::GetColor(Shadow::GuiCol_Border), 1.0f, 6.0f);
        Shadow::PushClipRect(rowPos, { rowPos.x + rowW, rowPos.y + rowH });

        // 面板 A: 雷达扫描
        {
            Vec2 c = { rowPos.x + colW * 0.5f, rowPos.y + rowH * 0.5f - 8.0f };
            float rMax = std::min(colW * 0.4f, rowH * 0.38f);
            for (int ring = 1; ring <= 3; ++ring) {
                DemoAddCircleOutline(dl, c, rMax * (static_cast<float>(ring) / 3.0f), Shadow::GetColor({ 0.15f, 0.85f, 0.45f, 0.30f }), 32, 1.0f);
            }
            dl->AddLine({ c.x - rMax, c.y }, { c.x + rMax, c.y }, Shadow::GetColor({ 0.15f, 0.85f, 0.45f, 0.25f }), 1.0f);
            dl->AddLine({ c.x, c.y - rMax }, { c.x, c.y + rMax }, Shadow::GetColor({ 0.15f, 0.85f, 0.45f, 0.25f }), 1.0f);

            float sweepAng = t * 1.9f;
            const int trailSlices = 14;
            for (int sIdx = 0; sIdx < trailSlices; ++sIdx) {
                float frac = static_cast<float>(sIdx) / static_cast<float>(trailSlices);
                float a0 = sweepAng - (1.0f - frac) * 0.85f;
                float a1 = a0 + 0.85f / static_cast<float>(trailSlices);
                DemoAddPieSectorFilled(dl, c, rMax, a0, a1, Shadow::GetColor({ 0.15f, 0.95f, 0.45f, 0.24f * frac }), 2);
            }
            dl->AddLine(c, { c.x + std::cos(sweepAng) * rMax, c.y + std::sin(sweepAng) * rMax }, Shadow::GetColor({ 0.4f, 1.0f, 0.6f, 0.95f }), 2.0f);

            const Vec2 blips[] = { { 0.45f, 0.65f },{ -0.55f, -0.35f },{ 0.25f, -0.72f },{ -0.30f, 0.55f } };
            for (const auto& bp : blips) {
                float bAng = std::atan2(bp.y, bp.x);
                float diff = std::fmod(sweepAng - bAng + SHADOW_DEMO_TAU * 4.0f, SHADOW_DEMO_TAU);
                float fade = std::clamp(1.0f - diff / 4.5f, 0.15f, 1.0f);
                Vec2 p = { c.x + bp.x * rMax, c.y + bp.y * rMax };
                dl->AddCircleFilled(p, 3.0f + fade * 2.0f, Shadow::GetColor({ 0.35f, 1.0f, 0.55f, fade }));
            }
            const char* lbl = "Radar Sweep";
            dl->AddText({ c.x - Shadow::MeasureTextSize(lbl).x * 0.5f, rowPos.y + rowH - 22.0f }, Shadow::GetColor(Shadow::GuiCol_Text), lbl);
        }

        // 面板 B: 物理粒子弹跳盒
        {
            Vec2 bPos = { rowPos.x + colW + 4.0f, rowPos.y + 4.0f };
            dl->AddRect(bPos, { partBoxW, rowH - 28.0f }, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.10f }), 1.0f, 4.0f);
            for (const auto& pt : anim.particles) {
                Color c = Shadow::GetColor(DemoColorFromHSV(pt.hue + t * 0.12f, 0.85f, 1.0f, 0.92f));
                dl->AddCircleFilled({ bPos.x + pt.relPos.x, bPos.y + pt.relPos.y }, pt.radius, c);
            }
            const char* lbl = "Bouncing Particles";
            dl->AddText({ bPos.x + partBoxW * 0.5f - Shadow::MeasureTextSize(lbl).x * 0.5f, rowPos.y + rowH - 22.0f }, Shadow::GetColor(Shadow::GuiCol_Text), lbl);
        }

        // 面板 C: 实时模拟时钟
        {
            Vec2 c = { rowPos.x + colW * 2.5f, rowPos.y + rowH * 0.5f - 8.0f };
            float rClock = std::min(colW * 0.4f, rowH * 0.38f);
            dl->AddCircleFilled(c, rClock, Shadow::GetColor({ 0.08f, 0.12f, 0.20f, 0.85f }));
            DemoAddCircleOutline(dl, c, rClock, Shadow::GetColor(Shadow::GuiCol_Border), 40, 2.0f);
            for (int h = 0; h < 12; ++h) {
                float ang = static_cast<float>(h) / 12.0f * SHADOW_DEMO_TAU - SHADOW_DEMO_PI * 0.5f;
                Vec2 p0 = { c.x + std::cos(ang) * (rClock - 7.0f), c.y + std::sin(ang) * (rClock - 7.0f) };
                Vec2 p1 = { c.x + std::cos(ang) * (rClock - 2.0f), c.y + std::sin(ang) * (rClock - 2.0f) };
                dl->AddLine(p0, p1, Shadow::GetColor(Shadow::GuiCol_TextHighlight), (h % 3 == 0) ? 2.2f : 1.2f);
            }
            float secA = (t / 60.0f) * SHADOW_DEMO_TAU - SHADOW_DEMO_PI * 0.5f;
            float minA = (t / 3600.0f) * SHADOW_DEMO_TAU - SHADOW_DEMO_PI * 0.5f;
            float hrA = (t / 43200.0f) * SHADOW_DEMO_TAU - SHADOW_DEMO_PI * 0.5f;
            dl->AddLine(c, { c.x + std::cos(hrA) * (rClock * 0.48f), c.y + std::sin(hrA) * (rClock * 0.48f) }, Shadow::GetColor(Shadow::GuiCol_TextHighlight), 3.0f);
            dl->AddLine(c, { c.x + std::cos(minA) * (rClock * 0.70f), c.y + std::sin(minA) * (rClock * 0.70f) }, Shadow::GetColor({ 0.45f, 0.85f, 1.0f, 1.0f }), 2.2f);
            dl->AddLine(c, { c.x + std::cos(secA) * (rClock * 0.84f), c.y + std::sin(secA) * (rClock * 0.84f) }, Shadow::GetColor({ 1.0f, 0.35f, 0.35f, 1.0f }), 1.4f);
            dl->AddCircleFilled(c, 3.5f, Shadow::GetColor({ 1.0f, 0.35f, 0.35f, 1.0f }));

            const char* lbl = "Analog Clock";
            dl->AddText({ c.x - Shadow::MeasureTextSize(lbl).x * 0.5f, rowPos.y + rowH - 22.0f }, Shadow::GetColor(Shadow::GuiCol_Text), lbl);
        }

        Shadow::PopClipRect();
    }

    inline void RenderDrawListBezierAndSpectrum(DrawListAnimDemoState& anim) {
        const float t = static_cast<float>(anim.anim_time);
        ShadowDrawList* dl = Shadow::GetWindowDrawList();

        Shadow::Checkbox("Animate Control Points##BezAnim", &anim.bezier_animate_ctrl);
        Shadow::SameLine(0.f, 18.f);
        Shadow::Checkbox("De Casteljau Construction##BezDeC", &anim.bezier_show_decasteljau);
        Shadow::Slider("Curve Thickness##BezThick", &anim.bezier_thickness, 1.0f, 6.0f, 0.5f);

        static const std::vector<std::string> easingNames = {
            "EaseInOut (0.42, 0.0, 0.58, 1.0)",
            "EaseOutBack (0.34, 1.56, 0.64, 1.0)",
            "FastInSlowOut (0.16, 1.0, 0.30, 1.0)",
            "SymmetricS (0.85, 0.0, 0.15, 1.0)"
        };
        struct EasingDef { float x1, y1, x2, y2; };
        static constexpr EasingDef easingDefs[] = {
            { 0.42f, 0.00f, 0.58f, 1.00f },
            { 0.34f, 1.56f, 0.64f, 1.00f },
            { 0.16f, 1.00f, 0.30f, 1.00f },
            { 0.85f, 0.00f, 0.15f, 1.00f }
        };
        Shadow::Combo("Easing Preset##BezEase", &anim.bezier_easing_preset, easingNames);

        if (!anim.bezier_animate_ctrl) {
            Shadow::Slider("Curve Parameter t##BezT", &anim.bezier_t_manual, 0.0f, 1.0f, 0.01f);
        }

        // 第一画布：De Casteljau 三次贝塞尔构造动画 + UI 节点连线信号脉冲流
        {
            Vec2 cPos = Shadow::GetCursorScreenPos();
            float availW = std::max(300.f, Shadow::g_Ctx.WindowPos.x + Shadow::g_Ctx.WindowSize.x - Shadow::GetRightMargin() - cPos.x);
            float cH = 185.0f;
            Shadow::Dummy({ availW, cH });

            if (Shadow::IsRectVisible(cPos, { availW, cH })) {
                dl->AddRectFilled(cPos, { availW, cH }, Shadow::GetColor({ 0.015f, 0.025f, 0.045f, 0.90f }), 6.0f);
                dl->AddRect(cPos, { availW, cH }, Shadow::GetColor(Shadow::GuiCol_Border), 1.0f, 6.0f);
                Shadow::PushClipRect(cPos, { cPos.x + availW, cPos.y + cH });

                float halfW = availW * 0.5f;

                // 左半区：Cubic Bezier + De Casteljau 算法实时插值线段与控制点动画
                Vec2 p0 = { cPos.x + 22.f, cPos.y + cH - 30.f };
                Vec2 p3 = { cPos.x + halfW - 22.f, cPos.y + 38.f };
                float phase = anim.bezier_animate_ctrl ? t : 0.0f;
                Vec2 p1 = { cPos.x + halfW * 0.28f + std::cos(phase * 1.35f) * 32.f, cPos.y + 32.f + std::sin(phase * 1.85f) * 18.f };
                Vec2 p2 = { cPos.x + halfW * 0.72f + std::sin(phase * 1.55f) * 32.f, cPos.y + cH - 28.f + std::cos(phase * 1.25f) * 18.f };

                dl->AddLine(p0, p1, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.22f }), 1.0f);
                dl->AddLine(p1, p2, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.16f }), 1.0f);
                dl->AddLine(p2, p3, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.22f }), 1.0f);

                // 分段渐变绘制曲线本体
                const int segs = 40;
                Vec2 prevPt = p0;
                for (int i = 1; i <= segs; ++i) {
                    float u = static_cast<float>(i) / static_cast<float>(segs);
                    Vec2 curPt = DemoEvalBezierCubic(p0, p1, p2, p3, u);
                    Color segCol = Shadow::GetColor(DemoColorFromHSV(0.50f + u * 0.22f, 0.85f, 1.0f));
                    dl->AddLine(prevPt, curPt, segCol, anim.bezier_thickness);
                    prevPt = curPt;
                }

                float evalT = anim.bezier_animate_ctrl ? (0.5f + 0.5f * std::sin(t * 1.25f)) : anim.bezier_t_manual;
                auto LerpPt = [](Vec2 a, Vec2 b, float u) -> Vec2 {
                    return { a.x + (b.x - a.x) * u, a.y + (b.y - a.y) * u };
                    };

                if (anim.bezier_show_decasteljau) {
                    Vec2 q0 = LerpPt(p0, p1, evalT);
                    Vec2 q1 = LerpPt(p1, p2, evalT);
                    Vec2 q2 = LerpPt(p2, p3, evalT);
                    dl->AddLine(q0, q1, Shadow::GetColor({ 0.3f, 0.95f, 0.45f, 0.55f }), 1.4f);
                    dl->AddLine(q1, q2, Shadow::GetColor({ 0.3f, 0.95f, 0.45f, 0.55f }), 1.4f);
                    dl->AddCircleFilled(q0, 3.2f, Shadow::GetColor({ 0.3f, 0.95f, 0.45f, 0.9f }));
                    dl->AddCircleFilled(q1, 3.2f, Shadow::GetColor({ 0.3f, 0.95f, 0.45f, 0.9f }));
                    dl->AddCircleFilled(q2, 3.2f, Shadow::GetColor({ 0.3f, 0.95f, 0.45f, 0.9f }));

                    Vec2 r0 = LerpPt(q0, q1, evalT);
                    Vec2 r1 = LerpPt(q1, q2, evalT);
                    dl->AddLine(r0, r1, Shadow::GetColor({ 1.0f, 0.85f, 0.2f, 0.80f }), 1.6f);
                    dl->AddCircleFilled(r0, 3.5f, Shadow::GetColor({ 1.0f, 0.85f, 0.2f, 1.0f }));
                    dl->AddCircleFilled(r1, 3.5f, Shadow::GetColor({ 1.0f, 0.85f, 0.2f, 1.0f }));
                }

                dl->AddCircleFilled(p0, 4.5f, Shadow::GetColor({ 0.3f, 1.0f, 0.45f, 1.0f }));
                dl->AddCircleFilled(p1, 4.5f, Shadow::GetColor({ 1.0f, 0.65f, 0.2f, 1.0f }));
                dl->AddCircleFilled(p2, 4.5f, Shadow::GetColor({ 1.0f, 0.65f, 0.2f, 1.0f }));
                dl->AddCircleFilled(p3, 4.5f, Shadow::GetColor({ 0.3f, 1.0f, 0.45f, 1.0f }));

                Vec2 ptOnCurve = DemoEvalBezierCubic(p0, p1, p2, p3, evalT);
                dl->AddCircleFilled(ptOnCurve, 7.0f, Shadow::GetColor({ 1.0f, 0.3f, 0.45f, 0.30f }));
                dl->AddCircleFilled(ptOnCurve, 4.5f, Shadow::GetColor({ 1.0f, 0.3f, 0.45f, 1.0f }));
                dl->AddText({ cPos.x + 10.f, cPos.y + 8.f }, Shadow::GetColor(Shadow::GuiCol_TextHighlight),
                    std::format("De Casteljau Bezier (t={:.2f})", evalT));

                // 右半区：UI 节点编辑器连线（Node-Graph Bezier Wires + 信号脉冲流）
                dl->AddLine({ cPos.x + halfW, cPos.y + 8.f }, { cPos.x + halfW, cPos.y + cH - 8.f }, Shadow::GetColor(Shadow::GuiCol_Separator), 1.0f);
                float wireX0 = cPos.x + halfW + 24.f;
                float wireX1 = cPos.x + availW - 24.f;
                float wireSpan = std::max(40.f, wireX1 - wireX0);

                // 左右端口节点小框
                dl->AddRectFilled({ cPos.x + halfW + 10.f, cPos.y + 34.f }, { 16.f, cH - 46.f }, Shadow::GetColor({ 0.12f, 0.18f, 0.28f, 0.9f }), 4.0f);
                dl->AddRectFilled({ wireX1 - 2.f, cPos.y + 34.f }, { 16.f, cH - 46.f }, Shadow::GetColor({ 0.12f, 0.18f, 0.28f, 0.9f }), 4.0f);

                struct WireSpec { float yStartFrac, yEndFrac, hue, speed; };
                const WireSpec wires[] = {
                    { 0.30f, 0.78f, 0.54f, 0.55f },
                    { 0.55f, 0.32f, 0.82f, 0.75f },
                    { 0.80f, 0.56f, 0.14f, 0.42f }
                };
                for (int wIdx = 0; wIdx < 3; ++wIdx) {
                    const auto& w = wires[wIdx];
                    float yA = cPos.y + 24.f + (cH - 36.f) * w.yStartFrac;
                    float yB = cPos.y + 24.f + (cH - 36.f) * w.yEndFrac + std::sin(phase * 1.4f + static_cast<float>(wIdx) * 1.8f) * 10.f;
                    Vec2 wp0 = { wireX0, yA };
                    Vec2 wp1 = { wireX0 + wireSpan * 0.52f, yA };
                    Vec2 wp2 = { wireX1 - wireSpan * 0.52f, yB };
                    Vec2 wp3 = { wireX1, yB };

                    Color wireCol = Shadow::GetColor(DemoColorFromHSV(w.hue, 0.85f, 0.95f, 0.85f));
                    DemoAddBezierCubic(dl, wp0, wp1, wp2, wp3, wireCol, anim.bezier_thickness, 32);
                    dl->AddCircleFilled(wp0, 4.0f, wireCol);
                    dl->AddCircleFilled(wp3, 4.0f, wireCol);

                    // 沿贝塞尔连线流动的信号脉冲与拖尾
                    float pulseT = std::fmod(t * w.speed + static_cast<float>(wIdx) * 0.33f, 1.0f);
                    for (int tr = 4; tr >= 0; --tr) {
                        float sampleT = std::clamp(pulseT - static_cast<float>(tr) * 0.028f, 0.0f, 1.0f);
                        Vec2 sp = DemoEvalBezierCubic(wp0, wp1, wp2, wp3, sampleT);
                        float alpha = (1.0f - static_cast<float>(tr) * 0.20f);
                        float rad = 4.6f - static_cast<float>(tr) * 0.65f;
                        dl->AddCircleFilled(sp, rad, Shadow::GetColor({ 1.0f, 1.0f, 1.0f, alpha }));
                    }
                }
                dl->AddText({ cPos.x + halfW + 14.f, cPos.y + 8.f }, Shadow::GetColor(Shadow::GuiCol_TextHighlight), "Node-Graph Bezier Wires");

                Shadow::PopClipRect();
            }
        }

        Shadow::Spacing();

        // 第二画布：UI 缓动曲线 (cubic-bezier) 实时对比 + 频谱柱状图
        {
            Vec2 cPos = Shadow::GetCursorScreenPos();
            float availW = std::max(300.f, Shadow::g_Ctx.WindowPos.x + Shadow::g_Ctx.WindowSize.x - Shadow::GetRightMargin() - cPos.x);
            float cH = 165.0f;
            Shadow::Dummy({ availW, cH });
            if (!Shadow::IsRectVisible(cPos, { availW, cH })) return;

            dl->AddRectFilled(cPos, { availW, cH }, Shadow::GetColor({ 0.015f, 0.025f, 0.045f, 0.90f }), 6.0f);
            dl->AddRect(cPos, { availW, cH }, Shadow::GetColor(Shadow::GuiCol_Border), 1.0f, 6.0f);
            Shadow::PushClipRect(cPos, { cPos.x + availW, cPos.y + cH });

            float halfW = availW * 0.5f;

            // 左半区：UI cubic-bezier 缓动曲线与往复运动对比
            {
                const EasingDef& ed = easingDefs[std::clamp(anim.bezier_easing_preset, 0, 3)];
                float boxSize = 86.0f;
                float gx = cPos.x + 18.f;
                float gy = cPos.y + 42.f;

                dl->AddRect({ gx, gy }, { boxSize, boxSize }, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.16f }), 1.0f);
                dl->AddLine({ gx, gy + boxSize }, { gx + boxSize, gy }, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.15f }), 1.0f);

                Vec2 ep0 = { gx, gy + boxSize };
                Vec2 ep1 = { gx + ed.x1 * boxSize, gy + (1.0f - ed.y1) * boxSize };
                Vec2 ep2 = { gx + ed.x2 * boxSize, gy + (1.0f - ed.y2) * boxSize };
                Vec2 ep3 = { gx + boxSize, gy };

                dl->AddLine(ep0, ep1, Shadow::GetColor({ 1.0f, 0.65f, 0.2f, 0.45f }), 1.0f);
                dl->AddLine(ep3, ep2, Shadow::GetColor({ 1.0f, 0.65f, 0.2f, 0.45f }), 1.0f);
                DemoAddBezierCubic(dl, ep0, ep1, ep2, ep3, Shadow::GetColor({ 0.35f, 0.90f, 1.0f, 1.0f }), anim.bezier_thickness, 32);
                dl->AddCircleFilled(ep1, 3.5f, Shadow::GetColor({ 1.0f, 0.65f, 0.2f, 1.0f }));
                dl->AddCircleFilled(ep2, 3.5f, Shadow::GetColor({ 1.0f, 0.65f, 0.2f, 1.0f }));

                // 往复时间推进（ping-pong）
                float cycle = std::fmod(t * 0.55f, 2.0f);
                float linT = (cycle <= 1.0f) ? cycle : (2.0f - cycle);
                float easeY = DemoEvalCubicBezierEasingY(ed.x1, ed.y1, ed.x2, ed.y2, linT);

                dl->AddCircleFilled({ gx + linT * boxSize, gy + (1.0f - easeY) * boxSize }, 4.5f, Shadow::GetColor({ 1.0f, 0.35f, 0.45f, 1.0f }));

                // 轨道对比：顶部线性参考 vs 底部贝塞尔缓动球
                float trackX0 = gx + boxSize + 20.f;
                float trackW = std::max(40.f, (cPos.x + halfW - 14.f) - trackX0);
                float linTrackY = gy + 26.f;
                float easeTrackY = gy + 64.f;

                dl->AddText({ trackX0, linTrackY - 18.f }, Shadow::GetColor(Shadow::GuiCol_TextDisabled), "Linear");
                dl->AddLine({ trackX0, linTrackY }, { trackX0 + trackW, linTrackY }, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.20f }), 2.0f);
                dl->AddCircleFilled({ trackX0 + linT * trackW, linTrackY }, 5.5f, Shadow::GetColor({ 0.7f, 0.75f, 0.82f, 0.9f }));

                dl->AddText({ trackX0, easeTrackY - 18.f }, Shadow::GetColor(Shadow::GuiCol_TextHighlight), "Bezier Easing");
                dl->AddLine({ trackX0, easeTrackY }, { trackX0 + trackW, easeTrackY }, Shadow::GetColor({ 0.35f, 0.90f, 1.0f, 0.30f }), 2.0f);
                dl->AddCircleFilled({ trackX0 + easeY * trackW, easeTrackY }, 6.5f, Shadow::GetColor({ 1.0f, 0.35f, 0.45f, 1.0f }));

                dl->AddText({ cPos.x + 10.f, cPos.y + 8.f }, Shadow::GetColor(Shadow::GuiCol_TextHighlight), "Easing Curve Motion");
            }

            // 右半区：动画频谱柱状图
            {
                float specX0 = cPos.x + halfW + 14.f;
                float specW = halfW - 28.f;
                dl->AddLine({ cPos.x + halfW, cPos.y + 8.f }, { cPos.x + halfW, cPos.y + cH - 8.f }, Shadow::GetColor(Shadow::GuiCol_Separator), 1.0f);

                const int bars = 18;
                float barSlot = specW / static_cast<float>(bars);
                float barW = std::max(3.0f, barSlot - 3.0f);
                for (int b = 0; b < bars; ++b) {
                    float fb = static_cast<float>(b);
                    float amp = 0.25f + 0.35f * (0.5f + 0.5f * std::sin(t * 4.5f + fb * 0.6f))
                        + 0.30f * (0.5f + 0.5f * std::cos(t * 2.7f - fb * 0.9f));
                    float bh = amp * (cH - 42.0f);
                    float bx = specX0 + fb * barSlot;
                    float by = cPos.y + cH - 12.0f - bh;
                    Color bc = Shadow::GetColor(DemoColorFromHSV(0.58f - amp * 0.45f, 0.85f, 1.0f, 0.9f));
                    dl->AddRectFilled({ bx, by }, { barW, bh }, bc, 2.0f, Shadow::ShadowDrawFlags_RoundCornersTop);
                    dl->AddRectFilled({ bx, by - 4.0f }, { barW, 2.5f }, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.85f }));
                }
                dl->AddText({ specX0, cPos.y + 8.f }, Shadow::GetColor(Shadow::GuiCol_TextHighlight), "Animated Spectrum Bars");
            }

            Shadow::PopClipRect();
        }
    }

    inline void RenderDrawListInteractiveCanvas(DrawListAnimDemoState& anim) {
        ShadowDrawList* dl = Shadow::GetWindowDrawList();

        Shadow::ColorPicker("Brush Color##CanvCol", &anim.canvas_brush_color, Shadow::ShadowColorPickerFlags_NoRightAlign);
        Shadow::SameLine(0.f, 18.f);
        Shadow::Slider("Brush Size##CanvThk", &anim.canvas_brush_thickness, 1.0f, 14.0f, 0.5f, Shadow::ShadowSliderFlags_NoRightAlign, { 140.f, 0.f });

        Shadow::Checkbox("Show Grid##CanvGrid", &anim.canvas_show_grid);
        Shadow::SameLine();
        Shadow::Checkbox("Snap to Grid (20px)##CanvSnap", &anim.canvas_snap_grid);
        Shadow::SameLine();
        if (Shadow::Button("Undo##CanvUndo") && !anim.canvas_strokes.empty()) {
            anim.canvas_strokes.pop_back();
        }
        Shadow::SameLine();
        if (Shadow::Button("Clear##CanvClear")) {
            anim.canvas_strokes.clear();
        }

        Vec2 canvPos = Shadow::GetCursorScreenPos();
        float availW = std::max(260.f, Shadow::g_Ctx.WindowPos.x + Shadow::g_Ctx.WindowSize.x - Shadow::GetRightMargin() - canvPos.x);
        float canvH = 200.0f;
        Shadow::Dummy({ availW, canvH });

        bool hovered = Shadow::IsMouseHovering(canvPos, { availW, canvH });
        if (hovered && Shadow::g_Ctx.MouseDown) {
            // 阻止拖拽画布时触发窗口整体移动
            Shadow::g_Ctx.IsDragging = false;
            Vec2 rel = { Shadow::g_Ctx.MousePos.x - canvPos.x, Shadow::g_Ctx.MousePos.y - canvPos.y };
            if (anim.canvas_snap_grid) {
                rel.x = std::round(rel.x / 20.0f) * 20.0f;
                rel.y = std::round(rel.y / 20.0f) * 20.0f;
            }
            if (!anim.canvas_is_drawing) {
                anim.canvas_is_drawing = true;
                anim.canvas_strokes.push_back({ { rel }, anim.canvas_brush_color, anim.canvas_brush_thickness });
            }
            else if (!anim.canvas_strokes.empty()) {
                auto& pts = anim.canvas_strokes.back().points;
                if (pts.empty()) {
                    pts.push_back(rel);
                }
                else {
                    float dx = rel.x - pts.back().x;
                    float dy = rel.y - pts.back().y;
                    if (dx * dx + dy * dy >= 4.0f) {
                        pts.push_back(rel);
                    }
                }
            }
        }
        else if (!Shadow::g_Ctx.MouseDown) {
            anim.canvas_is_drawing = false;
        }

        if (hovered && Shadow::g_Ctx.RightMouseClicked) {
            if (!anim.canvas_strokes.empty()) {
                anim.canvas_strokes.pop_back();
            }
        }

        if (!Shadow::IsRectVisible(canvPos, { availW, canvH })) return;

        dl->AddRectFilled(canvPos, { availW, canvH }, Shadow::GetColor({ 0.015f, 0.02f, 0.035f, 0.95f }), 6.0f);
        if (anim.canvas_show_grid) {
            DemoAddGrid(dl, canvPos, { availW, canvH }, 20.0f, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.07f }), 1.0f);
        }
        dl->AddRect(canvPos, { availW, canvH }, Shadow::GetColor(hovered ? Shadow::GuiCol_TextHighlight : Shadow::GuiCol_Border), 1.0f, 6.0f);

        Shadow::PushClipRect(canvPos, { canvPos.x + availW, canvPos.y + canvH });
        for (const auto& stroke : anim.canvas_strokes) {
            Color sCol = Shadow::GetColor(stroke.color);
            if (stroke.points.size() == 1) {
                dl->AddCircleFilled({ canvPos.x + stroke.points[0].x, canvPos.y + stroke.points[0].y }, stroke.thickness * 0.5f, sCol);
            }
            else {
                for (size_t i = 1; i < stroke.points.size(); ++i) {
                    Vec2 p0 = { canvPos.x + stroke.points[i - 1].x, canvPos.y + stroke.points[i - 1].y };
                    Vec2 p1 = { canvPos.x + stroke.points[i].x, canvPos.y + stroke.points[i].y };
                    dl->AddLine(p0, p1, sCol, stroke.thickness);
                    dl->AddCircleFilled(p1, stroke.thickness * 0.48f, sCol);
                }
            }
        }
        dl->AddText({ canvPos.x + 10.f, canvPos.y + 8.f }, Shadow::GetColor(Shadow::GuiCol_TextDisabled),
            std::format("Drag Left-Mouse to Draw | Right-Click to Undo | Strokes: {}", anim.canvas_strokes.size()));
        Shadow::PopClipRect();
    }

    inline void ShowDrawListAnimationsWindow() {
        if (!g_DemoState.show_drawlist_anim_window) return;

        auto& anim = g_DemoState.drawlist_anim;
        const float dt = anim.anim_paused ? 0.0f : std::clamp(static_cast<float>(Shadow::g_Ctx.DeltaTime), 0.0f, 0.05f) * anim.anim_speed;
        anim.anim_time += static_cast<double>(dt);

        Shadow::Vec2 screen_size = Shadow::GetIO().DisplaySize;
        Shadow::SetNextWindowPos({ screen_size.x * 0.48f, screen_size.y * 0.06f }, Shadow::ShadowCond_Once);
        Shadow::SetNextWindowSize({ 680.0f, 700.0f }, Shadow::ShadowCond_Once);

        if (Shadow::Begin("DrawList Animations & Canvas##DLAnimWindow")) {
            Shadow::Checkbox("Pause Animations##DLAnimPause", &anim.anim_paused);
            Shadow::SameLine(0.f, 20.f);
            if (Shadow::Button("Close##DLAnimClose")) {
                g_DemoState.show_drawlist_anim_window = false;
            }
            Shadow::Slider("Anim Speed##DLAnimSpd", &anim.anim_speed, 0.1f, 3.0f, 0.05f);
            Shadow::Separator();

            if (Shadow::TreeNode("1. Orbital Arcs & Spinners##DLAnimArcs", Shadow::ShadowTreeNodeFlags_DefaultOpen)) {
                RenderDrawListOrbitalArcs(anim);
            }
            Shadow::TreePop();

            if (Shadow::TreeNode("2. Circle Snake Effect##DLAnimSnake", Shadow::ShadowTreeNodeFlags_DefaultOpen)) {
                RenderDrawListSnakeEffect(anim, dt);
            }
            Shadow::TreePop();

            if (Shadow::TreeNode("3. Radar, Particles & Clock##DLAnimRadarClock")) {
                RenderDrawListRadarParticlesClock(anim, dt);
            }
            Shadow::TreePop();

            if (Shadow::TreeNode("4. Bezier & Spectrum##DLCurves")) {
                RenderDrawListBezierAndSpectrum(anim);
            }
            Shadow::TreePop();

            if (Shadow::TreeNode("5. Paint Canvas##DLCanvas")) {
                RenderDrawListInteractiveCanvas(anim);
            }
            Shadow::TreePop();
        }
        Shadow::End();
    }

    inline void ComputeTaskMgrGridLayout(uint32_t threadCount, int& outCols, int& outRows) noexcept {
        if (threadCount <= 1) { outCols = 1; outRows = 1; }
        else if (threadCount == 2) { outCols = 2; outRows = 1; }
        else if (threadCount <= 4) { outCols = 2; outRows = 2; }
        else if (threadCount <= 6) { outCols = 3; outRows = 2; }
        else if (threadCount <= 8) { outCols = 4; outRows = 2; }
        else if (threadCount <= 12) { outCols = 4; outRows = 3; }
        else if (threadCount <= 16) { outCols = 4; outRows = 4; }
        else if (threadCount <= 20) { outCols = 5; outRows = 4; }
        else if (threadCount <= 24) { outCols = 6; outRows = 4; }
        else if (threadCount <= 32) { outCols = 8; outRows = 4; }
        else if (threadCount <= 48) { outCols = 8; outRows = 6; }
        else if (threadCount <= 64) { outCols = 8; outRows = 8; }
        else {
            outCols = 12;
            outRows = static_cast<int>((threadCount + 11u) / 12u);
        }
    }

    inline void ShowPerformanceWindow() {
        if (!g_DemoState.show_perf_window) return;

        auto& perf = g_DemoState.perf_panel;
        SampleCpuPerformance(perf);

        Shadow::Vec2 screen_size = Shadow::GetIO().DisplaySize;
        Shadow::SetNextWindowPos({ screen_size.x * 0.45f, screen_size.y * 0.05f }, Shadow::ShadowCond_Once);
        Shadow::SetNextWindowSize({ 680.0f, 700.0f }, Shadow::ShadowCond_Once);

        if (Shadow::Begin("Performance - CPU##PerfWindow")) {
            ShadowDrawList* dl = Shadow::GetWindowDrawList();
            ShadowFont font = !Shadow::g_Ctx.FontStack.empty() ? Shadow::g_Ctx.FontStack.back().Font : Shadow::g_Ctx.DefaultFont;
            const Color shadowCol = Shadow::GetColor(Shadow::GuiCol_TextShadow);
            const Color outlineCol = Shadow::GetColor(Shadow::GuiCol_TextOutline);

            // 顶部控制栏
            Shadow::Checkbox("Pause##PerfPause", &perf.paused);
            Shadow::SameLine(0.f, 16.f);
            if (Shadow::Button("Reset History##PerfClr")) {
                for (auto& h : perf.thread_histories) {
                    std::fill(h.begin(), h.end(), 0.0f);
                }
            }
            Shadow::SameLine(0.f, 16.f);
            if (Shadow::Button("Close##PerfClose")) {
                g_DemoState.show_perf_window = false;
            }
            Shadow::Separator();

            const float rightMargin = Shadow::GetRightMargin();
            const float availW = std::max(360.0f, Shadow::g_Ctx.WindowPos.x + Shadow::g_Ctx.WindowSize.x - rightMargin - Shadow::GetCursorScreenPos().x);

            // 1. CPU 标题行：左侧大号 "CPU"，右侧 CPU 型号名称
            {
                Vec2 hdrPos = Shadow::GetCursorScreenPos();
                const float titleScale = 1.65f;
                Vec2 cpuTitleSz = Shadow::g_Ctx.TextSizeFn && font ? Shadow::g_Ctx.TextSizeFn(font, titleScale, false, "CPU") : Vec2{ 48.f, 30.f };
                Vec2 cpuNameSz = Shadow::MeasureTextSize(perf.cpu_name);
                float hdrH = std::max(cpuTitleSz.y, cpuNameSz.y) + 4.0f;
                Shadow::Dummy({ availW, hdrH });

                if (Shadow::IsRectVisible(hdrPos, { availW, hdrH })) {
                    dl->AddText(font, titleScale, shadowCol, outlineCol, hdrPos, Shadow::GetColor(Shadow::GuiCol_TextHighlight), "CPU");
                    float nameY = hdrPos.y + (hdrH - cpuNameSz.y) * 0.5f;
                    dl->AddText({ hdrPos.x + std::max(cpuTitleSz.x + 12.0f, availW - cpuNameSz.x), nameY },
                        Shadow::GetColor(Shadow::GuiCol_Text), perf.cpu_name);
                }
            }

            // 2. 子标题行：左侧 "% Utilization over 60 seconds"，右侧 "100%"
            {
                Vec2 subPos = Shadow::GetCursorScreenPos();
                const char* leftTxt = "% Utilization over 60 seconds";
                const char* rightTxt = "100%";
                Vec2 lSz = Shadow::MeasureTextSize(leftTxt);
                Vec2 rSz = Shadow::MeasureTextSize(rightTxt);
                float subH = std::max(lSz.y, rSz.y);
                Shadow::Dummy({ availW, subH });

                if (Shadow::IsRectVisible(subPos, { availW, subH })) {
                    dl->AddText(subPos, Shadow::GetColor(Shadow::GuiCol_TextDisabled), leftTxt);
                    dl->AddText({ subPos.x + availW - rSz.x, subPos.y }, Shadow::GetColor(Shadow::GuiCol_TextDisabled), rightTxt);
                }
            }

            // 3. 任务管理器多线程网格视图（静止网格 + 轻量级分桶填充与共线简化折线）
            {
                int cols = 1, rows = 1;
                ComputeTaskMgrGridLayout(perf.logical_processors, cols, rows);

                Vec2 gridPos = Shadow::GetCursorScreenPos();
                const float cellGap = 5.0f;
                const float gridH = std::clamp(availW * 0.55f, 200.0f, 360.0f);
                const float cellW = std::max(24.0f, (availW - cellGap * static_cast<float>(cols - 1)) / static_cast<float>(cols));
                const float cellH = std::max(24.0f, (gridH - cellGap * static_cast<float>(rows - 1)) / static_cast<float>(rows));
                Shadow::Dummy({ availW, gridH });

                const Color cellBg = Shadow::GetColor({ 0.022f, 0.034f, 0.054f, 0.92f });
                const Color cellGrid = Shadow::GetColor({ 0.14f, 0.30f, 0.48f, 0.24f });
                const Color cellBorder = Shadow::GetColor({ 0.18f, 0.52f, 0.85f, 0.90f });
                const Color cellBorderHover = Shadow::GetColor({ 0.40f, 0.82f, 1.00f, 1.00f });
                const Color curveFill = Shadow::GetColor({ 0.12f, 0.52f, 0.86f, 0.28f });
                const Color curveLine = Shadow::GetColor({ 0.26f, 0.74f, 1.00f, 1.00f });

                int hoveredThread = -1;
                std::vector<Vec2> pts;
                pts.reserve(PERF_HISTORY_SAMPLES);

                for (uint32_t i = 0; i < perf.logical_processors; ++i) {
                    int r = static_cast<int>(i) / cols;
                    int c = static_cast<int>(i) % cols;
                    Vec2 cPos = {
                        gridPos.x + static_cast<float>(c) * (cellW + cellGap),
                        gridPos.y + static_cast<float>(r) * (cellH + cellGap)
                    };
                    Vec2 cSize = { cellW, cellH };

                    if (!Shadow::IsRectVisible(cPos, cSize)) continue;

                    bool hovered = Shadow::IsMouseHovering(cPos, cSize);
                    if (hovered) hoveredThread = static_cast<int>(i);

                    dl->AddRectFilled(cPos, cSize, cellBg);

                    Shadow::PushClipRect(cPos, { cPos.x + cSize.x, cPos.y + cSize.y });

                    // 静止内部网格线（4 条水平线 + 5 条垂直线，与 Windows 任务管理器一致不随波浪移动）
                    for (int h = 1; h <= 4; ++h) {
                        float gy = cPos.y + cSize.y * (static_cast<float>(h) / 5.0f);
                        dl->AddLine({ cPos.x, gy }, { cPos.x + cSize.x, gy }, cellGrid, 1.0f);
                    }
                    for (int v = 1; v <= 5; ++v) {
                        float gx = cPos.x + cSize.x * (static_cast<float>(v) / 6.0f);
                        dl->AddLine({ gx, cPos.y }, { gx, cPos.y + cSize.y }, cellGrid, 1.0f);
                    }

                    const auto& hist = perf.thread_histories[i];
                    if (hist.size() >= 2) {
                        const float bottomY = cPos.y + cSize.y;
                        const size_t n = hist.size();

                        // 1) 轻量级分桶阴影填充（最多 20 次 AddRectFilled，跳过 <1px 区域，替代 118 个三角面）
                        constexpr size_t FILL_BUCKETS = 20;
                        const float bucketW = cSize.x / static_cast<float>(FILL_BUCKETS);
                        for (size_t b = 0; b < FILL_BUCKETS; ++b) {
                            size_t idxStart = (b * n) / FILL_BUCKETS;
                            size_t idxEnd = std::max(idxStart + 1, ((b + 1) * n) / FILL_BUCKETS);
                            float sumU = 0.0f;
                            for (size_t k = idxStart; k < idxEnd; ++k) {
                                sumU += std::clamp(hist[k], 0.0f, 100.0f) / 100.0f;
                            }
                            float avgU = sumU / static_cast<float>(idxEnd - idxStart);
                            float fillH = avgU * cSize.y;
                            if (fillH >= 1.0f) {
                                dl->AddRectFilled(
                                    { cPos.x + static_cast<float>(b) * bucketW, bottomY - fillH },
                                    { bucketW + 0.5f, fillH },
                                    curveFill
                                );
                            }
                        }

                        // 2) 共线简化折线（60 样本保留特征峰值，合并平缓段以大幅降低 DrawCall）
                        pts.clear();
                        const float stepX = cSize.x / static_cast<float>(PERF_HISTORY_SAMPLES - 1);
                        for (size_t s = 0; s < n; ++s) {
                            float u = std::clamp(hist[s], 0.0f, 100.0f) / 100.0f;
                            pts.push_back({ cPos.x + static_cast<float>(s) * stepX, bottomY - u * cSize.y });
                        }

                        constexpr float SIMPLIFY_EPS_PX = 0.9f;
                        size_t anchor = 0;
                        for (size_t k = 2; k < pts.size(); ++k) {
                            const Vec2& a = pts[anchor];
                            const Vec2& b = pts[k];
                            float dxAB = b.x - a.x;
                            bool exceed = false;
                            if (dxAB > 0.0001f) {
                                for (size_t m = anchor + 1; m < k; ++m) {
                                    float tLerp = (pts[m].x - a.x) / dxAB;
                                    float expectedY = a.y + (b.y - a.y) * tLerp;
                                    if (std::abs(pts[m].y - expectedY) > SIMPLIFY_EPS_PX) {
                                        exceed = true;
                                        break;
                                    }
                                }
                            }
                            if (exceed) {
                                dl->AddLine(pts[anchor], pts[k - 1], curveLine, 1.25f);
                                anchor = k - 1;
                            }
                        }
                        dl->AddLine(pts[anchor], pts.back(), curveLine, 1.25f);
                    }

                    Shadow::PopClipRect();
                    dl->AddRect(cPos, cSize, hovered ? cellBorderHover : cellBorder, 1.0f);
                }

                if (hoveredThread >= 0) {
                    Shadow::BeginTooltip();
                    Shadow::Text(std::format("CPU {}: {:.1f}%",
                        hoveredThread, perf.thread_current_usage[static_cast<size_t>(hoveredThread)]));
                    Shadow::EndTooltip();
                }
            }

            Shadow::Spacing({ 0.f, 8.f });

            // 4. 底部任务管理器两栏指标区（自适应测量间距，彻底消除缩放与重叠问题）
            {
                Vec2 botPos = Shadow::GetCursorScreenPos();
                const float lblH = Shadow::MeasureTextSize("A").y;
                const float kpiScale = 1.18f;
                const float kpiH = (Shadow::g_Ctx.TextSizeFn && font) ? Shadow::g_Ctx.TextSizeFn(font, kpiScale, false, "0").y : (lblH * kpiScale);
                const float rowStep = lblH + kpiH + 12.0f;
                const float lineH = std::max(20.0f, lblH + 4.0f);
                const float botH = std::max(rowStep * 3.0f, lineH * 8.0f);
                Shadow::Dummy({ availW, botH });

                if (Shadow::IsRectVisible(botPos, { availW, botH })) {
                    const Color lblCol = Shadow::GetColor(Shadow::GuiCol_TextDisabled);
                    const Color valCol = Shadow::GetColor(Shadow::GuiCol_TextHighlight);

                    auto DrawKpi = [&](float x, float y, std::string_view label, std::string_view value) {
                        dl->AddText({ x, y }, lblCol, label);
                        dl->AddText(font, kpiScale, shadowCol, outlineCol, { x, y + lblH + 2.0f }, valCol, value);
                        };

                    // 左侧 KPI 区域（3 行）
                    float leftX = botPos.x;
                    float colStep1 = std::max(92.0f, availW * 0.145f);

                    DrawKpi(leftX, botPos.y, "Utilization", std::format("{:.0f}%", perf.total_utilization));
                    DrawKpi(leftX + colStep1, botPos.y, "Speed", std::format("{:.2f} GHz", perf.current_speed_ghz));

                    float row2Y = botPos.y + rowStep;
                    DrawKpi(leftX, row2Y, "Processes", std::format("{}", perf.process_count));
                    DrawKpi(leftX + colStep1 * 0.90f, row2Y, "Threads", std::format("{}", perf.thread_count));
                    DrawKpi(leftX + colStep1 * 1.80f, row2Y, "Handles", std::format("{}", perf.handle_count));

                    float row3Y = botPos.y + rowStep * 2.0f;
                    DrawKpi(leftX, row3Y, "Up time", FormatUptimeTaskMgr(perf.uptime_ms));

                    // 右侧硬件规格列表（动态测量最宽标签，确保与数值之间不重叠）
                    struct SpecRow { const char* key; std::string val; };
                    const SpecRow specs[] = {
                        { "Base speed:",         std::format("{:.2f} GHz", perf.base_speed_ghz) },
                        { "Sockets:",            std::format("{}", perf.socket_count) },
                        { "Cores:",              std::format("{}", perf.physical_cores) },
                        { "Logical processors:", std::format("{}", perf.logical_processors) },
                        { "Virtualization:",     perf.virtualization_enabled ? "Enabled" : "Disabled" },
                        { "L1 cache:",           FormatCacheSizeTaskMgr(perf.l1_cache_bytes) },
                        { "L2 cache:",           FormatCacheSizeTaskMgr(perf.l2_cache_bytes) },
                        { "L3 cache:",           FormatCacheSizeTaskMgr(perf.l3_cache_bytes) }
                    };

                    float maxKeyW = 0.0f;
                    for (int s = 0; s < 8; ++s) {
                        maxKeyW = std::max(maxKeyW, Shadow::MeasureTextSize(specs[s].key).x);
                    }

                    float specKeyX = botPos.x + std::max(295.0f, availW * 0.48f);
                    float specValX = specKeyX + maxKeyW + 18.0f;

                    for (int s = 0; s < 8; ++s) {
                        float ry = botPos.y + static_cast<float>(s) * lineH;
                        dl->AddText({ specKeyX, ry }, lblCol, specs[s].key);
                        dl->AddText({ specValX, ry }, Shadow::GetColor(Shadow::GuiCol_Text), specs[s].val);
                    }
                }
            }
        }
        Shadow::End();
    }

    // ShowDemoWindow
    inline void ShowDemoWindow() {
        static bool show_demo = true;
        if (!show_demo) return;

        static float demo_global_gamma = GLOBAL_GAMMA_DEFAULT; // 控制整个 Demo 窗口的全局伽马值

        Shadow::ShadowFont font_arialbd = Shadow::LoadFontFromFile(L"C:\\Windows\\Fonts\\arialbd.ttf", 32);

        static Shadow::ShadowWindowFlags win_flags = Shadow::ShadowWindowFlags_MenuBar;
        static Shadow::ShadowTabBarFlags tab_flags = Shadow::ShadowTabBarFlags_Reorderable | Shadow::ShadowTabBarFlags_FittingPolicyScroll;

        Shadow::Vec2 screen_size = Shadow::GetIO().DisplaySize;

        Shadow::SetNextWindowSize({ screen_size.x * 0.5f, screen_size.y * 0.7f }, Shadow::ShadowCond_Once);

        Shadow::PushGamma(demo_global_gamma);

        if (Shadow::Begin("Shadow Gui Demo##DemoWindow", win_flags)) {
            if (Shadow::BeginMenuBar()) {
                if (Shadow::BeginMenu("File")) {

                    if (Shadow::MenuItem("New", "Ctrl+N")) {}
                    if (Shadow::MenuItem("Open", "Ctrl+O")) {}

                    if (Shadow::BeginMenu("Open Recent 1")) {
                        Shadow::MenuItem("File 1.txt");
                        Shadow::MenuItem("File 2.txt");

                        if (Shadow::BeginMenu("Open Recent 2")) {
                            Shadow::MenuItem("File 3.txt");
                            Shadow::MenuItem("File 4.txt");

                            if (Shadow::BeginMenu("Open Recent 3")) {
                                Shadow::MenuItem("File 5.txt");
                                Shadow::MenuItem("File 6.txt");
                            }
                            Shadow::EndMenu();
                        }
                        Shadow::EndMenu();
                    }
                    Shadow::EndMenu();

                    Shadow::Separator();
                    static bool save_as_checked = false;
                    Shadow::MenuItem("Save As...", "", &save_as_checked);
                    Shadow::MenuItem("Exit", "Alt+F4");
                }
                Shadow::EndMenu();

                if (Shadow::BeginMenu("Edit")) {
                    Shadow::MenuItem("Undo", "Ctrl+Z");
                    Shadow::MenuItem("Redo", "Ctrl+Y", nullptr, false); // Disabled
                    Shadow::Separator();
                    Shadow::MenuItem("Cut", "Ctrl+X");
                    Shadow::MenuItem("Copy", "Ctrl+C");
                    Shadow::MenuItem("Paste", "Ctrl+V");
                }
                Shadow::EndMenu();

                if (Shadow::BeginMenu("View")) {
                    Shadow::MenuItem("Show Toolbar");
                    Shadow::MenuItem("Show Sidebar");

                    if (Shadow::BeginMenu("Theme")) {
                        Shadow::MenuItem("Dark");
                        Shadow::MenuItem("Light");
                    }
                    Shadow::EndMenu();
                }
                Shadow::EndMenu();
                Shadow::MenuItem("Direct Item");
            }
            Shadow::EndMenuBar();

            if (Shadow::BeginTabBar("DemoTabBar", tab_flags)) {

                // Page 1: All standard controls and full flag tests (with combined flag demos)
                if (Shadow::BeginTabItem("Standard Controls")) {
                    Shadow::Checkbox("Show DrawList Animations & Canvas Window##ToggleDLAnim", &g_DemoState.show_drawlist_anim_window);
                    Shadow::HelpMarker("Opens a dedicated window with Orbital Arcs, Snake Effect, Radar/Particles/Clock, Bezier/Spectrum, and Interactive Paint Canvas.");
                    Shadow::Checkbox("Show Performance Monitor Window##TogglePerfWin", &g_DemoState.show_perf_window);
                    Shadow::HelpMarker("Opens a Task Manager style dark-theme CPU performance window showing per-thread graphs, frequencies, and cache specs.");

                    if (Shadow::TreeNode("Text Elements")) {
                        Shadow::Text("Standard Text");
                        Shadow::HelpMarker("Basic text output using Shadow::Text.");

                        Shadow::PushTextOutline();
                        Shadow::Text("Outlined Text");
                        Shadow::PopTextOutline();
                        Shadow::HelpMarker("using Shadow::PushTextOutline.");

                        Shadow::TextDisabled("Disabled Text");
                        Shadow::HelpMarker("Text with disabled color using Shadow::TextDisabled.");

                        Shadow::TextColored({ 1.f, 0.5f, 0.5f, 1.f }, "Colored Text");
                        Shadow::HelpMarker("Text with custom RGB color using Shadow::TextColored.");

                        Shadow::TextWrapped({ 0.5f, 1.f, 0.5f, 1.f }, "This is a long wrapped text that will automatically break into multiple lines depending on the window width...");
                        Shadow::HelpMarker("Wrapped text adjusts to window/clip width automatically using Shadow::TextWrapped.");
                    }
                    Shadow::TreePop(); // Unconditional Pop

                    if (Shadow::TreeNode("Basic Widgets")) {
                        static bool bVal1 = false, bVal2 = true;
                        Shadow::Checkbox("Checkbox 1", &bVal1);
                        Shadow::HelpMarker("Standard Checkbox widget.");

                        Shadow::Switch("Switch 1", &bVal2);
                        Shadow::HelpMarker("Standard Switch toggle widget.");

                        if (Shadow::Button("Click Me")) {}
                        Shadow::HelpMarker("Standard Button widget.");
                    }
                    Shadow::TreePop();

                    if (Shadow::TreeNode("Images & Image Buttons")) {
                        Shadow::ShadowTexture demoTex = Shadow::LoadTextureFromBuffer(Shadow_Titlebar::Logo, sizeof(Shadow_Titlebar::Logo));

                        // 1. Shadow::Image 基础与不同参数用法演示
                        Shadow::Text("Shadow::Image");

                        // 基础默认颜色与尺寸
                        Shadow::Image(demoTex, { 48.f, 48.f });
                        Shadow::HelpMarker("Shadow::Image rendered with default full-white tint color.");

                        // 自定义着色 / 滤镜
                        Shadow::SameLine();
                        Shadow::Image(demoTex, { 48.f, 48.f }, { 1.f, 0.4f, 0.4f, 1.f });
                        Shadow::HelpMarker("Shadow::Image rendered with custom red color tint.");

                        Shadow::SameLine();
                        Shadow::Image(demoTex, { 48.f, 48.f }, { 0.4f, 0.8f, 1.f, 0.6f });
                        Shadow::HelpMarker("Shadow::Image rendered with semi-transparent cyan tint.");

                        // 禁用状态下的 Image
                        Shadow::BeginDisabled(true);
                        Shadow::SameLine();
                        Shadow::Image(demoTex, { 48.f, 48.f });
                        Shadow::EndDisabled();
                        Shadow::HelpMarker("Shadow::Image rendered inside BeginDisabled() block (auto opacity scaled).");

                        Shadow::Separator();

                        // 2. Shadow::ImageButton 各种交互与排布演示
                        Shadow::Text("Shadow::ImageButton Demos");

                        static int img_btn_click_count = 0;
                        if (Shadow::ImageButton("BasicImageBtn##1", demoTex, { 32.f, 32.f })) {
                            img_btn_click_count++;
                        }
                        Shadow::HelpMarker("Standard ImageButton. Click to increment counter.");
                        Shadow::SameLine();
                        Shadow::Text(std::format("Clicked: {} times", img_btn_click_count));

                        // 横向排布与不同尺寸的 ImageButton
                        Shadow::Text("Horizontal Toolbar of ImageButtons:");
                        for (int i = 0; i < 3; ++i) {
                            if (Shadow::ImageButton(std::format("ToolbarBtn_{}##Tool", i), demoTex, { 28.f, 28.f })) {
                                // Toolbar button click action
                            }
                            if (i < 2) Shadow::SameLine();
                        }
                        Shadow::HelpMarker("Multiple ImageButtons packed horizontally using SameLine().");

                        // 禁用状态下的 ImageButton
                        Shadow::BeginDisabled(true);
                        Shadow::ImageButton("DisabledImageBtn##Dis", demoTex, { 32.f, 32.f });
                        Shadow::EndDisabled();
                        Shadow::HelpMarker("Shadow::ImageButton rendered inside BeginDisabled() block.");
                    }
                    Shadow::TreePop();

                    if (Shadow::TreeNode("Selectables & Combos")) {
                        static bool sel1 = false, sel2 = true;
                        Shadow::Selectable("Selectable 1", &sel1);
                        Shadow::HelpMarker("Selectable taking a boolean pointer (toggle mode).");

                        Shadow::Selectable("Selectable 2 (No Pointer)", sel2);
                        Shadow::HelpMarker("Selectable taking a simple boolean (trigger mode).");

                        static int combo_standard_idx = 0;
                        static int combo_notext_idx = 0;
                        static int combo_noright_idx = 0;
                        static int combo_fittext_idx = 0;
                        static int combo_notext_noright_idx = 0;
                        static int combo_fittext_noright_idx = 0;
                        static int combo_notext_fittext_idx = 0;
                        static int combo_notext_noright_fittext_idx = 0;
                        std::vector<std::string> combo_items = { "Item A", "Item B", "Item C" };

                        Shadow::Combo("Standard Combo", &combo_standard_idx, combo_items);
                        Shadow::HelpMarker("Standard combo box (ShadowComboFlags_None).");

                        Shadow::Combo("Combo NoText", &combo_notext_idx, combo_items, Shadow::ShadowComboFlags_NoText);
                        Shadow::HelpMarker("Combo without left label (ShadowComboFlags_NoText).");

                        Shadow::Combo("Combo NoRightAlign", &combo_noright_idx, combo_items, Shadow::ShadowComboFlags_NoRightAlign);
                        Shadow::HelpMarker("Combo tightly packed next to text (ShadowComboFlags_NoRightAlign).");

                        Shadow::Combo("Combo FitText", &combo_fittext_idx, combo_items, Shadow::ShadowComboFlags_FitText);
                        Shadow::HelpMarker("Combo width adapts to selected text length (ShadowComboFlags_FitText).");

                        // Combo Flags combined demos
                        Shadow::Combo("Combo NoText+NoRightAlign", &combo_notext_noright_idx, combo_items, Shadow::ShadowComboFlags_NoText | Shadow::ShadowComboFlags_NoRightAlign);
                        Shadow::HelpMarker("Combines NoText and NoRightAlign.");

                        Shadow::Combo("Combo FitText+NoRightAlign", &combo_fittext_noright_idx, combo_items, Shadow::ShadowComboFlags_FitText | Shadow::ShadowComboFlags_NoRightAlign);
                        Shadow::HelpMarker("Combines FitText and NoRightAlign.");

                        Shadow::Combo("Combo NoText+FitText", &combo_notext_fittext_idx, combo_items, Shadow::ShadowComboFlags_NoText | Shadow::ShadowComboFlags_FitText);
                        Shadow::HelpMarker("Combines NoText and FitText.");

                        Shadow::Combo("Combo NoText+NoRightAlign+FitText", &combo_notext_noright_fittext_idx, combo_items, Shadow::ShadowComboFlags_NoText | Shadow::ShadowComboFlags_NoRightAlign | Shadow::ShadowComboFlags_FitText);
                        Shadow::HelpMarker("Combines NoText, NoRightAlign, and FitText.");
                    }
                    Shadow::TreePop();

                    if (Shadow::TreeNode("Sliders")) {
                        static float s1 = 0.5f, s2 = 1.0f, s3 = 50.f, s4 = 75.f;
                        Shadow::Slider("Standard Slider", &s1, 0.f, 1.f);
                        Shadow::HelpMarker("Basic float slider (ShadowSliderFlags_None).");

                        Shadow::Slider("Slider NoText", &s2, 0.f, 10.f, 0.f, Shadow::ShadowSliderFlags_NoText);
                        Shadow::HelpMarker("Slider without label (ShadowSliderFlags_NoText).");

                        Shadow::Slider("Slider NoRightAlign", &s3, 0.f, 100.f, 1.f, Shadow::ShadowSliderFlags_NoRightAlign);
                        Shadow::HelpMarker("Slider that doesn't stretch to right margin (ShadowSliderFlags_NoRightAlign).");

                        // Slider Flags combined demos
                        Shadow::Slider("Slider NoText+NoRightAlign", &s4, 0.f, 100.f, 0.f, Shadow::ShadowSliderFlags_NoText | Shadow::ShadowSliderFlags_NoRightAlign);
                        Shadow::HelpMarker("Combines NoText and NoRightAlign.");
                    }
                    Shadow::TreePop();

                    if (Shadow::TreeNode("Inputs (Text & Float)")) {
                        Shadow::InputText("Standard Input", g_DemoState.txt_standard);
                        Shadow::HelpMarker("Standard text input (ShadowInputTextFlags_None).");

                        Shadow::InputTextWithHint("Hint Input", "Enter your name...", g_DemoState.txt_hint);
                        Shadow::HelpMarker("Input with background hint text.");

                        Shadow::InputText("Decimal Only", g_DemoState.txt_decimal, Shadow::ShadowInputTextFlags_CharsDecimal);
                        Shadow::HelpMarker("Only numbers allowed (ShadowInputTextFlags_CharsDecimal).");

                        Shadow::InputText("Hexadecimal Only", g_DemoState.txt_hexadecimal, Shadow::ShadowInputTextFlags_CharsHexadecimal);
                        Shadow::HelpMarker("Only hex allowed (ShadowInputTextFlags_CharsHexadecimal).");

                        Shadow::InputText("Scientific Only", g_DemoState.txt_scientific, Shadow::ShadowInputTextFlags_CharsScientific);
                        Shadow::HelpMarker("Scientific numbers (ShadowInputTextFlags_CharsScientific).");

                        Shadow::InputText("Uppercase Only", g_DemoState.txt_uppercase, Shadow::ShadowInputTextFlags_CharsUppercase);
                        Shadow::HelpMarker("Auto converts to uppercase (ShadowInputTextFlags_CharsUppercase).");

                        Shadow::InputText("No Blanks", g_DemoState.txt_noblank, Shadow::ShadowInputTextFlags_CharsNoBlank);
                        Shadow::HelpMarker("Spaces restricted (ShadowInputTextFlags_CharsNoBlank).");

                        Shadow::InputText("Password", g_DemoState.txt_password, Shadow::ShadowInputTextFlags_Password);
                        Shadow::HelpMarker("Text obfuscated with * (ShadowInputTextFlags_Password).");

                        Shadow::InputText("Read Only", g_DemoState.txt_readonly, Shadow::ShadowInputTextFlags_ReadOnly);
                        Shadow::HelpMarker("Cannot be modified (ShadowInputTextFlags_ReadOnly).");

                        Shadow::InputText("Escape Clears", g_DemoState.txt_escape, Shadow::ShadowInputTextFlags_EscapeClearsAll);
                        Shadow::HelpMarker("Press Esc to clear text (ShadowInputTextFlags_EscapeClearsAll).");

                        Shadow::InputText("Auto Select All", g_DemoState.txt_autoselect, Shadow::ShadowInputTextFlags_AutoSelectAll);
                        Shadow::HelpMarker("Highlights all text on click (ShadowInputTextFlags_AutoSelectAll).");

                        Shadow::InputText("##NoNameInput", g_DemoState.txt_noname, Shadow::ShadowInputTextFlags_NoName);
                        Shadow::HelpMarker("InputText with NoName flag, no label drawn (ShadowInputTextFlags_NoName).");

                        Shadow::InputText("Align Center", g_DemoState.txt_align, Shadow::ShadowInputTextFlags_AlignCenter);
                        Shadow::HelpMarker("InputText with AlignCenter flag (ShadowInputTextFlags_AlignCenter).");

                        // InputText Flags combined demos
                        Shadow::InputText("Pwd+AutoSel+EscClr", g_DemoState.txt_combo1, Shadow::ShadowInputTextFlags_Password | Shadow::ShadowInputTextFlags_AutoSelectAll | Shadow::ShadowInputTextFlags_EscapeClearsAll);
                        Shadow::HelpMarker("Combines Password, AutoSelectAll, and EscapeClearsAll.");

                        Shadow::InputText("Dec+NoBlank+AutoSel", g_DemoState.txt_combo2, Shadow::ShadowInputTextFlags_CharsDecimal | Shadow::ShadowInputTextFlags_CharsNoBlank | Shadow::ShadowInputTextFlags_AutoSelectAll);
                        Shadow::HelpMarker("Combines CharsDecimal, CharsNoBlank, and AutoSelectAll.");

                        Shadow::InputText("ReadOnly+AutoSel", g_DemoState.txt_combo3, Shadow::ShadowInputTextFlags_ReadOnly | Shadow::ShadowInputTextFlags_AutoSelectAll);
                        Shadow::HelpMarker("Combines ReadOnly and AutoSelectAll.");

                        Shadow::InputText("Upper+NoBlank", g_DemoState.txt_combo4, Shadow::ShadowInputTextFlags_CharsUppercase | Shadow::ShadowInputTextFlags_CharsNoBlank);
                        Shadow::HelpMarker("Combines CharsUppercase and CharsNoBlank.");

                        static float f_input = 3.14f;
                        Shadow::InputFloat("Float Input", &f_input);
                        Shadow::HelpMarker("Standard float input.");

                        static float f_emptyref = 3.14f;
                        Shadow::InputFloat("Float EmptyRef", &f_emptyref, 0.1f, 1.0f, "{:.2f}", Shadow::ShadowInputTextFlags_ParseEmptyRefVal | Shadow::ShadowInputTextFlags_DisplayEmptyRefVal);
                        Shadow::HelpMarker("Handles empty value parsing and display.");
                    }
                    Shadow::TreePop();

                    if (Shadow::TreeNode("Color Pickers")) {
                        static float cp_standard_r = 1.f, cp_standard_g = 0.f, cp_standard_b = 0.f, cp_standard_a = 1.f;
                        static float cp_notext_r = 1.f, cp_notext_g = 0.f, cp_notext_b = 0.f, cp_notext_a = 1.f;
                        static float cp_noright_r = 1.f, cp_noright_g = 0.f, cp_noright_b = 0.f, cp_noright_a = 1.f;
                        static float cp_combo_r = 1.f, cp_combo_g = 0.f, cp_combo_b = 0.f, cp_combo_a = 1.f;

                        Shadow::ColorPicker("Standard Picker", &cp_standard_r, &cp_standard_g, &cp_standard_b, &cp_standard_a);
                        Shadow::HelpMarker("Standard RGBA Picker (ShadowColorPickerFlags_None).");

                        Shadow::ColorPicker("Picker NoText", &cp_notext_r, &cp_notext_g, &cp_notext_b, &cp_notext_a, Shadow::ShadowColorPickerFlags_NoText);
                        Shadow::HelpMarker("Picker without left label (ShadowColorPickerFlags_NoText).");

                        Shadow::ColorPicker("Picker NoRightAlign", &cp_noright_r, &cp_noright_g, &cp_noright_b, &cp_noright_a, Shadow::ShadowColorPickerFlags_NoRightAlign);
                        Shadow::HelpMarker("Picker packed tightly (ShadowColorPickerFlags_NoRightAlign).");

                        // ColorPicker Flags combined demos
                        Shadow::ColorPicker("Picker NoText+NoRightAlign", &cp_combo_r, &cp_combo_g, &cp_combo_b, &cp_combo_a, Shadow::ShadowColorPickerFlags_NoText | Shadow::ShadowColorPickerFlags_NoRightAlign);
                        Shadow::HelpMarker("Combines NoText and NoRightAlign.");
                    }
                    Shadow::TreePop();

                    if (Shadow::TreeNode("Hotkeys")) {
                        static int hk_simple = Shadow::ShadowKey_None;

                        static int hk_advanced = Shadow::ShadowKey_A; // 'A'
                        static bool hk_advanced_active = false;
                        static Shadow::HotkeyMode hk_advanced_mode = Shadow::HotkeyMode::ToggleOn;

                        static int hk_notext = Shadow::ShadowKey_A; // 'A'
                        static bool hk_notext_active = false;
                        static Shadow::HotkeyMode hk_notext_mode = Shadow::HotkeyMode::ToggleOn;

                        static int hk_noright = Shadow::ShadowKey_A; // 'A'
                        static bool hk_noright_active = false;
                        static Shadow::HotkeyMode hk_noright_mode = Shadow::HotkeyMode::ToggleOn;

                        static int hk_nostate = Shadow::ShadowKey_A; // 'A'
                        static bool hk_nostate_active = false;
                        static Shadow::HotkeyMode hk_nostate_mode = Shadow::HotkeyMode::ToggleOn;

                        static int hk_notext_noright = Shadow::ShadowKey_A; // 'A'
                        static bool hk_notext_noright_active = false;
                        static Shadow::HotkeyMode hk_notext_noright_mode = Shadow::HotkeyMode::ToggleOn;

                        static int hk_notext_nostate = Shadow::ShadowKey_A; // 'A'
                        static bool hk_notext_nostate_active = false;
                        static Shadow::HotkeyMode hk_notext_nostate_mode = Shadow::HotkeyMode::ToggleOn;

                        static int hk_noright_nostate = Shadow::ShadowKey_A; // 'A'
                        static bool hk_noright_nostate_active = false;
                        static Shadow::HotkeyMode hk_noright_nostate_mode = Shadow::HotkeyMode::ToggleOn;

                        static int hk_all = Shadow::ShadowKey_A; // 'A'
                        static bool hk_all_active = false;
                        static Shadow::HotkeyMode hk_all_mode = Shadow::HotkeyMode::ToggleOn;

                        Shadow::HotKey("Simple Hotkey", &hk_simple);
                        Shadow::HelpMarker("Registers simple hotkey taking int* only.");

                        Shadow::HotKey("Advanced Hotkey", &hk_advanced, &hk_advanced_active, &hk_advanced_mode);
                        Shadow::HelpMarker("Hotkey with mode selection. Right-click to configure mode.");

                        Shadow::HotKey("Hotkey NoText", &hk_notext, &hk_notext_active, &hk_notext_mode, Shadow::ShadowHotkeyFlags_NoText);
                        Shadow::HelpMarker("Hotkey without label (ShadowHotkeyFlags_NoText).");

                        Shadow::HotKey("Hotkey NoRightAlign", &hk_noright, &hk_noright_active, &hk_noright_mode, Shadow::ShadowHotkeyFlags_NoRightAlign);
                        Shadow::HelpMarker("Hotkey tightly packed (ShadowHotkeyFlags_NoRightAlign).");

                        Shadow::HotKey("Hotkey NoStateDisplay", &hk_nostate, &hk_nostate_active, &hk_nostate_mode, Shadow::ShadowHotkeyFlags_NoStateDisplay);
                        Shadow::HelpMarker("Hotkey without status indicator dot (ShadowHotkeyFlags_NoStateDisplay).");

                        // Hotkeys Flags combined demos
                        Shadow::HotKey("HK NoText+NoRightAlign", &hk_notext_noright, &hk_notext_noright_active, &hk_notext_noright_mode, Shadow::ShadowHotkeyFlags_NoText | Shadow::ShadowHotkeyFlags_NoRightAlign);
                        Shadow::HelpMarker("Combines NoText and NoRightAlign.");

                        Shadow::HotKey("HK NoText+NoStateDisp", &hk_notext_nostate, &hk_notext_nostate_active, &hk_notext_nostate_mode, Shadow::ShadowHotkeyFlags_NoText | Shadow::ShadowHotkeyFlags_NoStateDisplay);
                        Shadow::HelpMarker("Combines NoText and NoStateDisplay.");

                        Shadow::HotKey("HK NoRightAlign+NoStateDisp", &hk_noright_nostate, &hk_noright_nostate_active, &hk_noright_nostate_mode, Shadow::ShadowHotkeyFlags_NoRightAlign | Shadow::ShadowHotkeyFlags_NoStateDisplay);
                        Shadow::HelpMarker("Combines NoRightAlign and NoStateDisplay.");

                        Shadow::HotKey("HK All Flags Combo", &hk_all, &hk_all_active, &hk_all_mode, Shadow::ShadowHotkeyFlags_NoText | Shadow::ShadowHotkeyFlags_NoRightAlign | Shadow::ShadowHotkeyFlags_NoStateDisplay);
                        Shadow::HelpMarker("Combines NoText, NoRightAlign, and NoStateDisplay.");
                    }
                    Shadow::TreePop();

                    if (Shadow::TreeNode("Cursor & Scroll APIs")) {
                        // --- 1. Cursor Position Queries ---
                        if (Shadow::TreeNode("Cursor Queries")) {
                            Vec2 cur_pos = Shadow::GetCursorPos();
                            float cur_x = Shadow::GetCursorPosX();
                            float cur_y = Shadow::GetCursorPosY();
                            Vec2 screen_pos = Shadow::GetCursorScreenPos();
                            Vec2 start_pos = Shadow::GetCursorStartPos();

                            Shadow::Text(std::format("GetCursorPos(): ({:.1f}, {:.1f})", cur_pos.x, cur_pos.y));
                            Shadow::Text(std::format("GetCursorPosX(): {:.1f} | GetCursorPosY(): {:.1f}", cur_x, cur_y));
                            Shadow::Text(std::format("GetCursorScreenPos(): ({:.1f}, {:.1f})", screen_pos.x, screen_pos.y));
                            Shadow::Text(std::format("GetCursorStartPos(): ({:.1f}, {:.1f})", start_pos.x, start_pos.y));

                            Shadow::HelpMarker("GetCursorPos/X/Y get coordinates relative to content origin.\nGetCursorScreenPos gets absolute screen coordinates.\nGetCursorStartPos gets content top-left screen position.");
                        }
                        Shadow::TreePop();

                        // --- 2. Cursor Position Modifiers ---
                        if (Shadow::TreeNode("Cursor Modifiers")) {
                            Shadow::Text("1. SetCursorPosX demo (Aligning item horizontally):");
                            Shadow::SetCursorPosX(120.f);
                            Shadow::Button("Button at Relative X = 120##PosXBtn");

                            Shadow::Text("2. SetCursorPosY demo (Adding custom vertical gap):");
                            float current_y = Shadow::GetCursorPosY();
                            Shadow::SetCursorPosY(current_y + 15.f);
                            Shadow::Button("Button with +15px Y Offset##PosYBtn");

                            Shadow::Text("3. SetCursorPos demo (Placing custom widget at relative X/Y):");
                            Vec2 base_pos = Shadow::GetCursorPos();
                            Shadow::SetCursorPos({ base_pos.x + 40.f, base_pos.y + 5.f });
                            Shadow::Button("Custom Pos Button (X+40, Y+5)##PosBtn");

                            Shadow::Text("4. SetCursorScreenPos demo (Screen space positioning):");
                            Vec2 screen_p = Shadow::GetCursorScreenPos();
                            Shadow::SetCursorScreenPos({ screen_p.x + 20.f, screen_p.y + 5.f });
                            Shadow::Button("Screen Shifted Button##ScreenPosBtn");

                            Shadow::HelpMarker("SetCursorPos/X/Y manually reposition the drawing cursor relative to content.\nSetCursorScreenPos directly sets absolute screen cursor coordinates.");
                        }
                        Shadow::TreePop();

                        // --- 3. Scroll Queries ---
                        if (Shadow::TreeNode("Scroll Queries")) {
                            float scroll_x = Shadow::GetScrollX();
                            float scroll_y = Shadow::GetScrollY();
                            float scroll_max_x = Shadow::GetScrollMaxX();
                            float scroll_max_y = Shadow::GetScrollMaxY();

                            Shadow::Text(std::format("Scroll Y: {:.1f} / {:.1f} (Max)", scroll_y, scroll_max_y));
                            Shadow::Text(std::format("Scroll X: {:.1f} / {:.1f} (Max)", scroll_x, scroll_max_x));

                            Shadow::HelpMarker("GetScrollX/Y return current horizontal and vertical pixel scroll offsets.\nGetScrollMaxX/Y return maximum allowed scroll range.");
                        }
                        Shadow::TreePop();
                    }
                    Shadow::TreePop();

                    if (Shadow::TreeNode("Text Measurement & Rect Visibility")) {
                        Shadow::Vec2 text_size = Shadow::MeasureTextSize("Measure Me");
                        float char_w = Shadow::MeasureCharWidth(L'A');
                        float text_h = Shadow::MeasureTextHeight("Measure Height");
                        Shadow::Text(std::format("MeasureTextSize: {:.1f} x {:.1f}", text_size.x, text_size.y));
                        Shadow::Text(std::format("MeasureCharWidth('A'): {:.1f}", char_w));
                        Shadow::Text(std::format("MeasureTextHeight: {:.1f}", text_h));

                        Shadow::Vec2 test_pos = Shadow::g_Ctx.Cursor;
                        Shadow::Vec2 test_size = { 100.f, 50.f };
                        bool visible = Shadow::IsRectVisible(test_pos, test_size);
                        bool fully_visible = Shadow::IsRectFullyVisible(test_pos, test_size);
                        Shadow::Text(std::format("IsRectVisible: {} | IsRectFullyVisible: {}", visible ? "TRUE" : "FALSE", fully_visible ? "TRUE" : "FALSE"));

                        Shadow::Vec2 clipped_pos = test_pos;
                        Shadow::Vec2 clipped_size = test_size;
                        Shadow::ClipRect(clipped_pos, clipped_size);
                        Shadow::Text(std::format("ClipRect result: pos({:.1f},{:.1f}) size({:.1f},{:.1f})", clipped_pos.x, clipped_pos.y, clipped_size.x, clipped_size.y));
                    }
                    Shadow::TreePop();

                    if (Shadow::TreeNode("Layout, Spacing & Stack Modifiers")) {
                        Shadow::Text("Item 1");
                        Shadow::SameLine();
                        Shadow::Text("Item 2 (Same Line)");
                        Shadow::HelpMarker("Uses SameLine() without args to pack horizontally.");

                        Shadow::Text("Item 3");
                        Shadow::SameLine(150.f);
                        Shadow::Text("Item 4 (SameLine offset)");
                        Shadow::HelpMarker("Uses SameLine(150.f) to force alignment to 150px.");

                        Shadow::Text("Item 5");
                        Shadow::SameLine(0.f, 40.f);
                        Shadow::Text("Item 6 (SameLine space)");
                        Shadow::HelpMarker("Uses SameLine(0.f, 40.f) to force 40px spacing.");

                        Shadow::Separator();
                        Shadow::HelpMarker("Separator() line above.");

                        // NewLine 完整功能演示
                        Shadow::Text("NewLine()");

                        // 1. 物理空行（模拟按 Enter 键留出完整单行文本高度）
                        Shadow::Text("Line 1: Normal paragraph line.");
                        Shadow::NewLine();
                        Shadow::Text("Line 2: Appears after a full empty line created by NewLine().");
                        Shadow::HelpMarker("NewLine() allocates a full font line height, simulating pressing Enter.");

                        // 2. 对比 Spacing() 与 NewLine() 的留白高度差异
                        Shadow::Text("Compare: Text before Spacing()");
                        Shadow::Spacing();
                        Shadow::Text("Compare: Text after Spacing() (Small gap)");
                        Shadow::NewLine();
                        Shadow::Text("Compare: Text after NewLine() (Full text row gap)");
                        Shadow::HelpMarker("Spacing() only adds ItemSpacing.y gap, whereas NewLine() adds full line height.");

                        // 3. 显式打断 SameLine() 状态
                        Shadow::Button("Btn A##SameBreak");
                        Shadow::SameLine();
                        Shadow::Button("Btn B##SameBreak");
                        Shadow::SameLine();
                        Shadow::NewLine(); // 强行中断横向流并换行
                        Shadow::Button("Btn C (Broken to Next Line)##SameBreak");
                        Shadow::HelpMarker("Calling NewLine() explicitly breaks and commits pending SameLine() horizontal chaining.");

                        // 4. 动态循环网格排版末尾安全收尾
                        Shadow::Text("Loop with conditional SameLine() and NewLine() cleanup:");
                        for (int i = 0; i < 3; ++i) {
                            Shadow::Button(std::format("Grid Item {}##GridDemo", i + 1));
                            if (i < 2) {
                                Shadow::SameLine();
                            }
                        }
                        Shadow::NewLine(); // 收尾换行，防止后续控件被挤入网格末尾
                        Shadow::Text("Text safely placed below the 3-button row.");

                        Shadow::Separator();

                        // Indent & Unindent 完整功能演示
                        Shadow::Text("Indent & Unindent");

                        // 1. 默认参数缩进与恢复
                        Shadow::Text("Unindented text");
                        Shadow::Indent();
                        Shadow::Text("Indented text (Default Style IndentSpacing)");
                        Shadow::Button("Indented Button##DefIndent");
                        Shadow::Unindent();
                        Shadow::Text("Unindented text restored");

                        // 2. 自定义绝对像素宽度缩进与恢复
                        Shadow::Indent(40.0f);
                        Shadow::Text("Indented text (+40px custom width)");
                        Shadow::Button("Indented Button (+40px)##CustomIndent");
                        Shadow::Unindent(40.0f);
                        Shadow::Text("Restored after -40px unindent");

                        // 3. 多层嵌套缩进与逐级回退
                        Shadow::Indent();
                        Shadow::Text("Level 1 Indent");
                        Shadow::Indent();
                        Shadow::Text("Level 2 Indent (Nested)");
                        Shadow::Indent(50.0f);
                        Shadow::Text("Level 3 Indent (+50px Custom Nested)");
                        Shadow::Unindent(50.0f);
                        Shadow::Text("Back to Level 2");
                        Shadow::Unindent();
                        Shadow::Text("Back to Level 1");
                        Shadow::Unindent();
                        Shadow::Text("Back to Root Level");

                        Shadow::Separator();

                        Shadow::Text("Below is a 50x30 Dummy");
                        Shadow::Dummy({ 50.f, 30.f });
                        Shadow::Text("After Dummy");
                        Shadow::HelpMarker("Dummy inserts empty space manually.");

                        Shadow::Spacing();
                        Shadow::HelpMarker("Spacing() adds vertical padding between items.");

                        Shadow::PushTextWrapPos(150.f);
                        Shadow::Text("This text is forcibly wrapped at 150 pixels due to PushTextWrapPos.");
                        Shadow::PopTextWrapPos();
                        Shadow::HelpMarker("PushTextWrapPos / PopTextWrapPos Demonstration.");

                        Shadow::Vec2 cur = Shadow::g_Ctx.Cursor;
                        Shadow::PushClipRect(cur, { cur.x + 100.f, cur.y + Shadow::g_Ctx.ItemHeight });
                        Shadow::Text("This long text will be physically clipped at 100px width.");
                        Shadow::PopClipRect();
                        Shadow::HelpMarker("PushClipRect / PopClipRect Demonstration.");

                        Shadow::PushFont(Shadow::g_Ctx.DefaultFont, 1.5f);
                        Shadow::Text("Text with Font scale 1.5x");
                        Shadow::PopFont();
                        Shadow::HelpMarker("PushFont / PopFont Demonstration.");

                        Shadow::PushFont(Shadow::g_Ctx.DefaultFont, 3.f);
                        Shadow::Text("Text with Font scale 3.x");
                        Shadow::PopFont();
                        Shadow::HelpMarker("PushFont / PopFont Demonstration.");
                    }
                    Shadow::TreePop();

                    if (Shadow::TreeNode("Input Allowed Keys & Mouse")) {
#if defined(SHADOW_HAS_PLATFORM_WIN32)
                        static bool allow_w = false;
                        static bool allow_a = false;
                        static bool allow_mouse = false;
                        Shadow::Checkbox("Allow 'W' Key", &allow_w);
                        Shadow::Checkbox("Allow 'A' Key", &allow_a);
                        Shadow::Checkbox("Allow Mouse Move", &allow_mouse);

                        std::vector<int> keys;
                        if (allow_w) keys.push_back('W');
                        if (allow_a) keys.push_back('A');
                        Shadow::SetAllowedKeys(keys);

                        std::vector<UINT> msgs;
                        if (allow_mouse) msgs.push_back(WM_MOUSEMOVE);
                        Shadow::SetAllowedMouseMsgs(msgs);

                        Shadow::Text(std::format("IsKeyAllowed('W'): {}", Shadow::IsKeyAllowed('W') ? "TRUE" : "FALSE"));
                        Shadow::Text(std::format("IsMouseMsgAllowed(WM_MOUSEMOVE): {}", Shadow::IsMouseMsgAllowed(WM_MOUSEMOVE) ? "TRUE" : "FALSE"));
#else
                        Shadow::TextDisabled("Win32 platform backend (Platform_Win32.h) is not included.");
#endif
                    }
                    Shadow::TreePop();

                    if (Shadow::TreeNode("Style Colors & Style Vars Stack")) {
                        // --- 1. PushStyleColor / PopStyleColor 基本演示 ---
                        if (Shadow::TreeNode("Style Colors (Basic & Nested)")) {
                            Shadow::Text("Default colored text");

                            // 单层 PushStyleColor
                            Shadow::PushStyleColor(Shadow::GuiCol_Text, { 1.0f, 0.2f, 0.2f, 1.0f });
                            Shadow::Text("Red text via PushStyleColor(GuiCol_Text)");

                            Shadow::PushStyleColor(Shadow::GuiCol_Button, { 0.8f, 0.4f, 0.0f, 1.0f });
                            Shadow::PushStyleColor(Shadow::GuiCol_ButtonHovered, { 1.0f, 0.6f, 0.1f, 1.0f });
                            Shadow::Button("Orange Button");
                            Shadow::PopStyleColor(2); // 批量弹出 2 个颜色
                            Shadow::PopStyleColor();  // 弹出文字颜色

                            Shadow::Text("Restored text color after PopStyleColor()");

                            // 嵌套 PushStyleColor
                            Shadow::PushStyleColor(Shadow::GuiCol_Text, { 0.2f, 0.8f, 1.0f, 1.0f });
                            Shadow::Text("Outer Blue Text");
                            {
                                Shadow::PushStyleColor(Shadow::GuiCol_Text, { 0.2f, 1.0f, 0.4f, 1.0f });
                                Shadow::Text("  -> Inner Green Text (Nested)");
                                Shadow::PopStyleColor();
                            }
                            Shadow::Text("Back to Outer Blue Text");
                            Shadow::PopStyleColor();

                            Shadow::HelpMarker("PushStyleColor pushes a temporary color state onto stack.\nPopStyleColor() restores previous color. Supports nesting and batch pop.");
                        }
                        Shadow::TreePop();

                        // --- 2. PushStyleVar / PopStyleVar (Float & Vec2 & Nested) ---
                        if (Shadow::TreeNode("Style Vars (Float, Vec2 & Nested)")) {
                            Shadow::Text("1. Vec2 StyleVar demo (FramePadding & ItemSpacing):");

                            // 修改 FramePadding (Vec2)
                            Shadow::PushStyleVar(Shadow::GuiStyleVar_FramePadding, { 16.f, 8.f });
                            Shadow::Button("Large FramePadding Button");
                            Shadow::PopStyleVar();

                            // 嵌套修改 ItemSpacing (Vec2) 与 FramePadding (Vec2)
                            Shadow::PushStyleVar(Shadow::GuiStyleVar_ItemSpacing, { 25.f, 20.f });
                            Shadow::PushStyleVar(Shadow::GuiStyleVar_FramePadding, { 12.f, 6.f });
                            Shadow::Button("Spaced Btn 1");
                            Shadow::SameLine();
                            Shadow::Button("Spaced Btn 2");
                            Shadow::PopStyleVar(2); // 批量恢复 2 个变量

                            Shadow::Text("2. Float StyleVar demo (ScrollbarSize & TabExtraWidth):");
                            Shadow::PushStyleVar(Shadow::GuiStyleVar_ScrollbarSize, 20.f);
                            Shadow::PushStyleVar(Shadow::GuiStyleVar_TabExtraWidth, 40.f);
                            Shadow::Text("Modified ScrollbarSize (20px) and TabExtraWidth (40px)");
                            Shadow::PopStyleVar(2);

                            Shadow::Text("3. More StyleVar demos:");
                            Shadow::PushStyleVar(Shadow::GuiStyleVar_WindowPadding, { 20.f, 20.f });
                            Shadow::Text("WindowPadding set to 20,20");
                            Shadow::PopStyleVar();

                            Shadow::PushStyleVar(Shadow::GuiStyleVar_ScrollbarMargin, 10.f);
                            Shadow::Text("ScrollbarMargin set to 10");
                            Shadow::PopStyleVar();

                            Shadow::PushStyleVar(Shadow::GuiStyleVar_ResizeGripSize, 20.f);
                            Shadow::Text("ResizeGripSize set to 20");
                            Shadow::PopStyleVar();

                            Shadow::PushStyleVar(Shadow::GuiStyleVar_ControlOffsetMin, 150.f);
                            Shadow::Text("ControlOffsetMin set to 150");
                            Shadow::PopStyleVar();

                            Shadow::PushStyleVar(Shadow::GuiStyleVar_ControlOffsetRatio, 0.6f);
                            Shadow::Text("ControlOffsetRatio set to 0.6");
                            Shadow::PopStyleVar();

                            Shadow::PushStyleVar(Shadow::GuiStyleVar_CPPadding, 12.f);
                            Shadow::Text("CPPadding set to 12");
                            Shadow::PopStyleVar();

                            Shadow::PushStyleVar(Shadow::GuiStyleVar_CPSVSize, 300.f);
                            Shadow::Text("CPSVSize set to 300");
                            Shadow::PopStyleVar();

                            Shadow::PushStyleVar(Shadow::GuiStyleVar_CPHueWidth, 30.f);
                            Shadow::Text("CPHueWidth set to 30");
                            Shadow::PopStyleVar();

                            Shadow::PushStyleVar(Shadow::GuiStyleVar_CPAlphaWidth, 30.f);
                            Shadow::Text("CPAlphaWidth set to 30");
                            Shadow::PopStyleVar();

                            Shadow::PushStyleVar(Shadow::GuiStyleVar_CPSpacing, 12.f);
                            Shadow::Text("CPSpacing set to 12");
                            Shadow::PopStyleVar();

                            Shadow::PushStyleVar(Shadow::GuiStyleVar_WindowMinSize, { 300.f, 200.f });
                            Shadow::Text("WindowMinSize set to 300,200");
                            Shadow::PopStyleVar();

                            Shadow::PushStyleVar(Shadow::GuiStyleVar_FontScaleDpi, 1.5f);
                            Shadow::Text("FontScaleDpi set to 1.5");
                            Shadow::PopStyleVar();

                            Shadow::HelpMarker("PushStyleVar supports both float (e.g. ScrollbarSize) and Vec2 (e.g. FramePadding, ItemSpacing).\nPopStyleVar() restores previous style metric unconditionally.");
                        }
                        Shadow::TreePop();
                    }
                    Shadow::TreePop();

                    if (Shadow::TreeNode("Gamma Correction (PushGamma / PopGamma)")) {
                        // 1. 控制整个 Demo 窗口的全局伽马值
                        Shadow::Text("1. Global Demo Window Gamma (Controls Entire Window):");
                        Shadow::Slider("Global Window Gamma##WholeDemo", &demo_global_gamma, GLOBAL_GAMMA_MIN, GLOBAL_GAMMA_MAX, GLOBAL_GAMMA_STEP);
                        Shadow::HelpMarker("Controls the gamma for the entire Shadow_Demo window.\nApplied via PushGamma before Begin() and PopGamma after End().");

                        Shadow::Spacing();
                        Shadow::Separator();

                        // 2. 局部对比演示
                        Shadow::Text("2. Local PushGamma / PopGamma vs Current Window Gamma:");
                        static float demo_gamma = GAMMA_DEMO_DEFAULT;
                        Shadow::Slider("Local Gamma Value##Demo", &demo_gamma, GAMMA_DEMO_MIN, GAMMA_DEMO_MAX, GAMMA_DEMO_STEP);
                        Shadow::HelpMarker("PushGamma(gamma) applies dynamic gamma correction.\nUCanvas backends (Dumper7 / Native) compute on CPU.\nDirectX backends (DX9 / DX11 / DX12) compute in Pixel Shader.");

                        Shadow::Text("Inherited Window Gamma:");
                        Shadow::Button("Window Gamma Button##Norm");
                        Shadow::SameLine();
                        ShadowDrawList* dl = Shadow::GetWindowDrawList();
                        Vec2 p1 = Shadow::GetCursorScreenPos();
                        dl->AddRectFilled(p1, { GAMMA_DEMO_PREVIEW_WIDTH, GAMMA_DEMO_PREVIEW_HEIGHT }, Shadow::GetColor({ 0.2f, 0.6f, 0.9f, 1.0f }), 6.0f);
                        Shadow::Dummy({ GAMMA_DEMO_PREVIEW_WIDTH, GAMMA_DEMO_PREVIEW_HEIGHT });

                        Shadow::Spacing();

                        Shadow::Text(std::format("Locally Overridden PushGamma({:.2f}):", demo_gamma));
                        Shadow::PushGamma(demo_gamma);
                        Shadow::Button(std::format("Local Gamma Button ({:.2f})##GammaBtn", demo_gamma));
                        Shadow::SameLine();
                        Vec2 p2 = Shadow::GetCursorScreenPos();
                        dl->AddRectFilled(p2, { GAMMA_DEMO_PREVIEW_WIDTH, GAMMA_DEMO_PREVIEW_HEIGHT }, Shadow::GetColor({ 0.2f, 0.6f, 0.9f, 1.0f }), 6.0f);
                        Shadow::Dummy({ GAMMA_DEMO_PREVIEW_WIDTH, GAMMA_DEMO_PREVIEW_HEIGHT });
                        Shadow::PopGamma();

                        Shadow::Spacing();
                        Shadow::Separator();

                        // 3. 嵌套多层栈演示
                        Shadow::Text("3. Nested Gamma Stack (Multi-layer):");
                        Shadow::PushGamma(1.5f);
                        Shadow::Text("Outer Scope: PushGamma(1.5f)");
                        {
                            Shadow::PushGamma(demo_gamma);
                            Shadow::Text(std::format("  -> Inner Scope: PushGamma({:.2f})", demo_gamma));
                            Shadow::Button("Inner Button##NestedG");
                            Shadow::PopGamma();
                        }
                        Shadow::Text("Restored Outer Scope: (1.5f)");
                        Shadow::PopGamma();

                        Shadow::Text(std::format("Restored to Window Level: ({:.2f})", demo_global_gamma));
                    }
                    Shadow::TreePop();

                    if (Shadow::TreeNode("Disabled Status")) {
                        static bool disable_all = true;
                        Shadow::Checkbox("Disable the following group", &disable_all);

                        Shadow::BeginDisabled(disable_all);
                        Shadow::Button("Disabled Button");
                        static float dummy_f = 0.5f;
                        Shadow::Slider("Disabled Slider", &dummy_f, 0.f, 1.f);
                        Shadow::EndDisabled();

                        Shadow::HelpMarker("Widgets bounded by BeginDisabled(bool) / EndDisabled().");
                    }
                    Shadow::TreePop();

                    if (Shadow::TreeNode("TreeNodes & Flags")) {
                        if (Shadow::TreeNode("Default Open Node", Shadow::ShadowTreeNodeFlags_DefaultOpen)) {
                            Shadow::Text("This is open by default.");
                        }
                        Shadow::TreePop(); // Unconditional Pop

                        if (Shadow::TreeNode("Framed Node", Shadow::ShadowTreeNodeFlags_Framed)) {
                            Shadow::Text("This node has a background frame.");
                        }
                        Shadow::TreePop();

                        if (Shadow::TreeNode("FitText Framed Node", Shadow::ShadowTreeNodeFlags_Framed | Shadow::ShadowTreeNodeFlags_FitText)) {
                            Shadow::Text("The frame stops at the text end, ignoring right margin.");
                        }
                        Shadow::TreePop();

                        if (Shadow::TreeNode("No Indent Node", Shadow::ShadowTreeNodeFlags_NoIndent)) {
                            Shadow::Text("Children inside this node are not indented horizontally.");
                        }
                        Shadow::TreePop();

                        // TreeNode Flags combined demos
                        if (Shadow::TreeNode("All Flags Combo Node", Shadow::ShadowTreeNodeFlags_Framed | Shadow::ShadowTreeNodeFlags_DefaultOpen | Shadow::ShadowTreeNodeFlags_FitText | Shadow::ShadowTreeNodeFlags_NoIndent)) {
                            Shadow::Text("This node combines Framed, DefaultOpen, FitText, and NoIndent.");
                        }
                        Shadow::TreePop();
                    }
                    Shadow::TreePop();

                    if (Shadow::TreeNode("Hovered Flags Demo")) {
                        Shadow::Button("Hover Me (Normal)");
                        if (Shadow::IsItemHovered(Shadow::ShadowHoveredFlags_None)) {
                            Shadow::BeginTooltip(); Shadow::Text("Normal Hover"); Shadow::EndTooltip();
                        }

                        Shadow::Button("Hover Me (Delay Short)");
                        if (Shadow::IsItemHovered(Shadow::ShadowHoveredFlags_DelayShort)) {
                            Shadow::BeginTooltip(); Shadow::Text("Short Delay Hover Tooltip"); Shadow::EndTooltip();
                        }

                        Shadow::Button("Hover Me (Delay Normal)");
                        if (Shadow::IsItemHovered(Shadow::ShadowHoveredFlags_DelayNormal)) {
                            Shadow::BeginTooltip(); Shadow::Text("Normal Delay Hover Tooltip"); Shadow::EndTooltip();
                        }

                        Shadow::Button("Hover Me (Stationary)");
                        if (Shadow::IsItemHovered(Shadow::ShadowHoveredFlags_Stationary)) {
                            Shadow::BeginTooltip(); Shadow::Text("Stationary Hover Tooltip"); Shadow::EndTooltip();
                        }

                        // Hover Flags combined demos
                        Shadow::Button("Hover Me (DelayNormal + Stationary)");
                        if (Shadow::IsItemHovered(Shadow::ShadowHoveredFlags_DelayNormal | Shadow::ShadowHoveredFlags_Stationary)) {
                            Shadow::BeginTooltip(); Shadow::Text("DelayNormal + Stationary Hover Tooltip"); Shadow::EndTooltip();
                        }

                        Shadow::BeginDisabled(true);
                        Shadow::Button("Hover Disabled (DelayShort + Allow)");
                        if (Shadow::IsItemHovered(Shadow::ShadowHoveredFlags_DelayShort | Shadow::ShadowHoveredFlags_AllowWhenDisabled)) {
                            Shadow::BeginTooltip(); Shadow::Text("DelayShort + AllowWhenDisabled Hover Tooltip"); Shadow::EndTooltip();
                        }
                        Shadow::EndDisabled();

                        Shadow::Button("Hover Me (AllowWhenBlockedByPopup)");
                        if (Shadow::IsItemHovered(Shadow::ShadowHoveredFlags_AllowWhenBlockedByPopup)) {
                            Shadow::BeginTooltip(); Shadow::Text("AllowWhenBlockedByPopup Hover Tooltip"); Shadow::EndTooltip();
                        }

                        Shadow::Button("Hover Me (AllowWhenBlockedByActiveItem)");
                        if (Shadow::IsItemHovered(Shadow::ShadowHoveredFlags_AllowWhenBlockedByActiveItem)) {
                            Shadow::BeginTooltip(); Shadow::Text("AllowWhenBlockedByActiveItem Hover Tooltip"); Shadow::EndTooltip();
                        }

                        Shadow::Button("Hover Me (DelayNormal + NoSharedDelay)");
                        if (Shadow::IsItemHovered(Shadow::ShadowHoveredFlags_DelayNormal | Shadow::ShadowHoveredFlags_NoSharedDelay)) {
                            Shadow::BeginTooltip(); Shadow::Text("DelayNormal + NoSharedDelay Hover Tooltip"); Shadow::EndTooltip();
                        }
                    }
                    Shadow::TreePop();

                    // Item Status & Query API Demonstrations
                    if (Shadow::TreeNode("Item Status & Query APIs")) {

                        // --- 1. IsItemActive, IsItemActivated, IsItemDeactivated ---
                        if (Shadow::TreeNode("Active / Activated / Deactivated")) {
                            static float slider_val = 0.5f;
                            static int activated_count = 0;
                            static int deactivated_count = 0;

                            static int btn_activated_count = 0;
                            static int btn_deactivated_count = 0;

                            Shadow::Slider("Test Slider##StatusDemo", &slider_val, 0.0f, 1.0f);
                            bool slider_active = Shadow::IsItemActive();
                            if (Shadow::IsItemActivated()) {
                                activated_count++;
                            }
                            if (Shadow::IsItemDeactivated()) {
                                deactivated_count++;
                            }

                            Shadow::Text(std::format("Slider IsActive: {} | Activated Count: {} | Deactivated Count: {}",
                                slider_active ? "TRUE" : "FALSE", activated_count, deactivated_count));

                            Shadow::Button("Hold/Click Button##StatusBtn");
                            bool btn_active = Shadow::IsItemActive();
                            if (Shadow::IsItemActivated()) {
                                btn_activated_count++;
                            }
                            if (Shadow::IsItemDeactivated()) {
                                btn_deactivated_count++;
                            }

                            Shadow::Text(std::format("Button IsActive: {} | Activated Count: {} | Deactivated Count: {}",
                                btn_active ? "TRUE" : "FALSE",
                                btn_activated_count,
                                btn_deactivated_count));

                            Shadow::HelpMarker("IsItemActive() returns true while dragging/holding.\nIsItemActivated() returns true on the exact frame it becomes active.\nIsItemDeactivated() returns true on the frame it is released.");
                        }
                        Shadow::TreePop();

                        // --- 2. IsItemClicked with Left, Right, Middle buttons ---
                        if (Shadow::TreeNode("IsItemClicked (Left / Right / Middle)")) {
                            Shadow::Button("Click Me (Left / Right / Middle)##MultiClickBtn", { 250.f, 0.f });

                            if (Shadow::IsItemClicked(Shadow::ShadowMouseButton_Left)) {
                                g_DemoState.last_click_btn = "Left Mouse Button";
                            }
                            else if (Shadow::IsItemClicked(Shadow::ShadowMouseButton_Right)) {
                                g_DemoState.last_click_btn = "Right Mouse Button";
                            }
                            else if (Shadow::IsItemClicked(Shadow::ShadowMouseButton_Middle)) {
                                g_DemoState.last_click_btn = "Middle Mouse Button";
                            }

                            Shadow::Text(std::format("Last Clicked With: {}", g_DemoState.last_click_btn));
                            Shadow::HelpMarker("Shadow::IsItemClicked supports querying ShadowMouseButton_Left (0), Right (1), and Middle (2).");
                        }
                        Shadow::TreePop();

                        // --- 3. IsItemVisible ---
                        if (Shadow::TreeNode("IsItemVisible")) {
                            static bool is_vis = false;
                            Shadow::Text(std::format("Above Button Visible in viewport: {}", is_vis ? "TRUE" : "FALSE"));
                            Shadow::HelpMarker("IsItemVisible() returns false if the item was completely clipped outside the window/clipping area.");

                            Shadow::Button("Visible Check Button##VisBtn", { 500.f, 500.f });
                            is_vis = Shadow::IsItemVisible();
                        }
                        Shadow::TreePop();

                        // --- 4. GetItemRectMin, GetItemRectMax, GetItemRectSize ---
                        if (Shadow::TreeNode("Item Rect Bounds & Coordinates")) {
                            Shadow::Button("Target Rect Button##BoundsBtn");
                            Shadow::Vec2 rect_min = Shadow::GetItemRectMin();
                            Shadow::Vec2 rect_max = Shadow::GetItemRectMax();
                            Shadow::Vec2 rect_sz = Shadow::GetItemRectSize();

                            Shadow::Text(std::format("RectMin: ({:.1f}, {:.1f})", rect_min.x, rect_min.y));
                            Shadow::Text(std::format("RectMax: ({:.1f}, {:.1f})", rect_max.x, rect_max.y));
                            Shadow::Text(std::format("RectSize: {:.1f} x {:.1f}", rect_sz.x, rect_sz.y));

                            // 可视化：绘制上一项包围盒的绿色外框
                            Shadow::GetWindowDrawList()->AddRect(
                                { rect_min.x - 2.f, rect_min.y - 2.f },
                                { rect_sz.x + 4.f, rect_sz.y + 4.f },
                                Shadow::GetColor({ 0.f, 1.f, 0.f, 0.8f }),
                                1.5f
                            );

                            Shadow::HelpMarker("GetItemRectMin / GetItemRectMax / GetItemRectSize return the absolute screen AABB of the previous item.");
                        }
                        Shadow::TreePop();

                        // --- 5. GetItemID ---
                        if (Shadow::TreeNode("GetItemID")) {
                            Shadow::Button("Sample ID Button##UniqueBtn");
                            size_t item_id = Shadow::GetItemID();

                            Shadow::Text(std::format("Button Global Hash ID: 0x{:016X}", item_id));
                            Shadow::HelpMarker("GetItemID() returns the calculated 64-bit unique hash ID of the previous widget.");
                        }
                        Shadow::TreePop();

                    }
                    Shadow::TreePop();

                    if (Shadow::TreeNode("Window Flags Editor")) {
                        static bool f_NoResize = false, f_NoMove = false, f_NoScrollbar = false, f_NoTitleBar = false, f_NoMouseInputs = false, f_MenuBar = true;

                        if (Shadow::Selectable("MenuBar", &f_MenuBar)) { if (f_MenuBar) win_flags |= Shadow::ShadowWindowFlags_MenuBar; else win_flags &= ~Shadow::ShadowWindowFlags_MenuBar; }
                        if (Shadow::Selectable("NoResize", &f_NoResize)) { if (f_NoResize) win_flags |= Shadow::ShadowWindowFlags_NoResize; else win_flags &= ~Shadow::ShadowWindowFlags_NoResize; }
                        if (Shadow::Selectable("NoMove", &f_NoMove)) { if (f_NoMove) win_flags |= Shadow::ShadowWindowFlags_NoMove; else win_flags &= ~Shadow::ShadowWindowFlags_NoMove; }
                        if (Shadow::Selectable("NoScrollbar", &f_NoScrollbar)) { if (f_NoScrollbar) win_flags |= Shadow::ShadowWindowFlags_NoScrollbar; else win_flags &= ~Shadow::ShadowWindowFlags_NoScrollbar; }
                        if (Shadow::Selectable("NoTitleBar", &f_NoTitleBar)) { if (f_NoTitleBar) win_flags |= Shadow::ShadowWindowFlags_NoTitleBar; else win_flags &= ~Shadow::ShadowWindowFlags_NoTitleBar; }
                        if (Shadow::Selectable("NoMouseInputs", &f_NoMouseInputs)) { if (f_NoMouseInputs) win_flags |= Shadow::ShadowWindowFlags_NoMouseInputs; else win_flags &= ~Shadow::ShadowWindowFlags_NoMouseInputs; }

                        static int align_idx = 0;
                        std::vector<std::string> aligns = { "Left", "Center", "Right" };

                        Shadow::Combo("TextAlign (Applies to Title)", &align_idx, aligns);
                        win_flags &= ~(Shadow::ShadowWindowFlags_TextAlignCenter | Shadow::ShadowWindowFlags_TextAlignRight);
                        if (align_idx == 1) win_flags |= Shadow::ShadowWindowFlags_TextAlignCenter;
                        if (align_idx == 2) win_flags |= Shadow::ShadowWindowFlags_TextAlignRight;
                    }
                    Shadow::TreePop();

                    if (Shadow::TreeNode("TabBar Flags Editor")) {
                        static bool t_Reorderable = true, t_FittingPolicyScroll = true, t_NoScrollbar = false;

                        if (Shadow::Selectable("Reorderable", &t_Reorderable)) { if (t_Reorderable) tab_flags |= Shadow::ShadowTabBarFlags_Reorderable; else tab_flags &= ~Shadow::ShadowTabBarFlags_Reorderable; }
                        if (Shadow::Selectable("FittingPolicyScroll", &t_FittingPolicyScroll)) { if (t_FittingPolicyScroll) tab_flags |= Shadow::ShadowTabBarFlags_FittingPolicyScroll; else tab_flags &= ~Shadow::ShadowTabBarFlags_FittingPolicyScroll; }
                        if (Shadow::Selectable("NoScrollbar", &t_NoScrollbar)) { if (t_NoScrollbar) tab_flags |= Shadow::ShadowTabBarFlags_NoScrollbar; else tab_flags &= ~Shadow::ShadowTabBarFlags_NoScrollbar; }
                    }
                    Shadow::TreePop();

                    if (Shadow::TreeNode("Style Menu Colors Editor")) {
                        const char* bg_names_en[] = { "WindowBg", "TitleBarBg", "FrameBg", "FrameBgHovered", "PopupBg", "Tab", "TabHovered", "TabActive", "SwitchBg", "SwitchBgHovered", "SwitchBgActive", "SwitchBgActiveHovered", "DropdownActive" };
                        int bg_ids[] = { Shadow::GuiCol_WindowBg, Shadow::GuiCol_TitleBarBg, Shadow::GuiCol_FrameBg, Shadow::GuiCol_FrameBgHovered, Shadow::GuiCol_PopupBg, Shadow::GuiCol_Tab, Shadow::GuiCol_TabHovered, Shadow::GuiCol_TabActive, Shadow::GuiCol_SwitchBg, Shadow::GuiCol_SwitchBgHovered, Shadow::GuiCol_SwitchBgActive, Shadow::GuiCol_SwitchBgActiveHovered, Shadow::GuiCol_DropdownActive };

                        const char* text_names_en[] = { "Text", "TextDisabled", "TextHighlight", "ErrorText", "TextShadow", "TextOutline" };
                        int text_ids[] = { Shadow::GuiCol_Text, Shadow::GuiCol_TextDisabled, Shadow::GuiCol_TextHighlight, Shadow::GuiCol_ErrorText, Shadow::GuiCol_TextShadow, Shadow::GuiCol_TextOutline };

                        const char* btn_names_en[] = { "Button", "ButtonHovered", "SliderGrab", "SliderKnob", "CheckMark", "Separator", "ResizeGrip", "ResizeGripHovered", "ResizeGripActive", "ActiveIndicator", "InactiveIndicator", "Border", "PopupBorder", "ControlDisabled", "SwitchKnob" };
                        int btn_ids[] = { Shadow::GuiCol_Button, Shadow::GuiCol_ButtonHovered, Shadow::GuiCol_SliderGrab, Shadow::GuiCol_SliderKnob, Shadow::GuiCol_CheckMark, Shadow::GuiCol_Separator, Shadow::GuiCol_ResizeGrip, Shadow::GuiCol_ResizeGripHovered, Shadow::GuiCol_ResizeGripActive, Shadow::GuiCol_ActiveIndicator, Shadow::GuiCol_InactiveIndicator, Shadow::GuiCol_Border, Shadow::GuiCol_PopupBorder, Shadow::GuiCol_ControlDisabled, Shadow::GuiCol_SwitchKnob };

                        const char* cp_names_en[] = { "ColorPickerDark", "ColorPickerLight", "CheckerboardLight", "CheckerboardDark", "ColorPickerShadow" };
                        int cp_ids[] = { Shadow::GuiCol_ColorPickerDark, Shadow::GuiCol_ColorPickerLight, Shadow::GuiCol_CheckerboardLight, Shadow::GuiCol_CheckerboardDark, Shadow::GuiCol_ColorPickerShadow };

                        if (Shadow::TreeNode("Backgrounds")) {
                            for (size_t i = 0; i < sizeof(bg_ids) / sizeof(bg_ids[0]); ++i) {
                                Shadow::Color& c = Shadow::g_Ctx.Style.Colors[bg_ids[i]];
                                Shadow::ColorPicker(bg_names_en[i], &c.r, &c.g, &c.b, &c.a);
                            }
                        }
                        Shadow::TreePop();

                        if (Shadow::TreeNode("Texts")) {
                            for (size_t i = 0; i < sizeof(text_ids) / sizeof(text_ids[0]); ++i) {
                                Shadow::Color& c = Shadow::g_Ctx.Style.Colors[text_ids[i]];
                                Shadow::ColorPicker(text_names_en[i], &c.r, &c.g, &c.b, &c.a);
                            }
                        }
                        Shadow::TreePop();

                        if (Shadow::TreeNode("Controls & Borders")) {
                            for (size_t i = 0; i < sizeof(btn_ids) / sizeof(btn_ids[0]); ++i) {
                                Shadow::Color& c = Shadow::g_Ctx.Style.Colors[btn_ids[i]];
                                Shadow::ColorPicker(btn_names_en[i], &c.r, &c.g, &c.b, &c.a);
                            }
                        }
                        Shadow::TreePop();

                        if (Shadow::TreeNode("Color Picker Specific")) {
                            for (size_t i = 0; i < sizeof(cp_ids) / sizeof(cp_ids[0]); ++i) {
                                Shadow::Color& c = Shadow::g_Ctx.Style.Colors[cp_ids[i]];
                                Shadow::ColorPicker(cp_names_en[i], &c.r, &c.g, &c.b, &c.a);
                            }
                        }
                        Shadow::TreePop();
                    }
                    Shadow::TreePop();

                    if (Shadow::TreeNode("Style Metrics & Themes")) {
                        static int theme_idx = 1;
                        std::vector<std::string> themes = { "Dark", "Ocean", "Amethyst", "Grey" };
                        if (Shadow::Combo("Theme", &theme_idx, themes)) {
                            switch (theme_idx) {
                            case 0: Shadow::StyleColorsDark(); break;
                            case 1: Shadow::StyleColorsOcean(); break;
                            case 2: Shadow::StyleColorsAmethyst(); break;
                            case 3: Shadow::StyleColorsGrey(); break;
                            }
                        }
                        Shadow::HelpMarker("Theme switch demo using StyleColorsDark / Ocean / Amethyst / Grey.");

                        auto& style = Shadow::GetStyle();
                        Shadow::Slider("WindowPadding.x", &style.WindowPadding.x, 0.f, 64.f, 1.f);
                        Shadow::Slider("WindowPadding.y", &style.WindowPadding.y, 0.f, 64.f, 1.f);
                        Shadow::Slider("FramePadding.x", &style.FramePadding.x, 0.f, 32.f, 1.f);
                        Shadow::Slider("FramePadding.y", &style.FramePadding.y, 0.f, 32.f, 1.f);
                        Shadow::Slider("ItemSpacing.x", &style.ItemSpacing.x, 0.f, 64.f, 1.f);
                        Shadow::Slider("ItemSpacing.y", &style.ItemSpacing.y, 0.f, 64.f, 1.f);
                        Shadow::Slider("ScrollbarSize", &style.ScrollbarSize, 4.f, 32.f, 1.f);
                        Shadow::Slider("ScrollbarMargin", &style.ScrollbarMargin, 0.f, 32.f, 1.f);
                        Shadow::Slider("ResizeGripSize", &style.ResizeGripSize, 4.f, 32.f, 1.f);
                        Shadow::Slider("TabExtraWidth", &style.TabExtraWidth, 0.f, 64.f, 1.f);
                        Shadow::Slider("ControlOffsetMin", &style.ControlOffsetMin, 0.f, 400.f, 1.f);
                        Shadow::Slider("ControlOffsetRatio", &style.ControlOffsetRatio, 0.f, 1.f, 0.01f);
                        Shadow::Slider("FontScaleDpi", &style.FontScaleDpi, 0.5f, 3.f, 0.05f);

                        Shadow::Separator();
                        Shadow::Text("Rounding Metrics");
                        static float rounding_min = 0.f, rounding_max = 90.f;
                        Shadow::Slider("WindowRounding", &style.WindowRounding, rounding_min, rounding_max, 1.f);
                        Shadow::Slider("ChildRounding", &style.ChildRounding, rounding_min, rounding_max, 1.f);
                        Shadow::Slider("PopupRounding", &style.PopupRounding, rounding_min, rounding_max, 1.f);
                        Shadow::Slider("FrameRounding", &style.FrameRounding, rounding_min, rounding_max, 1.f);
                        Shadow::Slider("ScrollbarRounding", &style.ScrollbarRounding, rounding_min, rounding_max, 1.f);
                        Shadow::Slider("GrabRounding", &style.GrabRounding, rounding_min, rounding_max, 1.f);
                        Shadow::Slider("TabRounding", &style.TabRounding, rounding_min, rounding_max, 1.f);

                        Shadow::HelpMarker("Style metrics editor using GetStyle().");
                    }
                    Shadow::TreePop();

                    if (Shadow::TreeNode("Clipboard")) {
                        Shadow::InputText("Clipboard Text", g_DemoState.clip_text);
                        if (Shadow::Button("Copy to Clipboard")) {
                            Shadow::SetClipboardText(g_DemoState.clip_text);
                        }
                        Shadow::SameLine();
                        if (Shadow::Button("Paste from Clipboard")) {
                            g_DemoState.clip_text = Shadow::GetClipboardText();
                        }
                        Shadow::HelpMarker("SetClipboardText / GetClipboardText demo.");
                    }
                    Shadow::TreePop();

                    if (Shadow::TreeNode("Window Pos/Size & Constraints")) {
                        Vec2 pos = Shadow::GetWindowPos();
                        Vec2 size = Shadow::GetWindowSize();
                        Shadow::Text(std::format("Window Pos: {:.1f}, {:.1f}", pos.x, pos.y));
                        Shadow::Text(std::format("Window Size: {:.1f}, {:.1f}", size.x, size.y));

                        if (Shadow::Button("SetWindowPos to 50,50")) {
                            Shadow::SetWindowPos({ 50.f, 50.f });
                        }
                        Shadow::SameLine();
                        if (Shadow::Button("SetNextWindowPos to 200,200")) {
                            Shadow::SetNextWindowPos({ 200.f, 200.f });
                        }
                        if (Shadow::Button("SetNextWindowSize 600x500")) {
                            Shadow::SetNextWindowSize({ 600.f, 500.f });
                        }
                        Shadow::SameLine();
                        if (Shadow::Button("SetNextWindowSizeConstraints 300x300 - 800x700")) {
                            Shadow::SetNextWindowSizeConstraints({ 300.f, 300.f }, { 800.f, 700.f });
                        }
                        Shadow::HelpMarker("Window position/size and constraints demo. Next window calls affect next frame Begin().");
                    }
                    Shadow::TreePop();

                    if (Shadow::TreeNode("DrawList Channels")) {
                        Vec2 p = Shadow::g_Ctx.Cursor;
                        Shadow::Dummy({ 220.f, 100.f });

                        ShadowDrawList* dl = Shadow::GetWindowDrawList();
                        dl->ChannelsSplit(2);
                        dl->SetChannel(0);
                        dl->AddRectFilled(p, { 120.f, 80.f }, Shadow::GetColor({ 1.f, 0.f, 0.f, 0.8f }));
                        dl->SetChannel(1);
                        dl->AddRectFilled({ p.x + 60.f, p.y + 20.f }, { 120.f, 80.f }, Shadow::GetColor({ 0.f, 0.f, 1.f, 0.8f }));
                        dl->ChannelsMerge();

                        Shadow::HelpMarker("ChannelsSplit / SetChannel / ChannelsMerge demo.");
                    }
                    Shadow::TreePop();

                    if (Shadow::TreeNode("DrawList Primitives")) {
                        Shadow::Vec2 p = Shadow::g_Ctx.Cursor;
                        Shadow::Dummy({ 300.f, 200.f });
                        ShadowDrawList* dl = Shadow::GetWindowDrawList();
                        dl->AddLine({ p.x, p.y }, { p.x + 100.f, p.y + 50.f }, Shadow::GetColor({ 1.f, 0.f, 0.f, 1.f }), 2.f);
                        dl->AddRect({ p.x + 120.f, p.y }, { 80.f, 60.f }, Shadow::GetColor({ 0.f, 1.f, 0.f, 1.f }), 2.f);
                        dl->AddRectFilled({ p.x + 220.f, p.y }, { 60.f, 40.f }, Shadow::GetColor({ 0.f, 0.f, 1.f, 1.f }));
                        dl->AddCircleFilled({ p.x + 50.f, p.y + 120.f }, 30.f, Shadow::GetColor({ 1.f, 1.f, 0.f, 1.f }));
                        dl->AddTriangle({ p.x + 120.f, p.y + 100.f }, { p.x + 180.f, p.y + 100.f }, { p.x + 150.f, p.y + 150.f }, Shadow::GetColor({ 1.f, 0.f, 1.f, 1.f }), 2.f);
                        dl->AddTriangleFilled({ p.x + 200.f, p.y + 100.f }, { p.x + 260.f, p.y + 100.f }, { p.x + 230.f, p.y + 150.f }, Shadow::GetColor({ 0.f, 1.f, 1.f, 1.f }));
                        dl->AddText({ p.x + 10.f, p.y + 180.f }, Shadow::GetColor({ 1.f, 1.f, 1.f, 1.f }), "DrawList Text");
                    }
                    Shadow::TreePop();

                    if (Shadow::TreeNode("DrawList Rounded Rectangles")) {
                        static float demo_rounding = ROUNDED_RECT_DEMO_DEFAULT_ROUNDING;
                        static float demo_thickness = ROUNDED_RECT_DEMO_DEFAULT_THICKNESS;

                        Shadow::Slider("Demo Rounding##RR", &demo_rounding, 0.0f, ROUNDED_RECT_DEMO_MAX_ROUNDING, 1.0f);
                        Shadow::Slider("Demo Thickness##RR", &demo_thickness, 1.0f, ROUNDED_RECT_DEMO_MAX_THICKNESS, 0.5f);

                        ShadowDrawList* dl = Shadow::GetWindowDrawList();

                        struct CornerDemo {
                            const char* name;
                            ShadowDrawFlags flags;
                        };

                        CornerDemo demos[] = {
                            { "All Corners", ShadowDrawFlags_RoundCornersAll },
                            { "Top Only", ShadowDrawFlags_RoundCornersTop },
                            { "Bottom Only", ShadowDrawFlags_RoundCornersBottom },
                            { "Left Only", ShadowDrawFlags_RoundCornersLeft },
                            { "Right Only", ShadowDrawFlags_RoundCornersRight }
                        };

                        auto RenderAdaptiveRow = [&](bool is_filled) {
                            float start_x = Shadow::GetCursorScreenPos().x;
                            float max_x = Shadow::g_Ctx.WindowPos.x + Shadow::g_Ctx.WindowSize.x - Shadow::GetRightMargin();
                            float cur_x = start_x;
                            float cur_y = Shadow::GetCursorScreenPos().y;
                            float current_row_h = 0.f;

                            for (size_t i = 0; i < sizeof(demos) / sizeof(demos[0]); ++i) {
                                // 1. 根据文字测量尺寸，自适应计算矩形宽高（留出圆角与内边距保护空间）
                                Vec2 txt_sz = Shadow::MeasureTextSize(demos[i].name);
                                float box_w = std::max(ROUNDED_RECT_DEMO_MIN_WIDTH, txt_sz.x + ROUNDED_RECT_DEMO_PADDING_X * 2.0f + demo_rounding * 0.5f);
                                float box_h = std::max(ROUNDED_RECT_DEMO_MIN_HEIGHT, txt_sz.y + ROUNDED_RECT_DEMO_PADDING_Y * 2.0f);

                                // 2. 窗口宽度不足时，自动流式换行
                                if (cur_x + box_w > max_x && cur_x > start_x) {
                                    cur_x = start_x;
                                    cur_y += current_row_h + ROUNDED_RECT_DEMO_ITEM_SPACING_Y;
                                    current_row_h = 0.f;
                                }

                                Vec2 box_pos = { cur_x, cur_y };
                                Vec2 box_size = { box_w, box_h };

                                // 3. 绘制填充矩形或线框矩形
                                if (is_filled) {
                                    Color bg_col = Shadow::GetColor({ 0.15f + i * 0.15f, 0.45f, 0.85f - i * 0.1f, 0.9f });
                                    dl->AddRectFilled(box_pos, box_size, bg_col, demo_rounding, demos[i].flags);
                                }
                                else {
                                    Color outline_col = Shadow::GetColor({ 0.95f, 0.65f - i * 0.1f, 0.2f + i * 0.15f, 1.0f });
                                    dl->AddRect(box_pos, box_size, outline_col, demo_thickness, demo_rounding, demos[i].flags);
                                }

                                // 4. 文本在矩形几何中心严格居中绘制
                                Vec2 txt_pos = {
                                    box_pos.x + (box_size.x - txt_sz.x) * 0.5f,
                                    box_pos.y + (box_size.y - txt_sz.y) * 0.5f
                                };
                                Color txt_col = is_filled ? Shadow::GetColor({ 1.0f, 1.0f, 1.0f, 1.0f }) : Shadow::GetColor({ 0.95f, 0.95f, 0.95f, 1.0f });
                                dl->AddText(txt_pos, txt_col, demos[i].name);

                                // 5. 推进当前行光标并记录行最大高度
                                cur_x += box_w + ROUNDED_RECT_DEMO_ITEM_SPACING_X;
                                current_row_h = std::max(current_row_h, box_h);
                            }

                            // 计算总高度并同步推进 Shadow GUI 内部布局光标
                            float total_h = (cur_y + current_row_h) - Shadow::GetCursorScreenPos().y;
                            Shadow::Dummy({ 0.f, total_h });
                            };

                        // 1. 填充圆角矩形演示
                        Shadow::Text("1. Filled Rounded Rectangles (AddRectFilled):");
                        RenderAdaptiveRow(true);

                        Shadow::Spacing();

                        // 2. 线框圆角矩形演示
                        Shadow::Text("2. Outlined Rounded Rectangles (AddRect):");
                        RenderAdaptiveRow(false);

                        Shadow::HelpMarker("Rectangles adapt size to text and padding, center labels, and wrap automatically when window shrinks.");
                    }
                    Shadow::TreePop();

                    if (Shadow::TreeNode("DrawList Texture & PushTexture")) {
                        Shadow::ShadowTexture TitlebarTex = Shadow::LoadTextureFromBuffer(Shadow_Titlebar::Logo, sizeof(Shadow_Titlebar::Logo));

                        Vec2 p = Shadow::g_Ctx.Cursor;
                        Shadow::Dummy({ 200.f, 80.f });

                        ShadowDrawList* dl = Shadow::GetWindowDrawList();
                        if (TitlebarTex) {
                            dl->AddTexture(p, { 64.f, 64.f }, Shadow::GetColor({ 1.f, 1.f, 1.f, 1.f }), TitlebarTex);
                            Shadow::PushTexture(TitlebarTex);
                            dl->AddTexture({ p.x + 80.f, p.y }, { 64.f, 64.f }, Shadow::GetColor({ 1.f, 0.5f, 0.5f, 1.f }));
                            Shadow::PopTexture();
                        }

                        Shadow::HelpMarker("AddTexture explicit texture and via PushTexture / PopTexture.");
                    }
                    Shadow::TreePop();

                    if (Shadow::TreeNode("Load Texture & Font from File")) {
                        Shadow::InputText("Texture Path", g_DemoState.tex_path);
                        Shadow::InputText("Font Path", g_DemoState.font_path);
                        if (Shadow::Button("Load Texture")) {
                            Shadow::ShadowTexture tex = Shadow::LoadTextureFromFile(Shadow::ToWString(g_DemoState.tex_path).c_str());
                            if (tex) {
                                Shadow::Text("Texture loaded!");
                            }
                            else {
                                Shadow::Text("Failed to load texture.");
                            }
                        }
                        Shadow::SameLine();
                        if (Shadow::Button("Load Font")) {
                            Shadow::ShadowFont font = Shadow::LoadFontFromFile(Shadow::ToWString(g_DemoState.font_path).c_str());
                            if (font) {
                                Shadow::Text("Font loaded!");
                            }
                            else {
                                Shadow::Text("Failed to load font.");
                            }
                        }
                        if (Shadow::Button("Load Font from Buffer")) {
                            if (!g_DemoState.font_buffer.empty()) {
                                Shadow::ShadowFont font = Shadow::LoadFontFromBuffer(g_DemoState.font_buffer.data(), g_DemoState.font_buffer.size());
                                if (font) {
                                    Shadow::Text("Font from buffer loaded!");
                                }
                            }
                        }
                    }
                    Shadow::TreePop();

                    if (Shadow::TreeNode("Font, PixelSnap & ID Stack")) {
                        Shadow::PushFont(Shadow::g_Ctx.DefaultFont, 1.5f);
                        Shadow::Text("PushFont 1.5x");
                        Shadow::PopFont();

                        Shadow::PushFontNoSDF(Shadow::g_Ctx.DefaultFont, 1.5f);
                        Shadow::Text("PushFontNoSDF 1.5x");
                        Shadow::PopFont();
                        Shadow::HelpMarker("PushFontNoSDF / PopFont demo.");

                        if (font_arialbd) {
                            Shadow::PushFont(font_arialbd);
                            Shadow::Text("PushFont font_arialbd (Arial Bold 32pt)");
                            Shadow::PopFont();
                            Shadow::HelpMarker("PushFont / PopFont demonstration with font_arialbd.");
                        }

                        Shadow::Text("Custom HelpMarker Text & Font");
                        Shadow::HelpMarker("HelpMarker with custom marker text and font.", "[Help]", font_arialbd ? font_arialbd : Shadow::g_Ctx.DefaultFont, 0.75f);

                        Shadow::PushTextPixelSnap(true);
                        Shadow::Text("Pixel snapped text");
                        Shadow::PopTextPixelSnap();
                        Shadow::HelpMarker("PushTextPixelSnap / PopTextPixelSnap demo.");

                        Shadow::PushID("id_a");
                        Shadow::Button("Same Label##1");
                        Shadow::PopID();
                        Shadow::PushID("id_b");
                        Shadow::Button("Same Label##1");
                        Shadow::PopID();
                        Shadow::HelpMarker("PushID / PopID demo with same visible label.");
                    }
                    Shadow::TreePop();

                    if (Shadow::TreeNode("Popup Examples")) {
                        static int popup_counter = 0;

                        if (Shadow::Button("Open Popup")) {
                            Shadow::SetNextWindowPos({ Shadow::g_Ctx.MousePos.x + 20, Shadow::g_Ctx.MousePos.y + 20 });
                            Shadow::OpenPopup(Shadow::HashString(g_DemoState.popupName));
                        }
                        Shadow::SameLine();
                        Shadow::TextColored(Shadow::g_Ctx.Style.Colors[Shadow::GuiCol_TextDisabled],
                            "(Click to open a popup at mouse position)");

                        bool is_open = Shadow::IsPopupOpen(Shadow::HashString(g_DemoState.popupName));
                        std::string status_text = std::format("Popup is currently: {}", is_open ? "Open" : "Closed");

                        Shadow::Text(status_text);
                        Shadow::SameLine();

                        if (Shadow::Button("Close Popup")) {
                            Shadow::CloseCurrentPopup();
                        }

                        if (Shadow::BeginPopup(g_DemoState.popupName, Shadow::ShadowWindowFlags_None)) {
                            Shadow::Text("This is a popup!");

                            std::string counter_text = std::format("Counter: {}", popup_counter);

                            Shadow::Text(counter_text);

                            if (Shadow::Button("Increment")) {
                                popup_counter++;
                            }

                            Shadow::SameLine();

                            if (Shadow::Button("Close")) {
                                Shadow::CloseCurrentPopup();
                            }
                        }
                        Shadow::EndPopup();
                    }
                    Shadow::TreePop();

                    if (Shadow::TreeNode("ListBox Demos")) {

                        if (Shadow::TreeNode("ListBox with Selectables")) {
                            static int selectedItem = 0;
                            std::vector<std::string> items = { "Apple", "Banana", "Cherry", "Date", "Elderberry", "Fig", "Grape", "Honeydew", "Kiwi", "Lemon" };

                            if (Shadow::BeginListBox("FruitListBox", { 200.f, 150.f })) {
                                for (int i = 0; i < static_cast<int>(items.size()); i++) {
                                    bool isSelected = (selectedItem == i);
                                    if (Shadow::Selectable(items[i], &isSelected)) {
                                        selectedItem = i;
                                    }
                                }
                            }
                            Shadow::EndListBox();
                            Shadow::HelpMarker("ListBox demonstrating internal Selectable usage for item selection.");
                            Shadow::Text(std::string("Selected: ") + items[selectedItem]);
                        }
                        Shadow::TreePop();

                        if (Shadow::TreeNode("ListBox with Color Texts")) {
                            struct ColorEntry {
                                std::string name;
                                Shadow::Color color;
                            };

                            std::vector<ColorEntry> colors = {
                                { "Red",{ 1.0f, 0.0f, 0.0f, 1.0f } },
                                { "Green",{ 0.0f, 1.0f, 0.0f, 1.0f } },
                                { "Blue",{ 0.0f, 0.0f, 1.0f, 1.0f } },
                                { "Yellow",{ 1.0f, 1.0f, 0.0f, 1.0f } },
                                { "Cyan",{ 0.0f, 1.0f, 1.0f, 1.0f } },
                                { "Magenta",{ 1.0f, 0.0f, 1.0f, 1.0f } },
                                { "Orange",{ 1.0f, 0.5f, 0.0f, 1.0f } }
                            };

                            if (Shadow::BeginListBox("ColorTextListBox", { 200.f, 150.f })) {
                                for (const auto& entry : colors) {
                                    Shadow::TextColored(entry.color, entry.name);
                                }
                            }
                            Shadow::EndListBox();
                            Shadow::HelpMarker("ListBox demonstrating TextColored items with various colors.");
                        }
                        Shadow::TreePop();

                        if (Shadow::TreeNode("ListBox with Color Pickers")) {
                            if (Shadow::BeginListBox("ColorPickerListBox", { 300.f, 180.f })) {
                                for (int i = 0; i < static_cast<int>(g_DemoState.customColors.size()); i++) {
                                    Shadow::ColorPicker(
                                        std::string("Color ") + std::to_string(i + 1) + "##cp",
                                        &g_DemoState.customColors[i].r,
                                        &g_DemoState.customColors[i].g,
                                        &g_DemoState.customColors[i].b,
                                        &g_DemoState.customColors[i].a
                                    );
                                }
                            }
                            Shadow::EndListBox();
                            Shadow::HelpMarker("ListBox demonstrating embedded ColorPicker controls.");
                        }
                        Shadow::TreePop();

                    }
                    Shadow::TreePop();

                    if (Shadow::TreeNode("IO")) {
                        Shadow::ShadowIO& IO = Shadow::GetIO();
                        float fps = IO.DeltaTime > 0 ? 1.f / IO.DeltaTime : 0.f;
                        std::string fps_str = std::format("FPS: {:.0f}", fps);
                        Shadow::Text(fps_str);
                        Shadow::HelpMarker("using Shadow::GetIO().DeltaTime to get FPS.");

                        float screen_w = IO.DisplaySize.x;
                        float screen_h = IO.DisplaySize.y;
                        std::string screen_size_str = std::format("Screen: {} / {}", screen_w, screen_h);
                        Shadow::Text(screen_size_str);

                        std::string_view renderer_name = Shadow::GetBackendRendererName(IO.BackendRenderer);
                        std::string renderer_str = std::format("Backend Renderer: {} (ID: {})", renderer_name, static_cast<int>(IO.BackendRenderer));
                        Shadow::Text(renderer_str);
                        Shadow::HelpMarker("using Shadow::GetIO().BackendRenderer.");

                        std::string_view platform_name = Shadow::GetBackendPlatformName(IO.BackendPlatform);
                        std::string platform_str = std::format("Backend Platform: {} (ID: {})", platform_name, static_cast<int>(IO.BackendPlatform));
                        Shadow::Text(platform_str);
                        Shadow::HelpMarker("using Shadow::GetIO().BackendPlatform.");
                    }
                    Shadow::TreePop();

                }
                Shadow::EndTabItem(); // Unconditional EndTabItem

            }
            Shadow::EndTabBar(); // Unconditional EndTabBar

        }
        Shadow::End(); // Unconditional End

        Shadow::ShowDrawListAnimationsWindow();
        Shadow::ShowPerformanceWindow();

        Shadow::PopGamma(); // 弹出全局伽马值，恢复默认渲染状态
    }
} // namespace Shadow