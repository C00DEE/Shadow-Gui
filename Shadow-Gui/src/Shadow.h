/*
Credit:
    https://github.com/ocornut/imgui
    https://github.com/Sh0ckFR/Universal-Dear-ImGui-Hook
    https://github.com/Encryqed/Dumper-7
    https://aistudio.google.com/
    https://tsanger.cn/
*/

#pragma once

#if defined(SHADOW_USE_UE_NATIVE)
#include "CoreMinimal.h"
#include "HAL/PlatformApplicationMisc.h"
// #include "Windows/WindowsHWrapper.h"
#else
// #define WIN32_LEAN_AND_MEAN
// #include <windows.h>
#endif

#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <format>
#include <algorithm>
#include <cstdint>
#include <cfloat>
#include <cstring>
#include <vector>
#include <cmath>
#include <bit>
#include <charconv>
#include <array>
#include <ranges>
#include <cstdio>
#include <optional>
#include <fstream>
#include <filesystem>
#include <deque>

namespace Shadow {
    struct Vec2 { float x, y; };
    struct Color { float r, g, b, a; };

    struct ShadowFont {
        void* NativePtr = nullptr;
        constexpr ShadowFont() = default;
        constexpr ShadowFont(void* ptr) : NativePtr(ptr) {}
        constexpr operator void* () const { return NativePtr; }
        constexpr explicit operator bool() const { return NativePtr != nullptr; }
        auto operator<=>(const ShadowFont&) const = default;
        bool operator==(const ShadowFont& other) const = default;
    };

    struct ShadowTexture {
        void* NativePtr = nullptr;
        constexpr ShadowTexture() = default;
        constexpr ShadowTexture(void* ptr) : NativePtr(ptr) {}
        constexpr operator void* () const { return NativePtr; }
        constexpr explicit operator bool() const { return NativePtr != nullptr; }
        auto operator<=>(const ShadowTexture&) const = default;
        bool operator==(const ShadowTexture& other) const = default;
    };

    using MeasureTextFn = Vec2(*)(ShadowFont font, float fontScale, bool noSDF, std::string_view text);
    using LoadTextureFromBufferFn = ShadowTexture(*)(const unsigned char* BufferData, size_t BufferSize);
    using LoadTextureFromFileFn = ShadowTexture(*)(const wchar_t* FilePath);
    using LoadFontFromFileFn = ShadowFont(*)(const wchar_t* FilePath, int32_t FontSize);
    using LoadFontFromBufferFn = ShadowFont(*)(const unsigned char* BufferData, size_t BufferSize, int32_t FontSize);
    using SetClipboardTextFn = void(*)(std::string_view text);
    using GetClipboardTextFn = std::string(*)();

    // 字符编码与输入范围配置常量
    constexpr uint32_t UNICODE_REPLACEMENT_CHAR = 0xFFFD;
    constexpr unsigned int ASCII_PRINTABLE_MIN = 32;
    constexpr unsigned int ASCII_PRINTABLE_MAX = 127;
    constexpr uint32_t UNICODE_PRINTABLE_MIN = 32;
    constexpr uint32_t UNICODE_DEL_CHAR = 127;
    constexpr uint32_t UNICODE_C1_CONTROL_MIN = 0x80;
    constexpr uint32_t UNICODE_C1_CONTROL_MAX = 0x9F;
    constexpr uint32_t UNICODE_SURROGATE_HIGH_MIN = 0xD800;
    constexpr uint32_t UNICODE_SURROGATE_HIGH_MAX = 0xDBFF;
    constexpr uint32_t UNICODE_SURROGATE_LOW_MIN = 0xDC00;
    constexpr uint32_t UNICODE_SURROGATE_LOW_MAX = 0xDFFF;
    constexpr uint32_t UNICODE_BMP_SUPPLEMENT_BASE = 0x10000;
    constexpr uint32_t UNICODE_MAX_CODEPOINT = 0x10FFFF;
    constexpr uint32_t UTF8_1BYTE_MAX = 0x7F;
    constexpr uint32_t UTF8_2BYTE_MAX = 0x7FF;
    constexpr uint32_t UTF8_3BYTE_MAX = 0xFFFF;
    constexpr uint8_t  UTF8_CONTINUATION_MASK = 0xC0;
    constexpr uint8_t  UTF8_CONTINUATION_VALUE = 0x80;
    constexpr uint32_t ASCII_CASE_OFFSET = 32;

    // 长文本与密码输入框可见区域裁剪搜索配置常量
    constexpr size_t INPUT_TEXT_SEARCH_CHUNK_BYTES = 64;
    constexpr size_t INPUT_TEXT_PASSWORD_EXTRA_CHARS = 4;
    constexpr float  INPUT_TEXT_MIN_CHAR_WIDTH_FALLBACK = 1.0f;

    // 字体相关默认配置常量
    constexpr int32_t DEFAULT_FONT_SIZE = 0;
    constexpr int32_t MIN_VALID_FONT_SIZE = 1;

    // 伽马校正相关配置常量
    constexpr float DEFAULT_GAMMA = 1.0f;
    constexpr float MIN_GAMMA_VALUE = 0.0001f;

    // 圆角边框折线拟合段数（每个角），配置越大越圆滑
    constexpr int RECT_ROUNDING_SEGMENTS = 6;

    // 贝塞尔曲线自适应细分与折线斜接配置常量
    constexpr float BEZIER_TESSELLATION_TOLERANCE = 0.5f;
    constexpr int   BEZIER_TESSELLATION_MAX_DEPTH = 10;
    constexpr float POLYLINE_MIN_SEGMENT_LEN_SQ = 1e-6f;
    constexpr float POLYLINE_MIN_STEP_SQ = 0.0625f;

    // 空心圆自适应折线拟合配置常量
    constexpr float CIRCLE_TESSELLATION_MAX_ERROR = 0.30f;
    constexpr int   CIRCLE_AUTO_MIN_SEGMENTS = 12;
    constexpr int   CIRCLE_AUTO_MAX_SEGMENTS = 512;
    constexpr float SHADOW_TWO_PI = 6.28318530717958647692f;
    constexpr float SHADOW_PI = 3.14159265358979323846f;

    // ResizeGrip 圆角逐行扫描时的行高（像素）
    constexpr float RESIZE_GRIP_SCANLINE_HEIGHT = 1.0f;

    // 圆角装饰带逐行裁剪扫描时的行高（像素）
    constexpr float ROUNDED_BAND_SCANLINE_HEIGHT = 1.0f;

    // 圆角内接安全边距系数：1 - 1/sqrt(2)，使矩形四角恰好落在圆弧内侧
    constexpr float ROUNDED_CORNER_INSET_FACTOR = 0.2928932188f;

    // ResizeGrip 沿 45 度角保持恒定视觉厚度所需的圆角补偿系数：2 - sqrt(2)
    constexpr float RESIZE_GRIP_DIAGONAL_OFFSET_FACTOR = 0.5857864376f;

    // 默认圆角配置常量
    constexpr float DEFAULT_WINDOW_ROUNDING = 0.0f;
    constexpr float DEFAULT_CHILD_ROUNDING = 0.0f;
    constexpr float DEFAULT_POPUP_ROUNDING = 0.0f;
    constexpr float DEFAULT_FRAME_ROUNDING = 0.0f;
    constexpr float DEFAULT_SCROLLBAR_ROUNDING = 5.0f;
    constexpr float DEFAULT_GRAB_ROUNDING = 0.0f;
    constexpr float DEFAULT_TAB_ROUNDING = 0.0f;

    enum class HotkeyMode {
        None,
        HoldOn,
        ToggleOn,
        HoldOff,
        AlwaysOn
    };

    // 颜色枚举与样式
    enum GuiCol_ {
        GuiCol_WindowBg,
        GuiCol_TitleBarBg,
        GuiCol_Text,
        GuiCol_TextDisabled,
        GuiCol_TextHighlight,
        GuiCol_Button,
        GuiCol_ButtonHovered,
        GuiCol_FrameBg,
        GuiCol_FrameBgHovered,
        GuiCol_SliderGrab,
        GuiCol_SliderKnob,
        GuiCol_CheckMark,
        GuiCol_Separator,
        GuiCol_PopupBg,
        GuiCol_PopupBorder,
        GuiCol_ResizeGrip,
        GuiCol_ResizeGripHovered,
        GuiCol_ResizeGripActive,
        GuiCol_Tab,
        GuiCol_TabHovered,
        GuiCol_TabActive,
        GuiCol_ActiveIndicator,
        GuiCol_InactiveIndicator,
        GuiCol_Border,
        GuiCol_ErrorText,
        GuiCol_TextShadow,
        GuiCol_TextOutline,
        GuiCol_ColorPickerDark,
        GuiCol_ColorPickerLight,
        GuiCol_CheckerboardLight,
        GuiCol_CheckerboardDark,
        GuiCol_ColorPickerShadow,
        GuiCol_ControlDisabled,
        GuiCol_SwitchBg,
        GuiCol_SwitchBgHovered,
        GuiCol_SwitchBgActive,
        GuiCol_SwitchBgActiveHovered,
        GuiCol_SwitchKnob,
        GuiCol_DropdownActive,
        GuiCol_Transparent,

        GuiCol_COUNT
    };

    enum GuiStyleVar_ {
        GuiStyleVar_Alpha,
        GuiStyleVar_WindowPadding,
        GuiStyleVar_FramePadding,
        GuiStyleVar_ItemSpacing,
        GuiStyleVar_ScrollbarSize,
        GuiStyleVar_ScrollbarMargin,
        GuiStyleVar_ResizeGripSize,
        GuiStyleVar_TabExtraWidth,
        GuiStyleVar_ControlOffsetMin,
        GuiStyleVar_ControlOffsetRatio,
        GuiStyleVar_CPPadding,
        GuiStyleVar_CPSVSize,
        GuiStyleVar_CPHueWidth,
        GuiStyleVar_CPAlphaWidth,
        GuiStyleVar_CPSpacing,
        GuiStyleVar_WindowMinSize,
        GuiStyleVar_FontScaleDpi,
        GuiStyleVar_IndentSpacing,

        // 圆角控制 StyleVar
        GuiStyleVar_WindowRounding,
        GuiStyleVar_ChildRounding,
        GuiStyleVar_PopupRounding,
        GuiStyleVar_FrameRounding,
        GuiStyleVar_ScrollbarRounding,
        GuiStyleVar_GrabRounding,
        GuiStyleVar_TabRounding,

        GuiStyleVar_COUNT
    };
    using GuiStyleVar = int;

    struct GuiStyleMod {
        int Idx;
        union {
            float BackupFloat;
            Vec2 BackupVec2;
        };
        GuiStyleMod(int idx, float val) : Idx(idx), BackupFloat(val) {}
        GuiStyleMod(int idx, Vec2 val) : Idx(idx), BackupVec2(val) {}
    };

    struct GuiColorMod {
        int ColIdx;
        Color BackupColor;
    };

    enum ShadowChannel_ {
        Channel_Background = 0,
        Channel_Midground = 1,
        Channel_Foreground = 2
    };
    using ShadowChannel = int;

    enum ShadowWindowFlags_ {
        ShadowWindowFlags_None = 0,
        ShadowWindowFlags_NoResize = 1 << 0,
        ShadowWindowFlags_NoMove = 1 << 1,
        ShadowWindowFlags_NoScrollbar = 1 << 2,
        ShadowWindowFlags_NoTitleBar = 1 << 5,
        ShadowWindowFlags_NoMouseInputs = 1 << 6,
        ShadowWindowFlags_MenuBar = 1 << 7,

        ShadowWindowFlags_TextAlignLeft = 0,
        ShadowWindowFlags_TextAlignCenter = 1 << 3,
        ShadowWindowFlags_TextAlignRight = 1 << 4,
    };
    using ShadowWindowFlags = int;

    enum ShadowDrawFlags_ {
        ShadowDrawFlags_None = 0,
        ShadowDrawFlags_Closed = 1 << 0,            // AddPolyline() / AddArc(): 闭合折线首尾相连
        ShadowDrawFlags_RoundCaps = 1 << 1,         // AddArcFilled(): 圆角端帽
        ShadowDrawFlags_RoundCornersNone = 1 << 8,  // 禁用所有圆角
        ShadowDrawFlags_RoundCornersTopLeft = 1 << 4,  // 左上圆角
        ShadowDrawFlags_RoundCornersTopRight = 1 << 5,  // 右上圆角
        ShadowDrawFlags_RoundCornersBottomLeft = 1 << 6,  // 左下圆角
        ShadowDrawFlags_RoundCornersBottomRight = 1 << 7,  // 右下圆角
        ShadowDrawFlags_RoundCornersTop = ShadowDrawFlags_RoundCornersTopLeft | ShadowDrawFlags_RoundCornersTopRight,
        ShadowDrawFlags_RoundCornersBottom = ShadowDrawFlags_RoundCornersBottomLeft | ShadowDrawFlags_RoundCornersBottomRight,
        ShadowDrawFlags_RoundCornersLeft = ShadowDrawFlags_RoundCornersTopLeft | ShadowDrawFlags_RoundCornersBottomLeft,
        ShadowDrawFlags_RoundCornersRight = ShadowDrawFlags_RoundCornersTopRight | ShadowDrawFlags_RoundCornersBottomRight,
        ShadowDrawFlags_RoundCornersAll = ShadowDrawFlags_RoundCornersTopLeft | ShadowDrawFlags_RoundCornersTopRight | ShadowDrawFlags_RoundCornersBottomLeft | ShadowDrawFlags_RoundCornersBottomRight,
    };
    using ShadowDrawFlags = int;

    enum ShadowCond_ {
        ShadowCond_Always = 1 << 0,
        ShadowCond_Once = 1 << 1,
    };
    using ShadowCond = int;

    enum ShadowTabBarFlags_ {
        ShadowTabBarFlags_None = 0,
        ShadowTabBarFlags_Reorderable = 1 << 0,
        ShadowTabBarFlags_FittingPolicyScroll = 1 << 1,
        ShadowTabBarFlags_NoScrollbar = 1 << 2,
    };
    using ShadowTabBarFlags = int;

    enum ShadowColorPickerFlags_ {
        ShadowColorPickerFlags_None = 0,
        ShadowColorPickerFlags_NoText = 1 << 0,
        ShadowColorPickerFlags_NoRightAlign = 1 << 1,
    };
    using ShadowColorPickerFlags = int;

    enum ShadowSliderFlags_ {
        ShadowSliderFlags_None = 0,
        ShadowSliderFlags_NoText = 1 << 0,
        ShadowSliderFlags_NoRightAlign = 1 << 1,
    };
    using ShadowSliderFlags = int;

    enum ShadowHotkeyFlags_ {
        ShadowHotkeyFlags_None = 0,
        ShadowHotkeyFlags_NoText = 1 << 0,
        ShadowHotkeyFlags_NoRightAlign = 1 << 1,
        ShadowHotkeyFlags_NoStateDisplay = 1 << 2,
    };
    using ShadowHotkeyFlags = int;

    enum ShadowComboFlags_ {
        ShadowComboFlags_None = 0,
        ShadowComboFlags_NoText = 1 << 0,
        ShadowComboFlags_NoRightAlign = 1 << 1,
        ShadowComboFlags_FitText = 1 << 2,
    };
    using ShadowComboFlags = int;

    enum ShadowHoveredFlags_ {
        ShadowHoveredFlags_None = 0,
        ShadowHoveredFlags_AllowWhenBlockedByPopup = 1 << 0,
        ShadowHoveredFlags_AllowWhenBlockedByActiveItem = 1 << 1,
        ShadowHoveredFlags_AllowWhenDisabled = 1 << 2,
        ShadowHoveredFlags_Stationary = 1 << 3,
        ShadowHoveredFlags_DelayNone = 1 << 4,
        ShadowHoveredFlags_DelayShort = 1 << 5,
        ShadowHoveredFlags_DelayNormal = 1 << 6,
        ShadowHoveredFlags_NoSharedDelay = 1 << 7,
    };
    using ShadowHoveredFlags = int;

    enum ShadowTreeNodeFlags_ {
        ShadowTreeNodeFlags_None = 0,
        ShadowTreeNodeFlags_DefaultOpen = 1 << 0,
        ShadowTreeNodeFlags_Framed = 1 << 1,
        ShadowTreeNodeFlags_FitText = 1 << 2,
        ShadowTreeNodeFlags_NoIndent = 1 << 3
    };
    using ShadowTreeNodeFlags = int;

    enum ShadowInputTextFlags_ {
        ShadowInputTextFlags_None = 0,
        ShadowInputTextFlags_CharsDecimal = 1 << 0,
        ShadowInputTextFlags_CharsHexadecimal = 1 << 1,
        ShadowInputTextFlags_CharsScientific = 1 << 2,
        ShadowInputTextFlags_CharsUppercase = 1 << 3,
        ShadowInputTextFlags_CharsNoBlank = 1 << 4,
        ShadowInputTextFlags_EscapeClearsAll = 1 << 5,
        ShadowInputTextFlags_ReadOnly = 1 << 6,
        ShadowInputTextFlags_Password = 1 << 7,
        ShadowInputTextFlags_AutoSelectAll = 1 << 8,
        ShadowInputTextFlags_ParseEmptyRefVal = 1 << 9,
        ShadowInputTextFlags_DisplayEmptyRefVal = 1 << 10,
        ShadowInputTextFlags_NoName = 1 << 11,
        ShadowInputTextFlags_AlignCenter = 1 << 12
    };
    using ShadowInputTextFlags = int;

    enum ShadowMouseButton_
    {
        ShadowMouseButton_Left = 0,
        ShadowMouseButton_Right = 1,
        ShadowMouseButton_Middle = 2,
        ShadowMouseButton_COUNT = 5
    };
    using ShadowMouseButton = int;

    enum ShadowKey_ {
        ShadowKey_None = 0,

        ShadowKey_MouseLeft = 1,
        ShadowKey_MouseRight,
        ShadowKey_MouseMiddle,
        ShadowKey_MouseX1,
        ShadowKey_MouseX2,

        ShadowKey_Tab,
        ShadowKey_LeftArrow,
        ShadowKey_RightArrow,
        ShadowKey_UpArrow,
        ShadowKey_DownArrow,
        ShadowKey_PageUp,
        ShadowKey_PageDown,
        ShadowKey_Home,
        ShadowKey_End,
        ShadowKey_Insert,
        ShadowKey_Delete,
        ShadowKey_Backspace,
        ShadowKey_Space,
        ShadowKey_Enter,
        ShadowKey_Escape,

        ShadowKey_LeftCtrl,
        ShadowKey_LeftShift,
        ShadowKey_LeftAlt,
        ShadowKey_LeftSuper,
        ShadowKey_RightCtrl,
        ShadowKey_RightShift,
        ShadowKey_RightAlt,
        ShadowKey_RightSuper,
        ShadowKey_CapsLock,
        ShadowKey_ScrollLock,
        ShadowKey_NumLock,
        ShadowKey_PrintScreen,
        ShadowKey_Pause,

        ShadowKey_0, ShadowKey_1, ShadowKey_2, ShadowKey_3, ShadowKey_4,
        ShadowKey_5, ShadowKey_6, ShadowKey_7, ShadowKey_8, ShadowKey_9,

        ShadowKey_A, ShadowKey_B, ShadowKey_C, ShadowKey_D, ShadowKey_E,
        ShadowKey_F, ShadowKey_G, ShadowKey_H, ShadowKey_I, ShadowKey_J,
        ShadowKey_K, ShadowKey_L, ShadowKey_M, ShadowKey_N, ShadowKey_O,
        ShadowKey_P, ShadowKey_Q, ShadowKey_R, ShadowKey_S, ShadowKey_T,
        ShadowKey_U, ShadowKey_V, ShadowKey_W, ShadowKey_X, ShadowKey_Y,
        ShadowKey_Z,

        ShadowKey_F1, ShadowKey_F2, ShadowKey_F3, ShadowKey_F4,
        ShadowKey_F5, ShadowKey_F6, ShadowKey_F7, ShadowKey_F8,
        ShadowKey_F9, ShadowKey_F10, ShadowKey_F11, ShadowKey_F12,
        ShadowKey_F13, ShadowKey_F14, ShadowKey_F15, ShadowKey_F16,
        ShadowKey_F17, ShadowKey_F18, ShadowKey_F19, ShadowKey_F20,
        ShadowKey_F21, ShadowKey_F22, ShadowKey_F23, ShadowKey_F24,

        ShadowKey_Apostrophe,
        ShadowKey_Comma,
        ShadowKey_Minus,
        ShadowKey_Period,
        ShadowKey_Slash,
        ShadowKey_Semicolon,
        ShadowKey_Equal,
        ShadowKey_LeftBracket,
        ShadowKey_Backslash,
        ShadowKey_RightBracket,
        ShadowKey_GraveAccent,

        ShadowKey_Keypad0, ShadowKey_Keypad1, ShadowKey_Keypad2, ShadowKey_Keypad3, ShadowKey_Keypad4,
        ShadowKey_Keypad5, ShadowKey_Keypad6, ShadowKey_Keypad7, ShadowKey_Keypad8, ShadowKey_Keypad9,
        ShadowKey_KeypadDecimal,
        ShadowKey_KeypadDivide,
        ShadowKey_KeypadMultiply,
        ShadowKey_KeypadSubtract,
        ShadowKey_KeypadAdd,
        ShadowKey_KeypadEnter,

        ShadowKey_COUNT
    };
    using ShadowKey = int;

    enum ShadowMouseCursor_ {
        ShadowMouseCursor_None = -1,
        ShadowMouseCursor_Arrow = 0,
        ShadowMouseCursor_TextInput,
        ShadowMouseCursor_ResizeAll,
        ShadowMouseCursor_ResizeNS,
        ShadowMouseCursor_ResizeEW,
        ShadowMouseCursor_ResizeNESW,
        ShadowMouseCursor_ResizeNWSE,
        ShadowMouseCursor_Hand,
        ShadowMouseCursor_NotAllowed,
        ShadowMouseCursor_COUNT
    };
    using ShadowMouseCursor = int;

    enum ShadowConfigFlags_ {
        ShadowConfigFlags_None = 0,
        ShadowConfigFlags_NoMouseCursorChange = 1 << 0,
    };
    using ShadowConfigFlags = int;

    struct GuiStyle {
        Color Colors[GuiCol_COUNT];

        // 尺寸与间距标志配置
        float Alpha = 1.0f;                  // 全局透明度
        Vec2 WindowPadding = { 16.f, 16.f }; // 窗口内边距
        Vec2 FramePadding = { 8.f, 2.f };    // 控件内文本与边缘的间距 (X为水平边距, Y为垂直居中补偿)
        Vec2 ItemSpacing = { 10.f, 8.f };    // 控件之间的水平与垂直间距
        float ScrollbarSize = 10.f;          // 滚动条宽度
        float ScrollbarMargin = 4.f;         // 滚动条与右侧边缘的间距
        float ResizeGripSize = 16.f;         // 右下角缩放手柄尺寸
        float TabExtraWidth = 20.f;          // Tab标签额外预留宽度

        // 圆角控制配置
        float WindowRounding = DEFAULT_WINDOW_ROUNDING;       // 窗口圆角半径
        float ChildRounding = DEFAULT_CHILD_ROUNDING;         // 子窗口/ListBox圆角半径
        float PopupRounding = DEFAULT_POPUP_ROUNDING;         // 弹窗与Tooltip圆角半径
        float FrameRounding = DEFAULT_FRAME_ROUNDING;         // 控件/按钮/输入框圆角半径
        float ScrollbarRounding = DEFAULT_SCROLLBAR_ROUNDING; // 滚动条滑块与轨道圆角半径
        float GrabRounding = DEFAULT_GRAB_ROUNDING;           // 滑块手柄圆角半径
        float TabRounding = DEFAULT_TAB_ROUNDING;             // Tab标签顶部圆角半径

        // 控件特定配置
        float ControlOffsetMin = 120.f;      // 右侧互动控件对齐的最小偏移量
        float ControlOffsetRatio = 0.4f;     // 右侧互动控件偏移量占窗口宽度的比例

        // ColorPicker 弹出层专属配置
        float CPPadding = 8.f;
        float CPSVSize = 200.f;
        float CPHueWidth = 20.f;
        float CPAlphaWidth = 20.f;
        float CPSpacing = 8.f;

        // 窗口最小尺寸 和 FontScaleDpi
        Vec2 WindowMinSize = { 200.f, 150.f };
        float FontScaleDpi = 1.0f;           // 默认 1.0，用于文本与菜单自适应

        // 通用控件间距与尺寸
        float DisabledAlpha = 0.5f;                 // 禁用状态透明度乘数
        float LabelSpacing = 10.f;                  // 标签文本与右侧控件之间的间距
        float WindowScrollBottomPadding = 4.f;      // 窗口滚动区域底部额外留白
        float WindowScrollMinViewHeight = 10.f;     // 窗口滚动区域最小可视高度
        float DefaultItemHeight = 20.f;             // 未测量到字体时的默认控件高度

        // Indent
        float IndentSpacing = 20.f;                 // 默认缩进间距

        // TreeNode
        float TreeNodeArrowSizeRatio = 0.55f;
        float TreeNodeTextSpacing = 8.f;
        float TreeNodeIndent = 20.f;

        // Checkbox
        float CheckboxCheckPaddingRatio = 0.2f;

        // Switch
        float SwitchPadding = 2.f;

        // Combo
        float ComboArrowSizeRatio = 0.5f;
        float ComboMinWidth = 100.f;
        float ComboMinWidthNoRightAlign = 50.f;

        // Slider
        float SliderMinWidth = 50.f;
        float SliderKnobWidth = 4.f;
        float SliderFocusBorderThickness = 1.f;
        float SliderInputExtraWidth = 4.f;
        float SliderKeyboardStepRatio = 0.01f;
        int   SliderDefaultPrecision = 3;

        // ColorPicker
        int   ColorPickerCheckerSize = 5;
        float ColorPickerHexBoxMinHeight = 24.f;
        float ColorPickerHexBoxExtraHeight = 4.f;
        float ColorPickerCursorSize = 8.f;
        float ColorPickerCursorInnerSize = 6.f;
        float ColorPickerCursorCenterSize = 4.f;

        // HotKey
        float HotkeyDotSizeMin = 6.f;
        float HotkeyDotSizeRatio = 0.4f;
        float HotkeyModePopupWidth = 100.f;

        // 窗口/菜单栏/标题栏
        float TitleBarMinHeight = 30.f;
        float TitleBarPaddingY = 10.f;
        float TitleBarTextOffsetX = 10.f;
        float TitleBarTextOffsetY = 7.f;
        float MenuBarBorderThickness = 1.f;

        // Tooltip
        float TooltipOffset = 15.f;
        float TooltipMinSize = 30.f;

        // TabBar
        float TabBarTabSpacing = 5.f;
        float TabBarSeparatorHeight = 2.f;
        float TabBarScrollbarReserve = 4.f;
        float TabBarScrollSpeed = 30.f;

        // 滚动条/列表
        float ScrollbarThumbMinSize = 20.f;
        float ScrollSpeed = 30.f;
        float ListBoxDefaultHeightItems = 5.f;

        // InputText
        float InputTextCursorWidth = 2.f;
        float InputTextSelectionPaddingY = 2.f;
        float InputTextMinWidth = 50.f;
        int   InputTextCursorBlinkIntervalMS = 500;
        float KeyRepeatDelay = 0.250f;               // 键盘长按连发初始延迟 (秒)
        float KeyRepeatRate = 0.050f;                // 键盘长按连发速率 (秒)

        // Menu
        float MenuArrowSizeRatio = 0.55f;
        float MenuArrowSpacing = 10.f;
        float MenuShortcutSpacing = 20.f;

        // Popup
        float PopupBorderInset = 1.f;
        float PopupFillInset = 2.f;
        float PopupInitialSize = 100.f;
        float PopupMinWidth = 10.f;
        float PopupHeightExtra = 4.f;

        // ResizeGrip
        float ResizeGripPad = 3.f;

        // 字体
        float NoSDFFontBaseSize = 100.f;
        float FallbackFontSize = 12.f;
        float FontSizeMin = 1.f;
        float FontSizeMax = 10000.f;

        // 悬停延迟
        float HoverDelayShortMS = 150.f;
        float HoverDelayNormalMS = 400.f;
        float HoverSharedDelayMS = 250.f;
        float MouseStationaryMoveThreshold = 2.f;   // 平方距离阈值 4.0f 的平方根
        float MouseStationaryTimeMS = 150.f;

        float SeparatorHeight = 4.f;
        float SeparatorThickness = 1.f;

        float InputFloatEmptyThreshold = 0.000001f;

        float TextShadowOffsetX = 1.0f;
        float TextShadowOffsetY = 1.0f;
    };

    struct TabDisplayInfo {
        size_t id;
        Vec2 pos;
        Vec2 size;
        std::string display;
        ShadowFont font{};
        float fontScale = 1.0f;
        bool noSDF = false;
    };

    struct FontContext {
        ShadowFont Font{};
        float Scale = 1.0f;
        bool NoSDF = false;
    };

    struct TextOutlineContext {
        bool Outline = true;
        Color OutlineColor = { 0.f, 0.f, 0.f, 1.f };
    };

    struct PlatformImeData {
        bool WantVisible = false;
        Vec2 InputPos = { 0.f, 0.f };
        float InputLineHeight = 0.f;
    };

    enum class ShadowDrawCmdType {
        Line,
        Rect,
        RectFilled,
        Text,
        TriangleFilled,
        Triangle,
        Texture,
        CircleFilled,
        Polyline,
        ConvexPolyFilled,
        ConcavePolyFilled
    };

    struct ShadowDrawCmd {
        ShadowDrawCmdType type;
        Vec2 pos;
        Vec2 size;
        Color color;
        float thickness;
        std::string text;
        ShadowFont font{};
        float fontScale;
        bool clippingEnabled;
        Vec2 clipMin;
        Vec2 clipMax;
        Vec2 p1, p2, p3;
        Color textShadowColor;
        Color textOutlineColor;
        bool textOutline;
        bool noSDF;
        ShadowTexture texture{};
        float rounding = 0.f;
        ShadowDrawFlags flags = ShadowDrawFlags_RoundCornersAll;
        float gamma = DEFAULT_GAMMA;
        std::vector<Vec2> points;
        std::vector<Color> colors;
        bool closed = false;
    };

    struct ShadowDrawList {
        static constexpr size_t PreallocMemorySizeKB = 1024;
        static constexpr size_t PreallocMemorySize = PreallocMemorySizeKB * 1024;
        std::vector<ShadowDrawCmd> CmdBuffer;

        int _ChannelsCurrent = 0;
        int _ChannelsCount = 1;
        std::vector<std::vector<ShadowDrawCmd>> _Channels;

        std::vector<ShadowDrawCmd>& GetCmdBuffer() {
            if (_ChannelsCount > 1 && _ChannelsCurrent >= 0 && _ChannelsCurrent < static_cast<int>(_Channels.size())) {
                return _Channels[_ChannelsCurrent];
            }
            return CmdBuffer;
        }

        ShadowDrawList() {
            // sizeof(ShadowDrawCmd) 大约为 160 字节，此处预分配将会直接在堆上开辟 1MB 左右的空间
            CmdBuffer.reserve(PreallocMemorySize / sizeof(ShadowDrawCmd));
            // 预分配通道数组，避免首次 ChannelsSplit 时重新分配导致闪烁
            _Channels.resize(8);
        }

        void Clear() {
            CmdBuffer.clear();
            _ChannelsCount = 1;
            _ChannelsCurrent = 0;
            for (auto& ch : _Channels) {
                ch.clear();
            }
        }

        void ChannelsSplit(int count);
        void SetChannel(int channel_idx);
        void ChannelsMerge();

        void AddLine(Vec2 start, Vec2 end, Color color, float thickness = 1.0f);
        void AddPolyline(const Vec2* points, int num_points, Color color, float thickness = 1.0f, ShadowDrawFlags flags = ShadowDrawFlags_None);
        void AddPolyline(const Vec2* points, const Color* colors, int num_points, float thickness = 1.0f, ShadowDrawFlags flags = ShadowDrawFlags_None);
        void AddBezierCubic(Vec2 p1, Vec2 p2, Vec2 p3, Vec2 p4, Color color, float thickness = 1.0f, int num_segments = 0, ShadowDrawFlags flags = ShadowDrawFlags_None);
        void AddBezierQuadratic(Vec2 p1, Vec2 p2, Vec2 p3, Color color, float thickness = 1.0f, int num_segments = 0, ShadowDrawFlags flags = ShadowDrawFlags_None);
        void AddRect(Vec2 pos, Vec2 size, Color color, float thickness = 1.0f, float rounding = 0.f, ShadowDrawFlags flags = ShadowDrawFlags_RoundCornersAll);
        void AddRectFilled(Vec2 pos, Vec2 size, Color color, float rounding = 0.f, ShadowDrawFlags flags = ShadowDrawFlags_RoundCornersAll);
        void AddCircle(Vec2 center, float radius, Color color, int num_segments = 0, float thickness = 1.0f, ShadowDrawFlags flags = ShadowDrawFlags_None);
        void AddCircleFilled(Vec2 center, float radius, Color color);
        void AddArc(Vec2 center, float radius, float a_min, float a_max, Color color, float thickness = 1.0f, int num_segments = 0, ShadowDrawFlags flags = ShadowDrawFlags_None);
        void AddArcFilled(Vec2 center, float inner_radius, float outer_radius, float a_min, float a_max, Color color, int num_segments = 0, ShadowDrawFlags flags = ShadowDrawFlags_None);
        void AddGrid(Vec2 pos, Vec2 size, float step, Color color, float thickness = 1.0f);
        void AddTexture(Vec2 pos, Vec2 size, Color color, ShadowTexture texture = {});
        void AddTriangle(Vec2 p1, Vec2 p2, Vec2 p3, Color color, float thickness = 1.0f);
        void AddTriangleFilled(Vec2 p1, Vec2 p2, Vec2 p3, Color color);
        void AddConvexPolyFilled(const Vec2* points, int num_points, Color color, ShadowDrawFlags flags = ShadowDrawFlags_None);
        void AddConcavePolyFilled(const Vec2* points, int num_points, Color color);
        void AddPieFilled(Vec2 center, float radius, float a_min, float a_max, Color color, int num_segments = 0);
        void AddText(Vec2 pos, Color color, std::string_view text);
        void AddText(ShadowFont font, float fontScale, Color shadowColor, Color outlineColor, Vec2 pos, Color color, std::string_view text, bool outline = false, bool noSDF = false);
    };

    struct ShadowDrawData {
        bool Valid = false;
        std::vector<ShadowDrawList*> CmdLists;
        Vec2 DisplaySize{ 0.f, 0.f };

        void Clear() {
            CmdLists.clear();
            Valid = false;
        }
    };

    inline ShadowDrawData g_DrawData;

    inline ShadowDrawData* GetDrawData() {
        return g_DrawData.Valid ? &g_DrawData : nullptr;
    }

    struct ListBoxState {
        Vec2 ParentWindowPos;
        Vec2 ParentWindowSize;
        Vec2 ParentCursor;
        float ParentContentStartY;
        float ParentScrollY;
        float ParentContentHeight;
        bool ParentIsScrollApplied;
        ShadowWindowFlags ParentWindowFlags;
        float ParentCurrentScrollbarWidth;
        float ParentIndentX;
        float ParentLineStartY;
        float ParentLineMaxY;
        bool ParentSameLineActive;
        float ParentWindowRounding;

        size_t Id;
        Vec2 Pos;
        Vec2 Size;
        bool Skipped = false;
    };

    struct ShadowWindow {
        size_t Id = 0;
        std::string Name;
        Vec2 Pos = { 100.f, 100.f };
        Vec2 Size = { 500.f, 400.f };
        bool IsDragging = false;
        Vec2 DragOffset = { 0.f, 0.f };
        bool IsResizing = false;
        Vec2 ResizeStartPos = { 0.f, 0.f };
        Vec2 ResizeStartSize = { 0.f, 0.f };
        bool IsHoveringResize = false;
        float ScrollY = 0.f;
        float ContentHeight = 0.f;
        bool IsDraggingScrollbar = false;
        float ScrollDragOffset = 0.f;
        float ContentStartY = 0.f;
        bool IsScrollApplied = false;
        ShadowWindowFlags CurrentWindowFlags = ShadowWindowFlags_None;
        float CurrentScrollbarWidth = 0.f;

        bool PosSetOnce = false;
        bool SizeSetOnce = false;

        ShadowDrawList DrawList;
        uint64_t LastAccessedFrame = 0;
    };

    enum class RightAlignCmdType {
        RectBackground,
        TriangleArrow,
        TextShortcut
    };

    struct PopupRightAlignCmd {
        size_t CmdIndex;
        RightAlignCmdType CmdType;
        float CurrentRightX;
        float RightInset;
    };

    struct PopupBackupState {
        size_t Id;
        Vec2 WindowPos;
        Vec2 WindowSize;
        Vec2 Cursor;
        float ContentStartY;
        float ScrollY;
        float LastItemMaxX;
        bool IsScrollApplied;
        ShadowWindowFlags CurrentWindowFlags;
        float CurrentScrollbarWidth;
        float IndentX;
        bool ClippingEnabled;
        Vec2 ClipMin;
        Vec2 ClipMax;
        std::vector<std::pair<Vec2, Vec2>> ClipStack;
        size_t CurrentWindowId = 0;

        bool IsDragging = false;
        Vec2 DragOffset = { 0.f, 0.f };
        bool IsResizing = false;
        bool IsDraggingScrollbar = false;

        bool Closed;

        // 消除1帧闪烁：记录当前弹窗背景绘制指令的索引以及初始裁剪框
        size_t BgBorderCmdIdx;
        size_t BgFilledCmdIdx;
        Vec2 PopupOldClipMax;
        float PopupMaxX;
        std::vector<PopupRightAlignCmd> RightAlignCmds;

        float LineStartY;
        float LineMaxY;
        bool SameLineActive;
        float CurrentWindowRounding;
        float PopupPadX;
        float PopupPadY;
        float PopupSafePad;
    };

    struct PopupBackupStack {
        std::vector<PopupBackupState> Data;
        size_t Count = 0;

        bool empty() const noexcept { return Count == 0; }
        size_t size() const noexcept { return Count; }
        PopupBackupState& back() noexcept { return Data[Count - 1]; }
        const PopupBackupState& back() const noexcept { return Data[Count - 1]; }

        PopupBackupState& PushSlot() {
            if (Count >= Data.size()) {
                Data.emplace_back();
            }
            return Data[Count++];
        }

        void PopSlot() noexcept {
            if (Count > 0) {
                --Count;
            }
        }

        void clear() noexcept {
            Count = 0;
        }
    };

    struct MenuState {
        bool IsOpen;
    };

    struct GuiContext {
        ShadowFont DefaultFont{};
        MeasureTextFn TextSizeFn = nullptr;
        LoadTextureFromBufferFn LoadTextureFromBufferCallback = nullptr;
        LoadTextureFromFileFn LoadTextureFromFileCallback = nullptr;
        LoadFontFromFileFn LoadFontFromFileCallback = nullptr;
        LoadFontFromBufferFn LoadFontFromBufferCallback = nullptr;
        SetClipboardTextFn SetClipboardTextCallback = nullptr;
        GetClipboardTextFn GetClipboardTextCallback = nullptr;
        bool BackendSupportsTextPixelClipping = false;

        GuiStyle Style;
        bool StyleInitialized = false;

        double RealTimeSeconds = 0.0;
        double DeltaTime = 0.0;

        Vec2 MousePos = { 0.f, 0.f };
        bool MouseDown = false;
        bool MouseClicked = false;
        bool RightMouseDown = false;
        bool RightMouseClicked = false;
        bool MiddleMouseDown = false;
        bool MiddleMouseClicked = false;
        bool MouseClickedThisFrame = false;
        bool RightMouseClickedThisFrame = false;
        bool MiddleMouseClickedThisFrame = false;
        float MouseWheel = 0.f;

        ShadowMouseCursor MouseCursor = ShadowMouseCursor_Arrow;

        bool KeyStates[ShadowKey_COUNT] = { false };
        bool HotkeyToggles[ShadowKey_COUNT] = { false };
        bool KeyPressed[ShadowKey_COUNT] = { false };
        double KeyPressTime[ShadowKey_COUNT] = { 0.0 };
        int* AssigningHotkey = nullptr;

        std::vector<size_t> ActivePopups;
        PopupBackupStack PopupStack;
        bool HasNextWindowSize = false;
        Vec2 NextWindowSize = { 0.f, 0.f };
        ShadowCond NextWindowSizeCond = ShadowCond_Always;

        std::unordered_map<size_t, ShadowWindow> Windows;
        std::vector<size_t> WindowDisplayOrder;
        ShadowWindow* CurrentWindow = nullptr;
        uint64_t FrameCount = 0;
        size_t HoveredWindowId = 0;
        size_t FocusedWindowId = 0;

        bool HasNextWindowPos = false;
        Vec2 NextWindowPos = { 0.f, 0.f };
        ShadowCond NextWindowPosCond = ShadowCond_Always;

        bool InPopup = false;

        ShadowDrawList TooltipDrawList;
        ShadowDrawList BackgroundDrawList;
        ShadowDrawList ForegroundDrawList;

        Vec2 WindowPos = { 100.f, 100.f };
        Vec2 WindowSize = { 500.f, 400.f };
        bool IsDragging = false;
        Vec2 DragOffset = { 0.f, 0.f };

        bool HasWindowSizeConstraints = false;
        Vec2 WindowSizeConstraintMin = { 0.f, 0.f };
        Vec2 WindowSizeConstraintMax = { 10000.f, 10000.f };

        std::vector<FontContext> FontStack;
        std::vector<ShadowTexture> TextureStack;
        std::vector<TextOutlineContext> TextOutlineStack;

        int BeginStack = 0;
        int TabBarStack = 0;
        int TabItemStack = 0;
        int TreeNodeStack = 0;
        std::vector<size_t> IDStack;
        std::string LastErrorMsg;

        int MenuBarStack = 0;
        int MenuStack = 0;
        std::vector<MenuState> MenuStateStack;
        bool MenuBarClickedThisFrame = false;

        Vec2 BackupMenuBarCursor = { 0.f, 0.f };
        float BackupMenuBarLastItemMaxX = 0.f;
        Vec2 BackupMenuBarClipMin = { 0.f, 0.f };
        Vec2 BackupMenuBarClipMax = { 0.f, 0.f };
        bool BackupMenuBarClippingEnabled = false;

        bool IsResizing = false;
        Vec2 ResizeStartPos = { 0.f, 0.f };
        Vec2 ResizeStartSize = { 0.f, 0.f };
        bool IsHoveringResize = false;

        bool ClippingEnabled = false;
        Vec2 ClipMin = { 0.f, 0.f };
        Vec2 ClipMax = { 0.f, 0.f };
        std::vector<std::pair<Vec2, Vec2>> ClipStack;

        Vec2 Cursor = { 0.f, 0.f };
        float ItemHeight = 20.f;

        float ScrollY = 0.f;
        float ContentHeight = 0.f;
        bool IsDraggingScrollbar = false;
        float ScrollDragOffset = 0.f;
        float ContentStartY = 0.f;
        bool IsScrollApplied = false;

        std::unordered_map<size_t, size_t> ActiveTabIdMap;
        bool InActiveTab = true;
        Vec2 TabCursor = { 0.f, 0.f };

        float* ColorPickerR = nullptr;
        float* ColorPickerG = nullptr;
        float* ColorPickerB = nullptr;
        float* ColorPickerA = nullptr;
        float ColorPickerH = 0.f;
        float ColorPickerS = 0.f;
        float ColorPickerV = 0.f;

        bool IsDraggingSV = false;
        bool IsDraggingHue = false;
        bool IsDraggingAlpha = false;
        bool IsTypingHex = false;
        std::string HexInputBuffer;

        size_t DraggingSliderId = 0;
        size_t ActiveDragWindowId = 0;
        size_t FocusedSliderId = 0;

        size_t ActiveInputId = 0;
        int InputCursorPos = 0;
        int InputSelectionStart = -1;
        int InputSelectionEnd = -1;
        uint16_t InputPendingSurrogate = 0;
        std::vector<uint32_t> InputChars;
        std::unordered_map<size_t, std::string> InputBuffers;

        PlatformImeData ImeData;
        PlatformImeData ImeDataPending;

        std::unordered_map<size_t, float> SliderInputWidthCache;
        std::unordered_map<size_t, size_t> SliderInputLengthCache;

        ShadowWindowFlags CurrentWindowFlags = ShadowWindowFlags_None;
        ShadowTabBarFlags CurrentTabBarFlags = ShadowTabBarFlags_None;
        size_t CurrentTabBarId = 0;

        std::unordered_map<size_t, std::vector<size_t>> TabOrderMap;
        std::unordered_map<size_t, std::vector<size_t>> TabAppearedThisFrame;

        TabDisplayInfo DraggingTabDisplayInfo{};
        std::unordered_map<size_t, std::vector<std::pair<size_t, float>>> TabBarLayoutX;
        std::unordered_map<size_t, float> TabWidthCache;

        size_t DraggingTabId = 0;
        size_t DraggingTabBarId = 0;
        float DraggingTabGrabOffsetX = 0.f;
        float DraggingTabCurrentX = 0.f;

        std::unordered_map<size_t, float> TabBarScrollX;
        size_t DraggingTabBarScrollId = 0;
        float TabBarScrollDragOffset = 0.f;

        Vec2 TabBarOrigin = { 0.f, 0.f };
        float TabBarViewWidth = 0.f;
        float TabBarContentWidth = 0.f;
        float TabBarContentWidthAccum = 0.f;
        bool TabBarNeedsScrollbar = false;

        std::vector<std::pair<Vec2, Vec2>> TabBarHoverRects;
        std::vector<std::pair<Vec2, Vec2>> TabBarHoverRectsPending;

        float LastItemMaxX = 0.f;
        std::vector<bool> DisabledStack;

        Vec2 LastItemMin = { 0.f, 0.f };
        Vec2 LastItemMax = { 0.f, 0.f };
        bool LastItemDisabled = false;
        size_t LastItemId = 0;
        bool LastItemClicked[ShadowMouseButton_COUNT] = { false };

        size_t ActiveId = 0;
        size_t ActiveIdPreviousFrame = 0;

        size_t HoveredIdPreviousFrame = 0;
        size_t HoveredIdCurrentFrame = 0;
        size_t LastHoveredIdEval = 0;
        uint64_t HoveredIdTimerStart = 0;
        bool HoveredIdStationaryTriggered = false;
        bool HoveredIdDelayTriggered = false;

        Vec2 MousePosPrev = { 0.f, 0.f };
        uint64_t MouseStationaryStartTime = 0;
        bool MouseIsStationary = false;

        uint64_t SharedDelayExpirationTime = 0;
        bool SharedDelayActive = false;

        int WidgetCount = 0;

        std::unordered_map<size_t, Vec2> TooltipSizeCache;
        Vec2 CurrentTooltipSize = { 0.f, 0.f };
        bool InTooltip = false;

        Vec2 BackupWindowPos = { 0.f, 0.f };
        Vec2 BackupWindowSize = { 0.f, 0.f };
        Vec2 BackupCursor = { 0.f, 0.f };
        float BackupContentStartY = 0.f;
        float BackupScrollY = 0.f;
        float BackupLastItemMaxX = 0.f;
        bool BackupIsScrollApplied = false;
        ShadowWindowFlags BackupCurrentWindowFlags = ShadowWindowFlags_None;

        float CurrentScrollbarWidth = 0.f;

        std::vector<float> TextWrapPosStack;
        std::vector<bool> TextPixelSnapStack;

        std::vector<GuiStyleMod> StyleVarStack;
        std::vector<GuiColorMod> StyleColorStack;

        std::vector<float> GammaStack;

        std::unordered_map<size_t, bool> TreeNodeOpenStates;
        float IndentX = 0.f;
        float BackupIndentX = 0.f;
        std::vector<bool> TreeNodeNoIndentStack;

        bool BackupClippingEnabled = false;
        Vec2 BackupClipMin = { 0.f, 0.f };
        Vec2 BackupClipMax = { 0.f, 0.f };
        std::vector<std::pair<Vec2, Vec2>> BackupClipStack;

        int ListBoxStack = 0;
        std::vector<ListBoxState> ListBoxStateStack;
        std::unordered_map<size_t, float> ListBoxScrollY;
        std::unordered_map<size_t, float> ListBoxContentHeight;
        size_t DraggingListBoxScrollId = 0;
        float ListBoxScrollDragOffset = 0.f;

        size_t HoveredListBoxIdCurrentFrame = 0;
        size_t HoveredListBoxIdPreviousFrame = 0;

        float LineStartY = 0.f;
        float LineMaxY = 0.f;
        bool SameLineActive = false;

        float BackupLineStartY = 0.f;
        float BackupLineMaxY = 0.f;
        bool BackupSameLineActive = false;
        float CurrentWindowRounding = 0.f;
        float BackupWindowRounding = 0.f;
    };

    enum class BackendRenderer {
        None = 0,
        Dumper7,
        Native,
        DX9,
        DX11,
        DX12,
        Vulkan
    };

    enum class BackendPlatform {
        None = 0,
        Win32
    };

    struct ShadowIO {
        Vec2 DisplaySize{ 0.f, 0.f };
        float DeltaTime = 0.0f;
        ShadowConfigFlags ConfigFlags = ShadowConfigFlags_None;
        bool MouseDrawCursor = false;
        BackendRenderer BackendRenderer = BackendRenderer::None;
        BackendPlatform BackendPlatform = BackendPlatform::None;
        void* PlatformHandle = nullptr;
    };

    inline ShadowIO g_IO;
    inline GuiContext g_Ctx;
    inline ShadowFont& DefaultFont = g_Ctx.DefaultFont;

    inline ShadowIO& GetIO() {
        return g_IO;
    }

    inline ShadowDrawList* GetWindowDrawList() {
        if (g_Ctx.InTooltip) return &g_Ctx.TooltipDrawList;
        if (g_Ctx.CurrentWindow) return &g_Ctx.CurrentWindow->DrawList;
        return &g_Ctx.BackgroundDrawList;
    }

    inline ShadowDrawList* GetBackgroundDrawList() {
        return &g_Ctx.BackgroundDrawList;
    }

    inline ShadowDrawList* GetForegroundDrawList() {
        return &g_Ctx.ForegroundDrawList;
    }

    inline GuiStyle& GetStyle() {
        return g_Ctx.Style;
    }

    // 深海主题
    inline void StyleColorsOcean() {
        auto& colors = g_Ctx.Style.Colors;

        colors[GuiCol_WindowBg] = { 0.001f, 0.003f, 0.006f, 0.800f };
        colors[GuiCol_PopupBg] = { 0.002f, 0.006f, 0.011f, 0.940f };
        colors[GuiCol_TitleBarBg] = { 0.001f, 0.002f, 0.003f, 0.600f };

        colors[GuiCol_Text] = { 0.797f, 0.867f, 0.933f, 1.000f };
        colors[GuiCol_TextHighlight] = { 0.916f, 0.957f, 1.000f, 1.000f };
        colors[GuiCol_TextDisabled] = { 0.139f, 0.201f, 0.267f, 1.000f };

        colors[GuiCol_FrameBg] = { 0.007f, 0.016f, 0.029f, 0.720f };
        colors[GuiCol_FrameBgHovered] = { 0.013f, 0.030f, 0.055f, 0.840f };

        colors[GuiCol_Button] = { 0.010f, 0.024f, 0.045f, 0.840f };
        colors[GuiCol_ButtonHovered] = { 0.019f, 0.045f, 0.083f, 0.920f };

        colors[GuiCol_Tab] = { 0.000f, 0.000f, 0.000f, 0.000f };
        colors[GuiCol_TabHovered] = { 0.016f, 0.058f, 0.122f, 0.920f };
        colors[GuiCol_TabActive] = { 0.009f, 0.032f, 0.066f, 0.880f };

        colors[GuiCol_SliderGrab] = { 0.017f, 0.163f, 0.325f, 1.000f };
        colors[GuiCol_SliderKnob] = { 0.850f, 0.908f, 0.957f, 1.000f };

        colors[GuiCol_CheckMark] = { 0.038f, 0.294f, 0.530f, 1.000f };
        colors[GuiCol_ActiveIndicator] = { 0.038f, 0.294f, 0.530f, 1.000f };
        colors[GuiCol_InactiveIndicator] = { 0.009f, 0.020f, 0.036f, 0.850f };

        colors[GuiCol_Border] = { 0.025f, 0.057f, 0.099f, 0.700f };
        colors[GuiCol_PopupBorder] = { 0.043f, 0.104f, 0.180f, 0.850f };
        colors[GuiCol_Separator] = { 0.012f, 0.028f, 0.051f, 0.750f };

        colors[GuiCol_ResizeGrip] = { 0.013f, 0.030f, 0.055f, 0.600f };
        colors[GuiCol_ResizeGripActive] = { 0.038f, 0.294f, 0.530f, 1.000f };
        colors[GuiCol_ResizeGripHovered] = { 0.021f, 0.154f, 0.289f, 0.900f };

        colors[GuiCol_ErrorText] = { 0.891f, 0.133f, 0.133f, 1.000f };
        colors[GuiCol_TextShadow] = { 0.000f, 0.000f, 0.000f, 0.650f };
        colors[GuiCol_TextOutline] = { 0.000f, 0.000f, 0.000f, 0.000f };
        colors[GuiCol_ColorPickerDark] = { 0.000f, 0.000f, 0.000f, 1.000f };
        colors[GuiCol_ColorPickerLight] = { 1.000f, 1.000f, 1.000f, 1.000f };

        colors[GuiCol_CheckerboardLight] = { 1.000f, 1.000f, 1.000f, 1.000f };
        colors[GuiCol_CheckerboardDark] = { 0.320f, 0.320f, 0.320f, 1.000f };
        colors[GuiCol_ColorPickerShadow] = { 0.000f, 0.000f, 0.000f, 1.000f };

        colors[GuiCol_ControlDisabled] = { 0.007f, 0.016f, 0.029f, 0.450f };

        colors[GuiCol_SwitchBg] = { 0.007f, 0.016f, 0.029f, 0.850f };
        colors[GuiCol_SwitchBgHovered] = { 0.013f, 0.030f, 0.055f, 0.920f };
        colors[GuiCol_SwitchBgActive] = { 0.017f, 0.163f, 0.325f, 1.000f };
        colors[GuiCol_SwitchBgActiveHovered] = { 0.038f, 0.294f, 0.530f, 1.000f };
        colors[GuiCol_SwitchKnob] = { 0.850f, 0.908f, 0.957f, 1.000f };

        colors[GuiCol_DropdownActive] = { 0.014f, 0.062f, 0.133f, 0.950f };

        colors[GuiCol_Transparent] = { 0.000f, 0.000f, 0.000f, 0.000f };
    }

    // 紫曜主题
    inline void StyleColorsAmethyst() {
        auto& colors = g_Ctx.Style.Colors;

        colors[GuiCol_WindowBg] = { 0.002f, 0.002f, 0.005f, 0.800f };
        colors[GuiCol_PopupBg] = { 0.004f, 0.003f, 0.010f, 0.940f };
        colors[GuiCol_TitleBarBg] = { 0.001f, 0.001f, 0.002f, 0.600f };

        colors[GuiCol_Text] = { 0.828f, 0.797f, 0.916f, 1.000f };
        colors[GuiCol_TextHighlight] = { 0.957f, 0.942f, 1.000f, 1.000f };
        colors[GuiCol_TextDisabled] = { 0.191f, 0.170f, 0.267f, 1.000f };

        colors[GuiCol_FrameBg] = { 0.017f, 0.013f, 0.036f, 0.720f };
        colors[GuiCol_FrameBgHovered] = { 0.032f, 0.024f, 0.066f, 0.840f };

        colors[GuiCol_Button] = { 0.027f, 0.020f, 0.057f, 0.840f };
        colors[GuiCol_ButtonHovered] = { 0.048f, 0.034f, 0.106f, 0.920f };

        colors[GuiCol_Tab] = { 0.000f, 0.000f, 0.000f, 0.000f };
        colors[GuiCol_TabHovered] = { 0.057f, 0.038f, 0.148f, 0.920f };
        colors[GuiCol_TabActive] = { 0.033f, 0.023f, 0.087f, 0.880f };

        colors[GuiCol_SliderGrab] = { 0.142f, 0.091f, 0.626f, 1.000f };
        colors[GuiCol_SliderKnob] = { 0.900f, 0.875f, 0.957f, 1.000f };

        colors[GuiCol_CheckMark] = { 0.227f, 0.157f, 0.813f, 1.000f };
        colors[GuiCol_ActiveIndicator] = { 0.227f, 0.157f, 0.813f, 1.000f };
        colors[GuiCol_InactiveIndicator] = { 0.020f, 0.015f, 0.040f, 0.850f };

        colors[GuiCol_Border] = { 0.055f, 0.045f, 0.106f, 0.700f };
        colors[GuiCol_PopupBorder] = { 0.101f, 0.076f, 0.220f, 0.850f };
        colors[GuiCol_Separator] = { 0.028f, 0.022f, 0.057f, 0.750f };

        colors[GuiCol_ResizeGrip] = { 0.032f, 0.024f, 0.066f, 0.600f };
        colors[GuiCol_ResizeGripActive] = { 0.227f, 0.157f, 0.813f, 1.000f };
        colors[GuiCol_ResizeGripHovered] = { 0.105f, 0.068f, 0.440f, 0.900f };

        colors[GuiCol_ErrorText] = { 0.875f, 0.127f, 0.191f, 1.000f };
        colors[GuiCol_TextShadow] = { 0.000f, 0.000f, 0.000f, 0.650f };
        colors[GuiCol_TextOutline] = { 0.000f, 0.000f, 0.000f, 0.000f };
        colors[GuiCol_ColorPickerDark] = { 0.000f, 0.000f, 0.000f, 1.000f };
        colors[GuiCol_ColorPickerLight] = { 1.000f, 1.000f, 1.000f, 1.000f };

        colors[GuiCol_CheckerboardLight] = { 1.000f, 1.000f, 1.000f, 1.000f };
        colors[GuiCol_CheckerboardDark] = { 0.320f, 0.320f, 0.320f, 1.000f };
        colors[GuiCol_ColorPickerShadow] = { 0.000f, 0.000f, 0.000f, 1.000f };

        colors[GuiCol_ControlDisabled] = { 0.017f, 0.013f, 0.036f, 0.450f };

        colors[GuiCol_SwitchBg] = { 0.017f, 0.013f, 0.036f, 0.850f };
        colors[GuiCol_SwitchBgHovered] = { 0.032f, 0.024f, 0.066f, 0.920f };
        colors[GuiCol_SwitchBgActive] = { 0.142f, 0.091f, 0.626f, 1.000f };
        colors[GuiCol_SwitchBgActiveHovered] = { 0.227f, 0.157f, 0.813f, 1.000f };
        colors[GuiCol_SwitchKnob] = { 0.900f, 0.875f, 0.957f, 1.000f };

        colors[GuiCol_DropdownActive] = { 0.058f, 0.037f, 0.163f, 0.950f };

        colors[GuiCol_Transparent] = { 0.000f, 0.000f, 0.000f, 0.000f };
    }

    // 黑暗主题
    inline void StyleColorsDark() {
        auto& colors = g_Ctx.Style.Colors;

        colors[GuiCol_WindowBg] = { 0.003f, 0.003f, 0.004f, 1.000f };
        colors[GuiCol_PopupBg] = { 0.004f, 0.004f, 0.005f, 0.980f };
        colors[GuiCol_TitleBarBg] = { 0.002f, 0.002f, 0.003f, 1.000f };

        colors[GuiCol_Text] = { 0.850f, 0.850f, 0.880f, 1.000f };
        colors[GuiCol_TextHighlight] = { 1.000f, 1.000f, 1.000f, 1.000f };
        colors[GuiCol_TextDisabled] = { 0.140f, 0.140f, 0.160f, 1.000f };

        colors[GuiCol_FrameBg] = { 0.006f, 0.006f, 0.008f, 1.000f };
        colors[GuiCol_FrameBgHovered] = { 0.010f, 0.010f, 0.013f, 1.000f };

        colors[GuiCol_Button] = { 0.010f, 0.010f, 0.013f, 1.000f };
        colors[GuiCol_ButtonHovered] = { 0.020f, 0.020f, 0.025f, 1.000f };

        colors[GuiCol_Tab] = { 0.000f, 0.000f, 0.000f, 0.000f };
        colors[GuiCol_TabHovered] = { 0.008f, 0.008f, 0.010f, 1.000f };
        colors[GuiCol_TabActive] = { 0.015f, 0.015f, 0.018f, 1.000f };

        colors[GuiCol_SliderGrab] = { 0.008f, 0.160f, 0.920f, 1.000f };
        colors[GuiCol_SliderKnob] = { 1.000f, 1.000f, 1.000f, 1.000f };

        colors[GuiCol_CheckMark] = { 0.008f, 0.160f, 0.920f, 1.000f };
        colors[GuiCol_ActiveIndicator] = { 0.008f, 0.160f, 0.920f, 1.000f };
        colors[GuiCol_InactiveIndicator] = { 0.030f, 0.030f, 0.035f, 1.000f };

        colors[GuiCol_Border] = { 0.015f, 0.015f, 0.018f, 0.600f };
        colors[GuiCol_PopupBorder] = { 0.020f, 0.020f, 0.025f, 0.800f };
        colors[GuiCol_Separator] = { 0.012f, 0.012f, 0.015f, 1.000f };

        colors[GuiCol_ResizeGrip] = { 0.010f, 0.010f, 0.013f, 1.000f };
        colors[GuiCol_ResizeGripActive] = { 0.008f, 0.160f, 0.920f, 1.000f };
        colors[GuiCol_ResizeGripHovered] = { 0.015f, 0.220f, 0.980f, 1.000f };

        colors[GuiCol_ErrorText] = { 0.900f, 0.050f, 0.050f, 1.000f };
        colors[GuiCol_TextShadow] = { 0.000f, 0.000f, 0.000f, 1.000f };
        colors[GuiCol_TextOutline] = { 0.000f, 0.000f, 0.000f, 1.000f };
        colors[GuiCol_ColorPickerDark] = { 0.000f, 0.000f, 0.000f, 1.000f };
        colors[GuiCol_ColorPickerLight] = { 1.000f, 1.000f, 1.000f, 1.000f };

        colors[GuiCol_CheckerboardLight] = { 1.000f, 1.000f, 1.000f, 1.000f };
        colors[GuiCol_CheckerboardDark] = { 0.400f, 0.400f, 0.400f, 1.000f };
        colors[GuiCol_ColorPickerShadow] = { 0.000f, 0.000f, 0.000f, 1.000f };

        colors[GuiCol_ControlDisabled] = { 0.006f, 0.006f, 0.008f, 0.500f };

        colors[GuiCol_SwitchBg] = { 0.030f, 0.030f, 0.035f, 1.000f };
        colors[GuiCol_SwitchBgHovered] = { 0.045f, 0.045f, 0.052f, 1.000f };
        colors[GuiCol_SwitchBgActive] = { 0.008f, 0.160f, 0.920f, 1.000f };
        colors[GuiCol_SwitchBgActiveHovered] = { 0.015f, 0.220f, 0.980f, 1.000f };
        colors[GuiCol_SwitchKnob] = { 0.900f, 0.900f, 0.950f, 1.000f };

        colors[GuiCol_DropdownActive] = { 0.015f, 0.015f, 0.018f, 1.000f };

        colors[GuiCol_Transparent] = { 0.000f, 0.000f, 0.000f, 0.000f };
    }

    // 灰色主题
    inline void StyleColorsGrey() {
        auto& colors = g_Ctx.Style.Colors;

        colors[GuiCol_WindowBg] = { 0.004f, 0.004f, 0.005f, 0.780f };
        colors[GuiCol_PopupBg] = { 0.007f, 0.007f, 0.008f, 0.940f };
        colors[GuiCol_TitleBarBg] = { 0.002f, 0.002f, 0.002f, 0.600f };

        colors[GuiCol_Text] = { 0.766f, 0.766f, 0.797f, 1.000f };
        colors[GuiCol_TextHighlight] = { 0.957f, 0.957f, 0.974f, 1.000f };
        colors[GuiCol_TextDisabled] = { 0.180f, 0.180f, 0.205f, 1.000f };

        colors[GuiCol_FrameBg] = { 0.015f, 0.015f, 0.019f, 0.740f };
        colors[GuiCol_FrameBgHovered] = { 0.030f, 0.030f, 0.038f, 0.850f };

        colors[GuiCol_Button] = { 0.025f, 0.025f, 0.033f, 0.840f };
        colors[GuiCol_ButtonHovered] = { 0.048f, 0.048f, 0.062f, 0.920f };

        colors[GuiCol_Tab] = { 0.000f, 0.000f, 0.000f, 0.000f };
        colors[GuiCol_TabHovered] = { 0.066f, 0.066f, 0.084f, 0.940f };
        colors[GuiCol_TabActive] = { 0.040f, 0.040f, 0.051f, 0.900f };

        colors[GuiCol_SliderGrab] = { 0.122f, 0.122f, 0.148f, 1.000f };
        colors[GuiCol_SliderKnob] = { 0.891f, 0.891f, 0.916f, 1.000f };

        colors[GuiCol_CheckMark] = { 0.349f, 0.349f, 0.400f, 1.000f };
        colors[GuiCol_ActiveIndicator] = { 0.349f, 0.349f, 0.400f, 1.000f };
        colors[GuiCol_InactiveIndicator] = { 0.017f, 0.017f, 0.022f, 0.850f };

        colors[GuiCol_Border] = { 0.062f, 0.062f, 0.078f, 0.700f };
        colors[GuiCol_PopupBorder] = { 0.112f, 0.112f, 0.139f, 0.850f };
        colors[GuiCol_Separator] = { 0.028f, 0.028f, 0.036f, 0.750f };

        colors[GuiCol_ResizeGrip] = { 0.030f, 0.030f, 0.038f, 0.600f };
        colors[GuiCol_ResizeGripActive] = { 0.349f, 0.349f, 0.400f, 1.000f };
        colors[GuiCol_ResizeGripHovered] = { 0.122f, 0.122f, 0.148f, 0.900f };

        colors[GuiCol_ErrorText] = { 0.875f, 0.127f, 0.127f, 1.000f };
        colors[GuiCol_TextShadow] = { 0.000f, 0.000f, 0.000f, 0.700f };
        colors[GuiCol_TextOutline] = { 0.000f, 0.000f, 0.000f, 0.000f };
        colors[GuiCol_ColorPickerDark] = { 0.000f, 0.000f, 0.000f, 1.000f };
        colors[GuiCol_ColorPickerLight] = { 1.000f, 1.000f, 1.000f, 1.000f };

        colors[GuiCol_CheckerboardLight] = { 1.000f, 1.000f, 1.000f, 1.000f };
        colors[GuiCol_CheckerboardDark] = { 0.320f, 0.320f, 0.320f, 1.000f };
        colors[GuiCol_ColorPickerShadow] = { 0.000f, 0.000f, 0.000f, 1.000f };

        colors[GuiCol_ControlDisabled] = { 0.015f, 0.015f, 0.019f, 0.450f };

        colors[GuiCol_SwitchBg] = { 0.015f, 0.015f, 0.019f, 0.850f };
        colors[GuiCol_SwitchBgHovered] = { 0.030f, 0.030f, 0.038f, 0.920f };
        colors[GuiCol_SwitchBgActive] = { 0.122f, 0.122f, 0.148f, 1.000f };
        colors[GuiCol_SwitchBgActiveHovered] = { 0.349f, 0.349f, 0.400f, 1.000f };
        colors[GuiCol_SwitchKnob] = { 0.891f, 0.891f, 0.916f, 1.000f };

        colors[GuiCol_DropdownActive] = { 0.058f, 0.058f, 0.076f, 0.950f };

        colors[GuiCol_Transparent] = { 0.000f, 0.000f, 0.000f, 0.000f };
    }

    inline Vec2 GetWindowSize() {
        return g_Ctx.WindowSize;
    }

    inline Vec2 GetWindowPos() {
        return g_Ctx.WindowPos;
    }

    inline void SetNextWindowPos(Vec2 pos, ShadowCond flags = ShadowCond_Always) {
        g_Ctx.HasNextWindowPos = true;
        g_Ctx.NextWindowPos = pos;
        g_Ctx.NextWindowPosCond = flags;
    }

    inline void SetWindowPos(Vec2 pos) {
        if (g_Ctx.CurrentWindow) {
            g_Ctx.CurrentWindow->Pos = pos;
            g_Ctx.WindowPos = pos;
        }
        else {
            SetNextWindowPos(pos, ShadowCond_Always);
        }
    }

    inline void SetNextWindowSizeConstraints(Vec2 min_size, Vec2 max_size) {
        g_Ctx.HasWindowSizeConstraints = true;
        g_Ctx.WindowSizeConstraintMin = min_size;
        g_Ctx.WindowSizeConstraintMax = max_size;
    }

    inline void SetNextWindowSize(Vec2 size, ShadowCond flags = ShadowCond_Always) {
        g_Ctx.HasNextWindowSize = true;
        g_Ctx.NextWindowSize = size;
        g_Ctx.NextWindowSizeCond = flags;
    }

    inline float CalcEffectiveRounding(float rounding, Vec2 size) noexcept {
        if (rounding <= 0.0f || size.x <= 0.0f || size.y <= 0.0f) {
            return 0.0f;
        }
        return std::min(rounding, std::min(size.x, size.y) * 0.5f);
    }

    inline float CalcRoundedCornerInsetAtOffset(float radius, float distFromEdge) noexcept {
        if (radius <= 0.0f || distFromEdge >= radius) {
            return 0.0f;
        }
        if (distFromEdge <= 0.0f) {
            return radius;
        }
        const float dy = radius - distFromEdge;
        return radius - std::sqrt(std::max(0.0f, radius * radius - dy * dy));
    }

    inline float CalcRoundedCornerSafePadding(float radius) noexcept {
        if (radius <= 0.0f) {
            return 0.0f;
        }
        return radius * ROUNDED_CORNER_INSET_FACTOR;
    }

    inline float CalcEffectiveResizeGripSize(float baseGripSize, float cornerRadius, Vec2 windowSize) noexcept {
        if (baseGripSize <= 0.0f || windowSize.x <= 0.0f || windowSize.y <= 0.0f) {
            return 0.0f;
        }
        const float effectiveSize = baseGripSize + cornerRadius * RESIZE_GRIP_DIAGONAL_OFFSET_FACTOR;
        return std::min(effectiveSize, std::min(windowSize.x, windowSize.y) * 0.5f);
    }

    inline float GetEffectiveWindowPaddingX() noexcept {
        return std::max(g_Ctx.Style.WindowPadding.x, CalcRoundedCornerSafePadding(g_Ctx.CurrentWindowRounding));
    }

    inline float GetEffectiveWindowPaddingY() noexcept {
        return std::max(g_Ctx.Style.WindowPadding.y, CalcRoundedCornerSafePadding(g_Ctx.CurrentWindowRounding));
    }

    inline void GetWindowContentClipRect(Vec2& outMin, Vec2& outMax, float extraRightReserve = 0.0f) noexcept {
        const float safePad = CalcRoundedCornerSafePadding(g_Ctx.CurrentWindowRounding);
        const float rightInset = std::max(safePad, extraRightReserve > 0.0f ? (extraRightReserve + g_Ctx.Style.ScrollbarMargin) : 0.0f);
        outMin = { g_Ctx.WindowPos.x + safePad, g_Ctx.ContentStartY };
        outMax = {
            std::max(outMin.x, g_Ctx.WindowPos.x + g_Ctx.WindowSize.x - rightInset),
            std::max(outMin.y, g_Ctx.WindowPos.y + g_Ctx.WindowSize.y - safePad)
        };
    }

    inline void GetWindowScrollbarTrackRect(Vec2 windowPos, Vec2 windowSize, float contentStartY, float windowRounding, Vec2& outPos, Vec2& outSize) noexcept {
        const float scrollbarWidth = g_Ctx.Style.ScrollbarSize;
        const float scrollbarMarginRight = g_Ctx.Style.ScrollbarMargin;
        const float cornerInsetY = CalcRoundedCornerInsetAtOffset(windowRounding, scrollbarMarginRight);
        const float trackTop = std::max(contentStartY, windowPos.y + cornerInsetY);
        const float trackBottom = windowPos.y + windowSize.y - std::max(g_Ctx.Style.WindowScrollBottomPadding, cornerInsetY);
        outPos = { windowPos.x + windowSize.x - scrollbarWidth - scrollbarMarginRight, trackTop };
        outSize = { scrollbarWidth, std::max(0.0f, trackBottom - trackTop) };
    }

    inline Vec2 GetCursorStartPos() {
        return { g_Ctx.WindowPos.x + GetEffectiveWindowPaddingX(), g_Ctx.ContentStartY };
    }

    inline Vec2 GetCursorScreenPos() {
        return g_Ctx.Cursor;
    }

    inline void SetCursorScreenPos(Vec2 pos) {
        g_Ctx.Cursor = pos;
    }

    inline Vec2 GetCursorPos() {
        return {
            g_Ctx.Cursor.x - (g_Ctx.WindowPos.x + GetEffectiveWindowPaddingX()),
            g_Ctx.Cursor.y - g_Ctx.ContentStartY + (g_Ctx.IsScrollApplied ? g_Ctx.ScrollY : 0.f)
        };
    }

    inline float GetCursorPosX() {
        return GetCursorPos().x;
    }

    inline float GetCursorPosY() {
        return GetCursorPos().y;
    }

    inline void SetCursorPosX(float x) {
        g_Ctx.Cursor.x = g_Ctx.WindowPos.x + GetEffectiveWindowPaddingX() + x;
    }

    inline void SetCursorPosY(float y) {
        g_Ctx.Cursor.y = g_Ctx.ContentStartY + y - (g_Ctx.IsScrollApplied ? g_Ctx.ScrollY : 0.f);
    }

    inline void SetCursorPos(Vec2 pos) {
        SetCursorPosX(pos.x);
        SetCursorPosY(pos.y);
    }

    inline float GetScrollX() {
        if (g_Ctx.CurrentTabBarId != 0) {
            auto it = g_Ctx.TabBarScrollX.find(g_Ctx.CurrentTabBarId);
            if (it != g_Ctx.TabBarScrollX.end()) {
                return it->second;
            }
        }
        return 0.f;
    }

    inline float GetScrollY() {
        return g_Ctx.ScrollY;
    }

    inline float GetScrollMaxX() {
        if (g_Ctx.CurrentTabBarId != 0) {
            return std::max(0.f, g_Ctx.TabBarContentWidth - g_Ctx.TabBarViewWidth);
        }
        return 0.f;
    }

    inline float GetWindowScrollViewHeight() {
        float bottomInset = std::max(g_Ctx.Style.WindowScrollBottomPadding, CalcRoundedCornerSafePadding(g_Ctx.CurrentWindowRounding));
        float viewHeight = (g_Ctx.WindowPos.y + g_Ctx.WindowSize.y) - g_Ctx.ContentStartY - bottomInset;
        if (viewHeight < g_Ctx.Style.WindowScrollMinViewHeight) viewHeight = g_Ctx.Style.WindowScrollMinViewHeight;
        return viewHeight;
    }

    inline float GetScrollMaxY() {
        if (!g_Ctx.ListBoxStateStack.empty()) {
            size_t id = g_Ctx.ListBoxStateStack.back().Id;
            float boxHeight = g_Ctx.ListBoxStateStack.back().Size.y;
            auto it = g_Ctx.ListBoxContentHeight.find(id);
            float contentHeight = (it != g_Ctx.ListBoxContentHeight.end()) ? it->second : 0.f;
            return std::max(0.f, contentHeight - boxHeight);
        }

        float viewHeight = GetWindowScrollViewHeight();
        return std::max(0.f, g_Ctx.ContentHeight - viewHeight);
    }

    inline constexpr size_t HashString(std::string_view str) noexcept {
        size_t hash = 14695981039346656037ULL;
        for (char c : str) {
            hash ^= static_cast<size_t>(c);
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    inline std::wstring ToWString(std::string_view utf8_str) {
        if (utf8_str.empty()) return L"";
        std::wstring result;
        result.reserve(utf8_str.size());
        const unsigned char* p = reinterpret_cast<const unsigned char*>(utf8_str.data());
        const unsigned char* end = p + utf8_str.size();
        while (p < end) {
            uint32_t cp = 0;
            unsigned char c = *p++;
            if (c < 0x80) {
                cp = c;
            }
            else if ((c & 0xE0) == 0xC0 && p < end) {
                cp = ((c & 0x1F) << 6) | (*p++ & 0x3F);
            }
            else if ((c & 0xF0) == 0xE0 && p + 1 < end) {
                cp = ((c & 0x0F) << 12) | ((*p++ & 0x3F) << 6);
                cp |= (*p++ & 0x3F);
            }
            else if ((c & 0xF8) == 0xF0 && p + 2 < end) {
                cp = ((c & 0x07) << 18) | ((*p++ & 0x3F) << 12);
                cp |= ((*p++ & 0x3F) << 6);
                cp |= (*p++ & 0x3F);
            }
            else {
                cp = UNICODE_REPLACEMENT_CHAR;
            }

            if constexpr (sizeof(wchar_t) == 2) {
                if (cp <= 0xFFFF) {
                    result.push_back(static_cast<wchar_t>(cp));
                }
                else if (cp <= 0x10FFFF) {
                    cp -= 0x10000;
                    result.push_back(static_cast<wchar_t>(0xD800 + (cp >> 10)));
                    result.push_back(static_cast<wchar_t>(0xDC00 + (cp & 0x3FF)));
                }
            }
            else {
                result.push_back(static_cast<wchar_t>(cp));
            }
        }
        return result;
    }

    inline std::string ToUTF8(std::wstring_view wstr) {
        if (wstr.empty()) return "";
        std::string result;
        result.reserve(wstr.size());
        for (size_t i = 0; i < wstr.size(); ++i) {
            uint32_t cp = static_cast<uint32_t>(wstr[i]);
            if constexpr (sizeof(wchar_t) == 2) {
                if (cp >= 0xD800 && cp <= 0xDBFF && i + 1 < wstr.size()) {
                    uint32_t low = static_cast<uint32_t>(wstr[i + 1]);
                    if (low >= 0xDC00 && low <= 0xDFFF) {
                        cp = 0x10000 + (((cp - 0xD800) << 10) | (low - 0xDC00));
                        ++i;
                    }
                }
            }
            if (cp < 0x80) {
                result.push_back(static_cast<char>(cp));
            }
            else if (cp < 0x800) {
                result.push_back(static_cast<char>(0xC0 | (cp >> 6)));
                result.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
            }
            else if (cp < 0x10000) {
                result.push_back(static_cast<char>(0xE0 | (cp >> 12)));
                result.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
                result.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
            }
            else {
                result.push_back(static_cast<char>(0xF0 | (cp >> 18)));
                result.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
                result.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
                result.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
            }
        }
        return result;
    }

    inline bool IsValidInputCodepoint(uint32_t cp) noexcept {
        if (cp < UNICODE_PRINTABLE_MIN || cp == UNICODE_DEL_CHAR) return false;
        if (cp >= UNICODE_C1_CONTROL_MIN && cp <= UNICODE_C1_CONTROL_MAX) return false;
        if (cp >= UNICODE_SURROGATE_HIGH_MIN && cp <= UNICODE_SURROGATE_LOW_MAX) return false;
        if (cp > UNICODE_MAX_CODEPOINT) return false;
        return true;
    }

    inline void AppendCodepointUTF8(std::string& out, uint32_t cp) {
        if (cp <= UTF8_1BYTE_MAX) {
            out.push_back(static_cast<char>(cp));
        }
        else if (cp <= UTF8_2BYTE_MAX) {
            out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        }
        else if (cp <= UTF8_3BYTE_MAX) {
            out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        }
        else if (cp <= UNICODE_MAX_CODEPOINT) {
            out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        }
    }

    inline uint32_t DecodeUTF8Codepoint(std::string_view text, size_t pos, size_t& nextPos) noexcept {
        if (pos >= text.size()) {
            nextPos = text.size();
            return 0;
        }
        const unsigned char b0 = static_cast<unsigned char>(text[pos]);
        if (b0 < 0x80) {
            nextPos = pos + 1;
            return b0;
        }
        if ((b0 & 0xE0) == 0xC0 && pos + 1 < text.size()) {
            const unsigned char b1 = static_cast<unsigned char>(text[pos + 1]);
            if ((b1 & UTF8_CONTINUATION_MASK) == UTF8_CONTINUATION_VALUE) {
                uint32_t cp = ((b0 & 0x1F) << 6) | (b1 & 0x3F);
                if (cp >= 0x80) {
                    nextPos = pos + 2;
                    return cp;
                }
            }
        }
        else if ((b0 & 0xF0) == 0xE0 && pos + 2 < text.size()) {
            const unsigned char b1 = static_cast<unsigned char>(text[pos + 1]);
            const unsigned char b2 = static_cast<unsigned char>(text[pos + 2]);
            if ((b1 & UTF8_CONTINUATION_MASK) == UTF8_CONTINUATION_VALUE &&
                (b2 & UTF8_CONTINUATION_MASK) == UTF8_CONTINUATION_VALUE) {
                uint32_t cp = ((b0 & 0x0F) << 12) | ((b1 & 0x3F) << 6) | (b2 & 0x3F);
                if (cp >= 0x800 && !(cp >= UNICODE_SURROGATE_HIGH_MIN && cp <= UNICODE_SURROGATE_LOW_MAX)) {
                    nextPos = pos + 3;
                    return cp;
                }
            }
        }
        else if ((b0 & 0xF8) == 0xF0 && pos + 3 < text.size()) {
            const unsigned char b1 = static_cast<unsigned char>(text[pos + 1]);
            const unsigned char b2 = static_cast<unsigned char>(text[pos + 2]);
            const unsigned char b3 = static_cast<unsigned char>(text[pos + 3]);
            if ((b1 & UTF8_CONTINUATION_MASK) == UTF8_CONTINUATION_VALUE &&
                (b2 & UTF8_CONTINUATION_MASK) == UTF8_CONTINUATION_VALUE &&
                (b3 & UTF8_CONTINUATION_MASK) == UTF8_CONTINUATION_VALUE) {
                uint32_t cp = ((b0 & 0x07) << 18) | ((b1 & 0x3F) << 12) | ((b2 & 0x3F) << 6) | (b3 & 0x3F);
                if (cp >= UNICODE_BMP_SUPPLEMENT_BASE && cp <= UNICODE_MAX_CODEPOINT) {
                    nextPos = pos + 4;
                    return cp;
                }
            }
        }
        nextPos = pos + 1;
        return UNICODE_REPLACEMENT_CHAR;
    }

    inline bool Utf8IsContinuationByte(char c) noexcept {
        return (static_cast<unsigned char>(c) & UTF8_CONTINUATION_MASK) == UTF8_CONTINUATION_VALUE;
    }

    inline int Utf8AlignPos(std::string_view text, int pos) noexcept {
        int len = static_cast<int>(text.size());
        pos = std::clamp(pos, 0, len);
        while (pos > 0 && pos < len && Utf8IsContinuationByte(text[pos])) {
            pos--;
        }
        return pos;
    }

    inline int Utf8PrevCharPos(std::string_view text, int pos) noexcept {
        pos = Utf8AlignPos(text, pos);
        if (pos <= 0) return 0;
        pos--;
        while (pos > 0 && Utf8IsContinuationByte(text[pos])) {
            pos--;
        }
        return pos;
    }

    inline int Utf8NextCharPos(std::string_view text, int pos) noexcept {
        pos = Utf8AlignPos(text, pos);
        int len = static_cast<int>(text.size());
        if (pos >= len) return len;
        size_t nextPos = static_cast<size_t>(pos);
        DecodeUTF8Codepoint(text, static_cast<size_t>(pos), nextPos);
        return static_cast<int>(nextPos);
    }

    inline int Utf8CountCodepoints(std::string_view text, size_t maxBytes) noexcept {
        size_t limit = std::min(maxBytes, text.size());
        int count = 0;
        size_t pos = 0;
        while (pos < limit) {
            size_t nextPos = pos;
            DecodeUTF8Codepoint(text, pos, nextPos);
            pos = nextPos;
            count++;
        }
        return count;
    }

    inline size_t Utf8CountCodepointsUpTo(std::string_view text, size_t maxBytes, size_t maxCount) noexcept {
        size_t limit = std::min(maxBytes, text.size());
        size_t count = 0;
        size_t pos = 0;
        while (pos < limit && count < maxCount) {
            size_t nextPos = pos;
            DecodeUTF8Codepoint(text, pos, nextPos);
            pos = nextPos;
            count++;
        }
        return count;
    }

    template<typename MeasureFnT>
    inline size_t FindUtf8PrefixEndByWidth(std::string_view sv, size_t startByte, float maxWidth, MeasureFnT&& measureFn) {
        if (startByte >= sv.size() || maxWidth <= 0.0f) return startByte;

        size_t remaining = sv.size() - startByte;
        size_t step = INPUT_TEXT_SEARCH_CHUNK_BYTES;
        size_t lo = startByte;
        size_t hi = startByte + std::min(remaining, step);
        if (hi < sv.size()) {
            hi = static_cast<size_t>(Utf8NextCharPos(sv, static_cast<int>(hi)));
        }

        float w = measureFn(sv.substr(startByte, hi - startByte)).x;
        while (hi < sv.size() && w < maxWidth) {
            lo = hi;
            step *= 2;
            hi = (sv.size() - lo > step) ? (lo + step) : sv.size();
            if (hi < sv.size()) {
                hi = static_cast<size_t>(Utf8NextCharPos(sv, static_cast<int>(hi)));
            }
            w = measureFn(sv.substr(startByte, hi - startByte)).x;
        }

        if (w < maxWidth) {
            return sv.size();
        }

        size_t bestEnd = hi;
        while (lo < hi) {
            size_t midRaw = lo + (hi - lo) / 2;
            size_t mid = static_cast<size_t>(Utf8AlignPos(sv, static_cast<int>(midRaw)));
            if (mid <= lo) {
                mid = static_cast<size_t>(Utf8NextCharPos(sv, static_cast<int>(lo)));
            }
            if (mid >= hi) {
                break;
            }
            float midW = measureFn(sv.substr(startByte, mid - startByte)).x;
            if (midW >= maxWidth) {
                bestEnd = mid;
                hi = mid;
            }
            else {
                lo = mid;
            }
        }
        return bestEnd;
    }

    template<typename MeasureFnT>
    inline size_t FindUtf8SuffixStartByWidth(std::string_view sv, size_t endByte, float targetWidth, float& outWidth, MeasureFnT&& measureFn) {
        if (endByte == 0 || targetWidth <= 0.0f) {
            outWidth = 0.0f;
            return endByte;
        }

        size_t step = INPUT_TEXT_SEARCH_CHUNK_BYTES;
        size_t hi = endByte;
        size_t lo = (hi > step) ? static_cast<size_t>(Utf8AlignPos(sv, static_cast<int>(hi - step))) : 0;

        float w = measureFn(sv.substr(lo, endByte - lo)).x;
        while (lo > 0 && w < targetWidth) {
            hi = lo;
            step *= 2;
            lo = (hi > step) ? static_cast<size_t>(Utf8AlignPos(sv, static_cast<int>(hi - step))) : 0;
            w = measureFn(sv.substr(lo, endByte - lo)).x;
        }

        if (w < targetWidth) {
            outWidth = w;
            return 0;
        }

        size_t bestStart = lo;
        float bestW = w;
        while (lo < hi) {
            size_t midRaw = lo + (hi - lo) / 2;
            size_t mid = static_cast<size_t>(Utf8AlignPos(sv, static_cast<int>(midRaw)));
            if (mid <= lo) {
                mid = static_cast<size_t>(Utf8NextCharPos(sv, static_cast<int>(lo)));
            }
            if (mid >= hi) {
                break;
            }
            float midW = measureFn(sv.substr(mid, endByte - mid)).x;
            if (midW >= targetWidth) {
                bestStart = mid;
                bestW = midW;
                lo = mid;
            }
            else {
                hi = mid;
            }
        }
        outWidth = bestW;
        return bestStart;
    }

    inline bool FilterInputCodepoint(uint32_t& cp, ShadowInputTextFlags flags) noexcept {
        if (!IsValidInputCodepoint(cp)) return false;

        if ((flags & ShadowInputTextFlags_CharsNoBlank) && (cp == ' ' || cp == '\t')) {
            return false;
        }
        if ((flags & ShadowInputTextFlags_CharsUppercase) && (cp >= 'a' && cp <= 'z')) {
            cp -= ASCII_CASE_OFFSET;
        }
        if (flags & ShadowInputTextFlags_CharsDecimal) {
            if (!(cp >= '0' && cp <= '9') && cp != '.' && cp != '+' && cp != '-' && cp != '*' && cp != '/') {
                return false;
            }
        }
        if (flags & ShadowInputTextFlags_CharsHexadecimal) {
            if (!(cp >= '0' && cp <= '9') && !(cp >= 'a' && cp <= 'f') && !(cp >= 'A' && cp <= 'F')) {
                return false;
            }
        }
        if (flags & ShadowInputTextFlags_CharsScientific) {
            if (!(cp >= '0' && cp <= '9') && cp != '.' && cp != '+' && cp != '-' && cp != '*' && cp != '/' && cp != 'e' && cp != 'E') {
                return false;
            }
        }
        return true;
    }

    // 平台无关 ShadowKey 转字符串名称
    inline std::string GetKeyName(ShadowKey key) {
        if (key == ShadowKey_None) return "None";
        switch (key) {
        case ShadowKey_MouseLeft:      return "Mouse 1";
        case ShadowKey_MouseRight:     return "Mouse 2";
        case ShadowKey_MouseMiddle:    return "Mouse 3";
        case ShadowKey_MouseX1:        return "Mouse 4";
        case ShadowKey_MouseX2:        return "Mouse 5";
        case ShadowKey_Backspace:      return "Backspace";
        case ShadowKey_Tab:            return "Tab";
        case ShadowKey_Enter:          return "Enter";
        case ShadowKey_KeypadEnter:    return "Num Enter";
        case ShadowKey_CapsLock:       return "Caps Lock";
        case ShadowKey_ScrollLock:     return "Scroll Lock";
        case ShadowKey_NumLock:        return "Num Lock";
        case ShadowKey_PrintScreen:    return "Print Screen";
        case ShadowKey_Pause:          return "Pause";
        case ShadowKey_Escape:         return "Esc";
        case ShadowKey_Space:          return "Space";
        case ShadowKey_PageUp:         return "Page Up";
        case ShadowKey_PageDown:       return "Page Down";
        case ShadowKey_End:            return "End";
        case ShadowKey_Home:           return "Home";
        case ShadowKey_LeftArrow:      return "Left";
        case ShadowKey_UpArrow:        return "Up";
        case ShadowKey_RightArrow:     return "Right";
        case ShadowKey_DownArrow:      return "Down";
        case ShadowKey_Insert:         return "Insert";
        case ShadowKey_Delete:         return "Delete";
        case ShadowKey_LeftSuper:      return "LWin";
        case ShadowKey_RightSuper:     return "RWin";
        case ShadowKey_Keypad0:        return "Num 0";
        case ShadowKey_Keypad1:        return "Num 1";
        case ShadowKey_Keypad2:        return "Num 2";
        case ShadowKey_Keypad3:        return "Num 3";
        case ShadowKey_Keypad4:        return "Num 4";
        case ShadowKey_Keypad5:        return "Num 5";
        case ShadowKey_Keypad6:        return "Num 6";
        case ShadowKey_Keypad7:        return "Num 7";
        case ShadowKey_Keypad8:        return "Num 8";
        case ShadowKey_Keypad9:        return "Num 9";
        case ShadowKey_KeypadMultiply: return "Num *";
        case ShadowKey_KeypadAdd:      return "Num +";
        case ShadowKey_KeypadSubtract: return "Num -";
        case ShadowKey_KeypadDecimal:  return "Num .";
        case ShadowKey_KeypadDivide:   return "Num /";
        case ShadowKey_LeftShift:      return "LShift";
        case ShadowKey_RightShift:     return "RShift";
        case ShadowKey_LeftCtrl:       return "LCtrl";
        case ShadowKey_RightCtrl:      return "RCtrl";
        case ShadowKey_LeftAlt:        return "LAlt";
        case ShadowKey_RightAlt:       return "RAlt";
        case ShadowKey_Apostrophe:     return "'";
        case ShadowKey_Comma:          return ",";
        case ShadowKey_Minus:          return "-";
        case ShadowKey_Period:         return ".";
        case ShadowKey_Slash:          return "/";
        case ShadowKey_Semicolon:      return ";";
        case ShadowKey_Equal:          return "=";
        case ShadowKey_LeftBracket:    return "[";
        case ShadowKey_Backslash:      return "\\";
        case ShadowKey_RightBracket:   return "]";
        case ShadowKey_GraveAccent:    return "`";
        default:                       break;
        }
        if (key >= ShadowKey_0 && key <= ShadowKey_9) {
            return std::string(1, static_cast<char>('0' + (key - ShadowKey_0)));
        }
        if (key >= ShadowKey_A && key <= ShadowKey_Z) {
            return std::string(1, static_cast<char>('A' + (key - ShadowKey_A)));
        }
        if (key >= ShadowKey_F1 && key <= ShadowKey_F24) {
            return std::format("F{}", 1 + (key - ShadowKey_F1));
        }
        return std::format("Unk {:X}", key);
    }

    inline void RGBtoHSV(float r, float g, float b, float& h, float& s, float& v) {
        float max_val = std::max({ r, g, b });
        float min_val = std::min({ r, g, b });
        v = max_val;
        float delta = max_val - min_val;
        if (max_val > 0.0f) { s = delta / max_val; }
        else { s = 0.0f; h = 0.0f; return; }
        if (delta == 0.0f) { h = 0.0f; return; }
        if (r >= max_val) { h = (g - b) / delta; }
        else if (g >= max_val) { h = 2.0f + (b - r) / delta; }
        else { h = 4.0f + (r - g) / delta; }
        h *= 60.0f;
        if (h < 0.0f) h += 360.0f;
        h /= 360.0f;
    }

    inline void HSVtoRGB(float h, float s, float v, float& r, float& g, float& b) {
        if (s <= 0.0f) { r = g = b = v; return; }
        h *= 360.0f;
        if (h >= 360.0f) h = 0.0f;
        h /= 60.0f;
        int i = static_cast<int>(h);
        float ff = h - i;
        float p = v * (1.0f - s);
        float q = v * (1.0f - (s * ff));
        float t = v * (1.0f - (s * (1.0f - ff)));
        switch (i) {
        case 0: r = v; g = t; b = p; break;
        case 1: r = q; g = v; b = p; break;
        case 2: r = p; g = v; b = t; break;
        case 3: r = p; g = q; b = v; break;
        case 4: r = t; g = p; b = v; break;
        case 5: default: r = v; g = p; b = q; break;
        }
    }

    inline bool IsMouseHoveringRaw(Vec2 pos, Vec2 size) {
        return g_Ctx.MousePos.x >= pos.x && g_Ctx.MousePos.x <= pos.x + size.x &&
            g_Ctx.MousePos.y >= pos.y && g_Ctx.MousePos.y <= pos.y + size.y;
    }

    inline bool IsMouseHoveringResizeGrip(Vec2 windowPos, Vec2 windowSize, float effectiveGripSize, float cornerRadius) noexcept {
        if (effectiveGripSize <= 0.0f || windowSize.x <= 0.0f || windowSize.y <= 0.0f) {
            return false;
        }
        const float u = (windowPos.x + windowSize.x) - g_Ctx.MousePos.x;
        const float v = (windowPos.y + windowSize.y) - g_Ctx.MousePos.y;
        if (u < 0.0f || v < 0.0f || (u + v) > effectiveGripSize) {
            return false;
        }
        if (cornerRadius > 0.0f && u < cornerRadius && v < cornerRadius) {
            const float dx = cornerRadius - u;
            const float dy = cornerRadius - v;
            if (dx * dx + dy * dy > cornerRadius * cornerRadius) {
                return false;
            }
        }
        return true;
    }

    inline bool CanMouseHoverCurrentContext(bool allowWhileActive = true) {
        if (g_Ctx.CurrentWindowFlags & ShadowWindowFlags_NoMouseInputs) {
            return false;
        }

        // 弹窗存在且当前正在绘制背景控件时屏蔽交互（弹窗优先级最高，多层级弹窗互相遮挡判定）
        if (!g_Ctx.ActivePopups.empty()) {
            if (!g_Ctx.InPopup) {
                return false; // 不是任何弹窗内的控件，直接屏蔽
            }
            if (!g_Ctx.PopupStack.empty()) {
                size_t currentPopupId = g_Ctx.PopupStack.back().Id;
                bool foundCurrent = false;
                for (size_t pid : g_Ctx.ActivePopups) {
                    if (foundCurrent) {
                        // 在 ActivePopups 里排名靠后的属于更顶层的弹窗
                        auto it = g_Ctx.Windows.find(pid);
                        if (it != g_Ctx.Windows.end() && it->second.Id != 0) {
                            if (IsMouseHoveringRaw(it->second.Pos, it->second.Size)) {
                                return false;
                            }
                        }
                    }
                    if (pid == currentPopupId) {
                        foundCurrent = true;
                    }
                }
            }
        }

        // 窗口 Z 轴遮挡处理：不属于当前悬停窗口的背景元素直接屏蔽交互（排除当前窗口内的拖拽操作本身）
        if (!g_Ctx.InPopup && !g_Ctx.InTooltip && g_Ctx.CurrentWindow) {
            if (g_Ctx.HoveredWindowId != g_Ctx.CurrentWindow->Id) {
                if (!allowWhileActive) {
                    return false;
                }
                bool activeInThisWindow = g_Ctx.IsDragging || g_Ctx.IsResizing || g_Ctx.IsDraggingScrollbar ||
                    (g_Ctx.ActiveDragWindowId == g_Ctx.CurrentWindow->Id &&
                        (g_Ctx.DraggingSliderId != 0 || g_Ctx.DraggingTabId != 0 ||
                            g_Ctx.DraggingTabBarScrollId != 0 || g_Ctx.DraggingListBoxScrollId != 0));

                if (!activeInThisWindow) {
                    return false;
                }
            }
        }

        return true;
    }

    inline bool IsAnyOtherWindowDragging(size_t selfId) noexcept {
        if (g_Ctx.DraggingSliderId != 0 || g_Ctx.IsDraggingSV || g_Ctx.IsDraggingHue ||
            g_Ctx.IsDraggingAlpha || g_Ctx.DraggingTabId != 0 ||
            g_Ctx.DraggingTabBarScrollId != 0 || g_Ctx.DraggingListBoxScrollId != 0) {
            return true;
        }

        for (size_t i = 0; i < g_Ctx.PopupStack.size(); ++i) {
            const auto& frame = g_Ctx.PopupStack.Data[i];
            if (frame.Id != 0 && frame.CurrentWindowId != 0 && frame.CurrentWindowId != selfId) {
                if (frame.IsDragging || frame.IsResizing || frame.IsDraggingScrollbar) {
                    return true;
                }
            }
        }

        for (const auto& pair : g_Ctx.Windows) {
            if (pair.first == selfId) continue;
            if (g_Ctx.FrameCount - pair.second.LastAccessedFrame > 1) continue;

            bool overriddenByStack = false;
            for (size_t i = 0; i < g_Ctx.PopupStack.size(); ++i) {
                if (g_Ctx.PopupStack.Data[i].CurrentWindowId == pair.first) {
                    overriddenByStack = true;
                    break;
                }
            }
            if (overriddenByStack) continue;

            if (pair.second.IsDragging || pair.second.IsResizing || pair.second.IsDraggingScrollbar) {
                return true;
            }
        }

        return false;
    }

    inline bool IsMouseHovering(Vec2 pos, Vec2 size) {
        if (!CanMouseHoverCurrentContext(true)) {
            return false;
        }
        return IsMouseHoveringRaw(pos, size);
    }

    inline bool TryAssignKey(ShadowKey key) {
        if (g_Ctx.AssigningHotkey) {
            if (key == ShadowKey_Escape) {
                *g_Ctx.AssigningHotkey = ShadowKey_None;
            }
            else {
                *g_Ctx.AssigningHotkey = key;
            }
            g_Ctx.AssigningHotkey = nullptr;
            return true;
        }
        return false;
    }

    inline bool HandleKeyDown(ShadowKey key, bool isRepeat = false) {
        if (key <= ShadowKey_None || key >= ShadowKey_COUNT) return false;
        if (TryAssignKey(key)) return true;
        if (!g_Ctx.KeyStates[key]) {
            g_Ctx.HotkeyToggles[key] = !g_Ctx.HotkeyToggles[key];
            g_Ctx.KeyPressed[key] = true; // 仅在初次按下的那一帧置为 true
            g_Ctx.KeyPressTime[key] = g_Ctx.RealTimeSeconds;
        }
        else if (isRepeat) {
            // 当接收到操作系统/引擎发出的重复按键事件时，触发单帧脉冲以支持长按连发
            g_Ctx.KeyPressed[key] = true;
        }
        g_Ctx.KeyStates[key] = true;
        return false;
    }

    inline void HandleKeyUp(ShadowKey key) {
        if (key <= ShadowKey_None || key >= ShadowKey_COUNT) return;
        g_Ctx.KeyStates[key] = false;
        g_Ctx.KeyPressTime[key] = 0.0;
    }

    inline void ApplyHexInput(size_t hexId) {
        auto it = g_Ctx.InputBuffers.find(hexId);
        if (it == g_Ctx.InputBuffers.end()) return;
        const std::string& hex = it->second;

        if (hex.size() < 6) return;

        uint8_t rgba[4] = { 0, 0, 0, 255 };
        size_t count = std::min(hex.size() / 2, size_t(4));
        for (size_t i = 0; i < count; ++i) {
            uint8_t val = 0;
            auto [ptr, ec] = std::from_chars(hex.data() + i * 2, hex.data() + i * 2 + 2, val, 16);
            if (ec != std::errc() || ptr != hex.data() + i * 2 + 2) {
                return;
            }
            rgba[i] = val;
        }

        *g_Ctx.ColorPickerR = rgba[0] / 255.f;
        *g_Ctx.ColorPickerG = rgba[1] / 255.f;
        *g_Ctx.ColorPickerB = rgba[2] / 255.f;
        if (g_Ctx.ColorPickerA) *g_Ctx.ColorPickerA = rgba[3] / 255.f;

        RGBtoHSV(*g_Ctx.ColorPickerR, *g_Ctx.ColorPickerG, *g_Ctx.ColorPickerB,
            g_Ctx.ColorPickerH, g_Ctx.ColorPickerS, g_Ctx.ColorPickerV);
    }

    // 存储热键的完整信息（包括模式指针和is_active指针）
    struct RegisteredHotkeyInfo {
        int* hotkey;
        HotkeyMode* mode;
        bool* is_active;
    };

    inline std::vector<RegisteredHotkeyInfo> g_RegisteredHotkeyInfos;

    // 检查某个按键是否是已注册的热键
    inline bool IsHotkeyRegistered(ShadowKey key) {
        if (key <= ShadowKey_None || key >= ShadowKey_COUNT) return false;
        for (auto& info : g_RegisteredHotkeyInfos) {
            if (*info.hotkey == key && key != ShadowKey_None) {
                return true;
            }
        }
        return false;
    }

    // 更新所有已注册热键的 is_active 状态（每帧调用，无论菜单是否打开）
    inline void UpdateAllHotkeyStates() {
        for (auto& info : g_RegisteredHotkeyInfos) {
            bool validKey = info.hotkey && (*info.hotkey > ShadowKey_None && *info.hotkey < ShadowKey_COUNT);
            if (info.is_active && info.mode) {
                switch (*info.mode) {
                case HotkeyMode::None:
                    *info.is_active = false;
                    break;
                case HotkeyMode::HoldOn:
                    *info.is_active = validKey && g_Ctx.KeyStates[*info.hotkey];
                    break;
                case HotkeyMode::HoldOff:
                    *info.is_active = validKey && !g_Ctx.KeyStates[*info.hotkey];
                    break;
                case HotkeyMode::ToggleOn:
                    *info.is_active = validKey && g_Ctx.HotkeyToggles[*info.hotkey];
                    break;
                case HotkeyMode::AlwaysOn:
                    *info.is_active = true;
                    break;
                }
            }
            else if (info.is_active) {
                // 没有模式指针（简单版本的HotKey），is_active 就是 hotkey 是否被按下
                *info.is_active = validKey && g_Ctx.KeyStates[*info.hotkey];
            }
        }
    }

    inline ShadowMouseCursor GetMouseCursor() {
        return g_Ctx.MouseCursor;
    }

    inline void SetMouseCursor(ShadowMouseCursor cursor_type) {
        g_Ctx.MouseCursor = cursor_type;
    }

    inline void AddMousePosEvent(float x, float y) {
        g_Ctx.MousePos.x = x;
        g_Ctx.MousePos.y = y;
    }

    inline void AddMouseButtonEvent(ShadowMouseButton button, bool down) {
        ShadowKey mouseKey = ShadowKey_None;
        switch (button) {
        case ShadowMouseButton_Left:   mouseKey = ShadowKey_MouseLeft; break;
        case ShadowMouseButton_Right:  mouseKey = ShadowKey_MouseRight; break;
        case ShadowMouseButton_Middle: mouseKey = ShadowKey_MouseMiddle; break;
        case 3:                        mouseKey = ShadowKey_MouseX1; break;
        case 4:                        mouseKey = ShadowKey_MouseX2; break;
        default: break;
        }

        if (down) {
            bool wasDown = (mouseKey != ShadowKey_None) ? g_Ctx.KeyStates[mouseKey] : false;
            if (mouseKey != ShadowKey_None && HandleKeyDown(mouseKey)) {
                return;
            }
            if (button == ShadowMouseButton_Left) {
                g_Ctx.MouseDown = true;
                if (!wasDown) g_Ctx.MouseClicked = true;
            }
            else if (button == ShadowMouseButton_Right) {
                g_Ctx.RightMouseDown = true;
                if (!wasDown) g_Ctx.RightMouseClicked = true;
            }
            else if (button == ShadowMouseButton_Middle) {
                g_Ctx.MiddleMouseDown = true;
                if (!wasDown) g_Ctx.MiddleMouseClicked = true;
            }
        }
        else {
            if (mouseKey != ShadowKey_None) {
                HandleKeyUp(mouseKey);
            }
            if (button == ShadowMouseButton_Left) {
                g_Ctx.MouseDown = false;
                g_Ctx.IsDragging = false;
                g_Ctx.IsResizing = false;
            }
            else if (button == ShadowMouseButton_Right) {
                g_Ctx.RightMouseDown = false;
            }
            else if (button == ShadowMouseButton_Middle) {
                g_Ctx.MiddleMouseDown = false;
            }
        }
    }

    inline void AddMouseWheelEvent(float wheelY) {
        g_Ctx.MouseWheel += wheelY;
    }

    inline bool AddKeyEvent(ShadowKey key, bool down, bool isRepeat = false) {
        if (key <= ShadowKey_None || key >= ShadowKey_COUNT) return false;
        if (down) {
            return HandleKeyDown(key, isRepeat);
        }
        else {
            HandleKeyUp(key);
            return false;
        }
    }

    inline void AddInputCharacter(unsigned int c) {
        if (IsValidInputCodepoint(static_cast<uint32_t>(c))) {
            g_Ctx.InputChars.push_back(static_cast<uint32_t>(c));
        }
    }

    inline void AddInputCharacterUTF16(unsigned short c) {
        uint32_t cp = static_cast<uint32_t>(c);
        if (cp >= UNICODE_SURROGATE_HIGH_MIN && cp <= UNICODE_SURROGATE_HIGH_MAX) {
            g_Ctx.InputPendingSurrogate = static_cast<uint16_t>(cp);
            return;
        }
        if (cp >= UNICODE_SURROGATE_LOW_MIN && cp <= UNICODE_SURROGATE_LOW_MAX) {
            if (g_Ctx.InputPendingSurrogate >= UNICODE_SURROGATE_HIGH_MIN &&
                g_Ctx.InputPendingSurrogate <= UNICODE_SURROGATE_HIGH_MAX) {
                uint32_t high = static_cast<uint32_t>(g_Ctx.InputPendingSurrogate) - UNICODE_SURROGATE_HIGH_MIN;
                uint32_t low = cp - UNICODE_SURROGATE_LOW_MIN;
                g_Ctx.InputPendingSurrogate = 0;
                AddInputCharacter(UNICODE_BMP_SUPPLEMENT_BASE + ((high << 10) | low));
            }
            else {
                g_Ctx.InputPendingSurrogate = 0;
            }
            return;
        }
        g_Ctx.InputPendingSurrogate = 0;
        AddInputCharacter(cp);
    }

    inline void AddInputCharactersUTF8(std::string_view utf8_str) {
        size_t pos = 0;
        while (pos < utf8_str.size()) {
            size_t nextPos = pos;
            uint32_t cp = DecodeUTF8Codepoint(utf8_str, pos, nextPos);
            pos = nextPos;
            AddInputCharacter(cp);
        }
    }

    // 注册函数
    inline void RegisterHotkey(int* hotkey, HotkeyMode* mode, bool* is_active) {
        // 检查是否已注册（通过hotkey指针判断）
        for (auto& info : g_RegisteredHotkeyInfos) {
            if (info.hotkey == hotkey) {
                // 已注册，更新信息
                info.mode = mode;
                info.is_active = is_active;
                return;
            }
        }
        // 未注册，添加新条目
        g_RegisteredHotkeyInfos.push_back({ hotkey, mode, is_active });
    }

    inline void CloseCurrentPopup() {
        if (g_Ctx.ActivePopups.empty())
            return;

        // 如果当前处于弹窗上下文，标记栈顶备份为已关闭
        if (g_Ctx.InPopup && !g_Ctx.PopupStack.empty()) {
            auto& backup = g_Ctx.PopupStack.back();
            backup.Closed = true;
        }

        g_Ctx.ActivePopups.pop_back();
    }

    inline void PushClipRect(Vec2 min, Vec2 max) {
        g_Ctx.ClipStack.push_back({ min, max });
        g_Ctx.ClippingEnabled = true;

        if (g_Ctx.ClipStack.size() > 1) {
            Vec2 prevMin = g_Ctx.ClipMin;
            Vec2 prevMax = g_Ctx.ClipMax;
            g_Ctx.ClipMin.x = std::max(prevMin.x, min.x);
            g_Ctx.ClipMin.y = std::max(prevMin.y, min.y);
            g_Ctx.ClipMax.x = std::min(prevMax.x, max.x);
            g_Ctx.ClipMax.y = std::min(prevMax.y, max.y);
        }
        else {
            g_Ctx.ClipMin = min;
            g_Ctx.ClipMax = max;
        }
    }

    inline void PopClipRect() {
        if (!g_Ctx.ClipStack.empty()) {
            g_Ctx.ClipStack.pop_back();
        }

        if (g_Ctx.ClipStack.empty()) {
            g_Ctx.ClippingEnabled = false;
        }
        else {
            // 从头重建当前的剪裁交集区域
            g_Ctx.ClipMin = g_Ctx.ClipStack[0].first;
            g_Ctx.ClipMax = g_Ctx.ClipStack[0].second;
            for (size_t i = 1; i < g_Ctx.ClipStack.size(); ++i) {
                g_Ctx.ClipMin.x = std::max(g_Ctx.ClipMin.x, g_Ctx.ClipStack[i].first.x);
                g_Ctx.ClipMin.y = std::max(g_Ctx.ClipMin.y, g_Ctx.ClipStack[i].first.y);
                g_Ctx.ClipMax.x = std::min(g_Ctx.ClipMax.x, g_Ctx.ClipStack[i].second.x);
                g_Ctx.ClipMax.y = std::min(g_Ctx.ClipMax.y, g_Ctx.ClipStack[i].second.y);
            }
        }
    }

    inline bool IsRectVisible(Vec2 pos, Vec2 size) {
        if (!g_Ctx.ClippingEnabled) return true;
        if (pos.x + size.x < g_Ctx.ClipMin.x || pos.x > g_Ctx.ClipMax.x ||
            pos.y + size.y < g_Ctx.ClipMin.y || pos.y > g_Ctx.ClipMax.y) {
            return false;
        }
        return true;
    }

    inline bool IsItemVerticallyClipped(float itemHeight) noexcept {
        if (!g_Ctx.ClippingEnabled) return false;
        if (g_Ctx.ClipMin.x >= g_Ctx.ClipMax.x || g_Ctx.ClipMin.y >= g_Ctx.ClipMax.y) return true;
        return (g_Ctx.Cursor.y + itemHeight < g_Ctx.ClipMin.y) || (g_Ctx.Cursor.y > g_Ctx.ClipMax.y);
    }

    inline bool IsRectFullyVisible(Vec2 pos, Vec2 size) {
        if (!g_Ctx.ClippingEnabled) return true;
        return pos.x >= g_Ctx.ClipMin.x && pos.y >= g_Ctx.ClipMin.y &&
            (pos.x + size.x) <= g_Ctx.ClipMax.x && (pos.y + size.y) <= g_Ctx.ClipMax.y;
    }

    inline void ClipRect(Vec2& pos, Vec2& size) {
        if (!g_Ctx.ClippingEnabled) return;

        if (pos.x < g_Ctx.ClipMin.x) {
            size.x -= (g_Ctx.ClipMin.x - pos.x);
            pos.x = g_Ctx.ClipMin.x;
        }
        if (pos.y < g_Ctx.ClipMin.y) {
            size.y -= (g_Ctx.ClipMin.y - pos.y);
            pos.y = g_Ctx.ClipMin.y;
        }
        if (pos.x + size.x > g_Ctx.ClipMax.x) {
            size.x = g_Ctx.ClipMax.x - pos.x;
        }
        if (pos.y + size.y > g_Ctx.ClipMax.y) {
            size.y = g_Ctx.ClipMax.y - pos.y;
        }

        if (size.x < 0.f) size.x = 0.f;
        if (size.y < 0.f) size.y = 0.f;
    }

    inline Vec2 MeasureTextSize(std::string_view text) {
        if (text.empty()) return { 0.f, 0.f };
        ShadowFont font = g_Ctx.DefaultFont;
        float scaleVal = 1.0f;
        bool noSDF = false;
        if (!g_Ctx.FontStack.empty()) {
            font = g_Ctx.FontStack.back().Font;
            scaleVal = g_Ctx.FontStack.back().Scale;
            noSDF = g_Ctx.FontStack.back().NoSDF;
        }
        if (g_Ctx.TextSizeFn && font) {
            return g_Ctx.TextSizeFn(font, scaleVal, noSDF, text);
        }
        return { 0.f, 0.f };
    }

    inline Vec2 MeasureTextSize(std::wstring_view text) {
        if (text.empty()) return { 0.f, 0.f };
        return MeasureTextSize(ToUTF8(text));
    }

    inline float MeasureCharWidth(wchar_t ch) {
        return MeasureTextSize(std::wstring_view(&ch, 1)).x;
    }

    inline float MeasureTextHeight(std::string_view text) {
        if (text.empty()) return 0.f;

        Vec2 size = MeasureTextSize(text);
        return size.y;
    }

    inline ShadowTexture LoadTextureFromBuffer(const unsigned char* BufferData, size_t BufferSize) {
        if (g_Ctx.LoadTextureFromBufferCallback) {
            return g_Ctx.LoadTextureFromBufferCallback(BufferData, BufferSize);
        }
        return ShadowTexture{};
    }

    inline ShadowTexture LoadTextureFromFile(const wchar_t* FilePath) {
        if (g_Ctx.LoadTextureFromFileCallback) {
            return g_Ctx.LoadTextureFromFileCallback(FilePath);
        }
        return ShadowTexture{};
    }

    inline ShadowFont LoadFontFromFile(const wchar_t* FilePath, int32_t FontSize = DEFAULT_FONT_SIZE) {
        if (g_Ctx.LoadFontFromFileCallback) {
            return g_Ctx.LoadFontFromFileCallback(FilePath, FontSize);
        }
        return ShadowFont{};
    }

    inline ShadowFont LoadFontFromBuffer(const unsigned char* BufferData, size_t BufferSize, int32_t FontSize = DEFAULT_FONT_SIZE) {
        if (g_Ctx.LoadFontFromBufferCallback) {
            return g_Ctx.LoadFontFromBufferCallback(BufferData, BufferSize, FontSize);
        }
        return ShadowFont{};
    }

    inline void SetBackendSupportsTextPixelClipping(bool enabled = true) {
        g_Ctx.BackendSupportsTextPixelClipping = enabled;
    }

    inline void UpdateItemHeight() {
        Vec2 charSize = MeasureTextSize("A");
        g_Ctx.ItemHeight = charSize.y > 0.f ? charSize.y + g_Ctx.Style.FramePadding.y * 2.f : g_Ctx.Style.DefaultItemHeight;
    }

    inline void PushFont(ShadowFont font, float scale = 1.0f) {
        g_Ctx.FontStack.push_back({ font, scale, false });
        UpdateItemHeight();
    }

    inline void PopFont() {
        if (!g_Ctx.FontStack.empty()) {
            g_Ctx.FontStack.pop_back();
            UpdateItemHeight();
        }
    }

    inline void PushFontNoSDF(ShadowFont font, float scale = 1.0f) {
        g_Ctx.FontStack.push_back({ font, scale, true });
        UpdateItemHeight();
    }

    inline void PushTexture(ShadowTexture texture) {
        g_Ctx.TextureStack.push_back(texture);
    }

    inline void PopTexture() {
        if (!g_Ctx.TextureStack.empty()) {
            g_Ctx.TextureStack.pop_back();
        }
    }

    inline size_t MixID(size_t id) {
        if (!g_Ctx.IDStack.empty()) {
            id ^= g_Ctx.IDStack.back() + 0x9e3779b9 + (id << 6) + (id >> 2);
        }
        return id;
    }

    inline size_t GetID(std::string_view str_id) {
        return MixID(HashString(str_id));
    }

    inline size_t GetID(int int_id) {
        return MixID(std::hash<int>()(int_id));
    }

    inline size_t GetID(const void* ptr_id) {
        return MixID(std::hash<const void*>()(ptr_id));
    }

    inline void PushID(int int_id) {
        g_Ctx.IDStack.push_back(GetID(int_id));
    }

    inline void PushID(std::string_view str_id) {
        g_Ctx.IDStack.push_back(GetID(str_id));
    }

    inline void PushID(const void* ptr_id) {
        g_Ctx.IDStack.push_back(GetID(ptr_id));
    }

    inline void PopID() {
        if (!g_Ctx.IDStack.empty()) {
            g_Ctx.IDStack.pop_back();
        }
    }

    inline void ParseLabel(std::string_view raw, std::string_view& display_name, size_t& id) {
        id = GetID(raw);

        size_t pos = raw.find("##");
        display_name = (pos != std::string_view::npos) ? raw.substr(0, pos) : raw;
    }

    inline void OpenPopup(size_t id) {
        if (std::find(g_Ctx.ActivePopups.begin(), g_Ctx.ActivePopups.end(), id) == g_Ctx.ActivePopups.end()) {
            g_Ctx.ActivePopups.push_back(id);
        }
    }

    inline void OpenPopup(std::string_view name) {
        OpenPopup(GetID(name));
    }

    inline bool IsPopupOpen(size_t id) {
        return std::find(g_Ctx.ActivePopups.begin(), g_Ctx.ActivePopups.end(), id) != g_Ctx.ActivePopups.end();
    }

    inline bool IsPopupOpen(std::string_view name) {
        return IsPopupOpen(GetID(name));
    }

    inline float GetRightMargin() {
        return GetEffectiveWindowPaddingX() + g_Ctx.CurrentScrollbarWidth + g_Ctx.Style.ScrollbarMargin;
    }

    inline void PushTextWrapPos(float wrap_pos_x = 0.0f) {
        // 如果传入的是 0.0f（默认参数）或负数，则使用当前窗口的默认右边界
        if (wrap_pos_x <= 0.0f) {
            wrap_pos_x = g_Ctx.WindowPos.x + g_Ctx.WindowSize.x - GetRightMargin();
        }
        else {
            wrap_pos_x = g_Ctx.Cursor.x + wrap_pos_x;
        }

        // 如果堆栈不为空，需要将新的位置与上一个位置进行比较，取较小值，确保嵌套时换行越来越靠左。
        if (!g_Ctx.TextWrapPosStack.empty()) {
            wrap_pos_x = std::min(wrap_pos_x, g_Ctx.TextWrapPosStack.back());
        }

        g_Ctx.TextWrapPosStack.push_back(wrap_pos_x);
    }

    inline void PopTextWrapPos() {
        if (!g_Ctx.TextWrapPosStack.empty()) {
            g_Ctx.TextWrapPosStack.pop_back();
        }
    }

    inline bool IsDisabled() {
        return !g_Ctx.DisabledStack.empty() && g_Ctx.DisabledStack.back();
    }

    inline Color GetColor(int idx) {
        Color col = (idx >= 0 && idx < GuiCol_COUNT) ? g_Ctx.Style.Colors[idx] : Color{ 1.f, 1.f, 1.f, 1.f };
        if (IsDisabled()) {
            col.a *= g_Ctx.Style.DisabledAlpha;
        }
        col.a *= g_Ctx.Style.Alpha;
        return col;
    }

    inline Color GetColor(GuiCol_ idx) {
        return GetColor(static_cast<int>(idx));
    }

    inline Color GetColor(Color col) {
        if (IsDisabled()) {
            col.a *= g_Ctx.Style.DisabledAlpha;
        }
        col.a *= g_Ctx.Style.Alpha;
        return col;
    }

    inline void PushTextOutline(std::optional<Color> outlineColor = std::nullopt) {
        Color col = GetColor(GuiCol_TextOutline);
        if (!g_Ctx.TextOutlineStack.empty()) {
            col = g_Ctx.TextOutlineStack.back().OutlineColor;
        }
        if (outlineColor.has_value()) {
            col = outlineColor.value();
        }
        g_Ctx.TextOutlineStack.push_back({ true, col });
    }

    inline void PopTextOutline() {
        if (!g_Ctx.TextOutlineStack.empty()) {
            g_Ctx.TextOutlineStack.pop_back();
        }
    }

    inline void PushTextPixelSnap(bool snap = true) {
        g_Ctx.TextPixelSnapStack.push_back(snap);
    }

    inline void PopTextPixelSnap() {
        if (!g_Ctx.TextPixelSnapStack.empty()) {
            g_Ctx.TextPixelSnapStack.pop_back();
        }
    }

    inline void PushStyleColor(int idx, Color val) {
        if (idx >= 0 && idx < GuiCol_COUNT) {
            g_Ctx.StyleColorStack.push_back({ idx, g_Ctx.Style.Colors[idx] });
            g_Ctx.Style.Colors[idx] = val;
        }
    }

    inline void PopStyleColor(int count = 1) {
        while (count > 0 && !g_Ctx.StyleColorStack.empty()) {
            const auto& mod = g_Ctx.StyleColorStack.back();
            g_Ctx.Style.Colors[mod.ColIdx] = mod.BackupColor;
            g_Ctx.StyleColorStack.pop_back();
            count--;
        }
    }

    inline float GetCurrentGamma() {
        return !g_Ctx.GammaStack.empty() ? g_Ctx.GammaStack.back() : DEFAULT_GAMMA;
    }

    inline void PushGamma(float gamma) {
        g_Ctx.GammaStack.push_back(gamma > MIN_GAMMA_VALUE ? gamma : DEFAULT_GAMMA);
    }

    inline void PopGamma() {
        if (!g_Ctx.GammaStack.empty()) {
            g_Ctx.GammaStack.pop_back();
        }
    }

    inline void PushStyleVar(GuiStyleVar idx, float val) {
        switch (idx) {
        case GuiStyleVar_Alpha:
            g_Ctx.StyleVarStack.emplace_back(idx, g_Ctx.Style.Alpha);
            g_Ctx.Style.Alpha = val;
            break;
        case GuiStyleVar_WindowRounding:
            g_Ctx.StyleVarStack.emplace_back(idx, g_Ctx.Style.WindowRounding);
            g_Ctx.Style.WindowRounding = val;
            break;
        case GuiStyleVar_ChildRounding:
            g_Ctx.StyleVarStack.emplace_back(idx, g_Ctx.Style.ChildRounding);
            g_Ctx.Style.ChildRounding = val;
            break;
        case GuiStyleVar_PopupRounding:
            g_Ctx.StyleVarStack.emplace_back(idx, g_Ctx.Style.PopupRounding);
            g_Ctx.Style.PopupRounding = val;
            break;
        case GuiStyleVar_FrameRounding:
            g_Ctx.StyleVarStack.emplace_back(idx, g_Ctx.Style.FrameRounding);
            g_Ctx.Style.FrameRounding = val;
            break;
        case GuiStyleVar_ScrollbarRounding:
            g_Ctx.StyleVarStack.emplace_back(idx, g_Ctx.Style.ScrollbarRounding);
            g_Ctx.Style.ScrollbarRounding = val;
            break;
        case GuiStyleVar_GrabRounding:
            g_Ctx.StyleVarStack.emplace_back(idx, g_Ctx.Style.GrabRounding);
            g_Ctx.Style.GrabRounding = val;
            break;
        case GuiStyleVar_TabRounding:
            g_Ctx.StyleVarStack.emplace_back(idx, g_Ctx.Style.TabRounding);
            g_Ctx.Style.TabRounding = val;
            break;
        case GuiStyleVar_ScrollbarSize:
            g_Ctx.StyleVarStack.emplace_back(idx, g_Ctx.Style.ScrollbarSize);
            g_Ctx.Style.ScrollbarSize = val;
            break;
        case GuiStyleVar_ScrollbarMargin:
            g_Ctx.StyleVarStack.emplace_back(idx, g_Ctx.Style.ScrollbarMargin);
            g_Ctx.Style.ScrollbarMargin = val;
            break;
        case GuiStyleVar_ResizeGripSize:
            g_Ctx.StyleVarStack.emplace_back(idx, g_Ctx.Style.ResizeGripSize);
            g_Ctx.Style.ResizeGripSize = val;
            break;
        case GuiStyleVar_TabExtraWidth:
            g_Ctx.StyleVarStack.emplace_back(idx, g_Ctx.Style.TabExtraWidth);
            g_Ctx.Style.TabExtraWidth = val;
            break;
        case GuiStyleVar_ControlOffsetMin:
            g_Ctx.StyleVarStack.emplace_back(idx, g_Ctx.Style.ControlOffsetMin);
            g_Ctx.Style.ControlOffsetMin = val;
            break;
        case GuiStyleVar_ControlOffsetRatio:
            g_Ctx.StyleVarStack.emplace_back(idx, g_Ctx.Style.ControlOffsetRatio);
            g_Ctx.Style.ControlOffsetRatio = val;
            break;
        case GuiStyleVar_CPPadding:
            g_Ctx.StyleVarStack.emplace_back(idx, g_Ctx.Style.CPPadding);
            g_Ctx.Style.CPPadding = val;
            break;
        case GuiStyleVar_CPSVSize:
            g_Ctx.StyleVarStack.emplace_back(idx, g_Ctx.Style.CPSVSize);
            g_Ctx.Style.CPSVSize = val;
            break;
        case GuiStyleVar_CPHueWidth:
            g_Ctx.StyleVarStack.emplace_back(idx, g_Ctx.Style.CPHueWidth);
            g_Ctx.Style.CPHueWidth = val;
            break;
        case GuiStyleVar_CPAlphaWidth:
            g_Ctx.StyleVarStack.emplace_back(idx, g_Ctx.Style.CPAlphaWidth);
            g_Ctx.Style.CPAlphaWidth = val;
            break;
        case GuiStyleVar_CPSpacing:
            g_Ctx.StyleVarStack.emplace_back(idx, g_Ctx.Style.CPSpacing);
            g_Ctx.Style.CPSpacing = val;
            break;
        case GuiStyleVar_FontScaleDpi:
            g_Ctx.StyleVarStack.emplace_back(idx, g_Ctx.Style.FontScaleDpi);
            g_Ctx.Style.FontScaleDpi = val;
            break;
        case GuiStyleVar_IndentSpacing:
            g_Ctx.StyleVarStack.emplace_back(idx, g_Ctx.Style.IndentSpacing);
            g_Ctx.Style.IndentSpacing = val;
            break;
        default:
            break;
        }
    }

    inline void PushStyleVar(GuiStyleVar idx, Vec2 val) {
        switch (idx) {
        case GuiStyleVar_WindowPadding:
            g_Ctx.StyleVarStack.emplace_back(idx, g_Ctx.Style.WindowPadding);
            g_Ctx.Style.WindowPadding = val;
            break;
        case GuiStyleVar_FramePadding:
            g_Ctx.StyleVarStack.emplace_back(idx, g_Ctx.Style.FramePadding);
            g_Ctx.Style.FramePadding = val;
            UpdateItemHeight();
            break;
        case GuiStyleVar_ItemSpacing:
            g_Ctx.StyleVarStack.emplace_back(idx, g_Ctx.Style.ItemSpacing);
            g_Ctx.Style.ItemSpacing = val;
            break;
        case GuiStyleVar_WindowMinSize:
            g_Ctx.StyleVarStack.emplace_back(idx, g_Ctx.Style.WindowMinSize);
            g_Ctx.Style.WindowMinSize = val;
            break;
        default:
            break;
        }
    }

    inline void PopStyleVar(int count = 1) {
        while (count > 0 && !g_Ctx.StyleVarStack.empty()) {
            const auto& mod = g_Ctx.StyleVarStack.back();
            switch (mod.Idx) {
            case GuiStyleVar_Alpha:
                g_Ctx.Style.Alpha = mod.BackupFloat;
                break;
            case GuiStyleVar_WindowRounding:
                g_Ctx.Style.WindowRounding = mod.BackupFloat;
                break;
            case GuiStyleVar_ChildRounding:
                g_Ctx.Style.ChildRounding = mod.BackupFloat;
                break;
            case GuiStyleVar_PopupRounding:
                g_Ctx.Style.PopupRounding = mod.BackupFloat;
                break;
            case GuiStyleVar_FrameRounding:
                g_Ctx.Style.FrameRounding = mod.BackupFloat;
                break;
            case GuiStyleVar_ScrollbarRounding:
                g_Ctx.Style.ScrollbarRounding = mod.BackupFloat;
                break;
            case GuiStyleVar_GrabRounding:
                g_Ctx.Style.GrabRounding = mod.BackupFloat;
                break;
            case GuiStyleVar_TabRounding:
                g_Ctx.Style.TabRounding = mod.BackupFloat;
                break;
            case GuiStyleVar_WindowPadding:
                g_Ctx.Style.WindowPadding = mod.BackupVec2;
                break;
            case GuiStyleVar_FramePadding:
                g_Ctx.Style.FramePadding = mod.BackupVec2;
                UpdateItemHeight();
                break;
            case GuiStyleVar_ItemSpacing:
                g_Ctx.Style.ItemSpacing = mod.BackupVec2;
                break;
            case GuiStyleVar_ScrollbarSize:
                g_Ctx.Style.ScrollbarSize = mod.BackupFloat;
                break;
            case GuiStyleVar_ScrollbarMargin:
                g_Ctx.Style.ScrollbarMargin = mod.BackupFloat;
                break;
            case GuiStyleVar_ResizeGripSize:
                g_Ctx.Style.ResizeGripSize = mod.BackupFloat;
                break;
            case GuiStyleVar_TabExtraWidth:
                g_Ctx.Style.TabExtraWidth = mod.BackupFloat;
                break;
            case GuiStyleVar_ControlOffsetMin:
                g_Ctx.Style.ControlOffsetMin = mod.BackupFloat;
                break;
            case GuiStyleVar_ControlOffsetRatio:
                g_Ctx.Style.ControlOffsetRatio = mod.BackupFloat;
                break;
            case GuiStyleVar_CPPadding:
                g_Ctx.Style.CPPadding = mod.BackupFloat;
                break;
            case GuiStyleVar_CPSVSize:
                g_Ctx.Style.CPSVSize = mod.BackupFloat;
                break;
            case GuiStyleVar_CPHueWidth:
                g_Ctx.Style.CPHueWidth = mod.BackupFloat;
                break;
            case GuiStyleVar_CPAlphaWidth:
                g_Ctx.Style.CPAlphaWidth = mod.BackupFloat;
                break;
            case GuiStyleVar_CPSpacing:
                g_Ctx.Style.CPSpacing = mod.BackupFloat;
                break;
            case GuiStyleVar_WindowMinSize:
                g_Ctx.Style.WindowMinSize = mod.BackupVec2;
                break;
            case GuiStyleVar_FontScaleDpi:
                g_Ctx.Style.FontScaleDpi = mod.BackupFloat;
                break;
            case GuiStyleVar_IndentSpacing:
                g_Ctx.Style.IndentSpacing = mod.BackupFloat;
                break;
            default:
                break;
            }
            g_Ctx.StyleVarStack.pop_back();
            count--;
        }
    }

    inline std::string ClipTextStringEx(std::string_view text, Vec2 pos, Vec2& outPos, bool& shouldDraw, ShadowFont font, float fontScale, bool noSDF, Vec2* outTextSize = nullptr) {
        shouldDraw = true;
        outPos = pos;
        if (text.empty()) {
            shouldDraw = false;
            return "";
        }

        auto MeasureFn = [&](std::string_view sv) -> Vec2 {
            if (sv.empty() || !font || !g_Ctx.TextSizeFn) return { 0.f, 0.f };
            return g_Ctx.TextSizeFn(font, fontScale, noSDF, sv);
            };

        if (!g_Ctx.ClippingEnabled) {
            if (outTextSize) *outTextSize = MeasureFn(text);
            return std::string(text);
        }

        if (g_Ctx.ClipMin.x >= g_Ctx.ClipMax.x || g_Ctx.ClipMin.y >= g_Ctx.ClipMax.y ||
            pos.y < g_Ctx.ClipMin.y || pos.y >= g_Ctx.ClipMax.y || pos.x >= g_Ctx.ClipMax.x) {
            shouldDraw = false;
            return "";
        }

        // 长文本水平方向裁剪快速路径：避免在完全剪裁前全量测量和全串转码 wstring
        if (pos.x >= g_Ctx.ClipMin.x && text.size() > INPUT_TEXT_SEARCH_CHUNK_BYTES) {
            float availWidth = g_Ctx.ClipMax.x - pos.x;
            size_t endByte = FindUtf8PrefixEndByWidth(text, 0, availWidth, MeasureFn);
            if (endByte < text.size()) {
                std::string_view sliced = text.substr(0, endByte);
                Vec2 slicedSize = MeasureFn(sliced);
                if (pos.y + slicedSize.y > g_Ctx.ClipMax.y) {
                    shouldDraw = false;
                    return "";
                }
                if (slicedSize.x > availWidth && endByte > 0) {
                    size_t prevEnd = static_cast<size_t>(Utf8PrevCharPos(sliced, static_cast<int>(endByte)));
                    if (prevEnd == 0) {
                        shouldDraw = false;
                        return "";
                    }
                    sliced = text.substr(0, prevEnd);
                    slicedSize = MeasureFn(sliced);
                }
                if (outTextSize) *outTextSize = slicedSize;
                return std::string(sliced);
            }
        }

        Vec2 fullSize = MeasureFn(text);
        if (pos.y + fullSize.y > g_Ctx.ClipMax.y || pos.y < g_Ctx.ClipMin.y) {
            shouldDraw = false;
            return "";
        }

        if (pos.x >= g_Ctx.ClipMax.x || pos.x + fullSize.x <= g_Ctx.ClipMin.x) {
            shouldDraw = false;
            return "";
        }

        // 快速路径：水平方向完全在裁剪区域内，无需转码或逐字测量
        if (pos.x >= g_Ctx.ClipMin.x && pos.x + fullSize.x <= g_Ctx.ClipMax.x) {
            if (outTextSize) *outTextSize = fullSize;
            return std::string(text);
        }

        size_t startByte = 0;
        if (pos.x < g_Ctx.ClipMin.x) {
            float needSkipW = g_Ctx.ClipMin.x - pos.x;
            startByte = FindUtf8PrefixEndByWidth(text, 0, needSkipW, MeasureFn);
            if (startByte >= text.size()) {
                shouldDraw = false;
                return "";
            }
            float startOffsetX = MeasureFn(text.substr(0, startByte)).x;
            outPos.x = pos.x + startOffsetX;
        }

        std::string_view remaining = text.substr(startByte);
        Vec2 currSize = (startByte == 0) ? fullSize : MeasureFn(remaining);
        if (outPos.x + currSize.x > g_Ctx.ClipMax.x) {
            float availWidth = g_Ctx.ClipMax.x - outPos.x;
            if (availWidth <= 0.0f) {
                shouldDraw = false;
                return "";
            }
            size_t endByte = FindUtf8PrefixEndByWidth(remaining, 0, availWidth, MeasureFn);
            std::string_view sliced = remaining.substr(0, endByte);
            Vec2 slicedSize = MeasureFn(sliced);
            if (slicedSize.x > availWidth && endByte > 0) {
                size_t prevEnd = static_cast<size_t>(Utf8PrevCharPos(sliced, static_cast<int>(endByte)));
                if (prevEnd == 0) {
                    shouldDraw = false;
                    return "";
                }
                sliced = remaining.substr(0, prevEnd);
                slicedSize = MeasureFn(sliced);
            }
            if (sliced.empty()) {
                shouldDraw = false;
                return "";
            }
            if (outTextSize) *outTextSize = slicedSize;
            return std::string(sliced);
        }

        if (outTextSize) *outTextSize = currSize;
        return std::string(remaining);
    }

    inline std::string ClipTextString(std::string_view text, Vec2 pos, Vec2& outPos, bool& shouldDraw) {
        ShadowFont font = g_Ctx.DefaultFont;
        float scaleVal = 1.0f;
        bool noSDF = false;
        if (!g_Ctx.FontStack.empty()) {
            font = g_Ctx.FontStack.back().Font;
            scaleVal = g_Ctx.FontStack.back().Scale;
            noSDF = g_Ctx.FontStack.back().NoSDF;
        }
        return ClipTextStringEx(text, pos, outPos, shouldDraw, font, scaleVal, noSDF, nullptr);
    }

    inline int CalcCircleAutoSegmentCount(float radius, float maxError = CIRCLE_TESSELLATION_MAX_ERROR) noexcept {
        if (radius <= 0.0f) {
            return CIRCLE_AUTO_MIN_SEGMENTS;
        }
        const float err = std::max(0.05f, maxError);
        if (err >= radius) {
            return CIRCLE_AUTO_MIN_SEGMENTS;
        }
        const float cosHalf = std::clamp(1.0f - err / radius, -1.0f, 1.0f);
        const float stepAngle = std::acos(cosHalf);
        if (stepAngle <= 1e-5f) {
            return CIRCLE_AUTO_MAX_SEGMENTS;
        }
        const int segs = static_cast<int>(std::ceil((SHADOW_TWO_PI * 0.5f) / stepAngle));
        return std::clamp(segs, CIRCLE_AUTO_MIN_SEGMENTS, CIRCLE_AUTO_MAX_SEGMENTS);
    }

    inline void ShadowDrawList::AddLine(Vec2 start, Vec2 end, Color color, float thickness) {
        GetCmdBuffer().push_back({ ShadowDrawCmdType::Line, start, end, color, thickness, "", ShadowFont{}, 1.0f, g_Ctx.ClippingEnabled, g_Ctx.ClipMin, g_Ctx.ClipMax,{ 0,0 },{ 0,0 },{ 0,0 },{ 0,0,0,0 },{ 0,0,0,0 }, false, false, !g_Ctx.TextureStack.empty() ? g_Ctx.TextureStack.back() : ShadowTexture{}, 0.f, ShadowDrawFlags_RoundCornersAll, GetCurrentGamma() });
    }

    inline void ShadowDrawList::AddRect(Vec2 pos, Vec2 size, Color color, float thickness, float rounding, ShadowDrawFlags flags) {
        ShadowTexture tex = !g_Ctx.TextureStack.empty() ? g_Ctx.TextureStack.back() : ShadowTexture{};

        bool roundTL = (flags & ShadowDrawFlags_RoundCornersTopLeft) && !(flags & ShadowDrawFlags_RoundCornersNone);
        bool roundTR = (flags & ShadowDrawFlags_RoundCornersTopRight) && !(flags & ShadowDrawFlags_RoundCornersNone);
        bool roundBL = (flags & ShadowDrawFlags_RoundCornersBottomLeft) && !(flags & ShadowDrawFlags_RoundCornersNone);
        bool roundBR = (flags & ShadowDrawFlags_RoundCornersBottomRight) && !(flags & ShadowDrawFlags_RoundCornersNone);

        bool noRound = (rounding <= 0.0f) || (!roundTL && !roundTR && !roundBL && !roundBR);

        if (!tex && noRound && thickness > 0.0f && size.x > 0.0f && size.y > 0.0f) {
            const float halfThick = thickness * 0.5f;
            const float topBottomWidth = size.x + thickness;
            const float sideHeight = size.y - thickness;

            if (topBottomWidth > 0.0f) {
                AddRectFilled(
                    { pos.x - halfThick, pos.y - halfThick },
                    { topBottomWidth, thickness },
                    color,
                    0.0f,
                    ShadowDrawFlags_RoundCornersNone
                );

                AddRectFilled(
                    { pos.x - halfThick, pos.y + size.y - halfThick },
                    { topBottomWidth, thickness },
                    color,
                    0.0f,
                    ShadowDrawFlags_RoundCornersNone
                );
            }

            if (sideHeight > 0.0f) {
                AddRectFilled(
                    { pos.x - halfThick, pos.y + halfThick },
                    { thickness, sideHeight },
                    color,
                    0.0f,
                    ShadowDrawFlags_RoundCornersNone
                );

                AddRectFilled(
                    { pos.x + size.x - halfThick, pos.y + halfThick },
                    { thickness, sideHeight },
                    color,
                    0.0f,
                    ShadowDrawFlags_RoundCornersNone
                );
            }

            return;
        }

        GetCmdBuffer().push_back({
            ShadowDrawCmdType::Rect,
            pos,
            size,
            color,
            thickness,
            "",
            ShadowFont{},
            1.0f,
            g_Ctx.ClippingEnabled,
            g_Ctx.ClipMin,
            g_Ctx.ClipMax,
            { 0, 0 },
            { 0, 0 },
            { 0, 0 },
            { 0, 0, 0, 0 },
            { 0, 0, 0, 0 },
            false,
            false,
            tex,
            rounding,
            flags,
            GetCurrentGamma()
            });
    }

    inline void ShadowDrawList::AddRectFilled(Vec2 pos, Vec2 size, Color color, float rounding, ShadowDrawFlags flags) {
        GetCmdBuffer().push_back({ ShadowDrawCmdType::RectFilled, pos, size, color, 1.0f, "", ShadowFont{}, 1.0f, g_Ctx.ClippingEnabled, g_Ctx.ClipMin, g_Ctx.ClipMax,{ 0,0 },{ 0,0 },{ 0,0 },{ 0,0,0,0 },{ 0,0,0,0 }, false, false, !g_Ctx.TextureStack.empty() ? g_Ctx.TextureStack.back() : ShadowTexture{}, rounding, flags, GetCurrentGamma() });
    }

    inline void DrawRectFilledClippedToRoundedRect(ShadowDrawList* drawList, Vec2 rectPos, Vec2 rectSize, Vec2 outerPos, Vec2 outerSize, float rounding, Color color) {
        if (!drawList || rectSize.x <= 0.0f || rectSize.y <= 0.0f || outerSize.x <= 0.0f || outerSize.y <= 0.0f) {
            return;
        }

        const float radius = CalcEffectiveRounding(rounding, outerSize);
        if (radius <= 0.0f) {
            drawList->AddRectFilled(rectPos, rectSize, color, 0.0f, ShadowDrawFlags_RoundCornersNone);
            return;
        }

        const float rectLeft = std::max(rectPos.x, outerPos.x);
        const float rectRight = std::min(rectPos.x + rectSize.x, outerPos.x + outerSize.x);
        const float rectTop = std::max(rectPos.y, outerPos.y);
        const float rectBottom = std::min(rectPos.y + rectSize.y, outerPos.y + outerSize.y);
        if (rectRight <= rectLeft || rectBottom <= rectTop) {
            return;
        }

        const float topBandEnd = outerPos.y + radius;
        const float bottomBandStart = outerPos.y + outerSize.y - radius;

        if (rectTop < topBandEnd) {
            const float bandBottom = std::min(rectBottom, topBandEnd);
            for (float y = rectTop; y < bandBottom; y += ROUNDED_BAND_SCANLINE_HEIGHT) {
                const float rh = std::min(ROUNDED_BAND_SCANLINE_HEIGHT, bandBottom - y);
                const float yMid = y + rh * 0.5f;
                const float inset = CalcRoundedCornerInsetAtOffset(radius, yMid - outerPos.y);
                const float x1 = std::max(rectLeft, outerPos.x + inset);
                const float x2 = std::min(rectRight, outerPos.x + outerSize.x - inset);
                if (x2 > x1) {
                    drawList->AddRectFilled({ x1, y }, { x2 - x1, rh }, color, 0.0f, ShadowDrawFlags_RoundCornersNone);
                }
            }
        }

        const float midTop = std::max(rectTop, topBandEnd);
        const float midBottom = std::min(rectBottom, bottomBandStart);
        if (midBottom > midTop) {
            drawList->AddRectFilled({ rectLeft, midTop }, { rectRight - rectLeft, midBottom - midTop }, color, 0.0f, ShadowDrawFlags_RoundCornersNone);
        }

        if (rectBottom > bottomBandStart) {
            const float bandTop = std::max(rectTop, bottomBandStart);
            for (float y = bandTop; y < rectBottom; y += ROUNDED_BAND_SCANLINE_HEIGHT) {
                const float rh = std::min(ROUNDED_BAND_SCANLINE_HEIGHT, rectBottom - y);
                const float yMid = y + rh * 0.5f;
                const float inset = CalcRoundedCornerInsetAtOffset(radius, (outerPos.y + outerSize.y) - yMid);
                const float x1 = std::max(rectLeft, outerPos.x + inset);
                const float x2 = std::min(rectRight, outerPos.x + outerSize.x - inset);
                if (x2 > x1) {
                    drawList->AddRectFilled({ x1, y }, { x2 - x1, rh }, color, 0.0f, ShadowDrawFlags_RoundCornersNone);
                }
            }
        }
    }

    inline void ShadowDrawList::AddTexture(Vec2 pos, Vec2 size, Color color, ShadowTexture texture) {
        ShadowTexture tex = texture ? texture : (!g_Ctx.TextureStack.empty() ? g_Ctx.TextureStack.back() : ShadowTexture{});
        GetCmdBuffer().push_back({ ShadowDrawCmdType::Texture, pos, size, color, 1.0f, "", ShadowFont{}, 1.0f, g_Ctx.ClippingEnabled, g_Ctx.ClipMin, g_Ctx.ClipMax,{ 0,0 },{ 0,0 },{ 0,0 },{ 0,0,0,0 },{ 0,0,0,0 }, false, false, tex, 0.f, ShadowDrawFlags_RoundCornersAll, GetCurrentGamma() });
    }

    inline void ShadowDrawList::AddTriangle(Vec2 p1, Vec2 p2, Vec2 p3, Color color, float thickness) {
        GetCmdBuffer().push_back({ ShadowDrawCmdType::Triangle,{ 0,0 },{ 0,0 }, color, thickness, "", ShadowFont{}, 1.0f, g_Ctx.ClippingEnabled, g_Ctx.ClipMin, g_Ctx.ClipMax, p1, p2, p3,{ 0,0,0,0 },{ 0,0,0,0 }, false, false, !g_Ctx.TextureStack.empty() ? g_Ctx.TextureStack.back() : ShadowTexture{}, 0.f, ShadowDrawFlags_RoundCornersAll, GetCurrentGamma() });
    }

    inline void ShadowDrawList::AddTriangleFilled(Vec2 p1, Vec2 p2, Vec2 p3, Color color) {
        GetCmdBuffer().push_back({ ShadowDrawCmdType::TriangleFilled,{ 0,0 },{ 0,0 }, color, 1.0f, "", ShadowFont{}, 1.0f, g_Ctx.ClippingEnabled, g_Ctx.ClipMin, g_Ctx.ClipMax, p1, p2, p3,{ 0,0,0,0 },{ 0,0,0,0 }, false, false, !g_Ctx.TextureStack.empty() ? g_Ctx.TextureStack.back() : ShadowTexture{}, 0.f, ShadowDrawFlags_RoundCornersAll, GetCurrentGamma() });
    }

    inline void ShadowDrawList::AddCircleFilled(Vec2 center, float radius, Color color) {
        if (radius <= 0.0f) return;
        GetCmdBuffer().push_back({
            ShadowDrawCmdType::CircleFilled,
            center,
            { radius, radius },
            color,
            1.0f,
            "",
            ShadowFont{},
            1.0f,
            g_Ctx.ClippingEnabled,
            g_Ctx.ClipMin,
            g_Ctx.ClipMax,
            { 0, 0 },
            { 0, 0 },
            { 0, 0 },
            { 0, 0, 0, 0 },
            { 0, 0, 0, 0 },
            false,
            false,
            ShadowTexture{},
            0.f,
            ShadowDrawFlags_RoundCornersAll,
            GetCurrentGamma()
            });
    }

    inline void ShadowDrawList::AddArc(Vec2 center, float radius, float a_min, float a_max, Color color, float thickness, int num_segments, ShadowDrawFlags flags) {
        if (radius <= 0.0f || thickness <= 0.0f) {
            return;
        }
        const float span = a_max - a_min;
        if (std::abs(span) < 1e-4f) {
            return;
        }
        if (std::abs(span) >= SHADOW_TWO_PI - 1e-3f) {
            AddCircle(center, radius, color, num_segments, thickness, flags);
            return;
        }

        int segments = num_segments;
        if (segments <= 0) {
            const int fullSegs = CalcCircleAutoSegmentCount(radius);
            segments = std::max(2, static_cast<int>(std::ceil(static_cast<float>(fullSegs) * (std::abs(span) / SHADOW_TWO_PI))));
        }

        std::vector<Vec2> pts;
        pts.reserve(static_cast<size_t>(segments) + 1);
        for (int i = 0; i <= segments; ++i) {
            const float t = static_cast<float>(i) / static_cast<float>(segments);
            const float a = a_min + span * t;
            pts.push_back({ center.x + std::cos(a) * radius, center.y + std::sin(a) * radius });
        }
        AddPolyline(pts.data(), segments + 1, color, thickness, flags);
    }

    inline void ShadowDrawList::AddArcFilled(Vec2 center, float inner_radius, float outer_radius, float a_min, float a_max, Color color, int num_segments, ShadowDrawFlags flags) {
        if (outer_radius <= inner_radius || outer_radius <= 0.0f || inner_radius < 0.0f) {
            return;
        }
        const float span = a_max - a_min;
        if (std::abs(span) < 1e-4f) {
            return;
        }

        const float midR = (inner_radius + outer_radius) * 0.5f;
        const float thickness = outer_radius - inner_radius;
        if (std::abs(span) >= SHADOW_TWO_PI - 1e-3f) {
            AddCircle(center, midR, color, num_segments, thickness, flags);
            return;
        }

        int segments = num_segments;
        if (segments <= 0) {
            const int fullSegs = CalcCircleAutoSegmentCount(outer_radius);
            segments = std::max(2, static_cast<int>(std::ceil(static_cast<float>(fullSegs) * (std::abs(span) / SHADOW_TWO_PI))));
        }

        std::vector<Vec2> pts;
        pts.reserve(static_cast<size_t>(segments) + 1);
        for (int i = 0; i <= segments; ++i) {
            const float t = static_cast<float>(i) / static_cast<float>(segments);
            const float a = a_min + span * t;
            pts.push_back({ center.x + std::cos(a) * midR, center.y + std::sin(a) * midR });
        }
        AddPolyline(pts.data(), segments + 1, color, thickness, flags);

        if (flags & ShadowDrawFlags_RoundCaps) {
            const float capR = thickness * 0.5f;
            AddCircleFilled(pts.front(), capR, color);
            AddCircleFilled(pts.back(), capR, color);
        }
    }

    inline void ShadowDrawList::AddGrid(Vec2 pos, Vec2 size, float step, Color color, float thickness) {
        if (step <= 1.0f || size.x <= 0.0f || size.y <= 0.0f || thickness <= 0.0f) {
            return;
        }
        for (float x = pos.x + step; x < pos.x + size.x; x += step) {
            AddLine({ x, pos.y }, { x, pos.y + size.y }, color, thickness);
        }
        for (float y = pos.y + step; y < pos.y + size.y; y += step) {
            AddLine({ pos.x, y }, { pos.x + size.x, y }, color, thickness);
        }
    }

    inline void PushPolygonFilledCmd(
        ShadowDrawList* drawList,
        ShadowDrawCmdType cmdType,
        const Vec2* points,
        int num_points,
        Color color,
        ShadowDrawFlags flags)
    {
        if (!drawList || !points || num_points < 3) {
            return;
        }

        ShadowDrawCmd cmd{};
        cmd.type = cmdType;
        cmd.color = color;
        cmd.thickness = 1.0f;
        cmd.fontScale = 1.0f;
        cmd.clippingEnabled = g_Ctx.ClippingEnabled;
        cmd.clipMin = g_Ctx.ClipMin;
        cmd.clipMax = g_Ctx.ClipMax;
        cmd.texture = !g_Ctx.TextureStack.empty() ? g_Ctx.TextureStack.back() : ShadowTexture{};
        cmd.flags = flags;
        cmd.gamma = GetCurrentGamma();
        cmd.closed = true;

        cmd.points.reserve(static_cast<size_t>(num_points));
        cmd.points.push_back(points[0]);
        for (int i = 1; i < num_points; ++i) {
            const float dx = points[i].x - cmd.points.back().x;
            const float dy = points[i].y - cmd.points.back().y;
            if (dx * dx + dy * dy >= POLYLINE_MIN_STEP_SQ) {
                cmd.points.push_back(points[i]);
            }
        }
        while (cmd.points.size() > 1) {
            const float dx = cmd.points.back().x - cmd.points.front().x;
            const float dy = cmd.points.back().y - cmd.points.front().y;
            if (dx * dx + dy * dy < POLYLINE_MIN_STEP_SQ) {
                cmd.points.pop_back();
            }
            else {
                break;
            }
        }

        if (cmd.points.size() < 3) {
            return;
        }

        double area2 = 0.0;
        const size_t n = cmd.points.size();
        for (size_t i = 0; i < n; ++i) {
            const size_t j = (i + 1 == n) ? 0 : (i + 1);
            area2 += static_cast<double>(cmd.points[i].x) * static_cast<double>(cmd.points[j].y)
                - static_cast<double>(cmd.points[j].x) * static_cast<double>(cmd.points[i].y);
        }
        if (std::abs(area2) <= 1e-4) {
            return;
        }
        if (area2 < 0.0) {
            std::reverse(cmd.points.begin(), cmd.points.end());
        }

        if (cmd.clippingEnabled) {
            float minX = cmd.points[0].x;
            float maxX = cmd.points[0].x;
            float minY = cmd.points[0].y;
            float maxY = cmd.points[0].y;
            for (size_t i = 1; i < n; ++i) {
                minX = std::min(minX, cmd.points[i].x);
                maxX = std::max(maxX, cmd.points[i].x);
                minY = std::min(minY, cmd.points[i].y);
                maxY = std::max(maxY, cmd.points[i].y);
            }
            constexpr float margin = 2.0f;
            if (maxX + margin < cmd.clipMin.x || minX - margin > cmd.clipMax.x ||
                maxY + margin < cmd.clipMin.y || minY - margin > cmd.clipMax.y) {
                return;
            }
        }

        drawList->GetCmdBuffer().push_back(std::move(cmd));
    }

    inline void ShadowDrawList::AddConvexPolyFilled(const Vec2* points, int num_points, Color color, ShadowDrawFlags flags) {
        PushPolygonFilledCmd(this, ShadowDrawCmdType::ConvexPolyFilled, points, num_points, color, flags);
    }

    inline void ShadowDrawList::AddConcavePolyFilled(const Vec2* points, int num_points, Color color) {
        PushPolygonFilledCmd(this, ShadowDrawCmdType::ConcavePolyFilled, points, num_points, color, ShadowDrawFlags_None);
    }

    inline void ShadowDrawList::AddPieFilled(Vec2 center, float radius, float a_min, float a_max, Color color, int num_segments) {
        if (radius <= 0.0f) {
            return;
        }
        const float span = a_max - a_min;
        const float absSpan = std::abs(span);
        if (absSpan < 1e-4f) {
            return;
        }
        if (absSpan >= SHADOW_TWO_PI - 1e-3f) {
            AddCircleFilled(center, radius, color);
            return;
        }

        int segments = num_segments;
        if (segments <= 0) {
            const int fullSegs = CalcCircleAutoSegmentCount(radius);
            segments = std::max(2, static_cast<int>(std::ceil(static_cast<float>(fullSegs) * (absSpan / SHADOW_TWO_PI))));
        }

        std::vector<Vec2> pts;
        pts.reserve(static_cast<size_t>(segments) + 2);
        pts.push_back(center);
        for (int i = 0; i <= segments; ++i) {
            const float t = static_cast<float>(i) / static_cast<float>(segments);
            const float a = a_min + span * t;
            pts.push_back({ center.x + std::cos(a) * radius, center.y + std::sin(a) * radius });
        }

        if (absSpan <= SHADOW_PI + 1e-4f) {
            AddConvexPolyFilled(pts.data(), static_cast<int>(pts.size()), color);
        }
        else {
            AddConcavePolyFilled(pts.data(), static_cast<int>(pts.size()), color);
        }
    }

    inline void ShadowDrawList::AddText(Vec2 pos, Color color, std::string_view text) {
        if (text.empty()) return;

        ShadowFont font = g_Ctx.DefaultFont;
        float scaleVal = 1.0f;
        bool noSDF = false;
        if (!g_Ctx.FontStack.empty()) {
            font = g_Ctx.FontStack.back().Font;
            scaleVal = g_Ctx.FontStack.back().Scale;
            noSDF = g_Ctx.FontStack.back().NoSDF;
        }
        if (!font) return;

        bool outline = false;
        Color outlineColor = GetColor(GuiCol_TextOutline);
        if (!g_Ctx.TextOutlineStack.empty()) {
            outline = g_Ctx.TextOutlineStack.back().Outline;
            outlineColor = g_Ctx.TextOutlineStack.back().OutlineColor;
        }

        AddText(font, scaleVal, GetColor(GuiCol_TextShadow), outlineColor, pos, color, text, outline, noSDF);
    }

    inline void ShadowDrawList::AddText(ShadowFont font, float fontScale, Color shadowColor, Color outlineColor, Vec2 pos, Color color, std::string_view text, bool outline, bool noSDF) {
        if (!font || text.empty()) return;

        if (!g_Ctx.TextPixelSnapStack.empty() && g_Ctx.TextPixelSnapStack.back()) {
            pos.x = std::round(pos.x);
            pos.y = std::round(pos.y);
        }

        Vec2 clippedPos = pos;
        std::string drawText;
        Vec2 textSize{ 0.f, 0.f };

        if (g_Ctx.BackendSupportsTextPixelClipping) {
            if (g_Ctx.ClippingEnabled) {
                if (g_Ctx.ClipMin.x >= g_Ctx.ClipMax.x || g_Ctx.ClipMin.y >= g_Ctx.ClipMax.y) {
                    return;
                }

                float padMinX = (outline && outlineColor.a > 0.0f) ? 1.0f : 0.0f;
                float padMaxX = padMinX;
                float padMinY = padMinX;
                float padMaxY = padMinX;
                if (shadowColor.a > 0.0f) {
                    if (g_Ctx.Style.TextShadowOffsetX < 0.0f) padMinX = std::max(padMinX, -g_Ctx.Style.TextShadowOffsetX);
                    else padMaxX = std::max(padMaxX, g_Ctx.Style.TextShadowOffsetX);
                    if (g_Ctx.Style.TextShadowOffsetY < 0.0f) padMinY = std::max(padMinY, -g_Ctx.Style.TextShadowOffsetY);
                    else padMaxY = std::max(padMaxY, g_Ctx.Style.TextShadowOffsetY);
                }

                if (pos.x - padMinX > g_Ctx.ClipMax.x || pos.y - padMinY >= g_Ctx.ClipMax.y) {
                    return;
                }

                if (g_Ctx.TextSizeFn) {
                    textSize = g_Ctx.TextSizeFn(font, fontScale, noSDF, text);
                }

                if ((textSize.x > 0.f || textSize.y > 0.f) &&
                    (pos.x + textSize.x + padMaxX < g_Ctx.ClipMin.x || pos.y + textSize.y + padMaxY < g_Ctx.ClipMin.y)) {
                    return;
                }
            }
            else if (g_Ctx.TextSizeFn) {
                textSize = g_Ctx.TextSizeFn(font, fontScale, noSDF, text);
            }
            drawText.assign(text);
        }
        else {
            bool shouldDraw = true;
            drawText = ClipTextStringEx(text, pos, clippedPos, shouldDraw, font, fontScale, noSDF, &textSize);
            if (!shouldDraw || drawText.empty()) return;
        }

        GetCmdBuffer().push_back({ ShadowDrawCmdType::Text, clippedPos, textSize, color, 1.0f, std::move(drawText), font, fontScale, g_Ctx.ClippingEnabled, g_Ctx.ClipMin, g_Ctx.ClipMax,{ 0,0 },{ 0,0 },{ 0,0 }, shadowColor, outlineColor, outline, noSDF, ShadowTexture{}, 0.f, ShadowDrawFlags_RoundCornersAll, GetCurrentGamma() });
    }

    inline void ShadowDrawList::ChannelsSplit(int count) {
        if (count <= 1) {
            _ChannelsCount = 1;
            _ChannelsCurrent = 0;
            return;
        }

        _ChannelsCount = count;
        _ChannelsCurrent = 0;
        if (_Channels.size() < static_cast<size_t>(count)) {
            _Channels.resize(count);
        }
        for (int i = 0; i < count; ++i) {
            _Channels[i].clear();
        }
    }

    inline void ShadowDrawList::SetChannel(int channel_idx) {
        if (channel_idx >= 0 && channel_idx < _ChannelsCount) {
            _ChannelsCurrent = channel_idx;
        }
    }

    inline void ShadowDrawList::ChannelsMerge() {
        if (_ChannelsCount <= 1) {
            return;
        }

        for (int i = 0; i < _ChannelsCount; ++i) {
            auto& ch = _Channels[i];
            if (!ch.empty()) {
                CmdBuffer.insert(
                    CmdBuffer.end(),
                    std::make_move_iterator(ch.begin()),
                    std::make_move_iterator(ch.end())
                );
                ch.clear();
            }
        }

        _ChannelsCurrent = 0;
        _ChannelsCount = 1;
    }

    inline Vec2 EvalBezierCubic(Vec2 p0, Vec2 p1, Vec2 p2, Vec2 p3, float t) noexcept {
        const float u = 1.0f - t;
        const float u2 = u * u;
        const float t2 = t * t;
        return {
            u2 * u * p0.x + 3.0f * u2 * t * p1.x + 3.0f * u * t2 * p2.x + t2 * t * p3.x,
            u2 * u * p0.y + 3.0f * u2 * t * p1.y + 3.0f * u * t2 * p2.y + t2 * t * p3.y
        };
    }

    inline void TessellateBezierCubicRecursive(
        Vec2 p0, Vec2 p1, Vec2 p2, Vec2 p3,
        float t0, float t1,
        std::vector<Vec2>& outPoints,
        std::vector<float>* outParams,
        float tolScaledSq,
        int depth,
        int minDepth)
    {
        const Vec2 c1 = { p0.x + (p3.x - p0.x) * (1.0f / 3.0f), p0.y + (p3.y - p0.y) * (1.0f / 3.0f) };
        const Vec2 c2 = { p0.x + (p3.x - p0.x) * (2.0f / 3.0f), p0.y + (p3.y - p0.y) * (2.0f / 3.0f) };
        const Vec2 e1 = { p1.x - c1.x, p1.y - c1.y };
        const Vec2 e2 = { p2.x - c2.x, p2.y - c2.y };
        const float errSq = std::max(e1.x * e1.x + e1.y * e1.y, e2.x * e2.x + e2.y * e2.y);

        if ((depth >= minDepth && errSq <= tolScaledSq) || depth >= BEZIER_TESSELLATION_MAX_DEPTH) {
            outPoints.push_back(p3);
            if (outParams) {
                outParams->push_back(t1);
            }
            return;
        }

        const Vec2 p01 = { (p0.x + p1.x) * 0.5f, (p0.y + p1.y) * 0.5f };
        const Vec2 p12 = { (p1.x + p2.x) * 0.5f, (p1.y + p2.y) * 0.5f };
        const Vec2 p23 = { (p2.x + p3.x) * 0.5f, (p2.y + p3.y) * 0.5f };
        const Vec2 p012 = { (p01.x + p12.x) * 0.5f, (p01.y + p12.y) * 0.5f };
        const Vec2 p123 = { (p12.x + p23.x) * 0.5f, (p12.y + p23.y) * 0.5f };
        const Vec2 p0123 = { (p012.x + p123.x) * 0.5f, (p012.y + p123.y) * 0.5f };
        const float tm = (t0 + t1) * 0.5f;

        TessellateBezierCubicRecursive(p0, p01, p012, p0123, t0, tm, outPoints, outParams, tolScaledSq, depth + 1, minDepth);
        TessellateBezierCubicRecursive(p0123, p123, p23, p3, tm, t1, outPoints, outParams, tolScaledSq, depth + 1, minDepth);
    }

    inline void TessellateBezierCubic(
        Vec2 p0, Vec2 p1, Vec2 p2, Vec2 p3,
        std::vector<Vec2>& outPoints,
        std::vector<float>* outParams = nullptr,
        float tessTol = BEZIER_TESSELLATION_TOLERANCE,
        int minDepth = 0)
    {
        outPoints.clear();
        if (outParams) {
            outParams->clear();
        }
        outPoints.push_back(p0);
        if (outParams) {
            outParams->push_back(0.0f);
        }
        const float tolScaled = std::max(0.05f, tessTol) * (4.0f / 3.0f);
        TessellateBezierCubicRecursive(p0, p1, p2, p3, 0.0f, 1.0f, outPoints, outParams, tolScaled * tolScaled, 0, minDepth);
    }

    inline Vec2 EvalBezierQuadratic(Vec2 p1, Vec2 p2, Vec2 p3, float t) noexcept {
        const float u = 1.0f - t;
        return {
            u * u * p1.x + 2.0f * u * t * p2.x + t * t * p3.x,
            u * u * p1.y + 2.0f * u * t * p2.y + t * t * p3.y
        };
    }

    inline void TessellateBezierQuadraticRecursive(
        Vec2 p1, Vec2 p2, Vec2 p3,
        float t0, float t1,
        std::vector<Vec2>& outPoints,
        std::vector<float>* outParams,
        float tolScaledSq,
        int depth,
        int minDepth)
    {
        const Vec2 err = {
            p2.x - (p1.x + p3.x) * 0.5f,
            p2.y - (p1.y + p3.y) * 0.5f
        };
        const float errSq = err.x * err.x + err.y * err.y;

        if ((depth >= minDepth && errSq <= tolScaledSq) || depth >= BEZIER_TESSELLATION_MAX_DEPTH) {
            outPoints.push_back(p3);
            if (outParams) {
                outParams->push_back(t1);
            }
            return;
        }

        const Vec2 p12 = { (p1.x + p2.x) * 0.5f, (p1.y + p2.y) * 0.5f };
        const Vec2 p23 = { (p2.x + p3.x) * 0.5f, (p2.y + p3.y) * 0.5f };
        const Vec2 p123 = { (p12.x + p23.x) * 0.5f, (p12.y + p23.y) * 0.5f };
        const float tm = (t0 + t1) * 0.5f;

        TessellateBezierQuadraticRecursive(p1, p12, p123, t0, tm, outPoints, outParams, tolScaledSq, depth + 1, minDepth);
        TessellateBezierQuadraticRecursive(p123, p23, p3, tm, t1, outPoints, outParams, tolScaledSq, depth + 1, minDepth);
    }

    inline void TessellateBezierQuadratic(
        Vec2 p1, Vec2 p2, Vec2 p3,
        std::vector<Vec2>& outPoints,
        std::vector<float>* outParams = nullptr,
        float tessTol = BEZIER_TESSELLATION_TOLERANCE,
        int minDepth = 0)
    {
        outPoints.clear();
        if (outParams) {
            outParams->clear();
        }
        outPoints.push_back(p1);
        if (outParams) {
            outParams->push_back(0.0f);
        }
        const float tolScaled = std::max(0.05f, tessTol) * 2.0f;
        TessellateBezierQuadraticRecursive(p1, p2, p3, 0.0f, 1.0f, outPoints, outParams, tolScaled * tolScaled, 0, minDepth);
    }

    inline void PushPolylineCmd(
        ShadowDrawList* drawList,
        const Vec2* points,
        const Color* colors,
        int points_count,
        Color uniformColor,
        float thickness,
        ShadowDrawFlags flags)
    {
        if (!drawList || !points || points_count < 2 || thickness <= 0.0f) {
            return;
        }

        ShadowDrawCmd cmd{};
        cmd.type = ShadowDrawCmdType::Polyline;
        cmd.color = uniformColor;
        cmd.thickness = thickness;
        cmd.fontScale = 1.0f;
        cmd.clippingEnabled = g_Ctx.ClippingEnabled;
        cmd.clipMin = g_Ctx.ClipMin;
        cmd.clipMax = g_Ctx.ClipMax;
        cmd.texture = !g_Ctx.TextureStack.empty() ? g_Ctx.TextureStack.back() : ShadowTexture{};
        cmd.flags = flags;
        cmd.gamma = GetCurrentGamma();
        cmd.closed = (flags & ShadowDrawFlags_Closed) != 0;

        cmd.points.reserve(static_cast<size_t>(points_count));
        if (colors) {
            cmd.colors.reserve(static_cast<size_t>(points_count));
        }

        cmd.points.push_back(points[0]);
        if (colors) {
            cmd.colors.push_back(colors[0]);
        }

        for (int i = 1; i < points_count - 1; ++i) {
            const float dx = points[i].x - cmd.points.back().x;
            const float dy = points[i].y - cmd.points.back().y;
            if (dx * dx + dy * dy >= POLYLINE_MIN_STEP_SQ) {
                cmd.points.push_back(points[i]);
                if (colors) {
                    cmd.colors.push_back(colors[i]);
                }
            }
        }

        {
            const Vec2& lastPt = points[points_count - 1];
            const float dx = lastPt.x - cmd.points.back().x;
            const float dy = lastPt.y - cmd.points.back().y;
            if (dx * dx + dy * dy > POLYLINE_MIN_SEGMENT_LEN_SQ) {
                cmd.points.push_back(lastPt);
                if (colors) {
                    cmd.colors.push_back(colors[points_count - 1]);
                }
            }
            else if (cmd.points.size() >= 2) {
                cmd.points.back() = lastPt;
                if (colors) {
                    cmd.colors.back() = colors[points_count - 1];
                }
            }
        }

        if (cmd.closed && cmd.points.size() > 2) {
            const float dx = cmd.points.back().x - cmd.points.front().x;
            const float dy = cmd.points.back().y - cmd.points.front().y;
            if (dx * dx + dy * dy < POLYLINE_MIN_STEP_SQ) {
                cmd.points.pop_back();
                if (colors) {
                    cmd.colors.pop_back();
                }
            }
        }

        if (cmd.points.size() < 2) {
            return;
        }
        if (cmd.points.size() == 2) {
            cmd.closed = false;
        }

        if (cmd.clippingEnabled) {
            float minX = cmd.points[0].x;
            float maxX = cmd.points[0].x;
            float minY = cmd.points[0].y;
            float maxY = cmd.points[0].y;
            for (size_t i = 1; i < cmd.points.size(); ++i) {
                minX = std::min(minX, cmd.points[i].x);
                maxX = std::max(maxX, cmd.points[i].x);
                minY = std::min(minY, cmd.points[i].y);
                maxY = std::max(maxY, cmd.points[i].y);
            }
            const float margin = thickness + 2.0f;
            if (maxX + margin < cmd.clipMin.x || minX - margin > cmd.clipMax.x ||
                maxY + margin < cmd.clipMin.y || minY - margin > cmd.clipMax.y) {
                return;
            }
        }

        drawList->GetCmdBuffer().push_back(std::move(cmd));
    }

    inline void ShadowDrawList::AddPolyline(const Vec2* points, int num_points, Color color, float thickness, ShadowDrawFlags flags) {
        PushPolylineCmd(this, points, nullptr, num_points, color, thickness, flags);
    }

    inline void ShadowDrawList::AddPolyline(const Vec2* points, const Color* colors, int num_points, float thickness, ShadowDrawFlags flags) {
        PushPolylineCmd(this, points, colors, num_points, Color{ 1.f, 1.f, 1.f, 1.f }, thickness, flags);
    }

    inline void ShadowDrawList::AddBezierCubic(Vec2 p1, Vec2 p2, Vec2 p3, Vec2 p4, Color color, float thickness, int num_segments, ShadowDrawFlags flags) {
        if (thickness <= 0.0f) {
            return;
        }
        std::vector<Vec2> pts;
        if (num_segments <= 0) {
            TessellateBezierCubic(p1, p2, p3, p4, pts);
        }
        else {
            pts.reserve(static_cast<size_t>(num_segments) + 1);
            pts.push_back(p1);
            for (int i = 1; i <= num_segments; ++i) {
                const float t = static_cast<float>(i) / static_cast<float>(num_segments);
                pts.push_back(EvalBezierCubic(p1, p2, p3, p4, t));
            }
        }
        AddPolyline(pts.data(), static_cast<int>(pts.size()), color, thickness, flags);
    }

    inline void ShadowDrawList::AddBezierQuadratic(Vec2 p1, Vec2 p2, Vec2 p3, Color color, float thickness, int num_segments, ShadowDrawFlags flags) {
        if (thickness <= 0.0f) {
            return;
        }
        std::vector<Vec2> pts;
        if (num_segments <= 0) {
            TessellateBezierQuadratic(p1, p2, p3, pts);
        }
        else {
            pts.reserve(static_cast<size_t>(num_segments) + 1);
            pts.push_back(p1);
            for (int i = 1; i <= num_segments; ++i) {
                const float t = static_cast<float>(i) / static_cast<float>(num_segments);
                pts.push_back(EvalBezierQuadratic(p1, p2, p3, t));
            }
        }
        AddPolyline(pts.data(), static_cast<int>(pts.size()), color, thickness, flags);
    }

    inline void ShadowDrawList::AddCircle(Vec2 center, float radius, Color color, int num_segments, float thickness, ShadowDrawFlags flags) {
        if (radius <= 0.0f || thickness <= 0.0f) {
            return;
        }
        const int segments = (num_segments <= 0)
            ? CalcCircleAutoSegmentCount(radius)
            : std::max(num_segments, 3);

        std::vector<Vec2> pts;
        pts.reserve(static_cast<size_t>(segments));
        const float angleStep = SHADOW_TWO_PI / static_cast<float>(segments);
        for (int i = 0; i < segments; ++i) {
            const float a = static_cast<float>(i) * angleStep;
            pts.push_back({ center.x + std::cos(a) * radius, center.y + std::sin(a) * radius });
        }
        AddPolyline(pts.data(), segments, color, thickness, flags | ShadowDrawFlags_Closed);
    }

    // 剪贴板操作
    inline void SetClipboardText(const std::string& text) {
        if (g_Ctx.SetClipboardTextCallback) {
            g_Ctx.SetClipboardTextCallback(text);
        }
    }

    inline std::string GetClipboardText() {
        if (g_Ctx.GetClipboardTextCallback) {
            return g_Ctx.GetClipboardTextCallback();
        }
        return "";
    }

    inline float GetControlOffsetX() {
        return std::max(g_Ctx.Style.ControlOffsetMin, g_Ctx.WindowSize.x * g_Ctx.Style.ControlOffsetRatio);
    }

    inline void SetLastItemInfo(Vec2 min, Vec2 max, size_t id, bool disabled = false) {
        g_Ctx.LastItemMin = min;
        g_Ctx.LastItemMax = max;
        g_Ctx.LastItemId = id;
        g_Ctx.LastItemDisabled = disabled;

        Vec2 size = { max.x - min.x, max.y - min.y };
        bool hovered = !disabled && IsRectVisible(min, size) && IsMouseHovering(min, size);

        g_Ctx.LastItemClicked[ShadowMouseButton_Left] = hovered && g_Ctx.MouseClickedThisFrame;
        g_Ctx.LastItemClicked[ShadowMouseButton_Right] = hovered && g_Ctx.RightMouseClickedThisFrame;
        g_Ctx.LastItemClicked[ShadowMouseButton_Middle] = hovered && g_Ctx.MiddleMouseClickedThisFrame;

        if (g_Ctx.InTooltip) {
            g_Ctx.CurrentTooltipSize.x = std::max(g_Ctx.CurrentTooltipSize.x, max.x - g_Ctx.WindowPos.x + GetEffectiveWindowPaddingX());
            g_Ctx.CurrentTooltipSize.y = std::max(g_Ctx.CurrentTooltipSize.y, max.y - g_Ctx.WindowPos.y + GetEffectiveWindowPaddingY());
        }
    }

    inline void ItemSize(Vec2 min, Vec2 max, bool updatePopupMaxX = true) {
        g_Ctx.LastItemMaxX = max.x;
        if (updatePopupMaxX && g_Ctx.InPopup && !g_Ctx.InTooltip && !g_Ctx.PopupStack.empty()) {
            g_Ctx.PopupStack.back().PopupMaxX = std::max(g_Ctx.PopupStack.back().PopupMaxX, max.x);
        }
        if (!g_Ctx.SameLineActive) {
            g_Ctx.LineStartY = min.y;
            g_Ctx.LineMaxY = max.y;
        }
        else {
            g_Ctx.LineMaxY = std::max(g_Ctx.LineMaxY, max.y);
            g_Ctx.SameLineActive = false;
        }
        SetCursorPosY(GetCursorPosY() + (g_Ctx.LineMaxY - min.y) + g_Ctx.Style.ItemSpacing.y);
        SetCursorPosX(g_Ctx.IndentX);
    }

    inline void ItemSize(Vec2 size, bool updatePopupMaxX = true) {
        ItemSize(g_Ctx.Cursor, { g_Ctx.Cursor.x + size.x, g_Ctx.Cursor.y + size.y }, updatePopupMaxX);
    }

    inline bool ItemAdd(Vec2 min, Vec2 max, size_t id, bool disabled = false) {
        SetLastItemInfo(min, max, id, disabled);
        return IsRectVisible(min, { max.x - min.x, max.y - min.y });
    }

    inline bool ItemAdd(Vec2 size, size_t id, bool disabled = false) {
        return ItemAdd(g_Ctx.Cursor, { g_Ctx.Cursor.x + size.x, g_Ctx.Cursor.y + size.y }, id, disabled);
    }

    inline bool IsItemActive() {
        if (g_Ctx.LastItemId == 0) return false;
        return g_Ctx.ActiveId == g_Ctx.LastItemId;
    }

    inline bool IsItemActivated() {
        if (g_Ctx.LastItemId == 0) return false;
        return g_Ctx.ActiveId == g_Ctx.LastItemId && g_Ctx.ActiveIdPreviousFrame != g_Ctx.LastItemId;
    }

    inline bool IsItemDeactivated() {
        if (g_Ctx.LastItemId == 0) return false;
        return g_Ctx.ActiveIdPreviousFrame == g_Ctx.LastItemId && g_Ctx.ActiveId != g_Ctx.LastItemId;
    }

    inline bool IsItemClicked(ShadowMouseButton button = 0) {
        if (button < 0 || button >= ShadowMouseButton_COUNT) return false;
        return g_Ctx.LastItemClicked[button];
    }

    inline bool IsItemVisible() {
        if (!g_Ctx.InActiveTab) return false;
        Vec2 size = { g_Ctx.LastItemMax.x - g_Ctx.LastItemMin.x, g_Ctx.LastItemMax.y - g_Ctx.LastItemMin.y };
        if (size.x <= 0.0f && size.y <= 0.0f) return false;
        return IsRectVisible(g_Ctx.LastItemMin, size);
    }

    inline Vec2 GetItemRectMin() {
        return g_Ctx.LastItemMin;
    }

    inline Vec2 GetItemRectMax() {
        return g_Ctx.LastItemMax;
    }

    inline Vec2 GetItemRectSize() {
        return { g_Ctx.LastItemMax.x - g_Ctx.LastItemMin.x, g_Ctx.LastItemMax.y - g_Ctx.LastItemMin.y };
    }

    inline size_t GetItemID() {
        return g_Ctx.LastItemId;
    }

    inline void BeginDisabled(bool disabled = true) {
        bool current = IsDisabled();
        // 如果外层已经被禁用，内层强制继承禁用状态
        g_Ctx.DisabledStack.push_back(current || disabled);
    }

    inline void EndDisabled() {
        if (!g_Ctx.DisabledStack.empty()) {
            g_Ctx.DisabledStack.pop_back();
        }
    }

    inline bool BeginPopup(std::string_view name, ShadowWindowFlags flags = ShadowWindowFlags_None) {
        std::string_view display; size_t id;
        ParseLabel(name, display, id);

        if (!IsPopupOpen(id)) {
            PopupBackupState& dummy = g_Ctx.PopupStack.PushSlot();
            dummy.Id = 0;
            dummy.Closed = false;
            dummy.ClipStack.clear();
            dummy.RightAlignCmds.clear();
            return false;
        }

        PopupBackupState& backup = g_Ctx.PopupStack.PushSlot();
        backup.Id = id;
        backup.WindowPos = g_Ctx.WindowPos;
        backup.WindowSize = g_Ctx.WindowSize;
        backup.Cursor = g_Ctx.Cursor;
        backup.ContentStartY = g_Ctx.ContentStartY;
        backup.ScrollY = g_Ctx.ScrollY;
        backup.LastItemMaxX = g_Ctx.LastItemMaxX;
        backup.IsScrollApplied = g_Ctx.IsScrollApplied;
        backup.CurrentWindowFlags = g_Ctx.CurrentWindowFlags;
        backup.CurrentScrollbarWidth = g_Ctx.CurrentScrollbarWidth;
        backup.IndentX = g_Ctx.IndentX;
        backup.ClippingEnabled = g_Ctx.ClippingEnabled;
        backup.ClipMin = g_Ctx.ClipMin;
        backup.ClipMax = g_Ctx.ClipMax;
        backup.ClipStack = g_Ctx.ClipStack;
        backup.CurrentWindowId = g_Ctx.CurrentWindow ? g_Ctx.CurrentWindow->Id : 0;
        backup.IsDragging = g_Ctx.IsDragging;
        backup.DragOffset = g_Ctx.DragOffset;
        backup.IsResizing = g_Ctx.IsResizing;
        backup.IsDraggingScrollbar = g_Ctx.IsDraggingScrollbar;
        backup.Closed = false;
        backup.BgBorderCmdIdx = 0;
        backup.BgFilledCmdIdx = 0;
        backup.PopupOldClipMax = { 0.f, 0.f };
        backup.PopupMaxX = 0.f;
        backup.RightAlignCmds.clear();
        backup.LineStartY = g_Ctx.LineStartY;
        backup.LineMaxY = g_Ctx.LineMaxY;
        backup.SameLineActive = g_Ctx.SameLineActive;
        backup.CurrentWindowRounding = g_Ctx.CurrentWindowRounding;

        g_Ctx.InPopup = true;
        g_Ctx.IsResizing = false;
        g_Ctx.IsDraggingScrollbar = false;

        auto& win = g_Ctx.Windows[id];
        g_Ctx.CurrentWindow = &win;

        if (win.Id == 0) {
            win.Id = id;
            win.Name = std::string(display);
            win.Pos = g_Ctx.WindowPos;
            win.Size = { g_Ctx.Style.PopupInitialSize, g_Ctx.Style.PopupInitialSize };
        }

        win.LastAccessedFrame = g_Ctx.FrameCount;

        if (g_Ctx.HasNextWindowPos) {
            if (g_Ctx.NextWindowPosCond == ShadowCond_Always || !win.PosSetOnce) {
                win.Pos = g_Ctx.NextWindowPos;
                win.PosSetOnce = true;
            }
            g_Ctx.HasNextWindowPos = false;
        }
        g_Ctx.WindowPos = win.Pos;

        if (g_Ctx.HasNextWindowSize) {
            if (g_Ctx.NextWindowSizeCond == ShadowCond_Always || !win.SizeSetOnce) {
                win.Size = g_Ctx.NextWindowSize;
                if (win.Size.x <= 0.f) {
                    win.Size.x = g_Ctx.Style.PopupInitialSize; // 初始安全宽度，防止裁剪区域过小导致后续控件无法显示
                }
                if (win.Size.y <= 0.f) {
                    win.Size.y = g_Ctx.ItemHeight;
                }
                win.SizeSetOnce = true;
            }
            g_Ctx.HasNextWindowSize = false;
        }
        g_Ctx.WindowSize = win.Size;

        const float effectivePopupRounding = CalcEffectiveRounding(g_Ctx.Style.PopupRounding, g_Ctx.WindowSize);
        g_Ctx.CurrentWindowRounding = effectivePopupRounding;
        const float safePad = CalcRoundedCornerSafePadding(effectivePopupRounding);
        const float padX = std::max(g_Ctx.Style.WindowPadding.x, safePad);
        const float padY = std::max(g_Ctx.Style.WindowPadding.y, safePad);
        backup.PopupPadX = padX;
        backup.PopupPadY = padY;
        backup.PopupSafePad = safePad;

        g_Ctx.IsDragging = win.IsDragging;
        g_Ctx.DragOffset = win.DragOffset;
        g_Ctx.CurrentWindowFlags = flags | ShadowWindowFlags_NoTitleBar | ShadowWindowFlags_NoResize | ShadowWindowFlags_NoScrollbar;
        g_Ctx.CurrentScrollbarWidth = 0.f;

        bool noMove = (g_Ctx.CurrentWindowFlags & ShadowWindowFlags_NoMove) != 0;
        bool hoveringWholeWindow = IsMouseHovering(g_Ctx.WindowPos, g_Ctx.WindowSize);

        bool isOtherDragging = IsAnyOtherWindowDragging(id);

        bool isTopmostPopup = !g_Ctx.ActivePopups.empty() && g_Ctx.ActivePopups.back() == id;

        if (!noMove && !g_Ctx.IsDragging && hoveringWholeWindow && g_Ctx.MouseClicked && !isOtherDragging && isTopmostPopup) {
            g_Ctx.IsDragging = true;
            g_Ctx.DragOffset.x = g_Ctx.MousePos.x - g_Ctx.WindowPos.x;
            g_Ctx.DragOffset.y = g_Ctx.MousePos.y - g_Ctx.WindowPos.y;
        }
        if (g_Ctx.IsDragging && isOtherDragging) g_Ctx.IsDragging = false;

        if (!noMove && g_Ctx.IsDragging) {
            g_Ctx.WindowPos.x = g_Ctx.MousePos.x - g_Ctx.DragOffset.x;
            g_Ctx.WindowPos.y = g_Ctx.MousePos.y - g_Ctx.DragOffset.y;
            win.Pos = g_Ctx.WindowPos;
            if (!g_Ctx.MouseDown) g_Ctx.IsDragging = false;
        }

        g_Ctx.LastItemMaxX = 0.f;
        g_Ctx.LastItemMin = { 0.f, 0.f };
        g_Ctx.LastItemMax = { 0.f, 0.f };
        g_Ctx.LastItemId = 0;
        g_Ctx.LastItemDisabled = false;

        g_Ctx.ClippingEnabled = false;
        g_Ctx.ClipStack.clear();

        ShadowDrawList* drawList = GetWindowDrawList();
        g_Ctx.PopupStack.back().BgBorderCmdIdx = drawList->GetCmdBuffer().size();
        drawList->AddRect(g_Ctx.WindowPos, g_Ctx.WindowSize, GetColor(GuiCol_PopupBorder), 1.0f, g_Ctx.Style.PopupRounding);
        g_Ctx.PopupStack.back().BgFilledCmdIdx = drawList->GetCmdBuffer().size();
        drawList->AddRectFilled({ g_Ctx.WindowPos.x + g_Ctx.Style.PopupBorderInset, g_Ctx.WindowPos.y + g_Ctx.Style.PopupBorderInset }, { g_Ctx.WindowSize.x - g_Ctx.Style.PopupFillInset, g_Ctx.WindowSize.y - g_Ctx.Style.PopupFillInset }, GetColor(GuiCol_PopupBg), g_Ctx.Style.PopupRounding);

        g_Ctx.IndentX = 0.f;
        g_Ctx.Cursor = { g_Ctx.WindowPos.x + padX, g_Ctx.WindowPos.y + padY };
        g_Ctx.PopupStack.back().PopupMaxX = g_Ctx.Cursor.x;
        g_Ctx.ContentStartY = g_Ctx.Cursor.y;
        g_Ctx.LineStartY = g_Ctx.Cursor.y;
        g_Ctx.LineMaxY = g_Ctx.Cursor.y;
        g_Ctx.SameLineActive = false;
        g_Ctx.ScrollY = 0.f;
        g_Ctx.IsScrollApplied = false;

        g_Ctx.PopupStack.back().PopupOldClipMax = { g_Ctx.WindowPos.x + g_Ctx.WindowSize.x - safePad, g_Ctx.WindowPos.y + g_Ctx.WindowSize.y - safePad };
        PushClipRect({ g_Ctx.WindowPos.x + safePad, g_Ctx.WindowPos.y + safePad }, g_Ctx.PopupStack.back().PopupOldClipMax);

        return true;
    }

    inline void EndPopup() {
        if (g_Ctx.PopupStack.empty()) return;

        PopupBackupState& backup = g_Ctx.PopupStack.back();

        // 跳过无效的 dummy 状态
        if (backup.Id == 0) {
            g_Ctx.PopupStack.PopSlot();
            return;
        }

        PopClipRect();

        // 如果弹窗已被提前关闭，不更新窗口尺寸（其他状态仍需要恢复）
        if (!backup.Closed) {
            auto& win = g_Ctx.Windows[backup.Id];
            win.Size.y = g_Ctx.Cursor.y - g_Ctx.WindowPos.y + backup.PopupPadY;
            // 完全跟随内容宽度，仅保留最小宽度限制
            win.Size.x = std::max(g_Ctx.Style.PopupMinWidth, backup.PopupMaxX - g_Ctx.WindowPos.x + backup.PopupPadX);

            // 追溯修复首帧弹窗闪烁问题 (更新已发射的背景命令与子裁剪区域)
            auto& cmds = win.DrawList.GetCmdBuffer();
            if (backup.BgBorderCmdIdx < cmds.size()) {
                cmds[backup.BgBorderCmdIdx].size = win.Size;
            }
            if (backup.BgFilledCmdIdx < cmds.size()) {
                cmds[backup.BgFilledCmdIdx].size = { win.Size.x - g_Ctx.Style.PopupFillInset, win.Size.y - g_Ctx.Style.PopupFillInset };
            }

            Vec2 trueClipMax = { g_Ctx.WindowPos.x + win.Size.x - backup.PopupSafePad, g_Ctx.WindowPos.y + win.Size.y - backup.PopupSafePad };
            for (size_t i = backup.BgBorderCmdIdx; i < cmds.size(); ++i) {
                if (cmds[i].clippingEnabled &&
                    std::abs(cmds[i].clipMax.x - backup.PopupOldClipMax.x) < 0.1f &&
                    std::abs(cmds[i].clipMax.y - backup.PopupOldClipMax.y) < 0.1f) {
                    cmds[i].clipMax = trueClipMax;
                }
            }

            for (const auto& raCmd : backup.RightAlignCmds) {
                if (raCmd.CmdIndex < cmds.size()) {
                    float itemDx = (g_Ctx.WindowPos.x + win.Size.x - raCmd.RightInset) - raCmd.CurrentRightX;
                    if (itemDx != 0.f) {
                        if (raCmd.CmdType == RightAlignCmdType::RectBackground) {
                            cmds[raCmd.CmdIndex].size.x += itemDx;
                        }
                        else if (raCmd.CmdType == RightAlignCmdType::TriangleArrow) {
                            cmds[raCmd.CmdIndex].p1.x += itemDx;
                            cmds[raCmd.CmdIndex].p2.x += itemDx;
                            cmds[raCmd.CmdIndex].p3.x += itemDx;
                        }
                        else if (raCmd.CmdType == RightAlignCmdType::TextShortcut) {
                            cmds[raCmd.CmdIndex].pos.x += itemDx;
                        }
                    }
                }
            }

            win.IsDragging = g_Ctx.IsDragging;
            win.DragOffset = g_Ctx.DragOffset;
        }

        // 恢复父级状态（无论如何都需要恢复）
        g_Ctx.WindowPos = backup.WindowPos;
        g_Ctx.WindowSize = backup.WindowSize;
        g_Ctx.Cursor = backup.Cursor;
        g_Ctx.ContentStartY = backup.ContentStartY;
        g_Ctx.ScrollY = backup.ScrollY;
        g_Ctx.LastItemMaxX = backup.LastItemMaxX;
        g_Ctx.IsScrollApplied = backup.IsScrollApplied;
        g_Ctx.CurrentWindowFlags = backup.CurrentWindowFlags;
        g_Ctx.CurrentScrollbarWidth = backup.CurrentScrollbarWidth;
        g_Ctx.IndentX = backup.IndentX;

        g_Ctx.ClippingEnabled = backup.ClippingEnabled;
        g_Ctx.ClipMin = backup.ClipMin;
        g_Ctx.ClipMax = backup.ClipMax;
        g_Ctx.ClipStack = backup.ClipStack;
        if (backup.CurrentWindowId != 0) {
            auto itWin = g_Ctx.Windows.find(backup.CurrentWindowId);
            g_Ctx.CurrentWindow = (itWin != g_Ctx.Windows.end()) ? &itWin->second : nullptr;
        }
        else {
            g_Ctx.CurrentWindow = nullptr;
        }
        g_Ctx.IsDragging = backup.IsDragging;
        g_Ctx.DragOffset = backup.DragOffset;
        g_Ctx.IsResizing = backup.IsResizing;
        g_Ctx.IsDraggingScrollbar = backup.IsDraggingScrollbar;

        g_Ctx.LineStartY = backup.LineStartY;
        g_Ctx.LineMaxY = backup.LineMaxY;
        g_Ctx.SameLineActive = backup.SameLineActive;
        g_Ctx.CurrentWindowRounding = backup.CurrentWindowRounding;

        g_Ctx.PopupStack.PopSlot();
        if (g_Ctx.PopupStack.empty()) {
            g_Ctx.InPopup = false;
        }
    }

    inline bool TreeNode(std::string_view name, ShadowTreeNodeFlags flags = ShadowTreeNodeFlags_None, Vec2 size_arg = { 0.f, 0.f }) {
        // 无条件压栈：与其他 Begin 函数一致，用户必须在 if 作用域外调用 TreePop()
        g_Ctx.TreeNodeStack++;

        std::string_view display; size_t id; ParseLabel(name, display, id);
        g_Ctx.WidgetCount++;

        bool noIndent = (flags & ShadowTreeNodeFlags_NoIndent) != 0;
        g_Ctx.TreeNodeNoIndentStack.push_back(noIndent);

        if (!g_Ctx.InActiveTab) {
            if (!noIndent) {
                g_Ctx.IndentX += g_Ctx.Style.TreeNodeIndent;
            }
            SetCursorPosX(g_Ctx.IndentX);
            return false;
        }

        if (g_Ctx.TreeNodeOpenStates.find(id) == g_Ctx.TreeNodeOpenStates.end()) {
            g_Ctx.TreeNodeOpenStates[id] = (flags & ShadowTreeNodeFlags_DefaultOpen) != 0;
        }

        bool isOpen = g_Ctx.TreeNodeOpenStates[id];
        bool isFramed = (flags & ShadowTreeNodeFlags_Framed) != 0;
        bool isFitText = (flags & ShadowTreeNodeFlags_FitText) != 0;

        float itemHeight = size_arg.y > 0.f ? size_arg.y : g_Ctx.ItemHeight;
        bool disabled = IsDisabled();
        Vec2 pos = g_Ctx.Cursor;

        if (IsItemVerticallyClipped(itemHeight)) {
            float clippedMaxX = (size_arg.x > 0.f)
                ? (pos.x + size_arg.x)
                : (((flags & ShadowTreeNodeFlags_Framed) && !(flags & ShadowTreeNodeFlags_FitText)) ? std::max(pos.x, g_Ctx.WindowPos.x + g_Ctx.WindowSize.x - GetRightMargin()) : pos.x);
            Vec2 min = pos;
            Vec2 max = { clippedMaxX, pos.y + itemHeight };
            ItemSize(min, max);
            if (!noIndent) {
                g_Ctx.IndentX += g_Ctx.Style.TreeNodeIndent;
                SetCursorPosX(g_Ctx.IndentX);
            }
            ItemAdd(min, max, id, disabled);
            return isOpen;
        }

        float arrowSize = itemHeight * g_Ctx.Style.TreeNodeArrowSizeRatio;
        float textWidth = (isFramed && !isFitText && size_arg.x <= 0.f) ? 0.f : MeasureTextSize(display).x;
        Vec2 interactSize = { arrowSize + g_Ctx.Style.LabelSpacing + textWidth, itemHeight };

        if (isFramed) {
            if (isFitText) {
                interactSize.x = g_Ctx.Style.FramePadding.x + arrowSize + g_Ctx.Style.TreeNodeTextSpacing + textWidth + g_Ctx.Style.FramePadding.x;
            }
            else {
                float rightMargin = GetRightMargin();
                interactSize.x = std::max(interactSize.x, g_Ctx.WindowPos.x + g_Ctx.WindowSize.x - rightMargin - g_Ctx.Cursor.x);
            }
        }

        if (size_arg.x > 0.f) interactSize.x = size_arg.x;

        Vec2 min = pos;
        Vec2 max = { pos.x + interactSize.x, pos.y + itemHeight };

        ItemSize(min, max);
        if (!noIndent) {
            g_Ctx.IndentX += g_Ctx.Style.TreeNodeIndent;
            SetCursorPosX(g_Ctx.IndentX);
        }

        if (!ItemAdd(min, max, id, disabled)) {
            return isOpen;
        }

        bool hovered = !disabled && IsMouseHovering(pos, interactSize);
        if (hovered && g_Ctx.MouseDown) {
            g_Ctx.ActiveId = id;
        }

        if (hovered && g_Ctx.MouseClicked) {
            isOpen = !isOpen;
            g_Ctx.TreeNodeOpenStates[id] = isOpen;
            g_Ctx.MouseClicked = false;
        }

        Color textColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);
        Color arrowColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);
        if (hovered && !disabled) {
            textColor = GetColor(GuiCol_TextHighlight);
            arrowColor = GetColor(GuiCol_TextHighlight);
        }

        if (isFramed) {
            Color bgColor = disabled ? GetColor(GuiCol_ControlDisabled) : (hovered ? GetColor(GuiCol_FrameBgHovered) : GetColor(GuiCol_FrameBg));
            GetWindowDrawList()->AddRectFilled(pos, interactSize, bgColor, g_Ctx.Style.FrameRounding);
        }

        float centerY = pos.y + itemHeight * 0.5f;
        float arrowX = pos.x + (isFramed ? g_Ctx.Style.FramePadding.x : 0.f);

        if (isOpen) {
            Vec2 p1 = { arrowX, centerY - arrowSize * 0.25f };
            Vec2 p2 = { arrowX + arrowSize, centerY - arrowSize * 0.25f };
            Vec2 p3 = { arrowX + arrowSize * 0.5f, centerY + arrowSize * 0.25f };
            GetWindowDrawList()->AddTriangleFilled(p1, p2, p3, arrowColor);
        }
        else {
            Vec2 p1 = { arrowX + arrowSize * 0.25f, centerY - arrowSize * 0.5f };
            Vec2 p2 = { arrowX + arrowSize * 0.75f, centerY };
            Vec2 p3 = { arrowX + arrowSize * 0.25f, centerY + arrowSize * 0.5f };
            GetWindowDrawList()->AddTriangleFilled(p1, p2, p3, arrowColor);
        }

        float textStartX = std::round(arrowX + arrowSize + g_Ctx.Style.TreeNodeTextSpacing);
        GetWindowDrawList()->AddText({ textStartX, pos.y + g_Ctx.Style.FramePadding.y + (itemHeight - g_Ctx.ItemHeight) * 0.5f }, textColor, display);

        return isOpen;
    }

    inline void TreePop() {
        // 无条件弹出：与 TreeNode 头部无条件压栈对应，用户必须在 if 作用域外调用
        g_Ctx.TreeNodeStack--;

        bool noIndent = false;
        if (!g_Ctx.TreeNodeNoIndentStack.empty()) {
            noIndent = g_Ctx.TreeNodeNoIndentStack.back();
            g_Ctx.TreeNodeNoIndentStack.pop_back();
        }

        if (!noIndent) {
            g_Ctx.IndentX = std::max(0.f, g_Ctx.IndentX - g_Ctx.Style.TreeNodeIndent);
        }

        SetCursorPosX(g_Ctx.IndentX);
    }

    inline void Indent(float indent_w = 0.0f) {
        if (!g_Ctx.InActiveTab) return;
        float actual_indent = (indent_w > 0.0f) ? indent_w : g_Ctx.Style.IndentSpacing;
        g_Ctx.IndentX += actual_indent;
        SetCursorPosX(g_Ctx.IndentX);
    }

    inline void Unindent(float indent_w = 0.0f) {
        if (!g_Ctx.InActiveTab) return;
        float actual_indent = (indent_w > 0.0f) ? indent_w : g_Ctx.Style.IndentSpacing;
        g_Ctx.IndentX = std::max(0.f, g_Ctx.IndentX - actual_indent);
        SetCursorPosX(g_Ctx.IndentX);
    }

    inline void Spacing(Vec2 size_arg = { 0.f, 0.f }) {
        if (!g_Ctx.InActiveTab) return;
        SetCursorPosY(GetCursorPosY() + (size_arg.y > 0.f ? size_arg.y : g_Ctx.Style.ItemSpacing.y));
        if (size_arg.x > 0.f) SetCursorPosX(GetCursorPosX() + size_arg.x);
    }

    inline void SameLine(float offset_from_start_x = 0.0f, float spacing = -1.0f) {
        if (!g_Ctx.InActiveTab) return;
        // 撤销上一个控件产生的Y轴换行递增
        SetCursorPosY(GetCursorPosY() - (g_Ctx.LineMaxY - g_Ctx.LineStartY + g_Ctx.Style.ItemSpacing.y));

        if (offset_from_start_x > 0.0f) {
            SetCursorPosX(offset_from_start_x + g_Ctx.IndentX);
        }
        else {
            float sp = (spacing < 0.0f) ? g_Ctx.Style.ItemSpacing.x : spacing;
            SetCursorScreenPos({ g_Ctx.LastItemMaxX + sp, g_Ctx.Cursor.y });
        }
        g_Ctx.SameLineActive = true;
    }

    inline void NewLine() {
        if (!g_Ctx.InActiveTab) return;
        if (g_Ctx.SameLineActive) {
            SetCursorPosY(GetCursorPosY() + (g_Ctx.LineMaxY - g_Ctx.LineStartY + g_Ctx.Style.ItemSpacing.y));
            g_Ctx.SameLineActive = false;
        }
        else {
            SetCursorPosY(GetCursorPosY() + g_Ctx.ItemHeight + g_Ctx.Style.ItemSpacing.y);
        }
        SetCursorPosX(g_Ctx.IndentX);
        g_Ctx.LastItemMaxX = g_Ctx.Cursor.x;
    }

    inline bool IsItemHovered(ShadowHoveredFlags flags = ShadowHoveredFlags_None) {
        if (!g_Ctx.InActiveTab) return false;

        Vec2 min = g_Ctx.LastItemMin;
        Vec2 max = g_Ctx.LastItemMax;
        size_t id = g_Ctx.LastItemId;

        bool disabled = g_Ctx.LastItemDisabled;
        if (disabled && !(flags & ShadowHoveredFlags_AllowWhenDisabled)) {
            return false;
        }

        if (!IsRectVisible(min, { max.x - min.x, max.y - min.y })) {
            return false;
        }

        bool hasActiveItem = g_Ctx.ActiveInputId != 0 || g_Ctx.DraggingSliderId != 0 ||
            !g_Ctx.ActivePopups.empty() ||
            g_Ctx.IsDragging || g_Ctx.IsResizing || g_Ctx.IsDraggingScrollbar ||
            g_Ctx.DraggingTabId != 0 || g_Ctx.DraggingTabBarScrollId != 0 ||
            g_Ctx.DraggingListBoxScrollId != 0;

        if (hasActiveItem && !(flags & ShadowHoveredFlags_AllowWhenBlockedByActiveItem)) {
            bool isSelfActive = false;
            if (id != 0) {
                if (g_Ctx.DraggingSliderId == id) {
                    isSelfActive = true;
                }
                g_Ctx.IDStack.push_back(id);
                size_t sliderInputId = GetID("##SliderInput");
                g_Ctx.IDStack.pop_back();
                if (g_Ctx.ActiveInputId == sliderInputId) {
                    isSelfActive = true;
                }
            }
            if (!isSelfActive) {
                return false;
            }
        }

        bool hoveringRaw = IsMouseHoveringRaw(min, { max.x - min.x, max.y - min.y });
        bool hoveringClipped = IsMouseHovering(min, { max.x - min.x, max.y - min.y });

        if (!hoveringRaw) return false;
        if (!hoveringClipped && !(flags & ShadowHoveredFlags_AllowWhenBlockedByPopup)) {
            return false;
        }

        size_t currentId = (id != 0) ? id : (static_cast<size_t>(g_Ctx.WidgetCount) + 1000000ULL);
        g_Ctx.HoveredIdCurrentFrame = currentId;

        uint64_t currentTime = static_cast<uint64_t>(g_Ctx.RealTimeSeconds * 1000.0);

        if (g_Ctx.LastHoveredIdEval != currentId) {
            if (g_Ctx.HoveredIdPreviousFrame != currentId) {
                g_Ctx.HoveredIdTimerStart = currentTime;
                g_Ctx.HoveredIdStationaryTriggered = false;
                g_Ctx.HoveredIdDelayTriggered = false;
            }
            g_Ctx.LastHoveredIdEval = currentId;
        }

        if (g_Ctx.MouseIsStationary) {
            g_Ctx.HoveredIdStationaryTriggered = true;
        }

        if (flags & ShadowHoveredFlags_Stationary) {
            if (!g_Ctx.HoveredIdStationaryTriggered) {
                return false;
            }
        }

        uint32_t requiredDelay = 0;
        if (flags & ShadowHoveredFlags_DelayNormal) requiredDelay = static_cast<uint32_t>(g_Ctx.Style.HoverDelayNormalMS);
        else if (flags & ShadowHoveredFlags_DelayShort) requiredDelay = static_cast<uint32_t>(g_Ctx.Style.HoverDelayShortMS);

        if (requiredDelay > 0) {
            bool useSharedDelay = !(flags & ShadowHoveredFlags_NoSharedDelay);
            if (useSharedDelay && g_Ctx.SharedDelayActive && currentTime <= g_Ctx.SharedDelayExpirationTime) {
            }
            else {
                uint64_t waitTime = currentTime - std::max(g_Ctx.HoveredIdTimerStart, g_Ctx.MouseStationaryStartTime);
                if (!g_Ctx.HoveredIdDelayTriggered) {
                    if (waitTime >= requiredDelay) {
                        g_Ctx.HoveredIdDelayTriggered = true;
                    }
                    else {
                        return false;
                    }
                }
            }

            if (useSharedDelay && (g_Ctx.HoveredIdDelayTriggered || requiredDelay == 0)) {
                g_Ctx.SharedDelayActive = true;
                g_Ctx.SharedDelayExpirationTime = currentTime + static_cast<uint64_t>(g_Ctx.Style.HoverSharedDelayMS);
            }
        }

        return true;
    }

    inline bool BeginListBox(std::string_view name, Vec2 size) {
        g_Ctx.ListBoxStack++;
        if (!g_Ctx.InActiveTab) return false;
        std::string_view display; size_t id; ParseLabel(name, display, id);
        g_Ctx.WidgetCount++;

        float boxWidth = size.x;
        if (boxWidth <= 0.f) {
            boxWidth = std::max(10.f, g_Ctx.WindowPos.x + g_Ctx.WindowSize.x - GetRightMargin() - g_Ctx.Cursor.x);
        }
        float boxHeight = size.y;
        if (boxHeight <= 0.f) {
            boxHeight = g_Ctx.ItemHeight * g_Ctx.Style.ListBoxDefaultHeightItems;
        }

        if (!display.empty()) {
            if (IsRectVisible(g_Ctx.Cursor, { boxWidth, g_Ctx.ItemHeight })) {
                GetWindowDrawList()->AddText({ g_Ctx.Cursor.x, g_Ctx.Cursor.y + g_Ctx.Style.FramePadding.y }, GetColor(GuiCol_Text), display);
            }
            SetCursorPosY(GetCursorPosY() + g_Ctx.ItemHeight + g_Ctx.Style.ItemSpacing.y);
        }

        Vec2 boxPos = g_Ctx.Cursor;
        ListBoxState backup;
        backup.ParentWindowPos = g_Ctx.WindowPos;
        backup.ParentWindowSize = g_Ctx.WindowSize;
        backup.ParentCursor = g_Ctx.Cursor;
        backup.ParentContentStartY = g_Ctx.ContentStartY;
        backup.ParentScrollY = g_Ctx.ScrollY;
        backup.ParentContentHeight = g_Ctx.ContentHeight;
        backup.ParentIsScrollApplied = g_Ctx.IsScrollApplied;
        backup.ParentWindowFlags = g_Ctx.CurrentWindowFlags;
        backup.ParentCurrentScrollbarWidth = g_Ctx.CurrentScrollbarWidth;
        backup.ParentIndentX = g_Ctx.IndentX;
        backup.ParentLineStartY = g_Ctx.LineStartY;
        backup.ParentLineMaxY = g_Ctx.LineMaxY;
        backup.ParentSameLineActive = g_Ctx.SameLineActive;
        backup.ParentWindowRounding = g_Ctx.CurrentWindowRounding;
        backup.Id = id;
        backup.Pos = boxPos;
        backup.Size = { boxWidth, boxHeight };
        backup.Skipped = false;

        if (!IsRectVisible(boxPos, { boxWidth, boxHeight })) {
            if (!g_Ctx.MouseDown && g_Ctx.DraggingListBoxScrollId == id) {
                g_Ctx.DraggingListBoxScrollId = 0;
            }
            backup.Skipped = true;
            g_Ctx.ListBoxStateStack.push_back(backup);
            return false;
        }

        g_Ctx.ListBoxStateStack.push_back(backup);
        g_Ctx.IndentX = 0.f;

        GetWindowDrawList()->AddRectFilled(boxPos, { boxWidth, boxHeight }, GetColor(GuiCol_FrameBg), g_Ctx.Style.ChildRounding);
        GetWindowDrawList()->AddRect(boxPos, { boxWidth, boxHeight }, GetColor(GuiCol_Border), 1.0f, g_Ctx.Style.ChildRounding);

        const float effectiveChildRounding = CalcEffectiveRounding(g_Ctx.Style.ChildRounding, { boxWidth, boxHeight });
        const float safePad = CalcRoundedCornerSafePadding(effectiveChildRounding);
        g_Ctx.WindowPos = boxPos;
        g_Ctx.WindowSize = { boxWidth, boxHeight };
        g_Ctx.CurrentWindowRounding = effectiveChildRounding;
        g_Ctx.CurrentWindowFlags = ShadowWindowFlags_NoResize | ShadowWindowFlags_NoMove | ShadowWindowFlags_NoTitleBar;
        PushStyleVar(GuiStyleVar_WindowPadding, { g_Ctx.Style.FramePadding.x, g_Ctx.Style.FramePadding.y });

        SetCursorScreenPos({ boxPos.x + GetEffectiveWindowPaddingX() + g_Ctx.IndentX, boxPos.y + GetEffectiveWindowPaddingY() });
        g_Ctx.ContentStartY = g_Ctx.Cursor.y;
        g_Ctx.LineStartY = g_Ctx.Cursor.y;
        g_Ctx.LineMaxY = g_Ctx.Cursor.y;
        g_Ctx.SameLineActive = false;

        float maxScroll = GetScrollMaxY();
        float& scrollY = g_Ctx.ListBoxScrollY[id];
        scrollY = std::clamp(scrollY, 0.f, maxScroll);
        g_Ctx.ScrollY = scrollY;
        g_Ctx.IsScrollApplied = true;

        if (maxScroll > 0.f) {
            g_Ctx.CurrentScrollbarWidth = g_Ctx.Style.ScrollbarSize;
        }
        else {
            g_Ctx.CurrentScrollbarWidth = 0.f;
        }

        bool hoveringListBox = IsMouseHovering(boxPos, { boxWidth, boxHeight });
        if (hoveringListBox) {
            g_Ctx.HoveredListBoxIdCurrentFrame = id;
            if (g_Ctx.MouseWheel != 0.f) {
                scrollY -= g_Ctx.MouseWheel * g_Ctx.Style.ScrollSpeed;
                scrollY = std::clamp(scrollY, 0.f, maxScroll);
                g_Ctx.ScrollY = scrollY;
                g_Ctx.MouseWheel = 0.f;
            }
        }

        SetCursorPosY(GetCursorPosY() - g_Ctx.ScrollY);
        PushClipRect({ boxPos.x + safePad, boxPos.y + safePad }, { std::max(boxPos.x + safePad, boxPos.x + boxWidth - safePad), std::max(boxPos.y + safePad, boxPos.y + boxHeight - safePad) });

        return true;
    }

    inline void EndListBox() {
        g_Ctx.ListBoxStack--;
        if (!g_Ctx.InActiveTab) return;
        if (g_Ctx.ListBoxStateStack.empty()) return;

        ListBoxState backup = g_Ctx.ListBoxStateStack.back();
        if (backup.Skipped) {
            g_Ctx.ListBoxStateStack.pop_back();
            SetLastItemInfo(backup.Pos, { backup.Pos.x + backup.Size.x, backup.Pos.y + backup.Size.y }, backup.Id, false);
            g_Ctx.LastItemMaxX = backup.Pos.x + backup.Size.x;
            if (g_Ctx.InPopup && !g_Ctx.InTooltip && !g_Ctx.PopupStack.empty()) {
                g_Ctx.PopupStack.back().PopupMaxX = std::max(g_Ctx.PopupStack.back().PopupMaxX, backup.Pos.x + backup.Size.x);
            }
            SetCursorPosY(GetCursorPosY() + backup.Size.y + g_Ctx.Style.ItemSpacing.y);
            SetCursorPosX(g_Ctx.IndentX);
            return;
        }
        // 暂时不 pop，先更新内容高度，让 GetScrollMaxY() 能读取到正确的 ListBox 上下文

        const float effectiveChildRounding = g_Ctx.CurrentWindowRounding;
        float actualCursorY = g_Ctx.Cursor.y + (g_Ctx.IsScrollApplied ? g_Ctx.ScrollY : 0.f);
        g_Ctx.ListBoxContentHeight[backup.Id] = actualCursorY - g_Ctx.ContentStartY + GetEffectiveWindowPaddingY();

        float maxScroll = GetScrollMaxY();   // 此时栈顶仍是 backup，返回该 ListBox 的 maxScroll
        float viewHeight = backup.Size.y;
        float contentHeight = g_Ctx.ListBoxContentHeight[backup.Id];

        g_Ctx.ListBoxStateStack.pop_back();

        PopClipRect();
        float& scrollY = g_Ctx.ListBoxScrollY[backup.Id];

        g_Ctx.CurrentScrollbarWidth = 0.f;

        if (contentHeight > viewHeight) {
            float scrollbarWidth = g_Ctx.Style.ScrollbarSize;
            float scrollbarMarginRight = g_Ctx.Style.ScrollbarMargin;
            float insetY = CalcRoundedCornerInsetAtOffset(effectiveChildRounding, scrollbarMarginRight);

            Vec2 trackPos = { backup.Pos.x + backup.Size.x - scrollbarWidth - scrollbarMarginRight, backup.Pos.y + insetY };
            Vec2 trackSize = { scrollbarWidth, std::max(0.f, viewHeight - insetY * 2.f) };

            if (trackSize.y > 0.f) {
                GetWindowDrawList()->AddRectFilled(trackPos, trackSize, GetColor(GuiCol_FrameBg), g_Ctx.Style.ScrollbarRounding);

                float thumbHeight = std::min(trackSize.y, std::max(g_Ctx.Style.ScrollbarThumbMinSize, (viewHeight / contentHeight) * trackSize.y));
                float thumbY = trackPos.y + (maxScroll > 0.f ? (scrollY / maxScroll) * (trackSize.y - thumbHeight) : 0.f);
                Vec2 thumbPos = { trackPos.x, thumbY };
                Vec2 thumbSize = { scrollbarWidth, thumbHeight };

                bool canHoverListScroll = CanMouseHoverCurrentContext(false);
                bool hoveringThumb = canHoverListScroll && IsMouseHoveringRaw(thumbPos, thumbSize);
                bool hoveringTrack = canHoverListScroll && IsMouseHoveringRaw(trackPos, trackSize);

                if (g_Ctx.MouseClicked && hoveringThumb) {
                    g_Ctx.DraggingListBoxScrollId = backup.Id;
                    g_Ctx.ActiveDragWindowId = g_Ctx.CurrentWindow ? g_Ctx.CurrentWindow->Id : 0;
                    g_Ctx.ListBoxScrollDragOffset = g_Ctx.MousePos.y - thumbPos.y;
                    g_Ctx.IsDragging = false;
                    g_Ctx.MouseClicked = false;
                }
                else if (g_Ctx.MouseClicked && hoveringTrack) {
                    if (g_Ctx.MousePos.y < thumbPos.y) scrollY -= viewHeight;
                    else scrollY += viewHeight;
                    scrollY = std::clamp(scrollY, 0.f, maxScroll);
                    g_Ctx.IsDragging = false;
                    g_Ctx.MouseClicked = false;
                }

                if (g_Ctx.DraggingListBoxScrollId == backup.Id) {
                    if (g_Ctx.MouseDown) {
                        float newThumbY = g_Ctx.MousePos.y - g_Ctx.ListBoxScrollDragOffset;
                        float ratio = (newThumbY - trackPos.y) / std::max(1.f, trackSize.y - thumbHeight);
                        scrollY = std::clamp(ratio * maxScroll, 0.f, maxScroll);
                    }
                    else {
                        g_Ctx.DraggingListBoxScrollId = 0;
                    }
                }

                Color thumbColor = (g_Ctx.DraggingListBoxScrollId == backup.Id)
                    ? GetColor(GuiCol_SliderGrab)
                    : (hoveringThumb ? GetColor(GuiCol_FrameBgHovered) : GetColor(GuiCol_Border));
                GetWindowDrawList()->AddRectFilled(thumbPos, thumbSize, thumbColor, g_Ctx.Style.ScrollbarRounding);
            }
            else if (g_Ctx.DraggingListBoxScrollId == backup.Id) {
                g_Ctx.DraggingListBoxScrollId = 0;
            }
        }
        else {
            if (g_Ctx.DraggingListBoxScrollId == backup.Id) {
                g_Ctx.DraggingListBoxScrollId = 0;
            }
        }

        g_Ctx.WindowPos = backup.ParentWindowPos;
        g_Ctx.WindowSize = backup.ParentWindowSize;
        SetCursorScreenPos(backup.ParentCursor);
        g_Ctx.ContentStartY = backup.ParentContentStartY;
        g_Ctx.ScrollY = backup.ParentScrollY;
        g_Ctx.ContentHeight = backup.ParentContentHeight;
        g_Ctx.IsScrollApplied = backup.ParentIsScrollApplied;
        g_Ctx.CurrentWindowFlags = backup.ParentWindowFlags;
        g_Ctx.CurrentScrollbarWidth = backup.ParentCurrentScrollbarWidth;
        PopStyleVar();
        g_Ctx.CurrentWindowRounding = backup.ParentWindowRounding;
        g_Ctx.IndentX = backup.ParentIndentX;

        g_Ctx.LineStartY = backup.ParentLineStartY;
        g_Ctx.LineMaxY = backup.ParentLineMaxY;
        g_Ctx.SameLineActive = backup.ParentSameLineActive;

        SetLastItemInfo(backup.Pos, { backup.Pos.x + backup.Size.x, backup.Pos.y + backup.Size.y }, backup.Id, false);
        g_Ctx.LastItemMaxX = backup.Pos.x + backup.Size.x;
        if (g_Ctx.InPopup && !g_Ctx.InTooltip && !g_Ctx.PopupStack.empty()) {
            g_Ctx.PopupStack.back().PopupMaxX = std::max(g_Ctx.PopupStack.back().PopupMaxX, backup.Pos.x + backup.Size.x);
        }

        SetCursorPosY(GetCursorPosY() + backup.Size.y + g_Ctx.Style.ItemSpacing.y);
        SetCursorPosX(g_Ctx.IndentX);
    }

    struct ListClipper {
        int DisplayStart = 0;
        int DisplayEnd = 0;
        int ItemsCount = 0;
        float ItemsHeight = 0.0f;
        float StartPosY = 0.0f;
        int StepNo = 0;

        ListClipper() = default;

        void Begin(int items_count, float items_height = -1.0f) {
            ItemsCount = std::max(0, items_count);
            ItemsHeight = items_height;
            StartPosY = GetCursorPosY();
            DisplayStart = 0;
            DisplayEnd = 0;
            StepNo = 0;
        }

        void End() {
            if (ItemsCount > 0 && ItemsHeight > 0.0f) {
                SetCursorPosY(StartPosY + static_cast<float>(ItemsCount) * ItemsHeight);
                SetCursorPosX(g_Ctx.IndentX);
                g_Ctx.SameLineActive = false;
                g_Ctx.LineStartY = g_Ctx.Cursor.y;
                g_Ctx.LineMaxY = g_Ctx.Cursor.y;
            }
            ItemsCount = 0;
        }

        bool Step() {
            if (!g_Ctx.InActiveTab || ItemsCount <= 0) {
                End();
                return false;
            }

            if (StepNo == 0) {
                if (ItemsHeight <= 0.0f) {
                    DisplayStart = 0;
                    DisplayEnd = 1;
                    StepNo = 1;
                    return true;
                }
            }
            else if (StepNo == 1 && ItemsHeight <= 0.0f) {
                float measuredHeight = GetCursorPosY() - StartPosY;
                ItemsHeight = (measuredHeight > 0.0f) ? measuredHeight : (g_Ctx.ItemHeight + g_Ctx.Style.ItemSpacing.y);
            }

            if (StepNo >= 2) {
                End();
                return false;
            }

            float scrollY = g_Ctx.IsScrollApplied ? g_Ctx.ScrollY : 0.0f;
            float startScreenY = g_Ctx.ContentStartY + StartPosY - scrollY;

            float clipMinY = g_Ctx.ClippingEnabled ? g_Ctx.ClipMin.y : g_Ctx.WindowPos.y;
            float clipMaxY = g_Ctx.ClippingEnabled ? g_Ctx.ClipMax.y : (g_Ctx.WindowPos.y + g_Ctx.WindowSize.y);

            int firstVisible = 0;
            int lastVisible = 0;

            if (clipMaxY > clipMinY && ItemsHeight > 0.0f) {
                firstVisible = static_cast<int>(std::floor((clipMinY - startScreenY) / ItemsHeight));
                lastVisible = static_cast<int>(std::ceil((clipMaxY - startScreenY) / ItemsHeight));
            }

            int minStart = (StepNo == 1) ? 1 : 0;
            DisplayStart = std::clamp(firstVisible, minStart, ItemsCount);
            DisplayEnd = std::clamp(lastVisible, DisplayStart, ItemsCount);

            StepNo = 2;

            if (DisplayStart >= DisplayEnd) {
                End();
                return false;
            }

            SetCursorPosY(StartPosY + static_cast<float>(DisplayStart) * ItemsHeight);
            SetCursorPosX(g_Ctx.IndentX);
            g_Ctx.SameLineActive = false;
            return true;
        }
    };

    inline bool InputTextEx(size_t id, Vec2 pos, Vec2 size, std::string& text, ShadowInputTextFlags flags = 0, bool is_popup = false, std::string_view hint = "") {
        bool disabled = IsDisabled();
        (void)is_popup;
        bool hovered = IsMouseHovering(pos, size);

        bool isReadOnly = (flags & ShadowInputTextFlags_ReadOnly) != 0;
        bool isPassword = (flags & ShadowInputTextFlags_Password) != 0;

        if (g_Ctx.MouseClicked) {
            if (hovered && !disabled) {
                g_Ctx.IsDragging = false;
                g_Ctx.ActiveInputId = id;
                g_Ctx.ActiveId = id;
                g_Ctx.InputCursorPos = static_cast<int>(text.size());
                g_Ctx.InputSelectionStart = -1;
                g_Ctx.InputSelectionEnd = -1;
                g_Ctx.MouseClicked = false;

                if (flags & ShadowInputTextFlags_AutoSelectAll) {
                    g_Ctx.InputSelectionStart = 0;
                    g_Ctx.InputSelectionEnd = static_cast<int>(text.size());
                    g_Ctx.InputCursorPos = static_cast<int>(text.size());
                }
            }
            else if (g_Ctx.ActiveInputId == id) {
                g_Ctx.ActiveInputId = 0;
            }
        }

        bool isActive = (g_Ctx.ActiveInputId == id) && !disabled;
        if (isActive) {
            g_Ctx.ActiveId = id;
        }
        if (!disabled && hovered) {
            g_Ctx.MouseCursor = ShadowMouseCursor_TextInput;
        }
        bool valueChanged = false;

        if (isActive) {
            g_Ctx.InputCursorPos = Utf8AlignPos(text, g_Ctx.InputCursorPos);
            if (g_Ctx.InputSelectionStart != -1) {
                g_Ctx.InputSelectionStart = Utf8AlignPos(text, g_Ctx.InputSelectionStart);
            }
            if (g_Ctx.InputSelectionEnd != -1) {
                g_Ctx.InputSelectionEnd = Utf8AlignPos(text, g_Ctx.InputSelectionEnd);
            }

            bool ctrlDown = g_Ctx.KeyStates[ShadowKey_LeftCtrl] || g_Ctx.KeyStates[ShadowKey_RightCtrl];
            bool shiftDown = g_Ctx.KeyStates[ShadowKey_LeftShift] || g_Ctx.KeyStates[ShadowKey_RightShift];

            auto DeleteSelection = [&]() {
                if (isReadOnly) return false;
                if (g_Ctx.InputSelectionStart != -1 && g_Ctx.InputSelectionEnd != -1 && g_Ctx.InputSelectionStart != g_Ctx.InputSelectionEnd) {
                    int s = Utf8AlignPos(text, std::min(g_Ctx.InputSelectionStart, g_Ctx.InputSelectionEnd));
                    int e = Utf8AlignPos(text, std::max(g_Ctx.InputSelectionStart, g_Ctx.InputSelectionEnd));
                    text.erase(s, e - s);
                    g_Ctx.InputCursorPos = s;
                    g_Ctx.InputSelectionStart = g_Ctx.InputSelectionEnd = -1;
                    valueChanged = true;
                    return true;
                }
                return false;
                };

            if (!isReadOnly) {
                for (uint32_t cp : g_Ctx.InputChars) {
                    if (!FilterInputCodepoint(cp, flags)) continue;

                    DeleteSelection();
                    std::string utf8Char;
                    AppendCodepointUTF8(utf8Char, cp);
                    text.insert(g_Ctx.InputCursorPos, utf8Char);
                    g_Ctx.InputCursorPos += static_cast<int>(utf8Char.size());
                    valueChanged = true;
                }
            }

            if (ctrlDown) {
                if (g_Ctx.KeyPressed[ShadowKey_A]) {
                    g_Ctx.InputSelectionStart = 0;
                    g_Ctx.InputSelectionEnd = static_cast<int>(text.size());
                    g_Ctx.InputCursorPos = static_cast<int>(text.size());
                }
                if (g_Ctx.KeyPressed[ShadowKey_C] || g_Ctx.KeyPressed[ShadowKey_X]) {
                    if (!isPassword) {
                        if (g_Ctx.InputSelectionStart != -1 && g_Ctx.InputSelectionEnd != -1 && g_Ctx.InputSelectionStart != g_Ctx.InputSelectionEnd) {
                            int s = Utf8AlignPos(text, std::min(g_Ctx.InputSelectionStart, g_Ctx.InputSelectionEnd));
                            int e = Utf8AlignPos(text, std::max(g_Ctx.InputSelectionStart, g_Ctx.InputSelectionEnd));
                            SetClipboardText(text.substr(s, e - s));
                            if (g_Ctx.KeyPressed[ShadowKey_X] && !isReadOnly) DeleteSelection();
                        }
                        else if (g_Ctx.KeyPressed[ShadowKey_C]) {
                            SetClipboardText(text);
                        }
                    }
                }
                if (g_Ctx.KeyPressed[ShadowKey_V] && !isReadOnly) {
                    std::string clip = GetClipboardText();
                    if (!clip.empty()) {
                        std::string filtered;
                        size_t clipPos = 0;
                        while (clipPos < clip.size()) {
                            size_t nextPos = clipPos;
                            uint32_t cp = DecodeUTF8Codepoint(clip, clipPos, nextPos);
                            clipPos = nextPos;
                            if (!FilterInputCodepoint(cp, flags)) continue;
                            AppendCodepointUTF8(filtered, cp);
                        }
                        if (!filtered.empty()) {
                            DeleteSelection();
                            text.insert(g_Ctx.InputCursorPos, filtered);
                            g_Ctx.InputCursorPos += static_cast<int>(filtered.size());
                            valueChanged = true;
                        }
                    }
                }
            }
            else {
                if (g_Ctx.KeyPressed[ShadowKey_LeftArrow]) {
                    if (shiftDown) { if (g_Ctx.InputSelectionStart == -1) g_Ctx.InputSelectionStart = g_Ctx.InputCursorPos; }
                    else { g_Ctx.InputSelectionStart = g_Ctx.InputSelectionEnd = -1; }
                    g_Ctx.InputCursorPos = Utf8PrevCharPos(text, g_Ctx.InputCursorPos);
                    if (shiftDown) g_Ctx.InputSelectionEnd = g_Ctx.InputCursorPos;
                }
                if (g_Ctx.KeyPressed[ShadowKey_RightArrow]) {
                    if (shiftDown) { if (g_Ctx.InputSelectionStart == -1) g_Ctx.InputSelectionStart = g_Ctx.InputCursorPos; }
                    else { g_Ctx.InputSelectionStart = g_Ctx.InputSelectionEnd = -1; }
                    g_Ctx.InputCursorPos = Utf8NextCharPos(text, g_Ctx.InputCursorPos);
                    if (shiftDown) g_Ctx.InputSelectionEnd = g_Ctx.InputCursorPos;
                }
                if (g_Ctx.KeyPressed[ShadowKey_Backspace] && !isReadOnly) {
                    if (!DeleteSelection() && g_Ctx.InputCursorPos > 0) {
                        int prevPos = Utf8PrevCharPos(text, g_Ctx.InputCursorPos);
                        text.erase(prevPos, g_Ctx.InputCursorPos - prevPos);
                        g_Ctx.InputCursorPos = prevPos;
                        valueChanged = true;
                    }
                }
                if (g_Ctx.KeyPressed[ShadowKey_Delete] && !isReadOnly) {
                    if (!DeleteSelection() && g_Ctx.InputCursorPos < static_cast<int>(text.size())) {
                        int nextPos = Utf8NextCharPos(text, g_Ctx.InputCursorPos);
                        text.erase(g_Ctx.InputCursorPos, nextPos - g_Ctx.InputCursorPos);
                        valueChanged = true;
                    }
                }
                if (g_Ctx.KeyPressed[ShadowKey_Home]) {
                    if (shiftDown) { if (g_Ctx.InputSelectionStart == -1) g_Ctx.InputSelectionStart = g_Ctx.InputCursorPos; }
                    else { g_Ctx.InputSelectionStart = g_Ctx.InputSelectionEnd = -1; }
                    g_Ctx.InputCursorPos = 0;
                    if (shiftDown) g_Ctx.InputSelectionEnd = g_Ctx.InputCursorPos;
                }
                if (g_Ctx.KeyPressed[ShadowKey_End]) {
                    if (shiftDown) { if (g_Ctx.InputSelectionStart == -1) g_Ctx.InputSelectionStart = g_Ctx.InputCursorPos; }
                    else { g_Ctx.InputSelectionStart = g_Ctx.InputSelectionEnd = -1; }
                    g_Ctx.InputCursorPos = static_cast<int>(text.size());
                    if (shiftDown) g_Ctx.InputSelectionEnd = g_Ctx.InputCursorPos;
                }
                if (g_Ctx.KeyPressed[ShadowKey_Enter] || g_Ctx.KeyPressed[ShadowKey_KeypadEnter] || g_Ctx.KeyPressed[ShadowKey_Escape]) {
                    if (g_Ctx.KeyPressed[ShadowKey_Escape] && (flags & ShadowInputTextFlags_EscapeClearsAll)) {
                        if (!text.empty() && !isReadOnly) {
                            text.clear();
                            g_Ctx.InputCursorPos = 0;
                            g_Ctx.InputSelectionStart = -1;
                            g_Ctx.InputSelectionEnd = -1;
                            valueChanged = true;
                        }
                        else {
                            g_Ctx.ActiveInputId = 0;
                        }
                    }
                    else {
                        g_Ctx.ActiveInputId = 0;
                    }
                }
            }

            isActive = (g_Ctx.ActiveInputId == id) && !disabled;
        }

        if (!IsRectVisible(pos, size)) {
            return valueChanged;
        }

        Color bgColor = disabled ? GetColor(GuiCol_ControlDisabled) : (isActive ? GetColor(GuiCol_FrameBgHovered) : (hovered ? GetColor(GuiCol_FrameBgHovered) : GetColor(GuiCol_FrameBg)));
        GetWindowDrawList()->AddRectFilled(pos, size, bgColor, g_Ctx.Style.FrameRounding);

        PushClipRect(pos, { pos.x + size.x, pos.y + size.y });

        float visClipMinX = g_Ctx.ClippingEnabled ? g_Ctx.ClipMin.x : pos.x;
        float visClipMaxX = g_Ctx.ClippingEnabled ? g_Ctx.ClipMax.x : (pos.x + size.x);
        if (visClipMinX >= visClipMaxX || (g_Ctx.ClippingEnabled && g_Ctx.ClipMin.y >= g_Ctx.ClipMax.y)) {
            PopClipRect();
            return valueChanged;
        }

        float maxTextWidth = std::max(0.f, size.x - g_Ctx.Style.FramePadding.x * 2.f);
        float textXBase = pos.x + g_Ctx.Style.FramePadding.x;
        float textY = pos.y + g_Ctx.Style.FramePadding.y;

        if (text.empty()) {
            if (!isActive && !hint.empty()) {
                Color hintColor = GetColor(GuiCol_TextDisabled);
                GetWindowDrawList()->AddText({ textXBase, textY }, hintColor, hint);
            }
            if (isActive) {
                if (!isReadOnly) {
                    g_Ctx.ImeDataPending.WantVisible = true;
                    g_Ctx.ImeDataPending.InputPos = { textXBase, textY };
                    g_Ctx.ImeDataPending.InputLineHeight = size.y;
                }
                uint64_t currentMS = static_cast<uint64_t>(g_Ctx.RealTimeSeconds * 1000.0);
                if ((currentMS / g_Ctx.Style.InputTextCursorBlinkIntervalMS) % 2 == 0) {
                    Color cursorColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);
                    GetWindowDrawList()->AddRectFilled({ textXBase, textY }, { g_Ctx.Style.InputTextCursorWidth, size.y - g_Ctx.Style.InputTextSelectionPaddingY * 2.f }, cursorColor);
                }
            }
            PopClipRect();
            return valueChanged;
        }

        auto MeasureSliceFn = [](std::string_view s) -> Vec2 {
            return MeasureTextSize(s);
            };

        if (isPassword) {
            float singleStarW = MeasureTextSize("*").x;
            float starWStep = (singleStarW > 0.0f) ? singleStarW : INPUT_TEXT_MIN_CHAR_WIDTH_FALLBACK;
            size_t maxBoxStars = static_cast<size_t>(std::ceil(size.x / starWStep)) + INPUT_TEXT_PASSWORD_EXTRA_CHARS;

            if (!isActive) {
                size_t drawCount = Utf8CountCodepointsUpTo(text, text.size(), maxBoxStars);
                if (drawCount > 0 && textXBase < visClipMaxX) {
                    std::string stars(drawCount, '*');
                    Color textColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);
                    GetWindowDrawList()->AddText({ textXBase, textY }, textColor, stars);
                }
                PopClipRect();
                return valueChanged;
            }

            size_t cursorByte = static_cast<size_t>(Utf8AlignPos(text, g_Ctx.InputCursorPos));
            size_t cursorChars = static_cast<size_t>(Utf8CountCodepoints(text, cursorByte));

            float needLeftWidth = std::max(maxTextWidth, (textXBase + maxTextWidth) - visClipMinX);
            size_t maxLeftStars = static_cast<size_t>(std::ceil(needLeftWidth / starWStep)) + INPUT_TEXT_PASSWORD_EXTRA_CHARS;
            size_t leftCount = std::min(cursorChars, maxLeftStars);
            std::string leftStars(leftCount, '*');

            float curWOrLeftW = 0.0f;
            size_t visStartOffsetInLeft = FindUtf8SuffixStartByWidth(leftStars, leftStars.size(), needLeftWidth, curWOrLeftW, MeasureSliceFn);

            size_t visStartChar = cursorChars - (leftCount - visStartOffsetInLeft);
            float cursorScreenX = textXBase + maxTextWidth;
            float visStartX = 0.0f;

            if (visStartChar == 0 && curWOrLeftW <= maxTextWidth) {
                cursorScreenX = textXBase + curWOrLeftW;
                visStartX = textXBase;
            }
            else {
                visStartX = cursorScreenX - curWOrLeftW;
            }

            size_t maxRightStars = (cursorScreenX < visClipMaxX)
                ? (static_cast<size_t>(std::ceil((visClipMaxX - cursorScreenX) / starWStep)) + INPUT_TEXT_PASSWORD_EXTRA_CHARS)
                : 0;
            size_t remainingBytes = text.size() - cursorByte;
            size_t afterCountCheck = (maxRightStars > 0 && remainingBytes > 0)
                ? Utf8CountCodepointsUpTo(std::string_view(text).substr(cursorByte), remainingBytes, maxRightStars + 1)
                : 0;
            bool reachedTextEnd = (cursorByte == text.size()) || (maxRightStars > 0 && afterCountCheck <= maxRightStars);
            size_t afterCount = std::min(afterCountCheck, maxRightStars);
            size_t visEndChar = cursorChars + afterCount;

            std::string visStars(visEndChar - visStartChar, '*');
            if (!visStars.empty() && visStartX < visClipMaxX) {
                size_t origSize = visStars.size();
                size_t visEndInStars = FindUtf8PrefixEndByWidth(visStars, 0, visClipMaxX - visStartX, MeasureSliceFn);
                if (visEndInStars < origSize) {
                    reachedTextEnd = false;
                }
                visEndChar = visStartChar + visEndInStars;
                visStars.resize(visEndInStars);
            }

            if (!isReadOnly) {
                g_Ctx.ImeDataPending.WantVisible = true;
                g_Ctx.ImeDataPending.InputPos = { cursorScreenX, textY };
                g_Ctx.ImeDataPending.InputLineHeight = size.y;
            }

            if (g_Ctx.InputSelectionStart != -1 && g_Ctx.InputSelectionEnd != -1 && g_Ctx.InputSelectionStart != g_Ctx.InputSelectionEnd) {
                size_t selMinByte = static_cast<size_t>(Utf8AlignPos(text, std::min(g_Ctx.InputSelectionStart, g_Ctx.InputSelectionEnd)));
                size_t selMaxByte = static_cast<size_t>(Utf8AlignPos(text, std::max(g_Ctx.InputSelectionStart, g_Ctx.InputSelectionEnd)));
                size_t selMinChar = static_cast<size_t>(Utf8CountCodepoints(text, selMinByte));
                size_t selMaxChar = selMinChar + static_cast<size_t>(Utf8CountCodepoints(std::string_view(text).substr(selMinByte, selMaxByte - selMinByte), selMaxByte - selMinByte));

                if (selMaxChar > visStartChar && selMinChar < visEndChar) {
                    float selStartX = visStartX;
                    if (selMinChar > visStartChar) {
                        selStartX = visStartX + MeasureTextSize(std::string_view(visStars).substr(0, selMinChar - visStartChar)).x;
                    }
                    float selEndX = visClipMaxX;
                    if (selMaxChar < visEndChar) {
                        selEndX = visStartX + MeasureTextSize(std::string_view(visStars).substr(0, selMaxChar - visStartChar)).x;
                    }
                    else if (reachedTextEnd && selMaxChar == visEndChar) {
                        selEndX = visStartX + MeasureTextSize(visStars).x;
                    }
                    if (selEndX > selStartX) {
                        GetWindowDrawList()->AddRectFilled({ selStartX, pos.y + g_Ctx.Style.InputTextSelectionPaddingY }, { selEndX - selStartX, size.y - g_Ctx.Style.InputTextSelectionPaddingY * 2.f }, GetColor(GuiCol_SliderGrab));
                    }
                }
            }

            if (!visStars.empty()) {
                Color textColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);
                GetWindowDrawList()->AddText({ visStartX, textY }, textColor, visStars);
            }

            uint64_t currentMS = static_cast<uint64_t>(g_Ctx.RealTimeSeconds * 1000.0);
            if ((currentMS / g_Ctx.Style.InputTextCursorBlinkIntervalMS) % 2 == 0) {
                Color cursorColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);
                GetWindowDrawList()->AddRectFilled({ cursorScreenX, textY }, { g_Ctx.Style.InputTextCursorWidth, size.y - g_Ctx.Style.InputTextSelectionPaddingY * 2.f }, cursorColor);
            }

            PopClipRect();
            return valueChanged;
        }

        std::string_view sv(text);
        size_t visStartByte = 0;
        size_t visEndByte = 0;
        float visStartX = textXBase;
        float cursorScreenX = textXBase;

        if (!isActive) {
            visStartByte = 0;
            visStartX = textXBase;
            visEndByte = (visStartX < visClipMaxX) ? FindUtf8PrefixEndByWidth(sv, 0, visClipMaxX - visStartX, MeasureSliceFn) : 0;
        }
        else {
            size_t cursorByte = static_cast<size_t>(Utf8AlignPos(sv, g_Ctx.InputCursorPos));
            float needLeftWidth = std::max(maxTextWidth, (textXBase + maxTextWidth) - visClipMinX);
            float curWOrLeftW = 0.0f;
            visStartByte = FindUtf8SuffixStartByWidth(sv, cursorByte, needLeftWidth, curWOrLeftW, MeasureSliceFn);

            if (visStartByte == 0 && curWOrLeftW <= maxTextWidth) {
                cursorScreenX = textXBase + curWOrLeftW;
                visStartX = textXBase;
            }
            else {
                cursorScreenX = textXBase + maxTextWidth;
                visStartX = cursorScreenX - curWOrLeftW;
            }

            if (cursorScreenX < visClipMaxX) {
                visEndByte = FindUtf8PrefixEndByWidth(sv, cursorByte, visClipMaxX - cursorScreenX, MeasureSliceFn);
            }
            else {
                visEndByte = cursorByte;
            }

            if (!isReadOnly) {
                g_Ctx.ImeDataPending.WantVisible = true;
                g_Ctx.ImeDataPending.InputPos = { cursorScreenX, textY };
                g_Ctx.ImeDataPending.InputLineHeight = size.y;
            }

            if (g_Ctx.InputSelectionStart != -1 && g_Ctx.InputSelectionEnd != -1 && g_Ctx.InputSelectionStart != g_Ctx.InputSelectionEnd) {
                size_t selMinByte = static_cast<size_t>(Utf8AlignPos(sv, std::min(g_Ctx.InputSelectionStart, g_Ctx.InputSelectionEnd)));
                size_t selMaxByte = static_cast<size_t>(Utf8AlignPos(sv, std::max(g_Ctx.InputSelectionStart, g_Ctx.InputSelectionEnd)));
                if (selMaxByte > visStartByte && selMinByte < visEndByte) {
                    float selStartX = visStartX;
                    if (selMinByte > visStartByte) {
                        selStartX = visStartX + MeasureTextSize(sv.substr(visStartByte, selMinByte - visStartByte)).x;
                    }
                    float selEndX = visClipMaxX;
                    if (selMaxByte < visEndByte) {
                        selEndX = visStartX + MeasureTextSize(sv.substr(visStartByte, selMaxByte - visStartByte)).x;
                    }
                    else if (visEndByte == sv.size()) {
                        selEndX = visStartX + MeasureTextSize(sv.substr(visStartByte, visEndByte - visStartByte)).x;
                    }
                    if (selEndX > selStartX) {
                        GetWindowDrawList()->AddRectFilled({ selStartX, pos.y + g_Ctx.Style.InputTextSelectionPaddingY }, { selEndX - selStartX, size.y - g_Ctx.Style.InputTextSelectionPaddingY * 2.f }, GetColor(GuiCol_SliderGrab));
                    }
                }
            }
        }

        if (visEndByte > visStartByte) {
            Color textColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);
            GetWindowDrawList()->AddText({ visStartX, textY }, textColor, sv.substr(visStartByte, visEndByte - visStartByte));
        }

        if (isActive) {
            uint64_t currentMS = static_cast<uint64_t>(g_Ctx.RealTimeSeconds * 1000.0);

            if ((currentMS / g_Ctx.Style.InputTextCursorBlinkIntervalMS) % 2 == 0) {
                Color cursorColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);
                GetWindowDrawList()->AddRectFilled({ cursorScreenX, textY }, { g_Ctx.Style.InputTextCursorWidth, size.y - g_Ctx.Style.InputTextSelectionPaddingY * 2.f }, cursorColor);
            }
        }
        PopClipRect();

        return valueChanged;
    }

    inline bool BeginMenuBar() {
        g_Ctx.MenuBarStack++;
        if (!g_Ctx.CurrentWindow || !(g_Ctx.CurrentWindowFlags & ShadowWindowFlags_MenuBar)) {
            g_Ctx.MenuStateStack.push_back({ false });
            return false;
        }

        // 暂时弹出 Begin 压入的内容区专属剪裁区域，回到受主窗口保护的层级，防止菜单栏被误切
        PopClipRect();

        g_Ctx.BackupMenuBarCursor = g_Ctx.Cursor;
        g_Ctx.BackupMenuBarLastItemMaxX = g_Ctx.LastItemMaxX;
        g_Ctx.BackupMenuBarClipMin = g_Ctx.ClipMin;
        g_Ctx.BackupMenuBarClipMax = g_Ctx.ClipMax;
        g_Ctx.BackupMenuBarClippingEnabled = g_Ctx.ClippingEnabled;

        float titleBarHeight = (g_Ctx.CurrentWindowFlags & ShadowWindowFlags_NoTitleBar) ? 0.f : std::max(g_Ctx.Style.TitleBarMinHeight, g_Ctx.ItemHeight + g_Ctx.Style.TitleBarPaddingY);

        // 与 Dear ImGui 一致：菜单栏高度等于 ItemHeight，菜单项本身占满菜单栏高度
        float menuBarHeight = g_Ctx.ItemHeight;
        float menuBarInsetX = std::max(GetEffectiveWindowPaddingX(), CalcRoundedCornerInsetAtOffset(g_Ctx.CurrentWindowRounding, titleBarHeight));

        SetCursorScreenPos({ g_Ctx.WindowPos.x + menuBarInsetX, g_Ctx.WindowPos.y + titleBarHeight });
        g_Ctx.LastItemMaxX = g_Ctx.Cursor.x;

        PushClipRect({ g_Ctx.WindowPos.x + menuBarInsetX, g_Ctx.WindowPos.y + titleBarHeight }, { std::max(g_Ctx.WindowPos.x + menuBarInsetX, g_Ctx.WindowPos.x + g_Ctx.WindowSize.x - menuBarInsetX), g_Ctx.WindowPos.y + titleBarHeight + menuBarHeight });

        g_Ctx.MenuStateStack.push_back({ true });
        return true;
    }

    inline void EndMenuBar() {
        if (g_Ctx.MenuStateStack.empty()) return;
        MenuState state = g_Ctx.MenuStateStack.back();
        g_Ctx.MenuStateStack.pop_back();

        if (state.IsOpen) {
            PopClipRect();
            SetCursorScreenPos(g_Ctx.BackupMenuBarCursor);
            g_Ctx.LastItemMaxX = g_Ctx.BackupMenuBarLastItemMaxX;

            // 菜单栏绘制完毕，重新压入内容区专属剪裁区域，继续保护下方滚动内容
            Vec2 contentClipMin, contentClipMax;
            GetWindowContentClipRect(contentClipMin, contentClipMax);
            PushClipRect(contentClipMin, contentClipMax);
        }
        g_Ctx.MenuBarStack--;
    }

    inline bool BeginMenu(std::string_view name, bool enabled = true) {
        g_Ctx.MenuStack++;
        std::string_view display; size_t id; ParseLabel(name, display, id);

        bool in_menubar = (g_Ctx.MenuBarStack > 0 && g_Ctx.MenuStack == 1);
        float textWidth = MeasureTextSize(display).x;
        float paddingX = g_Ctx.Style.FramePadding.x * 2.f;
        float arrowSize = g_Ctx.ItemHeight * g_Ctx.Style.MenuArrowSizeRatio;

        float minWidth;
        Vec2 itemSize;
        if (in_menubar) {
            minWidth = textWidth + paddingX;
            itemSize = { minWidth, g_Ctx.ItemHeight };
        }
        else {
            minWidth = textWidth + paddingX + arrowSize + g_Ctx.Style.MenuArrowSpacing;
            float availableWidth = g_Ctx.WindowSize.x - GetEffectiveWindowPaddingX() * 2.f;
            itemSize = { std::max(minWidth, availableWidth), g_Ctx.ItemHeight };
        }

        bool disabled = IsDisabled() || !enabled;

        Vec2 pos;
        if (in_menubar) {
            pos = { g_Ctx.LastItemMaxX, g_Ctx.Cursor.y };
            SetCursorScreenPos(pos);
        }
        else {
            pos = g_Ctx.Cursor;
        }

        bool hovered = !disabled && IsMouseHovering(pos, itemSize);
        if (hovered && !in_menubar) {
            while (g_Ctx.ActivePopups.size() > g_Ctx.PopupStack.size()) {
                g_Ctx.ActivePopups.pop_back();
            }
        }
        if (hovered && g_Ctx.MouseDown) g_Ctx.ActiveId = id;

        bool clicked = hovered && g_Ctx.MouseClicked;
        bool is_open = IsPopupOpen(id);

        if (hovered && !is_open) {
            if (clicked || (in_menubar && g_Ctx.MenuBarClickedThisFrame)) {
                if (in_menubar) {
                    g_Ctx.ActivePopups.clear();
                    g_Ctx.MenuBarClickedThisFrame = true;
                }
                OpenPopup(id);
                is_open = true;
            }
            else if (!in_menubar) {
                OpenPopup(id);
                is_open = true;
            }
        }

        Color textColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);
        Color bgColor = is_open ? GetColor(GuiCol_FrameBgHovered) : (hovered ? GetColor(GuiCol_FrameBgHovered) : GetColor(GuiCol_Transparent));

        if (bgColor.a > 0.0f) {
            if (!in_menubar && g_Ctx.InPopup && !g_Ctx.PopupStack.empty()) {
                g_Ctx.PopupStack.back().RightAlignCmds.push_back({ GetWindowDrawList()->GetCmdBuffer().size(), RightAlignCmdType::RectBackground, pos.x + itemSize.x, GetEffectiveWindowPaddingX() });
            }
            GetWindowDrawList()->AddRectFilled(pos, itemSize, bgColor, g_Ctx.Style.FrameRounding);
        }

        GetWindowDrawList()->AddText({ pos.x + g_Ctx.Style.FramePadding.x, pos.y + g_Ctx.Style.FramePadding.y }, textColor, display);

        if (!in_menubar) {
            float centerY = pos.y + itemSize.y * 0.5f;
            float arrowX = pos.x + itemSize.x - arrowSize - g_Ctx.Style.FramePadding.x;
            Vec2 p1 = { arrowX + arrowSize * 0.25f, centerY - arrowSize * 0.5f };
            Vec2 p2 = { arrowX + arrowSize * 0.75f, centerY };
            Vec2 p3 = { arrowX + arrowSize * 0.25f, centerY + arrowSize * 0.5f };
            Color triCol = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);
            if (g_Ctx.InPopup && !g_Ctx.PopupStack.empty()) {
                g_Ctx.PopupStack.back().RightAlignCmds.push_back({ GetWindowDrawList()->GetCmdBuffer().size(), RightAlignCmdType::TriangleArrow, pos.x + itemSize.x, GetEffectiveWindowPaddingX() });
            }
            GetWindowDrawList()->AddTriangleFilled(p1, p2, p3, triCol);
        }

        if (in_menubar) {
            g_Ctx.LastItemMaxX = pos.x + itemSize.x;
            SetLastItemInfo(pos, { pos.x + itemSize.x, pos.y + itemSize.y }, id, disabled);
        }
        else {
            SetLastItemInfo(pos, { pos.x + itemSize.x, pos.y + itemSize.y }, id, disabled);
            g_Ctx.LastItemMaxX = pos.x + itemSize.x;
            if (g_Ctx.InPopup && !g_Ctx.InTooltip && !g_Ctx.PopupStack.empty()) {
                g_Ctx.PopupStack.back().PopupMaxX = std::max(g_Ctx.PopupStack.back().PopupMaxX, pos.x + minWidth);
            }
            SetCursorPosY(GetCursorPosY() + itemSize.y);
            SetCursorPosX(g_Ctx.IndentX);
        }

        bool popup_ret = false;
        if (is_open) {
            if (in_menubar) {
                SetNextWindowPos({ pos.x, pos.y + itemSize.y });
            }
            else {
                SetNextWindowPos({ pos.x + itemSize.x, pos.y });
            }
            PushStyleVar(GuiStyleVar_WindowPadding, { g_Ctx.Style.FramePadding.x, g_Ctx.Style.FramePadding.y });
            popup_ret = BeginPopup(name, ShadowWindowFlags_NoMove | ShadowWindowFlags_NoTitleBar | ShadowWindowFlags_NoScrollbar | ShadowWindowFlags_NoResize);

            if (!popup_ret) {
                PopStyleVar();
                is_open = false;
            }
        }

        g_Ctx.MenuStateStack.push_back({ popup_ret });
        return popup_ret;
    }

    inline void EndMenu() {
        if (g_Ctx.MenuStateStack.empty()) return;
        MenuState state = g_Ctx.MenuStateStack.back();
        g_Ctx.MenuStateStack.pop_back();

        if (state.IsOpen) {
            EndPopup();
            PopStyleVar();
        }
        g_Ctx.MenuStack--;
    }

    inline bool MenuItem(std::string_view name, std::string_view shortcut = "", bool* p_selected = nullptr, bool enabled = true) {
        std::string_view display; size_t id; ParseLabel(name, display, id);

        bool in_menubar = (g_Ctx.MenuBarStack > 0 && g_Ctx.MenuStack == 0);

        float textWidth = MeasureTextSize(display).x;
        float shortcutWidth = shortcut.empty() ? 0.f : MeasureTextSize(shortcut).x;
        float paddingX = g_Ctx.Style.FramePadding.x * 2.f;

        float minWidth;
        Vec2 itemSize;
        if (in_menubar) {
            minWidth = textWidth + paddingX;
            itemSize = { minWidth, g_Ctx.ItemHeight };
        }
        else {
            minWidth = textWidth + (shortcutWidth > 0.f ? shortcutWidth + g_Ctx.Style.MenuShortcutSpacing : 0.f) + paddingX;
            float availableWidth = g_Ctx.WindowSize.x - GetEffectiveWindowPaddingX() * 2.f;
            itemSize = { std::max(minWidth, availableWidth), g_Ctx.ItemHeight };
        }

        bool disabled = IsDisabled() || !enabled;

        Vec2 pos;
        if (in_menubar) {
            pos = { g_Ctx.LastItemMaxX, g_Ctx.Cursor.y };
            SetCursorScreenPos(pos);
        }
        else {
            pos = g_Ctx.Cursor;
        }

        bool hovered = !disabled && IsMouseHovering(pos, itemSize);
        if (hovered && !in_menubar) {
            while (g_Ctx.ActivePopups.size() > g_Ctx.PopupStack.size()) {
                g_Ctx.ActivePopups.pop_back();
            }
        }
        if (hovered && g_Ctx.MouseDown) g_Ctx.ActiveId = id;

        bool clicked = hovered && g_Ctx.MouseClicked;
        bool selected = p_selected ? *p_selected : false;

        if (clicked) {
            if (p_selected) *p_selected = !*p_selected;
            g_Ctx.ActivePopups.clear();
            g_Ctx.MenuBarClickedThisFrame = false;
            g_Ctx.MouseClicked = false;
        }

        Color textColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);
        Color bgColor = (hovered || selected) ? GetColor(GuiCol_FrameBgHovered) : GetColor(GuiCol_Transparent);

        if (bgColor.a > 0.0f) {
            if (!in_menubar && g_Ctx.InPopup && !g_Ctx.PopupStack.empty()) {
                g_Ctx.PopupStack.back().RightAlignCmds.push_back({ GetWindowDrawList()->GetCmdBuffer().size(), RightAlignCmdType::RectBackground, pos.x + itemSize.x, GetEffectiveWindowPaddingX() });
            }
            GetWindowDrawList()->AddRectFilled(pos, itemSize, bgColor, g_Ctx.Style.FrameRounding);
        }

        GetWindowDrawList()->AddText({ pos.x + g_Ctx.Style.FramePadding.x, pos.y + g_Ctx.Style.FramePadding.y }, textColor, display);

        if (!shortcut.empty() && !in_menubar) {
            Color shortcutColor = GetColor(GuiCol_TextDisabled);
            if (g_Ctx.InPopup && !g_Ctx.PopupStack.empty()) {
                g_Ctx.PopupStack.back().RightAlignCmds.push_back({ GetWindowDrawList()->GetCmdBuffer().size(), RightAlignCmdType::TextShortcut, pos.x + itemSize.x, GetEffectiveWindowPaddingX() });
            }
            GetWindowDrawList()->AddText({ pos.x + itemSize.x - shortcutWidth - g_Ctx.Style.FramePadding.x, pos.y + g_Ctx.Style.FramePadding.y }, shortcutColor, shortcut);
        }

        if (in_menubar) {
            g_Ctx.LastItemMaxX = pos.x + itemSize.x;
            SetLastItemInfo(pos, { pos.x + itemSize.x, pos.y + itemSize.y }, id, disabled);
        }
        else {
            SetLastItemInfo(pos, { pos.x + itemSize.x, pos.y + itemSize.y }, id, disabled);
            g_Ctx.LastItemMaxX = pos.x + itemSize.x;
            if (g_Ctx.InPopup && !g_Ctx.InTooltip && !g_Ctx.PopupStack.empty()) {
                g_Ctx.PopupStack.back().PopupMaxX = std::max(g_Ctx.PopupStack.back().PopupMaxX, pos.x + minWidth);
            }
            SetCursorPosY(GetCursorPosY() + itemSize.y);
            SetCursorPosX(g_Ctx.IndentX);
        }

        return clicked;
    }

    inline void CheckAndDrawErrors() {
        std::string errorMsg;
        if (g_Ctx.BeginStack > 0) errorMsg = std::format("ERROR: Begin() called {} time(s) without matching End()!", g_Ctx.BeginStack);
        else if (g_Ctx.BeginStack < 0) errorMsg = std::format("ERROR: End() called {} time(s) without matching Begin()!", -g_Ctx.BeginStack);
        else if (g_Ctx.PopupStack.size() > 0) errorMsg = std::format("ERROR: BeginPopup() called {} time(s) without matching EndPopup()!", g_Ctx.PopupStack.size());
        else if (g_Ctx.TabBarStack > 0) errorMsg = std::format("ERROR: BeginTabBar() called {} time(s) without matching EndTabBar()!", g_Ctx.TabBarStack);
        else if (g_Ctx.TabBarStack < 0) errorMsg = std::format("ERROR: EndTabBar() called {} time(s) without matching BeginTabBar()!", -g_Ctx.TabBarStack);
        else if (g_Ctx.TabItemStack > 0) errorMsg = std::format("ERROR: BeginTabItem() called {} time(s) without matching EndTabItem()!", g_Ctx.TabItemStack);
        else if (g_Ctx.TabItemStack < 0) errorMsg = std::format("ERROR: EndTabItem() called {} time(s) without matching BeginTabItem()!", -g_Ctx.TabItemStack);
        else if (g_Ctx.TreeNodeStack > 0) errorMsg = std::format("ERROR: TreeNode() called {} time(s) without matching TreePop()!", g_Ctx.TreeNodeStack);
        else if (g_Ctx.TreeNodeStack < 0) errorMsg = std::format("ERROR: TreePop() called {} time(s) without matching TreeNode()!", -g_Ctx.TreeNodeStack);
        else if (g_Ctx.ListBoxStack > 0) errorMsg = std::format("ERROR: BeginListBox() called {} time(s) without matching EndListBox()!", g_Ctx.ListBoxStack);
        else if (g_Ctx.ListBoxStack < 0) errorMsg = std::format("ERROR: EndListBox() called {} time(s) without matching BeginListBox()!", -g_Ctx.ListBoxStack);
        else if (g_Ctx.MenuBarStack > 0) errorMsg = std::format("ERROR: BeginMenuBar() called {} time(s) without matching EndMenuBar()!", g_Ctx.MenuBarStack);
        else if (g_Ctx.MenuBarStack < 0) errorMsg = std::format("ERROR: EndMenuBar() called {} time(s) without matching BeginMenuBar()!", -g_Ctx.MenuBarStack);
        else if (g_Ctx.MenuStack > 0) errorMsg = std::format("ERROR: BeginMenu() called {} time(s) without matching EndMenu()!", g_Ctx.MenuStack);
        else if (g_Ctx.MenuStack < 0) errorMsg = std::format("ERROR: EndMenu() called {} time(s) without matching BeginMenu()!", -g_Ctx.MenuStack);
        else if (g_Ctx.FontStack.size() > 0) errorMsg = std::format("ERROR: PushFont() called {} time(s) without matching PopFont()!", g_Ctx.FontStack.size());
        else if (g_Ctx.TextureStack.size() > 0) errorMsg = std::format("ERROR: PushTexture() called {} time(s) without matching PopTexture()!", g_Ctx.TextureStack.size());
        else if (g_Ctx.TextOutlineStack.size() > 0) errorMsg = std::format("ERROR: PushTextOutline() called {} time(s) without matching PopTextOutline()!", g_Ctx.TextOutlineStack.size());
        else if (g_Ctx.TextPixelSnapStack.size() > 0) errorMsg = std::format("ERROR: PushTextPixelSnap() called {} time(s) without matching PopTextPixelSnap()!", g_Ctx.TextPixelSnapStack.size());
        else if (g_Ctx.ClipStack.size() > 0) errorMsg = std::format("ERROR: PushClipRect() called {} time(s) without matching PopClipRect()!", g_Ctx.ClipStack.size());
        else if (g_Ctx.DisabledStack.size() > 0) errorMsg = std::format("ERROR: BeginDisabled() called {} time(s) without matching EndDisabled()!", g_Ctx.DisabledStack.size());
        else if (g_Ctx.TextWrapPosStack.size() > 0) errorMsg = std::format("ERROR: PushTextWrapPos() called {} time(s) without matching PopTextWrapPos()!", g_Ctx.TextWrapPosStack.size());
        else if (g_Ctx.StyleVarStack.size() > 0) errorMsg = std::format("ERROR: PushStyleVar() called {} time(s) without matching PopStyleVar()!", g_Ctx.StyleVarStack.size());
        else if (g_Ctx.StyleColorStack.size() > 0) errorMsg = std::format("ERROR: PushStyleColor() called {} time(s) without matching PopStyleColor()!", g_Ctx.StyleColorStack.size());
        else if (g_Ctx.GammaStack.size() > 0) errorMsg = std::format("ERROR: PushGamma() called {} time(s) without matching PopGamma()!", g_Ctx.GammaStack.size());
        else if (g_Ctx.InTooltip) errorMsg = "ERROR: BeginTooltip() called without matching EndTooltip()!";

        if (!errorMsg.empty()) {
            GetWindowDrawList()->AddText(g_Ctx.DefaultFont, 1.0f, GetColor(GuiCol_TextShadow), GetColor(GuiCol_TextOutline), { 5.f, 5.f }, GetColor(GuiCol_ErrorText), errorMsg);
        }
    }

    inline void TextColored(Color color, std::string_view text, Vec2 size_arg = { 0.f, 0.f }) {
        if (!g_Ctx.InActiveTab) return;

        float itemHeight = size_arg.y > 0.f ? size_arg.y : g_Ctx.ItemHeight;
        bool disabled = IsDisabled();
        Vec2 pos = g_Ctx.Cursor;

        if (IsItemVerticallyClipped(itemHeight)) {
            float itemWidth = size_arg.x > 0.f ? size_arg.x : 0.f;
            Vec2 min = pos;
            Vec2 max = { pos.x + itemWidth, pos.y + itemHeight };
            ItemSize(min, max);
            ItemAdd(min, max, ++g_Ctx.WidgetCount, disabled);
            return;
        }

        Vec2 size = MeasureTextSize(text);
        float itemWidth = size_arg.x > 0.f ? size_arg.x : size.x;

        Vec2 min = pos;
        Vec2 max = { pos.x + itemWidth, pos.y + itemHeight };

        ItemSize(min, max);
        if (!ItemAdd(min, max, ++g_Ctx.WidgetCount, disabled)) {
            return;
        }

        Color drawColor = GetColor(color);

        GetWindowDrawList()->AddText({ pos.x, pos.y + g_Ctx.Style.FramePadding.y + (itemHeight - g_Ctx.ItemHeight) * 0.5f }, drawColor, text);
    }

    inline void TextWrapped(Color color, std::string_view text, Vec2 size_arg = { 0.f, 0.f }) {
        if (!g_Ctx.InActiveTab) return;

        bool disabled = IsDisabled();
        if (size_arg.y > 0.f && IsItemVerticallyClipped(size_arg.y)) {
            Vec2 pos = g_Ctx.Cursor;
            Vec2 min = pos;
            Vec2 max = { pos.x + (size_arg.x > 0.f ? size_arg.x : 0.f), pos.y + size_arg.y };
            ItemSize(min, max);
            ItemAdd(min, max, ++g_Ctx.WidgetCount, disabled);
            return;
        }

        Color drawColor = GetColor(color);

        float wrapMaxX = g_Ctx.WindowPos.x + g_Ctx.WindowSize.x - GetRightMargin();
        if (g_Ctx.ClippingEnabled) {
            wrapMaxX = std::min(wrapMaxX, g_Ctx.ClipMax.x);
        }

        if (!g_Ctx.TextWrapPosStack.empty()) {
            wrapMaxX = g_Ctx.TextWrapPosStack.back();
        }

        float maxLineWidth = wrapMaxX - g_Ctx.Cursor.x;
        if (size_arg.x > 0.f) maxLineWidth = size_arg.x;
        if (maxLineWidth <= 1.0f) maxLineWidth = 1.0f;

        float startY = g_Ctx.Cursor.y;
        float maxLineX = g_Ctx.Cursor.x;

        size_t lineStart = 0;
        size_t lineEnd = 0;
        float currentLineWidth = 0.f;

        auto MeasureSliceFn = [](std::string_view sv) -> Vec2 {
            return MeasureTextSize(sv);
            };

        auto FlushLine = [&](bool addSpacing) {
            if (lineEnd > lineStart) {
                std::string_view lineView = text.substr(lineStart, lineEnd - lineStart);
                if (IsRectVisible(g_Ctx.Cursor, { currentLineWidth, g_Ctx.ItemHeight })) {
                    GetWindowDrawList()->AddText({ g_Ctx.Cursor.x, g_Ctx.Cursor.y + g_Ctx.Style.FramePadding.y }, drawColor, lineView);
                }
                maxLineX = std::max(maxLineX, g_Ctx.Cursor.x + currentLineWidth);
            }
            if (addSpacing) {
                SetCursorPosY(GetCursorPosY() + g_Ctx.ItemHeight + g_Ctx.Style.ItemSpacing.y);
                SetCursorPosX(g_Ctx.IndentX);
            }
            lineStart = lineEnd;
            currentLineWidth = 0.f;
            };

        size_t i = 0;
        const size_t len = text.size();

        while (i < len) {
            if (text[i] == '\n') {
                FlushLine(true);
                i++;
                lineStart = i;
                lineEnd = i;
                continue;
            }

            size_t wordStart = i;
            bool isSpace = (text[i] == ' ');
            if (isSpace) {
                while (i < len && text[i] == ' ') {
                    i++;
                }
            }
            else {
                while (i < len && text[i] != ' ' && text[i] != '\n') {
                    i++;
                }
            }

            std::string_view token = text.substr(wordStart, i - wordStart);
            float tokenWidth = MeasureTextSize(token).x;

            if (isSpace) {
                if (currentLineWidth + tokenWidth <= maxLineWidth) {
                    lineEnd = i;
                    currentLineWidth += tokenWidth;
                }
                else {
                    FlushLine(true);
                    lineStart = i;
                    lineEnd = i;
                }
            }
            else {
                if (currentLineWidth + tokenWidth <= maxLineWidth) {
                    lineEnd = i;
                    currentLineWidth += tokenWidth;
                }
                else {
                    if (lineEnd > lineStart) {
                        FlushLine(true);
                        lineStart = wordStart;
                        lineEnd = wordStart;
                    }

                    if (tokenWidth <= maxLineWidth) {
                        lineEnd = i;
                        currentLineWidth = tokenWidth;
                    }
                    else {
                        size_t pos = wordStart;
                        float remWidth = tokenWidth;
                        while (pos < i) {
                            std::string_view rem = text.substr(pos, i - pos);
                            if (pos > wordStart) {
                                remWidth = MeasureTextSize(rem).x;
                            }
                            if (remWidth <= maxLineWidth) {
                                lineStart = pos;
                                lineEnd = i;
                                currentLineWidth = remWidth;
                                break;
                            }

                            size_t relEnd = FindUtf8PrefixEndByWidth(rem, 0, maxLineWidth, MeasureSliceFn);
                            float sliceWidth = MeasureTextSize(rem.substr(0, relEnd)).x;
                            if (sliceWidth > maxLineWidth && relEnd > 0) {
                                size_t prevEnd = static_cast<size_t>(Utf8PrevCharPos(rem, static_cast<int>(relEnd)));
                                if (prevEnd > 0) {
                                    relEnd = prevEnd;
                                    sliceWidth = MeasureTextSize(rem.substr(0, relEnd)).x;
                                }
                            }
                            if (relEnd == 0) {
                                relEnd = static_cast<size_t>(Utf8NextCharPos(rem, 0));
                                sliceWidth = MeasureTextSize(rem.substr(0, relEnd)).x;
                            }

                            lineStart = pos;
                            lineEnd = pos + relEnd;
                            currentLineWidth = sliceWidth;
                            pos = lineEnd;
                            if (pos < i) {
                                FlushLine(true);
                                lineStart = pos;
                                lineEnd = pos;
                            }
                        }
                    }
                }
            }
        }

        if (lineEnd > lineStart) {
            FlushLine(false);
            SetCursorPosY(GetCursorPosY() + g_Ctx.ItemHeight + g_Ctx.Style.ItemSpacing.y);
        }

        float finalY = g_Ctx.Cursor.y - g_Ctx.Style.ItemSpacing.y;
        float blockHeight = finalY - startY;
        if (size_arg.y > 0.f && size_arg.y > blockHeight) {
            g_Ctx.Cursor.y += (size_arg.y - blockHeight);
            finalY = startY + size_arg.y;
        }

        SetLastItemInfo({ g_Ctx.WindowPos.x + GetEffectiveWindowPaddingX() + g_Ctx.IndentX, startY }, { maxLineX, finalY }, ++g_Ctx.WidgetCount, disabled);
        g_Ctx.LastItemMaxX = maxLineX;
        if (g_Ctx.InPopup && !g_Ctx.InTooltip && !g_Ctx.PopupStack.empty()) {
            g_Ctx.PopupStack.back().PopupMaxX = std::max(g_Ctx.PopupStack.back().PopupMaxX, maxLineX);
        }
        SetCursorPosX(g_Ctx.IndentX);
    }

    inline void Separator(Vec2 size_arg = { 0.f, 0.f }) {
        if (!g_Ctx.InActiveTab) return;

        float itemHeight = size_arg.y > 0.f ? size_arg.y : g_Ctx.Style.SeparatorHeight;
        float x1 = g_Ctx.Cursor.x;
        float y = g_Ctx.Cursor.y + itemHeight * 0.5f;
        float x2 = size_arg.x > 0.f ? (g_Ctx.Cursor.x + size_arg.x) : (g_Ctx.WindowPos.x + g_Ctx.WindowSize.x - GetRightMargin());

        Vec2 min = { x1, g_Ctx.Cursor.y };
        Vec2 max = { x2, g_Ctx.Cursor.y + itemHeight };

        ItemSize(min, max, size_arg.x > 0.f);
        if (size_arg.x > 0.f) {
            g_Ctx.LastItemMaxX = std::max(g_Ctx.LastItemMaxX, x2);
        }

        if (ItemAdd(min, max, ++g_Ctx.WidgetCount, false)) {
            GetWindowDrawList()->AddLine({ x1, y }, { x2, y }, GetColor(GuiCol_Separator), g_Ctx.Style.SeparatorThickness);
        }
    }

    inline void Dummy(Vec2 size) {
        if (!g_Ctx.InActiveTab) return;

        Vec2 min = g_Ctx.Cursor;
        Vec2 max = { g_Ctx.Cursor.x + size.x, g_Ctx.Cursor.y + size.y };

        ItemSize(min, max);
        ItemAdd(min, max, ++g_Ctx.WidgetCount, false);
    }

    inline void Text(std::string_view text, Vec2 size_arg = { 0.f, 0.f }) {
        if (!g_Ctx.InActiveTab) return;

        float itemHeight = size_arg.y > 0.f ? size_arg.y : g_Ctx.ItemHeight;
        bool disabled = IsDisabled();
        Vec2 pos = g_Ctx.Cursor;

        if (IsItemVerticallyClipped(itemHeight)) {
            float itemWidth = size_arg.x > 0.f ? size_arg.x : 0.f;
            Vec2 min = pos;
            Vec2 max = { pos.x + itemWidth, pos.y + itemHeight };
            ItemSize(min, max);
            ItemAdd(min, max, ++g_Ctx.WidgetCount, disabled);
            return;
        }

        Vec2 size = MeasureTextSize(text);
        float itemWidth = size_arg.x > 0.f ? size_arg.x : size.x;

        Vec2 min = pos;
        Vec2 max = { pos.x + itemWidth, pos.y + itemHeight };

        ItemSize(min, max);
        if (!ItemAdd(min, max, ++g_Ctx.WidgetCount, disabled)) {
            return;
        }

        Color drawColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);

        GetWindowDrawList()->AddText({ pos.x, pos.y + g_Ctx.Style.FramePadding.y + (itemHeight - g_Ctx.ItemHeight) * 0.5f }, drawColor, text);
    }

    inline void TextDisabled(std::string_view text, Vec2 size_arg = { 0.f, 0.f }) {
        if (!g_Ctx.InActiveTab) return;

        float itemHeight = size_arg.y > 0.f ? size_arg.y : g_Ctx.ItemHeight;
        Vec2 pos = g_Ctx.Cursor;

        if (IsItemVerticallyClipped(itemHeight)) {
            float itemWidth = size_arg.x > 0.f ? size_arg.x : 0.f;
            Vec2 min = pos;
            Vec2 max = { pos.x + itemWidth, pos.y + itemHeight };
            ItemSize(min, max);
            ItemAdd(min, max, ++g_Ctx.WidgetCount, true);
            return;
        }

        Vec2 size = MeasureTextSize(text);
        float itemWidth = size_arg.x > 0.f ? size_arg.x : size.x;

        Vec2 min = pos;
        Vec2 max = { pos.x + itemWidth, pos.y + itemHeight };

        ItemSize(min, max);
        if (!ItemAdd(min, max, ++g_Ctx.WidgetCount, true)) {
            return;
        }

        Color drawColor = GetColor(GuiCol_TextDisabled);
        GetWindowDrawList()->AddText({ pos.x, pos.y + g_Ctx.Style.FramePadding.y + (itemHeight - g_Ctx.ItemHeight) * 0.5f }, drawColor, text);
    }

    inline void NewFrame() {
        // 高精度时钟接管长按连发脉冲触发
        if (g_Ctx.Style.KeyRepeatRate > 0.0f) {
            for (int vk = 0; vk < ShadowKey_COUNT; ++vk) {
                if (g_Ctx.KeyStates[vk]) {
                    double t = g_Ctx.RealTimeSeconds - g_Ctx.KeyPressTime[vk];
                    double t_prev = t - g_Ctx.DeltaTime;
                    if (t >= g_Ctx.Style.KeyRepeatDelay) {
                        int count_curr = static_cast<int>((t - g_Ctx.Style.KeyRepeatDelay) / g_Ctx.Style.KeyRepeatRate);
                        int count_prev = (t_prev >= g_Ctx.Style.KeyRepeatDelay) ? static_cast<int>((t_prev - g_Ctx.Style.KeyRepeatDelay) / g_Ctx.Style.KeyRepeatRate) : -1;
                        if (count_curr > count_prev) {
                            g_Ctx.KeyPressed[vk] = true;
                        }
                    }
                }
            }
        }

        uint64_t currentMS = static_cast<uint64_t>(g_Ctx.RealTimeSeconds * 1000.0);

        if (!g_Ctx.StyleInitialized) {
            StyleColorsOcean();
            g_Ctx.StyleInitialized = true;
        }

        g_Ctx.FrameCount++;
        g_Ctx.MouseCursor = ShadowMouseCursor_Arrow;

        if (!g_Ctx.MouseDown) {
            g_Ctx.IsDragging = false;
            g_Ctx.IsResizing = false;
            g_Ctx.IsDraggingScrollbar = false;
            g_Ctx.DraggingSliderId = 0;
            g_Ctx.DraggingTabId = 0;
            g_Ctx.DraggingTabBarId = 0;
            g_Ctx.DraggingTabDisplayInfo.id = 0;
            g_Ctx.DraggingTabBarScrollId = 0;
            g_Ctx.DraggingListBoxScrollId = 0;
            g_Ctx.ActiveDragWindowId = 0;
            g_Ctx.IsDraggingSV = false;
            g_Ctx.IsDraggingHue = false;
            g_Ctx.IsDraggingAlpha = false;
        }

        g_Ctx.ActiveIdPreviousFrame = g_Ctx.ActiveId;
        if (!g_Ctx.MouseDown && !g_Ctx.RightMouseDown && !g_Ctx.MiddleMouseDown && g_Ctx.ActiveInputId == 0 && g_Ctx.AssigningHotkey == nullptr && g_Ctx.DraggingSliderId == 0) {
            g_Ctx.ActiveId = 0;
        }

        g_Ctx.MouseClickedThisFrame = g_Ctx.MouseClicked;
        g_Ctx.RightMouseClickedThisFrame = g_Ctx.RightMouseClicked;
        g_Ctx.MiddleMouseClickedThisFrame = g_Ctx.MiddleMouseClicked;

        if (g_Ctx.MouseClicked && !g_Ctx.ActivePopups.empty()) {
            bool clickedInsideAny = false;
            for (int i = (int)g_Ctx.ActivePopups.size() - 1; i >= 0; --i) {
                size_t pid = g_Ctx.ActivePopups[i];
                auto itWin = g_Ctx.Windows.find(pid);
                if (itWin == g_Ctx.Windows.end()) continue;
                const auto& win = itWin->second;
                if (g_Ctx.MousePos.x >= win.Pos.x && g_Ctx.MousePos.x <= win.Pos.x + win.Size.x &&
                    g_Ctx.MousePos.y >= win.Pos.y && g_Ctx.MousePos.y <= win.Pos.y + win.Size.y) {
                    g_Ctx.ActivePopups.resize(i + 1);
                    clickedInsideAny = true;
                    break;
                }
            }
            if (!clickedInsideAny) {
                g_Ctx.ActivePopups.clear();
                g_Ctx.ActiveInputId = 0;
                g_Ctx.MouseClicked = false;
                g_Ctx.MenuBarClickedThisFrame = false;
            }
        }

        if (g_Ctx.ActivePopups.empty()) {
            g_Ctx.MenuBarClickedThisFrame = false;
        }

        for (auto& pair : g_Ctx.Windows) {
            pair.second.DrawList.Clear();
            if (!g_Ctx.MouseDown || (g_Ctx.FrameCount - pair.second.LastAccessedFrame > 1)) {
                pair.second.IsDragging = false;
                pair.second.IsResizing = false;
                pair.second.IsDraggingScrollbar = false;
            }
        }
        g_Ctx.TooltipDrawList.Clear();
        g_Ctx.BackgroundDrawList.Clear();
        g_Ctx.ForegroundDrawList.Clear();

        g_Ctx.HoveredWindowId = 0;
        g_Ctx.PopupStack.clear();

        bool popupActive = !g_Ctx.ActivePopups.empty();
        if (!popupActive) {
            for (auto it = g_Ctx.WindowDisplayOrder.rbegin(); it != g_Ctx.WindowDisplayOrder.rend(); ++it) {
                size_t id = *it;
                auto& win = g_Ctx.Windows[id];
                if (g_Ctx.FrameCount - win.LastAccessedFrame <= 1) {
                    if (!(win.CurrentWindowFlags & ShadowWindowFlags_NoMouseInputs)) {
                        if (g_Ctx.MousePos.x >= win.Pos.x && g_Ctx.MousePos.x <= win.Pos.x + win.Size.x &&
                            g_Ctx.MousePos.y >= win.Pos.y && g_Ctx.MousePos.y <= win.Pos.y + win.Size.y) {
                            g_Ctx.HoveredWindowId = id;
                            break;
                        }
                    }
                }
            }
        }

        g_Ctx.FontStack.clear();
        g_Ctx.TextureStack.clear();
        g_Ctx.TextOutlineStack.clear();
        g_Ctx.TextPixelSnapStack.clear();
        g_Ctx.GammaStack.clear();

        while (!g_Ctx.StyleVarStack.empty()) {
            PopStyleVar();
        }
        while (!g_Ctx.StyleColorStack.empty()) {
            PopStyleColor();
        }

        UpdateItemHeight();

        g_Ctx.InActiveTab = true;
        g_Ctx.BeginStack = 0;
        g_Ctx.TabBarStack = 0;
        g_Ctx.TabItemStack = 0;
        g_Ctx.TreeNodeStack = 0;
        g_Ctx.ListBoxStack = 0;
        g_Ctx.IDStack.clear();
        g_Ctx.MenuBarStack = 0;
        g_Ctx.MenuStack = 0;
        g_Ctx.MenuStateStack.clear();

        g_Ctx.TabBarHoverRects = std::move(g_Ctx.TabBarHoverRectsPending);
        g_Ctx.TabBarHoverRectsPending.clear();

        float dx = g_Ctx.MousePos.x - g_Ctx.MousePosPrev.x;
        float dy = g_Ctx.MousePos.y - g_Ctx.MousePosPrev.y;
        if (dx * dx + dy * dy > g_Ctx.Style.MouseStationaryMoveThreshold * g_Ctx.Style.MouseStationaryMoveThreshold) {
            g_Ctx.MouseStationaryStartTime = currentMS;
            g_Ctx.MouseIsStationary = false;
            g_Ctx.MousePosPrev = g_Ctx.MousePos;
        }
        else {
            if (currentMS - g_Ctx.MouseStationaryStartTime >= static_cast<uint64_t>(g_Ctx.Style.MouseStationaryTimeMS)) {
                g_Ctx.MouseIsStationary = true;
            }
        }

        g_Ctx.HoveredIdPreviousFrame = g_Ctx.HoveredIdCurrentFrame;
        g_Ctx.HoveredIdCurrentFrame = 0;
        g_Ctx.LastHoveredIdEval = 0;
        g_Ctx.WidgetCount = 0;

        g_Ctx.HoveredListBoxIdPreviousFrame = g_Ctx.HoveredListBoxIdCurrentFrame;
        g_Ctx.HoveredListBoxIdCurrentFrame = 0;

        if (currentMS > g_Ctx.SharedDelayExpirationTime) {
            g_Ctx.SharedDelayActive = false;
        }

        g_Ctx.SameLineActive = false;
        g_Ctx.ImeDataPending = {};
    }

    inline bool Begin(std::string_view name, ShadowWindowFlags flags = ShadowWindowFlags_None) {
        std::string_view display; size_t id;
        ParseLabel(name, display, id);

        auto& win = g_Ctx.Windows[id];
        bool isReopening = (win.Id != 0) && (g_Ctx.FrameCount - win.LastAccessedFrame > 1);
        if (win.Id == 0) {
            win.Id = id;
            win.Name = std::string(display);
            g_Ctx.WindowDisplayOrder.push_back(id);
            win.Pos = g_Ctx.WindowPos;
            win.Size = g_Ctx.WindowSize;
            win.CurrentWindowFlags = flags;
        }
        else if (isReopening) {
            auto it = std::find(g_Ctx.WindowDisplayOrder.begin(), g_Ctx.WindowDisplayOrder.end(), id);
            if (it != g_Ctx.WindowDisplayOrder.end()) {
                g_Ctx.WindowDisplayOrder.erase(it);
                g_Ctx.WindowDisplayOrder.push_back(id);
            }
            g_Ctx.FocusedWindowId = id;
        }
        win.LastAccessedFrame = g_Ctx.FrameCount;
        g_Ctx.CurrentWindow = &win;

        bool mouseOverRaw = (g_Ctx.MousePos.x >= win.Pos.x && g_Ctx.MousePos.x <= win.Pos.x + win.Size.x &&
            g_Ctx.MousePos.y >= win.Pos.y && g_Ctx.MousePos.y <= win.Pos.y + win.Size.y);

        bool hasPopupOpen = !g_Ctx.ActivePopups.empty();

        if (!hasPopupOpen && mouseOverRaw && (g_Ctx.MouseClicked || g_Ctx.RightMouseClicked)) {
            if (g_Ctx.HoveredWindowId == id || g_Ctx.HoveredWindowId == 0) {
                g_Ctx.FocusedWindowId = id;
                auto it = std::find(g_Ctx.WindowDisplayOrder.begin(), g_Ctx.WindowDisplayOrder.end(), id);
                if (it != g_Ctx.WindowDisplayOrder.end()) {
                    g_Ctx.WindowDisplayOrder.erase(it);
                    g_Ctx.WindowDisplayOrder.push_back(id);
                }
            }
        }

        if (g_Ctx.HasNextWindowPos) {
            if (g_Ctx.NextWindowPosCond == ShadowCond_Always || !win.PosSetOnce) {
                win.Pos = g_Ctx.NextWindowPos;
                win.PosSetOnce = true;
            }
            g_Ctx.HasNextWindowPos = false;
        }

        g_Ctx.WindowPos = win.Pos;

        if (g_Ctx.HasNextWindowSize) {
            if (g_Ctx.NextWindowSizeCond == ShadowCond_Always || !win.SizeSetOnce) {
                win.Size = g_Ctx.NextWindowSize;
                win.SizeSetOnce = true;
            }
            g_Ctx.HasNextWindowSize = false;
        }

        g_Ctx.WindowSize = win.Size;
        g_Ctx.IsDragging = win.IsDragging;
        g_Ctx.DragOffset = win.DragOffset;
        g_Ctx.IsResizing = win.IsResizing;
        g_Ctx.ResizeStartPos = win.ResizeStartPos;
        g_Ctx.ResizeStartSize = win.ResizeStartSize;
        g_Ctx.IsHoveringResize = win.IsHoveringResize;
        g_Ctx.ScrollY = win.ScrollY;
        g_Ctx.ContentHeight = win.ContentHeight;
        g_Ctx.IsDraggingScrollbar = win.IsDraggingScrollbar;
        g_Ctx.ScrollDragOffset = win.ScrollDragOffset;
        g_Ctx.ContentStartY = win.ContentStartY;
        g_Ctx.IsScrollApplied = win.IsScrollApplied;
        g_Ctx.CurrentScrollbarWidth = win.CurrentScrollbarWidth;
        g_Ctx.CurrentWindowFlags = flags;
        win.CurrentWindowFlags = flags;

        g_Ctx.LastItemMaxX = 0.f;
        g_Ctx.LastItemMin = { 0.f, 0.f };
        g_Ctx.LastItemMax = { 0.f, 0.f };
        g_Ctx.LastItemId = 0;
        g_Ctx.LastItemDisabled = false;

        g_Ctx.BeginStack++;
        g_Ctx.IsScrollApplied = true;

        float min_x = g_Ctx.Style.WindowMinSize.x;
        float min_y = g_Ctx.Style.WindowMinSize.y;
        float max_x = FLT_MAX;
        float max_y = FLT_MAX;

        if (g_Ctx.HasWindowSizeConstraints) {
            min_x = std::max(min_x, g_Ctx.WindowSizeConstraintMin.x);
            min_y = std::max(min_y, g_Ctx.WindowSizeConstraintMin.y);
            max_x = std::max(min_x, g_Ctx.WindowSizeConstraintMax.x);
            max_y = std::max(min_y, g_Ctx.WindowSizeConstraintMax.y);
            g_Ctx.HasWindowSizeConstraints = false;
        }

        g_Ctx.WindowSize.x = std::clamp(g_Ctx.WindowSize.x, min_x, max_x);
        g_Ctx.WindowSize.y = std::clamp(g_Ctx.WindowSize.y, min_y, max_y);

        bool noResize = (flags & ShadowWindowFlags_NoResize) != 0;
        bool noMove = (flags & ShadowWindowFlags_NoMove) != 0;
        bool noScrollbar = (flags & ShadowWindowFlags_NoScrollbar) != 0;
        bool noTitleBar = (flags & ShadowWindowFlags_NoTitleBar) != 0;
        bool noMouseInputs = (flags & ShadowWindowFlags_NoMouseInputs) != 0;

        float titleBarHeight = noTitleBar ? 0.f : std::max(g_Ctx.Style.TitleBarMinHeight, g_Ctx.ItemHeight + g_Ctx.Style.TitleBarPaddingY);
        float menuBarHeight = (flags & ShadowWindowFlags_MenuBar) ? g_Ctx.ItemHeight : 0.f;
        Vec2 wholeWindowSize = g_Ctx.WindowSize;

        float effectiveWindowRounding = CalcEffectiveRounding(g_Ctx.Style.WindowRounding, g_Ctx.WindowSize);
        g_Ctx.CurrentWindowRounding = effectiveWindowRounding;

        bool canHoverChrome = CanMouseHoverCurrentContext(false);
        bool hoveringWholeWindow = noMouseInputs ? false : IsMouseHovering(g_Ctx.WindowPos, wholeWindowSize);

        float effectiveGripSize = CalcEffectiveResizeGripSize(g_Ctx.Style.ResizeGripSize, effectiveWindowRounding, g_Ctx.WindowSize);
        g_Ctx.IsHoveringResize = (!noResize && !noMouseInputs && !g_Ctx.IsDraggingScrollbar && canHoverChrome)
            ? IsMouseHoveringResizeGrip(g_Ctx.WindowPos, g_Ctx.WindowSize, effectiveGripSize, effectiveWindowRounding)
            : false;

        bool isOtherDragging = IsAnyOtherWindowDragging(id);

        if (hoveringWholeWindow && g_Ctx.MouseClicked) {
            g_Ctx.ActiveInputId = 0;
        }

        float viewHeight = GetWindowScrollViewHeight();
        float maxScroll = GetScrollMaxY();
        g_Ctx.ScrollY = std::clamp(g_Ctx.ScrollY, 0.f, maxScroll);

        bool hoveringAnyTabBar = false;
        for (auto& [rectPos, rectSize] : g_Ctx.TabBarHoverRects) {
            if (IsMouseHoveringRaw(rectPos, rectSize)) {
                hoveringAnyTabBar = true;
                break;
            }
        }

        bool overListBox = (g_Ctx.HoveredListBoxIdPreviousFrame != 0);

        if (!noMouseInputs && hoveringWholeWindow && g_Ctx.MouseWheel != 0.f && !hasPopupOpen && !hoveringAnyTabBar && !overListBox) {
            g_Ctx.ScrollY -= g_Ctx.MouseWheel * g_Ctx.Style.ScrollSpeed;
            g_Ctx.ScrollY = std::clamp(g_Ctx.ScrollY, 0.f, maxScroll);
        }

        bool hoveringScrollbar = false;
        if (!noScrollbar && g_Ctx.ContentHeight > viewHeight) {
            Vec2 trackPos, trackSize;
            GetWindowScrollbarTrackRect(g_Ctx.WindowPos, g_Ctx.WindowSize, g_Ctx.ContentStartY, effectiveWindowRounding, trackPos, trackSize);

            if (trackSize.y > 0.f) {
                float thumbHeight = std::min(trackSize.y, std::max(g_Ctx.Style.ScrollbarThumbMinSize, (viewHeight / g_Ctx.ContentHeight) * trackSize.y));
                float thumbY = trackPos.y + (maxScroll > 0.f ? (g_Ctx.ScrollY / maxScroll) * (trackSize.y - thumbHeight) : 0.f);
                Vec2 thumbPos = { trackPos.x, thumbY };
                Vec2 thumbSize = { trackSize.x, thumbHeight };

                bool blockScrollbarHover = noMouseInputs || g_Ctx.IsHoveringResize || g_Ctx.IsResizing || !canHoverChrome;
                bool hoveringThumb = blockScrollbarHover ? false : IsMouseHoveringRaw(thumbPos, thumbSize);
                bool hoveringTrack = blockScrollbarHover ? false : IsMouseHoveringRaw(trackPos, trackSize);

                if (hoveringTrack || hoveringThumb) { hoveringScrollbar = true; }

                if (!overListBox && !isOtherDragging) {
                    if (!noMouseInputs && g_Ctx.MouseClicked && hoveringThumb) {
                        g_Ctx.IsDraggingScrollbar = true;
                        g_Ctx.ScrollDragOffset = g_Ctx.MousePos.y - thumbPos.y;
                        g_Ctx.MouseClicked = false;
                    }
                    else if (!noMouseInputs && g_Ctx.MouseClicked && hoveringTrack) {
                        if (g_Ctx.MousePos.y < thumbPos.y) g_Ctx.ScrollY -= viewHeight;
                        else g_Ctx.ScrollY += viewHeight;
                        g_Ctx.ScrollY = std::clamp(g_Ctx.ScrollY, 0.f, maxScroll);
                        g_Ctx.MouseClicked = false;
                    }
                }

                if (g_Ctx.IsDraggingScrollbar) {
                    if (g_Ctx.MouseDown) {
                        float newThumbY = g_Ctx.MousePos.y - g_Ctx.ScrollDragOffset;
                        float ratio = (newThumbY - trackPos.y) / std::max(1.f, trackSize.y - thumbHeight);
                        g_Ctx.ScrollY = std::clamp(ratio * maxScroll, 0.f, maxScroll);
                    }
                    else {
                        g_Ctx.IsDraggingScrollbar = false;
                    }
                }
            }
            else {
                g_Ctx.IsDraggingScrollbar = false;
            }
        }
        else {
            g_Ctx.IsDraggingScrollbar = false;
        }

        if (!noMove && !noMouseInputs && !g_Ctx.IsDragging && hoveringWholeWindow && g_Ctx.MouseClicked && !g_Ctx.IsHoveringResize && !isOtherDragging && !hoveringScrollbar) {
            g_Ctx.IsDragging = true;
            g_Ctx.DragOffset.x = g_Ctx.MousePos.x - g_Ctx.WindowPos.x;
            g_Ctx.DragOffset.y = g_Ctx.MousePos.y - g_Ctx.WindowPos.y;
        }
        if (g_Ctx.IsDragging && isOtherDragging) g_Ctx.IsDragging = false;

        if (!noMove && !noMouseInputs && g_Ctx.IsDragging) {
            g_Ctx.WindowPos.x = g_Ctx.MousePos.x - g_Ctx.DragOffset.x;
            g_Ctx.WindowPos.y = g_Ctx.MousePos.y - g_Ctx.DragOffset.y;
            if (!g_Ctx.MouseDown) g_Ctx.IsDragging = false;
        }

        if (!noResize && !noMouseInputs && !g_Ctx.IsResizing && g_Ctx.IsHoveringResize && g_Ctx.MouseClicked && !isOtherDragging) {
            g_Ctx.IsResizing = true;
            g_Ctx.ResizeStartPos = g_Ctx.MousePos;
            g_Ctx.ResizeStartSize = g_Ctx.WindowSize;
            g_Ctx.MouseClicked = false;
        }
        if (g_Ctx.IsResizing && isOtherDragging) g_Ctx.IsResizing = false;

        if (!noResize && !noMouseInputs && g_Ctx.IsResizing) {
            Vec2 delta = { g_Ctx.MousePos.x - g_Ctx.ResizeStartPos.x, g_Ctx.MousePos.y - g_Ctx.ResizeStartPos.y };
            g_Ctx.WindowSize.x = std::clamp(g_Ctx.ResizeStartSize.x + delta.x, min_x, max_x);
            g_Ctx.WindowSize.y = std::clamp(g_Ctx.ResizeStartSize.y + delta.y, min_y, max_y);
            if (!g_Ctx.MouseDown) g_Ctx.IsResizing = false;
        }

        effectiveWindowRounding = CalcEffectiveRounding(g_Ctx.Style.WindowRounding, g_Ctx.WindowSize);
        g_Ctx.CurrentWindowRounding = effectiveWindowRounding;

        if (!isOtherDragging && (g_Ctx.IsResizing || (g_Ctx.IsHoveringResize && !hasPopupOpen))) {
            g_Ctx.MouseCursor = ShadowMouseCursor_ResizeNWSE;
        }

        GetWindowDrawList()->AddRectFilled(g_Ctx.WindowPos, g_Ctx.WindowSize, GetColor(GuiCol_WindowBg), g_Ctx.Style.WindowRounding);

        // 压入主窗口外框物理剪裁区域
        PushClipRect(
            g_Ctx.WindowPos,
            { g_Ctx.WindowPos.x + g_Ctx.WindowSize.x, g_Ctx.WindowPos.y + g_Ctx.WindowSize.y }
        );

        if (!noTitleBar) {
            DrawRectFilledClippedToRoundedRect(
                GetWindowDrawList(),
                g_Ctx.WindowPos,
                { g_Ctx.WindowSize.x, titleBarHeight },
                g_Ctx.WindowPos,
                g_Ctx.WindowSize,
                effectiveWindowRounding,
                GetColor(GuiCol_TitleBarBg)
            );

            {
                float titleInsetX = std::max(g_Ctx.Style.TitleBarTextOffsetX, CalcRoundedCornerInsetAtOffset(effectiveWindowRounding, g_Ctx.Style.TitleBarTextOffsetY));
                float titleClipMinX = g_Ctx.WindowPos.x + titleInsetX;
                float titleClipMaxX = std::max(titleClipMinX, g_Ctx.WindowPos.x + g_Ctx.WindowSize.x - titleInsetX);

                PushClipRect({ titleClipMinX, g_Ctx.WindowPos.y }, { titleClipMaxX, g_Ctx.WindowPos.y + titleBarHeight });
                float titleTextX = titleClipMinX;
                if (flags & ShadowWindowFlags_TextAlignCenter) {
                    float textW = MeasureTextSize(display).x;
                    titleTextX = g_Ctx.WindowPos.x + (g_Ctx.WindowSize.x - textW) * 0.5f;
                }
                else if (flags & ShadowWindowFlags_TextAlignRight) {
                    float textW = MeasureTextSize(display).x;
                    titleTextX = titleClipMaxX - textW;
                }
                GetWindowDrawList()->AddText({ titleTextX, g_Ctx.WindowPos.y + g_Ctx.Style.TitleBarTextOffsetY }, GetColor(GuiCol_Text), display);
                PopClipRect();
            }
        }

        if (flags & ShadowWindowFlags_MenuBar) {
            DrawRectFilledClippedToRoundedRect(
                GetWindowDrawList(),
                { g_Ctx.WindowPos.x, g_Ctx.WindowPos.y + titleBarHeight },
                { g_Ctx.WindowSize.x, menuBarHeight },
                g_Ctx.WindowPos,
                g_Ctx.WindowSize,
                effectiveWindowRounding,
                GetColor(GuiCol_FrameBg)
            );
            float lineInsetX = CalcRoundedCornerInsetAtOffset(effectiveWindowRounding, titleBarHeight + menuBarHeight);
            float lineX1 = g_Ctx.WindowPos.x + lineInsetX;
            float lineX2 = g_Ctx.WindowPos.x + g_Ctx.WindowSize.x - lineInsetX;
            if (lineX2 > lineX1) {
                GetWindowDrawList()->AddLine({ lineX1, g_Ctx.WindowPos.y + titleBarHeight + menuBarHeight }, { lineX2, g_Ctx.WindowPos.y + titleBarHeight + menuBarHeight }, GetColor(GuiCol_Border), g_Ctx.Style.MenuBarBorderThickness);
            }
        }

        float headerHeight = titleBarHeight + menuBarHeight;
        float safePad = CalcRoundedCornerSafePadding(effectiveWindowRounding);
        float effectivePadX = std::max(g_Ctx.Style.WindowPadding.x, safePad);
        float effectiveTopPadY = std::max(g_Ctx.Style.WindowPadding.y, safePad - headerHeight);

        SetCursorScreenPos({ g_Ctx.WindowPos.x + effectivePadX + g_Ctx.IndentX, g_Ctx.WindowPos.y + headerHeight + effectiveTopPadY });
        g_Ctx.ContentStartY = g_Ctx.Cursor.y;
        g_Ctx.LineStartY = g_Ctx.Cursor.y;
        g_Ctx.LineMaxY = g_Ctx.Cursor.y;
        g_Ctx.SameLineActive = false;

        // 压入内容区专属剪裁区域，阻断控件滚动到标题栏上方与圆角边界外
        Vec2 contentClipMin, contentClipMax;
        GetWindowContentClipRect(contentClipMin, contentClipMax);
        PushClipRect(contentClipMin, contentClipMax);

        SetCursorPosY(GetCursorPosY() - g_Ctx.ScrollY);

        return true;
    }

    inline void BeginTooltip() {
        g_Ctx.InTooltip = true;

        g_Ctx.BackupWindowPos = g_Ctx.WindowPos;
        g_Ctx.BackupWindowSize = g_Ctx.WindowSize;
        g_Ctx.BackupCursor = g_Ctx.Cursor;
        g_Ctx.BackupContentStartY = g_Ctx.ContentStartY;
        g_Ctx.BackupScrollY = g_Ctx.ScrollY;
        g_Ctx.BackupLastItemMaxX = g_Ctx.LastItemMaxX;
        g_Ctx.BackupIsScrollApplied = g_Ctx.IsScrollApplied;
        g_Ctx.BackupCurrentWindowFlags = g_Ctx.CurrentWindowFlags;
        g_Ctx.BackupIndentX = g_Ctx.IndentX;

        g_Ctx.BackupLineStartY = g_Ctx.LineStartY;
        g_Ctx.BackupLineMaxY = g_Ctx.LineMaxY;
        g_Ctx.BackupSameLineActive = g_Ctx.SameLineActive;
        g_Ctx.BackupWindowRounding = g_Ctx.CurrentWindowRounding;

        g_Ctx.BackupClippingEnabled = g_Ctx.ClippingEnabled;
        g_Ctx.BackupClipMin = g_Ctx.ClipMin;
        g_Ctx.BackupClipMax = g_Ctx.ClipMax;
        g_Ctx.BackupClipStack = g_Ctx.ClipStack;

        g_Ctx.ClippingEnabled = false;
        g_Ctx.ClipStack.clear();

        g_Ctx.WindowPos = { g_Ctx.MousePos.x + g_Ctx.Style.TooltipOffset, g_Ctx.MousePos.y + g_Ctx.Style.TooltipOffset };

        size_t tooltipKey = g_Ctx.HoveredIdCurrentFrame;
        Vec2 bgSize = g_Ctx.TooltipSizeCache[tooltipKey];
        if (bgSize.x < g_Ctx.Style.WindowScrollMinViewHeight) bgSize.x = g_Ctx.Style.TooltipMinSize;
        if (bgSize.y < g_Ctx.Style.WindowScrollMinViewHeight) bgSize.y = g_Ctx.Style.TooltipMinSize;

        GetWindowDrawList()->AddRect({ g_Ctx.WindowPos.x - g_Ctx.Style.PopupBorderInset, g_Ctx.WindowPos.y - g_Ctx.Style.PopupBorderInset }, { bgSize.x + g_Ctx.Style.PopupFillInset, bgSize.y + g_Ctx.Style.PopupFillInset }, GetColor(GuiCol_PopupBorder), 1.0f, g_Ctx.Style.PopupRounding);
        GetWindowDrawList()->AddRectFilled(g_Ctx.WindowPos, bgSize, GetColor(GuiCol_PopupBg), g_Ctx.Style.PopupRounding);

        const float effectivePopupRounding = CalcEffectiveRounding(g_Ctx.Style.PopupRounding, bgSize);
        const float safePad = CalcRoundedCornerSafePadding(effectivePopupRounding);
        g_Ctx.CurrentWindowRounding = effectivePopupRounding;
        g_Ctx.WindowSize = bgSize;
        g_Ctx.IndentX = 0.f;
        SetCursorScreenPos({ g_Ctx.WindowPos.x + GetEffectiveWindowPaddingX() + g_Ctx.IndentX, g_Ctx.WindowPos.y + GetEffectiveWindowPaddingY() });
        g_Ctx.ContentStartY = g_Ctx.Cursor.y;
        g_Ctx.LineStartY = g_Ctx.Cursor.y;
        g_Ctx.LineMaxY = g_Ctx.Cursor.y;
        g_Ctx.SameLineActive = false;
        g_Ctx.ScrollY = 0.f;
        g_Ctx.IsScrollApplied = false;
        g_Ctx.CurrentWindowFlags = ShadowWindowFlags_NoResize | ShadowWindowFlags_NoMove | ShadowWindowFlags_NoScrollbar;

        PushClipRect({ g_Ctx.WindowPos.x + safePad, g_Ctx.WindowPos.y + safePad }, { std::max(g_Ctx.WindowPos.x + safePad, g_Ctx.WindowPos.x + bgSize.x - safePad), std::max(g_Ctx.WindowPos.y + safePad, g_Ctx.WindowPos.y + bgSize.y - safePad) });
        g_Ctx.CurrentTooltipSize = { 0.f, 0.f };
    }

    inline void EndTooltip() {
        PopClipRect();

        size_t tooltipKey = g_Ctx.HoveredIdCurrentFrame;
        g_Ctx.TooltipSizeCache[tooltipKey] = g_Ctx.CurrentTooltipSize;

        g_Ctx.WindowPos = g_Ctx.BackupWindowPos;
        g_Ctx.WindowSize = g_Ctx.BackupWindowSize;
        SetCursorScreenPos(g_Ctx.BackupCursor);
        g_Ctx.ContentStartY = g_Ctx.BackupContentStartY;
        g_Ctx.ScrollY = g_Ctx.BackupScrollY;
        g_Ctx.LastItemMaxX = g_Ctx.BackupLastItemMaxX;
        g_Ctx.IsScrollApplied = g_Ctx.BackupIsScrollApplied;
        g_Ctx.CurrentWindowFlags = g_Ctx.BackupCurrentWindowFlags;
        g_Ctx.IndentX = g_Ctx.BackupIndentX;

        g_Ctx.LineStartY = g_Ctx.BackupLineStartY;
        g_Ctx.LineMaxY = g_Ctx.BackupLineMaxY;
        g_Ctx.SameLineActive = g_Ctx.BackupSameLineActive;
        g_Ctx.CurrentWindowRounding = g_Ctx.BackupWindowRounding;

        g_Ctx.ClippingEnabled = g_Ctx.BackupClippingEnabled;
        g_Ctx.ClipMin = g_Ctx.BackupClipMin;
        g_Ctx.ClipMax = g_Ctx.BackupClipMax;
        g_Ctx.ClipStack = g_Ctx.BackupClipStack;

        g_Ctx.InTooltip = false;
    }

    inline void HelpMarker(std::string_view desc, std::string_view text = "(?)", float textWrap = 200.f, bool noWrap = false, ShadowFont font = {}, float fontScale = 1.0f) {
        if (!g_Ctx.InActiveTab) return;

        std::string_view effectiveMarker = text.empty() ? std::string_view("(?)") : text;

        bool pushedFont = false;
        if (font) {
            PushFont(font, fontScale > 0.f ? fontScale : 1.0f);
            pushedFont = true;
        }
        else if (fontScale > 0.f && fontScale != 1.0f) {
            ShadowFont curFont = !g_Ctx.FontStack.empty() ? g_Ctx.FontStack.back().Font : g_Ctx.DefaultFont;
            float curScale = !g_Ctx.FontStack.empty() ? g_Ctx.FontStack.back().Scale : 1.0f;
            bool curNoSDF = !g_Ctx.FontStack.empty() ? g_Ctx.FontStack.back().NoSDF : false;
            if (curFont) {
                if (curNoSDF) PushFontNoSDF(curFont, curScale * fontScale);
                else PushFont(curFont, curScale * fontScale);
                pushedFont = true;
            }
        }

        if (noWrap) {
            if (!g_Ctx.SameLineActive && g_Ctx.LastItemMaxX > g_Ctx.Cursor.x) {
                SameLine();
            }
        }
        else {
            float markerWidth = MeasureTextSize(effectiveMarker).x;
            float safePad = CalcRoundedCornerSafePadding(g_Ctx.CurrentWindowRounding);
            float scrollbarReserve = (g_Ctx.CurrentScrollbarWidth > 0.f) ? (g_Ctx.CurrentScrollbarWidth + g_Ctx.Style.ScrollbarMargin) : 0.f;
            float rightInset = std::max(safePad, scrollbarReserve);
            float rightBoundaryX = g_Ctx.WindowPos.x + g_Ctx.WindowSize.x - rightInset;
            if (g_Ctx.ClippingEnabled) {
                rightBoundaryX = std::min(rightBoundaryX, g_Ctx.ClipMax.x);
            }

            bool inAutoSizingPopup = (g_Ctx.InPopup && !g_Ctx.InTooltip && !g_Ctx.PopupStack.empty());
            if (g_Ctx.SameLineActive) {
                if (inAutoSizingPopup) {
                    if (g_Ctx.Cursor.x > g_Ctx.PopupStack.back().PopupMaxX + g_Ctx.Style.ItemSpacing.x + 0.5f) {
                        NewLine();
                    }
                }
                else if (g_Ctx.Cursor.x + markerWidth > rightBoundaryX) {
                    NewLine();
                }
            }
            else if (g_Ctx.LastItemMaxX > g_Ctx.Cursor.x) {
                if (inAutoSizingPopup) {
                    if (g_Ctx.LastItemMaxX <= g_Ctx.PopupStack.back().PopupMaxX + 0.5f) {
                        SameLine();
                    }
                }
                else if (g_Ctx.LastItemMaxX + g_Ctx.Style.ItemSpacing.x + markerWidth <= rightBoundaryX) {
                    SameLine();
                }
            }
        }

        TextColored(g_Ctx.Style.Colors[GuiCol_TextDisabled], effectiveMarker);

        if (pushedFont) {
            PopFont();
        }

        if (IsItemHovered(ShadowHoveredFlags_DelayNone)) {
            BeginTooltip();
            PushTextWrapPos(textWrap);
            TextWrapped({ 1.0f, 1.0f, 1.0f, 1.0f }, desc);
            PopTextWrapPos();
            EndTooltip();
        }
    }

    inline void HelpMarker(std::string_view desc, std::string_view text, float textWrap, ShadowFont font, float fontScale = 1.0f, bool noWrap = false) {
        HelpMarker(desc, text, textWrap, noWrap, font, fontScale);
    }

    inline void HelpMarker(std::string_view desc, std::string_view text, ShadowFont font, float fontScale = 1.0f, float textWrap = 200.f, bool noWrap = false) {
        HelpMarker(desc, text, textWrap, noWrap, font, fontScale);
    }

    inline void HelpMarker(std::string_view desc, float textWrap, std::string_view text = "(?)", bool noWrap = false, ShadowFont font = {}, float fontScale = 1.0f) {
        HelpMarker(desc, text, textWrap, noWrap, font, fontScale);
    }

    inline void DrawResizeGripFilled(ShadowDrawList* drawList, Vec2 gripMin, Vec2 windowSize, float gripSize, float windowRounding, Color color) {
        if (!drawList || gripSize <= 0.0f || windowSize.x <= 0.0f || windowSize.y <= 0.0f) {
            return;
        }

        const float right = gripMin.x + gripSize;
        const float bottom = gripMin.y + gripSize;
        const float cornerRadius = std::clamp(windowRounding, 0.0f, std::min(windowSize.x, windowSize.y) * 0.5f);
        const float rowHeight = RESIZE_GRIP_SCANLINE_HEIGHT;
        const float x0 = gripMin.x;

        for (float y = gripMin.y; y < bottom; y += rowHeight) {
            const float rh = std::min(rowHeight, bottom - y);
            const float yMid = y + rh * 0.5f;
            const float xLeft = x0 + (bottom - yMid);

            float xRight = right;
            if (cornerRadius > 0.0f && yMid > bottom - cornerRadius) {
                const float dy = yMid - (bottom - cornerRadius);
                const float dx = std::sqrt(std::max(0.0f, cornerRadius * cornerRadius - dy * dy));
                xRight = right - cornerRadius + dx;
            }

            if (xRight > xLeft) {
                drawList->AddRectFilled(
                    { xLeft, y },
                    { xRight - xLeft, rh },
                    color,
                    0.0f,
                    ShadowDrawFlags_RoundCornersNone
                );
            }
        }
    }

    inline void End() {
        g_Ctx.BeginStack--;

        float actualCursorY = g_Ctx.Cursor.y + (g_Ctx.IsScrollApplied ? g_Ctx.ScrollY : 0.f);
        g_Ctx.ContentHeight = actualCursorY - g_Ctx.ContentStartY;

        // 弹出内容区专用剪裁框，接着再弹出整个主窗口剪裁框
        PopClipRect();
        PopClipRect();

        bool noResize = (g_Ctx.CurrentWindowFlags & ShadowWindowFlags_NoResize) != 0;
        bool noScrollbar = (g_Ctx.CurrentWindowFlags & ShadowWindowFlags_NoScrollbar) != 0;

        float viewHeight = GetWindowScrollViewHeight();

        float maxScroll = GetScrollMaxY();

        g_Ctx.CurrentScrollbarWidth = 0.f;

        if (!noScrollbar && maxScroll > 0.f) {
            Vec2 trackPos, trackSize;
            GetWindowScrollbarTrackRect(g_Ctx.WindowPos, g_Ctx.WindowSize, g_Ctx.ContentStartY, g_Ctx.CurrentWindowRounding, trackPos, trackSize);

            if (trackSize.y > 0.f) {
                g_Ctx.CurrentScrollbarWidth = g_Ctx.Style.ScrollbarSize;

                GetWindowDrawList()->AddRectFilled(trackPos, trackSize, GetColor(GuiCol_FrameBg), g_Ctx.Style.ScrollbarRounding);

                float thumbHeight = std::min(trackSize.y, std::max(g_Ctx.Style.ScrollbarThumbMinSize, (viewHeight / g_Ctx.ContentHeight) * trackSize.y));
                float thumbY = trackPos.y + (g_Ctx.ScrollY / maxScroll) * (trackSize.y - thumbHeight);
                Vec2 thumbPos = { trackPos.x, thumbY };
                Vec2 thumbSize = { trackSize.x, thumbHeight };

                bool hoveringThumb = !g_Ctx.IsHoveringResize && !g_Ctx.IsResizing && CanMouseHoverCurrentContext(false) && IsMouseHoveringRaw(thumbPos, thumbSize);
                Color thumbColor = g_Ctx.IsDraggingScrollbar ? GetColor(GuiCol_SliderGrab) : (hoveringThumb ? GetColor(GuiCol_FrameBgHovered) : GetColor(GuiCol_Border));
                GetWindowDrawList()->AddRectFilled(thumbPos, thumbSize, thumbColor, g_Ctx.Style.ScrollbarRounding);
            }
        }

        if (!noResize) {
            float effectiveGripSize = CalcEffectiveResizeGripSize(g_Ctx.Style.ResizeGripSize, g_Ctx.CurrentWindowRounding, g_Ctx.WindowSize);
            float x = g_Ctx.WindowPos.x + g_Ctx.WindowSize.x - effectiveGripSize;
            float y = g_Ctx.WindowPos.y + g_Ctx.WindowSize.y - effectiveGripSize;

            Color triColor = g_Ctx.IsResizing
                ? GetColor(GuiCol_ResizeGripActive)
                : (g_Ctx.IsHoveringResize ? GetColor(GuiCol_ResizeGripHovered) : GetColor(GuiCol_ResizeGrip));

            DrawResizeGripFilled(GetWindowDrawList(), { x, y }, g_Ctx.WindowSize, effectiveGripSize, g_Ctx.Style.WindowRounding, triColor);
        }

        if (!g_Ctx.MouseDown) g_Ctx.IsResizing = false;

        if (g_Ctx.CurrentWindow) {
            auto& win = *g_Ctx.CurrentWindow;
            win.Pos = g_Ctx.WindowPos;
            win.Size = g_Ctx.WindowSize;
            win.IsDragging = g_Ctx.IsDragging;
            win.DragOffset = g_Ctx.DragOffset;
            win.IsResizing = g_Ctx.IsResizing;
            win.ResizeStartPos = g_Ctx.ResizeStartPos;
            win.ResizeStartSize = g_Ctx.ResizeStartSize;
            win.IsHoveringResize = g_Ctx.IsHoveringResize;
            win.ScrollY = g_Ctx.ScrollY;
            win.ContentHeight = g_Ctx.ContentHeight;
            win.IsDraggingScrollbar = g_Ctx.IsDraggingScrollbar;
            win.ScrollDragOffset = g_Ctx.ScrollDragOffset;
            win.ContentStartY = g_Ctx.ContentStartY;
            win.IsScrollApplied = g_Ctx.IsScrollApplied;
            win.CurrentScrollbarWidth = g_Ctx.CurrentScrollbarWidth;
        }

        g_Ctx.CurrentWindow = nullptr;
    }

    inline bool BeginTabBar(std::string_view name, ShadowTabBarFlags flags = ShadowTabBarFlags_None) {
        std::string_view display; size_t id; ParseLabel(name, display, id);
        g_Ctx.TabBarStack++;
        g_Ctx.CurrentTabBarFlags = flags;
        g_Ctx.CurrentTabBarId = id;

        if (!g_Ctx.MouseDown && g_Ctx.DraggingTabBarId == id) {
            g_Ctx.DraggingTabId = 0;
            g_Ctx.DraggingTabBarId = 0;
            g_Ctx.DraggingTabDisplayInfo.id = 0;
        }

        // 暂时撤销滚动：TabBar 作为固定在顶部的头组件，不应当跟随页面内容滚动
        SetCursorPosY(GetCursorPosY() + g_Ctx.ScrollY);

        g_Ctx.TabCursor = g_Ctx.Cursor;
        g_Ctx.TabBarOrigin = g_Ctx.Cursor;

        bool fittingScroll = (flags & ShadowTabBarFlags_FittingPolicyScroll) != 0;
        bool noScrollbar = (flags & ShadowTabBarFlags_NoScrollbar) != 0;

        float prevContentWidth = g_Ctx.TabBarContentWidth;
        float viewWidth = g_Ctx.WindowSize.x - (GetEffectiveWindowPaddingX() * 2.f);
        g_Ctx.TabBarViewWidth = viewWidth;
        bool needsScrollbar = fittingScroll && !noScrollbar && (prevContentWidth > viewWidth);
        g_Ctx.TabBarNeedsScrollbar = needsScrollbar;

        {
            auto& order = g_Ctx.TabOrderMap[id];
            auto& layout = g_Ctx.TabBarLayoutX[id];
            layout.clear();
            if (layout.capacity() < order.size()) {
                layout.reserve(order.size());
            }
            float accum = 0.f;
            for (size_t oid : order) {
                layout.emplace_back(oid, accum);
                float w = 0.f;
                auto itw = g_Ctx.TabWidthCache.find(oid);
                if (itw != g_Ctx.TabWidthCache.end()) w = itw->second;
                accum += w + g_Ctx.Style.TabBarTabSpacing;
            }
        }

        g_Ctx.TabBarContentWidthAccum = 0.f;

        if (g_Ctx.DraggingTabBarId == id) {
            g_Ctx.DraggingTabDisplayInfo.id = 0;
        }
        g_Ctx.TabAppearedThisFrame[id].clear();

        SetCursorPosY(GetCursorPosY() + g_Ctx.ItemHeight + g_Ctx.Style.ItemSpacing.y);

        float scrollbarReserve = needsScrollbar ? (g_Ctx.Style.ScrollbarSize + g_Ctx.Style.TabBarScrollbarReserve) : 0.f;
        SetCursorPosY(GetCursorPosY() + scrollbarReserve);

        DrawRectFilledClippedToRoundedRect(GetWindowDrawList(), { g_Ctx.WindowPos.x, g_Ctx.Cursor.y }, { g_Ctx.WindowSize.x, g_Ctx.Style.TabBarSeparatorHeight }, g_Ctx.WindowPos, g_Ctx.WindowSize, g_Ctx.CurrentWindowRounding, GetColor(GuiCol_Separator));
        SetCursorPosY(GetCursorPosY() + g_Ctx.Style.TabBarSeparatorHeight + g_Ctx.Style.WindowPadding.y);

        g_Ctx.ContentStartY = g_Ctx.Cursor.y;

        // 压入 TabBar 专属的内容剪裁框，阻断内部控件越界
        Vec2 contentClipMin, contentClipMax;
        GetWindowContentClipRect(contentClipMin, contentClipMax);
        PushClipRect(contentClipMin, contentClipMax);

        // 重新应用滚动，使 TabBar 内部的子控件开始滚动
        SetCursorPosY(GetCursorPosY() - g_Ctx.ScrollY);
        g_Ctx.IsScrollApplied = true;

        return true;
    }

    inline void EndTabBar() {
        size_t tabBarId = g_Ctx.CurrentTabBarId;
        bool fittingScroll = (g_Ctx.CurrentTabBarFlags & ShadowTabBarFlags_FittingPolicyScroll) != 0;
        bool reorderable = (g_Ctx.CurrentTabBarFlags & ShadowTabBarFlags_Reorderable) != 0;
        bool noScrollbar = (g_Ctx.CurrentTabBarFlags & ShadowTabBarFlags_NoScrollbar) != 0;

        // 在绘制 TabBar 自身的水平滚动条和拖拽头部前，先弹出它专属的内容剪裁框
        PopClipRect();

        g_Ctx.TabBarContentWidth = g_Ctx.TabBarContentWidthAccum;

        float viewWidth = g_Ctx.TabBarViewWidth;
        float maxScrollX = GetScrollMaxX();
        float& scrollX = g_Ctx.TabBarScrollX[tabBarId];
        scrollX = std::clamp(scrollX, 0.f, maxScrollX);

        Vec2 tabRowPos = g_Ctx.TabBarOrigin;
        Vec2 tabRowSize = { viewWidth, g_Ctx.ItemHeight };
        bool hoveringTabRow = IsMouseHovering(tabRowPos, tabRowSize);
        bool overListBox = (g_Ctx.HoveredListBoxIdPreviousFrame != 0);

        if (reorderable && g_Ctx.DraggingTabId != 0 && g_Ctx.DraggingTabBarId == tabBarId) {
            if (g_Ctx.MouseDown) {
                g_Ctx.DraggingTabCurrentX = g_Ctx.MousePos.x - g_Ctx.DraggingTabGrabOffsetX;

                auto& order = g_Ctx.TabOrderMap[tabBarId];
                auto& layout = g_Ctx.TabBarLayoutX[tabBarId];
                auto findLayoutX = [&layout](size_t targetId, float& outX) -> bool {
                    for (const auto& [oid, x] : layout) {
                        if (oid == targetId) {
                            outX = x;
                            return true;
                        }
                    }
                    return false;
                    };

                auto itSelf = std::find(order.begin(), order.end(), g_Ctx.DraggingTabId);
                if (itSelf != order.end()) {
                    size_t selfIdx = static_cast<size_t>(itSelf - order.begin());

                    float selfWidth = 0.f;
                    auto itw = g_Ctx.TabWidthCache.find(g_Ctx.DraggingTabId);
                    if (itw != g_Ctx.TabWidthCache.end()) selfWidth = itw->second;

                    float draggedLogicalX = (g_Ctx.DraggingTabCurrentX - g_Ctx.TabBarOrigin.x) + scrollX;
                    float draggedCenterX = draggedLogicalX + selfWidth * 0.5f;

                    if (selfIdx > 0) {
                        size_t leftId = order[selfIdx - 1];
                        float leftX = 0.f;
                        if (findLayoutX(leftId, leftX)) {
                            float leftWidth = 0.f;
                            auto itlw = g_Ctx.TabWidthCache.find(leftId);
                            if (itlw != g_Ctx.TabWidthCache.end()) leftWidth = itlw->second;
                            float leftCenter = leftX + leftWidth * 0.5f;
                            if (draggedCenterX < leftCenter) {
                                std::swap(order[selfIdx - 1], order[selfIdx]);
                            }
                        }
                    }

                    itSelf = std::find(order.begin(), order.end(), g_Ctx.DraggingTabId);
                    selfIdx = static_cast<size_t>(itSelf - order.begin());
                    if (selfIdx + 1 < order.size()) {
                        size_t rightId = order[selfIdx + 1];
                        float rightX = 0.f;
                        if (findLayoutX(rightId, rightX)) {
                            float rightWidth = 0.f;
                            auto itrw = g_Ctx.TabWidthCache.find(rightId);
                            if (itrw != g_Ctx.TabWidthCache.end()) rightWidth = itrw->second;
                            float rightCenter = rightX + rightWidth * 0.5f;
                            if (draggedCenterX > rightCenter) {
                                std::swap(order[selfIdx], order[selfIdx + 1]);
                            }
                        }
                    }
                }
            }
            else {
                g_Ctx.DraggingTabId = 0;
                g_Ctx.DraggingTabBarId = 0;
                g_Ctx.DraggingTabDisplayInfo.id = 0;
            }
        }

        if (reorderable && g_Ctx.DraggingTabId != 0 && g_Ctx.DraggingTabBarId == tabBarId && g_Ctx.DraggingTabDisplayInfo.id == g_Ctx.DraggingTabId) {
            const auto& tabInfo = g_Ctx.DraggingTabDisplayInfo;
            Vec2 clipMin = { g_Ctx.TabBarOrigin.x - 1.f, g_Ctx.TabBarOrigin.y - 1.f };
            Vec2 clipMax = { g_Ctx.TabBarOrigin.x + g_Ctx.TabBarViewWidth + 1.f, g_Ctx.TabBarOrigin.y + tabInfo.size.y + 1.f };

            Color bgColor = GetColor(GuiCol_TabActive);
            Color textColor = GetColor(GuiCol_TextHighlight);

            if (tabInfo.font) {
                if (tabInfo.noSDF) PushFontNoSDF(tabInfo.font, tabInfo.fontScale);
                else PushFont(tabInfo.font, tabInfo.fontScale);
            }

            PushClipRect(clipMin, clipMax);
            GetWindowDrawList()->AddRectFilled(tabInfo.pos, tabInfo.size, bgColor, g_Ctx.Style.TabRounding, ShadowDrawFlags_RoundCornersTop);
            GetWindowDrawList()->AddText({ tabInfo.pos.x + g_Ctx.Style.TabExtraWidth / 2.f, tabInfo.pos.y + g_Ctx.Style.FramePadding.y }, textColor, tabInfo.display);
            PopClipRect();

            if (tabInfo.font) { PopFont(); }
        }

        float scrollBarTop = 0.f, scrollBarBottom = 0.f;
        if (fittingScroll && !noScrollbar && g_Ctx.TabBarNeedsScrollbar) {
            float barHeight = g_Ctx.Style.ScrollbarSize;
            Vec2 trackPos = { tabRowPos.x, tabRowPos.y + g_Ctx.ItemHeight + 2.f };
            Vec2 trackSize = { viewWidth, barHeight };

            GetWindowDrawList()->AddRectFilled(trackPos, trackSize, GetColor(GuiCol_FrameBg), g_Ctx.Style.ScrollbarRounding);

            float thumbWidth = std::max(g_Ctx.Style.ScrollbarThumbMinSize, (viewWidth / g_Ctx.TabBarContentWidth) * trackSize.x);
            float thumbX = trackPos.x + (maxScrollX > 0.f ? (scrollX / maxScrollX) * (trackSize.x - thumbWidth) : 0.f);
            Vec2 thumbPos = { thumbX, trackPos.y };
            Vec2 thumbSize = { thumbWidth, barHeight };

            bool canHoverTabScroll = CanMouseHoverCurrentContext(false);
            bool hoveringThumb = canHoverTabScroll && IsMouseHoveringRaw(thumbPos, thumbSize);
            bool hoveringTrack = canHoverTabScroll && IsMouseHoveringRaw(trackPos, trackSize);

            size_t selfWindowId = g_Ctx.CurrentWindow ? g_Ctx.CurrentWindow->Id : 0;
            bool blockTabScroll = overListBox || g_Ctx.IsResizing || g_Ctx.IsDraggingScrollbar || IsAnyOtherWindowDragging(selfWindowId);
            if (!blockTabScroll) {
                if (g_Ctx.MouseClicked && hoveringThumb) {
                    g_Ctx.DraggingTabBarScrollId = tabBarId;
                    g_Ctx.ActiveDragWindowId = selfWindowId;
                    g_Ctx.TabBarScrollDragOffset = g_Ctx.MousePos.x - thumbPos.x;
                    g_Ctx.IsDragging = false;
                    g_Ctx.MouseClicked = false;
                }
                else if (g_Ctx.MouseClicked && hoveringTrack) {
                    if (g_Ctx.MousePos.x < thumbPos.x) scrollX -= viewWidth * 0.5f;
                    else scrollX += viewWidth * 0.5f;
                    scrollX = std::clamp(scrollX, 0.f, maxScrollX);
                    g_Ctx.IsDragging = false;
                    g_Ctx.MouseClicked = false;
                }
            }

            if (g_Ctx.DraggingTabBarScrollId == tabBarId) {
                if (g_Ctx.MouseDown) {
                    float newThumbX = g_Ctx.MousePos.x - g_Ctx.TabBarScrollDragOffset;
                    float ratio = (newThumbX - trackPos.x) / std::max(1.f, trackSize.x - thumbWidth);
                    scrollX = std::clamp(ratio * maxScrollX, 0.f, maxScrollX);
                }
                else {
                    g_Ctx.DraggingTabBarScrollId = 0;
                }
            }

            Color thumbColor = (g_Ctx.DraggingTabBarScrollId == tabBarId)
                ? GetColor(GuiCol_SliderGrab)
                : (hoveringThumb ? GetColor(GuiCol_FrameBgHovered) : GetColor(GuiCol_Border));
            GetWindowDrawList()->AddRectFilled(thumbPos, thumbSize, thumbColor, g_Ctx.Style.ScrollbarRounding);

            bool hoveringForWheel = hoveringTabRow || hoveringTrack;

            if (hoveringForWheel && g_Ctx.MouseWheel != 0.f && !overListBox) {
                scrollX -= g_Ctx.MouseWheel * g_Ctx.Style.TabBarScrollSpeed;
                scrollX = std::clamp(scrollX, 0.f, maxScrollX);
                g_Ctx.MouseWheel = 0.f;
            }

            scrollBarTop = trackPos.y;
            scrollBarBottom = trackPos.y + trackSize.y;
        }
        else if (fittingScroll) {
            if (hoveringTabRow && g_Ctx.MouseWheel != 0.f && !overListBox) {
                scrollX -= g_Ctx.MouseWheel * g_Ctx.Style.TabBarScrollSpeed;
                scrollX = std::clamp(scrollX, 0.f, maxScrollX);
                g_Ctx.MouseWheel = 0.f;
            }
            g_Ctx.DraggingTabBarScrollId = 0;
        }

        float unionTop = tabRowPos.y;
        float unionBottom = (scrollBarBottom > 0) ? scrollBarBottom : (tabRowPos.y + g_Ctx.ItemHeight);
        Vec2 fullTabBarRectPos = { tabRowPos.x, unionTop };
        Vec2 fullTabBarRectSize = { viewWidth, unionBottom - unionTop };
        g_Ctx.TabBarHoverRectsPending.push_back({ fullTabBarRectPos, fullTabBarRectSize });

        g_Ctx.TabBarStack--;
    }

    inline bool BeginTabItem(std::string_view name) {
        std::string_view display; size_t id; ParseLabel(name, display, id);
        g_Ctx.TabItemStack++;

        size_t tabBarId = g_Ctx.CurrentTabBarId;
        bool reorderable = (g_Ctx.CurrentTabBarFlags & ShadowTabBarFlags_Reorderable) != 0;
        bool fittingScroll = (g_Ctx.CurrentTabBarFlags & ShadowTabBarFlags_FittingPolicyScroll) != 0;

        auto& order = g_Ctx.TabOrderMap[tabBarId];
        if (std::find(order.begin(), order.end(), id) == order.end()) {
            order.push_back(id);
        }
        g_Ctx.TabAppearedThisFrame[tabBarId].push_back(id);

        Vec2 tabSize = MeasureTextSize(display);
        tabSize.x += g_Ctx.Style.TabExtraWidth; tabSize.y = g_Ctx.ItemHeight;

        g_Ctx.TabWidthCache[id] = tabSize.x;

        float offsetX = 0.f;
        auto& layout = g_Ctx.TabBarLayoutX[tabBarId];
        auto itLayout = std::find_if(layout.begin(), layout.end(), [id](const auto& entry) {
            return entry.first == id;
            });
        if (itLayout != layout.end()) {
            offsetX = itLayout->second;
        }
        else {
            float maxEnd = 0.f;
            for (const auto& [oid, x] : layout) {
                float w = 0.f;
                auto itw = g_Ctx.TabWidthCache.find(oid);
                if (itw != g_Ctx.TabWidthCache.end()) w = itw->second;
                maxEnd = std::max(maxEnd, x + w + g_Ctx.Style.TabBarTabSpacing);
            }
            offsetX = maxEnd;
            layout.emplace_back(id, offsetX);
        }

        float scrollX = fittingScroll ? g_Ctx.TabBarScrollX[tabBarId] : 0.f;

        bool isDraggingSelf = reorderable && g_Ctx.DraggingTabId == id && g_Ctx.DraggingTabBarId == tabBarId;

        Vec2 tabPos;
        if (isDraggingSelf) {
            tabPos = { g_Ctx.DraggingTabCurrentX, g_Ctx.TabBarOrigin.y };
        }
        else {
            tabPos = { g_Ctx.TabBarOrigin.x + offsetX - scrollX, g_Ctx.TabBarOrigin.y };
        }

        // 暂时弹出 BeginTabBar 压入的专属内容剪裁框，回到不受限的层级以便绘制 Header
        PopClipRect();

        g_Ctx.TabBarContentWidthAccum += tabSize.x + g_Ctx.Style.TabBarTabSpacing;

        Vec2 clipMin = { g_Ctx.TabBarOrigin.x - 1.f, g_Ctx.TabBarOrigin.y - 1.f };
        Vec2 clipMax = { g_Ctx.TabBarOrigin.x + g_Ctx.TabBarViewWidth + 1.f, g_Ctx.TabBarOrigin.y + tabSize.y + 1.f };
        bool tabVisible = !(tabPos.x + tabSize.x < g_Ctx.TabBarOrigin.x || tabPos.x > g_Ctx.TabBarOrigin.x + g_Ctx.TabBarViewWidth);

        bool hovered = tabVisible && IsMouseHovering(tabPos, tabSize) && IsRectVisible(tabPos, tabSize);

        size_t& currentActiveTabId = g_Ctx.ActiveTabIdMap[tabBarId];

        if (hovered && g_Ctx.MouseClicked) {
            if (currentActiveTabId != id) {
                g_Ctx.FocusedSliderId = 0;
                g_Ctx.ActiveInputId = 0;
                g_Ctx.ScrollY = 0.f;
            }
            currentActiveTabId = id;

            if (reorderable) {
                g_Ctx.DraggingTabId = id;
                g_Ctx.ActiveDragWindowId = g_Ctx.CurrentWindow ? g_Ctx.CurrentWindow->Id : 0;
                g_Ctx.DraggingTabBarId = tabBarId;
                g_Ctx.DraggingTabGrabOffsetX = g_Ctx.MousePos.x - tabPos.x;
                g_Ctx.DraggingTabCurrentX = tabPos.x;
                isDraggingSelf = true;
            }
            g_Ctx.IsDragging = false;
            g_Ctx.MouseClicked = false;
        }

        if (isDraggingSelf) {
            ShadowFont currentFont = g_Ctx.DefaultFont;
            float currentScale = 1.0f;
            bool currentNoSDF = false;
            if (!g_Ctx.FontStack.empty()) {
                currentFont = g_Ctx.FontStack.back().Font;
                currentScale = g_Ctx.FontStack.back().Scale;
                currentNoSDF = g_Ctx.FontStack.back().NoSDF;
            }

            g_Ctx.DraggingTabDisplayInfo.id = id;
            g_Ctx.DraggingTabDisplayInfo.pos = tabPos;
            g_Ctx.DraggingTabDisplayInfo.size = tabSize;
            g_Ctx.DraggingTabDisplayInfo.display.assign(display);
            g_Ctx.DraggingTabDisplayInfo.font = currentFont;
            g_Ctx.DraggingTabDisplayInfo.fontScale = currentScale;
            g_Ctx.DraggingTabDisplayInfo.noSDF = currentNoSDF;
        }

        if (currentActiveTabId == 0) currentActiveTabId = id;

        bool isActive = (currentActiveTabId == id);
        g_Ctx.InActiveTab = isActive;

        if (!isDraggingSelf) {
            Color bgColor = isActive ? GetColor(GuiCol_TabActive) : (hovered ? GetColor(GuiCol_TabHovered) : GetColor(GuiCol_Tab));
            Color textColor = isActive ? GetColor(GuiCol_TextHighlight) : GetColor(GuiCol_TextDisabled);

            if (tabVisible) {
                PushClipRect(clipMin, clipMax);
                GetWindowDrawList()->AddRectFilled(tabPos, tabSize, bgColor, g_Ctx.Style.TabRounding, ShadowDrawFlags_RoundCornersTop);
                GetWindowDrawList()->AddText({ tabPos.x + g_Ctx.Style.TabExtraWidth / 2.f, tabPos.y + g_Ctx.Style.FramePadding.y }, textColor, display);
                PopClipRect();
            }
        }

        // Header 画完了，恢复压入 BeginTabBar 的内容剪裁框
        Vec2 tabBarClipMin, tabBarClipMax;
        GetWindowContentClipRect(tabBarClipMin, tabBarClipMax);
        PushClipRect(tabBarClipMin, tabBarClipMax);

        if (isActive) {
            float activeScrollbarWidth = g_Ctx.CurrentScrollbarWidth;
            Vec2 tabItemClipMin, tabItemClipMax;
            GetWindowContentClipRect(tabItemClipMin, tabItemClipMax, activeScrollbarWidth);
            PushClipRect(tabItemClipMin, tabItemClipMax);
        }

        return isActive;
    }

    inline void EndTabItem() {
        if (g_Ctx.InActiveTab) {
            PopClipRect(); // 当前页结束，弹出页面内部专用的剪裁区域
        }
        g_Ctx.TabItemStack--;
        g_Ctx.InActiveTab = true;
    }

    inline void Render() {
        CheckAndDrawErrors();

        g_DrawData.Clear();
        g_DrawData.Valid = true;
        g_DrawData.DisplaySize = g_IO.DisplaySize;

        g_DrawData.CmdLists.push_back(&g_Ctx.BackgroundDrawList);

        for (size_t id : g_Ctx.WindowDisplayOrder) {
            auto it = g_Ctx.Windows.find(id);
            if (it != g_Ctx.Windows.end()) {
                g_DrawData.CmdLists.push_back(&it->second.DrawList);
            }
        }

        // 依序迭代所有已被激活打开的弹窗，越深的层级越晚渲染，从而永远叠在最上层
        for (size_t id : g_Ctx.ActivePopups) {
            auto it = g_Ctx.Windows.find(id);
            if (it != g_Ctx.Windows.end()) {
                g_DrawData.CmdLists.push_back(&it->second.DrawList);
            }
        }

        g_DrawData.CmdLists.push_back(&g_Ctx.TooltipDrawList);
        g_DrawData.CmdLists.push_back(&g_Ctx.ForegroundDrawList);

        g_Ctx.ImeData = g_Ctx.ImeDataPending;
        if (g_Ctx.ActiveInputId == 0) {
            g_Ctx.InputPendingSurrogate = 0;
        }

        g_Ctx.MouseClicked = false;
        g_Ctx.RightMouseClicked = false;
        g_Ctx.MiddleMouseClicked = false;
        memset(g_Ctx.KeyPressed, 0, sizeof(g_Ctx.KeyPressed));
        g_Ctx.InputChars.clear();
        g_Ctx.MouseWheel = 0.f;
    }

    inline bool RenderComboPopup(int* current_item, const std::vector<std::string>& items, float boxWidth) {
        bool toggled = false;
        PushStyleVar(GuiStyleVar_WindowPadding, { 0.f, 0.f });

        if (BeginPopup("##ComboPopup", ShadowWindowFlags_NoMove)) {
            float popupWidth = boxWidth > 0.f ? boxWidth : g_Ctx.WindowSize.x;
            for (size_t i = 0; i < items.size(); ++i) {
                Vec2 itemPos = g_Ctx.Cursor;
                bool itemHovered = IsMouseHovering(itemPos, { popupWidth, g_Ctx.ItemHeight });
                bool isCurrentItem = (*current_item == static_cast<int>(i));

                if (itemHovered) {
                    GetWindowDrawList()->AddRectFilled(itemPos, { popupWidth, g_Ctx.ItemHeight }, GetColor(GuiCol_FrameBgHovered), g_Ctx.Style.FrameRounding);
                    if (g_Ctx.MouseClicked) {
                        *current_item = static_cast<int>(i);
                        CloseCurrentPopup();
                        g_Ctx.MouseClicked = false;
                        toggled = true;
                    }
                }
                else if (isCurrentItem) {
                    GetWindowDrawList()->AddRectFilled(itemPos, { popupWidth, g_Ctx.ItemHeight }, GetColor(GuiCol_DropdownActive), g_Ctx.Style.FrameRounding);
                }

                Color textCol = isCurrentItem ? GetColor(GuiCol_TextHighlight) : GetColor(GuiCol_Text);
                GetWindowDrawList()->AddText({ itemPos.x + g_Ctx.Style.FramePadding.x, itemPos.y + g_Ctx.Style.FramePadding.y }, textCol, items[i]);

                SetCursorPosY(GetCursorPosY() + g_Ctx.ItemHeight);
            }
            g_Ctx.LastItemMaxX = g_Ctx.Cursor.x + popupWidth;
            g_Ctx.PopupStack.back().PopupMaxX = g_Ctx.Cursor.x + popupWidth;
        }
        EndPopup();
        PopStyleVar();
        return toggled;
    }

    inline bool Combo(std::string_view name, int* current_item, const std::vector<std::string>& items, ShadowComboFlags flags = ShadowComboFlags_None, Vec2 size_arg = { 0.f, 0.f }) {
        if (!g_Ctx.InActiveTab) return false;
        std::string_view display; size_t id; ParseLabel(name, display, id);
        g_Ctx.WidgetCount++;
        PushID(name);

        float itemHeight = size_arg.y > 0.f ? size_arg.y : g_Ctx.ItemHeight;
        bool disabled = IsDisabled();
        bool noText = (flags & ShadowComboFlags_NoText) != 0;
        bool noRightAlign = (flags & ShadowComboFlags_NoRightAlign) != 0;
        bool fitText = (flags & ShadowComboFlags_FitText) != 0;

        Vec2 pos = g_Ctx.Cursor;
        if (IsItemVerticallyClipped(itemHeight)) {
            float clippedMaxX = (size_arg.x > 0.f)
                ? ((fitText && !noRightAlign) ? std::max(pos.x, g_Ctx.WindowPos.x + g_Ctx.WindowSize.x - GetRightMargin()) : (!noRightAlign ? std::max(pos.x, g_Ctx.WindowPos.x + GetControlOffsetX()) + size_arg.x : pos.x + size_arg.x))
                : ((!fitText || !noRightAlign) ? std::max(pos.x, g_Ctx.WindowPos.x + g_Ctx.WindowSize.x - GetRightMargin()) : pos.x);
            Vec2 min = pos;
            Vec2 max = { clippedMaxX, pos.y + itemHeight };
            ItemSize(min, max);
            ItemAdd(min, max, id, disabled);
            bool toggled = IsPopupOpen("##ComboPopup") ? RenderComboPopup(current_item, items, size_arg.x) : false;
            PopID();
            return toggled;
        }

        float textWidth = 0.f;
        if (!noText && noRightAlign) {
            textWidth = MeasureTextSize(display).x;
        }

        float controlOffsetX = GetControlOffsetX();
        float rightMargin = GetRightMargin();

        float triSize = itemHeight * g_Ctx.Style.ComboArrowSizeRatio;
        std::string_view currentTextView = (*current_item >= 0 && *current_item < static_cast<int>(items.size())) ? std::string_view(items[*current_item]) : std::string_view("Unknown");

        float boxWidth;
        if (size_arg.x > 0.f) {
            boxWidth = size_arg.x;
        }
        else {
            if (fitText) {
                boxWidth = g_Ctx.Style.FramePadding.x + MeasureTextSize(currentTextView).x + g_Ctx.Style.FramePadding.x + triSize + g_Ctx.Style.FramePadding.x;
            }
            else {
                if (noRightAlign) {
                    float startX = g_Ctx.Cursor.x + (noText ? 0.f : textWidth + g_Ctx.Style.LabelSpacing);
                    boxWidth = std::max(g_Ctx.Style.ComboMinWidthNoRightAlign, g_Ctx.WindowPos.x + g_Ctx.WindowSize.x - rightMargin - startX);
                }
                else {
                    boxWidth = std::max(g_Ctx.Style.ComboMinWidth, g_Ctx.WindowSize.x - controlOffsetX - rightMargin);
                }
            }
        }

        Vec2 boxPos;
        if (noRightAlign) {
            boxPos = { pos.x + (noText ? 0.f : textWidth + g_Ctx.Style.LabelSpacing), pos.y };
        }
        else {
            if (fitText) {
                boxPos = { g_Ctx.WindowPos.x + g_Ctx.WindowSize.x - rightMargin - boxWidth, pos.y };
            }
            else {
                boxPos = { g_Ctx.WindowPos.x + controlOffsetX, pos.y };
            }
        }

        Vec2 boxSize = { boxWidth, itemHeight };
        Vec2 min = { std::min(pos.x, boxPos.x), pos.y };
        Vec2 max = { boxPos.x + boxSize.x, pos.y + itemHeight };

        ItemSize(min, max);
        if (!ItemAdd(min, max, id, disabled)) {
            bool toggled = IsPopupOpen("##ComboPopup") ? RenderComboPopup(current_item, items, boxWidth) : false;
            PopID();
            return toggled;
        }

        Color textColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);

        if (!noText) {
            GetWindowDrawList()->AddText({ pos.x, pos.y + g_Ctx.Style.FramePadding.y + (itemHeight - g_Ctx.ItemHeight) * 0.5f }, textColor, display);
        }

        bool hovered = !disabled && IsMouseHovering(boxPos, boxSize);
        if (hovered && g_Ctx.MouseDown) {
            g_Ctx.ActiveId = id;
        }
        bool toggled = false;

        if (hovered && g_Ctx.MouseClicked) {
            g_Ctx.IsDragging = false;

            if (IsPopupOpen("##ComboPopup")) {
                CloseCurrentPopup();
            }
            else {
                OpenPopup("##ComboPopup");
                SetNextWindowPos({ boxPos.x, boxPos.y + boxSize.y });
                SetNextWindowSize({ boxWidth, items.size() * g_Ctx.ItemHeight });
            }
            g_Ctx.MouseClicked = false;
            toggled = true;
        }

        Color bgColor = disabled ? GetColor(GuiCol_ControlDisabled) : (hovered ? GetColor(GuiCol_FrameBgHovered) : GetColor(GuiCol_FrameBg));
        GetWindowDrawList()->AddRectFilled(boxPos, boxSize, bgColor, g_Ctx.Style.FrameRounding);
        GetWindowDrawList()->AddText({ boxPos.x + g_Ctx.Style.FramePadding.x, boxPos.y + g_Ctx.Style.FramePadding.y + (itemHeight - g_Ctx.ItemHeight) * 0.5f }, textColor, currentTextView);

        Vec2 triPos = { boxPos.x + boxSize.x - g_Ctx.Style.FramePadding.x - triSize, boxPos.y + boxSize.y / 2.f - triSize / 2.f };
        if (IsRectVisible(triPos, { triSize, triSize })) {
            Color triCol = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);
            Vec2 p1 = { triPos.x, triPos.y + triSize * 0.25f };
            Vec2 p2 = { triPos.x + triSize, triPos.y + triSize * 0.25f };
            Vec2 p3 = { triPos.x + triSize * 0.5f, triPos.y + triSize * 0.75f };
            GetWindowDrawList()->AddTriangleFilled(p1, p2, p3, triCol);
        }

        if (RenderComboPopup(current_item, items, boxWidth)) {
            toggled = true;
        }

        PopID();
        return toggled;
    }

    inline bool Checkbox(std::string_view name, bool* value, Vec2 size_arg = { 0.f, 0.f }) {
        if (!g_Ctx.InActiveTab) return false;
        std::string_view display; size_t id; ParseLabel(name, display, id);
        g_Ctx.WidgetCount++;

        float itemHeight = size_arg.y > 0.f ? size_arg.y : g_Ctx.ItemHeight;
        Vec2 boxSize = { size_arg.x > 0.f ? size_arg.x : itemHeight, itemHeight };
        bool disabled = IsDisabled();
        Vec2 pos = g_Ctx.Cursor;

        if (IsItemVerticallyClipped(itemHeight)) {
            Vec2 min = pos;
            Vec2 max = { pos.x + boxSize.x, pos.y + itemHeight };
            ItemSize(min, max);
            ItemAdd(min, max, id, disabled);
            return false;
        }

        float textWidth = MeasureTextSize(display).x;
        Vec2 interactSize = { boxSize.x + g_Ctx.Style.LabelSpacing + textWidth, itemHeight };

        Vec2 min = pos;
        Vec2 max = { pos.x + interactSize.x, pos.y + itemHeight };

        ItemSize(min, max);
        if (!ItemAdd(min, max, id, disabled)) {
            return false;
        }

        bool hovered = !disabled && IsMouseHovering(pos, interactSize);

        if (hovered && g_Ctx.MouseDown) {
            g_Ctx.ActiveId = id;
        }

        if (hovered && g_Ctx.MouseClicked) {
            g_Ctx.IsDragging = false;
            *value = !(*value);
        }

        Color bgColor = disabled ? GetColor(GuiCol_ControlDisabled) : (hovered ? GetColor(GuiCol_FrameBgHovered) : GetColor(GuiCol_FrameBg));
        GetWindowDrawList()->AddRectFilled(pos, boxSize, bgColor, g_Ctx.Style.FrameRounding);

        if (*value) {
            float checkPad = boxSize.x * g_Ctx.Style.CheckboxCheckPaddingRatio;
            Color checkCol = GetColor(GuiCol_CheckMark);
            float checkRounding = g_Ctx.Style.FrameRounding > 0.f ? std::max(0.0f, g_Ctx.Style.FrameRounding - checkPad) : 0.0f;
            GetWindowDrawList()->AddRectFilled({ pos.x + checkPad, pos.y + checkPad }, { boxSize.x - checkPad * 2.f, boxSize.y - checkPad * 2.f }, checkCol, checkRounding);
        }

        Color textColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);
        GetWindowDrawList()->AddText({ pos.x + boxSize.x + g_Ctx.Style.LabelSpacing, pos.y + g_Ctx.Style.FramePadding.y + (itemHeight - g_Ctx.ItemHeight) * 0.5f }, textColor, display);

        return *value;
    }

    inline bool Switch(std::string_view name, bool* value, Vec2 size_arg = { 0.f, 0.f }) {
        if (!g_Ctx.InActiveTab) return false;
        std::string_view display; size_t id; ParseLabel(name, display, id);
        g_Ctx.WidgetCount++;

        float itemHeight = size_arg.y > 0.f ? size_arg.y : g_Ctx.ItemHeight;
        float padding = g_Ctx.Style.SwitchPadding;
        float knobSize = itemHeight - padding * 2.f;
        float width = size_arg.x > 0.f ? size_arg.x : (knobSize * 2.f + padding * 2.f);
        Vec2 boxSize = { width, itemHeight };
        bool disabled = IsDisabled();
        Vec2 pos = g_Ctx.Cursor;

        if (IsItemVerticallyClipped(itemHeight)) {
            Vec2 min = pos;
            Vec2 max = { pos.x + boxSize.x, pos.y + itemHeight };
            ItemSize(min, max);
            ItemAdd(min, max, id, disabled);
            return false;
        }

        float textWidth = MeasureTextSize(display).x;
        Vec2 interactSize = { textWidth + g_Ctx.Style.LabelSpacing + boxSize.x, itemHeight };

        Vec2 min = pos;
        Vec2 max = { pos.x + interactSize.x, pos.y + itemHeight };

        ItemSize(min, max);
        if (!ItemAdd(min, max, id, disabled)) {
            return false;
        }

        bool hovered = !disabled && IsMouseHovering(pos, interactSize);
        if (hovered && g_Ctx.MouseDown) { g_Ctx.ActiveId = id; }
        if (hovered && g_Ctx.MouseClicked) { g_Ctx.IsDragging = false; *value = !(*value); }

        Color textColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);
        GetWindowDrawList()->AddText({ pos.x, pos.y + g_Ctx.Style.FramePadding.y + (itemHeight - g_Ctx.ItemHeight) * 0.5f }, textColor, display);

        Vec2 boxPos = { pos.x + textWidth + g_Ctx.Style.LabelSpacing, pos.y };

        Color bgColor;
        if (disabled) {
            bgColor = GetColor(GuiCol_ControlDisabled);
        }
        else {
            if (*value) {
                bgColor = hovered ? GetColor(GuiCol_SwitchBgActiveHovered) : GetColor(GuiCol_SwitchBgActive);
            }
            else {
                bgColor = hovered ? GetColor(GuiCol_SwitchBgHovered) : GetColor(GuiCol_SwitchBg);
            }
        }

        float switchRounding = g_Ctx.Style.FrameRounding > 0.0f ? g_Ctx.Style.FrameRounding : (boxSize.y * 0.5f);
        GetWindowDrawList()->AddRectFilled(boxPos, boxSize, bgColor, switchRounding);

        Color knobColor = GetColor(GuiCol_SwitchKnob);

        float knobX = *value ? (boxPos.x + width - padding - knobSize) : (boxPos.x + padding);
        float knobRounding = g_Ctx.Style.FrameRounding > 0.0f ? std::max(0.0f, g_Ctx.Style.FrameRounding - padding) : (knobSize * 0.5f);
        GetWindowDrawList()->AddRectFilled({ knobX, boxPos.y + padding }, { knobSize, knobSize }, knobColor, knobRounding);

        return *value;
    }

    inline bool Selectable(std::string_view name, bool* p_selected = nullptr, Vec2 size_arg = { 0.f, 0.f }) {
        if (!g_Ctx.InActiveTab) return false;
        std::string_view display; size_t id; ParseLabel(name, display, id);
        g_Ctx.WidgetCount++;

        float rightMargin = GetRightMargin();
        float width = size_arg.x > 0.f ? size_arg.x : std::max(10.f, g_Ctx.WindowPos.x + g_Ctx.WindowSize.x - rightMargin - g_Ctx.Cursor.x);
        float itemHeight = size_arg.y > 0.f ? size_arg.y : g_Ctx.ItemHeight;
        Vec2 size = { width, itemHeight };

        bool disabled = IsDisabled();
        Vec2 pos = g_Ctx.Cursor;
        Vec2 min = pos;
        Vec2 max = { pos.x + size.x, pos.y + size.y };

        ItemSize(min, max, size_arg.x > 0.f);
        if (size_arg.x <= 0.f && g_Ctx.InPopup && !g_Ctx.InTooltip && !g_Ctx.PopupStack.empty()) {
            float minContentWidth = MeasureTextSize(display).x + g_Ctx.Style.FramePadding.x * 2.f;
            g_Ctx.PopupStack.back().PopupMaxX = std::max(g_Ctx.PopupStack.back().PopupMaxX, pos.x + minContentWidth);
        }
        if (!ItemAdd(min, max, id, disabled)) {
            return false;
        }

        bool hovered = !disabled && IsMouseHovering(pos, size);
        if (hovered && g_Ctx.MouseDown) { g_Ctx.ActiveId = id; }
        bool clicked = hovered && g_Ctx.MouseClicked;

        if (clicked) {
            g_Ctx.IsDragging = false;
            if (p_selected) {
                *p_selected = !*p_selected;
            }
        }

        bool selected = p_selected ? *p_selected : false;

        Color bgColor = GetColor(GuiCol_Transparent);
        if (disabled) {
            if (selected) bgColor = GetColor(GuiCol_ControlDisabled);
        }
        else {
            if (hovered && selected) bgColor = GetColor(GuiCol_TabHovered);
            else if (hovered) bgColor = GetColor(GuiCol_FrameBgHovered);
            else if (selected) bgColor = GetColor(GuiCol_TabActive);
        }

        if (bgColor.a > 0.0f) {
            if (g_Ctx.InPopup && !g_Ctx.PopupStack.empty() && size_arg.x <= 0.f) {
                g_Ctx.PopupStack.back().RightAlignCmds.push_back({ GetWindowDrawList()->GetCmdBuffer().size(), RightAlignCmdType::RectBackground, pos.x + size.x, rightMargin });
            }
            GetWindowDrawList()->AddRectFilled(pos, size, bgColor, g_Ctx.Style.FrameRounding);
        }

        Color textColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);
        GetWindowDrawList()->AddText({ pos.x + g_Ctx.Style.FramePadding.x, pos.y + g_Ctx.Style.FramePadding.y + (itemHeight - g_Ctx.ItemHeight) * 0.5f }, textColor, display);

        return clicked;
    }

    inline bool Selectable(std::string_view name, bool selected, Vec2 size_arg = { 0.f, 0.f }) {
        bool temp = selected;
        return Selectable(name, &temp, size_arg);
    }

    inline bool InputTextWithHint(std::string_view name, std::string_view hint, std::string& text, ShadowInputTextFlags flags = 0, Vec2 size_arg = { 0.f, 0.f }) {
        if (!g_Ctx.InActiveTab) return false;
        std::string_view display; size_t id; ParseLabel(name, display, id);
        g_Ctx.WidgetCount++;

        float itemHeight = size_arg.y > 0.f ? size_arg.y : g_Ctx.ItemHeight;
        bool disabled = IsDisabled();
        bool noName = (flags & ShadowInputTextFlags_NoName) != 0;

        float controlOffsetX = GetControlOffsetX();
        float rightMargin = GetRightMargin();

        Vec2 pos = g_Ctx.Cursor;
        Vec2 boxPos;
        float boxWidth;

        if (noName) {
            boxPos = pos;
            boxWidth = std::max(g_Ctx.Style.InputTextMinWidth, g_Ctx.WindowPos.x + g_Ctx.WindowSize.x - rightMargin - boxPos.x);
        }
        else {
            boxPos = { g_Ctx.WindowPos.x + controlOffsetX, pos.y };
            boxWidth = std::max(g_Ctx.Style.InputTextMinWidth, g_Ctx.WindowSize.x - controlOffsetX - rightMargin);
        }

        if (size_arg.x > 0.f) boxWidth = size_arg.x;
        Vec2 boxSize = { boxWidth, itemHeight };
        Vec2 min = { std::min(pos.x, boxPos.x), pos.y };
        Vec2 max = { boxPos.x + boxSize.x, pos.y + itemHeight };

        ItemSize(min, max);
        if (!ItemAdd(min, max, id, disabled)) {
            return false;
        }

        if (!noName) {
            Color textColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);
            GetWindowDrawList()->AddText({ pos.x, pos.y + g_Ctx.Style.FramePadding.y + (itemHeight - g_Ctx.ItemHeight) * 0.5f }, textColor, display);
        }

        bool changed = InputTextEx(id, boxPos, boxSize, text, flags, false, hint);
        return changed;
    }

    inline bool InputText(std::string_view name, std::string& text, ShadowInputTextFlags flags = 0, Vec2 size_arg = { 0.f, 0.f }) {
        return InputTextWithHint(name, "", text, flags, size_arg);
    }

    inline bool InputFloat(std::string_view name, float* v, float step = 0.0f, float step_fast = 0.0f, std::string_view format = "{:.3f}", ShadowInputTextFlags flags = 0, Vec2 size_arg = { 0.f, 0.f }) {
        if (!g_Ctx.InActiveTab) return false;
        std::string_view display; size_t id; ParseLabel(name, display, id);
        g_Ctx.WidgetCount++;
        PushID(name);

        float itemHeight = size_arg.y > 0.f ? size_arg.y : g_Ctx.ItemHeight;
        bool disabled = IsDisabled();
        bool noName = (flags & ShadowInputTextFlags_NoName) != 0;

        float controlOffsetX = GetControlOffsetX();
        float rightMargin = GetRightMargin();

        Vec2 pos = g_Ctx.Cursor;
        Vec2 boxPos;
        float boxWidth;

        if (noName) {
            boxPos = pos;
            boxWidth = std::max(g_Ctx.Style.InputTextMinWidth, g_Ctx.WindowPos.x + g_Ctx.WindowSize.x - rightMargin - boxPos.x);
        }
        else {
            boxPos = { g_Ctx.WindowPos.x + controlOffsetX, pos.y };
            boxWidth = std::max(g_Ctx.Style.InputTextMinWidth, g_Ctx.WindowSize.x - controlOffsetX - rightMargin);
        }

        if (size_arg.x > 0.f) boxWidth = size_arg.x;
        Vec2 boxSize = { boxWidth, itemHeight };
        Vec2 min = { std::min(pos.x, boxPos.x), pos.y };
        Vec2 max = { boxPos.x + boxSize.x, pos.y + itemHeight };

        ItemSize(min, max);
        if (!ItemAdd(min, max, id, disabled)) {
            PopID();
            return false;
        }

        if (!noName) {
            Color textColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);
            GetWindowDrawList()->AddText({ pos.x, pos.y + g_Ctx.Style.FramePadding.y + (itemHeight - g_Ctx.ItemHeight) * 0.5f }, textColor, display);
        }

        size_t inputId = GetID("##InputFloatText");

        if (g_Ctx.ActiveInputId != inputId) {
            if ((flags & ShadowInputTextFlags_DisplayEmptyRefVal) && std::abs(*v) < g_Ctx.Style.InputFloatEmptyThreshold) {
                g_Ctx.InputBuffers[inputId] = "";
            }
            else {
                g_Ctx.InputBuffers[inputId] = std::vformat(format, std::make_format_args(*v));
            }
        }

        ShadowInputTextFlags effectiveFlags = flags | ShadowInputTextFlags_CharsScientific;

        bool changed = InputTextEx(inputId, boxPos, boxSize, g_Ctx.InputBuffers[inputId], effectiveFlags);
        bool valueChanged = false;

        if (changed && !disabled) {
            std::string& str = g_Ctx.InputBuffers[inputId];
            if (str.empty() && (flags & ShadowInputTextFlags_ParseEmptyRefVal)) {
                *v = 0.0f;
                valueChanged = true;
            }
            else if (!str.empty()) {
                float parsed;
                auto [ptr, ec] = std::from_chars(str.data(), str.data() + str.size(), parsed);
                if (ec == std::errc()) {
                    *v = parsed;
                    valueChanged = true;
                }
            }
        }

        if (g_Ctx.ActiveInputId == inputId) {
            g_Ctx.ActiveId = id;
        }

        PopID();
        return valueChanged;
    }

    inline bool Button(std::string_view name, Vec2 size_arg = { 0.f, 0.f }) {
        if (!g_Ctx.InActiveTab) return false;
        std::string_view display; size_t id; ParseLabel(name, display, id);
        g_Ctx.WidgetCount++;

        float itemHeight = size_arg.y > 0.f ? size_arg.y : g_Ctx.ItemHeight;
        bool disabled = IsDisabled();
        Vec2 pos = g_Ctx.Cursor;

        if (IsItemVerticallyClipped(itemHeight)) {
            Vec2 min = pos;
            Vec2 max = { pos.x + (size_arg.x > 0.f ? size_arg.x : 0.f), pos.y + itemHeight };
            ItemSize(min, max);
            ItemAdd(min, max, id, disabled);
            return false;
        }

        Vec2 size = { size_arg.x > 0.f ? size_arg.x : (MeasureTextSize(display).x + g_Ctx.Style.FramePadding.x * 2.f), itemHeight };

        Vec2 min = pos;
        Vec2 max = { pos.x + size.x, pos.y + size.y };

        ItemSize(min, max);
        if (!ItemAdd(min, max, id, disabled)) {
            return false;
        }

        bool hovered = !disabled && IsMouseHovering(pos, size);
        bool clicked = hovered && g_Ctx.MouseClicked;

        if (hovered && g_Ctx.MouseDown) {
            g_Ctx.ActiveId = id;
        }
        if (clicked) {
            g_Ctx.IsDragging = false;
        }

        Color bgColor = disabled ? GetColor(GuiCol_ControlDisabled) : (hovered ? GetColor(GuiCol_ButtonHovered) : GetColor(GuiCol_Button));
        Color textColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);

        GetWindowDrawList()->AddRectFilled(pos, size, bgColor, g_Ctx.Style.FrameRounding);
        GetWindowDrawList()->AddText({ pos.x + g_Ctx.Style.FramePadding.x, pos.y + g_Ctx.Style.FramePadding.y + (size.y - g_Ctx.ItemHeight) * 0.5f }, textColor, display);

        return clicked;
    }

    inline void Image(ShadowTexture texture, Vec2 size, Color color = { 1.f, 1.f, 1.f, 1.f }) {
        if (!g_Ctx.InActiveTab) return;
        g_Ctx.WidgetCount++;

        bool disabled = IsDisabled();
        Vec2 pos = g_Ctx.Cursor;
        Vec2 min = pos;
        Vec2 max = { pos.x + size.x, pos.y + size.y };

        ItemSize(min, max);
        if (!ItemAdd(min, max, ++g_Ctx.WidgetCount, disabled)) {
            return;
        }

        Color drawColor = GetColor(color);

        GetWindowDrawList()->AddTexture(pos, size, drawColor, texture);
    }

    inline bool ImageButton(std::string_view name, ShadowTexture texture, Vec2 size) {
        if (!g_Ctx.InActiveTab) return false;
        std::string_view display; size_t id; ParseLabel(name, display, id);
        g_Ctx.WidgetCount++;

        Vec2 btnSize = { size.x > 0.f ? size.x : g_Ctx.ItemHeight, size.y > 0.f ? size.y : g_Ctx.ItemHeight };
        bool disabled = IsDisabled();
        Vec2 pos = g_Ctx.Cursor;
        Vec2 min = pos;
        Vec2 max = { pos.x + btnSize.x, pos.y + btnSize.y };

        ItemSize(min, max);
        if (!ItemAdd(min, max, id, disabled)) {
            return false;
        }

        bool hovered = !disabled && IsMouseHovering(pos, btnSize);
        bool clicked = hovered && g_Ctx.MouseClicked;

        if (hovered && g_Ctx.MouseDown) {
            g_Ctx.ActiveId = id;
        }
        if (clicked) {
            g_Ctx.IsDragging = false;
        }

        Color bgColor = disabled ? GetColor(GuiCol_ControlDisabled) : (hovered ? GetColor(GuiCol_ButtonHovered) : GetColor(GuiCol_Button));
        Color tintColor = GetColor({ 1.f, 1.f, 1.f, 1.f });

        GetWindowDrawList()->AddRectFilled(pos, btnSize, bgColor, g_Ctx.Style.FrameRounding);
        GetWindowDrawList()->AddTexture(pos, btnSize, tintColor, texture);

        return clicked;
    }

    inline void Slider(std::string_view name, float* value, float min_val, float max_val, float step = 0.f, ShadowSliderFlags flags = ShadowSliderFlags_None, Vec2 size_arg = { 0.f, 0.f }) {
        if (!g_Ctx.InActiveTab) return;
        std::string_view display; size_t id; ParseLabel(name, display, id);
        g_Ctx.WidgetCount++;
        PushID(name);

        float itemHeight = size_arg.y > 0.f ? size_arg.y : g_Ctx.ItemHeight;
        bool disabled = IsDisabled();
        bool noText = (flags & ShadowSliderFlags_NoText) != 0;
        bool noRightAlign = (flags & ShadowSliderFlags_NoRightAlign) != 0;

        Vec2 pos = g_Ctx.Cursor;
        if (IsItemVerticallyClipped(itemHeight)) {
            float clippedMaxX = (size_arg.x <= 0.f)
                ? std::max(pos.x, g_Ctx.WindowPos.x + g_Ctx.WindowSize.x - GetRightMargin())
                : ((!noRightAlign ? std::max(pos.x, g_Ctx.WindowPos.x + GetControlOffsetX()) : pos.x) + size_arg.x);
            Vec2 min = pos;
            Vec2 max = { clippedMaxX, pos.y + itemHeight };
            ItemSize(min, max);
            ItemAdd(min, max, id, disabled);
            PopID();
            return;
        }

        float textWidth = 0.f;
        if (!noText && noRightAlign) {
            textWidth = MeasureTextSize(display).x;
        }

        size_t sliderInputId = GetID("##SliderInput");

        int prec = g_Ctx.Style.SliderDefaultPrecision;
        if (step > 0.f) {
            prec = 0;
            float temp = step;
            while (temp < 0.999f && prec < 5) {
                temp *= 10.0f;
                prec++;
            }
        }

        auto it_width = g_Ctx.SliderInputWidthCache.find(sliderInputId);
        if (it_width == g_Ctx.SliderInputWidthCache.end()) {
            std::string minStr = std::format("{:.{}f}", min_val, prec);
            std::string maxStr = std::format("{:.{}f}", max_val, prec);
            float wMin = MeasureTextSize(minStr).x;
            float wMax = MeasureTextSize(maxStr).x;
            g_Ctx.SliderInputWidthCache[sliderInputId] = std::max(wMin, wMax) + g_Ctx.Style.FramePadding.x * 2.f + g_Ctx.Style.SliderInputExtraWidth;
        }
        float valBoxWidth = g_Ctx.SliderInputWidthCache[sliderInputId];

        float controlOffsetX = GetControlOffsetX();
        float rightMargin = GetRightMargin();

        Vec2 sliderPos;
        float sliderWidth;

        if (noRightAlign) {
            sliderPos = { pos.x + (noText ? 0.f : textWidth + 10.f), pos.y };
            sliderWidth = std::max(g_Ctx.Style.SliderMinWidth, g_Ctx.WindowPos.x + g_Ctx.WindowSize.x - rightMargin - sliderPos.x - valBoxWidth - g_Ctx.Style.ItemSpacing.x);
        }
        else {
            sliderPos = { g_Ctx.WindowPos.x + controlOffsetX, pos.y };
            sliderWidth = std::max(g_Ctx.Style.SliderMinWidth, g_Ctx.WindowSize.x - controlOffsetX - valBoxWidth - g_Ctx.Style.ItemSpacing.x - rightMargin);
        }

        if (size_arg.x > 0.f) sliderWidth = size_arg.x;

        Vec2 size = { sliderWidth, itemHeight };
        Vec2 valBoxPos = { sliderPos.x + sliderWidth + g_Ctx.Style.ItemSpacing.x, sliderPos.y };
        Vec2 valBoxSize = { valBoxWidth, itemHeight };
        Vec2 min = { std::min(pos.x, sliderPos.x), pos.y };
        Vec2 max = { valBoxPos.x + valBoxSize.x, pos.y + itemHeight };

        ItemSize(min, max);
        if (!ItemAdd(min, max, id, disabled)) {
            PopID();
            return;
        }

        if (g_Ctx.ActiveInputId != sliderInputId) {
            g_Ctx.InputBuffers[sliderInputId] = std::format("{:.{}f}", *value, prec);
        }

        Color textColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);
        if (!noText) {
            GetWindowDrawList()->AddText({ pos.x, pos.y + g_Ctx.Style.FramePadding.y + (itemHeight - g_Ctx.ItemHeight) * 0.5f }, textColor, display);
        }

        bool hovered = !disabled && IsMouseHovering(sliderPos, size);

        if (!disabled && g_Ctx.MouseClicked) {
            if (hovered) {
                g_Ctx.DraggingSliderId = id;
                g_Ctx.ActiveDragWindowId = g_Ctx.CurrentWindow ? g_Ctx.CurrentWindow->Id : 0;
                g_Ctx.FocusedSliderId = id;
                g_Ctx.ActiveId = id;
                g_Ctx.IsDragging = false;
            }
            else if (g_Ctx.FocusedSliderId == id) g_Ctx.FocusedSliderId = 0;
        }

        if (!g_Ctx.MouseDown && g_Ctx.DraggingSliderId == id) g_Ctx.DraggingSliderId = 0;

        if (!disabled && g_Ctx.DraggingSliderId == id) {
            g_Ctx.ActiveId = id;
            float ratio = std::clamp((g_Ctx.MousePos.x - sliderPos.x) / sliderWidth, 0.f, 1.f);
            float newVal = min_val + ratio * (max_val - min_val);
            if (step > 0.f) newVal = std::round(newVal / step) * step;
            *value = std::clamp(newVal, min_val, max_val);
        }

        if (!disabled && g_Ctx.FocusedSliderId == id) {
            if (g_Ctx.KeyPressed[ShadowKey_LeftArrow]) {
                float modifyVal = *value - (step > 0.f ? step : (max_val - min_val) * g_Ctx.Style.SliderKeyboardStepRatio);
                if (step > 0.f) modifyVal = std::round(modifyVal / step) * step;
                *value = std::clamp(modifyVal, min_val, max_val);
            }
            if (g_Ctx.KeyPressed[ShadowKey_RightArrow]) {
                float modifyVal = *value + (step > 0.f ? step : (max_val - min_val) * g_Ctx.Style.SliderKeyboardStepRatio);
                if (step > 0.f) modifyVal = std::round(modifyVal / step) * step;
                *value = std::clamp(modifyVal, min_val, max_val);
            }
        }

        Color bgColor = disabled ? GetColor(GuiCol_ControlDisabled) : (hovered ? GetColor(GuiCol_FrameBgHovered) : GetColor(GuiCol_FrameBg));
        GetWindowDrawList()->AddRectFilled(sliderPos, size, bgColor, g_Ctx.Style.FrameRounding);

        float fillWidth = std::clamp((*value - min_val) / (max_val - min_val), 0.f, 1.f) * sliderWidth;
        Color grabCol = GetColor(GuiCol_SliderGrab);
        GetWindowDrawList()->AddRectFilled(sliderPos, { fillWidth, size.y }, grabCol, g_Ctx.Style.FrameRounding, ShadowDrawFlags_RoundCornersLeft);

        float knobWidth = g_Ctx.Style.SliderKnobWidth;
        float knobX = sliderPos.x + fillWidth - knobWidth * 0.5f;
        knobX = std::clamp(knobX, sliderPos.x, sliderPos.x + sliderWidth - knobWidth);

        if (g_Ctx.FocusedSliderId == id) {
            Color border = GetColor(GuiCol_Border);
            GetWindowDrawList()->AddRect(sliderPos, size, border, g_Ctx.Style.SliderFocusBorderThickness, g_Ctx.Style.FrameRounding);
        }

        Color knobCol = GetColor(GuiCol_SliderKnob);
        GetWindowDrawList()->AddRectFilled({ knobX, sliderPos.y }, { knobWidth, size.y }, knobCol, g_Ctx.Style.GrabRounding);

        bool changed = InputTextEx(sliderInputId, valBoxPos, valBoxSize, g_Ctx.InputBuffers[sliderInputId], ShadowInputTextFlags_CharsDecimal | ShadowInputTextFlags_AlignCenter);

        if (changed && !disabled) {
            const std::string& str = g_Ctx.InputBuffers[sliderInputId];
            float newVal;
            auto [ptr, ec] = std::from_chars(str.data(), str.data() + str.size(), newVal);

            if (ec == std::errc() && ptr > str.data()) {
                if (step > 0.f) newVal = std::round(newVal / step) * step;
                *value = std::clamp(newVal, min_val, max_val);
            }
        }

        if (g_Ctx.ActiveInputId == sliderInputId) {
            g_Ctx.ActiveId = id;
        }

        PopID();
    }

    inline void RenderColorPickerPopup(float* r, float* g, float* b, float* a) {
        PushStyleVar(GuiStyleVar_WindowPadding, { 0.f, 0.f });

        if (BeginPopup("##ColorPickerPopup")) {
            float safePad = CalcRoundedCornerSafePadding(g_Ctx.CurrentWindowRounding);
            float padding = std::max(g_Ctx.Style.CPPadding, safePad);
            float svSize = g_Ctx.Style.CPSVSize;
            float hueWidth = g_Ctx.Style.CPHueWidth;
            float alphaWidth = g_Ctx.Style.CPAlphaWidth;
            float spacing = g_Ctx.Style.CPSpacing;

            float hexBoxHeight = std::max(g_Ctx.Style.ColorPickerHexBoxMinHeight, g_Ctx.ItemHeight + g_Ctx.Style.ColorPickerHexBoxExtraHeight);
            float popupWidth = padding * 2.f + svSize + spacing * 2.f + hueWidth + alphaWidth;
            float popupHeight = padding * 2.f + svSize + spacing + hexBoxHeight;

            Vec2 popupPos = g_Ctx.WindowPos;
            Vec2 svPos = { popupPos.x + padding, popupPos.y + padding };
            Vec2 huePos = { svPos.x + svSize + spacing, svPos.y };
            Vec2 alphaPos = { huePos.x + hueWidth + spacing, svPos.y };
            Vec2 hexPos = { svPos.x, svPos.y + svSize + spacing };
            Vec2 hexSize = { popupWidth - padding * 2.f, hexBoxHeight };

            bool svHovered = IsMouseHovering(svPos, { svSize, svSize });
            bool hueHovered = IsMouseHovering(huePos, { hueWidth, svSize });
            bool alphaHovered = IsMouseHovering(alphaPos, { alphaWidth, svSize });

            if (g_Ctx.MouseDown) {
                if (!g_Ctx.IsDraggingSV && !g_Ctx.IsDraggingHue && !g_Ctx.IsDraggingAlpha) {
                    if (g_Ctx.MouseClicked) {
                        if (svHovered) {
                            g_Ctx.IsDraggingSV = true;
                            g_Ctx.IsDragging = false;
                            g_Ctx.MouseClicked = false;
                        }
                        else if (hueHovered) {
                            g_Ctx.IsDraggingHue = true;
                            g_Ctx.IsDragging = false;
                            g_Ctx.MouseClicked = false;
                        }
                        else if (alphaHovered) {
                            g_Ctx.IsDraggingAlpha = true;
                            g_Ctx.IsDragging = false;
                            g_Ctx.MouseClicked = false;
                        }
                    }
                }

                if (g_Ctx.IsDraggingSV) {
                    g_Ctx.ColorPickerS = std::clamp((g_Ctx.MousePos.x - svPos.x) / svSize, 0.f, 1.f);
                    g_Ctx.ColorPickerV = 1.0f - std::clamp((g_Ctx.MousePos.y - svPos.y) / svSize, 0.f, 1.f);
                    HSVtoRGB(g_Ctx.ColorPickerH, g_Ctx.ColorPickerS, g_Ctx.ColorPickerV, *r, *g, *b);
                }
                else if (g_Ctx.IsDraggingHue) {
                    g_Ctx.ColorPickerH = std::clamp((g_Ctx.MousePos.y - huePos.y) / svSize, 0.f, 1.f);
                    HSVtoRGB(g_Ctx.ColorPickerH, g_Ctx.ColorPickerS, g_Ctx.ColorPickerV, *r, *g, *b);
                }
                else if (g_Ctx.IsDraggingAlpha) {
                    if (a) {
                        *a = 1.0f - std::clamp((g_Ctx.MousePos.y - alphaPos.y) / svSize, 0.f, 1.f);
                    }
                }
            }
            else {
                g_Ctx.IsDraggingSV = false;
                g_Ctx.IsDraggingHue = false;
                g_Ctx.IsDraggingAlpha = false;
            }

            Color cbLight = GetColor(GuiCol_CheckerboardLight);
            Color cbDark = GetColor(GuiCol_CheckerboardDark);
            int checkerSize = g_Ctx.Style.ColorPickerCheckerSize;

            float pickerAlpha = GetColor(GuiCol_ColorPickerLight).a;
            Color shadowCol = GetColor(GuiCol_ColorPickerShadow);

            int svSteps = std::max(2, static_cast<int>(svSize));
            float svStepSize = svSize / svSteps;

            for (int i = 0; i < svSteps; ++i) {
                float s = (float)i / (svSteps - 1);
                float pr, pg, pb;
                HSVtoRGB(g_Ctx.ColorPickerH, s, 1.0f, pr, pg, pb);
                GetWindowDrawList()->AddRectFilled({ svPos.x + i * svStepSize, svPos.y }, { svStepSize, svSize }, { pr, pg, pb, pickerAlpha });
            }
            for (int j = 0; j < svSteps; ++j) {
                float v = 1.0f - (float)j / (svSteps - 1);
                float drawAlpha = 1.0f - v;
                GetWindowDrawList()->AddRectFilled({ svPos.x, svPos.y + j * svStepSize }, { svSize, svStepSize }, { shadowCol.r, shadowCol.g, shadowCol.b, drawAlpha * shadowCol.a });
            }

            int hueSteps = std::max(2, static_cast<int>(svSize));
            float hueStepSize = svSize / hueSteps;
            for (int i = 0; i < hueSteps; ++i) {
                float h = (float)i / (hueSteps - 1);
                float pr, pg, pb;
                HSVtoRGB(h, 1.f, 1.f, pr, pg, pb);
                GetWindowDrawList()->AddRectFilled({ huePos.x, huePos.y + i * hueStepSize }, { hueWidth, hueStepSize }, { pr, pg, pb, pickerAlpha });
            }

            int alphaSteps = std::max(2, static_cast<int>(svSize));
            float alphaStepSize = svSize / alphaSteps;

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

                    float finalR = *r * drawAlpha + bgCol.r * (1.f - drawAlpha);
                    float finalG = *g * drawAlpha + bgCol.g * (1.f - drawAlpha);
                    float finalB = *b * drawAlpha + bgCol.b * (1.f - drawAlpha);

                    GetWindowDrawList()->AddRectFilled({ drawX, drawY }, { w, alphaStepSize }, { finalR, finalG, finalB, pickerAlpha });
                }
            }

            size_t hexId = GetID("##HexInput");
            if (g_Ctx.ActiveInputId != hexId) {
                uint8_t r8 = static_cast<uint8_t>(*r * 255.f);
                uint8_t g8 = static_cast<uint8_t>(*g * 255.f);
                uint8_t b8 = static_cast<uint8_t>(*b * 255.f);
                uint8_t a8 = a ? static_cast<uint8_t>(*a * 255.f) : 255;
                g_Ctx.InputBuffers[hexId] = std::format("{:02X}{:02X}{:02X}{:02X}", r8, g8, b8, a8);
            }

            bool hexChanged = InputTextEx(hexId, hexPos, hexSize, g_Ctx.InputBuffers[hexId], ShadowInputTextFlags_CharsHexadecimal | ShadowInputTextFlags_CharsUppercase, true);
            if (hexChanged) {
                ApplyHexInput(hexId);
            }

            // 绘制 SV 选择器的 Cursor
            Vec2 cursorSV = { svPos.x + g_Ctx.ColorPickerS * svSize, svPos.y + (1.f - g_Ctx.ColorPickerV) * svSize };
            float cursorOuterHalf = g_Ctx.Style.ColorPickerCursorSize * 0.5f;
            float cursorInnerHalf = g_Ctx.Style.ColorPickerCursorInnerSize * 0.5f;
            float cursorCenterHalf = g_Ctx.Style.ColorPickerCursorCenterSize * 0.5f;
            GetWindowDrawList()->AddRect({ cursorSV.x - cursorOuterHalf, cursorSV.y - cursorOuterHalf }, { g_Ctx.Style.ColorPickerCursorSize, g_Ctx.Style.ColorPickerCursorSize }, GetColor(GuiCol_ColorPickerDark));
            GetWindowDrawList()->AddRect({ cursorSV.x - cursorInnerHalf, cursorSV.y - cursorInnerHalf }, { g_Ctx.Style.ColorPickerCursorInnerSize, g_Ctx.Style.ColorPickerCursorInnerSize }, GetColor(GuiCol_ColorPickerLight));
            GetWindowDrawList()->AddRectFilled({ cursorSV.x - cursorCenterHalf, cursorSV.y - cursorCenterHalf }, { g_Ctx.Style.ColorPickerCursorCenterSize, g_Ctx.Style.ColorPickerCursorCenterSize }, { *r, *g, *b, pickerAlpha });

            // 绘制 Hue 选择器的 Cursor
            Vec2 cursorHue = { huePos.x - cursorCenterHalf, huePos.y + g_Ctx.ColorPickerH * svSize - cursorCenterHalf };
            GetWindowDrawList()->AddRect(cursorHue, { hueWidth + g_Ctx.Style.ColorPickerCursorCenterSize, g_Ctx.Style.ColorPickerCursorCenterSize }, GetColor(GuiCol_ColorPickerDark));
            GetWindowDrawList()->AddRect({ cursorHue.x + g_Ctx.Style.SliderFocusBorderThickness, cursorHue.y + g_Ctx.Style.SliderFocusBorderThickness }, { hueWidth + g_Ctx.Style.ColorPickerCursorCenterSize - g_Ctx.Style.SliderFocusBorderThickness * 2.f, g_Ctx.Style.ColorPickerCursorCenterSize - g_Ctx.Style.SliderFocusBorderThickness * 2.f }, GetColor(GuiCol_ColorPickerLight));

            if (a) {
                Vec2 cursorAlpha = { alphaPos.x - cursorCenterHalf, alphaPos.y + (1.f - *a) * svSize - cursorCenterHalf };
                GetWindowDrawList()->AddRect(cursorAlpha, { alphaWidth + g_Ctx.Style.ColorPickerCursorCenterSize, g_Ctx.Style.ColorPickerCursorCenterSize }, GetColor(GuiCol_ColorPickerDark));
                GetWindowDrawList()->AddRect({ cursorAlpha.x + g_Ctx.Style.SliderFocusBorderThickness, cursorAlpha.y + g_Ctx.Style.SliderFocusBorderThickness }, { alphaWidth + g_Ctx.Style.ColorPickerCursorCenterSize - g_Ctx.Style.SliderFocusBorderThickness * 2.f, g_Ctx.Style.ColorPickerCursorCenterSize - g_Ctx.Style.SliderFocusBorderThickness * 2.f }, GetColor(GuiCol_ColorPickerLight));
            }

            SetCursorScreenPos({ g_Ctx.Cursor.x, popupPos.y + popupHeight - safePad });
            g_Ctx.LastItemMaxX = popupPos.x + popupWidth - safePad;
            g_Ctx.PopupStack.back().PopupMaxX = popupPos.x + popupWidth - safePad;
        }
        EndPopup();
        PopStyleVar();
    }

    inline void ColorPicker(std::string_view name, float* r, float* g, float* b, float* a, ShadowColorPickerFlags flags = ShadowColorPickerFlags_None, Vec2 size_arg = { 0.f, 0.f }) {
        if (!g_Ctx.InActiveTab) return;
        std::string_view display; size_t id; ParseLabel(name, display, id);
        g_Ctx.WidgetCount++;
        PushID(name);

        float itemHeight = size_arg.y > 0.f ? size_arg.y : g_Ctx.ItemHeight;
        bool disabled = IsDisabled();
        bool noText = (flags & ShadowColorPickerFlags_NoText) != 0;
        bool noRightAlign = (flags & ShadowColorPickerFlags_NoRightAlign) != 0;

        Vec2 pos = g_Ctx.Cursor;
        Vec2 boxSize = { size_arg.x > 0.f ? size_arg.x : itemHeight, itemHeight };

        if (IsItemVerticallyClipped(itemHeight)) {
            float clippedMaxX = !noRightAlign
                ? std::max(pos.x, g_Ctx.WindowPos.x + g_Ctx.WindowSize.x - GetRightMargin())
                : (pos.x + boxSize.x);
            Vec2 min = pos;
            Vec2 max = { clippedMaxX, pos.y + itemHeight };
            ItemSize(min, max);
            ItemAdd(min, max, id, disabled);
            if (IsPopupOpen("##ColorPickerPopup")) {
                RenderColorPickerPopup(r, g, b, a);
            }
            PopID();
            return;
        }

        float textWidth = 0.f;
        if (!noText && noRightAlign) {
            textWidth = MeasureTextSize(display).x;
        }

        Vec2 boxPos;

        if (noRightAlign) {
            boxPos = { pos.x + (noText ? 0.f : textWidth + 10.f), pos.y };
        }
        else {
            float rightMargin = GetRightMargin();
            boxPos = { g_Ctx.WindowPos.x + g_Ctx.WindowSize.x - rightMargin - boxSize.x, pos.y };
        }

        Vec2 min = { std::min(pos.x, boxPos.x), pos.y };
        Vec2 max = { boxPos.x + boxSize.x, pos.y + itemHeight };

        ItemSize(min, max);
        if (!ItemAdd(min, max, id, disabled)) {
            if (IsPopupOpen("##ColorPickerPopup")) {
                RenderColorPickerPopup(r, g, b, a);
            }
            PopID();
            return;
        }

        if (!noText) {
            Color textColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);
            GetWindowDrawList()->AddText({ pos.x, pos.y + g_Ctx.Style.FramePadding.y + (itemHeight - g_Ctx.ItemHeight) * 0.5f }, textColor, display);
        }

        bool hovered = !disabled && IsMouseHovering(boxPos, boxSize);

        if (hovered && g_Ctx.MouseDown) {
            g_Ctx.ActiveId = id;
        }

        if (hovered && g_Ctx.MouseClicked) {
            g_Ctx.IsDragging = false;

            if (IsPopupOpen("##ColorPickerPopup")) {
                CloseCurrentPopup();
            }
            else {
                OpenPopup("##ColorPickerPopup");

                g_Ctx.ColorPickerR = r; g_Ctx.ColorPickerG = g; g_Ctx.ColorPickerB = b; g_Ctx.ColorPickerA = a;
                RGBtoHSV(*r, *g, *b, g_Ctx.ColorPickerH, g_Ctx.ColorPickerS, g_Ctx.ColorPickerV);

                float padding = g_Ctx.Style.CPPadding;
                float svSize = g_Ctx.Style.CPSVSize;
                float hueWidth = g_Ctx.Style.CPHueWidth;
                float alphaWidth = g_Ctx.Style.CPAlphaWidth;
                float spacing = g_Ctx.Style.CPSpacing;

                float hexBoxHeight = std::max(g_Ctx.Style.ColorPickerHexBoxMinHeight, g_Ctx.ItemHeight + g_Ctx.Style.ColorPickerHexBoxExtraHeight);
                float popupWidth = padding * 2.f + svSize + spacing * 2.f + hueWidth + alphaWidth;
                float popupHeight = padding * 2.f + svSize + spacing + hexBoxHeight;
                float safePad = CalcRoundedCornerSafePadding(CalcEffectiveRounding(g_Ctx.Style.PopupRounding, { popupWidth, popupHeight }));
                if (safePad > padding) {
                    float extra = (safePad - padding) * 2.f;
                    popupWidth += extra;
                    popupHeight += extra;
                }

                SetNextWindowPos({ boxPos.x + boxSize.x + g_Ctx.Style.ItemSpacing.x, boxPos.y + itemHeight + g_Ctx.Style.PopupHeightExtra });
                SetNextWindowSize({ popupWidth, popupHeight });
            }
            g_Ctx.MouseClicked = false;
        }

        float globalAlpha = GetColor(GuiCol_ColorPickerLight).a;

        Color cbLight = GetColor(GuiCol_CheckerboardLight);
        Color cbDark = GetColor(GuiCol_CheckerboardDark);

        float currentA = a ? *a : 1.0f;
        int checkerSize = g_Ctx.Style.ColorPickerCheckerSize;

        if (currentA >= 1.0f) {
            GetWindowDrawList()->AddRectFilled(boxPos, boxSize, { *r, *g, *b, globalAlpha });
        }
        else {
            for (int y = 0; y < boxSize.y; y += checkerSize) {
                for (int x = 0; x < boxSize.x; x += checkerSize) {
                    bool isWhite = ((x / checkerSize) + (y / checkerSize)) % 2 == 0;
                    Color bgCol = isWhite ? cbLight : cbDark;

                    float finalR = *r * currentA + bgCol.r * (1.f - currentA);
                    float finalG = *g * currentA + bgCol.g * (1.f - currentA);
                    float finalB = *b * currentA + bgCol.b * (1.f - currentA);

                    float drawX = boxPos.x + x;
                    float drawY = boxPos.y + y;
                    float w = std::min((float)checkerSize, boxSize.x - x);
                    float h = std::min((float)checkerSize, boxSize.y - y);

                    GetWindowDrawList()->AddRectFilled({ drawX, drawY }, { w, h }, { finalR, finalG, finalB, globalAlpha });
                }
            }
        }

        if (hovered || IsPopupOpen("##ColorPickerPopup")) {
            Color border = GetColor(GuiCol_Border);
            GetWindowDrawList()->AddRect(boxPos, boxSize, border, 1.0f, g_Ctx.Style.FrameRounding);
        }

        RenderColorPickerPopup(r, g, b, a);

        PopID();
    }

    inline void ColorPicker(std::string_view name, Color* color, ShadowColorPickerFlags flags = ShadowColorPickerFlags_None, Vec2 size_arg = { 0.f, 0.f }) {
        if (color) {
            ColorPicker(name, &color->r, &color->g, &color->b, &color->a, flags, size_arg);
        }
    }

    inline bool HotKey(std::string_view name, int* hotkey, ShadowHotkeyFlags flags = ShadowHotkeyFlags_None, Vec2 size_arg = { 0.f, 0.f }) {
        RegisterHotkey(hotkey, nullptr, nullptr);

        if (!g_Ctx.InActiveTab) return false;
        std::string_view display; size_t id; ParseLabel(name, display, id);
        g_Ctx.WidgetCount++;

        float itemHeight = size_arg.y > 0.f ? size_arg.y : g_Ctx.ItemHeight;
        bool disabled = IsDisabled();
        bool noText = (flags & ShadowHotkeyFlags_NoText) != 0;
        bool noRightAlign = (flags & ShadowHotkeyFlags_NoRightAlign) != 0;

        Vec2 pos = g_Ctx.Cursor;
        if (IsItemVerticallyClipped(itemHeight)) {
            float clippedMaxX = !noRightAlign
                ? std::max(pos.x, g_Ctx.WindowPos.x + g_Ctx.WindowSize.x - GetRightMargin())
                : (pos.x + (size_arg.x > 0.f ? size_arg.x : 0.f));
            Vec2 min = pos;
            Vec2 max = { clippedMaxX, pos.y + itemHeight };
            ItemSize(min, max);
            ItemAdd(min, max, id, disabled);
            return (*hotkey > ShadowKey_None && *hotkey < ShadowKey_COUNT) && g_Ctx.KeyStates[*hotkey];
        }

        float textWidth = 0.f;
        if (!noText && noRightAlign) {
            textWidth = MeasureTextSize(display).x;
        }

        bool isAssigning = (g_Ctx.AssigningHotkey == hotkey);
        std::string keyName = isAssigning ? "[Press Key]" : std::format("[{}]", GetKeyName(*hotkey));

        Vec2 btnSize = { size_arg.x > 0.f ? size_arg.x : (MeasureTextSize(keyName).x + g_Ctx.Style.FramePadding.x * 2.f), itemHeight };
        Vec2 btnPos;

        if (noRightAlign) {
            btnPos = { pos.x + (noText ? 0.f : textWidth + g_Ctx.Style.LabelSpacing), pos.y };
        }
        else {
            float rightMargin = GetRightMargin();
            btnPos = { g_Ctx.WindowPos.x + g_Ctx.WindowSize.x - rightMargin - btnSize.x, pos.y };
        }

        Vec2 min = { std::min(pos.x, btnPos.x), pos.y };
        Vec2 max = { btnPos.x + btnSize.x, pos.y + itemHeight };

        ItemSize(min, max);
        if (!ItemAdd(min, max, id, disabled)) {
            return false;
        }

        Color textColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);

        if (!noText) {
            GetWindowDrawList()->AddText({ pos.x, pos.y + g_Ctx.Style.FramePadding.y + (itemHeight - g_Ctx.ItemHeight) * 0.5f }, textColor, display);
        }

        bool btnHovered = !disabled && IsMouseHovering(btnPos, btnSize);
        if (btnHovered && g_Ctx.MouseDown) {
            g_Ctx.ActiveId = id;
        }
        if (btnHovered && g_Ctx.MouseClicked) {
            g_Ctx.IsDragging = false;
            g_Ctx.AssigningHotkey = hotkey;
            g_Ctx.MouseClicked = false;
        }

        Color bgColor = disabled ? GetColor(GuiCol_ControlDisabled) : (btnHovered ? GetColor(GuiCol_ButtonHovered) : GetColor(GuiCol_Button));
        GetWindowDrawList()->AddRectFilled(btnPos, btnSize, bgColor, g_Ctx.Style.FrameRounding);
        GetWindowDrawList()->AddText({ btnPos.x + g_Ctx.Style.FramePadding.x, btnPos.y + g_Ctx.Style.FramePadding.y + (itemHeight - g_Ctx.ItemHeight) * 0.5f }, textColor, keyName);

        return (*hotkey > ShadowKey_None && *hotkey < ShadowKey_COUNT) && g_Ctx.KeyStates[*hotkey];
    }

    inline void RenderHotkeyModePopup(HotkeyMode* hotkey_mode) {
        static constexpr std::array<std::string_view, 5> modeStrs = { "None", "Hold On", "Toggle On", "Hold Off", "Always On" };
        PushStyleVar(GuiStyleVar_WindowPadding, { 0.f, 0.f });

        // 限制其拖拽
        if (BeginPopup("##HotkeyModePopup", ShadowWindowFlags_NoMove)) {
            for (size_t i = 0; i < modeStrs.size(); ++i) {
                Vec2 itemPos = g_Ctx.Cursor;
                bool itemHovered = IsMouseHovering(itemPos, { g_Ctx.Style.HotkeyModePopupWidth, g_Ctx.ItemHeight });
                bool isCurrentItem = (*hotkey_mode == static_cast<HotkeyMode>(i));

                if (itemHovered) {
                    GetWindowDrawList()->AddRectFilled(itemPos, { g_Ctx.Style.HotkeyModePopupWidth, g_Ctx.ItemHeight }, GetColor(GuiCol_FrameBgHovered), g_Ctx.Style.FrameRounding);
                    if (g_Ctx.MouseClicked) {
                        *hotkey_mode = static_cast<HotkeyMode>(i);
                        CloseCurrentPopup();
                        g_Ctx.MouseClicked = false;
                    }
                }
                else if (isCurrentItem) {
                    GetWindowDrawList()->AddRectFilled(itemPos, { g_Ctx.Style.HotkeyModePopupWidth, g_Ctx.ItemHeight }, GetColor(GuiCol_DropdownActive), g_Ctx.Style.FrameRounding);
                }

                Color textCol = isCurrentItem ? GetColor(GuiCol_TextHighlight) : GetColor(GuiCol_Text);
                GetWindowDrawList()->AddText({ itemPos.x + g_Ctx.Style.FramePadding.x, itemPos.y + g_Ctx.Style.FramePadding.y }, textCol, modeStrs[i]);

                SetCursorPosY(GetCursorPosY() + g_Ctx.ItemHeight);
            }
            g_Ctx.LastItemMaxX = g_Ctx.Cursor.x + g_Ctx.Style.HotkeyModePopupWidth;
            g_Ctx.PopupStack.back().PopupMaxX = g_Ctx.Cursor.x + g_Ctx.Style.HotkeyModePopupWidth;
        }
        EndPopup();
        PopStyleVar();
    }

    inline void HotKey(std::string_view name, int* hotkey, bool* is_active, HotkeyMode* hotkey_mode, ShadowHotkeyFlags flags = ShadowHotkeyFlags_None, Vec2 size_arg = { 0.f, 0.f }) {
        RegisterHotkey(hotkey, hotkey_mode, is_active);

        if (!g_Ctx.InActiveTab) return;
        std::string_view display; size_t id; ParseLabel(name, display, id);
        g_Ctx.WidgetCount++;
        PushID(name);

        float itemHeight = size_arg.y > 0.f ? size_arg.y : g_Ctx.ItemHeight;
        bool disabled = IsDisabled();
        bool noText = (flags & ShadowHotkeyFlags_NoText) != 0;
        bool noRightAlign = (flags & ShadowHotkeyFlags_NoRightAlign) != 0;
        bool noStateDisplay = (flags & ShadowHotkeyFlags_NoStateDisplay) != 0;

        Vec2 pos = g_Ctx.Cursor;
        if (IsItemVerticallyClipped(itemHeight)) {
            float clippedMaxX = !noRightAlign
                ? std::max(pos.x, g_Ctx.WindowPos.x + g_Ctx.WindowSize.x - GetRightMargin())
                : (pos.x + (size_arg.x > 0.f ? size_arg.x : 0.f));
            Vec2 min = pos;
            Vec2 max = { clippedMaxX, pos.y + itemHeight };
            ItemSize(min, max);
            ItemAdd(min, max, id, disabled);
            if (IsPopupOpen("##HotkeyModePopup")) {
                RenderHotkeyModePopup(hotkey_mode);
            }
            PopID();
            return;
        }

        float textWidth = 0.f;
        if (!noText && noRightAlign) {
            textWidth = MeasureTextSize(display).x;
        }

        bool isAssigning = (g_Ctx.AssigningHotkey == hotkey);
        static constexpr std::array<std::string_view, 5> modeStrs = { "None", "Hold On", "Toggle On", "Hold Off", "Always On" };

        std::string keyName = isAssigning ? "[Press Key]" : std::format("[{}]", GetKeyName(*hotkey));
        Vec2 btnSize = { size_arg.x > 0.f ? size_arg.x : (MeasureTextSize(keyName).x + g_Ctx.Style.FramePadding.x * 2.f), itemHeight };

        float dotSize = std::max(g_Ctx.Style.HotkeyDotSizeMin, itemHeight * g_Ctx.Style.HotkeyDotSizeRatio);
        float dotOffset = (itemHeight - dotSize) / 2.f;

        Vec2 btnPos;
        if (noRightAlign) {
            btnPos = { pos.x + (noText ? 0.f : textWidth + g_Ctx.Style.LabelSpacing), pos.y };
        }
        else {
            float rightMargin = GetRightMargin();
            if (noStateDisplay) {
                btnPos = { g_Ctx.WindowPos.x + g_Ctx.WindowSize.x - rightMargin - btnSize.x, pos.y };
            }
            else {
                btnPos = { g_Ctx.WindowPos.x + g_Ctx.WindowSize.x - rightMargin - dotSize - g_Ctx.Style.ItemSpacing.x - btnSize.x, pos.y };
            }
        }

        float maxX = noStateDisplay ? (btnPos.x + btnSize.x) : (btnPos.x + btnSize.x + g_Ctx.Style.ItemSpacing.x + dotSize);
        Vec2 min = { std::min(pos.x, btnPos.x), pos.y };
        Vec2 max = { maxX, pos.y + itemHeight };

        ItemSize(min, max);
        if (!ItemAdd(min, max, id, disabled)) {
            if (IsPopupOpen("##HotkeyModePopup")) {
                RenderHotkeyModePopup(hotkey_mode);
            }
            PopID();
            return;
        }

        Color textColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);

        if (!noText) {
            GetWindowDrawList()->AddText({ pos.x, pos.y + g_Ctx.Style.FramePadding.y + (itemHeight - g_Ctx.ItemHeight) * 0.5f }, textColor, display);
        }

        bool btnHovered = !disabled && IsMouseHovering(btnPos, btnSize);
        if (btnHovered && g_Ctx.MouseDown) {
            g_Ctx.ActiveId = id;
        }

        if (btnHovered) {
            if (g_Ctx.MouseClicked) {
                g_Ctx.IsDragging = false;
                g_Ctx.AssigningHotkey = hotkey;
                g_Ctx.MouseClicked = false;
            }
            else if (g_Ctx.RightMouseClicked) {
                g_Ctx.IsDragging = false;

                if (IsPopupOpen("##HotkeyModePopup")) {
                    CloseCurrentPopup();
                }
                else {
                    OpenPopup("##HotkeyModePopup");
                    SetNextWindowPos({ btnPos.x, btnPos.y + btnSize.y });
                    SetNextWindowSize({ g_Ctx.Style.HotkeyModePopupWidth, modeStrs.size() * g_Ctx.ItemHeight });
                }
                g_Ctx.RightMouseClicked = false;
            }
        }

        Color bgColor = disabled ? GetColor(GuiCol_ControlDisabled) : (btnHovered ? GetColor(GuiCol_ButtonHovered) : GetColor(GuiCol_Button));
        GetWindowDrawList()->AddRectFilled(btnPos, btnSize, bgColor, g_Ctx.Style.FrameRounding);
        GetWindowDrawList()->AddText({ btnPos.x + g_Ctx.Style.FramePadding.x, btnPos.y + g_Ctx.Style.FramePadding.y + (itemHeight - g_Ctx.ItemHeight) * 0.5f }, textColor, keyName);

        RenderHotkeyModePopup(hotkey_mode);

        bool validKey = (*hotkey > ShadowKey_None && *hotkey < ShadowKey_COUNT);
        switch (*hotkey_mode) {
        case HotkeyMode::None:      *is_active = false; break;
        case HotkeyMode::HoldOn:    *is_active = validKey && g_Ctx.KeyStates[*hotkey]; break;
        case HotkeyMode::HoldOff:   *is_active = validKey && !g_Ctx.KeyStates[*hotkey]; break;
        case HotkeyMode::ToggleOn:  *is_active = validKey && g_Ctx.HotkeyToggles[*hotkey]; break;
        case HotkeyMode::AlwaysOn:  *is_active = true; break;
        }

        if (!noStateDisplay) {
            Color indicatorColor = GetColor(*is_active ? GuiCol_ActiveIndicator : GuiCol_InactiveIndicator);
            GetWindowDrawList()->AddRectFilled({ btnPos.x + btnSize.x + g_Ctx.Style.ItemSpacing.x, pos.y + dotOffset }, { dotSize, dotSize }, indicatorColor, g_Ctx.Style.FrameRounding);
        }

        PopID();
    }
}