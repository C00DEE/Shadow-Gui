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

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <format>
#include <string>
#include <string_view>
#include <vector>

namespace Shadow_Test {

    // 1. 测试引擎
    enum class TestStatus : uint8_t {
        NotRun = 0,
        Pass,
        Fail
    };

    enum class TestScope : uint8_t {
        Single = 0, // 与字体/窗口/样式配置无关，仅运行一次
        Matrix      // 跨 TestProfile 矩阵重复运行
    };

    struct TestRunner {
        uint32_t Checks = 0;
        uint32_t Failures = 0;
        std::string FirstError;

        void Check(bool cond, std::string_view expr, int line, std::string_view detail = {}) {
            ++Checks;
            if (!cond) {
                ++Failures;
                if (FirstError.empty()) {
                    if (detail.empty()) {
                        FirstError = std::format("L{}: {}", line, expr);
                    }
                    else {
                        FirstError = std::format("L{}: {} ({})", line, expr, detail);
                    }
                }
            }
        }

        void CheckNear(float a, float b, float eps, std::string_view expr, int line) {
            const bool ok = std::isfinite(a) && std::isfinite(b) && std::abs(a - b) <= eps;
            if (!ok) {
                Check(false, expr, line, std::format("got={:.4f} exp={:.4f} eps={:.4f}", a, b, eps));
            }
            else {
                ++Checks;
            }
        }
    };

#define SHADOW_TEST_CHECK(runner, expr) (runner).Check((expr), #expr, __LINE__)
#define SHADOW_TEST_CHECK_MSG(runner, expr, msg) (runner).Check((expr), #expr, __LINE__, (msg))
#define SHADOW_TEST_CHECK_NEAR(runner, a, b, eps) (runner).CheckNear((a), (b), (eps), #a " ~= " #b, __LINE__)

    using TestFn = void(*)(TestRunner& r, Shadow::GuiContext* sharedCtx);

    struct TestEntry {
        const char* Category = "";
        const char* Name = "";
        TestFn Fn = nullptr;
        TestScope Scope = TestScope::Single;
        TestStatus Status = TestStatus::NotRun;
        uint32_t Checks = 0;
        uint32_t Failures = 0;
        double TimeMs = 0.0;
        std::string LastError;
    };

    struct ScopedContext {
        Shadow::GuiContext* Prev = nullptr;
        explicit ScopedContext(Shadow::GuiContext* next) noexcept
            : Prev(Shadow::GetCurrentContext()) {
            Shadow::SetCurrentContext(next);
        }
        ~ScopedContext() noexcept {
            Shadow::SetCurrentContext(Prev);
        }
        ScopedContext(const ScopedContext&) = delete;
        ScopedContext& operator=(const ScopedContext&) = delete;
    };

    enum class FontMetricMode : uint8_t {
        Monospace = 0,
        Proportional,
        Host
    };

    struct TestProfile {
        const char* Name = "Default";
        FontMetricMode FontMode = FontMetricMode::Monospace;
        float BaseCharWidth = 8.0f;
        float BaseLineHeight = 16.0f;
        float FontScale = 1.0f;
        Shadow::Vec2 DisplaySize = { 1280.f, 720.f };
        bool PixelClipping = false;
        void(*ApplyStyle)(Shadow::GuiStyle& st) = nullptr;
    };

    inline thread_local const TestProfile* g_ActiveProfile = nullptr;

    struct ScopedTestProfile {
        const TestProfile* Prev = nullptr;
        explicit ScopedTestProfile(const TestProfile* next) noexcept
            : Prev(g_ActiveProfile) {
            g_ActiveProfile = next;
        }
        ~ScopedTestProfile() noexcept {
            g_ActiveProfile = Prev;
        }
        ScopedTestProfile(const ScopedTestProfile&) = delete;
        ScopedTestProfile& operator=(const ScopedTestProfile&) = delete;
    };

    inline void ApplyProfile_SmallCompact(Shadow::GuiStyle& st) {
        st.WindowPadding = { 4.f, 2.f };
        st.FramePadding = { 4.f, 1.f };
        st.ItemSpacing = { 6.f, 4.f };
        st.ScrollbarSize = 6.f;
        st.ScrollbarMargin = 2.f;
        st.ResizeGripSize = 10.f;
        st.WindowMinSize = { 160.f, 120.f };
        st.FontScaleDpi = 0.75f;
        st.Alpha = 1.0f;
    }

    inline void ApplyProfile_LargeRounded(Shadow::GuiStyle& st) {
        st.WindowPadding = { 20.f, 18.f };
        st.FramePadding = { 10.f, 6.f };
        st.ItemSpacing = { 12.f, 10.f };
        st.ScrollbarSize = 14.f;
        st.ScrollbarMargin = 6.f;
        st.ResizeGripSize = 20.f;
        st.WindowMinSize = { 260.f, 180.f };
        st.WindowRounding = 18.f;
        st.ChildRounding = 10.f;
        st.PopupRounding = 12.f;
        st.FrameRounding = 8.f;
        st.ScrollbarRounding = 6.f;
        st.GrabRounding = 6.f;
        st.TabRounding = 8.f;
        st.FontScaleDpi = 1.5f;
        st.Alpha = 0.9f;
    }

    inline void ApplyProfile_ProportionalCJK(Shadow::GuiStyle& st) {
        st.WindowPadding = { 12.f, 12.f };
        st.FramePadding = { 6.f, 3.f };
        st.ItemSpacing = { 8.f, 6.f };
        st.WindowMinSize = { 200.f, 150.f };
        st.WindowRounding = 10.f;
        st.ChildRounding = 6.f;
        st.PopupRounding = 6.f;
        st.FrameRounding = 4.f;
        st.TabRounding = 4.f;
        st.FontScaleDpi = 1.0f;
        st.Alpha = 1.0f;
    }

    inline const std::vector<TestProfile>& GetTestProfiles() {
        static const std::vector<TestProfile> s_Profiles = {
            { "Default",       FontMetricMode::Monospace,    8.0f, 16.0f, 1.0f,{ 1280.f, 720.f },  false, nullptr },
            { "Small+Compact", FontMetricMode::Monospace,    5.0f, 10.0f, 0.75f,{ 640.f, 360.f },   true,  &ApplyProfile_SmallCompact },
            { "Large+Rounded", FontMetricMode::Monospace,   12.0f, 24.0f, 1.0f,{ 1920.f, 1080.f }, false, &ApplyProfile_LargeRounded },
            { "Prop+CJK",      FontMetricMode::Proportional, 0.0f, 17.5f, 1.0f,{ 1024.f, 600.f },  true,  &ApplyProfile_ProportionalCJK },
            { "Host",          FontMetricMode::Host,         0.0f,  0.0f, 1.0f,{ 1280.f, 720.f },  false, nullptr },
        };
        return s_Profiles;
    }

    inline std::string& MockClipboardStorage() {
        static std::string s_MockClip;
        return s_MockClip;
    }

    inline void MockSetClipboard(std::string_view text) {
        MockClipboardStorage().assign(text);
    }

    inline std::string MockGetClipboard() {
        return MockClipboardStorage();
    }

    inline Shadow::Vec2 MockMeasureText(Shadow::ShadowFont, float scale, bool, std::string_view text) {
        // 确定性等宽测量桩：支持通过 TestProfile 切换基准字宽/字高与缩放
        const float charW = (g_ActiveProfile != nullptr && g_ActiveProfile->BaseCharWidth > 0.f)
            ? g_ActiveProfile->BaseCharWidth
            : 8.0f;
        const float lineH = (g_ActiveProfile != nullptr && g_ActiveProfile->BaseLineHeight > 0.f)
            ? g_ActiveProfile->BaseLineHeight
            : 16.0f;
        const float baseScale = (g_ActiveProfile != nullptr && g_ActiveProfile->FontScale > 0.f)
            ? g_ActiveProfile->FontScale
            : 1.0f;
        size_t chars = 0;
        size_t pos = 0;
        while (pos < text.size()) {
            size_t nextPos = pos;
            Shadow::DecodeUTF8Codepoint(text, pos, nextPos);
            pos = nextPos;
            ++chars;
        }
        const float s = ((scale > 0.f) ? scale : 1.0f) * baseScale;
        return { static_cast<float>(chars) * charW * s, lineH * s };
    }

    inline Shadow::Vec2 MockMeasureTextProportional(Shadow::ShadowFont, float scale, bool, std::string_view text) {
        // 确定性非等宽测量桩：模拟窄/宽 ASCII、CJK 与 Emoji 的小数宽度差异
        const float baseScale = (g_ActiveProfile != nullptr && g_ActiveProfile->FontScale > 0.f)
            ? g_ActiveProfile->FontScale
            : 1.0f;
        const float s = ((scale > 0.f) ? scale : 1.0f) * baseScale;
        const float lineH = (g_ActiveProfile != nullptr && g_ActiveProfile->BaseLineHeight > 0.f)
            ? g_ActiveProfile->BaseLineHeight
            : 17.5f;
        float width = 0.f;
        size_t pos = 0;
        while (pos < text.size()) {
            size_t nextPos = pos;
            const uint32_t cp = Shadow::DecodeUTF8Codepoint(text, pos, nextPos);
            pos = nextPos;
            if (cp == 'i' || cp == 'l' || cp == 'I' || cp == '|' || cp == '.' || cp == ',' || cp == '!' || cp == ':' || cp == ';') {
                width += 3.5f;
            }
            else if (cp == ' ') {
                width += 4.25f;
            }
            else if (cp == 'W' || cp == 'M' || cp == 'm' || cp == 'w') {
                width += 11.25f;
            }
            else if (cp < 0x80) {
                width += 7.5f;
            }
            else if (cp <= 0xFFFF) {
                width += 15.5f;
            }
            else {
                width += 18.25f;
            }
        }
        return { width * s, lineH * s };
    }

    struct TestSandbox {
        Shadow::GuiContext* Ctx = nullptr;

        explicit TestSandbox(Shadow::GuiContext* sharedCtx, Shadow::Vec2 displaySize = { 1280.f, 720.f }) {
            Ctx = Shadow::CreateContext(sharedCtx);
            Ctx->IO.DisplaySize = displaySize;
            Ctx->IO.DeltaTime = 1.0f / 60.0f;
            Ctx->DeltaTime = 1.0 / 60.0;
            Ctx->RealTimeSeconds = 1.0;
            // 隔离剪贴板，避免自动化测试污染系统剪贴板
            MockClipboardStorage().clear();
            Ctx->SetClipboardTextCallback = &MockSetClipboard;
            Ctx->GetClipboardTextCallback = &MockGetClipboard;

            const TestProfile* profile = g_ActiveProfile;
            if (profile != nullptr) {
                if (profile->FontMode == FontMetricMode::Host) {
                    if (sharedCtx && sharedCtx->IO.DisplaySize.x > 0.f && sharedCtx->IO.DisplaySize.y > 0.f) {
                        Ctx->IO.DisplaySize = sharedCtx->IO.DisplaySize;
                    }
                    else {
                        Ctx->IO.DisplaySize = profile->DisplaySize;
                    }
                }
                else {
                    Ctx->IO.DisplaySize = profile->DisplaySize;
                    Ctx->BackendSupportsTextPixelClipping = profile->PixelClipping;
                    Ctx->DefaultFont = Shadow::ShadowFont(reinterpret_cast<void*>(static_cast<uintptr_t>(0x1)));
                    Ctx->TextSizeFn = (profile->FontMode == FontMetricMode::Proportional)
                        ? &MockMeasureTextProportional
                        : &MockMeasureText;
                }
                if (profile->ApplyStyle) {
                    profile->ApplyStyle(Ctx->Style);
                }
            }
            else {
                // 未激活矩阵 Profile 时也与宿主字体/像素裁剪状态解耦，保证默认测试确定性
                Ctx->BackendSupportsTextPixelClipping = false;
                Ctx->DefaultFont = Shadow::ShadowFont(reinterpret_cast<void*>(static_cast<uintptr_t>(0x1)));
                Ctx->TextSizeFn = &MockMeasureText;
            }

            {
                ScopedContext sc(Ctx);
                Shadow::UpdateItemHeight();
            }
        }

        ~TestSandbox() {
            if (Ctx) {
                Shadow::DestroyContext(Ctx);
                Ctx = nullptr;
            }
        }

        TestSandbox(const TestSandbox&) = delete;
        TestSandbox& operator=(const TestSandbox&) = delete;

        void AdvanceTime(double dt = 1.0 / 60.0) {
            Ctx->DeltaTime = dt;
            Ctx->IO.DeltaTime = static_cast<float>(dt);
            Ctx->RealTimeSeconds += dt;
        }

        void ClickAt(Shadow::Vec2 pos, Shadow::ShadowMouseButton btn = Shadow::ShadowMouseButton_Left) {
            Shadow::AddMousePosEvent(pos.x, pos.y);
            Shadow::AddMouseButtonEvent(btn, true);
        }

        void ReleaseAt(Shadow::Vec2 pos, Shadow::ShadowMouseButton btn = Shadow::ShadowMouseButton_Left) {
            Shadow::AddMousePosEvent(pos.x, pos.y);
            Shadow::AddMouseButtonEvent(btn, false);
        }
    };

    inline std::string FormatFailedTestsReport(const std::vector<TestEntry>& tests) {
        size_t failedCount = 0;
        for (const auto& t : tests) {
            if (t.Status == TestStatus::Fail) {
                ++failedCount;
            }
        }
        if (failedCount == 0) {
            return {};
        }

        std::string report = std::format("Shadow Test Engine Failed Tests ({})\n", failedCount);
        for (const auto& t : tests) {
            if (t.Status != TestStatus::Fail) {
                continue;
            }
            report += std::format(
                "[FAIL] [{}] {} ({} chk, {} fail, {:.2f}ms)\n",
                t.Category,
                t.Name,
                t.Checks,
                t.Failures,
                t.TimeMs
            );
            if (!t.LastError.empty()) {
                report += std::format("  Error: {}\n", t.LastError);
            }
        }
        return report;
    }

    inline Shadow::Vec2 CalcResizeGripSamplePoint(Shadow::Vec2 winPos, Shadow::Vec2 winSize, float baseGripSize, float windowRounding) noexcept {
        const float effRound = Shadow::CalcEffectiveRounding(windowRounding, winSize);
        const float effGrip = Shadow::CalcEffectiveResizeGripSize(baseGripSize, effRound, winSize);
        const float safeMin = Shadow::CalcRoundedCornerSafePadding(effRound);
        const float dist = (safeMin + effGrip * 0.5f) * 0.5f;
        return { winPos.x + winSize.x - dist, winPos.y + winSize.y - dist };
    }

    inline float CalcMinWindowHeight(const Shadow::GuiContext* ctx, float contentH, float extra = 0.f) noexcept {
        const auto& st = ctx->Style;
        const float titleBarH = std::max(st.TitleBarMinHeight, ctx->ItemHeight + st.TitleBarPaddingY);
        const float padY = std::max(st.WindowPadding.y, Shadow::CalcRoundedCornerSafePadding(st.WindowRounding));
        return std::max(st.WindowMinSize.y, titleBarH + padY * 2.f + contentH + extra);
    }

    // 2. 自动化回归测试
    inline void Test_HashString(TestRunner& r, Shadow::GuiContext*) {
        constexpr size_t h1 = Shadow::HashString("ShadowTest");
        constexpr size_t h2 = Shadow::HashString("ShadowTest");
        constexpr size_t h3 = Shadow::HashString("ShadowTest2");
        SHADOW_TEST_CHECK(r, h1 == h2);
        SHADOW_TEST_CHECK(r, h1 != h3);
        SHADOW_TEST_CHECK(r, Shadow::HashString("") != 0);
    }

    inline void Test_UTF8Roundtrip(TestRunner& r, Shadow::GuiContext*) {
        const std::string src = "ASCII 中文😀 end";
        const std::wstring ws = Shadow::ToWString(src);
        const std::string dst = Shadow::ToUTF8(ws);
        SHADOW_TEST_CHECK_MSG(r, src == dst, std::format("got='{}'", dst));

        // 非法字节应解码为 U+FFFD
        const std::string bad("\xFF\xFE", 2);
        size_t nextPos = 0;
        const uint32_t cp = Shadow::DecodeUTF8Codepoint(bad, 0, nextPos);
        SHADOW_TEST_CHECK(r, cp == Shadow::UNICODE_REPLACEMENT_CHAR);
        SHADOW_TEST_CHECK(r, nextPos == 1);
    }

    inline void Test_UTF8Nav(TestRunner& r, Shadow::GuiContext*) {
        const std::string s = "A中😀B"; // 字节: 1 + 3 + 4 + 1 = 9
        SHADOW_TEST_CHECK(r, s.size() == 9);
        SHADOW_TEST_CHECK(r, Shadow::Utf8CountCodepoints(s, s.size()) == 4);
        SHADOW_TEST_CHECK(r, Shadow::Utf8CountCodepointsUpTo(s, s.size(), 2) == 2);
        SHADOW_TEST_CHECK(r, Shadow::Utf8AlignPos(s, 2) == 1);
        SHADOW_TEST_CHECK(r, Shadow::Utf8AlignPos(s, 6) == 4);
        SHADOW_TEST_CHECK(r, Shadow::Utf8NextCharPos(s, 0) == 1);
        SHADOW_TEST_CHECK(r, Shadow::Utf8NextCharPos(s, 1) == 4);
        SHADOW_TEST_CHECK(r, Shadow::Utf8NextCharPos(s, 4) == 8);
        SHADOW_TEST_CHECK(r, Shadow::Utf8PrevCharPos(s, 9) == 8);
        SHADOW_TEST_CHECK(r, Shadow::Utf8PrevCharPos(s, 8) == 4);
        SHADOW_TEST_CHECK(r, Shadow::Utf8PrevCharPos(s, 4) == 1);
        SHADOW_TEST_CHECK(r, Shadow::Utf8PrevCharPos(s, 1) == 0);
    }

    inline void Test_UTF8WidthSearch(TestRunner& r, Shadow::GuiContext*) {
        auto measure = [](std::string_view sv) -> Shadow::Vec2 {
            return MockMeasureText({}, 1.0f, false, sv);
            };
        const std::string s = "abcdefghij"; // 10 chars * 8px = 80px
        const size_t endB = Shadow::FindUtf8PrefixEndByWidth(s, 0, 32.0f, measure);
        SHADOW_TEST_CHECK(r, endB == 4);

        float outW = 0.0f;
        const size_t startB = Shadow::FindUtf8SuffixStartByWidth(s, s.size(), 32.0f, outW, measure);
        SHADOW_TEST_CHECK(r, startB == 6);
        SHADOW_TEST_CHECK_NEAR(r, outW, 32.0f, 0.01f);

        const std::string utf8 = "一二三四五六七八"; // 8 chars * 8px = 64px
        const size_t uEnd = Shadow::FindUtf8PrefixEndByWidth(utf8, 0, 24.0f, measure);
        SHADOW_TEST_CHECK(r, uEnd == 9); // 3 * 3 bytes
    }

    inline void Test_FilterInputCodepoint(TestRunner& r, Shadow::GuiContext*) {
        uint32_t cp = 'a';
        SHADOW_TEST_CHECK(r, Shadow::FilterInputCodepoint(cp, Shadow::ShadowInputTextFlags_CharsUppercase) && cp == 'A');

        cp = ' ';
        SHADOW_TEST_CHECK(r, !Shadow::FilterInputCodepoint(cp, Shadow::ShadowInputTextFlags_CharsNoBlank));

        cp = 'g';
        SHADOW_TEST_CHECK(r, !Shadow::FilterInputCodepoint(cp, Shadow::ShadowInputTextFlags_CharsHexadecimal));

        cp = 'F';
        SHADOW_TEST_CHECK(r, Shadow::FilterInputCodepoint(cp, Shadow::ShadowInputTextFlags_CharsHexadecimal));

        cp = 'e';
        SHADOW_TEST_CHECK(r, !Shadow::FilterInputCodepoint(cp, Shadow::ShadowInputTextFlags_CharsDecimal));
        SHADOW_TEST_CHECK(r, Shadow::FilterInputCodepoint(cp, Shadow::ShadowInputTextFlags_CharsScientific));

        cp = 0x07;
        SHADOW_TEST_CHECK(r, !Shadow::FilterInputCodepoint(cp, Shadow::ShadowInputTextFlags_None));
    }

    inline void Test_ColorHSV(TestRunner& r, Shadow::GuiContext*) {
        const std::array<Shadow::Color, 5> samples = {
            Shadow::Color{ 1.f, 0.f, 0.f, 1.f },
            Shadow::Color{ 0.f, 1.f, 0.f, 1.f },
            Shadow::Color{ 0.f, 0.f, 1.f, 1.f },
            Shadow::Color{ 0.35f, 0.62f, 0.91f, 1.f },
            Shadow::Color{ 0.5f, 0.5f, 0.5f, 1.f },
        };
        for (const auto& c : samples) {
            float h = 0.f, s = 0.f, v = 0.f;
            float rr = 0.f, gg = 0.f, bb = 0.f;
            Shadow::RGBtoHSV(c.r, c.g, c.b, h, s, v);
            Shadow::HSVtoRGB(h, s, v, rr, gg, bb);
            SHADOW_TEST_CHECK_NEAR(r, rr, c.r, 1e-3f);
            SHADOW_TEST_CHECK_NEAR(r, gg, c.g, 1e-3f);
            SHADOW_TEST_CHECK_NEAR(r, bb, c.b, 1e-3f);
        }
    }

    inline void Test_GeometryMath(TestRunner& r, Shadow::GuiContext*) {
        SHADOW_TEST_CHECK_NEAR(r, Shadow::CalcEffectiveRounding(20.f, { 30.f, 100.f }), 15.f, 1e-4f);
        SHADOW_TEST_CHECK_NEAR(r, Shadow::CalcEffectiveRounding(-5.f, { 30.f, 30.f }), 0.f, 1e-4f);
        SHADOW_TEST_CHECK_NEAR(r, Shadow::CalcRoundedCornerInsetAtOffset(10.f, 0.f), 10.f, 1e-4f);
        SHADOW_TEST_CHECK_NEAR(r, Shadow::CalcRoundedCornerInsetAtOffset(10.f, 10.f), 0.f, 1e-4f);
        SHADOW_TEST_CHECK_NEAR(r, Shadow::CalcRoundedCornerSafePadding(10.f), 10.f * Shadow::ROUNDED_CORNER_INSET_FACTOR, 1e-4f);
        SHADOW_TEST_CHECK_NEAR(r, Shadow::CalcEffectiveResizeGripSize(16.f, 10.f, { 200.f, 200.f }), 16.f + 10.f * Shadow::RESIZE_GRIP_DIAGONAL_OFFSET_FACTOR, 1e-4f);
        SHADOW_TEST_CHECK_NEAR(r, Shadow::CalcEffectiveResizeGripSize(16.f, 10.f, { 20.f, 20.f }), 10.f, 1e-4f);
        const int segSmall = Shadow::CalcCircleAutoSegmentCount(5.f);
        const int segLarge = Shadow::CalcCircleAutoSegmentCount(200.f);
        SHADOW_TEST_CHECK(r, segSmall >= Shadow::CIRCLE_AUTO_MIN_SEGMENTS);
        SHADOW_TEST_CHECK(r, segLarge > segSmall && segLarge <= Shadow::CIRCLE_AUTO_MAX_SEGMENTS);
    }

    inline void Test_BezierTessellation(TestRunner& r, Shadow::GuiContext*) {
        std::vector<Shadow::Vec2> pts;
        Shadow::TessellateBezierCubic({ 0.f, 0.f }, { 30.f, -80.f }, { 90.f, 80.f }, { 120.f, 0.f }, pts);
        SHADOW_TEST_CHECK(r, pts.size() >= 2);
        SHADOW_TEST_CHECK_NEAR(r, pts.front().x, 0.f, 1e-4f);
        SHADOW_TEST_CHECK_NEAR(r, pts.back().x, 120.f, 1e-4f);

        Shadow::TessellateBezierQuadratic({ 0.f, 0.f }, { 50.f, 50.f }, { 100.f, 0.f }, pts);
        SHADOW_TEST_CHECK(r, pts.size() >= 2);
        SHADOW_TEST_CHECK_NEAR(r, pts.back().x, 100.f, 1e-4f);
        const Shadow::Vec2 mid = Shadow::EvalBezierQuadratic({ 0.f, 0.f }, { 50.f, 50.f }, { 100.f, 0.f }, 0.5f);
        SHADOW_TEST_CHECK_NEAR(r, mid.x, 50.f, 1e-4f);
        SHADOW_TEST_CHECK_NEAR(r, mid.y, 25.f, 1e-4f);
    }

    inline void Test_ClipAndStacks(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        Shadow::PushClipRect({ 10.f, 10.f }, { 100.f, 100.f });
        Shadow::PushClipRect({ 50.f, 20.f }, { 150.f, 80.f });
        SHADOW_TEST_CHECK_NEAR(r, sb.Ctx->ClipMin.x, 50.f, 1e-4f);
        SHADOW_TEST_CHECK_NEAR(r, sb.Ctx->ClipMin.y, 20.f, 1e-4f);
        SHADOW_TEST_CHECK_NEAR(r, sb.Ctx->ClipMax.x, 100.f, 1e-4f);
        SHADOW_TEST_CHECK_NEAR(r, sb.Ctx->ClipMax.y, 80.f, 1e-4f);
        SHADOW_TEST_CHECK(r, Shadow::IsRectVisible({ 60.f, 30.f }, { 10.f, 10.f }));
        SHADOW_TEST_CHECK(r, !Shadow::IsRectVisible({ 10.f, 10.f }, { 10.f, 10.f }));
        Shadow::PopClipRect();
        SHADOW_TEST_CHECK_NEAR(r, sb.Ctx->ClipMin.x, 10.f, 1e-4f);
        Shadow::PopClipRect();
        SHADOW_TEST_CHECK(r, !sb.Ctx->ClippingEnabled);

        const float origAlpha = Shadow::GetStyle().Alpha;
        Shadow::PushStyleVar(Shadow::GuiStyleVar_Alpha, 0.25f);
        SHADOW_TEST_CHECK_NEAR(r, Shadow::GetStyle().Alpha, 0.25f, 1e-4f);
        Shadow::PopStyleVar();
        SHADOW_TEST_CHECK_NEAR(r, Shadow::GetStyle().Alpha, origAlpha, 1e-4f);

        Shadow::PushGamma(2.2f);
        SHADOW_TEST_CHECK_NEAR(r, Shadow::GetCurrentGamma(), 2.2f, 1e-4f);
        Shadow::PopGamma();
        SHADOW_TEST_CHECK_NEAR(r, Shadow::GetCurrentGamma(), Shadow::DEFAULT_GAMMA, 1e-4f);

        Shadow::BeginDisabled(true);
        Shadow::BeginDisabled(false); // 外层禁用时内层应强制继承
        SHADOW_TEST_CHECK(r, Shadow::IsDisabled());
        Shadow::EndDisabled();
        SHADOW_TEST_CHECK(r, Shadow::IsDisabled());
        Shadow::EndDisabled();
        SHADOW_TEST_CHECK(r, !Shadow::IsDisabled());

        Shadow::PushID("A");
        const size_t idA = Shadow::GetID("Btn");
        Shadow::PopID();
        Shadow::PushID("B");
        const size_t idB = Shadow::GetID("Btn");
        Shadow::PopID();
        SHADOW_TEST_CHECK(r, idA != idB);
    }

    inline void Test_DrawListCmds(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        Shadow::ShadowDrawList dl;
        dl.ChannelsSplit(2);
        dl.SetChannel(1);
        dl.AddLine({ 0.f, 0.f }, { 10.f, 10.f }, { 1.f, 1.f, 1.f, 1.f }, 2.f);
        dl.SetChannel(0);
        dl.AddRectFilled({ 0.f, 0.f }, { 20.f, 20.f }, { 1.f, 0.f, 0.f, 1.f });
        dl.ChannelsMerge();
        SHADOW_TEST_CHECK(r, dl.CmdBuffer.size() == 2);
        SHADOW_TEST_CHECK(r, dl.CmdBuffer[0].type == Shadow::ShadowDrawCmdType::RectFilled);
        SHADOW_TEST_CHECK(r, dl.CmdBuffer[1].type == Shadow::ShadowDrawCmdType::Line);

        // 无圆角矩形应拆分为 4 个 RectFilled
        const size_t beforeRect = dl.CmdBuffer.size();
        dl.AddRect({ 10.f, 10.f }, { 40.f, 40.f }, { 1.f, 1.f, 1.f, 1.f }, 2.f, 0.f, Shadow::ShadowDrawFlags_RoundCornersNone);
        SHADOW_TEST_CHECK(r, dl.CmdBuffer.size() - beforeRect == 4);

        const Shadow::Vec2 tri[3] = { { 0.f, 0.f },{ 20.f, 0.f },{ 10.f, 20.f } };
        dl.AddConvexPolyFilled(tri, 3, { 0.f, 1.f, 0.f, 1.f });
        dl.AddArcFilled({ 50.f, 50.f }, 10.f, 20.f, 0.f, 1.5f, { 0.f, 0.f, 1.f, 1.f }, 0, Shadow::ShadowDrawFlags_RoundCaps);
        dl.AddPieFilled({ 80.f, 50.f }, 20.f, 0.f, 4.5f, { 1.f, 1.f, 0.f, 1.f });
        SHADOW_TEST_CHECK(r, dl.CmdBuffer.size() == beforeRect + 9);
    }

    inline void Test_HotkeyModes(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        int key = Shadow::ShadowKey_F;
        Shadow::HotkeyMode mode = Shadow::HotkeyMode::HoldOn;
        bool active = false;
        Shadow::RegisterHotkey(&key, &mode, &active);

        Shadow::AddKeyEvent(Shadow::ShadowKey_F, true);
        Shadow::UpdateAllHotkeyStates();
        SHADOW_TEST_CHECK(r, active == true);

        mode = Shadow::HotkeyMode::HoldOff;
        Shadow::UpdateAllHotkeyStates();
        SHADOW_TEST_CHECK(r, active == false);

        mode = Shadow::HotkeyMode::ToggleOn;
        Shadow::UpdateAllHotkeyStates();
        SHADOW_TEST_CHECK(r, active == true);

        Shadow::AddKeyEvent(Shadow::ShadowKey_F, false);
        Shadow::UpdateAllHotkeyStates();
        SHADOW_TEST_CHECK(r, active == true); // Toggle 应保持

        Shadow::AddKeyEvent(Shadow::ShadowKey_F, true);
        Shadow::UpdateAllHotkeyStates();
        SHADOW_TEST_CHECK(r, active == false);

        mode = Shadow::HotkeyMode::AlwaysOn;
        Shadow::UpdateAllHotkeyStates();
        SHADOW_TEST_CHECK(r, active == true);

        mode = Shadow::HotkeyMode::None;
        Shadow::UpdateAllHotkeyStates();
        SHADOW_TEST_CHECK(r, active == false);

        // Escape 清空热键绑定
        sb.Ctx->AssigningHotkey = &key;
        Shadow::AddKeyEvent(Shadow::ShadowKey_Escape, true);
        SHADOW_TEST_CHECK(r, key == Shadow::ShadowKey_None);
        SHADOW_TEST_CHECK(r, sb.Ctx->AssigningHotkey == nullptr);
    }

    inline void Test_InputTextOps(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        std::string text;
        Shadow::Vec2 inputCenter{};
        auto drawFrame = [&]() {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 50.f, 50.f });
            Shadow::SetNextWindowSize({ 400.f, 200.f });
            Shadow::Begin("InputTestWin");
            Shadow::InputText("##t", text, Shadow::ShadowInputTextFlags_NoName | Shadow::ShadowInputTextFlags_EscapeClearsAll);
            const Shadow::Vec2 mn = Shadow::GetItemRectMin();
            const Shadow::Vec2 mx = Shadow::GetItemRectMax();
            inputCenter = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f };
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawFrame(); // 首帧布局
        sb.ClickAt(inputCenter);
        drawFrame(); // 聚焦
        sb.ReleaseAt(inputCenter);

        Shadow::AddInputCharactersUTF8("Hi中");
        drawFrame();
        SHADOW_TEST_CHECK_MSG(r, text == "Hi中", std::format("got='{}'", text));

        // 退格应按 UTF-8 字符删除整个“中”
        Shadow::AddKeyEvent(Shadow::ShadowKey_Backspace, true);
        drawFrame();
        Shadow::AddKeyEvent(Shadow::ShadowKey_Backspace, false);
        SHADOW_TEST_CHECK_MSG(r, text == "Hi", std::format("got='{}'", text));

        // Ctrl+A + Ctrl+C，取消选区到末尾再 Ctrl+V（确保粘贴确实写入内容）
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftCtrl, true);
        Shadow::AddKeyEvent(Shadow::ShadowKey_A, true);
        drawFrame();
        Shadow::AddKeyEvent(Shadow::ShadowKey_A, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_C, true);
        drawFrame();
        Shadow::AddKeyEvent(Shadow::ShadowKey_C, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftCtrl, false);
        SHADOW_TEST_CHECK(r, MockGetClipboard() == "Hi");
        Shadow::AddKeyEvent(Shadow::ShadowKey_End, true);
        drawFrame();
        Shadow::AddKeyEvent(Shadow::ShadowKey_End, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftCtrl, true);
        Shadow::AddKeyEvent(Shadow::ShadowKey_V, true);
        drawFrame();
        Shadow::AddKeyEvent(Shadow::ShadowKey_V, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftCtrl, false);
        SHADOW_TEST_CHECK_MSG(r, text == "HiHi", std::format("got='{}'", text));

        // EscapeClearsAll
        Shadow::AddKeyEvent(Shadow::ShadowKey_Escape, true);
        drawFrame();
        Shadow::AddKeyEvent(Shadow::ShadowKey_Escape, false);
        SHADOW_TEST_CHECK(r, text.empty());
    }

    inline void Test_Reg_MenuBarSwitch(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        Shadow::Vec2 fileCenter{};
        Shadow::Vec2 editCenter{};
        size_t fileId = 0;
        size_t editId = 0;

        auto drawFrame = [&](bool captureRects) {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 40.f, 40.f });
            Shadow::SetNextWindowSize({ 420.f, 260.f });
            Shadow::Begin("MenuWin", Shadow::ShadowWindowFlags_MenuBar);
            if (Shadow::BeginMenuBar()) {
                if (Shadow::BeginMenu("File")) {
                    Shadow::MenuItem("Open");
                }
                Shadow::EndMenu();
                if (captureRects) {
                    const auto mn = Shadow::GetItemRectMin();
                    const auto mx = Shadow::GetItemRectMax();
                    fileCenter = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f };
                    fileId = Shadow::GetItemID();
                }

                if (Shadow::BeginMenu("Edit")) {
                    Shadow::MenuItem("Copy");
                }
                Shadow::EndMenu();
                if (captureRects) {
                    const auto mn = Shadow::GetItemRectMin();
                    const auto mx = Shadow::GetItemRectMax();
                    editCenter = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f };
                    editId = Shadow::GetItemID();
                }
            }
            Shadow::EndMenuBar();
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawFrame(true);
        sb.ClickAt(fileCenter);
        drawFrame(false);
        SHADOW_TEST_CHECK(r, Shadow::IsPopupOpen(fileId));

        sb.ReleaseAt(fileCenter);
        Shadow::AddMousePosEvent(editCenter.x, editCenter.y);
        drawFrame(false);
        SHADOW_TEST_CHECK(r, Shadow::IsPopupOpen(editId));
        SHADOW_TEST_CHECK(r, !Shadow::IsPopupOpen(fileId));
    }

    inline void Test_Reg_MultiTabBarWidth(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        const auto& st = Shadow::GetStyle();
        const float padX = std::max(st.WindowPadding.x, Shadow::CalcRoundedCornerSafePadding(st.WindowRounding));
        const float minViewW = std::max(1.f, st.WindowMinSize.x - padX * 2.f);

        std::vector<std::string> wideLabels;
        float wideSumW = 0.f;
        for (int i = 0; wideLabels.size() < 6 || wideSumW <= minViewW + 20.f; ++i) {
            std::string lbl = std::format("LongTab_{}", i);
            wideSumW += Shadow::MeasureTextSize(lbl).x + st.TabExtraWidth + st.TabBarTabSpacing;
            wideLabels.push_back(std::move(lbl));
        }
        const float wideWinW = std::max(st.WindowMinSize.x, std::min(wideSumW * 0.5f, wideSumW - 16.f) + padX * 2.f);

        const float narrowContentW =
            Shadow::MeasureTextSize("A").x +
            Shadow::MeasureTextSize("B").x +
            (st.TabExtraWidth + st.TabBarTabSpacing) * 2.f;
        const float narrowWinW = std::max(st.WindowMinSize.x, narrowContentW + padX * 2.f + 40.f);
        const float narrowPosX = 20.f + wideWinW + 40.f;

        bool wideNeedsScroll = false;
        bool narrowNeedsScroll = false;

        auto drawFrame = [&]() {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f });
            Shadow::SetNextWindowSize({ wideWinW, std::max(200.f, st.WindowMinSize.y) });
            Shadow::Begin("WideWin");
            if (Shadow::BeginTabBar("WideTB", Shadow::ShadowTabBarFlags_FittingPolicyScroll)) {
                wideNeedsScroll = sb.Ctx->TabBarNeedsScrollbar;
                for (const auto& lbl : wideLabels) {
                    Shadow::BeginTabItem(lbl);
                    Shadow::EndTabItem();
                }
                Shadow::EndTabBar();
            }
            Shadow::End();

            Shadow::SetNextWindowPos({ narrowPosX, 20.f });
            Shadow::SetNextWindowSize({ narrowWinW, std::max(200.f, st.WindowMinSize.y) });
            Shadow::Begin("NarrowWin");
            if (Shadow::BeginTabBar("NarrowTB", Shadow::ShadowTabBarFlags_FittingPolicyScroll)) {
                narrowNeedsScroll = sb.Ctx->TabBarNeedsScrollbar;
                Shadow::BeginTabItem("A");
                Shadow::EndTabItem();
                Shadow::BeginTabItem("B");
                Shadow::EndTabItem();
                Shadow::EndTabBar();
            }
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawFrame();
        drawFrame();
        drawFrame();
        SHADOW_TEST_CHECK_MSG(r, wideNeedsScroll, "wide TabBar lost scrollbar");
        SHADOW_TEST_CHECK_MSG(r, !narrowNeedsScroll, "narrow TabBar polluted by wide TabBar");
    }

    inline void Test_Reg_PopupClickOutside(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        Shadow::Vec2 targetCenter{};
        bool phantomClicked = false;

        auto drawFrame = [&](bool openPopupNow) {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f });
            Shadow::SetNextWindowSize({ 500.f, 300.f });
            Shadow::Begin("PopWin");
            Shadow::Text("TargetItem");
            const auto mn = Shadow::GetItemRectMin();
            const auto mx = Shadow::GetItemRectMax();
            targetCenter = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f };
            phantomClicked = Shadow::IsItemClicked(Shadow::ShadowMouseButton_Left);

            if (openPopupNow) {
                Shadow::OpenPopup("TestPop");
                Shadow::SetNextWindowPos({ mx.x + 80.f, mx.y + 80.f });
            }
            if (Shadow::BeginPopup("TestPop")) {
                Shadow::Text("Inside");
            }
            Shadow::EndPopup();
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawFrame(true);
        SHADOW_TEST_CHECK(r, Shadow::IsPopupOpen("TestPop"));
        sb.ClickAt(targetCenter);
        drawFrame(false);
        SHADOW_TEST_CHECK(r, !Shadow::IsPopupOpen("TestPop"));
        SHADOW_TEST_CHECK_MSG(r, !phantomClicked, "IsItemClicked fired when dismissing popup");
    }

    inline void Test_Reg_NestedPopupClose(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        int sel = 0;
        const std::vector<std::string> items = { "One", "Two", "Three" };
        Shadow::Vec2 comboClick{};
        bool outerMarkedClosed = false;

        auto drawFrame = [&](bool openOuter) {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f });
            Shadow::SetNextWindowSize({ 420.f, 300.f });
            Shadow::Begin("Host");
            if (openOuter) {
                Shadow::OpenPopup("Outer");
                Shadow::SetNextWindowPos({ 60.f, 60.f });
            }
            if (Shadow::BeginPopup("Outer")) {
                Shadow::Combo("##C", &sel, items, Shadow::ShadowComboFlags_NoText);
                const auto mn = Shadow::GetItemRectMin();
                const auto mx = Shadow::GetItemRectMax();
                const auto& st = Shadow::GetStyle();
                const float triSize = sb.Ctx->ItemHeight * st.ComboArrowSizeRatio;
                comboClick = { mx.x - st.FramePadding.x - triSize * 0.5f, (mn.y + mx.y) * 0.5f };
                if (!sb.Ctx->PopupStack.empty()) {
                    outerMarkedClosed = sb.Ctx->PopupStack.back().Closed;
                }
            }
            Shadow::EndPopup();
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawFrame(true);                  // 打开 Outer
        sb.ClickAt(comboClick);
        drawFrame(false);                 // 打开 ##ComboPopup
        sb.ReleaseAt(comboClick);
        sb.ClickAt(comboClick);
        drawFrame(false);                 // 再次点击 Combo 收起子弹窗
        SHADOW_TEST_CHECK_MSG(r, !outerMarkedClosed, "Outer popup erroneously marked Closed=true");
        SHADOW_TEST_CHECK(r, Shadow::IsPopupOpen("Outer"));
    }

    inline void Test_Reg_SliderMinEqMax(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        Shadow::NewFrame();
        Shadow::SetNextWindowPos({ 20.f, 20.f });
        Shadow::SetNextWindowSize({ 400.f, 200.f });
        Shadow::Begin("SliderNaNWin");
        float v = 5.0f;
        Shadow::Slider("Same", &v, 5.0f, 5.0f);
        bool allFinite = true;
        if (sb.Ctx->CurrentWindow) {
            for (const auto& cmd : sb.Ctx->CurrentWindow->DrawList.GetCmdBuffer()) {
                if (!std::isfinite(cmd.pos.x) || !std::isfinite(cmd.pos.y) ||
                    !std::isfinite(cmd.size.x) || !std::isfinite(cmd.size.y)) {
                    allFinite = false;
                    break;
                }
            }
        }
        Shadow::End();
        Shadow::Render();
        SHADOW_TEST_CHECK_MSG(r, allFinite, "Slider produced NaN/Inf draw cmd when min == max");
    }

    inline void Test_Reg_TextWrappedBounds(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        Shadow::NewFrame();
        Shadow::SetNextWindowPos({ 20.f, 20.f });
        Shadow::SetNextWindowSize({ 400.f, 200.f });
        Shadow::Begin("WrapWin");
        Shadow::TextWrapped({ 1.f, 1.f, 1.f, 1.f }, "");
        const float emptyH = Shadow::GetItemRectSize().y;

        Shadow::Button("LeftBtn");
        const float leftMaxX = Shadow::GetItemRectMax().x;
        Shadow::SameLine();
        Shadow::TextWrapped({ 1.f, 1.f, 1.f, 1.f }, "Right");
        const float rightMinX = Shadow::GetItemRectMin().x;
        Shadow::End();
        Shadow::Render();

        SHADOW_TEST_CHECK_MSG(r, emptyH >= 0.0f, std::format("empty height={:.2f}", emptyH));
        SHADOW_TEST_CHECK_MSG(r, rightMinX >= leftMaxX, std::format("minX={:.1f} < leftMaxX={:.1f}", rightMinX, leftMaxX));
    }

    inline void Test_Reg_ColorPickerHex6(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        float cr = 1.f, cg = 0.f, cb = 0.f, ca = 0.5f;
        sb.Ctx->ColorPickerR = &cr;
        sb.Ctx->ColorPickerG = &cg;
        sb.Ctx->ColorPickerB = &cb;
        sb.Ctx->ColorPickerA = &ca;
        const size_t hexId = Shadow::GetID("##TestHex");
        sb.Ctx->InputBuffers[hexId] = "FF0000";
        Shadow::ApplyHexInput(hexId);
        SHADOW_TEST_CHECK_NEAR(r, ca, 0.5f, 1e-3f);
    }

    inline void Test_Reg_PopupNarrowListBox(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        const float listW = 150.f;
        std::string longText = "VERY_LONG_TEXT";
        while (Shadow::MeasureTextSize(longText).x <= listW * 1.5f) {
            longText += "_0123456789";
        }

        auto drawFrame = [&](bool openP) {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f });
            Shadow::SetNextWindowSize({ 600.f, 400.f });
            Shadow::Begin("PopListHost");
            if (openP) {
                Shadow::OpenPopup("LP");
                Shadow::SetNextWindowPos({ 60.f, 60.f });
            }
            if (Shadow::BeginPopup("LP")) {
                if (Shadow::BeginListBox("##Narrow", { listW, 80.f })) {
                    Shadow::Text(longText);
                }
                Shadow::EndListBox();
            }
            Shadow::EndPopup();
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawFrame(true);
        drawFrame(false);
        const auto it = sb.Ctx->Windows.find(Shadow::GetID("LP"));
        SHADOW_TEST_CHECK(r, it != sb.Ctx->Windows.end());
        if (it != sb.Ctx->Windows.end()) {
            const auto& st = Shadow::GetStyle();
            const float effRound = Shadow::CalcEffectiveRounding(st.PopupRounding, it->second.Size);
            const float expectedPadX = std::max(st.WindowPadding.x, Shadow::CalcRoundedCornerSafePadding(effRound));
            const float expectedW = std::max(st.PopupMinWidth, listW + expectedPadX * 2.f);
            SHADOW_TEST_CHECK_NEAR(r, it->second.Size.x, expectedW, 0.5f);
        }
    }

    inline void Test_Reg_StackBalance(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        Shadow::NewFrame();
        Shadow::Begin("BalanceWin", Shadow::ShadowWindowFlags_MenuBar);
        if (Shadow::BeginMenuBar()) {
            if (Shadow::BeginMenu("M")) {
                Shadow::MenuItem("I");
            }
            Shadow::EndMenu();
        }
        Shadow::EndMenuBar();
        if (Shadow::BeginTabBar("TB")) {
            if (Shadow::BeginTabItem("T1")) {
                if (Shadow::TreeNode("N1")) {
                    Shadow::Text("ok");
                }
                Shadow::TreePop();
                if (Shadow::BeginListBox("LB", { 120.f, 60.f })) {
                    Shadow::Text("item");
                }
                Shadow::EndListBox();
            }
            Shadow::EndTabItem();
            Shadow::BeginTabItem("T2");
            Shadow::EndTabItem();
            Shadow::EndTabBar();
        }
        Shadow::End();
        Shadow::Render();

        SHADOW_TEST_CHECK(r, sb.Ctx->BeginStack == 0);
        SHADOW_TEST_CHECK(r, sb.Ctx->PopupStack.empty());
        SHADOW_TEST_CHECK(r, sb.Ctx->TabBarStack == 0);
        SHADOW_TEST_CHECK(r, sb.Ctx->TabItemStack == 0);
        SHADOW_TEST_CHECK(r, sb.Ctx->TreeNodeStack == 0);
        SHADOW_TEST_CHECK(r, sb.Ctx->ListBoxStack == 0);
        SHADOW_TEST_CHECK(r, sb.Ctx->MenuBarStack == 0);
        SHADOW_TEST_CHECK(r, sb.Ctx->MenuStack == 0);
        SHADOW_TEST_CHECK(r, sb.Ctx->FontStack.empty());
        SHADOW_TEST_CHECK(r, sb.Ctx->ClipStack.empty());
        SHADOW_TEST_CHECK(r, sb.Ctx->StyleVarStack.empty());
        SHADOW_TEST_CHECK(r, sb.Ctx->StyleColorStack.empty());
    }

    inline void Test_Reg_SliderWidthCache(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        float val = 0.5f;
        auto drawFrame = [&](float mn, float mx, float step) {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f });
            Shadow::SetNextWindowSize({ 420.f, 160.f });
            Shadow::Begin("SliderCacheWin");
            Shadow::Slider("Dyn", &val, mn, mx, step);
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        Shadow::PushID("Dyn");
        const size_t sliderInputId = Shadow::GetID("##SliderInput");
        Shadow::PopID();

        drawFrame(0.f, 1.f, 1.f);
        const float wSmall = sb.Ctx->SliderInputWidthCache[sliderInputId];

        drawFrame(-10000.f, 10000.f, 0.001f);
        const float wLarge = sb.Ctx->SliderInputWidthCache[sliderInputId];

        SHADOW_TEST_CHECK_MSG(r, wLarge > wSmall, std::format("small={:.1f} large={:.1f}", wSmall, wLarge));
    }

    inline void Test_Reg_ToWStringMalformed(TestRunner& r, Shadow::GuiContext*) {
        const std::string overlong("\xC0\xAF", 2);
        const std::wstring wOverlong = Shadow::ToWString(overlong);
        SHADOW_TEST_CHECK_MSG(r, !wOverlong.empty() && static_cast<uint32_t>(wOverlong[0]) == Shadow::UNICODE_REPLACEMENT_CHAR,
            "overlong sequence decoded as ASCII");

        const std::string badCont("\xC2\x41", 2);
        const std::wstring wBadCont = Shadow::ToWString(badCont);
        SHADOW_TEST_CHECK_MSG(r, wBadCont.size() == 2 && static_cast<uint32_t>(wBadCont[0]) == Shadow::UNICODE_REPLACEMENT_CHAR && wBadCont[1] == L'A',
            "invalid continuation swallowed next ASCII char");

        const std::string surrogate("\xED\xA0\x80", 3);
        const std::wstring wSurr = Shadow::ToWString(surrogate);
        SHADOW_TEST_CHECK_MSG(r, !wSurr.empty() && static_cast<uint32_t>(wSurr[0]) == Shadow::UNICODE_REPLACEMENT_CHAR,
            "UTF-8 surrogate was not replaced with U+FFFD");

        const std::string outOfRange("\xF4\x90\x80\x80", 4);
        const std::wstring wOor = Shadow::ToWString(outOfRange);
        SHADOW_TEST_CHECK_MSG(r, !wOor.empty() && static_cast<uint32_t>(wOor[0]) == Shadow::UNICODE_REPLACEMENT_CHAR,
            "codepoint > U+10FFFF was dropped or not replaced");
    }

    inline void Test_Reg_InputFloatTrailingJunk(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        float v = 5.0f;
        Shadow::Vec2 inputCenter{};
        auto drawFrame = [&]() {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f });
            Shadow::SetNextWindowSize({ 360.f, 160.f });
            Shadow::Begin("InputFloatWin");
            Shadow::InputFloat("F", &v, 0.f, 0.f, "{:.3f}");
            const auto mn = Shadow::GetItemRectMin();
            const auto mx = Shadow::GetItemRectMax();
            inputCenter = { mx.x - Shadow::GetStyle().InputTextMinWidth * 0.5f, (mn.y + mx.y) * 0.5f };
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawFrame();
        sb.ClickAt(inputCenter);
        drawFrame();
        sb.ReleaseAt(inputCenter);

        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftCtrl, true);
        Shadow::AddKeyEvent(Shadow::ShadowKey_A, true);
        drawFrame();
        Shadow::AddKeyEvent(Shadow::ShadowKey_A, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftCtrl, false);

        Shadow::AddInputCharactersUTF8("12+3");
        drawFrame();
        SHADOW_TEST_CHECK_MSG(r, std::abs(v - 5.0f) < 1e-4f, std::format("partial parse updated v={:.3f}", v));
    }

    inline void Test_Reg_PopupInputFocusSteal(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        int sel = 0;
        const std::vector<std::string> items = { "One", "Two" };
        std::string buf = "abc";
        Shadow::Vec2 comboClick{};
        Shadow::Vec2 inputClick{};
        size_t inputId = 0;

        auto drawFrame = [&](bool openPop) {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f });
            Shadow::SetNextWindowSize({ 420.f, 320.f });
            Shadow::Begin("PopFocusHost");
            if (openPop) {
                Shadow::OpenPopup("PopFocus");
                Shadow::SetNextWindowPos({ 50.f, 50.f });
                Shadow::SetNextWindowSize({ 300.f, 200.f }, Shadow::ShadowCond_Once);
            }
            if (Shadow::BeginPopup("PopFocus")) {
                Shadow::Combo("##C", &sel, items, Shadow::ShadowComboFlags_NoText);
                const auto cmn = Shadow::GetItemRectMin();
                const auto cmx = Shadow::GetItemRectMax();
                const auto& st = Shadow::GetStyle();
                const float triSize = sb.Ctx->ItemHeight * st.ComboArrowSizeRatio;
                comboClick = { cmx.x - st.FramePadding.x - triSize * 0.5f, (cmn.y + cmx.y) * 0.5f };

                Shadow::InputText("##I", buf, Shadow::ShadowInputTextFlags_NoName);
                const auto imn = Shadow::GetItemRectMin();
                const auto imx = Shadow::GetItemRectMax();
                inputClick = { (imn.x + imx.x) * 0.5f, (imn.y + imx.y) * 0.5f };
                inputId = Shadow::GetItemID();
            }
            Shadow::EndPopup();
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawFrame(true);
        sb.ClickAt(inputClick);
        drawFrame(false);
        SHADOW_TEST_CHECK(r, sb.Ctx->ActiveInputId == inputId);
        sb.ReleaseAt(inputClick);

        sb.ClickAt(comboClick);
        drawFrame(false);
        SHADOW_TEST_CHECK_MSG(r, sb.Ctx->ActiveInputId != inputId, "InputText kept focus after clicking Combo inside BeginPopup");
    }

    inline void Test_ClipTextAndPixelClip(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        const std::string cjk = "一二三四五六七八九十";
        const Shadow::Vec2 cjkSize = Shadow::MeasureTextSize(cjk);
        const float textY = 12.f;
        const float clipMinX = 20.f;
        const float clipMinY = textY - 2.f;
        const float clipMaxY = textY + std::max(cjkSize.y, Shadow::MeasureTextSize("X").y) + 10.f;
        const float clipW = std::max(24.f, cjkSize.x * 0.75f);

        Shadow::SetBackendSupportsTextPixelClipping(false);
        Shadow::PushClipRect({ clipMinX, clipMinY }, { clipMinX + clipW, clipMaxY });

        Shadow::Vec2 outPos{};
        bool shouldDraw = false;
        const float cjkStartX = clipMinX - std::max(4.f, cjkSize.x * 0.25f);
        const std::string clipped = Shadow::ClipTextStringEx(cjk, { cjkStartX, textY }, outPos, shouldDraw, sb.Ctx->DefaultFont, 1.0f, false);
        SHADOW_TEST_CHECK(r, shouldDraw);
        SHADOW_TEST_CHECK(r, !clipped.empty());
        SHADOW_TEST_CHECK(r, outPos.x >= clipMinX);
        SHADOW_TEST_CHECK(r, Shadow::Utf8AlignPos(clipped, static_cast<int>(clipped.size())) == static_cast<int>(clipped.size()));

        // 触发长文本裁剪快速路径
        std::string longTxt(Shadow::INPUT_TEXT_SEARCH_CHUNK_BYTES + 40, 'X');
        while (Shadow::MeasureTextSize(longTxt).x <= clipW * 1.5f) {
            longTxt.append(16, 'X');
        }
        const std::string clippedLong = Shadow::ClipTextStringEx(longTxt, { clipMinX, textY }, outPos, shouldDraw, sb.Ctx->DefaultFont, 1.0f, false);
        SHADOW_TEST_CHECK(r, shouldDraw);
        SHADOW_TEST_CHECK(r, clippedLong.size() < longTxt.size());
        SHADOW_TEST_CHECK(r, Shadow::MeasureTextSize(clippedLong).x <= clipW + 0.01f);

        Shadow::ClipTextStringEx("Hidden", { clipMinX + clipW + 20.f, textY }, outPos, shouldDraw, sb.Ctx->DefaultFont, 1.0f, false);
        SHADOW_TEST_CHECK(r, !shouldDraw);
        Shadow::PopClipRect();

        // PixelClipping=true 时部分可见保留全文，完全不可见剔除
        Shadow::SetBackendSupportsTextPixelClipping(true);
        const auto& st = Shadow::GetStyle();
        const float pxClipW = std::max(16.f, Shadow::MeasureTextSize("ABCDEFGH").x * 0.5f);
        const float padMinX = std::max(1.0f, -st.TextShadowOffsetX);
        Shadow::ShadowDrawList dl;
        Shadow::PushClipRect({ clipMinX, clipMinY }, { clipMinX + pxClipW, clipMaxY });
        dl.AddText(sb.Ctx->DefaultFont, 1.0f, { 0.f, 0.f, 0.f, 1.f }, { 0.f, 0.f, 0.f, 1.f }, { clipMinX - 10.f, textY }, { 1.f, 1.f, 1.f, 1.f }, "ABCDEFGH", true, false);
        SHADOW_TEST_CHECK(r, dl.CmdBuffer.size() == 1 && dl.CmdBuffer[0].text == "ABCDEFGH");
        dl.AddText(sb.Ctx->DefaultFont, 1.0f, { 0.f, 0.f, 0.f, 1.f }, { 0.f, 0.f, 0.f, 1.f }, { clipMinX + pxClipW + padMinX + 20.f, textY }, { 1.f, 1.f, 1.f, 1.f }, "OFF", true, false);
        SHADOW_TEST_CHECK(r, dl.CmdBuffer.size() == 1);
        Shadow::PopClipRect();
    }

    inline void Test_ClipRectMath(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        Shadow::PushClipRect({ 10.f, 20.f }, { 50.f, 60.f });
        Shadow::Vec2 p = { 0.f, 10.f };
        Shadow::Vec2 sz = { 100.f, 100.f };
        Shadow::ClipRect(p, sz);
        SHADOW_TEST_CHECK_NEAR(r, p.x, 10.f, 1e-4f);
        SHADOW_TEST_CHECK_NEAR(r, p.y, 20.f, 1e-4f);
        SHADOW_TEST_CHECK_NEAR(r, sz.x, 40.f, 1e-4f);
        SHADOW_TEST_CHECK_NEAR(r, sz.y, 40.f, 1e-4f);

        Shadow::Vec2 outP = { 100.f, 100.f };
        Shadow::Vec2 outSz = { 20.f, 20.f };
        Shadow::ClipRect(outP, outSz);
        SHADOW_TEST_CHECK_NEAR(r, outSz.x, 0.f, 1e-4f);
        SHADOW_TEST_CHECK_NEAR(r, outSz.y, 0.f, 1e-4f);

        SHADOW_TEST_CHECK(r, Shadow::IsRectFullyVisible({ 15.f, 25.f }, { 20.f, 20.f }));
        SHADOW_TEST_CHECK(r, !Shadow::IsRectFullyVisible({ 5.f, 25.f }, { 20.f, 20.f }));

        Shadow::SetCursorScreenPos({ 20.f, 5.f });
        SHADOW_TEST_CHECK(r, Shadow::IsItemVerticallyClipped(10.f));
        Shadow::SetCursorScreenPos({ 20.f, 30.f });
        SHADOW_TEST_CHECK(r, !Shadow::IsItemVerticallyClipped(10.f));
        Shadow::SetCursorScreenPos({ 20.f, 70.f });
        SHADOW_TEST_CHECK(r, Shadow::IsItemVerticallyClipped(10.f));
        Shadow::PopClipRect();
    }

    inline void Test_InputCharUTF16Surrogate(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        // 😀 U+1F600 = 0xD83D 0xDE00
        Shadow::AddInputCharacterUTF16(0xD83D);
        SHADOW_TEST_CHECK(r, sb.Ctx->InputChars.empty());
        Shadow::AddInputCharacterUTF16(0xDE00);
        SHADOW_TEST_CHECK(r, sb.Ctx->InputChars.size() == 1 && sb.Ctx->InputChars[0] == 0x1F600);

        // 孤立低代理应丢弃
        sb.Ctx->InputChars.clear();
        Shadow::AddInputCharacterUTF16(0xDE00);
        SHADOW_TEST_CHECK(r, sb.Ctx->InputChars.empty());

        // 高代理后接普通字符：丢弃挂起高代理，保留普通字符
        Shadow::AddInputCharacterUTF16(0xD83D);
        Shadow::AddInputCharacterUTF16('A');
        SHADOW_TEST_CHECK(r, sb.Ctx->InputChars.size() == 1 && sb.Ctx->InputChars[0] == 'A');
    }

    inline void Test_InputTextModes(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        std::string pwd = "secret";
        std::string ro = "locked";
        std::string center = "12";
        Shadow::Vec2 pwdCenter{}, roCenter{}, cenCenter{};
        float cenTextX = -1.f;
        float cenBoxLeft = 0.f;
        float cenBoxWidth = 0.f;

        const auto& st = Shadow::GetStyle();
        const float winW = std::max(360.f, st.WindowMinSize.x);
        const float winH = CalcMinWindowHeight(sb.Ctx, 3.f * (sb.Ctx->ItemHeight + st.ItemSpacing.y));

        auto drawFrame = [&]() {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f });
            Shadow::SetNextWindowSize({ winW, winH });
            Shadow::Begin("InputModeWin");
            Shadow::InputText("##pwd", pwd, Shadow::ShadowInputTextFlags_NoName | Shadow::ShadowInputTextFlags_Password);
            {
                const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax();
                pwdCenter = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f };
            }
            Shadow::InputText("##ro", ro, Shadow::ShadowInputTextFlags_NoName | Shadow::ShadowInputTextFlags_ReadOnly | Shadow::ShadowInputTextFlags_EscapeClearsAll);
            {
                const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax();
                roCenter = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f };
            }
            Shadow::InputText("##cen", center, Shadow::ShadowInputTextFlags_NoName | Shadow::ShadowInputTextFlags_AlignCenter);
            {
                const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax();
                cenCenter = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f };
                cenBoxLeft = mn.x;
                cenBoxWidth = mx.x - mn.x;
            }
            cenTextX = -1.f;
            if (sb.Ctx->CurrentWindow) {
                for (const auto& cmd : sb.Ctx->CurrentWindow->DrawList.GetCmdBuffer()) {
                    if (cmd.type == Shadow::ShadowDrawCmdType::Text && cmd.text == "12") {
                        cenTextX = cmd.pos.x;
                    }
                }
            }
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawFrame();
        const float maxTextWidth = std::max(0.f, cenBoxWidth - st.FramePadding.x * 2.f);
        const float expectedCenterX = cenBoxLeft + st.FramePadding.x + (maxTextWidth - Shadow::MeasureTextSize(center).x) * 0.5f;
        // AlignCenter 非激活态应精确居中
        SHADOW_TEST_CHECK_NEAR(r, cenTextX, expectedCenterX, 0.5f);

        // 密码框屏蔽 Ctrl+C / Ctrl+X
        MockSetClipboard("");
        sb.ClickAt(pwdCenter);
        drawFrame();
        sb.ReleaseAt(pwdCenter);
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftCtrl, true);
        Shadow::AddKeyEvent(Shadow::ShadowKey_A, true);
        drawFrame();
        Shadow::AddKeyEvent(Shadow::ShadowKey_A, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_C, true);
        drawFrame();
        Shadow::AddKeyEvent(Shadow::ShadowKey_C, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_X, true);
        drawFrame();
        Shadow::AddKeyEvent(Shadow::ShadowKey_X, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftCtrl, false);
        SHADOW_TEST_CHECK(r, MockGetClipboard().empty());
        SHADOW_TEST_CHECK(r, pwd == "secret");

        // 只读框允许 Ctrl+A/C，拦截输入/退格/EscapeClearsAll
        sb.ClickAt(roCenter);
        drawFrame();
        sb.ReleaseAt(roCenter);
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftCtrl, true);
        Shadow::AddKeyEvent(Shadow::ShadowKey_A, true);
        drawFrame();
        Shadow::AddKeyEvent(Shadow::ShadowKey_A, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_C, true);
        drawFrame();
        Shadow::AddKeyEvent(Shadow::ShadowKey_C, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftCtrl, false);
        SHADOW_TEST_CHECK(r, MockGetClipboard() == "locked");
        Shadow::AddInputCharactersUTF8("XYZ");
        Shadow::AddKeyEvent(Shadow::ShadowKey_Backspace, true);
        drawFrame();
        Shadow::AddKeyEvent(Shadow::ShadowKey_Backspace, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_Escape, true);
        drawFrame();
        Shadow::AddKeyEvent(Shadow::ShadowKey_Escape, false);
        SHADOW_TEST_CHECK(r, ro == "locked");

        // AlignCenter 激活态仍精确居中
        sb.ClickAt(cenCenter);
        drawFrame();
        sb.ReleaseAt(cenCenter);
        SHADOW_TEST_CHECK_NEAR(r, cenTextX, expectedCenterX, 0.5f);
    }

    inline void Test_KeyRepeat(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        sb.Ctx->Style.KeyRepeatDelay = 0.25f;
        sb.Ctx->Style.KeyRepeatRate = 0.05f;

        Shadow::AddKeyEvent(Shadow::ShadowKey_RightArrow, true);
        Shadow::NewFrame();
        SHADOW_TEST_CHECK(r, sb.Ctx->KeyPressed[Shadow::ShadowKey_RightArrow]);
        Shadow::Render();

        // 延迟期内不触发连发
        sb.AdvanceTime(0.10);
        Shadow::NewFrame();
        SHADOW_TEST_CHECK(r, !sb.Ctx->KeyPressed[Shadow::ShadowKey_RightArrow]);
        Shadow::Render();

        // 超过延迟 + 速率后触发连发
        sb.AdvanceTime(0.22);
        Shadow::NewFrame();
        SHADOW_TEST_CHECK(r, sb.Ctx->KeyPressed[Shadow::ShadowKey_RightArrow]);
        Shadow::Render();

        // 释放后不再触发
        Shadow::AddKeyEvent(Shadow::ShadowKey_RightArrow, false);
        sb.AdvanceTime(0.10);
        Shadow::NewFrame();
        SHADOW_TEST_CHECK(r, !sb.Ctx->KeyPressed[Shadow::ShadowKey_RightArrow]);
        Shadow::Render();
    }

    inline void Test_IsItemHoveredDelays(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        const auto& st = Shadow::GetStyle();
        const float titleBarH = std::max(st.TitleBarMinHeight, sb.Ctx->ItemHeight + st.TitleBarPaddingY);
        const float winH = std::max(200.f, titleBarH + st.WindowPadding.y * 2.f + 2.f * (sb.Ctx->ItemHeight + st.ItemSpacing.y));

        Shadow::Vec2 btn1Center{}, btn2Center{};
        bool hovNone = false, hovStat = false, hovShort = false, hovNormNoShare = false, hov2Short = false, hov2ShortNoShare = false;

        auto drawFrame = [&](bool querySecond) {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f });
            Shadow::SetNextWindowSize({ std::max(360.f, st.WindowMinSize.x), winH });
            Shadow::Begin("HoverWin");
            Shadow::Button("H1");
            {
                const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax();
                btn1Center = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f };
            }
            if (!querySecond) {
                hovNone = Shadow::IsItemHovered(Shadow::ShadowHoveredFlags_DelayNone);
                hovStat = Shadow::IsItemHovered(Shadow::ShadowHoveredFlags_Stationary);
                hovNormNoShare = Shadow::IsItemHovered(Shadow::ShadowHoveredFlags_DelayNormal | Shadow::ShadowHoveredFlags_NoSharedDelay);
                hovShort = Shadow::IsItemHovered(Shadow::ShadowHoveredFlags_DelayShort);
            }
            Shadow::Button("H2");
            {
                const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax();
                btn2Center = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f };
            }
            if (querySecond) {
                hov2ShortNoShare = Shadow::IsItemHovered(Shadow::ShadowHoveredFlags_DelayShort | Shadow::ShadowHoveredFlags_NoSharedDelay);
                hov2Short = Shadow::IsItemHovered(Shadow::ShadowHoveredFlags_DelayShort);
            }
            Shadow::End();
            Shadow::Render();
            };

        drawFrame(false);
        const double subStepMS = std::max(1.0, std::min(st.HoverDelayShortMS, st.MouseStationaryTimeMS) * 0.25);
        Shadow::AddMousePosEvent(btn1Center.x, btn1Center.y);
        sb.AdvanceTime(subStepMS * 0.001);
        drawFrame(false);
        SHADOW_TEST_CHECK(r, hovNone);
        SHADOW_TEST_CHECK(r, !hovStat);
        SHADOW_TEST_CHECK(r, !hovShort);

        const double shortReadyMS = std::max(st.MouseStationaryTimeMS, st.HoverDelayShortMS);
        const double shortWaitMS = (st.HoverDelayNormalMS > shortReadyMS + 10.0)
            ? (shortReadyMS + 10.0)
            : (shortReadyMS + 1.0);
        sb.AdvanceTime(shortWaitMS * 0.001);
        drawFrame(false);
        SHADOW_TEST_CHECK(r, hovStat);
        SHADOW_TEST_CHECK(r, hovShort);
        if (st.HoverDelayNormalMS > shortWaitMS) {
            SHADOW_TEST_CHECK(r, !hovNormNoShare);
        }

        // SharedDelay 生效：切到 H2 后 DelayShort 立即可用，NoSharedDelay 仍为 false
        const double sharedStepMS = std::max(1.0, std::min(st.HoverSharedDelayMS, st.HoverDelayShortMS) * 0.25);
        Shadow::AddMousePosEvent(btn2Center.x, btn2Center.y);
        sb.AdvanceTime(sharedStepMS * 0.001);
        drawFrame(true);
        SHADOW_TEST_CHECK(r, hov2Short);
        SHADOW_TEST_CHECK(r, !hov2ShortNoShare);
    }

    inline void Test_ListClipperAccuracy(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        int drawnFixed = 0;
        float finalFixedY = 0.f;
        float startFixedY = 0.f;
        int autoStep1Start = -1;
        float finalAutoY = 0.f;
        float startAutoY = 0.f;

        const auto& st = Shadow::GetStyle();
        const float titleBarH = std::max(st.TitleBarMinHeight, sb.Ctx->ItemHeight + st.TitleBarPaddingY);
        const float winPadY = std::max(st.WindowPadding.y, Shadow::CalcRoundedCornerSafePadding(st.WindowRounding));
        const float winH = std::max(st.WindowMinSize.y, titleBarH + winPadY * 2.f + 2.f * (sb.Ctx->ItemHeight + st.ItemSpacing.y + 100.f + st.ItemSpacing.y));

        Shadow::NewFrame();
        Shadow::SetNextWindowPos({ 20.f, 20.f });
        Shadow::SetNextWindowSize({ 300.f, winH });
        Shadow::Begin("ClipperWin");
        if (Shadow::BeginListBox("Fixed", { 200.f, 100.f })) {
            startFixedY = Shadow::GetCursorPosY();
            Shadow::ListClipper clipper;
            clipper.Begin(1000, 20.f);
            while (clipper.Step()) {
                for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i) {
                    ++drawnFixed;
                }
            }
            finalFixedY = Shadow::GetCursorPosY();
        }
        Shadow::EndListBox();

        if (Shadow::BeginListBox("Auto", { 200.f, 100.f })) {
            startAutoY = Shadow::GetCursorPosY();
            Shadow::ListClipper clipper;
            clipper.Begin(500, -1.f);
            int pass = 0;
            while (clipper.Step()) {
                if (pass == 1) autoStep1Start = clipper.DisplayStart;
                for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i) {
                    Shadow::Dummy({ 80.f, 12.f });
                }
                ++pass;
            }
            finalAutoY = Shadow::GetCursorPosY();
        }
        Shadow::EndListBox();
        Shadow::End();
        Shadow::Render();

        const float expectedAutoStep = 12.f + sb.Ctx->Style.ItemSpacing.y;
        const int maxExpectedFixed = static_cast<int>(std::ceil(100.f / 20.f)) + 2;
        SHADOW_TEST_CHECK_MSG(r, drawnFixed > 0 && drawnFixed <= maxExpectedFixed,
            std::format("drawn={} maxExpected={}", drawnFixed, maxExpectedFixed));
        SHADOW_TEST_CHECK_NEAR(r, finalFixedY - startFixedY, 1000.f * 20.f, 0.5f);
        SHADOW_TEST_CHECK(r, autoStep1Start >= 1);
        SHADOW_TEST_CHECK_NEAR(r, finalAutoY - startAutoY, 500.f * expectedAutoStep, 0.5f);
    }

    inline void Test_EndPopupBackpatch(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        constexpr std::string_view kLabel = "Very Long Menu Label Here";
        constexpr std::string_view kShortcut = "Ctrl+Shift+S";

        Shadow::NewFrame();
        Shadow::SetNextWindowPos({ 20.f, 20.f });
        Shadow::SetNextWindowSize({ 600.f, 400.f });
        Shadow::Begin("BackpatchHost");
        Shadow::OpenPopup("BackpatchPop");
        Shadow::SetNextWindowPos({ 50.f, 50.f });
        if (Shadow::BeginPopup("BackpatchPop")) {
            Shadow::MenuItem(kLabel, kShortcut);
            if (Shadow::BeginMenu("Nested Long Submenu")) {
                Shadow::MenuItem("Inner");
            }
            Shadow::EndMenu();
        }
        Shadow::EndPopup();
        Shadow::End();
        Shadow::Render();

        const auto it = sb.Ctx->Windows.find(Shadow::GetID("BackpatchPop"));
        SHADOW_TEST_CHECK(r, it != sb.Ctx->Windows.end());
        if (it != sb.Ctx->Windows.end()) {
            const auto& st = Shadow::GetStyle();
            const auto& win = it->second;
            const auto& cmds = win.DrawList.CmdBuffer;
            const float effRound = Shadow::CalcEffectiveRounding(st.PopupRounding, win.Size);
            const float padX = std::max(st.WindowPadding.x, Shadow::CalcRoundedCornerSafePadding(effRound));
            const float shortcutW = Shadow::MeasureTextSize(kShortcut).x;
            const float expectedMinW = Shadow::MeasureTextSize(kLabel).x + shortcutW + st.MenuShortcutSpacing + st.FramePadding.x * 2.f + padX * 2.f;
            const float expectedShortcutX = win.Pos.x + win.Size.x - padX - st.FramePadding.x - shortcutW;

            SHADOW_TEST_CHECK_MSG(r, win.Size.x >= expectedMinW - 0.5f,
                std::format("popupW={:.1f} expectedMinW={:.1f}", win.Size.x, expectedMinW));
            const bool splitBorder = (st.PopupRounding <= 0.0f);
            if (splitBorder) {
                SHADOW_TEST_CHECK(r, cmds.size() >= 5);
                if (cmds.size() >= 5) {
                    SHADOW_TEST_CHECK_NEAR(r, cmds[0].size.x, win.Size.x + 1.0f, 0.1f);
                    SHADOW_TEST_CHECK_NEAR(r, cmds[1].size.x, win.Size.x + 1.0f, 0.1f);
                    SHADOW_TEST_CHECK_NEAR(r, cmds[2].size.y, std::max(0.0f, win.Size.y - 1.0f), 0.1f);
                    SHADOW_TEST_CHECK_NEAR(r, cmds[3].size.y, std::max(0.0f, win.Size.y - 1.0f), 0.1f);
                    SHADOW_TEST_CHECK_NEAR(r, cmds[4].size.x, win.Size.x - st.PopupFillInset, 0.1f);
                }
            }
            else {
                SHADOW_TEST_CHECK(r, cmds.size() >= 2);
                if (cmds.size() >= 2) {
                    SHADOW_TEST_CHECK_NEAR(r, cmds[0].size.x, win.Size.x, 0.1f);
                    SHADOW_TEST_CHECK_NEAR(r, cmds[1].size.x, win.Size.x - st.PopupFillInset, 0.1f);
                }
            }
            bool labelFull = false;
            bool foundShortcut = false;
            bool shortcutAligned = false;
            bool clipBackpatched = true;
            for (const auto& cmd : cmds) {
                if (cmd.clippingEnabled && cmd.clipMax.x > win.Pos.x + win.Size.x + 1.f) {
                    clipBackpatched = false;
                }
                if (cmd.type == Shadow::ShadowDrawCmdType::Text && cmd.text == kLabel) {
                    labelFull = true;
                }
                if (cmd.type == Shadow::ShadowDrawCmdType::Text && cmd.text == kShortcut) {
                    foundShortcut = true;
                    shortcutAligned = std::abs(cmd.pos.x - expectedShortcutX) <= 0.5f;
                }
            }
            SHADOW_TEST_CHECK(r, labelFull);
            SHADOW_TEST_CHECK(r, foundShortcut && shortcutAligned);
            SHADOW_TEST_CHECK(r, clipBackpatched);
        }
    }

    inline void Test_PolylineAndPolygonRules(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        Shadow::ShadowDrawList dl;
        // 重复点过滤 + 闭合尾点去重
        const Shadow::Vec2 polyLoop[5] = {
            { 0.f, 0.f },{ 0.01f, 0.01f },{ 50.f, 0.f },{ 50.f, 50.f },{ 0.01f, 0.f }
        };
        Shadow::PushPolylineCmd(&dl, polyLoop, nullptr, 5, { 1.f, 1.f, 1.f, 1.f }, 2.f, Shadow::ShadowDrawFlags_Closed);
        SHADOW_TEST_CHECK(r, dl.CmdBuffer.size() == 1);
        SHADOW_TEST_CHECK(r, dl.CmdBuffer[0].points.size() == 3 && dl.CmdBuffer[0].closed);

        // 2 点闭合折线应降级为非闭合
        const Shadow::Vec2 seg[2] = { { 0.f, 0.f },{ 20.f, 0.f } };
        Shadow::PushPolylineCmd(&dl, seg, nullptr, 2, { 1.f, 1.f, 1.f, 1.f }, 2.f, Shadow::ShadowDrawFlags_Closed);
        SHADOW_TEST_CHECK(r, dl.CmdBuffer.size() == 2 && !dl.CmdBuffer[1].closed);

        // 共线退化多边形应丢弃
        const Shadow::Vec2 deg[3] = { { 0.f, 0.f },{ 10.f, 0.f },{ 20.f, 0.f } };
        Shadow::PushPolygonFilledCmd(&dl, Shadow::ShadowDrawCmdType::ConvexPolyFilled, deg, 3, { 1.f, 1.f, 1.f, 1.f }, Shadow::ShadowDrawFlags_None);
        SHADOW_TEST_CHECK(r, dl.CmdBuffer.size() == 2);

        // 顺时针多边形应自动翻转为逆时针（有向面积 > 0）
        const Shadow::Vec2 cw[3] = { { 0.f, 0.f },{ 0.f, 30.f },{ 30.f, 0.f } };
        Shadow::PushPolygonFilledCmd(&dl, Shadow::ShadowDrawCmdType::ConcavePolyFilled, cw, 3, { 1.f, 1.f, 1.f, 1.f }, Shadow::ShadowDrawFlags_None);
        SHADOW_TEST_CHECK(r, dl.CmdBuffer.size() == 3);
        if (dl.CmdBuffer.size() == 3) {
            const auto& pts = dl.CmdBuffer[2].points;
            double area2 = 0.0;
            for (size_t i = 0; i < pts.size(); ++i) {
                const size_t j = (i + 1) % pts.size();
                area2 += static_cast<double>(pts[i].x) * pts[j].y - static_cast<double>(pts[j].x) * pts[i].y;
            }
            SHADOW_TEST_CHECK(r, area2 > 0.0);
        }

        // 裁剪区域外的多边形应被剔除
        Shadow::PushClipRect({ 100.f, 100.f }, { 200.f, 200.f });
        Shadow::PushPolygonFilledCmd(&dl, Shadow::ShadowDrawCmdType::ConvexPolyFilled, cw, 3, { 1.f, 1.f, 1.f, 1.f }, Shadow::ShadowDrawFlags_None);
        Shadow::PopClipRect();
        SHADOW_TEST_CHECK(r, dl.CmdBuffer.size() == 3);
    }

    inline void Test_WindowZOrderAndDrag(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        auto drawFrame = [&]() {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 50.f, 50.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSize({ 220.f, 200.f }, Shadow::ShadowCond_Once);
            Shadow::Begin("WinA");
            Shadow::End();

            Shadow::SetNextWindowPos({ 150.f, 50.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSize({ 220.f, 200.f }, Shadow::ShadowCond_Once);
            Shadow::Begin("WinB");
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawFrame();
        const size_t idA = Shadow::GetID("WinA");
        const size_t idB = Shadow::GetID("WinB");
        SHADOW_TEST_CHECK(r, sb.Ctx->WindowDisplayOrder.size() == 2 && sb.Ctx->WindowDisplayOrder.back() == idB);

        // 点击 WinA 未被遮挡区域：置顶并拖动
        sb.ClickAt({ 80.f, 100.f });
        drawFrame();
        SHADOW_TEST_CHECK(r, sb.Ctx->WindowDisplayOrder.back() == idA);

        Shadow::AddMousePosEvent(120.f, 130.f);
        drawFrame();
        sb.ReleaseAt({ 120.f, 130.f });
        drawFrame();
        SHADOW_TEST_CHECK_NEAR(r, sb.Ctx->Windows[idA].Pos.x, 90.f, 0.5f);
        SHADOW_TEST_CHECK_NEAR(r, sb.Ctx->Windows[idA].Pos.y, 80.f, 0.5f);
        SHADOW_TEST_CHECK_NEAR(r, sb.Ctx->Windows[idB].Pos.x, 150.f, 0.5f);
    }

    inline void Test_WindowResizeGripAndConstraints(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        const auto& st = Shadow::GetStyle();
        const float testRounding = 20.f;
        const Shadow::Vec2 testWinPos = { 100.f, 100.f };
        const Shadow::Vec2 testWinSize = { 300.f, 200.f };
        const float effGrip = Shadow::CalcEffectiveResizeGripSize(st.ResizeGripSize, testRounding, testWinSize);
        const Shadow::Vec2 insidePt = CalcResizeGripSamplePoint(testWinPos, testWinSize, st.ResizeGripSize, testRounding);
        Shadow::AddMousePosEvent(testWinPos.x + testWinSize.x - 0.5f, testWinPos.y + testWinSize.y - 0.5f); // 圆角外
        SHADOW_TEST_CHECK(r, !Shadow::IsMouseHoveringResizeGrip(testWinPos, testWinSize, effGrip, testRounding));
        Shadow::AddMousePosEvent(insidePt.x, insidePt.y); // 圆角内三角区
        SHADOW_TEST_CHECK(r, Shadow::IsMouseHoveringResizeGrip(testWinPos, testWinSize, effGrip, testRounding));

        const Shadow::Vec2 minC = { st.WindowMinSize.x + 20.f, st.WindowMinSize.y + 30.f };
        const Shadow::Vec2 maxC = { minC.x + 100.f, minC.y + 80.f };
        const Shadow::Vec2 initSize = { (minC.x + maxC.x) * 0.5f, (minC.y + maxC.y) * 0.5f };

        auto drawFrame = [&]() {
            Shadow::NewFrame();
            Shadow::SetNextWindowSizeConstraints(minC, maxC);
            Shadow::SetNextWindowPos({ 50.f, 50.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSize(initSize, Shadow::ShadowCond_Once);
            Shadow::Begin("ClampWin");
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawFrame();
        const size_t id = Shadow::GetID("ClampWin");
        const auto& win = sb.Ctx->Windows[id];
        const Shadow::Vec2 gripPt = CalcResizeGripSamplePoint(win.Pos, win.Size, st.ResizeGripSize, st.WindowRounding);
        sb.ClickAt(gripPt);
        drawFrame();
        Shadow::AddMousePosEvent(win.Pos.x + maxC.x + 400.f, win.Pos.y + maxC.y + 400.f);
        drawFrame();
        SHADOW_TEST_CHECK_NEAR(r, win.Size.x, maxC.x, 0.5f);
        SHADOW_TEST_CHECK_NEAR(r, win.Size.y, maxC.y, 0.5f);
        Shadow::AddMousePosEvent(win.Pos.x + 10.f, win.Pos.y + 10.f);
        drawFrame();
        SHADOW_TEST_CHECK_NEAR(r, win.Size.x, minC.x, 0.5f);
        SHADOW_TEST_CHECK_NEAR(r, win.Size.y, minC.y, 0.5f);
        sb.ReleaseAt({ win.Pos.x + 10.f, win.Pos.y + 10.f });
    }

    inline void Test_TabBarReorder(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        Shadow::Vec2 origin{};
        auto drawFrame = [&]() {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f });
            Shadow::SetNextWindowSize({ 400.f, 200.f });
            Shadow::Begin("ReorderWin");
            if (Shadow::BeginTabBar("ReorderTB", Shadow::ShadowTabBarFlags_Reorderable)) {
                origin = sb.Ctx->TabBarOrigin;
                Shadow::BeginTabItem("Tab0");
                Shadow::EndTabItem();
                Shadow::BeginTabItem("Tab1");
                Shadow::EndTabItem();
                Shadow::EndTabBar();
            }
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawFrame();
        const size_t tbId = Shadow::GetID("ReorderTB");
        const size_t id0 = Shadow::GetID("Tab0");
        const size_t id1 = Shadow::GetID("Tab1");

        const float w0 = sb.Ctx->TabWidthCache[id0];
        const float w1 = sb.Ctx->TabWidthCache[id1];
        const float sp = sb.Ctx->Style.TabBarTabSpacing;
        const float y = origin.y + sb.Ctx->ItemHeight * 0.5f;

        sb.ClickAt({ origin.x + w0 * 0.5f, y });
        drawFrame();
        Shadow::AddMousePosEvent(origin.x + w0 + sp + w1 * 0.75f, y);
        drawFrame();
        sb.ReleaseAt({ origin.x + w0 + sp + w1 * 0.75f, y });

        const auto& order = sb.Ctx->TabOrderMap[tbId];
        SHADOW_TEST_CHECK(r, order.size() == 2 && order[0] == id1 && order[1] == id0);
    }

    inline void Test_NestedPopupClickMiddle(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        auto drawFrame = [&](bool openBoth) {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f });
            Shadow::SetNextWindowSize({ 500.f, 360.f });
            Shadow::Begin("NestHost");
            if (openBoth) {
                Shadow::OpenPopup("OuterP");
                Shadow::SetNextWindowPos({ 50.f, 50.f });
            }
            if (Shadow::BeginPopup("OuterP")) {
                Shadow::Dummy({ 180.f, 120.f });
                if (openBoth) {
                    Shadow::OpenPopup("ChildP");
                    Shadow::SetNextWindowPos({ Shadow::GetWindowPos().x + 230.f, Shadow::GetWindowPos().y + 30.f });
                }
                if (Shadow::BeginPopup("ChildP")) {
                    Shadow::Dummy({ 100.f, 60.f });
                }
                Shadow::EndPopup();
            }
            Shadow::EndPopup();
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawFrame(true);
        SHADOW_TEST_CHECK(r, Shadow::IsPopupOpen("OuterP") && Shadow::IsPopupOpen("ChildP"));

        // 点击 Outer 内部但 Child 外部：应只关 Child，保留 Outer
        const auto& outerWin = sb.Ctx->Windows[Shadow::GetID("OuterP")];
        sb.ClickAt({ outerWin.Pos.x + outerWin.Size.x * 0.5f, outerWin.Pos.y + outerWin.Size.y * 0.5f });
        drawFrame(false);
        SHADOW_TEST_CHECK(r, Shadow::IsPopupOpen("OuterP"));
        SHADOW_TEST_CHECK(r, !Shadow::IsPopupOpen("ChildP"));
    }

    inline void Test_WindowNoMouseInputs(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        auto drawFrame = [&]() {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f });
            Shadow::SetNextWindowSize({ 300.f, 200.f });
            Shadow::Begin("BackWin");
            Shadow::End();

            Shadow::SetNextWindowPos({ 20.f, 20.f });
            Shadow::SetNextWindowSize({ 300.f, 200.f });
            Shadow::Begin("PassWin", Shadow::ShadowWindowFlags_NoMouseInputs);
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawFrame();
        Shadow::AddMousePosEvent(100.f, 100.f);
        drawFrame();
        SHADOW_TEST_CHECK(r, sb.Ctx->HoveredWindowId == Shadow::GetID("BackWin"));
    }

    inline void Test_StyleAndAlphaStacks(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        const Shadow::Color origText = Shadow::GetStyle().Colors[Shadow::GuiCol_Text];
        const Shadow::Color origBtn = Shadow::GetStyle().Colors[Shadow::GuiCol_Button];
        Shadow::PushStyleColor(Shadow::GuiCol_Text, { 1.f, 0.f, 0.f, 1.f });
        Shadow::PushStyleColor(Shadow::GuiCol_Button, { 0.f, 1.f, 0.f, 1.f });
        SHADOW_TEST_CHECK_NEAR(r, Shadow::GetStyle().Colors[Shadow::GuiCol_Text].r, 1.f, 1e-4f);
        SHADOW_TEST_CHECK_NEAR(r, Shadow::GetStyle().Colors[Shadow::GuiCol_Button].g, 1.f, 1e-4f);
        Shadow::PopStyleColor(5); // 越界弹栈应安全归零
        SHADOW_TEST_CHECK(r, sb.Ctx->StyleColorStack.empty());
        SHADOW_TEST_CHECK_NEAR(r, Shadow::GetStyle().Colors[Shadow::GuiCol_Text].r, origText.r, 1e-4f);
        SHADOW_TEST_CHECK_NEAR(r, Shadow::GetStyle().Colors[Shadow::GuiCol_Button].g, origBtn.g, 1e-4f);

        const float origItemH = sb.Ctx->ItemHeight;
        Shadow::PushStyleVar(Shadow::GuiStyleVar_FramePadding, { 10.f, 10.f });
        SHADOW_TEST_CHECK(r, sb.Ctx->ItemHeight > origItemH);
        Shadow::PopStyleVar();
        SHADOW_TEST_CHECK_NEAR(r, sb.Ctx->ItemHeight, origItemH, 1e-4f);

        Shadow::PushStyleVar(Shadow::GuiStyleVar_Alpha, 0.5f);
        Shadow::BeginDisabled(true);
        const float expectedA = 0.8f * 0.5f * Shadow::GetStyle().DisabledAlpha;
        SHADOW_TEST_CHECK_NEAR(r, Shadow::GetColor(Shadow::Color{ 1.f, 1.f, 1.f, 0.8f }).a, expectedA, 1e-4f);
        const float expectedColA = Shadow::GetStyle().Colors[Shadow::GuiCol_Text].a * 0.5f * Shadow::GetStyle().DisabledAlpha;
        SHADOW_TEST_CHECK_NEAR(r, Shadow::GetColor(Shadow::GuiCol_Text).a, expectedColA, 1e-4f);
        Shadow::EndDisabled();
        Shadow::PopStyleVar();

        Shadow::PushTextOutline(Shadow::Color{ 0.2f, 0.4f, 0.6f, 1.f });
        Shadow::PushTextOutline(); // 应继承上一层描边色
        SHADOW_TEST_CHECK(r, sb.Ctx->TextOutlineStack.size() == 2);
        SHADOW_TEST_CHECK_NEAR(r, sb.Ctx->TextOutlineStack.back().OutlineColor.b, 0.6f, 1e-4f);
        Shadow::PopTextOutline();
        Shadow::PopTextOutline();

        Shadow::PushGamma(0.0f);
        SHADOW_TEST_CHECK_NEAR(r, Shadow::GetCurrentGamma(), Shadow::DEFAULT_GAMMA, 1e-4f);
        Shadow::PopGamma();
        Shadow::PushGamma(-2.0f);
        SHADOW_TEST_CHECK_NEAR(r, Shadow::GetCurrentGamma(), Shadow::DEFAULT_GAMMA, 1e-4f);
        Shadow::PopGamma();
    }

    inline void Test_RoundedGeometryHelpers(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        Shadow::ShadowDrawList dl;
        // 无圆角应只输出 1 条填充矩形
        Shadow::DrawRectFilledClippedToRoundedRect(&dl, { 10.f, 10.f }, { 80.f, 40.f }, { 10.f, 10.f }, { 80.f, 40.f }, 0.f, { 1.f, 1.f, 1.f, 1.f });
        SHADOW_TEST_CHECK(r, dl.CmdBuffer.size() == 1);

        // 完全在外部应输出 0 条
        Shadow::DrawRectFilledClippedToRoundedRect(&dl, { 200.f, 200.f }, { 20.f, 20.f }, { 10.f, 10.f }, { 80.f, 40.f }, 10.f, { 1.f, 1.f, 1.f, 1.f });
        SHADOW_TEST_CHECK(r, dl.CmdBuffer.size() == 1);

        // 带圆角覆盖顶/中/底区域，所有扫描线必须严格位于圆弧内侧
        dl.Clear();
        const Shadow::Vec2 outerPos = { 10.f, 10.f };
        const Shadow::Vec2 outerSize = { 100.f, 60.f };
        const float radius = 12.f;
        Shadow::DrawRectFilledClippedToRoundedRect(&dl, outerPos, outerSize, outerPos, outerSize, radius, { 1.f, 1.f, 1.f, 1.f });
        SHADOW_TEST_CHECK(r, dl.CmdBuffer.size() > 3);
        bool allInsideRounded = true;
        for (const auto& cmd : dl.CmdBuffer) {
            const float yMid = cmd.pos.y + cmd.size.y * 0.5f;
            float inset = 0.f;
            if (yMid < outerPos.y + radius) {
                inset = Shadow::CalcRoundedCornerInsetAtOffset(radius, yMid - outerPos.y);
            }
            else if (yMid > outerPos.y + outerSize.y - radius) {
                inset = Shadow::CalcRoundedCornerInsetAtOffset(radius, (outerPos.y + outerSize.y) - yMid);
            }
            if (cmd.pos.x + 1e-3f < outerPos.x + inset || cmd.pos.x + cmd.size.x - 1e-3f > outerPos.x + outerSize.x - inset) {
                allInsideRounded = false;
                break;
            }
        }
        SHADOW_TEST_CHECK(r, allInsideRounded);

        // DrawResizeGripFilled：零尺寸不生成，圆角内每行 xRight 不越界圆弧
        dl.Clear();
        Shadow::DrawResizeGripFilled(&dl, { 0.f, 0.f }, { 100.f, 100.f }, 0.f, 10.f, { 1.f, 1.f, 1.f, 1.f });
        SHADOW_TEST_CHECK(r, dl.CmdBuffer.empty());

        const float gripSize = 20.f;
        const Shadow::Vec2 gripMin = { 80.f, 80.f };
        const float cornerR = 10.f;
        Shadow::DrawResizeGripFilled(&dl, gripMin, { 100.f, 100.f }, gripSize, cornerR, { 1.f, 1.f, 1.f, 1.f });
        SHADOW_TEST_CHECK(r, !dl.CmdBuffer.empty());
        bool gripValid = true;
        const float right = gripMin.x + gripSize;
        const float bottom = gripMin.y + gripSize;
        for (const auto& cmd : dl.CmdBuffer) {
            const float yMid = cmd.pos.y + cmd.size.y * 0.5f;
            const float xLeftExpected = gripMin.x + (bottom - yMid);
            float xRightExpected = right;
            if (yMid > bottom - cornerR) {
                const float dy = yMid - (bottom - cornerR);
                xRightExpected = right - cornerR + std::sqrt(std::max(0.f, cornerR * cornerR - dy * dy));
            }
            if (std::abs(cmd.pos.x - xLeftExpected) > 0.05f || cmd.pos.x + cmd.size.x > xRightExpected + 0.05f) {
                gripValid = false;
                break;
            }
        }
        SHADOW_TEST_CHECK(r, gripValid);
    }

    inline void Test_DrawListPrimitivesAndStacks(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        Shadow::ShadowDrawList dl;
        // AddGrid: step <= 1 应忽略，有效步长生成横竖线
        dl.AddGrid({ 0.f, 0.f }, { 100.f, 100.f }, 1.f, { 1.f, 1.f, 1.f, 1.f });
        SHADOW_TEST_CHECK(r, dl.CmdBuffer.empty());
        dl.AddGrid({ 0.f, 0.f }, { 100.f, 100.f }, 25.f, { 1.f, 1.f, 1.f, 1.f });
        SHADOW_TEST_CHECK(r, dl.CmdBuffer.size() == 6);

        // AddArc: 极小角度忽略，整圆转闭环，部分圆为开环
        dl.Clear();
        dl.AddArc({ 50.f, 50.f }, 20.f, 0.f, 0.f, { 1.f, 1.f, 1.f, 1.f });
        SHADOW_TEST_CHECK(r, dl.CmdBuffer.empty());
        dl.AddArc({ 50.f, 50.f }, 20.f, 0.f, 1.0f, { 1.f, 1.f, 1.f, 1.f });
        SHADOW_TEST_CHECK(r, dl.CmdBuffer.size() == 1 && !dl.CmdBuffer[0].closed);
        dl.AddArc({ 50.f, 50.f }, 20.f, 0.f, Shadow::SHADOW_TWO_PI, { 1.f, 1.f, 1.f, 1.f });
        SHADOW_TEST_CHECK(r, dl.CmdBuffer.size() == 2 && dl.CmdBuffer[1].closed);

        // AddPieFilled: <= PI 为凸多边形，> PI 为凹多边形，整圆为 CircleFilled
        dl.Clear();
        dl.AddPieFilled({ 50.f, 50.f }, 20.f, 0.f, 1.0f, { 1.f, 1.f, 1.f, 1.f });
        dl.AddPieFilled({ 50.f, 50.f }, 20.f, 0.f, 4.0f, { 1.f, 1.f, 1.f, 1.f });
        dl.AddPieFilled({ 50.f, 50.f }, 20.f, 0.f, Shadow::SHADOW_TWO_PI, { 1.f, 1.f, 1.f, 1.f });
        dl.AddPieFilled({ 50.f, 50.f }, 20.f, 0.f, 0.f, { 1.f, 1.f, 1.f, 1.f });
        SHADOW_TEST_CHECK(r, dl.CmdBuffer.size() == 3);
        if (dl.CmdBuffer.size() == 3) {
            SHADOW_TEST_CHECK(r, dl.CmdBuffer[0].type == Shadow::ShadowDrawCmdType::ConvexPolyFilled);
            SHADOW_TEST_CHECK(r, dl.CmdBuffer[1].type == Shadow::ShadowDrawCmdType::ConcavePolyFilled);
            SHADOW_TEST_CHECK(r, dl.CmdBuffer[2].type == Shadow::ShadowDrawCmdType::CircleFilled);
        }

        // AddPolyline 逐顶点颜色 + 闭合尾点去重时 colors 与 points 长度一致
        dl.Clear();
        const Shadow::Vec2 pts[5] = { { 0.f, 0.f },{ 30.f, 0.f },{ 30.f, 30.f },{ 0.f, 30.f },{ 0.01f, 0.01f } };
        const Shadow::Color cols[5] = {
            { 1.f, 0.f, 0.f, 1.f },{ 0.f, 1.f, 0.f, 1.f },
            { 0.f, 0.f, 1.f, 1.f },{ 1.f, 1.f, 0.f, 1.f },{ 1.f, 1.f, 1.f, 1.f }
        };
        dl.AddPolyline(pts, cols, 5, 2.f, Shadow::ShadowDrawFlags_Closed);
        SHADOW_TEST_CHECK(r, dl.CmdBuffer.size() == 1);
        if (dl.CmdBuffer.size() == 1) {
            SHADOW_TEST_CHECK(r, dl.CmdBuffer[0].points.size() == 4 && dl.CmdBuffer[0].colors.size() == 4);
        }

        // AddBezier 显式段数
        dl.Clear();
        dl.AddBezierCubic({ 0.f, 0.f }, { 10.f, 20.f }, { 20.f, -20.f }, { 30.f, 0.f }, { 1.f, 1.f, 1.f, 1.f }, 1.f, 8);
        dl.AddBezierQuadratic({ 0.f, 0.f }, { 15.f, 30.f }, { 30.f, 0.f }, { 1.f, 1.f, 1.f, 1.f }, 1.f, 6);
        SHADOW_TEST_CHECK(r, dl.CmdBuffer.size() == 2);
        if (dl.CmdBuffer.size() == 2) {
            SHADOW_TEST_CHECK(r, dl.CmdBuffer[0].points.size() == 9);
            SHADOW_TEST_CHECK(r, dl.CmdBuffer[1].points.size() == 7);
        }

        // TextPixelSnap / TextOutline / Gamma / Texture 栈传递
        dl.Clear();
        const Shadow::ShadowTexture dummyTex(reinterpret_cast<void*>(static_cast<uintptr_t>(0x42)));
        Shadow::PushTexture(dummyTex);
        Shadow::PushGamma(2.2f);
        Shadow::PushTextOutline(Shadow::Color{ 0.1f, 0.2f, 0.3f, 1.f });
        Shadow::PushTextPixelSnap(true);
        dl.AddText({ 10.4f, 20.6f }, { 1.f, 1.f, 1.f, 1.f }, "Snap");
        Shadow::PopTextPixelSnap();
        Shadow::PushTextPixelSnap(false);
        dl.AddText({ 10.4f, 20.6f }, { 1.f, 1.f, 1.f, 1.f }, "Free");
        Shadow::PopTextPixelSnap();
        Shadow::PopTextOutline();
        Shadow::PopGamma();
        dl.AddRectFilled({ 0.f, 0.f }, { 10.f, 10.f }, { 1.f, 1.f, 1.f, 1.f });
        Shadow::PopTexture();
        SHADOW_TEST_CHECK(r, dl.CmdBuffer.size() == 3);
        if (dl.CmdBuffer.size() == 3) {
            SHADOW_TEST_CHECK_NEAR(r, dl.CmdBuffer[0].pos.x, 10.f, 1e-4f);
            SHADOW_TEST_CHECK_NEAR(r, dl.CmdBuffer[0].pos.y, 21.f, 1e-4f);
            SHADOW_TEST_CHECK(r, dl.CmdBuffer[0].textOutline);
            SHADOW_TEST_CHECK_NEAR(r, dl.CmdBuffer[0].gamma, 2.2f, 1e-4f);
            SHADOW_TEST_CHECK_NEAR(r, dl.CmdBuffer[1].pos.x, 10.4f, 1e-4f);
            SHADOW_TEST_CHECK_NEAR(r, dl.CmdBuffer[1].pos.y, 20.6f, 1e-4f);
            SHADOW_TEST_CHECK(r, dl.CmdBuffer[2].texture == dummyTex);
        }
    }

    inline void Test_WindowCondAndFlags(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        const auto& st = Shadow::GetStyle();

        // ShadowCond_Once 与 ShadowCond_Always
        auto runCond = [&](Shadow::Vec2 pos, Shadow::ShadowCond cond) {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos(pos, cond);
            Shadow::SetNextWindowSize({ std::max(240.f, st.WindowMinSize.x), std::max(180.f, st.WindowMinSize.y) }, cond);
            Shadow::Begin("CondWin");
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };
        const size_t condId = Shadow::GetID("CondWin");
        runCond({ 40.f, 50.f }, Shadow::ShadowCond_Once);
        runCond({ 300.f, 300.f }, Shadow::ShadowCond_Once);
        SHADOW_TEST_CHECK_NEAR(r, sb.Ctx->Windows[condId].Pos.x, 40.f, 1e-3f);
        runCond({ 300.f, 300.f }, Shadow::ShadowCond_Always);
        SHADOW_TEST_CHECK_NEAR(r, sb.Ctx->Windows[condId].Pos.x, 300.f, 1e-3f);

        // NoMove / NoResize / NoScrollbar / NoTitleBar / TextAlign
        const Shadow::ShadowWindowFlags fStatic = Shadow::ShadowWindowFlags_NoMove | Shadow::ShadowWindowFlags_NoResize | Shadow::ShadowWindowFlags_NoScrollbar | Shadow::ShadowWindowFlags_NoTitleBar;
        const Shadow::Vec2 staticInitSize = { std::max(240.f, st.WindowMinSize.x), std::max(160.f, st.WindowMinSize.y) };
        const float titleInsetSafe = std::max(st.TitleBarTextOffsetX, Shadow::CalcRoundedCornerInsetAtOffset(st.WindowRounding, st.TitleBarTextOffsetY));
        const float titleInsetBase = titleInsetSafe * 2.f + 20.f;
        const float textWC = Shadow::MeasureTextSize("AlignC").x;
        const float textWR = Shadow::MeasureTextSize("AlignR").x;
        const float winCW = std::max(st.WindowMinSize.x, std::max(260.f, textWC + titleInsetBase));
        const float winRW = std::max(st.WindowMinSize.x, std::max(260.f, textWR + titleInsetBase));
        const float winCX = 50.f + staticInitSize.x + 40.f;
        const float winRX = winCX + winCW + 40.f;

        auto runStatic = [&]() {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 50.f, 50.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSize(staticInitSize, Shadow::ShadowCond_Once);
            Shadow::Begin("FlagStaticWin", fStatic);
            Shadow::Dummy({ 20.f, staticInitSize.y * 2.5f });
            Shadow::End();

            Shadow::SetNextWindowPos({ winCX, 50.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSize({ winCW, std::max(160.f, st.WindowMinSize.y) }, Shadow::ShadowCond_Once);
            Shadow::Begin("AlignC", Shadow::ShadowWindowFlags_TextAlignCenter);
            Shadow::End();

            Shadow::SetNextWindowPos({ winRX, 50.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSize({ winRW, std::max(160.f, st.WindowMinSize.y) }, Shadow::ShadowCond_Once);
            Shadow::Begin("AlignR", Shadow::ShadowWindowFlags_TextAlignRight);
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        runStatic();
        const auto& sWin = sb.Ctx->Windows[Shadow::GetID("FlagStaticWin")];
        const float effRoundS = Shadow::CalcEffectiveRounding(st.WindowRounding, sWin.Size);
        const float expectedPadYS = std::max(st.WindowPadding.y, Shadow::CalcRoundedCornerSafePadding(effRoundS));
        SHADOW_TEST_CHECK_NEAR(r, sWin.ContentStartY, sWin.Pos.y + expectedPadYS, 0.5f);
        SHADOW_TEST_CHECK_NEAR(r, sWin.CurrentScrollbarWidth, 0.f, 1e-4f);

        // 尝试拖拽和缩放应均无效
        const Shadow::Vec2 dragPt = { sWin.Pos.x + sWin.Size.x * 0.5f, sWin.Pos.y + sWin.Size.y * 0.5f };
        sb.ClickAt(dragPt);
        runStatic();
        Shadow::AddMousePosEvent(dragPt.x + 100.f, dragPt.y + 100.f);
        runStatic();
        sb.ReleaseAt({ dragPt.x + 100.f, dragPt.y + 100.f });
        SHADOW_TEST_CHECK_NEAR(r, sWin.Pos.x, 50.f, 0.5f);

        const Shadow::Vec2 resizePt = CalcResizeGripSamplePoint(sWin.Pos, sWin.Size, st.ResizeGripSize, st.WindowRounding);
        sb.ClickAt(resizePt);
        runStatic();
        Shadow::AddMousePosEvent(resizePt.x + 160.f, resizePt.y + 140.f);
        runStatic();
        sb.ReleaseAt({ resizePt.x + 160.f, resizePt.y + 140.f });
        SHADOW_TEST_CHECK_NEAR(r, sWin.Size.x, staticInitSize.x, 0.5f);

        // 标题居中与右对齐坐标验证
        float titleCenterX = -1.f, titleRightX = -1.f;
        const auto& winC = sb.Ctx->Windows[Shadow::GetID("AlignC")];
        const auto& winR = sb.Ctx->Windows[Shadow::GetID("AlignR")];
        for (const auto& cmd : winC.DrawList.CmdBuffer) {
            if (cmd.type == Shadow::ShadowDrawCmdType::Text && cmd.text == "AlignC") titleCenterX = cmd.pos.x;
        }
        for (const auto& cmd : winR.DrawList.CmdBuffer) {
            if (cmd.type == Shadow::ShadowDrawCmdType::Text && cmd.text == "AlignR") titleRightX = cmd.pos.x;
        }
        const float expectedCenterX = winC.Pos.x + (winC.Size.x - textWC) * 0.5f;
        const float effRoundR = Shadow::CalcEffectiveRounding(st.WindowRounding, winR.Size);
        const float titleInsetXR = std::max(st.TitleBarTextOffsetX, Shadow::CalcRoundedCornerInsetAtOffset(effRoundR, st.TitleBarTextOffsetY));
        const float expectedRightX = winR.Pos.x + winR.Size.x - titleInsetXR - textWR;
        SHADOW_TEST_CHECK_NEAR(r, titleCenterX, expectedCenterX, 0.5f);
        SHADOW_TEST_CHECK_NEAR(r, titleRightX, expectedRightX, 0.5f);
    }

    inline void Test_WindowScrollAndScrollbar(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        const auto& st = Shadow::GetStyle();
        const float titleBarH = std::max(st.TitleBarMinHeight, sb.Ctx->ItemHeight + st.TitleBarPaddingY);
        const float winW = std::max(260.f, st.WindowMinSize.x);
        const float winH = std::max(180.f, std::max(st.WindowMinSize.y, titleBarH + st.WindowPadding.y * 2.f + 120.f));

        float cursorLocalY = -1.f;
        float cursorScreenY = -1.f;
        float cursorAfterSetY = -1.f;
        auto drawFrame = [&](bool openBlockPopup) {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 40.f, 40.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSize({ winW, winH }, Shadow::ShadowCond_Once);
            Shadow::Begin("ScrollWin");
            cursorLocalY = Shadow::GetCursorPosY();
            cursorScreenY = Shadow::GetCursorScreenPos().y;
            Shadow::SetCursorPosY(30.f);
            cursorAfterSetY = Shadow::GetCursorPosY();
            Shadow::SetCursorPosY(0.f);
            Shadow::Dummy({ 100.f, winH * 6.f });
            if (openBlockPopup) {
                Shadow::OpenPopup("BlockPop");
                Shadow::SetNextWindowPos({ 40.f + winW + 80.f, 40.f });
            }
            if (Shadow::BeginPopup("BlockPop")) {
                Shadow::Dummy({ 80.f, 40.f });
            }
            Shadow::EndPopup();
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        const size_t id = Shadow::GetID("ScrollWin");
        drawFrame(false); // 预热填充 ContentHeight
        const auto& win = sb.Ctx->Windows[id];
        const float effRound = Shadow::CalcEffectiveRounding(st.WindowRounding, win.Size);
        const float bottomInset = std::max(st.WindowScrollBottomPadding, Shadow::CalcRoundedCornerSafePadding(effRound));
        const float viewHeight = std::max(st.WindowScrollMinViewHeight, (win.Pos.y + win.Size.y) - win.ContentStartY - bottomInset);
        const float maxScroll = std::max(0.f, win.ContentHeight - viewHeight);

        const float scroll0ScreenY = cursorScreenY;
        SHADOW_TEST_CHECK_NEAR(r, cursorLocalY, 0.f, 1e-3f);
        SHADOW_TEST_CHECK_NEAR(r, cursorAfterSetY, 30.f, 1e-3f);
        SHADOW_TEST_CHECK(r, win.CurrentScrollbarWidth > 0.f);

        // 滚轮向下滚动
        const Shadow::Vec2 winCenter = { win.Pos.x + win.Size.x * 0.5f, win.Pos.y + win.Size.y * 0.5f };
        Shadow::AddMousePosEvent(winCenter.x, winCenter.y);
        Shadow::AddMouseWheelEvent(-3.f);
        drawFrame(false);
        const float expectedWheel = std::min(maxScroll, 3.f * st.ScrollSpeed);
        SHADOW_TEST_CHECK_NEAR(r, win.ScrollY, expectedWheel, 0.5f);
        SHADOW_TEST_CHECK_NEAR(r, cursorLocalY, 0.f, 1e-3f);
        SHADOW_TEST_CHECK_NEAR(r, cursorScreenY, scroll0ScreenY - expectedWheel, 0.5f);

        // 滚动条轨道向下翻页 + 向上翻页
        Shadow::Vec2 trackPos{}, trackSize{};
        Shadow::GetWindowScrollbarTrackRect(win.Pos, win.Size, win.ContentStartY, effRound, trackPos, trackSize);
        const float scrollBeforePage = win.ScrollY;
        const float thumbHBefore = std::min(trackSize.y, std::max(st.ScrollbarThumbMinSize, (viewHeight / win.ContentHeight) * trackSize.y));
        const float thumbBottomBefore = trackPos.y + (maxScroll > 0.f ? (scrollBeforePage / maxScroll) * (trackSize.y - thumbHBefore) : 0.f) + thumbHBefore;
        const float trackCenterX = trackPos.x + trackSize.x * 0.5f;
        const float u = (win.Pos.x + win.Size.x) - trackCenterX;
        const float effGrip = Shadow::CalcEffectiveResizeGripSize(st.ResizeGripSize, effRound, win.Size);
        const float gripTopY = (win.Pos.y + win.Size.y) - std::max(0.f, effGrip - u);
        const float pageBottomY = (thumbBottomBefore + std::min(trackPos.y + trackSize.y, gripTopY)) * 0.5f;
        sb.ClickAt({ trackCenterX, pageBottomY });
        drawFrame(false);
        sb.ReleaseAt({ trackPos.x + trackSize.x * 0.5f, pageBottomY });
        SHADOW_TEST_CHECK_NEAR(r, win.ScrollY, std::min(maxScroll, scrollBeforePage + viewHeight), 0.5f);

        const float scrollAfterDown = win.ScrollY;
        const float pageTopY = trackPos.y + std::min(2.f, trackSize.y * 0.05f);
        sb.ClickAt({ trackPos.x + trackSize.x * 0.5f, pageTopY });
        drawFrame(false);
        sb.ReleaseAt({ trackPos.x + trackSize.x * 0.5f, pageTopY });
        SHADOW_TEST_CHECK_NEAR(r, win.ScrollY, std::max(0.f, scrollAfterDown - viewHeight), 0.5f);

        // 拖拽滚动条滑块到底
        drawFrame(false);
        const float thumbH = std::min(trackSize.y, std::max(st.ScrollbarThumbMinSize, (viewHeight / win.ContentHeight) * trackSize.y));
        const float thumbY = trackPos.y + (maxScroll > 0.f ? (win.ScrollY / maxScroll) * (trackSize.y - thumbH) : 0.f);
        sb.ClickAt({ trackPos.x + trackSize.x * 0.5f, thumbY + thumbH * 0.5f });
        drawFrame(false);
        Shadow::AddMousePosEvent(trackPos.x + trackSize.x * 0.5f, trackPos.y + trackSize.y + 50.f);
        drawFrame(false);
        sb.ReleaseAt({ trackPos.x + trackSize.x * 0.5f, trackPos.y + trackSize.y + 50.f });
        SHADOW_TEST_CHECK_NEAR(r, win.ScrollY, maxScroll, 2.0f);

        // 弹窗打开时应屏蔽背景滚轮
        drawFrame(true);
        const float beforePopWheel = win.ScrollY;
        Shadow::AddMousePosEvent(winCenter.x, winCenter.y);
        Shadow::AddMouseWheelEvent(5.f);
        drawFrame(false);
        SHADOW_TEST_CHECK_NEAR(r, win.ScrollY, beforePopWheel, 1e-3f);
    }

    inline void Test_WindowOcclusionAndDragExclusivity(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        Shadow::Vec2 bgBtnCenter{};
        bool bgClicked = false;
        bool bgHovered = false;
        auto drawTwo = [&](bool showBg, bool showFg) {
            Shadow::NewFrame();
            if (showBg) {
                Shadow::SetNextWindowPos({ 40.f, 40.f }, Shadow::ShadowCond_Once);
                Shadow::SetNextWindowSize({ 260.f, 200.f }, Shadow::ShadowCond_Once);
                Shadow::Begin("OccBg");
                bgClicked = Shadow::Button("HiddenBtn");
                bgHovered = Shadow::IsItemHovered(Shadow::ShadowHoveredFlags_DelayNone);
                const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax();
                bgBtnCenter = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f };
                Shadow::End();
            }
            if (showFg) {
                Shadow::SetNextWindowPos({ 40.f, 40.f }, Shadow::ShadowCond_Once);
                Shadow::SetNextWindowSize({ 260.f, 200.f }, Shadow::ShadowCond_Once);
                Shadow::Begin("OccFg");
                Shadow::End();
            }
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawTwo(true, true);
        sb.ClickAt(bgBtnCenter);
        drawTwo(true, true);
        sb.ReleaseAt(bgBtnCenter);
        SHADOW_TEST_CHECK(r, !bgClicked);
        SHADOW_TEST_CHECK(r, !bgHovered);

        // 拖拽互斥：拖拽 OccFg 时经过 OccBg 不得带动 OccBg
        drawTwo(true, false);
        drawTwo(true, false); // 隐藏 2 帧后重开 OccFg
        drawTwo(true, true);
        const size_t bgId = Shadow::GetID("OccBg");
        const size_t fgId = Shadow::GetID("OccFg");
        SHADOW_TEST_CHECK(r, sb.Ctx->WindowDisplayOrder.back() == fgId);
        SHADOW_TEST_CHECK(r, sb.Ctx->FocusedWindowId == fgId);

        // 移动 OccBg 到左侧露出一部分，开始拖拽 OccFg 后移动到 OccBg 上方
        auto& bgWin = sb.Ctx->Windows[bgId];
        auto& fgWin = sb.Ctx->Windows[fgId];
        bgWin.Pos = { 40.f, 40.f };
        fgWin.Pos = { bgWin.Pos.x + bgWin.Size.x - 40.f, 40.f };
        const float fgStartX = fgWin.Pos.x;
        const Shadow::Vec2 dragStart = { fgWin.Pos.x + fgWin.Size.x * 0.5f, fgWin.Pos.y + fgWin.Size.y * 0.5f };
        const Shadow::Vec2 dragEnd = { bgWin.Pos.x + bgWin.Size.x * 0.5f, bgWin.Pos.y + bgWin.Size.y * 0.5f };
        drawTwo(true, true);
        sb.ClickAt(dragStart);
        drawTwo(true, true);
        Shadow::AddMousePosEvent(dragEnd.x, dragEnd.y);
        drawTwo(true, true);
        sb.ReleaseAt(dragEnd);
        SHADOW_TEST_CHECK_NEAR(r, bgWin.Pos.x, 40.f, 0.5f);
        SHADOW_TEST_CHECK_NEAR(r, fgWin.Pos.x, fgStartX + (dragEnd.x - dragStart.x), 0.5f);
    }

    inline void Test_ItemLifecycleAndVisibility(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        const auto& st = Shadow::GetStyle();
        const float titleBarH = std::max(st.TitleBarMinHeight, sb.Ctx->ItemHeight + st.TitleBarPaddingY);
        const float winH = std::max(200.f, titleBarH + st.WindowPadding.y * 2.f + 5.f * (sb.Ctx->ItemHeight + st.ItemSpacing.y));

        Shadow::Vec2 btnCenter{};
        Shadow::Vec2 disBtnCenter{}, disChkCenter{}, disSwCenter{}, disSelCenter{};
        bool active = false, activated = false, deactivated = false, visOk = false, visClipped = true;
        bool chk = false, sw = false, sel = false;
        bool disBtnClick = false;
        auto centerOfLast = []() -> Shadow::Vec2 {
            const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax();
            return { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f };
            };

        auto drawFrame = [&]() {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 30.f, 30.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSize({ std::max(320.f, st.WindowMinSize.x), winH }, Shadow::ShadowCond_Once);
            Shadow::Begin("LifeWin");
            Shadow::Button("Probe");
            active = Shadow::IsItemActive();
            activated = Shadow::IsItemActivated();
            deactivated = Shadow::IsItemDeactivated();
            visOk = Shadow::IsItemVisible();
            btnCenter = centerOfLast();

            Shadow::BeginDisabled(true);
            disBtnClick = Shadow::Button("DisBtn");
            disBtnCenter = centerOfLast();
            Shadow::Checkbox("DisChk", &chk);
            disChkCenter = centerOfLast();
            Shadow::Switch("DisSw", &sw);
            disSwCenter = centerOfLast();
            Shadow::Selectable("DisSel", &sel);
            disSelCenter = centerOfLast();
            Shadow::EndDisabled();

            Shadow::Dummy({ 10.f, winH * 2.f });
            Shadow::Button("OffScreen");
            visClipped = Shadow::IsItemVisible();
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawFrame();
        SHADOW_TEST_CHECK(r, !active && !activated && !deactivated);
        SHADOW_TEST_CHECK(r, visOk && !visClipped);

        sb.ClickAt(btnCenter);
        drawFrame();
        SHADOW_TEST_CHECK(r, active && activated && !deactivated);

        drawFrame(); // 持续按住
        SHADOW_TEST_CHECK(r, active && !activated && !deactivated);

        sb.ReleaseAt(btnCenter);
        drawFrame();
        SHADOW_TEST_CHECK(r, !active && !activated && deactivated);

        // 逐一点击每个禁用控件验证均被拦截
        bool anyDisBtnClick = false;
        for (const auto& pt : { disBtnCenter, disChkCenter, disSwCenter, disSelCenter }) {
            sb.ClickAt(pt);
            drawFrame();
            anyDisBtnClick = anyDisBtnClick || disBtnClick;
            sb.ReleaseAt(pt);
        }
        SHADOW_TEST_CHECK(r, !anyDisBtnClick && !chk && !sw && !sel);
    }

    inline void Test_LayoutSameLineIndentWrap(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        Shadow::NewFrame();
        Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Once);
        const auto& winSt = Shadow::GetStyle();
        const float winH = CalcMinWindowHeight(sb.Ctx, (40.f + winSt.ItemSpacing.y) + 6.f * (sb.Ctx->ItemHeight + winSt.ItemSpacing.y));
        Shadow::SetNextWindowSize({ std::max(360.f, winSt.WindowMinSize.x), winH }, Shadow::ShadowCond_Once);
        Shadow::Begin("LayoutWin");

        const float startX = Shadow::GetCursorScreenPos().x;
        Shadow::Button("Tall", { 50.f, 40.f });
        const float tallTop = Shadow::GetItemRectMin().y;
        Shadow::SameLine();
        Shadow::Button("Short", { 50.f, 20.f });
        const float shortRight = Shadow::GetItemRectMax().x;
        Shadow::SameLine(200.f);
        Shadow::Button("At200", { 40.f, 20.f });
        const float at200X = Shadow::GetItemRectMin().x;
        const float nextRowY = Shadow::GetCursorScreenPos().y;

        Shadow::Indent(16.f);
        const float indentX = Shadow::GetCursorPosX();
        Shadow::Unindent(50.f); // 应钳制到 0
        const float clampedIndentX = Shadow::GetCursorPosX();

        // PushTextWrapPos 嵌套只能收窄
        Shadow::PushTextWrapPos(200.f);
        const float wrap1 = sb.Ctx->TextWrapPosStack.back();
        Shadow::PushTextWrapPos(350.f);
        const float wrap2 = sb.Ctx->TextWrapPosStack.back();
        Shadow::PushTextWrapPos(80.f);
        const float wrap3 = sb.Ctx->TextWrapPosStack.back();
        Shadow::PopTextWrapPos();
        Shadow::PopTextWrapPos();
        Shadow::PopTextWrapPos();

        // TextWrapped 显式换行 + 超长 UTF-8 不截断码点
        const size_t beforeWrapCmds = sb.Ctx->CurrentWindow->DrawList.CmdBuffer.size();
        const float wrapW = std::max(1.0f, Shadow::MeasureTextSize("一二三四五六七八九十").x * 0.4f);
        Shadow::TextWrapped({ 1.f, 1.f, 1.f, 1.f }, "L1\n一二三四五六七八九十", { wrapW, 0.f });
        bool validUtf8Lines = true;
        size_t wrapLines = 0;
        for (size_t i = beforeWrapCmds; i < sb.Ctx->CurrentWindow->DrawList.CmdBuffer.size(); ++i) {
            const auto& cmd = sb.Ctx->CurrentWindow->DrawList.CmdBuffer[i];
            if (cmd.type == Shadow::ShadowDrawCmdType::Text) {
                ++wrapLines;
                size_t p = 0;
                while (p < cmd.text.size()) {
                    size_t np = p;
                    const uint32_t cp = Shadow::DecodeUTF8Codepoint(cmd.text, p, np);
                    if (cp == Shadow::UNICODE_REPLACEMENT_CHAR) {
                        validUtf8Lines = false;
                        break;
                    }
                    p = np;
                }
            }
        }
        Shadow::End();
        Shadow::Render();

        SHADOW_TEST_CHECK_NEAR(r, at200X, startX + 200.f, 0.5f);
        SHADOW_TEST_CHECK(r, shortRight > startX + 100.f);
        SHADOW_TEST_CHECK_NEAR(r, nextRowY, tallTop + 40.f + Shadow::GetStyle().ItemSpacing.y, 0.5f);
        SHADOW_TEST_CHECK_NEAR(r, indentX, 16.f, 0.5f);
        SHADOW_TEST_CHECK_NEAR(r, clampedIndentX, 0.f, 0.5f);
        SHADOW_TEST_CHECK_NEAR(r, wrap2, wrap1, 1e-3f);
        SHADOW_TEST_CHECK(r, wrap3 < wrap1);
        SHADOW_TEST_CHECK(r, wrapLines >= 3 && validUtf8Lines);
    }

    inline void Test_MenuBarAndMenuBehavior(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        Shadow::Vec2 fileCenter{}, toggleCenter{}, disCenter{}, sub1Center{}, sub2Center{};
        size_t fileId = 0, sub1Id = 0, sub2Id = 0;
        bool chk = false;

        auto drawFrame = [&](bool capture) {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 30.f, 30.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSize({ 420.f, 260.f }, Shadow::ShadowCond_Once);
            Shadow::Begin("MBWin", Shadow::ShadowWindowFlags_MenuBar);
            if (Shadow::BeginMenuBar()) {
                if (Shadow::BeginMenu("File")) {
                    Shadow::MenuItem("Toggle", "", &chk);
                    {
                        const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax();
                        toggleCenter = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f };
                    }
                    Shadow::MenuItem("Disabled", "", nullptr, false);
                    {
                        const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax();
                        disCenter = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f };
                    }
                    if (Shadow::BeginMenu("Sub1")) {
                        Shadow::MenuItem("S1Item");
                    }
                    Shadow::EndMenu();
                    sub1Id = Shadow::GetItemID();
                    {
                        const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax();
                        sub1Center = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f };
                    }
                    if (Shadow::BeginMenu("Sub2")) {
                        Shadow::MenuItem("S2Item");
                    }
                    Shadow::EndMenu();
                    sub2Id = Shadow::GetItemID();
                    {
                        const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax();
                        sub2Center = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f };
                    }
                }
                Shadow::EndMenu();
                fileId = Shadow::GetItemID();
                if (capture) {
                    const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax();
                    fileCenter = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f };
                }
            }
            Shadow::EndMenuBar();
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawFrame(true);
        // 打开 File，再点击 File 应关闭并复位 MenuBarClickedThisFrame
        sb.ClickAt(fileCenter);
        drawFrame(false);
        SHADOW_TEST_CHECK(r, Shadow::IsPopupOpen(fileId) && sb.Ctx->MenuBarClickedThisFrame);
        sb.ReleaseAt(fileCenter);
        sb.ClickAt(fileCenter);
        drawFrame(false);
        SHADOW_TEST_CHECK(r, !Shadow::IsPopupOpen(fileId) && !sb.Ctx->MenuBarClickedThisFrame);

        // 再次打开 File，悬停 Sub1 再切到 Sub2
        sb.ReleaseAt(fileCenter);
        sb.ClickAt(fileCenter);
        drawFrame(false);
        sb.ReleaseAt(fileCenter);
        Shadow::AddMousePosEvent(sub1Center.x, sub1Center.y);
        drawFrame(false);
        SHADOW_TEST_CHECK(r, Shadow::IsPopupOpen(sub1Id));
        Shadow::AddMousePosEvent(sub2Center.x, sub2Center.y);
        drawFrame(false);
        SHADOW_TEST_CHECK(r, Shadow::IsPopupOpen(sub2Id) && !Shadow::IsPopupOpen(sub1Id));

        // 点击禁用项不应关闭弹窗
        sb.ClickAt(disCenter);
        drawFrame(false);
        sb.ReleaseAt(disCenter);
        SHADOW_TEST_CHECK(r, Shadow::IsPopupOpen(fileId) && !chk);

        // 点击勾选菜单项应翻转布尔值并关闭弹窗
        sb.ClickAt(toggleCenter);
        drawFrame(false);
        sb.ReleaseAt(toggleCenter);
        SHADOW_TEST_CHECK(r, chk && !Shadow::IsPopupOpen(fileId) && !sb.Ctx->MenuBarClickedThisFrame);
    }

    inline void Test_TabBarScrollAndPinning(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        const auto& st = Shadow::GetStyle();
        const float padX = std::max(st.WindowPadding.x, Shadow::CalcRoundedCornerSafePadding(st.WindowRounding));
        const float minViewW = std::max(1.f, st.WindowMinSize.x - padX * 2.f);

        std::vector<std::string> tabLabels;
        float sumAllTabs = 0.f;
        float twoTabsW = 0.f;
        for (int i = 0; tabLabels.size() < 6 || sumAllTabs <= minViewW + 20.f; ++i) {
            std::string lbl = std::format("TabItem{}", i);
            const float tw = Shadow::MeasureTextSize(lbl).x + st.TabExtraWidth + st.TabBarTabSpacing;
            if (i < 2) twoTabsW += tw;
            sumAllTabs += tw;
            tabLabels.push_back(std::move(lbl));
        }
        const float desiredLo = twoTabsW + 16.f;
        const float desiredHi = std::max(desiredLo, sumAllTabs - 16.f);
        const float desiredViewW = std::clamp(sumAllTabs * 0.5f, desiredLo, desiredHi);
        const float winW = std::max(st.WindowMinSize.x, desiredViewW + padX * 2.f);

        Shadow::Vec2 savedTabBarOrigin{};
        bool tabBarNeedsScrollbar = false;
        float tabOriginY0 = 0.f, tabOriginYScrolled = 0.f;
        bool inactiveBodyRan = false;
        Shadow::Vec2 tab2Center{};

        auto drawFrame = [&](bool checkInactive) {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Once);
            const float tabBarH = sb.Ctx->ItemHeight + st.ItemSpacing.y + st.ScrollbarSize + st.TabBarScrollbarReserve + st.TabBarSeparatorHeight + st.WindowPadding.y;
            const float winH = CalcMinWindowHeight(sb.Ctx, tabBarH + sb.Ctx->ItemHeight + 24.f);
            Shadow::SetNextWindowSize({ winW, winH }, Shadow::ShadowCond_Once);
            Shadow::Begin("TBPinWin");
            if (Shadow::BeginTabBar("ScrollTB", Shadow::ShadowTabBarFlags_Reorderable | Shadow::ShadowTabBarFlags_FittingPolicyScroll)) {
                savedTabBarOrigin = sb.Ctx->TabBarOrigin;
                tabBarNeedsScrollbar = sb.Ctx->TabBarNeedsScrollbar;
                tabOriginY0 = savedTabBarOrigin.y;
                for (size_t i = 0; i < tabLabels.size(); ++i) {
                    const bool open = Shadow::BeginTabItem(tabLabels[i]);
                    if (i == 1) {
                        const float x0 = sb.Ctx->TabBarOrigin.x + sb.Ctx->TabWidthCache[Shadow::GetID("TabItem0")] + st.TabBarTabSpacing;
                        tab2Center = { x0 + sb.Ctx->TabWidthCache[Shadow::GetID("TabItem1")] * 0.5f, sb.Ctx->TabBarOrigin.y + sb.Ctx->ItemHeight * 0.5f };
                        if (checkInactive && open) inactiveBodyRan = true;
                    }
                    if (open) {
                        Shadow::Dummy({ 40.f, 400.f });
                    }
                    Shadow::EndTabItem();
                }
                Shadow::EndTabBar();
            }
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        const size_t tbId = Shadow::GetID("ScrollTB");
        const size_t winId = Shadow::GetID("TBPinWin");
        drawFrame(true);
        drawFrame(true); // 预热出现水平滚动条
        SHADOW_TEST_CHECK(r, !inactiveBodyRan);
        SHADOW_TEST_CHECK(r, tabBarNeedsScrollbar);
        const float baseOriginY = tabOriginY0;

        // 窗口纵向滚动后 TabBarOrigin.y 应保持固定
        sb.Ctx->Windows[winId].ScrollY = 80.f;
        drawFrame(true);
        tabOriginYScrolled = tabOriginY0;
        SHADOW_TEST_CHECK_NEAR(r, tabOriginYScrolled, baseOriginY, 0.5f);

        // TabBar 水平滚轮滚动
        Shadow::AddMousePosEvent(savedTabBarOrigin.x + 20.f, savedTabBarOrigin.y + 5.f);
        Shadow::AddMouseWheelEvent(-2.f);
        drawFrame(false);
        SHADOW_TEST_CHECK(r, sb.Ctx->TabBarScrollX[tbId] > 0.f);

        // 切换标签页应重置 ScrollY / ActiveInputId / FocusedSliderId
        sb.Ctx->TabBarScrollX[tbId] = 0.f;
        sb.Ctx->ActiveInputId = 0x1234;
        sb.Ctx->FocusedSliderId = 0x5678;
        sb.Ctx->Windows[winId].ScrollY = 60.f;
        drawFrame(false);
        sb.ClickAt(tab2Center);
        drawFrame(false);
        sb.ReleaseAt(tab2Center);
        SHADOW_TEST_CHECK(r, sb.Ctx->ActiveTabIdMap[tbId] == Shadow::GetID("TabItem1"));
        SHADOW_TEST_CHECK(r, sb.Ctx->ActiveInputId == 0 && sb.Ctx->FocusedSliderId == 0);
        SHADOW_TEST_CHECK_NEAR(r, sb.Ctx->Windows[winId].ScrollY, 0.f, 1e-3f);

        // 从右向左拖拽重排 TabItem1 到 TabItem0 左侧
        sb.ClickAt(tab2Center);
        drawFrame(false);
        Shadow::AddMousePosEvent(savedTabBarOrigin.x + 5.f, tab2Center.y);
        drawFrame(false);
        sb.ReleaseAt({ savedTabBarOrigin.x + 5.f, tab2Center.y });
        const auto& order = sb.Ctx->TabOrderMap[tbId];
        SHADOW_TEST_CHECK(r, order.size() == tabLabels.size() && order[0] == Shadow::GetID("TabItem1"));
    }

    inline void Test_ListBoxScrollAndNesting(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        Shadow::Vec2 savedWinPos{}, savedWinSize{};
        Shadow::Vec2 afterWinPos{}, afterWinSize{};
        float savedScrollY = 0.f, afterScrollY = 0.f;
        Shadow::Vec2 savedPad{}, afterPad{};
        Shadow::Vec2 mainLbCenter{};
        float beforeSkipY = 0.f, afterSkipY = 0.f;

        auto drawFrame = [&]() {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 30.f, 30.f }, Shadow::ShadowCond_Once);
            const auto& winSt = Shadow::GetStyle();
            const float winH = CalcMinWindowHeight(sb.Ctx, (sb.Ctx->ItemHeight + winSt.ItemSpacing.y) + (100.f + winSt.ItemSpacing.y));
            Shadow::SetNextWindowSize({ std::max(360.f, winSt.WindowMinSize.x), winH }, Shadow::ShadowCond_Once);
            Shadow::Begin("LBHostWin");
            savedWinPos = Shadow::GetWindowPos();
            savedWinSize = Shadow::GetWindowSize();
            savedScrollY = Shadow::GetScrollY();
            savedPad = Shadow::GetStyle().WindowPadding;

            if (Shadow::BeginListBox("MainLB", { 200.f, 100.f })) {
                for (int i = 0; i < 20; ++i) {
                    Shadow::Dummy({ 80.f, 20.f });
                }
            }
            Shadow::EndListBox();
            {
                const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax();
                mainLbCenter = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f };
            }

            afterWinPos = Shadow::GetWindowPos();
            afterWinSize = Shadow::GetWindowSize();
            afterScrollY = Shadow::GetScrollY();
            afterPad = Shadow::GetStyle().WindowPadding;

            // 离屏 ListBox (Skipped = true) 仍应推进父光标且保持栈平衡
            Shadow::Dummy({ 20.f, 400.f });
            beforeSkipY = Shadow::GetCursorPosY();
            const bool openedSkipped = Shadow::BeginListBox("OffLB", { 120.f, 60.f });
            SHADOW_TEST_CHECK(r, !openedSkipped);
            Shadow::EndListBox();
            afterSkipY = Shadow::GetCursorPosY();

            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        const size_t hostId = Shadow::GetID("LBHostWin");
        const size_t lbId = Shadow::GetID("MainLB");
        drawFrame(); // 预热填充高度
        SHADOW_TEST_CHECK_NEAR(r, afterWinPos.x, savedWinPos.x, 1e-3f);
        SHADOW_TEST_CHECK_NEAR(r, afterWinSize.x, savedWinSize.x, 1e-3f);
        SHADOW_TEST_CHECK_NEAR(r, afterScrollY, savedScrollY, 1e-3f);
        SHADOW_TEST_CHECK_NEAR(r, afterPad.x, savedPad.x, 1e-3f);
        const float expectedSkipAdvance = (sb.Ctx->ItemHeight + Shadow::GetStyle().ItemSpacing.y) + (60.f + Shadow::GetStyle().ItemSpacing.y);
        SHADOW_TEST_CHECK_NEAR(r, afterSkipY - beforeSkipY, expectedSkipAdvance, 0.5f);
        SHADOW_TEST_CHECK(r, sb.Ctx->StyleVarStack.empty() && sb.Ctx->ClipStack.empty());

        // 悬停 ListBox 滚动应作用于 ListBox 而非父窗口
        sb.Ctx->Windows[hostId].ScrollY = 0.f;
        Shadow::AddMousePosEvent(mainLbCenter.x, mainLbCenter.y);
        drawFrame(); // 让 HoveredListBoxIdPreviousFrame 生效
        Shadow::AddMouseWheelEvent(-2.f);
        drawFrame();
        SHADOW_TEST_CHECK(r, sb.Ctx->ListBoxScrollY[lbId] > 0.f);
        SHADOW_TEST_CHECK_NEAR(r, sb.Ctx->Windows[hostId].ScrollY, 0.f, 1e-3f);
    }

    inline void Test_TreeNodeStates(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        bool openDefault = false;
        float indentInside = 0.f, indentAfter = -1.f;
        float noIndentInside = -1.f;
        float fitWidth = 0.f, fullWidth = 0.f;
        Shadow::Vec2 defCenter{};

        auto drawFrame = [&]() {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Once);
            const auto& winSt = Shadow::GetStyle();
            const float winH = CalcMinWindowHeight(sb.Ctx, 3.f * (sb.Ctx->ItemHeight + winSt.ItemSpacing.y));
            Shadow::SetNextWindowSize({ std::max(360.f, winSt.WindowMinSize.x), winH }, Shadow::ShadowCond_Once);
            Shadow::Begin("TreeWin");

            openDefault = Shadow::TreeNode("DefNode", Shadow::ShadowTreeNodeFlags_DefaultOpen | Shadow::ShadowTreeNodeFlags_Framed);
            indentInside = sb.Ctx->IndentX;
            {
                const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax();
                defCenter = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f };
                fullWidth = mx.x - mn.x;
            }
            Shadow::TreePop();
            indentAfter = sb.Ctx->IndentX;

            Shadow::TreeNode("NoIndNode", Shadow::ShadowTreeNodeFlags_NoIndent);
            noIndentInside = sb.Ctx->IndentX;
            Shadow::TreePop();

            Shadow::TreeNode("Fit", Shadow::ShadowTreeNodeFlags_Framed | Shadow::ShadowTreeNodeFlags_FitText);
            fitWidth = Shadow::GetItemRectSize().x;
            Shadow::TreePop();

            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawFrame();
        SHADOW_TEST_CHECK(r, openDefault);
        SHADOW_TEST_CHECK_NEAR(r, indentInside, Shadow::GetStyle().TreeNodeIndent, 1e-3f);
        SHADOW_TEST_CHECK_NEAR(r, indentAfter, 0.f, 1e-3f);
        SHADOW_TEST_CHECK_NEAR(r, noIndentInside, 0.f, 1e-3f);
        const auto& st = Shadow::GetStyle();
        const float arrowSize = sb.Ctx->ItemHeight * st.TreeNodeArrowSizeRatio;
        const float expectedFitWidth = st.FramePadding.x * 2.f + arrowSize + st.TreeNodeTextSpacing + Shadow::MeasureTextSize("Fit").x;
        SHADOW_TEST_CHECK_NEAR(r, fitWidth, expectedFitWidth, 0.5f);
        SHADOW_TEST_CHECK(r, fitWidth < fullWidth);

        // 点击收起并保持记住状态
        sb.ClickAt(defCenter);
        drawFrame();
        sb.ReleaseAt(defCenter);
        drawFrame();
        SHADOW_TEST_CHECK(r, !openDefault);
    }

    inline void Test_TooltipIsolationAndCache(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        size_t winCmdsBefore = 0, winCmdsAfter = 0;
        Shadow::Vec2 posBefore{}, posAfter{}, sizeBefore{}, sizeAfter{}, curBefore{}, curAfter{};
        bool matchedCachedBg = false;

        auto drawFrame = [&]() {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 30.f, 30.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSize({ 320.f, 200.f }, Shadow::ShadowCond_Once);
            Shadow::Begin("TipHost");
            winCmdsBefore = sb.Ctx->CurrentWindow->DrawList.CmdBuffer.size();
            posBefore = Shadow::GetWindowPos();
            sizeBefore = Shadow::GetWindowSize();
            curBefore = Shadow::GetCursorScreenPos();

            Shadow::BeginTooltip();
            Shadow::Text("Tip 1");
            Shadow::Text("Tip 2 Longer");
            Shadow::EndTooltip();

            winCmdsAfter = sb.Ctx->CurrentWindow->DrawList.CmdBuffer.size();
            posAfter = Shadow::GetWindowPos();
            sizeAfter = Shadow::GetWindowSize();
            curAfter = Shadow::GetCursorScreenPos();
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        Shadow::AddMousePosEvent(100.f, 100.f);
        drawFrame();
        SHADOW_TEST_CHECK(r, winCmdsAfter == winCmdsBefore);
        SHADOW_TEST_CHECK(r, !sb.Ctx->TooltipDrawList.CmdBuffer.empty());
        SHADOW_TEST_CHECK_NEAR(r, posAfter.x, posBefore.x, 1e-3f);
        SHADOW_TEST_CHECK_NEAR(r, sizeAfter.x, sizeBefore.x, 1e-3f);
        SHADOW_TEST_CHECK_NEAR(r, curAfter.y, curBefore.y, 1e-3f);

        const auto& st = Shadow::GetStyle();
        const Shadow::Vec2 cached = sb.Ctx->TooltipSizeCache[0];
        const float effRound = Shadow::CalcEffectiveRounding(st.PopupRounding, cached);
        const float padX = std::max(st.WindowPadding.x, Shadow::CalcRoundedCornerSafePadding(effRound));
        const float padY = std::max(st.WindowPadding.y, Shadow::CalcRoundedCornerSafePadding(effRound));
        const float expMinW = Shadow::MeasureTextSize("Tip 2 Longer").x + padX * 2.f;
        const float expMinH = sb.Ctx->ItemHeight * 2.f + st.ItemSpacing.y + padY * 2.f;
        SHADOW_TEST_CHECK_MSG(r, cached.x >= expMinW - 0.5f && cached.y >= expMinH - 0.5f,
            std::format("cached=({:.1f},{:.1f}) expMin=({:.1f},{:.1f})", cached.x, cached.y, expMinW, expMinH));

        drawFrame(); // 第二帧应使用缓存尺寸绘制 Tooltip 背景
        for (const auto& cmd : sb.Ctx->TooltipDrawList.CmdBuffer) {
            if (cmd.type == Shadow::ShadowDrawCmdType::RectFilled &&
                std::abs(cmd.size.x - cached.x) < 0.5f &&
                std::abs(cmd.size.y - cached.y) < 0.5f) {
                matchedCachedBg = true;
                break;
            }
        }
        SHADOW_TEST_CHECK(r, matchedCachedBg);
    }

    inline void Test_PopupRoundingAndTextCompaction(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        Shadow::SetBackendSupportsTextPixelClipping(false);
        Shadow::GetStyle().PopupRounding = 8.f;

        bool parentRestored = false;
        auto drawFrame = [&](bool openPop, bool closeInside, bool noMove) {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSize({ 460.f, 320.f }, Shadow::ShadowCond_Once);
            Shadow::Begin("PopCompHost");
            const Shadow::Vec2 pPos = Shadow::GetWindowPos();
            const Shadow::Vec2 pSize = Shadow::GetWindowSize();
            if (openPop) {
                Shadow::OpenPopup("CompPop");
                Shadow::SetNextWindowPos({ 60.f, 60.f });
            }
            if (Shadow::BeginPopup("CompPop", noMove ? Shadow::ShadowWindowFlags_NoMove : Shadow::ShadowWindowFlags_None)) {
                Shadow::Text("KeepMe");
                const Shadow::Vec2 saved = Shadow::GetCursorScreenPos();
                const auto& st = Shadow::GetStyle();
                // 故意不经过 ItemSize，使 EndPopup 在回填 trueClipMax 时将其压缩剔除
                Shadow::GetWindowDrawList()->AddText({ saved.x + Shadow::MeasureTextSize("KeepMe").x + st.WindowPadding.x * 2.f + 100.f, saved.y }, { 1.f, 1.f, 1.f, 1.f }, "DropMe");
                if (closeInside) {
                    Shadow::CloseCurrentPopup();
                }
            }
            Shadow::EndPopup();
            parentRestored = (std::abs(Shadow::GetWindowPos().x - pPos.x) < 1e-3f &&
                std::abs(Shadow::GetWindowSize().x - pSize.x) < 1e-3f);
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawFrame(true, false, false);
        const size_t popId = Shadow::GetID("CompPop");
        const auto& win = sb.Ctx->Windows[popId];
        SHADOW_TEST_CHECK(r, parentRestored);
        SHADOW_TEST_CHECK(r, win.DrawList.CmdBuffer.size() >= 2);
        if (win.DrawList.CmdBuffer.size() >= 2) {
            SHADOW_TEST_CHECK(r, win.DrawList.CmdBuffer[0].type == Shadow::ShadowDrawCmdType::Rect);
            SHADOW_TEST_CHECK_NEAR(r, win.DrawList.CmdBuffer[0].size.x, win.Size.x, 0.1f);
        }
        bool foundKeep = false, foundDrop = false;
        for (const auto& cmd : win.DrawList.CmdBuffer) {
            if (cmd.type == Shadow::ShadowDrawCmdType::Text) {
                if (cmd.text == "KeepMe") foundKeep = true;
                if (cmd.text == "DropMe") foundDrop = true;
            }
        }
        SHADOW_TEST_CHECK(r, foundKeep && !foundDrop);

        // 拖拽弹窗移动
        const Shadow::Vec2 startPopPos = win.Pos;
        const Shadow::Vec2 grabPos = { startPopPos.x + win.Size.x * 0.5f, startPopPos.y + win.Size.y * 0.5f };
        sb.ClickAt(grabPos);
        drawFrame(false, false, false);
        Shadow::AddMousePosEvent(grabPos.x + 40.f, grabPos.y + 30.f);
        drawFrame(false, false, false);
        sb.ReleaseAt({ grabPos.x + 40.f, grabPos.y + 30.f });
        SHADOW_TEST_CHECK_NEAR(r, win.Pos.x, startPopPos.x + 40.f, 0.5f);
        SHADOW_TEST_CHECK_NEAR(r, win.Pos.y, startPopPos.y + 30.f, 0.5f);

        // NoMove 弹窗应拒绝拖拽移动
        const Shadow::Vec2 noMoveStartPos = win.Pos;
        const Shadow::Vec2 noMoveGrab = { noMoveStartPos.x + win.Size.x * 0.5f, noMoveStartPos.y + win.Size.y * 0.5f };
        sb.ClickAt(noMoveGrab);
        drawFrame(false, false, true);
        Shadow::AddMousePosEvent(noMoveGrab.x + 25.f, noMoveGrab.y + 15.f);
        drawFrame(false, false, true);
        sb.ReleaseAt({ noMoveGrab.x + 25.f, noMoveGrab.y + 15.f });
        SHADOW_TEST_CHECK_NEAR(r, win.Pos.x, noMoveStartPos.x, 0.5f);
        SHADOW_TEST_CHECK_NEAR(r, win.Pos.y, noMoveStartPos.y, 0.5f);

        // 内部提前关闭仍应完整恢复父窗口状态
        const Shadow::Vec2 savedPopSize = win.Size;
        drawFrame(false, true, false);
        SHADOW_TEST_CHECK(r, !Shadow::IsPopupOpen(popId) && parentRestored);
        SHADOW_TEST_CHECK_NEAR(r, win.Size.x, savedPopSize.x, 1e-3f);
    }

    inline void Test_SliderInteractionAndInput(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        float val = 50.f;
        Shadow::Vec2 trackStart{}, trackSize{}, valBoxCenter{};
        auto drawFrame = [&]() {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 30.f, 30.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSize({ 420.f, 180.f }, Shadow::ShadowCond_Once);
            Shadow::Begin("SliderIntWin");
            Shadow::Slider("Vol", &val, 0.f, 100.f, 5.f);
            const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax();
            Shadow::PushID("Vol");
            const size_t sid = Shadow::GetID("##SliderInput");
            Shadow::PopID();
            const float boxW = sb.Ctx->SliderInputWidthCache[sid];
            trackStart = { Shadow::GetWindowPos().x + Shadow::GetControlOffsetX(), mn.y };
            trackSize = { (mx.x - boxW - Shadow::GetStyle().ItemSpacing.x) - trackStart.x, mx.y - mn.y };
            valBoxCenter = { mx.x - boxW * 0.5f, (mn.y + mx.y) * 0.5f };
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        const size_t winId = Shadow::GetID("SliderIntWin");
        drawFrame();
        // 点击 75% 处 -> 75.0，向右拖出边界应钳制到 100.0 且不移动父窗口
        sb.ClickAt({ trackStart.x + trackSize.x * 0.75f, trackStart.y + trackSize.y * 0.5f });
        drawFrame();
        SHADOW_TEST_CHECK_NEAR(r, val, 75.f, 0.1f);
        Shadow::AddMousePosEvent(trackStart.x + trackSize.x + 120.f, trackStart.y + trackSize.y * 0.5f);
        drawFrame();
        SHADOW_TEST_CHECK_NEAR(r, val, 100.f, 0.1f);
        SHADOW_TEST_CHECK_NEAR(r, sb.Ctx->Windows[winId].Pos.x, 30.f, 0.5f);
        sb.ReleaseAt({ trackStart.x + trackSize.x + 120.f, trackStart.y + trackSize.y * 0.5f });
        drawFrame();

        // 聚焦状态方向键步进
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftArrow, true);
        drawFrame();
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftArrow, false);
        SHADOW_TEST_CHECK_NEAR(r, val, 95.f, 0.1f);

        // 右侧输入框输入超范围数值自动钳制
        sb.ClickAt(valBoxCenter);
        drawFrame();
        sb.ReleaseAt(valBoxCenter);
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftCtrl, true);
        Shadow::AddKeyEvent(Shadow::ShadowKey_A, true);
        drawFrame();
        Shadow::AddKeyEvent(Shadow::ShadowKey_A, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftCtrl, false);
        Shadow::AddInputCharactersUTF8("999");
        drawFrame();
        SHADOW_TEST_CHECK_NEAR(r, val, 100.f, 0.1f);
    }

    inline void Test_ComboBehavior(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        int sel = 0;
        int emptySel = -1;
        const std::vector<std::string> items = { "One", "Two", "Three" };
        const std::vector<std::string> emptyItems;
        int fitShort = 0, fitLong = 1;
        const std::vector<std::string> fitItems = { "Hi", "VeryLongOptionName" };
        Shadow::Vec2 comboClick{};
        bool changed = false;
        float wShort = 0.f, wLong = 0.f;
        bool sawUnknown = false;

        auto drawFrame = [&]() {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Once);
            const auto& winSt = Shadow::GetStyle();
            const float winH = CalcMinWindowHeight(sb.Ctx, 4.f * (sb.Ctx->ItemHeight + winSt.ItemSpacing.y));
            Shadow::SetNextWindowSize({ std::max(420.f, winSt.WindowMinSize.x), winH }, Shadow::ShadowCond_Once);
            Shadow::Begin("ComboBehWin");

            auto findComboBoxWidth = [&]() -> float {
                float w = 0.f;
                if (sb.Ctx->CurrentWindow) {
                    const float yMin = Shadow::GetItemRectMin().y - 1.f;
                    const float yMax = Shadow::GetItemRectMax().y + 1.f;
                    for (const auto& cmd : sb.Ctx->CurrentWindow->DrawList.CmdBuffer) {
                        if (cmd.type == Shadow::ShadowDrawCmdType::RectFilled && cmd.pos.y > yMin && cmd.pos.y < yMax) {
                            w = cmd.size.x;
                        }
                    }
                }
                return w;
                };

            changed = Shadow::Combo("Pick", &sel, items);
            {
                const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax();
                const auto& st = Shadow::GetStyle();
                const float triSize = sb.Ctx->ItemHeight * st.ComboArrowSizeRatio;
                comboClick = { mx.x - st.FramePadding.x - triSize * 0.5f, (mn.y + mx.y) * 0.5f };
            }
            Shadow::Combo("Empty", &emptySel, emptyItems);
            Shadow::Combo("FitS", &fitShort, fitItems, Shadow::ShadowComboFlags_FitText);
            wShort = findComboBoxWidth();
            Shadow::Combo("FitL", &fitLong, fitItems, Shadow::ShadowComboFlags_FitText);
            wLong = findComboBoxWidth();

            sawUnknown = false;
            if (sb.Ctx->CurrentWindow) {
                for (const auto& cmd : sb.Ctx->CurrentWindow->DrawList.CmdBuffer) {
                    if (cmd.type == Shadow::ShadowDrawCmdType::Text && cmd.text == "Unknown") {
                        sawUnknown = true;
                        break;
                    }
                }
            }

            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawFrame();
        SHADOW_TEST_CHECK(r, sawUnknown);
        SHADOW_TEST_CHECK(r, wShort > 0.f && wLong > wShort);

        // 打开下拉并选择第 3 项 ("Three")
        sb.ClickAt(comboClick);
        drawFrame();
        sb.ReleaseAt(comboClick);
        Shadow::PushID("Pick");
        const size_t popId = Shadow::GetID("##ComboPopup");
        Shadow::PopID();
        SHADOW_TEST_CHECK(r, Shadow::IsPopupOpen(popId));
        const auto& popWin = sb.Ctx->Windows[popId];
        const float popPadY = Shadow::CalcRoundedCornerSafePadding(Shadow::CalcEffectiveRounding(Shadow::GetStyle().PopupRounding, popWin.Size));
        const Shadow::Vec2 pickPos = { popWin.Pos.x + popWin.Size.x * 0.5f, popWin.Pos.y + popPadY + sb.Ctx->ItemHeight * 2.5f };
        sb.ClickAt(pickPos);
        drawFrame();
        sb.ReleaseAt(pickPos);
        SHADOW_TEST_CHECK(r, changed && sel == 2 && !Shadow::IsPopupOpen(popId));
    }

    inline void Test_ColorPickerInteraction(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        float cr = 0.f, cg = 0.f, cb = 0.f, ca = 1.f;
        float rNoA = 0.5f, gNoA = 0.5f, bNoA = 0.5f;
        Shadow::Vec2 swatchCenter{};
        auto drawFrame = [&]() {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSize({ 420.f, 360.f }, Shadow::ShadowCond_Once);
            Shadow::Begin("CPWin");
            Shadow::ColorPicker("Col", &cr, &cg, &cb, &ca);
            {
                const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax();
                const float boxW = mx.y - mn.y;
                swatchCenter = { mx.x - boxW * 0.5f, (mn.y + mx.y) * 0.5f };
            }
            Shadow::ColorPicker("NoAlpha", &rNoA, &gNoA, &bNoA, nullptr);
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawFrame();
        sb.ClickAt(swatchCenter);
        drawFrame(); // 打开弹窗
        sb.ReleaseAt(swatchCenter);
        Shadow::PushID("Col");
        const size_t popId = Shadow::GetID("##ColorPickerPopup");
        const size_t hexId = Shadow::GetID("##HexInput");
        Shadow::PopID();
        SHADOW_TEST_CHECK(r, Shadow::IsPopupOpen(popId));

        const auto& st = Shadow::GetStyle();
        const auto popPos = sb.Ctx->Windows[popId].Pos;
        const float svSize = st.CPSVSize;
        const float effPopRound = Shadow::CalcEffectiveRounding(st.PopupRounding, sb.Ctx->Windows[popId].Size);
        const float pad = std::max(st.CPPadding, Shadow::CalcRoundedCornerSafePadding(effPopRound));
        const Shadow::Vec2 svPos = { popPos.x + pad, popPos.y + pad };
        const Shadow::Vec2 huePos = { svPos.x + svSize + st.CPSpacing, svPos.y };
        const Shadow::Vec2 alphaPos = { huePos.x + st.CPHueWidth + st.CPSpacing, svPos.y };

        // 拖拽 SV 到右上角 -> S=1, V=1
        sb.ClickAt({ svPos.x + svSize * 0.99f, svPos.y + svSize * 0.01f });
        drawFrame();
        sb.ReleaseAt({ svPos.x + svSize * 0.99f, svPos.y + svSize * 0.01f });
        SHADOW_TEST_CHECK(r, sb.Ctx->ColorPickerS > 0.95f && sb.Ctx->ColorPickerV > 0.95f);

        // 拖拽 Hue 到中段
        sb.ClickAt({ huePos.x + st.CPHueWidth * 0.5f, huePos.y + svSize * 0.5f });
        drawFrame();
        sb.ReleaseAt({ huePos.x + st.CPHueWidth * 0.5f, huePos.y + svSize * 0.5f });
        SHADOW_TEST_CHECK_NEAR(r, sb.Ctx->ColorPickerH, 0.5f, 0.05f);

        // 拖拽 Alpha 到底部 -> A ~= 0
        sb.ClickAt({ alphaPos.x + st.CPAlphaWidth * 0.5f, alphaPos.y + svSize * 0.99f });
        drawFrame();
        sb.ReleaseAt({ alphaPos.x + st.CPAlphaWidth * 0.5f, alphaPos.y + svSize * 0.99f });
        SHADOW_TEST_CHECK(r, ca < 0.05f);

        // 8 位 Hex 与非法 Hex
        sb.Ctx->InputBuffers[hexId] = "11223344";
        Shadow::ApplyHexInput(hexId);
        SHADOW_TEST_CHECK_NEAR(r, cr, 0x11 / 255.f, 1e-3f);
        SHADOW_TEST_CHECK_NEAR(r, cg, 0x22 / 255.f, 1e-3f);
        SHADOW_TEST_CHECK_NEAR(r, cb, 0x33 / 255.f, 1e-3f);
        SHADOW_TEST_CHECK_NEAR(r, ca, 0x44 / 255.f, 1e-3f);

        sb.Ctx->InputBuffers[hexId] = "ZZZZZZ";
        Shadow::ApplyHexInput(hexId);
        SHADOW_TEST_CHECK_NEAR(r, cr, 0x11 / 255.f, 1e-3f);

        // NaN 通道安全格式化为 "00"
        cr = std::nanf("");
        drawFrame();
        SHADOW_TEST_CHECK(r, sb.Ctx->InputBuffers[hexId].starts_with("00"));
    }

    inline void Test_HotKeyCaptureAndModePopup(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        int simpleKey = Shadow::ShadowKey_None;
        int advKey = Shadow::ShadowKey_G;
        bool advActive = false;
        Shadow::HotkeyMode advMode = Shadow::HotkeyMode::HoldOn;
        bool simpleRet = false;
        Shadow::Vec2 simpleCenter{}, advCenter{};
        const auto& st = Shadow::GetStyle();

        auto drawFrame = [&]() {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Once);
            const float winH = CalcMinWindowHeight(sb.Ctx, 2.f * (sb.Ctx->ItemHeight + st.ItemSpacing.y));
            Shadow::SetNextWindowSize({ std::max(420.f, st.WindowMinSize.x), winH }, Shadow::ShadowCond_Once);
            Shadow::Begin("HKWin");
            const std::string simpleLabel = (sb.Ctx->AssigningHotkey == &simpleKey) ? "[Press Key]" : std::format("[{}]", Shadow::GetKeyName(simpleKey));
            simpleRet = Shadow::HotKey("Simple", &simpleKey);
            {
                const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax();
                const float btnW = Shadow::MeasureTextSize(simpleLabel).x + st.FramePadding.x * 2.f;
                simpleCenter = { mx.x - btnW * 0.5f, (mn.y + mx.y) * 0.5f };
            }
            const std::string advLabel = (sb.Ctx->AssigningHotkey == &advKey) ? "[Press Key]" : std::format("[{}]", Shadow::GetKeyName(advKey));
            Shadow::HotKey("Adv", &advKey, &advActive, &advMode);
            {
                const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax();
                const float itemH = mx.y - mn.y;
                const float dotSize = std::max(st.HotkeyDotSizeMin, itemH * st.HotkeyDotSizeRatio);
                const float btnW = Shadow::MeasureTextSize(advLabel).x + st.FramePadding.x * 2.f;
                const float btnRight = mx.x - dotSize - st.ItemSpacing.x;
                advCenter = { btnRight - btnW * 0.5f, (mn.y + mx.y) * 0.5f };
            }
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawFrame();
        // 左键进入绑定并捕获鼠标侧键 MouseX1（不应穿透触发点击）
        sb.ClickAt(simpleCenter);
        drawFrame();
        sb.ReleaseAt(simpleCenter);
        SHADOW_TEST_CHECK(r, sb.Ctx->AssigningHotkey == &simpleKey);
        Shadow::AddMouseButtonEvent(3, true);
        SHADOW_TEST_CHECK(r, simpleKey == Shadow::ShadowKey_MouseX1 && sb.Ctx->AssigningHotkey == nullptr);
        drawFrame();
        // 绑定瞬间的那次按键被 TryAssignKey 吞掉，不应立即激活热键
        SHADOW_TEST_CHECK(r, !simpleRet);
        Shadow::AddMouseButtonEvent(3, false);
        Shadow::AddMouseButtonEvent(3, true);
        drawFrame();
        SHADOW_TEST_CHECK(r, simpleRet);
        Shadow::AddMouseButtonEvent(3, false);

        // 右键打开模式弹窗并切换到 AlwaysOn
        sb.ClickAt(advCenter, Shadow::ShadowMouseButton_Right);
        drawFrame();
        sb.ReleaseAt(advCenter, Shadow::ShadowMouseButton_Right);
        Shadow::PushID("Adv");
        const size_t popId = Shadow::GetID("##HotkeyModePopup");
        Shadow::PopID();
        SHADOW_TEST_CHECK(r, Shadow::IsPopupOpen(popId));
        const auto& popWin = sb.Ctx->Windows[popId];
        const float popPadY = Shadow::CalcRoundedCornerSafePadding(Shadow::CalcEffectiveRounding(st.PopupRounding, popWin.Size));
        const Shadow::Vec2 alwaysOnPt = { popWin.Pos.x + popWin.Size.x * 0.5f, popWin.Pos.y + popPadY + sb.Ctx->ItemHeight * 4.5f };
        sb.ClickAt(alwaysOnPt);
        drawFrame();
        sb.ReleaseAt(alwaysOnPt);
        SHADOW_TEST_CHECK(r, advMode == Shadow::HotkeyMode::AlwaysOn && advActive);

        // 未绘制控件帧调用 UpdateAllHotkeyStates 仍应更新
        advMode = Shadow::HotkeyMode::None;
        Shadow::UpdateAllHotkeyStates();
        SHADOW_TEST_CHECK(r, !advActive);
    }

    inline void Test_InputTextEditingAndScroll(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        const auto& st = Shadow::GetStyle();
        const float scrollBoxW = std::max(100.f, st.FramePadding.x * 2.f + 60.f);
        const float titleBarH = std::max(st.TitleBarMinHeight, sb.Ctx->ItemHeight + st.TitleBarPaddingY);
        const float winW = std::max(460.f, st.WindowMinSize.x);
        const float winH = std::max(420.f, titleBarH + st.WindowPadding.y * 2.f + 8.f * (sb.Ctx->ItemHeight + st.ItemSpacing.y));

        std::string txt = "A中B";
        std::string decTxt, hexTxt, nbTxt;
        std::string longTxt(60, 'M');
        while (Shadow::MeasureTextSize(longTxt).x < scrollBoxW * 2.f) {
            longTxt.append(16, 'M');
        }
        std::string hintTxt;
        std::string pwdLong(60, 'P');
        while (Shadow::MeasureTextSize(std::string(pwdLong.size(), '*')).x < scrollBoxW * 2.f) {
            pwdLong.append(16, 'P');
        }
        float fEmpty = 0.f;
        Shadow::Vec2 txtCenter{}, decCenter{}, hexCenter{}, nbCenter{}, longCenter{}, hintCenter{}, pwdCenter{}, fCenter{};
        Shadow::Vec2 longBoxMin{}, longBoxMax{}, pwdBoxMin{}, pwdBoxMax{};
        bool sawHint = false;
        bool imeVisibleWhenActive = false;

        auto drawFrame = [&]() {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSize({ winW, winH }, Shadow::ShadowCond_Once);
            Shadow::Begin("ITEWin");
            Shadow::InputText("##t", txt, Shadow::ShadowInputTextFlags_NoName);
            { const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax(); txtCenter = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f }; }
            Shadow::InputText("##d", decTxt, Shadow::ShadowInputTextFlags_NoName | Shadow::ShadowInputTextFlags_CharsDecimal);
            { const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax(); decCenter = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f }; }
            Shadow::InputText("##h", hexTxt, Shadow::ShadowInputTextFlags_NoName | Shadow::ShadowInputTextFlags_CharsHexadecimal | Shadow::ShadowInputTextFlags_CharsUppercase);
            { const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax(); hexCenter = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f }; }
            Shadow::InputText("##n", nbTxt, Shadow::ShadowInputTextFlags_NoName | Shadow::ShadowInputTextFlags_CharsNoBlank);
            { const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax(); nbCenter = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f }; }
            Shadow::InputText("##l", longTxt, Shadow::ShadowInputTextFlags_NoName, { scrollBoxW, 0.f });
            { longBoxMin = Shadow::GetItemRectMin(); longBoxMax = Shadow::GetItemRectMax(); longCenter = { (longBoxMin.x + longBoxMax.x) * 0.5f, (longBoxMin.y + longBoxMax.y) * 0.5f }; }
            Shadow::InputTextWithHint("##hint", "PLACEHOLDER", hintTxt, Shadow::ShadowInputTextFlags_NoName);
            { const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax(); hintCenter = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f }; }
            Shadow::InputText("##pl", pwdLong, Shadow::ShadowInputTextFlags_NoName | Shadow::ShadowInputTextFlags_Password, { scrollBoxW, 0.f });
            { pwdBoxMin = Shadow::GetItemRectMin(); pwdBoxMax = Shadow::GetItemRectMax(); pwdCenter = { (pwdBoxMin.x + pwdBoxMax.x) * 0.5f, (pwdBoxMin.y + pwdBoxMax.y) * 0.5f }; }
            Shadow::InputFloat("EF", &fEmpty, 0.f, 0.f, "{:.2f}", Shadow::ShadowInputTextFlags_DisplayEmptyRefVal | Shadow::ShadowInputTextFlags_ParseEmptyRefVal);
            { const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax(); fCenter = { mx.x - st.InputTextMinWidth * 0.5f, (mn.y + mx.y) * 0.5f }; }

            sawHint = false;
            for (const auto& cmd : sb.Ctx->CurrentWindow->DrawList.CmdBuffer) {
                if (cmd.type == Shadow::ShadowDrawCmdType::Text && cmd.text == "PLACEHOLDER") sawHint = true;
            }
            imeVisibleWhenActive = sb.Ctx->ImeDataPending.WantVisible;
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawFrame();
        SHADOW_TEST_CHECK(r, sawHint && !imeVisibleWhenActive);

        // Shift+Left 选中“中”并替换为“!”，再 Home + Shift+End + Ctrl+X
        sb.ClickAt(txtCenter); drawFrame(); sb.ReleaseAt(txtCenter);
        SHADOW_TEST_CHECK(r, imeVisibleWhenActive);
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftArrow, true); drawFrame(); Shadow::AddKeyEvent(Shadow::ShadowKey_LeftArrow, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftShift, true);
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftArrow, true); drawFrame(); Shadow::AddKeyEvent(Shadow::ShadowKey_LeftArrow, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftShift, false);
        Shadow::AddInputCharactersUTF8("!"); drawFrame();
        SHADOW_TEST_CHECK_MSG(r, txt == "A!B", std::format("got='{}'", txt));

        Shadow::AddKeyEvent(Shadow::ShadowKey_Home, true); drawFrame(); Shadow::AddKeyEvent(Shadow::ShadowKey_Home, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftShift, true);
        Shadow::AddKeyEvent(Shadow::ShadowKey_End, true); drawFrame(); Shadow::AddKeyEvent(Shadow::ShadowKey_End, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftShift, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftCtrl, true);
        Shadow::AddKeyEvent(Shadow::ShadowKey_X, true); drawFrame(); Shadow::AddKeyEvent(Shadow::ShadowKey_X, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftCtrl, false);
        SHADOW_TEST_CHECK(r, txt.empty() && MockGetClipboard() == "A!B");

        // Ctrl+V 过滤粘贴
        auto pasteInto = [&](Shadow::Vec2 center, std::string_view clip) {
            MockSetClipboard(clip);
            sb.ClickAt(center); drawFrame(); sb.ReleaseAt(center);
            Shadow::AddKeyEvent(Shadow::ShadowKey_LeftCtrl, true);
            Shadow::AddKeyEvent(Shadow::ShadowKey_V, true); drawFrame(); Shadow::AddKeyEvent(Shadow::ShadowKey_V, false);
            Shadow::AddKeyEvent(Shadow::ShadowKey_LeftCtrl, false);
            };
        pasteInto(decCenter, "1a2.3 b");
        pasteInto(hexCenter, "g1f a");
        pasteInto(nbCenter, "a b\tc");
        SHADOW_TEST_CHECK_MSG(r, decTxt == "12.3", std::format("dec='{}'", decTxt));
        SHADOW_TEST_CHECK_MSG(r, hexTxt == "1FA", std::format("hex='{}'", hexTxt));
        SHADOW_TEST_CHECK_MSG(r, nbTxt == "abc", std::format("nb='{}'", nbTxt));

        // 聚焦空提示框后应隐藏 hint
        sb.ClickAt(hintCenter); drawFrame(); sb.ReleaseAt(hintCenter);
        SHADOW_TEST_CHECK(r, !sawHint);

        // 长文本与密码框横向滚动后 IME 光标坐标保持在框内
        sb.ClickAt(longCenter); drawFrame(); sb.ReleaseAt(longCenter);
        SHADOW_TEST_CHECK(r, sb.Ctx->ImeDataPending.InputPos.x >= longBoxMin.x && sb.Ctx->ImeDataPending.InputPos.x <= longBoxMax.x + 0.5f);
        sb.ClickAt(pwdCenter); drawFrame(); sb.ReleaseAt(pwdCenter);
        SHADOW_TEST_CHECK(r, sb.Ctx->ImeDataPending.InputPos.x >= pwdBoxMin.x && sb.Ctx->ImeDataPending.InputPos.x <= pwdBoxMax.x + 0.5f);

        // InputFloat 空值解析
        sb.ClickAt(fCenter); drawFrame(); sb.ReleaseAt(fCenter);
        Shadow::AddInputCharactersUTF8("5"); drawFrame();
        SHADOW_TEST_CHECK_NEAR(r, fEmpty, 5.f, 1e-3f);
        Shadow::AddKeyEvent(Shadow::ShadowKey_Backspace, true); drawFrame(); Shadow::AddKeyEvent(Shadow::ShadowKey_Backspace, false);
        SHADOW_TEST_CHECK_NEAR(r, fEmpty, 0.f, 1e-3f);
    }

    inline void Test_ContextIsolationAndErrors(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        Shadow::GuiContext* child = Shadow::CreateContext(sb.Ctx);
        SHADOW_TEST_CHECK(r, child->DefaultFont == sb.Ctx->DefaultFont);
        SHADOW_TEST_CHECK(r, child->TextSizeFn == sb.Ctx->TextSizeFn);
        SHADOW_TEST_CHECK(r, child->SetClipboardTextCallback == sb.Ctx->SetClipboardTextCallback);

        Shadow::SetCurrentContext(child);
        Shadow::NewFrame();
        Shadow::Begin("ChildOnlyWin");
        Shadow::End();
        Shadow::Render();
        SHADOW_TEST_CHECK(r, child->Windows.size() == 1);
        SHADOW_TEST_CHECK(r, sb.Ctx->Windows.empty());

        // 销毁非当前上下文时不应清空 g_CurrentContext
        Shadow::SetCurrentContext(sb.Ctx);
        Shadow::DestroyContext(child);
        SHADOW_TEST_CHECK(r, Shadow::GetCurrentContext() == sb.Ctx);

        // 销毁当前上下文时应将 g_CurrentContext 置空
        Shadow::GuiContext* temp = Shadow::CreateContext();
        Shadow::SetCurrentContext(temp);
        Shadow::DestroyContext();
        SHADOW_TEST_CHECK(r, Shadow::GetCurrentContext() == nullptr);
        Shadow::SetCurrentContext(sb.Ctx);

        // CheckAndDrawErrors 栈失衡报告
        sb.Ctx->BackgroundDrawList.Clear();
        sb.Ctx->BeginStack = 1;
        Shadow::CheckAndDrawErrors();
        sb.Ctx->BeginStack = 0;
        bool sawErr = false;
        for (const auto& cmd : sb.Ctx->BackgroundDrawList.CmdBuffer) {
            if (cmd.type == Shadow::ShadowDrawCmdType::Text && cmd.text.starts_with("ERROR:")) {
                sawErr = true;
            }
        }
        SHADOW_TEST_CHECK(r, sawErr);
        sb.Ctx->BackgroundDrawList.Clear();
    }

    inline void Test_FailedTestsClipboardReport(TestRunner& r, Shadow::GuiContext*) {
        std::vector<TestEntry> fake = {
                    { "Core", "OkTest", nullptr, TestScope::Single, TestStatus::Pass, 3, 0, 0.12, "" },
                    { "Reg",  "BadTest", nullptr, TestScope::Single, TestStatus::Fail, 5, 2, 1.25, "L42: a == b" },
                    { "Core", "IdleTest", nullptr, TestScope::Single, TestStatus::NotRun, 0, 0, 0.0, "" }
        };
        const std::string report = FormatFailedTestsReport(fake);
        SHADOW_TEST_CHECK(r, report.find("BadTest") != std::string::npos);
        SHADOW_TEST_CHECK(r, report.find("L42: a == b") != std::string::npos);
        SHADOW_TEST_CHECK(r, report.find("OkTest") == std::string::npos);
        SHADOW_TEST_CHECK(r, report.find("IdleTest") == std::string::npos);

        std::vector<TestEntry> allPass = {
                    { "Core", "OkTest", nullptr, TestScope::Single, TestStatus::Pass, 3, 0, 0.12, "" }
        };
        SHADOW_TEST_CHECK(r, FormatFailedTestsReport(allPass).empty());
    }

    inline void Test_Reg_DeepNestedPopupStack(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        auto drawFrame = [&](bool openAll) {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSize({ 400.f, 300.f }, Shadow::ShadowCond_Once);
            Shadow::Begin("DeepHost");
            const char* names[5] = { "P0", "P1", "P2", "P3", "P4" };
            int opened = 0;
            for (int i = 0; i < 5; ++i) {
                if (openAll) {
                    Shadow::OpenPopup(names[i]);
                    Shadow::SetNextWindowPos({ 40.f + i * 20.f, 40.f + i * 20.f });
                }
                if (Shadow::BeginPopup(names[i])) {
                    Shadow::Dummy({ 40.f, 20.f });
                    ++opened;
                }
                else {
                    break;
                }
            }
            for (int i = 0; i < 5; ++i) {
                Shadow::EndPopup();
            }
            if (openAll) {
                SHADOW_TEST_CHECK(r, opened == 5);
            }
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawFrame(true);
        SHADOW_TEST_CHECK(r, sb.Ctx->ActivePopups.size() == 5);
        SHADOW_TEST_CHECK(r, sb.Ctx->PopupStack.empty() && !sb.Ctx->InPopup && sb.Ctx->ClipStack.empty());
        for (int i = 0; i < 5; ++i) {
            Shadow::CloseCurrentPopup();
        }
        drawFrame(false);
        SHADOW_TEST_CHECK(r, sb.Ctx->ActivePopups.empty() && !sb.Ctx->InPopup);
    }

    inline void Test_Reg_MenuBarSubmenuRightAlignBackpatch(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        constexpr std::string_view kShortcut = "Ctrl+Shift+Alt+X";

        Shadow::NewFrame();
        Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Once);
        Shadow::SetNextWindowSize({ 500.f, 360.f }, Shadow::ShadowCond_Once);
        Shadow::Begin("RAHost");
        Shadow::OpenPopup("RAPop");
        Shadow::SetNextWindowPos({ 40.f, 40.f });
        if (Shadow::BeginPopup("RAPop")) {
            Shadow::MenuItem("Short", kShortcut);
            if (Shadow::BeginMenu("Sub")) {
                Shadow::MenuItem("Inner");
            }
            Shadow::EndMenu();
            Shadow::Selectable("Wide Selectable Item Here");
        }
        Shadow::EndPopup();
        Shadow::End();
        Shadow::Render();

        const auto& st = Shadow::GetStyle();
        const auto& win = sb.Ctx->Windows[Shadow::GetID("RAPop")];
        const float effRound = Shadow::CalcEffectiveRounding(st.PopupRounding, win.Size);
        const float padX = std::max(st.WindowPadding.x, Shadow::CalcRoundedCornerSafePadding(effRound));
        const float expectedShortcutX = win.Pos.x + win.Size.x - padX - st.FramePadding.x - Shadow::MeasureTextSize(kShortcut).x;
        const float arrowSize = sb.Ctx->ItemHeight * st.MenuArrowSizeRatio;
        const float expectedArrowTipX = win.Pos.x + win.Size.x - padX - st.FramePadding.x - arrowSize * 0.25f;

        bool foundShortcut = false;
        bool foundArrow = false;
        bool shortcutOk = false;
        bool arrowOk = false;
        for (const auto& cmd : win.DrawList.CmdBuffer) {
            if (cmd.type == Shadow::ShadowDrawCmdType::Text && cmd.text == kShortcut) {
                foundShortcut = true;
                shortcutOk = std::abs(cmd.pos.x - expectedShortcutX) <= 0.5f;
            }
            if (cmd.type == Shadow::ShadowDrawCmdType::TriangleFilled) {
                foundArrow = true;
                arrowOk = std::abs(cmd.p2.x - expectedArrowTipX) <= 0.5f;
            }
        }
        SHADOW_TEST_CHECK(r, foundShortcut && shortcutOk);
        SHADOW_TEST_CHECK(r, foundArrow && arrowOk);
    }

    inline void Test_Reg_NestedTabBar(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        Shadow::Vec2 outerOrigin{}, outerOriginAfterInner{};
        float outerViewW = 0.f, innerViewW = 0.f;
        float outerContentStartY = 0.f, contentStartYAfterInner = 0.f;
        size_t outerIdAfterInner = 0;
        Shadow::Vec2 innerOrigin{}, inner2Origin{};
        std::array<bool, 4> foundOuterTab = { false, false, false, false };
        std::array<Shadow::Vec2, 4> outerTabTextPos{};

        auto drawFrame = [&]() {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Once);
            const auto& winSt = Shadow::GetStyle();
            const float tabBarH = sb.Ctx->ItemHeight + winSt.ItemSpacing.y + winSt.ScrollbarSize + winSt.TabBarScrollbarReserve + winSt.TabBarSeparatorHeight + winSt.WindowPadding.y;
            const float winH = CalcMinWindowHeight(sb.Ctx, tabBarH * 3.f + 3.f * (sb.Ctx->ItemHeight + winSt.ItemSpacing.y) + 24.f);
            Shadow::SetNextWindowSize({ std::max(600.f, winSt.WindowMinSize.x), winH }, Shadow::ShadowCond_Once);
            Shadow::Begin("NestedTBWin");
            if (Shadow::BeginTabBar("OuterTB", Shadow::ShadowTabBarFlags_Reorderable | Shadow::ShadowTabBarFlags_FittingPolicyScroll)) {
                outerOrigin = sb.Ctx->TabBarOrigin;
                outerViewW = sb.Ctx->TabBarViewWidth;
                outerContentStartY = sb.Ctx->ContentStartY;

                if (Shadow::BeginTabItem("T0")) {
                    if (Shadow::TreeNode("NestNode", Shadow::ShadowTreeNodeFlags_DefaultOpen | Shadow::ShadowTreeNodeFlags_Framed)) {
                        if (Shadow::BeginTabBar("InnerTB_Scroll", Shadow::ShadowTabBarFlags_Reorderable | Shadow::ShadowTabBarFlags_FittingPolicyScroll)) {
                            innerOrigin = sb.Ctx->TabBarOrigin;
                            innerViewW = sb.Ctx->TabBarViewWidth;
                            for (int i = 0; i < 4; ++i) {
                                if (Shadow::BeginTabItem(std::format("S{}", i))) {
                                    Shadow::Text(std::format("Inner {}", i));
                                }
                                Shadow::EndTabItem();
                            }
                        }
                        Shadow::EndTabBar();

                        if (Shadow::BeginTabBar("InnerTB_NoScroll", Shadow::ShadowTabBarFlags_NoScrollbar | Shadow::ShadowTabBarFlags_FittingPolicyScroll)) {
                            inner2Origin = sb.Ctx->TabBarOrigin;
                            if (Shadow::BeginTabItem("One")) { Shadow::Text("1"); }
                            Shadow::EndTabItem();
                            if (Shadow::BeginTabItem("Two")) { Shadow::Text("2"); }
                            Shadow::EndTabItem();
                        }
                        Shadow::EndTabBar();
                    }
                    Shadow::TreePop();
                    Shadow::Dummy({ 20.f, 600.f });
                }
                Shadow::EndTabItem();

                outerIdAfterInner = sb.Ctx->CurrentTabBarId;
                outerOriginAfterInner = sb.Ctx->TabBarOrigin;
                contentStartYAfterInner = sb.Ctx->ContentStartY;

                if (Shadow::BeginTabItem("T1")) {}
                Shadow::EndTabItem();
                if (Shadow::BeginTabItem("T2")) {}
                Shadow::EndTabItem();
                if (Shadow::BeginTabItem("T3")) {}
                Shadow::EndTabItem();
            }
            Shadow::EndTabBar();

            foundOuterTab.fill(false);
            if (sb.Ctx->CurrentWindow) {
                static constexpr std::array<std::string_view, 4> kNames = { "T0", "T1", "T2", "T3" };
                for (const auto& cmd : sb.Ctx->CurrentWindow->DrawList.CmdBuffer) {
                    if (cmd.type != Shadow::ShadowDrawCmdType::Text) continue;
                    for (size_t i = 0; i < kNames.size(); ++i) {
                        if (cmd.text == kNames[i]) {
                            foundOuterTab[i] = true;
                            outerTabTextPos[i] = cmd.pos;
                        }
                    }
                }
            }

            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        const size_t winId = Shadow::GetID("NestedTBWin");
        const size_t outerId = Shadow::GetID("OuterTB");
        const size_t inner1Id = Shadow::GetID("InnerTB_Scroll");
        const size_t inner2Id = Shadow::GetID("InnerTB_NoScroll");
        const auto& st = Shadow::GetStyle();
        drawFrame();

        // 1. 状态恢复与无 ID 污染
        SHADOW_TEST_CHECK_MSG(r, outerIdAfterInner == outerId,
            std::format("outerIdAfterInner={:X} expected={:X}", outerIdAfterInner, outerId));
        SHADOW_TEST_CHECK_NEAR(r, outerOriginAfterInner.x, outerOrigin.x, 0.5f);
        SHADOW_TEST_CHECK_NEAR(r, outerOriginAfterInner.y, outerOrigin.y, 0.5f);
        SHADOW_TEST_CHECK_NEAR(r, contentStartYAfterInner, outerContentStartY, 0.5f);
        SHADOW_TEST_CHECK(r, sb.Ctx->TabOrderMap.find(0) == sb.Ctx->TabOrderMap.end());
        SHADOW_TEST_CHECK(r, sb.Ctx->ActiveTabIdMap.find(0) == sb.Ctx->ActiveTabIdMap.end());
        SHADOW_TEST_CHECK(r, sb.Ctx->TabOrderMap[outerId].size() == 4);

        // 2. 外层所有标签绘制在同一行且顺序从左到右
        SHADOW_TEST_CHECK(r, foundOuterTab[0] && foundOuterTab[1] && foundOuterTab[2] && foundOuterTab[3]);
        for (size_t i = 1; i < 4; ++i) {
            SHADOW_TEST_CHECK_NEAR(r, outerTabTextPos[i].y, outerTabTextPos[0].y, 0.5f);
            SHADOW_TEST_CHECK(r, outerTabTextPos[i].x > outerTabTextPos[i - 1].x);
        }

        // 3. 缩进内层 TabBar 宽度受 IndentX 约束
        SHADOW_TEST_CHECK(r, innerViewW < outerViewW);

        // 4. 外层 ContentStartY / ContentHeight 未被内层破坏
        const auto& win = sb.Ctx->Windows[winId];
        SHADOW_TEST_CHECK_NEAR(r, win.ContentStartY, outerContentStartY, 0.5f);
        SHADOW_TEST_CHECK(r, win.ContentHeight > 600.f);

        // 5. 窗口滚动时：外层固定，内层随内容上移（保证滚动后内层仍位于外层内容裁剪区内以便步骤 6 点击）
        const float outerBaseY = outerOrigin.y;
        const float innerBaseY = innerOrigin.y;
        const float testScrollY = std::max(1.f, std::min(30.f, innerBaseY - outerContentStartY - 2.f));
        sb.Ctx->Windows[winId].ScrollY = testScrollY;
        drawFrame();
        SHADOW_TEST_CHECK_NEAR(r, outerOrigin.y, outerBaseY, 0.5f);
        SHADOW_TEST_CHECK_NEAR(r, innerOrigin.y, innerBaseY - testScrollY, 0.5f);

        // 6. 切换嵌套 TabBar 的子标签不应重置主窗口 ScrollY
        const float wS0 = sb.Ctx->TabWidthCache[Shadow::GetID("S0")];
        const float wS1 = sb.Ctx->TabWidthCache[Shadow::GetID("S1")];
        const Shadow::Vec2 s1Center = {
            innerOrigin.x + wS0 + st.TabBarTabSpacing + wS1 * 0.5f,
            innerOrigin.y + sb.Ctx->ItemHeight * 0.5f
        };
        sb.ClickAt(s1Center);
        drawFrame();
        sb.ReleaseAt(s1Center);
        SHADOW_TEST_CHECK(r, sb.Ctx->ActiveTabIdMap[inner1Id] == Shadow::GetID("S1"));
        SHADOW_TEST_CHECK_NEAR(r, sb.Ctx->Windows[winId].ScrollY, testScrollY, 0.5f);

        const float wOne = sb.Ctx->TabWidthCache[Shadow::GetID("One")];
        const float wTwo = sb.Ctx->TabWidthCache[Shadow::GetID("Two")];
        const Shadow::Vec2 twoCenter = {
            inner2Origin.x + wOne + st.TabBarTabSpacing + wTwo * 0.5f,
            inner2Origin.y + sb.Ctx->ItemHeight * 0.5f
        };
        sb.ClickAt(twoCenter);
        drawFrame();
        sb.ReleaseAt(twoCenter);
        SHADOW_TEST_CHECK(r, sb.Ctx->ActiveTabIdMap[inner2Id] == Shadow::GetID("Two"));
        SHADOW_TEST_CHECK_NEAR(r, sb.Ctx->Windows[winId].ScrollY, testScrollY, 0.5f);

        // 7. 栈平衡
        SHADOW_TEST_CHECK(r, sb.Ctx->TabBarStack == 0);
        SHADOW_TEST_CHECK(r, sb.Ctx->TabItemStack == 0);
        SHADOW_TEST_CHECK(r, sb.Ctx->TabBarStateStack.empty());
        SHADOW_TEST_CHECK(r, sb.Ctx->ClipStack.empty());
    }

    inline void Test_Reg_DualTabBarScrollDrag(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        const auto& st = Shadow::GetStyle();
        const float padX = std::max(st.WindowPadding.x, Shadow::CalcRoundedCornerSafePadding(st.WindowRounding));
        const float minViewW = std::max(1.f, st.WindowMinSize.x - padX * 2.f);

        std::vector<std::string> wideLabels;
        float wideSumW = 0.f;
        for (int i = 0; wideLabels.size() < 6 || wideSumW <= minViewW + 20.f; ++i) {
            std::string lbl = std::format("WideTab_{}", i);
            wideSumW += Shadow::MeasureTextSize(lbl).x + st.TabExtraWidth + st.TabBarTabSpacing;
            wideLabels.push_back(std::move(lbl));
        }
        const float wideWinW = std::max(st.WindowMinSize.x, std::min(wideSumW * 0.5f, wideSumW - 16.f) + padX * 2.f);
        const float narrowContentW =
            Shadow::MeasureTextSize("A").x +
            Shadow::MeasureTextSize("B").x +
            (st.TabExtraWidth + st.TabBarTabSpacing) * 2.f;
        const float narrowWinW = std::max(st.WindowMinSize.x, narrowContentW + padX * 2.f + 40.f);

        Shadow::Vec2 wideOrigin{};
        float wideViewW = 0.f;
        bool wideNeedsScroll = false;
        bool narrowNeedsScroll = false;

        const float dualTabBarH = sb.Ctx->ItemHeight + st.ItemSpacing.y + st.ScrollbarSize + st.TabBarScrollbarReserve + st.TabBarSeparatorHeight + st.WindowPadding.y;
        const float dualWinH = CalcMinWindowHeight(sb.Ctx, dualTabBarH + 24.f);

        auto drawFrame = [&]() {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSize({ wideWinW, dualWinH }, Shadow::ShadowCond_Once);
            Shadow::Begin("DualDragWide");
            if (Shadow::BeginTabBar("ReproWide", Shadow::ShadowTabBarFlags_FittingPolicyScroll)) {
                wideOrigin = sb.Ctx->TabBarOrigin;
                wideViewW = sb.Ctx->TabBarViewWidth;
                wideNeedsScroll = sb.Ctx->TabBarNeedsScrollbar;
                for (const auto& lbl : wideLabels) {
                    Shadow::BeginTabItem(lbl);
                    Shadow::EndTabItem();
                }
            }
            Shadow::EndTabBar();
            Shadow::End();

            // 紧随其后绘制不需要滚动条的 TabBar，验证不会清零前者的 DraggingTabBarScrollId
            Shadow::SetNextWindowPos({ 20.f + wideWinW + 40.f, 20.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSize({ narrowWinW, dualWinH }, Shadow::ShadowCond_Once);
            Shadow::Begin("DualDragNarrow");
            if (Shadow::BeginTabBar("ReproNarrow", Shadow::ShadowTabBarFlags_FittingPolicyScroll)) {
                narrowNeedsScroll = sb.Ctx->TabBarNeedsScrollbar;
                Shadow::BeginTabItem("A");
                Shadow::EndTabItem();
                Shadow::BeginTabItem("B");
                Shadow::EndTabItem();
            }
            Shadow::EndTabBar();
            Shadow::End();

            Shadow::Render();
            sb.AdvanceTime();
            };

        const size_t wideId = Shadow::GetID("ReproWide");
        drawFrame();
        drawFrame();
        SHADOW_TEST_CHECK_MSG(r, wideNeedsScroll, "ReproWide should need scrollbar");
        SHADOW_TEST_CHECK_MSG(r, !narrowNeedsScroll, "ReproNarrow should not need scrollbar");

        const float wideContentW = sb.Ctx->TabBarContentWidth[wideId];
        const float thumbW = (wideContentW > 0.f)
            ? std::min(wideViewW, std::max(st.ScrollbarThumbMinSize, (wideViewW / wideContentW) * wideViewW))
            : wideViewW;
        const Shadow::Vec2 thumbCenter = {
            wideOrigin.x + thumbW * 0.5f,
            wideOrigin.y + sb.Ctx->ItemHeight + 2.f + st.ScrollbarSize * 0.5f
        };

        // 按下左键拖拽滑块，同一帧经过 ReproNarrow 后仍必须保持拖拽状态
        sb.ClickAt(thumbCenter);
        drawFrame();
        SHADOW_TEST_CHECK_MSG(r, sb.Ctx->DraggingTabBarScrollId == wideId,
            std::format("drag cleared immediately: got={:X} exp={:X}", sb.Ctx->DraggingTabBarScrollId, wideId));

        // 持续按住右拖，scrollX 应增加且拖拽状态保持
        const Shadow::Vec2 dragTo = { thumbCenter.x + std::max(20.f, wideViewW * 0.4f), thumbCenter.y };
        Shadow::AddMousePosEvent(dragTo.x, dragTo.y);
        drawFrame();
        SHADOW_TEST_CHECK(r, sb.Ctx->DraggingTabBarScrollId == wideId);
        SHADOW_TEST_CHECK(r, sb.Ctx->TabBarScrollX[wideId] > 0.f);

        // 松开左键后清除拖拽状态
        sb.ReleaseAt(dragTo);
        drawFrame();
        SHADOW_TEST_CHECK(r, sb.Ctx->DraggingTabBarScrollId == 0);
    }

    inline void Test_NullContextSafety(TestRunner& r, Shadow::GuiContext*) {
        ScopedContext sc(nullptr);
        SHADOW_TEST_CHECK(r, Shadow::GetCurrentContext() == nullptr);
        SHADOW_TEST_CHECK(r, Shadow::GetDrawData() == nullptr);
        SHADOW_TEST_CHECK(r, Shadow::GetWindowDrawList() == nullptr);
        SHADOW_TEST_CHECK(r, Shadow::GetBackgroundDrawList() == nullptr);
        SHADOW_TEST_CHECK(r, Shadow::GetForegroundDrawList() == nullptr);
        SHADOW_TEST_CHECK(r, Shadow::GetMouseCursor() == Shadow::ShadowMouseCursor_Arrow);
        SHADOW_TEST_CHECK(r, Shadow::GetClipboardText().empty());
        SHADOW_TEST_CHECK(r, Shadow::MeasureTextSize("abc").x == 0.f && Shadow::MeasureTextSize("abc").y == 0.f);
        SHADOW_TEST_CHECK(r, !Shadow::Begin("NoCtx"));
        SHADOW_TEST_CHECK(r, !Shadow::BeginPopup("NoCtxPop"));
        SHADOW_TEST_CHECK(r, !Shadow::BeginMenuBar());
        SHADOW_TEST_CHECK(r, !Shadow::BeginMenu("NoCtxMenu"));
        SHADOW_TEST_CHECK(r, !Shadow::BeginTabBar("NoCtxTB"));
        SHADOW_TEST_CHECK(r, !Shadow::BeginTabItem("NoCtxTI"));
        SHADOW_TEST_CHECK(r, !Shadow::BeginListBox("NoCtxLB", { 100.f, 60.f }));
        SHADOW_TEST_CHECK(r, !Shadow::TreeNode("NoCtxTN"));
        SHADOW_TEST_CHECK(r, Shadow::GetID("X") == Shadow::HashString("X"));

        Shadow::NewFrame();
        Shadow::Render();
        Shadow::End();
        Shadow::EndPopup();
        Shadow::EndMenuBar();
        Shadow::EndMenu();
        Shadow::EndTabBar();
        Shadow::EndTabItem();
        Shadow::EndListBox();
        Shadow::TreePop();
        Shadow::PopID();
        Shadow::PopFont();
        Shadow::PopTexture();
        Shadow::PopClipRect();
        Shadow::PopStyleVar();
        Shadow::PopStyleColor();
        Shadow::PopGamma();
        Shadow::PopTextOutline();
        Shadow::PopTextPixelSnap();
        Shadow::PopTextWrapPos();
        Shadow::EndDisabled();
        Shadow::SetClipboardText("ignored");
        Shadow::UpdateAllHotkeyStates();
        SHADOW_TEST_CHECK(r, Shadow::GetCurrentContext() == nullptr);
    }

    inline void Test_AllThemesAndStyleVarRoundtrip(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        auto checkTheme = [&](void(*applyFn)()) {
            sb.Ctx->StyleInitialized = false;
            applyFn();
            SHADOW_TEST_CHECK(r, sb.Ctx->StyleInitialized);
            for (int i = 0; i < Shadow::GuiCol_COUNT; ++i) {
                const auto& c = sb.Ctx->Style.Colors[i];
                const bool ok =
                    std::isfinite(c.r) && c.r >= 0.f && c.r <= 1.f &&
                    std::isfinite(c.g) && c.g >= 0.f && c.g <= 1.f &&
                    std::isfinite(c.b) && c.b >= 0.f && c.b <= 1.f &&
                    std::isfinite(c.a) && c.a >= 0.f && c.a <= 1.f;
                SHADOW_TEST_CHECK_MSG(r, ok, std::format("color idx={}", i));
            }
            SHADOW_TEST_CHECK_NEAR(r, sb.Ctx->Style.Colors[Shadow::GuiCol_Transparent].a, 0.f, 1e-6f);
            };
        checkTheme(&Shadow::StyleColorsOcean);
        checkTheme(&Shadow::StyleColorsAmethyst);
        checkTheme(&Shadow::StyleColorsDark);
        checkTheme(&Shadow::StyleColorsGrey);

        auto& st = Shadow::GetStyle();
        auto checkFloatVar = [&](Shadow::GuiStyleVar var, float& field, float testVal) {
            const float orig = field;
            Shadow::PushStyleVar(var, testVal);
            SHADOW_TEST_CHECK_NEAR(r, field, testVal, 1e-4f);
            Shadow::PopStyleVar();
            SHADOW_TEST_CHECK_NEAR(r, field, orig, 1e-4f);
            };
        auto checkVec2Var = [&](Shadow::GuiStyleVar var, Shadow::Vec2& field, Shadow::Vec2 testVal) {
            const Shadow::Vec2 orig = field;
            Shadow::PushStyleVar(var, testVal);
            SHADOW_TEST_CHECK_NEAR(r, field.x, testVal.x, 1e-4f);
            SHADOW_TEST_CHECK_NEAR(r, field.y, testVal.y, 1e-4f);
            Shadow::PopStyleVar();
            SHADOW_TEST_CHECK_NEAR(r, field.x, orig.x, 1e-4f);
            SHADOW_TEST_CHECK_NEAR(r, field.y, orig.y, 1e-4f);
            };

        checkFloatVar(Shadow::GuiStyleVar_Alpha, st.Alpha, 0.33f);
        checkFloatVar(Shadow::GuiStyleVar_ScrollbarSize, st.ScrollbarSize, 17.f);
        checkFloatVar(Shadow::GuiStyleVar_ScrollbarMargin, st.ScrollbarMargin, 9.f);
        checkFloatVar(Shadow::GuiStyleVar_ResizeGripSize, st.ResizeGripSize, 25.f);
        checkFloatVar(Shadow::GuiStyleVar_TabExtraWidth, st.TabExtraWidth, 33.f);
        checkFloatVar(Shadow::GuiStyleVar_ControlOffsetMin, st.ControlOffsetMin, 145.f);
        checkFloatVar(Shadow::GuiStyleVar_ControlOffsetRatio, st.ControlOffsetRatio, 0.52f);
        checkFloatVar(Shadow::GuiStyleVar_CPPadding, st.CPPadding, 13.f);
        checkFloatVar(Shadow::GuiStyleVar_CPSVSize, st.CPSVSize, 175.f);
        checkFloatVar(Shadow::GuiStyleVar_CPHueWidth, st.CPHueWidth, 27.f);
        checkFloatVar(Shadow::GuiStyleVar_CPAlphaWidth, st.CPAlphaWidth, 23.f);
        checkFloatVar(Shadow::GuiStyleVar_CPSpacing, st.CPSpacing, 14.f);
        checkFloatVar(Shadow::GuiStyleVar_FontScaleDpi, st.FontScaleDpi, 1.35f);
        checkFloatVar(Shadow::GuiStyleVar_IndentSpacing, st.IndentSpacing, 29.f);
        checkFloatVar(Shadow::GuiStyleVar_WindowRounding, st.WindowRounding, 11.f);
        checkFloatVar(Shadow::GuiStyleVar_ChildRounding, st.ChildRounding, 9.f);
        checkFloatVar(Shadow::GuiStyleVar_PopupRounding, st.PopupRounding, 7.f);
        checkFloatVar(Shadow::GuiStyleVar_FrameRounding, st.FrameRounding, 5.f);
        checkFloatVar(Shadow::GuiStyleVar_ScrollbarRounding, st.ScrollbarRounding, 4.f);
        checkFloatVar(Shadow::GuiStyleVar_GrabRounding, st.GrabRounding, 3.f);
        checkFloatVar(Shadow::GuiStyleVar_TabRounding, st.TabRounding, 6.f);

        checkVec2Var(Shadow::GuiStyleVar_WindowPadding, st.WindowPadding, { 19.f, 21.f });
        checkVec2Var(Shadow::GuiStyleVar_FramePadding, st.FramePadding, { 11.f, 7.f });
        checkVec2Var(Shadow::GuiStyleVar_ItemSpacing, st.ItemSpacing, { 15.f, 13.f });
        checkVec2Var(Shadow::GuiStyleVar_WindowMinSize, st.WindowMinSize, { 240.f, 190.f });

        // 错误重载类型应安全忽略
        Shadow::PushStyleVar(Shadow::GuiStyleVar_WindowPadding, 1.f);
        Shadow::PushStyleVar(Shadow::GuiStyleVar_Alpha, Shadow::Vec2{ 1.f, 2.f });
        SHADOW_TEST_CHECK(r, sb.Ctx->StyleVarStack.empty());
    }

    inline void Test_ParseLabelAndIDOverloads(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        std::string_view disp1, disp2, dispHidden;
        size_t id1 = 0, id2 = 0, idHidden = 0;
        Shadow::ParseLabel("Save##1", disp1, id1);
        Shadow::ParseLabel("Save##2", disp2, id2);
        Shadow::ParseLabel("##HiddenOnly", dispHidden, idHidden);
        SHADOW_TEST_CHECK(r, disp1 == "Save" && disp2 == "Save" && id1 != id2);
        SHADOW_TEST_CHECK(r, dispHidden.empty() && idHidden != 0);

        int marker = 42;
        const size_t base = Shadow::GetID("Item");
        Shadow::PushID(7);
        const size_t byInt = Shadow::GetID("Item");
        Shadow::PopID();
        Shadow::PushID(&marker);
        const size_t byPtr = Shadow::GetID("Item");
        Shadow::PopID();
        SHADOW_TEST_CHECK(r, byInt != base);
        SHADOW_TEST_CHECK(r, byPtr != base);
        SHADOW_TEST_CHECK(r, byPtr != byInt);
        Shadow::PushID(nullptr);
        const size_t byNullStr = Shadow::GetID(static_cast<const char*>(nullptr));
        const size_t byEmptyStr = Shadow::GetID("");
        const size_t byNullVoid = Shadow::GetID(static_cast<const void*>(nullptr));
        const size_t byNullPtr = Shadow::GetID(nullptr);
        Shadow::PopID();
        SHADOW_TEST_CHECK(r, byNullStr == byEmptyStr);
        SHADOW_TEST_CHECK(r, byNullVoid == byNullPtr);
        SHADOW_TEST_CHECK(r, byNullStr != byNullPtr);
        SHADOW_TEST_CHECK(r, sb.Ctx->IDStack.empty());
    }

    inline void Test_DrawListExtraEdgeCases(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        Shadow::ShadowDrawList dl;
        const Shadow::ShadowTexture texA(reinterpret_cast<void*>(static_cast<uintptr_t>(0x11)));
        const Shadow::ShadowTexture texB(reinterpret_cast<void*>(static_cast<uintptr_t>(0x22)));

        // 圆角矩形与带纹理矩形不应拆分为 4 条 RectFilled
        dl.AddRect({ 0.f, 0.f }, { 40.f, 40.f }, { 1.f, 1.f, 1.f, 1.f }, 2.f, 6.f, Shadow::ShadowDrawFlags_RoundCornersAll);
        Shadow::PushTexture(texA);
        dl.AddRect({ 0.f, 0.f }, { 40.f, 40.f }, { 1.f, 1.f, 1.f, 1.f }, 2.f, 0.f, Shadow::ShadowDrawFlags_RoundCornersNone);
        // 显式纹理优先级高于纹理栈
        dl.AddTexture({ 0.f, 0.f }, { 10.f, 10.f }, { 1.f, 1.f, 1.f, 1.f }, texB);
        dl.AddTexture({ 0.f, 0.f }, { 10.f, 10.f }, { 1.f, 1.f, 1.f, 1.f });
        Shadow::PopTexture();
        SHADOW_TEST_CHECK(r, dl.CmdBuffer.size() == 4);
        if (dl.CmdBuffer.size() == 4) {
            SHADOW_TEST_CHECK(r, dl.CmdBuffer[0].type == Shadow::ShadowDrawCmdType::Rect);
            SHADOW_TEST_CHECK(r, dl.CmdBuffer[1].type == Shadow::ShadowDrawCmdType::Rect);
            SHADOW_TEST_CHECK(r, dl.CmdBuffer[2].texture == texB);
            SHADOW_TEST_CHECK(r, dl.CmdBuffer[3].texture == texA);
        }

        // 无效尺寸/半径安全丢弃 + 最小段数钳制
        dl.Clear();
        dl.AddRect({ 0.f, 0.f }, { 0.f, 20.f }, { 1.f, 1.f, 1.f, 1.f }, 0.f, 0.f, Shadow::ShadowDrawFlags_RoundCornersNone);
        dl.AddCircle({ 10.f, 10.f }, 0.f, { 1.f, 1.f, 1.f, 1.f }, 0, 1.f);
        dl.AddCircle({ 10.f, 10.f }, 10.f, { 1.f, 1.f, 1.f, 1.f }, 0, 0.f);
        dl.AddCircleFilled({ 10.f, 10.f }, -5.f, { 1.f, 1.f, 1.f, 1.f });
        dl.AddArcFilled({ 10.f, 10.f }, 10.f, 5.f, 0.f, 1.f, { 1.f, 1.f, 1.f, 1.f });
        dl.AddArcFilled({ 10.f, 10.f }, -1.f, 5.f, 0.f, 1.f, { 1.f, 1.f, 1.f, 1.f });
        SHADOW_TEST_CHECK(r, dl.CmdBuffer.empty());

        dl.AddCircle({ 10.f, 10.f }, 10.f, { 1.f, 1.f, 1.f, 1.f }, 1, 1.f);
        SHADOW_TEST_CHECK(r, dl.CmdBuffer.size() == 1 && dl.CmdBuffer[0].points.size() == 3);

        // AddArcFilled 整圆与部分圆端帽
        dl.Clear();
        dl.AddArcFilled({ 50.f, 50.f }, 10.f, 20.f, 0.f, Shadow::SHADOW_TWO_PI, { 1.f, 1.f, 1.f, 1.f });
        SHADOW_TEST_CHECK(r, dl.CmdBuffer.size() == 1 && dl.CmdBuffer[0].closed);
        dl.AddArcFilled({ 50.f, 50.f }, 10.f, 20.f, 0.f, 1.5f, { 1.f, 1.f, 1.f, 1.f }, 0, Shadow::ShadowDrawFlags_RoundCaps);
        SHADOW_TEST_CHECK(r, dl.CmdBuffer.size() == 4);
        if (dl.CmdBuffer.size() == 4) {
            SHADOW_TEST_CHECK(r, dl.CmdBuffer[2].type == Shadow::ShadowDrawCmdType::CircleFilled);
            SHADOW_TEST_CHECK(r, dl.CmdBuffer[3].type == Shadow::ShadowDrawCmdType::CircleFilled);
        }

        // Polyline 裁剪余量
        dl.Clear();
        const Shadow::Vec2 linePts[2] = { { 100.f, 10.f },{ 120.f, 10.f } };
        Shadow::PushClipRect({ 0.f, 0.f }, { 50.f, 50.f });
        dl.AddPolyline(linePts, 2, { 1.f, 1.f, 1.f, 1.f }, 2.f);
        Shadow::PopClipRect();
        SHADOW_TEST_CHECK(r, dl.CmdBuffer.empty());

        // ChannelsSplit > 8 扩容 & count <= 1 安全路径
        dl.Clear();
        dl.ChannelsSplit(12);
        dl.SetChannel(11);
        dl.AddLine({ 0.f, 0.f }, { 1.f, 1.f }, { 1.f, 1.f, 1.f, 1.f });
        dl.SetChannel(2);
        dl.AddRectFilled({ 0.f, 0.f }, { 2.f, 2.f }, { 1.f, 1.f, 1.f, 1.f });
        dl.ChannelsMerge();
        SHADOW_TEST_CHECK(r, dl.CmdBuffer.size() == 2);
        SHADOW_TEST_CHECK(r, dl.CmdBuffer[0].type == Shadow::ShadowDrawCmdType::RectFilled);
        SHADOW_TEST_CHECK(r, dl.CmdBuffer[1].type == Shadow::ShadowDrawCmdType::Line);
        SHADOW_TEST_CHECK(r, dl._ChannelsCount == 1 && dl._ChannelsCurrent == 0);

        dl.ChannelsSplit(0);
        dl.AddLine({ 0.f, 0.f }, { 2.f, 2.f }, { 1.f, 1.f, 1.f, 1.f });
        SHADOW_TEST_CHECK(r, dl.CmdBuffer.size() == 3);
    }

    inline void Test_RenderDrawDataOrder(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        Shadow::NewFrame();
        Shadow::Begin("OrderW1");
        Shadow::End();
        Shadow::Begin("OrderW2");
        Shadow::OpenPopup("OrderPop");
        if (Shadow::BeginPopup("OrderPop")) {
            Shadow::Text("P");
        }
        Shadow::EndPopup();
        Shadow::End();
        Shadow::Render();

        auto* dd = Shadow::GetDrawData();
        SHADOW_TEST_CHECK(r, dd != nullptr && dd->Valid);
        if (dd && dd->CmdLists.size() == 6) {
            SHADOW_TEST_CHECK(r, dd->CmdLists[0] == &sb.Ctx->BackgroundDrawList);
            SHADOW_TEST_CHECK(r, dd->CmdLists[1] == &sb.Ctx->Windows[Shadow::GetID("OrderW1")].DrawList);
            SHADOW_TEST_CHECK(r, dd->CmdLists[2] == &sb.Ctx->Windows[Shadow::GetID("OrderW2")].DrawList);
            SHADOW_TEST_CHECK(r, dd->CmdLists[3] == &sb.Ctx->Windows[Shadow::GetID("OrderPop")].DrawList);
            SHADOW_TEST_CHECK(r, dd->CmdLists[4] == &sb.Ctx->TooltipDrawList);
            SHADOW_TEST_CHECK(r, dd->CmdLists[5] == &sb.Ctx->ForegroundDrawList);
        }
        else {
            SHADOW_TEST_CHECK_MSG(r, false, std::format("unexpected CmdLists count={}", dd ? dd->CmdLists.size() : 0));
        }
    }

    inline void Test_ClipTextAllBranches(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        Shadow::SetBackendSupportsTextPixelClipping(false);
        Shadow::Vec2 outPos{};
        bool shouldDraw = true;

        // 空文本
        Shadow::ClipTextStringEx("", { 0.f, 0.f }, outPos, shouldDraw, sb.Ctx->DefaultFont, 1.f, false);
        SHADOW_TEST_CHECK(r, !shouldDraw);

        // 空裁剪框
        Shadow::PushClipRect({ 20.f, 20.f }, { 20.f, 40.f });
        Shadow::ClipTextStringEx("Hello", { 20.f, 22.f }, outPos, shouldDraw, sb.Ctx->DefaultFont, 1.f, false);
        Shadow::PopClipRect();
        SHADOW_TEST_CHECK(r, !shouldDraw);

        const std::string unit = "一二三四五六七八九十";
        const Shadow::Vec2 unitSz = Shadow::MeasureTextSize(unit);
        const float glyphW = std::max(1.f, Shadow::MeasureTextSize("一").x);
        const float clipTop = 10.f;
        const float clipBottom = clipTop + unitSz.y + 4.f;
        const float clipLeft = 50.f;
        const float clipRight = clipLeft + unitSz.x * 0.5f;

        Shadow::PushClipRect({ clipLeft, clipTop }, { clipRight, clipBottom });

        // 垂直方向上下越界
        Shadow::ClipTextStringEx(unit, { clipLeft, clipTop - 1.f }, outPos, shouldDraw, sb.Ctx->DefaultFont, 1.f, false);
        SHADOW_TEST_CHECK(r, !shouldDraw);
        Shadow::ClipTextStringEx(unit, { clipLeft, clipBottom - unitSz.y * 0.5f }, outPos, shouldDraw, sb.Ctx->DefaultFont, 1.f, false);
        SHADOW_TEST_CHECK(r, !shouldDraw);

        // 左右同时裁剪
        const float bothStartX = clipLeft - unitSz.x * 0.25f;
        const std::string bothClipped = Shadow::ClipTextStringEx(unit, { bothStartX, clipTop + 1.f }, outPos, shouldDraw, sb.Ctx->DefaultFont, 1.f, false);
        SHADOW_TEST_CHECK(r, shouldDraw && !bothClipped.empty() && bothClipped.size() < unit.size());
        SHADOW_TEST_CHECK(r, outPos.x >= clipLeft && outPos.x + Shadow::MeasureTextSize(bothClipped).x <= clipRight + 0.01f);
        SHADOW_TEST_CHECK(r, Shadow::Utf8AlignPos(bothClipped, static_cast<int>(bothClipped.size())) == static_cast<int>(bothClipped.size()));

        // 长文本快速路径垂直越界剔除
        std::string longTxt(Shadow::INPUT_TEXT_SEARCH_CHUNK_BYTES + 32, 'A');
        Shadow::ClipTextStringEx(longTxt, { clipLeft, clipBottom - unitSz.y * 0.5f }, outPos, shouldDraw, sb.Ctx->DefaultFont, 1.f, false);
        SHADOW_TEST_CHECK(r, !shouldDraw);
        Shadow::PopClipRect();

        // 可用宽度小于单字宽度应安全返回不绘制
        Shadow::PushClipRect({ 10.f, 10.f }, { 10.f + glyphW * 0.25f, 10.f + unitSz.y + 6.f });
        Shadow::ClipTextStringEx("一二", { 10.f, 11.f }, outPos, shouldDraw, sb.Ctx->DefaultFont, 1.f, false);
        SHADOW_TEST_CHECK(r, !shouldDraw);
        Shadow::PopClipRect();
    }

    inline void Test_BasicWidgetsBehavior(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        const auto& st = Shadow::GetStyle();
        const Shadow::ShadowTexture dummyTex(reinterpret_cast<void*>(static_cast<uintptr_t>(0x123)));
        bool chk = false, sw = false, selPtr = false;
        bool btnRet = false, imgBtnRet = false, selCopyRet = false;
        Shadow::Vec2 btnC{}, chkC{}, swC{}, selPtrC{}, selCopyC{}, imgBtnC{};
        Shadow::Vec2 swBoxMin{}, swBoxSize{};
        float knobXOff = -1.f, knobXOn = -1.f;
        size_t chkRectsOff = 0, chkRectsOn = 0;
        float imgAlphaDisabled = 1.f;
        bool imgTexMatched = false;

        auto centerLast = []() -> Shadow::Vec2 {
            const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax();
            return { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f };
            };

        auto drawFrame = [&]() {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Once);
            const float titleBarH = std::max(st.TitleBarMinHeight, sb.Ctx->ItemHeight + st.TitleBarPaddingY);
            const float winPadY = std::max(st.WindowPadding.y, Shadow::CalcRoundedCornerSafePadding(st.WindowRounding));
            const float winH = std::max({ 360.f, st.WindowMinSize.y, titleBarH + winPadY * 2.f + 5.f * (sb.Ctx->ItemHeight + st.ItemSpacing.y) + 2.f * (24.f + st.ItemSpacing.y) + 16.f });
            Shadow::SetNextWindowSize({ std::max(420.f, st.WindowMinSize.x), winH }, Shadow::ShadowCond_Once);
            Shadow::Begin("BasicWWin");
            btnRet = Shadow::Button("B");
            btnC = centerLast();

            const size_t chkBefore = sb.Ctx->CurrentWindow->DrawList.CmdBuffer.size();
            Shadow::Checkbox("C", &chk);
            if (!chk) chkRectsOff = sb.Ctx->CurrentWindow->DrawList.CmdBuffer.size() - chkBefore;
            else chkRectsOn = sb.Ctx->CurrentWindow->DrawList.CmdBuffer.size() - chkBefore;
            chkC = centerLast();

            const size_t swBefore = sb.Ctx->CurrentWindow->DrawList.CmdBuffer.size();
            Shadow::Switch("S", &sw);
            swC = centerLast();
            {
                const float itemH = Shadow::GetItemRectSize().y;
                const float pad = st.SwitchPadding;
                const float knobSz = itemH - pad * 2.f;
                const float boxW = knobSz * 2.f + pad * 2.f;
                swBoxSize = { boxW, itemH };
                swBoxMin = { Shadow::GetItemRectMax().x - boxW, Shadow::GetItemRectMin().y };
                for (size_t i = swBefore; i < sb.Ctx->CurrentWindow->DrawList.CmdBuffer.size(); ++i) {
                    const auto& cmd = sb.Ctx->CurrentWindow->DrawList.CmdBuffer[i];
                    if (cmd.type == Shadow::ShadowDrawCmdType::RectFilled && std::abs(cmd.size.x - knobSz) < 0.05f) {
                        if (!sw) knobXOff = cmd.pos.x;
                        else knobXOn = cmd.pos.x;
                    }
                }
            }

            Shadow::Selectable("SP", &selPtr);
            selPtrC = centerLast();
            selCopyRet = Shadow::Selectable("SC", false, { 120.f, 0.f });
            selCopyC = centerLast();

            Shadow::BeginDisabled(true);
            const size_t imgBefore = sb.Ctx->CurrentWindow->DrawList.CmdBuffer.size();
            Shadow::Image(dummyTex, { 32.f, 24.f }, { 1.f, 1.f, 1.f, 0.8f });
            for (size_t i = imgBefore; i < sb.Ctx->CurrentWindow->DrawList.CmdBuffer.size(); ++i) {
                const auto& cmd = sb.Ctx->CurrentWindow->DrawList.CmdBuffer[i];
                if (cmd.type == Shadow::ShadowDrawCmdType::Texture) {
                    imgTexMatched = (cmd.texture == dummyTex);
                    imgAlphaDisabled = cmd.color.a;
                }
            }
            Shadow::EndDisabled();

            imgBtnRet = Shadow::ImageButton("##IB", dummyTex, { 32.f, 24.f });
            imgBtnC = centerLast();

            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawFrame();
        SHADOW_TEST_CHECK(r, imgTexMatched);
        SHADOW_TEST_CHECK_NEAR(r, imgAlphaDisabled, 0.8f * st.DisabledAlpha * st.Alpha, 1e-3f);

        // Button 仅在按下首帧返回 true，按住与松开返回 false
        sb.ClickAt(btnC); drawFrame();
        SHADOW_TEST_CHECK(r, btnRet);
        drawFrame();
        SHADOW_TEST_CHECK(r, !btnRet);
        sb.ReleaseAt(btnC); drawFrame();
        SHADOW_TEST_CHECK(r, !btnRet);

        // Checkbox 勾选后多绘制一条 checkmark RectFilled
        sb.ClickAt(chkC); drawFrame(); sb.ReleaseAt(chkC);
        SHADOW_TEST_CHECK(r, chk && chkRectsOn == chkRectsOff + 1);

        // Switch 滑块从左移到右
        sb.ClickAt(swC); drawFrame(); sb.ReleaseAt(swC);
        SHADOW_TEST_CHECK(r, sw);
        const float expectedKnobDelta = swBoxSize.y - st.SwitchPadding * 2.f;
        SHADOW_TEST_CHECK_NEAR(r, knobXOn - knobXOff, expectedKnobDelta, 0.5f);

        // Selectable 指针版翻转，值拷贝版返回点击
        sb.ClickAt(selPtrC); drawFrame(); sb.ReleaseAt(selPtrC);
        SHADOW_TEST_CHECK(r, selPtr);
        sb.ClickAt(selCopyC); drawFrame(); sb.ReleaseAt(selCopyC);
        SHADOW_TEST_CHECK(r, selCopyRet);

        // ImageButton 点击
        sb.ClickAt(imgBtnC); drawFrame(); sb.ReleaseAt(imgBtnC);
        SHADOW_TEST_CHECK(r, imgBtnRet);
    }

    inline void Test_HelpMarkerAutoWrapAndTooltip(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        const auto& st = Shadow::GetStyle();
        const float markerW = Shadow::MeasureTextSize("(?)").x;
        const float padX = std::max(st.WindowPadding.x, Shadow::CalcRoundedCornerSafePadding(st.WindowRounding));
        const float winW = std::max(st.WindowMinSize.x, padX * 2.f + markerW * 4.f + 40.f);
        const float winH = std::max(st.WindowMinSize.y, 180.f);
        const float nearRightW = std::max(10.f, winW - padX * 2.f - markerW * 0.5f);

        float dummyBottomY = 0.f, wrapMarkerY = 0.f;
        float noWrapBaseY = 0.f, noWrapMarkerY = 0.f;
        Shadow::Vec2 hoverMarkerC{};

        auto drawFrame = [&]() {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSize({ winW, winH }, Shadow::ShadowCond_Once);
            Shadow::Begin("HMWin");

            Shadow::Dummy({ nearRightW, sb.Ctx->ItemHeight });
            dummyBottomY = Shadow::GetItemRectMax().y;
            Shadow::HelpMarker("Wrapped tooltip text", "(?)", 120.f, false, sb.Ctx->DefaultFont, 1.2f);
            wrapMarkerY = Shadow::GetItemRectMin().y;
            {
                const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax();
                hoverMarkerC = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f };
            }

            Shadow::Dummy({ nearRightW, sb.Ctx->ItemHeight });
            noWrapBaseY = Shadow::GetItemRectMin().y;
            Shadow::HelpMarker("NoWrap tip", "(?)", 120.f, true, {}, 1.0f);
            noWrapMarkerY = Shadow::GetItemRectMin().y;

            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawFrame();
        SHADOW_TEST_CHECK(r, wrapMarkerY >= dummyBottomY - 0.5f);
        SHADOW_TEST_CHECK_NEAR(r, noWrapMarkerY, noWrapBaseY, 0.5f);
        SHADOW_TEST_CHECK(r, sb.Ctx->FontStack.empty());

        Shadow::AddMousePosEvent(hoverMarkerC.x, hoverMarkerC.y);
        drawFrame();
        SHADOW_TEST_CHECK(r, !sb.Ctx->TooltipDrawList.CmdBuffer.empty());
    }

    inline void Test_TextWrappedExtremeCases(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        Shadow::NewFrame();
        Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Once);
        Shadow::SetNextWindowSize({ 300.f, 240.f }, Shadow::ShadowCond_Once);
        Shadow::Begin("WrapExtWin");

        // 窄于单个字形时必须逐码点推进且不死循环、不产生 U+FFFD
        const size_t beforeNarrow = sb.Ctx->CurrentWindow->DrawList.CmdBuffer.size();
        Shadow::TextWrapped({ 1.f, 1.f, 1.f, 1.f }, "A中😀B", { 1.f, 0.f });
        size_t narrowLines = 0;
        bool validUtf8 = true;
        for (size_t i = beforeNarrow; i < sb.Ctx->CurrentWindow->DrawList.CmdBuffer.size(); ++i) {
            const auto& cmd = sb.Ctx->CurrentWindow->DrawList.CmdBuffer[i];
            if (cmd.type == Shadow::ShadowDrawCmdType::Text) {
                ++narrowLines;
                size_t p = 0;
                while (p < cmd.text.size()) {
                    size_t np = p;
                    if (Shadow::DecodeUTF8Codepoint(cmd.text, p, np) == Shadow::UNICODE_REPLACEMENT_CHAR) {
                        validUtf8 = false;
                    }
                    p = np;
                }
            }
        }
        // size_arg.y 最小高度保障
        Shadow::TextWrapped({ 1.f, 1.f, 1.f, 1.f }, "Hi", { 120.f, 80.f });
        const float minBlockH = Shadow::GetItemRectSize().y;
        Shadow::End();
        Shadow::Render();

        SHADOW_TEST_CHECK(r, narrowLines == 4 && validUtf8);
        SHADOW_TEST_CHECK_NEAR(r, minBlockH, 80.f, 0.5f);
    }

    inline void Test_InputTextUtf8DeleteAndAutoSelect(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        const auto& st = Shadow::GetStyle();
        const float scrollBoxW = std::max(80.f, st.FramePadding.x * 2.f + 48.f);
        const float titleBarH = std::max(st.TitleBarMinHeight, sb.Ctx->ItemHeight + st.TitleBarPaddingY);
        const float winW = std::max(440.f, st.WindowMinSize.x);
        const float winH = std::max(360.f, titleBarH + st.WindowPadding.y * 2.f + 6.f * (sb.Ctx->ItemHeight + st.ItemSpacing.y));

        std::string utf = "A中😀B";
        std::string autoSel = "OldValue";
        std::string sci;
        std::string blink = "X";
        std::string cenLong(40, 'M');
        while (Shadow::MeasureTextSize(cenLong).x < scrollBoxW * 2.f) cenLong.append(16, 'M');
        std::string pwdCenLong(40, 'P');
        while (Shadow::MeasureTextSize(std::string(pwdCenLong.size(), '*')).x < scrollBoxW * 2.f) pwdCenLong.append(16, 'P');

        Shadow::Vec2 utfC{}, autoC{}, sciC{}, blinkC{}, cenLongMin{}, cenLongMax{}, pwdMin{}, pwdMax{};
        bool sawBlinkCursor = false;
        bool selClippedOk = true;
        bool sawCenSel = false;

        auto drawFrame = [&]() {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSize({ winW, winH }, Shadow::ShadowCond_Once);
            Shadow::Begin("ITExtWin");

            Shadow::InputText("##u", utf, Shadow::ShadowInputTextFlags_NoName);
            { const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax(); utfC = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f }; }

            Shadow::InputText("##a", autoSel, Shadow::ShadowInputTextFlags_NoName | Shadow::ShadowInputTextFlags_AutoSelectAll);
            { const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax(); autoC = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f }; }

            Shadow::InputText("##s", sci, Shadow::ShadowInputTextFlags_NoName | Shadow::ShadowInputTextFlags_CharsScientific);
            { const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax(); sciC = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f }; }

            const size_t beforeBlink = sb.Ctx->CurrentWindow->DrawList.CmdBuffer.size();
            Shadow::InputText("##b", blink, Shadow::ShadowInputTextFlags_NoName);
            const auto bmn = Shadow::GetItemRectMin(), bmx = Shadow::GetItemRectMax();
            blinkC = { (bmn.x + bmx.x) * 0.5f, (bmn.y + bmx.y) * 0.5f };
            sawBlinkCursor = false;
            for (size_t i = beforeBlink; i < sb.Ctx->CurrentWindow->DrawList.CmdBuffer.size(); ++i) {
                const auto& cmd = sb.Ctx->CurrentWindow->DrawList.CmdBuffer[i];
                if (cmd.type == Shadow::ShadowDrawCmdType::RectFilled && std::abs(cmd.size.x - st.InputTextCursorWidth) < 0.05f) {
                    sawBlinkCursor = true;
                }
            }

            const size_t beforeCen = sb.Ctx->CurrentWindow->DrawList.CmdBuffer.size();
            Shadow::InputText("##cl", cenLong, Shadow::ShadowInputTextFlags_NoName | Shadow::ShadowInputTextFlags_AlignCenter, { scrollBoxW, 0.f });
            cenLongMin = Shadow::GetItemRectMin(); cenLongMax = Shadow::GetItemRectMax();
            sawCenSel = false;
            for (size_t i = beforeCen + 1; i < sb.Ctx->CurrentWindow->DrawList.CmdBuffer.size(); ++i) {
                const auto& cmd = sb.Ctx->CurrentWindow->DrawList.CmdBuffer[i];
                if (cmd.type == Shadow::ShadowDrawCmdType::RectFilled &&
                    std::abs(cmd.pos.y - (cenLongMin.y + st.InputTextSelectionPaddingY)) < 0.05f &&
                    cmd.size.x > st.InputTextCursorWidth + 0.5f) {
                    sawCenSel = true;
                    if (cmd.pos.x < cenLongMin.x - 0.5f || cmd.pos.x + cmd.size.x > cenLongMax.x + 0.5f) {
                        selClippedOk = false;
                    }
                }
            }

            Shadow::InputText("##pl", pwdCenLong, Shadow::ShadowInputTextFlags_NoName | Shadow::ShadowInputTextFlags_AlignCenter | Shadow::ShadowInputTextFlags_Password, { scrollBoxW, 0.f });
            pwdMin = Shadow::GetItemRectMin(); pwdMax = Shadow::GetItemRectMax();

            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawFrame();
        // UTF-8 Delete（中 + 😀）+ Shift+Right 替换
        sb.ClickAt(utfC); drawFrame(); sb.ReleaseAt(utfC);
        Shadow::AddKeyEvent(Shadow::ShadowKey_Home, true); drawFrame(); Shadow::AddKeyEvent(Shadow::ShadowKey_Home, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_RightArrow, true); drawFrame(); Shadow::AddKeyEvent(Shadow::ShadowKey_RightArrow, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_Delete, true); drawFrame(); Shadow::AddKeyEvent(Shadow::ShadowKey_Delete, false);
        SHADOW_TEST_CHECK_MSG(r, utf == "A😀B", std::format("got='{}'", utf));
        Shadow::AddKeyEvent(Shadow::ShadowKey_Delete, true); drawFrame(); Shadow::AddKeyEvent(Shadow::ShadowKey_Delete, false);
        SHADOW_TEST_CHECK_MSG(r, utf == "AB", std::format("got='{}'", utf));
        Shadow::AddKeyEvent(Shadow::ShadowKey_Home, true); drawFrame(); Shadow::AddKeyEvent(Shadow::ShadowKey_Home, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftShift, true);
        Shadow::AddKeyEvent(Shadow::ShadowKey_RightArrow, true); drawFrame(); Shadow::AddKeyEvent(Shadow::ShadowKey_RightArrow, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftShift, false);
        Shadow::AddInputCharactersUTF8("Z"); drawFrame();
        SHADOW_TEST_CHECK_MSG(r, utf == "ZB", std::format("got='{}'", utf));

        // AutoSelectAll 聚焦即替换
        sb.ClickAt(autoC); drawFrame(); sb.ReleaseAt(autoC);
        SHADOW_TEST_CHECK(r, sb.Ctx->InputSelectionStart == 0 && sb.Ctx->InputSelectionEnd == static_cast<int>(autoSel.size()));
        Shadow::AddInputCharactersUTF8("New"); drawFrame();
        SHADOW_TEST_CHECK(r, autoSel == "New");

        // CharsScientific 过滤
        sb.ClickAt(sciC); drawFrame(); sb.ReleaseAt(sciC);
        Shadow::AddInputCharactersUTF8("1.5e-2x"); drawFrame();
        SHADOW_TEST_CHECK(r, sci == "1.5e-2");

        // 光标闪烁切换（基于当前时间向前推进到下一个偶数/奇数相位）
        const double blinkMs = static_cast<double>(std::max(1, st.InputTextCursorBlinkIntervalMS));
        const uint64_t curPhase = static_cast<uint64_t>(sb.Ctx->RealTimeSeconds * 1000.0 / blinkMs);
        const uint64_t evenPhase = (curPhase % 2 == 0) ? (curPhase + 2) : (curPhase + 1);
        sb.ClickAt(blinkC);
        sb.Ctx->RealTimeSeconds = (static_cast<double>(evenPhase) + 0.25) * blinkMs * 0.001;
        drawFrame();
        sb.ReleaseAt(blinkC);
        SHADOW_TEST_CHECK(r, sawBlinkCursor);
        sb.Ctx->RealTimeSeconds = (static_cast<double>(evenPhase + 1) + 0.25) * blinkMs * 0.001;
        drawFrame();
        SHADOW_TEST_CHECK(r, !sawBlinkCursor);

        // AlignCenter 长文本与密码框溢出滚动及选区裁剪
        const Shadow::Vec2 cenLongC = { (cenLongMin.x + cenLongMax.x) * 0.5f, (cenLongMin.y + cenLongMax.y) * 0.5f };
        sb.ClickAt(cenLongC); drawFrame(); sb.ReleaseAt(cenLongC);
        SHADOW_TEST_CHECK(r, sb.Ctx->ImeDataPending.InputPos.x >= cenLongMin.x && sb.Ctx->ImeDataPending.InputPos.x <= cenLongMax.x + 0.5f);
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftCtrl, true);
        Shadow::AddKeyEvent(Shadow::ShadowKey_A, true); drawFrame(); Shadow::AddKeyEvent(Shadow::ShadowKey_A, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftCtrl, false);
        SHADOW_TEST_CHECK(r, sawCenSel&& selClippedOk);

        const Shadow::Vec2 pwdC = { (pwdMin.x + pwdMax.x) * 0.5f, (pwdMin.y + pwdMax.y) * 0.5f };
        sb.ClickAt(pwdC); drawFrame(); sb.ReleaseAt(pwdC);
        SHADOW_TEST_CHECK(r, sb.Ctx->ImeDataPending.InputPos.x >= pwdMin.x && sb.Ctx->ImeDataPending.InputPos.x <= pwdMax.x + 0.5f);

        // Render() 在无焦点输入时应清除孤立 UTF-16 高代理
        sb.ClickAt({ 5.f, 5.f }); drawFrame(); sb.ReleaseAt({ 5.f, 5.f });
        Shadow::AddInputCharacterUTF16(0xD83D);
        SHADOW_TEST_CHECK(r, sb.Ctx->InputPendingSurrogate == 0xD83D);
        Shadow::Render();
        SHADOW_TEST_CHECK(r, sb.Ctx->InputPendingSurrogate == 0);
    }

    inline void Test_InputFloatModes(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        float v1 = 3.5f, v2 = 0.0f;
        Shadow::Vec2 c1{}, c2{};
        auto drawFrame = [&]() {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Once);
            const auto& winSt = Shadow::GetStyle();
            const float winH = CalcMinWindowHeight(sb.Ctx, 2.f * (sb.Ctx->ItemHeight + winSt.ItemSpacing.y));
            Shadow::SetNextWindowSize({ std::max(360.f, winSt.WindowMinSize.x), winH }, Shadow::ShadowCond_Once);
            Shadow::Begin("IFModeWin");
            Shadow::InputFloat("##noName", &v1, 0.f, 0.f, "{:.2f}", Shadow::ShadowInputTextFlags_NoName | Shadow::ShadowInputTextFlags_AlignCenter);
            { const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax(); c1 = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f }; }
            Shadow::InputFloat("##empty", &v2, 0.f, 0.f, "{:.2f}", Shadow::ShadowInputTextFlags_NoName | Shadow::ShadowInputTextFlags_DisplayEmptyRefVal);
            { const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax(); c2 = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f }; }
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawFrame();
        Shadow::PushID("##empty");
        const size_t emptyInputId = Shadow::GetID("##InputFloatText");
        Shadow::PopID();
        SHADOW_TEST_CHECK(r, sb.Ctx->InputBuffers[emptyInputId].empty());

        // 科学计数法解析 + 无 ParseEmptyRefVal 时清空不覆盖旧值
        sb.ClickAt(c1); drawFrame(); sb.ReleaseAt(c1);
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftCtrl, true);
        Shadow::AddKeyEvent(Shadow::ShadowKey_A, true); drawFrame(); Shadow::AddKeyEvent(Shadow::ShadowKey_A, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftCtrl, false);
        Shadow::AddInputCharactersUTF8("1.5e2"); drawFrame();
        SHADOW_TEST_CHECK_NEAR(r, v1, 150.f, 1e-3f);

        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftCtrl, true);
        Shadow::AddKeyEvent(Shadow::ShadowKey_A, true); drawFrame(); Shadow::AddKeyEvent(Shadow::ShadowKey_A, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftCtrl, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_Backspace, true); drawFrame(); Shadow::AddKeyEvent(Shadow::ShadowKey_Backspace, false);
        SHADOW_TEST_CHECK_NEAR(r, v1, 150.f, 1e-3f);
    }

    inline void Test_SliderExtraModesAndHover(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        const auto& st = Shadow::GetStyle();
        float cont = 0.f, neg = -50.f, dis = 25.f, cacheV = 0.5f;
        Shadow::Vec2 contStart{}, contSize{}, contBoxC{};
        Shadow::Vec2 negStart{}, negSize{};
        Shadow::Vec2 disStart{}, disSize{}, disBoxC{};
        Shadow::Vec2 otherBtnC{};
        float negKnobX = -1.f;
        bool selfHovDrag = false, otherHovDrag = true;
        bool selfHovInput = false;
        float fontScaleUse = 1.0f;
        float extraPadX = st.FramePadding.x;

        auto drawFrame = [&]() {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Once);
            const float winH = CalcMinWindowHeight(sb.Ctx, 5.f * (sb.Ctx->ItemHeight + st.ItemSpacing.y));
            Shadow::SetNextWindowSize({ std::max(460.f, st.WindowMinSize.x), winH }, Shadow::ShadowCond_Once);
            Shadow::Begin("SliderExtWin");

            Shadow::Slider("Cont", &cont, 0.f, 100.f, 0.f);
            {
                const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax();
                Shadow::PushID("Cont"); const size_t sid = Shadow::GetID("##SliderInput"); Shadow::PopID();
                const float bw = sb.Ctx->SliderInputWidthCache[sid];
                contStart = { Shadow::GetWindowPos().x + Shadow::GetControlOffsetX(), mn.y };
                contSize = { (mx.x - bw - st.ItemSpacing.x) - contStart.x, mx.y - mn.y };
                contBoxC = { mx.x - bw * 0.5f, (mn.y + mx.y) * 0.5f };
                selfHovDrag = Shadow::IsItemHovered();
                selfHovInput = selfHovDrag;
            }

            Shadow::Button("Other");
            {
                const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax();
                otherBtnC = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f };
                otherHovDrag = Shadow::IsItemHovered();
            }

            const size_t beforeNeg = sb.Ctx->CurrentWindow->DrawList.CmdBuffer.size();
            Shadow::Slider("Neg", &neg, -50.f, 50.f, 0.f);
            {
                const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax();
                Shadow::PushID("Neg"); const size_t sid = Shadow::GetID("##SliderInput"); Shadow::PopID();
                const float bw = sb.Ctx->SliderInputWidthCache[sid];
                negStart = { Shadow::GetWindowPos().x + Shadow::GetControlOffsetX(), mn.y };
                negSize = { (mx.x - bw - st.ItemSpacing.x) - negStart.x, mx.y - mn.y };
                for (size_t i = beforeNeg; i < sb.Ctx->CurrentWindow->DrawList.CmdBuffer.size(); ++i) {
                    const auto& cmd = sb.Ctx->CurrentWindow->DrawList.CmdBuffer[i];
                    if (cmd.type == Shadow::ShadowDrawCmdType::RectFilled &&
                        std::abs(cmd.size.x - st.SliderKnobWidth) < 0.05f &&
                        std::abs(cmd.pos.y - mn.y) < 0.5f) {
                        negKnobX = cmd.pos.x;
                    }
                }
            }

            Shadow::BeginDisabled(true);
            Shadow::Slider("Dis", &dis, 0.f, 100.f, 1.f);
            {
                const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax();
                Shadow::PushID("Dis"); const size_t sid = Shadow::GetID("##SliderInput"); Shadow::PopID();
                const float bw = sb.Ctx->SliderInputWidthCache[sid];
                disStart = { Shadow::GetWindowPos().x + Shadow::GetControlOffsetX(), mn.y };
                disSize = { (mx.x - bw - st.ItemSpacing.x) - disStart.x, mx.y - mn.y };
                disBoxC = { mx.x - bw * 0.5f, (mn.y + mx.y) * 0.5f };
            }
            Shadow::EndDisabled();

            Shadow::PushStyleVar(Shadow::GuiStyleVar_FramePadding, { extraPadX, st.FramePadding.y });
            Shadow::PushFont(sb.Ctx->DefaultFont, fontScaleUse);
            Shadow::Slider("CacheF", &cacheV, 0.f, 10.f, 0.1f);
            Shadow::PopFont();
            Shadow::PopStyleVar();

            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawFrame();
        // 负区间两端滑块夹紧验证
        SHADOW_TEST_CHECK_NEAR(r, negKnobX, negStart.x, 0.5f);
        neg = 50.f; drawFrame();
        SHADOW_TEST_CHECK_NEAR(r, negKnobX, negStart.x + negSize.x - st.SliderKnobWidth, 0.5f);

        // step==0 连续拖拽 + 键盘按比例步进 + 拖拽自身 IsItemHovered 放行
        sb.ClickAt({ contStart.x + contSize.x * 0.30f, contStart.y + contSize.y * 0.5f });
        drawFrame();
        SHADOW_TEST_CHECK_NEAR(r, cont, 30.f, 1.0f);
        SHADOW_TEST_CHECK(r, selfHovDrag);
        sb.ReleaseAt({ contStart.x + contSize.x * 0.30f, contStart.y + contSize.y * 0.5f });
        drawFrame();
        const float beforeKey = cont;
        Shadow::AddKeyEvent(Shadow::ShadowKey_RightArrow, true); drawFrame(); Shadow::AddKeyEvent(Shadow::ShadowKey_RightArrow, false);
        SHADOW_TEST_CHECK_NEAR(r, cont - beforeKey, 100.f * st.SliderKeyboardStepRatio, 0.1f);

        // 正在拖拽 Cont 时悬停 Other 应被拦截
        sb.ClickAt({ contStart.x + contSize.x * 0.5f, contStart.y + contSize.y * 0.5f });
        drawFrame();
        Shadow::AddMousePosEvent(otherBtnC.x, otherBtnC.y);
        drawFrame();
        SHADOW_TEST_CHECK(r, !otherHovDrag);
        sb.ReleaseAt(otherBtnC);

        // 激活 ##SliderInput 后外部改值不应覆盖输入框缓冲区，且自身悬停放行
        Shadow::PushID("Cont"); const size_t contSid = Shadow::GetID("##SliderInput"); Shadow::PopID();
        sb.ClickAt(contBoxC); drawFrame(); sb.ReleaseAt(contBoxC);
        const std::string savedBuf = sb.Ctx->InputBuffers[contSid];
        cont = 88.f;
        drawFrame();
        SHADOW_TEST_CHECK(r, sb.Ctx->InputBuffers[contSid] == savedBuf);
        SHADOW_TEST_CHECK(r, selfHovInput);
        sb.ClickAt({ 5.f, 5.f }); drawFrame(); sb.ReleaseAt({ 5.f, 5.f });

        // 禁用滑块屏蔽拖拽与输入框
        sb.ClickAt({ disStart.x + disSize.x * 0.9f, disStart.y + disSize.y * 0.5f }); drawFrame();
        sb.ReleaseAt({ disStart.x + disSize.x * 0.9f, disStart.y + disSize.y * 0.5f });
        sb.ClickAt(disBoxC); drawFrame(); sb.ReleaseAt(disBoxC);
        Shadow::AddInputCharactersUTF8("99"); drawFrame();
        SHADOW_TEST_CHECK_NEAR(r, dis, 25.f, 1e-3f);

        // 缓存 key 在 FontScale 或 FramePadding.x 变化时失效更新
        Shadow::PushID("CacheF"); const size_t cacheSid = Shadow::GetID("##SliderInput"); Shadow::PopID();
        const float wBase = sb.Ctx->SliderInputWidthCache[cacheSid];
        fontScaleUse = 2.0f; drawFrame();
        const float wScaled = sb.Ctx->SliderInputWidthCache[cacheSid];
        fontScaleUse = 1.0f; extraPadX = st.FramePadding.x + 12.f; drawFrame();
        const float wPadded = sb.Ctx->SliderInputWidthCache[cacheSid];
        SHADOW_TEST_CHECK(r, wScaled > wBase);
        SHADOW_TEST_CHECK(r, wPadded > wBase);
    }

    inline void Test_ComboExtraModesAndOffscreen(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        const auto& st = Shadow::GetStyle();
        int sel = 0, oob = 99, disSel = 0;
        const std::vector<std::string> items = { "One", "Two", "Three" };
        Shadow::Vec2 mainClick{}, disClick{};
        bool sawOobUnknown = false;

        auto drawFrame = [&](bool pushOffscreen) {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Once);
            const float winH = CalcMinWindowHeight(sb.Ctx, 3.f * (sb.Ctx->ItemHeight + st.ItemSpacing.y));
            Shadow::SetNextWindowSize({ std::max(400.f, st.WindowMinSize.x), winH }, Shadow::ShadowCond_Once);
            Shadow::Begin("ComboExtWin");
            if (pushOffscreen) {
                Shadow::Dummy({ 10.f, 500.f });
            }
            Shadow::Combo("##MainC", &sel, items, Shadow::ShadowComboFlags_NoText | Shadow::ShadowComboFlags_NoRightAlign, { 160.f, 0.f });
            {
                const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax();
                mainClick = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f };
            }
            Shadow::Combo("OOB", &oob, items);
            Shadow::BeginDisabled(true);
            Shadow::Combo("DisC", &disSel, items);
            {
                const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax();
                const float triSize = (mx.y - mn.y) * st.ComboArrowSizeRatio;
                disClick = { mx.x - st.FramePadding.x - triSize * 0.5f, (mn.y + mx.y) * 0.5f };
            }
            Shadow::EndDisabled();

            sawOobUnknown = false;
            for (const auto& cmd : sb.Ctx->CurrentWindow->DrawList.CmdBuffer) {
                if (cmd.type == Shadow::ShadowDrawCmdType::Text && cmd.text == "Unknown") sawOobUnknown = true;
            }
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        Shadow::PushID("##MainC"); const size_t popId = Shadow::GetID("##ComboPopup"); Shadow::PopID();
        Shadow::PushID("DisC"); const size_t disPopId = Shadow::GetID("##ComboPopup"); Shadow::PopID();

        drawFrame(false);
        SHADOW_TEST_CHECK(r, sawOobUnknown);

        // 禁用 Combo 不可打开弹窗
        sb.ClickAt(disClick); drawFrame(false); sb.ReleaseAt(disClick);
        SHADOW_TEST_CHECK(r, !Shadow::IsPopupOpen(disPopId));

        // 再次点击关闭已打开弹窗
        sb.ClickAt(mainClick); drawFrame(false); sb.ReleaseAt(mainClick);
        SHADOW_TEST_CHECK(r, Shadow::IsPopupOpen(popId));
        sb.ClickAt(mainClick); drawFrame(false); sb.ReleaseAt(mainClick);
        SHADOW_TEST_CHECK(r, !Shadow::IsPopupOpen(popId));

        // 离屏 Combo 仍应维持并可点击选择其弹窗
        sb.ClickAt(mainClick); drawFrame(false); sb.ReleaseAt(mainClick);
        SHADOW_TEST_CHECK(r, Shadow::IsPopupOpen(popId));
        drawFrame(true);
        const auto& popWin = sb.Ctx->Windows[popId];
        const float popPadY = Shadow::CalcRoundedCornerSafePadding(Shadow::CalcEffectiveRounding(st.PopupRounding, popWin.Size));
        const Shadow::Vec2 opt2 = { popWin.Pos.x + popWin.Size.x * 0.5f, popWin.Pos.y + popPadY + sb.Ctx->ItemHeight * 1.5f };
        sb.ClickAt(opt2); drawFrame(true); sb.ReleaseAt(opt2);
        SHADOW_TEST_CHECK(r, sel == 1 && !Shadow::IsPopupOpen(popId));
    }

    inline void Test_ColorPickerExtraModesAndHexLive(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        auto& st = Shadow::GetStyle();
        const float origRounding = st.PopupRounding;
        st.PopupRounding = std::ceil(st.CPPadding / Shadow::ROUNDED_CORNER_INSET_FACTOR) + 12.f;

        Shadow::Color col{ 0.f, 1.f, 0.f, 0.5f };
        float rgbOnly[3] = { 1.f, 0.f, 0.f };
        Shadow::Vec2 colC{}, rgbC{};
        size_t semiRects = 0, solidRects = 0;

        auto drawFrame = [&](bool offscreen) {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSize({ std::max(420.f, st.WindowMinSize.x), std::max(360.f, st.WindowMinSize.y) }, Shadow::ShadowCond_Once);
            Shadow::Begin("CPExtWin");
            if (offscreen) Shadow::Dummy({ 10.f, 600.f });

            const size_t beforeCol = sb.Ctx->CurrentWindow->DrawList.CmdBuffer.size();
            Shadow::ColorPicker("Col", &col);
            const size_t countCol = sb.Ctx->CurrentWindow->DrawList.CmdBuffer.size() - beforeCol;
            if (col.a < 1.f) semiRects = countCol;
            else solidRects = countCol;
            {
                const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax();
                const float bw = mx.y - mn.y;
                colC = { mx.x - bw * 0.5f, (mn.y + mx.y) * 0.5f };
            }

            Shadow::ColorPicker("RGB", &rgbOnly[0], &rgbOnly[1], &rgbOnly[2], nullptr, Shadow::ShadowColorPickerFlags_NoRightAlign);
            {
                const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax();
                const float bw = mx.y - mn.y;
                rgbC = { mx.x - bw * 0.5f, (mn.y + mx.y) * 0.5f };
            }
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawFrame(false);
        col.a = 1.0f; drawFrame(false);
        SHADOW_TEST_CHECK(r, semiRects > solidRects);

        // 打开弹窗后验证圆角 safePad 扩宽 & 拖拽 SV 不带动弹窗
        sb.ClickAt(colC); drawFrame(false); sb.ReleaseAt(colC);
        Shadow::PushID("Col"); const size_t popId = Shadow::GetID("##ColorPickerPopup"); Shadow::PopID();
        SHADOW_TEST_CHECK(r, Shadow::IsPopupOpen(popId));
        const Shadow::Vec2 popStart = sb.Ctx->Windows[popId].Pos;
        const float effRound = Shadow::CalcEffectiveRounding(st.PopupRounding, sb.Ctx->Windows[popId].Size);
        const float pad = std::max(st.CPPadding, Shadow::CalcRoundedCornerSafePadding(effRound));
        const Shadow::Vec2 svPos = { popStart.x + pad, popStart.y + pad };
        const float hexBoxHBase = std::max(st.ColorPickerHexBoxMinHeight, sb.Ctx->ItemHeight + st.ColorPickerHexBoxExtraHeight);
        const float baseW = st.CPPadding * 2.f + st.CPSVSize + st.CPSpacing * 2.f + st.CPHueWidth + st.CPAlphaWidth;
        const float baseH = st.CPPadding * 2.f + st.CPSVSize + st.CPSpacing + hexBoxHBase;
        const float expectedExtra = (Shadow::CalcRoundedCornerSafePadding(effRound) - st.CPPadding) * 2.f;
        SHADOW_TEST_CHECK(r, expectedExtra > 0.f);
        SHADOW_TEST_CHECK_NEAR(r, sb.Ctx->Windows[popId].Size.x, baseW + expectedExtra, 0.5f);
        SHADOW_TEST_CHECK_NEAR(r, sb.Ctx->Windows[popId].Size.y, baseH + expectedExtra, 0.5f);

        sb.ClickAt({ svPos.x + st.CPSVSize * 0.5f, svPos.y + st.CPSVSize * 0.5f });
        drawFrame(false);
        Shadow::AddMousePosEvent(svPos.x + st.CPSVSize * 0.8f, svPos.y + st.CPSVSize * 0.2f);
        drawFrame(false);
        sb.ReleaseAt({ svPos.x + st.CPSVSize * 0.8f, svPos.y + st.CPSVSize * 0.2f });
        SHADOW_TEST_CHECK_NEAR(r, sb.Ctx->Windows[popId].Pos.x, popStart.x, 0.5f);
        SHADOW_TEST_CHECK_NEAR(r, sb.Ctx->Windows[popId].Pos.y, popStart.y, 0.5f);

        // 实时输入 Hex 修改颜色（< 6 位不修改，8 位修改 RGBA）
        const float hexBoxH = std::max(st.ColorPickerHexBoxMinHeight, sb.Ctx->ItemHeight + st.ColorPickerHexBoxExtraHeight);
        const Shadow::Vec2 hexC = {
            svPos.x + (sb.Ctx->Windows[popId].Size.x - pad * 2.f) * 0.5f,
            svPos.y + st.CPSVSize + st.CPSpacing + hexBoxH * 0.5f
        };
        sb.ClickAt(hexC); drawFrame(false); sb.ReleaseAt(hexC);
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftCtrl, true);
        Shadow::AddKeyEvent(Shadow::ShadowKey_A, true); drawFrame(false); Shadow::AddKeyEvent(Shadow::ShadowKey_A, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftCtrl, false);
        Shadow::AddInputCharactersUTF8("1234"); drawFrame(false);
        const float rBeforeFull = col.r;
        Shadow::AddInputCharactersUTF8("5680"); drawFrame(false);
        SHADOW_TEST_CHECK(r, col.r != rBeforeFull);
        SHADOW_TEST_CHECK_NEAR(r, col.r, 0x12 / 255.f, 1e-2f);
        SHADOW_TEST_CHECK_NEAR(r, col.g, 0x34 / 255.f, 1e-2f);
        SHADOW_TEST_CHECK_NEAR(r, col.b, 0x56 / 255.f, 1e-2f);
        SHADOW_TEST_CHECK_NEAR(r, col.a, 0x80 / 255.f, 1e-2f);

        // 再次点击 swatch 关闭弹窗；离屏仍保持弹窗活跃；a == nullptr 不崩溃
        sb.ClickAt(colC); drawFrame(false); sb.ReleaseAt(colC);
        SHADOW_TEST_CHECK(r, !Shadow::IsPopupOpen(popId));

        sb.ClickAt(rgbC); drawFrame(false); sb.ReleaseAt(rgbC);
        Shadow::PushID("RGB"); const size_t rgbPopId = Shadow::GetID("##ColorPickerPopup"); Shadow::PopID();
        SHADOW_TEST_CHECK(r, Shadow::IsPopupOpen(rgbPopId));
        drawFrame(true);
        SHADOW_TEST_CHECK(r, Shadow::IsPopupOpen(rgbPopId));
        Shadow::CloseCurrentPopup();
        st.PopupRounding = origRounding;
    }

    inline void Test_HotKeyExtraCoverage(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        SHADOW_TEST_CHECK(r, Shadow::GetKeyName(Shadow::ShadowKey_None) == "None");
        SHADOW_TEST_CHECK(r, Shadow::GetKeyName(Shadow::ShadowKey_MouseLeft) == "Mouse 1");
        SHADOW_TEST_CHECK(r, Shadow::GetKeyName(Shadow::ShadowKey_MouseX2) == "Mouse 5");
        SHADOW_TEST_CHECK(r, Shadow::GetKeyName(Shadow::ShadowKey_LeftCtrl) == "LCtrl");
        SHADOW_TEST_CHECK(r, Shadow::GetKeyName(Shadow::ShadowKey_LeftArrow) == "Left");
        SHADOW_TEST_CHECK(r, Shadow::GetKeyName(Shadow::ShadowKey_0) == "0");
        SHADOW_TEST_CHECK(r, Shadow::GetKeyName(Shadow::ShadowKey_A) == "A");
        SHADOW_TEST_CHECK(r, Shadow::GetKeyName(Shadow::ShadowKey_Z) == "Z");
        SHADOW_TEST_CHECK(r, Shadow::GetKeyName(Shadow::ShadowKey_F1) == "F1");
        SHADOW_TEST_CHECK(r, Shadow::GetKeyName(Shadow::ShadowKey_F12) == "F12");
        SHADOW_TEST_CHECK(r, Shadow::GetKeyName(Shadow::ShadowKey_F24) == "F24");
        SHADOW_TEST_CHECK(r, Shadow::GetKeyName(static_cast<Shadow::ShadowKey>(0x999)).starts_with("Unk "));

        // RegisterHotkey 去重更新
        int hk = Shadow::ShadowKey_K;
        Shadow::HotkeyMode m1 = Shadow::HotkeyMode::HoldOn;
        Shadow::HotkeyMode m2 = Shadow::HotkeyMode::ToggleOn;
        bool a1 = false, a2 = false;
        const size_t beforeReg = sb.Ctx->RegisteredHotkeyInfos.size();
        Shadow::RegisterHotkey(&hk, &m1, &a1);
        Shadow::RegisterHotkey(&hk, &m2, &a2);
        SHADOW_TEST_CHECK(r, sb.Ctx->RegisteredHotkeyInfos.size() == beforeReg + 1);
        SHADOW_TEST_CHECK(r, Shadow::IsHotkeyRegistered(Shadow::ShadowKey_K));

        // isRepeat == true 不得翻转 Toggle 状态
        Shadow::AddKeyEvent(Shadow::ShadowKey_K, true, false);
        Shadow::UpdateAllHotkeyStates();
        SHADOW_TEST_CHECK(r, a2 == true);
        Shadow::AddKeyEvent(Shadow::ShadowKey_K, true, true);
        Shadow::UpdateAllHotkeyStates();
        SHADOW_TEST_CHECK(r, a2 == true && sb.Ctx->KeyPressed[Shadow::ShadowKey_K]);
        Shadow::AddKeyEvent(Shadow::ShadowKey_K, false);

        // 非法按键范围安全
        int badKey = -5;
        bool badActive = true;
        Shadow::HotkeyMode badMode = Shadow::HotkeyMode::HoldOn;
        Shadow::RegisterHotkey(&badKey, &badMode, &badActive);
        Shadow::UpdateAllHotkeyStates();
        SHADOW_TEST_CHECK(r, !badActive);

        // NoStateDisplay 不绘制指示点 + 禁用屏蔽绑定与右键弹窗 + 右键再次点击关闭模式弹窗
        const auto& st = Shadow::GetStyle();
        int disKey = Shadow::ShadowKey_H;
        bool disActive = false;
        Shadow::HotkeyMode disMode = Shadow::HotkeyMode::HoldOn;
        int noDotKey = Shadow::ShadowKey_J;
        bool noDotActive = false;
        Shadow::HotkeyMode noDotMode = Shadow::HotkeyMode::AlwaysOn;
        Shadow::Vec2 disC{}, noDotC{};
        bool foundUnexpectedDot = false;

        auto drawFrame = [&]() {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Once);
            const float winH = CalcMinWindowHeight(sb.Ctx, 2.f * (sb.Ctx->ItemHeight + st.ItemSpacing.y));
            Shadow::SetNextWindowSize({ std::max(400.f, st.WindowMinSize.x), winH }, Shadow::ShadowCond_Once);
            Shadow::Begin("HKExtWin");
            Shadow::BeginDisabled(true);
            Shadow::HotKey("DisHK", &disKey, &disActive, &disMode);
            {
                const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax();
                const std::string disLabel = (sb.Ctx->AssigningHotkey == &disKey) ? "[Press Key]" : std::format("[{}]", Shadow::GetKeyName(disKey));
                const float disItemH = mx.y - mn.y;
                const float disDotSize = std::max(st.HotkeyDotSizeMin, disItemH * st.HotkeyDotSizeRatio);
                const float disBtnW = Shadow::MeasureTextSize(disLabel).x + st.FramePadding.x * 2.f;
                const float disBtnRight = mx.x - disDotSize - st.ItemSpacing.x;
                disC = { disBtnRight - disBtnW * 0.5f, (mn.y + mx.y) * 0.5f };
            }
            Shadow::EndDisabled();

            const size_t beforeNoDot = sb.Ctx->CurrentWindow->DrawList.CmdBuffer.size();
            Shadow::HotKey("NoDot", &noDotKey, &noDotActive, &noDotMode, Shadow::ShadowHotkeyFlags_NoStateDisplay);
            const auto nmn = Shadow::GetItemRectMin(), nmx = Shadow::GetItemRectMax();
            const float itemH = nmx.y - nmn.y;
            const float dotSize = std::max(st.HotkeyDotSizeMin, itemH * st.HotkeyDotSizeRatio);
            const std::string noDotLabel = (sb.Ctx->AssigningHotkey == &noDotKey) ? "[Press Key]" : std::format("[{}]", Shadow::GetKeyName(noDotKey));
            const float noDotBtnW = Shadow::MeasureTextSize(noDotLabel).x + st.FramePadding.x * 2.f;
            noDotC = { nmx.x - noDotBtnW * 0.5f, (nmn.y + nmx.y) * 0.5f };
            foundUnexpectedDot = false;
            for (size_t i = beforeNoDot; i < sb.Ctx->CurrentWindow->DrawList.CmdBuffer.size(); ++i) {
                const auto& cmd = sb.Ctx->CurrentWindow->DrawList.CmdBuffer[i];
                if (cmd.type == Shadow::ShadowDrawCmdType::RectFilled &&
                    std::abs(cmd.size.x - dotSize) < 0.05f &&
                    std::abs(cmd.size.y - dotSize) < 0.05f) {
                    foundUnexpectedDot = true;
                }
            }
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawFrame();
        SHADOW_TEST_CHECK(r, !foundUnexpectedDot);

        sb.ClickAt(disC); drawFrame(); sb.ReleaseAt(disC);
        SHADOW_TEST_CHECK(r, sb.Ctx->AssigningHotkey == nullptr);
        sb.ClickAt(disC, Shadow::ShadowMouseButton_Right); drawFrame(); sb.ReleaseAt(disC, Shadow::ShadowMouseButton_Right);
        Shadow::PushID("DisHK"); const size_t disPop = Shadow::GetID("##HotkeyModePopup"); Shadow::PopID();
        SHADOW_TEST_CHECK(r, !Shadow::IsPopupOpen(disPop));

        sb.ClickAt(noDotC, Shadow::ShadowMouseButton_Right); drawFrame(); sb.ReleaseAt(noDotC, Shadow::ShadowMouseButton_Right);
        Shadow::PushID("NoDot"); const size_t noDotPop = Shadow::GetID("##HotkeyModePopup"); Shadow::PopID();
        SHADOW_TEST_CHECK(r, Shadow::IsPopupOpen(noDotPop));
        sb.ClickAt(noDotC, Shadow::ShadowMouseButton_Right); drawFrame(); sb.ReleaseAt(noDotC, Shadow::ShadowMouseButton_Right);
        SHADOW_TEST_CHECK(r, !Shadow::IsPopupOpen(noDotPop));
    }

    inline void Test_HoveredFlagsAll(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        Shadow::Vec2 disC{}, popC{}, onTextC{};
        bool disDef = true, disAllow = false;
        bool popDef = true, popAllow = false;
        bool activeDef = true, activeAllow = false;
        bool inactiveTabHov = true, activeTabHov = false;

        auto drawFrame = [&](bool openPop, bool dragActive) {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Once);
            const auto& winSt = Shadow::GetStyle();
            const float tabBarH = sb.Ctx->ItemHeight + winSt.ItemSpacing.y + winSt.TabBarSeparatorHeight + winSt.WindowPadding.y;
            const float winH = CalcMinWindowHeight(sb.Ctx, tabBarH + 3.f * (sb.Ctx->ItemHeight + winSt.ItemSpacing.y));
            Shadow::SetNextWindowSize({ std::max(420.f, winSt.WindowMinSize.x), winH }, Shadow::ShadowCond_Once);
            Shadow::Begin("HovAllWin");

            Shadow::BeginDisabled(true);
            Shadow::Button("DisB");
            disDef = Shadow::IsItemHovered(Shadow::ShadowHoveredFlags_DelayNone);
            disAllow = Shadow::IsItemHovered(Shadow::ShadowHoveredFlags_DelayNone | Shadow::ShadowHoveredFlags_AllowWhenDisabled);
            { const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax(); disC = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f }; }
            Shadow::EndDisabled();

            Shadow::Button("PopB");
            popDef = Shadow::IsItemHovered(Shadow::ShadowHoveredFlags_DelayNone);
            popAllow = Shadow::IsItemHovered(Shadow::ShadowHoveredFlags_DelayNone | Shadow::ShadowHoveredFlags_AllowWhenBlockedByPopup);
            activeDef = Shadow::IsItemHovered(Shadow::ShadowHoveredFlags_DelayNone | Shadow::ShadowHoveredFlags_AllowWhenBlockedByPopup);
            activeAllow = Shadow::IsItemHovered(Shadow::ShadowHoveredFlags_DelayNone | Shadow::ShadowHoveredFlags_AllowWhenBlockedByActiveItem);
            { const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax(); popC = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f }; }

            if (openPop) {
                Shadow::OpenPopup("CoverPop");
                Shadow::SetNextWindowPos({ popC.x - 10.f, popC.y - 10.f });
            }
            if (Shadow::BeginPopup("CoverPop")) {
                Shadow::Dummy({ 80.f, 40.f });
            }
            Shadow::EndPopup();

            if (dragActive) {
                sb.Ctx->DraggingSliderId = 0x9999;
            }
            else {
                sb.Ctx->DraggingSliderId = 0;
            }

            if (Shadow::BeginTabBar("HovTB")) {
                if (Shadow::BeginTabItem("On")) {
                    Shadow::Text("on");
                    activeTabHov = Shadow::IsItemHovered(Shadow::ShadowHoveredFlags_DelayNone);
                    const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax();
                    onTextC = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f };
                }
                Shadow::EndTabItem();
                if (Shadow::BeginTabItem("Off")) { Shadow::Text("off"); }
                inactiveTabHov = Shadow::IsItemHovered(Shadow::ShadowHoveredFlags_DelayNone);
                Shadow::EndTabItem();
            }
            Shadow::EndTabBar();

            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawFrame(false, false);
        Shadow::AddMousePosEvent(disC.x, disC.y); drawFrame(false, false);
        SHADOW_TEST_CHECK(r, !disDef && disAllow);
        Shadow::AddMousePosEvent(onTextC.x, onTextC.y); drawFrame(false, false);
        SHADOW_TEST_CHECK(r, activeTabHov && !inactiveTabHov);

        Shadow::AddMousePosEvent(popC.x, popC.y); drawFrame(true, false);
        drawFrame(false, false);
        SHADOW_TEST_CHECK(r, !popDef && popAllow);

        Shadow::CloseCurrentPopup();
        sb.Ctx->MouseDown = true;
        sb.Ctx->DraggingSliderId = 0x9999;
        drawFrame(false, true);
        SHADOW_TEST_CHECK(r, !activeDef && activeAllow);
        sb.Ctx->MouseDown = false;
        sb.Ctx->DraggingSliderId = 0;
    }

    inline void Test_WindowReopenStaleDragAndResizeShrink(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        const auto& st = Shadow::GetStyle();
        const float minW = std::max(260.f, st.WindowMinSize.x);
        const float minH = std::max(180.f, st.WindowMinSize.y);
        Shadow::Vec2 insideSetPos{};

        // SetWindowPos 在 Begin 外部与内部的行为
        Shadow::NewFrame();
        Shadow::SetWindowPos({ 75.f, 85.f });
        Shadow::SetNextWindowSizeConstraints({ minW, minH }, { minW - 50.f, minH - 50.f }); // 反向约束 max < min
        Shadow::Begin("PosApiWin");
        Shadow::SetWindowPos({ 110.f, 120.f });
        insideSetPos = Shadow::GetWindowPos();
        Shadow::End();
        Shadow::Render();
        const size_t posWinId = Shadow::GetID("PosApiWin");
        SHADOW_TEST_CHECK_NEAR(r, insideSetPos.x, 110.f, 1e-3f);
        SHADOW_TEST_CHECK_NEAR(r, sb.Ctx->Windows[posWinId].Pos.x, 110.f, 1e-3f);
        SHADOW_TEST_CHECK_NEAR(r, sb.Ctx->Windows[posWinId].Size.x, minW, 1e-3f);

        // 窗口消失超过 1 帧时，即使鼠标保持按下也应清理 IsDragging / IsResizing / IsDraggingScrollbar
        auto drawStale = [&](bool show) {
            Shadow::NewFrame();
            if (show) {
                Shadow::SetNextWindowPos({ 40.f, 40.f }, Shadow::ShadowCond_Once);
                Shadow::SetNextWindowSize({ minW, minH }, Shadow::ShadowCond_Once);
                Shadow::Begin("StaleWin");
                Shadow::Dummy({ 20.f, minH * 4.f });
                Shadow::End();
            }
            Shadow::Render();
            sb.AdvanceTime();
            };

        const size_t staleId = Shadow::GetID("StaleWin");
        drawStale(true);
        sb.ClickAt({ 100.f, 100.f });
        drawStale(true);
        sb.Ctx->Windows[staleId].IsResizing = true;
        sb.Ctx->Windows[staleId].IsDraggingScrollbar = true;
        drawStale(false);
        drawStale(false);
        SHADOW_TEST_CHECK(r, !sb.Ctx->Windows[staleId].IsDragging);
        SHADOW_TEST_CHECK(r, !sb.Ctx->Windows[staleId].IsResizing);
        SHADOW_TEST_CHECK(r, !sb.Ctx->Windows[staleId].IsDraggingScrollbar);
        sb.ReleaseAt({ 100.f, 100.f });

        // 滚动后将窗口拉高使内容不再溢出，ScrollY 与 CurrentScrollbarWidth 应自动归零
        drawStale(true);
        auto& swin = sb.Ctx->Windows[staleId];
        swin.ScrollY = 100.f;
        Shadow::NewFrame();
        Shadow::SetNextWindowPos({ 40.f, 40.f }, Shadow::ShadowCond_Always);
        Shadow::SetNextWindowSize({ minW, minH * 6.f }, Shadow::ShadowCond_Always);
        Shadow::Begin("StaleWin");
        Shadow::Dummy({ 20.f, minH * 4.f });
        Shadow::End();
        Shadow::Render();
        SHADOW_TEST_CHECK_NEAR(r, swin.ScrollY, 0.f, 1e-3f);
        SHADOW_TEST_CHECK_NEAR(r, swin.CurrentScrollbarWidth, 0.f, 1e-3f);
    }

    inline void Test_ResetDragStatesAll(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        auto& win = sb.Ctx->Windows[Shadow::GetID("DragResetWin")];
        win.Id = Shadow::GetID("DragResetWin");
        win.IsDragging = true;
        win.IsResizing = true;
        win.IsDraggingScrollbar = true;

        sb.Ctx->MouseDown = true;
        sb.Ctx->IsDragging = true;
        sb.Ctx->IsResizing = true;
        sb.Ctx->IsDraggingScrollbar = true;
        sb.Ctx->DraggingSliderId = 1;
        sb.Ctx->DraggingTabId = 2;
        sb.Ctx->DraggingTabBarId = 3;
        sb.Ctx->DraggingTabDisplayInfo.id = 2;
        sb.Ctx->DraggingTabBarScrollId = 4;
        sb.Ctx->DraggingListBoxScrollId = 5;
        sb.Ctx->ActiveDragWindowId = 6;
        sb.Ctx->IsDraggingSV = true;
        sb.Ctx->IsDraggingHue = true;
        sb.Ctx->IsDraggingAlpha = true;

        Shadow::AddMouseButtonEvent(Shadow::ShadowMouseButton_Left, false);

        SHADOW_TEST_CHECK(r, !sb.Ctx->IsDragging && !sb.Ctx->IsResizing && !sb.Ctx->IsDraggingScrollbar);
        SHADOW_TEST_CHECK(r, sb.Ctx->DraggingSliderId == 0 && sb.Ctx->DraggingTabId == 0 && sb.Ctx->DraggingTabBarId == 0);
        SHADOW_TEST_CHECK(r, sb.Ctx->DraggingTabDisplayInfo.id == 0 && sb.Ctx->DraggingTabBarScrollId == 0 && sb.Ctx->DraggingListBoxScrollId == 0);
        SHADOW_TEST_CHECK(r, sb.Ctx->ActiveDragWindowId == 0);
        SHADOW_TEST_CHECK(r, !sb.Ctx->IsDraggingSV && !sb.Ctx->IsDraggingHue && !sb.Ctx->IsDraggingAlpha);
        SHADOW_TEST_CHECK(r, !win.IsDragging && !win.IsResizing && !win.IsDraggingScrollbar);
    }

    inline void Test_MenuBarEdgeCases(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        Shadow::Vec2 fileC{}, disC{}, quickC{};
        size_t fileId = 0;
        bool quickClicked = false;

        auto drawFrame = [&](bool showWin, bool overlapPopup) {
            Shadow::NewFrame();
            if (showWin) {
                Shadow::SetNextWindowPos({ 30.f, 30.f }, Shadow::ShadowCond_Once);
                Shadow::SetNextWindowSize({ 420.f, 240.f }, Shadow::ShadowCond_Once);
                Shadow::Begin("MBEdgeWin", Shadow::ShadowWindowFlags_MenuBar);
                if (Shadow::BeginMenuBar()) {
                    if (Shadow::BeginMenu("File")) {
                        Shadow::MenuItem("Item");
                    }
                    Shadow::EndMenu();
                    fileId = Shadow::GetItemID();
                    { const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax(); fileC = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f }; }

                    if (Shadow::BeginMenu("Dis", false)) {
                        Shadow::MenuItem("Nope");
                    }
                    Shadow::EndMenu();
                    { const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax(); disC = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f }; }

                    quickClicked = Shadow::MenuItem("Quick");
                    { const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax(); quickC = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f }; }
                }
                Shadow::EndMenuBar();

                if (overlapPopup) {
                    Shadow::OpenPopup("OverlapMB");
                    Shadow::SetNextWindowPos({ quickC.x - 24.f, quickC.y - 12.f });
                }
                if (Shadow::BeginPopup("OverlapMB")) {
                    Shadow::Dummy({ 80.f, 40.f });
                }
                Shadow::EndPopup();
                Shadow::End();
            }
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawFrame(true, false);
        // 打开 File 后点击菜单栏内禁用项 -> EndMenuBar 处理 MenuBarClickPending 并收起
        sb.ClickAt(fileC); drawFrame(true, false); sb.ReleaseAt(fileC);
        SHADOW_TEST_CHECK(r, Shadow::IsPopupOpen(fileId) && sb.Ctx->MenuBarClickedThisFrame);
        sb.ClickAt(disC); drawFrame(true, false); sb.ReleaseAt(disC);
        SHADOW_TEST_CHECK(r, !Shadow::IsPopupOpen(fileId) && !sb.Ctx->MenuBarClickedThisFrame);

        // 打开 File 后点击菜单栏直属 MenuItem
        sb.ClickAt(fileC); drawFrame(true, false); sb.ReleaseAt(fileC);
        sb.ClickAt(quickC); drawFrame(true, false); sb.ReleaseAt(quickC);
        SHADOW_TEST_CHECK(r, quickClicked && !Shadow::IsPopupOpen(fileId) && !sb.Ctx->MenuBarClickedThisFrame);

        // 弹窗遮挡 MenuBar 的 Quick 项时，点击 Quick 不得穿透触发且弹窗保持打开
        sb.ClickAt(fileC); drawFrame(true, true); sb.ReleaseAt(fileC);
        const auto& ovWin = sb.Ctx->Windows[Shadow::GetID("OverlapMB")];
        const bool coversQuick = (quickC.x >= ovWin.Pos.x && quickC.x <= ovWin.Pos.x + ovWin.Size.x &&
            quickC.y >= ovWin.Pos.y && quickC.y <= ovWin.Pos.y + ovWin.Size.y);
        SHADOW_TEST_CHECK(r, coversQuick);
        sb.ClickAt(quickC); drawFrame(true, false); sb.ReleaseAt(quickC);
        SHADOW_TEST_CHECK(r, Shadow::IsPopupOpen("OverlapMB"));
        SHADOW_TEST_CHECK_MSG(r, !quickClicked, "MenuItem Quick fired through covering popup");

        // 宿主窗口消失 > 1 帧时自动复位菜单栏状态
        sb.Ctx->ActivePopups.clear();
        Shadow::ResetMenuBarState();
        sb.ClickAt(fileC); drawFrame(true, false); sb.ReleaseAt(fileC);
        SHADOW_TEST_CHECK(r, sb.Ctx->MenuBarClickedThisFrame);
        drawFrame(false, false);
        drawFrame(false, false);
        SHADOW_TEST_CHECK(r, !sb.Ctx->MenuBarClickedThisFrame && sb.Ctx->ActiveMenuBarWindowId == 0);
    }

    inline void Test_PopupOcclusionAndTopmostDrag(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        Shadow::Vec2 outerBtnC{}, outerEmptyC{}, childC{};
        bool outerBtnClicked = false;
        bool outerBtnHovered = false;
        bool selTrue = true;

        auto drawFrame = [&](bool openBoth) {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSize({ 500.f, 360.f }, Shadow::ShadowCond_Once);
            Shadow::Begin("PopOccHost");
            if (openBoth) {
                Shadow::OpenPopup("OuterOcc");
                Shadow::SetNextWindowPos({ 50.f, 50.f });
            }
            if (Shadow::BeginPopup("OuterOcc")) {
                outerBtnClicked = Shadow::Button("CoveredBtn", { 120.f, 40.f });
                outerBtnHovered = Shadow::IsItemHovered(Shadow::ShadowHoveredFlags_DelayNone);
                { const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax(); outerBtnC = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f }; }
                Shadow::Dummy({ 260.f, 120.f });
                if (openBoth) {
                    Shadow::OpenPopup("ChildOcc");
                    Shadow::SetNextWindowPos({ outerBtnC.x - 10.f, outerBtnC.y - 10.f });
                }
                if (Shadow::BeginPopup("ChildOcc")) {
                    Shadow::Dummy({ 90.f, 50.f });
                }
                Shadow::EndPopup();
            }
            Shadow::EndPopup();
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawFrame(true);
        const auto& outerWin = sb.Ctx->Windows[Shadow::GetID("OuterOcc")];
        const auto& childWin = sb.Ctx->Windows[Shadow::GetID("ChildOcc")];
        childC = { childWin.Pos.x + childWin.Size.x * 0.5f, childWin.Pos.y + childWin.Size.y * 0.5f };

        // 点击被 ChildOcc 覆盖的 OuterOcc 按钮：不得触发 hover / click
        sb.ClickAt(outerBtnC); drawFrame(false); sb.ReleaseAt(outerBtnC);
        SHADOW_TEST_CHECK(r, !outerBtnClicked && !outerBtnHovered);

        // ChildOcc 为顶层时拖拽 ChildOcc 只移动 ChildOcc，不影响 OuterOcc
        const Shadow::Vec2 outerBefore = outerWin.Pos;
        const Shadow::Vec2 childBefore = childWin.Pos;
        sb.ClickAt(childC); drawFrame(false);
        Shadow::AddMousePosEvent(childC.x + 30.f, childC.y + 20.f); drawFrame(false);
        sb.ReleaseAt({ childC.x + 30.f, childC.y + 20.f });
        SHADOW_TEST_CHECK_NEAR(r, childWin.Pos.x, childBefore.x + 30.f, 0.5f);
        SHADOW_TEST_CHECK_NEAR(r, outerWin.Pos.x, outerBefore.x, 0.5f);

        // 点击 OuterOcc 露出但位于 ChildOcc 之外的空白区：应关闭 ChildOcc 且保留 OuterOcc
        drawFrame(true);
        outerEmptyC = { outerWin.Pos.x + outerWin.Size.x - 10.f, outerWin.Pos.y + outerWin.Size.y - 10.f };
        const bool outsideChild = (outerEmptyC.x < childWin.Pos.x || outerEmptyC.x > childWin.Pos.x + childWin.Size.x ||
            outerEmptyC.y < childWin.Pos.y || outerEmptyC.y > childWin.Pos.y + childWin.Size.y);
        SHADOW_TEST_CHECK(r, outsideChild);
        sb.ClickAt(outerEmptyC); drawFrame(false); sb.ReleaseAt(outerEmptyC);
        SHADOW_TEST_CHECK(r, Shadow::IsPopupOpen("OuterOcc") && !Shadow::IsPopupOpen("ChildOcc"));

        // Selectable 背景宽度右对齐回填 + PixelClipping=true 时不截断文本
        Shadow::SetBackendSupportsTextPixelClipping(true);
        Shadow::NewFrame();
        Shadow::Begin("PopRAHost");
        Shadow::OpenPopup("PopRA2");
        Shadow::SetNextWindowPos({ 40.f, 40.f });
        if (Shadow::BeginPopup("PopRA2")) {
            Shadow::Selectable("S", &selTrue);
            Shadow::Text("Much Wider Line Expanding Popup");
            const Shadow::Vec2 saved = Shadow::GetCursorScreenPos();
            Shadow::GetWindowDrawList()->AddText({ saved.x + 600.f, saved.y }, { 1.f, 1.f, 1.f, 1.f }, "KEEP_PIXEL_CLIPPED");
        }
        Shadow::EndPopup();
        Shadow::End();
        Shadow::Render();
        const auto& raWin = sb.Ctx->Windows[Shadow::GetID("PopRA2")];
        const auto& st = Shadow::GetStyle();
        const float effRound = Shadow::CalcEffectiveRounding(st.PopupRounding, raWin.Size);
        const float padX = std::max(st.WindowPadding.x, Shadow::CalcRoundedCornerSafePadding(effRound));
        bool bgExpanded = false, keptPixelText = false;
        for (const auto& cmd : raWin.DrawList.CmdBuffer) {
            if (cmd.type == Shadow::ShadowDrawCmdType::RectFilled && std::abs(cmd.size.x - (raWin.Size.x - padX * 2.f)) < 0.5f) {
                bgExpanded = true;
            }
            if (cmd.type == Shadow::ShadowDrawCmdType::Text && cmd.text == "KEEP_PIXEL_CLIPPED") {
                keptPixelText = true;
            }
        }
        SHADOW_TEST_CHECK(r, bgExpanded && keptPixelText);
    }

    inline void Test_TabBarExtraEdgeCases(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        const auto& st = Shadow::GetStyle();
        const float padX = std::max(st.WindowPadding.x, Shadow::CalcRoundedCornerSafePadding(st.WindowRounding));
        const float minViewW = std::max(1.f, st.WindowMinSize.x - padX * 2.f);

        std::vector<std::string> labels;
        float sumW = 0.f;
        for (int i = 0; labels.size() < 8 || sumW <= minViewW + 80.f; ++i) {
            std::string lbl = std::format("ScTab_{}", i);
            sumW += Shadow::MeasureTextSize(lbl).x + st.TabExtraWidth + st.TabBarTabSpacing;
            labels.push_back(std::move(lbl));
        }
        const float winW = std::max(st.WindowMinSize.x, std::min(sumW * 0.55f, sumW - 60.f) + padX * 2.f);
        const float tabBarH = sb.Ctx->ItemHeight + st.ItemSpacing.y + st.ScrollbarSize + st.TabBarScrollbarReserve + st.TabBarSeparatorHeight + st.WindowPadding.y;
        const float winH = CalcMinWindowHeight(sb.Ctx, tabBarH * 2.f + sb.Ctx->ItemHeight);

        Shadow::Vec2 origin{};
        float viewW = 0.f;
        bool dupFirst = false, dupSecond = true;
        bool skippedTB = true, skippedTI = true;
        bool noScrollNeedsBar = true;

        auto drawFrame = [&]() {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSize({ winW, winH }, Shadow::ShadowCond_Once);
            Shadow::Begin("TBExtWin");

            if (Shadow::BeginTabBar("TBExt", Shadow::ShadowTabBarFlags_Reorderable | Shadow::ShadowTabBarFlags_FittingPolicyScroll)) {
                origin = sb.Ctx->TabBarOrigin;
                viewW = sb.Ctx->TabBarViewWidth;
                for (size_t i = 0; i < labels.size(); ++i) {
                    const bool pushedFont = (i == 1);
                    if (pushedFont) Shadow::PushFontNoSDF(sb.Ctx->DefaultFont, 1.25f);
                    const bool open = Shadow::BeginTabItem(labels[i]);
                    if (i == 0 && open) {
                        Shadow::Dummy({ 20.f, 10.f });
                    }
                    if (i == 2 && !open) {
                        skippedTB = Shadow::BeginTabBar("SkippedInnerTB");
                        skippedTI = Shadow::BeginTabItem("SkippedItem");
                        Shadow::EndTabItem();
                        Shadow::EndTabBar();
                    }
                    Shadow::EndTabItem();
                    if (pushedFont) Shadow::PopFont();
                }
            }
            Shadow::EndTabBar();

            if (Shadow::BeginTabBar("TBDupNoBar", Shadow::ShadowTabBarFlags_NoScrollbar | Shadow::ShadowTabBarFlags_FittingPolicyScroll)) {
                noScrollNeedsBar = sb.Ctx->TabBarNeedsScrollbar;
                dupFirst = Shadow::BeginTabItem("Dup");
                Shadow::EndTabItem();
                dupSecond = Shadow::BeginTabItem("Dup");
                Shadow::EndTabItem();
            }
            Shadow::EndTabBar();

            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        const size_t tbId = Shadow::GetID("TBExt");
        drawFrame();
        drawFrame();
        SHADOW_TEST_CHECK(r, dupFirst && !dupSecond);
        SHADOW_TEST_CHECK(r, !skippedTB && !skippedTI && !noScrollNeedsBar);
        SHADOW_TEST_CHECK(r, sb.Ctx->TabBarStack == 0 && sb.Ctx->TabItemStack == 0 && sb.Ctx->TabBarStateStack.empty());

        // 水平滚动条轨道右/左翻页（相对滑块位置自适应取点）
        const float contentW = sb.Ctx->TabBarContentWidth[tbId];
        const float maxScrollX = std::max(0.f, contentW - viewW);
        const float thumbW = (contentW > 0.f) ? std::min(viewW, std::max(st.ScrollbarThumbMinSize, (viewW / contentW) * viewW)) : viewW;
        const float trackY = origin.y + sb.Ctx->ItemHeight + 2.f + st.ScrollbarSize * 0.5f;
        const float thumbX0 = origin.x + (maxScrollX > 0.f ? (sb.Ctx->TabBarScrollX[tbId] / maxScrollX) * (viewW - thumbW) : 0.f);
        sb.ClickAt({ (thumbX0 + thumbW + origin.x + viewW) * 0.5f, trackY }); drawFrame(); sb.ReleaseAt({ (thumbX0 + thumbW + origin.x + viewW) * 0.5f, trackY });
        const float afterRight = sb.Ctx->TabBarScrollX[tbId];
        SHADOW_TEST_CHECK(r, afterRight > 0.f);
        const float thumbX1 = origin.x + (maxScrollX > 0.f ? (afterRight / maxScrollX) * (viewW - thumbW) : 0.f);
        SHADOW_TEST_CHECK(r, thumbX1 > origin.x + 0.5f);
        sb.ClickAt({ (origin.x + thumbX1) * 0.5f, trackY }); drawFrame(); sb.ReleaseAt({ (origin.x + thumbX1) * 0.5f, trackY });
        SHADOW_TEST_CHECK(r, sb.Ctx->TabBarScrollX[tbId] < afterRight);

        // NoSDF 字体缩放标签拖拽后应记录参数并保持 FontStack 平衡
        const size_t id0 = Shadow::GetID(labels[0]);
        const size_t id1 = Shadow::GetID(labels[1]);
        const float w0 = sb.Ctx->TabWidthCache[id0];
        const float w1 = sb.Ctx->TabWidthCache[id1];
        sb.Ctx->TabBarScrollX[tbId] = 0.f;
        drawFrame();
        const float yTab = origin.y + sb.Ctx->ItemHeight * 0.5f;
        sb.ClickAt({ origin.x + w0 + st.TabBarTabSpacing + w1 * 0.5f, yTab });
        drawFrame();
        SHADOW_TEST_CHECK(r, sb.Ctx->DraggingTabDisplayInfo.id == id1);
        SHADOW_TEST_CHECK(r, sb.Ctx->DraggingTabDisplayInfo.noSDF);
        SHADOW_TEST_CHECK_NEAR(r, sb.Ctx->DraggingTabDisplayInfo.fontScale, 1.25f, 1e-3f);
        SHADOW_TEST_CHECK(r, sb.Ctx->FontStack.empty());
        sb.ReleaseAt({ origin.x + w0 + st.TabBarTabSpacing + w1 * 0.5f, yTab });

        // 滚动状态下拖拽重排 (scrollX > 0)
        const size_t id2 = Shadow::GetID(labels[2]);
        const float scrollX = w0 * 0.5f;
        sb.Ctx->TabBarScrollX[tbId] = scrollX;
        drawFrame();
        const float x2 = origin.x + w0 + st.TabBarTabSpacing + w1 + st.TabBarTabSpacing - scrollX;
        const float w2 = sb.Ctx->TabWidthCache[id2];
        const float x1Center = origin.x + w0 + st.TabBarTabSpacing + w1 * 0.25f - scrollX;
        sb.ClickAt({ x2 + w2 * 0.5f, yTab });
        drawFrame();
        Shadow::AddMousePosEvent(x1Center, yTab);
        drawFrame();
        sb.ReleaseAt({ x1Center, yTab });
        const auto& order = sb.Ctx->TabOrderMap[tbId];
        auto pos1 = static_cast<size_t>(std::find(order.begin(), order.end(), id1) - order.begin());
        auto pos2 = static_cast<size_t>(std::find(order.begin(), order.end(), id2) - order.begin());
        SHADOW_TEST_CHECK(r, pos2 < pos1);
    }

    inline void Test_ListBoxExtraEdgeCases(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        const auto& st = Shadow::GetStyle();
        int outerItems = 20;
        Shadow::Vec2 autoSize{};
        Shadow::Vec2 lbPos{}, lbSize{};
        Shadow::Vec2 innerC{};
        bool inactiveLB = true;
        bool clipMidEntered = false, clipPastEntered = false;
        int midClipStart = -1, midClipEnd = -1, emptyClipCalls = 0, endClipCalls = 0;

        const float titleBarH = std::max(st.TitleBarMinHeight, sb.Ctx->ItemHeight + st.TitleBarPaddingY);
        const float winPadY = std::max(st.WindowPadding.y, Shadow::CalcRoundedCornerSafePadding(st.WindowRounding));
        const float autoLbH = sb.Ctx->ItemHeight * st.ListBoxDefaultHeightItems + st.ItemSpacing.y;
        const float outerLbH = 120.f + st.ItemSpacing.y;
        const float tabBarH = (sb.Ctx->ItemHeight + st.ItemSpacing.y + st.TabBarSeparatorHeight + st.WindowPadding.y)
            + (sb.Ctx->ItemHeight + st.ItemSpacing.y);
        const float clipBoxesH = (80.f + st.ItemSpacing.y) * 2.f;
        const float winH = std::max(st.WindowMinSize.y, titleBarH + winPadY * 2.f + autoLbH + outerLbH + tabBarH + clipBoxesH + 32.f);

        auto drawFrame = [&]() {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSize({ std::max(460.f, st.WindowMinSize.x), winH }, Shadow::ShadowCond_Once);
            Shadow::Begin("LBExtWin");

            // 空标签自动尺寸 ListBox
            if (Shadow::BeginListBox("", { 0.f, 0.f })) {
                Shadow::Dummy({ 20.f, 10.f });
            }
            Shadow::EndListBox();
            autoSize = Shadow::GetItemRectSize();

            // 嵌套 ListBox
            if (Shadow::BeginListBox("##OuterLB", { 240.f, 120.f })) {
                lbPos = { Shadow::GetWindowPos().x, Shadow::GetWindowPos().y };
                lbSize = Shadow::GetWindowSize();
                SHADOW_TEST_CHECK(r, lbSize.x > 0.f && lbSize.y > 0.f);
                if (Shadow::BeginListBox("##InnerLB", { 180.f, 60.f })) {
                    for (int i = 0; i < 15; ++i) Shadow::Dummy({ 60.f, 20.f });
                }
                Shadow::EndListBox();
                {
                    const auto imn = Shadow::GetItemRectMin(), imx = Shadow::GetItemRectMax();
                    innerC = { (imn.x + imx.x) * 0.5f, (imn.y + imx.y) * 0.5f };
                }
                for (int i = 0; i < outerItems; ++i) Shadow::Dummy({ 60.f, 20.f });
            }
            Shadow::EndListBox();

            // 非激活 Tab 中的 ListBox 不压栈且保持平衡
            if (Shadow::BeginTabBar("LBTab")) {
                if (Shadow::BeginTabItem("On")) { Shadow::Text("ok"); }
                Shadow::EndTabItem();
                if (Shadow::BeginTabItem("Off")) {}
                inactiveLB = Shadow::BeginListBox("HiddenLB", { 100.f, 60.f });
                Shadow::EndListBox();
                Shadow::EndTabItem();
            }
            Shadow::EndTabBar();

            // ListClipper: 0 项 / 中段滚动 / 滚到底部之外
            clipMidEntered = false;
            if (Shadow::BeginListBox("##ClipMid", { 180.f, 80.f })) {
                clipMidEntered = true;
                Shadow::ListClipper emptyClip;
                emptyClip.Begin(0, 20.f);
                emptyClipCalls = 0;
                while (emptyClip.Step()) ++emptyClipCalls;

                Shadow::ListClipper midClip;
                midClip.Begin(200, 20.f);
                while (midClip.Step()) {
                    midClipStart = midClip.DisplayStart;
                    midClipEnd = midClip.DisplayEnd;
                }
            }
            Shadow::EndListBox();

            clipPastEntered = false;
            if (Shadow::BeginListBox("##ClipPast", { 180.f, 80.f })) {
                clipPastEntered = true;
                Shadow::ListClipper pastClip;
                pastClip.Begin(5, 20.f);
                endClipCalls = 0;
                while (pastClip.Step()) ++endClipCalls;
                Shadow::Dummy({ 40.f, 600.f });
            }
            Shadow::EndListBox();

            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        const size_t outerId = Shadow::GetID("##OuterLB");
        const size_t innerId = Shadow::GetID("##InnerLB");
        const size_t clipMidId = Shadow::GetID("##ClipMid");
        const size_t clipPastId = Shadow::GetID("##ClipPast");
        drawFrame();
        SHADOW_TEST_CHECK_NEAR(r, autoSize.y, sb.Ctx->ItemHeight * st.ListBoxDefaultHeightItems, 0.5f);
        SHADOW_TEST_CHECK(r, !inactiveLB && sb.Ctx->ListBoxStack == 0 && sb.Ctx->ClipStack.empty() && sb.Ctx->StyleVarStack.empty());
        SHADOW_TEST_CHECK(r, clipMidEntered && emptyClipCalls == 0);

        // 中段滚动 Clipper 裁剪校验
        sb.Ctx->ListBoxScrollY[clipMidId] = 1000.f;
        sb.Ctx->ListBoxScrollY[clipPastId] = 500.f;
        drawFrame();
        SHADOW_TEST_CHECK(r, clipMidEntered && midClipStart > 0 && midClipEnd > midClipStart && midClipEnd < 200);
        SHADOW_TEST_CHECK(r, clipPastEntered && endClipCalls == 0);

        // 外层 ListBox 滚动条拖拽与内容收缩夹紧
        const float effRound = Shadow::CalcEffectiveRounding(st.ChildRounding, lbSize);
        const float insetY = Shadow::CalcRoundedCornerInsetAtOffset(effRound, st.ScrollbarMargin);
        const float trackX = lbPos.x + lbSize.x - st.ScrollbarSize - st.ScrollbarMargin;
        const float trackY = lbPos.y + insetY;
        const float trackH = std::max(0.f, lbSize.y - insetY * 2.f);
        sb.ClickAt({ trackX + st.ScrollbarSize * 0.5f, trackY + trackH - 2.f });
        drawFrame();
        sb.ReleaseAt({ trackX + st.ScrollbarSize * 0.5f, trackY + trackH - 2.f });
        SHADOW_TEST_CHECK(r, sb.Ctx->ListBoxScrollY[outerId] > 0.f);

        outerItems = 0; // 内容大幅收缩
        sb.Ctx->ListBoxScrollY[outerId] = 9999.f;
        drawFrame();
        const float expectedMax = std::max(0.f, sb.Ctx->ListBoxContentHeight[outerId] - lbSize.y);
        SHADOW_TEST_CHECK_NEAR(r, sb.Ctx->ListBoxScrollY[outerId], expectedMax, 0.5f);
        outerItems = 20;
        sb.Ctx->ListBoxScrollY[outerId] = 0.f;

        // 嵌套 ListBox 滚轮路由：悬停内层滚动时应滚动内层而不动外层
        drawFrame();
        Shadow::AddMousePosEvent(innerC.x, innerC.y);
        drawFrame();
        Shadow::AddMouseWheelEvent(-2.f);
        drawFrame();
        SHADOW_TEST_CHECK_MSG(r, sb.Ctx->ListBoxScrollY[innerId] > 0.f, "inner ListBox did not receive mouse wheel");
        SHADOW_TEST_CHECK_MSG(r, sb.Ctx->ListBoxScrollY[outerId] == 0.f, "outer ListBox stole wheel from inner ListBox");
    }

    inline void Test_TreeNodeInactiveTabAndNesting(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        const float unitIndent = Shadow::GetStyle().TreeNodeIndent;
        float lvl1 = 0.f, lvl2 = 0.f, lvl2No = 0.f, afterAll = -1.f;
        auto drawFrame = [&]() {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Once);
            const auto& winSt = Shadow::GetStyle();
            const float tabBarH = sb.Ctx->ItemHeight + winSt.ItemSpacing.y + winSt.TabBarSeparatorHeight + winSt.WindowPadding.y;
            const float winH = CalcMinWindowHeight(sb.Ctx, tabBarH + 3.f * (sb.Ctx->ItemHeight + winSt.ItemSpacing.y));
            Shadow::SetNextWindowSize({ std::max(360.f, winSt.WindowMinSize.x), winH }, Shadow::ShadowCond_Once);
            Shadow::Begin("TNNestWin");
            if (Shadow::BeginTabBar("TNTB")) {
                if (Shadow::BeginTabItem("Open")) {
                    Shadow::TreeNode("L1", Shadow::ShadowTreeNodeFlags_DefaultOpen);
                    lvl1 = sb.Ctx->IndentX;
                    Shadow::TreeNode("L2", Shadow::ShadowTreeNodeFlags_DefaultOpen);
                    lvl2 = sb.Ctx->IndentX;
                    Shadow::TreeNode("L2No", Shadow::ShadowTreeNodeFlags_DefaultOpen | Shadow::ShadowTreeNodeFlags_NoIndent);
                    lvl2No = sb.Ctx->IndentX;
                    Shadow::TreePop();
                    Shadow::TreePop();
                    Shadow::TreePop();
                    afterAll = sb.Ctx->IndentX;
                }
                Shadow::EndTabItem();

                if (Shadow::BeginTabItem("Closed")) {
                }
                // 非激活 tab 内的 TreeNode + TreePop 仍须严格平衡缩进与栈
                Shadow::TreeNode("HiddenT1");
                Shadow::TreeNode("HiddenT2", Shadow::ShadowTreeNodeFlags_NoIndent);
                Shadow::TreePop();
                Shadow::TreePop();
                Shadow::EndTabItem();
            }
            Shadow::EndTabBar();
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawFrame();
        SHADOW_TEST_CHECK_NEAR(r, lvl1, unitIndent, 1e-3f);
        SHADOW_TEST_CHECK_NEAR(r, lvl2, unitIndent * 2.f, 1e-3f);
        SHADOW_TEST_CHECK_NEAR(r, lvl2No, unitIndent * 2.f, 1e-3f);
        SHADOW_TEST_CHECK_NEAR(r, afterAll, 0.f, 1e-3f);
        SHADOW_TEST_CHECK_NEAR(r, sb.Ctx->IndentX, 0.f, 1e-3f);
        SHADOW_TEST_CHECK(r, sb.Ctx->TreeNodeStack == 0 && sb.Ctx->TreeNodeNoIndentStack.empty());
    }

    inline void Test_CheckAndDrawErrorsAllStacks(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        auto expectErr = [&](auto&& setFn, auto&& resetFn, std::string_view label) {
            sb.Ctx->BackgroundDrawList.Clear();
            sb.Ctx->TooltipDrawList.Clear();
            setFn();
            Shadow::ShadowDrawList* dl = Shadow::GetWindowDrawList();
            Shadow::CheckAndDrawErrors();
            resetFn();
            bool saw = false;
            if (dl) {
                for (const auto& cmd : dl->CmdBuffer) {
                    if (cmd.type == Shadow::ShadowDrawCmdType::Text && cmd.text.starts_with("ERROR:")) {
                        saw = true;
                        break;
                    }
                }
            }
            SHADOW_TEST_CHECK_MSG(r, saw, label);
            };

        expectErr([&] { sb.Ctx->BeginStack = 1; }, [&] { sb.Ctx->BeginStack = 0; }, "Begin+");
        expectErr([&] { sb.Ctx->BeginStack = -1; }, [&] { sb.Ctx->BeginStack = 0; }, "Begin-");
        expectErr([&] { sb.Ctx->PopupStack.PushSlot(); }, [&] { sb.Ctx->PopupStack.clear(); }, "Popup");
        expectErr([&] { sb.Ctx->TabBarStack = 1; }, [&] { sb.Ctx->TabBarStack = 0; }, "TabBar+");
        expectErr([&] { sb.Ctx->TabBarStack = -1; }, [&] { sb.Ctx->TabBarStack = 0; }, "TabBar-");
        expectErr([&] { sb.Ctx->TabItemStack = 1; }, [&] { sb.Ctx->TabItemStack = 0; }, "TabItem+");
        expectErr([&] { sb.Ctx->TabItemStack = -1; }, [&] { sb.Ctx->TabItemStack = 0; }, "TabItem-");
        expectErr([&] { sb.Ctx->TreeNodeStack = 1; }, [&] { sb.Ctx->TreeNodeStack = 0; }, "TreeNode+");
        expectErr([&] { sb.Ctx->TreeNodeStack = -1; }, [&] { sb.Ctx->TreeNodeStack = 0; }, "TreeNode-");
        expectErr([&] { sb.Ctx->ListBoxStack = 1; }, [&] { sb.Ctx->ListBoxStack = 0; }, "ListBox+");
        expectErr([&] { sb.Ctx->ListBoxStack = -1; }, [&] { sb.Ctx->ListBoxStack = 0; }, "ListBox-");
        expectErr([&] { sb.Ctx->MenuBarStack = 1; }, [&] { sb.Ctx->MenuBarStack = 0; }, "MenuBar+");
        expectErr([&] { sb.Ctx->MenuBarStack = -1; }, [&] { sb.Ctx->MenuBarStack = 0; }, "MenuBar-");
        expectErr([&] { sb.Ctx->MenuStack = 1; }, [&] { sb.Ctx->MenuStack = 0; }, "Menu+");
        expectErr([&] { sb.Ctx->MenuStack = -1; }, [&] { sb.Ctx->MenuStack = 0; }, "Menu-");
        expectErr([&] { sb.Ctx->FontStack.push_back({}); }, [&] { sb.Ctx->FontStack.clear(); }, "Font");
        expectErr([&] { sb.Ctx->TextureStack.push_back({}); }, [&] { sb.Ctx->TextureStack.clear(); }, "Texture");
        expectErr([&] { sb.Ctx->TextOutlineStack.push_back({}); }, [&] { sb.Ctx->TextOutlineStack.clear(); }, "TextOutline");
        expectErr([&] { sb.Ctx->TextPixelSnapStack.push_back(true); }, [&] { sb.Ctx->TextPixelSnapStack.clear(); }, "TextPixelSnap");
        expectErr([&] { sb.Ctx->ClipStack.push_back({ { 0,0 },{ 1,1 } }); }, [&] { sb.Ctx->ClipStack.clear(); }, "Clip");
        expectErr([&] { sb.Ctx->DisabledStack.push_back(true); }, [&] { sb.Ctx->DisabledStack.clear(); }, "Disabled");
        expectErr([&] { sb.Ctx->TextWrapPosStack.push_back(100.f); }, [&] { sb.Ctx->TextWrapPosStack.clear(); }, "TextWrapPos");
        expectErr([&] { sb.Ctx->StyleVarStack.emplace_back(Shadow::GuiStyleVar_Alpha, 1.f); }, [&] { sb.Ctx->StyleVarStack.clear(); }, "StyleVar");
        expectErr([&] { sb.Ctx->StyleColorStack.push_back({ Shadow::GuiCol_Text,{ 1,1,1,1 } }); }, [&] { sb.Ctx->StyleColorStack.clear(); }, "StyleColor");
        expectErr([&] { sb.Ctx->GammaStack.push_back(1.f); }, [&] { sb.Ctx->GammaStack.clear(); }, "Gamma");
        expectErr([&] { sb.Ctx->InTooltip = true; }, [&] { sb.Ctx->InTooltip = false; }, "Tooltip");
    }

    inline void Test_UTF8EdgeBoundariesAndToUTF8(TestRunner& r, Shadow::GuiContext*) {
        SHADOW_TEST_CHECK(r, Shadow::ToUTF8(L"").empty());
        SHADOW_TEST_CHECK(r, Shadow::ToWString("").empty());

        // 越界解码安全返回 0 且 nextPos 钳制在 size
        size_t nextPos = 0;
        SHADOW_TEST_CHECK(r, Shadow::DecodeUTF8Codepoint("abc", 10, nextPos) == 0 && nextPos == 3);

        // 截断多字节序列与 3/4 字节过长编码
        const std::string trunc2("\xC2", 1);
        const std::string trunc3("\xE2\x82", 2);
        const std::string trunc4("\xF0\x9F\x98", 3);
        const std::string over3("\xE0\x80\xAF", 3);
        const std::string over4("\xF0\x80\x80\xAF", 4);
        for (const auto& s : { trunc2, trunc3, trunc4, over3, over4 }) {
            size_t np = 0;
            const uint32_t cp = Shadow::DecodeUTF8Codepoint(s, 0, np);
            SHADOW_TEST_CHECK(r, cp == Shadow::UNICODE_REPLACEMENT_CHAR && np == 1);
        }

        // Unicode 合法/非法边界码点
        auto roundtripCP = [](uint32_t cp) -> uint32_t {
            std::string enc;
            Shadow::AppendCodepointUTF8(enc, cp);
            size_t np = 0;
            return Shadow::DecodeUTF8Codepoint(enc, 0, np);
            };
        SHADOW_TEST_CHECK(r, roundtripCP(0xD7FF) == 0xD7FF);
        SHADOW_TEST_CHECK(r, roundtripCP(0xE000) == 0xE000);
        SHADOW_TEST_CHECK(r, roundtripCP(0x10FFFF) == 0x10FFFF);

        std::string badLen;
        Shadow::AppendCodepointUTF8(badLen, 0x110000);
        SHADOW_TEST_CHECK(r, badLen.empty());

        const std::string maxCpUtf8 = "\xF4\x8F\xBF\xBF";
        size_t maxNp = 0;
        SHADOW_TEST_CHECK(r, Shadow::DecodeUTF8Codepoint(maxCpUtf8, 0, maxNp) == 0x10FFFF && maxNp == 4);
        const std::string endSurrUtf8 = "\xED\xBF\xBF";
        size_t surrNp = 0;
        SHADOW_TEST_CHECK(r, Shadow::DecodeUTF8Codepoint(endSurrUtf8, 0, surrNp) == Shadow::UNICODE_REPLACEMENT_CHAR);

        // UTF-16 代理对编码（Windows wchar_t == 2）
        if constexpr (sizeof(wchar_t) == 2) {
            const wchar_t pair[2] = { static_cast<wchar_t>(0xD83D), static_cast<wchar_t>(0xDE00) };
            const std::string u8 = Shadow::ToUTF8(std::wstring_view(pair, 2));
            size_t np = 0;
            SHADOW_TEST_CHECK(r, Shadow::DecodeUTF8Codepoint(u8, 0, np) == 0x1F600 && np == 4);
        }

        // 越界索引钳制与 4 字节码点内部对齐
        const std::string s = "😀Z"; // 4 + 1 bytes
        SHADOW_TEST_CHECK(r, Shadow::Utf8AlignPos("", 5) == 0);
        SHADOW_TEST_CHECK(r, Shadow::Utf8AlignPos(s, -3) == 0);
        SHADOW_TEST_CHECK(r, Shadow::Utf8AlignPos(s, 99) == 5);
        SHADOW_TEST_CHECK(r, Shadow::Utf8AlignPos(s, 1) == 0);
        SHADOW_TEST_CHECK(r, Shadow::Utf8AlignPos(s, 2) == 0);
        SHADOW_TEST_CHECK(r, Shadow::Utf8AlignPos(s, 3) == 0);
        SHADOW_TEST_CHECK(r, Shadow::Utf8PrevCharPos(s, -1) == 0);
        SHADOW_TEST_CHECK(r, Shadow::Utf8NextCharPos(s, 99) == 5);
        SHADOW_TEST_CHECK(r, Shadow::Utf8CountCodepointsUpTo(s, s.size(), 0) == 0);
        SHADOW_TEST_CHECK(r, Shadow::Utf8CountCodepointsUpTo(s, s.size(), 99) == 2);
        SHADOW_TEST_CHECK(r, Shadow::Utf8CountCodepointsUpTo(s, 2, 10) == 1);
    }

    inline void Test_UTF8WidthSearchMultiChunk(TestRunner& r, Shadow::GuiContext*) {
        // 非等宽测量函数：防止二分逻辑依赖恒定字节/像素比
        auto varMeasure = [](std::string_view sv) -> Shadow::Vec2 {
            float w = 0.f;
            size_t pos = 0;
            while (pos < sv.size()) {
                size_t np = pos;
                const uint32_t cp = Shadow::DecodeUTF8Codepoint(sv, pos, np);
                if (cp < 0x80) w += 6.f;
                else if (cp <= 0xFFFF) w += 14.f;
                else w += 18.f;
                pos = np;
            }
            return { w, 16.f };
            };

        // 构造超过多个 INPUT_TEXT_SEARCH_CHUNK_BYTES (64 -> 128 -> 256) 倍增步长的混合字符串
        std::string s;
        while (s.size() < Shadow::INPUT_TEXT_SEARCH_CHUNK_BYTES * 5 + 31) {
            s += "ab中😀def文";
        }
        const float totalW = varMeasure(s).x;

        // 边界条件
        SHADOW_TEST_CHECK(r, Shadow::FindUtf8PrefixEndByWidth(s, 0, 0.f, varMeasure) == 0);
        SHADOW_TEST_CHECK(r, Shadow::FindUtf8PrefixEndByWidth(s, s.size(), 100.f, varMeasure) == s.size());
        SHADOW_TEST_CHECK(r, Shadow::FindUtf8PrefixEndByWidth(s, 0, totalW + 50.f, varMeasure) == s.size());
        float outW = -1.f;
        SHADOW_TEST_CHECK(r, Shadow::FindUtf8SuffixStartByWidth(s, 0, 50.f, outW, varMeasure) == 0 && outW == 0.f);
        SHADOW_TEST_CHECK(r, Shadow::FindUtf8SuffixStartByWidth(s, s.size(), 0.f, outW, varMeasure) == s.size() && outW == 0.f);
        SHADOW_TEST_CHECK(r, Shadow::FindUtf8SuffixStartByWidth(s, s.size(), totalW + 50.f, outW, varMeasure) == 0 && std::abs(outW - totalW) < 0.01f);

        // 从 0 与非零起点按比例扫描前缀/后缀精确边界
        const size_t startB = static_cast<size_t>(Shadow::Utf8AlignPos(s, static_cast<int>(Shadow::INPUT_TEXT_SEARCH_CHUNK_BYTES + 1)));
        const float remW = varMeasure(std::string_view(s).substr(startB)).x;
        const std::array<float, 4> ratios = { 0.10f, 0.35f, 0.65f, 0.90f };
        for (float ratio : ratios) {
            const float targetP = remW * ratio;
            const size_t endB = Shadow::FindUtf8PrefixEndByWidth(s, startB, targetP, varMeasure);
            SHADOW_TEST_CHECK(r, Shadow::Utf8AlignPos(s, static_cast<int>(endB)) == static_cast<int>(endB));
            const float gotPW = varMeasure(std::string_view(s).substr(startB, endB - startB)).x;
            SHADOW_TEST_CHECK(r, gotPW >= targetP);
            if (endB > startB) {
                const size_t prevEnd = static_cast<size_t>(Shadow::Utf8PrevCharPos(s, static_cast<int>(endB)));
                const float prevPW = varMeasure(std::string_view(s).substr(startB, prevEnd - startB)).x;
                SHADOW_TEST_CHECK(r, prevPW < targetP);
            }

            const float targetS = totalW * ratio;
            float sufW = 0.f;
            const size_t sufStart = Shadow::FindUtf8SuffixStartByWidth(s, s.size(), targetS, sufW, varMeasure);
            SHADOW_TEST_CHECK(r, Shadow::Utf8AlignPos(s, static_cast<int>(sufStart)) == static_cast<int>(sufStart));
            const float checkSufW = varMeasure(std::string_view(s).substr(sufStart)).x;
            SHADOW_TEST_CHECK_NEAR(r, sufW, checkSufW, 0.01f);
            SHADOW_TEST_CHECK(r, sufW >= targetS);
            if (sufStart < s.size()) {
                const size_t nextStart = static_cast<size_t>(Shadow::Utf8NextCharPos(s, static_cast<int>(sufStart)));
                const float nextSufW = varMeasure(std::string_view(s).substr(nextStart)).x;
                SHADOW_TEST_CHECK(r, nextSufW < targetS);
            }
        }
    }

    struct ContextCallbackTracker {
        int TexBufCalls = 0;
        int TexFileCalls = 0;
        int FontFileCalls = 0;
        int FontBufCalls = 0;
        int32_t LastFontSize = 0;
        Shadow::ShadowFont LastMeasureFont{};
        float LastMeasureScale = 0.f;
        bool LastMeasureNoSDF = false;
        Shadow::ShadowTexture TexA{};
        Shadow::ShadowTexture TexB{};
        Shadow::ShadowFont FontA{};
        Shadow::ShadowFont FontB{};
    };

    inline ContextCallbackTracker& GetContextCallbackTracker() {
        static ContextCallbackTracker s_Tracker;
        return s_Tracker;
    }

    inline Shadow::ShadowTexture TrackLoadTexBuf(const unsigned char*, size_t) {
        auto& t = GetContextCallbackTracker();
        ++t.TexBufCalls;
        return t.TexA;
    }

    inline Shadow::ShadowTexture TrackLoadTexFile(const wchar_t*) {
        auto& t = GetContextCallbackTracker();
        ++t.TexFileCalls;
        return t.TexB;
    }

    inline Shadow::ShadowFont TrackLoadFontFile(const wchar_t*, int32_t sz) {
        auto& t = GetContextCallbackTracker();
        ++t.FontFileCalls;
        t.LastFontSize = sz;
        return t.FontA;
    }

    inline Shadow::ShadowFont TrackLoadFontBuf(const unsigned char*, size_t, int32_t sz) {
        auto& t = GetContextCallbackTracker();
        ++t.FontBufCalls;
        t.LastFontSize = sz;
        return t.FontB;
    }

    inline Shadow::Vec2 TrackMeasureText(Shadow::ShadowFont f, float sc, bool noSDF, std::string_view sv) {
        auto& t = GetContextCallbackTracker();
        t.LastMeasureFont = f;
        t.LastMeasureScale = sc;
        t.LastMeasureNoSDF = noSDF;
        return MockMeasureText(f, sc, noSDF, sv);
    }

    inline void Test_ContextBindingsAndCallbacks(TestRunner& r, Shadow::GuiContext*) {
        auto& t = GetContextCallbackTracker();
        t = {};
        t.TexA = Shadow::ShadowTexture(reinterpret_cast<void*>(static_cast<uintptr_t>(0xA1)));
        t.TexB = Shadow::ShadowTexture(reinterpret_cast<void*>(static_cast<uintptr_t>(0xB2)));
        t.FontA = Shadow::ShadowFont(reinterpret_cast<void*>(static_cast<uintptr_t>(0xF1)));
        t.FontB = Shadow::ShadowFont(reinterpret_cast<void*>(static_cast<uintptr_t>(0xF2)));

        ScopedContext sc(nullptr);
        // prevCtx == nullptr 时 CreateContext 应自动设为当前上下文
        Shadow::GuiContext* src = Shadow::CreateContext();
        SHADOW_TEST_CHECK(r, Shadow::GetCurrentContext() == src);

        src->DefaultFont = t.FontA;
        src->TextSizeFn = &TrackMeasureText;
        src->LoadTextureFromBufferCallback = &TrackLoadTexBuf;
        src->LoadTextureFromFileCallback = &TrackLoadTexFile;
        src->LoadFontFromFileCallback = &TrackLoadFontFile;
        src->LoadFontFromBufferCallback = &TrackLoadFontBuf;
        src->SetClipboardTextCallback = &MockSetClipboard;
        src->GetClipboardTextCallback = &MockGetClipboard;
        src->BackendSupportsTextPixelClipping = true;
        src->IO.BackendRenderer = Shadow::BackendRenderer::DX11;
        src->IO.BackendPlatform = Shadow::BackendPlatform::Win32;
        src->IO.PlatformHandle = reinterpret_cast<void*>(static_cast<uintptr_t>(0x777));

        // prevCtx != nullptr 时 CreateContext 应保留 g_CurrentContext
        Shadow::GuiContext* dst = Shadow::CreateContext(src);
        SHADOW_TEST_CHECK(r, Shadow::GetCurrentContext() == src);
        SHADOW_TEST_CHECK(r, dst->DefaultFont == src->DefaultFont);
        SHADOW_TEST_CHECK(r, dst->TextSizeFn == src->TextSizeFn);
        SHADOW_TEST_CHECK(r, dst->LoadTextureFromBufferCallback == src->LoadTextureFromBufferCallback);
        SHADOW_TEST_CHECK(r, dst->LoadTextureFromFileCallback == src->LoadTextureFromFileCallback);
        SHADOW_TEST_CHECK(r, dst->LoadFontFromFileCallback == src->LoadFontFromFileCallback);
        SHADOW_TEST_CHECK(r, dst->LoadFontFromBufferCallback == src->LoadFontFromBufferCallback);
        SHADOW_TEST_CHECK(r, dst->SetClipboardTextCallback == src->SetClipboardTextCallback);
        SHADOW_TEST_CHECK(r, dst->GetClipboardTextCallback == src->GetClipboardTextCallback);
        SHADOW_TEST_CHECK(r, dst->BackendSupportsTextPixelClipping == src->BackendSupportsTextPixelClipping);
        SHADOW_TEST_CHECK(r, dst->IO.BackendRenderer == src->IO.BackendRenderer);
        SHADOW_TEST_CHECK(r, dst->IO.BackendPlatform == src->IO.BackendPlatform);
        SHADOW_TEST_CHECK(r, dst->IO.PlatformHandle == src->IO.PlatformHandle);

        // self-copy 与 nullptr 安全
        Shadow::CopyBackendBindings(dst, dst);
        Shadow::CopyBackendBindings(dst, nullptr);
        Shadow::CopyBackendBindings(nullptr, src);

        // 资源加载转发校验
        const unsigned char dummyByte = 0;
        SHADOW_TEST_CHECK(r, Shadow::LoadTextureFromBuffer(&dummyByte, 1) == t.TexA && t.TexBufCalls == 1);
        SHADOW_TEST_CHECK(r, Shadow::LoadTextureFromFile(L"x.png") == t.TexB && t.TexFileCalls == 1);
        SHADOW_TEST_CHECK(r, Shadow::LoadFontFromFile(L"x.ttf", 18) == t.FontA && t.FontFileCalls == 1 && t.LastFontSize == 18);
        SHADOW_TEST_CHECK(r, Shadow::LoadFontFromBuffer(&dummyByte, 1, 24) == t.FontB && t.FontBufCalls == 1 && t.LastFontSize == 24);

        // FontStack 参数向 TextSizeFn 传播 + wstring_view / char / empty height 测量
        Shadow::PushFontNoSDF(t.FontB, 1.5f);
        const Shadow::Vec2 ws = Shadow::MeasureTextSize(L"AB");
        SHADOW_TEST_CHECK(r, t.LastMeasureFont == t.FontB);
        SHADOW_TEST_CHECK_NEAR(r, t.LastMeasureScale, 1.5f, 1e-4f);
        SHADOW_TEST_CHECK(r, t.LastMeasureNoSDF);
        SHADOW_TEST_CHECK_NEAR(r, ws.x, Shadow::MeasureTextSize("AB").x, 1e-3f);
        SHADOW_TEST_CHECK_NEAR(r, Shadow::MeasureCharWidth(L'A'), Shadow::MeasureTextSize("A").x, 1e-3f);
        SHADOW_TEST_CHECK_NEAR(r, Shadow::MeasureTextHeight(""), 0.f, 1e-4f);
        Shadow::PopFont();

        // 空回调回退安全
        Shadow::GuiContext* bare = Shadow::CreateContext();
        Shadow::SetCurrentContext(bare);
        SHADOW_TEST_CHECK(r, !Shadow::LoadTextureFromBuffer(&dummyByte, 1));
        SHADOW_TEST_CHECK(r, !Shadow::LoadTextureFromFile(L"x.png"));
        SHADOW_TEST_CHECK(r, !Shadow::LoadFontFromFile(L"x.ttf", 12));
        SHADOW_TEST_CHECK(r, !Shadow::LoadFontFromBuffer(&dummyByte, 1, 12));

        Shadow::DestroyContext(bare);
        Shadow::DestroyContext(dst);
        Shadow::DestroyContext(src);
    }

    inline void Test_BezierAdaptiveErrorAndDepth(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        std::vector<Shadow::Vec2> pts;
        std::vector<float> params;

        // 共线贝塞尔曲线应最小段数结束
        Shadow::TessellateBezierCubic({ 0.f, 0.f }, { 100.f / 3.f, 0.f }, { 200.f / 3.f, 0.f }, { 100.f, 0.f }, pts, &params);
        SHADOW_TEST_CHECK(r, pts.size() == 2 && params.size() == 2);
        Shadow::TessellateBezierQuadratic({ 0.f, 0.f }, { 50.f, 0.f }, { 100.f, 0.f }, pts, &params);
        SHADOW_TEST_CHECK(r, pts.size() == 2 && params.size() == 2);

        // 高曲率三次贝塞尔：顶点与精确曲线一致，弦中点误差 <= tol
        const Shadow::Vec2 c0{ 0.f, 0.f }, c1{ 20.f, -120.f }, c2{ 100.f, 120.f }, c3{ 140.f, 0.f };
        Shadow::TessellateBezierCubic(c0, c1, c2, c3, pts, &params);
        const size_t cubicCount = pts.size();
        SHADOW_TEST_CHECK(r, cubicCount > 4 && cubicCount == params.size());
        bool cubicErrOk = true;
        for (size_t i = 0; i < pts.size(); ++i) {
            const Shadow::Vec2 exact = Shadow::EvalBezierCubic(c0, c1, c2, c3, params[i]);
            if (std::hypot(pts[i].x - exact.x, pts[i].y - exact.y) > 1e-2f) cubicErrOk = false;
            if (i + 1 < pts.size()) {
                const Shadow::Vec2 midExact = Shadow::EvalBezierCubic(c0, c1, c2, c3, (params[i] + params[i + 1]) * 0.5f);
                const Shadow::Vec2 midChord = { (pts[i].x + pts[i + 1].x) * 0.5f, (pts[i].y + pts[i + 1].y) * 0.5f };
                if (std::hypot(midExact.x - midChord.x, midExact.y - midChord.y) > Shadow::BEZIER_TESSELLATION_TOLERANCE + 0.05f) {
                    cubicErrOk = false;
                }
            }
        }
        SHADOW_TEST_CHECK(r, cubicErrOk);

        // 高曲率二次贝塞尔误差验证
        const Shadow::Vec2 q0{ 0.f, 0.f }, q1{ 60.f, 150.f }, q2{ 120.f, 0.f };
        Shadow::TessellateBezierQuadratic(q0, q1, q2, pts, &params);
        SHADOW_TEST_CHECK(r, pts.size() > 4 && pts.size() == params.size());
        bool quadErrOk = true;
        for (size_t i = 0; i < pts.size(); ++i) {
            const Shadow::Vec2 exact = Shadow::EvalBezierQuadratic(q0, q1, q2, params[i]);
            if (std::hypot(pts[i].x - exact.x, pts[i].y - exact.y) > 1e-2f) quadErrOk = false;
            if (i + 1 < pts.size()) {
                const Shadow::Vec2 midExact = Shadow::EvalBezierQuadratic(q0, q1, q2, (params[i] + params[i + 1]) * 0.5f);
                const Shadow::Vec2 midChord = { (pts[i].x + pts[i + 1].x) * 0.5f, (pts[i].y + pts[i + 1].y) * 0.5f };
                if (std::hypot(midExact.x - midChord.x, midExact.y - midChord.y) > Shadow::BEZIER_TESSELLATION_TOLERANCE + 0.05f) {
                    quadErrOk = false;
                }
            }
        }
        SHADOW_TEST_CHECK(r, quadErrOk);

        // 极端控制点受 BEZIER_TESSELLATION_MAX_DEPTH 约束且不会失控分配
        const size_t maxAllowedPts = (size_t{ 1 } << Shadow::BEZIER_TESSELLATION_MAX_DEPTH) + 1;
        Shadow::TessellateBezierCubic({ 0.f, 0.f }, { 0.f, 1e6f }, { 100.f, -1e6f }, { 100.f, 0.f }, pts);
        SHADOW_TEST_CHECK(r, pts.size() <= maxAllowedPts);

        // thickness <= 0 不产生任何绘制命令
        Shadow::ShadowDrawList dl;
        dl.AddBezierCubic(c0, c1, c2, c3, { 1.f, 1.f, 1.f, 1.f }, 0.f);
        dl.AddBezierQuadratic(q0, q1, q2, { 1.f, 1.f, 1.f, 1.f }, -1.f);
        SHADOW_TEST_CHECK(r, dl.CmdBuffer.empty());
    }

    inline void Test_PolylineColorSyncAndReversedArcs(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        Shadow::ShadowDrawList dl;

        // 尾点距上一顶点极近时应替换末顶点并同步末颜色，保证 points 与 colors 长度一致
        const Shadow::Vec2 tailNearPts[4] = {
            { 0.f, 0.f },{ 0.01f, 0.01f },{ 50.f, 0.f },{ 50.0001f, 0.f }
        };
        const Shadow::Color tailNearCols[4] = {
            { 1.f, 0.f, 0.f, 1.f },{ 0.5f, 0.5f, 0.5f, 1.f },
            { 0.f, 1.f, 0.f, 1.f },{ 0.f, 0.f, 1.f, 1.f }
        };
        Shadow::PushPolylineCmd(&dl, tailNearPts, tailNearCols, 4, { 1.f, 1.f, 1.f, 1.f }, 2.f, Shadow::ShadowDrawFlags_None);
        SHADOW_TEST_CHECK(r, dl.CmdBuffer.size() == 1);
        if (dl.CmdBuffer.size() == 1) {
            const auto& cmd = dl.CmdBuffer[0];
            SHADOW_TEST_CHECK(r, cmd.points.size() == 2 && cmd.colors.size() == 2);
            SHADOW_TEST_CHECK_NEAR(r, cmd.colors.back().b, 1.f, 1e-4f);
            SHADOW_TEST_CHECK_NEAR(r, cmd.points.back().x, 50.0001f, 1e-4f);
        }

        // 反向角度 AddArc / AddArcFilled / AddPieFilled
        dl.Clear();
        dl.AddArc({ 50.f, 50.f }, 20.f, 2.0f, 0.5f, { 1.f, 1.f, 1.f, 1.f }, 2.f);
        dl.AddArcFilled({ 50.f, 50.f }, 10.f, 20.f, 2.5f, 0.5f, { 1.f, 0.f, 0.f, 1.f });
        dl.AddPieFilled({ 50.f, 50.f }, 20.f, 2.0f, 0.5f, { 0.f, 1.f, 0.f, 1.f });
        dl.AddPieFilled({ 50.f, 50.f }, 20.f, 4.0f, 0.0f, { 0.f, 0.f, 1.f, 1.f });
        SHADOW_TEST_CHECK(r, dl.CmdBuffer.size() == 4);
        if (dl.CmdBuffer.size() == 4) {
            SHADOW_TEST_CHECK_NEAR(r, dl.CmdBuffer[0].points.front().x, 50.f + std::cos(2.0f) * 20.f, 1e-3f);
            SHADOW_TEST_CHECK_NEAR(r, dl.CmdBuffer[0].points.back().x, 50.f + std::cos(0.5f) * 20.f, 1e-3f);
            SHADOW_TEST_CHECK(r, dl.CmdBuffer[2].type == Shadow::ShadowDrawCmdType::ConvexPolyFilled);
            SHADOW_TEST_CHECK(r, dl.CmdBuffer[3].type == Shadow::ShadowDrawCmdType::ConcavePolyFilled);
        }

        // PixelClipping=true 四边阴影 padding 剔除与保留
        dl.Clear();
        Shadow::SetBackendSupportsTextPixelClipping(true);
        auto& st = Shadow::GetStyle();
        st.TextShadowOffsetX = 4.f;
        st.TextShadowOffsetY = 4.f;
        const Shadow::Vec2 tw = Shadow::MeasureTextSize("Hi");
        Shadow::PushClipRect({ 100.f, 100.f }, { 200.f, 150.f });
        // 左侧阴影恰可落入 clipMin.x 内（应保留）
        dl.AddText(sb.Ctx->DefaultFont, 1.f, { 0.f, 0.f, 0.f, 1.f }, { 0.f, 0.f, 0.f, 0.f }, { 100.f - tw.x - 2.f, 110.f }, { 1.f, 1.f, 1.f, 1.f }, "Hi", false, false);
        SHADOW_TEST_CHECK(r, dl.CmdBuffer.size() == 1);
        // 左侧完全超出阴影余量（应剔除）
        dl.AddText(sb.Ctx->DefaultFont, 1.f, { 0.f, 0.f, 0.f, 1.f }, { 0.f, 0.f, 0.f, 0.f }, { 100.f - tw.x - 10.f, 110.f }, { 1.f, 1.f, 1.f, 1.f }, "Hi", false, false);
        // 上侧完全超出阴影余量（应剔除）
        dl.AddText(sb.Ctx->DefaultFont, 1.f, { 0.f, 0.f, 0.f, 1.f }, { 0.f, 0.f, 0.f, 0.f }, { 110.f, 100.f - tw.y - 10.f }, { 1.f, 1.f, 1.f, 1.f }, "Hi", false, false);
        // 下侧越界（应剔除）
        dl.AddText(sb.Ctx->DefaultFont, 1.f, { 0.f, 0.f, 0.f, 1.f }, { 0.f, 0.f, 0.f, 0.f }, { 110.f, 155.f }, { 1.f, 1.f, 1.f, 1.f }, "Hi", false, false);
        // 空文本（应忽略）
        dl.AddText(sb.Ctx->DefaultFont, 1.f, { 0.f, 0.f, 0.f, 1.f }, { 0.f, 0.f, 0.f, 0.f }, { 110.f, 110.f }, { 1.f, 1.f, 1.f, 1.f }, "", false, false);
        SHADOW_TEST_CHECK(r, dl.CmdBuffer.size() == 1);
        Shadow::PopClipRect();

        // SetChannel 越界安全忽略 & Clear() 复位通道状态
        dl.Clear();
        dl.ChannelsSplit(3);
        dl.SetChannel(2);
        dl.SetChannel(-1);
        dl.SetChannel(99);
        dl.AddLine({ 0.f, 0.f }, { 5.f, 5.f }, { 1.f, 1.f, 1.f, 1.f });
        SHADOW_TEST_CHECK(r, dl._ChannelsCurrent == 2 && dl._Channels[2].size() == 1);
        dl.Clear();
        SHADOW_TEST_CHECK(r, dl._ChannelsCount == 1 && dl._ChannelsCurrent == 0 && dl._Channels[2].empty());
    }

    inline void Test_ScrollAndCursorQueries(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        const auto& st = Shadow::GetStyle();
        const float padX = std::max(st.WindowPadding.x, Shadow::CalcRoundedCornerSafePadding(st.WindowRounding));
        const float minViewW = std::max(1.f, st.WindowMinSize.x - padX * 2.f);
        std::vector<std::string> tabLabels;
        float sumTabsW = 0.f;
        for (int i = 0; tabLabels.size() < 6 || sumTabsW <= minViewW + 40.f; ++i) {
            std::string lbl = std::format("QTab_{}", i);
            sumTabsW += Shadow::MeasureTextSize(lbl).x + st.TabExtraWidth + st.TabBarTabSpacing;
            tabLabels.push_back(std::move(lbl));
        }
        const float winW = std::max(st.WindowMinSize.x, std::min(sumTabsW * 0.5f, sumTabsW - 40.f) + padX * 2.f);
        const float winH = std::max(st.WindowMinSize.y, 240.f);

        float scrollXOut = -1.f, scrollMaxXOut = -1.f;
        float scrollXIn = -1.f, scrollMaxXIn = -1.f;
        float winMaxY = -1.f, lbMaxY = -1.f;
        float rightMarginWithBar = 0.f, rightMarginNoBar = 0.f;
        Shadow::Vec2 startPos{}, curAfterSet{}, tabOrigin{};

        auto drawFrame = [&](bool withOverflow) {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 30.f, 30.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSize({ winW, winH }, Shadow::ShadowCond_Once);
            Shadow::Begin("QueryWin");
            startPos = Shadow::GetCursorStartPos();
            Shadow::SetCursorPos({ 12.f, 18.f });
            curAfterSet = { Shadow::GetCursorPosX(), Shadow::GetCursorPosY() };
            Shadow::SetCursorPos({ 0.f, 0.f });

            scrollXOut = Shadow::GetScrollX();
            scrollMaxXOut = Shadow::GetScrollMaxX();
            winMaxY = Shadow::GetScrollMaxY();
            if (withOverflow) rightMarginWithBar = Shadow::GetRightMargin();
            else rightMarginNoBar = Shadow::GetRightMargin();

            if (Shadow::BeginTabBar("QTB", Shadow::ShadowTabBarFlags_FittingPolicyScroll)) {
                tabOrigin = sb.Ctx->TabBarOrigin;
                scrollXIn = Shadow::GetScrollX();
                scrollMaxXIn = Shadow::GetScrollMaxX();
                for (size_t i = 0; i < tabLabels.size(); ++i) {
                    if (Shadow::BeginTabItem(tabLabels[i]) && i == 0) {
                        if (Shadow::BeginListBox("##QLB", { 160.f, 80.f })) {
                            lbMaxY = Shadow::GetScrollMaxY();
                            for (int j = 0; j < 10; ++j) Shadow::Dummy({ 40.f, 20.f });
                        }
                        Shadow::EndListBox();
                        if (withOverflow) Shadow::Dummy({ 40.f, winH * 4.f });
                    }
                    Shadow::EndTabItem();
                }
            }
            Shadow::EndTabBar();
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        const size_t winId = Shadow::GetID("QueryWin");
        const size_t tbId = Shadow::GetID("QTB");
        drawFrame(false);
        drawFrame(false);
        SHADOW_TEST_CHECK_NEAR(r, startPos.x, 30.f + padX, 0.5f);
        SHADOW_TEST_CHECK_NEAR(r, curAfterSet.x, 12.f, 0.5f);
        SHADOW_TEST_CHECK_NEAR(r, curAfterSet.y, 18.f, 0.5f);
        SHADOW_TEST_CHECK_NEAR(r, scrollXOut, 0.f, 1e-4f);
        SHADOW_TEST_CHECK_NEAR(r, scrollMaxXOut, 0.f, 1e-4f);
        SHADOW_TEST_CHECK(r, scrollMaxXIn > 0.f && lbMaxY > 0.f);

        drawFrame(true);
        drawFrame(true);
        SHADOW_TEST_CHECK(r, winMaxY > 0.f && winMaxY != lbMaxY);
        SHADOW_TEST_CHECK(r, rightMarginWithBar > rightMarginNoBar);

        sb.Ctx->TabBarScrollX[tbId] = 15.f;
        drawFrame(true);
        SHADOW_TEST_CHECK_NEAR(r, scrollXIn, 15.f, 0.5f);

        // 在 TabBar 上滚轮不应滚动父窗口
        auto& win = sb.Ctx->Windows[winId];
        win.ScrollY = 0.f;
        Shadow::AddMousePosEvent(tabOrigin.x + 16.f, tabOrigin.y + 4.f);
        Shadow::AddMouseWheelEvent(-2.f);
        drawFrame(true);
        SHADOW_TEST_CHECK_NEAR(r, win.ScrollY, 0.f, 1e-3f);

        // 拖拽滚动条滑块到轨道外侧（水平偏离+垂直越界）仍应钳制 ScrollY 且不移动窗口
        const float effRound = Shadow::CalcEffectiveRounding(st.WindowRounding, win.Size);
        const float viewH = std::max(st.WindowScrollMinViewHeight, (win.Pos.y + win.Size.y) - win.ContentStartY - std::max(st.WindowScrollBottomPadding, Shadow::CalcRoundedCornerSafePadding(effRound)));
        const float maxScr = std::max(0.f, win.ContentHeight - viewH);
        Shadow::Vec2 trackPos{}, trackSize{};
        Shadow::GetWindowScrollbarTrackRect(win.Pos, win.Size, win.ContentStartY, effRound, trackPos, trackSize);
        const float thumbH = std::min(trackSize.y, std::max(st.ScrollbarThumbMinSize, (viewH / win.ContentHeight) * trackSize.y));
        const Shadow::Vec2 thumbC = { trackPos.x + trackSize.x * 0.5f, trackPos.y + thumbH * 0.5f };

        sb.ClickAt(thumbC); drawFrame(true);
        Shadow::AddMousePosEvent(thumbC.x + 120.f, trackPos.y + trackSize.y + 80.f); drawFrame(true);
        SHADOW_TEST_CHECK_NEAR(r, win.ScrollY, maxScr, 1.0f);
        SHADOW_TEST_CHECK_NEAR(r, win.Pos.x, 30.f, 0.5f);
        Shadow::AddMousePosEvent(thumbC.x - 100.f, trackPos.y - 80.f); drawFrame(true);
        SHADOW_TEST_CHECK_NEAR(r, win.ScrollY, 0.f, 1.0f);
        sb.ReleaseAt({ thumbC.x - 100.f, trackPos.y - 80.f });
    }

    inline void Test_WindowRoundedChromeAndDragLock(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        auto& st = Shadow::GetStyle();
        st.WindowRounding = 20.f;
        const float titleBarH = std::max(st.TitleBarMinHeight, sb.Ctx->ItemHeight + st.TitleBarPaddingY);
        const float menuBarH = sb.Ctx->ItemHeight;
        const Shadow::Vec2 winPos = { 40.f, 40.f };
        const Shadow::Vec2 winSize = { std::max(340.f, st.WindowMinSize.x), std::max(240.f, st.WindowMinSize.y) };
        const float effRound = Shadow::CalcEffectiveRounding(st.WindowRounding, winSize);
        const float safePad = Shadow::CalcRoundedCornerSafePadding(effRound);

        Shadow::Vec2 tabOrigin{}, bodyPos{};
        float contentStartY = 0.f;
        float effPadX = 0.f, effPadY = 0.f;

        auto drawRounded = [&]() {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos(winPos, Shadow::ShadowCond_Always);
            Shadow::SetNextWindowSize(winSize, Shadow::ShadowCond_Always);
            Shadow::Begin("RoundWin", Shadow::ShadowWindowFlags_MenuBar);

            effPadX = Shadow::GetEffectiveWindowPaddingX();
            effPadY = Shadow::GetEffectiveWindowPaddingY();

            if (Shadow::BeginMenuBar()) {
                Shadow::MenuItem("File");
            }
            Shadow::EndMenuBar();
            if (Shadow::BeginTabBar("RTB")) {
                tabOrigin = sb.Ctx->TabBarOrigin;
                contentStartY = sb.Ctx->ContentStartY;
                if (Shadow::BeginTabItem("Main")) {
                    bodyPos = Shadow::GetCursorScreenPos();
                    Shadow::Dummy({ 80.f, winSize.y * 4.f });
                }
                Shadow::EndTabItem();
            }
            Shadow::EndTabBar();
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        const size_t rId = Shadow::GetID("RoundWin");
        drawRounded();
        drawRounded();

        const auto& rWin = sb.Ctx->Windows[rId];
        SHADOW_TEST_CHECK_NEAR(r, effPadX, std::max(st.WindowPadding.x, safePad), 1e-4f);
        SHADOW_TEST_CHECK_NEAR(r, effPadY, std::max(st.WindowPadding.y, safePad), 1e-4f);

        // 检查标题栏与菜单栏扫描线均严格落在圆角内侧，且菜单栏底边线满足圆角缩进
        bool chromeInsideArc = true;
        bool foundTitleScanline = false;
        bool foundMenuScanline = false;
        bool foundMenuLine = false;
        const float expectedLineInset = Shadow::CalcRoundedCornerInsetAtOffset(effRound, titleBarH + menuBarH);
        {
            auto sameColor = [](const Shadow::Color& a, const Shadow::Color& b) noexcept {
                return std::abs(a.r - b.r) < 1e-4f && std::abs(a.g - b.g) < 1e-4f &&
                    std::abs(a.b - b.b) < 1e-4f && std::abs(a.a - b.a) < 1e-4f;
                };
            const Shadow::Color titleBg = Shadow::GetColor(Shadow::GuiCol_TitleBarBg);
            const Shadow::Color menuBg = Shadow::GetColor(Shadow::GuiCol_FrameBg);
            for (const auto& cmd : rWin.DrawList.CmdBuffer) {
                if (cmd.type == Shadow::ShadowDrawCmdType::RectFilled &&
                    cmd.size.y <= Shadow::ROUNDED_BAND_SCANLINE_HEIGHT + 0.5f) {
                    const bool isTitleScan = sameColor(cmd.color, titleBg) &&
                        cmd.pos.y >= winPos.y && cmd.pos.y + cmd.size.y <= winPos.y + titleBarH + 0.5f;
                    const bool isMenuScan = sameColor(cmd.color, menuBg) &&
                        cmd.pos.y >= winPos.y + titleBarH - 0.5f &&
                        cmd.pos.y + cmd.size.y <= winPos.y + titleBarH + menuBarH + 0.5f;
                    if (isTitleScan || isMenuScan) {
                        if (isTitleScan) foundTitleScanline = true;
                        if (isMenuScan) foundMenuScanline = true;
                        const float yMid = cmd.pos.y + cmd.size.y * 0.5f;
                        const float inset = Shadow::CalcRoundedCornerInsetAtOffset(effRound, yMid - winPos.y);
                        if (cmd.pos.x + 1e-2f < winPos.x + inset || cmd.pos.x + cmd.size.x - 1e-2f > winPos.x + winSize.x - inset) {
                            chromeInsideArc = false;
                        }
                    }
                }
                if (cmd.type == Shadow::ShadowDrawCmdType::Line &&
                    std::abs(cmd.pos.y - (winPos.y + titleBarH + menuBarH)) < 0.5f) {
                    foundMenuLine = true;
                    SHADOW_TEST_CHECK_NEAR(r, cmd.pos.x, winPos.x + expectedLineInset, 0.5f);
                    SHADOW_TEST_CHECK_NEAR(r, cmd.size.x, winPos.x + winSize.x - expectedLineInset, 0.5f);
                }
            }
        }
        SHADOW_TEST_CHECK(r, chromeInsideArc && foundTitleScanline && foundMenuLine);
        if (titleBarH < effRound) {
            SHADOW_TEST_CHECK(r, foundMenuScanline);
        }

        // 纵向滚动时 Header/MenuBar/TabBar 固定，内容区上移
        const float baseTabY = tabOrigin.y;
        const float baseContentY = contentStartY;
        const float baseBodyY = bodyPos.y;
        sb.Ctx->Windows[rId].ScrollY = 40.f;
        drawRounded();
        SHADOW_TEST_CHECK_NEAR(r, tabOrigin.y, baseTabY, 0.5f);
        SHADOW_TEST_CHECK_NEAR(r, contentStartY, baseContentY, 0.5f);
        SHADOW_TEST_CHECK_NEAR(r, bodyPos.y, baseBodyY - 40.f, 0.5f);

        // 滚动条轨道顶/底圆角缩进
        Shadow::Vec2 trackPos{}, trackSize{};
        Shadow::GetWindowScrollbarTrackRect(winPos, winSize, contentStartY, effRound, trackPos, trackSize);
        const float cornerInsetY = Shadow::CalcRoundedCornerInsetAtOffset(effRound, st.ScrollbarMargin);
        SHADOW_TEST_CHECK_NEAR(r, trackPos.y, std::max(contentStartY, winPos.y + cornerInsetY), 0.5f);
        SHADOW_TEST_CHECK_NEAR(r, trackPos.y + trackSize.y, winPos.y + winSize.y - std::max(st.WindowScrollBottomPadding, cornerInsetY), 0.5f);

        // PopupStack 遮蔽判断与跨窗口拖拽抢占
        Shadow::NewFrame();
        const size_t idA = Shadow::GetID("DragA");
        const size_t idB = Shadow::GetID("DragB");
        auto& wA = sb.Ctx->Windows[idA];
        wA.Id = idA;
        wA.LastAccessedFrame = sb.Ctx->FrameCount;
        wA.IsDragging = false;
        auto& frame = sb.Ctx->PopupStack.PushSlot();
        frame.Id = Shadow::GetID("SomePop");
        frame.CurrentWindowId = idA;
        frame.IsDragging = true;
        SHADOW_TEST_CHECK(r, Shadow::IsAnyOtherWindowDragging(idB));
        SHADOW_TEST_CHECK(r, !Shadow::IsAnyOtherWindowDragging(idA));
        sb.Ctx->PopupStack.PopSlot();
        SHADOW_TEST_CHECK(r, !Shadow::IsAnyOtherWindowDragging(idB));
    }

    inline void Test_PopupOutsideDismissAndDualMenuBar(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        // 1. 右键点击弹窗外关闭弹窗并吞掉背景 RightClick；左键点击弹窗外清空弹窗内 ActiveInputId
        std::string popBuf = "abc";
        Shadow::Vec2 bgBtnC{}, popInputC{};
        bool bgRightClicked = false;
        auto drawDismiss = [&](bool openPop) {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSize({ 460.f, 260.f }, Shadow::ShadowCond_Once);
            Shadow::Begin("DismissHost");
            Shadow::Button("BG", { 80.f, 30.f });
            bgRightClicked = Shadow::IsItemClicked(Shadow::ShadowMouseButton_Right);
            { const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax(); bgBtnC = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f }; }
            if (openPop) {
                Shadow::OpenPopup("DisPop");
                Shadow::SetNextWindowPos({ 220.f, 80.f });
            }
            if (Shadow::BeginPopup("DisPop")) {
                Shadow::InputText("##pi", popBuf, Shadow::ShadowInputTextFlags_NoName, { 120.f, 0.f });
                const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax();
                popInputC = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f };
            }
            Shadow::EndPopup();
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawDismiss(true);
        sb.ClickAt(bgBtnC, Shadow::ShadowMouseButton_Right);
        drawDismiss(false);
        sb.ReleaseAt(bgBtnC, Shadow::ShadowMouseButton_Right);
        SHADOW_TEST_CHECK(r, !Shadow::IsPopupOpen("DisPop") && !bgRightClicked);

        drawDismiss(true);
        sb.ClickAt(popInputC); drawDismiss(false); sb.ReleaseAt(popInputC);
        SHADOW_TEST_CHECK(r, sb.Ctx->ActiveInputId != 0);
        sb.ClickAt(bgBtnC); drawDismiss(false); sb.ReleaseAt(bgBtnC);
        SHADOW_TEST_CHECK(r, !Shadow::IsPopupOpen("DisPop") && sb.Ctx->ActiveInputId == 0);

        // 2. 双窗口均带 MenuBar 时悬停另一窗口的菜单栏不得串开
        Shadow::Vec2 winAViewC{}, winAFileC{}, winBEditC{};
        size_t fileId = 0, viewId = 0, editId = 0;
        auto drawDualMB = [&]() {
            Shadow::NewFrame();
            const float mbWinW = std::max(240.f, Shadow::GetStyle().WindowMinSize.x);
            Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSize({ mbWinW, std::max(160.f, Shadow::GetStyle().WindowMinSize.y) }, Shadow::ShadowCond_Once);
            Shadow::Begin("MBWinA", Shadow::ShadowWindowFlags_MenuBar);
            if (Shadow::BeginMenuBar()) {
                if (Shadow::BeginMenu("FileA")) { Shadow::MenuItem("A1"); }
                Shadow::EndMenu();
                fileId = Shadow::GetItemID();
                { const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax(); winAFileC = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f }; }

                if (Shadow::BeginMenu("ViewA")) { Shadow::MenuItem("A2"); }
                Shadow::EndMenu();
                viewId = Shadow::GetItemID();
                { const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax(); winAViewC = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f }; }
            }
            Shadow::EndMenuBar();
            Shadow::End();

            Shadow::SetNextWindowPos({ 20.f + mbWinW + 40.f, 20.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSize({ mbWinW, std::max(160.f, Shadow::GetStyle().WindowMinSize.y) }, Shadow::ShadowCond_Once);
            Shadow::Begin("MBWinB", Shadow::ShadowWindowFlags_MenuBar);
            if (Shadow::BeginMenuBar()) {
                if (Shadow::BeginMenu("EditB")) { Shadow::MenuItem("B1"); }
                Shadow::EndMenu();
                editId = Shadow::GetItemID();
                { const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax(); winBEditC = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f }; }
            }
            Shadow::EndMenuBar();
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawDualMB();
        sb.ClickAt(winAFileC); drawDualMB(); sb.ReleaseAt(winAFileC);
        SHADOW_TEST_CHECK(r, Shadow::IsPopupOpen(fileId));
        Shadow::AddMousePosEvent(winBEditC.x, winBEditC.y);
        drawDualMB();
        SHADOW_TEST_CHECK(r, !Shadow::IsPopupOpen(editId) && Shadow::IsPopupOpen(fileId));
        Shadow::AddMousePosEvent(winAViewC.x, winAViewC.y);
        drawDualMB();
        SHADOW_TEST_CHECK(r, Shadow::IsPopupOpen(viewId) && !Shadow::IsPopupOpen(fileId));
        sb.Ctx->ActivePopups.clear();
        Shadow::ResetMenuBarState();

        // 3. 零初始尺寸 Popup 在无圆角与有圆角两种模式下都能安全占位并回填背景/边框
        auto& st = Shadow::GetStyle();
        const float origRound = st.PopupRounding;
        for (float rnd : { 0.f, 10.f }) {
            st.PopupRounding = rnd;
            Shadow::NewFrame();
            Shadow::Begin("ZeroPopHost");
            Shadow::OpenPopup(rnd > 0.f ? "ZeroPopR" : "ZeroPopN");
            Shadow::SetNextWindowPos({ 50.f, 50.f });
            Shadow::SetNextWindowSize({ 0.f, 0.f });
            if (Shadow::BeginPopup(rnd > 0.f ? "ZeroPopR" : "ZeroPopN")) {
                Shadow::Text("Hello Auto");
            }
            Shadow::EndPopup();
            Shadow::End();
            Shadow::Render();

            const auto& pWin = sb.Ctx->Windows[Shadow::GetID(rnd > 0.f ? "ZeroPopR" : "ZeroPopN")];
            SHADOW_TEST_CHECK(r, pWin.Size.x > st.PopupMinWidth && pWin.Size.y > 0.f);
            if (rnd <= 0.f) {
                SHADOW_TEST_CHECK(r, pWin.DrawList.CmdBuffer.size() >= 5);
                if (pWin.DrawList.CmdBuffer.size() >= 5) {
                    SHADOW_TEST_CHECK_NEAR(r, pWin.DrawList.CmdBuffer[4].size.x, pWin.Size.x - st.PopupFillInset, 0.1f);
                }
            }
            else {
                SHADOW_TEST_CHECK(r, pWin.DrawList.CmdBuffer.size() >= 2);
                if (pWin.DrawList.CmdBuffer.size() >= 2) {
                    SHADOW_TEST_CHECK_NEAR(r, pWin.DrawList.CmdBuffer[0].size.x, pWin.Size.x, 0.1f);
                    SHADOW_TEST_CHECK_NEAR(r, pWin.DrawList.CmdBuffer[1].size.x, pWin.Size.x - st.PopupFillInset, 0.1f);
                }
            }
            Shadow::CloseCurrentPopup();
        }
        st.PopupRounding = origRound;
    }

    inline void Test_InputTextPasswordUtf8AndAlignment(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        const auto& st = Shadow::GetStyle();
        const float starW = Shadow::MeasureTextSize("*").x;
        std::string pwd = "中文😀A"; // 4 codepoints, 11 bytes
        std::string emptyHint;
        std::string ro = "locked";
        Shadow::Vec2 pwdMin{}, pwdMax{}, pwdC{}, roC{};
        std::string drawnPwdStars;
        float selX = -1.f, selW = -1.f, hintX = -1.f;
        Shadow::Vec2 hintMin{}, hintMax{};

        auto drawFrame = [&]() {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Once);
            const float winH = CalcMinWindowHeight(sb.Ctx, 3.f * (sb.Ctx->ItemHeight + st.ItemSpacing.y));
            Shadow::SetNextWindowSize({ std::max(400.f, st.WindowMinSize.x), winH }, Shadow::ShadowCond_Once);
            Shadow::Begin("PwdUtfWin");

            const size_t beforePwd = sb.Ctx->CurrentWindow->DrawList.CmdBuffer.size();
            Shadow::InputText("##pw", pwd, Shadow::ShadowInputTextFlags_NoName | Shadow::ShadowInputTextFlags_Password, { 220.f, 0.f });
            pwdMin = Shadow::GetItemRectMin(); pwdMax = Shadow::GetItemRectMax();
            pwdC = { (pwdMin.x + pwdMax.x) * 0.5f, (pwdMin.y + pwdMax.y) * 0.5f };
            drawnPwdStars.clear();
            selX = selW = -1.f;
            for (size_t i = beforePwd; i < sb.Ctx->CurrentWindow->DrawList.CmdBuffer.size(); ++i) {
                const auto& cmd = sb.Ctx->CurrentWindow->DrawList.CmdBuffer[i];
                if (cmd.type == Shadow::ShadowDrawCmdType::Text) drawnPwdStars = cmd.text;
                if (cmd.type == Shadow::ShadowDrawCmdType::RectFilled &&
                    std::abs(cmd.pos.y - (pwdMin.y + st.InputTextSelectionPaddingY)) < 0.05f &&
                    cmd.size.x > st.InputTextCursorWidth + 0.5f) {
                    selX = cmd.pos.x;
                    selW = cmd.size.x;
                }
            }

            const size_t beforeHint = sb.Ctx->CurrentWindow->DrawList.CmdBuffer.size();
            Shadow::InputTextWithHint("##hc", "HINT", emptyHint, Shadow::ShadowInputTextFlags_NoName | Shadow::ShadowInputTextFlags_AlignCenter, { 220.f, 0.f });
            hintMin = Shadow::GetItemRectMin(); hintMax = Shadow::GetItemRectMax();
            hintX = -1.f;
            for (size_t i = beforeHint; i < sb.Ctx->CurrentWindow->DrawList.CmdBuffer.size(); ++i) {
                const auto& cmd = sb.Ctx->CurrentWindow->DrawList.CmdBuffer[i];
                if (cmd.type == Shadow::ShadowDrawCmdType::Text && cmd.text == "HINT") hintX = cmd.pos.x;
            }

            Shadow::InputText("##ro2", ro, Shadow::ShadowInputTextFlags_NoName | Shadow::ShadowInputTextFlags_ReadOnly, { 220.f, 0.f });
            { const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax(); roC = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f }; }

            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawFrame();
        // 非激活多字节密码框必须渲染 4 个星号（按码点而非字节数）
        SHADOW_TEST_CHECK_MSG(r, drawnPwdStars == "****", std::format("got='{}'", drawnPwdStars));
        // 空居中提示框精确居中
        const float maxTextW = std::max(0.f, (hintMax.x - hintMin.x) - st.FramePadding.x * 2.f);
        const float expectedHintX = hintMin.x + st.FramePadding.x + (maxTextW - Shadow::MeasureTextSize("HINT").x) * 0.5f;
        SHADOW_TEST_CHECK_NEAR(r, hintX, expectedHintX, 0.5f);

        // 聚焦 -> Home -> RightArrow (跳过“中”3字节，光标应落在 1*starW)
        sb.ClickAt(pwdC); drawFrame(); sb.ReleaseAt(pwdC);
        Shadow::AddKeyEvent(Shadow::ShadowKey_Home, true); drawFrame(); Shadow::AddKeyEvent(Shadow::ShadowKey_Home, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_RightArrow, true); drawFrame(); Shadow::AddKeyEvent(Shadow::ShadowKey_RightArrow, false);
        SHADOW_TEST_CHECK_NEAR(r, sb.Ctx->ImeDataPending.InputPos.x, pwdMin.x + st.FramePadding.x + starW, 0.5f);

        // Shift+RightArrow 选中“文” -> 高亮框宽度恰好为 1*starW
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftShift, true);
        Shadow::AddKeyEvent(Shadow::ShadowKey_RightArrow, true); drawFrame(); Shadow::AddKeyEvent(Shadow::ShadowKey_RightArrow, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftShift, false);
        SHADOW_TEST_CHECK_NEAR(r, selX, pwdMin.x + st.FramePadding.x + starW, 0.5f);
        SHADOW_TEST_CHECK_NEAR(r, selW, starW, 0.5f);

        // 替换选中的“文”为“!”
        Shadow::AddInputCharactersUTF8("!"); drawFrame();
        SHADOW_TEST_CHECK_MSG(r, pwd == "中!😀A", std::format("got='{}'", pwd));

        // 注入码点中间偏移，验证下一帧自动对齐到合法 UTF-8 边界且操作不破坏字符
        pwd = "中文😀A";
        sb.Ctx->InputCursorPos = 2;       // “中”内部
        sb.Ctx->InputSelectionStart = 4;  // “文”内部 -> 应退到 3
        sb.Ctx->InputSelectionEnd = 8;    // “😀”内部 -> 应退到 6
        drawFrame();
        SHADOW_TEST_CHECK(r, sb.Ctx->InputCursorPos == 0);
        SHADOW_TEST_CHECK(r, sb.Ctx->InputSelectionStart == 3);
        SHADOW_TEST_CHECK(r, sb.Ctx->InputSelectionEnd == 6);
        Shadow::AddInputCharactersUTF8("X"); drawFrame();
        SHADOW_TEST_CHECK_MSG(r, pwd == "中X😀A", std::format("got='{}'", pwd));

        // ReadOnly 拦截 Ctrl+V / Ctrl+X / Delete
        MockSetClipboard("PASTE");
        sb.ClickAt(roC); drawFrame(); sb.ReleaseAt(roC);
        Shadow::AddKeyEvent(Shadow::ShadowKey_Home, true); drawFrame(); Shadow::AddKeyEvent(Shadow::ShadowKey_Home, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_Delete, true); drawFrame(); Shadow::AddKeyEvent(Shadow::ShadowKey_Delete, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftCtrl, true);
        Shadow::AddKeyEvent(Shadow::ShadowKey_V, true); drawFrame(); Shadow::AddKeyEvent(Shadow::ShadowKey_V, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_A, true); drawFrame(); Shadow::AddKeyEvent(Shadow::ShadowKey_A, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_X, true); drawFrame(); Shadow::AddKeyEvent(Shadow::ShadowKey_X, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftCtrl, false);
        SHADOW_TEST_CHECK(r, ro == "locked");
    }

    inline void Test_InputTextFocusTransferAndFloatEdge(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        const auto& st = Shadow::GetStyle();
        std::string a = "AAA", b = "BBB";
        float fZero = st.InputFloatEmptyThreshold * 0.5f;
        float fNonZero = st.InputFloatEmptyThreshold * 10.f;
        float fRo = 7.5f;
        float slVal = 12.f;
        bool btnFired = false;
        Shadow::Vec2 aC{}, bC{}, btnC{}, emptyBg{}, fRoC{}, slBoxC{};
        size_t idA = 0, idB = 0;

        auto drawFrame = [&]() {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Once);
            const float titleBarH = std::max(st.TitleBarMinHeight, sb.Ctx->ItemHeight + st.TitleBarPaddingY);
            const float winH = std::max(320.f, titleBarH + st.WindowPadding.y * 2.f + 7.f * (sb.Ctx->ItemHeight + st.ItemSpacing.y) + 60.f);
            Shadow::SetNextWindowSize({ std::max(420.f, st.WindowMinSize.x), winH }, Shadow::ShadowCond_Once);
            Shadow::Begin("FocusWin");
            Shadow::InputText("##A", a, Shadow::ShadowInputTextFlags_NoName);
            { const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax(); aC = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f }; idA = Shadow::GetItemID(); }
            Shadow::InputText("##B", b, Shadow::ShadowInputTextFlags_NoName);
            { const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax(); bC = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f }; idB = Shadow::GetItemID(); }
            btnFired = Shadow::Button("BlurBtn");
            { const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax(); btnC = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f }; }

            Shadow::InputFloat("##FZ", &fZero, 0.f, 0.f, "{:.4f}", Shadow::ShadowInputTextFlags_NoName | Shadow::ShadowInputTextFlags_DisplayEmptyRefVal);
            Shadow::InputFloat("##FNZ", &fNonZero, 0.f, 0.f, "{:.6f}", Shadow::ShadowInputTextFlags_NoName | Shadow::ShadowInputTextFlags_DisplayEmptyRefVal);
            Shadow::InputFloat("##FRO", &fRo, 0.f, 0.f, "{:.2f}", Shadow::ShadowInputTextFlags_NoName | Shadow::ShadowInputTextFlags_ReadOnly);
            { const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax(); fRoC = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f }; }

            Shadow::Slider("StepSl", &slVal, 0.f, 100.f, 5.f);
            {
                const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax();
                Shadow::PushID("StepSl"); const size_t sid = Shadow::GetID("##SliderInput"); Shadow::PopID();
                slBoxC = { mx.x - sb.Ctx->SliderInputWidthCache[sid] * 0.5f, (mn.y + mx.y) * 0.5f };
            }
            emptyBg = { Shadow::GetWindowPos().x + Shadow::GetWindowSize().x - 30.f, Shadow::GetWindowPos().y + Shadow::GetWindowSize().y - 30.f };
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawFrame();
        // A -> B 及反向 B -> A 焦点切换
        sb.ClickAt(aC); drawFrame(); sb.ReleaseAt(aC);
        SHADOW_TEST_CHECK(r, sb.Ctx->ActiveInputId == idA);
        sb.ClickAt(bC); drawFrame(); sb.ReleaseAt(bC);
        SHADOW_TEST_CHECK(r, sb.Ctx->ActiveInputId == idB);
        Shadow::AddInputCharactersUTF8("!"); drawFrame();
        SHADOW_TEST_CHECK(r, a == "AAA" && b == "BBB!");
        sb.ClickAt(aC); drawFrame(); sb.ReleaseAt(aC);
        SHADOW_TEST_CHECK(r, sb.Ctx->ActiveInputId == idA);

        // Ctrl+Backspace 不删除文本
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftCtrl, true);
        Shadow::AddKeyEvent(Shadow::ShadowKey_Backspace, true); drawFrame(); Shadow::AddKeyEvent(Shadow::ShadowKey_Backspace, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftCtrl, false);
        SHADOW_TEST_CHECK(r, a == "AAA");

        // 点击 Button 清除焦点并触发按钮；点击窗口空白区清除焦点
        sb.ClickAt(btnC); drawFrame(); sb.ReleaseAt(btnC);
        SHADOW_TEST_CHECK(r, btnFired && sb.Ctx->ActiveInputId == 0);
        sb.ClickAt(bC); drawFrame(); sb.ReleaseAt(bC);
        sb.ClickAt(emptyBg); drawFrame(); sb.ReleaseAt(emptyBg);
        SHADOW_TEST_CHECK(r, sb.Ctx->ActiveInputId == 0);

        // InputFloat EmptyThreshold 边界与 ReadOnly
        Shadow::PushID("##FZ"); const size_t fzId = Shadow::GetID("##InputFloatText"); Shadow::PopID();
        Shadow::PushID("##FNZ"); const size_t fnzId = Shadow::GetID("##InputFloatText"); Shadow::PopID();
        SHADOW_TEST_CHECK(r, sb.Ctx->InputBuffers[fzId].empty());
        SHADOW_TEST_CHECK(r, !sb.Ctx->InputBuffers[fnzId].empty());

        sb.ClickAt(fRoC); drawFrame(); sb.ReleaseAt(fRoC);
        Shadow::AddInputCharactersUTF8("99"); drawFrame();
        SHADOW_TEST_CHECK_NEAR(r, fRo, 7.5f, 1e-3f);

        // Slider 右侧输入框按 step 四舍五入
        sb.ClickAt(slBoxC); drawFrame(); sb.ReleaseAt(slBoxC);
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftCtrl, true);
        Shadow::AddKeyEvent(Shadow::ShadowKey_A, true); drawFrame(); Shadow::AddKeyEvent(Shadow::ShadowKey_A, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftCtrl, false);
        Shadow::AddInputCharactersUTF8("12.3"); drawFrame();
        SHADOW_TEST_CHECK_NEAR(r, slVal, 10.f, 1e-3f);
    }

    inline void Test_WidgetIDIsolationAndColorHexEdges(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        // 1. 相同标签在不同 PushID 作用域下弹窗 ID 严格隔离
        int c1 = 0, c2 = 0;
        const std::vector<std::string> opts = { "X", "Y" };
        Shadow::Color col1{ 1.f, 0.f, 0.f, 1.f }, col2{ 0.f, 1.f, 0.f, 1.f };
        int k1 = Shadow::ShadowKey_Q, k2 = Shadow::ShadowKey_W;
        bool act1 = false, act2 = false;
        Shadow::HotkeyMode m1 = Shadow::HotkeyMode::HoldOn, m2 = Shadow::HotkeyMode::HoldOn;
        Shadow::Vec2 combo1C{}, cp1C{}, hk1C{};
        size_t popC1 = 0, popC2 = 0, popCP1 = 0, popCP2 = 0, popHK1 = 0, popHK2 = 0;

        auto drawIso = [&]() {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Once);
            const auto& winSt = Shadow::GetStyle();
            const float winH = CalcMinWindowHeight(sb.Ctx, 6.f * (sb.Ctx->ItemHeight + winSt.ItemSpacing.y));
            Shadow::SetNextWindowSize({ std::max(420.f, winSt.WindowMinSize.x), winH }, Shadow::ShadowCond_Once);
            Shadow::Begin("IsoWin");

            const auto& st = Shadow::GetStyle();
            Shadow::PushID(1);
            Shadow::Combo("Same", &c1, opts);
            {
                const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax();
                const float triSize = (mx.y - mn.y) * st.ComboArrowSizeRatio;
                combo1C = { mx.x - st.FramePadding.x - triSize * 0.5f, (mn.y + mx.y) * 0.5f };
            }
            Shadow::ColorPicker("SameCP", &col1);
            { const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax(); cp1C = { mx.x - (mx.y - mn.y) * 0.5f, (mn.y + mx.y) * 0.5f }; }
            Shadow::HotKey("SameHK", &k1, &act1, &m1);
            {
                const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax();
                const std::string hkLabel = (sb.Ctx->AssigningHotkey == &k1) ? "[Press Key]" : std::format("[{}]", Shadow::GetKeyName(k1));
                const float itemH = mx.y - mn.y;
                const float dotSize = std::max(st.HotkeyDotSizeMin, itemH * st.HotkeyDotSizeRatio);
                const float btnW = Shadow::MeasureTextSize(hkLabel).x + st.FramePadding.x * 2.f;
                const float btnRight = mx.x - dotSize - st.ItemSpacing.x;
                hk1C = { btnRight - btnW * 0.5f, (mn.y + mx.y) * 0.5f };
            }
            Shadow::PushID("Same"); popC1 = Shadow::GetID("##ComboPopup"); Shadow::PopID();
            Shadow::PushID("SameCP"); popCP1 = Shadow::GetID("##ColorPickerPopup"); Shadow::PopID();
            Shadow::PushID("SameHK"); popHK1 = Shadow::GetID("##HotkeyModePopup"); Shadow::PopID();
            Shadow::PopID();

            Shadow::PushID(2);
            Shadow::Combo("Same", &c2, opts);
            Shadow::ColorPicker("SameCP", &col2);
            Shadow::HotKey("SameHK", &k2, &act2, &m2);
            Shadow::PushID("Same"); popC2 = Shadow::GetID("##ComboPopup"); Shadow::PopID();
            Shadow::PushID("SameCP"); popCP2 = Shadow::GetID("##ColorPickerPopup"); Shadow::PopID();
            Shadow::PushID("SameHK"); popHK2 = Shadow::GetID("##HotkeyModePopup"); Shadow::PopID();
            Shadow::PopID();

            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawIso();
        SHADOW_TEST_CHECK(r, popC1 != popC2 && popCP1 != popCP2 && popHK1 != popHK2);
        sb.ClickAt(combo1C); drawIso(); sb.ReleaseAt(combo1C);
        SHADOW_TEST_CHECK(r, Shadow::IsPopupOpen(popC1) && !Shadow::IsPopupOpen(popC2));
        sb.ClickAt(combo1C); drawIso(); sb.ReleaseAt(combo1C);
        sb.ClickAt(cp1C); drawIso(); sb.ReleaseAt(cp1C);
        SHADOW_TEST_CHECK(r, Shadow::IsPopupOpen(popCP1) && !Shadow::IsPopupOpen(popCP2));
        sb.ClickAt(cp1C); drawIso(); sb.ReleaseAt(cp1C);
        sb.ClickAt(hk1C, Shadow::ShadowMouseButton_Right); drawIso(); sb.ReleaseAt(hk1C, Shadow::ShadowMouseButton_Right);
        SHADOW_TEST_CHECK(r, Shadow::IsPopupOpen(popHK1) && !Shadow::IsPopupOpen(popHK2));
        sb.Ctx->ActivePopups.clear();

        // 2. ApplyHexInput 边界：5 位忽略、7 位保留 alpha、小写解析、a == nullptr 安全
        float cr = 0.f, cg = 0.f, cb = 0.f, ca = 0.4f;
        sb.Ctx->ColorPickerR = &cr; sb.Ctx->ColorPickerG = &cg; sb.Ctx->ColorPickerB = &cb; sb.Ctx->ColorPickerA = &ca;
        const size_t hid = Shadow::GetID("##HexEdge");
        sb.Ctx->InputBuffers[hid] = "12345"; Shadow::ApplyHexInput(hid);
        SHADOW_TEST_CHECK_NEAR(r, cr, 0.f, 1e-4f);
        sb.Ctx->InputBuffers[hid] = "ff80402"; Shadow::ApplyHexInput(hid);
        SHADOW_TEST_CHECK_NEAR(r, cr, 1.f, 1e-3f);
        SHADOW_TEST_CHECK_NEAR(r, ca, 0.4f, 1e-3f);
        sb.Ctx->ColorPickerA = nullptr;
        sb.Ctx->InputBuffers[hid] = "00ff0080"; Shadow::ApplyHexInput(hid);
        SHADOW_TEST_CHECK_NEAR(r, cg, 1.f, 1e-3f);

        // 3. HSV 全部 6 个色相扇区 + h=1.0 回绕 + 灰/黑
        for (int sector = 0; sector <= 6; ++sector) {
            const float h = static_cast<float>(sector) / 6.f;
            float rr = 0.f, gg = 0.f, bb = 0.f, rh = 0.f, rs = 0.f, rv = 0.f;
            Shadow::HSVtoRGB(h, 0.8f, 0.9f, rr, gg, bb);
            Shadow::RGBtoHSV(rr, gg, bb, rh, rs, rv);
            SHADOW_TEST_CHECK_NEAR(r, rs, 0.8f, 1e-3f);
            SHADOW_TEST_CHECK_NEAR(r, rv, 0.9f, 1e-3f);
            float br = 0.f, bg = 0.f, bbl = 0.f;
            Shadow::HSVtoRGB(rh, rs, rv, br, bg, bbl);
            SHADOW_TEST_CHECK_NEAR(r, br, rr, 1e-3f);
            SHADOW_TEST_CHECK_NEAR(r, bg, gg, 1e-3f);
            SHADOW_TEST_CHECK_NEAR(r, bbl, bb, 1e-3f);
        }

        // 4. HotKey 绑定 MouseLeft 不触发点击标志 + IsHotkeyRegistered(None)==false + HoldOff(None)==false
        int hkBind = Shadow::ShadowKey_None;
        sb.Ctx->AssigningHotkey = &hkBind;
        sb.Ctx->MouseDown = false; sb.Ctx->MouseClicked = false;
        Shadow::AddMouseButtonEvent(Shadow::ShadowMouseButton_Left, true);
        SHADOW_TEST_CHECK(r, hkBind == Shadow::ShadowKey_MouseLeft && !sb.Ctx->MouseDown && !sb.Ctx->MouseClicked);
        Shadow::AddMouseButtonEvent(Shadow::ShadowMouseButton_Left, false);

        int noneKey = Shadow::ShadowKey_None;
        bool noneAct = true;
        Shadow::HotkeyMode holdOff = Shadow::HotkeyMode::HoldOff;
        Shadow::RegisterHotkey(&noneKey, &holdOff, &noneAct);
        Shadow::UpdateAllHotkeyStates();
        SHADOW_TEST_CHECK(r, !Shadow::IsHotkeyRegistered(Shadow::ShadowKey_None));
        SHADOW_TEST_CHECK(r, !noneAct);
    }

    inline void Test_TabBarDynamicTabAndResizeClamp(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        const auto& st = Shadow::GetStyle();
        const float padX = std::max(st.WindowPadding.x, Shadow::CalcRoundedCornerSafePadding(st.WindowRounding));
        const float minViewW = std::max(1.f, st.WindowMinSize.x - padX * 2.f);

        std::vector<std::string> labels;
        float sumW = 0.f;
        for (int i = 0; labels.size() < 6 || sumW <= minViewW + 40.f; ++i) {
            std::string lbl = std::format("DT_{}", i);
            sumW += Shadow::MeasureTextSize(lbl).x + st.TabExtraWidth + st.TabBarTabSpacing;
            labels.push_back(std::move(lbl));
        }
        const float narrowWinW = std::max(st.WindowMinSize.x, std::min(sumW * 0.55f, sumW - 30.f) + padX * 2.f);
        const float extraTabW = Shadow::MeasureTextSize("NewMidFrame").x + st.TabExtraWidth + st.TabBarTabSpacing;
        const float wideWinW = sumW + padX * 2.f + std::max(120.f, extraTabW + 20.f);

        bool addExtra = false;
        float currentWinW = narrowWinW;
        bool needsBar = false;
        float extraTextX = -1.f, lastBaseTextX = -1.f;
        Shadow::Vec2 nonReorderOrigin{};

        auto drawFrame = [&]() {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSize({ currentWinW, std::max(200.f, st.WindowMinSize.y) }, Shadow::ShadowCond_Always);
            Shadow::Begin("DynTBWin");
            if (Shadow::BeginTabBar("DynTB", Shadow::ShadowTabBarFlags_FittingPolicyScroll)) {
                needsBar = sb.Ctx->TabBarNeedsScrollbar;
                nonReorderOrigin = sb.Ctx->TabBarOrigin;
                for (const auto& lbl : labels) {
                    Shadow::BeginTabItem(lbl);
                    Shadow::EndTabItem();
                }
                if (addExtra) {
                    Shadow::BeginTabItem("NewMidFrame");
                    Shadow::EndTabItem();
                }
            }
            Shadow::EndTabBar();
            extraTextX = lastBaseTextX = -1.f;
            for (const auto& cmd : sb.Ctx->CurrentWindow->DrawList.CmdBuffer) {
                if (cmd.type == Shadow::ShadowDrawCmdType::Text) {
                    if (cmd.text == labels.back()) lastBaseTextX = cmd.pos.x;
                    if (cmd.text == "NewMidFrame") extraTextX = cmd.pos.x;
                }
            }
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        const size_t tbId = Shadow::GetID("DynTB");
        drawFrame();
        drawFrame();
        SHADOW_TEST_CHECK(r, needsBar);

        // 非 Reorderable 拖拽不应激活 DraggingTabId
        const float yTab = nonReorderOrigin.y + sb.Ctx->ItemHeight * 0.5f;
        sb.ClickAt({ nonReorderOrigin.x + 12.f, yTab }); drawFrame();
        SHADOW_TEST_CHECK(r, sb.Ctx->DraggingTabId == 0);
        sb.ReleaseAt({ nonReorderOrigin.x + 12.f, yTab });

        // 滚动后拓宽窗口 -> ScrollX 自动归零且滚动条消失
        sb.Ctx->TabBarScrollX[tbId] = 25.f;
        currentWinW = wideWinW;
        drawFrame();
        drawFrame();
        SHADOW_TEST_CHECK(r, !needsBar);
        SHADOW_TEST_CHECK_NEAR(r, sb.Ctx->TabBarScrollX[tbId], 0.f, 1e-3f);

        // 中途动态新增标签应紧跟在已有最后一个标签右侧且不重叠
        addExtra = true;
        drawFrame();
        SHADOW_TEST_CHECK(r, extraTextX > lastBaseTextX + Shadow::MeasureTextSize(labels.back()).x);
    }

    inline void Test_ListBoxPopupAndScrolledClipper(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        const auto& st = Shadow::GetStyle();
        float lbHeaderY = 0.f, lbBoxY = 0.f;
        Shadow::Vec2 popLbC{};

        auto drawPopLB = [&](bool openPop) {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSize({ 420.f, 260.f }, Shadow::ShadowCond_Once);
            Shadow::Begin("PopLBHost");
            Shadow::Dummy({ 20.f, 400.f });
            if (openPop) {
                Shadow::OpenPopup("PopWithLB");
                Shadow::SetNextWindowPos({ 60.f, 60.f });
            }
            if (Shadow::BeginPopup("PopWithLB")) {
                lbHeaderY = Shadow::GetCursorScreenPos().y;
                if (Shadow::BeginListBox("MyLB", { 180.f, 80.f })) {
                    lbBoxY = Shadow::GetWindowPos().y;
                    for (int i = 0; i < 16; ++i) Shadow::Dummy({ 60.f, 20.f });
                }
                Shadow::EndListBox();
                const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax();
                popLbC = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f };
            }
            Shadow::EndPopup();
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        const size_t hostId = Shadow::GetID("PopLBHost");
        const size_t lbId = Shadow::GetID("MyLB");
        drawPopLB(true);
        SHADOW_TEST_CHECK_NEAR(r, lbBoxY, lbHeaderY + sb.Ctx->ItemHeight + st.ItemSpacing.y, 0.5f);
        // 悬停弹窗内 ListBox 滚轮滚动应仅作用于 ListBox
        Shadow::AddMousePosEvent(popLbC.x, popLbC.y);
        drawPopLB(false);
        Shadow::AddMouseWheelEvent(-2.f);
        drawPopLB(false);
        SHADOW_TEST_CHECK(r, sb.Ctx->ListBoxScrollY[lbId] > 0.f);
        SHADOW_TEST_CHECK_NEAR(r, sb.Ctx->Windows[hostId].ScrollY, 0.f, 1e-3f);
        SHADOW_TEST_CHECK(r, Shadow::IsPopupOpen("PopWithLB"));
        Shadow::CloseCurrentPopup();

        // 在已滚动的主窗口（StartPosY > 0 且 ScrollY > 0）中验证 ListClipper 可见范围与 End() 推进
        const float winH = std::max(220.f, st.WindowMinSize.y);
        const float headerDummyH = 80.f;
        const float rowH = 20.f;
        const int totalRows = 100;
        int gotStart = -1, gotEnd = -1, singleCount = 0;
        float clipStartPosY = 0.f, clipEndPosY = 0.f;
        float contentStartY = 0.f, clipMinY = 0.f, clipMaxY = 0.f;
        bool sameLineAfter = true;

        auto drawScrolledClip = [&]() {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 30.f, 30.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSize({ 320.f, winH }, Shadow::ShadowCond_Once);
            Shadow::Begin("ClipWinMain");
            contentStartY = sb.Ctx->ContentStartY;
            clipMinY = sb.Ctx->ClipMin.y;
            clipMaxY = sb.Ctx->ClipMax.y;
            Shadow::Dummy({ 40.f, headerDummyH });
            clipStartPosY = Shadow::GetCursorPosY();
            Shadow::ListClipper clipper;
            clipper.Begin(totalRows, rowH);
            while (clipper.Step()) {
                gotStart = clipper.DisplayStart;
                gotEnd = clipper.DisplayEnd;
            }
            clipEndPosY = Shadow::GetCursorPosY();
            sameLineAfter = sb.Ctx->SameLineActive;

            // 单项自动高度 clipper
            Shadow::ListClipper one;
            one.Begin(1, -1.f);
            singleCount = 0;
            while (one.Step()) {
                for (int i = one.DisplayStart; i < one.DisplayEnd; ++i) {
                    Shadow::Dummy({ 20.f, 10.f });
                    ++singleCount;
                }
            }
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        const size_t cwId = Shadow::GetID("ClipWinMain");
        drawScrolledClip();
        sb.Ctx->Windows[cwId].ScrollY = headerDummyH + rowH * 10.f + 5.f;
        drawScrolledClip();

        const float startScreenY = contentStartY + clipStartPosY - sb.Ctx->Windows[cwId].ScrollY;
        const int expFirst = std::clamp(static_cast<int>(std::floor((clipMinY - startScreenY) / rowH)), 0, totalRows);
        const int expLast = std::clamp(static_cast<int>(std::ceil((clipMaxY - startScreenY) / rowH)), expFirst, totalRows);
        SHADOW_TEST_CHECK_MSG(r, gotStart == expFirst && gotEnd == expLast,
            std::format("got=[{},{}) exp=[{},{})", gotStart, gotEnd, expFirst, expLast));
        SHADOW_TEST_CHECK_NEAR(r, clipEndPosY - clipStartPosY, totalRows * rowH, 0.5f);
        SHADOW_TEST_CHECK(r, !sameLineAfter && singleCount == 1);
    }

    struct FontMeasureRecorder {
        Shadow::ShadowFont LastFont{};
        float LastScale = 0.f;
        bool LastNoSDF = false;
        Shadow::ShadowFont MarkerFont{};
        float MarkerScale = 0.f;
        bool MarkerNoSDF = false;
        bool SawMarker = false;
    };

    inline FontMeasureRecorder& GetFontMeasureRecorder() {
        static FontMeasureRecorder s_Rec;
        return s_Rec;
    }

    inline Shadow::Vec2 RecordFontMeasure(Shadow::ShadowFont f, float s, bool n, std::string_view sv) {
        auto& rec = GetFontMeasureRecorder();
        rec.LastFont = f;
        rec.LastScale = s;
        rec.LastNoSDF = n;
        if (sv == "(?)") {
            rec.MarkerFont = f;
            rec.MarkerScale = s;
            rec.MarkerNoSDF = n;
            rec.SawMarker = true;
        }
        return MockMeasureText(f, s, n, sv);
    }

    inline void Test_LayoutHelpMarkerPopupAndDisabled(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        auto& rec = GetFontMeasureRecorder();
        rec = {};
        sb.Ctx->TextSizeFn = &RecordFontMeasure;
        const Shadow::ShadowFont altFont(reinterpret_cast<void*>(static_cast<uintptr_t>(0x333)));

        bool tnDisabledOpen = false;
        Shadow::Vec2 tnC{}, hmC{}, rmbC{};
        bool rmbOk = false, mmbOk = false, oobOk = true;
        bool tdHovDef = true, tdHovAllow = false;

        auto drawFrame = [&](bool openPop, bool explicitSep) {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSize({ 420.f, 260.f }, Shadow::ShadowCond_Once);
            Shadow::Begin("MiscLayoutWin");

            Shadow::Button("L", { 40.f, 20.f });
            const float lMax = Shadow::GetItemRectMax().x;
            Shadow::SameLine(0.f, 24.f);
            Shadow::Button("R", { 40.f, 20.f });
            SHADOW_TEST_CHECK_NEAR(r, Shadow::GetItemRectMin().x - lMax, 24.f, 0.5f);
            rmbOk = Shadow::IsItemClicked(Shadow::ShadowMouseButton_Right);
            mmbOk = Shadow::IsItemClicked(Shadow::ShadowMouseButton_Middle);
            oobOk = Shadow::IsItemClicked(-1) || Shadow::IsItemClicked(Shadow::ShadowMouseButton_COUNT);
            { const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax(); rmbC = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f }; }

            Shadow::Spacing({ 12.f, 10.f });
            Shadow::BeginDisabled(true);
            tnDisabledOpen = Shadow::TreeNode("DisTree");
            { const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax(); tnC = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f }; }
            Shadow::TreePop();
            Shadow::EndDisabled();

            if (openPop) {
                Shadow::OpenPopup("SepPop");
                Shadow::SetNextWindowPos({ 60.f, 60.f });
            }
            if (Shadow::BeginPopup("SepPop")) {
                Shadow::Text("Short");
                Shadow::Separator();
                if (explicitSep) Shadow::Separator({ 240.f, 8.f });
                Shadow::PushFontNoSDF(altFont, 1.5f);
                Shadow::HelpMarker("Popup tip", "(?)", 140.f, false, {}, 1.2f);
                Shadow::PopFont();
                { const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax(); hmC = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f }; }
            }
            Shadow::EndPopup();
            Shadow::End();
            Shadow::Render();
            sb.AdvanceTime();
            };

        drawFrame(true, false);
        const float autoPopW = sb.Ctx->Windows[Shadow::GetID("SepPop")].Size.x;
        // HelpMarker 继承 NoSDF 与缩放倍数（避免被外层 PopFont -> UpdateItemHeight("A") 覆盖）
        SHADOW_TEST_CHECK(r, rec.SawMarker && rec.MarkerFont == altFont && rec.MarkerNoSDF);
        SHADOW_TEST_CHECK_NEAR(r, rec.MarkerScale, 1.8f, 1e-3f);
        SHADOW_TEST_CHECK(r, sb.Ctx->FontStack.empty());

        // 显式宽度 Separator 撑大弹窗，自动宽度不撑大
        drawFrame(false, true);
        const float expPopW = sb.Ctx->Windows[Shadow::GetID("SepPop")].Size.x;
        SHADOW_TEST_CHECK(r, expPopW > autoPopW && expPopW >= 240.f);

        // 悬停弹窗内 HelpMarker 显示 Tooltip 且不污染 PopupStack
        drawFrame(false, false);
        Shadow::AddMousePosEvent(hmC.x, hmC.y);
        drawFrame(false, false);
        SHADOW_TEST_CHECK(r, !sb.Ctx->TooltipDrawList.CmdBuffer.empty() && sb.Ctx->PopupStack.empty());
        Shadow::CloseCurrentPopup();

        // 禁用 TreeNode 不响应点击且 TextDisabled 尊重 AllowWhenDisabled
        sb.ClickAt(tnC); drawFrame(false, false); sb.ReleaseAt(tnC);
        SHADOW_TEST_CHECK(r, !tnDisabledOpen && sb.Ctx->TreeNodeStack == 0 && sb.Ctx->IndentX == 0.f);

        // 右键/中键 IsItemClicked 与越界 button 安全返回 false
        sb.ClickAt(rmbC, Shadow::ShadowMouseButton_Right); drawFrame(false, false); sb.ReleaseAt(rmbC, Shadow::ShadowMouseButton_Right);
        SHADOW_TEST_CHECK(r, rmbOk && !oobOk);
        sb.ClickAt(rmbC, Shadow::ShadowMouseButton_Middle); drawFrame(false, false); sb.ReleaseAt(rmbC, Shadow::ShadowMouseButton_Middle);
        SHADOW_TEST_CHECK(r, mmbOk);

        // 用 TextDisabled 矩形中心验证 AllowWhenDisabled
        Shadow::NewFrame();
        Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Always);
        Shadow::SetNextWindowSize({ 420.f, 260.f }, Shadow::ShadowCond_Always);
        Shadow::Begin("TDCheck");
        Shadow::TextDisabled("TD");
        const auto tdMn = Shadow::GetItemRectMin(), tdMx = Shadow::GetItemRectMax();
        Shadow::End();
        Shadow::Render();
        Shadow::AddMousePosEvent((tdMn.x + tdMx.x) * 0.5f, (tdMn.y + tdMx.y) * 0.5f);
        Shadow::NewFrame();
        Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Always);
        Shadow::SetNextWindowSize({ 420.f, 260.f }, Shadow::ShadowCond_Always);
        Shadow::Begin("TDCheck");
        Shadow::TextDisabled("TD");
        tdHovDef = Shadow::IsItemHovered(Shadow::ShadowHoveredFlags_DelayNone);
        tdHovAllow = Shadow::IsItemHovered(Shadow::ShadowHoveredFlags_DelayNone | Shadow::ShadowHoveredFlags_AllowWhenDisabled);
        Shadow::End();
        Shadow::Render();
        SHADOW_TEST_CHECK(r, !tdHovDef && tdHovAllow);
    }

    inline void Test_FrameLifecycleActiveIdAndRenderClear(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        // Render() 清空瞬时输入，保留按住状态
        Shadow::AddMouseButtonEvent(Shadow::ShadowMouseButton_Left, true);
        Shadow::AddMouseButtonEvent(Shadow::ShadowMouseButton_Right, true);
        Shadow::AddMouseButtonEvent(Shadow::ShadowMouseButton_Middle, true);
        Shadow::AddMouseWheelEvent(2.5f);
        Shadow::AddKeyEvent(Shadow::ShadowKey_A, true);
        Shadow::AddInputCharacter('Z');

        Shadow::NewFrame();
        Shadow::Render();
        SHADOW_TEST_CHECK(r, !sb.Ctx->MouseClicked && !sb.Ctx->RightMouseClicked && !sb.Ctx->MiddleMouseClicked);
        SHADOW_TEST_CHECK(r, !sb.Ctx->KeyPressed[Shadow::ShadowKey_A] && sb.Ctx->InputChars.empty() && sb.Ctx->MouseWheel == 0.f);
        SHADOW_TEST_CHECK(r, sb.Ctx->MouseDown && sb.Ctx->RightMouseDown && sb.Ctx->MiddleMouseDown && sb.Ctx->KeyStates[Shadow::ShadowKey_A]);

        // 释放全部按键后空闲帧 ActiveId 自动归零
        Shadow::AddMouseButtonEvent(Shadow::ShadowMouseButton_Left, false);
        Shadow::AddMouseButtonEvent(Shadow::ShadowMouseButton_Right, false);
        Shadow::AddMouseButtonEvent(Shadow::ShadowMouseButton_Middle, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_A, false);
        sb.Ctx->ActiveId = 0x555;
        Shadow::NewFrame();
        SHADOW_TEST_CHECK(r, sb.Ctx->ActiveId == 0);
        Shadow::Render();

        // 任一持续状态存在时 ActiveId 应保留
        int dummyKey = 0;
        sb.Ctx->ActiveId = 0x666;
        sb.Ctx->RightMouseDown = true;
        Shadow::NewFrame();
        SHADOW_TEST_CHECK(r, sb.Ctx->ActiveId == 0x666);
        sb.Ctx->RightMouseDown = false;
        sb.Ctx->AssigningHotkey = &dummyKey;
        Shadow::NewFrame();
        SHADOW_TEST_CHECK(r, sb.Ctx->ActiveId == 0x666);
        sb.Ctx->AssigningHotkey = nullptr;
        sb.Ctx->ActiveInputId = 0x777;
        Shadow::NewFrame();
        SHADOW_TEST_CHECK(r, sb.Ctx->ActiveId == 0x666);
        sb.Ctx->ActiveInputId = 0;
        Shadow::NewFrame();
        SHADOW_TEST_CHECK(r, sb.Ctx->ActiveId == 0);

        // 全部栈平衡时 CheckAndDrawErrors 不应输出任何 ERROR 文本
        sb.Ctx->BackgroundDrawList.Clear();
        Shadow::CheckAndDrawErrors();
        bool sawErr = false;
        for (const auto& cmd : sb.Ctx->BackgroundDrawList.CmdBuffer) {
            if (cmd.type == Shadow::ShadowDrawCmdType::Text && cmd.text.starts_with("ERROR:")) sawErr = true;
        }
        SHADOW_TEST_CHECK(r, !sawErr);
    }

    inline std::vector<TestEntry>& GetTests() {
        static std::vector<TestEntry> s_Tests = {
            { "Core", "HashString",                   &Test_HashString,                         TestScope::Single },
            { "Core", "UTF8 Roundtrip",               &Test_UTF8Roundtrip,                      TestScope::Single },
            { "Core", "UTF8 Cursor Nav",              &Test_UTF8Nav,                            TestScope::Single },
            { "Core", "UTF8 Width Search",            &Test_UTF8WidthSearch,                    TestScope::Single },
            { "Core", "UTF16 Surrogate Pair",         &Test_InputCharUTF16Surrogate,            TestScope::Single },
            { "Core", "FilterInputCodepoint",         &Test_FilterInputCodepoint,               TestScope::Single },
            { "Core", "Color RGB/HSV",                &Test_ColorHSV,                           TestScope::Single },
            { "Core", "Geometry Rounding",            &Test_GeometryMath,                       TestScope::Single },
            { "Core", "Rounded Geometry Helpers",     &Test_RoundedGeometryHelpers,             TestScope::Single },
            { "Core", "Bezier Tessellation",          &Test_BezierTessellation,                 TestScope::Single },
            { "Core", "ClipRect Math",                &Test_ClipRectMath,                       TestScope::Single },
            { "Core", "ClipText & PixelClip",         &Test_ClipTextAndPixelClip,               TestScope::Matrix },
            { "Core", "ClipText All Branches",        &Test_ClipTextAllBranches,                TestScope::Matrix },
            { "Core", "ClipRect & State Stacks",      &Test_ClipAndStacks,                      TestScope::Single },
            { "Core", "Style & Alpha Stacks",         &Test_StyleAndAlphaStacks,                TestScope::Single },
            { "Core", "Themes & All StyleVars",       &Test_AllThemesAndStyleVarRoundtrip,      TestScope::Single },
            { "Core", "ParseLabel & ID Overloads",    &Test_ParseLabelAndIDOverloads,           TestScope::Single },
            { "Core", "Null Context Safety",          &Test_NullContextSafety,                  TestScope::Single },
            { "Core", "DrawList Commands",            &Test_DrawListCmds,                       TestScope::Single },
            { "Core", "DrawList Primitives & Stacks", &Test_DrawListPrimitivesAndStacks,        TestScope::Single },
            { "Core", "DrawList Extra Edge Cases",    &Test_DrawListExtraEdgeCases,             TestScope::Single },
            { "Core", "Render DrawData Order",        &Test_RenderDrawDataOrder,                TestScope::Single },
            { "Core", "Polyline & Polygon Rules",     &Test_PolylineAndPolygonRules,            TestScope::Single },
            { "Core", "Basic Widgets Behavior",       &Test_BasicWidgetsBehavior,               TestScope::Matrix },
            { "Core", "HelpMarker Wrap & Tooltip",    &Test_HelpMarkerAutoWrapAndTooltip,       TestScope::Matrix },
            { "Core", "TextWrapped Extreme Cases",    &Test_TextWrappedExtremeCases,            TestScope::Matrix },
            { "Core", "Hotkey Modes",                 &Test_HotkeyModes,                        TestScope::Single },
            { "Core", "HotKey Capture & ModePopup",   &Test_HotKeyCaptureAndModePopup,          TestScope::Matrix },
            { "Core", "HotKey Extra Coverage",        &Test_HotKeyExtraCoverage,                TestScope::Matrix },
            { "Core", "KeyRepeat Pulse",              &Test_KeyRepeat,                          TestScope::Single },
            { "Core", "InputText Ops",                &Test_InputTextOps,                       TestScope::Matrix },
            { "Core", "InputText Modes",              &Test_InputTextModes,                     TestScope::Matrix },
            { "Core", "InputText Editing & Scroll",   &Test_InputTextEditingAndScroll,          TestScope::Matrix },
            { "Core", "InputText UTF8 Del & AutoSel", &Test_InputTextUtf8DeleteAndAutoSelect,   TestScope::Matrix },
            { "Core", "InputFloat Modes",             &Test_InputFloatModes,                    TestScope::Matrix },
            { "Core", "IsItemHovered Delays",         &Test_IsItemHoveredDelays,                TestScope::Matrix },
            { "Core", "IsItemHovered All Flags",      &Test_HoveredFlagsAll,                    TestScope::Matrix },
            { "Core", "Item Lifecycle & Visibility",  &Test_ItemLifecycleAndVisibility,         TestScope::Matrix },
            { "Core", "Layout SameLine/Indent/Wrap",  &Test_LayoutSameLineIndentWrap,           TestScope::Matrix },
            { "Core", "ListClipper Accuracy",         &Test_ListClipperAccuracy,                TestScope::Matrix },
            { "Core", "ListBox Scroll & Nesting",     &Test_ListBoxScrollAndNesting,            TestScope::Matrix },
            { "Core", "ListBox Extra Edge Cases",     &Test_ListBoxExtraEdgeCases,              TestScope::Matrix },
            { "Core", "TreeNode States",              &Test_TreeNodeStates,                     TestScope::Matrix },
            { "Core", "TreeNode Inactive & Nesting",  &Test_TreeNodeInactiveTabAndNesting,      TestScope::Matrix },
            { "Core", "Tooltip Isolation & Cache",    &Test_TooltipIsolationAndCache,           TestScope::Matrix },
            { "Core", "EndPopup Backpatch",           &Test_EndPopupBackpatch,                  TestScope::Matrix },
            { "Core", "Popup Rounding & Compaction",  &Test_PopupRoundingAndTextCompaction,     TestScope::Matrix },
            { "Core", "Popup Occlusion & Drag",       &Test_PopupOcclusionAndTopmostDrag,       TestScope::Matrix },
            { "Core", "Window Z-Order & Drag",        &Test_WindowZOrderAndDrag,                TestScope::Matrix },
            { "Core", "Window Cond & Flags",          &Test_WindowCondAndFlags,                 TestScope::Matrix },
            { "Core", "Window Scroll & Scrollbar",    &Test_WindowScrollAndScrollbar,           TestScope::Matrix },
            { "Core", "Window Occlusion & DragLock",  &Test_WindowOcclusionAndDragExclusivity,  TestScope::Matrix },
            { "Core", "Window Reopen & ResizeShrink", &Test_WindowReopenStaleDragAndResizeShrink, TestScope::Matrix },
            { "Core", "ResetDragStates All",          &Test_ResetDragStatesAll,                 TestScope::Single },
            { "Core", "ResizeGrip & Constraints",     &Test_WindowResizeGripAndConstraints,     TestScope::Matrix },
            { "Core", "MenuBar & Menu Behavior",      &Test_MenuBarAndMenuBehavior,             TestScope::Matrix },
            { "Core", "MenuBar Edge Cases",           &Test_MenuBarEdgeCases,                   TestScope::Matrix },
            { "Core", "TabBar Reorder",               &Test_TabBarReorder,                      TestScope::Matrix },
            { "Core", "TabBar Scroll & Pinning",      &Test_TabBarScrollAndPinning,             TestScope::Matrix },
            { "Core", "TabBar Extra Edge Cases",      &Test_TabBarExtraEdgeCases,               TestScope::Matrix },
            { "Core", "Slider Interaction & Input",   &Test_SliderInteractionAndInput,          TestScope::Matrix },
            { "Core", "Slider Extra Modes & Hover",   &Test_SliderExtraModesAndHover,           TestScope::Matrix },
            { "Core", "Combo Behavior",               &Test_ComboBehavior,                      TestScope::Matrix },
            { "Core", "Combo Extra & Offscreen",      &Test_ComboExtraModesAndOffscreen,        TestScope::Matrix },
            { "Core", "ColorPicker Interaction",      &Test_ColorPickerInteraction,             TestScope::Matrix },
            { "Core", "ColorPicker Extra & LiveHex",  &Test_ColorPickerExtraModesAndHexLive,    TestScope::Matrix },
            { "Core", "Nested Popup ClickMiddle",     &Test_NestedPopupClickMiddle,             TestScope::Matrix },
            { "Core", "Window NoMouseInputs",         &Test_WindowNoMouseInputs,                TestScope::Matrix },
            { "Core", "Context Isolation & Errors",   &Test_ContextIsolationAndErrors,          TestScope::Single },
            { "Core", "CheckAndDrawErrors All",       &Test_CheckAndDrawErrorsAllStacks,        TestScope::Single },
            { "Core", "Failed Report Formatting",     &Test_FailedTestsClipboardReport,         TestScope::Single },
            { "Reg",  "MenuBar Hover Switch",         &Test_Reg_MenuBarSwitch,                  TestScope::Matrix },
            { "Reg",  "MenuBar Submenu RightAlign",   &Test_Reg_MenuBarSubmenuRightAlignBackpatch, TestScope::Matrix },
            { "Reg",  "Multi TabBar Width",           &Test_Reg_MultiTabBarWidth,               TestScope::Matrix },
            { "Reg",  "Nested TabBar Isolation",      &Test_Reg_NestedTabBar,                   TestScope::Matrix },
            { "Reg",  "Dual TabBar Scroll Drag",      &Test_Reg_DualTabBarScrollDrag,           TestScope::Matrix },
            { "Reg",  "Popup ClickOutside",           &Test_Reg_PopupClickOutside,              TestScope::Matrix },
            { "Reg",  "Nested Popup Close",           &Test_Reg_NestedPopupClose,               TestScope::Matrix },
            { "Reg",  "Deep Nested Popup Stack",      &Test_Reg_DeepNestedPopupStack,           TestScope::Matrix },
            { "Reg",  "Popup Input Focus Steal",      &Test_Reg_PopupInputFocusSteal,           TestScope::Matrix },
            { "Reg",  "Slider Min == Max",            &Test_Reg_SliderMinEqMax,                 TestScope::Matrix },
            { "Reg",  "Slider Width Cache",           &Test_Reg_SliderWidthCache,               TestScope::Matrix },
            { "Reg",  "InputFloat Trailing Junk",     &Test_Reg_InputFloatTrailingJunk,         TestScope::Matrix },
            { "Reg",  "ToWString Malformed UTF8",     &Test_Reg_ToWStringMalformed,             TestScope::Single },
            { "Reg",  "TextWrapped Bounds",           &Test_Reg_TextWrappedBounds,              TestScope::Matrix },
            { "Reg",  "ColorPicker Hex 6-Char",       &Test_Reg_ColorPickerHex6,                TestScope::Single },
            { "Reg",  "Popup + Narrow ListBox",       &Test_Reg_PopupNarrowListBox,             TestScope::Matrix },
            { "Reg",  "Stack Balance",                &Test_Reg_StackBalance,                   TestScope::Matrix },
            { "Core", "UTF8 Edge & ToUTF8",           &Test_UTF8EdgeBoundariesAndToUTF8,        TestScope::Single },
            { "Core", "UTF8 Width MultiChunk",        &Test_UTF8WidthSearchMultiChunk,          TestScope::Single },
            { "Core", "Context Bindings & Callbacks", &Test_ContextBindingsAndCallbacks,        TestScope::Single },
            { "Core", "Bezier Error & MaxDepth",      &Test_BezierAdaptiveErrorAndDepth,        TestScope::Single },
            { "Core", "Polyline Sync & ReversedArc",  &Test_PolylineColorSyncAndReversedArcs,   TestScope::Single },
            { "Core", "Scroll & Cursor Queries",      &Test_ScrollAndCursorQueries,             TestScope::Matrix },
            { "Core", "Window Rounded & DragLock",    &Test_WindowRoundedChromeAndDragLock,     TestScope::Matrix },
            { "Core", "Popup Dismiss & Dual MenuBar", &Test_PopupOutsideDismissAndDualMenuBar,  TestScope::Matrix },
            { "Core", "InputText Pwd UTF8 & Align",   &Test_InputTextPasswordUtf8AndAlignment,  TestScope::Matrix },
            { "Core", "InputText Focus & FloatEdge",  &Test_InputTextFocusTransferAndFloatEdge, TestScope::Matrix },
            { "Core", "Widget ID Iso & Hex Edges",    &Test_WidgetIDIsolationAndColorHexEdges,  TestScope::Matrix },
            { "Core", "TabBar DynTab & ResizeClamp",  &Test_TabBarDynamicTabAndResizeClamp,     TestScope::Matrix },
            { "Core", "ListBox Popup & ScrollClip",   &Test_ListBoxPopupAndScrolledClipper,     TestScope::Matrix },
            { "Core", "Layout HelpMarker & Disabled", &Test_LayoutHelpMarkerPopupAndDisabled,   TestScope::Matrix },
            { "Core", "Frame ActiveId & RenderClear", &Test_FrameLifecycleActiveIdAndRenderClear, TestScope::Single },
        };
        return s_Tests;
    }

    inline void RunTestEntry(TestEntry& entry, Shadow::GuiContext* sharedCtx, int profileIdx = -1) {
        if (!entry.Fn) return;

        const auto t0 = std::chrono::steady_clock::now();
        uint32_t totalChecks = 0;
        uint32_t totalFailures = 0;
        uint32_t profileRuns = 0;
        std::string firstError;

        if (entry.Scope == TestScope::Single) {
            ScopedTestProfile sp(nullptr);
            TestRunner runner;
            entry.Fn(runner, sharedCtx);
            totalChecks = runner.Checks;
            totalFailures = runner.Failures;
            firstError = std::move(runner.FirstError);
            profileRuns = 1;
        }
        else {
            const auto& profiles = GetTestProfiles();
            const size_t beginIdx = (profileIdx >= 0 && static_cast<size_t>(profileIdx) < profiles.size())
                ? static_cast<size_t>(profileIdx)
                : 0;
            const size_t endIdx = (profileIdx >= 0 && static_cast<size_t>(profileIdx) < profiles.size())
                ? (beginIdx + 1)
                : profiles.size();

            for (size_t i = beginIdx; i < endIdx; ++i) {
                const auto& profile = profiles[i];
                if (profile.FontMode == FontMetricMode::Host && (!sharedCtx || !sharedCtx->TextSizeFn || !sharedCtx->DefaultFont)) {
                    continue;
                }
                ScopedTestProfile sp(&profile);
                TestRunner runner;
                entry.Fn(runner, sharedCtx);
                totalChecks += runner.Checks;
                totalFailures += runner.Failures;
                ++profileRuns;
                if (runner.Failures > 0 && firstError.empty()) {
                    firstError = std::format("[{}] {}", profile.Name, runner.FirstError);
                }
            }
        }

        const auto t1 = std::chrono::steady_clock::now();
        entry.TimeMs = std::chrono::duration<double, std::milli>(t1 - t0).count();
        entry.Checks = totalChecks;
        entry.Failures = totalFailures;
        entry.LastError = std::move(firstError);
        entry.Status = (profileRuns == 0)
            ? TestStatus::NotRun
            : ((totalFailures == 0) ? TestStatus::Pass : TestStatus::Fail);
    }

    inline void RunAllTests(Shadow::GuiContext* sharedCtx, int profileIdx = -1) {
        for (auto& t : GetTests()) {
            RunTestEntry(t, sharedCtx, profileIdx);
        }
    }

    inline void ResetAllTests() {
        for (auto& t : GetTests()) {
            t.Status = TestStatus::NotRun;
            t.Checks = 0;
            t.Failures = 0;
            t.TimeMs = 0.0;
            t.LastError.clear();
        }
    }

    inline size_t CopyFailedTestsToClipboard() {
        const auto& tests = GetTests();
        std::string report = FormatFailedTestsReport(tests);
        if (report.empty()) {
            return 0;
        }
        size_t failedCount = 0;
        for (const auto& t : tests) {
            if (t.Status == TestStatus::Fail) {
                ++failedCount;
            }
        }
        Shadow::SetClipboardText(report);
        return failedCount;
    }

    // 3. 测试面板状态
    struct TestState {
        // Test runner UI
        bool AutoRanOnce = false;
        int TestFilter = 0; // 0=All, 1=Fail, 2=Pass
        int TestProfileIdx = 0; // 0=All Profiles, 1..N=Specific profile
        int SelectedTest = -1;
        int LastCopiedFailedCount = -1;
        double LastCopiedTime = -10.0;

        // Auxiliary windows
        bool ShowFlagsWindow = false;
        bool ShowDualTabRepro = false;
        bool ShowBgFgOverlay = false;

        // Widgets tab
        bool CheckA = true;
        bool CheckB = false;
        bool SwitchA = true;
        bool SwitchB = false;
        bool MenuCheck = true;
        bool SelectableFlags[4] = { true, false, false, false };
        int ButtonClicks = 0;
        int ImageBtnClicks = 0;

        std::string TextDefault = "Hello Shadow";
        std::string TextCustom = "Hello 中文 😀";
        int CustomInputTextFlags = Shadow::ShadowInputTextFlags_None;

        float InputFDefault = 12.345f;
        float InputFCustom = 0.0f;
        int CustomInputFloatFlags = Shadow::ShadowInputTextFlags_None;

        float SliderDefault = 0.5f;
        float SliderCustom = 25.0f;
        int CustomSliderFlags = Shadow::ShadowSliderFlags_None;

        int ComboDefaultIdx = 1;
        int ComboCustomIdx = 0;
        int CustomComboFlags = Shadow::ShadowComboFlags_None;
        std::vector<std::string> ComboItems = { "Alpha", "Beta", "Gamma", "Delta" };

        Shadow::Color ColorDefault = { 0.25f, 0.65f, 1.0f, 0.85f };
        Shadow::Color ColorCustom = { 0.2f, 0.9f, 0.5f, 0.5f };
        int CustomColorPickerFlags = Shadow::ShadowColorPickerFlags_None;

        int HotkeyDefault = Shadow::ShadowKey_F5;
        bool HotkeyDefaultActive = false;
        Shadow::HotkeyMode HotkeyDefaultMode = Shadow::HotkeyMode::ToggleOn;
        int HotkeyCustom = Shadow::ShadowKey_V;
        bool HotkeyCustomActive = false;
        Shadow::HotkeyMode HotkeyCustomMode = Shadow::HotkeyMode::HoldOn;
        int CustomHotkeyFlags = Shadow::ShadowHotkeyFlags_None;

        // Layout tab
        bool DisableBlock = true;
        int CustomTreeNodeFlags = Shadow::ShadowTreeNodeFlags_None;
        int CustomTabBarFlags = Shadow::ShadowTabBarFlags_None;
        int ListSelected = 0;
        int ClipperItemCount = 10000;
        bool ClipperAutoHeight = false;

        // Style tab
        int ThemeIdx = 0;
        float TestAlpha = 1.0f;
        float TestGlobalGamma = 1.0f;
        float TestGamma = 1.0f;
        bool UseOutline = false;
        bool UsePixelSnap = false;
        float WrapWidth = 220.f;
        float CustomFontScale = 1.0f;

        // Window flags test window
        int CustomWindowFlags = Shadow::ShadowWindowFlags_None;
        int TitleAlign = 0; // 0=L, 1=C, 2=R

        // DrawList tab
        bool DrawAnimate = true;
        float DrawRounding = 8.f;
        int DrawCornerFlags = Shadow::ShadowDrawFlags_RoundCornersAll;

        // Inspector tab
        int LastItemClickCount[3] = { 0, 0, 0 };
        std::string ClipCache;
        Shadow::ShadowFont AltFont{};
        Shadow::GuiContext* DefaultLogoCtx = nullptr;
        Shadow::ShadowTexture DefaultLogoTex{};
        bool DefaultLogoLoadTried = false;
    };

    inline TestState& GetState() {
        static TestState s_State;
        return s_State;
    }

    inline void ApplyTheme(int idx) {
        switch (idx) {
        case 0: Shadow::StyleColorsOcean(); break;
        case 1: Shadow::StyleColorsAmethyst(); break;
        case 2: Shadow::StyleColorsDark(); break;
        case 3: Shadow::StyleColorsGrey(); break;
        default: break;
        }
    }

    inline Shadow::ShadowTexture ResolveTestTexture(TestState& st, Shadow::GuiContext* ctx, Shadow::ShadowTexture userTexture) {
        if (userTexture) {
            return userTexture;
        }
        if (st.DefaultLogoCtx != ctx) {
            st.DefaultLogoCtx = ctx;
            st.DefaultLogoTex = {};
            st.DefaultLogoLoadTried = false;
        }
        if (!st.DefaultLogoLoadTried && ctx && ctx->LoadTextureFromBufferCallback) {
            st.DefaultLogoLoadTried = true;
            st.DefaultLogoTex = Shadow::LoadTextureFromBuffer(
                Shadow_Titlebar::Logo,
                sizeof(Shadow_Titlebar::Logo)
            );
        }
        return st.DefaultLogoTex;
    }

    // 信息面板语义色板与复选下拉框组件
    namespace Palette {
        constexpr Shadow::Color Section = { 0.45f, 0.78f, 1.00f, 1.00f }; // 分节标题
        constexpr Shadow::Color Label = { 0.56f, 0.63f, 0.72f, 1.00f }; // 字段名
        constexpr Shadow::Color Value = { 0.93f, 0.96f, 1.00f, 1.00f }; // 主数值
        constexpr Shadow::Color Muted = { 0.40f, 0.46f, 0.54f, 1.00f }; // 零值/空闲/未激活
        constexpr Shadow::Color Accent = { 1.00f, 0.80f, 0.32f, 1.00f }; // 活跃ID/高亮数值
        constexpr Shadow::Color Ok = { 0.35f, 0.95f, 0.45f, 1.00f }; // 正常/通过/true
        constexpr Shadow::Color Warn = { 1.00f, 0.68f, 0.25f, 1.00f }; // 警告
        constexpr Shadow::Color Error = { 1.00f, 0.35f, 0.35f, 1.00f }; // 错误/失败/负栈
    }

    struct FlagOption {
        const char* Name;
        int Flag;
    };

    inline const char* GetMouseCursorName(Shadow::ShadowMouseCursor c) noexcept {
        switch (c) {
        case Shadow::ShadowMouseCursor_None:       return "None";
        case Shadow::ShadowMouseCursor_Arrow:      return "Arrow";
        case Shadow::ShadowMouseCursor_TextInput:  return "TextInput";
        case Shadow::ShadowMouseCursor_ResizeAll:  return "ResizeAll";
        case Shadow::ShadowMouseCursor_ResizeNS:   return "ResizeNS";
        case Shadow::ShadowMouseCursor_ResizeEW:   return "ResizeEW";
        case Shadow::ShadowMouseCursor_ResizeNESW: return "ResizeNESW";
        case Shadow::ShadowMouseCursor_ResizeNWSE: return "ResizeNWSE";
        case Shadow::ShadowMouseCursor_Hand:       return "Hand";
        case Shadow::ShadowMouseCursor_NotAllowed: return "NotAllowed";
        default:                                   return "Unknown";
        }
    }

    inline void DrawSectionHeader(std::string_view title) {
        Shadow::Spacing({ 0.f, 2.f });
        Shadow::TextColored(Palette::Section, title);
        Shadow::Separator();
    }

    inline void DrawKV(std::string_view key, std::string_view value, float valueOffsetX, Shadow::Color valColor = Palette::Value) {
        Shadow::TextColored(Palette::Label, key);
        Shadow::SameLine(valueOffsetX);
        Shadow::TextColored(valColor, value);
    }

    inline void DrawKVInline(std::string_view key, std::string_view value, float keyOffsetX, float valOffsetX, Shadow::Color valColor = Palette::Value) {
        if (keyOffsetX > 0.f) {
            Shadow::SameLine(keyOffsetX);
        }
        Shadow::TextColored(Palette::Label, key);
        Shadow::SameLine(valOffsetX);
        Shadow::TextColored(valColor, value);
    }

    inline void DrawStackCell(std::string_view name, int64_t value, float keyOffsetX, float valOffsetX) {
        const Shadow::Color col = (value < 0) ? Palette::Error : (value > 0 ? Palette::Accent : Palette::Muted);
        DrawKVInline(name, std::to_string(value), keyOffsetX, valOffsetX, col);
    }

    inline void DrawFlagsDropdown(std::string_view label, int* flags, const std::vector<FlagOption>& options) {
        Shadow::GuiContext* ctx = Shadow::GetCurrentContext();
        if (!ctx || !ctx->InActiveTab || !flags) return;

        Shadow::PushID(label);

        int activeCount = 0;
        for (const auto& opt : options) {
            if ((*flags & opt.Flag) != 0) ++activeCount;
        }

        const auto& st = Shadow::GetStyle();
        const float itemH = ctx->ItemHeight;
        const float triSize = itemH * st.ComboArrowSizeRatio;
        const std::string displayText = std::format("{} ({}/{})", label, activeCount, options.size());
        const float btnW = Shadow::MeasureTextSize(displayText).x + st.FramePadding.x * 3.f + triSize;
        const Shadow::Vec2 btnPos = Shadow::GetCursorScreenPos();

        if (Shadow::Button("##Trigger", { btnW, itemH })) {
            if (Shadow::IsPopupOpen("##FlagsPopup")) {
                Shadow::CloseCurrentPopup();
            }
            else {
                Shadow::OpenPopup("##FlagsPopup");
                Shadow::SetNextWindowPos({ btnPos.x, btnPos.y + itemH + 2.f });
            }
            ctx->MouseClicked = false;
        }

        if (Shadow::IsItemVisible()) {
            const Shadow::Vec2 mn = Shadow::GetItemRectMin();
            const Shadow::Vec2 mx = Shadow::GetItemRectMax();
            auto* dl = Shadow::GetWindowDrawList();
            const Shadow::Color textCol = Shadow::GetColor(Shadow::GuiCol_Text);
            dl->AddText({ mn.x + st.FramePadding.x, mn.y + st.FramePadding.y }, textCol, displayText);

            const Shadow::Vec2 triPos = { mx.x - st.FramePadding.x - triSize, mn.y + (itemH - triSize) * 0.5f };
            dl->AddTriangleFilled(
                { triPos.x, triPos.y + triSize * 0.25f },
                { triPos.x + triSize, triPos.y + triSize * 0.25f },
                { triPos.x + triSize * 0.5f, triPos.y + triSize * 0.75f },
                textCol
            );
        }

        if (Shadow::BeginPopup("##FlagsPopup", Shadow::ShadowWindowFlags_NoMove)) {
            if (Shadow::Button("All")) {
                for (const auto& opt : options) {
                    *flags |= opt.Flag;
                }
            }
            Shadow::SameLine();
            if (Shadow::Button("Clear")) {
                *flags = 0;
            }
            Shadow::SameLine();
            Shadow::TextColored(Palette::Accent, std::format("0x{:X}", static_cast<unsigned int>(*flags)));

            float contentW = Shadow::MeasureTextSize("All").x + Shadow::MeasureTextSize("Clear").x
                + Shadow::MeasureTextSize("0xFFFF").x + st.FramePadding.x * 4.f + st.ItemSpacing.x * 2.f;
            for (const auto& opt : options) {
                contentW = std::max(contentW, itemH + st.LabelSpacing + Shadow::MeasureTextSize(opt.Name).x);
            }
            Shadow::Separator({ contentW, st.SeparatorHeight });

            for (const auto& opt : options) {
                bool checked = (*flags & opt.Flag) != 0;
                Shadow::Checkbox(opt.Name, &checked);
                if (checked) {
                    *flags |= opt.Flag;
                }
                else {
                    *flags &= ~opt.Flag;
                }
            }
        }
        Shadow::EndPopup();

        Shadow::PopID();
    }

    // 4. 分页渲染函数
    inline void DrawTab_Tests(TestState& st, Shadow::GuiContext* ctx) {
        uint32_t passed = 0, failed = 0, notRun = 0;
        auto& tests = GetTests();
        for (const auto& t : tests) {
            if (t.Status == TestStatus::Pass) ++passed;
            else if (t.Status == TestStatus::Fail) ++failed;
            else ++notRun;
        }

        static const std::vector<std::string> profileOptions = []() {
            std::vector<std::string> opts;
            opts.push_back("All Profiles");
            for (const auto& p : GetTestProfiles()) {
                opts.push_back(p.Name);
            }
            return opts;
            }();

        if (Shadow::Button("Run All")) {
            RunAllTests(ctx, st.TestProfileIdx - 1);
            st.LastCopiedFailedCount = -1;
        }
        Shadow::SameLine();
        if (Shadow::Button("Reset")) {
            ResetAllTests();
            st.LastCopiedFailedCount = -1;
        }
        Shadow::SameLine();
        Shadow::BeginDisabled(failed == 0);
        if (Shadow::Button("Copy Failed")) {
            const size_t copied = CopyFailedTestsToClipboard();
            st.LastCopiedFailedCount = static_cast<int>(copied);
            st.LastCopiedTime = ctx->RealTimeSeconds;
        }
        Shadow::EndDisabled();
        Shadow::SameLine();
        Shadow::Combo("##Filter", &st.TestFilter, { "All", "Fail", "Pass" }, Shadow::ShadowComboFlags_NoText | Shadow::ShadowComboFlags_FitText | Shadow::ShadowComboFlags_NoRightAlign);
        Shadow::SameLine();
        Shadow::Combo("##Profile", &st.TestProfileIdx, profileOptions, Shadow::ShadowComboFlags_NoText | Shadow::ShadowComboFlags_FitText | Shadow::ShadowComboFlags_NoRightAlign);
        Shadow::SameLine();
        Shadow::TextColored(
            failed > 0 ? Palette::Error : Palette::Ok,
            std::format("P:{} F:{} N:{}", passed, failed, notRun)
        );
        if (st.LastCopiedFailedCount > 0 && (ctx->RealTimeSeconds - st.LastCopiedTime) < 2.0) {
            Shadow::SameLine();
            Shadow::TextColored(Palette::Ok, std::format("Copied {}", st.LastCopiedFailedCount));
        }

        Shadow::Separator();

        if (Shadow::BeginListBox("##TestList", { 0.f, 240.f })) {
            for (size_t i = 0; i < tests.size(); ++i) {
                auto& t = tests[i];
                if (st.TestFilter == 1 && t.Status != TestStatus::Fail) continue;
                if (st.TestFilter == 2 && t.Status != TestStatus::Pass) continue;

                const char* tag = (t.Status == TestStatus::Pass) ? "[PASS]" : (t.Status == TestStatus::Fail ? "[FAIL]" : "[ -- ]");
                const std::string row = std::format("{} [{}] {} ({} chk, {:.2f}ms)##t{}", tag, t.Category, t.Name, t.Checks, t.TimeMs, i);

                Shadow::Color col = Shadow::GetStyle().Colors[Shadow::GuiCol_Text];
                if (t.Status == TestStatus::Pass) col = Palette::Ok;
                else if (t.Status == TestStatus::Fail) col = Palette::Error;

                Shadow::PushStyleColor(Shadow::GuiCol_Text, col);
                bool sel = (st.SelectedTest == static_cast<int>(i));
                if (Shadow::Selectable(row, &sel)) {
                    st.SelectedTest = static_cast<int>(i);
                    RunTestEntry(t, ctx, st.TestProfileIdx - 1);
                }
                Shadow::PopStyleColor();
            }
        }
        Shadow::EndListBox();

        if (st.SelectedTest >= 0 && st.SelectedTest < static_cast<int>(tests.size())) {
            const auto& t = tests[static_cast<size_t>(st.SelectedTest)];
            DrawSectionHeader("Selected Test");

            const char* statusText = (t.Status == TestStatus::Pass) ? "PASS" : (t.Status == TestStatus::Fail ? "FAIL" : "NOT RUN");
            const Shadow::Color statusCol = (t.Status == TestStatus::Pass) ? Palette::Ok : (t.Status == TestStatus::Fail ? Palette::Error : Palette::Muted);
            const float availW = std::max(360.f, Shadow::GetWindowSize().x - Shadow::GetRightMargin() * 2.f);
            const float col2X = std::max(240.f, availW * 0.52f);
            const float lblW = Shadow::MeasureTextSize("Category:").x + 12.f;

            DrawKV("Name:", t.Name, lblW, Palette::Value);
            DrawKVInline("Status:", statusText, col2X, col2X + lblW, statusCol);

            DrawKV("Category:", t.Category, lblW, Palette::Section);
            DrawKVInline("Checks:", std::format("{} ({} fail)", t.Checks, t.Failures), col2X, col2X + lblW, t.Failures > 0 ? Palette::Error : Palette::Value);

            DrawKV("Time:", std::format("{:.3f} ms", t.TimeMs), lblW, Palette::Value);
            DrawKVInline("Scope:", t.Scope == TestScope::Matrix ? "Matrix" : "Single", col2X, col2X + lblW, Palette::Muted);

            if (t.Status == TestStatus::Fail && !t.LastError.empty()) {
                Shadow::Spacing({ 0.f, 2.f });
                Shadow::TextColored(Palette::Label, "Error:");
                Shadow::TextWrapped(Palette::Error, t.LastError);
            }
        }

        Shadow::Separator();
        Shadow::Checkbox("Window Flags Demo", &st.ShowFlagsWindow);
        Shadow::SameLine();
        Shadow::Checkbox("Dual TabBar Repro", &st.ShowDualTabRepro);
        Shadow::SameLine();
        Shadow::Checkbox("Bg/Fg Overlay", &st.ShowBgFgOverlay);
    }

    inline void DrawTab_Widgets(TestState& st, Shadow::ShadowTexture testTex) {
        static const std::vector<FlagOption> kInputTextFlags = {
            { "CharsDecimal",       Shadow::ShadowInputTextFlags_CharsDecimal },
            { "CharsHexadecimal",   Shadow::ShadowInputTextFlags_CharsHexadecimal },
            { "CharsScientific",    Shadow::ShadowInputTextFlags_CharsScientific },
            { "CharsUppercase",     Shadow::ShadowInputTextFlags_CharsUppercase },
            { "CharsNoBlank",       Shadow::ShadowInputTextFlags_CharsNoBlank },
            { "EscapeClearsAll",    Shadow::ShadowInputTextFlags_EscapeClearsAll },
            { "ReadOnly",           Shadow::ShadowInputTextFlags_ReadOnly },
            { "Password",           Shadow::ShadowInputTextFlags_Password },
            { "AutoSelectAll",      Shadow::ShadowInputTextFlags_AutoSelectAll },
            { "ParseEmptyRefVal",   Shadow::ShadowInputTextFlags_ParseEmptyRefVal },
            { "DisplayEmptyRefVal", Shadow::ShadowInputTextFlags_DisplayEmptyRefVal },
            { "NoName",             Shadow::ShadowInputTextFlags_NoName },
            { "AlignCenter",        Shadow::ShadowInputTextFlags_AlignCenter },
        };
        static const std::vector<FlagOption> kSliderFlags = {
            { "NoText",       Shadow::ShadowSliderFlags_NoText },
            { "NoRightAlign", Shadow::ShadowSliderFlags_NoRightAlign },
        };
        static const std::vector<FlagOption> kComboFlags = {
            { "NoText",       Shadow::ShadowComboFlags_NoText },
            { "NoRightAlign", Shadow::ShadowComboFlags_NoRightAlign },
            { "FitText",      Shadow::ShadowComboFlags_FitText },
        };
        static const std::vector<FlagOption> kColorPickerFlags = {
            { "NoText",       Shadow::ShadowColorPickerFlags_NoText },
            { "NoRightAlign", Shadow::ShadowColorPickerFlags_NoRightAlign },
        };
        static const std::vector<FlagOption> kHotkeyFlags = {
            { "NoText",         Shadow::ShadowHotkeyFlags_NoText },
            { "NoRightAlign",   Shadow::ShadowHotkeyFlags_NoRightAlign },
            { "NoStateDisplay", Shadow::ShadowHotkeyFlags_NoStateDisplay },
        };

        if (Shadow::TreeNode("Text & HelpMarker", Shadow::ShadowTreeNodeFlags_DefaultOpen | Shadow::ShadowTreeNodeFlags_Framed)) {
            Shadow::Text("Text");
            Shadow::SameLine();
            Shadow::TextDisabled("TextDisabled");
            Shadow::SameLine();
            Shadow::TextColored({ 0.35f, 0.85f, 1.f, 1.f }, "TextColored");
            Shadow::HelpMarker("Default overload");
            Shadow::HelpMarker("Custom marker & wrap", "[i]", 160.f, false, {}, 1.0f);
            Shadow::HelpMarker("NoWrap overload", "[!]", 160.f, Shadow::ShadowFont{}, 1.0f, true);
            Shadow::HelpMarker("Wrap-first overload", 150.f, "(?)");
            Shadow::TextWrapped({ 0.85f, 0.9f, 1.f, 1.f }, "TextWrapped line 1.\nLongTokenWithoutSpaces_0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789");
        }
        Shadow::TreePop();

        if (Shadow::TreeNode("Buttons & Images", Shadow::ShadowTreeNodeFlags_DefaultOpen | Shadow::ShadowTreeNodeFlags_Framed)) {
            if (Shadow::Button("Button")) ++st.ButtonClicks;
            Shadow::SameLine();
            if (Shadow::Button("Sized##btn", { 120.f, 28.f })) ++st.ButtonClicks;
            Shadow::SameLine();
            Shadow::Text(std::format("Clicks: {}", st.ButtonClicks));
            if (testTex) {
                Shadow::Image(testTex, { 96.f, 28.f });
                Shadow::SameLine();
                if (Shadow::ImageButton("##ImgBtn", testTex, { 96.f, 28.f })) ++st.ImageBtnClicks;
                Shadow::SameLine();
                Shadow::Text(std::format("ImgClicks: {}", st.ImageBtnClicks));
            }
            else {
                Shadow::TextDisabled("Pass ShadowTexture to ShowTestWindow() to preview Image/ImageButton.");
            }
        }
        Shadow::TreePop();

        if (Shadow::TreeNode("Toggle & Selectable", Shadow::ShadowTreeNodeFlags_DefaultOpen | Shadow::ShadowTreeNodeFlags_Framed)) {
            Shadow::Checkbox("Checkbox A", &st.CheckA);
            Shadow::SameLine();
            Shadow::Checkbox("Checkbox B", &st.CheckB);
            Shadow::Switch("Switch A", &st.SwitchA);
            Shadow::SameLine();
            Shadow::Switch("Switch B", &st.SwitchB);
            for (int i = 0; i < 4; ++i) {
                const std::string lbl = std::format("Selectable {}", i);
                Shadow::Selectable(lbl, &st.SelectableFlags[i]);
            }
            Shadow::Selectable("Selectable (bool copy)", true, { 180.f, 0.f });
        }
        Shadow::TreePop();

        if (Shadow::TreeNode("InputText & InputFloat", Shadow::ShadowTreeNodeFlags_Framed)) {
            Shadow::InputText("Default##IT", st.TextDefault);
            DrawFlagsDropdown("InputText Flags", &st.CustomInputTextFlags, kInputTextFlags);
            Shadow::InputTextWithHint("Custom##IT", "type here...", st.TextCustom, st.CustomInputTextFlags);

            Shadow::Separator();

            Shadow::InputFloat("Default##IF", &st.InputFDefault);
            DrawFlagsDropdown("InputFloat Flags", &st.CustomInputFloatFlags, kInputTextFlags);
            Shadow::InputFloat("Custom##IF", &st.InputFCustom, 0.f, 0.f, "{:.3f}", st.CustomInputFloatFlags);
        }
        Shadow::TreePop();

        if (Shadow::TreeNode("Slider", Shadow::ShadowTreeNodeFlags_Framed)) {
            Shadow::Slider("Default##SL", &st.SliderDefault, 0.f, 1.f);
            DrawFlagsDropdown("Slider Flags", &st.CustomSliderFlags, kSliderFlags);
            Shadow::Slider("Custom##SL", &st.SliderCustom, 0.f, 100.f, 0.5f, st.CustomSliderFlags);
        }
        Shadow::TreePop();

        if (Shadow::TreeNode("Combo", Shadow::ShadowTreeNodeFlags_Framed)) {
            Shadow::Combo("Default##CB", &st.ComboDefaultIdx, st.ComboItems);
            DrawFlagsDropdown("Combo Flags", &st.CustomComboFlags, kComboFlags);
            Shadow::Combo("Custom##CB", &st.ComboCustomIdx, st.ComboItems, st.CustomComboFlags);
        }
        Shadow::TreePop();

        if (Shadow::TreeNode("ColorPicker", Shadow::ShadowTreeNodeFlags_Framed)) {
            Shadow::ColorPicker("Default##CP", &st.ColorDefault);
            DrawFlagsDropdown("ColorPicker Flags", &st.CustomColorPickerFlags, kColorPickerFlags);
            Shadow::ColorPicker("Custom##CP", &st.ColorCustom, st.CustomColorPickerFlags);
        }
        Shadow::TreePop();

        if (Shadow::TreeNode("HotKey", Shadow::ShadowTreeNodeFlags_Framed)) {
            Shadow::HotKey("Default##HK", &st.HotkeyDefault, &st.HotkeyDefaultActive, &st.HotkeyDefaultMode);
            DrawFlagsDropdown("HotKey Flags", &st.CustomHotkeyFlags, kHotkeyFlags);
            Shadow::HotKey("Custom##HK", &st.HotkeyCustom, &st.HotkeyCustomActive, &st.HotkeyCustomMode, st.CustomHotkeyFlags);
        }
        Shadow::TreePop();
    }

    inline void DrawTab_Layout(TestState& st) {
        static const std::vector<FlagOption> kTreeNodeFlags = {
            { "DefaultOpen", Shadow::ShadowTreeNodeFlags_DefaultOpen },
            { "Framed",      Shadow::ShadowTreeNodeFlags_Framed },
            { "FitText",     Shadow::ShadowTreeNodeFlags_FitText },
            { "NoIndent",    Shadow::ShadowTreeNodeFlags_NoIndent },
        };
        static const std::vector<FlagOption> kTabBarFlags = {
            { "Reorderable",         Shadow::ShadowTabBarFlags_Reorderable },
            { "FittingPolicyScroll", Shadow::ShadowTabBarFlags_FittingPolicyScroll },
            { "NoScrollbar",         Shadow::ShadowTabBarFlags_NoScrollbar },
        };

        if (Shadow::TreeNode("Spacing / Indent / SameLine", Shadow::ShadowTreeNodeFlags_DefaultOpen | Shadow::ShadowTreeNodeFlags_Framed)) {
            Shadow::Button("A");
            Shadow::SameLine();
            Shadow::Button("B (+default)");
            Shadow::SameLine(220.f);
            Shadow::Button("C (@220)");
            Shadow::Spacing({ 0.f, 6.f });
            Shadow::Indent();
            Shadow::Text("Indented");
            Shadow::Unindent();
            Shadow::Separator();
            Shadow::Separator({ 160.f, 8.f });
            Shadow::Dummy({ 40.f, 12.f });
            Shadow::NewLine();
            Shadow::Checkbox("Disable Block", &st.DisableBlock);
            Shadow::BeginDisabled(st.DisableBlock);
            Shadow::Button("Disabled Button");
            Shadow::SameLine();
            Shadow::Checkbox("Disabled Check", &st.CheckA);
            Shadow::EndDisabled();
        }
        Shadow::TreePop();

        if (Shadow::TreeNode("TreeNode Flags", Shadow::ShadowTreeNodeFlags_Framed)) {
            if (Shadow::TreeNode("Default##TN")) {
                Shadow::Text("Inside Default TreeNode");
            }
            Shadow::TreePop();

            DrawFlagsDropdown("TreeNode Flags", &st.CustomTreeNodeFlags, kTreeNodeFlags);
            if (Shadow::TreeNode("Custom##TN", st.CustomTreeNodeFlags)) {
                Shadow::Text("Inside Custom TreeNode");
            }
            Shadow::TreePop();
        }
        Shadow::TreePop();

        if (Shadow::TreeNode("ListBox & ListClipper", Shadow::ShadowTreeNodeFlags_Framed)) {
            Shadow::Checkbox("Auto Measure Height (-1)", &st.ClipperAutoHeight);
            if (Shadow::BeginListBox("10k Items", { 0.f, 140.f })) {
                Shadow::ListClipper clipper;
                clipper.Begin(st.ClipperItemCount, st.ClipperAutoHeight ? -1.f : (Shadow::GetCurrentContext()->ItemHeight + Shadow::GetStyle().ItemSpacing.y));
                while (clipper.Step()) {
                    for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i) {
                        bool sel = (st.ListSelected == i);
                        const std::string lbl = std::format("Row #{:05d}", i);
                        if (Shadow::Selectable(lbl, &sel)) {
                            st.ListSelected = i;
                        }
                    }
                }
            }
            Shadow::EndListBox();
        }
        Shadow::TreePop();

        if (Shadow::TreeNode("Popups (Nested + Controls)", Shadow::ShadowTreeNodeFlags_Framed)) {
            if (Shadow::Button("Open Outer Popup")) {
                Shadow::OpenPopup("OuterTestPopup");
            }
            if (Shadow::BeginPopup("OuterTestPopup")) {
                Shadow::Text("Outer Popup");
                Shadow::Combo("ComboInPop", &st.ComboDefaultIdx, st.ComboItems);
                Shadow::ColorPicker("ColorInPop", &st.ColorDefault);
                Shadow::HotKey("HkInPop", &st.HotkeyDefault, &st.HotkeyDefaultActive, &st.HotkeyDefaultMode);
                if (Shadow::BeginListBox("##NarrowInPop", { 140.f, 70.f })) {
                    Shadow::Text("VERY_LONG_CLIPPED_TEXT_0123456789_0123456789_0123456789");
                }
                Shadow::EndListBox();
                if (Shadow::Button("Open Child")) {
                    Shadow::OpenPopup("ChildTestPopup");
                }
                if (Shadow::BeginPopup("ChildTestPopup")) {
                    Shadow::Text("Child Popup");
                    if (Shadow::Button("Close Child")) {
                        Shadow::CloseCurrentPopup();
                    }
                }
                Shadow::EndPopup();
            }
            Shadow::EndPopup();
        }
        Shadow::TreePop();

        if (Shadow::TreeNode("Nested TabBars", Shadow::ShadowTreeNodeFlags_Framed)) {
            if (Shadow::BeginTabBar("SubTB_Default")) {
                for (int i = 0; i < 3; ++i) {
                    const std::string lbl = std::format("Default_{}", i);
                    if (Shadow::BeginTabItem(lbl)) {
                        Shadow::Text(std::format("Active default tab {}", i));
                    }
                    Shadow::EndTabItem();
                }
                Shadow::EndTabBar();
            }

            DrawFlagsDropdown("TabBar Flags", &st.CustomTabBarFlags, kTabBarFlags);
            if (Shadow::BeginTabBar("SubTB_Custom", st.CustomTabBarFlags)) {
                for (int i = 0; i < 8; ++i) {
                    const std::string lbl = std::format("CustomTab_{}", i);
                    if (Shadow::BeginTabItem(lbl)) {
                        Shadow::Text(std::format("Active custom tab {}", i));
                    }
                    Shadow::EndTabItem();
                }
                Shadow::EndTabBar();
            }
        }
        Shadow::TreePop();

        if (Shadow::TreeNode("PushClipRect Demo", Shadow::ShadowTreeNodeFlags_Framed)) {
            const Shadow::Vec2 p = Shadow::GetCursorScreenPos();
            Shadow::PushClipRect(p, { p.x + 120.f, p.y + 40.f });
            Shadow::GetWindowDrawList()->AddRectFilled(p, { 120.f, 40.f }, { 0.1f, 0.2f, 0.35f, 0.6f });
            Shadow::Text("Clipped to 120x40 area: 0123456789ABCDEF");
            Shadow::PopClipRect();
            Shadow::Dummy({ 120.f, 20.f });
        }
        Shadow::TreePop();
    }

    inline void DrawTab_Style(TestState& st, Shadow::GuiContext* ctx) {
        auto& style = Shadow::GetStyle();
        if (Shadow::Combo("Theme", &st.ThemeIdx, { "Ocean", "Amethyst", "Dark", "Grey" })) {
            ApplyTheme(st.ThemeIdx);
        }

        Shadow::Slider("Alpha", &st.TestAlpha, 0.2f, 1.0f, 0.01f);
        Shadow::Slider("Global Gamma", &st.TestGlobalGamma, 0.1f, 5.f, 0.01f);
        Shadow::Slider("WindowPadding X", &style.WindowPadding.x, 0.f, 32.f, 1.f);
        Shadow::Slider("FramePadding X", &style.FramePadding.x, 0.f, 20.f, 1.f);
        Shadow::Slider("ItemSpacing Y", &style.ItemSpacing.y, 0.f, 20.f, 1.f);
        Shadow::Slider("ScrollbarSize", &style.ScrollbarSize, 4.f, 24.f, 1.f);
        Shadow::Slider("ResizeGripSize", &style.ResizeGripSize, 8.f, 32.f, 1.f);
        Shadow::Slider("IndentSpacing", &style.IndentSpacing, 4.f, 40.f, 1.f);
        Shadow::Slider("FontScaleDpi", &style.FontScaleDpi, 0.5f, 2.0f, 0.05f);

        Shadow::Separator();
        Shadow::Slider("WindowRounding", &style.WindowRounding, 0.f, 24.f, 1.f);
        Shadow::Slider("ChildRounding", &style.ChildRounding, 0.f, 20.f, 1.f);
        Shadow::Slider("PopupRounding", &style.PopupRounding, 0.f, 20.f, 1.f);
        Shadow::Slider("FrameRounding", &style.FrameRounding, 0.f, 16.f, 1.f);
        Shadow::Slider("ScrollbarRounding", &style.ScrollbarRounding, 0.f, 12.f, 1.f);
        Shadow::Slider("GrabRounding", &style.GrabRounding, 0.f, 12.f, 1.f);
        Shadow::Slider("TabRounding", &style.TabRounding, 0.f, 16.f, 1.f);

        Shadow::Separator();
        Shadow::Slider("Gamma", &st.TestGamma, 0.4f, 2.6f, 0.05f);
        Shadow::Checkbox("TextOutline", &st.UseOutline);
        Shadow::SameLine();
        Shadow::Checkbox("TextPixelSnap", &st.UsePixelSnap);
        Shadow::Slider("WrapWidth", &st.WrapWidth, 60.f, 400.f, 5.f);

        Shadow::PushGamma(Shadow::GetCurrentGamma() * st.TestGamma);
        if (st.UseOutline) Shadow::PushTextOutline(Shadow::Color{ 0.f, 0.f, 0.f, 1.f });
        Shadow::PushTextPixelSnap(st.UsePixelSnap);
        Shadow::PushTextWrapPos(st.WrapWidth);
        Shadow::TextWrapped({ 1.f, 0.85f, 0.35f, 1.f }, "Preview: Gamma / Outline / PixelSnap / WrapPos active.");
        Shadow::PopTextWrapPos();
        Shadow::PopTextPixelSnap();
        if (st.UseOutline) Shadow::PopTextOutline();
        Shadow::PopGamma();

        bool pxClip = ctx->BackendSupportsTextPixelClipping;
        Shadow::Checkbox("BackendSupportsTextPixelClipping", &pxClip);
        if (pxClip != ctx->BackendSupportsTextPixelClipping) {
            Shadow::SetBackendSupportsTextPixelClipping(pxClip);
        }

        if (ctx->DefaultFont) {
            Shadow::Slider("FontScale", &st.CustomFontScale, 0.6f, 1.8f, 0.05f);
            Shadow::PushFont(ctx->DefaultFont, st.CustomFontScale);
            Shadow::Text("PushFont scaled sample");
            Shadow::PopFont();
            Shadow::PushFontNoSDF(ctx->DefaultFont, st.CustomFontScale);
            Shadow::Text("PushFontNoSDF sample");
            Shadow::PopFont();
        }
    }

    inline void DrawTab_DrawList(TestState& st, Shadow::GuiContext* ctx, Shadow::ShadowTexture testTex) {
        Shadow::Checkbox("Animate", &st.DrawAnimate);
        Shadow::SameLine();
        Shadow::Slider("Rounding", &st.DrawRounding, 0.f, 24.f, 1.f, Shadow::ShadowSliderFlags_NoRightAlign);
        static const std::vector<FlagOption> kCornerFlags = {
                    { "TopLeft",     Shadow::ShadowDrawFlags_RoundCornersTopLeft },
                    { "TopRight",    Shadow::ShadowDrawFlags_RoundCornersTopRight },
                    { "BottomLeft",  Shadow::ShadowDrawFlags_RoundCornersBottomLeft },
                    { "BottomRight", Shadow::ShadowDrawFlags_RoundCornersBottomRight },
                    { "None",        Shadow::ShadowDrawFlags_RoundCornersNone },
        };
        DrawFlagsDropdown("CornerFlags", &st.DrawCornerFlags, kCornerFlags);
        const Shadow::ShadowDrawFlags cf = st.DrawCornerFlags;

        const Shadow::Vec2 origin = Shadow::GetCursorScreenPos();
        const Shadow::Vec2 size = { 460.f, 260.f };
        auto* dl = Shadow::GetWindowDrawList();
        Shadow::Dummy(size);

        Shadow::PushClipRect(origin, { origin.x + size.x, origin.y + size.y });
        dl->AddRectFilled(origin, size, { 0.03f, 0.05f, 0.08f, 0.9f }, 6.f);
        dl->AddGrid(origin, size, 24.f, { 0.15f, 0.22f, 0.30f, 0.35f }, 1.f);

        const float phase = st.DrawAnimate ? static_cast<float>(ctx->RealTimeSeconds) : 0.0f;

        // Rect / RectFilled
        dl->AddRectFilled({ origin.x + 16.f, origin.y + 16.f }, { 84.f, 52.f }, { 0.12f, 0.45f, 0.85f, 0.85f }, st.DrawRounding, cf);
        dl->AddRect({ origin.x + 16.f, origin.y + 16.f }, { 84.f, 52.f }, { 0.8f, 0.9f, 1.f, 1.f }, 2.f, st.DrawRounding, cf);

        // ChannelsSplit: 后画的填充显示在先画的线条下方
        dl->ChannelsSplit(2);
        dl->SetChannel(1);
        dl->AddLine({ origin.x + 120.f, origin.y + 20.f }, { origin.x + 200.f, origin.y + 68.f }, { 1.f, 1.f, 1.f, 1.f }, 2.f);
        dl->SetChannel(0);
        dl->AddCircleFilled({ origin.x + 160.f, origin.y + 44.f }, 24.f, { 0.85f, 0.25f, 0.3f, 0.9f });
        dl->ChannelsMerge();

        // Circle / Arc / ArcFilled / PieFilled
        const float a0 = phase;
        dl->AddCircle({ origin.x + 250.f, origin.y + 44.f }, 22.f, { 0.3f, 0.9f, 0.6f, 1.f }, 0, 2.f);
        dl->AddArc({ origin.x + 310.f, origin.y + 44.f }, 22.f, a0, a0 + 2.2f, { 1.f, 0.8f, 0.2f, 1.f }, 3.f);
        dl->AddArcFilled({ origin.x + 370.f, origin.y + 44.f }, 12.f, 22.f, a0, a0 + 3.6f, { 0.55f, 0.45f, 1.f, 0.95f }, 0, Shadow::ShadowDrawFlags_RoundCaps);
        dl->AddPieFilled({ origin.x + 425.f, origin.y + 44.f }, 22.f, 0.f, 4.2f, { 0.2f, 0.8f, 0.9f, 0.85f });

        // Bezier Cubic & Quadratic
        const float bob = std::sin(phase * 2.f) * 28.f;
        dl->AddBezierCubic(
            { origin.x + 20.f, origin.y + 130.f },
            { origin.x + 80.f, origin.y + 80.f + bob },
            { origin.x + 150.f, origin.y + 180.f - bob },
            { origin.x + 210.f, origin.y + 130.f },
            { 1.f, 0.55f, 0.2f, 1.f }, 2.5f
        );
        dl->AddBezierQuadratic(
            { origin.x + 230.f, origin.y + 150.f },
            { origin.x + 300.f, origin.y + 85.f + bob },
            { origin.x + 370.f, origin.y + 150.f },
            { 0.3f, 0.95f, 0.5f, 1.f }, 2.5f
        );

        // Polyline (per-vertex colors)
        const std::array<Shadow::Vec2, 4> polyPts = {
            Shadow::Vec2{ origin.x + 20.f, origin.y + 190.f },
            Shadow::Vec2{ origin.x + 80.f, origin.y + 235.f },
            Shadow::Vec2{ origin.x + 140.f, origin.y + 190.f },
            Shadow::Vec2{ origin.x + 200.f, origin.y + 235.f }
        };
        const std::array<Shadow::Color, 4> polyCols = {
            Shadow::Color{ 1.f, 0.2f, 0.2f, 1.f },
            Shadow::Color{ 1.f, 0.9f, 0.2f, 1.f },
            Shadow::Color{ 0.2f, 1.f, 0.4f, 1.f },
            Shadow::Color{ 0.2f, 0.6f, 1.f, 1.f }
        };
        dl->AddPolyline(polyPts.data(), polyCols.data(), 4, 3.f);

        // Triangle / Convex / Concave Star
        dl->AddTriangle({ origin.x + 230.f, origin.y + 235.f }, { origin.x + 255.f, origin.y + 185.f }, { origin.x + 280.f, origin.y + 235.f }, { 1.f, 1.f, 1.f, 1.f }, 2.f);
        dl->AddTriangleFilled({ origin.x + 292.f, origin.y + 235.f }, { origin.x + 317.f, origin.y + 185.f }, { origin.x + 342.f, origin.y + 235.f }, { 0.95f, 0.6f, 0.15f, 0.9f });

        std::array<Shadow::Vec2, 10> star;
        const Shadow::Vec2 sc = { origin.x + 382.f, origin.y + 210.f };
        for (int i = 0; i < 10; ++i) {
            const float rad = (i % 2 == 0) ? 26.f : 11.f;
            const float ang = phase + static_cast<float>(i) * (Shadow::SHADOW_TWO_PI / 10.f);
            star[static_cast<size_t>(i)] = { sc.x + std::cos(ang) * rad, sc.y + std::sin(ang) * rad };
        }
        dl->AddConcavePolyFilled(star.data(), 10, { 0.9f, 0.35f, 0.85f, 0.9f });

        // Rounded clip helper & resize grip helper
        Shadow::DrawRectFilledClippedToRoundedRect(dl, { origin.x + 416.f, origin.y + 178.f }, { 34.f, 16.f }, { origin.x + 416.f, origin.y + 178.f }, { 34.f, 60.f }, 10.f, { 0.25f, 0.5f, 0.9f, 0.9f });
        Shadow::DrawResizeGripFilled(dl, { origin.x + size.x - 18.f, origin.y + size.y - 18.f }, size, 18.f, 6.f, { 0.6f, 0.75f, 0.95f, 0.85f });

        if (testTex) {
            dl->AddTexture({ origin.x + 392.f, origin.y + 100.f }, { 56.f, 20.f }, { 1.f, 1.f, 1.f, 0.9f }, testTex);
        }

        if (ctx->DefaultFont) {
            dl->AddText(ctx->DefaultFont, 1.0f, { 0.f, 0.f, 0.f, 0.8f }, { 0.f, 0.f, 0.f, 1.f }, { origin.x + 16.f, origin.y + 80.f }, { 1.f, 1.f, 1.f, 1.f }, "Outline/Shadow", true, false);
        }

        Shadow::PopClipRect();
    }

    inline void DrawTab_Inspector(TestState& st, Shadow::GuiContext* ctx) {
        size_t totalCmds = 0;
        if (auto* dd = Shadow::GetDrawData()) {
            for (auto* cl : dd->CmdLists) {
                if (cl) totalCmds += cl->CmdBuffer.size();
            }
        }

        const float availW = std::max(420.f, Shadow::GetWindowSize().x - Shadow::GetRightMargin() * 2.f);
        const float col2X = std::max(240.f, availW * 0.50f);
        const float kvLblW = Shadow::MeasureTextSize("HoveredWin:").x + 12.f;

        auto fmtId = [](size_t id) -> std::string {
            return (id != 0) ? std::format("0x{:X}", id) : "None";
            };
        auto idColor = [](size_t id) -> Shadow::Color {
            return (id != 0) ? Palette::Accent : Palette::Muted;
            };

        DrawSectionHeader("Timing & Input");
        const double fps = (ctx->DeltaTime > 1e-6) ? (1.0 / ctx->DeltaTime) : 0.0;
        const Shadow::Color fpsCol = (fps >= 55.0) ? Palette::Ok : (fps >= 30.0 ? Palette::Warn : Palette::Error);

        DrawKV("Frame:", std::format("{}", ctx->FrameCount), kvLblW, Palette::Value);
        DrawKVInline("Time:", std::format("{:.2f} s", ctx->RealTimeSeconds), col2X, col2X + kvLblW, Palette::Value);

        DrawKV("dt:", std::format("{:.4f} s ({:.2f} ms)", ctx->DeltaTime, ctx->DeltaTime * 1000.0), kvLblW, Palette::Value);
        DrawKVInline("FPS:", std::format("{:.1f}", fps), col2X, col2X + kvLblW, fpsCol);

        DrawKV("Display:", std::format("{:.0f} x {:.0f}", ctx->IO.DisplaySize.x, ctx->IO.DisplaySize.y), kvLblW, Palette::Value);
        DrawKVInline("Mouse:", std::format("({:.1f}, {:.1f})", ctx->MousePos.x, ctx->MousePos.y), col2X, col2X + kvLblW, Palette::Value);

        DrawKV("Wheel:", std::format("{:.2f}", ctx->MouseWheel), kvLblW, std::abs(ctx->MouseWheel) > 1e-4f ? Palette::Accent : Palette::Muted);
        DrawKVInline("Cursor:", GetMouseCursorName(ctx->MouseCursor), col2X, col2X + kvLblW, Palette::Value);

        DrawSectionHeader("Focus & Context");
        DrawKV("HoveredWin:", fmtId(ctx->HoveredWindowId), kvLblW, idColor(ctx->HoveredWindowId));
        DrawKVInline("FocusedWin:", fmtId(ctx->FocusedWindowId), col2X, col2X + kvLblW, idColor(ctx->FocusedWindowId));

        DrawKV("ActiveId:", fmtId(ctx->ActiveId), kvLblW, idColor(ctx->ActiveId));
        DrawKVInline("InputId:", fmtId(ctx->ActiveInputId), col2X, col2X + kvLblW, idColor(ctx->ActiveInputId));

        DrawKV("Popups:", std::format("{}", ctx->ActivePopups.size()), kvLblW, ctx->ActivePopups.empty() ? Palette::Muted : Palette::Accent);
        DrawKVInline("Windows:", std::format("{}", ctx->Windows.size()), col2X, col2X + kvLblW, Palette::Value);

        DrawKV("Hotkeys:", std::format("{}", ctx->RegisteredHotkeyInfos.size()), kvLblW, Palette::Value);
        DrawKVInline("PrevCmds:", std::format("{}", totalCmds), col2X, col2X + kvLblW, Palette::Value);

        DrawSectionHeader("Stacks");
        const float sStep = std::max(115.f, availW * 0.25f);
        const float sLblW = Shadow::MeasureTextSize("StyleColor:").x + 6.f;

        DrawStackCell("Begin:", ctx->BeginStack, 0.f, sLblW);
        DrawStackCell("Popup:", static_cast<int64_t>(ctx->PopupStack.size()), sStep, sStep + sLblW);
        DrawStackCell("TabBar:", ctx->TabBarStack, sStep * 2.f, sStep * 2.f + sLblW);
        DrawStackCell("TabItem:", ctx->TabItemStack, sStep * 3.f, sStep * 3.f + sLblW);

        DrawStackCell("TreeNode:", ctx->TreeNodeStack, 0.f, sLblW);
        DrawStackCell("ListBox:", ctx->ListBoxStack, sStep, sStep + sLblW);
        DrawStackCell("MenuBar:", ctx->MenuBarStack, sStep * 2.f, sStep * 2.f + sLblW);
        DrawStackCell("Menu:", ctx->MenuStack, sStep * 3.f, sStep * 3.f + sLblW);

        DrawStackCell("Font:", static_cast<int64_t>(ctx->FontStack.size()), 0.f, sLblW);
        DrawStackCell("Clip:", static_cast<int64_t>(ctx->ClipStack.size()), sStep, sStep + sLblW);
        DrawStackCell("StyleVar:", static_cast<int64_t>(ctx->StyleVarStack.size()), sStep * 2.f, sStep * 2.f + sLblW);
        DrawStackCell("StyleColor:", static_cast<int64_t>(ctx->StyleColorStack.size()), sStep * 3.f, sStep * 3.f + sLblW);

        DrawStackCell("Disabled:", static_cast<int64_t>(ctx->DisabledStack.size()), 0.f, sLblW);
        DrawStackCell("Texture:", static_cast<int64_t>(ctx->TextureStack.size()), sStep, sStep + sLblW);
        DrawStackCell("Gamma:", static_cast<int64_t>(ctx->GammaStack.size()), sStep * 2.f, sStep * 2.f + sLblW);
        DrawStackCell("TextWrap:", static_cast<int64_t>(ctx->TextWrapPosStack.size()), sStep * 3.f, sStep * 3.f + sLblW);

        DrawSectionHeader("Item Probe & Clipboard");
        Shadow::Button("Item Probe");
        if (Shadow::IsItemClicked(Shadow::ShadowMouseButton_Left)) ++st.LastItemClickCount[0];
        if (Shadow::IsItemClicked(Shadow::ShadowMouseButton_Right)) ++st.LastItemClickCount[1];
        if (Shadow::IsItemClicked(Shadow::ShadowMouseButton_Middle)) ++st.LastItemClickCount[2];
        const bool hovShort = Shadow::IsItemHovered(Shadow::ShadowHoveredFlags_DelayShort);
        const bool hovNorm = Shadow::IsItemHovered(Shadow::ShadowHoveredFlags_DelayNormal);
        const Shadow::Vec2 mn = Shadow::GetItemRectMin();
        const Shadow::Vec2 mx = Shadow::GetItemRectMax();

        Shadow::SameLine();
        if (Shadow::Button("Copy Stamp")) {
            Shadow::SetClipboardText(std::format("Shadow Frame {}", ctx->FrameCount));
        }
        Shadow::SameLine();
        if (Shadow::Button("Paste")) {
            st.ClipCache = Shadow::GetClipboardText();
        }

        const float pStep = std::max(100.f, availW * 0.22f);
        const float pLblW = Shadow::MeasureTextSize("HovNorm:").x + 6.f;
        DrawKVInline("L:", std::to_string(st.LastItemClickCount[0]), 0.f, pLblW, st.LastItemClickCount[0] > 0 ? Palette::Accent : Palette::Muted);
        DrawKVInline("R:", std::to_string(st.LastItemClickCount[1]), pStep, pStep + pLblW, st.LastItemClickCount[1] > 0 ? Palette::Accent : Palette::Muted);
        DrawKVInline("M:", std::to_string(st.LastItemClickCount[2]), pStep * 2.f, pStep * 2.f + pLblW, st.LastItemClickCount[2] > 0 ? Palette::Accent : Palette::Muted);

        DrawKVInline("HovShort:", hovShort ? "true" : "false", 0.f, pLblW, hovShort ? Palette::Ok : Palette::Muted);
        DrawKVInline("HovNorm:", hovNorm ? "true" : "false", pStep, pStep + pLblW, hovNorm ? Palette::Ok : Palette::Muted);
        DrawKVInline("Rect:", std::format("[{:.0f},{:.0f}] -> [{:.0f},{:.0f}]", mn.x, mn.y, mx.x, mx.y), pStep * 2.f, pStep * 2.f + pLblW, Palette::Value);

        DrawKV("Clip:", st.ClipCache.empty() ? "<empty>" : st.ClipCache, pLblW, st.ClipCache.empty() ? Palette::Muted : Palette::Value);

        Shadow::Spacing({ 0.f, 2.f });
        if (Shadow::TreeNode("Windows", Shadow::ShadowTreeNodeFlags_DefaultOpen | Shadow::ShadowTreeNodeFlags_Framed)) {
            if (Shadow::BeginListBox("##WinList", { 0.f, 140.f })) {
                const float lbInnerW = std::max(320.f, Shadow::GetWindowSize().x - Shadow::GetRightMargin() * 2.f);
                const float cPos = lbInnerW * 0.36f;
                const float cSize = lbInnerW * 0.56f;
                const float cScr = lbInnerW * 0.74f;
                const float cFlag = lbInnerW * 0.90f;

                Shadow::TextColored(Palette::Label, "Name");
                Shadow::SameLine(cPos);  Shadow::TextColored(Palette::Label, "Pos");
                Shadow::SameLine(cSize); Shadow::TextColored(Palette::Label, "Size");
                Shadow::SameLine(cScr);  Shadow::TextColored(Palette::Label, "Scroll");
                Shadow::SameLine(cFlag); Shadow::TextColored(Palette::Label, "State");
                Shadow::Separator();

                for (size_t id : ctx->WindowDisplayOrder) {
                    const auto it = ctx->Windows.find(id);
                    if (it == ctx->Windows.end()) continue;
                    const auto& w = it->second;
                    const bool isFocused = (id == ctx->FocusedWindowId);
                    const bool isHovered = (id == ctx->HoveredWindowId);
                    const Shadow::Color nameCol = isFocused ? Palette::Accent : (isHovered ? Palette::Section : Palette::Value);

                    Shadow::TextColored(nameCol, w.Name);
                    Shadow::SameLine(cPos);
                    Shadow::TextColored(Palette::Value, std::format("{:.0f}, {:.0f}", w.Pos.x, w.Pos.y));
                    Shadow::SameLine(cSize);
                    Shadow::TextColored(Palette::Value, std::format("{:.0f} x {:.0f}", w.Size.x, w.Size.y));
                    Shadow::SameLine(cScr);
                    Shadow::TextColored(w.ScrollY > 0.f ? Palette::Accent : Palette::Muted, std::format("{:.0f} / {:.0f}", w.ScrollY, w.ContentHeight));
                    Shadow::SameLine(cFlag);
                    if (isFocused || isHovered) {
                        Shadow::TextColored(isFocused ? Palette::Ok : Palette::Section,
                            std::format("{}{}", isFocused ? "[F]" : "", isHovered ? "[H]" : ""));
                    }
                    else {
                        Shadow::TextColored(Palette::Muted, "-");
                    }
                }
            }
            Shadow::EndListBox();
        }
        Shadow::TreePop();
    }

    inline void DrawAuxWindows(TestState& st, Shadow::GuiContext* ctx) {
        if (st.ShowFlagsWindow) {
            static const std::vector<FlagOption> kWindowFlags = {
                { "NoResize",      Shadow::ShadowWindowFlags_NoResize },
                { "NoMove",        Shadow::ShadowWindowFlags_NoMove },
                { "NoScrollbar",   Shadow::ShadowWindowFlags_NoScrollbar },
                { "NoTitleBar",    Shadow::ShadowWindowFlags_NoTitleBar },
                { "NoMouseInputs", Shadow::ShadowWindowFlags_NoMouseInputs },
            };

            Shadow::ShadowWindowFlags wf = st.CustomWindowFlags;
            if (st.TitleAlign == 1) wf |= Shadow::ShadowWindowFlags_TextAlignCenter;
            else if (st.TitleAlign == 2) wf |= Shadow::ShadowWindowFlags_TextAlignRight;

            Shadow::SetNextWindowPos({ 680.f, 80.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSize({ 280.f, 220.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSizeConstraints({ 200.f, 150.f }, { 480.f, 400.f });
            if (Shadow::Begin("Window Flags Demo", wf)) {
                DrawFlagsDropdown("Window Flags", &st.CustomWindowFlags, kWindowFlags);
                Shadow::Combo("TitleAlign", &st.TitleAlign, { "Left", "Center", "Right" });
                if (Shadow::Button("Close")) st.ShowFlagsWindow = false;
            }
            Shadow::End();
        }

        if (st.ShowDualTabRepro) {
            Shadow::SetNextWindowPos({ 680.f, 320.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSize({ 240.f, 140.f }, Shadow::ShadowCond_Once);
            if (Shadow::Begin("DualTB Wide")) {
                if (Shadow::BeginTabBar("ReproWide", Shadow::ShadowTabBarFlags_FittingPolicyScroll)) {
                    for (int i = 0; i < 8; ++i) {
                        Shadow::BeginTabItem(std::format("WideTab_{}", i));
                        Shadow::EndTabItem();
                    }
                    Shadow::EndTabBar();
                }
            }
            Shadow::End();

            Shadow::SetNextWindowPos({ 680.f, 480.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSize({ 320.f, 120.f }, Shadow::ShadowCond_Once);
            if (Shadow::Begin("DualTB Narrow")) {
                if (Shadow::BeginTabBar("ReproNarrow", Shadow::ShadowTabBarFlags_FittingPolicyScroll)) {
                    Shadow::BeginTabItem("A");
                    Shadow::EndTabItem();
                    Shadow::BeginTabItem("B");
                    Shadow::EndTabItem();
                    Shadow::EndTabBar();
                }
            }
            Shadow::End();
        }

        if (st.ShowBgFgOverlay) {
            if (auto* bg = Shadow::GetBackgroundDrawList()) {
                bg->AddRect({ 8.f, 8.f }, { std::max(0.f, ctx->IO.DisplaySize.x - 16.f), std::max(0.f, ctx->IO.DisplaySize.y - 16.f) }, { 0.1f, 0.55f, 1.f, 0.35f }, 2.f, 0.f, Shadow::ShadowDrawFlags_RoundCornersNone);
            }
            if (auto* fg = Shadow::GetForegroundDrawList()) {
                fg->AddCircle({ ctx->MousePos.x, ctx->MousePos.y }, 10.f, { 1.f, 0.8f, 0.1f, 0.7f }, 16, 1.5f);
            }
        }
    }

    // 5. 入口
    inline void ShowTestWindow(bool* p_open = nullptr, Shadow::ShadowTexture testTexture = {}) {
        if (p_open && !*p_open) return;

        Shadow::GuiContext* ctx = Shadow::GetCurrentContext();
        if (!ctx) return;

        TestState& st = GetState();
        if (!st.AutoRanOnce) {
            st.AutoRanOnce = true;
            RunAllTests(ctx);
        }

        const Shadow::ShadowTexture effectiveTex = ResolveTestTexture(st, ctx, testTexture);

        const float outerAlpha = Shadow::GetStyle().Alpha;
        const bool pushedTestAlpha = (std::abs(st.TestAlpha - 1.0f) > 1e-4f);
        if (pushedTestAlpha) {
            Shadow::PushStyleVar(Shadow::GuiStyleVar_Alpha, outerAlpha * st.TestAlpha);
        }

        const float outerGamma = Shadow::GetCurrentGamma();
        const bool pushedTestGamma = (std::abs(st.TestGlobalGamma - 1.0f) > 1e-4f);
        if (pushedTestGamma) {
            Shadow::PushGamma(outerGamma * st.TestGlobalGamma);
        }

        Shadow::SetNextWindowPos({ 60.f, 60.f }, Shadow::ShadowCond_Once);
        Shadow::SetNextWindowSize({ 800.f, 640.f }, Shadow::ShadowCond_Once);

        if (Shadow::Begin("Shadow Test Engine", Shadow::ShadowWindowFlags_MenuBar)) {
            if (Shadow::BeginMenuBar()) {
                if (Shadow::BeginMenu("File")) {
                    if (Shadow::MenuItem("Run All", "F5")) RunAllTests(ctx, st.TestProfileIdx - 1);
                    if (Shadow::MenuItem("Reset Tests")) ResetAllTests();
                    Shadow::MenuItem("Check Option", "Ctrl+T", &st.MenuCheck);
                    Shadow::MenuItem("Disabled Item", "", nullptr, false);
                    if (Shadow::BeginMenu("Theme")) {
                        if (Shadow::MenuItem("Ocean")) { st.ThemeIdx = 0; ApplyTheme(0); }
                        if (Shadow::MenuItem("Amethyst")) { st.ThemeIdx = 1; ApplyTheme(1); }
                        if (Shadow::MenuItem("Dark")) { st.ThemeIdx = 2; ApplyTheme(2); }
                        if (Shadow::MenuItem("Grey")) { st.ThemeIdx = 3; ApplyTheme(3); }
                    }
                    Shadow::EndMenu();
                    if (p_open && Shadow::MenuItem("Close")) *p_open = false;
                }
                Shadow::EndMenu();

                if (Shadow::BeginMenu("View")) {
                    Shadow::MenuItem("Window Flags Demo", "", &st.ShowFlagsWindow);
                    Shadow::MenuItem("Dual TabBar Repro", "", &st.ShowDualTabRepro);
                    Shadow::MenuItem("Bg/Fg Overlay", "", &st.ShowBgFgOverlay);
                }
                Shadow::EndMenu();
            }
            Shadow::EndMenuBar();

            if (Shadow::BeginTabBar("MainTestTabs", Shadow::ShadowTabBarFlags_Reorderable | Shadow::ShadowTabBarFlags_FittingPolicyScroll)) {
                if (Shadow::BeginTabItem("Tests")) { DrawTab_Tests(st, ctx); }
                Shadow::EndTabItem();

                if (Shadow::BeginTabItem("Widgets")) { DrawTab_Widgets(st, effectiveTex); }
                Shadow::EndTabItem();

                if (Shadow::BeginTabItem("Layout")) { DrawTab_Layout(st); }
                Shadow::EndTabItem();

                if (Shadow::BeginTabItem("Style")) { DrawTab_Style(st, ctx); }
                Shadow::EndTabItem();

                if (Shadow::BeginTabItem("DrawList")) { DrawTab_DrawList(st, ctx, effectiveTex); }
                Shadow::EndTabItem();

                if (Shadow::BeginTabItem("Inspector")) { DrawTab_Inspector(st, ctx); }
                Shadow::EndTabItem();

                Shadow::EndTabBar();
            }
        }
        Shadow::End();

        DrawAuxWindows(st, ctx);

        if (pushedTestGamma) {
            Shadow::PopGamma();
        }
        if (pushedTestAlpha) {
            Shadow::PopStyleVar();
        }
    }
}