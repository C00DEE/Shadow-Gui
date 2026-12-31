#pragma once
#include "Shadow.h"

namespace Shadow {
    namespace Nav {
        enum class NavState {
            Browsing,       // 列表浏览模式
            Interacting,    // 控件内部打字输入模式
            BindingKey      // 热键录入等待模式
        };

        struct NavMenuColumn {
            size_t Id = 0;
            std::string Title;
            std::string Subtitle = "";
            Vec2 Pos = { 100.f, 100.f };
            Vec2 Size = { 480.f, 760.f };
            int FocusIndex = 0;
            int ScrollOffset = 0;
            int TotalItems = 0;
            int ItemCounter = 0;
            size_t OpenSubmenuId = 0;
            std::vector<int> SelectableIndices;
        };

        struct NavContext {
            std::vector<NavMenuColumn> ColumnStack;
            int ActiveColumnIdx = 0;
            int RenderColumnIdx = 0;

            NavState State = NavState::Browsing;
            int SubFocus = 0; // 0 = Bind / 滑块, 1 = Mode
            bool CurrentItemConsumesLeftRight = false; // 标记当前选中的控件是否消费左右键

            // 栈计数器
            int BeginStack = 0;
            int TabBarStack = 0;
            int TabItemStack = 0;
            int TreeNodeStack = 0;

            // 按键连发计时：进入连发状态每 100ms 触发一次
            double NextRepeatTime[ShadowKey_COUNT] = { 0.0 };
            double RepeatDelay = 0.25; // 首次连击延迟 250ms
            double RepeatRate = 0.10;  // 连击频率 100ms

            // TabBar 状态
            size_t ActiveTabBarId = 0;
            int ActiveTabIdx = 0;
            std::vector<std::string> CurrentTabs;
            int TabCount = 0;

            // 动态排版参数
            float CharHeight = 16.f;
            float HeaderHeight = 44.f;
            float FooterHeight = 38.f;
            float RowHeight = 40.f;
            float PaddingX = 14.f;
            int MaxVisibleItems = 16;

            // Slider 输入缓冲区
            std::string SliderInputBuf;

            // ColorPicker 弹窗状态与指针
            bool CP_Open = false;
            size_t CP_ActiveId = 0;
            int CP_Focus = 0; // 0 = SV, 1 = Hue, 2 = Alpha
            float* CP_TargetR = nullptr;
            float* CP_TargetG = nullptr;
            float* CP_TargetB = nullptr;
            float* CP_TargetA = nullptr;

            int* HK_AssignTarget = nullptr;
            uint64_t LastFrameCount = 0;
        };

        inline std::unordered_map<const GuiContext*, NavContext> g_NavContexts;

        inline NavContext* GetCurrentNavContext() {
            GuiContext* ctx = Shadow::GetCurrentContext();
            if (!ctx) return nullptr;
            NavContext& nav = g_NavContexts[ctx];
            if (ctx->FrameCount < nav.LastFrameCount) {
                nav = NavContext{};
            }
            nav.LastFrameCount = ctx->FrameCount;
            return &nav;
        }

        inline void DestroyNavContext(const GuiContext* ctx = nullptr) {
            if (!ctx) {
                ctx = Shadow::GetCurrentContext();
            }
            if (ctx) {
                g_NavContexts.erase(ctx);
            }
        }

        // --- 文本逐字符精准裁切辅助函数 ---
        inline std::string ClipTextToWidth(std::string_view text, float maxWidth) {
            if (maxWidth <= 1.0f || text.empty()) return "";

            float totalW = MeasureTextSize(text).x;
            if (totalW <= maxWidth) return std::string(text);

            std::wstring wstr = ToWString(text);
            float currentW = 0.f;
            std::wstring clippedWstr;

            for (wchar_t ch : wstr) {
                float cw = MeasureCharWidth(ch);
                if (currentW + cw > maxWidth) break;
                currentW += cw;
                clippedWstr += ch;
            }

            if (clippedWstr.empty()) return "";

            return ToUTF8(clippedWstr);
        }

        inline bool IsNavKey(ShadowKey key, bool allowRepeat = true) {
            GuiContext* ctx = Shadow::GetCurrentContext();
            NavContext* nav = GetCurrentNavContext();
            if (!ctx || !nav || key <= ShadowKey_None || key >= ShadowKey_COUNT) {
                return false;
            }

            if (ctx->KeyPressed[key]) {
                nav->NextRepeatTime[key] = ctx->RealTimeSeconds + nav->RepeatDelay;
                return true;
            }

            if (!allowRepeat || !ctx->KeyStates[key]) {
                return false;
            }

            if (ctx->RealTimeSeconds >= nav->NextRepeatTime[key]) {
                nav->NextRepeatTime[key] = ctx->RealTimeSeconds + nav->RepeatRate;
                return true;
            }

            return false;
        }

        inline bool IsNavKeyJustPressed(ShadowKey key) {
            GuiContext* ctx = Shadow::GetCurrentContext();
            if (!ctx || key <= ShadowKey_None || key >= ShadowKey_COUNT) {
                return false;
            }
            return ctx->KeyPressed[key];
        }

        inline bool IsNavConfirmPressed() {
            return IsNavKeyJustPressed(ShadowKey_Enter) || IsNavKeyJustPressed(ShadowKey_KeypadEnter);
        }

        inline bool IsNavConfirmDown() {
            GuiContext* ctx = Shadow::GetCurrentContext();
            return ctx ? (ctx->KeyStates[ShadowKey_Enter] || ctx->KeyStates[ShadowKey_KeypadEnter]) : false;
        }

        inline void ConsumeNavConfirmPressed() {
            if (GuiContext* ctx = Shadow::GetCurrentContext()) {
                ctx->KeyPressed[ShadowKey_Enter] = false;
                ctx->KeyPressed[ShadowKey_KeypadEnter] = false;
            }
        }

        inline void ConsumeNavConfirm() {
            ConsumeNavConfirmPressed();
            if (GuiContext* ctx = Shadow::GetCurrentContext()) {
                ctx->KeyStates[ShadowKey_Enter] = false;
                ctx->KeyStates[ShadowKey_KeypadEnter] = false;
            }
        }

        // 获取按键在当前帧的平滑移动量（支持点按细腻单步，长按平滑加速）
        inline float GetNavKeyMoveDelta(ShadowKey key, float baseStep = 0.005f, float minSpeed = 0.15f, float maxSpeed = 2.0f, float accelDuration = 1.2f) {
            GuiContext* ctx = Shadow::GetCurrentContext();
            NavContext* nav = GetCurrentNavContext();
            if (!ctx || !nav || key <= ShadowKey_None || key >= ShadowKey_COUNT) return 0.0f;
            if (!ctx->KeyStates[key]) return 0.0f;

            // 点按初次按下第一帧：直接触发细腻基础步长
            if (ctx->KeyPressed[key]) {
                return baseStep;
            }

            // 长按状态检测
            double pressTime = ctx->KeyPressTime[key];
            if (pressTime > 0.0) {
                float holdDuration = static_cast<float>(ctx->RealTimeSeconds - pressTime);
                float delay = static_cast<float>(nav->RepeatDelay);
                if (holdDuration > delay) {
                    // 计算加速插值系数并基于 DeltaTime 进行平滑帧移动
                    float t = std::clamp((holdDuration - delay) / accelDuration, 0.0f, 1.0f);
                    float currentSpeed = minSpeed + t * (maxSpeed - minSpeed);
                    float dt = static_cast<float>(ctx->DeltaTime);
                    return currentSpeed * dt;
                }
            }
            return 0.0f;
        }

        // Nav 专属错误检测与绘制
        inline void CheckAndDrawErrors() {
            GuiContext* ctx = Shadow::GetCurrentContext();
            NavContext* nav = GetCurrentNavContext();
            if (!ctx || !nav) return;

            std::string errorMsg;
            if (nav->BeginStack > 0) errorMsg = std::format("ERROR: Nav::Begin() called {} time(s) without matching Nav::End()!", nav->BeginStack);
            else if (nav->BeginStack < 0) errorMsg = std::format("ERROR: Nav::End() called {} time(s) without matching Nav::Begin()!", -nav->BeginStack);
            else if (nav->TabBarStack > 0) errorMsg = std::format("ERROR: Nav::BeginTabBar() called {} time(s) without matching Nav::EndTabBar()!", nav->TabBarStack);
            else if (nav->TabBarStack < 0) errorMsg = std::format("ERROR: Nav::EndTabBar() called {} time(s) without matching BeginTabBar()!", -nav->TabBarStack);
            else if (nav->TabItemStack > 0) errorMsg = std::format("ERROR: Nav::BeginTabItem() called {} time(s) without matching Nav::EndTabItem()!", nav->TabItemStack);
            else if (nav->TabItemStack < 0) errorMsg = std::format("ERROR: Nav::EndTabItem() called {} time(s) without matching BeginTabItem()!", -nav->TabItemStack);
            else if (nav->TreeNodeStack > 0) errorMsg = std::format("ERROR: Nav::TreeNode() called {} time(s) without matching Nav::TreePop()!", nav->TreeNodeStack);
            else if (nav->TreeNodeStack < 0) errorMsg = std::format("ERROR: Nav::TreePop() called {} time(s) without matching Nav::TreeNode()!", -nav->TreeNodeStack);

            if (!errorMsg.empty()) {
                GetWindowDrawList()->AddText(ctx->DefaultFont, 1.0f, ctx->Style.Colors[GuiCol_TextShadow], ctx->Style.Colors[GuiCol_TextOutline], { 5.f, 5.f }, ctx->Style.Colors[GuiCol_ErrorText], errorMsg);
            }
        }

        // --- 菜单生命周期 API ---

        inline bool Begin(std::string_view title, std::string_view subtitle = "", Vec2 default_pos = { 80.f, 80.f }, Vec2 default_size = { 480.f, 760.f }) {
            GuiContext* ctx = Shadow::GetCurrentContext();
            NavContext* nav = GetCurrentNavContext();
            if (!ctx || !nav) return false;

            nav->BeginStack++;

            std::string_view display; size_t rootId;
            ParseLabel(title, display, rootId);

            if (nav->ColumnStack.empty()) {
                NavMenuColumn root;
                root.Id = rootId;
                root.Title = std::string(display);
                root.Subtitle = std::string(subtitle);
                root.Pos = default_pos;
                root.Size = default_size;
                nav->ColumnStack.push_back(root);
                nav->ActiveColumnIdx = 0;
            }

            auto& win = ctx->Windows[rootId];
            if (win.Id == 0) {
                win.Id = rootId;
                win.Name = std::string(display);
                ctx->WindowDisplayOrder.push_back(rootId);
                win.Pos = default_pos;
                win.Size = default_size;
            }
            win.LastAccessedFrame = ctx->FrameCount;
            ctx->CurrentWindow = &win;

            nav->RenderColumnIdx = 0;
            for (auto& c : nav->ColumnStack) {
                c.TotalItems = 0;
                c.ItemCounter = 0;
                c.SelectableIndices.clear();
            }

            nav->ColumnStack[0].Title = std::string(display);
            nav->ColumnStack[0].Subtitle = std::string(subtitle);
            nav->ColumnStack[0].Pos = default_pos;
            nav->ColumnStack[0].Size = default_size;
            nav->CurrentTabs.clear();
            nav->CurrentItemConsumesLeftRight = false;

            float charH = MeasureTextHeight("A");
            if (charH <= 0.f) charH = 16.f;
            nav->CharHeight = charH;
            nav->RowHeight = std::max(26.f, charH + ctx->Style.FramePadding.y * 2.f + 12.f);
            nav->HeaderHeight = std::max(28.f, charH + ctx->Style.FramePadding.y * 2.f + 16.f);
            nav->FooterHeight = std::max(24.f, charH + ctx->Style.FramePadding.y * 2.f + 10.f);
            nav->PaddingX = std::max(10.f, std::round(charH * 0.55f));

            float contentAreaH = nav->ColumnStack[0].Size.y - nav->HeaderHeight - nav->FooterHeight;
            nav->MaxVisibleItems = std::max(1, static_cast<int>(contentAreaH / nav->RowHeight));

            for (size_t colIdx = 0; colIdx < nav->ColumnStack.size(); ++colIdx) {
                const auto& c = nav->ColumnStack[colIdx];
                if (colIdx == 0) {
                    GetWindowDrawList()->AddRectFilled(c.Pos, c.Size, ctx->Style.Colors[GuiCol_WindowBg]);
                    GetWindowDrawList()->AddRect(c.Pos, c.Size, ctx->Style.Colors[GuiCol_Border], 1.5f);
                }
                else {
                    Vec2 subWinPos = { c.Pos.x, c.Pos.y + nav->HeaderHeight };
                    Vec2 subWinSize = { c.Size.x, c.Size.y - nav->HeaderHeight };
                    GetWindowDrawList()->AddRectFilled(subWinPos, subWinSize, ctx->Style.Colors[GuiCol_WindowBg]);
                    GetWindowDrawList()->AddRect(subWinPos, subWinSize, ctx->Style.Colors[GuiCol_Border], 1.5f);
                }
            }

            return true;
        }

        inline bool BeginTabBar(std::string_view name) {
            NavContext* nav = GetCurrentNavContext();
            if (!nav) return false;
            nav->TabBarStack++;

            std::string_view display; size_t id;
            ParseLabel(name, display, id);

            nav->ActiveTabBarId = id;
            nav->CurrentTabs.clear();
            return true;
        }

        inline bool BeginTabItem(std::string_view name) {
            NavContext* nav = GetCurrentNavContext();
            if (!nav) return false;
            nav->TabItemStack++;

            std::string_view display; size_t id;
            ParseLabel(name, display, id);

            int tabIdx = static_cast<int>(nav->CurrentTabs.size());
            nav->CurrentTabs.push_back(std::string(display));
            return (tabIdx == nav->ActiveTabIdx);
        }

        inline void EndTabItem() {
            if (NavContext* nav = GetCurrentNavContext()) {
                nav->TabItemStack--;
            }
        }

        inline void EndTabBar() {
            GuiContext* ctx = Shadow::GetCurrentContext();
            NavContext* nav = GetCurrentNavContext();
            if (!ctx || !nav) return;

            nav->TabBarStack--;

            nav->TabCount = static_cast<int>(nav->CurrentTabs.size());
            if (nav->TabCount > 0 && !nav->ColumnStack.empty()) {
                nav->ActiveTabIdx = (nav->ActiveTabIdx % nav->TabCount + nav->TabCount) % nav->TabCount;

                NavMenuColumn& col = nav->ColumnStack[0];
                float tabWidth = col.Size.x / static_cast<float>(nav->TabCount);
                for (int t = 0; t < nav->TabCount; ++t) {
                    Vec2 tabPos = { col.Pos.x + t * tabWidth, col.Pos.y };
                    Vec2 tabSize = { tabWidth, nav->HeaderHeight };
                    bool isCurTab = (t == nav->ActiveTabIdx);

                    // Tab 文本裁切
                    std::string clippedTabName = ClipTextToWidth(nav->CurrentTabs[t], tabWidth - 8.f);
                    float textW = MeasureTextSize(clippedTabName).x;

                    if (isCurTab) {
                        GetWindowDrawList()->AddRectFilled(tabPos, tabSize, ctx->Style.Colors[GuiCol_TextHighlight]);
                        GetWindowDrawList()->AddText({ tabPos.x + (tabWidth - textW) * 0.5f, tabPos.y + (nav->HeaderHeight - nav->CharHeight) * 0.5f }, ctx->Style.Colors[GuiCol_WindowBg], clippedTabName);
                    }
                    else {
                        GetWindowDrawList()->AddText({ tabPos.x + (tabWidth - textW) * 0.5f, tabPos.y + (nav->HeaderHeight - nav->CharHeight) * 0.5f }, ctx->Style.Colors[GuiCol_TextDisabled], clippedTabName);
                    }
                }
                GetWindowDrawList()->AddLine({ col.Pos.x, col.Pos.y + nav->HeaderHeight }, { col.Pos.x + col.Size.x, col.Pos.y + nav->HeaderHeight }, ctx->Style.Colors[GuiCol_Border], 1.5f);
            }
        }

        inline bool BeginItem(bool disabled, Vec2& outPos, Vec2& outSize, bool& outIsFocused) {
            GuiContext* ctx = Shadow::GetCurrentContext();
            NavContext* nav = GetCurrentNavContext();
            if (!ctx || !nav || nav->RenderColumnIdx < 0 || nav->RenderColumnIdx >= static_cast<int>(nav->ColumnStack.size())) {
                return false;
            }
            NavMenuColumn& col = nav->ColumnStack[nav->RenderColumnIdx];
            int itemIndex = col.ItemCounter++;
            col.TotalItems++;

            if (!disabled) {
                col.SelectableIndices.push_back(itemIndex);
            }

            bool isColActive = (nav->RenderColumnIdx == nav->ActiveColumnIdx);
            outIsFocused = isColActive && (col.FocusIndex == itemIndex) && !disabled;

            if (outIsFocused) {
                if (itemIndex < col.ScrollOffset) {
                    col.ScrollOffset = itemIndex;
                }
                if (itemIndex >= col.ScrollOffset + nav->MaxVisibleItems) {
                    col.ScrollOffset = itemIndex - nav->MaxVisibleItems + 1;
                }
            }

            if (itemIndex < col.ScrollOffset || itemIndex >= col.ScrollOffset + nav->MaxVisibleItems) {
                return false;
            }

            int visibleIdx = itemIndex - col.ScrollOffset;
            outPos = { col.Pos.x, col.Pos.y + nav->HeaderHeight + visibleIdx * nav->RowHeight };
            outSize = { col.Size.x, nav->RowHeight };

            if (outIsFocused) {
                GetWindowDrawList()->AddRectFilled(outPos, outSize, ctx->Style.Colors[GuiCol_TextHighlight]);
            }

            return true;
        }

        // --- 核心控件（严格限定在每列宽度内裁切） ---

        inline void TextColored(Color color, std::string_view text) {
            std::string_view display; size_t id;
            ParseLabel(text, display, id);

            Vec2 pos, size;
            bool isFocused = false;
            bool visible = BeginItem(true, pos, size, isFocused);
            if (!visible) return;

            NavContext* nav = GetCurrentNavContext();
            if (!nav) return;
            float maxW = size.x - nav->PaddingX * 2.f;
            std::string clipped = ClipTextToWidth(display, maxW);
            GetWindowDrawList()->AddText({ pos.x + nav->PaddingX, pos.y + (size.y - nav->CharHeight) * 0.5f }, color, clipped);
        }

        inline void Text(std::string_view text) {
            std::string_view display; size_t id;
            ParseLabel(text, display, id);

            Vec2 pos, size;
            bool isFocused = false;
            bool visible = BeginItem(true, pos, size, isFocused);
            if (!visible) return;

            GuiContext* ctx = Shadow::GetCurrentContext();
            NavContext* nav = GetCurrentNavContext();
            if (!ctx || !nav) return;
            float maxW = size.x - nav->PaddingX * 2.f;
            std::string clipped = ClipTextToWidth(display, maxW);
            GetWindowDrawList()->AddText({ pos.x + nav->PaddingX, pos.y + (size.y - nav->CharHeight) * 0.5f }, ctx->Style.Colors[GuiCol_Text], clipped);
        }

        inline bool Checkbox(std::string_view name, bool* value) {
            std::string_view display; size_t id;
            ParseLabel(name, display, id);

            bool disabled = IsDisabled();
            Vec2 pos, size;
            bool isFocused = false;
            bool visible = BeginItem(disabled, pos, size, isFocused);

            if (isFocused) {
                if (IsNavConfirmPressed()) {
                    *value = !(*value);
                }
            }

            if (!visible) return *value;

            GuiContext* ctx = Shadow::GetCurrentContext();
            NavContext* nav = GetCurrentNavContext();
            if (!ctx || !nav) return *value;

            Color textColor = isFocused ? ctx->Style.Colors[GuiCol_WindowBg] : (disabled ? ctx->Style.Colors[GuiCol_TextDisabled] : ctx->Style.Colors[GuiCol_Text]);
            Color boxColor = isFocused ? ctx->Style.Colors[GuiCol_WindowBg] : (*value ? ctx->Style.Colors[GuiCol_CheckMark] : ctx->Style.Colors[GuiCol_Text]);

            float boxSize = std::max(14.f, std::round(nav->CharHeight * 0.85f));
            Vec2 boxPos = { pos.x + nav->PaddingX, pos.y + (size.y - boxSize) * 0.5f };
            if (*value) {
                GetWindowDrawList()->AddRectFilled(boxPos, { boxSize, boxSize }, boxColor);
            }
            else {
                GetWindowDrawList()->AddRect(boxPos, { boxSize, boxSize }, boxColor, 2.0f);
            }

            float textStartX = pos.x + nav->PaddingX + boxSize + nav->PaddingX * 0.7f;
            float maxTextW = (pos.x + size.x - nav->PaddingX) - textStartX;
            std::string clipped = ClipTextToWidth(display, maxTextW);

            GetWindowDrawList()->AddText({ textStartX, pos.y + (size.y - nav->CharHeight) * 0.5f }, textColor, clipped);
            return *value;
        }

        inline bool Button(std::string_view name) {
            std::string_view display; size_t id;
            ParseLabel(name, display, id);

            bool disabled = IsDisabled();
            Vec2 pos, size;
            bool isFocused = false;
            bool visible = BeginItem(disabled, pos, size, isFocused);

            bool triggered = false;
            if (isFocused && !disabled) {
                if (IsNavConfirmDown()) {
                    triggered = true;
                }
            }

            if (!visible) return triggered;

            GuiContext* ctx = Shadow::GetCurrentContext();
            NavContext* nav = GetCurrentNavContext();
            if (!ctx || !nav) return triggered;

            Color textColor = isFocused ? ctx->Style.Colors[GuiCol_WindowBg] : (disabled ? ctx->Style.Colors[GuiCol_TextDisabled] : ctx->Style.Colors[GuiCol_Text]);
            float maxTextW = size.x - nav->PaddingX * 2.f;
            std::string clipped = ClipTextToWidth(display, maxTextW);

            GetWindowDrawList()->AddText({ pos.x + nav->PaddingX, pos.y + (size.y - nav->CharHeight) * 0.5f }, textColor, clipped);
            return triggered;
        }

        inline void Slider(std::string_view name, float* value, float min_val, float max_val, float step = 1.0f) {
            GuiContext* ctx = Shadow::GetCurrentContext();
            NavContext* nav = GetCurrentNavContext();
            if (!ctx || !nav) return;

            std::string_view display; size_t id;
            ParseLabel(name, display, id);

            bool disabled = IsDisabled();
            Vec2 pos, size;
            bool isFocused = false;
            bool visible = BeginItem(disabled, pos, size, isFocused);

            if (isFocused && !disabled) {
                nav->CurrentItemConsumesLeftRight = true;

                if (nav->State != NavState::Interacting) {
                    if (IsNavKey(ShadowKey_LeftArrow))  *value = std::clamp(*value - step, min_val, max_val);
                    if (IsNavKey(ShadowKey_RightArrow)) *value = std::clamp(*value + step, min_val, max_val);

                    if (IsNavConfirmPressed()) {
                        nav->State = NavState::Interacting;
                        nav->SliderInputBuf = std::format("{:.2f}", *value);
                    }
                }
                else {
                    for (uint32_t c : ctx->InputChars) {
                        if ((c >= '0' && c <= '9') || c == '.' || c == '-' || c == '+') {
                            nav->SliderInputBuf += static_cast<char>(c);
                        }
                    }
                    if (IsNavKeyJustPressed(ShadowKey_Backspace)) {
                        if (!nav->SliderInputBuf.empty()) {
                            nav->SliderInputBuf.pop_back();
                        }
                    }
                    if (IsNavKeyJustPressed(ShadowKey_Escape)) {
                        nav->State = NavState::Browsing;
                    }
                    if (IsNavConfirmPressed()) {
                        if (!nav->SliderInputBuf.empty()) {
                            float parsed = 0.f;
                            auto [ptr, ec] = std::from_chars(nav->SliderInputBuf.data(), nav->SliderInputBuf.data() + nav->SliderInputBuf.size(), parsed);
                            if (ec == std::errc()) {
                                *value = std::clamp(parsed, min_val, max_val);
                            }
                        }
                        nav->State = NavState::Browsing;
                    }
                }
            }

            if (!visible) return;

            Color textColor = isFocused ? ctx->Style.Colors[GuiCol_WindowBg] : (disabled ? ctx->Style.Colors[GuiCol_TextDisabled] : ctx->Style.Colors[GuiCol_Text]);

            std::string valStr;
            if (nav->State == NavState::Interacting && isFocused) {
                bool blink = (static_cast<uint64_t>(ctx->RealTimeSeconds * 1000.0) / 400) % 2 == 0;
                valStr = std::format("[ {}{} ]", nav->SliderInputBuf, blink ? "_" : " ");
            }
            else {
                valStr = std::format("< {:.2f} >", *value);
            }

            float valW = MeasureTextSize(valStr).x;
            float spacing = 12.f;
            float maxLabelW = size.x - nav->PaddingX * 2.f - valW - spacing;

            std::string clippedLabel = ClipTextToWidth(display, maxLabelW);

            GetWindowDrawList()->AddText({ pos.x + nav->PaddingX, pos.y + (size.y - nav->CharHeight) * 0.5f }, textColor, clippedLabel);
            GetWindowDrawList()->AddText({ pos.x + size.x - valW - nav->PaddingX, pos.y + (size.y - nav->CharHeight) * 0.5f }, textColor, valStr);
        }

        inline bool TreeNode(std::string_view name, std::string_view subtitle = "") {
            GuiContext* ctx = Shadow::GetCurrentContext();
            NavContext* nav = GetCurrentNavContext();
            if (!ctx || !nav) return false;

            nav->TreeNodeStack++;

            std::string_view display; size_t id;
            ParseLabel(name, display, id);

            bool disabled = IsDisabled();
            Vec2 pos, size;
            bool isFocused = false;
            int parentColIdx = nav->RenderColumnIdx;
            bool visible = BeginItem(disabled, pos, size, isFocused);

            NavMenuColumn& parentCol = nav->ColumnStack[parentColIdx];

            if (isFocused) {
                parentCol.OpenSubmenuId = id;
            }
            else if (parentCol.OpenSubmenuId == id && (parentCol.FocusIndex != parentCol.ItemCounter - 1)) {
                if (nav->ColumnStack.size() > static_cast<size_t>(parentColIdx + 1)) {
                    nav->ColumnStack.resize(parentColIdx + 1);
                    nav->ActiveColumnIdx = std::min(nav->ActiveColumnIdx, parentColIdx);
                }
                parentCol.OpenSubmenuId = 0;
            }

            bool isSubmenuOpen = (nav->ColumnStack.size() > static_cast<size_t>(parentColIdx + 1)) &&
                (nav->ColumnStack[parentColIdx + 1].Id == id);

            if (isFocused && !disabled) {
                if (IsNavConfirmPressed()) {
                    if (!isSubmenuOpen) {
                        nav->ColumnStack.resize(parentColIdx + 1);

                        NavMenuColumn subCol;
                        subCol.Id = id;
                        subCol.Title = std::string(display);
                        subCol.Subtitle = std::string(subtitle);
                        subCol.Pos = { parentCol.Pos.x + parentCol.Size.x + 8.f, parentCol.Pos.y };
                        subCol.Size = parentCol.Size;
                        subCol.FocusIndex = 0;
                        subCol.ScrollOffset = 0;
                        subCol.ItemCounter = 0;
                        subCol.TotalItems = 0;
                        nav->ColumnStack.push_back(subCol);
                        nav->ActiveColumnIdx = static_cast<int>(nav->ColumnStack.size()) - 1;
                        parentCol.OpenSubmenuId = id;
                        isSubmenuOpen = true;

                        // 吞掉当前帧的回车事件，避免新激活子菜单的首个控件同帧触发
                        ConsumeNavConfirm();
                    }
                    else {
                        nav->ActiveColumnIdx = parentColIdx + 1;
                        // 吞掉当前帧的回车事件
                        ConsumeNavConfirm();
                    }
                }
            }

            if (visible) {
                Color textColor = isFocused ? ctx->Style.Colors[GuiCol_WindowBg] : (disabled ? ctx->Style.Colors[GuiCol_TextDisabled] : ctx->Style.Colors[GuiCol_Text]);
                float arrowW = MeasureTextSize(">>").x;
                float maxLabelW = size.x - nav->PaddingX * 2.f - arrowW - 14.f;

                std::string clipped = ClipTextToWidth(display, maxLabelW);

                GetWindowDrawList()->AddText({ pos.x + nav->PaddingX, pos.y + (size.y - nav->CharHeight) * 0.5f }, textColor, clipped);
                GetWindowDrawList()->AddText({ pos.x + size.x - arrowW - nav->PaddingX, pos.y + (size.y - nav->CharHeight) * 0.5f }, textColor, ">>");
            }

            if (isSubmenuOpen) {
                nav->RenderColumnIdx = parentColIdx + 1;
            }

            return isSubmenuOpen;
        }

        inline void TreePop() {
            if (NavContext* nav = GetCurrentNavContext()) {
                nav->TreeNodeStack--;
                if (nav->RenderColumnIdx > 0) {
                    nav->RenderColumnIdx--;
                }
            }
        }

        inline void HotKey(std::string_view name, int* hotkey, bool* is_active, HotkeyMode* mode) {
            GuiContext* ctx = Shadow::GetCurrentContext();
            NavContext* nav = GetCurrentNavContext();
            if (!ctx || !nav) return;

            RegisterHotkey(hotkey, mode, is_active);

            std::string_view display; size_t id;
            ParseLabel(name, display, id);

            bool disabled = IsDisabled();
            Vec2 pos, size;
            bool isFocused = false;
            bool visible = BeginItem(disabled, pos, size, isFocused);

            if (isFocused && !disabled) {
                nav->CurrentItemConsumesLeftRight = true;

                if (nav->State != NavState::BindingKey) {
                    if (IsNavKeyJustPressed(ShadowKey_LeftArrow))  nav->SubFocus = 0;
                    if (IsNavKeyJustPressed(ShadowKey_RightArrow)) nav->SubFocus = 1;

                    if (IsNavConfirmPressed()) {
                        if (nav->SubFocus == 0) {
                            nav->State = NavState::BindingKey;
                            nav->HK_AssignTarget = hotkey;
                        }
                        else {
                            int m = (static_cast<int>(*mode) + 1) % 5;
                            *mode = static_cast<HotkeyMode>(m);
                        }
                    }
                }
                else {
                    for (ShadowKey key = 1; key < ShadowKey_COUNT; ++key) {
                        if (key == ShadowKey_Enter || key == ShadowKey_KeypadEnter) continue;
                        if (ctx->KeyPressed[key]) {
                            if (key == ShadowKey_Escape) *hotkey = ShadowKey_None;
                            else *hotkey = key;
                            nav->State = NavState::Browsing;
                            nav->HK_AssignTarget = nullptr;
                            break;
                        }
                    }
                }
            }

            if (!visible) return;

            Color textColor = isFocused ? ctx->Style.Colors[GuiCol_WindowBg] : (disabled ? ctx->Style.Colors[GuiCol_TextDisabled] : ctx->Style.Colors[GuiCol_Text]);

            std::string keyName = (nav->State == NavState::BindingKey && isFocused) ? "[Press Key]" : std::format("[{}]", GetKeyName(*hotkey));
            std::vector<std::string> modeStrs = { "None", "Hold On", "Toggle", "Hold Off", "Always" };
            std::string modeStr = std::format("<{}>", modeStrs[static_cast<int>(*mode)]);

            float modeW = MeasureTextSize(modeStr).x;
            float keyW = MeasureTextSize(keyName).x;
            float spaceW = MeasureTextSize(" ").x * 1.5f;
            float totalRightW = keyW + modeW + spaceW;
            float maxLabelW = size.x - nav->PaddingX * 2.f - totalRightW - 14.f;

            std::string clippedLabel = ClipTextToWidth(display, maxLabelW);

            GetWindowDrawList()->AddText({ pos.x + nav->PaddingX, pos.y + (size.y - nav->CharHeight) * 0.5f }, textColor, clippedLabel);

            Vec2 keyPos = { pos.x + size.x - totalRightW - nav->PaddingX, pos.y + (size.y - nav->CharHeight) * 0.5f };
            Vec2 modePos = { keyPos.x + keyW + spaceW, keyPos.y };

            if (isFocused) {
                if (nav->SubFocus == 0) {
                    GetWindowDrawList()->AddRectFilled({ keyPos.x - 4.f, pos.y + 4.f }, { keyW + 8.f, size.y - 8.f }, ctx->Style.Colors[GuiCol_WindowBg]);
                    GetWindowDrawList()->AddText(keyPos, ctx->Style.Colors[GuiCol_TextHighlight], keyName);
                    GetWindowDrawList()->AddText(modePos, ctx->Style.Colors[GuiCol_WindowBg], modeStr);
                }
                else {
                    GetWindowDrawList()->AddText(keyPos, ctx->Style.Colors[GuiCol_WindowBg], keyName);
                    GetWindowDrawList()->AddRectFilled({ modePos.x - 4.f, pos.y + 4.f }, { modeW + 8.f, size.y - 8.f }, ctx->Style.Colors[GuiCol_WindowBg]);
                    GetWindowDrawList()->AddText(modePos, ctx->Style.Colors[GuiCol_TextHighlight], modeStr);
                }
            }
            else {
                GetWindowDrawList()->AddText(keyPos, textColor, keyName);
                GetWindowDrawList()->AddText(modePos, textColor, modeStr);
            }
        }

        inline void ColorPicker(std::string_view name, float* r, float* g, float* b, float* a = nullptr) {
            GuiContext* ctx = Shadow::GetCurrentContext();
            NavContext* nav = GetCurrentNavContext();
            if (!ctx || !nav) return;

            std::string_view display; size_t id;
            ParseLabel(name, display, id);

            bool disabled = IsDisabled();
            Vec2 pos, size;
            bool isFocused = false;
            bool visible = BeginItem(disabled, pos, size, isFocused);

            if (isFocused && !disabled) {
                if (IsNavConfirmPressed()) {
                    nav->CP_Open = !nav->CP_Open;
                    if (nav->CP_Open) {
                        nav->CP_ActiveId = id;
                        nav->CP_TargetR = r;
                        nav->CP_TargetG = g;
                        nav->CP_TargetB = b;
                        nav->CP_TargetA = a;
                        ctx->ColorPickerR = r;
                        ctx->ColorPickerG = g;
                        ctx->ColorPickerB = b;
                        ctx->ColorPickerA = a;
                        nav->CP_Focus = 0;
                        RGBtoHSV(*r, *g, *b, ctx->ColorPickerH, ctx->ColorPickerS, ctx->ColorPickerV);
                    }
                    else {
                        if (ctx->ActiveInputId == HashString("CPHexInput")) {
                            ctx->ActiveInputId = 0;
                        }
                    }
                    ConsumeNavConfirmPressed();
                }
            }

            if (!visible) return;

            Color textColor = isFocused ? ctx->Style.Colors[GuiCol_WindowBg] : (disabled ? ctx->Style.Colors[GuiCol_TextDisabled] : ctx->Style.Colors[GuiCol_Text]);

            float previewSize = std::max(16.f, std::round(nav->CharHeight * 0.95f));
            float maxLabelW = size.x - nav->PaddingX * 2.f - previewSize - 14.f;

            std::string clipped = ClipTextToWidth(display, maxLabelW);

            GetWindowDrawList()->AddText({ pos.x + nav->PaddingX, pos.y + (size.y - nav->CharHeight) * 0.5f }, textColor, clipped);

            Vec2 previewPos = { pos.x + size.x - previewSize - nav->PaddingX, pos.y + (size.y - previewSize) * 0.5f };

            float globalAlpha = ctx->Style.Colors[GuiCol_ColorPickerLight].a;
            if (disabled) globalAlpha *= 0.5f;

            Color cbLight = ctx->Style.Colors[GuiCol_CheckerboardLight];
            Color cbDark = ctx->Style.Colors[GuiCol_CheckerboardDark];

            float currentA = a ? *a : 1.0f;
            int checkerSize = std::max(3, static_cast<int>(previewSize / 4.f));

            for (int y = 0; y < static_cast<int>(previewSize); y += checkerSize) {
                for (int x = 0; x < static_cast<int>(previewSize); x += checkerSize) {
                    bool isWhite = ((x / checkerSize) + (y / checkerSize)) % 2 == 0;
                    Color bgCol = isWhite ? cbLight : cbDark;

                    float finalR = *r * currentA + bgCol.r * (1.f - currentA);
                    float finalG = *g * currentA + bgCol.g * (1.f - currentA);
                    float finalB = *b * currentA + bgCol.b * (1.f - currentA);

                    float drawX = previewPos.x + x;
                    float drawY = previewPos.y + y;
                    float w = std::min(static_cast<float>(checkerSize), previewSize - x);
                    float h = std::min(static_cast<float>(checkerSize), previewSize - y);

                    GetWindowDrawList()->AddRectFilled({ drawX, drawY }, { w, h }, { finalR, finalG, finalB, globalAlpha });
                }
            }
        }

        inline void ColorPicker(std::string_view name, Color* color) {
            if (color) {
                ColorPicker(name, &color->r, &color->g, &color->b, &color->a);
            }
        }

        // --- 结束渲染与按键分发（严格各列边界计算） ---

        inline void End() {
            GuiContext* ctx = Shadow::GetCurrentContext();
            NavContext* nav = GetCurrentNavContext();
            if (!ctx || !nav) return;

            nav->BeginStack--;

            if (nav->ColumnStack.empty()) {
                CheckAndDrawErrors();
                return;
            }

            for (int colIdx = 0; colIdx < static_cast<int>(nav->ColumnStack.size()); ++colIdx) {
                NavMenuColumn& col = nav->ColumnStack[colIdx];
                bool isActiveCol = (colIdx == nav->ActiveColumnIdx);

                // 底部状态栏自适应与超长文本裁切防重叠
                Vec2 footerPos = { col.Pos.x, col.Pos.y + col.Size.y - nav->FooterHeight };
                GetWindowDrawList()->AddRectFilled(footerPos, { col.Size.x, nav->FooterHeight }, ctx->Style.Colors[GuiCol_TitleBarBg]);
                GetWindowDrawList()->AddLine(footerPos, { col.Pos.x + col.Size.x, footerPos.y }, ctx->Style.Colors[GuiCol_Border], 1.5f);

                // 右侧索引/页码文本构建与安全限制
                std::string subText;
                if (!col.Subtitle.empty()) {
                    subText = std::format("{} [{}/{}]", col.Subtitle, col.TotalItems > 0 ? (col.FocusIndex + 1) : 0, col.TotalItems);
                }
                else {
                    subText = std::format("[{}/{}]", col.TotalItems > 0 ? (col.FocusIndex + 1) : 0, col.TotalItems);
                }

                // 限制右侧文字最多占当前列宽度的 55%，超出时先裁切自身
                float maxSubW = col.Size.x * 0.55f;
                std::string clippedSubText = ClipTextToWidth(subText, maxSubW);
                float subW = MeasureTextSize(clippedSubText).x;

                // 左侧标题允许的最大宽度（严格限制在当前列 [col.Pos.x, col.Pos.x + col.Size.x] 之内）
                float maxTitleW = std::max(0.f, col.Size.x - subW - nav->PaddingX * 2.f - 8.f);
                std::string clippedTitle = ClipTextToWidth(col.Title, maxTitleW);

                // 绘制当前列的底部信息
                GetWindowDrawList()->AddText({ footerPos.x + col.Size.x - subW - nav->PaddingX, footerPos.y + (nav->FooterHeight - nav->CharHeight) * 0.5f }, ctx->Style.Colors[GuiCol_TextDisabled], clippedSubText);
                GetWindowDrawList()->AddText({ footerPos.x + nav->PaddingX, footerPos.y + (nav->FooterHeight - nav->CharHeight) * 0.5f }, ctx->Style.Colors[GuiCol_Text], clippedTitle);

                // 外部滚动条自适应
                if (isActiveCol && col.TotalItems > nav->MaxVisibleItems) {
                    float trackY = col.Pos.y + nav->HeaderHeight;
                    float trackH = col.Size.y - nav->HeaderHeight - nav->FooterHeight;
                    float scrollbarW = 10.0f;
                    Vec2 trackPos = { col.Pos.x + col.Size.x + 4.f, trackY };

                    GetWindowDrawList()->AddRectFilled(trackPos, { scrollbarW, trackH }, ctx->Style.Colors[GuiCol_FrameBg]);

                    float thumbH = std::max(28.f, (static_cast<float>(nav->MaxVisibleItems) / col.TotalItems) * trackH);
                    float maxScroll = static_cast<float>(col.TotalItems - nav->MaxVisibleItems);
                    float thumbY = trackY + (col.ScrollOffset / maxScroll) * (trackH - thumbH);

                    GetWindowDrawList()->AddRectFilled({ trackPos.x, thumbY }, { scrollbarW, thumbH }, ctx->Style.Colors[GuiCol_SliderGrab]);
                }

                // 导航按键逻辑
                if (isActiveCol && nav->State != NavState::BindingKey && !nav->CP_Open) {
                    if (IsNavKey(ShadowKey_UpArrow)) {
                        if (!col.SelectableIndices.empty()) {
                            auto it = std::lower_bound(col.SelectableIndices.begin(), col.SelectableIndices.end(), col.FocusIndex);
                            if (it == col.SelectableIndices.begin() || it == col.SelectableIndices.end()) {
                                col.FocusIndex = col.SelectableIndices.back();
                            }
                            else {
                                col.FocusIndex = *(--it);
                            }
                        }
                    }
                    if (IsNavKey(ShadowKey_DownArrow)) {
                        if (!col.SelectableIndices.empty()) {
                            auto it = std::upper_bound(col.SelectableIndices.begin(), col.SelectableIndices.end(), col.FocusIndex);
                            if (it == col.SelectableIndices.end()) {
                                col.FocusIndex = col.SelectableIndices.front();
                            }
                            else {
                                col.FocusIndex = *it;
                            }
                        }
                    }

                    if (!nav->CurrentItemConsumesLeftRight) {
                        if (colIdx == 0) {
                            if (IsNavKeyJustPressed(ShadowKey_LeftArrow) && nav->TabCount > 0 && nav->ColumnStack.size() == 1) {
                                nav->ActiveTabIdx = (nav->ActiveTabIdx - 1 + nav->TabCount) % nav->TabCount;
                                col.FocusIndex = 0;
                                col.ScrollOffset = 0;
                            }
                            if (IsNavKeyJustPressed(ShadowKey_RightArrow)) {
                                if (nav->ColumnStack.size() > 1) {
                                    nav->ActiveColumnIdx = 1;
                                }
                                else if (nav->TabCount > 0) {
                                    nav->ActiveTabIdx = (nav->ActiveTabIdx + 1) % nav->TabCount;
                                    col.FocusIndex = 0;
                                    col.ScrollOffset = 0;
                                }
                            }
                        }
                        else {
                            if (IsNavKeyJustPressed(ShadowKey_LeftArrow)) {
                                nav->ActiveColumnIdx = colIdx - 1;
                            }
                            if (IsNavKeyJustPressed(ShadowKey_RightArrow)) {
                                if (colIdx + 1 < static_cast<int>(nav->ColumnStack.size())) {
                                    nav->ActiveColumnIdx = colIdx + 1;
                                }
                            }
                        }
                    }

                    if (IsNavKeyJustPressed(ShadowKey_Tab) && nav->TabCount > 0) {
                        nav->ActiveTabIdx = (nav->ActiveTabIdx + 1) % nav->TabCount;
                        col.FocusIndex = 0;
                        col.ScrollOffset = 0;
                        nav->ColumnStack.resize(1);
                        nav->ActiveColumnIdx = 0;
                    }

                    if (IsNavKeyJustPressed(ShadowKey_Backspace)) {
                        if (nav->ColumnStack.size() > 1) {
                            nav->ColumnStack.pop_back();
                            nav->ActiveColumnIdx = std::min(nav->ActiveColumnIdx, static_cast<int>(nav->ColumnStack.size()) - 1);
                        }
                    }
                }
            }

            // 2. 渲染 ColorPicker 调色盘
            if (nav->CP_Open && nav->CP_TargetR) {
                NavMenuColumn& lastCol = nav->ColumnStack.back();
                float padding = ctx->Style.CPPadding;
                float svSize = ctx->Style.CPSVSize;
                float hueWidth = ctx->Style.CPHueWidth;
                float alphaWidth = ctx->Style.CPAlphaWidth;
                float spacing = ctx->Style.CPSpacing;

                float hexBoxHeight = std::max(24.f, ctx->ItemHeight + 4.f);
                float popupWidth = padding * 2.f + svSize + spacing * 2.f + hueWidth + (nav->CP_TargetA ? (alphaWidth + spacing) : 0.f);
                float popupHeight = padding * 2.f + svSize + spacing + hexBoxHeight;

                Vec2 cpPos = { lastCol.Pos.x + lastCol.Size.x + 8.f, lastCol.Pos.y + nav->HeaderHeight };
                Vec2 cpSize = { popupWidth, popupHeight };

                GetWindowDrawList()->AddRectFilled(cpPos, cpSize, ctx->Style.Colors[GuiCol_PopupBg]);
                GetWindowDrawList()->AddRect(cpPos, cpSize, ctx->Style.Colors[GuiCol_PopupBorder], 1.5f);

                Vec2 svPos = { cpPos.x + padding, cpPos.y + padding };
                Vec2 huePos = { svPos.x + svSize + spacing, svPos.y };
                Vec2 alphaPos = { huePos.x + hueWidth + spacing, svPos.y };
                Vec2 hexPos = { svPos.x, svPos.y + svSize + spacing };
                Vec2 hexSize = { popupWidth - padding * 2.f, hexBoxHeight };

                float pickerAlpha = ctx->Style.Colors[GuiCol_ColorPickerLight].a;
                Color shadowCol = ctx->Style.Colors[GuiCol_ColorPickerShadow];
                Color cbLight = ctx->Style.Colors[GuiCol_CheckerboardLight];
                Color cbDark = ctx->Style.Colors[GuiCol_CheckerboardDark];

                // SV 2D 方块
                int svSteps = std::max(2, static_cast<int>(svSize));
                float svStepSize = svSize / svSteps;
                for (int i = 0; i < svSteps; ++i) {
                    float s = (float)i / (svSteps - 1);
                    float pr, pg, pb;
                    HSVtoRGB(ctx->ColorPickerH, s, 1.0f, pr, pg, pb);
                    GetWindowDrawList()->AddRectFilled({ svPos.x + i * svStepSize, svPos.y }, { svStepSize, svSize }, { pr, pg, pb, pickerAlpha });
                }
                for (int j = 0; j < svSteps; ++j) {
                    float v = 1.0f - (float)j / (svSteps - 1);
                    float drawAlpha = 1.0f - v;
                    GetWindowDrawList()->AddRectFilled({ svPos.x, svPos.y + j * svStepSize }, { svSize, svStepSize }, { shadowCol.r, shadowCol.g, shadowCol.b, drawAlpha * shadowCol.a });
                }

                // Hue 彩虹条
                int hueSteps = std::max(2, static_cast<int>(svSize));
                float hueStepSize = svSize / hueSteps;
                for (int i = 0; i < hueSteps; ++i) {
                    float h = (float)i / (hueSteps - 1);
                    float pr, pg, pb;
                    HSVtoRGB(h, 1.f, 1.f, pr, pg, pb);
                    GetWindowDrawList()->AddRectFilled({ huePos.x, huePos.y + i * hueStepSize }, { hueWidth, hueStepSize }, { pr, pg, pb, pickerAlpha });
                }

                // Alpha 棋盘与渐变
                if (nav->CP_TargetA) {
                    int alphaSteps = std::max(2, static_cast<int>(svSize));
                    float alphaStepSize = svSize / alphaSteps;
                    int checkerSize = 5;
                    for (int i = 0; i < alphaSteps; ++i) {
                        float drawAlpha = 1.0f - (float)i / (alphaSteps - 1);
                        float drawY = alphaPos.y + i * alphaStepSize;
                        for (int x = 0; x < alphaWidth; x += checkerSize) {
                            float drawX = alphaPos.x + x;
                            float w = std::min((float)checkerSize, alphaWidth - x);
                            int checkY = static_cast<int>((drawY - alphaPos.y) / checkerSize);
                            int checkX = x / checkerSize;
                            bool isWhite = (checkX + checkY) % 2 == 0;
                            Color bgCol = isWhite ? cbLight : cbDark;

                            float finalR = *nav->CP_TargetR * drawAlpha + bgCol.r * (1.f - drawAlpha);
                            float finalG = *nav->CP_TargetG * drawAlpha + bgCol.g * (1.f - drawAlpha);
                            float finalB = *nav->CP_TargetB * drawAlpha + bgCol.b * (1.f - drawAlpha);

                            GetWindowDrawList()->AddRectFilled({ drawX, drawY }, { w, alphaStepSize }, { finalR, finalG, finalB, pickerAlpha });
                        }
                    }
                }

                // Hex 输入框逻辑与渲染
                size_t hexId = HashString("CPHexInput");
                int hexFocusIdx = nav->CP_TargetA ? 3 : 2;
                int totalCPFocus = hexFocusIdx + 1;

                if (nav->CP_Focus == hexFocusIdx) {
                    ctx->ActiveInputId = hexId;
                }
                else if (ctx->ActiveInputId == hexId) {
                    ctx->ActiveInputId = 0;
                }

                if (ctx->ActiveInputId != hexId) {
                    uint8_t r8 = static_cast<uint8_t>(*nav->CP_TargetR * 255.f);
                    uint8_t g8 = static_cast<uint8_t>(*nav->CP_TargetG * 255.f);
                    uint8_t b8 = static_cast<uint8_t>(*nav->CP_TargetB * 255.f);
                    uint8_t a8 = nav->CP_TargetA ? static_cast<uint8_t>(*nav->CP_TargetA * 255.f) : 255;
                    ctx->InputBuffers[hexId] = std::format("{:02X}{:02X}{:02X}{:02X}", r8, g8, b8, a8);
                }

                bool hexChanged = InputTextEx(hexId, hexPos, hexSize, ctx->InputBuffers[hexId], ShadowInputTextFlags_CharsHexadecimal | ShadowInputTextFlags_CharsUppercase, true);
                if (hexChanged) {
                    ApplyHexInput(hexId);
                }

                // 指示器光标
                Vec2 cursorSV = { svPos.x + ctx->ColorPickerS * svSize, svPos.y + (1.f - ctx->ColorPickerV) * svSize };
                GetWindowDrawList()->AddRect({ cursorSV.x - 4.f, cursorSV.y - 4.f }, { 8.f, 8.f }, ctx->Style.Colors[GuiCol_ColorPickerDark]);
                GetWindowDrawList()->AddRect({ cursorSV.x - 3.f, cursorSV.y - 3.f }, { 6.f, 6.f }, ctx->Style.Colors[GuiCol_ColorPickerLight]);
                GetWindowDrawList()->AddRectFilled({ cursorSV.x - 2.f, cursorSV.y - 2.f }, { 4.f, 4.f }, { *nav->CP_TargetR, *nav->CP_TargetG, *nav->CP_TargetB, pickerAlpha });

                Vec2 cursorHue = { huePos.x - 2.f, huePos.y + ctx->ColorPickerH * svSize - 2.f };
                GetWindowDrawList()->AddRect(cursorHue, { hueWidth + 4.f, 4.f }, ctx->Style.Colors[GuiCol_ColorPickerDark]);
                GetWindowDrawList()->AddRect({ cursorHue.x + 1.f, cursorHue.y + 1.f }, { hueWidth + 2.f, 2.f }, ctx->Style.Colors[GuiCol_ColorPickerLight]);

                if (nav->CP_TargetA) {
                    Vec2 cursorAlpha = { alphaPos.x - 2.f, alphaPos.y + (1.f - *nav->CP_TargetA) * svSize - 2.f };
                    GetWindowDrawList()->AddRect(cursorAlpha, { alphaWidth + 4.f, 4.f }, ctx->Style.Colors[GuiCol_ColorPickerDark]);
                    GetWindowDrawList()->AddRect({ cursorAlpha.x + 1.f, cursorAlpha.y + 1.f }, { alphaWidth + 2.f, 2.f }, ctx->Style.Colors[GuiCol_ColorPickerLight]);
                }

                // 焦点高亮边框
                if (nav->CP_Focus == 0) GetWindowDrawList()->AddRect({ svPos.x - 2.f, svPos.y - 2.f }, { svSize + 4.f, svSize + 4.f }, ctx->Style.Colors[GuiCol_TextHighlight], 1.5f);
                if (nav->CP_Focus == 1) GetWindowDrawList()->AddRect({ huePos.x - 2.f, huePos.y - 2.f }, { hueWidth + 4.f, svSize + 4.f }, ctx->Style.Colors[GuiCol_TextHighlight], 1.5f);
                if (nav->CP_Focus == 2 && nav->CP_TargetA) GetWindowDrawList()->AddRect({ alphaPos.x - 2.f, alphaPos.y - 2.f }, { alphaWidth + 4.f, svSize + 4.f }, ctx->Style.Colors[GuiCol_TextHighlight], 1.5f);
                if (nav->CP_Focus == hexFocusIdx) GetWindowDrawList()->AddRect({ hexPos.x - 2.f, hexPos.y - 2.f }, { hexSize.x + 4.f, hexSize.y + 4.f }, ctx->Style.Colors[GuiCol_TextHighlight], 1.5f);

                // 按键逻辑
                if (IsNavKeyJustPressed(ShadowKey_Tab)) {
                    nav->CP_Focus = (nav->CP_Focus + 1) % totalCPFocus;
                    if (nav->CP_Focus == hexFocusIdx) {
                        ctx->ActiveInputId = hexId;
                        ctx->InputCursorPos = static_cast<int>(ctx->InputBuffers[hexId].size());
                        ctx->InputSelectionStart = 0;
                        ctx->InputSelectionEnd = static_cast<int>(ctx->InputBuffers[hexId].size());
                    }
                    else {
                        if (ctx->ActiveInputId == hexId) ctx->ActiveInputId = 0;
                    }
                }

                bool isHexFocus = (nav->CP_Focus == hexFocusIdx);

                // 当焦点在 Hex 输入框时，ShadowKey_Backspace 仅用于文本退格删除，不关闭调色盘；非 Hex 焦点时 ShadowKey_Backspace 正常作为返回键关闭调色盘
                if (IsNavKeyJustPressed(ShadowKey_Escape) || (!isHexFocus && (IsNavKeyJustPressed(ShadowKey_Backspace) || IsNavConfirmPressed()))) {
                    nav->CP_Open = false;
                    if (ctx->ActiveInputId == hexId) ctx->ActiveInputId = 0;
                }

                // 各轴调整步长
                static float moveStep = 0.005f;
                if (nav->CP_Focus == 0) { // SV
                    float deltaS = GetNavKeyMoveDelta(ShadowKey_RightArrow, moveStep) - GetNavKeyMoveDelta(ShadowKey_LeftArrow, moveStep);
                    float deltaV = GetNavKeyMoveDelta(ShadowKey_UpArrow, moveStep) - GetNavKeyMoveDelta(ShadowKey_DownArrow, moveStep);

                    if (deltaS != 0.0f || deltaV != 0.0f) {
                        ctx->ColorPickerS = std::clamp(ctx->ColorPickerS + deltaS, 0.f, 1.f);
                        ctx->ColorPickerV = std::clamp(ctx->ColorPickerV + deltaV, 0.f, 1.f);
                        HSVtoRGB(ctx->ColorPickerH, ctx->ColorPickerS, ctx->ColorPickerV, *nav->CP_TargetR, *nav->CP_TargetG, *nav->CP_TargetB);
                    }
                }
                else if (nav->CP_Focus == 1) { // Hue
                    float dec = std::max(GetNavKeyMoveDelta(ShadowKey_UpArrow, moveStep), GetNavKeyMoveDelta(ShadowKey_LeftArrow, moveStep));
                    float inc = std::max(GetNavKeyMoveDelta(ShadowKey_DownArrow, moveStep), GetNavKeyMoveDelta(ShadowKey_RightArrow, moveStep));
                    float deltaH = inc - dec;

                    if (deltaH != 0.0f) {
                        ctx->ColorPickerH = std::clamp(ctx->ColorPickerH + deltaH, 0.f, 1.f);
                        HSVtoRGB(ctx->ColorPickerH, ctx->ColorPickerS, ctx->ColorPickerV, *nav->CP_TargetR, *nav->CP_TargetG, *nav->CP_TargetB);
                    }
                }
                else if (nav->CP_Focus == 2 && nav->CP_TargetA) { // Alpha
                    float inc = std::max(GetNavKeyMoveDelta(ShadowKey_UpArrow, moveStep), GetNavKeyMoveDelta(ShadowKey_RightArrow, moveStep));
                    float dec = std::max(GetNavKeyMoveDelta(ShadowKey_DownArrow, moveStep), GetNavKeyMoveDelta(ShadowKey_LeftArrow, moveStep));
                    float deltaA = inc - dec;

                    if (deltaA != 0.0f) {
                        *nav->CP_TargetA = std::clamp(*nav->CP_TargetA + deltaA, 0.f, 1.f);
                    }
                }
            }

            CheckAndDrawErrors();

            ctx->CurrentWindow = nullptr;
        }
    }
}