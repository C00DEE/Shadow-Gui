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
        SHADOW_TEST_CHECK(r, Shadow::CalcRoundedCornerSafePadding(10.f) > 2.9f);
        SHADOW_TEST_CHECK(r, Shadow::CalcEffectiveResizeGripSize(16.f, 10.f, { 200.f, 200.f }) > 16.f);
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

        // Ctrl+A + Ctrl+C + Ctrl+V
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftCtrl, true);
        Shadow::AddKeyEvent(Shadow::ShadowKey_A, true);
        drawFrame();
        Shadow::AddKeyEvent(Shadow::ShadowKey_A, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_C, true);
        drawFrame();
        Shadow::AddKeyEvent(Shadow::ShadowKey_C, false);
        SHADOW_TEST_CHECK(r, MockGetClipboard() == "Hi");
        Shadow::AddKeyEvent(Shadow::ShadowKey_V, true);
        drawFrame();
        Shadow::AddKeyEvent(Shadow::ShadowKey_V, false);
        Shadow::AddKeyEvent(Shadow::ShadowKey_LeftCtrl, false);
        SHADOW_TEST_CHECK_MSG(r, text == "Hi", std::format("got='{}'", text));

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

        bool wideNeedsScroll = false;
        bool narrowNeedsScroll = false;

        auto drawFrame = [&]() {
            Shadow::NewFrame();
            Shadow::SetNextWindowPos({ 20.f, 20.f });
            Shadow::SetNextWindowSize({ 260.f, 200.f });
            Shadow::Begin("WideWin");
            if (Shadow::BeginTabBar("WideTB", Shadow::ShadowTabBarFlags_FittingPolicyScroll)) {
                wideNeedsScroll = sb.Ctx->TabBarNeedsScrollbar;
                for (int i = 0; i < 10; ++i) {
                    const std::string lbl = std::format("LongTab_{}", i);
                    Shadow::BeginTabItem(lbl);
                    Shadow::EndTabItem();
                }
                Shadow::EndTabBar();
            }
            Shadow::End();

            Shadow::SetNextWindowPos({ 320.f, 20.f });
            Shadow::SetNextWindowSize({ 360.f, 200.f });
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
                Shadow::SetNextWindowPos({ 320.f, 180.f });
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
                comboClick = { mx.x - 10.f, (mn.y + mx.y) * 0.5f };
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
                if (Shadow::BeginListBox("##Narrow", { 150.f, 80.f })) {
                    Shadow::Text("VERY_LONG_TEXT_0123456789_0123456789_0123456789_0123456789");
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
            SHADOW_TEST_CHECK_MSG(r, it->second.Size.x <= 220.0f, std::format("popup width={:.1f}", it->second.Size.x));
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

    inline std::vector<TestEntry>& GetTests() {
        static std::vector<TestEntry> s_Tests = {
            { "Core", "HashString",              &Test_HashString },
            { "Core", "UTF8 Roundtrip",          &Test_UTF8Roundtrip },
            { "Core", "UTF8 Cursor Nav",         &Test_UTF8Nav },
            { "Core", "UTF8 Width Search",       &Test_UTF8WidthSearch },
            { "Core", "FilterInputCodepoint",    &Test_FilterInputCodepoint },
            { "Core", "Color RGB/HSV",           &Test_ColorHSV },
            { "Core", "Geometry Rounding",       &Test_GeometryMath },
            { "Core", "Bezier Tessellation",     &Test_BezierTessellation },
            { "Core", "ClipRect & State Stacks", &Test_ClipAndStacks },
            { "Core", "DrawList Commands",       &Test_DrawListCmds },
            { "Core", "Hotkey Modes",            &Test_HotkeyModes },
            { "Core", "InputText Ops",           &Test_InputTextOps },
            { "Reg",  "MenuBar Hover Switch",    &Test_Reg_MenuBarSwitch },
            { "Reg",  "Multi TabBar Width",      &Test_Reg_MultiTabBarWidth },
            { "Reg",  "Popup ClickOutside",      &Test_Reg_PopupClickOutside },
            { "Reg",  "Nested Popup Close",      &Test_Reg_NestedPopupClose },
            { "Reg",  "Slider Min == Max",       &Test_Reg_SliderMinEqMax },
            { "Reg",  "TextWrapped Bounds",      &Test_Reg_TextWrappedBounds },
            { "Reg",  "ColorPicker Hex 6-Char",  &Test_Reg_ColorPickerHex6 },
            { "Reg",  "Popup + Narrow ListBox",  &Test_Reg_PopupNarrowListBox },
            { "Reg",  "Stack Balance",           &Test_Reg_StackBalance },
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

    // 3. 测试面板状态
    struct TestState {
        // Test runner UI
        bool AutoRanOnce = false;
        int TestFilter = 0; // 0=All, 1=Fail, 2=Pass
        int SelectedTest = -1;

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
        }
        Shadow::SameLine();
        if (Shadow::Button("Reset")) {
            ResetAllTests();
        }
        Shadow::SameLine();
        Shadow::Combo("##Filter", &st.TestFilter, { "All", "Fail", "Pass" }, Shadow::ShadowComboFlags_NoText | Shadow::ShadowComboFlags_FitText | Shadow::ShadowComboFlags_NoRightAlign);
        Shadow::SameLine();
        Shadow::TextColored(
            failed > 0 ? Shadow::Color{ 1.f, 0.35f, 0.35f, 1.f } : Shadow::Color{ 0.35f, 1.f, 0.45f, 1.f },
            std::format("P:{} F:{} N:{}", passed, failed, notRun)
        );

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

                if (Shadow::BeginTabItem("Widgets")) { DrawTab_Widgets(st, testTexture); }
                Shadow::EndTabItem();

                if (Shadow::BeginTabItem("Layout")) { DrawTab_Layout(st); }
                Shadow::EndTabItem();

                if (Shadow::BeginTabItem("Style")) { DrawTab_Style(st, ctx); }
                Shadow::EndTabItem();

                if (Shadow::BeginTabItem("DrawList")) { DrawTab_DrawList(st, ctx, testTexture); }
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