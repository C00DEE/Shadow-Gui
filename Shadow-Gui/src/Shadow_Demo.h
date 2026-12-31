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
  
    inline Vec2 DemoEvalBezierCubic(Vec2 p0, Vec2 p1, Vec2 p2, Vec2 p3, float t) noexcept {
        return Shadow::EvalBezierCubic(p0, p1, p2, p3, t);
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

    inline void DemoAddBezierCubic(ShadowDrawList* dl, Vec2 p0, Vec2 p1, Vec2 p2, Vec2 p3, Color col, float thickness = 2.0f, int segments = 0) {
        if (!dl) return;
        dl->AddBezierCubic(p0, p1, p2, p3, col, thickness, segments);
    }

    inline Vec2 DemoEvalBezierQuadratic(Vec2 p1, Vec2 p2, Vec2 p3, float t) noexcept {
        return Shadow::EvalBezierQuadratic(p1, p2, p3, t);
    }

    inline void DemoAddBezierQuadratic(ShadowDrawList* dl, Vec2 p1, Vec2 p2, Vec2 p3, Color col, float thickness = 2.0f, int segments = 0, ShadowDrawFlags flags = ShadowDrawFlags_None) {
        if (!dl) return;
        dl->AddBezierQuadratic(p1, p2, p3, col, thickness, segments, flags);
    }

    inline float DemoSampleSpectrum(float t, float u, float intensity = 1.0f) noexcept {
        // 模拟多频段音频能量：低频鼓点脉冲 + 中频旋律起伏 + 高频泛音抖动
        const float bassBeat = std::pow(0.5f + 0.5f * std::sin(t * 3.1f), 3.0f);
        const float bassEnvelope = std::exp(-u * 4.5f) * (0.35f + 0.65f * bassBeat);
        const float midWave = (0.5f + 0.5f * std::sin(t * 4.6f - u * 11.0f)) *
            (0.55f + 0.45f * std::cos(t * 2.3f + u * 7.5f)) *
            (1.0f - 0.35f * u);
        const float highRipple = (0.5f + 0.5f * std::sin(t * 9.8f + u * 29.0f)) *
            (0.5f + 0.5f * std::cos(t * 6.4f - u * 17.0f)) *
            (0.25f + 0.55f * u);
        const float val = 0.08f + 0.48f * bassEnvelope + 0.34f * midWave + 0.22f * highRipple;
        return std::clamp(val * intensity, 0.04f, 1.0f);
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

    struct DemoAtcFlight {
        uint32_t id = 0;
        std::string flightNumber;
        std::string callsign;
        std::string airlineCode;
        std::string aircraftType;
        std::string origin;
        std::string destination;
        std::string squawk;
        Vec2 posNm = { 0.f, 0.f };
        float headingDeg = 0.0f;
        float speedKts = 450.0f;
        float targetSpeedKts = 450.0f;
        int altitudeFt = 33000;
        int assignedAltFt = 33000;
        float verticalRateFpm = 0.0f;
        int category = 0; // 0: Overflight, 1: Arrival, 2: Departure
        bool alertConflict = false;
        float labelAngleRad = -0.785f;
        float spawnAge = 0.0f;
        float trailTimer = 0.0f;
        std::deque<Vec2> trailNm;
    };

    struct DemoAtcRadarState {
        bool initialized = false;
        float rangeNm = 80.0f;
        float timeScale = 18.0f;
        int targetFlights = 22;
        bool showDataBlocks = true;
        bool showTrails = true;
        bool showAirways = true;
        float sweepAngleDeg = 0.0f;
        float spawnCooldown = 0.0f;
        uint32_t nextFlightId = 1;
        uint32_t spawnedTotal = 0;
        uint32_t exitedTotal = 0;
        uint32_t landedTotal = 0;
        uint32_t rngState = 0x2468ACE1u;
        std::vector<DemoAtcFlight> flights;
        std::deque<std::string> eventLog;

        float NextRand01() noexcept {
            rngState ^= rngState << 13;
            rngState ^= rngState >> 17;
            rngState ^= rngState << 5;
            return static_cast<float>(rngState & 0x00FFFFFFu) / static_cast<float>(0x01000000u);
        }

        int NextRandRange(int minVal, int maxVal) noexcept {
            if (maxVal <= minVal) return minVal;
            return minVal + static_cast<int>(NextRand01() * static_cast<float>(maxVal - minVal + 1));
        }

        void PushEvent(std::string msg) {
            eventLog.push_front(std::move(msg));
            while (eventLog.size() > 4) {
                eventLog.pop_back();
            }
        }
    };

    struct DemoVortexParticle {
        Vec2 relPos = { 0.f, 0.f };
        Vec2 vel = { 0.f, 0.f };
        float size = 2.5f;
        float hue = 0.0f;
    };

    struct DemoFireworkRocket {
        Vec2 relPos = { 0.f, 0.f };
        Vec2 vel = { 0.f, 0.f };
        float fuse = 1.0f;
        float hue = 0.0f;
        std::vector<Vec2> trail;
    };

    struct DemoFireworkSpark {
        Vec2 relPos = { 0.f, 0.f };
        Vec2 vel = { 0.f, 0.f };
        float life = 1.0f;
        float maxLife = 1.0f;
        float hue = 0.0f;
    };

    struct DemoSwarmNode {
        Vec2 relPos = { 0.f, 0.f };
        Vec2 vel = { 0.f, 0.f };
        float hue = 0.0f;
    };

    struct DrawListAnimDemoState {
        bool anim_paused = false;
        float anim_speed = 1.0f;
        double anim_time = 0.0;

        DemoSnakeState snake;
        DemoAtcRadarState atc;

        std::vector<DemoParticle> particles;
        bool particles_initialized = false;
        float particle_speed = 1.0f;
        float particle_gravity = 40.0f;
        bool particle_mouse_interact = true;
        bool particles_v2_init = false;
        std::vector<DemoVortexParticle> vortex_particles;
        std::vector<DemoFireworkRocket> fw_rockets;
        std::vector<DemoFireworkSpark> fw_sparks;
        float fw_spawn_timer = 0.0f;
        std::vector<DemoSwarmNode> swarm_nodes;

        bool clock_use_system_time = true;
        bool clock_smooth_seconds = true;

        bool bezier_animate_ctrl = true;
        bool bezier_show_decasteljau = true;
        int bezier_easing_preset = 0;
        float bezier_t_manual = 0.5f;
        float bezier_thickness = 2.5f;

        bool spectrum_mirror = true;
        float spectrum_intensity = 1.0f;
        int spectrum_bars = 24;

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

        GuiContext* ctx = Shadow::GetCurrentContext();
        if (!ctx) return;
        const double now = ctx->RealTimeSeconds;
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

        uint64_t last_frame_count = 0;
    };

    inline std::unordered_map<const GuiContext*, DemoWindowState> g_DemoStates;

    inline DemoWindowState* GetCurrentDemoState() {
        GuiContext* ctx = Shadow::GetCurrentContext();
        if (!ctx) return nullptr;
        DemoWindowState& state = g_DemoStates[ctx];
        if (ctx->FrameCount < state.last_frame_count) {
            state = DemoWindowState{};
        }
        state.last_frame_count = ctx->FrameCount;
        return &state;
    }

    inline void DestroyDemoState(const GuiContext* ctx = nullptr) {
        if (!ctx) {
            ctx = Shadow::GetCurrentContext();
        }
        if (ctx) {
            g_DemoStates.erase(ctx);
        }
    }

    inline void RenderDrawListOrbitalArcs(DrawListAnimDemoState& anim) {
        const float t = static_cast<float>(anim.anim_time);
        ShadowDrawList* dl = Shadow::GetWindowDrawList();

        Vec2 boxPos = Shadow::GetCursorScreenPos();
        GuiContext* ctx = Shadow::GetCurrentContext();
        if (!ctx) return;
        float boxW = std::max(260.f, ctx->WindowPos.x + ctx->WindowSize.x - Shadow::GetRightMargin() - boxPos.x);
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
            dl->AddCircle(c, 50.0f, Shadow::GetColor({ 0.25f, 0.45f, 0.70f, 0.25f }), 36, 1.0f);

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
                dl->AddArcFilled(c, rk.rInner, rk.rOuter, aStart, aEnd, col, 28, ShadowDrawFlags_RoundCaps);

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
            dl->AddCircle(c, 44.0f, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.08f }), 36, 8.0f);

            float spinBase = t * 2.6f;
            float sweep = 0.65f + 2.45f * (0.5f + 0.5f * std::sin(t * 2.3f));
            float a0 = spinBase + std::sin(t * 2.3f) * 0.8f;
            float a1 = a0 + sweep;
            Color col = Shadow::GetColor(DemoColorFromHSV(0.54f + 0.12f * std::sin(t * 0.9f), 0.85f, 1.0f));
            dl->AddArcFilled(c, 36.0f, 45.0f, a0, a1, col, 40, ShadowDrawFlags_RoundCaps);

            dl->AddArc(c, 25.0f, -t * 3.4f, -t * 3.4f + 2.2f, Shadow::GetColor({ 1.0f, 0.78f, 0.25f, 0.9f }), 2.5f, 24);
            dl->AddArc(c, 25.0f, -t * 3.4f + SHADOW_DEMO_PI, -t * 3.4f + SHADOW_DEMO_PI + 2.2f, Shadow::GetColor({ 1.0f, 0.45f, 0.55f, 0.9f }), 2.5f, 24);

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

            dl->AddArcFilled(c, 32.0f, 40.0f, 0.0f, SHADOW_DEMO_TAU, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.07f }), 36);
            Color pCol = Shadow::GetColor(DemoLerpColor({ 0.2f, 0.65f, 1.0f, 1.0f }, { 0.2f, 1.0f, 0.55f, 1.0f }, progress));
            dl->AddArcFilled(c, 32.0f, 40.0f, startA, endA, pCol, 40, ShadowDrawFlags_RoundCaps);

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

        GuiContext* ctx = Shadow::GetCurrentContext();
        if (!ctx) return;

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
        float arenaW = std::max(260.f, ctx->WindowPos.x + ctx->WindowSize.x - Shadow::GetRightMargin() - arenaPos.x);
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
                    targetRel = { ctx->MousePos.x - arenaPos.x, ctx->MousePos.y - arenaPos.y };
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
        dl->AddGrid(arenaPos, { arenaW, arenaH }, 28.0f, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.05f }), 1.0f);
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

    inline bool AtcHasCallsign(const DemoAtcRadarState& atc, std::string_view cs) noexcept {
        for (const auto& f : atc.flights) {
            if (f.callsign == cs) return true;
        }
        return false;
    }

    inline bool AtcHasSquawk(const DemoAtcRadarState& atc, std::string_view sq) noexcept {
        for (const auto& f : atc.flights) {
            if (f.squawk == sq) return true;
        }
        return false;
    }

    inline std::string AtcGenerateSquawk(DemoAtcRadarState& atc) {
        for (int attempt = 0; attempt < 32; ++attempt) {
            int d0 = atc.NextRandRange(0, 7);
            int d1 = atc.NextRandRange(0, 7);
            int d2 = atc.NextRandRange(0, 7);
            int d3 = atc.NextRandRange(0, 7);
            std::string code = std::format("{}{}{}{}", d0, d1, d2, d3);
            // 避开保留应答机代码（劫机/通讯故障/紧急/VFR/未分配/全零）
            if (code == "7500" || code == "7600" || code == "7700" ||
                code == "1200" || code == "2000" || code == "0000") {
                continue;
            }
            if (!AtcHasSquawk(atc, code)) return code;
        }
        return "4217";
    }

    inline int AtcPickRvsmAltitude(DemoAtcRadarState& atc, float headingDeg, int maxCeilingFt, bool isTurboprop) noexcept {
        const bool eastbound = (headingDeg >= 0.0f && headingDeg < 180.0f);
        if (isTurboprop) {
            static constexpr int oddLevels[] = { 17000, 19000, 21000, 23000, 25000 };
            static constexpr int evenLevels[] = { 16000, 18000, 20000, 22000, 24000 };
            const int* arr = eastbound ? oddLevels : evenLevels;
            int chosen = arr[atc.NextRandRange(0, 4)];
            return std::min(chosen, maxCeilingFt);
        }
        static constexpr int oddFl[] = { 29000, 31000, 33000, 35000, 37000, 39000, 41000 };
        static constexpr int evenFl[] = { 28000, 30000, 32000, 34000, 36000, 38000, 40000 };
        const int* arr = eastbound ? oddFl : evenFl;
        std::vector<int> valid;
        for (int i = 0; i < 7; ++i) {
            if (arr[i] <= maxCeilingFt) valid.push_back(arr[i]);
        }
        if (valid.empty()) return eastbound ? 29000 : 28000;
        return valid[static_cast<size_t>(atc.NextRandRange(0, static_cast<int>(valid.size()) - 1))];
    }

    inline float AtcTargetSpeedForAltitude(int altFt, float cruiseKts) noexcept {
        // 10,000 ft 以下遵守民航 <= 250 kts 速度限制，以上平滑过渡到巡航真空速
        if (altFt <= 10000) {
            return std::min(cruiseKts, 245.0f);
        }
        if (altFt < 26000) {
            const float u = static_cast<float>(altFt - 10000) / 16000.0f;
            return std::min(cruiseKts, 250.0f + u * (cruiseKts - 250.0f));
        }
        return cruiseKts;
    }

    inline DemoAtcFlight AtcSpawnFlight(DemoAtcRadarState& atc, bool scatterInside = false) {
        struct AirlineDef {
            const char* iata;
            const char* icao;
            int numMin;
            int numMax;
            bool cargoOnly;
        };
        static constexpr AirlineDef airlines[] = {
            { "NH", "ANA", 1,   999,  false },
            { "JL", "JAL", 1,   999,  false },
            { "CX", "CPA", 100, 899,  false },
            { "SQ", "SIA", 1,   999,  false },
            { "CA", "CCA", 100, 999,  false },
            { "MU", "CES", 200, 799,  false },
            { "CZ", "CSN", 300, 899,  false },
            { "KE", "KAL", 1,   999,  false },
            { "BR", "EVA", 1,   399,  false },
            { "DL", "DAL", 1,   999,  false },
            { "UA", "UAL", 1,   999,  false },
            { "BA", "BAW", 1,   399,  false },
            { "LH", "DLH", 100, 799,  false },
            { "AF", "AFR", 100, 699,  false },
            { "QF", "QFA", 1,   199,  false },
            { "FX", "FDX", 5000,5999, true },
            { "5X", "UPS", 1,   199,  true },
            { "CV", "CLX", 600, 999,  true }
        };

        struct AircraftDef {
            const char* type;
            float minKts;
            float maxKts;
            int maxCeilingFt;
            float climbFpm;
            float descentFpm;
            bool isCargo;
            bool isTurboprop;
        };
        static constexpr AircraftDef fleet[] = {
            { "A388", 470.f, 510.f, 41000, 1750.f, 2000.f, false, false },
            { "B77W", 465.f, 505.f, 41000, 1950.f, 2200.f, false, false },
            { "B789", 460.f, 496.f, 43000, 2200.f, 2300.f, false, false },
            { "A359", 460.f, 498.f, 43000, 2200.f, 2300.f, false, false },
            { "A333", 445.f, 476.f, 41000, 1800.f, 2100.f, false, false },
            { "B738", 420.f, 458.f, 39000, 2250.f, 2350.f, false, false },
            { "A321", 425.f, 460.f, 39000, 2100.f, 2250.f, false, false },
            { "E190", 390.f, 435.f, 35000, 2000.f, 2150.f, false, false },
            { "DH8D", 260.f, 325.f, 25000, 1400.f, 1600.f, false, true },
            { "B77F", 465.f, 500.f, 41000, 1900.f, 2100.f, true,  false },
            { "B748", 475.f, 515.f, 41000, 1800.f, 2100.f, true,  false },
            { "MD11", 455.f, 485.f, 39000, 1700.f, 2000.f, true,  false }
        };

        static constexpr const char* airports[] = {
            "RJBB", "VHHH", "WSSS", "ZSPD", "ZBAA", "RKSI", "RCTP",
            "KLAX", "KSFO", "EGLL", "LFPG", "EDDF", "YSSY", "OMDB"
        };
        constexpr const char* hubAirport = "RJTT";

        const AirlineDef& al = airlines[atc.NextRandRange(0, static_cast<int>(sizeof(airlines) / sizeof(airlines[0])) - 1)];

        // 匹配符合航司性质的机型（货航只飞货机，客航只飞客机）
        std::vector<int> acIndices;
        for (int i = 0; i < static_cast<int>(sizeof(fleet) / sizeof(fleet[0])); ++i) {
            if (al.cargoOnly == fleet[i].isCargo) acIndices.push_back(i);
        }
        const AircraftDef& ac = fleet[acIndices[static_cast<size_t>(atc.NextRandRange(0, static_cast<int>(acIndices.size()) - 1))]];

        DemoAtcFlight f{};
        f.id = atc.nextFlightId++;
        f.airlineCode = al.icao;
        f.aircraftType = ac.type;

        for (int attempt = 0; attempt < 24; ++attempt) {
            int fltNum = atc.NextRandRange(al.numMin, al.numMax);
            std::string numStr = (fltNum < 100 && !al.cargoOnly) ? std::format("{:02}", fltNum) : std::format("{}", fltNum);
            std::string cs = std::string(al.icao) + numStr;
            if (!AtcHasCallsign(atc, cs)) {
                f.flightNumber = std::string(al.iata) + numStr;
                f.callsign = std::move(cs);
                break;
            }
        }
        if (f.callsign.empty()) {
            std::string numStr = std::format("{}", atc.nextFlightId);
            f.flightNumber = std::string(al.iata) + numStr;
            f.callsign = std::string(al.icao) + numStr;
        }
        f.squawk = AtcGenerateSquawk(atc);

        // 航线类别：55% 过境 / 25% 进近降落 / 20% 离场爬升
        float catRoll = atc.NextRand01();
        f.category = (catRoll < 0.55f) ? 0 : (catRoll < 0.80f ? 1 : 2);

        const int apCount = static_cast<int>(sizeof(airports) / sizeof(airports[0]));
        if (f.category == 1) {
            f.origin = airports[atc.NextRandRange(0, apCount - 1)];
            f.destination = hubAirport;
        }
        else if (f.category == 2) {
            f.origin = hubAirport;
            f.destination = airports[atc.NextRandRange(0, apCount - 1)];
        }
        else {
            int oIdx = atc.NextRandRange(0, apCount - 1);
            int dIdx = (oIdx + atc.NextRandRange(1, apCount - 1)) % apCount;
            f.origin = airports[oIdx];
            f.destination = airports[dIdx];
        }

        const float cruiseKts = ac.minKts + atc.NextRand01() * (ac.maxKts - ac.minKts);
        const float entryDist = atc.rangeNm * 0.99f;
        const float entryAng = atc.NextRand01() * SHADOW_DEMO_TAU;

        if (f.category == 0) {
            // 过境航班：从边界进入并穿过中心 70% 区域
            Vec2 startNm = { std::sin(entryAng) * entryDist, -std::cos(entryAng) * entryDist };
            float aimAng = atc.NextRand01() * SHADOW_DEMO_TAU;
            float aimRad = atc.NextRand01() * (atc.rangeNm * 0.65f);
            Vec2 aimNm = { std::sin(aimAng) * aimRad, -std::cos(aimAng) * aimRad };
            float dx = aimNm.x - startNm.x;
            float dy = aimNm.y - startNm.y;
            f.headingDeg = std::fmod(std::atan2(dx, -dy) * (180.0f / SHADOW_DEMO_PI) + 360.0f, 360.0f);
            if (scatterInside) {
                float along = atc.NextRand01() * (atc.rangeNm * 1.45f);
                float hRad = f.headingDeg * (SHADOW_DEMO_PI / 180.0f);
                f.posNm = { startNm.x + std::sin(hRad) * along, startNm.y - std::cos(hRad) * along };
                if (f.posNm.x * f.posNm.x + f.posNm.y * f.posNm.y > atc.rangeNm * atc.rangeNm * 0.92f) {
                    f.posNm = startNm;
                }
            }
            else {
                f.posNm = startNm;
            }
            f.assignedAltFt = AtcPickRvsmAltitude(atc, f.headingDeg, ac.maxCeilingFt, ac.isTurboprop);
            f.altitudeFt = f.assignedAltFt;
            f.verticalRateFpm = 0.0f;
            f.targetSpeedKts = cruiseKts;
            f.speedKts = cruiseKts;
        }
        else if (f.category == 1) {
            // 进近航班：朝向中心机场下降并逐渐减速
            Vec2 startNm = { std::sin(entryAng) * entryDist, -std::cos(entryAng) * entryDist };
            float dx = -startNm.x;
            float dy = -startNm.y;
            f.headingDeg = std::fmod(std::atan2(dx, -dy) * (180.0f / SHADOW_DEMO_PI) + 360.0f, 360.0f);
            if (scatterInside) {
                float frac = 0.25f + atc.NextRand01() * 0.70f;
                f.posNm = { startNm.x * frac, startNm.y * frac };
            }
            else {
                f.posNm = startNm;
            }
            float distNow = std::sqrt(f.posNm.x * f.posNm.x + f.posNm.y * f.posNm.y);
            f.altitudeFt = std::clamp(static_cast<int>(std::round((distNow / atc.rangeNm) * 240.0f)) * 100, 4500, ac.maxCeilingFt);
            f.assignedAltFt = 3000;
            f.verticalRateFpm = -ac.descentFpm * (0.75f + atc.NextRand01() * 0.25f);
            f.targetSpeedKts = AtcTargetSpeedForAltitude(f.altitudeFt, cruiseKts);
            f.speedKts = f.targetSpeedKts;
        }
        else {
            // 离场航班：从中心跑道轴线爬升离场
            static constexpr float rwyHeadings[] = { 160.f, 340.f, 50.f, 230.f };
            float baseHdg = rwyHeadings[atc.NextRandRange(0, 3)];
            f.headingDeg = std::fmod(baseHdg + (atc.NextRand01() - 0.5f) * 38.0f + 360.0f, 360.0f);
            float hRad = f.headingDeg * (SHADOW_DEMO_PI / 180.0f);
            float initDist = scatterInside ? (4.0f + atc.NextRand01() * (atc.rangeNm * 0.72f)) : (3.0f + atc.NextRand01() * 3.0f);
            f.posNm = { std::sin(hRad) * initDist, -std::cos(hRad) * initDist };
            f.assignedAltFt = AtcPickRvsmAltitude(atc, f.headingDeg, ac.maxCeilingFt, ac.isTurboprop);
            f.altitudeFt = std::clamp(static_cast<int>(std::round((initDist / atc.rangeNm) * 280.0f)) * 100 + 2500, 2800, f.assignedAltFt);
            f.verticalRateFpm = (f.altitudeFt < f.assignedAltFt) ? (ac.climbFpm * (0.75f + atc.NextRand01() * 0.25f)) : 0.0f;
            f.targetSpeedKts = AtcTargetSpeedForAltitude(f.altitudeFt, cruiseKts);
            f.speedKts = f.targetSpeedKts;
        }

        // 数据标牌偏移到航向相反象限，减少遮挡轨迹线
        float oppRad = (f.headingDeg + 150.0f) * (SHADOW_DEMO_PI / 180.0f);
        f.labelAngleRad = std::atan2(-std::cos(oppRad), std::sin(oppRad));
        f.spawnAge = scatterInside ? 2.0f : 0.0f;

        if (scatterInside) {
            float hRad = f.headingDeg * (SHADOW_DEMO_PI / 180.0f);
            for (int k = 5; k >= 1; --k) {
                float stepNm = (f.speedKts / 3600.0f) * 14.0f * static_cast<float>(k);
                f.trailNm.push_back({ f.posNm.x - std::sin(hRad) * stepNm, f.posNm.y + std::cos(hRad) * stepNm });
            }
        }
        return f;
    }

    inline void AtcUpdateSimulation(DemoAtcRadarState& atc, float dt) {
        if (!atc.initialized) {
            atc.initialized = true;
            atc.flights.clear();
            atc.eventLog.clear();
            for (int i = 0; i < atc.targetFlights; ++i) {
                atc.flights.push_back(AtcSpawnFlight(atc, true));
            }
            atc.PushEvent(std::format("SYS: ATC Sector initialized with {} tracks", atc.targetFlights));
        }

        if (dt <= 0.0f) return;

        atc.sweepAngleDeg = std::fmod(atc.sweepAngleDeg + dt * 60.0f, 360.0f);

        // 1. 更新航班运动、高度与速度逻辑
        for (auto it = atc.flights.begin(); it != atc.flights.end(); ) {
            auto& f = *it;
            f.spawnAge += dt;

            const float simDt = dt * atc.timeScale;
            const float distNm = std::sqrt(f.posNm.x * f.posNm.x + f.posNm.y * f.posNm.y);

            // 高度变化
            if (f.altitudeFt < f.assignedAltFt) {
                f.altitudeFt = std::min(f.assignedAltFt, f.altitudeFt + static_cast<int>(std::round(f.verticalRateFpm * (simDt / 60.0f))));
                if (f.altitudeFt >= f.assignedAltFt) f.verticalRateFpm = 0.0f;
            }
            else if (f.altitudeFt > f.assignedAltFt) {
                f.altitudeFt = std::max(f.assignedAltFt, f.altitudeFt + static_cast<int>(std::round(f.verticalRateFpm * (simDt / 60.0f))));
                if (f.altitudeFt <= f.assignedAltFt) f.verticalRateFpm = 0.0f;
            }

            // 速度随高度层平滑调整
            const float desiredCruise = (f.category == 1) ? std::min(f.targetSpeedKts, 480.0f) : f.targetSpeedKts;
            float dynTargetSpd = AtcTargetSpeedForAltitude(f.altitudeFt, std::max(desiredCruise, f.speedKts));
            if (f.category == 1) {
                dynTargetSpd = std::min(dynTargetSpd, (distNm < 12.0f) ? 175.0f : ((distNm < 24.0f) ? 225.0f : dynTargetSpd));
            }
            const float spdDelta = dynTargetSpd - f.speedKts;
            const float maxSpdStep = 2.8f * simDt;
            f.speedKts += std::clamp(spdDelta, -maxSpdStep, maxSpdStep);

            // 位置推进
            const float hRad = f.headingDeg * (SHADOW_DEMO_PI / 180.0f);
            const float stepNm = (f.speedKts / 3600.0f) * simDt;
            f.posNm.x += std::sin(hRad) * stepNm;
            f.posNm.y -= std::cos(hRad) * stepNm;

            // 记录历史尾迹点
            f.trailTimer += dt;
            if (f.trailTimer >= 0.45f) {
                f.trailTimer = 0.0f;
                f.trailNm.push_back(f.posNm);
                if (f.trailNm.size() > 6) f.trailNm.pop_front();
            }

            // 销毁判断：离开雷达范围 或 进近航班降落抵达终端
            const float newDist = std::sqrt(f.posNm.x * f.posNm.x + f.posNm.y * f.posNm.y);
            if (f.category == 1 && newDist < 3.6f && f.altitudeFt <= 4400) {
                atc.landedTotal++;
                atc.PushEvent(std::format("ARR: {} ({}) landed {}", f.callsign, f.aircraftType, f.destination));
                it = atc.flights.erase(it);
                continue;
            }
            if (newDist > atc.rangeNm * 1.04f) {
                atc.exitedTotal++;
                atc.PushEvent(std::format("OUT: {} exited sector ({:.0f}deg)", f.callsign, f.headingDeg));
                it = atc.flights.erase(it);
                continue;
            }
            ++it;
        }

        // 2. STCA 短期冲突告警检测（水平 < 5 NM 且 垂直 < 1000 ft，跳过机场终端近距区）
        for (auto& f : atc.flights) f.alertConflict = false;
        for (size_t i = 0; i < atc.flights.size(); ++i) {
            auto& a = atc.flights[i];
            float dA = a.posNm.x * a.posNm.x + a.posNm.y * a.posNm.y;
            if (dA < 25.0f) continue;
            for (size_t j = i + 1; j < atc.flights.size(); ++j) {
                auto& b = atc.flights[j];
                float dB = b.posNm.x * b.posNm.x + b.posNm.y * b.posNm.y;
                if (dB < 25.0f) continue;
                float dx = a.posNm.x - b.posNm.x;
                float dy = a.posNm.y - b.posNm.y;
                if (dx * dx + dy * dy < 25.0f && std::abs(a.altitudeFt - b.altitudeFt) < 1000) {
                    a.alertConflict = true;
                    b.alertConflict = true;
                }
            }
        }

        // 3. 自动补充新航班（平稳错峰生成）
        if (static_cast<int>(atc.flights.size()) > atc.targetFlights) {
            atc.flights.resize(static_cast<size_t>(atc.targetFlights));
        }
        if (static_cast<int>(atc.flights.size()) < atc.targetFlights) {
            atc.spawnCooldown -= dt;
            if (atc.spawnCooldown <= 0.0f) {
                DemoAtcFlight nf = AtcSpawnFlight(atc, false);
                atc.spawnedTotal++;
                const char* tag = (nf.category == 1) ? "ARR" : (nf.category == 2 ? "DEP" : "OVF");
                atc.PushEvent(std::format("NEW: {} {} {}-{} FL{:03}", tag, nf.callsign, nf.origin, nf.destination, nf.assignedAltFt / 100));
                atc.flights.push_back(std::move(nf));
                atc.spawnCooldown = 0.35f + atc.NextRand01() * 0.65f;
            }
        }
    }

    inline void RenderDrawListRadars(DrawListAnimDemoState& anim, float dt) {
        const float t = static_cast<float>(anim.anim_time);
        ShadowDrawList* dl = Shadow::GetWindowDrawList();

        GuiContext* ctx = Shadow::GetCurrentContext();
        if (!ctx) return;

        // 顶部画布：3 种经典雷达样式
        {
            Vec2 rowPos = Shadow::GetCursorScreenPos();
            float rowW = std::max(300.f, ctx->WindowPos.x + ctx->WindowSize.x - Shadow::GetRightMargin() - rowPos.x);
            float rowH = 175.0f;
            Shadow::Dummy({ rowW, rowH });

            if (Shadow::IsRectVisible(rowPos, { rowW, rowH })) {
                dl->AddRectFilled(rowPos, { rowW, rowH }, Shadow::GetColor({ 0.015f, 0.025f, 0.045f, 0.92f }), 6.0f);
                dl->AddRect(rowPos, { rowW, rowH }, Shadow::GetColor(Shadow::GuiCol_Border), 1.0f, 6.0f);
                Shadow::PushClipRect(rowPos, { rowPos.x + rowW, rowPos.y + rowH });

                float colW = rowW / 3.0f;

                // 样式 A: 经典军用绿 PPI 扫描雷达
                {
                    Vec2 c = { rowPos.x + colW * 0.5f, rowPos.y + rowH * 0.5f - 8.0f };
                    float rMax = std::min(colW * 0.39f, rowH * 0.37f);
                    for (int ring = 1; ring <= 3; ++ring) {
                        dl->AddCircle(c, rMax * (static_cast<float>(ring) / 3.0f), Shadow::GetColor({ 0.15f, 0.85f, 0.45f, 0.30f }), 32, 1.0f);
                    }
                    dl->AddLine({ c.x - rMax, c.y }, { c.x + rMax, c.y }, Shadow::GetColor({ 0.15f, 0.85f, 0.45f, 0.22f }), 1.0f);
                    dl->AddLine({ c.x, c.y - rMax }, { c.x, c.y + rMax }, Shadow::GetColor({ 0.15f, 0.85f, 0.45f, 0.22f }), 1.0f);
                    for (int k = 0; k < 12; ++k) {
                        float a = static_cast<float>(k) / 12.0f * SHADOW_DEMO_TAU;
                        dl->AddLine({ c.x + std::cos(a) * (rMax - 4.f), c.y + std::sin(a) * (rMax - 4.f) },
                            { c.x + std::cos(a) * rMax, c.y + std::sin(a) * rMax }, Shadow::GetColor({ 0.2f, 0.9f, 0.5f, 0.45f }), 1.0f);
                    }

                    float sweepAng = t * 1.9f;
                    const int trailSlices = 14;
                    for (int sIdx = 0; sIdx < trailSlices; ++sIdx) {
                        float frac = static_cast<float>(sIdx) / static_cast<float>(trailSlices);
                        float a0 = sweepAng - (1.0f - frac) * 0.85f;
                        float a1 = a0 + 0.85f / static_cast<float>(trailSlices);
                        dl->AddPieFilled(c, rMax, a0, a1, Shadow::GetColor({ 0.15f, 0.95f, 0.45f, 0.24f * frac }), 1);
                    }
                    dl->AddLine(c, { c.x + std::cos(sweepAng) * rMax, c.y + std::sin(sweepAng) * rMax }, Shadow::GetColor({ 0.4f, 1.0f, 0.6f, 0.95f }), 2.0f);

                    const Vec2 blips[] = { { 0.45f, 0.65f },{ -0.55f, -0.35f },{ 0.25f, -0.72f },{ -0.30f, 0.55f },{ 0.68f, -0.18f } };
                    for (const auto& bp : blips) {
                        float bAng = std::atan2(bp.y, bp.x);
                        float diff = std::fmod(sweepAng - bAng + SHADOW_DEMO_TAU * 4.0f, SHADOW_DEMO_TAU);
                        float fade = std::clamp(1.0f - diff / 4.5f, 0.12f, 1.0f);
                        Vec2 p = { c.x + bp.x * rMax, c.y + bp.y * rMax };
                        if (fade > 0.65f) {
                            dl->AddCircle(p, 4.5f + (1.0f - fade) * 8.0f, Shadow::GetColor({ 0.35f, 1.0f, 0.55f, (fade - 0.6f) * 1.4f }), 12, 1.0f);
                        }
                        dl->AddCircleFilled(p, 2.6f + fade * 1.8f, Shadow::GetColor({ 0.35f, 1.0f, 0.55f, fade }));
                    }
                    const char* lbl = "Military PPI Scope";
                    dl->AddText({ c.x - Shadow::MeasureTextSize(lbl).x * 0.5f, rowPos.y + rowH - 22.0f }, Shadow::GetColor(Shadow::GuiCol_Text), lbl);
                }

                // 样式 B: 多普勒气象扇区扫描雷达
                {
                    Vec2 c = { rowPos.x + colW * 1.5f, rowPos.y + rowH - 36.0f };
                    float rMax = std::min(colW * 0.44f, rowH * 0.66f);
                    float leftAng = -SHADOW_DEMO_PI * 0.5f - 0.92f;
                    float rightAng = -SHADOW_DEMO_PI * 0.5f + 0.92f;

                    for (int ring = 1; ring <= 3; ++ring) {
                        dl->AddArc(c, rMax * (static_cast<float>(ring) / 3.0f), leftAng, rightAng, Shadow::GetColor({ 0.35f, 0.72f, 0.95f, 0.30f }), 1.0f, 20);
                    }
                    dl->AddLine(c, { c.x + std::cos(leftAng) * rMax, c.y + std::sin(leftAng) * rMax }, Shadow::GetColor({ 0.35f, 0.72f, 0.95f, 0.35f }), 1.0f);
                    dl->AddLine(c, { c.x + std::cos(rightAng) * rMax, c.y + std::sin(rightAng) * rMax }, Shadow::GetColor({ 0.35f, 0.72f, 0.95f, 0.35f }), 1.0f);

                    float scanAng = -SHADOW_DEMO_PI * 0.5f + std::sin(t * 1.55f) * 0.90f;
                    dl->AddPieFilled(c, rMax, scanAng - 0.14f, scanAng + 0.14f, Shadow::GetColor({ 0.30f, 0.85f, 1.0f, 0.14f }));
                    dl->AddLine(c, { c.x + std::cos(scanAng) * rMax, c.y + std::sin(scanAng) * rMax }, Shadow::GetColor({ 0.55f, 0.95f, 1.0f, 0.92f }), 1.8f);

                    // 缓慢移动的多普勒降水回波云团
                    struct CellSpec { float ox, oy, spd, rad; };
                    const CellSpec cells[] = {
                        { -0.28f, -0.58f,  0.18f, 18.0f },
                        { 0.22f, -0.72f, -0.14f, 15.0f },
                        { 0.02f, -0.42f,  0.11f, 12.0f }
                    };
                    for (const auto& cell : cells) {
                        float driftX = std::sin(t * cell.spd) * 14.0f;
                        Vec2 sp = { c.x + cell.ox * rMax + driftX, c.y + cell.oy * rMax };
                        float angCell = std::atan2(sp.y - c.y, sp.x - c.x);
                        float lit = std::clamp(1.0f - std::abs(angCell - scanAng) / 0.85f, 0.30f, 1.0f);
                        dl->AddCircleFilled(sp, cell.rad, Shadow::GetColor({ 0.15f, 0.78f, 0.45f, 0.28f * lit }));
                        dl->AddCircleFilled(sp, cell.rad * 0.65f, Shadow::GetColor({ 0.98f, 0.82f, 0.18f, 0.42f * lit }));
                        dl->AddCircleFilled(sp, cell.rad * 0.32f, Shadow::GetColor({ 1.0f, 0.25f, 0.25f, 0.58f * lit }));
                    }

                    const char* lbl = "Doppler Weather Sector";
                    dl->AddText({ c.x - Shadow::MeasureTextSize(lbl).x * 0.5f, rowPos.y + rowH - 22.0f }, Shadow::GetColor(Shadow::GuiCol_Text), lbl);
                }

                // 样式 C: 战术极坐标敌我识别雷达 (IFF)
                {
                    Vec2 c = { rowPos.x + colW * 2.5f, rowPos.y + rowH * 0.5f - 8.0f };
                    float rMax = std::min(colW * 0.39f, rowH * 0.37f);
                    dl->AddCircle(c, rMax, Shadow::GetColor({ 1.0f, 0.58f, 0.18f, 0.55f }), 32, 1.5f);
                    dl->AddCircle(c, rMax * 0.62f, Shadow::GetColor({ 1.0f, 0.58f, 0.18f, 0.28f }), 24, 1.0f);

                    float pulse = std::fmod(t * 0.7f, 1.0f);
                    dl->AddCircle(c, rMax * pulse, Shadow::GetColor({ 1.0f, 0.35f, 0.25f, (1.0f - pulse) * 0.45f }), 28, 1.2f);
                    dl->AddArc(c, rMax * 0.82f, t * 2.2f, t * 2.2f + 1.35f, Shadow::GetColor({ 1.0f, 0.65f, 0.20f, 0.85f }), 2.2f, 16);
                    dl->AddArc(c, rMax * 0.82f, -t * 1.7f + 2.0f, -t * 1.7f + 3.1f, Shadow::GetColor({ 0.30f, 0.85f, 1.0f, 0.75f }), 1.8f, 14);

                    // 己方中心三角
                    dl->AddTriangleFilled({ c.x, c.y - 5.f }, { c.x - 4.f, c.y + 4.f }, { c.x + 4.f, c.y + 4.f }, Shadow::GetColor({ 0.35f, 0.90f, 1.0f, 1.0f }));

                    // 敌对锁定目标
                    Vec2 foe = { c.x + std::cos(t * 0.65f) * (rMax * 0.56f), c.y + std::sin(t * 0.90f) * (rMax * 0.46f) };
                    dl->AddTriangleFilled({ foe.x, foe.y - 4.f }, { foe.x + 4.f, foe.y + 3.f }, { foe.x - 4.f, foe.y + 3.f }, Shadow::GetColor({ 1.0f, 0.25f, 0.28f, 1.0f }));
                    dl->AddRect({ foe.x - 7.f, foe.y - 7.f }, { 14.f, 14.f }, Shadow::GetColor({ 1.0f, 0.32f, 0.32f, 0.85f }), 1.2f);

                    // 友方目标
                    Vec2 ally1 = { c.x + std::cos(-t * 0.45f + 1.8f) * (rMax * 0.70f), c.y + std::sin(-t * 0.45f + 1.8f) * (rMax * 0.70f) };
                    dl->AddCircleFilled(ally1, 3.2f, Shadow::GetColor({ 0.25f, 0.92f, 1.0f, 1.0f }));
                    Vec2 neut = { c.x + std::cos(t * 0.35f + 3.8f) * (rMax * 0.42f), c.y + std::sin(t * 0.35f + 3.8f) * (rMax * 0.42f) };
                    dl->AddRectFilled({ neut.x - 2.5f, neut.y - 2.5f }, { 5.f, 5.f }, Shadow::GetColor({ 1.0f, 0.82f, 0.22f, 0.95f }));

                    const char* lbl = "Tactical IFF Polar";
                    dl->AddText({ c.x - Shadow::MeasureTextSize(lbl).x * 0.5f, rowPos.y + rowH - 22.0f }, Shadow::GetColor(Shadow::GuiCol_Text), lbl);
                }

                Shadow::PopClipRect();
            }
        }

        Shadow::Spacing();

        // ATC 空管雷达控制栏与超大自适应雷达画布
        auto& atc = anim.atc;
        AtcUpdateSimulation(atc, dt);

        Shadow::Text("ATC Airspace Scope Controls:");
        Shadow::Slider("Sim Speed (x)##AtcSpd", &atc.timeScale, 1.0f, 60.0f, 1.0f);
        Shadow::Slider("Radar Range (NM)##AtcRng", &atc.rangeNm, 40.0f, 160.0f, 10.0f);
        float tgtF = static_cast<float>(atc.targetFlights);
        Shadow::Slider("Target Tracks##AtcTgt", &tgtF, 8.0f, 36.0f, 1.0f);
        atc.targetFlights = std::clamp(static_cast<int>(std::round(tgtF)), 8, 36);

        Shadow::Checkbox("Data Blocks##AtcBlk", &atc.showDataBlocks);
        Shadow::SameLine(0.f, 14.f);
        Shadow::Checkbox("History Trails##AtcTrl", &atc.showTrails);
        Shadow::SameLine(0.f, 14.f);
        Shadow::Checkbox("Airways & Fixes##AtcAw", &atc.showAirways);
        Shadow::SameLine(0.f, 14.f);
        if (Shadow::Button("Reset Traffic##AtcRst")) {
            atc.initialized = false;
            atc.spawnedTotal = 0;
            atc.exitedTotal = 0;
            atc.landedTotal = 0;
            AtcUpdateSimulation(atc, 0.0f);
        }

        {
            Vec2 cPos = Shadow::GetCursorScreenPos();
            float availW = std::max(380.f, ctx->WindowPos.x + ctx->WindowSize.x - Shadow::GetRightMargin() - cPos.x);
            // 随窗口高度动态放大，确保呈现大型全景 ATC 管制雷达视野
            float atcH = std::clamp(ctx->WindowSize.y - 120.0f, 440.0f, 820.0f);
            Shadow::Dummy({ availW, atcH });

            if (!Shadow::IsRectVisible(cPos, { availW, atcH })) return;

            dl->AddRectFilled(cPos, { availW, atcH }, Shadow::GetColor({ 0.010f, 0.018f, 0.028f, 0.96f }), 6.0f);
            dl->AddRect(cPos, { availW, atcH }, Shadow::GetColor({ 0.14f, 0.42f, 0.36f, 0.85f }), 1.2f, 6.0f);
            Shadow::PushClipRect(cPos, { cPos.x + availW, cPos.y + atcH });

            Vec2 center = { cPos.x + availW * 0.5f, cPos.y + atcH * 0.5f };
            float radarR = std::min(availW * 0.47f, (atcH - 76.0f) * 0.49f);
            float pxPerNm = radarR / atc.rangeNm;

            auto NmToScreen = [&](Vec2 nm) -> Vec2 {
                return { center.x + nm.x * pxPerNm, center.y + nm.y * pxPerNm };
                };

            // 1. 雷达底盘范围圈与方位刻度盘
            dl->AddCircleFilled(center, radarR, Shadow::GetColor({ 0.012f, 0.028f, 0.032f, 0.92f }));
            for (int rIdx = 1; rIdx <= 4; ++rIdx) {
                float frac = static_cast<float>(rIdx) * 0.25f;
                float ringR = radarR * frac;
                dl->AddCircle(center, ringR, Shadow::GetColor({ 0.16f, 0.58f, 0.45f, rIdx == 4 ? 0.55f : 0.22f }), 64, rIdx == 4 ? 1.5f : 1.0f);
                std::string rTxt = std::format("{:.0f}", atc.rangeNm * frac);
                dl->AddText({ center.x + 4.f, center.y - ringR + 3.f }, Shadow::GetColor({ 0.28f, 0.72f, 0.58f, 0.55f }), rTxt);
            }

            // 十字基准线
            dl->AddLine({ center.x - radarR, center.y }, { center.x + radarR, center.y }, Shadow::GetColor({ 0.16f, 0.52f, 0.42f, 0.16f }), 1.0f);
            dl->AddLine({ center.x, center.y - radarR }, { center.x, center.y + radarR }, Shadow::GetColor({ 0.16f, 0.52f, 0.42f, 0.16f }), 1.0f);

            // 方位刻度（每 10°，每 30° 标注航向）
            for (int deg = 0; deg < 360; deg += 10) {
                float rad = static_cast<float>(deg) * (SHADOW_DEMO_PI / 180.0f);
                float sx = std::sin(rad);
                float sy = -std::cos(rad);
                bool major = (deg % 30 == 0);
                float tickIn = major ? (radarR - 9.f) : (radarR - 4.f);
                dl->AddLine({ center.x + sx * tickIn, center.y + sy * tickIn },
                    { center.x + sx * radarR, center.y + sy * radarR },
                    Shadow::GetColor({ 0.25f, 0.78f, 0.62f, major ? 0.62f : 0.30f }), 1.0f);
                if (major) {
                    std::string degStr = (deg == 0) ? "360" : std::format("{:03}", deg);
                    Vec2 ds = Shadow::MeasureTextSize(degStr);
                    dl->AddText({ center.x + sx * (radarR + 13.f) - ds.x * 0.5f, center.y + sy * (radarR + 13.f) - ds.y * 0.5f },
                        Shadow::GetColor({ 0.38f, 0.85f, 0.70f, 0.75f }), degStr);
                }
            }

            // 2. 航路与航路点 (Airways & Fixes)
            if (atc.showAirways) {
                struct FixDef { const char* name; float nx; float ny; };
                static constexpr FixDef fixes[] = {
                    { "ALPHA",  -0.48f, -0.45f },
                    { "BRAVO",   0.46f, -0.38f },
                    { "DELTA",   0.52f,  0.34f },
                    { "ECHO",   -0.42f,  0.46f },
                    { "HOTEL",   0.00f, -0.68f },
                    { "SIERRA",  0.06f,  0.66f },
                    { "TANGO",  -0.68f,  0.02f },
                    { "ZULU",    0.66f, -0.02f }
                };
                static constexpr int links[][2] = {
                    { 0, 4 },{ 4, 1 },{ 1, 7 },{ 7, 2 },
                    { 2, 5 },{ 5, 3 },{ 3, 6 },{ 6, 0 },
                    { 0, 2 },{ 1, 3 }
                };
                const Color awCol = Shadow::GetColor({ 0.18f, 0.45f, 0.56f, 0.25f });
                for (const auto& lk : links) {
                    Vec2 pA = { center.x + fixes[lk[0]].nx * radarR, center.y + fixes[lk[0]].ny * radarR };
                    Vec2 pB = { center.x + fixes[lk[1]].nx * radarR, center.y + fixes[lk[1]].ny * radarR };
                    dl->AddLine(pA, pB, awCol, 1.0f);
                }
                const Color fixCol = Shadow::GetColor({ 0.35f, 0.70f, 0.78f, 0.50f });
                for (const auto& fx : fixes) {
                    Vec2 fp = { center.x + fx.nx * radarR, center.y + fx.ny * radarR };
                    dl->AddTriangle({ fp.x, fp.y - 3.5f }, { fp.x + 3.2f, fp.y + 2.5f }, { fp.x - 3.2f, fp.y + 2.5f }, fixCol, 1.0f);
                    dl->AddText({ fp.x + 5.f, fp.y - 5.f }, Shadow::GetColor({ 0.35f, 0.68f, 0.76f, 0.45f }), fx.name);
                }
            }

            // 中心枢纽机场跑道示意 (RJTT)
            {
                dl->AddLine({ center.x - 9.f, center.y - 5.f }, { center.x + 9.f, center.y + 5.f }, Shadow::GetColor({ 0.65f, 0.92f, 0.85f, 0.80f }), 2.0f);
                dl->AddLine({ center.x - 6.f, center.y + 7.f }, { center.x + 6.f, center.y - 7.f }, Shadow::GetColor({ 0.65f, 0.92f, 0.85f, 0.80f }), 2.0f);
                dl->AddText({ center.x + 10.f, center.y + 6.f }, Shadow::GetColor({ 0.55f, 0.95f, 0.82f, 0.72f }), "RJTT");
            }

            // 3. 缓慢扫描线余辉
            {
                float swRad = (atc.sweepAngleDeg - 90.0f) * (SHADOW_DEMO_PI / 180.0f);
                dl->AddPieFilled(center, radarR, swRad - 0.32f, swRad, Shadow::GetColor({ 0.14f, 0.88f, 0.58f, 0.08f }));
                dl->AddLine(center, { center.x + std::cos(swRad) * radarR, center.y + std::sin(swRad) * radarR },
                    Shadow::GetColor({ 0.25f, 0.95f, 0.68f, 0.35f }), 1.2f);
            }

            // 4. 绘制所有动态航班目标、历史尾迹、速度预测矢量与数据标牌
            int cntOvf = 0, cntArr = 0, cntDep = 0, cntStca = 0;
            const DemoAtcFlight* hoveredFlight = nullptr;
            float bestHoverDistSq = 18.0f * 18.0f;
            const bool insideScope = Shadow::IsMouseHovering(cPos, { availW, atcH });

            for (const auto& f : atc.flights) {
                if (f.category == 0) cntOvf++;
                else if (f.category == 1) cntArr++;
                else cntDep++;
                if (f.alertConflict) cntStca++;

                Vec2 sp = NmToScreen(f.posNm);
                float fadeIn = std::clamp(f.spawnAge / 0.8f, 0.15f, 1.0f);

                // 按航类区分颜色：过境=绿色，进近=青色，离场=琥珀黄，冲突告警=闪烁红
                Color symCol = (f.category == 0) ? Color{ 0.28f, 0.98f, 0.58f, fadeIn }
                    : (f.category == 1 ? Color{ 0.30f, 0.88f, 1.0f, fadeIn }
                : Color{ 1.0f, 0.82f, 0.28f, fadeIn });
                if (f.alertConflict) {
                    float blink = 0.55f + 0.45f * std::sin(t * 10.0f);
                    symCol = { 1.0f, 0.25f, 0.28f, blink };
                    dl->AddCircle(sp, 10.5f + 3.5f * std::sin(t * 8.0f), Shadow::GetColor({ 1.0f, 0.25f, 0.28f, 0.80f * blink }), 20, 1.5f);
                }
                symCol = Shadow::GetColor(symCol);

                if (insideScope) {
                    float mx = ctx->MousePos.x - sp.x;
                    float my = ctx->MousePos.y - sp.y;
                    float md2 = mx * mx + my * my;
                    if (md2 < bestHoverDistSq) {
                        bestHoverDistSq = md2;
                        hoveredFlight = &f;
                    }
                }

                // 历史航迹点
                if (atc.showTrails && !f.trailNm.empty()) {
                    const size_t tn = f.trailNm.size();
                    for (size_t k = 0; k < tn; ++k) {
                        Vec2 tp = NmToScreen(f.trailNm[k]);
                        float tf = static_cast<float>(k + 1) / static_cast<float>(tn + 1);
                        dl->AddRectFilled({ tp.x - 1.2f, tp.y - 1.2f }, { 2.4f, 2.4f }, { symCol.r, symCol.g, symCol.b, symCol.a * (0.18f + 0.48f * tf) });
                    }
                }

                // 航向预测速度矢量线（约 2 分钟航程比例）
                float hRad = f.headingDeg * (SHADOW_DEMO_PI / 180.0f);
                float vecLenPx = std::clamp((f.speedKts / 500.0f) * 26.0f, 8.0f, 28.0f);
                dl->AddLine(sp, { sp.x + std::sin(hRad) * vecLenPx, sp.y - std::cos(hRad) * vecLenPx }, { symCol.r, symCol.g, symCol.b, symCol.a * 0.82f }, 1.2f);

                // 目标空心方框符号
                dl->AddRect({ sp.x - 3.5f, sp.y - 3.5f }, { 7.f, 7.f }, symCol, 1.2f);

                // 简洁双行 ATC 数据标牌
                if (atc.showDataBlocks) {
                    const char* trend = (f.verticalRateFpm > 100.f) ? "^" : (f.verticalRateFpm < -100.f ? "v" : "=");
                    std::string line1 = f.alertConflict ? std::format("{}!", f.callsign) : f.callsign;
                    std::string line2 = std::format("{:03}{} {:03}", f.altitudeFt / 100, trend, static_cast<int>(std::round(f.speedKts)));

                    float offDist = 16.0f;
                    Vec2 anchor = { sp.x + std::cos(f.labelAngleRad) * offDist, sp.y + std::sin(f.labelAngleRad) * offDist };
                    dl->AddLine({ sp.x + std::cos(f.labelAngleRad) * 5.0f, sp.y + std::sin(f.labelAngleRad) * 5.0f },
                        anchor, { symCol.r, symCol.g, symCol.b, symCol.a * 0.42f }, 1.0f);

                    float lineH = Shadow::MeasureTextSize("A").y;
                    float w1 = Shadow::MeasureTextSize(line1).x;
                    float w2 = Shadow::MeasureTextSize(line2).x;
                    float boxW = std::max(w1, w2) + 4.0f;
                    float boxX = (std::cos(f.labelAngleRad) < 0.0f) ? (anchor.x - boxW) : anchor.x;
                    float boxY = anchor.y - lineH * 0.9f;
                    boxX = std::clamp(boxX, cPos.x + 4.0f, cPos.x + availW - boxW - 4.0f);
                    boxY = std::clamp(boxY, cPos.y + 24.0f, cPos.y + atcH - lineH * 2.0f - 24.0f);

                    dl->AddRectFilled({ boxX - 1.f, boxY }, { boxW + 2.f, lineH * 1.92f }, Shadow::GetColor({ 0.01f, 0.02f, 0.03f, 0.62f }));
                    dl->AddText({ boxX + 1.f, boxY }, symCol, line1);
                    dl->AddText({ boxX + 1.f, boxY + lineH * 0.92f }, Shadow::GetColor({ symCol.r * 0.85f, symCol.g * 0.92f, symCol.b * 0.88f, symCol.a * 0.92f }), line2);
                }
            }

            if (hoveredFlight) {
                Vec2 hsp = NmToScreen(hoveredFlight->posNm);
                dl->AddCircle(hsp, 11.0f, Shadow::GetColor({ 1.0f, 1.0f, 1.0f, 0.92f }), 20, 1.5f);
            }

            // 5. 四角战术 HUD 信息与底部最新动态日志
            const Color hudCol = Shadow::GetColor({ 0.45f, 0.92f, 0.78f, 0.90f });
            const Color dimHudCol = Shadow::GetColor({ 0.35f, 0.68f, 0.60f, 0.72f });
            dl->AddText({ cPos.x + 12.f, cPos.y + 8.f }, hudCol,
                std::format("SHADOW ATC | HUB: RJTT | RNG: {:.0f} NM | SIM: {:.0f}x", atc.rangeNm, atc.timeScale));

            std::string statStr = std::format("TRK: {} | OVF: {} | ARR: {} | DEP: {} | STCA: {}",
                atc.flights.size(), cntOvf, cntArr, cntDep, cntStca);
            Vec2 stSz = Shadow::MeasureTextSize(statStr);
            dl->AddText({ cPos.x + availW - stSz.x - 12.f, cPos.y + 8.f },
                cntStca > 0 ? Shadow::GetColor({ 1.0f, 0.35f, 0.35f, 0.95f }) : hudCol, statStr);

            float lineH = Shadow::MeasureTextSize("A").y;
            for (size_t i = 0; i < atc.eventLog.size(); ++i) {
                dl->AddText({ cPos.x + 12.f, cPos.y + atcH - 10.f - lineH * static_cast<float>(i + 1) },
                    Shadow::GetColor({ 0.35f, 0.75f, 0.64f, 0.85f - static_cast<float>(i) * 0.18f }), atc.eventLog[i]);
            }

            std::string totStr = std::format("SPAWN: {} | EXIT: {} | LAND: {}", atc.spawnedTotal, atc.exitedTotal, atc.landedTotal);
            Vec2 totSz = Shadow::MeasureTextSize(totStr);
            dl->AddText({ cPos.x + availW - totSz.x - 12.f, cPos.y + atcH - lineH - 10.f }, dimHudCol, totStr);

            Shadow::PopClipRect();

            // 悬停航班详情提示框
            if (hoveredFlight) {
                const auto& hf = *hoveredFlight;
                const char* catName = (hf.category == 0) ? "Overflight" : (hf.category == 1 ? "Arrival (Descending)" : "Departure (Climbing)");
                Shadow::BeginTooltip();
                Shadow::TextColored(hf.alertConflict ? Color{ 1.f, 0.35f, 0.35f, 1.f } : Color{ 0.4f, 1.f, 0.75f, 1.f },
                    std::format("{} ({}) [{}]", hf.callsign, hf.flightNumber, hf.aircraftType));
                Shadow::Text(std::format("Route: {} -> {} | {}", hf.origin, hf.destination, catName));
                Shadow::Text(std::format("ALT: {} ft (Assigned {} ft) | V/S: {:+.0f} fpm", hf.altitudeFt, hf.assignedAltFt, hf.verticalRateFpm));
                Shadow::Text(std::format("GS: {:.0f} kts | HDG: {:03.0f} deg | SQK: {}", hf.speedKts, hf.headingDeg, hf.squawk));
                if (hf.alertConflict) {
                    Shadow::TextColored({ 1.f, 0.3f, 0.3f, 1.f }, "STCA CONFLICT ALERT (<5NM & <1000ft)");
                }
                Shadow::EndTooltip();
            }
        }
    }

    inline void RenderDrawListParticles(DrawListAnimDemoState& anim, float dt) {
        const float t = static_cast<float>(anim.anim_time);
        ShadowDrawList* dl = Shadow::GetWindowDrawList();

        GuiContext* ctx = Shadow::GetCurrentContext();
        if (!ctx) return;

        Shadow::Slider("Sim Speed##PartSpd", &anim.particle_speed, 0.2f, 2.5f, 0.05f);
        Shadow::Slider("Gravity##PartGrav", &anim.particle_gravity, -60.0f, 160.0f, 5.0f);
        Shadow::Checkbox("Mouse Interaction##PartMouse", &anim.particle_mouse_interact);
        Shadow::SameLine(0.f, 18.f);
        if (Shadow::Button("Respawn / Burst##PartRst")) {
            anim.particles_initialized = false;
            anim.particles_v2_init = false;
        }

        const float simDt = dt * anim.particle_speed;
        const float gap = 10.0f;
        float availW = std::max(300.f, ctx->WindowPos.x + ctx->WindowSize.x - Shadow::GetRightMargin() - Shadow::GetCursorScreenPos().x);
        float cellW = std::max(120.f, (availW - gap) * 0.5f);
        float cellH = 175.0f;

        if (!anim.particles_initialized) {
            anim.particles_initialized = true;
            anim.particles.clear();
            for (int i = 0; i < 30; ++i) {
                float ang = static_cast<float>(i) * 0.7f;
                float spd = 48.0f + static_cast<float>((i * 19) % 90);
                anim.particles.push_back({
                    { 25.0f + static_cast<float>((i * 23) % 160), 30.0f + static_cast<float>((i * 17) % 90) },
                    { std::cos(ang) * spd, std::sin(ang) * spd },
                    3.0f + static_cast<float>(i % 4),
                    static_cast<float>(i) / 30.0f
                    });
            }
        }

        if (!anim.particles_v2_init) {
            anim.particles_v2_init = true;
            anim.vortex_particles.clear();
            for (int i = 0; i < 56; ++i) {
                float a = (static_cast<float>(i) / 56.0f) * SHADOW_DEMO_TAU * 2.0f;
                float r = 18.0f + static_cast<float>(i % 14) * 4.5f;
                float tangSpd = 60.0f + static_cast<float>(i % 7) * 8.0f;
                anim.vortex_particles.push_back({
                    { cellW * 0.5f + std::cos(a) * r, cellH * 0.5f + std::sin(a) * r },
                    { -std::sin(a) * tangSpd, std::cos(a) * tangSpd },
                    2.0f + static_cast<float>(i % 3) * 0.8f,
                    static_cast<float>(i) / 56.0f
                    });
            }
            anim.fw_rockets.clear();
            anim.fw_sparks.clear();
            anim.fw_spawn_timer = 0.1f;

            anim.swarm_nodes.clear();
            for (int i = 0; i < 28; ++i) {
                float a = static_cast<float>(i) * 2.399f;
                float spd = 28.0f + static_cast<float>((i * 13) % 42);
                anim.swarm_nodes.push_back({
                    { 20.0f + static_cast<float>((i * 37) % static_cast<int>(std::max(40.f, cellW - 40.f))),
                      28.0f + static_cast<float>((i * 29) % static_cast<int>(std::max(40.f, cellH - 56.f))) },
                    { std::cos(a) * spd, std::sin(a) * spd },
                    static_cast<float>(i) / 28.0f
                    });
            }
        }

        // 第一行：重力弹跳盒 + 星系引力漩涡
        {
            Vec2 rowPos = Shadow::GetCursorScreenPos();
            Shadow::Dummy({ availW, cellH });

            Vec2 boxA = rowPos;
            Vec2 boxB = { rowPos.x + cellW + gap, rowPos.y };

            // 更新 1: 重力弹跳盒
            if (simDt > 0.0f) {
                bool hoverA = anim.particle_mouse_interact && Shadow::IsMouseHovering(boxA, { cellW, cellH });
                Vec2 mRelA = { ctx->MousePos.x - boxA.x, ctx->MousePos.y - boxA.y };
                for (auto& pt : anim.particles) {
                    pt.vel.y += anim.particle_gravity * simDt;
                    if (hoverA) {
                        float dx = pt.relPos.x - mRelA.x;
                        float dy = pt.relPos.y - mRelA.y;
                        float d2 = dx * dx + dy * dy;
                        if (d2 > 4.0f && d2 < 4200.0f) {
                            float invD = 1.0f / std::sqrt(d2);
                            float push = (1.0f - d2 / 4200.0f) * 380.0f * simDt;
                            pt.vel.x += dx * invD * push;
                            pt.vel.y += dy * invD * push;
                        }
                    }
                    pt.relPos.x += pt.vel.x * simDt;
                    pt.relPos.y += pt.vel.y * simDt;
                    if (pt.relPos.x < pt.radius) { pt.relPos.x = pt.radius; pt.vel.x = std::abs(pt.vel.x) * 0.96f; }
                    if (pt.relPos.x > cellW - pt.radius) { pt.relPos.x = cellW - pt.radius; pt.vel.x = -std::abs(pt.vel.x) * 0.96f; }
                    if (pt.relPos.y < 24.0f + pt.radius) { pt.relPos.y = 24.0f + pt.radius; pt.vel.y = std::abs(pt.vel.y) * 0.96f; }
                    if (pt.relPos.y > cellH - pt.radius) {
                        pt.relPos.y = cellH - pt.radius;
                        pt.vel.y = -std::abs(pt.vel.y) * 0.94f;
                        if (std::abs(pt.vel.y) < 35.0f && anim.particle_gravity > 5.0f) pt.vel.y = -110.0f;
                    }
                }
            }

            // 更新 2: 星系引力漩涡
            Vec2 attractorRel = { cellW * 0.5f, cellH * 0.54f };
            bool hoverB = anim.particle_mouse_interact && Shadow::IsMouseHovering(boxB, { cellW, cellH });
            if (hoverB) {
                attractorRel = { ctx->MousePos.x - boxB.x, ctx->MousePos.y - boxB.y };
            }
            if (simDt > 0.0f) {
                for (auto& vp : anim.vortex_particles) {
                    float dx = attractorRel.x - vp.relPos.x;
                    float dy = attractorRel.y - vp.relPos.y;
                    float distSq = dx * dx + dy * dy + 220.0f;
                    float dist = std::sqrt(distSq);
                    float pull = 68000.0f / distSq;
                    vp.vel.x += (dx / dist) * pull * simDt;
                    vp.vel.y += (dy / dist) * pull * simDt;
                    // 阻尼保持稳定螺旋轨道
                    float drag = std::max(0.0f, 1.0f - 0.14f * simDt);
                    vp.vel.x *= drag;
                    vp.vel.y *= drag;
                    // 轻柔切向推进避免塌缩到中心
                    vp.vel.x += (-dy / dist) * 18.0f * simDt;
                    vp.vel.y += (dx / dist) * 18.0f * simDt;
                    vp.relPos.x += vp.vel.x * simDt;
                    vp.relPos.y += vp.vel.y * simDt;
                }
            }

            if (Shadow::IsRectVisible(rowPos, { availW, cellH })) {
                // 绘制 1: 重力弹跳盒
                dl->AddRectFilled(boxA, { cellW, cellH }, Shadow::GetColor({ 0.015f, 0.025f, 0.045f, 0.92f }), 6.0f);
                dl->AddRect(boxA, { cellW, cellH }, Shadow::GetColor(Shadow::GuiCol_Border), 1.0f, 6.0f);
                Shadow::PushClipRect(boxA, { boxA.x + cellW, boxA.y + cellH });
                for (const auto& pt : anim.particles) {
                    Color c = Shadow::GetColor(DemoColorFromHSV(pt.hue + t * 0.12f, 0.85f, 1.0f, 0.92f));
                    Vec2 pAbs = { boxA.x + pt.relPos.x, boxA.y + pt.relPos.y };
                    dl->AddLine(pAbs, { pAbs.x - pt.vel.x * 0.045f, pAbs.y - pt.vel.y * 0.045f }, { c.r, c.g, c.b, c.a * 0.35f }, pt.radius * 0.9f);
                    dl->AddCircleFilled(pAbs, pt.radius, c);
                }
                dl->AddText({ boxA.x + 10.f, boxA.y + 7.f }, Shadow::GetColor(Shadow::GuiCol_TextHighlight), "Gravity Bounce (Hover Repel)");
                Shadow::PopClipRect();

                // 绘制 2: 星系引力漩涡
                dl->AddRectFilled(boxB, { cellW, cellH }, Shadow::GetColor({ 0.012f, 0.016f, 0.036f, 0.94f }), 6.0f);
                dl->AddRect(boxB, { cellW, cellH }, Shadow::GetColor(Shadow::GuiCol_Border), 1.0f, 6.0f);
                Shadow::PushClipRect(boxB, { boxB.x + cellW, boxB.y + cellH });
                Vec2 coreAbs = { boxB.x + attractorRel.x, boxB.y + attractorRel.y };
                dl->AddCircleFilled(coreAbs, 14.0f + 3.0f * std::sin(t * 4.0f), Shadow::GetColor({ 0.45f, 0.65f, 1.0f, 0.18f }));
                dl->AddCircleFilled(coreAbs, 5.5f, Shadow::GetColor({ 1.0f, 0.95f, 0.85f, 0.95f }));
                for (const auto& vp : anim.vortex_particles) {
                    float d = std::sqrt((vp.relPos.x - attractorRel.x) * (vp.relPos.x - attractorRel.x) + (vp.relPos.y - attractorRel.y) * (vp.relPos.y - attractorRel.y));
                    float hue = std::clamp(0.10f + d / 110.0f * 0.65f, 0.08f, 0.82f);
                    Color vc = Shadow::GetColor(DemoColorFromHSV(hue + t * 0.05f, 0.88f, 1.0f, 0.90f));
                    Vec2 pAbs = { boxB.x + vp.relPos.x, boxB.y + vp.relPos.y };
                    dl->AddLine(pAbs, { pAbs.x - vp.vel.x * 0.05f, pAbs.y - vp.vel.y * 0.05f }, { vc.r, vc.g, vc.b, vc.a * 0.32f }, 1.6f);
                    dl->AddCircleFilled(pAbs, vp.size, vc);
                }
                dl->AddText({ boxB.x + 10.f, boxB.y + 7.f }, Shadow::GetColor(Shadow::GuiCol_TextHighlight), "Galaxy Vortex (Hover Attract)");
                Shadow::PopClipRect();
            }
        }

        Shadow::Spacing();

        // 第二行：烟花火箭喷泉 + 磁力群聚星座网
        {
            Vec2 rowPos = Shadow::GetCursorScreenPos();
            Shadow::Dummy({ availW, cellH });

            Vec2 boxC = rowPos;
            Vec2 boxD = { rowPos.x + cellW + gap, rowPos.y };

            auto SpawnBurst = [&](Vec2 origin, float hue) {
                constexpr int count = 24;
                for (int i = 0; i < count; ++i) {
                    if (anim.fw_sparks.size() >= 190) break;
                    float a = (static_cast<float>(i) / static_cast<float>(count)) * SHADOW_DEMO_TAU + std::sin(t * 7.0f + static_cast<float>(i)) * 0.12f;
                    float spd = 55.0f + static_cast<float>((i * 23) % 55);
                    anim.fw_sparks.push_back({ origin,{ std::cos(a) * spd, std::sin(a) * spd }, 0.95f + static_cast<float>(i % 4) * 0.14f, 1.25f, hue + static_cast<float>(i % 3) * 0.04f });
                }
                };

            bool hoverC = Shadow::IsMouseHovering(boxC, { cellW, cellH });
            if (hoverC && ctx->MouseClicked) {
                SpawnBurst({ ctx->MousePos.x - boxC.x, ctx->MousePos.y - boxC.y }, std::fmod(t * 0.37f, 1.0f));
            }

            // 更新 3: 烟花火箭与爆炸火花
            if (simDt > 0.0f) {
                anim.fw_spawn_timer -= simDt;
                if (anim.fw_spawn_timer <= 0.0f && anim.fw_rockets.size() < 4) {
                    float rx = 28.0f + std::fmod(t * 83.7f + static_cast<float>(anim.fw_sparks.size()) * 17.3f, std::max(20.f, cellW - 56.f));
                    float vx = std::sin(t * 3.9f) * 32.0f;
                    float vy = -(128.0f + std::fmod(t * 47.0f, 38.0f));
                    anim.fw_rockets.push_back({ { rx, cellH - 6.0f },{ vx, vy }, 0.65f + std::fmod(t * 0.31f, 0.35f), std::fmod(t * 0.43f, 1.0f),{} });
                    anim.fw_spawn_timer = 0.68f;
                }

                for (auto it = anim.fw_rockets.begin(); it != anim.fw_rockets.end(); ) {
                    it->trail.push_back(it->relPos);
                    if (it->trail.size() > 7) it->trail.erase(it->trail.begin());
                    it->vel.y += 85.0f * simDt;
                    it->relPos.x += it->vel.x * simDt;
                    it->relPos.y += it->vel.y * simDt;
                    it->fuse -= simDt;
                    if (it->fuse <= 0.0f || it->vel.y >= -10.0f) {
                        SpawnBurst(it->relPos, it->hue);
                        it = anim.fw_rockets.erase(it);
                    }
                    else {
                        ++it;
                    }
                }

                for (auto it = anim.fw_sparks.begin(); it != anim.fw_sparks.end(); ) {
                    it->vel.y += 68.0f * simDt;
                    float drag = std::max(0.0f, 1.0f - 1.35f * simDt);
                    it->vel.x *= drag;
                    it->vel.y *= drag;
                    it->relPos.x += it->vel.x * simDt;
                    it->relPos.y += it->vel.y * simDt;
                    it->life -= simDt;
                    if (it->life <= 0.0f) it = anim.fw_sparks.erase(it);
                    else ++it;
                }
            }

            // 更新 4: 磁力群聚星座网
            bool hoverD = anim.particle_mouse_interact && Shadow::IsMouseHovering(boxD, { cellW, cellH });
            Vec2 mRelD = { ctx->MousePos.x - boxD.x, ctx->MousePos.y - boxD.y };
            if (simDt > 0.0f) {
                for (auto& nd : anim.swarm_nodes) {
                    if (hoverD) {
                        float dx = mRelD.x - nd.relPos.x;
                        float dy = mRelD.y - nd.relPos.y;
                        float d2 = dx * dx + dy * dy;
                        if (d2 > 25.0f && d2 < 9000.0f) {
                            float invD = 1.0f / std::sqrt(d2);
                            nd.vel.x += dx * invD * 95.0f * simDt;
                            nd.vel.y += dy * invD * 95.0f * simDt;
                        }
                    }
                    // 限速
                    float spd2 = nd.vel.x * nd.vel.x + nd.vel.y * nd.vel.y;
                    if (spd2 > 75.0f * 75.0f) {
                        float sc = 75.0f / std::sqrt(spd2);
                        nd.vel.x *= sc;
                        nd.vel.y *= sc;
                    }
                    nd.relPos.x += nd.vel.x * simDt;
                    nd.relPos.y += nd.vel.y * simDt;
                    if (nd.relPos.x < 6.0f) { nd.relPos.x = 6.0f; nd.vel.x = std::abs(nd.vel.x); }
                    if (nd.relPos.x > cellW - 6.0f) { nd.relPos.x = cellW - 6.0f; nd.vel.x = -std::abs(nd.vel.x); }
                    if (nd.relPos.y < 26.0f) { nd.relPos.y = 26.0f; nd.vel.y = std::abs(nd.vel.y); }
                    if (nd.relPos.y > cellH - 6.0f) { nd.relPos.y = cellH - 6.0f; nd.vel.y = -std::abs(nd.vel.y); }
                }
            }

            if (Shadow::IsRectVisible(rowPos, { availW, cellH })) {
                // 绘制 3: 烟花
                dl->AddRectFilled(boxC, { cellW, cellH }, Shadow::GetColor({ 0.012f, 0.016f, 0.032f, 0.94f }), 6.0f);
                dl->AddRect(boxC, { cellW, cellH }, Shadow::GetColor(Shadow::GuiCol_Border), 1.0f, 6.0f);
                Shadow::PushClipRect(boxC, { boxC.x + cellW, boxC.y + cellH });
                for (const auto& rk : anim.fw_rockets) {
                    Color rc = Shadow::GetColor(DemoColorFromHSV(rk.hue, 0.75f, 1.0f, 0.95f));
                    for (size_t k = 0; k < rk.trail.size(); ++k) {
                        float f = static_cast<float>(k + 1) / static_cast<float>(rk.trail.size() + 1);
                        dl->AddCircleFilled({ boxC.x + rk.trail[k].x, boxC.y + rk.trail[k].y }, 1.2f + f * 1.4f, { rc.r, rc.g, rc.b, rc.a * f * 0.55f });
                    }
                    dl->AddCircleFilled({ boxC.x + rk.relPos.x, boxC.y + rk.relPos.y }, 2.8f, Shadow::GetColor({ 1.f, 1.f, 0.9f, 1.f }));
                }
                for (const auto& sp : anim.fw_sparks) {
                    float a = std::clamp(sp.life / sp.maxLife, 0.0f, 1.0f);
                    Color sc = Shadow::GetColor(DemoColorFromHSV(sp.hue, 0.88f, 1.0f, a));
                    Vec2 pAbs = { boxC.x + sp.relPos.x, boxC.y + sp.relPos.y };
                    dl->AddLine(pAbs, { pAbs.x - sp.vel.x * 0.04f, pAbs.y - sp.vel.y * 0.04f }, { sc.r, sc.g, sc.b, sc.a * 0.45f }, 1.4f);
                    dl->AddCircleFilled(pAbs, 1.6f + a * 1.6f, sc);
                }
                dl->AddText({ boxC.x + 10.f, boxC.y + 7.f }, Shadow::GetColor(Shadow::GuiCol_TextHighlight), "Fireworks (Click to Burst)");
                Shadow::PopClipRect();

                // 绘制 4: 磁力群聚星座网
                dl->AddRectFilled(boxD, { cellW, cellH }, Shadow::GetColor({ 0.015f, 0.025f, 0.045f, 0.92f }), 6.0f);
                dl->AddRect(boxD, { cellW, cellH }, Shadow::GetColor(Shadow::GuiCol_Border), 1.0f, 6.0f);
                Shadow::PushClipRect(boxD, { boxD.x + cellW, boxD.y + cellH });
                constexpr float linkDist = 52.0f;
                constexpr float linkDistSq = linkDist * linkDist;
                for (size_t i = 0; i < anim.swarm_nodes.size(); ++i) {
                    const auto& a = anim.swarm_nodes[i];
                    Vec2 pa = { boxD.x + a.relPos.x, boxD.y + a.relPos.y };
                    for (size_t j = i + 1; j < anim.swarm_nodes.size(); ++j) {
                        const auto& b = anim.swarm_nodes[j];
                        float dx = a.relPos.x - b.relPos.x;
                        float dy = a.relPos.y - b.relPos.y;
                        float d2 = dx * dx + dy * dy;
                        if (d2 < linkDistSq) {
                            float f = 1.0f - std::sqrt(d2) / linkDist;
                            dl->AddLine(pa, { boxD.x + b.relPos.x, boxD.y + b.relPos.y }, Shadow::GetColor({ 0.35f, 0.85f, 1.0f, f * 0.58f }), 1.1f);
                        }
                    }
                    if (hoverD) {
                        float dx = a.relPos.x - mRelD.x;
                        float dy = a.relPos.y - mRelD.y;
                        float d2 = dx * dx + dy * dy;
                        if (d2 < linkDistSq * 1.4f) {
                            float f = 1.0f - std::sqrt(d2) / (linkDist * 1.18f);
                            dl->AddLine(pa, { boxD.x + mRelD.x, boxD.y + mRelD.y }, Shadow::GetColor({ 1.0f, 0.72f, 0.28f, std::max(0.f, f) * 0.65f }), 1.2f);
                        }
                    }
                    dl->AddCircleFilled(pa, 2.8f, Shadow::GetColor(DemoColorFromHSV(0.50f + a.hue * 0.30f + t * 0.05f, 0.82f, 1.0f, 0.95f)));
                }
                dl->AddText({ boxD.x + 10.f, boxD.y + 7.f }, Shadow::GetColor(Shadow::GuiCol_TextHighlight), "Constellation Swarm");
                Shadow::PopClipRect();
            }
        }
    }

    inline void RenderDrawListClocks(DrawListAnimDemoState& anim) {
        const float t = static_cast<float>(anim.anim_time);
        ShadowDrawList* dl = Shadow::GetWindowDrawList();

        GuiContext* ctx = Shadow::GetCurrentContext();
        if (!ctx) return;

        Shadow::Checkbox("Use Real System Time##ClkReal", &anim.clock_use_system_time);
        Shadow::SameLine(0.f, 18.f);
        Shadow::Checkbox("Smooth Sweep Seconds##ClkSwp", &anim.clock_smooth_seconds);

        int hour = 0, minute = 0, second = 0, millis = 0;
        if (anim.clock_use_system_time) {
#if defined(_WIN32)
            SYSTEMTIME st{};
            GetLocalTime(&st);
            hour = static_cast<int>(st.wHour);
            minute = static_cast<int>(st.wMinute);
            second = static_cast<int>(st.wSecond);
            millis = static_cast<int>(st.wMilliseconds);
#else
            double totalSec = std::fmod(anim.anim_time * 60.0 + 37230.0, 86400.0);
            hour = static_cast<int>(totalSec / 3600.0);
            minute = static_cast<int>(std::fmod(totalSec, 3600.0) / 60.0);
            second = static_cast<int>(std::fmod(totalSec, 60.0));
            millis = static_cast<int>((totalSec - std::floor(totalSec)) * 1000.0);
#endif
        }
        else {
            double totalSec = std::fmod(anim.anim_time * 120.0 + 37230.0, 86400.0);
            hour = static_cast<int>(totalSec / 3600.0);
            minute = static_cast<int>(std::fmod(totalSec, 3600.0) / 60.0);
            second = static_cast<int>(std::fmod(totalSec, 60.0));
            millis = static_cast<int>((totalSec - std::floor(totalSec)) * 1000.0);
        }

        const float secF = anim.clock_smooth_seconds ? (static_cast<float>(second) + static_cast<float>(millis) / 1000.0f) : static_cast<float>(second);
        const float minF = static_cast<float>(minute) + secF / 60.0f;
        const float hr12F = static_cast<float>(hour % 12) + minF / 60.0f;
        const float hr24F = static_cast<float>(hour) + minF / 60.0f;

        // 第一画布：经典模拟表 + 极坐标同心弧环表 + 二进制 BCD 矩阵表
        {
            Vec2 rowPos = Shadow::GetCursorScreenPos();
            float rowW = std::max(300.f, ctx->WindowPos.x + ctx->WindowSize.x - Shadow::GetRightMargin() - rowPos.x);
            float rowH = 178.0f;
            Shadow::Dummy({ rowW, rowH });

            if (Shadow::IsRectVisible(rowPos, { rowW, rowH })) {
                dl->AddRectFilled(rowPos, { rowW, rowH }, Shadow::GetColor({ 0.015f, 0.025f, 0.045f, 0.92f }), 6.0f);
                dl->AddRect(rowPos, { rowW, rowH }, Shadow::GetColor(Shadow::GuiCol_Border), 1.0f, 6.0f);
                Shadow::PushClipRect(rowPos, { rowPos.x + rowW, rowPos.y + rowH });

                float colW = rowW / 3.0f;

                // 样式 1: 经典机械模拟钟表
                {
                    Vec2 c = { rowPos.x + colW * 0.5f, rowPos.y + rowH * 0.5f - 8.0f };
                    float rClock = std::min(colW * 0.39f, rowH * 0.37f);
                    dl->AddCircleFilled(c, rClock, Shadow::GetColor({ 0.06f, 0.09f, 0.16f, 0.92f }));
                    dl->AddCircle(c, rClock, Shadow::GetColor(Shadow::GuiCol_Border), 40, 2.0f);
                    for (int h = 0; h < 60; ++h) {
                        float ang = static_cast<float>(h) / 60.0f * SHADOW_DEMO_TAU - SHADOW_DEMO_PI * 0.5f;
                        bool maj = (h % 5 == 0);
                        float inR = maj ? (rClock - 7.5f) : (rClock - 3.5f);
                        dl->AddLine({ c.x + std::cos(ang) * inR, c.y + std::sin(ang) * inR },
                            { c.x + std::cos(ang) * (rClock - 1.5f), c.y + std::sin(ang) * (rClock - 1.5f) },
                            Shadow::GetColor(maj ? Shadow::GuiCol_TextHighlight : Shadow::GuiCol_TextDisabled), maj ? 2.0f : 1.0f);
                    }
                    float hrA = (hr12F / 12.0f) * SHADOW_DEMO_TAU - SHADOW_DEMO_PI * 0.5f;
                    float minA = (minF / 60.0f) * SHADOW_DEMO_TAU - SHADOW_DEMO_PI * 0.5f;
                    float secA = (secF / 60.0f) * SHADOW_DEMO_TAU - SHADOW_DEMO_PI * 0.5f;
                    dl->AddLine(c, { c.x + std::cos(hrA) * (rClock * 0.48f), c.y + std::sin(hrA) * (rClock * 0.48f) }, Shadow::GetColor(Shadow::GuiCol_TextHighlight), 3.0f);
                    dl->AddLine(c, { c.x + std::cos(minA) * (rClock * 0.70f), c.y + std::sin(minA) * (rClock * 0.70f) }, Shadow::GetColor({ 0.45f, 0.85f, 1.0f, 1.0f }), 2.2f);
                    dl->AddLine({ c.x - std::cos(secA) * 9.f, c.y - std::sin(secA) * 9.f },
                        { c.x + std::cos(secA) * (rClock * 0.84f), c.y + std::sin(secA) * (rClock * 0.84f) }, Shadow::GetColor({ 1.0f, 0.35f, 0.38f, 1.0f }), 1.4f);
                    dl->AddCircleFilled(c, 3.6f, Shadow::GetColor({ 1.0f, 0.35f, 0.38f, 1.0f }));

                    const char* lbl = "Analog Mechanical";
                    dl->AddText({ c.x - Shadow::MeasureTextSize(lbl).x * 0.5f, rowPos.y + rowH - 22.0f }, Shadow::GetColor(Shadow::GuiCol_Text), lbl);
                }

                // 样式 2: 同心极坐标弧环表
                {
                    Vec2 c = { rowPos.x + colW * 1.5f, rowPos.y + rowH * 0.5f - 8.0f };
                    float rMax = std::min(colW * 0.40f, rowH * 0.38f);
                    const float startA = -SHADOW_DEMO_PI * 0.5f;

                    struct PolarRing { float r, frac; Color col; };
                    const PolarRing rings[] = {
                        { rMax,         secF / 60.0f,{ 0.25f, 0.92f, 1.00f, 0.95f } },
                        { rMax - 9.5f,  minF / 60.0f,{ 0.82f, 0.42f, 1.00f, 0.95f } },
                        { rMax - 19.0f, hr12F / 12.0f,{ 1.00f, 0.72f, 0.22f, 0.95f } }
                    };
                    for (const auto& rg : rings) {
                        if (rg.r <= 6.0f) continue;
                        dl->AddCircle(c, rg.r, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.08f }), 32, 6.0f);
                        float span = std::max(0.02f, rg.frac) * SHADOW_DEMO_TAU;
                        dl->AddArcFilled(c, rg.r - 3.0f, rg.r + 3.0f, startA, startA + span, Shadow::GetColor(rg.col), 32, ShadowDrawFlags_RoundCaps);
                    }

                    std::string hm = std::format("{:02}:{:02}", hour, minute);
                    Vec2 hmsz = Shadow::MeasureTextSize(hm);
                    dl->AddText({ c.x - hmsz.x * 0.5f, c.y - hmsz.y * 0.5f }, Shadow::GetColor(Shadow::GuiCol_TextHighlight), hm);

                    const char* lbl = "Polar Arc Clock";
                    dl->AddText({ c.x - Shadow::MeasureTextSize(lbl).x * 0.5f, rowPos.y + rowH - 22.0f }, Shadow::GetColor(Shadow::GuiCol_Text), lbl);
                }

                // 样式 3: 二进制 BCD 点阵表
                {
                    Vec2 centerC = { rowPos.x + colW * 2.5f, rowPos.y + rowH * 0.5f - 10.0f };
                    int digits[6] = { hour / 10, hour % 10, minute / 10, minute % 10, second / 10, second % 10 };
                    int maxBits[6] = { 2, 4, 3, 4, 3, 4 };
                    Color colColors[6] = {
                        { 0.30f, 0.88f, 1.0f, 1.0f },{ 0.30f, 0.88f, 1.0f, 1.0f },
                        { 0.80f, 0.48f, 1.0f, 1.0f },{ 0.80f, 0.48f, 1.0f, 1.0f },
                        { 0.25f, 0.96f, 0.60f, 1.0f },{ 0.25f, 0.96f, 0.60f, 1.0f }
                    };

                    float colStep = std::min(22.0f, (colW - 28.0f) / 6.6f);
                    float bitStep = 22.0f;
                    float dotR = std::min(7.0f, colStep * 0.34f);
                    float startX = centerC.x - colStep * 2.75f;
                    float baseY = centerC.y + bitStep * 1.4f;

                    for (int col = 0; col < 6; ++col) {
                        float gapOff = (col / 2) * (colStep * 0.28f);
                        float x = startX + static_cast<float>(col) * colStep + gapOff;
                        for (int bit = 0; bit < maxBits[col]; ++bit) {
                            bool on = ((digits[col] >> bit) & 1) != 0;
                            float y = baseY - static_cast<float>(bit) * bitStep;
                            if (on) {
                                Color bc = Shadow::GetColor(colColors[col]);
                                dl->AddCircleFilled({ x, y }, dotR + 2.2f, { bc.r, bc.g, bc.b, 0.25f });
                                dl->AddCircleFilled({ x, y }, dotR, bc);
                            }
                            else {
                                dl->AddCircleFilled({ x, y }, dotR * 0.88f, Shadow::GetColor({ 0.20f, 0.26f, 0.36f, 0.35f }));
                            }
                        }
                        std::string dStr = std::format("{}", digits[col]);
                        Vec2 dSz = Shadow::MeasureTextSize(dStr);
                        dl->AddText({ x - dSz.x * 0.5f, baseY + 12.0f }, Shadow::GetColor(Shadow::GuiCol_TextDisabled), dStr);
                    }

                    const char* lbl = "Binary BCD Clock";
                    dl->AddText({ centerC.x - Shadow::MeasureTextSize(lbl).x * 0.5f, rowPos.y + rowH - 22.0f }, Shadow::GetColor(Shadow::GuiCol_Text), lbl);
                }

                Shadow::PopClipRect();
            }
        }

        Shadow::Spacing();

        // 第二画布：赛博朋克 7 段 LED 数码管 + 24 小时日月天象地平线表
        {
            Vec2 rowPos = Shadow::GetCursorScreenPos();
            float rowW = std::max(300.f, ctx->WindowPos.x + ctx->WindowSize.x - Shadow::GetRightMargin() - rowPos.x);
            float rowH = 165.0f;
            Shadow::Dummy({ rowW, rowH });
            if (!Shadow::IsRectVisible(rowPos, { rowW, rowH })) return;

            dl->AddRectFilled(rowPos, { rowW, rowH }, Shadow::GetColor({ 0.015f, 0.025f, 0.045f, 0.92f }), 6.0f);
            dl->AddRect(rowPos, { rowW, rowH }, Shadow::GetColor(Shadow::GuiCol_Border), 1.0f, 6.0f);
            Shadow::PushClipRect(rowPos, { rowPos.x + rowW, rowPos.y + rowH });

            float halfW = rowW * 0.5f;

            // 样式 4: 赛博朋克 7 段 LED 数码管
            {
                static constexpr uint8_t segMasks[10] = {
                    0b0111111, 0b0000110, 0b1011011, 0b1001111, 0b1100110,
                    0b1101101, 0b1111101, 0b0000111, 0b1111111, 0b1101111
                };
                auto Draw7SegDigit = [&](Vec2 pos, float dw, float dh, int digit, Color onCol, Color offCol) {
                    const uint8_t mask = segMasks[std::clamp(digit, 0, 9)];
                    const float thick = std::max(2.6f, dw * 0.16f);
                    const float gap = 1.5f;
                    const float halfH = dh * 0.5f;
                    // a, b, c, d, e, f, g
                    dl->AddRectFilled({ pos.x + thick * 0.5f + gap, pos.y }, { dw - thick - gap * 2.f, thick }, (mask & (1 << 0)) ? onCol : offCol);
                    dl->AddRectFilled({ pos.x + dw - thick, pos.y + thick * 0.5f + gap }, { thick, halfH - thick * 0.5f - gap * 1.5f }, (mask & (1 << 1)) ? onCol : offCol);
                    dl->AddRectFilled({ pos.x + dw - thick, pos.y + halfH + gap * 0.5f }, { thick, halfH - thick * 0.5f - gap * 1.5f }, (mask & (1 << 2)) ? onCol : offCol);
                    dl->AddRectFilled({ pos.x + thick * 0.5f + gap, pos.y + dh - thick }, { dw - thick - gap * 2.f, thick }, (mask & (1 << 3)) ? onCol : offCol);
                    dl->AddRectFilled({ pos.x, pos.y + halfH + gap * 0.5f }, { thick, halfH - thick * 0.5f - gap * 1.5f }, (mask & (1 << 4)) ? onCol : offCol);
                    dl->AddRectFilled({ pos.x, pos.y + thick * 0.5f + gap }, { thick, halfH - thick * 0.5f - gap * 1.5f }, (mask & (1 << 5)) ? onCol : offCol);
                    dl->AddRectFilled({ pos.x + thick * 0.5f + gap, pos.y + halfH - thick * 0.5f }, { dw - thick - gap * 2.f, thick }, (mask & (1 << 6)) ? onCol : offCol);
                    };

                float segW = std::min(32.0f, (halfW - 76.0f) / 6.8f);
                float segH = segW * 1.85f;
                float digitGap = segW * 0.24f;
                float colonGap = segW * 0.42f;
                float totalW = segW * 6.0f + digitGap * 3.0f + colonGap * 2.0f;
                float sx = rowPos.x + (halfW - totalW) * 0.5f;
                float sy = rowPos.y + (rowH - 28.0f - segH) * 0.5f + 6.0f;

                int d[6] = { hour / 10, hour % 10, minute / 10, minute % 10, second / 10, second % 10 };
                Color ledOn = Shadow::GetColor({ 0.25f, 0.96f, 1.0f, 0.96f });
                Color ledOff = Shadow::GetColor({ 0.14f, 0.22f, 0.30f, 0.22f });
                Color colonCol = Shadow::GetColor({ 0.25f, 0.96f, 1.0f, (millis < 500) ? 0.95f : 0.20f });

                float curX = sx;
                for (int i = 0; i < 6; ++i) {
                    Draw7SegDigit({ curX, sy }, segW, segH, d[i], ledOn, ledOff);
                    curX += segW;
                    if (i == 1 || i == 3) {
                        float cx = curX + colonGap * 0.5f;
                        dl->AddCircleFilled({ cx, sy + segH * 0.32f }, 2.6f, colonCol);
                        dl->AddCircleFilled({ cx, sy + segH * 0.68f }, 2.6f, colonCol);
                        curX += colonGap;
                    }
                    else if (i < 5) {
                        curX += digitGap;
                    }
                }

                // 亚秒进度条
                float subFrac = static_cast<float>(millis) / 1000.0f;
                float barY = sy + segH + 14.0f;
                dl->AddRectFilled({ sx, barY }, { totalW, 3.0f }, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.08f }));
                dl->AddRectFilled({ sx, barY }, { totalW * subFrac, 3.0f }, Shadow::GetColor({ 0.30f, 0.92f, 1.0f, 0.90f }));

                const char* lbl = "7-Segment LED Digital";
                dl->AddText({ rowPos.x + halfW * 0.5f - Shadow::MeasureTextSize(lbl).x * 0.5f, rowPos.y + rowH - 22.0f }, Shadow::GetColor(Shadow::GuiCol_Text), lbl);
            }

            // 样式 5: 24 小时日月天象地平线表
            {
                dl->AddLine({ rowPos.x + halfW, rowPos.y + 8.f }, { rowPos.x + halfW, rowPos.y + rowH - 8.f }, Shadow::GetColor(Shadow::GuiCol_Separator), 1.0f);
                float ox = rowPos.x + halfW + 14.f;
                float ow = halfW - 28.f;
                float skyH = rowH - 42.f;
                float horizonY = rowPos.y + 10.f + skyH * 0.80f;

                bool isDay = (hr24F >= 6.0f && hr24F < 18.0f);
                Color skyCol = { 0.04f, 0.06f, 0.14f, 0.95f };
                const char* phaseTxt = "NIGHT";
                if (hr24F >= 5.0f && hr24F < 8.0f) {
                    skyCol = DemoLerpColor({ 0.06f, 0.07f, 0.16f, 0.95f }, { 0.28f, 0.20f, 0.24f, 0.95f }, (hr24F - 5.0f) / 3.0f);
                    phaseTxt = "DAWN";
                }
                else if (hr24F >= 8.0f && hr24F < 16.5f) {
                    skyCol = { 0.09f, 0.20f, 0.36f, 0.95f };
                    phaseTxt = "DAY";
                }
                else if (hr24F >= 16.5f && hr24F < 19.5f) {
                    skyCol = DemoLerpColor({ 0.30f, 0.18f, 0.16f, 0.95f }, { 0.05f, 0.06f, 0.14f, 0.95f }, (hr24F - 16.5f) / 3.0f);
                    phaseTxt = "DUSK";
                }

                dl->AddRectFilled({ ox, rowPos.y + 10.f }, { ow, skyH }, Shadow::GetColor(skyCol), 6.0f);

                // 夜晚闪烁星辰
                if (!isDay || hr24F < 7.0f || hr24F > 17.5f) {
                    for (int s = 0; s < 14; ++s) {
                        float fs = static_cast<float>(s);
                        float sx = ox + 12.f + std::fmod(fs * 47.3f, std::max(20.f, ow - 24.f));
                        float sy = rowPos.y + 18.f + std::fmod(fs * 29.1f, std::max(20.f, (horizonY - rowPos.y - 26.f)));
                        float twinkle = 0.25f + 0.70f * (0.5f + 0.5f * std::sin(t * 2.5f + fs * 1.9f));
                        dl->AddCircleFilled({ sx, sy }, (s % 3 == 0) ? 1.8f : 1.1f, Shadow::GetColor({ 0.90f, 0.95f, 1.0f, twinkle }));
                    }
                }

                Vec2 arcCenter = { ox + ow * 0.5f, horizonY };
                float arcR = std::min(ow * 0.40f, skyH * 0.62f);
                dl->AddArc(arcCenter, arcR, SHADOW_DEMO_PI, SHADOW_DEMO_TAU, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.20f }), 1.2f, 28);

                // 天体弧线位置
                float arcFrac = isDay ? ((hr24F - 6.0f) / 12.0f) : (((hr24F >= 18.0f) ? (hr24F - 18.0f) : (hr24F + 6.0f)) / 12.0f);
                float bodyAng = SHADOW_DEMO_PI + arcFrac * SHADOW_DEMO_PI;
                Vec2 bodyPos = { arcCenter.x + std::cos(bodyAng) * arcR, arcCenter.y + std::sin(bodyAng) * arcR };

                if (isDay) {
                    dl->AddCircleFilled(bodyPos, 15.0f, Shadow::GetColor({ 1.0f, 0.80f, 0.22f, 0.24f }));
                    dl->AddCircleFilled(bodyPos, 8.5f, Shadow::GetColor({ 1.0f, 0.86f, 0.32f, 1.0f }));
                    for (int r = 0; r < 8; ++r) {
                        float ra = t * 0.6f + static_cast<float>(r) / 8.0f * SHADOW_DEMO_TAU;
                        dl->AddLine({ bodyPos.x + std::cos(ra) * 11.f, bodyPos.y + std::sin(ra) * 11.f },
                            { bodyPos.x + std::cos(ra) * 14.5f, bodyPos.y + std::sin(ra) * 14.5f }, Shadow::GetColor({ 1.0f, 0.90f, 0.45f, 0.85f }), 1.4f);
                    }
                }
                else {
                    dl->AddCircleFilled(bodyPos, 13.0f, Shadow::GetColor({ 0.78f, 0.86f, 1.0f, 0.16f }));
                    dl->AddCircleFilled(bodyPos, 8.5f, Shadow::GetColor({ 0.92f, 0.94f, 1.0f, 0.96f }));
                    dl->AddCircleFilled({ bodyPos.x + 3.6f, bodyPos.y - 2.4f }, 7.2f, Shadow::GetColor(skyCol));
                }

                // 地平线与时段标签
                dl->AddLine({ ox, horizonY }, { ox + ow, horizonY }, Shadow::GetColor({ 0.45f, 0.68f, 0.82f, 0.65f }), 1.5f);
                std::string infoStr = std::format("{:02}:{:02}:{:02} | {}", hour, minute, second, phaseTxt);
                Vec2 iSz = Shadow::MeasureTextSize(infoStr);
                dl->AddText({ arcCenter.x - iSz.x * 0.5f, horizonY + 5.0f }, Shadow::GetColor(Shadow::GuiCol_TextHighlight), infoStr);

                const char* lbl = "Celestial Horizon Clock";
                dl->AddText({ rowPos.x + halfW + halfW * 0.5f - Shadow::MeasureTextSize(lbl).x * 0.5f, rowPos.y + rowH - 22.0f }, Shadow::GetColor(Shadow::GuiCol_Text), lbl);
            }

            Shadow::PopClipRect();
        }
    }

    inline void RenderDrawListBezierCurves(DrawListAnimDemoState& anim) {
        const float t = static_cast<float>(anim.anim_time);
        const float phase = anim.bezier_animate_ctrl ? t : 0.0f;
        const float evalT = anim.bezier_animate_ctrl ? (0.5f + 0.5f * std::sin(t * 1.25f)) : anim.bezier_t_manual;
        ShadowDrawList* dl = Shadow::GetWindowDrawList();

        GuiContext* ctx = Shadow::GetCurrentContext();
        if (!ctx) return;

        auto LerpPt = [](Vec2 a, Vec2 b, float u) -> Vec2 {
            return { a.x + (b.x - a.x) * u, a.y + (b.y - a.y) * u };
            };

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
            float availW = std::max(300.f, ctx->WindowPos.x + ctx->WindowSize.x - Shadow::GetRightMargin() - cPos.x);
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
                Vec2 p1 = { cPos.x + halfW * 0.28f + std::cos(phase * 1.35f) * 32.f, cPos.y + 32.f + std::sin(phase * 1.85f) * 18.f };
                Vec2 p2 = { cPos.x + halfW * 0.72f + std::sin(phase * 1.55f) * 32.f, cPos.y + cH - 28.f + std::cos(phase * 1.25f) * 18.f };

                dl->AddLine(p0, p1, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.22f }), 1.0f);
                dl->AddLine(p1, p2, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.16f }), 1.0f);
                dl->AddLine(p2, p3, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.22f }), 1.0f);

                std::vector<Vec2> bezierPts;
                std::vector<float> bezierParams;
                Shadow::TessellateBezierCubic(p0, p1, p2, p3, bezierPts, &bezierParams, Shadow::BEZIER_TESSELLATION_TOLERANCE, 3);
                std::vector<Color> bezierCols(bezierPts.size());
                for (size_t i = 0; i < bezierPts.size(); ++i) {
                    bezierCols[i] = Shadow::GetColor(DemoColorFromHSV(0.50f + bezierParams[i] * 0.22f, 0.85f, 1.0f));
                }
                dl->AddPolyline(bezierPts.data(), bezierCols.data(), static_cast<int>(bezierPts.size()), anim.bezier_thickness, ShadowDrawFlags_None);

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
                    std::format("Cubic De Casteljau (t={:.2f})", evalT));

                // 右半区：UI 节点编辑器连线（Node-Graph Cubic Wires + 信号脉冲流）
                dl->AddLine({ cPos.x + halfW, cPos.y + 8.f }, { cPos.x + halfW, cPos.y + cH - 8.f }, Shadow::GetColor(Shadow::GuiCol_Separator), 1.0f);
                float wireX0 = cPos.x + halfW + 24.f;
                float wireX1 = cPos.x + availW - 24.f;
                float wireSpan = std::max(40.f, wireX1 - wireX0);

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
                    DemoAddBezierCubic(dl, wp0, wp1, wp2, wp3, wireCol, anim.bezier_thickness);
                    dl->AddCircleFilled(wp0, 4.0f, wireCol);
                    dl->AddCircleFilled(wp3, 4.0f, wireCol);

                    float pulseT = std::fmod(t * w.speed + static_cast<float>(wIdx) * 0.33f, 1.0f);
                    for (int tr = 4; tr >= 0; --tr) {
                        float sampleT = std::clamp(pulseT - static_cast<float>(tr) * 0.028f, 0.0f, 1.0f);
                        Vec2 sp = DemoEvalBezierCubic(wp0, wp1, wp2, wp3, sampleT);
                        float alpha = (1.0f - static_cast<float>(tr) * 0.20f);
                        float rad = 4.6f - static_cast<float>(tr) * 0.65f;
                        dl->AddCircleFilled(sp, rad, Shadow::GetColor({ 1.0f, 1.0f, 1.0f, alpha }));
                    }
                }
                dl->AddText({ cPos.x + halfW + 14.f, cPos.y + 8.f }, Shadow::GetColor(Shadow::GuiCol_TextHighlight), "Node-Graph Cubic Wires");

                Shadow::PopClipRect();
            }
        }

        Shadow::Spacing();

        // 第二画布：二次贝塞尔构造与弦切包络（String-Art） + 二次贝塞尔极光丝带波浪
        {
            Vec2 cPos = Shadow::GetCursorScreenPos();
            float availW = std::max(300.f, ctx->WindowPos.x + ctx->WindowSize.x - Shadow::GetRightMargin() - cPos.x);
            float cH = 185.0f;
            Shadow::Dummy({ availW, cH });

            if (Shadow::IsRectVisible(cPos, { availW, cH })) {
                dl->AddRectFilled(cPos, { availW, cH }, Shadow::GetColor({ 0.015f, 0.025f, 0.045f, 0.90f }), 6.0f);
                dl->AddRect(cPos, { availW, cH }, Shadow::GetColor(Shadow::GuiCol_Border), 1.0f, 6.0f);
                Shadow::PushClipRect(cPos, { cPos.x + availW, cPos.y + cH });

                float halfW = availW * 0.5f;

                // 左半区：Quadratic Bezier + String-Art 弦切抛物线包络 + De Casteljau 构造
                {
                    Vec2 qp1 = { cPos.x + 24.f, cPos.y + cH - 28.f };
                    Vec2 qp3 = { cPos.x + halfW - 24.f, cPos.y + cH - 28.f };
                    Vec2 qp2 = {
                        cPos.x + halfW * 0.5f + std::sin(phase * 1.45f) * (halfW * 0.28f),
                        cPos.y + 38.f + std::cos(phase * 1.85f) * 16.f
                    };

                    constexpr int stringLines = 12;
                    for (int i = 1; i < stringLines; ++i) {
                        float s = static_cast<float>(i) / static_cast<float>(stringLines);
                        Vec2 a = LerpPt(qp1, qp2, s);
                        Vec2 b = LerpPt(qp2, qp3, s);
                        dl->AddLine(a, b, Shadow::GetColor(DemoColorFromHSV(0.06f + s * 0.44f, 0.72f, 0.92f, 0.22f)), 1.0f);
                    }

                    dl->AddLine(qp1, qp2, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.26f }), 1.0f);
                    dl->AddLine(qp2, qp3, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.26f }), 1.0f);

                    std::vector<Vec2> qPts;
                    std::vector<float> qParams;
                    Shadow::TessellateBezierQuadratic(qp1, qp2, qp3, qPts, &qParams, Shadow::BEZIER_TESSELLATION_TOLERANCE, 3);
                    std::vector<Color> qCols(qPts.size());
                    for (size_t i = 0; i < qPts.size(); ++i) {
                        qCols[i] = Shadow::GetColor(DemoColorFromHSV(0.06f + qParams[i] * 0.44f, 0.90f, 1.0f));
                    }
                    dl->AddPolyline(qPts.data(), qCols.data(), static_cast<int>(qPts.size()), anim.bezier_thickness, ShadowDrawFlags_None);

                    if (anim.bezier_show_decasteljau) {
                        Vec2 m1 = LerpPt(qp1, qp2, evalT);
                        Vec2 m2 = LerpPt(qp2, qp3, evalT);
                        dl->AddLine(m1, m2, Shadow::GetColor({ 0.35f, 1.0f, 0.90f, 0.85f }), 1.6f);
                        dl->AddCircleFilled(m1, 3.5f, Shadow::GetColor({ 0.35f, 1.0f, 0.90f, 1.0f }));
                        dl->AddCircleFilled(m2, 3.5f, Shadow::GetColor({ 0.35f, 1.0f, 0.90f, 1.0f }));
                    }

                    dl->AddCircleFilled(qp1, 4.5f, Shadow::GetColor({ 0.3f, 1.0f, 0.45f, 1.0f }));
                    dl->AddCircleFilled(qp2, 4.8f, Shadow::GetColor({ 1.0f, 0.65f, 0.2f, 1.0f }));
                    dl->AddCircleFilled(qp3, 4.5f, Shadow::GetColor({ 0.3f, 1.0f, 0.45f, 1.0f }));

                    Vec2 ptQ = DemoEvalBezierQuadratic(qp1, qp2, qp3, evalT);
                    dl->AddCircleFilled(ptQ, 7.2f, Shadow::GetColor({ 1.0f, 0.3f, 0.45f, 0.30f }));
                    dl->AddCircleFilled(ptQ, 4.5f, Shadow::GetColor({ 1.0f, 0.3f, 0.45f, 1.0f }));
                    dl->AddText({ cPos.x + 10.f, cPos.y + 8.f }, Shadow::GetColor(Shadow::GuiCol_TextHighlight),
                        std::format("Quadratic Envelope (t={:.2f})", evalT));
                }

                // 右半区：极光丝带波浪（多层二次贝塞尔柔光叠加）
                {
                    dl->AddLine({ cPos.x + halfW, cPos.y + 8.f }, { cPos.x + halfW, cPos.y + cH - 8.f }, Shadow::GetColor(Shadow::GuiCol_Separator), 1.0f);
                    float rx0 = cPos.x + halfW + 16.f;
                    float rx1 = cPos.x + availW - 16.f;
                    float rSpan = std::max(40.f, rx1 - rx0);
                    float midY = cPos.y + cH * 0.56f;

                    constexpr int waveCount = 6;
                    for (int w = 0; w < waveCount; ++w) {
                        float fw = static_cast<float>(w);
                        float frac = fw / static_cast<float>(waveCount - 1);
                        Vec2 wp1 = { rx0, midY + (frac - 0.5f) * 32.f + std::sin(t * 1.4f + fw * 0.7f) * 14.f };
                        Vec2 wp3 = { rx1, midY + (0.5f - frac) * 32.f + std::cos(t * 1.6f + fw * 0.9f) * 14.f };
                        Vec2 wp2 = {
                            rx0 + rSpan * (0.5f + 0.30f * std::sin(t * 1.15f + fw * 0.55f)),
                            midY + std::sin(t * 2.15f + fw * 0.85f) * (cH * 0.36f)
                        };

                        Color wc = Shadow::GetColor(DemoColorFromHSV(0.46f + frac * 0.32f + t * 0.04f, 0.82f, 1.0f, 0.88f));
                        DemoAddBezierQuadratic(dl, wp1, wp2, wp3, { wc.r, wc.g, wc.b, wc.a * 0.20f }, anim.bezier_thickness + 4.5f, 22);
                        DemoAddBezierQuadratic(dl, wp1, wp2, wp3, wc, std::max(1.2f, anim.bezier_thickness * 0.70f), 22);

                        if (w == 0 || w == waveCount - 1) {
                            float glideT = 0.5f + 0.5f * std::sin(t * (w == 0 ? 1.7f : -1.35f) + fw);
                            Vec2 bead = DemoEvalBezierQuadratic(wp1, wp2, wp3, glideT);
                            dl->AddCircleFilled(bead, 5.8f, Shadow::GetColor({ wc.r, wc.g, wc.b, 0.35f }));
                            dl->AddCircleFilled(bead, 3.0f, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.95f }));
                        }
                    }

                    dl->AddText({ cPos.x + halfW + 14.f, cPos.y + 8.f }, Shadow::GetColor(Shadow::GuiCol_TextHighlight), "Quadratic Aurora Ribbons");
                }

                Shadow::PopClipRect();
            }
        }

        Shadow::Spacing();

        // 第三画布：UI 三次贝塞尔缓动曲线对比 + 谐波莲花曼陀罗（三次 + 二次贝塞尔混合）
        {
            Vec2 cPos = Shadow::GetCursorScreenPos();
            float availW = std::max(300.f, ctx->WindowPos.x + ctx->WindowSize.x - Shadow::GetRightMargin() - cPos.x);
            float cH = 180.0f;
            Shadow::Dummy({ availW, cH });
            if (!Shadow::IsRectVisible(cPos, { availW, cH })) return;

            dl->AddRectFilled(cPos, { availW, cH }, Shadow::GetColor({ 0.015f, 0.025f, 0.045f, 0.90f }), 6.0f);
            dl->AddRect(cPos, { availW, cH }, Shadow::GetColor(Shadow::GuiCol_Border), 1.0f, 6.0f);
            Shadow::PushClipRect(cPos, { cPos.x + availW, cPos.y + cH });

            float halfW = availW * 0.5f;

            // 左半区：UI cubic-bezier 缓动曲线与往复运动对比
            {
                const EasingDef& ed = easingDefs[std::clamp(anim.bezier_easing_preset, 0, 3)];
                float boxSize = 90.0f;
                float gx = cPos.x + 18.f;
                float gy = cPos.y + 46.f;

                dl->AddRect({ gx, gy }, { boxSize, boxSize }, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.16f }), 1.0f);
                dl->AddLine({ gx, gy + boxSize }, { gx + boxSize, gy }, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.15f }), 1.0f);

                Vec2 ep0 = { gx, gy + boxSize };
                Vec2 ep1 = { gx + ed.x1 * boxSize, gy + (1.0f - ed.y1) * boxSize };
                Vec2 ep2 = { gx + ed.x2 * boxSize, gy + (1.0f - ed.y2) * boxSize };
                Vec2 ep3 = { gx + boxSize, gy };

                dl->AddLine(ep0, ep1, Shadow::GetColor({ 1.0f, 0.65f, 0.2f, 0.45f }), 1.0f);
                dl->AddLine(ep3, ep2, Shadow::GetColor({ 1.0f, 0.65f, 0.2f, 0.45f }), 1.0f);
                DemoAddBezierCubic(dl, ep0, ep1, ep2, ep3, Shadow::GetColor({ 0.35f, 0.90f, 1.0f, 1.0f }), anim.bezier_thickness);
                dl->AddCircleFilled(ep1, 3.5f, Shadow::GetColor({ 1.0f, 0.65f, 0.2f, 1.0f }));
                dl->AddCircleFilled(ep2, 3.5f, Shadow::GetColor({ 1.0f, 0.65f, 0.2f, 1.0f }));

                float cycle = std::fmod(t * 0.55f, 2.0f);
                float linT = (cycle <= 1.0f) ? cycle : (2.0f - cycle);
                float easeY = DemoEvalCubicBezierEasingY(ed.x1, ed.y1, ed.x2, ed.y2, linT);

                dl->AddCircleFilled({ gx + linT * boxSize, gy + (1.0f - easeY) * boxSize }, 4.5f, Shadow::GetColor({ 1.0f, 0.35f, 0.45f, 1.0f }));

                float trackX0 = gx + boxSize + 20.f;
                float trackW = std::max(40.f, (cPos.x + halfW - 14.f) - trackX0);
                float linTrackY = gy + 28.f;
                float easeTrackY = gy + 66.f;

                dl->AddText({ trackX0, linTrackY - 18.f }, Shadow::GetColor(Shadow::GuiCol_TextDisabled), "Linear");
                dl->AddLine({ trackX0, linTrackY }, { trackX0 + trackW, linTrackY }, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.20f }), 2.0f);
                dl->AddCircleFilled({ trackX0 + linT * trackW, linTrackY }, 5.5f, Shadow::GetColor({ 0.7f, 0.75f, 0.82f, 0.9f }));

                dl->AddText({ trackX0, easeTrackY - 18.f }, Shadow::GetColor(Shadow::GuiCol_TextHighlight), "Bezier Easing");
                dl->AddLine({ trackX0, easeTrackY }, { trackX0 + trackW, easeTrackY }, Shadow::GetColor({ 0.35f, 0.90f, 1.0f, 0.30f }), 2.0f);
                dl->AddCircleFilled({ trackX0 + easeY * trackW, easeTrackY }, 6.5f, Shadow::GetColor({ 1.0f, 0.35f, 0.45f, 1.0f }));

                dl->AddText({ cPos.x + 10.f, cPos.y + 8.f }, Shadow::GetColor(Shadow::GuiCol_TextHighlight), "Cubic Easing Motion");
            }

            // 右半区：谐波莲花曼陀罗（三次贝塞尔闭合花瓣 + 二次贝塞尔编织内环）
            {
                dl->AddLine({ cPos.x + halfW, cPos.y + 8.f }, { cPos.x + halfW, cPos.y + cH - 8.f }, Shadow::GetColor(Shadow::GuiCol_Separator), 1.0f);
                Vec2 mc = { cPos.x + halfW + halfW * 0.5f, cPos.y + cH * 0.5f + 8.f };
                float mRad = std::min(halfW * 0.35f, cH * 0.38f);

                constexpr int petals = 6;
                for (int i = 0; i < petals; ++i) {
                    float fi = static_cast<float>(i);
                    float baseAng = t * 0.45f + (fi / static_cast<float>(petals)) * SHADOW_DEMO_TAU;
                    float breathe = 0.80f + 0.22f * std::sin(t * 2.2f + fi * 1.05f);
                    float spread = 0.50f + 0.16f * std::cos(t * 1.7f + fi * 0.7f);
                    float reach = mRad * 1.38f * breathe;
                    Vec2 cp1 = { mc.x + std::cos(baseAng - spread) * reach, mc.y + std::sin(baseAng - spread) * reach };
                    Vec2 cp2 = { mc.x + std::cos(baseAng + spread) * reach, mc.y + std::sin(baseAng + spread) * reach };
                    Color pCol = Shadow::GetColor(DemoColorFromHSV(fi / static_cast<float>(petals) + t * 0.08f, 0.85f, 1.0f, 0.90f));

                    dl->AddBezierCubic(mc, cp1, cp2, mc, { pCol.r, pCol.g, pCol.b, pCol.a * 0.18f }, anim.bezier_thickness + 3.5f, 20, ShadowDrawFlags_Closed);
                    dl->AddBezierCubic(mc, cp1, cp2, mc, pCol, std::max(1.2f, anim.bezier_thickness * 0.68f), 20, ShadowDrawFlags_Closed);

                    Vec2 tip = DemoEvalBezierCubic(mc, cp1, cp2, mc, 0.5f);
                    dl->AddCircleFilled(tip, 2.6f, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.88f }));
                }

                float innerR = mRad * 0.56f;
                for (int i = 0; i < petals; ++i) {
                    float fi = static_cast<float>(i);
                    float stepA = SHADOW_DEMO_TAU / static_cast<float>(petals);
                    float angA = -t * 0.65f + fi * stepA;
                    float angB = angA + stepA;
                    float angM = angA + stepA * 0.5f;
                    Vec2 np1 = { mc.x + std::cos(angA) * innerR, mc.y + std::sin(angA) * innerR };
                    Vec2 np3 = { mc.x + std::cos(angB) * innerR, mc.y + std::sin(angB) * innerR };
                    float qPull = mRad * (0.16f + 0.82f * (0.5f + 0.5f * std::sin(t * 2.0f + fi * 0.5f)));
                    Vec2 np2 = { mc.x + std::cos(angM) * qPull, mc.y + std::sin(angM) * qPull };
                    Color qCol = Shadow::GetColor(DemoColorFromHSV(0.54f + fi * 0.06f - t * 0.1f, 0.78f, 1.0f, 0.90f));
                    dl->AddBezierQuadratic(np1, np2, np3, qCol, 1.6f, 16);
                }

                dl->AddCircleFilled(mc, 7.0f + 2.0f * std::sin(t * 3.5f), Shadow::GetColor({ 1.f, 0.95f, 0.8f, 0.28f }));
                dl->AddCircleFilled(mc, 3.8f, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.95f }));
                dl->AddText({ cPos.x + halfW + 14.f, cPos.y + 8.f }, Shadow::GetColor(Shadow::GuiCol_TextHighlight), "Harmonic Lotus (Cubic+Quad)");
            }

            Shadow::PopClipRect();
        }
    }

    inline void RenderDrawListSpectrum(DrawListAnimDemoState& anim) {
        const float t = static_cast<float>(anim.anim_time);
        ShadowDrawList* dl = Shadow::GetWindowDrawList();

        GuiContext* ctx = Shadow::GetCurrentContext();
        if (!ctx) return;

        Shadow::Checkbox("Mirror Symmetry##SpecMir", &anim.spectrum_mirror);
        Shadow::Slider("Intensity##SpecInt", &anim.spectrum_intensity, 0.2f, 1.8f, 0.05f);
        float barsF = static_cast<float>(anim.spectrum_bars);
        Shadow::Slider("Bar Count##SpecBars", &barsF, 12.0f, 40.0f, 2.0f);
        anim.spectrum_bars = std::clamp(static_cast<int>(std::round(barsF)), 12, 40);

        // 第一画布：经典渐变频谱柱（带峰值点与镜像反射） + 分段 LED 矩阵 VU 表
        {
            Vec2 cPos = Shadow::GetCursorScreenPos();
            float availW = std::max(300.f, ctx->WindowPos.x + ctx->WindowSize.x - Shadow::GetRightMargin() - cPos.x);
            float cH = 170.0f;
            Shadow::Dummy({ availW, cH });

            if (Shadow::IsRectVisible(cPos, { availW, cH })) {
                dl->AddRectFilled(cPos, { availW, cH }, Shadow::GetColor({ 0.015f, 0.025f, 0.045f, 0.90f }), 6.0f);
                dl->AddRect(cPos, { availW, cH }, Shadow::GetColor(Shadow::GuiCol_Border), 1.0f, 6.0f);
                Shadow::PushClipRect(cPos, { cPos.x + availW, cPos.y + cH });

                float halfW = availW * 0.5f;

                // 左半区：经典渐变频谱柱 + 峰值保持点
                {
                    float specX0 = cPos.x + 14.f;
                    float specW = halfW - 28.f;
                    const int bars = anim.spectrum_bars;
                    float barSlot = specW / static_cast<float>(bars);
                    float barW = std::max(2.5f, barSlot - 2.5f);

                    float baseY = cPos.y + cH - 12.f;
                    float maxH = cH - 44.f;
                    float midY = cPos.y + 32.f + (cH - 44.f) * 0.5f;
                    float maxHalfH = (cH - 44.f) * 0.48f;

                    if (anim.spectrum_mirror) {
                        dl->AddLine({ specX0, midY }, { specX0 + specW, midY }, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.14f }), 1.0f);
                    }
                    else {
                        dl->AddLine({ specX0, baseY }, { specX0 + specW, baseY }, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.14f }), 1.0f);
                    }

                    for (int b = 0; b < bars; ++b) {
                        float u = static_cast<float>(b) / static_cast<float>(std::max(1, bars - 1));
                        float amp = DemoSampleSpectrum(t, u, anim.spectrum_intensity);
                        float peak = std::max(amp, std::max(DemoSampleSpectrum(t - 0.14f, u, anim.spectrum_intensity), DemoSampleSpectrum(t - 0.28f, u, anim.spectrum_intensity)) * 0.96f);
                        float bx = specX0 + static_cast<float>(b) * barSlot;
                        Color bc = Shadow::GetColor(DemoColorFromHSV(0.58f - amp * 0.48f, 0.88f, 1.0f, 0.92f));

                        if (anim.spectrum_mirror) {
                            float bh = amp * maxHalfH;
                            float peakH = peak * maxHalfH;
                            dl->AddRectFilled({ bx, midY - bh }, { barW, bh }, bc, 2.0f, Shadow::ShadowDrawFlags_RoundCornersTop);
                            dl->AddRectFilled({ bx, midY + 1.5f }, { barW, bh * 0.65f }, { bc.r, bc.g, bc.b, bc.a * 0.30f }, 2.0f, Shadow::ShadowDrawFlags_RoundCornersBottom);
                            dl->AddRectFilled({ bx, midY - peakH - 3.5f }, { barW, 2.2f }, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.88f }));
                        }
                        else {
                            float bh = amp * maxH;
                            float peakH = peak * maxH;
                            dl->AddRectFilled({ bx, baseY - bh }, { barW, bh }, bc, 2.0f, Shadow::ShadowDrawFlags_RoundCornersTop);
                            dl->AddRectFilled({ bx, baseY - peakH - 3.5f }, { barW, 2.2f }, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.88f }));
                        }
                    }

                    dl->AddText({ cPos.x + 12.f, cPos.y + 8.f }, Shadow::GetColor(Shadow::GuiCol_TextHighlight), "Gradient Spectrum Bars");
                }

                // 右半区：分段 LED 矩阵 VU 表
                {
                    dl->AddLine({ cPos.x + halfW, cPos.y + 8.f }, { cPos.x + halfW, cPos.y + cH - 8.f }, Shadow::GetColor(Shadow::GuiCol_Separator), 1.0f);
                    float gridX0 = cPos.x + halfW + 14.f;
                    float gridY0 = cPos.y + 34.f;
                    float gridW = halfW - 28.f;
                    float gridH = cH - 46.f;

                    constexpr int cols = 14;
                    constexpr int rows = 10;
                    float cellW = gridW / static_cast<float>(cols);
                    float cellH = gridH / static_cast<float>(rows);
                    float brickW = std::max(3.0f, cellW - 3.0f);
                    float brickH = std::max(3.0f, cellH - 2.5f);

                    for (int c = 0; c < cols; ++c) {
                        float u = static_cast<float>(c) / static_cast<float>(cols - 1);
                        float amp = DemoSampleSpectrum(t + 0.06f, u, anim.spectrum_intensity);
                        float peak = std::max(amp, DemoSampleSpectrum(t - 0.16f, u, anim.spectrum_intensity) * 0.96f);
                        int litRows = std::clamp(static_cast<int>(std::round(amp * static_cast<float>(rows))), 1, rows);
                        int peakRow = std::clamp(static_cast<int>(std::round(peak * static_cast<float>(rows))) - 1, 0, rows - 1);
                        float bx = gridX0 + static_cast<float>(c) * cellW;

                        for (int r = 0; r < rows; ++r) {
                            float hFrac = static_cast<float>(r) / static_cast<float>(rows - 1);
                            float by = gridY0 + gridH - static_cast<float>(r + 1) * cellH;
                            Color ledCol = (hFrac < 0.55f)
                                ? DemoLerpColor({ 0.12f, 0.95f, 0.45f, 1.0f }, { 0.95f, 0.90f, 0.15f, 1.0f }, hFrac / 0.55f)
                                : DemoLerpColor({ 0.95f, 0.90f, 0.15f, 1.0f }, { 1.0f, 0.25f, 0.32f, 1.0f }, (hFrac - 0.55f) / 0.45f);

                            if (r < litRows) {
                                dl->AddRectFilled({ bx, by }, { brickW, brickH }, Shadow::GetColor({ ledCol.r, ledCol.g, ledCol.b, 0.92f }));
                            }
                            else if (r == peakRow) {
                                dl->AddRectFilled({ bx, by }, { brickW, brickH }, Shadow::GetColor({ 1.0f, 0.92f, 0.85f, 0.88f }));
                            }
                            else {
                                dl->AddRectFilled({ bx, by }, { brickW, brickH }, Shadow::GetColor({ 0.20f, 0.28f, 0.38f, 0.24f }));
                            }
                        }
                    }

                    dl->AddText({ cPos.x + halfW + 14.f, cPos.y + 8.f }, Shadow::GetColor(Shadow::GuiCol_TextHighlight), "LED Matrix VU-Meter");
                }

                Shadow::PopClipRect();
            }
        }

        Shadow::Spacing();

        // 第二画布：圆形径向脉冲声波环 + 多层柔光均衡波浪线
        {
            Vec2 cPos = Shadow::GetCursorScreenPos();
            float availW = std::max(300.f, ctx->WindowPos.x + ctx->WindowSize.x - Shadow::GetRightMargin() - cPos.x);
            float cH = 185.0f;
            Shadow::Dummy({ availW, cH });

            if (Shadow::IsRectVisible(cPos, { availW, cH })) {
                dl->AddRectFilled(cPos, { availW, cH }, Shadow::GetColor({ 0.015f, 0.025f, 0.045f, 0.90f }), 6.0f);
                dl->AddRect(cPos, { availW, cH }, Shadow::GetColor(Shadow::GuiCol_Border), 1.0f, 6.0f);
                Shadow::PushClipRect(cPos, { cPos.x + availW, cPos.y + cH });

                float halfW = availW * 0.5f;

                // 左半区：圆形径向脉冲声波环
                {
                    Vec2 rc = { cPos.x + halfW * 0.5f, cPos.y + cH * 0.5f + 8.f };
                    float bass = DemoSampleSpectrum(t, 0.05f, anim.spectrum_intensity);
                    float baseR = std::min(halfW * 0.22f, cH * 0.23f) + bass * 4.5f;

                    float waveFrac = std::fmod(t * 0.80f, 1.0f);
                    dl->AddCircle(rc, baseR + waveFrac * 34.0f, Shadow::GetColor({ 0.35f, 0.85f, 1.0f, (1.0f - waveFrac) * 0.28f }), 32, 1.4f);

                    constexpr int spokes = 32;
                    for (int s = 0; s < spokes; ++s) {
                        float ang = (static_cast<float>(s) / static_cast<float>(spokes)) * SHADOW_DEMO_TAU - SHADOW_DEMO_PI * 0.5f;
                        float symU = std::abs(static_cast<float>(s) - static_cast<float>(spokes) * 0.5f) / (static_cast<float>(spokes) * 0.5f);
                        float amp = DemoSampleSpectrum(t, symU, anim.spectrum_intensity);
                        float outLen = 4.0f + amp * 30.0f;
                        float inLen = anim.spectrum_mirror ? (amp * 9.0f) : 0.0f;
                        float ca = std::cos(ang);
                        float sa = std::sin(ang);
                        Vec2 p0 = { rc.x + ca * (baseR - inLen), rc.y + sa * (baseR - inLen) };
                        Vec2 p1 = { rc.x + ca * (baseR + outLen), rc.y + sa * (baseR + outLen) };
                        Color sCol = Shadow::GetColor(DemoColorFromHSV(symU * 0.65f + t * 0.12f, 0.88f, 1.0f, 0.95f));
                        dl->AddLine(p0, p1, sCol, 3.0f);
                    }

                    dl->AddCircleFilled(rc, std::max(4.0f, baseR - 2.0f), Shadow::GetColor({ 0.025f, 0.04f, 0.07f, 0.95f }));
                    dl->AddCircle(rc, baseR, Shadow::GetColor(DemoColorFromHSV(0.54f + t * 0.08f, 0.85f, 1.0f, 0.90f)), 32, 2.0f);
                    dl->AddCircleFilled(rc, 6.0f + bass * 6.0f, Shadow::GetColor({ 0.35f, 0.90f, 1.0f, 0.25f }));
                    dl->AddCircleFilled(rc, 3.8f + bass * 2.5f, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.92f }));

                    dl->AddText({ cPos.x + 12.f, cPos.y + 8.f }, Shadow::GetColor(Shadow::GuiCol_TextHighlight), "Radial Ring Spectrum");
                }

                // 右半区：多层柔光均衡波浪线
                {
                    dl->AddLine({ cPos.x + halfW, cPos.y + 8.f }, { cPos.x + halfW, cPos.y + cH - 8.f }, Shadow::GetColor(Shadow::GuiCol_Separator), 1.0f);
                    float wx0 = cPos.x + halfW + 14.f;
                    float wx1 = cPos.x + availW - 14.f;
                    float wSpan = std::max(40.f, wx1 - wx0);
                    float midY = cPos.y + cH * 0.56f;
                    float maxAmp = (cH - 46.f) * 0.48f;

                    dl->AddLine({ wx0, midY }, { wx1, midY }, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.12f }), 1.0f);

                    constexpr int segPts = 28;
                    std::vector<Vec2> wavePts(segPts);
                    struct WaveLayer { float phaseOff, hue, sign, scale; };
                    const WaveLayer layers[] = {
                        { 0.00f, 0.52f,  1.0f, 1.00f },
                        { 0.85f, 0.82f, -1.0f, 0.82f },
                        { 1.70f, 0.14f,  1.0f, 0.62f }
                    };

                    for (int lIdx = 0; lIdx < 3; ++lIdx) {
                        const auto& ly = layers[lIdx];
                        for (int i = 0; i < segPts; ++i) {
                            float u = static_cast<float>(i) / static_cast<float>(segPts - 1);
                            float env = std::pow(std::sin(u * SHADOW_DEMO_PI), 0.75f);
                            float amp = DemoSampleSpectrum(t + ly.phaseOff, u, anim.spectrum_intensity);
                            float osc = std::sin(u * 14.0f - t * (3.8f + static_cast<float>(lIdx) * 0.8f));
                            float dir = (lIdx == 1 && !anim.spectrum_mirror) ? 1.0f : ly.sign;
                            wavePts[static_cast<size_t>(i)] = {
                                wx0 + u * wSpan,
                                midY - dir * amp * env * maxAmp * ly.scale * (0.45f + 0.55f * osc)
                            };
                        }

                        if (lIdx == 0) {
                            for (int i = 2; i < segPts - 2; i += 2) {
                                const Vec2& pt = wavePts[static_cast<size_t>(i)];
                                dl->AddLine({ pt.x, midY }, pt, Shadow::GetColor({ 0.35f, 0.85f, 1.0f, 0.20f }), 1.0f);
                            }
                        }

                        Color wCol = Shadow::GetColor(DemoColorFromHSV(ly.hue + t * 0.05f, 0.88f, 1.0f, 0.92f));
                        dl->AddPolyline(wavePts.data(), segPts, { wCol.r, wCol.g, wCol.b, wCol.a * 0.22f }, 5.0f, ShadowDrawFlags_None);
                        dl->AddPolyline(wavePts.data(), segPts, wCol, 1.8f, ShadowDrawFlags_None);
                    }

                    dl->AddText({ cPos.x + halfW + 14.f, cPos.y + 8.f }, Shadow::GetColor(Shadow::GuiCol_TextHighlight), "Layered Wave Ribbons");
                }

                Shadow::PopClipRect();
            }
        }

        Shadow::Spacing();

        // 第三画布：全宽镜像胶囊波形 + 地平线环境波与上浮微粒
        {
            Vec2 cPos = Shadow::GetCursorScreenPos();
            float availW = std::max(300.f, ctx->WindowPos.x + ctx->WindowSize.x - Shadow::GetRightMargin() - cPos.x);
            float cH = 165.0f;
            Shadow::Dummy({ availW, cH });
            if (!Shadow::IsRectVisible(cPos, { availW, cH })) return;

            dl->AddRectFilled(cPos, { availW, cH }, Shadow::GetColor({ 0.015f, 0.025f, 0.045f, 0.90f }), 6.0f);
            dl->AddRect(cPos, { availW, cH }, Shadow::GetColor(Shadow::GuiCol_Border), 1.0f, 6.0f);
            Shadow::PushClipRect(cPos, { cPos.x + availW, cPos.y + cH });

            float padX = 20.f;
            float areaX0 = cPos.x + padX;
            float areaW = std::max(60.f, availW - padX * 2.f);
            float midY = cPos.y + 28.f + (cH - 36.f) * 0.5f;
            float baseY = cPos.y + cH - 16.f;
            float maxHalfH = (cH - 46.f) * 0.48f;

            // 背景柔和地平线波浪
            {
                constexpr int bgPtsCount = 28;
                std::vector<Vec2> bgPts(bgPtsCount);
                for (int i = 0; i < bgPtsCount; ++i) {
                    float u = static_cast<float>(i) / static_cast<float>(bgPtsCount - 1);
                    float env = std::sin(u * SHADOW_DEMO_PI);
                    float w = std::sin(u * 12.0f - t * 2.6f) * 0.6f + std::cos(u * 7.0f + t * 1.9f) * 0.4f;
                    bgPts[static_cast<size_t>(i)] = { areaX0 + u * areaW, (anim.spectrum_mirror ? midY : baseY) + w * env * 22.0f };
                }
                dl->AddPolyline(bgPts.data(), bgPtsCount, Shadow::GetColor({ 0.35f, 0.72f, 1.0f, 0.22f }), 4.0f, ShadowDrawFlags_None);
            }

            const int capsules = anim.spectrum_bars;
            float slot = areaW / static_cast<float>(capsules);
            float capW = std::max(3.5f, slot * 0.56f);

            for (int i = 0; i < capsules; ++i) {
                float u = static_cast<float>(i) / static_cast<float>(std::max(1, capsules - 1));
                float centerSymU = std::abs(u - 0.5f) * 2.0f;
                float win = std::pow(std::max(0.0f, std::sin(u * SHADOW_DEMO_PI)), 0.70f);
                float amp = DemoSampleSpectrum(t * 1.15f, centerSymU, anim.spectrum_intensity);
                float cx = areaX0 + (static_cast<float>(i) + 0.5f) * slot - capW * 0.5f;
                Color cc = Shadow::GetColor(DemoColorFromHSV(0.52f + u * 0.34f + t * 0.05f, 0.86f, 1.0f, 0.94f));

                if (anim.spectrum_mirror) {
                    float halfH = std::max(capW * 0.5f, (0.14f + 0.86f * amp) * win * maxHalfH);
                    dl->AddRectFilled({ cx, midY - halfH }, { capW, halfH * 2.0f }, cc, capW * 0.5f);
                    dl->AddRectFilled({ cx + capW * 0.22f, midY - halfH * 0.45f }, { std::max(1.0f, capW * 0.56f), halfH * 0.90f }, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.22f }), capW * 0.28f);
                }
                else {
                    float h = std::max(capW * 0.5f, (0.14f + 0.86f * amp) * win * (cH - 50.f));
                    dl->AddRectFilled({ cx, baseY - h }, { capW, h }, cc, capW * 0.5f);
                }
            }

            // 上浮微粒（纯确定性计算，零状态开销）
            for (int p = 0; p < 8; ++p) {
                float fp = static_cast<float>(p);
                float life = std::fmod(t * (0.45f + 0.12f * std::fmod(fp * 1.7f, 1.0f)) + fp * 0.19f, 1.0f);
                float u = 0.18f + 0.64f * std::fmod(fp * 0.37f + std::sin(t * 0.4f + fp) * 0.08f + 1.0f, 1.0f);
                float px = areaX0 + u * areaW;
                float py = (anim.spectrum_mirror ? midY : baseY) - life * (cH * 0.45f);
                float alpha = std::sin(life * SHADOW_DEMO_PI) * 0.75f;
                dl->AddCircleFilled({ px, py }, 1.6f + (1.0f - life) * 1.8f, Shadow::GetColor({ 0.80f, 0.95f, 1.0f, alpha }));
            }

            dl->AddText({ cPos.x + 12.f, cPos.y + 8.f }, Shadow::GetColor(Shadow::GuiCol_TextHighlight), "Symmetrical Capsule Waveform");
            Shadow::PopClipRect();
        }
    }

    inline void RenderDrawListInteractiveCanvas(DrawListAnimDemoState& anim) {
        ShadowDrawList* dl = Shadow::GetWindowDrawList();

        GuiContext* ctx = Shadow::GetCurrentContext();
        if (!ctx) return;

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
        float availW = std::max(260.f, ctx->WindowPos.x + ctx->WindowSize.x - Shadow::GetRightMargin() - canvPos.x);
        float canvH = 200.0f;
        Shadow::Dummy({ availW, canvH });

        bool hovered = Shadow::IsMouseHovering(canvPos, { availW, canvH });
        if (hovered && ctx->MouseDown) {
            // 阻止拖拽画布时触发窗口整体移动
            ctx->IsDragging = false;
            Vec2 rel = { ctx->MousePos.x - canvPos.x, ctx->MousePos.y - canvPos.y };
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
        else if (!ctx->MouseDown) {
            anim.canvas_is_drawing = false;
        }

        if (hovered && ctx->RightMouseClicked) {
            if (!anim.canvas_strokes.empty()) {
                anim.canvas_strokes.pop_back();
            }
        }

        if (!Shadow::IsRectVisible(canvPos, { availW, canvH })) return;

        dl->AddRectFilled(canvPos, { availW, canvH }, Shadow::GetColor({ 0.015f, 0.02f, 0.035f, 0.95f }), 6.0f);
        if (anim.canvas_show_grid) {
            dl->AddGrid(canvPos, { availW, canvH }, 20.0f, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.07f }), 1.0f);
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
        GuiContext* ctx = Shadow::GetCurrentContext();
        DemoWindowState* demo = GetCurrentDemoState();
        if (!ctx || !demo || !demo->show_drawlist_anim_window) return;

        auto& anim = demo->drawlist_anim;
        const float dt = anim.anim_paused ? 0.0f : std::clamp(static_cast<float>(ctx->DeltaTime), 0.0f, 0.05f) * anim.anim_speed;
        anim.anim_time += static_cast<double>(dt);

        Shadow::Vec2 screen_size = Shadow::GetIO().DisplaySize;
        Shadow::SetNextWindowPos({ screen_size.x * 0.48f, screen_size.y * 0.06f }, Shadow::ShadowCond_Once);
        Shadow::SetNextWindowSize({ 680.0f, 700.0f }, Shadow::ShadowCond_Once);

        if (Shadow::Begin("DrawList Animations & Canvas##DLAnimWindow")) {
            Shadow::Checkbox("Pause Animations##DLAnimPause", &anim.anim_paused);
            Shadow::SameLine(0.f, 20.f);
            if (Shadow::Button("Close##DLAnimClose")) {
                demo->show_drawlist_anim_window = false;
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

            if (Shadow::TreeNode("3. Radar Systems & ATC Scope##DLAnimRadar")) {
                RenderDrawListRadars(anim, dt);
            }
            Shadow::TreePop();

            if (Shadow::TreeNode("4. Particle Simulations##DLAnimParticles")) {
                RenderDrawListParticles(anim, dt);
            }
            Shadow::TreePop();

            if (Shadow::TreeNode("5. Creative Clocks & Timepieces##DLAnimClocks")) {
                RenderDrawListClocks(anim);
            }
            Shadow::TreePop();

            if (Shadow::TreeNode("6. Bezier Curves (Cubic & Quadratic)##DLBezier")) {
                RenderDrawListBezierCurves(anim);
            }
            Shadow::TreePop();

            if (Shadow::TreeNode("7. Audio Spectrum Visualizers##DLSpectrum")) {
                RenderDrawListSpectrum(anim);
            }
            Shadow::TreePop();

            if (Shadow::TreeNode("8. Paint Canvas##DLCanvas")) {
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
        GuiContext* ctx = Shadow::GetCurrentContext();
        DemoWindowState* demo = GetCurrentDemoState();
        if (!ctx || !demo || !demo->show_perf_window) return;

        auto& perf = demo->perf_panel;
        SampleCpuPerformance(perf);

        Shadow::Vec2 screen_size = Shadow::GetIO().DisplaySize;
        Shadow::SetNextWindowPos({ screen_size.x * 0.45f, screen_size.y * 0.05f }, Shadow::ShadowCond_Once);
        Shadow::SetNextWindowSize({ 680.0f, 700.0f }, Shadow::ShadowCond_Once);

        if (Shadow::Begin("Performance - CPU##PerfWindow")) {
            ShadowDrawList* dl = Shadow::GetWindowDrawList();
            ShadowFont font = !ctx->FontStack.empty() ? ctx->FontStack.back().Font : ctx->DefaultFont;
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
                demo->show_perf_window = false;
            }
            Shadow::Separator();

            const float rightMargin = Shadow::GetRightMargin();
            const float availW = std::max(360.0f, ctx->WindowPos.x + ctx->WindowSize.x - rightMargin - Shadow::GetCursorScreenPos().x);

            // 1. CPU 标题行：左侧大号 "CPU"，右侧 CPU 型号名称
            {
                Vec2 hdrPos = Shadow::GetCursorScreenPos();
                const float titleScale = 1.65f;
                Vec2 cpuTitleSz = ctx->TextSizeFn && font ? ctx->TextSizeFn(font, titleScale, false, "CPU") : Vec2{ 48.f, 30.f };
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
                const float kpiH = (ctx->TextSizeFn && font) ? ctx->TextSizeFn(font, kpiScale, false, "0").y : (lblH * kpiScale);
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

    inline void RenderDrawListChannelsDemo() {
        ShadowDrawList* dl = Shadow::GetWindowDrawList();
        const Vec2 startPos = Shadow::GetCursorScreenPos();

        GuiContext* ctx = Shadow::GetCurrentContext();
        if (!ctx) return;

        const float rightX = ctx->WindowPos.x + ctx->WindowSize.x - Shadow::GetRightMargin();
        const float availW = std::max(240.0f, rightX - startPos.x);
        const float gap = 12.0f;
        const bool twoCols = (availW >= 500.0f);
        const float panelW = twoCols ? ((availW - gap) * 0.5f) : availW;
        const float lineH = std::max(14.0f, Shadow::MeasureTextSize("A").y);
        const float hdrH = lineH + 10.0f;
        const float bodyH = std::clamp(panelW * 0.44f, 125.0f, 175.0f);
        const float panelH = hdrH + bodyH;
        const float totalH = twoCols ? panelH : (panelH * 2.0f + gap);

        Shadow::Dummy({ availW, totalH });
        if (!Shadow::IsRectVisible(startPos, { availW, totalH })) return;

        const Vec2 pA = startPos;
        const Vec2 pB = twoCols ? Vec2{ startPos.x + panelW + gap, startPos.y } : Vec2{ startPos.x, startPos.y + panelH + gap };

        // 面板 1：3 通道逆序提交（Ch2 -> Ch1 -> Ch0），合并后依然严格按 Ch0 < Ch1 < Ch2 叠放
        if (Shadow::IsRectVisible(pA, { panelW, panelH })) {
            dl->AddRectFilled(pA, { panelW, panelH }, Shadow::GetColor({ 0.015f, 0.025f, 0.045f, 0.90f }), 6.0f);
            dl->AddRect(pA, { panelW, panelH }, Shadow::GetColor(Shadow::GuiCol_Border), 1.0f, 6.0f);
            dl->AddText({ pA.x + 10.0f, pA.y + 5.0f }, Shadow::GetColor(Shadow::GuiCol_TextHighlight), "1. 3-Channel Z-Order (Submit: 2 -> 1 -> 0)");

            const float pad = 12.0f;
            const Vec2 inner{ pA.x + pad, pA.y + hdrH + pad * 0.5f };
            const Vec2 innerSz{ std::max(40.0f, panelW - pad * 2.0f), std::max(40.0f, bodyH - pad * 1.5f) };
            const Vec2 boxSz{ innerSz.x * 0.56f, innerSz.y * 0.62f };

            Shadow::PushClipRect(pA, { pA.x + panelW, pA.y + panelH });
            dl->ChannelsSplit(3);

            // 最先提交顶层 Channel 2（前景）
            dl->SetChannel(2);
            const Vec2 ch2Pos{ inner.x + innerSz.x - boxSz.x, inner.y + innerSz.y - boxSz.y };
            dl->AddRectFilled(ch2Pos, boxSz, Shadow::GetColor({ 0.16f, 0.72f, 0.42f, 0.90f }), 6.0f);
            dl->AddRect(ch2Pos, boxSz, Shadow::GetColor({ 0.65f, 1.0f, 0.78f, 0.95f }), 1.5f, 6.0f);
            dl->AddText({ ch2Pos.x + 8.0f, ch2Pos.y + 6.0f }, Shadow::GetColor({ 1.f, 1.f, 1.f, 1.f }), "Ch2: Front");
            dl->AddCircle({ ch2Pos.x + boxSz.x - 16.0f, ch2Pos.y + boxSz.y - 16.0f }, 9.0f, Shadow::GetColor({ 1.f, 0.95f, 0.4f, 0.95f }), 0, 2.0f);

            // 其次提交中间层 Channel 1（中景）
            dl->SetChannel(1);
            const Vec2 ch1Pos{ inner.x + (innerSz.x - boxSz.x) * 0.5f, inner.y + (innerSz.y - boxSz.y) * 0.5f };
            dl->AddRectFilled(ch1Pos, boxSz, Shadow::GetColor({ 0.16f, 0.45f, 0.92f, 0.90f }), 6.0f);
            dl->AddRect(ch1Pos, boxSz, Shadow::GetColor({ 0.60f, 0.84f, 1.0f, 0.90f }), 1.2f, 6.0f);
            dl->AddText({ ch1Pos.x + 8.0f, ch1Pos.y + 6.0f }, Shadow::GetColor({ 1.f, 1.f, 1.f, 1.f }), "Ch1: Mid");

            // 最后提交底层 Channel 0（背景）
            dl->SetChannel(0);
            const Vec2 ch0Pos{ inner.x, inner.y };
            dl->AddRectFilled(ch0Pos, boxSz, Shadow::GetColor({ 0.84f, 0.24f, 0.28f, 0.90f }), 6.0f);
            dl->AddRect(ch0Pos, boxSz, Shadow::GetColor({ 1.0f, 0.62f, 0.64f, 0.90f }), 1.2f, 6.0f);
            dl->AddText({ ch0Pos.x + 8.0f, ch0Pos.y + 6.0f }, Shadow::GetColor({ 1.f, 1.f, 1.f, 1.f }), "Ch0: Back");

            dl->ChannelsMerge();
            Shadow::PopClipRect();
        }

        // 面板 2：4 通道实战卡片合成（先写内容，后补背景、边框与角标）
        if (Shadow::IsRectVisible(pB, { panelW, panelH })) {
            dl->AddRectFilled(pB, { panelW, panelH }, Shadow::GetColor({ 0.015f, 0.025f, 0.045f, 0.90f }), 6.0f);
            dl->AddRect(pB, { panelW, panelH }, Shadow::GetColor(Shadow::GuiCol_Border), 1.0f, 6.0f);
            dl->AddText({ pB.x + 10.0f, pB.y + 5.0f }, Shadow::GetColor(Shadow::GuiCol_TextHighlight), "2. 4-Channel Card Composite");

            const float pad = 12.0f;
            const Vec2 cardPos{ pB.x + pad, pB.y + hdrH + pad };
            const Vec2 cardSz{ std::max(60.0f, panelW - pad * 2.0f), std::max(50.0f, bodyH - pad * 2.0f) };

            Shadow::PushClipRect(pB, { pB.x + panelW, pB.y + panelH });
            dl->ChannelsSplit(4);

            // Channel 1：先绘制卡片正文与曲线装饰
            dl->SetChannel(1);
            dl->AddText({ cardPos.x + 14.0f, cardPos.y + 12.0f }, Shadow::GetColor(Shadow::GuiCol_TextHighlight), "Content Submitted First (Ch1)");
            dl->AddText({ cardPos.x + 14.0f, cardPos.y + 14.0f + lineH }, Shadow::GetColor(Shadow::GuiCol_Text), "Bg(Ch0) / Border(Ch2) / Badge(Ch3)");
            const float waveY = cardPos.y + cardSz.y - 22.0f;
            dl->AddBezierCubic(
                { cardPos.x + 12.0f, waveY },
                { cardPos.x + cardSz.x * 0.35f, waveY - 18.0f },
                { cardPos.x + cardSz.x * 0.65f, waveY + 14.0f },
                { cardPos.x + cardSz.x - 12.0f, waveY - 6.0f },
                Shadow::GetColor({ 0.32f, 0.88f, 1.0f, 0.85f }), 2.2f
            );

            // Channel 0：回填卡片背景板与网格
            dl->SetChannel(0);
            dl->AddRectFilled(cardPos, cardSz, Shadow::GetColor({ 0.06f, 0.11f, 0.19f, 0.96f }), 8.0f);
            dl->AddGrid(cardPos, cardSz, 16.0f, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.05f }), 1.0f);

            // Channel 2：绘制外框描边
            dl->SetChannel(2);
            dl->AddRect(cardPos, cardSz, Shadow::GetColor({ 0.28f, 0.72f, 1.0f, 0.90f }), 1.8f, 8.0f);

            // Channel 3：最顶层状态角标
            dl->SetChannel(3);
            const char* badge = "TOP";
            const Vec2 bTxtSz = Shadow::MeasureTextSize(badge);
            const Vec2 bSz{ bTxtSz.x + 12.0f, bTxtSz.y + 4.0f };
            const Vec2 bPos{ cardPos.x + cardSz.x - bSz.x + 4.0f, cardPos.y - 6.0f };
            dl->AddRectFilled(bPos, bSz, Shadow::GetColor({ 0.95f, 0.38f, 0.24f, 0.98f }), 4.0f);
            dl->AddText({ bPos.x + 6.0f, bPos.y + 2.0f }, Shadow::GetColor({ 1.f, 1.f, 1.f, 1.f }), badge);

            dl->ChannelsMerge();
            Shadow::PopClipRect();
        }
    }

    inline void RenderDrawListPrimitivesDemo() {
        ShadowDrawList* dl = Shadow::GetWindowDrawList();
        Shadow::ShadowTexture demoTex = Shadow::LoadTextureFromBuffer(Shadow_Titlebar::Logo, sizeof(Shadow_Titlebar::Logo));

        const Vec2 startPos = Shadow::GetCursorScreenPos();

        GuiContext* ctx = Shadow::GetCurrentContext();
        if (!ctx) return;

        const float rightX = ctx->WindowPos.x + ctx->WindowSize.x - Shadow::GetRightMargin();
        const float availW = std::max(180.0f, rightX - startPos.x);

        const float gapX = 10.0f;
        const float gapY = 10.0f;
        const float minCardW = 165.0f;
        const int cols = std::max(1, static_cast<int>((availW + gapX) / (minCardW + gapX)));
        const float cardW = (availW - gapX * static_cast<float>(cols - 1)) / static_cast<float>(cols);
        const float lineH = std::max(14.0f, Shadow::MeasureTextSize("A").y);
        const float hdrH = lineH + 9.0f;
        const float bodyH = std::clamp(cardW * 0.56f, 88.0f, 124.0f);
        const float cardH = hdrH + bodyH;
        const float pad = 10.0f;

        constexpr int cardCount = 22;
        const int rows = (cardCount + cols - 1) / cols;
        const float totalH = static_cast<float>(rows) * cardH + static_cast<float>(std::max(0, rows - 1)) * gapY;

        Shadow::Dummy({ availW, totalH });
        if (!Shadow::IsRectVisible(startPos, { availW, totalH })) return;

        auto DrawCardFrame = [&](int idx, const char* title, Vec2& outInnerPos, Vec2& outInnerSz, Vec2& outCardPos) -> bool {
            const int r = idx / cols;
            const int c = idx % cols;
            outCardPos = {
                startPos.x + static_cast<float>(c) * (cardW + gapX),
                startPos.y + static_cast<float>(r) * (cardH + gapY)
            };
            if (!Shadow::IsRectVisible(outCardPos, { cardW, cardH })) return false;

            dl->AddRectFilled(outCardPos, { cardW, cardH }, Shadow::GetColor({ 0.015f, 0.025f, 0.045f, 0.90f }), 6.0f);
            dl->AddRect(outCardPos, { cardW, cardH }, Shadow::GetColor(Shadow::GuiCol_Border), 1.0f, 6.0f);
            dl->AddLine({ outCardPos.x + 1.0f, outCardPos.y + hdrH }, { outCardPos.x + cardW - 1.0f, outCardPos.y + hdrH }, Shadow::GetColor(Shadow::GuiCol_Separator), 1.0f);

            Shadow::PushClipRect(outCardPos, { outCardPos.x + cardW, outCardPos.y + cardH });
            dl->AddText({ outCardPos.x + 8.0f, outCardPos.y + 4.0f }, Shadow::GetColor(Shadow::GuiCol_TextHighlight), title);

            outInnerPos = { outCardPos.x + pad, outCardPos.y + hdrH + pad * 0.6f };
            outInnerSz = { std::max(24.0f, cardW - pad * 2.0f), std::max(24.0f, bodyH - pad * 1.2f) };
            return true;
            };

        Vec2 ip{}, is{}, cp{};

        // 0. AddLine
        if (DrawCardFrame(0, "AddLine", ip, is, cp)) {
            dl->AddLine({ ip.x, ip.y + is.y * 0.14f }, { ip.x + is.x, ip.y + is.y * 0.14f }, Shadow::GetColor({ 0.35f, 0.85f, 1.0f, 1.0f }), 1.0f);
            dl->AddLine({ ip.x, ip.y + is.y * 0.36f }, { ip.x + is.x, ip.y + is.y * 0.36f }, Shadow::GetColor({ 0.30f, 1.0f, 0.58f, 1.0f }), 2.5f);
            dl->AddLine({ ip.x, ip.y + is.y * 0.62f }, { ip.x + is.x, ip.y + is.y * 0.62f }, Shadow::GetColor({ 1.0f, 0.72f, 0.22f, 1.0f }), 5.0f);
            dl->AddLine({ ip.x + is.x * 0.12f, ip.y + is.y * 0.90f }, { ip.x + is.x * 0.88f, ip.y + is.y * 0.08f }, Shadow::GetColor({ 1.0f, 0.32f, 0.42f, 0.75f }), 2.5f);
            Shadow::PopClipRect();
        }

        // 1. AddPolyline (Solid: Open & Closed)
        if (DrawCardFrame(1, "AddPolyline", ip, is, cp)) {
            Vec2 zig[5] = {
                { ip.x, ip.y + is.y * 0.78f },
                { ip.x + is.x * 0.14f, ip.y + is.y * 0.22f },
                { ip.x + is.x * 0.28f, ip.y + is.y * 0.78f },
                { ip.x + is.x * 0.42f, ip.y + is.y * 0.22f },
                { ip.x + is.x * 0.54f, ip.y + is.y * 0.65f }
            };
            dl->AddPolyline(zig, 5, Shadow::GetColor({ 0.32f, 0.92f, 1.0f, 1.0f }), 3.0f, ShadowDrawFlags_None);

            Vec2 sc{ ip.x + is.x * 0.79f, ip.y + is.y * 0.52f };
            float r = std::min(is.x * 0.19f, is.y * 0.40f);
            Vec2 star[5]{};
            for (int i = 0; i < 5; ++i) {
                float a = -SHADOW_DEMO_PI * 0.5f + static_cast<float>(i) * (SHADOW_DEMO_TAU * 2.0f / 5.0f);
                star[i] = { sc.x + std::cos(a) * r, sc.y + std::sin(a) * r };
            }
            dl->AddPolyline(star, 5, Shadow::GetColor({ 1.0f, 0.80f, 0.22f, 1.0f }), 2.2f, ShadowDrawFlags_Closed);
            Shadow::PopClipRect();
        }

        // 2. AddPolyline (Gradient: Open & Closed)
        if (DrawCardFrame(2, "AddPolyline", ip, is, cp)) {
            constexpr int nOpen = 16;
            Vec2 wPts[nOpen]{};
            Color wCols[nOpen]{};
            for (int i = 0; i < nOpen; ++i) {
                float u = static_cast<float>(i) / static_cast<float>(nOpen - 1);
                wPts[i] = { ip.x + u * is.x * 0.58f, ip.y + is.y * (0.50f + 0.34f * std::sin(u * SHADOW_DEMO_TAU)) };
                wCols[i] = Shadow::GetColor(DemoColorFromHSV(u * 0.78f, 0.90f, 1.0f));
            }
            dl->AddPolyline(wPts, wCols, nOpen, 4.0f, ShadowDrawFlags_None);

            constexpr int nRing = 20;
            Vec2 rPts[nRing]{};
            Color rCols[nRing]{};
            Vec2 rc{ ip.x + is.x * 0.80f, ip.y + is.y * 0.50f };
            float rr = std::min(is.x * 0.17f, is.y * 0.38f);
            for (int i = 0; i < nRing; ++i) {
                float u = static_cast<float>(i) / static_cast<float>(nRing);
                float a = u * SHADOW_DEMO_TAU;
                rPts[i] = { rc.x + std::cos(a) * rr, rc.y + std::sin(a) * rr };
                rCols[i] = Shadow::GetColor(DemoColorFromHSV(u, 0.90f, 1.0f));
            }
            dl->AddPolyline(rPts, rCols, nRing, 3.5f, ShadowDrawFlags_Closed);
            Shadow::PopClipRect();
        }

        // 3. AddBezierCubic (Open & Closed)
        if (DrawCardFrame(3, "AddBezierCubic", ip, is, cp)) {
            Vec2 p1{ ip.x, ip.y + is.y * 0.85f };
            Vec2 p2{ ip.x + is.x * 0.25f, ip.y + is.y * 0.05f };
            Vec2 p3{ ip.x + is.x * 0.42f, ip.y + is.y * 0.95f };
            Vec2 p4{ ip.x + is.x * 0.58f, ip.y + is.y * 0.20f };
            dl->AddLine(p1, p2, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.20f }), 1.0f);
            dl->AddLine(p3, p4, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.20f }), 1.0f);
            dl->AddBezierCubic(p1, p2, p3, p4, Shadow::GetColor({ 0.30f, 0.92f, 1.0f, 1.0f }), 3.0f);
            dl->AddCircleFilled(p2, 2.6f, Shadow::GetColor({ 1.0f, 0.68f, 0.2f, 1.0f }));
            dl->AddCircleFilled(p3, 2.6f, Shadow::GetColor({ 1.0f, 0.68f, 0.2f, 1.0f }));

            Vec2 base{ ip.x + is.x * 0.80f, ip.y + is.y * 0.86f };
            Vec2 cp1{ ip.x + is.x * 0.58f, ip.y + is.y * 0.08f };
            Vec2 cp2{ ip.x + is.x * 1.02f, ip.y + is.y * 0.08f };
            dl->AddBezierCubic(base, cp1, cp2, base, Shadow::GetColor({ 0.90f, 0.42f, 1.0f, 1.0f }), 2.8f, 0, ShadowDrawFlags_Closed);
            Shadow::PopClipRect();
        }

        // 4. AddBezierQuadratic (Open & Closed Seamless Loop)
        if (DrawCardFrame(4, "AddBezierQuadratic", ip, is, cp)) {
            Vec2 q1{ ip.x, ip.y + is.y * 0.82f };
            Vec2 q2{ ip.x + is.x * 0.28f, ip.y + is.y * 0.02f };
            Vec2 q3{ ip.x + is.x * 0.56f, ip.y + is.y * 0.82f };
            dl->AddLine(q1, q2, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.20f }), 1.0f);
            dl->AddLine(q2, q3, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.20f }), 1.0f);
            dl->AddBezierQuadratic(q1, q2, q3, Shadow::GetColor({ 1.0f, 0.72f, 0.22f, 1.0f }), 3.0f);
            dl->AddCircleFilled(q2, 2.8f, Shadow::GetColor({ 1.0f, 0.35f, 0.40f, 1.0f }));

            Vec2 s1{ ip.x + is.x * 0.65f, ip.y + is.y * 0.50f };
            Vec2 s2{ ip.x + is.x * 0.82f, ip.y + is.y * 0.04f };
            Vec2 s3{ ip.x + is.x * 0.98f, ip.y + is.y * 0.50f };
            Vec2 s4{ ip.x + is.x * 0.82f, ip.y + is.y * 0.96f };
            std::vector<Vec2> eyePtsTop, eyePtsBot;
            Shadow::TessellateBezierQuadratic(s1, s2, s3, eyePtsTop);
            Shadow::TessellateBezierQuadratic(s3, s4, s1, eyePtsBot);
            if (eyePtsBot.size() > 1) {
                eyePtsTop.insert(eyePtsTop.end(), eyePtsBot.begin() + 1, eyePtsBot.end());
            }
            dl->AddPolyline(eyePtsTop.data(), static_cast<int>(eyePtsTop.size()), Shadow::GetColor({ 0.28f, 0.96f, 0.62f, 1.0f }), 2.4f, ShadowDrawFlags_Closed);
            Shadow::PopClipRect();
        }

        // 5. AddRect (Sharp / Rounded / Partial Flags)
        if (DrawCardFrame(5, "AddRect", ip, is, cp)) {
            float rw = (is.x - 12.0f) / 3.0f;
            float rh = is.y * 0.72f;
            float ry = ip.y + (is.y - rh) * 0.5f;
            dl->AddRect({ ip.x, ry }, { rw, rh }, Shadow::GetColor({ 0.35f, 1.0f, 0.52f, 1.0f }), 1.5f, 0.0f, ShadowDrawFlags_RoundCornersNone);
            dl->AddRect({ ip.x + rw + 6.0f, ry }, { rw, rh }, Shadow::GetColor({ 0.35f, 0.85f, 1.0f, 1.0f }), 2.5f, 8.0f, ShadowDrawFlags_RoundCornersAll);
            dl->AddRect({ ip.x + (rw + 6.0f) * 2.0f, ry }, { rw, rh }, Shadow::GetColor({ 1.0f, 0.72f, 0.25f, 1.0f }), 2.0f, 10.0f, ShadowDrawFlags_RoundCornersTop);
            Shadow::PopClipRect();
        }

        // 6. AddRectFilled (Sharp / Rounded / Partial / Alpha)
        if (DrawCardFrame(6, "AddRectFilled", ip, is, cp)) {
            float rw = (is.x - 12.0f) / 3.0f;
            float rh = is.y * 0.72f;
            float ry = ip.y + (is.y - rh) * 0.5f;
            dl->AddRectFilled({ ip.x, ry }, { rw, rh }, Shadow::GetColor({ 0.24f, 0.52f, 0.96f, 0.92f }), 0.0f, ShadowDrawFlags_RoundCornersNone);
            dl->AddRectFilled({ ip.x + rw + 6.0f, ry }, { rw, rh }, Shadow::GetColor({ 0.72f, 0.36f, 0.96f, 0.92f }), 9.0f, ShadowDrawFlags_RoundCornersAll);
            dl->AddRectFilled({ ip.x + (rw + 6.0f) * 2.0f, ry }, { rw, rh }, Shadow::GetColor({ 0.20f, 0.84f, 0.65f, 0.88f }), 10.0f, ShadowDrawFlags_RoundCornersLeft);
            Shadow::PopClipRect();
        }

        // 7. AddCircle (Auto / Thick / Hex / Oct)
        if (DrawCardFrame(7, "AddCircle", ip, is, cp)) {
            float r = std::min(is.x * 0.14f, is.y * 0.40f);
            float cy = ip.y + is.y * 0.50f;
            dl->AddCircle({ ip.x + is.x * 0.18f, cy }, r, Shadow::GetColor({ 0.35f, 0.90f, 1.0f, 1.0f }), 0, 1.5f);
            dl->AddCircle({ ip.x + is.x * 0.18f, cy }, r * 0.58f, Shadow::GetColor({ 1.0f, 0.80f, 0.25f, 0.95f }), 0, 3.0f);
            dl->AddCircle({ ip.x + is.x * 0.54f, cy }, r, Shadow::GetColor({ 0.35f, 1.0f, 0.60f, 1.0f }), 6, 2.2f);
            dl->AddCircle({ ip.x + is.x * 0.85f, cy }, r, Shadow::GetColor({ 0.95f, 0.45f, 1.0f, 1.0f }), 8, 2.2f);
            Shadow::PopClipRect();
        }

        // 8. AddCircleFilled
        if (DrawCardFrame(8, "AddCircleFilled", ip, is, cp)) {
            float r = std::min(is.x * 0.16f, is.y * 0.34f);
            Vec2 c{ ip.x + is.x * 0.50f, ip.y + is.y * 0.52f };
            dl->AddCircleFilled({ c.x - r * 0.55f, c.y + r * 0.32f }, r, Shadow::GetColor({ 0.15f, 0.88f, 1.0f, 0.72f }));
            dl->AddCircleFilled({ c.x + r * 0.55f, c.y + r * 0.32f }, r, Shadow::GetColor({ 1.0f, 0.28f, 0.72f, 0.72f }));
            dl->AddCircleFilled({ c.x, c.y - r * 0.45f }, r, Shadow::GetColor({ 1.0f, 0.92f, 0.22f, 0.72f }));
            Shadow::PopClipRect();
        }

        // 9. AddTriangle
        if (DrawCardFrame(9, "AddTriangle", ip, is, cp)) {
            float r = std::min(is.x * 0.20f, is.y * 0.44f);
            Vec2 c1{ ip.x + is.x * 0.30f, ip.y + is.y * 0.54f };
            dl->AddTriangle({ c1.x, c1.y - r }, { c1.x - r * 0.95f, c1.y + r * 0.8f }, { c1.x + r * 0.95f, c1.y + r * 0.8f }, Shadow::GetColor({ 0.95f, 0.42f, 1.0f, 1.0f }), 2.5f);
            float r2 = r * 0.52f;
            dl->AddTriangle({ c1.x, c1.y - r2 + 3.f }, { c1.x - r2 * 0.95f, c1.y + r2 * 0.8f + 3.f }, { c1.x + r2 * 0.95f, c1.y + r2 * 0.8f + 3.f }, Shadow::GetColor({ 0.45f, 0.92f, 1.0f, 1.0f }), 1.2f);
            Vec2 c2{ ip.x + is.x * 0.74f, ip.y + is.y * 0.48f };
            dl->AddTriangle({ c2.x - r * 0.85f, c2.y - r * 0.75f }, { c2.x + r * 0.85f, c2.y - r * 0.75f }, { c2.x, c2.y + r * 0.95f }, Shadow::GetColor({ 1.0f, 0.78f, 0.25f, 1.0f }), 3.2f);
            Shadow::PopClipRect();
        }

        // 10. AddTriangleFilled
        if (DrawCardFrame(10, "AddTriangleFilled", ip, is, cp)) {
            float r = std::min(is.x * 0.105f, is.y * 0.36f);
            float cy = ip.y + is.y * 0.50f;
            // 上/下/左/右四个实心箭头三角（均匀分栏，互不重叠）
            Vec2 cU{ ip.x + is.x * 0.125f, cy };
            Vec2 cD{ ip.x + is.x * 0.375f, cy };
            Vec2 cL{ ip.x + is.x * 0.625f, cy };
            Vec2 cR{ ip.x + is.x * 0.875f, cy };
            dl->AddTriangleFilled({ cU.x, cU.y - r }, { cU.x + r, cU.y + r }, { cU.x - r, cU.y + r }, Shadow::GetColor({ 0.25f, 0.96f, 0.58f, 1.0f }));
            dl->AddTriangleFilled({ cD.x - r, cD.y - r }, { cD.x + r, cD.y - r }, { cD.x, cD.y + r }, Shadow::GetColor({ 1.0f, 0.38f, 0.42f, 1.0f }));
            dl->AddTriangleFilled({ cL.x - r, cL.y }, { cL.x + r, cL.y - r }, { cL.x + r, cL.y + r }, Shadow::GetColor({ 0.32f, 0.85f, 1.0f, 1.0f }));
            dl->AddTriangleFilled({ cR.x - r, cR.y - r }, { cR.x + r, cR.y }, { cR.x - r, cR.y + r }, Shadow::GetColor({ 1.0f, 0.82f, 0.25f, 1.0f }));
            Shadow::PopClipRect();
        }

        // 11. AddTexture & PushTexture
        if (DrawCardFrame(11, "AddTexture", ip, is, cp)) {
            if (demoTex) {
                float sz = std::min((is.x - 12.0f) / 3.0f, is.y * 0.84f);
                float gapT = (is.x - sz * 3.0f) * 0.5f;
                float ty = ip.y + (is.y - sz) * 0.5f;
                dl->AddTexture({ ip.x, ty }, { sz, sz }, Shadow::GetColor({ 1.f, 1.f, 1.f, 1.f }), demoTex);
                Shadow::PushTexture(demoTex);
                dl->AddTexture({ ip.x + sz + gapT, ty }, { sz, sz }, Shadow::GetColor({ 1.0f, 0.45f, 0.45f, 1.0f }));
                dl->AddTexture({ ip.x + (sz + gapT) * 2.0f, ty }, { sz, sz }, Shadow::GetColor({ 0.40f, 0.88f, 1.0f, 0.65f }));
                Shadow::PopTexture();
            }
            else {
                dl->AddText({ ip.x, ip.y + (is.y - lineH) * 0.5f }, Shadow::GetColor(Shadow::GuiCol_TextDisabled), "No Logo Texture");
            }
            Shadow::PopClipRect();
        }

        // 12. AddText (Basic + Outline + PixelSnap)
        if (DrawCardFrame(12, "AddText", ip, is, cp)) {
            dl->AddText({ ip.x, ip.y + 2.0f }, Shadow::GetColor(Shadow::GuiCol_Text), "Default Text");
            Shadow::PushTextOutline(Color{ 0.0f, 0.0f, 0.0f, 1.0f });
            dl->AddText({ ip.x, ip.y + lineH + 6.0f }, Shadow::GetColor({ 1.0f, 0.85f, 0.25f, 1.0f }), "Outlined Text");
            Shadow::PopTextOutline();
            Shadow::PushTextPixelSnap(true);
            dl->AddText({ ip.x + 0.4f, ip.y + (lineH + 6.0f) * 2.0f + 0.4f }, Shadow::GetColor({ 0.40f, 0.92f, 1.0f, 1.0f }), "Pixel Snapped");
            Shadow::PopTextPixelSnap();
            Shadow::PopClipRect();
        }

        // 13. AddText (Full Overload: Scale + Shadow + Outline)
        if (DrawCardFrame(13, "AddText", ip, is, cp)) {
            ShadowFont font = !ctx->FontStack.empty() ? ctx->FontStack.back().Font : ctx->DefaultFont;
            dl->AddText(font, 1.25f, Shadow::GetColor({ 0.95f, 0.20f, 0.35f, 0.85f }), Shadow::GetColor({ 0.05f, 0.08f, 0.16f, 1.0f }),
                { ip.x, ip.y + 4.0f }, Shadow::GetColor({ 0.92f, 0.97f, 1.0f, 1.0f }), "Scaled 1.25x", true, false);
            dl->AddText(font, 0.90f, Shadow::GetColor({ 0.0f, 0.0f, 0.0f, 0.9f }), Shadow::GetColor({ 0.20f, 0.72f, 1.0f, 1.0f }),
                { ip.x, ip.y + lineH * 1.55f + 10.0f }, Shadow::GetColor({ 1.0f, 1.0f, 1.0f, 1.0f }), "Shadow+Outline", true, false);
            Shadow::PopClipRect();
        }

        // 14. PushClipRect
        if (DrawCardFrame(14, "PushClipRect", ip, is, cp)) {
            const Vec2 clipPos{ ip.x + is.x * 0.12f, ip.y + is.y * 0.12f };
            const Vec2 clipSz{ is.x * 0.76f, is.y * 0.76f };
            dl->AddRect(clipPos, clipSz, Shadow::GetColor({ 1.0f, 0.78f, 0.25f, 0.85f }), 1.2f);
            Shadow::PushClipRect(clipPos, { clipPos.x + clipSz.x, clipPos.y + clipSz.y });
            dl->AddCircleFilled({ clipPos.x + clipSz.x * 0.10f, clipPos.y + clipSz.y * 0.50f }, clipSz.y * 0.55f, Shadow::GetColor({ 0.22f, 0.75f, 1.0f, 0.72f }));
            dl->AddText({ clipPos.x + 6.0f, clipPos.y + (clipSz.y - lineH) * 0.5f }, Shadow::GetColor({ 1.f, 1.f, 1.f, 1.f }), "Clipped Long Primitive Text >>>");
            dl->AddBezierCubic(
                { ip.x - 10.f, ip.y + is.y },
                { ip.x + is.x * 0.35f, ip.y - 18.f },
                { ip.x + is.x * 0.65f, ip.y + is.y + 18.f },
                { ip.x + is.x + 10.f, ip.y },
                Shadow::GetColor({ 1.0f, 0.35f, 0.55f, 0.95f }), 3.2f
            );
            Shadow::PopClipRect();
            Shadow::PopClipRect();
        }

        // 15. PushGamma
        if (DrawCardFrame(15, "PushGamma", ip, is, cp)) {
            static constexpr float gammas[3] = { 0.6f, 1.0f, 2.2f };
            static constexpr const char* gLabels[3] = { "0.6", "1.0", "2.2" };
            const float sw = (is.x - 12.0f) / 3.0f;
            const float sh = std::max(20.0f, is.y - lineH - 6.0f);
            for (int i = 0; i < 3; ++i) {
                const float sx = ip.x + static_cast<float>(i) * (sw + 6.0f);
                Shadow::PushGamma(gammas[i]);
                dl->AddRectFilled({ sx, ip.y }, { sw, sh }, Shadow::GetColor({ 0.22f, 0.58f, 0.92f, 1.0f }), 4.0f);
                Shadow::PopGamma();
                const Vec2 ls = Shadow::MeasureTextSize(gLabels[i]);
                dl->AddText({ sx + (sw - ls.x) * 0.5f, ip.y + sh + 3.0f }, Shadow::GetColor(Shadow::GuiCol_Text), gLabels[i]);
            }
            Shadow::PopClipRect();
        }

        // 16. AddArc
        if (DrawCardFrame(16, "AddArc", ip, is, cp)) {
            Vec2 ac{ ip.x + is.x * 0.50f, ip.y + is.y * 0.62f };
            float r = std::min(is.x * 0.36f, is.y * 0.58f);
            dl->AddArc(ac, r, SHADOW_DEMO_PI, SHADOW_DEMO_TAU, Shadow::GetColor({ 0.32f, 0.90f, 1.0f, 1.0f }), 2.5f);
            dl->AddArc(ac, r * 0.66f, SHADOW_DEMO_PI + 0.35f, SHADOW_DEMO_TAU - 0.35f, Shadow::GetColor({ 1.0f, 0.75f, 0.25f, 1.0f }), 3.5f);
            Shadow::PopClipRect();
        }

        // 17. AddArcFilled
        if (DrawCardFrame(17, "AddArcFilled", ip, is, cp)) {
            Vec2 ac{ ip.x + is.x * 0.50f, ip.y + is.y * 0.52f };
            float rOut = std::min(is.x * 0.32f, is.y * 0.44f);
            dl->AddArcFilled(ac, rOut * 0.68f, rOut, 0.0f, SHADOW_DEMO_TAU, Shadow::GetColor({ 1.f, 1.f, 1.f, 0.12f }));
            dl->AddArcFilled(ac, rOut * 0.68f, rOut, -SHADOW_DEMO_PI * 0.5f, SHADOW_DEMO_PI * 0.95f, Shadow::GetColor({ 0.25f, 0.95f, 0.62f, 1.0f }), 0, ShadowDrawFlags_RoundCaps);
            Shadow::PopClipRect();
        }

        // 18. AddGrid
        if (DrawCardFrame(18, "AddGrid", ip, is, cp)) {
            dl->AddGrid(ip, is, 14.0f, Shadow::GetColor({ 0.35f, 0.78f, 1.0f, 0.35f }), 1.0f);
            dl->AddRect(ip, is, Shadow::GetColor({ 0.45f, 0.85f, 1.0f, 0.65f }), 1.0f);
            Shadow::PopClipRect();
        }

        // 19. AddConvexPolyFilled
        if (DrawCardFrame(19, "AddConvexPolyFilled", ip, is, cp)) {
            const float rHex = std::min(is.x * 0.22f, is.y * 0.44f);
            const Vec2 c1{ ip.x + is.x * 0.28f, ip.y + is.y * 0.50f };
            Vec2 hexPts[6]{};
            for (int i = 0; i < 6; ++i) {
                const float a = static_cast<float>(i) * (SHADOW_DEMO_TAU / 6.0f) - SHADOW_DEMO_PI * 0.5f;
                hexPts[i] = { c1.x + std::cos(a) * rHex, c1.y + std::sin(a) * rHex };
            }
            dl->AddConvexPolyFilled(hexPts, 6, Shadow::GetColor({ 0.22f, 0.84f, 0.98f, 0.85f }));

            const Vec2 c2{ ip.x + is.x * 0.72f, ip.y + is.y * 0.50f };
            const Vec2 quadPts[4] = {
                { c2.x, c2.y - rHex * 0.95f },
                { c2.x + rHex * 1.15f, c2.y - rHex * 0.20f },
                { c2.x + rHex * 0.55f, c2.y + rHex * 0.95f },
                { c2.x - rHex * 0.95f, c2.y + rHex * 0.45f }
            };
            dl->AddConvexPolyFilled(quadPts, 4, Shadow::GetColor({ 0.98f, 0.52f, 0.28f, 0.82f }));
            Shadow::PopClipRect();
        }

        // 20. AddConcavePolyFilled
        if (DrawCardFrame(20, "AddConcavePolyFilled", ip, is, cp)) {
            const float rOut = std::min(is.x * 0.23f, is.y * 0.45f);
            const float rIn = rOut * 0.42f;
            const Vec2 cStar{ ip.x + is.x * 0.28f, ip.y + is.y * 0.52f };
            Vec2 starPts[10]{};
            for (int i = 0; i < 10; ++i) {
                const float a = -SHADOW_DEMO_PI * 0.5f + static_cast<float>(i) * (SHADOW_DEMO_TAU / 10.0f);
                const float rr = (i % 2 == 0) ? rOut : rIn;
                starPts[i] = { cStar.x + std::cos(a) * rr, cStar.y + std::sin(a) * rr };
            }
            dl->AddConcavePolyFilled(starPts, 10, Shadow::GetColor({ 1.0f, 0.82f, 0.24f, 0.90f }));

            const float cw = is.x * 0.36f;
            const float ch = is.y * 0.80f;
            const Vec2 cp0{ ip.x + is.x * 0.58f, ip.y + is.y * 0.10f };
            const Vec2 chevron[6] = {
                { cp0.x, cp0.y },
                { cp0.x + cw * 0.65f, cp0.y },
                { cp0.x + cw, cp0.y + ch * 0.50f },
                { cp0.x + cw * 0.65f, cp0.y + ch },
                { cp0.x, cp0.y + ch },
                { cp0.x + cw * 0.38f, cp0.y + ch * 0.50f }
            };
            dl->AddConcavePolyFilled(chevron, 6, Shadow::GetColor({ 0.68f, 0.42f, 1.0f, 0.85f }));
            Shadow::PopClipRect();
        }

        // 21. AddPieFilled (Complete Multi-Slice Pie & Reflex >180deg Sector)
        if (DrawCardFrame(21, "AddPieFilled", ip, is, cp)) {
            const float rPie = std::min(is.x * 0.22f, is.y * 0.45f);
            const Vec2 c1{ ip.x + is.x * 0.26f, ip.y + is.y * 0.52f };
            const float a0 = -SHADOW_DEMO_PI * 0.5f;
            const float a1 = 0.25f;
            const float a2 = 2.35f;
            const float a3 = a0 + SHADOW_DEMO_TAU;
            dl->AddPieFilled(c1, rPie, a0, a1, Shadow::GetColor({ 0.25f, 0.95f, 0.62f, 0.72f }));
            dl->AddPieFilled(c1, rPie, a1, a2, Shadow::GetColor({ 0.30f, 0.78f, 1.0f, 0.72f }));
            dl->AddPieFilled(c1, rPie, a2, a3, Shadow::GetColor({ 1.0f, 0.76f, 0.28f, 0.72f }));

            const Vec2 c2{ ip.x + is.x * 0.74f, ip.y + is.y * 0.52f };
            dl->AddPieFilled(c2, rPie, 0.35f, 0.35f + SHADOW_DEMO_TAU * 0.75f, Shadow::GetColor({ 1.0f, 0.42f, 0.48f, 0.70f }));
            Shadow::PopClipRect();
        }
    }

    // ShowDemoWindow
    inline void ShowDemoWindow() {
        GuiContext* ctx = Shadow::GetCurrentContext();
        DemoWindowState* demo = GetCurrentDemoState();
        if (!ctx || !demo) return;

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
                    Shadow::Checkbox("Show DrawList Animations & Canvas Window##ToggleDLAnim", &demo->show_drawlist_anim_window);
                    Shadow::HelpMarker("Opens a dedicated window with Orbital Arcs, Snake Effect, Radar/Particles/Clock, Bezier/Spectrum, and Interactive Paint Canvas.");
                    Shadow::Checkbox("Show Performance Monitor Window##TogglePerfWin", &demo->show_perf_window);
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
                        Shadow::InputText("Standard Input", demo->txt_standard);
                        Shadow::HelpMarker("Standard text input (ShadowInputTextFlags_None).");

                        Shadow::InputTextWithHint("Hint Input", "Enter your name...", demo->txt_hint);
                        Shadow::HelpMarker("Input with background hint text.");

                        Shadow::InputText("Decimal Only", demo->txt_decimal, Shadow::ShadowInputTextFlags_CharsDecimal);
                        Shadow::HelpMarker("Only numbers allowed (ShadowInputTextFlags_CharsDecimal).");

                        Shadow::InputText("Hexadecimal Only", demo->txt_hexadecimal, Shadow::ShadowInputTextFlags_CharsHexadecimal);
                        Shadow::HelpMarker("Only hex allowed (ShadowInputTextFlags_CharsHexadecimal).");

                        Shadow::InputText("Scientific Only", demo->txt_scientific, Shadow::ShadowInputTextFlags_CharsScientific);
                        Shadow::HelpMarker("Scientific numbers (ShadowInputTextFlags_CharsScientific).");

                        Shadow::InputText("Uppercase Only", demo->txt_uppercase, Shadow::ShadowInputTextFlags_CharsUppercase);
                        Shadow::HelpMarker("Auto converts to uppercase (ShadowInputTextFlags_CharsUppercase).");

                        Shadow::InputText("No Blanks", demo->txt_noblank, Shadow::ShadowInputTextFlags_CharsNoBlank);
                        Shadow::HelpMarker("Spaces restricted (ShadowInputTextFlags_CharsNoBlank).");

                        Shadow::InputText("Password", demo->txt_password, Shadow::ShadowInputTextFlags_Password);
                        Shadow::HelpMarker("Text obfuscated with * (ShadowInputTextFlags_Password).");

                        Shadow::InputText("Read Only", demo->txt_readonly, Shadow::ShadowInputTextFlags_ReadOnly);
                        Shadow::HelpMarker("Cannot be modified (ShadowInputTextFlags_ReadOnly).");

                        Shadow::InputText("Escape Clears", demo->txt_escape, Shadow::ShadowInputTextFlags_EscapeClearsAll);
                        Shadow::HelpMarker("Press Esc to clear text (ShadowInputTextFlags_EscapeClearsAll).");

                        Shadow::InputText("Auto Select All", demo->txt_autoselect, Shadow::ShadowInputTextFlags_AutoSelectAll);
                        Shadow::HelpMarker("Highlights all text on click (ShadowInputTextFlags_AutoSelectAll).");

                        Shadow::InputText("##NoNameInput", demo->txt_noname, Shadow::ShadowInputTextFlags_NoName);
                        Shadow::HelpMarker("InputText with NoName flag, no label drawn (ShadowInputTextFlags_NoName).");

                        Shadow::InputText("Align Center", demo->txt_align, Shadow::ShadowInputTextFlags_AlignCenter);
                        Shadow::HelpMarker("InputText with AlignCenter flag (ShadowInputTextFlags_AlignCenter).");

                        // InputText Flags combined demos
                        Shadow::InputText("Pwd+AutoSel+EscClr", demo->txt_combo1, Shadow::ShadowInputTextFlags_Password | Shadow::ShadowInputTextFlags_AutoSelectAll | Shadow::ShadowInputTextFlags_EscapeClearsAll);
                        Shadow::HelpMarker("Combines Password, AutoSelectAll, and EscapeClearsAll.");

                        Shadow::InputText("Dec+NoBlank+AutoSel", demo->txt_combo2, Shadow::ShadowInputTextFlags_CharsDecimal | Shadow::ShadowInputTextFlags_CharsNoBlank | Shadow::ShadowInputTextFlags_AutoSelectAll);
                        Shadow::HelpMarker("Combines CharsDecimal, CharsNoBlank, and AutoSelectAll.");

                        Shadow::InputText("ReadOnly+AutoSel", demo->txt_combo3, Shadow::ShadowInputTextFlags_ReadOnly | Shadow::ShadowInputTextFlags_AutoSelectAll);
                        Shadow::HelpMarker("Combines ReadOnly and AutoSelectAll.");

                        Shadow::InputText("Upper+NoBlank", demo->txt_combo4, Shadow::ShadowInputTextFlags_CharsUppercase | Shadow::ShadowInputTextFlags_CharsNoBlank);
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

                        Shadow::Vec2 test_pos = ctx->Cursor;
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

                        Shadow::Vec2 cur = ctx->Cursor;
                        Shadow::PushClipRect(cur, { cur.x + 100.f, cur.y + ctx->ItemHeight });
                        Shadow::Text("This long text will be physically clipped at 100px width.");
                        Shadow::PopClipRect();
                        Shadow::HelpMarker("PushClipRect / PopClipRect Demonstration.");

                        Shadow::PushFont(ctx->DefaultFont, 1.5f);
                        Shadow::Text("Text with Font scale 1.5x");
                        Shadow::PopFont();
                        Shadow::HelpMarker("PushFont / PopFont Demonstration.");

                        Shadow::PushFont(ctx->DefaultFont, 3.f);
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
                                demo->last_click_btn = "Left Mouse Button";
                            }
                            else if (Shadow::IsItemClicked(Shadow::ShadowMouseButton_Right)) {
                                demo->last_click_btn = "Right Mouse Button";
                            }
                            else if (Shadow::IsItemClicked(Shadow::ShadowMouseButton_Middle)) {
                                demo->last_click_btn = "Middle Mouse Button";
                            }

                            Shadow::Text(std::format("Last Clicked With: {}", demo->last_click_btn));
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
                                Shadow::Color& c = ctx->Style.Colors[bg_ids[i]];
                                Shadow::ColorPicker(bg_names_en[i], &c.r, &c.g, &c.b, &c.a);
                            }
                        }
                        Shadow::TreePop();

                        if (Shadow::TreeNode("Texts")) {
                            for (size_t i = 0; i < sizeof(text_ids) / sizeof(text_ids[0]); ++i) {
                                Shadow::Color& c = ctx->Style.Colors[text_ids[i]];
                                Shadow::ColorPicker(text_names_en[i], &c.r, &c.g, &c.b, &c.a);
                            }
                        }
                        Shadow::TreePop();

                        if (Shadow::TreeNode("Controls & Borders")) {
                            for (size_t i = 0; i < sizeof(btn_ids) / sizeof(btn_ids[0]); ++i) {
                                Shadow::Color& c = ctx->Style.Colors[btn_ids[i]];
                                Shadow::ColorPicker(btn_names_en[i], &c.r, &c.g, &c.b, &c.a);
                            }
                        }
                        Shadow::TreePop();

                        if (Shadow::TreeNode("Color Picker Specific")) {
                            for (size_t i = 0; i < sizeof(cp_ids) / sizeof(cp_ids[0]); ++i) {
                                Shadow::Color& c = ctx->Style.Colors[cp_ids[i]];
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
                        Shadow::InputText("Clipboard Text", demo->clip_text);
                        if (Shadow::Button("Copy to Clipboard")) {
                            Shadow::SetClipboardText(demo->clip_text);
                        }
                        Shadow::SameLine();
                        if (Shadow::Button("Paste from Clipboard")) {
                            demo->clip_text = Shadow::GetClipboardText();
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
                        RenderDrawListChannelsDemo();
                        Shadow::HelpMarker("Adaptive demo of ChannelsSplit / SetChannel / ChannelsMerge (out-of-order Z-layering and multi-layer card compositing).");
                    }
                    Shadow::TreePop();

                    if (Shadow::TreeNode("DrawList Primitives")) {
                        RenderDrawListPrimitivesDemo();
                        Shadow::HelpMarker("Adaptive gallery covering all static DrawList primitives, text overloads, clipping, and gamma.");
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
                            float max_x = ctx->WindowPos.x + ctx->WindowSize.x - Shadow::GetRightMargin();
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

                        Vec2 p = ctx->Cursor;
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
                        Shadow::InputText("Texture Path", demo->tex_path);
                        Shadow::InputText("Font Path", demo->font_path);
                        if (Shadow::Button("Load Texture")) {
                            Shadow::ShadowTexture tex = Shadow::LoadTextureFromFile(Shadow::ToWString(demo->tex_path).c_str());
                            if (tex) {
                                Shadow::Text("Texture loaded!");
                            }
                            else {
                                Shadow::Text("Failed to load texture.");
                            }
                        }
                        Shadow::SameLine();
                        if (Shadow::Button("Load Font")) {
                            Shadow::ShadowFont font = Shadow::LoadFontFromFile(Shadow::ToWString(demo->font_path).c_str());
                            if (font) {
                                Shadow::Text("Font loaded!");
                            }
                            else {
                                Shadow::Text("Failed to load font.");
                            }
                        }
                        if (Shadow::Button("Load Font from Buffer")) {
                            if (!demo->font_buffer.empty()) {
                                Shadow::ShadowFont font = Shadow::LoadFontFromBuffer(demo->font_buffer.data(), demo->font_buffer.size());
                                if (font) {
                                    Shadow::Text("Font from buffer loaded!");
                                }
                            }
                        }
                    }
                    Shadow::TreePop();

                    if (Shadow::TreeNode("Font, PixelSnap & ID Stack")) {
                        Shadow::PushFont(ctx->DefaultFont, 1.5f);
                        Shadow::Text("PushFont 1.5x");
                        Shadow::PopFont();

                        Shadow::PushFontNoSDF(ctx->DefaultFont, 1.5f);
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
                        Shadow::HelpMarker("HelpMarker with custom marker text and font.", "[Help]", font_arialbd ? font_arialbd : ctx->DefaultFont, 0.75f);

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
                            Shadow::SetNextWindowPos({ ctx->MousePos.x + 20, ctx->MousePos.y + 20 });
                            Shadow::OpenPopup(Shadow::HashString(demo->popupName));
                        }
                        Shadow::SameLine();
                        Shadow::TextColored(ctx->Style.Colors[Shadow::GuiCol_TextDisabled],
                            "(Click to open a popup at mouse position)");

                        bool is_open = Shadow::IsPopupOpen(Shadow::HashString(demo->popupName));
                        std::string status_text = std::format("Popup is currently: {}", is_open ? "Open" : "Closed");

                        Shadow::Text(status_text);
                        Shadow::SameLine();

                        if (Shadow::Button("Close Popup")) {
                            Shadow::CloseCurrentPopup();
                        }

                        if (Shadow::BeginPopup(demo->popupName, Shadow::ShadowWindowFlags_None)) {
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
                                for (int i = 0; i < static_cast<int>(demo->customColors.size()); i++) {
                                    Shadow::ColorPicker(
                                        std::string("Color ") + std::to_string(i + 1) + "##cp",
                                        &demo->customColors[i].r,
                                        &demo->customColors[i].g,
                                        &demo->customColors[i].b,
                                        &demo->customColors[i].a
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