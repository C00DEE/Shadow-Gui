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
        // 确定性等宽测量桩：每个 UTF-8 码点按 8px * scale 计算，行高 16px * scale
        size_t chars = 0;
        size_t pos = 0;
        while (pos < text.size()) {
            size_t nextPos = pos;
            Shadow::DecodeUTF8Codepoint(text, pos, nextPos);
            pos = nextPos;
            ++chars;
        }
        const float s = (scale > 0.f) ? scale : 1.0f;
        return { static_cast<float>(chars) * 8.0f * s, 16.0f * s };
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
            // 保证无后端字体时也有确定性测量结果
            if (!Ctx->DefaultFont) {
                Ctx->DefaultFont = Shadow::ShadowFont(reinterpret_cast<void*>(static_cast<uintptr_t>(0x1)));
            }
            if (!Ctx->TextSizeFn) {
                Ctx->TextSizeFn = &MockMeasureText;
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
        SHADOW_TEST_CHECK(r, dl.CmdBuffer.size() > beforeRect + 4);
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
        const float titleBarH = std::max(st.TitleBarMinHeight, sb.Ctx->ItemHeight + st.TitleBarPaddingY);
        const float winW = std::max(360.f, st.WindowMinSize.x);
        const float winH = std::max(240.f, titleBarH + st.WindowPadding.y * 2.f + 3.f * (sb.Ctx->ItemHeight + st.ItemSpacing.y));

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

        Shadow::NewFrame();
        Shadow::SetNextWindowPos({ 20.f, 20.f });
        Shadow::SetNextWindowSize({ 300.f, 240.f });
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
        const float titleInsetBase = st.TitleBarTextOffsetX * 2.f + 20.f;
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
        const float pageBottomY = trackPos.y + trackSize.y - std::min(4.f, trackSize.y * 0.05f);
        sb.ClickAt({ trackPos.x + trackSize.x * 0.5f, pageBottomY });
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
        for (const auto& pt : { disBtnCenter, disChkCenter, disSwCenter, disSelCenter }) {
            sb.ClickAt(pt);
            drawFrame();
            sb.ReleaseAt(pt);
        }
        SHADOW_TEST_CHECK(r, !disBtnClick && !chk && !sw && !sel);
    }

    inline void Test_LayoutSameLineIndentWrap(TestRunner& r, Shadow::GuiContext* sharedCtx) {
        TestSandbox sb(sharedCtx);
        ScopedContext sc(sb.Ctx);

        Shadow::NewFrame();
        Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Once);
        Shadow::SetNextWindowSize({ 360.f, 260.f }, Shadow::ShadowCond_Once);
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
                    if (capture || toggleCenter.x == 0.f) {
                        const auto mn = Shadow::GetItemRectMin(), mx = Shadow::GetItemRectMax();
                        toggleCenter = { (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f };
                    }
                    Shadow::MenuItem("Disabled", "", nullptr, false);
                    if (capture || disCenter.x == 0.f) {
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
            Shadow::SetNextWindowSize({ winW, std::max(180.f, st.WindowMinSize.y) }, Shadow::ShadowCond_Once);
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
            Shadow::SetNextWindowSize({ 360.f, 240.f }, Shadow::ShadowCond_Once);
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
            Shadow::SetNextWindowSize({ 360.f, 240.f }, Shadow::ShadowCond_Once);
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
            Shadow::SetNextWindowSize({ 420.f, 260.f }, Shadow::ShadowCond_Once);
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
            Shadow::SetNextWindowSize({ std::max(420.f, st.WindowMinSize.x), std::max(220.f, st.WindowMinSize.y) }, Shadow::ShadowCond_Once);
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
            { "Core", "OkTest", nullptr, TestStatus::Pass, 3, 0, 0.12, "" },
            { "Reg",  "BadTest", nullptr, TestStatus::Fail, 5, 2, 1.25, "L42: a == b" },
            { "Core", "IdleTest", nullptr, TestStatus::NotRun, 0, 0, 0.0, "" }
        };
        const std::string report = FormatFailedTestsReport(fake);
        SHADOW_TEST_CHECK(r, report.find("BadTest") != std::string::npos);
        SHADOW_TEST_CHECK(r, report.find("L42: a == b") != std::string::npos);
        SHADOW_TEST_CHECK(r, report.find("OkTest") == std::string::npos);
        SHADOW_TEST_CHECK(r, report.find("IdleTest") == std::string::npos);

        std::vector<TestEntry> allPass = {
            { "Core", "OkTest", nullptr, TestStatus::Pass, 3, 0, 0.12, "" }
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
            (void)opened;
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
            Shadow::SetNextWindowSize({ 600.f, 480.f }, Shadow::ShadowCond_Once);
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

        // 5. 窗口滚动时：外层固定，内层随内容上移
        const float outerBaseY = outerOrigin.y;
        const float innerBaseY = innerOrigin.y;
        sb.Ctx->Windows[winId].ScrollY = 30.f;
        drawFrame();
        SHADOW_TEST_CHECK_NEAR(r, outerOrigin.y, outerBaseY, 0.5f);
        SHADOW_TEST_CHECK_NEAR(r, innerOrigin.y, innerBaseY - 30.f, 0.5f);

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
        SHADOW_TEST_CHECK_NEAR(r, sb.Ctx->Windows[winId].ScrollY, 30.f, 0.5f);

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
        SHADOW_TEST_CHECK_NEAR(r, sb.Ctx->Windows[winId].ScrollY, 30.f, 0.5f);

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

        auto drawFrame = [&]() {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSize({ wideWinW, std::max(180.f, st.WindowMinSize.y) }, Shadow::ShadowCond_Once);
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
            Shadow::SetNextWindowSize({ narrowWinW, std::max(180.f, st.WindowMinSize.y) }, Shadow::ShadowCond_Once);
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

    inline std::vector<TestEntry>& GetTests() {
        static std::vector<TestEntry> s_Tests = {
            { "Core", "HashString",                   &Test_HashString },
            { "Core", "UTF8 Roundtrip",               &Test_UTF8Roundtrip },
            { "Core", "UTF8 Cursor Nav",              &Test_UTF8Nav },
            { "Core", "UTF8 Width Search",            &Test_UTF8WidthSearch },
            { "Core", "UTF16 Surrogate Pair",         &Test_InputCharUTF16Surrogate },
            { "Core", "FilterInputCodepoint",         &Test_FilterInputCodepoint },
            { "Core", "Color RGB/HSV",                &Test_ColorHSV },
            { "Core", "Geometry Rounding",            &Test_GeometryMath },
            { "Core", "Rounded Geometry Helpers",     &Test_RoundedGeometryHelpers },
            { "Core", "Bezier Tessellation",          &Test_BezierTessellation },
            { "Core", "ClipRect Math",                &Test_ClipRectMath },
            { "Core", "ClipText & PixelClip",         &Test_ClipTextAndPixelClip },
            { "Core", "ClipRect & State Stacks",      &Test_ClipAndStacks },
            { "Core", "Style & Alpha Stacks",         &Test_StyleAndAlphaStacks },
            { "Core", "DrawList Commands",            &Test_DrawListCmds },
            { "Core", "DrawList Primitives & Stacks", &Test_DrawListPrimitivesAndStacks },
            { "Core", "Polyline & Polygon Rules",     &Test_PolylineAndPolygonRules },
            { "Core", "Hotkey Modes",                 &Test_HotkeyModes },
            { "Core", "HotKey Capture & ModePopup",   &Test_HotKeyCaptureAndModePopup },
            { "Core", "KeyRepeat Pulse",              &Test_KeyRepeat },
            { "Core", "InputText Ops",                &Test_InputTextOps },
            { "Core", "InputText Modes",              &Test_InputTextModes },
            { "Core", "InputText Editing & Scroll",   &Test_InputTextEditingAndScroll },
            { "Core", "IsItemHovered Delays",         &Test_IsItemHoveredDelays },
            { "Core", "Item Lifecycle & Visibility",  &Test_ItemLifecycleAndVisibility },
            { "Core", "Layout SameLine/Indent/Wrap",  &Test_LayoutSameLineIndentWrap },
            { "Core", "ListClipper Accuracy",         &Test_ListClipperAccuracy },
            { "Core", "ListBox Scroll & Nesting",     &Test_ListBoxScrollAndNesting },
            { "Core", "TreeNode States",              &Test_TreeNodeStates },
            { "Core", "Tooltip Isolation & Cache",    &Test_TooltipIsolationAndCache },
            { "Core", "EndPopup Backpatch",           &Test_EndPopupBackpatch },
            { "Core", "Popup Rounding & Compaction",  &Test_PopupRoundingAndTextCompaction },
            { "Core", "Window Z-Order & Drag",        &Test_WindowZOrderAndDrag },
            { "Core", "Window Cond & Flags",          &Test_WindowCondAndFlags },
            { "Core", "Window Scroll & Scrollbar",    &Test_WindowScrollAndScrollbar },
            { "Core", "Window Occlusion & DragLock",  &Test_WindowOcclusionAndDragExclusivity },
            { "Core", "ResizeGrip & Constraints",     &Test_WindowResizeGripAndConstraints },
            { "Core", "MenuBar & Menu Behavior",      &Test_MenuBarAndMenuBehavior },
            { "Core", "TabBar Reorder",               &Test_TabBarReorder },
            { "Core", "TabBar Scroll & Pinning",      &Test_TabBarScrollAndPinning },
            { "Core", "Slider Interaction & Input",   &Test_SliderInteractionAndInput },
            { "Core", "Combo Behavior",               &Test_ComboBehavior },
            { "Core", "ColorPicker Interaction",      &Test_ColorPickerInteraction },
            { "Core", "Nested Popup ClickMiddle",     &Test_NestedPopupClickMiddle },
            { "Core", "Window NoMouseInputs",         &Test_WindowNoMouseInputs },
            { "Core", "Context Isolation & Errors",   &Test_ContextIsolationAndErrors },
            { "Core", "Failed Report Formatting",     &Test_FailedTestsClipboardReport },
            { "Reg",  "MenuBar Hover Switch",         &Test_Reg_MenuBarSwitch },
            { "Reg",  "MenuBar Submenu RightAlign",   &Test_Reg_MenuBarSubmenuRightAlignBackpatch },
            { "Reg",  "Multi TabBar Width",           &Test_Reg_MultiTabBarWidth },
            { "Reg",  "Nested TabBar Isolation",      &Test_Reg_NestedTabBar },
            { "Reg",  "Dual TabBar Scroll Drag",      &Test_Reg_DualTabBarScrollDrag },
            { "Reg",  "Popup ClickOutside",           &Test_Reg_PopupClickOutside },
            { "Reg",  "Nested Popup Close",           &Test_Reg_NestedPopupClose },
            { "Reg",  "Deep Nested Popup Stack",      &Test_Reg_DeepNestedPopupStack },
            { "Reg",  "Popup Input Focus Steal",      &Test_Reg_PopupInputFocusSteal },
            { "Reg",  "Slider Min == Max",            &Test_Reg_SliderMinEqMax },
            { "Reg",  "Slider Width Cache",           &Test_Reg_SliderWidthCache },
            { "Reg",  "InputFloat Trailing Junk",     &Test_Reg_InputFloatTrailingJunk },
            { "Reg",  "ToWString Malformed UTF8",     &Test_Reg_ToWStringMalformed },
            { "Reg",  "TextWrapped Bounds",           &Test_Reg_TextWrappedBounds },
            { "Reg",  "ColorPicker Hex 6-Char",       &Test_Reg_ColorPickerHex6 },
            { "Reg",  "Popup + Narrow ListBox",       &Test_Reg_PopupNarrowListBox },
            { "Reg",  "Stack Balance",                &Test_Reg_StackBalance },
        };
        return s_Tests;
    }

    inline void RunTestEntry(TestEntry& entry, Shadow::GuiContext* sharedCtx) {
        if (!entry.Fn) return;
        TestRunner runner;
        const auto t0 = std::chrono::steady_clock::now();
        entry.Fn(runner, sharedCtx);
        const auto t1 = std::chrono::steady_clock::now();
        entry.TimeMs = std::chrono::duration<double, std::milli>(t1 - t0).count();
        entry.Checks = runner.Checks;
        entry.Failures = runner.Failures;
        entry.LastError = std::move(runner.FirstError);
        entry.Status = (runner.Failures == 0) ? TestStatus::Pass : TestStatus::Fail;
    }

    inline void RunAllTests(Shadow::GuiContext* sharedCtx) {
        for (auto& t : GetTests()) {
            RunTestEntry(t, sharedCtx);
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

        std::string TextBasic = "Hello Shadow";
        std::string TextHint;
        std::string TextUtf8 = "中文测试 ABC 😀";
        std::string TextLong = "0123456789_ABCDEFGHIJKLMNOPQRSTUVWXYZ_abcdefghijklmnopqrstuvwxyz_0123456789";
        std::string TextPass = "Secret123";
        std::string TextHex = "DEADBEEF";
        std::string TextDec = "123.45";
        std::string TextReadOnly = "ReadOnly Text";
        float InputF1 = 12.345f;
        float InputF2 = 0.0f;

        float SliderBasic = 0.5f;
        float SliderStep = 25.0f;
        float SliderNeg = -10.0f;
        float SliderZeroRange = 5.0f;
        bool SliderWideRange = false;
        float SliderDynamic = 0.5f;

        int ComboIdx = 1;
        int ComboFitIdx = 0;
        int ComboEmptyIdx = -1;
        int ComboLongIdx = 0;
        std::vector<std::string> ComboItems = { "Alpha", "Beta", "Gamma", "Delta" };
        std::vector<std::string> ComboEmpty;
        std::vector<std::string> ComboMany;

        Shadow::Color Color1 = { 0.25f, 0.65f, 1.0f, 0.85f };
        float ColorRGB[3] = { 0.9f, 0.4f, 0.2f };
        float ColorRGBA[4] = { 0.2f, 0.9f, 0.5f, 0.5f };

        int HotkeySimple = Shadow::ShadowKey_F5;
        int HotkeyAdv = Shadow::ShadowKey_V;
        bool HotkeyActive = false;
        Shadow::HotkeyMode HotkeyModeVal = Shadow::HotkeyMode::ToggleOn;

        // Layout tab
        bool DisableBlock = true;
        bool ShowExtraTabBar = false;
        int ListSelected = 0;
        int ClipperItemCount = 10000;
        bool ClipperAutoHeight = false;

        // Style tab
        int ThemeIdx = 0;
        float TestGamma = 1.0f;
        bool UseOutline = false;
        bool UsePixelSnap = false;
        float WrapWidth = 220.f;
        float CustomFontScale = 1.0f;

        // Window flags test window
        bool FlagNoResize = false;
        bool FlagNoMove = false;
        bool FlagNoScrollbar = false;
        bool FlagNoTitleBar = false;
        bool FlagNoMouseInputs = false;
        int TitleAlign = 0; // 0=L, 1=C, 2=R

        // DrawList tab
        bool DrawAnimate = true;
        float DrawRounding = 8.f;
        int DrawCornerPreset = 0; // 0=All,1=Top,2=Bottom,3=Left,4=Right,5=None

        // Inspector tab
        int LastItemClickCount[3] = { 0, 0, 0 };
        std::string ClipCache;
        Shadow::ShadowFont AltFont{};
        Shadow::GuiContext* DefaultLogoCtx = nullptr;
        Shadow::ShadowTexture DefaultLogoTex{};
        bool DefaultLogoLoadTried = false;

        TestState() {
            ComboMany.reserve(24);
            for (int i = 0; i < 24; ++i) {
                ComboMany.push_back(std::format("Option {:02d}", i));
            }
        }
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

    // 4. 分页渲染函数
    inline void DrawTab_Tests(TestState& st, Shadow::GuiContext* ctx) {
        uint32_t passed = 0, failed = 0, notRun = 0;
        auto& tests = GetTests();
        for (const auto& t : tests) {
            if (t.Status == TestStatus::Pass) ++passed;
            else if (t.Status == TestStatus::Fail) ++failed;
            else ++notRun;
        }

        if (Shadow::Button("Run All")) {
            RunAllTests(ctx);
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
        Shadow::TextColored(
            failed > 0 ? Shadow::Color{ 1.f, 0.35f, 0.35f, 1.f } : Shadow::Color{ 0.35f, 1.f, 0.45f, 1.f },
            std::format("P:{} F:{} N:{}", passed, failed, notRun)
        );
        if (st.LastCopiedFailedCount > 0 && (ctx->RealTimeSeconds - st.LastCopiedTime) < 2.0) {
            Shadow::SameLine();
            Shadow::TextColored({ 0.35f, 0.95f, 0.45f, 1.f }, std::format("Copied {}", st.LastCopiedFailedCount));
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
                if (t.Status == TestStatus::Pass) col = { 0.35f, 0.95f, 0.45f, 1.f };
                else if (t.Status == TestStatus::Fail) col = { 1.f, 0.35f, 0.35f, 1.f };

                Shadow::PushStyleColor(Shadow::GuiCol_Text, col);
                bool sel = (st.SelectedTest == static_cast<int>(i));
                if (Shadow::Selectable(row, &sel)) {
                    st.SelectedTest = static_cast<int>(i);
                    RunTestEntry(t, ctx);
                }
                Shadow::PopStyleColor();
            }
        }
        Shadow::EndListBox();

        if (st.SelectedTest >= 0 && st.SelectedTest < static_cast<int>(tests.size())) {
            const auto& t = tests[static_cast<size_t>(st.SelectedTest)];
            Shadow::Separator();
            Shadow::Text(std::format("Selected: [{}] {}", t.Category, t.Name));
            if (t.Status == TestStatus::Fail && !t.LastError.empty()) {
                Shadow::TextColored({ 1.f, 0.35f, 0.35f, 1.f }, t.LastError);
            }
            else if (t.Status == TestStatus::Pass) {
                Shadow::TextColored({ 0.35f, 0.95f, 0.45f, 1.f }, std::format("OK ({} checks, {:.3f} ms)", t.Checks, t.TimeMs));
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
            Shadow::InputText("Basic", st.TextBasic);
            Shadow::InputTextWithHint("Hint", "type here...", st.TextHint);
            Shadow::InputText("UTF-8", st.TextUtf8);
            Shadow::InputText("Long", st.TextLong);
            Shadow::InputText("Password", st.TextPass, Shadow::ShadowInputTextFlags_Password);
            Shadow::InputText("Hex Upper", st.TextHex, Shadow::ShadowInputTextFlags_CharsHexadecimal | Shadow::ShadowInputTextFlags_CharsUppercase);
            Shadow::InputText("Decimal", st.TextDec, Shadow::ShadowInputTextFlags_CharsDecimal | Shadow::ShadowInputTextFlags_CharsNoBlank);
            Shadow::InputText("ReadOnly", st.TextReadOnly, Shadow::ShadowInputTextFlags_ReadOnly);
            Shadow::InputText("EscClear", st.TextBasic, Shadow::ShadowInputTextFlags_EscapeClearsAll | Shadow::ShadowInputTextFlags_AutoSelectAll);
            Shadow::InputText("AlignCenter", st.TextDec, Shadow::ShadowInputTextFlags_AlignCenter);
            Shadow::InputText("##NoName", st.TextBasic, Shadow::ShadowInputTextFlags_NoName);
            Shadow::InputFloat("Float", &st.InputF1);
            Shadow::InputFloat("EmptyRef", &st.InputF2, 0.f, 0.f, "{:.2f}", Shadow::ShadowInputTextFlags_DisplayEmptyRefVal | Shadow::ShadowInputTextFlags_ParseEmptyRefVal);
        }
        Shadow::TreePop();

        if (Shadow::TreeNode("Slider", Shadow::ShadowTreeNodeFlags_Framed)) {
            Shadow::Slider("Basic", &st.SliderBasic, 0.f, 1.f);
            Shadow::Slider("Step 5", &st.SliderStep, 0.f, 100.f, 5.f);
            Shadow::Slider("Negative", &st.SliderNeg, -50.f, 50.f, 0.5f);
            Shadow::Slider("NoRightAlign", &st.SliderBasic, 0.f, 1.f, 0.01f, Shadow::ShadowSliderFlags_NoRightAlign);
            Shadow::Slider("##NoText", &st.SliderBasic, 0.f, 1.f, 0.f, Shadow::ShadowSliderFlags_NoText);
            Shadow::Slider("Min==Max", &st.SliderZeroRange, 5.f, 5.f);
            Shadow::Checkbox("Wide Range Cache Test", &st.SliderWideRange);
            Shadow::Slider("DynRange", &st.SliderDynamic, st.SliderWideRange ? -10000.f : 0.f, st.SliderWideRange ? 10000.f : 1.f, st.SliderWideRange ? 0.001f : 1.f);
        }
        Shadow::TreePop();

        if (Shadow::TreeNode("Combo", Shadow::ShadowTreeNodeFlags_Framed)) {
            Shadow::Combo("Default", &st.ComboIdx, st.ComboItems);
            Shadow::Combo("FitText", &st.ComboFitIdx, st.ComboItems, Shadow::ShadowComboFlags_FitText);
            Shadow::Combo("NoRightAlign", &st.ComboIdx, st.ComboItems, Shadow::ShadowComboFlags_NoRightAlign);
            Shadow::Combo("##ComboNoText", &st.ComboIdx, st.ComboItems, Shadow::ShadowComboFlags_NoText);
            Shadow::Combo("Empty", &st.ComboEmptyIdx, st.ComboEmpty);
            Shadow::Combo("Many(24)", &st.ComboLongIdx, st.ComboMany);
        }
        Shadow::TreePop();

        if (Shadow::TreeNode("ColorPicker", Shadow::ShadowTreeNodeFlags_Framed)) {
            Shadow::ColorPicker("Color*", &st.Color1);
            Shadow::ColorPicker("RGBA float*", &st.ColorRGBA[0], &st.ColorRGBA[1], &st.ColorRGBA[2], &st.ColorRGBA[3]);
            Shadow::ColorPicker("RGB (a=null)", &st.ColorRGB[0], &st.ColorRGB[1], &st.ColorRGB[2], nullptr);
            Shadow::ColorPicker("NoRightAlign##cp", &st.Color1, Shadow::ShadowColorPickerFlags_NoRightAlign);
            Shadow::ColorPicker("##cpNoText", &st.Color1, Shadow::ShadowColorPickerFlags_NoText);
        }
        Shadow::TreePop();

        if (Shadow::TreeNode("HotKey", Shadow::ShadowTreeNodeFlags_Framed)) {
            const bool held = Shadow::HotKey("Simple (Hold)", &st.HotkeySimple);
            Shadow::Text(std::format("Simple active: {} ({})", held, Shadow::GetKeyName(st.HotkeySimple)));
            Shadow::HotKey("Mode (RMB)", &st.HotkeyAdv, &st.HotkeyActive, &st.HotkeyModeVal);
            Shadow::HotKey("NoState", &st.HotkeyAdv, &st.HotkeyActive, &st.HotkeyModeVal, Shadow::ShadowHotkeyFlags_NoStateDisplay | Shadow::ShadowHotkeyFlags_NoRightAlign);
            Shadow::HotKey("##HkNoText", &st.HotkeySimple, Shadow::ShadowHotkeyFlags_NoText | Shadow::ShadowHotkeyFlags_NoRightAlign);
        }
        Shadow::TreePop();
    }

    inline void DrawTab_Layout(TestState& st) {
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
            if (Shadow::TreeNode("FitText", Shadow::ShadowTreeNodeFlags_Framed | Shadow::ShadowTreeNodeFlags_FitText)) {
                Shadow::Text("Inside FitText");
            }
            Shadow::TreePop();
            if (Shadow::TreeNode("NoIndent", Shadow::ShadowTreeNodeFlags_NoIndent)) {
                Shadow::Text("Same X as parent");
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
                Shadow::Combo("ComboInPop", &st.ComboIdx, st.ComboItems);
                Shadow::ColorPicker("ColorInPop", &st.Color1);
                Shadow::HotKey("HkInPop", &st.HotkeyAdv, &st.HotkeyActive, &st.HotkeyModeVal);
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
            Shadow::Checkbox("Second Narrow TabBar", &st.ShowExtraTabBar);
            if (Shadow::BeginTabBar("SubTB_Scroll", Shadow::ShadowTabBarFlags_Reorderable | Shadow::ShadowTabBarFlags_FittingPolicyScroll)) {
                for (int i = 0; i < 8; ++i) {
                    const std::string lbl = std::format("SubTab_{}", i);
                    if (Shadow::BeginTabItem(lbl)) {
                        Shadow::Text(std::format("Active subtab {}", i));
                    }
                    Shadow::EndTabItem();
                }
                Shadow::EndTabBar();
            }
            if (st.ShowExtraTabBar) {
                if (Shadow::BeginTabBar("SubTB_NoScroll", Shadow::ShadowTabBarFlags_NoScrollbar | Shadow::ShadowTabBarFlags_FittingPolicyScroll)) {
                    if (Shadow::BeginTabItem("One")) { Shadow::Text("1"); }
                    Shadow::EndTabItem();
                    if (Shadow::BeginTabItem("Two")) { Shadow::Text("2"); }
                    Shadow::EndTabItem();
                    Shadow::EndTabBar();
                }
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

        Shadow::Slider("Alpha", &style.Alpha, 0.2f, 1.0f, 0.01f);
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

        Shadow::PushGamma(st.TestGamma);
        if (st.UseOutline) Shadow::PushTextOutline(Shadow::Color{ 0.f, 0.f, 0.f, 1.f });
        Shadow::PushTextPixelSnap(st.UsePixelSnap);
        Shadow::PushTextWrapPos(st.WrapWidth);
        Shadow::TextWrapped({ 1.f, 0.85f, 0.35f, 1.f }, "Preview: Gamma / Outline / PixelSnap / WrapPos active.");
        Shadow::PopTextWrapPos();
        Shadow::PopTextPixelSnap();
        if (st.UseOutline) Shadow::PopTextOutline();
        Shadow::PopGamma();

        bool pxClip = ctx->BackendSupportsTextPixelClipping;
        if (Shadow::Checkbox("BackendSupportsTextPixelClipping", &pxClip)) {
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
        Shadow::Combo("CornerFlags", &st.DrawCornerPreset, { "All", "Top", "Bottom", "Left", "Right", "None" });

        static constexpr std::array<Shadow::ShadowDrawFlags, 6> kCornerFlags = {
            Shadow::ShadowDrawFlags_RoundCornersAll,
            Shadow::ShadowDrawFlags_RoundCornersTop,
            Shadow::ShadowDrawFlags_RoundCornersBottom,
            Shadow::ShadowDrawFlags_RoundCornersLeft,
            Shadow::ShadowDrawFlags_RoundCornersRight,
            Shadow::ShadowDrawFlags_RoundCornersNone
        };
        const Shadow::ShadowDrawFlags cf = kCornerFlags[static_cast<size_t>(std::clamp(st.DrawCornerPreset, 0, 5))];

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

        Shadow::Text(std::format("Frame: {}  Time: {:.2f}s  dt: {:.4f}s", ctx->FrameCount, ctx->RealTimeSeconds, ctx->DeltaTime));
        Shadow::Text(std::format("Display: {:.0f}x{:.0f}  Mouse: ({:.1f}, {:.1f})  Wheel: {:.2f}", ctx->IO.DisplaySize.x, ctx->IO.DisplaySize.y, ctx->MousePos.x, ctx->MousePos.y, ctx->MouseWheel));
        Shadow::Text(std::format("HoveredWin: {:X}  FocusedWin: {:X}  ActiveId: {:X}  InputId: {:X}", ctx->HoveredWindowId, ctx->FocusedWindowId, ctx->ActiveId, ctx->ActiveInputId));
        Shadow::Text(std::format("Popups: {}  Windows: {}  Hotkeys: {}  PrevCmds: {}", ctx->ActivePopups.size(), ctx->Windows.size(), ctx->RegisteredHotkeyInfos.size(), totalCmds));

        Shadow::Separator();
        Shadow::Text(std::format(
            "Stacks B:{} P:{} TB:{} TI:{} TN:{} LB:{} MB:{} M:{} F:{} C:{} SV:{} SC:{} D:{}",
            ctx->BeginStack, ctx->PopupStack.size(), ctx->TabBarStack, ctx->TabItemStack,
            ctx->TreeNodeStack, ctx->ListBoxStack, ctx->MenuBarStack, ctx->MenuStack,
            ctx->FontStack.size(), ctx->ClipStack.size(), ctx->StyleVarStack.size(),
            ctx->StyleColorStack.size(), ctx->DisabledStack.size()
        ));

        Shadow::Separator();
        Shadow::Button("Item Probe");
        if (Shadow::IsItemClicked(Shadow::ShadowMouseButton_Left)) ++st.LastItemClickCount[0];
        if (Shadow::IsItemClicked(Shadow::ShadowMouseButton_Right)) ++st.LastItemClickCount[1];
        if (Shadow::IsItemClicked(Shadow::ShadowMouseButton_Middle)) ++st.LastItemClickCount[2];
        const bool hovShort = Shadow::IsItemHovered(Shadow::ShadowHoveredFlags_DelayShort);
        const bool hovNorm = Shadow::IsItemHovered(Shadow::ShadowHoveredFlags_DelayNormal);
        const Shadow::Vec2 mn = Shadow::GetItemRectMin();
        const Shadow::Vec2 mx = Shadow::GetItemRectMax();
        Shadow::Text(std::format("L:{} R:{} M:{}  HovS:{} HovN:{}  Rect:[{:.0f},{:.0f}]->[{:.0f},{:.0f}]",
            st.LastItemClickCount[0], st.LastItemClickCount[1], st.LastItemClickCount[2],
            hovShort, hovNorm, mn.x, mn.y, mx.x, mx.y));

        if (Shadow::Button("Copy Stamp")) {
            Shadow::SetClipboardText(std::format("Shadow Frame {}", ctx->FrameCount));
        }
        Shadow::SameLine();
        if (Shadow::Button("Paste")) {
            st.ClipCache = Shadow::GetClipboardText();
        }
        if (!st.ClipCache.empty()) {
            Shadow::Text(std::format("Clip: {}", st.ClipCache));
        }

        if (Shadow::TreeNode("Windows", Shadow::ShadowTreeNodeFlags_Framed)) {
            if (Shadow::BeginListBox("##WinList", { 0.f, 120.f })) {
                for (size_t id : ctx->WindowDisplayOrder) {
                    const auto it = ctx->Windows.find(id);
                    if (it == ctx->Windows.end()) continue;
                    const auto& w = it->second;
                    Shadow::Text(std::format("{}  ({:.0f},{:.0f}) {:.0f}x{:.0f} scr={:.0f}/{:.0f}",
                        w.Name, w.Pos.x, w.Pos.y, w.Size.x, w.Size.y, w.ScrollY, w.ContentHeight));
                }
            }
            Shadow::EndListBox();
        }
        Shadow::TreePop();
    }

    inline void DrawAuxWindows(TestState& st, Shadow::GuiContext* ctx) {
        if (st.ShowFlagsWindow) {
            Shadow::ShadowWindowFlags wf = Shadow::ShadowWindowFlags_None;
            if (st.FlagNoResize) wf |= Shadow::ShadowWindowFlags_NoResize;
            if (st.FlagNoMove) wf |= Shadow::ShadowWindowFlags_NoMove;
            if (st.FlagNoScrollbar) wf |= Shadow::ShadowWindowFlags_NoScrollbar;
            if (st.FlagNoTitleBar) wf |= Shadow::ShadowWindowFlags_NoTitleBar;
            if (st.FlagNoMouseInputs) wf |= Shadow::ShadowWindowFlags_NoMouseInputs;
            if (st.TitleAlign == 1) wf |= Shadow::ShadowWindowFlags_TextAlignCenter;
            else if (st.TitleAlign == 2) wf |= Shadow::ShadowWindowFlags_TextAlignRight;

            Shadow::SetNextWindowPos({ 680.f, 80.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSize({ 280.f, 220.f }, Shadow::ShadowCond_Once);
            Shadow::SetNextWindowSizeConstraints({ 200.f, 150.f }, { 480.f, 400.f });
            if (Shadow::Begin("Window Flags Demo", wf)) {
                Shadow::Checkbox("NoResize", &st.FlagNoResize);
                Shadow::Checkbox("NoMove", &st.FlagNoMove);
                Shadow::Checkbox("NoScrollbar", &st.FlagNoScrollbar);
                Shadow::Checkbox("NoTitleBar", &st.FlagNoTitleBar);
                Shadow::Checkbox("NoMouseInputs", &st.FlagNoMouseInputs);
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

        Shadow::SetNextWindowPos({ 60.f, 60.f }, Shadow::ShadowCond_Once);
        Shadow::SetNextWindowSize({ 580.f, 520.f }, Shadow::ShadowCond_Once);

        if (Shadow::Begin("Shadow Test Engine", Shadow::ShadowWindowFlags_MenuBar)) {
            if (Shadow::BeginMenuBar()) {
                if (Shadow::BeginMenu("File")) {
                    if (Shadow::MenuItem("Run All", "F5")) RunAllTests(ctx);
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
    }

}