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
#include <cstddef>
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

    // 自动尺寸弹窗布局阶段的临时裁剪右/下边界，防止首帧或内容扩张时文本与控件被提前裁剪/丢弃
    constexpr float POPUP_AUTO_SIZE_CLIP_MAX = 1e9f;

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

    struct TabBarState {
        size_t ParentTabBarId = 0;
        ShadowTabBarFlags ParentTabBarFlags = ShadowTabBarFlags_None;
        Vec2 ParentTabBarOrigin = { 0.f, 0.f };
        float ParentTabBarViewWidth = 0.f;
        float ParentTabBarContentWidthAccum = 0.f;
        bool ParentTabBarNeedsScrollbar = false;
        bool ParentInActiveTab = true;
        bool ParentIsScrollApplied = true;
        bool IsTopLevelTabBar = false;
        bool Skipped = false;
        bool HasActiveTabBodyThisFrame = false;
        Vec2 BodyClipMin = { 0.f, 0.f };
        Vec2 BodyClipMax = { 0.f, 0.f };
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

        Vec2 LastItemMin = { 0.f, 0.f };
        Vec2 LastItemMax = { 0.f, 0.f };
        size_t LastItemId = 0;
        bool LastItemDisabled = false;
        bool LastItemClicked[ShadowMouseButton_COUNT] = { false };

        bool Closed;

        // 消除1帧闪烁：记录当前弹窗背景绘制指令的索引以及初始裁剪框
        size_t BgBorderCmdIdx;
        size_t BgBorderCmdCount = 0;
        size_t BgFilledCmdIdx;
        Vec2 PopupOldClipMax;
        float PopupMaxX;
        size_t ListBoxDepth = 0;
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

    struct ShadowIO {
        Vec2 DisplaySize{ 0.f, 0.f };
        float DeltaTime = 0.0f;
        ShadowConfigFlags ConfigFlags = ShadowConfigFlags_None;
        bool MouseDrawCursor = false;
        BackendRenderer BackendRenderer = BackendRenderer::None;
        BackendPlatform BackendPlatform = BackendPlatform::None;
        void* PlatformHandle = nullptr;
    };

    // 存储热键的完整信息（包括模式指针和is_active指针）
    struct RegisteredHotkeyInfo {
        int* hotkey;
        HotkeyMode* mode;
        bool* is_active;
    };

    struct SliderInputWidthKey {
        float MinVal = 0.f;
        float MaxVal = 0.f;
        int Precision = 0;
        ShadowFont Font{};
        float FontScale = 1.0f;
        bool NoSDF = false;
        float FramePaddingX = 0.f;
        float ExtraWidth = 0.f;

        bool operator==(const SliderInputWidthKey& other) const noexcept = default;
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

        ShadowIO IO;
        ShadowDrawData DrawData;
        std::vector<RegisteredHotkeyInfo> RegisteredHotkeyInfos;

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
        bool MenuBarClickPending = false;
        size_t ActiveMenuBarWindowId = 0;
        Vec2 ActiveMenuBarMin = { 0.f, 0.f };
        Vec2 ActiveMenuBarMax = { 0.f, 0.f };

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
        std::unordered_map<size_t, SliderInputWidthKey> SliderInputWidthKeyCache;

        ShadowWindowFlags CurrentWindowFlags = ShadowWindowFlags_None;
        ShadowTabBarFlags CurrentTabBarFlags = ShadowTabBarFlags_None;
        size_t CurrentTabBarId = 0;
        std::vector<TabBarState> TabBarStateStack;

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
        std::unordered_map<size_t, float> TabBarContentWidth;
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

    // 1. 无依赖纯工具函数
    // 哈希与字符编码 / UTF-8
    inline constexpr size_t HashString(std::string_view str) noexcept {
        size_t hash = 14695981039346656037ULL;
        for (char c : str) {
            hash ^= static_cast<size_t>(c);
            hash *= 1099511628211ULL;
        }
        return hash;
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

    inline std::wstring ToWString(std::string_view utf8_str) {
        if (utf8_str.empty()) return L"";
        std::wstring result;
        result.reserve(utf8_str.size());
        size_t pos = 0;
        while (pos < utf8_str.size()) {
            size_t nextPos = pos;
            uint32_t cp = DecodeUTF8Codepoint(utf8_str, pos, nextPos);
            pos = nextPos;

            if constexpr (sizeof(wchar_t) == 2) {
                if (cp <= 0xFFFF) {
                    result.push_back(static_cast<wchar_t>(cp));
                }
                else if (cp <= UNICODE_MAX_CODEPOINT) {
                    cp -= UNICODE_BMP_SUPPLEMENT_BASE;
                    result.push_back(static_cast<wchar_t>(UNICODE_SURROGATE_HIGH_MIN + (cp >> 10)));
                    result.push_back(static_cast<wchar_t>(UNICODE_SURROGATE_LOW_MIN + (cp & 0x3FF)));
                }
                else {
                    result.push_back(static_cast<wchar_t>(UNICODE_REPLACEMENT_CHAR));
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

    // 按键名称映射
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

    // 颜色空间转换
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

    // 纯几何与曲线细分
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

    // 2. 全局上下文、主题与生命周期
    inline thread_local GuiContext* g_CurrentContext = nullptr;

    inline GuiContext* GetCurrentContext() {
        return g_CurrentContext;
    }

    inline void SetCurrentContext(GuiContext* ctx) {
        g_CurrentContext = ctx;
    }

    inline ShadowDrawData* GetDrawData() {
        GuiContext* ctx = GetCurrentContext();
        return (ctx && ctx->DrawData.Valid) ? &ctx->DrawData : nullptr;
    }

    inline ShadowIO& GetIO() {
        if (GuiContext* ctx = GetCurrentContext()) {
            return ctx->IO;
        }
        static thread_local ShadowIO s_NullIO{};
        s_NullIO = ShadowIO{};
        return s_NullIO;
    }

    inline ShadowDrawList* GetWindowDrawList() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return nullptr;
        if (ctx->InTooltip) return &ctx->TooltipDrawList;
        if (ctx->CurrentWindow) return &ctx->CurrentWindow->DrawList;
        return &ctx->BackgroundDrawList;
    }

    inline ShadowDrawList* GetBackgroundDrawList() {
        GuiContext* ctx = GetCurrentContext();
        return ctx ? &ctx->BackgroundDrawList : nullptr;
    }

    inline ShadowDrawList* GetForegroundDrawList() {
        GuiContext* ctx = GetCurrentContext();
        return ctx ? &ctx->ForegroundDrawList : nullptr;
    }

    inline GuiStyle& GetStyle() {
        if (GuiContext* ctx = GetCurrentContext()) {
            return ctx->Style;
        }
        static thread_local GuiStyle s_NullStyle{};
        s_NullStyle = GuiStyle{};
        return s_NullStyle;
    }

    // 深海主题
    inline void StyleColorsOcean() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;
        auto& colors = ctx->Style.Colors;
        ctx->StyleInitialized = true;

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
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;
        auto& colors = ctx->Style.Colors;
        ctx->StyleInitialized = true;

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
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;
        auto& colors = ctx->Style.Colors;
        ctx->StyleInitialized = true;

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
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;
        auto& colors = ctx->Style.Colors;
        ctx->StyleInitialized = true;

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

    inline void CopyBackendBindings(GuiContext* dst, const GuiContext* src) {
        if (!dst || !src || dst == src) return;
        dst->DefaultFont = src->DefaultFont;
        dst->TextSizeFn = src->TextSizeFn;
        dst->LoadTextureFromBufferCallback = src->LoadTextureFromBufferCallback;
        dst->LoadTextureFromFileCallback = src->LoadTextureFromFileCallback;
        dst->LoadFontFromFileCallback = src->LoadFontFromFileCallback;
        dst->LoadFontFromBufferCallback = src->LoadFontFromBufferCallback;
        dst->SetClipboardTextCallback = src->SetClipboardTextCallback;
        dst->GetClipboardTextCallback = src->GetClipboardTextCallback;
        dst->BackendSupportsTextPixelClipping = src->BackendSupportsTextPixelClipping;
        dst->IO.BackendRenderer = src->IO.BackendRenderer;
        dst->IO.BackendPlatform = src->IO.BackendPlatform;
        dst->IO.PlatformHandle = src->IO.PlatformHandle;
    }

    inline void UpdateItemHeight();

    inline GuiContext* CreateContext(const GuiContext* sharedBackendCtx = nullptr) {
        GuiContext* prevCtx = g_CurrentContext;
        GuiContext* ctx = new GuiContext();
        if (sharedBackendCtx) {
            CopyBackendBindings(ctx, sharedBackendCtx);
        }
        g_CurrentContext = ctx;
        StyleColorsOcean();
        ctx->StyleInitialized = true;
        UpdateItemHeight();
        if (prevCtx != nullptr) {
            g_CurrentContext = prevCtx;
        }
        return ctx;
    }

    inline void DestroyContext(GuiContext* ctx = nullptr) {
        if (ctx == nullptr) {
            ctx = g_CurrentContext;
        }
        if (ctx == nullptr) {
            return;
        }
        if (g_CurrentContext == ctx) {
            g_CurrentContext = nullptr;
        }
        delete ctx;
    }

    // 3. 核心状态与中间层函数
    // ID 栈与标签解析
    inline size_t MixID(size_t id) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return id;

        if (!ctx->IDStack.empty()) {
            id ^= ctx->IDStack.back() + 0x9e3779b9 + (id << 6) + (id >> 2);
        }

        return id;
    }

    inline size_t GetID(std::string_view str_id) {
        return MixID(HashString(str_id));
    }

    inline size_t GetID(const char* str_id) {
        return GetID(str_id ? std::string_view(str_id) : std::string_view{});
    }

    inline size_t GetID(int int_id) {
        return MixID(std::hash<int>()(int_id));
    }

    inline size_t GetID(const void* ptr_id) {
        return MixID(std::hash<const void*>()(ptr_id));
    }

    inline size_t GetID(std::nullptr_t) {
        return GetID(static_cast<const void*>(nullptr));
    }

    inline void PushID(int int_id) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        ctx->IDStack.push_back(GetID(int_id));
    }

    inline void PushID(std::string_view str_id) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        ctx->IDStack.push_back(GetID(str_id));
    }

    inline void PushID(const char* str_id) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        ctx->IDStack.push_back(GetID(str_id));
    }

    inline void PushID(const void* ptr_id) {
        GuiContext* ctx = GetCurrentContext();

        if (!ctx) return;
        ctx->IDStack.push_back(GetID(ptr_id));
    }

    inline void PushID(std::nullptr_t) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        ctx->IDStack.push_back(GetID(static_cast<const void*>(nullptr)));
    }

    inline void PopID() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        if (!ctx->IDStack.empty()) {
            ctx->IDStack.pop_back();
        }
    }

    inline void ParseLabel(std::string_view raw, std::string_view& display_name, size_t& id) {
        id = GetID(raw);

        size_t pos = raw.find("##");
        display_name = (pos != std::string_view::npos) ? raw.substr(0, pos) : raw;
    }

    // 禁用、颜色、样式、伽马、文本描边与像素对齐栈
    inline bool IsDisabled() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return false;

        return !ctx->DisabledStack.empty() && ctx->DisabledStack.back();
    }

    inline void BeginDisabled(bool disabled = true) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        bool current = IsDisabled();
        // 如果外层已经被禁用，内层强制继承禁用状态
        ctx->DisabledStack.push_back(current || disabled);
    }

    inline void EndDisabled() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        if (!ctx->DisabledStack.empty()) {
            ctx->DisabledStack.pop_back();
        }
    }

    inline Color GetColor(int idx) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return Color{ 1.f, 1.f, 1.f, 1.f };

        Color col = (idx >= 0 && idx < GuiCol_COUNT) ? ctx->Style.Colors[idx] : Color{ 1.f, 1.f, 1.f, 1.f };
        if (IsDisabled()) {
            col.a *= ctx->Style.DisabledAlpha;
        }
        col.a *= ctx->Style.Alpha;

        return col;
    }

    inline Color GetColor(GuiCol_ idx) {
        return GetColor(static_cast<int>(idx));
    }

    inline Color GetColor(Color col) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return col;

        if (IsDisabled()) {
            col.a *= ctx->Style.DisabledAlpha;
        }
        col.a *= ctx->Style.Alpha;

        return col;
    }

    inline void PushStyleColor(int idx, Color val) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        if (idx >= 0 && idx < GuiCol_COUNT) {
            ctx->StyleColorStack.push_back({ idx, ctx->Style.Colors[idx] });
            ctx->Style.Colors[idx] = val;
        }
    }

    inline void PopStyleColor(int count = 1) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        while (count > 0 && !ctx->StyleColorStack.empty()) {
            const auto& mod = ctx->StyleColorStack.back();
            ctx->Style.Colors[mod.ColIdx] = mod.BackupColor;
            ctx->StyleColorStack.pop_back();
            count--;
        }
    }

    inline float GetCurrentGamma() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return DEFAULT_GAMMA;

        return !ctx->GammaStack.empty() ? ctx->GammaStack.back() : DEFAULT_GAMMA;
    }

    inline void PushGamma(float gamma) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        ctx->GammaStack.push_back(gamma > MIN_GAMMA_VALUE ? gamma : DEFAULT_GAMMA);
    }

    inline void PopGamma() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        if (!ctx->GammaStack.empty()) {
            ctx->GammaStack.pop_back();
        }
    }

    inline void PushTextOutline(std::optional<Color> outlineColor = std::nullopt) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        Color col = GetColor(GuiCol_TextOutline);

        if (!ctx->TextOutlineStack.empty()) {
            col = ctx->TextOutlineStack.back().OutlineColor;
        }

        if (outlineColor.has_value()) {
            col = outlineColor.value();
        }

        ctx->TextOutlineStack.push_back({ true, col });
    }

    inline void PopTextOutline() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        if (!ctx->TextOutlineStack.empty()) {
            ctx->TextOutlineStack.pop_back();
        }
    }

    inline void PushTextPixelSnap(bool snap = true) {
        GuiContext* ctx = GetCurrentContext();

        if (!ctx) return;
        ctx->TextPixelSnapStack.push_back(snap);
    }

    inline void PopTextPixelSnap() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        if (!ctx->TextPixelSnapStack.empty()) {
            ctx->TextPixelSnapStack.pop_back();
        }
    }

    // 资源加载、文本测量、字体/纹理栈、StyleVar 与剪贴板
    inline ShadowTexture LoadTextureFromBuffer(const unsigned char* BufferData, size_t BufferSize) {
        GuiContext* ctx = GetCurrentContext();

        if (ctx && ctx->LoadTextureFromBufferCallback) {
            return ctx->LoadTextureFromBufferCallback(BufferData, BufferSize);
        }

        return ShadowTexture{};
    }

    inline ShadowTexture LoadTextureFromFile(const wchar_t* FilePath) {
        GuiContext* ctx = GetCurrentContext();

        if (ctx && ctx->LoadTextureFromFileCallback) {
            return ctx->LoadTextureFromFileCallback(FilePath);
        }

        return ShadowTexture{};
    }

    inline ShadowFont LoadFontFromFile(const wchar_t* FilePath, int32_t FontSize = DEFAULT_FONT_SIZE) {
        GuiContext* ctx = GetCurrentContext();

        if (ctx && ctx->LoadFontFromFileCallback) {
            return ctx->LoadFontFromFileCallback(FilePath, FontSize);
        }

        return ShadowFont{};
    }

    inline ShadowFont LoadFontFromBuffer(const unsigned char* BufferData, size_t BufferSize, int32_t FontSize = DEFAULT_FONT_SIZE) {
        GuiContext* ctx = GetCurrentContext();

        if (ctx && ctx->LoadFontFromBufferCallback) {
            return ctx->LoadFontFromBufferCallback(BufferData, BufferSize, FontSize);
        }

        return ShadowFont{};
    }

    inline void SetBackendSupportsTextPixelClipping(bool enabled = true) {
        if (GuiContext* ctx = GetCurrentContext()) {
            ctx->BackendSupportsTextPixelClipping = enabled;
        }
    }

    inline Vec2 MeasureTextSize(std::string_view text) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return { 0.f, 0.f };

        if (text.empty()) return { 0.f, 0.f };
        ShadowFont font = ctx->DefaultFont;
        float scaleVal = 1.0f;
        bool noSDF = false;
        if (!ctx->FontStack.empty()) {
            font = ctx->FontStack.back().Font;
            scaleVal = ctx->FontStack.back().Scale;
            noSDF = ctx->FontStack.back().NoSDF;
        }
        if (ctx->TextSizeFn && font) {
            return ctx->TextSizeFn(font, scaleVal, noSDF, text);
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

    inline void UpdateItemHeight() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        Vec2 charSize = MeasureTextSize("A");
        ctx->ItemHeight = charSize.y > 0.f ? charSize.y + ctx->Style.FramePadding.y * 2.f : ctx->Style.DefaultItemHeight;
    }

    inline void PushFont(ShadowFont font, float scale = 1.0f) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        ctx->FontStack.push_back({ font, scale, false });
        UpdateItemHeight();
    }

    inline void PopFont() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        if (!ctx->FontStack.empty()) {
            ctx->FontStack.pop_back();
            UpdateItemHeight();
        }
    }

    inline void PushFontNoSDF(ShadowFont font, float scale = 1.0f) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        ctx->FontStack.push_back({ font, scale, true });
        UpdateItemHeight();
    }

    inline void PushTexture(ShadowTexture texture) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        ctx->TextureStack.push_back(texture);
    }

    inline void PopTexture() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        if (!ctx->TextureStack.empty()) {
            ctx->TextureStack.pop_back();
        }
    }

    inline void PushStyleVar(GuiStyleVar idx, float val) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        switch (idx) {
        case GuiStyleVar_Alpha:
            ctx->StyleVarStack.emplace_back(idx, ctx->Style.Alpha);
            ctx->Style.Alpha = val;
            break;
        case GuiStyleVar_WindowRounding:
            ctx->StyleVarStack.emplace_back(idx, ctx->Style.WindowRounding);
            ctx->Style.WindowRounding = val;
            break;
        case GuiStyleVar_ChildRounding:
            ctx->StyleVarStack.emplace_back(idx, ctx->Style.ChildRounding);
            ctx->Style.ChildRounding = val;
            break;
        case GuiStyleVar_PopupRounding:
            ctx->StyleVarStack.emplace_back(idx, ctx->Style.PopupRounding);
            ctx->Style.PopupRounding = val;
            break;
        case GuiStyleVar_FrameRounding:
            ctx->StyleVarStack.emplace_back(idx, ctx->Style.FrameRounding);
            ctx->Style.FrameRounding = val;
            break;
        case GuiStyleVar_ScrollbarRounding:
            ctx->StyleVarStack.emplace_back(idx, ctx->Style.ScrollbarRounding);
            ctx->Style.ScrollbarRounding = val;
            break;
        case GuiStyleVar_GrabRounding:
            ctx->StyleVarStack.emplace_back(idx, ctx->Style.GrabRounding);
            ctx->Style.GrabRounding = val;
            break;
        case GuiStyleVar_TabRounding:
            ctx->StyleVarStack.emplace_back(idx, ctx->Style.TabRounding);
            ctx->Style.TabRounding = val;
            break;
        case GuiStyleVar_ScrollbarSize:
            ctx->StyleVarStack.emplace_back(idx, ctx->Style.ScrollbarSize);
            ctx->Style.ScrollbarSize = val;
            break;
        case GuiStyleVar_ScrollbarMargin:
            ctx->StyleVarStack.emplace_back(idx, ctx->Style.ScrollbarMargin);
            ctx->Style.ScrollbarMargin = val;
            break;
        case GuiStyleVar_ResizeGripSize:
            ctx->StyleVarStack.emplace_back(idx, ctx->Style.ResizeGripSize);
            ctx->Style.ResizeGripSize = val;
            break;
        case GuiStyleVar_TabExtraWidth:
            ctx->StyleVarStack.emplace_back(idx, ctx->Style.TabExtraWidth);
            ctx->Style.TabExtraWidth = val;
            break;
        case GuiStyleVar_ControlOffsetMin:
            ctx->StyleVarStack.emplace_back(idx, ctx->Style.ControlOffsetMin);
            ctx->Style.ControlOffsetMin = val;
            break;
        case GuiStyleVar_ControlOffsetRatio:
            ctx->StyleVarStack.emplace_back(idx, ctx->Style.ControlOffsetRatio);
            ctx->Style.ControlOffsetRatio = val;
            break;
        case GuiStyleVar_CPPadding:
            ctx->StyleVarStack.emplace_back(idx, ctx->Style.CPPadding);
            ctx->Style.CPPadding = val;
            break;
        case GuiStyleVar_CPSVSize:
            ctx->StyleVarStack.emplace_back(idx, ctx->Style.CPSVSize);
            ctx->Style.CPSVSize = val;
            break;
        case GuiStyleVar_CPHueWidth:
            ctx->StyleVarStack.emplace_back(idx, ctx->Style.CPHueWidth);
            ctx->Style.CPHueWidth = val;
            break;
        case GuiStyleVar_CPAlphaWidth:
            ctx->StyleVarStack.emplace_back(idx, ctx->Style.CPAlphaWidth);
            ctx->Style.CPAlphaWidth = val;
            break;
        case GuiStyleVar_CPSpacing:
            ctx->StyleVarStack.emplace_back(idx, ctx->Style.CPSpacing);
            ctx->Style.CPSpacing = val;
            break;
        case GuiStyleVar_FontScaleDpi:
            ctx->StyleVarStack.emplace_back(idx, ctx->Style.FontScaleDpi);
            ctx->Style.FontScaleDpi = val;
            break;
        case GuiStyleVar_IndentSpacing:
            ctx->StyleVarStack.emplace_back(idx, ctx->Style.IndentSpacing);
            ctx->Style.IndentSpacing = val;
            break;
        default:
            break;
        }
    }

    inline void PushStyleVar(GuiStyleVar idx, Vec2 val) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        switch (idx) {
        case GuiStyleVar_WindowPadding:
            ctx->StyleVarStack.emplace_back(idx, ctx->Style.WindowPadding);
            ctx->Style.WindowPadding = val;
            break;
        case GuiStyleVar_FramePadding:
            ctx->StyleVarStack.emplace_back(idx, ctx->Style.FramePadding);
            ctx->Style.FramePadding = val;
            UpdateItemHeight();
            break;
        case GuiStyleVar_ItemSpacing:
            ctx->StyleVarStack.emplace_back(idx, ctx->Style.ItemSpacing);
            ctx->Style.ItemSpacing = val;
            break;
        case GuiStyleVar_WindowMinSize:
            ctx->StyleVarStack.emplace_back(idx, ctx->Style.WindowMinSize);
            ctx->Style.WindowMinSize = val;
            break;
        default:
            break;
        }
    }

    inline void PopStyleVar(int count = 1) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        while (count > 0 && !ctx->StyleVarStack.empty()) {
            const auto& mod = ctx->StyleVarStack.back();
            switch (mod.Idx) {
            case GuiStyleVar_Alpha:
                ctx->Style.Alpha = mod.BackupFloat;
                break;
            case GuiStyleVar_WindowRounding:
                ctx->Style.WindowRounding = mod.BackupFloat;
                break;
            case GuiStyleVar_ChildRounding:
                ctx->Style.ChildRounding = mod.BackupFloat;
                break;
            case GuiStyleVar_PopupRounding:
                ctx->Style.PopupRounding = mod.BackupFloat;
                break;
            case GuiStyleVar_FrameRounding:
                ctx->Style.FrameRounding = mod.BackupFloat;
                break;
            case GuiStyleVar_ScrollbarRounding:
                ctx->Style.ScrollbarRounding = mod.BackupFloat;
                break;
            case GuiStyleVar_GrabRounding:
                ctx->Style.GrabRounding = mod.BackupFloat;
                break;
            case GuiStyleVar_TabRounding:
                ctx->Style.TabRounding = mod.BackupFloat;
                break;
            case GuiStyleVar_WindowPadding:
                ctx->Style.WindowPadding = mod.BackupVec2;
                break;
            case GuiStyleVar_FramePadding:
                ctx->Style.FramePadding = mod.BackupVec2;
                UpdateItemHeight();
                break;
            case GuiStyleVar_ItemSpacing:
                ctx->Style.ItemSpacing = mod.BackupVec2;
                break;
            case GuiStyleVar_ScrollbarSize:
                ctx->Style.ScrollbarSize = mod.BackupFloat;
                break;
            case GuiStyleVar_ScrollbarMargin:
                ctx->Style.ScrollbarMargin = mod.BackupFloat;
                break;
            case GuiStyleVar_ResizeGripSize:
                ctx->Style.ResizeGripSize = mod.BackupFloat;
                break;
            case GuiStyleVar_TabExtraWidth:
                ctx->Style.TabExtraWidth = mod.BackupFloat;
                break;
            case GuiStyleVar_ControlOffsetMin:
                ctx->Style.ControlOffsetMin = mod.BackupFloat;
                break;
            case GuiStyleVar_ControlOffsetRatio:
                ctx->Style.ControlOffsetRatio = mod.BackupFloat;
                break;
            case GuiStyleVar_CPPadding:
                ctx->Style.CPPadding = mod.BackupFloat;
                break;
            case GuiStyleVar_CPSVSize:
                ctx->Style.CPSVSize = mod.BackupFloat;
                break;
            case GuiStyleVar_CPHueWidth:
                ctx->Style.CPHueWidth = mod.BackupFloat;
                break;
            case GuiStyleVar_CPAlphaWidth:
                ctx->Style.CPAlphaWidth = mod.BackupFloat;
                break;
            case GuiStyleVar_CPSpacing:
                ctx->Style.CPSpacing = mod.BackupFloat;
                break;
            case GuiStyleVar_WindowMinSize:
                ctx->Style.WindowMinSize = mod.BackupVec2;
                break;
            case GuiStyleVar_FontScaleDpi:
                ctx->Style.FontScaleDpi = mod.BackupFloat;
                break;
            case GuiStyleVar_IndentSpacing:
                ctx->Style.IndentSpacing = mod.BackupFloat;
                break;
            default:
                break;
            }
            ctx->StyleVarStack.pop_back();
            count--;
        }
    }

    // 剪贴板操作
    inline void SetClipboardText(const std::string& text) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        if (ctx->SetClipboardTextCallback) {
            ctx->SetClipboardTextCallback(text);
        }
    }

    inline std::string GetClipboardText() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return "";

        if (ctx->GetClipboardTextCallback) {
            return ctx->GetClipboardTextCallback();
        }
        return "";
    }

    // 裁剪矩形与文本裁剪
    inline void PushClipRect(Vec2 min, Vec2 max) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        ctx->ClipStack.push_back({ min, max });
        ctx->ClippingEnabled = true;

        if (ctx->ClipStack.size() > 1) {
            Vec2 prevMin = ctx->ClipMin;
            Vec2 prevMax = ctx->ClipMax;
            ctx->ClipMin.x = std::max(prevMin.x, min.x);
            ctx->ClipMin.y = std::max(prevMin.y, min.y);
            ctx->ClipMax.x = std::min(prevMax.x, max.x);
            ctx->ClipMax.y = std::min(prevMax.y, max.y);
        }
        else {
            ctx->ClipMin = min;
            ctx->ClipMax = max;
        }
    }

    inline void PopClipRect() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        if (!ctx->ClipStack.empty()) {
            ctx->ClipStack.pop_back();
        }

        if (ctx->ClipStack.empty()) {
            ctx->ClippingEnabled = false;
        }
        else {
            // 从头重建当前的剪裁交集区域
            ctx->ClipMin = ctx->ClipStack[0].first;
            ctx->ClipMax = ctx->ClipStack[0].second;
            for (size_t i = 1; i < ctx->ClipStack.size(); ++i) {
                ctx->ClipMin.x = std::max(ctx->ClipMin.x, ctx->ClipStack[i].first.x);
                ctx->ClipMin.y = std::max(ctx->ClipMin.y, ctx->ClipStack[i].first.y);
                ctx->ClipMax.x = std::min(ctx->ClipMax.x, ctx->ClipStack[i].second.x);
                ctx->ClipMax.y = std::min(ctx->ClipMax.y, ctx->ClipStack[i].second.y);
            }
        }
    }

    inline bool IsRectVisible(Vec2 pos, Vec2 size) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return true;

        if (!ctx->ClippingEnabled) return true;
        if (pos.x + size.x < ctx->ClipMin.x || pos.x > ctx->ClipMax.x ||
            pos.y + size.y < ctx->ClipMin.y || pos.y > ctx->ClipMax.y) {
            return false;
        }
        return true;
    }

    inline bool IsItemVerticallyClipped(float itemHeight) noexcept {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return false;

        if (!ctx->ClippingEnabled) return false;
        if (ctx->ClipMin.x >= ctx->ClipMax.x || ctx->ClipMin.y >= ctx->ClipMax.y) return true;
        return (ctx->Cursor.y + itemHeight < ctx->ClipMin.y) || (ctx->Cursor.y > ctx->ClipMax.y);
    }

    inline bool IsRectFullyVisible(Vec2 pos, Vec2 size) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return true;

        if (!ctx->ClippingEnabled) return true;
        return pos.x >= ctx->ClipMin.x && pos.y >= ctx->ClipMin.y &&
            (pos.x + size.x) <= ctx->ClipMax.x && (pos.y + size.y) <= ctx->ClipMax.y;
    }

    inline void ClipRect(Vec2& pos, Vec2& size) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        if (!ctx->ClippingEnabled) return;

        if (pos.x < ctx->ClipMin.x) {
            size.x -= (ctx->ClipMin.x - pos.x);
            pos.x = ctx->ClipMin.x;
        }
        if (pos.y < ctx->ClipMin.y) {
            size.y -= (ctx->ClipMin.y - pos.y);
            pos.y = ctx->ClipMin.y;
        }
        if (pos.x + size.x > ctx->ClipMax.x) {
            size.x = ctx->ClipMax.x - pos.x;
        }
        if (pos.y + size.y > ctx->ClipMax.y) {
            size.y = ctx->ClipMax.y - pos.y;
        }

        if (size.x < 0.f) size.x = 0.f;
        if (size.y < 0.f) size.y = 0.f;
    }

    inline std::string ClipTextStringEx(std::string_view text, Vec2 pos, Vec2& outPos, bool& shouldDraw, ShadowFont font, float fontScale, bool noSDF, Vec2* outTextSize = nullptr) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) {
            shouldDraw = false;
            return "";
        }

        shouldDraw = true;
        outPos = pos;
        if (text.empty()) {
            shouldDraw = false;
            return "";
        }

        auto MeasureFn = [&](std::string_view sv) -> Vec2 {
            if (sv.empty() || !font || !ctx->TextSizeFn) return { 0.f, 0.f };
            return ctx->TextSizeFn(font, fontScale, noSDF, sv);
            };

        if (!ctx->ClippingEnabled) {
            if (outTextSize) *outTextSize = MeasureFn(text);
            return std::string(text);
        }

        if (ctx->ClipMin.x >= ctx->ClipMax.x || ctx->ClipMin.y >= ctx->ClipMax.y ||
            pos.y < ctx->ClipMin.y || pos.y >= ctx->ClipMax.y || pos.x >= ctx->ClipMax.x) {
            shouldDraw = false;
            return "";
        }

        // 长文本水平方向裁剪快速路径：避免在完全剪裁前全量测量和全串转码 wstring
        if (pos.x >= ctx->ClipMin.x && text.size() > INPUT_TEXT_SEARCH_CHUNK_BYTES) {
            float availWidth = ctx->ClipMax.x - pos.x;
            size_t endByte = FindUtf8PrefixEndByWidth(text, 0, availWidth, MeasureFn);
            if (endByte < text.size()) {
                std::string_view sliced = text.substr(0, endByte);
                Vec2 slicedSize = MeasureFn(sliced);
                if (pos.y + slicedSize.y > ctx->ClipMax.y) {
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
        if (pos.y + fullSize.y > ctx->ClipMax.y || pos.y < ctx->ClipMin.y) {
            shouldDraw = false;
            return "";
        }

        if (pos.x >= ctx->ClipMax.x || pos.x + fullSize.x <= ctx->ClipMin.x) {
            shouldDraw = false;
            return "";
        }

        // 快速路径：水平方向完全在裁剪区域内，无需转码或逐字测量
        if (pos.x >= ctx->ClipMin.x && pos.x + fullSize.x <= ctx->ClipMax.x) {
            if (outTextSize) *outTextSize = fullSize;
            return std::string(text);
        }

        size_t startByte = 0;
        if (pos.x < ctx->ClipMin.x) {
            float needSkipW = ctx->ClipMin.x - pos.x;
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
        if (outPos.x + currSize.x > ctx->ClipMax.x) {
            float availWidth = ctx->ClipMax.x - outPos.x;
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
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) {
            shouldDraw = false;
            return "";
        }

        ShadowFont font = ctx->DefaultFont;

        float scaleVal = 1.0f;
        bool noSDF = false;

        if (!ctx->FontStack.empty()) {
            font = ctx->FontStack.back().Font;
            scaleVal = ctx->FontStack.back().Scale;
            noSDF = ctx->FontStack.back().NoSDF;
        }

        return ClipTextStringEx(text, pos, outPos, shouldDraw, font, scaleVal, noSDF, nullptr);
    }

    // ShadowDrawList 成员实现与绘制辅助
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

        GuiContext* ctx = GetCurrentContext();
        ShadowDrawCmd cmd{};
        cmd.type = cmdType;
        cmd.color = color;
        cmd.thickness = 1.0f;
        cmd.fontScale = 1.0f;
        cmd.clippingEnabled = ctx ? ctx->ClippingEnabled : false;
        cmd.clipMin = ctx ? ctx->ClipMin : Vec2{ 0, 0 };
        cmd.clipMax = ctx ? ctx->ClipMax : Vec2{ 0, 0 };
        cmd.texture = (ctx && !ctx->TextureStack.empty()) ? ctx->TextureStack.back() : ShadowTexture{};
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

        GuiContext* ctx = GetCurrentContext();
        ShadowDrawCmd cmd{};
        cmd.type = ShadowDrawCmdType::Polyline;
        cmd.color = uniformColor;
        cmd.thickness = thickness;
        cmd.fontScale = 1.0f;
        cmd.clippingEnabled = ctx ? ctx->ClippingEnabled : false;
        cmd.clipMin = ctx ? ctx->ClipMin : Vec2{ 0, 0 };
        cmd.clipMax = ctx ? ctx->ClipMax : Vec2{ 0, 0 };
        cmd.texture = (ctx && !ctx->TextureStack.empty()) ? ctx->TextureStack.back() : ShadowTexture{};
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

    inline void ShadowDrawList::AddLine(Vec2 start, Vec2 end, Color color, float thickness) {
        GuiContext* ctx = GetCurrentContext();
        GetCmdBuffer().push_back({ ShadowDrawCmdType::Line, start, end, color, thickness, "", ShadowFont{}, 1.0f, ctx ? ctx->ClippingEnabled : false, ctx ? ctx->ClipMin : Vec2{ 0,0 }, ctx ? ctx->ClipMax : Vec2{ 0,0 },{ 0,0 },{ 0,0 },{ 0,0 },{ 0,0,0,0 },{ 0,0,0,0 }, false, false, (ctx && !ctx->TextureStack.empty()) ? ctx->TextureStack.back() : ShadowTexture{}, 0.f, ShadowDrawFlags_RoundCornersAll, GetCurrentGamma() });
    }

    inline void ShadowDrawList::AddRect(Vec2 pos, Vec2 size, Color color, float thickness, float rounding, ShadowDrawFlags flags) {
        if (thickness <= 0.0f || size.x <= 0.0f || size.y <= 0.0f) {
            return;
        }
        GuiContext* ctx = GetCurrentContext();
        ShadowTexture tex = (ctx && !ctx->TextureStack.empty()) ? ctx->TextureStack.back() : ShadowTexture{};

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
            ctx ? ctx->ClippingEnabled : false,
            ctx ? ctx->ClipMin : Vec2{ 0, 0 },
            ctx ? ctx->ClipMax : Vec2{ 0, 0 },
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
        GuiContext* ctx = GetCurrentContext();
        GetCmdBuffer().push_back({ ShadowDrawCmdType::RectFilled, pos, size, color, 1.0f, "", ShadowFont{}, 1.0f, ctx ? ctx->ClippingEnabled : false, ctx ? ctx->ClipMin : Vec2{ 0,0 }, ctx ? ctx->ClipMax : Vec2{ 0,0 },{ 0,0 },{ 0,0 },{ 0,0 },{ 0,0,0,0 },{ 0,0,0,0 }, false, false, (ctx && !ctx->TextureStack.empty()) ? ctx->TextureStack.back() : ShadowTexture{}, rounding, flags, GetCurrentGamma() });
    }

    inline void ShadowDrawList::AddTexture(Vec2 pos, Vec2 size, Color color, ShadowTexture texture) {
        GuiContext* ctx = GetCurrentContext();
        ShadowTexture tex = texture ? texture : ((ctx && !ctx->TextureStack.empty()) ? ctx->TextureStack.back() : ShadowTexture{});
        GetCmdBuffer().push_back({ ShadowDrawCmdType::Texture, pos, size, color, 1.0f, "", ShadowFont{}, 1.0f, ctx ? ctx->ClippingEnabled : false, ctx ? ctx->ClipMin : Vec2{ 0,0 }, ctx ? ctx->ClipMax : Vec2{ 0,0 },{ 0,0 },{ 0,0 },{ 0,0 },{ 0,0,0,0 },{ 0,0,0,0 }, false, false, tex, 0.f, ShadowDrawFlags_RoundCornersAll, GetCurrentGamma() });
    }

    inline void ShadowDrawList::AddTriangle(Vec2 p1, Vec2 p2, Vec2 p3, Color color, float thickness) {
        GuiContext* ctx = GetCurrentContext();
        GetCmdBuffer().push_back({ ShadowDrawCmdType::Triangle,{ 0,0 },{ 0,0 }, color, thickness, "", ShadowFont{}, 1.0f, ctx ? ctx->ClippingEnabled : false, ctx ? ctx->ClipMin : Vec2{ 0,0 }, ctx ? ctx->ClipMax : Vec2{ 0,0 }, p1, p2, p3,{ 0,0,0,0 },{ 0,0,0,0 }, false, false, (ctx && !ctx->TextureStack.empty()) ? ctx->TextureStack.back() : ShadowTexture{}, 0.f, ShadowDrawFlags_RoundCornersAll, GetCurrentGamma() });
    }

    inline void ShadowDrawList::AddTriangleFilled(Vec2 p1, Vec2 p2, Vec2 p3, Color color) {
        GuiContext* ctx = GetCurrentContext();
        GetCmdBuffer().push_back({ ShadowDrawCmdType::TriangleFilled,{ 0,0 },{ 0,0 }, color, 1.0f, "", ShadowFont{}, 1.0f, ctx ? ctx->ClippingEnabled : false, ctx ? ctx->ClipMin : Vec2{ 0,0 }, ctx ? ctx->ClipMax : Vec2{ 0,0 }, p1, p2, p3,{ 0,0,0,0 },{ 0,0,0,0 }, false, false, (ctx && !ctx->TextureStack.empty()) ? ctx->TextureStack.back() : ShadowTexture{}, 0.f, ShadowDrawFlags_RoundCornersAll, GetCurrentGamma() });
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

    inline void ShadowDrawList::AddCircleFilled(Vec2 center, float radius, Color color) {
        if (radius <= 0.0f) return;
        GuiContext* ctx = GetCurrentContext();
        GetCmdBuffer().push_back({
            ShadowDrawCmdType::CircleFilled,
            center,
            { radius, radius },
            color,
            1.0f,
            "",
            ShadowFont{},
            1.0f,
            ctx ? ctx->ClippingEnabled : false,
            ctx ? ctx->ClipMin : Vec2{ 0, 0 },
            ctx ? ctx->ClipMax : Vec2{ 0, 0 },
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
        GuiContext* ctx = GetCurrentContext();
        if (!ctx || text.empty()) return;

        ShadowFont font = ctx->DefaultFont;
        float scaleVal = 1.0f;
        bool noSDF = false;
        if (!ctx->FontStack.empty()) {
            font = ctx->FontStack.back().Font;
            scaleVal = ctx->FontStack.back().Scale;
            noSDF = ctx->FontStack.back().NoSDF;
        }
        if (!font) return;

        bool outline = false;
        Color outlineColor = GetColor(GuiCol_TextOutline);
        if (!ctx->TextOutlineStack.empty()) {
            outline = ctx->TextOutlineStack.back().Outline;
            outlineColor = ctx->TextOutlineStack.back().OutlineColor;
        }

        AddText(font, scaleVal, GetColor(GuiCol_TextShadow), outlineColor, pos, color, text, outline, noSDF);
    }

    inline void ShadowDrawList::AddText(ShadowFont font, float fontScale, Color shadowColor, Color outlineColor, Vec2 pos, Color color, std::string_view text, bool outline, bool noSDF) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx || !font || text.empty()) return;

        if (!ctx->TextPixelSnapStack.empty() && ctx->TextPixelSnapStack.back()) {
            pos.x = std::round(pos.x);
            pos.y = std::round(pos.y);
        }

        Vec2 clippedPos = pos;
        std::string drawText;
        Vec2 textSize{ 0.f, 0.f };

        if (ctx->BackendSupportsTextPixelClipping) {
            if (ctx->ClippingEnabled) {
                if (ctx->ClipMin.x >= ctx->ClipMax.x || ctx->ClipMin.y >= ctx->ClipMax.y) {
                    return;
                }

                float padMinX = (outline && outlineColor.a > 0.0f) ? 1.0f : 0.0f;
                float padMaxX = padMinX;
                float padMinY = padMinX;
                float padMaxY = padMinX;
                if (shadowColor.a > 0.0f) {
                    if (ctx->Style.TextShadowOffsetX < 0.0f) padMinX = std::max(padMinX, -ctx->Style.TextShadowOffsetX);
                    else padMaxX = std::max(padMaxX, ctx->Style.TextShadowOffsetX);
                    if (ctx->Style.TextShadowOffsetY < 0.0f) padMinY = std::max(padMinY, -ctx->Style.TextShadowOffsetY);
                    else padMaxY = std::max(padMaxY, ctx->Style.TextShadowOffsetY);
                }

                if (pos.x - padMinX > ctx->ClipMax.x || pos.y - padMinY >= ctx->ClipMax.y) {
                    return;
                }

                if (ctx->TextSizeFn) {
                    textSize = ctx->TextSizeFn(font, fontScale, noSDF, text);
                }

                if ((textSize.x > 0.f || textSize.y > 0.f) &&
                    (pos.x + textSize.x + padMaxX < ctx->ClipMin.x || pos.y + textSize.y + padMaxY < ctx->ClipMin.y)) {
                    return;
                }
            }
            else if (ctx->TextSizeFn) {
                textSize = ctx->TextSizeFn(font, fontScale, noSDF, text);
            }
            drawText.assign(text);
        }
        else {
            bool shouldDraw = true;
            drawText = ClipTextStringEx(text, pos, clippedPos, shouldDraw, font, fontScale, noSDF, &textSize);
            if (!shouldDraw || drawText.empty()) return;
        }

        GetCmdBuffer().push_back({ ShadowDrawCmdType::Text, clippedPos, textSize, color, 1.0f, std::move(drawText), font, fontScale, ctx->ClippingEnabled, ctx->ClipMin, ctx->ClipMax,{ 0,0 },{ 0,0 },{ 0,0 }, shadowColor, outlineColor, outline, noSDF, ShadowTexture{}, 0.f, ShadowDrawFlags_RoundCornersAll, GetCurrentGamma() });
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

    // 窗口几何、边距、换行、光标与滚动
    inline Vec2 GetWindowSize() {
        GuiContext* ctx = GetCurrentContext();
        return ctx ? ctx->WindowSize : Vec2{ 0.f, 0.f };
    }

    inline Vec2 GetWindowPos() {
        GuiContext* ctx = GetCurrentContext();
        return ctx ? ctx->WindowPos : Vec2{ 0.f, 0.f };
    }

    inline void SetNextWindowPos(Vec2 pos, ShadowCond flags = ShadowCond_Always) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;
        ctx->HasNextWindowPos = true;
        ctx->NextWindowPos = pos;
        ctx->NextWindowPosCond = flags;
    }

    inline void SetWindowPos(Vec2 pos) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;
        if (ctx->CurrentWindow) {
            ctx->CurrentWindow->Pos = pos;
            ctx->WindowPos = pos;
        }
        else {
            SetNextWindowPos(pos, ShadowCond_Always);
        }
    }

    inline void SetNextWindowSizeConstraints(Vec2 min_size, Vec2 max_size) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;
        ctx->HasWindowSizeConstraints = true;
        ctx->WindowSizeConstraintMin = min_size;
        ctx->WindowSizeConstraintMax = max_size;
    }

    inline void SetNextWindowSize(Vec2 size, ShadowCond flags = ShadowCond_Always) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;
        ctx->HasNextWindowSize = true;
        ctx->NextWindowSize = size;
        ctx->NextWindowSizeCond = flags;
    }

    inline float GetEffectiveWindowPaddingX() noexcept {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return 0.0f;
        return std::max(ctx->Style.WindowPadding.x, CalcRoundedCornerSafePadding(ctx->CurrentWindowRounding));
    }

    inline float GetEffectiveWindowPaddingY() noexcept {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return 0.0f;
        return std::max(ctx->Style.WindowPadding.y, CalcRoundedCornerSafePadding(ctx->CurrentWindowRounding));
    }

    inline void GetWindowContentClipRect(Vec2& outMin, Vec2& outMax, float extraRightReserve = 0.0f) noexcept {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;
        const float safePad = CalcRoundedCornerSafePadding(ctx->CurrentWindowRounding);
        const float rightInset = std::max(safePad, extraRightReserve > 0.0f ? (extraRightReserve + ctx->Style.ScrollbarMargin) : 0.0f);
        outMin = { ctx->WindowPos.x + safePad, ctx->ContentStartY };
        outMax = {
            std::max(outMin.x, ctx->WindowPos.x + ctx->WindowSize.x - rightInset),
            std::max(outMin.y, ctx->WindowPos.y + ctx->WindowSize.y - safePad)
        };
    }

    inline void GetWindowScrollbarTrackRect(Vec2 windowPos, Vec2 windowSize, float contentStartY, float windowRounding, Vec2& outPos, Vec2& outSize) noexcept {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;
        const float scrollbarWidth = ctx->Style.ScrollbarSize;
        const float scrollbarMarginRight = ctx->Style.ScrollbarMargin;
        const float cornerInsetY = CalcRoundedCornerInsetAtOffset(windowRounding, scrollbarMarginRight);
        const float trackTop = std::max(contentStartY, windowPos.y + cornerInsetY);
        const float trackBottom = windowPos.y + windowSize.y - std::max(ctx->Style.WindowScrollBottomPadding, cornerInsetY);
        outPos = { windowPos.x + windowSize.x - scrollbarWidth - scrollbarMarginRight, trackTop };
        outSize = { scrollbarWidth, std::max(0.0f, trackBottom - trackTop) };
    }

    inline float GetRightMargin() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return 0.f;

        return GetEffectiveWindowPaddingX() + (ctx->CurrentScrollbarWidth > 0.f ? (ctx->CurrentScrollbarWidth + ctx->Style.ScrollbarMargin) : 0.f);
    }

    inline float GetControlOffsetX() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return 0.f;

        return std::max(ctx->Style.ControlOffsetMin, ctx->WindowSize.x * ctx->Style.ControlOffsetRatio);
    }

    inline void PushTextWrapPos(float wrap_pos_x = 0.0f) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        // 如果传入的是 0.0f（默认参数）或负数，则使用当前窗口的默认右边界
        if (wrap_pos_x <= 0.0f) {
            wrap_pos_x = ctx->WindowPos.x + ctx->WindowSize.x - GetRightMargin();
        }
        else {
            wrap_pos_x = ctx->Cursor.x + wrap_pos_x;
        }

        // 如果堆栈不为空，需要将新的位置与上一个位置进行比较，取较小值，确保嵌套时换行越来越靠左。
        if (!ctx->TextWrapPosStack.empty()) {
            wrap_pos_x = std::min(wrap_pos_x, ctx->TextWrapPosStack.back());
        }

        ctx->TextWrapPosStack.push_back(wrap_pos_x);
    }

    inline void PopTextWrapPos() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        if (!ctx->TextWrapPosStack.empty()) {
            ctx->TextWrapPosStack.pop_back();
        }
    }

    inline Vec2 GetCursorStartPos() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return { 0.f, 0.f };
        return { ctx->WindowPos.x + GetEffectiveWindowPaddingX(), ctx->ContentStartY };
    }

    inline Vec2 GetCursorScreenPos() {
        GuiContext* ctx = GetCurrentContext();
        return ctx ? ctx->Cursor : Vec2{ 0.f, 0.f };
    }

    inline void SetCursorScreenPos(Vec2 pos) {
        if (GuiContext* ctx = GetCurrentContext()) {
            ctx->Cursor = pos;
        }
    }

    inline Vec2 GetCursorPos() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return { 0.f, 0.f };
        return {
            ctx->Cursor.x - (ctx->WindowPos.x + GetEffectiveWindowPaddingX()),
            ctx->Cursor.y - ctx->ContentStartY + (ctx->IsScrollApplied ? ctx->ScrollY : 0.f)
        };
    }

    inline float GetCursorPosX() {
        return GetCursorPos().x;
    }

    inline float GetCursorPosY() {
        return GetCursorPos().y;
    }

    inline void SetCursorPosX(float x) {
        if (GuiContext* ctx = GetCurrentContext()) {
            ctx->Cursor.x = ctx->WindowPos.x + GetEffectiveWindowPaddingX() + x;
        }
    }

    inline void SetCursorPosY(float y) {
        if (GuiContext* ctx = GetCurrentContext()) {
            ctx->Cursor.y = ctx->ContentStartY + y - (ctx->IsScrollApplied ? ctx->ScrollY : 0.f);
        }
    }

    inline void SetCursorPos(Vec2 pos) {
        SetCursorPosX(pos.x);
        SetCursorPosY(pos.y);
    }

    inline float GetScrollX() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return 0.f;
        if (ctx->CurrentTabBarId != 0) {
            auto it = ctx->TabBarScrollX.find(ctx->CurrentTabBarId);
            if (it != ctx->TabBarScrollX.end()) {
                return it->second;
            }
        }
        return 0.f;
    }

    inline float GetScrollY() {
        GuiContext* ctx = GetCurrentContext();
        return ctx ? ctx->ScrollY : 0.f;
    }

    inline float GetScrollMaxX() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return 0.f;
        if (ctx->CurrentTabBarId != 0) {
            auto it = ctx->TabBarContentWidth.find(ctx->CurrentTabBarId);
            float contentWidth = (it != ctx->TabBarContentWidth.end()) ? it->second : 0.f;
            return std::max(0.f, contentWidth - ctx->TabBarViewWidth);
        }
        return 0.f;
    }

    inline float GetWindowScrollViewHeight() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return 0.f;
        float bottomInset = std::max(ctx->Style.WindowScrollBottomPadding, CalcRoundedCornerSafePadding(ctx->CurrentWindowRounding));
        float viewHeight = (ctx->WindowPos.y + ctx->WindowSize.y) - ctx->ContentStartY - bottomInset;
        if (viewHeight < ctx->Style.WindowScrollMinViewHeight) viewHeight = ctx->Style.WindowScrollMinViewHeight;
        return viewHeight;
    }

    inline float GetScrollMaxY() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return 0.f;
        if (!ctx->ListBoxStateStack.empty()) {
            size_t id = ctx->ListBoxStateStack.back().Id;
            float boxHeight = ctx->ListBoxStateStack.back().Size.y;
            auto it = ctx->ListBoxContentHeight.find(id);
            float contentHeight = (it != ctx->ListBoxContentHeight.end()) ? it->second : 0.f;
            return std::max(0.f, contentHeight - boxHeight);
        }

        float viewHeight = GetWindowScrollViewHeight();
        return std::max(0.f, ctx->ContentHeight - viewHeight);
    }

    // 鼠标/键盘输入、命中测试、光标与热键系统
    inline bool IsMouseHoveringRaw(Vec2 pos, Vec2 size) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return false;
        return ctx->MousePos.x >= pos.x && ctx->MousePos.x <= pos.x + size.x &&
            ctx->MousePos.y >= pos.y && ctx->MousePos.y <= pos.y + size.y;
    }

    inline bool IsMouseHoveringResizeGrip(Vec2 windowPos, Vec2 windowSize, float effectiveGripSize, float cornerRadius) noexcept {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return false;

        if (effectiveGripSize <= 0.0f || windowSize.x <= 0.0f || windowSize.y <= 0.0f) {
            return false;
        }

        const float u = (windowPos.x + windowSize.x) - ctx->MousePos.x;
        const float v = (windowPos.y + windowSize.y) - ctx->MousePos.y;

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
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return false;

        if (ctx->CurrentWindowFlags & ShadowWindowFlags_NoMouseInputs) {
            return false;
        }

        bool allowMenuBarHover = false;

        // 弹窗存在且当前正在绘制背景控件时屏蔽交互（弹窗优先级最高，多层级弹窗互相遮挡判定）
        if (!ctx->ActivePopups.empty()) {
            if (!ctx->InPopup) {
                if (ctx->MenuBarStack > 0 && ctx->MenuBarClickedThisFrame &&
                    ctx->CurrentWindow && ctx->CurrentWindow->Id == ctx->ActiveMenuBarWindowId) {
                    allowMenuBarHover = true;
                    for (size_t pid : ctx->ActivePopups) {
                        auto it = ctx->Windows.find(pid);
                        if (it != ctx->Windows.end() && it->second.Id != 0) {
                            if (IsMouseHoveringRaw(it->second.Pos, it->second.Size)) {
                                allowMenuBarHover = false;
                                break;
                            }
                        }
                    }
                }
                if (!allowMenuBarHover) {
                    return false; // 不是任何弹窗内的控件，直接屏蔽
                }
            }
            else if (!ctx->PopupStack.empty()) {
                size_t currentPopupId = ctx->PopupStack.back().Id;
                bool foundCurrent = false;
                for (size_t pid : ctx->ActivePopups) {
                    if (foundCurrent) {
                        // 在 ActivePopups 里排名靠后的属于更顶层的弹窗
                        auto it = ctx->Windows.find(pid);
                        if (it != ctx->Windows.end() && it->second.Id != 0) {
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
        if (!ctx->InPopup && !ctx->InTooltip && ctx->CurrentWindow && !allowMenuBarHover) {
            if (ctx->HoveredWindowId != ctx->CurrentWindow->Id) {
                if (!allowWhileActive) {
                    return false;
                }
                bool activeInThisWindow = ctx->IsDragging || ctx->IsResizing || ctx->IsDraggingScrollbar ||
                    (ctx->ActiveDragWindowId == ctx->CurrentWindow->Id &&
                        (ctx->DraggingSliderId != 0 || ctx->DraggingTabId != 0 ||
                            ctx->DraggingTabBarScrollId != 0 || ctx->DraggingListBoxScrollId != 0));

                if (!activeInThisWindow) {
                    return false;
                }
            }
        }

        return true;
    }

    inline bool IsAnyOtherWindowDragging(size_t selfId) noexcept {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return false;

        if (ctx->DraggingSliderId != 0 || ctx->IsDraggingSV || ctx->IsDraggingHue ||
            ctx->IsDraggingAlpha || ctx->DraggingTabId != 0 ||
            ctx->DraggingTabBarScrollId != 0 || ctx->DraggingListBoxScrollId != 0) {
            return true;
        }

        for (size_t i = 0; i < ctx->PopupStack.size(); ++i) {
            const auto& frame = ctx->PopupStack.Data[i];
            if (frame.Id != 0 && frame.CurrentWindowId != 0 && frame.CurrentWindowId != selfId) {
                if (frame.IsDragging || frame.IsResizing || frame.IsDraggingScrollbar) {
                    return true;
                }
            }
        }

        for (const auto& pair : ctx->Windows) {
            if (pair.first == selfId) continue;
            if (ctx->FrameCount - pair.second.LastAccessedFrame > 1) continue;

            bool overriddenByStack = false;
            for (size_t i = 0; i < ctx->PopupStack.size(); ++i) {
                if (ctx->PopupStack.Data[i].CurrentWindowId == pair.first) {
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
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return false;

        if (ctx->AssigningHotkey) {
            if (key == ShadowKey_Escape) {
                *ctx->AssigningHotkey = ShadowKey_None;
            }
            else {
                *ctx->AssigningHotkey = key;
            }
            ctx->AssigningHotkey = nullptr;
            return true;
        }
        return false;
    }

    inline bool HandleKeyDown(ShadowKey key, bool isRepeat = false) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return false;

        if (key <= ShadowKey_None || key >= ShadowKey_COUNT) return false;
        if (TryAssignKey(key)) return true;
        if (!ctx->KeyStates[key]) {
            ctx->HotkeyToggles[key] = !ctx->HotkeyToggles[key];
            ctx->KeyPressed[key] = true; // 仅在初次按下的那一帧置为 true
            ctx->KeyPressTime[key] = ctx->RealTimeSeconds;
        }
        else if (isRepeat) {
            // 当接收到操作系统/引擎发出的重复按键事件时，触发单帧脉冲以支持长按连发
            ctx->KeyPressed[key] = true;
        }
        ctx->KeyStates[key] = true;
        return false;
    }

    inline void HandleKeyUp(ShadowKey key) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx || key <= ShadowKey_None || key >= ShadowKey_COUNT) return;
        ctx->KeyStates[key] = false;
        ctx->KeyPressTime[key] = 0.0;
    }

    // 检查某个按键是否是已注册的热键
    inline bool IsHotkeyRegistered(ShadowKey key) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx || key <= ShadowKey_None || key >= ShadowKey_COUNT) return false;
        for (auto& info : ctx->RegisteredHotkeyInfos) {
            if (*info.hotkey == key && key != ShadowKey_None) {
                return true;
            }
        }
        return false;
    }

    // 更新所有已注册热键的 is_active 状态（每帧调用，无论菜单是否打开）
    inline void UpdateAllHotkeyStates() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        for (auto& info : ctx->RegisteredHotkeyInfos) {
            bool validKey = info.hotkey && (*info.hotkey > ShadowKey_None && *info.hotkey < ShadowKey_COUNT);
            if (info.is_active && info.mode) {
                switch (*info.mode) {
                case HotkeyMode::None:
                    *info.is_active = false;
                    break;
                case HotkeyMode::HoldOn:
                    *info.is_active = validKey && ctx->KeyStates[*info.hotkey];
                    break;
                case HotkeyMode::HoldOff:
                    *info.is_active = validKey && !ctx->KeyStates[*info.hotkey];
                    break;
                case HotkeyMode::ToggleOn:
                    *info.is_active = validKey && ctx->HotkeyToggles[*info.hotkey];
                    break;
                case HotkeyMode::AlwaysOn:
                    *info.is_active = true;
                    break;
                }
            }
            else if (info.is_active) {
                // 没有模式指针（简单版本的HotKey），is_active 就是 hotkey 是否被按下
                *info.is_active = validKey && ctx->KeyStates[*info.hotkey];
            }
        }
    }

    // 注册函数
    inline void RegisterHotkey(int* hotkey, HotkeyMode* mode, bool* is_active) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        // 检查是否已注册（通过hotkey指针判断）
        for (auto& info : ctx->RegisteredHotkeyInfos) {
            if (info.hotkey == hotkey) {
                // 已注册，更新信息
                info.mode = mode;
                info.is_active = is_active;
                return;
            }
        }
        // 未注册，添加新条目
        ctx->RegisteredHotkeyInfos.push_back({ hotkey, mode, is_active });
    }

    inline ShadowMouseCursor GetMouseCursor() {
        GuiContext* ctx = GetCurrentContext();
        return ctx ? ctx->MouseCursor : ShadowMouseCursor_Arrow;
    }

    inline void SetMouseCursor(ShadowMouseCursor cursor_type) {
        if (GuiContext* ctx = GetCurrentContext()) {
            ctx->MouseCursor = cursor_type;
        }
    }

    inline void AddMousePosEvent(float x, float y) {
        if (GuiContext* ctx = GetCurrentContext()) {
            ctx->MousePos.x = x; ctx->MousePos.y = y;
        }
    }

    inline void ResetDragStates(GuiContext* ctx) noexcept {
        if (!ctx) return;
        ctx->IsDragging = false;
        ctx->IsResizing = false;
        ctx->IsDraggingScrollbar = false;
        ctx->DraggingSliderId = 0;
        ctx->DraggingTabId = 0;
        ctx->DraggingTabBarId = 0;
        ctx->DraggingTabDisplayInfo.id = 0;
        ctx->DraggingTabBarScrollId = 0;
        ctx->DraggingListBoxScrollId = 0;
        ctx->ActiveDragWindowId = 0;
        ctx->IsDraggingSV = false;
        ctx->IsDraggingHue = false;
        ctx->IsDraggingAlpha = false;
        for (auto& pair : ctx->Windows) {
            pair.second.IsDragging = false;
            pair.second.IsResizing = false;
            pair.second.IsDraggingScrollbar = false;
        }
    }

    inline void AddMouseButtonEvent(ShadowMouseButton button, bool down) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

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
            bool wasDown = (mouseKey != ShadowKey_None) ? ctx->KeyStates[mouseKey] : false;
            if (mouseKey != ShadowKey_None && HandleKeyDown(mouseKey)) {
                return;
            }
            if (button == ShadowMouseButton_Left) {
                ctx->MouseDown = true;
                if (!wasDown) ctx->MouseClicked = true;
            }
            else if (button == ShadowMouseButton_Right) {
                ctx->RightMouseDown = true;
                if (!wasDown) ctx->RightMouseClicked = true;
            }
            else if (button == ShadowMouseButton_Middle) {
                ctx->MiddleMouseDown = true;
                if (!wasDown) ctx->MiddleMouseClicked = true;
            }
        }
        else {
            if (mouseKey != ShadowKey_None) {
                HandleKeyUp(mouseKey);
            }
            if (button == ShadowMouseButton_Left) {
                ctx->MouseDown = false;
                ResetDragStates(ctx);
            }
            else if (button == ShadowMouseButton_Right) {
                ctx->RightMouseDown = false;
            }
            else if (button == ShadowMouseButton_Middle) {
                ctx->MiddleMouseDown = false;
            }
        }
    }

    inline void AddMouseWheelEvent(float wheelY) {
        if (GuiContext* ctx = GetCurrentContext()) {
            ctx->MouseWheel += wheelY;
        }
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
        if (GuiContext* ctx = GetCurrentContext()) {
            if (IsValidInputCodepoint(static_cast<uint32_t>(c))) {
                ctx->InputChars.push_back(static_cast<uint32_t>(c));
            }
        }
    }

    inline void AddInputCharacterUTF16(unsigned short c) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        uint32_t cp = static_cast<uint32_t>(c);
        if (cp >= UNICODE_SURROGATE_HIGH_MIN && cp <= UNICODE_SURROGATE_HIGH_MAX) {
            ctx->InputPendingSurrogate = static_cast<uint16_t>(cp);
            return;
        }
        if (cp >= UNICODE_SURROGATE_LOW_MIN && cp <= UNICODE_SURROGATE_LOW_MAX) {
            if (ctx->InputPendingSurrogate >= UNICODE_SURROGATE_HIGH_MIN &&
                ctx->InputPendingSurrogate <= UNICODE_SURROGATE_HIGH_MAX) {
                uint32_t high = static_cast<uint32_t>(ctx->InputPendingSurrogate) - UNICODE_SURROGATE_HIGH_MIN;
                uint32_t low = cp - UNICODE_SURROGATE_LOW_MIN;
                ctx->InputPendingSurrogate = 0;
                AddInputCharacter(UNICODE_BMP_SUPPLEMENT_BASE + ((high << 10) | low));
            }
            else {
                ctx->InputPendingSurrogate = 0;
            }
            return;
        }
        ctx->InputPendingSurrogate = 0;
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

    // 弹窗状态控制
    inline void ResetMenuBarState() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        ctx->MenuBarClickedThisFrame = false;
        ctx->MenuBarClickPending = false;
        ctx->ActiveMenuBarWindowId = 0;
        ctx->ActiveMenuBarMin = { 0.f, 0.f };
        ctx->ActiveMenuBarMax = { 0.f, 0.f };
    }

    inline void OpenPopup(size_t id) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        if (std::find(ctx->ActivePopups.begin(), ctx->ActivePopups.end(), id) == ctx->ActivePopups.end()) {
            ctx->ActivePopups.push_back(id);
        }
    }

    inline void OpenPopup(std::string_view name) {
        OpenPopup(GetID(name));
    }

    inline bool IsPopupOpen(size_t id) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return false;

        return std::find(ctx->ActivePopups.begin(), ctx->ActivePopups.end(), id) != ctx->ActivePopups.end();
    }

    inline bool IsPopupOpen(std::string_view name) {
        return IsPopupOpen(GetID(name));
    }

    inline bool IsInDirectAutoSizingPopup() noexcept {
        GuiContext* ctx = GetCurrentContext();
        return ctx && ctx->InPopup && !ctx->InTooltip && !ctx->PopupStack.empty()
            && ctx->ListBoxStateStack.size() == ctx->PopupStack.back().ListBoxDepth;
    }

    inline void CloseCurrentPopup() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        if (ctx->ActivePopups.empty())
            return;

        const size_t closingId = ctx->ActivePopups.back();

        // 仅当被关闭的弹窗正是当前正在绘制的栈顶弹窗时，才标记备份为已关闭
        if (ctx->InPopup && !ctx->PopupStack.empty() && ctx->PopupStack.back().Id == closingId) {
            ctx->PopupStack.back().Closed = true;
        }

        ctx->ActivePopups.pop_back();

        if (ctx->ActivePopups.empty()) {
            ResetMenuBarState();
        }
    }

    // 控件布局与状态查询
    inline void SetLastItemInfo(Vec2 min, Vec2 max, size_t id, bool disabled = false) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        ctx->LastItemMin = min;
        ctx->LastItemMax = max;
        ctx->LastItemId = id;
        ctx->LastItemDisabled = disabled;

        Vec2 size = { max.x - min.x, max.y - min.y };
        bool hovered = !disabled && IsRectVisible(min, size) && IsMouseHovering(min, size);

        ctx->LastItemClicked[ShadowMouseButton_Left] = hovered && ctx->MouseClickedThisFrame;
        ctx->LastItemClicked[ShadowMouseButton_Right] = hovered && ctx->RightMouseClickedThisFrame;
        ctx->LastItemClicked[ShadowMouseButton_Middle] = hovered && ctx->MiddleMouseClickedThisFrame;

        if (ctx->InTooltip) {
            ctx->CurrentTooltipSize.x = std::max(ctx->CurrentTooltipSize.x, max.x - ctx->WindowPos.x + GetEffectiveWindowPaddingX());
            ctx->CurrentTooltipSize.y = std::max(ctx->CurrentTooltipSize.y, max.y - ctx->WindowPos.y + GetEffectiveWindowPaddingY());
        }
    }

    inline void ItemSize(Vec2 min, Vec2 max, bool updatePopupMaxX = true) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        ctx->LastItemMaxX = max.x;
        if (updatePopupMaxX && IsInDirectAutoSizingPopup()) {
            ctx->PopupStack.back().PopupMaxX = std::max(ctx->PopupStack.back().PopupMaxX, max.x);
        }
        if (!ctx->SameLineActive) {
            ctx->LineStartY = min.y;
            ctx->LineMaxY = max.y;
        }
        else {
            ctx->LineMaxY = std::max(ctx->LineMaxY, max.y);
            ctx->SameLineActive = false;
        }
        SetCursorPosY(GetCursorPosY() + (ctx->LineMaxY - min.y) + ctx->Style.ItemSpacing.y);
        SetCursorPosX(ctx->IndentX);
    }

    inline void ItemSize(Vec2 size, bool updatePopupMaxX = true) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        ItemSize(ctx->Cursor, { ctx->Cursor.x + size.x, ctx->Cursor.y + size.y }, updatePopupMaxX);
    }

    inline bool ItemAdd(Vec2 min, Vec2 max, size_t id, bool disabled = false) {
        SetLastItemInfo(min, max, id, disabled);
        return IsRectVisible(min, { max.x - min.x, max.y - min.y });
    }

    inline bool ItemAdd(Vec2 size, size_t id, bool disabled = false) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return false;

        return ItemAdd(ctx->Cursor, { ctx->Cursor.x + size.x, ctx->Cursor.y + size.y }, id, disabled);
    }

    inline bool IsItemActive() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx || ctx->LastItemId == 0) return false;
        return ctx->ActiveId == ctx->LastItemId;
    }

    inline bool IsItemActivated() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx || ctx->LastItemId == 0) return false;
        return ctx->ActiveId == ctx->LastItemId && ctx->ActiveIdPreviousFrame != ctx->LastItemId;
    }

    inline bool IsItemDeactivated() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx || ctx->LastItemId == 0) return false;
        return ctx->ActiveIdPreviousFrame == ctx->LastItemId && ctx->ActiveId != ctx->LastItemId;
    }

    inline bool IsItemClicked(ShadowMouseButton button = 0) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx || button < 0 || button >= ShadowMouseButton_COUNT) return false;
        return ctx->LastItemClicked[button];
    }

    inline bool IsItemVisible() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx || !ctx->InActiveTab) return false;
        Vec2 size = { ctx->LastItemMax.x - ctx->LastItemMin.x, ctx->LastItemMax.y - ctx->LastItemMin.y };
        if (size.x <= 0.0f && size.y <= 0.0f) return false;
        return IsRectVisible(ctx->LastItemMin, size);
    }

    inline bool IsItemHovered(ShadowHoveredFlags flags = ShadowHoveredFlags_None) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx || !ctx->InActiveTab) return false;

        Vec2 min = ctx->LastItemMin;
        Vec2 max = ctx->LastItemMax;
        size_t id = ctx->LastItemId;

        bool disabled = ctx->LastItemDisabled;
        if (disabled && !(flags & ShadowHoveredFlags_AllowWhenDisabled)) {
            return false;
        }

        if (!IsRectVisible(min, { max.x - min.x, max.y - min.y })) {
            return false;
        }

        bool hasActiveItem = ctx->ActiveInputId != 0 || ctx->DraggingSliderId != 0 ||
            ctx->IsDragging || ctx->IsResizing || ctx->IsDraggingScrollbar ||
            ctx->DraggingTabId != 0 || ctx->DraggingTabBarScrollId != 0 ||
            ctx->DraggingListBoxScrollId != 0;

        if (hasActiveItem && !(flags & ShadowHoveredFlags_AllowWhenBlockedByActiveItem)) {
            bool isSelfActive = false;
            if (id != 0) {
                if (ctx->DraggingSliderId == id) {
                    isSelfActive = true;
                }
                ctx->IDStack.push_back(id);
                size_t sliderInputId = GetID("##SliderInput");
                ctx->IDStack.pop_back();
                if (ctx->ActiveInputId == sliderInputId) {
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

        size_t currentId = (id != 0) ? id : (static_cast<size_t>(ctx->WidgetCount) + 1000000ULL);
        ctx->HoveredIdCurrentFrame = currentId;

        uint64_t currentTime = static_cast<uint64_t>(ctx->RealTimeSeconds * 1000.0);

        if (ctx->LastHoveredIdEval != currentId) {
            if (ctx->HoveredIdPreviousFrame != currentId) {
                ctx->HoveredIdTimerStart = currentTime;
                ctx->HoveredIdStationaryTriggered = false;
                ctx->HoveredIdDelayTriggered = false;
            }
            ctx->LastHoveredIdEval = currentId;
        }

        if (ctx->MouseIsStationary) {
            ctx->HoveredIdStationaryTriggered = true;
        }

        if (flags & ShadowHoveredFlags_Stationary) {
            if (!ctx->HoveredIdStationaryTriggered) {
                return false;
            }
        }

        uint32_t requiredDelay = 0;
        if (flags & ShadowHoveredFlags_DelayNormal) requiredDelay = static_cast<uint32_t>(ctx->Style.HoverDelayNormalMS);
        else if (flags & ShadowHoveredFlags_DelayShort) requiredDelay = static_cast<uint32_t>(ctx->Style.HoverDelayShortMS);

        if (requiredDelay > 0) {
            bool useSharedDelay = !(flags & ShadowHoveredFlags_NoSharedDelay);
            if (useSharedDelay && ctx->SharedDelayActive && currentTime <= ctx->SharedDelayExpirationTime) {
            }
            else {
                uint64_t waitTime = currentTime - std::max(ctx->HoveredIdTimerStart, ctx->MouseStationaryStartTime);
                if (!ctx->HoveredIdDelayTriggered) {
                    if (waitTime >= requiredDelay) {
                        ctx->HoveredIdDelayTriggered = true;
                    }
                    else {
                        return false;
                    }
                }
            }

            if (useSharedDelay && (ctx->HoveredIdDelayTriggered || requiredDelay == 0)) {
                ctx->SharedDelayActive = true;
                ctx->SharedDelayExpirationTime = currentTime + static_cast<uint64_t>(ctx->Style.HoverSharedDelayMS);
            }
        }

        return true;
    }

    inline Vec2 GetItemRectMin() {
        GuiContext* ctx = GetCurrentContext();
        return ctx ? ctx->LastItemMin : Vec2{ 0.f, 0.f };
    }

    inline Vec2 GetItemRectMax() {
        GuiContext* ctx = GetCurrentContext();
        return ctx ? ctx->LastItemMax : Vec2{ 0.f, 0.f };
    }

    inline Vec2 GetItemRectSize() {
        GuiContext* ctx = GetCurrentContext();
        return ctx ? Vec2{ ctx->LastItemMax.x - ctx->LastItemMin.x, ctx->LastItemMax.y - ctx->LastItemMin.y } : Vec2{ 0.f, 0.f };
    }

    inline size_t GetItemID() {
        GuiContext* ctx = GetCurrentContext();
        return ctx ? ctx->LastItemId : 0;
    }

    // 调试错误检查与帧生命周期
    inline void CheckAndDrawErrors() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        std::string errorMsg;
        if (ctx->BeginStack > 0) errorMsg = std::format("ERROR: Begin() called {} time(s) without matching End()!", ctx->BeginStack);
        else if (ctx->BeginStack < 0) errorMsg = std::format("ERROR: End() called {} time(s) without matching Begin()!", -ctx->BeginStack);
        else if (ctx->PopupStack.size() > 0) errorMsg = std::format("ERROR: BeginPopup() called {} time(s) without matching EndPopup()!", ctx->PopupStack.size());
        else if (ctx->TabBarStack > 0) errorMsg = std::format("ERROR: BeginTabBar() called {} time(s) without matching EndTabBar()!", ctx->TabBarStack);
        else if (ctx->TabBarStack < 0) errorMsg = std::format("ERROR: EndTabBar() called {} time(s) without matching BeginTabBar()!", -ctx->TabBarStack);
        else if (ctx->TabItemStack > 0) errorMsg = std::format("ERROR: BeginTabItem() called {} time(s) without matching EndTabItem()!", ctx->TabItemStack);
        else if (ctx->TabItemStack < 0) errorMsg = std::format("ERROR: EndTabItem() called {} time(s) without matching BeginTabItem()!", -ctx->TabItemStack);
        else if (ctx->TreeNodeStack > 0) errorMsg = std::format("ERROR: TreeNode() called {} time(s) without matching TreePop()!", ctx->TreeNodeStack);
        else if (ctx->TreeNodeStack < 0) errorMsg = std::format("ERROR: TreePop() called {} time(s) without matching TreeNode()!", -ctx->TreeNodeStack);
        else if (ctx->ListBoxStack > 0) errorMsg = std::format("ERROR: BeginListBox() called {} time(s) without matching EndListBox()!", ctx->ListBoxStack);
        else if (ctx->ListBoxStack < 0) errorMsg = std::format("ERROR: EndListBox() called {} time(s) without matching BeginListBox()!", -ctx->ListBoxStack);
        else if (ctx->MenuBarStack > 0) errorMsg = std::format("ERROR: BeginMenuBar() called {} time(s) without matching EndMenuBar()!", ctx->MenuBarStack);
        else if (ctx->MenuBarStack < 0) errorMsg = std::format("ERROR: EndMenuBar() called {} time(s) without matching BeginMenuBar()!", -ctx->MenuBarStack);
        else if (ctx->MenuStack > 0) errorMsg = std::format("ERROR: BeginMenu() called {} time(s) without matching EndMenu()!", ctx->MenuStack);
        else if (ctx->MenuStack < 0) errorMsg = std::format("ERROR: EndMenu() called {} time(s) without matching BeginMenu()!", -ctx->MenuStack);
        else if (ctx->FontStack.size() > 0) errorMsg = std::format("ERROR: PushFont() called {} time(s) without matching PopFont()!", ctx->FontStack.size());
        else if (ctx->TextureStack.size() > 0) errorMsg = std::format("ERROR: PushTexture() called {} time(s) without matching PopTexture()!", ctx->TextureStack.size());
        else if (ctx->TextOutlineStack.size() > 0) errorMsg = std::format("ERROR: PushTextOutline() called {} time(s) without matching PopTextOutline()!", ctx->TextOutlineStack.size());
        else if (ctx->TextPixelSnapStack.size() > 0) errorMsg = std::format("ERROR: PushTextPixelSnap() called {} time(s) without matching PopTextPixelSnap()!", ctx->TextPixelSnapStack.size());
        else if (ctx->ClipStack.size() > 0) errorMsg = std::format("ERROR: PushClipRect() called {} time(s) without matching PopClipRect()!", ctx->ClipStack.size());
        else if (ctx->DisabledStack.size() > 0) errorMsg = std::format("ERROR: BeginDisabled() called {} time(s) without matching EndDisabled()!", ctx->DisabledStack.size());
        else if (ctx->TextWrapPosStack.size() > 0) errorMsg = std::format("ERROR: PushTextWrapPos() called {} time(s) without matching PopTextWrapPos()!", ctx->TextWrapPosStack.size());
        else if (ctx->StyleVarStack.size() > 0) errorMsg = std::format("ERROR: PushStyleVar() called {} time(s) without matching PopStyleVar()!", ctx->StyleVarStack.size());
        else if (ctx->StyleColorStack.size() > 0) errorMsg = std::format("ERROR: PushStyleColor() called {} time(s) without matching PopStyleColor()!", ctx->StyleColorStack.size());
        else if (ctx->GammaStack.size() > 0) errorMsg = std::format("ERROR: PushGamma() called {} time(s) without matching PopGamma()!", ctx->GammaStack.size());
        else if (ctx->InTooltip) errorMsg = "ERROR: BeginTooltip() called without matching EndTooltip()!";

        if (!errorMsg.empty()) {
            const bool prevClipping = ctx->ClippingEnabled;
            ctx->ClippingEnabled = false;
            GetWindowDrawList()->AddText(ctx->DefaultFont, 1.0f, GetColor(GuiCol_TextShadow), GetColor(GuiCol_TextOutline), { 5.f, 5.f }, GetColor(GuiCol_ErrorText), errorMsg);
            ctx->ClippingEnabled = prevClipping;
        }
    }

    inline void NewFrame() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        // 高精度时钟接管长按连发脉冲触发
        if (ctx->Style.KeyRepeatRate > 0.0f) {
            for (int vk = 0; vk < ShadowKey_COUNT; ++vk) {
                if (ctx->KeyStates[vk]) {
                    double t = ctx->RealTimeSeconds - ctx->KeyPressTime[vk];
                    double t_prev = t - ctx->DeltaTime;
                    if (t >= ctx->Style.KeyRepeatDelay) {
                        int count_curr = static_cast<int>((t - ctx->Style.KeyRepeatDelay) / ctx->Style.KeyRepeatRate);
                        int count_prev = (t_prev >= ctx->Style.KeyRepeatDelay) ? static_cast<int>((t_prev - ctx->Style.KeyRepeatDelay) / ctx->Style.KeyRepeatRate) : -1;
                        if (count_curr > count_prev) {
                            ctx->KeyPressed[vk] = true;
                        }
                    }
                }
            }
        }

        uint64_t currentMS = static_cast<uint64_t>(ctx->RealTimeSeconds * 1000.0);

        if (!ctx->StyleInitialized) {
            StyleColorsOcean();
            ctx->StyleInitialized = true;
        }

        ctx->FrameCount++;
        ctx->MouseCursor = ShadowMouseCursor_Arrow;

        if (!ctx->MouseDown) {
            ResetDragStates(ctx);
        }

        ctx->ActiveIdPreviousFrame = ctx->ActiveId;
        if (!ctx->MouseDown && !ctx->RightMouseDown && !ctx->MiddleMouseDown && ctx->ActiveInputId == 0 && ctx->AssigningHotkey == nullptr && ctx->DraggingSliderId == 0) {
            ctx->ActiveId = 0;
        }

        ctx->MenuBarClickPending = false;
        if (ctx->ActivePopups.empty()) {
            ResetMenuBarState();
        }
        else if (ctx->ActiveMenuBarWindowId != 0) {
            auto itWin = ctx->Windows.find(ctx->ActiveMenuBarWindowId);
            if (itWin == ctx->Windows.end() || (ctx->FrameCount - itWin->second.LastAccessedFrame > 1)) {
                ResetMenuBarState();
            }
        }

        if ((ctx->MouseClicked || ctx->RightMouseClicked) && !ctx->ActivePopups.empty()) {
            bool clickedInsideAny = false;
            for (int i = (int)ctx->ActivePopups.size() - 1; i >= 0; --i) {
                size_t pid = ctx->ActivePopups[i];
                auto itWin = ctx->Windows.find(pid);
                if (itWin == ctx->Windows.end()) continue;
                const auto& win = itWin->second;
                if (ctx->MousePos.x >= win.Pos.x && ctx->MousePos.x <= win.Pos.x + win.Size.x &&
                    ctx->MousePos.y >= win.Pos.y && ctx->MousePos.y <= win.Pos.y + win.Size.y) {
                    ctx->ActivePopups.resize(i + 1);
                    clickedInsideAny = true;
                    break;
                }
            }
            if (!clickedInsideAny) {
                bool clickedInsideMenuBar = ctx->MouseClicked &&
                    ctx->MenuBarClickedThisFrame &&
                    ctx->ActiveMenuBarWindowId != 0 &&
                    ctx->ActiveMenuBarMax.x > ctx->ActiveMenuBarMin.x &&
                    ctx->ActiveMenuBarMax.y > ctx->ActiveMenuBarMin.y &&
                    ctx->MousePos.x >= ctx->ActiveMenuBarMin.x && ctx->MousePos.x <= ctx->ActiveMenuBarMax.x &&
                    ctx->MousePos.y >= ctx->ActiveMenuBarMin.y && ctx->MousePos.y <= ctx->ActiveMenuBarMax.y;
                if (clickedInsideMenuBar) {
                    ctx->MenuBarClickPending = true;
                }
                else {
                    ctx->ActivePopups.clear();
                    ctx->ActiveInputId = 0;
                    ctx->MouseClicked = false;
                    ctx->RightMouseClicked = false;
                    ResetMenuBarState();
                }
            }
        }

        ctx->MouseClickedThisFrame = ctx->MouseClicked;
        ctx->RightMouseClickedThisFrame = ctx->RightMouseClicked;
        ctx->MiddleMouseClickedThisFrame = ctx->MiddleMouseClicked;

        for (auto& pair : ctx->Windows) {
            pair.second.DrawList.Clear();
            if (ctx->FrameCount - pair.second.LastAccessedFrame > 1) {
                pair.second.IsDragging = false;
                pair.second.IsResizing = false;
                pair.second.IsDraggingScrollbar = false;
            }
        }
        ctx->TooltipDrawList.Clear();
        ctx->BackgroundDrawList.Clear();
        ctx->ForegroundDrawList.Clear();

        ctx->HoveredWindowId = 0;
        ctx->PopupStack.clear();
        ctx->InPopup = false;
        ctx->InTooltip = false;

        bool popupActive = !ctx->ActivePopups.empty();
        if (!popupActive) {
            for (auto it = ctx->WindowDisplayOrder.rbegin(); it != ctx->WindowDisplayOrder.rend(); ++it) {
                size_t id = *it;
                auto& win = ctx->Windows[id];
                if (ctx->FrameCount - win.LastAccessedFrame <= 1) {
                    if (!(win.CurrentWindowFlags & ShadowWindowFlags_NoMouseInputs)) {
                        if (ctx->MousePos.x >= win.Pos.x && ctx->MousePos.x <= win.Pos.x + win.Size.x &&
                            ctx->MousePos.y >= win.Pos.y && ctx->MousePos.y <= win.Pos.y + win.Size.y) {
                            ctx->HoveredWindowId = id;
                            break;
                        }
                    }
                }
            }
        }

        ctx->FontStack.clear();
        ctx->TextureStack.clear();
        ctx->TextOutlineStack.clear();
        ctx->TextPixelSnapStack.clear();
        ctx->GammaStack.clear();

        ctx->ClipStack.clear();
        ctx->ClippingEnabled = false;
        ctx->ClipMin = { 0.f, 0.f };
        ctx->ClipMax = { 0.f, 0.f };
        ctx->DisabledStack.clear();
        ctx->TextWrapPosStack.clear();
        ctx->TreeNodeNoIndentStack.clear();
        ctx->ListBoxStateStack.clear();
        ctx->IndentX = 0.f;

        while (!ctx->StyleVarStack.empty()) {
            PopStyleVar();
        }
        while (!ctx->StyleColorStack.empty()) {
            PopStyleColor();
        }

        UpdateItemHeight();

        ctx->InActiveTab = true;
        ctx->BeginStack = 0;
        ctx->TabBarStack = 0;
        ctx->TabItemStack = 0;
        ctx->TabBarStateStack.clear();
        ctx->CurrentTabBarId = 0;
        ctx->CurrentTabBarFlags = ShadowTabBarFlags_None;
        ctx->TabBarOrigin = { 0.f, 0.f };
        ctx->TabBarViewWidth = 0.f;
        ctx->TabBarContentWidthAccum = 0.f;
        ctx->TabBarNeedsScrollbar = false;
        ctx->TreeNodeStack = 0;
        ctx->ListBoxStack = 0;
        ctx->IDStack.clear();
        ctx->MenuBarStack = 0;
        ctx->MenuStack = 0;
        ctx->MenuStateStack.clear();

        ctx->TabBarHoverRects = std::move(ctx->TabBarHoverRectsPending);
        ctx->TabBarHoverRectsPending.clear();

        float dx = ctx->MousePos.x - ctx->MousePosPrev.x;
        float dy = ctx->MousePos.y - ctx->MousePosPrev.y;
        if (dx * dx + dy * dy > ctx->Style.MouseStationaryMoveThreshold * ctx->Style.MouseStationaryMoveThreshold) {
            ctx->MouseStationaryStartTime = currentMS;
            ctx->MouseIsStationary = false;
            ctx->MousePosPrev = ctx->MousePos;
        }
        else {
            if (currentMS - ctx->MouseStationaryStartTime >= static_cast<uint64_t>(ctx->Style.MouseStationaryTimeMS)) {
                ctx->MouseIsStationary = true;
            }
        }

        ctx->HoveredIdPreviousFrame = ctx->HoveredIdCurrentFrame;
        ctx->HoveredIdCurrentFrame = 0;
        ctx->LastHoveredIdEval = 0;
        ctx->WidgetCount = 0;

        ctx->HoveredListBoxIdPreviousFrame = ctx->HoveredListBoxIdCurrentFrame;
        ctx->HoveredListBoxIdCurrentFrame = 0;

        if (currentMS > ctx->SharedDelayExpirationTime) {
            ctx->SharedDelayActive = false;
        }

        ctx->SameLineActive = false;
        ctx->ImeDataPending = {};
    }

    inline void Render() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        CheckAndDrawErrors();

        ctx->DrawData.Clear();
        ctx->DrawData.Valid = true;
        ctx->DrawData.DisplaySize = ctx->IO.DisplaySize;

        ctx->DrawData.CmdLists.push_back(&ctx->BackgroundDrawList);

        for (size_t id : ctx->WindowDisplayOrder) {
            auto it = ctx->Windows.find(id);
            if (it != ctx->Windows.end()) {
                ctx->DrawData.CmdLists.push_back(&it->second.DrawList);
            }
        }

        // 依序迭代所有已被激活打开的弹窗，越深的层级越晚渲染，从而永远叠在最上层
        for (size_t id : ctx->ActivePopups) {
            auto it = ctx->Windows.find(id);
            if (it != ctx->Windows.end()) {
                ctx->DrawData.CmdLists.push_back(&it->second.DrawList);
            }
        }

        ctx->DrawData.CmdLists.push_back(&ctx->TooltipDrawList);
        ctx->DrawData.CmdLists.push_back(&ctx->ForegroundDrawList);

        ctx->ImeData = ctx->ImeDataPending;
        if (ctx->ActiveInputId == 0) {
            ctx->InputPendingSurrogate = 0;
        }

        ctx->MouseClicked = false;
        ctx->RightMouseClicked = false;
        ctx->MiddleMouseClicked = false;
        memset(ctx->KeyPressed, 0, sizeof(ctx->KeyPressed));
        ctx->InputChars.clear();
        ctx->MouseWheel = 0.f;
    }

    // 4. 容器与布局
    // 窗口
    inline bool Begin(std::string_view name, ShadowWindowFlags flags = ShadowWindowFlags_None) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return false;

        std::string_view display; size_t id;
        ParseLabel(name, display, id);

        auto& win = ctx->Windows[id];
        bool isReopening = (win.Id != 0) && (ctx->FrameCount - win.LastAccessedFrame > 1);
        if (win.Id == 0) {
            win.Id = id;
            win.Name = std::string(display);
            ctx->WindowDisplayOrder.push_back(id);
            win.Pos = ctx->WindowPos;
            win.Size = ctx->WindowSize;
            win.CurrentWindowFlags = flags;
        }
        else if (isReopening) {
            auto it = std::find(ctx->WindowDisplayOrder.begin(), ctx->WindowDisplayOrder.end(), id);
            if (it != ctx->WindowDisplayOrder.end()) {
                ctx->WindowDisplayOrder.erase(it);
                ctx->WindowDisplayOrder.push_back(id);
            }
            ctx->FocusedWindowId = id;
        }
        win.LastAccessedFrame = ctx->FrameCount;
        ctx->CurrentWindow = &win;

        bool mouseOverRaw = (ctx->MousePos.x >= win.Pos.x && ctx->MousePos.x <= win.Pos.x + win.Size.x &&
            ctx->MousePos.y >= win.Pos.y && ctx->MousePos.y <= win.Pos.y + win.Size.y);

        bool hasPopupOpen = !ctx->ActivePopups.empty();

        if (!hasPopupOpen && mouseOverRaw && (ctx->MouseClicked || ctx->RightMouseClicked)) {
            if (ctx->HoveredWindowId == id || ctx->HoveredWindowId == 0) {
                ctx->FocusedWindowId = id;
                auto it = std::find(ctx->WindowDisplayOrder.begin(), ctx->WindowDisplayOrder.end(), id);
                if (it != ctx->WindowDisplayOrder.end()) {
                    ctx->WindowDisplayOrder.erase(it);
                    ctx->WindowDisplayOrder.push_back(id);
                }
            }
        }

        if (ctx->HasNextWindowPos) {
            if (ctx->NextWindowPosCond == ShadowCond_Always || !win.PosSetOnce) {
                win.Pos = ctx->NextWindowPos;
                win.PosSetOnce = true;
            }
            ctx->HasNextWindowPos = false;
        }

        ctx->WindowPos = win.Pos;

        if (ctx->HasNextWindowSize) {
            if (ctx->NextWindowSizeCond == ShadowCond_Always || !win.SizeSetOnce) {
                win.Size = ctx->NextWindowSize;
                win.SizeSetOnce = true;
            }
            ctx->HasNextWindowSize = false;
        }

        ctx->WindowSize = win.Size;
        ctx->IsDragging = win.IsDragging;
        ctx->DragOffset = win.DragOffset;
        ctx->IsResizing = win.IsResizing;
        ctx->ResizeStartPos = win.ResizeStartPos;
        ctx->ResizeStartSize = win.ResizeStartSize;
        ctx->IsHoveringResize = win.IsHoveringResize;
        ctx->ScrollY = win.ScrollY;
        ctx->ContentHeight = win.ContentHeight;
        ctx->IsDraggingScrollbar = win.IsDraggingScrollbar;
        ctx->ScrollDragOffset = win.ScrollDragOffset;
        ctx->ContentStartY = win.ContentStartY;
        ctx->IsScrollApplied = win.IsScrollApplied;
        ctx->CurrentScrollbarWidth = win.CurrentScrollbarWidth;
        ctx->CurrentWindowFlags = flags;
        win.CurrentWindowFlags = flags;

        ctx->LastItemMaxX = 0.f;
        ctx->LastItemMin = { 0.f, 0.f };
        ctx->LastItemMax = { 0.f, 0.f };
        ctx->LastItemId = 0;
        ctx->LastItemDisabled = false;

        ctx->BeginStack++;
        ctx->IsScrollApplied = true;

        float min_x = ctx->Style.WindowMinSize.x;
        float min_y = ctx->Style.WindowMinSize.y;
        float max_x = FLT_MAX;
        float max_y = FLT_MAX;

        if (ctx->HasWindowSizeConstraints) {
            min_x = std::max(min_x, ctx->WindowSizeConstraintMin.x);
            min_y = std::max(min_y, ctx->WindowSizeConstraintMin.y);
            max_x = std::max(min_x, ctx->WindowSizeConstraintMax.x);
            max_y = std::max(min_y, ctx->WindowSizeConstraintMax.y);
            ctx->HasWindowSizeConstraints = false;
        }

        ctx->WindowSize.x = std::clamp(ctx->WindowSize.x, min_x, max_x);
        ctx->WindowSize.y = std::clamp(ctx->WindowSize.y, min_y, max_y);

        bool noResize = (flags & ShadowWindowFlags_NoResize) != 0;
        bool noMove = (flags & ShadowWindowFlags_NoMove) != 0;
        bool noScrollbar = (flags & ShadowWindowFlags_NoScrollbar) != 0;
        bool noTitleBar = (flags & ShadowWindowFlags_NoTitleBar) != 0;
        bool noMouseInputs = (flags & ShadowWindowFlags_NoMouseInputs) != 0;

        float titleBarHeight = noTitleBar ? 0.f : std::max(ctx->Style.TitleBarMinHeight, ctx->ItemHeight + ctx->Style.TitleBarPaddingY);
        float menuBarHeight = (flags & ShadowWindowFlags_MenuBar) ? ctx->ItemHeight : 0.f;
        Vec2 wholeWindowSize = ctx->WindowSize;

        float effectiveWindowRounding = CalcEffectiveRounding(ctx->Style.WindowRounding, ctx->WindowSize);
        ctx->CurrentWindowRounding = effectiveWindowRounding;

        bool canHoverChrome = CanMouseHoverCurrentContext(false);
        bool hoveringWholeWindow = noMouseInputs ? false : IsMouseHovering(ctx->WindowPos, wholeWindowSize);

        float effectiveGripSize = CalcEffectiveResizeGripSize(ctx->Style.ResizeGripSize, effectiveWindowRounding, ctx->WindowSize);
        ctx->IsHoveringResize = (!noResize && !noMouseInputs && !ctx->IsDraggingScrollbar && canHoverChrome)
            ? IsMouseHoveringResizeGrip(ctx->WindowPos, ctx->WindowSize, effectiveGripSize, effectiveWindowRounding)
            : false;

        bool isOtherDragging = IsAnyOtherWindowDragging(id);

        if (hoveringWholeWindow && ctx->MouseClicked) {
            ctx->ActiveInputId = 0;
        }

        float viewHeight = GetWindowScrollViewHeight();
        float maxScroll = GetScrollMaxY();
        ctx->ScrollY = std::clamp(ctx->ScrollY, 0.f, maxScroll);

        bool hoveringAnyTabBar = false;
        for (auto& [rectPos, rectSize] : ctx->TabBarHoverRects) {
            if (IsMouseHoveringRaw(rectPos, rectSize)) {
                hoveringAnyTabBar = true;
                break;
            }
        }

        bool overListBox = (ctx->HoveredListBoxIdPreviousFrame != 0);

        if (!noMouseInputs && hoveringWholeWindow && ctx->MouseWheel != 0.f && !hasPopupOpen && !hoveringAnyTabBar && !overListBox) {
            ctx->ScrollY -= ctx->MouseWheel * ctx->Style.ScrollSpeed;
            ctx->ScrollY = std::clamp(ctx->ScrollY, 0.f, maxScroll);
        }

        bool hoveringScrollbar = false;
        if (!noScrollbar && ctx->ContentHeight > viewHeight) {
            Vec2 trackPos, trackSize;
            GetWindowScrollbarTrackRect(ctx->WindowPos, ctx->WindowSize, ctx->ContentStartY, effectiveWindowRounding, trackPos, trackSize);

            if (trackSize.y > 0.f) {
                float thumbHeight = std::min(trackSize.y, std::max(ctx->Style.ScrollbarThumbMinSize, (viewHeight / ctx->ContentHeight) * trackSize.y));
                float thumbY = trackPos.y + (maxScroll > 0.f ? (ctx->ScrollY / maxScroll) * (trackSize.y - thumbHeight) : 0.f);
                Vec2 thumbPos = { trackPos.x, thumbY };
                Vec2 thumbSize = { trackSize.x, thumbHeight };

                bool blockScrollbarHover = noMouseInputs || ctx->IsHoveringResize || ctx->IsResizing || !canHoverChrome;
                bool hoveringThumb = blockScrollbarHover ? false : IsMouseHoveringRaw(thumbPos, thumbSize);
                bool hoveringTrack = blockScrollbarHover ? false : IsMouseHoveringRaw(trackPos, trackSize);

                if (hoveringTrack || hoveringThumb) { hoveringScrollbar = true; }

                if (!overListBox && !isOtherDragging) {
                    if (!noMouseInputs && ctx->MouseClicked && hoveringThumb) {
                        ctx->IsDraggingScrollbar = true;
                        ctx->ScrollDragOffset = ctx->MousePos.y - thumbPos.y;
                        ctx->MouseClicked = false;
                    }
                    else if (!noMouseInputs && ctx->MouseClicked && hoveringTrack) {
                        if (ctx->MousePos.y < thumbPos.y) ctx->ScrollY -= viewHeight;
                        else ctx->ScrollY += viewHeight;
                        ctx->ScrollY = std::clamp(ctx->ScrollY, 0.f, maxScroll);
                        ctx->MouseClicked = false;
                    }
                }

                if (ctx->IsDraggingScrollbar) {
                    if (ctx->MouseDown) {
                        float newThumbY = ctx->MousePos.y - ctx->ScrollDragOffset;
                        float ratio = (newThumbY - trackPos.y) / std::max(1.f, trackSize.y - thumbHeight);
                        ctx->ScrollY = std::clamp(ratio * maxScroll, 0.f, maxScroll);
                    }
                    else {
                        ctx->IsDraggingScrollbar = false;
                    }
                }
            }
            else {
                ctx->IsDraggingScrollbar = false;
            }
        }
        else {
            ctx->IsDraggingScrollbar = false;
        }

        if (!noMove && !noMouseInputs && !ctx->IsDragging && hoveringWholeWindow && ctx->MouseClicked && !ctx->IsHoveringResize && !isOtherDragging && !hoveringScrollbar) {
            ctx->IsDragging = true;
            ctx->DragOffset.x = ctx->MousePos.x - ctx->WindowPos.x;
            ctx->DragOffset.y = ctx->MousePos.y - ctx->WindowPos.y;
        }
        if (ctx->IsDragging && isOtherDragging) ctx->IsDragging = false;

        if (!noMove && !noMouseInputs && ctx->IsDragging) {
            ctx->WindowPos.x = ctx->MousePos.x - ctx->DragOffset.x;
            ctx->WindowPos.y = ctx->MousePos.y - ctx->DragOffset.y;
            if (!ctx->MouseDown) ctx->IsDragging = false;
        }

        if (!noResize && !noMouseInputs && !ctx->IsResizing && ctx->IsHoveringResize && ctx->MouseClicked && !isOtherDragging) {
            ctx->IsResizing = true;
            ctx->ResizeStartPos = ctx->MousePos;
            ctx->ResizeStartSize = ctx->WindowSize;
            ctx->MouseClicked = false;
        }
        if (ctx->IsResizing && isOtherDragging) ctx->IsResizing = false;

        if (!noResize && !noMouseInputs && ctx->IsResizing) {
            Vec2 delta = { ctx->MousePos.x - ctx->ResizeStartPos.x, ctx->MousePos.y - ctx->ResizeStartPos.y };
            ctx->WindowSize.x = std::clamp(ctx->ResizeStartSize.x + delta.x, min_x, max_x);
            ctx->WindowSize.y = std::clamp(ctx->ResizeStartSize.y + delta.y, min_y, max_y);
            if (!ctx->MouseDown) ctx->IsResizing = false;
        }

        effectiveWindowRounding = CalcEffectiveRounding(ctx->Style.WindowRounding, ctx->WindowSize);
        ctx->CurrentWindowRounding = effectiveWindowRounding;

        if (!isOtherDragging && (ctx->IsResizing || (ctx->IsHoveringResize && !hasPopupOpen))) {
            ctx->MouseCursor = ShadowMouseCursor_ResizeNWSE;
        }

        GetWindowDrawList()->AddRectFilled(ctx->WindowPos, ctx->WindowSize, GetColor(GuiCol_WindowBg), ctx->Style.WindowRounding);

        // 压入主窗口外框物理剪裁区域
        PushClipRect(
            ctx->WindowPos,
            { ctx->WindowPos.x + ctx->WindowSize.x, ctx->WindowPos.y + ctx->WindowSize.y }
        );

        if (!noTitleBar) {
            DrawRectFilledClippedToRoundedRect(
                GetWindowDrawList(),
                ctx->WindowPos,
                { ctx->WindowSize.x, titleBarHeight },
                ctx->WindowPos,
                ctx->WindowSize,
                effectiveWindowRounding,
                GetColor(GuiCol_TitleBarBg)
            );

            {
                float titleInsetX = std::max(ctx->Style.TitleBarTextOffsetX, CalcRoundedCornerInsetAtOffset(effectiveWindowRounding, ctx->Style.TitleBarTextOffsetY));
                float titleClipMinX = ctx->WindowPos.x + titleInsetX;
                float titleClipMaxX = std::max(titleClipMinX, ctx->WindowPos.x + ctx->WindowSize.x - titleInsetX);

                PushClipRect({ titleClipMinX, ctx->WindowPos.y }, { titleClipMaxX, ctx->WindowPos.y + titleBarHeight });
                float titleTextX = titleClipMinX;
                if (flags & ShadowWindowFlags_TextAlignCenter) {
                    float textW = MeasureTextSize(display).x;
                    titleTextX = ctx->WindowPos.x + (ctx->WindowSize.x - textW) * 0.5f;
                }
                else if (flags & ShadowWindowFlags_TextAlignRight) {
                    float textW = MeasureTextSize(display).x;
                    titleTextX = titleClipMaxX - textW;
                }
                GetWindowDrawList()->AddText({ titleTextX, ctx->WindowPos.y + ctx->Style.TitleBarTextOffsetY }, GetColor(GuiCol_Text), display);
                PopClipRect();
            }
        }

        if (flags & ShadowWindowFlags_MenuBar) {
            DrawRectFilledClippedToRoundedRect(
                GetWindowDrawList(),
                { ctx->WindowPos.x, ctx->WindowPos.y + titleBarHeight },
                { ctx->WindowSize.x, menuBarHeight },
                ctx->WindowPos,
                ctx->WindowSize,
                effectiveWindowRounding,
                GetColor(GuiCol_FrameBg)
            );
            float lineInsetX = CalcRoundedCornerInsetAtOffset(effectiveWindowRounding, titleBarHeight + menuBarHeight);
            float lineX1 = ctx->WindowPos.x + lineInsetX;
            float lineX2 = ctx->WindowPos.x + ctx->WindowSize.x - lineInsetX;
            if (lineX2 > lineX1) {
                GetWindowDrawList()->AddLine({ lineX1, ctx->WindowPos.y + titleBarHeight + menuBarHeight }, { lineX2, ctx->WindowPos.y + titleBarHeight + menuBarHeight }, GetColor(GuiCol_Border), ctx->Style.MenuBarBorderThickness);
            }
        }

        float headerHeight = titleBarHeight + menuBarHeight;
        float safePad = CalcRoundedCornerSafePadding(effectiveWindowRounding);
        float effectivePadX = std::max(ctx->Style.WindowPadding.x, safePad);
        float effectiveTopPadY = std::max(ctx->Style.WindowPadding.y, safePad - headerHeight);

        SetCursorScreenPos({ ctx->WindowPos.x + effectivePadX + ctx->IndentX, ctx->WindowPos.y + headerHeight + effectiveTopPadY });
        ctx->ContentStartY = ctx->Cursor.y;
        ctx->LineStartY = ctx->Cursor.y;
        ctx->LineMaxY = ctx->Cursor.y;
        ctx->SameLineActive = false;

        // 压入内容区专属剪裁区域，阻断控件滚动到标题栏上方与圆角边界外
        Vec2 contentClipMin, contentClipMax;
        GetWindowContentClipRect(contentClipMin, contentClipMax);
        PushClipRect(contentClipMin, contentClipMax);

        SetCursorPosY(GetCursorPosY() - ctx->ScrollY);

        return true;
    }

    inline void End() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        ctx->BeginStack--;

        float actualCursorY = ctx->Cursor.y + (ctx->IsScrollApplied ? ctx->ScrollY : 0.f);
        ctx->ContentHeight = actualCursorY - ctx->ContentStartY;

        // 弹出内容区专用剪裁框，接着再弹出整个主窗口剪裁框
        PopClipRect();
        PopClipRect();

        bool noResize = (ctx->CurrentWindowFlags & ShadowWindowFlags_NoResize) != 0;
        bool noScrollbar = (ctx->CurrentWindowFlags & ShadowWindowFlags_NoScrollbar) != 0;

        float viewHeight = GetWindowScrollViewHeight();

        float maxScroll = GetScrollMaxY();

        ctx->CurrentScrollbarWidth = 0.f;

        if (!noScrollbar && maxScroll > 0.f) {
            Vec2 trackPos, trackSize;
            GetWindowScrollbarTrackRect(ctx->WindowPos, ctx->WindowSize, ctx->ContentStartY, ctx->CurrentWindowRounding, trackPos, trackSize);

            if (trackSize.y > 0.f) {
                ctx->CurrentScrollbarWidth = ctx->Style.ScrollbarSize;

                GetWindowDrawList()->AddRectFilled(trackPos, trackSize, GetColor(GuiCol_FrameBg), ctx->Style.ScrollbarRounding);

                float thumbHeight = std::min(trackSize.y, std::max(ctx->Style.ScrollbarThumbMinSize, (viewHeight / ctx->ContentHeight) * trackSize.y));
                float thumbY = trackPos.y + (ctx->ScrollY / maxScroll) * (trackSize.y - thumbHeight);
                Vec2 thumbPos = { trackPos.x, thumbY };
                Vec2 thumbSize = { trackSize.x, thumbHeight };

                bool hoveringThumb = !ctx->IsHoveringResize && !ctx->IsResizing && CanMouseHoverCurrentContext(false) && IsMouseHoveringRaw(thumbPos, thumbSize);
                Color thumbColor = ctx->IsDraggingScrollbar ? GetColor(GuiCol_SliderGrab) : (hoveringThumb ? GetColor(GuiCol_FrameBgHovered) : GetColor(GuiCol_Border));
                GetWindowDrawList()->AddRectFilled(thumbPos, thumbSize, thumbColor, ctx->Style.ScrollbarRounding);
            }
        }

        if (!noResize) {
            float effectiveGripSize = CalcEffectiveResizeGripSize(ctx->Style.ResizeGripSize, ctx->CurrentWindowRounding, ctx->WindowSize);
            float x = ctx->WindowPos.x + ctx->WindowSize.x - effectiveGripSize;
            float y = ctx->WindowPos.y + ctx->WindowSize.y - effectiveGripSize;

            Color triColor = ctx->IsResizing
                ? GetColor(GuiCol_ResizeGripActive)
                : (ctx->IsHoveringResize ? GetColor(GuiCol_ResizeGripHovered) : GetColor(GuiCol_ResizeGrip));

            DrawResizeGripFilled(GetWindowDrawList(), { x, y }, ctx->WindowSize, effectiveGripSize, ctx->CurrentWindowRounding, triColor);
        }

        if (!ctx->MouseDown) ctx->IsResizing = false;

        if (ctx->CurrentWindow) {
            auto& win = *ctx->CurrentWindow;
            win.Pos = ctx->WindowPos;
            win.Size = ctx->WindowSize;
            win.IsDragging = ctx->IsDragging;
            win.DragOffset = ctx->DragOffset;
            win.IsResizing = ctx->IsResizing;
            win.ResizeStartPos = ctx->ResizeStartPos;
            win.ResizeStartSize = ctx->ResizeStartSize;
            win.IsHoveringResize = ctx->IsHoveringResize;
            win.ScrollY = ctx->ScrollY;
            win.ContentHeight = ctx->ContentHeight;
            win.IsDraggingScrollbar = ctx->IsDraggingScrollbar;
            win.ScrollDragOffset = ctx->ScrollDragOffset;
            win.ContentStartY = ctx->ContentStartY;
            win.IsScrollApplied = ctx->IsScrollApplied;
            win.CurrentScrollbarWidth = ctx->CurrentScrollbarWidth;
        }

        ctx->CurrentWindow = nullptr;
    }

    // 弹窗
    inline bool BeginPopup(std::string_view name, ShadowWindowFlags flags = ShadowWindowFlags_None) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return false;

        std::string_view display; size_t id;
        ParseLabel(name, display, id);

        if (!IsPopupOpen(id)) {
            PopupBackupState& dummy = ctx->PopupStack.PushSlot();
            dummy.Id = 0;
            dummy.Closed = false;
            dummy.BgBorderCmdCount = 0;
            dummy.ListBoxDepth = 0;
            dummy.ClipStack.clear();
            dummy.RightAlignCmds.clear();
            return false;
        }

        PopupBackupState& backup = ctx->PopupStack.PushSlot();
        backup.Id = id;
        backup.WindowPos = ctx->WindowPos;
        backup.WindowSize = ctx->WindowSize;
        backup.Cursor = ctx->Cursor;
        backup.ContentStartY = ctx->ContentStartY;
        backup.ScrollY = ctx->ScrollY;
        backup.LastItemMaxX = ctx->LastItemMaxX;
        backup.LastItemMin = ctx->LastItemMin;
        backup.LastItemMax = ctx->LastItemMax;
        backup.LastItemId = ctx->LastItemId;
        backup.LastItemDisabled = ctx->LastItemDisabled;
        std::memcpy(backup.LastItemClicked, ctx->LastItemClicked, sizeof(ctx->LastItemClicked));
        backup.IsScrollApplied = ctx->IsScrollApplied;
        backup.CurrentWindowFlags = ctx->CurrentWindowFlags;
        backup.CurrentScrollbarWidth = ctx->CurrentScrollbarWidth;
        backup.IndentX = ctx->IndentX;
        backup.ClippingEnabled = ctx->ClippingEnabled;
        backup.ClipMin = ctx->ClipMin;
        backup.ClipMax = ctx->ClipMax;
        backup.ClipStack = ctx->ClipStack;
        backup.CurrentWindowId = ctx->CurrentWindow ? ctx->CurrentWindow->Id : 0;
        backup.IsDragging = ctx->IsDragging;
        backup.DragOffset = ctx->DragOffset;
        backup.IsResizing = ctx->IsResizing;
        backup.IsDraggingScrollbar = ctx->IsDraggingScrollbar;
        backup.Closed = false;
        backup.BgBorderCmdIdx = 0;
        backup.BgBorderCmdCount = 0;
        backup.BgFilledCmdIdx = 0;
        backup.PopupOldClipMax = { 0.f, 0.f };
        backup.PopupMaxX = 0.f;
        backup.ListBoxDepth = ctx->ListBoxStateStack.size();
        backup.RightAlignCmds.clear();
        backup.LineStartY = ctx->LineStartY;
        backup.LineMaxY = ctx->LineMaxY;
        backup.SameLineActive = ctx->SameLineActive;
        backup.CurrentWindowRounding = ctx->CurrentWindowRounding;

        ctx->InPopup = true;
        ctx->IsResizing = false;
        ctx->IsDraggingScrollbar = false;

        auto& win = ctx->Windows[id];
        ctx->CurrentWindow = &win;

        if (win.Id == 0) {
            win.Id = id;
            win.Name = std::string(display);
            win.Pos = ctx->WindowPos;
            win.Size = { ctx->Style.PopupInitialSize, ctx->Style.PopupInitialSize };
        }

        win.LastAccessedFrame = ctx->FrameCount;

        if (ctx->HasNextWindowPos) {
            if (ctx->NextWindowPosCond == ShadowCond_Always || !win.PosSetOnce) {
                win.Pos = ctx->NextWindowPos;
                win.PosSetOnce = true;
            }
            ctx->HasNextWindowPos = false;
        }
        ctx->WindowPos = win.Pos;

        if (ctx->HasNextWindowSize) {
            if (ctx->NextWindowSizeCond == ShadowCond_Always || !win.SizeSetOnce) {
                win.Size = ctx->NextWindowSize;
                if (win.Size.x <= 0.f) {
                    win.Size.x = ctx->Style.PopupInitialSize; // 初始安全宽度，防止裁剪区域过小导致后续控件无法显示
                }
                if (win.Size.y <= 0.f) {
                    win.Size.y = ctx->ItemHeight;
                }
                win.SizeSetOnce = true;
            }
            ctx->HasNextWindowSize = false;
        }
        ctx->WindowSize = win.Size;

        const float effectivePopupRounding = CalcEffectiveRounding(ctx->Style.PopupRounding, ctx->WindowSize);
        ctx->CurrentWindowRounding = effectivePopupRounding;
        const float safePad = CalcRoundedCornerSafePadding(effectivePopupRounding);
        const float padX = std::max(ctx->Style.WindowPadding.x, safePad);
        const float padY = std::max(ctx->Style.WindowPadding.y, safePad);
        backup.PopupPadX = padX;
        backup.PopupPadY = padY;
        backup.PopupSafePad = safePad;

        ctx->IsDragging = win.IsDragging;
        ctx->DragOffset = win.DragOffset;
        ctx->CurrentWindowFlags = flags | ShadowWindowFlags_NoTitleBar | ShadowWindowFlags_NoResize | ShadowWindowFlags_NoScrollbar;
        ctx->CurrentScrollbarWidth = 0.f;

        bool noMove = (ctx->CurrentWindowFlags & ShadowWindowFlags_NoMove) != 0;
        bool hoveringWholeWindow = IsMouseHovering(ctx->WindowPos, ctx->WindowSize);

        bool isOtherDragging = IsAnyOtherWindowDragging(id);

        bool isTopmostPopup = !ctx->ActivePopups.empty() && ctx->ActivePopups.back() == id;

        if (hoveringWholeWindow && ctx->MouseClicked) {
            ctx->ActiveInputId = 0;
        }

        if (!noMove && !ctx->IsDragging && hoveringWholeWindow && ctx->MouseClicked && !isOtherDragging && isTopmostPopup) {
            ctx->IsDragging = true;
            ctx->DragOffset.x = ctx->MousePos.x - ctx->WindowPos.x;
            ctx->DragOffset.y = ctx->MousePos.y - ctx->WindowPos.y;
        }
        if (ctx->IsDragging && isOtherDragging) ctx->IsDragging = false;

        if (!noMove && ctx->IsDragging) {
            ctx->WindowPos.x = ctx->MousePos.x - ctx->DragOffset.x;
            ctx->WindowPos.y = ctx->MousePos.y - ctx->DragOffset.y;
            win.Pos = ctx->WindowPos;
            if (!ctx->MouseDown) ctx->IsDragging = false;
        }

        ctx->LastItemMaxX = 0.f;
        ctx->LastItemMin = { 0.f, 0.f };
        ctx->LastItemMax = { 0.f, 0.f };
        ctx->LastItemId = 0;
        ctx->LastItemDisabled = false;
        std::memset(ctx->LastItemClicked, 0, sizeof(ctx->LastItemClicked));

        ctx->ClippingEnabled = false;
        ctx->ClipStack.clear();

        ShadowDrawList* drawList = GetWindowDrawList();
        // 保证占位边框尺寸 >= 2，使 AddRect 稳定输出 1 条圆角指令或 4 条无圆角边指令
        const Vec2 borderPlaceholderSize = { std::max(ctx->WindowSize.x, 2.0f), std::max(ctx->WindowSize.y, 2.0f) };
        ctx->PopupStack.back().BgBorderCmdIdx = drawList->GetCmdBuffer().size();
        drawList->AddRect(ctx->WindowPos, borderPlaceholderSize, GetColor(GuiCol_PopupBorder), 1.0f, ctx->Style.PopupRounding);
        ctx->PopupStack.back().BgBorderCmdCount = drawList->GetCmdBuffer().size() - ctx->PopupStack.back().BgBorderCmdIdx;
        ctx->PopupStack.back().BgFilledCmdIdx = drawList->GetCmdBuffer().size();
        drawList->AddRectFilled({ ctx->WindowPos.x + ctx->Style.PopupBorderInset, ctx->WindowPos.y + ctx->Style.PopupBorderInset }, { std::max(0.0f, ctx->WindowSize.x - ctx->Style.PopupFillInset), std::max(0.0f, ctx->WindowSize.y - ctx->Style.PopupFillInset) }, GetColor(GuiCol_PopupBg), ctx->Style.PopupRounding);

        ctx->IndentX = 0.f;
        ctx->Cursor = { ctx->WindowPos.x + padX, ctx->WindowPos.y + padY };
        ctx->PopupStack.back().PopupMaxX = ctx->Cursor.x;
        ctx->ContentStartY = ctx->Cursor.y;
        ctx->LineStartY = ctx->Cursor.y;
        ctx->LineMaxY = ctx->Cursor.y;
        ctx->SameLineActive = false;
        ctx->ScrollY = 0.f;
        ctx->IsScrollApplied = false;

        ctx->PopupStack.back().PopupOldClipMax = { POPUP_AUTO_SIZE_CLIP_MAX, POPUP_AUTO_SIZE_CLIP_MAX };
        PushClipRect({ ctx->WindowPos.x + safePad, ctx->WindowPos.y + safePad }, ctx->PopupStack.back().PopupOldClipMax);

        return true;
    }

    inline void EndPopup() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        if (ctx->PopupStack.empty()) return;

        PopupBackupState& backup = ctx->PopupStack.back();

        // 跳过无效的 dummy 状态
        if (backup.Id == 0) {
            ctx->PopupStack.PopSlot();
            return;
        }

        PopClipRect();

        // 如果弹窗已被提前关闭，不更新窗口尺寸（其他状态仍需要恢复）
        if (!backup.Closed) {
            auto& win = ctx->Windows[backup.Id];
            win.Size.y = ctx->Cursor.y - ctx->WindowPos.y + backup.PopupPadY;
            // 完全跟随内容宽度，仅保留最小宽度限制
            win.Size.x = std::max(ctx->Style.PopupMinWidth, backup.PopupMaxX - ctx->WindowPos.x + backup.PopupPadX);

            // 追溯修复首帧弹窗闪烁问题 (更新已发射的背景命令与子裁剪区域)
            auto& cmds = win.DrawList.GetCmdBuffer();
            if (backup.BgBorderCmdCount == 1 && backup.BgBorderCmdIdx < cmds.size()) {
                cmds[backup.BgBorderCmdIdx].size = win.Size;
            }
            else if (backup.BgBorderCmdCount == 4 && backup.BgBorderCmdIdx + 3 < cmds.size()) {
                const float thickness = 1.0f;
                const float halfThick = thickness * 0.5f;
                const float topBottomWidth = win.Size.x + thickness;
                const float sideHeight = std::max(0.0f, win.Size.y - thickness);

                cmds[backup.BgBorderCmdIdx + 0].pos = { ctx->WindowPos.x - halfThick, ctx->WindowPos.y - halfThick };
                cmds[backup.BgBorderCmdIdx + 0].size = { topBottomWidth, thickness };

                cmds[backup.BgBorderCmdIdx + 1].pos = { ctx->WindowPos.x - halfThick, ctx->WindowPos.y + win.Size.y - halfThick };
                cmds[backup.BgBorderCmdIdx + 1].size = { topBottomWidth, thickness };

                cmds[backup.BgBorderCmdIdx + 2].pos = { ctx->WindowPos.x - halfThick, ctx->WindowPos.y + halfThick };
                cmds[backup.BgBorderCmdIdx + 2].size = { thickness, sideHeight };

                cmds[backup.BgBorderCmdIdx + 3].pos = { ctx->WindowPos.x + win.Size.x - halfThick, ctx->WindowPos.y + halfThick };
                cmds[backup.BgBorderCmdIdx + 3].size = { thickness, sideHeight };
            }
            if (backup.BgFilledCmdIdx < cmds.size()) {
                cmds[backup.BgFilledCmdIdx].size = { std::max(0.0f, win.Size.x - ctx->Style.PopupFillInset), std::max(0.0f, win.Size.y - ctx->Style.PopupFillInset) };
            }

            // 先执行右对齐修正，保证后续按最终坐标回填裁剪框与 CPU 文本裁剪时索引与位置一致
            for (const auto& raCmd : backup.RightAlignCmds) {
                if (raCmd.CmdIndex < cmds.size()) {
                    float itemDx = (ctx->WindowPos.x + win.Size.x - raCmd.RightInset) - raCmd.CurrentRightX;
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

            Vec2 trueClipMax = {
                std::max(ctx->WindowPos.x + backup.PopupSafePad, ctx->WindowPos.x + win.Size.x - backup.PopupSafePad),
                std::max(ctx->WindowPos.y + backup.PopupSafePad, ctx->WindowPos.y + win.Size.y - backup.PopupSafePad)
            };
            size_t writeIdx = backup.BgBorderCmdIdx;
            for (size_t i = backup.BgBorderCmdIdx; i < cmds.size(); ++i) {
                auto& cmd = cmds[i];
                bool clipPatched = false;
                if (cmd.clippingEnabled) {
                    if (std::abs(cmd.clipMax.x - backup.PopupOldClipMax.x) < 0.1f) {
                        cmd.clipMax.x = trueClipMax.x;
                        clipPatched = true;
                    }
                    if (std::abs(cmd.clipMax.y - backup.PopupOldClipMax.y) < 0.1f) {
                        cmd.clipMax.y = trueClipMax.y;
                        clipPatched = true;
                    }
                }
                if (clipPatched && !ctx->BackendSupportsTextPixelClipping && cmd.type == ShadowDrawCmdType::Text) {
                    ctx->ClippingEnabled = cmd.clippingEnabled;
                    ctx->ClipMin = cmd.clipMin;
                    ctx->ClipMax = cmd.clipMax;
                    Vec2 clippedPos = cmd.pos;
                    Vec2 clippedSize = cmd.size;
                    bool shouldDraw = true;
                    std::string clippedText = ClipTextStringEx(cmd.text, cmd.pos, clippedPos, shouldDraw, cmd.font, cmd.fontScale, cmd.noSDF, &clippedSize);
                    if (!shouldDraw || clippedText.empty()) {
                        continue;
                    }
                    cmd.pos = clippedPos;
                    cmd.size = clippedSize;
                    cmd.text = std::move(clippedText);
                }
                if (writeIdx != i) {
                    cmds[writeIdx] = std::move(cmd);
                }
                ++writeIdx;
            }
            if (writeIdx < cmds.size()) {
                cmds.resize(writeIdx);
            }

            win.IsDragging = ctx->IsDragging;
            win.DragOffset = ctx->DragOffset;
        }

        // 恢复父级状态（无论如何都需要恢复）
        ctx->WindowPos = backup.WindowPos;
        ctx->WindowSize = backup.WindowSize;
        ctx->Cursor = backup.Cursor;
        ctx->ContentStartY = backup.ContentStartY;
        ctx->ScrollY = backup.ScrollY;
        ctx->LastItemMaxX = backup.LastItemMaxX;
        ctx->LastItemMin = backup.LastItemMin;
        ctx->LastItemMax = backup.LastItemMax;
        ctx->LastItemId = backup.LastItemId;
        ctx->LastItemDisabled = backup.LastItemDisabled;
        std::memcpy(ctx->LastItemClicked, backup.LastItemClicked, sizeof(ctx->LastItemClicked));
        ctx->IsScrollApplied = backup.IsScrollApplied;
        ctx->CurrentWindowFlags = backup.CurrentWindowFlags;
        ctx->CurrentScrollbarWidth = backup.CurrentScrollbarWidth;
        ctx->IndentX = backup.IndentX;

        ctx->ClippingEnabled = backup.ClippingEnabled;
        ctx->ClipMin = backup.ClipMin;
        ctx->ClipMax = backup.ClipMax;
        ctx->ClipStack = backup.ClipStack;
        if (backup.CurrentWindowId != 0) {
            auto itWin = ctx->Windows.find(backup.CurrentWindowId);
            ctx->CurrentWindow = (itWin != ctx->Windows.end()) ? &itWin->second : nullptr;
        }
        else {
            ctx->CurrentWindow = nullptr;
        }
        ctx->IsDragging = backup.IsDragging;
        ctx->DragOffset = backup.DragOffset;
        ctx->IsResizing = backup.IsResizing;
        ctx->IsDraggingScrollbar = backup.IsDraggingScrollbar;

        ctx->LineStartY = backup.LineStartY;
        ctx->LineMaxY = backup.LineMaxY;
        ctx->SameLineActive = backup.SameLineActive;
        ctx->CurrentWindowRounding = backup.CurrentWindowRounding;

        ctx->PopupStack.PopSlot();
        if (ctx->PopupStack.empty()) {
            ctx->InPopup = false;
        }
    }

    // Tooltip
    inline void BeginTooltip() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        ctx->InTooltip = true;

        ctx->BackupWindowPos = ctx->WindowPos;
        ctx->BackupWindowSize = ctx->WindowSize;
        ctx->BackupCursor = ctx->Cursor;
        ctx->BackupContentStartY = ctx->ContentStartY;
        ctx->BackupScrollY = ctx->ScrollY;
        ctx->BackupLastItemMaxX = ctx->LastItemMaxX;
        ctx->BackupIsScrollApplied = ctx->IsScrollApplied;
        ctx->BackupCurrentWindowFlags = ctx->CurrentWindowFlags;
        ctx->BackupIndentX = ctx->IndentX;

        ctx->BackupLineStartY = ctx->LineStartY;
        ctx->BackupLineMaxY = ctx->LineMaxY;
        ctx->BackupSameLineActive = ctx->SameLineActive;
        ctx->BackupWindowRounding = ctx->CurrentWindowRounding;

        ctx->BackupClippingEnabled = ctx->ClippingEnabled;
        ctx->BackupClipMin = ctx->ClipMin;
        ctx->BackupClipMax = ctx->ClipMax;
        ctx->BackupClipStack = ctx->ClipStack;

        ctx->ClippingEnabled = false;
        ctx->ClipStack.clear();

        ctx->WindowPos = { ctx->MousePos.x + ctx->Style.TooltipOffset, ctx->MousePos.y + ctx->Style.TooltipOffset };

        size_t tooltipKey = ctx->HoveredIdCurrentFrame;
        Vec2 bgSize = ctx->TooltipSizeCache[tooltipKey];
        if (bgSize.x < ctx->Style.WindowScrollMinViewHeight) bgSize.x = ctx->Style.TooltipMinSize;
        if (bgSize.y < ctx->Style.WindowScrollMinViewHeight) bgSize.y = ctx->Style.TooltipMinSize;

        GetWindowDrawList()->AddRect({ ctx->WindowPos.x - ctx->Style.PopupBorderInset, ctx->WindowPos.y - ctx->Style.PopupBorderInset }, { bgSize.x + ctx->Style.PopupFillInset, bgSize.y + ctx->Style.PopupFillInset }, GetColor(GuiCol_PopupBorder), 1.0f, ctx->Style.PopupRounding);
        GetWindowDrawList()->AddRectFilled(ctx->WindowPos, bgSize, GetColor(GuiCol_PopupBg), ctx->Style.PopupRounding);

        const float effectivePopupRounding = CalcEffectiveRounding(ctx->Style.PopupRounding, bgSize);
        const float safePad = CalcRoundedCornerSafePadding(effectivePopupRounding);
        ctx->CurrentWindowRounding = effectivePopupRounding;
        ctx->WindowSize = bgSize;
        ctx->IndentX = 0.f;
        SetCursorScreenPos({ ctx->WindowPos.x + GetEffectiveWindowPaddingX() + ctx->IndentX, ctx->WindowPos.y + GetEffectiveWindowPaddingY() });
        ctx->ContentStartY = ctx->Cursor.y;
        ctx->LineStartY = ctx->Cursor.y;
        ctx->LineMaxY = ctx->Cursor.y;
        ctx->SameLineActive = false;
        ctx->ScrollY = 0.f;
        ctx->IsScrollApplied = false;
        ctx->CurrentWindowFlags = ShadowWindowFlags_NoResize | ShadowWindowFlags_NoMove | ShadowWindowFlags_NoScrollbar;

        PushClipRect({ ctx->WindowPos.x + safePad, ctx->WindowPos.y + safePad }, { std::max(ctx->WindowPos.x + safePad, ctx->WindowPos.x + bgSize.x - safePad), std::max(ctx->WindowPos.y + safePad, ctx->WindowPos.y + bgSize.y - safePad) });
        ctx->CurrentTooltipSize = { 0.f, 0.f };
    }

    inline void EndTooltip() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        PopClipRect();

        size_t tooltipKey = ctx->HoveredIdCurrentFrame;
        ctx->TooltipSizeCache[tooltipKey] = ctx->CurrentTooltipSize;

        ctx->WindowPos = ctx->BackupWindowPos;
        ctx->WindowSize = ctx->BackupWindowSize;
        SetCursorScreenPos(ctx->BackupCursor);
        ctx->ContentStartY = ctx->BackupContentStartY;
        ctx->ScrollY = ctx->BackupScrollY;
        ctx->LastItemMaxX = ctx->BackupLastItemMaxX;
        ctx->IsScrollApplied = ctx->BackupIsScrollApplied;
        ctx->CurrentWindowFlags = ctx->BackupCurrentWindowFlags;
        ctx->IndentX = ctx->BackupIndentX;

        ctx->LineStartY = ctx->BackupLineStartY;
        ctx->LineMaxY = ctx->BackupLineMaxY;
        ctx->SameLineActive = ctx->BackupSameLineActive;
        ctx->CurrentWindowRounding = ctx->BackupWindowRounding;

        ctx->ClippingEnabled = ctx->BackupClippingEnabled;
        ctx->ClipMin = ctx->BackupClipMin;
        ctx->ClipMax = ctx->BackupClipMax;
        ctx->ClipStack = ctx->BackupClipStack;

        ctx->InTooltip = false;
    }

    // 布局辅助
    inline void Indent(float indent_w = 0.0f) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx || !ctx->InActiveTab) return;

        float actual_indent = (indent_w > 0.0f) ? indent_w : ctx->Style.IndentSpacing;
        ctx->IndentX += actual_indent;
        SetCursorPosX(ctx->IndentX);
    }

    inline void Unindent(float indent_w = 0.0f) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx || !ctx->InActiveTab) return;

        float actual_indent = (indent_w > 0.0f) ? indent_w : ctx->Style.IndentSpacing;
        ctx->IndentX = std::max(0.f, ctx->IndentX - actual_indent);
        SetCursorPosX(ctx->IndentX);
    }

    inline void Spacing(Vec2 size_arg = { 0.f, 0.f }) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx || !ctx->InActiveTab) return;

        SetCursorPosY(GetCursorPosY() + (size_arg.y > 0.f ? size_arg.y : ctx->Style.ItemSpacing.y));
        if (size_arg.x > 0.f) SetCursorPosX(GetCursorPosX() + size_arg.x);
    }

    inline void SameLine(float offset_from_start_x = 0.0f, float spacing = -1.0f) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx || !ctx->InActiveTab) return;

        // 撤销上一个控件产生的Y轴换行递增
        SetCursorPosY(GetCursorPosY() - (ctx->LineMaxY - ctx->LineStartY + ctx->Style.ItemSpacing.y));

        if (offset_from_start_x > 0.0f) {
            SetCursorPosX(offset_from_start_x + ctx->IndentX);
        }
        else {
            float sp = (spacing < 0.0f) ? ctx->Style.ItemSpacing.x : spacing;
            SetCursorScreenPos({ ctx->LastItemMaxX + sp, ctx->Cursor.y });
        }
        ctx->SameLineActive = true;
    }

    inline void NewLine() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx || !ctx->InActiveTab) return;

        if (ctx->SameLineActive) {
            SetCursorPosY(GetCursorPosY() + (ctx->LineMaxY - ctx->LineStartY + ctx->Style.ItemSpacing.y));
            ctx->SameLineActive = false;
        }
        else {
            SetCursorPosY(GetCursorPosY() + ctx->ItemHeight + ctx->Style.ItemSpacing.y);
        }
        SetCursorPosX(ctx->IndentX);
        ctx->LastItemMaxX = ctx->Cursor.x;
    }

    inline void Dummy(Vec2 size) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx || !ctx->InActiveTab) return;

        Vec2 min = ctx->Cursor;
        Vec2 max = { ctx->Cursor.x + size.x, ctx->Cursor.y + size.y };

        ItemSize(min, max);
        ItemAdd(min, max, ++ctx->WidgetCount, false);
    }

    inline void Separator(Vec2 size_arg = { 0.f, 0.f }) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx || !ctx->InActiveTab) return;

        float itemHeight = size_arg.y > 0.f ? size_arg.y : ctx->Style.SeparatorHeight;
        float x1 = ctx->Cursor.x;
        float y = ctx->Cursor.y + itemHeight * 0.5f;
        float x2 = size_arg.x > 0.f ? (ctx->Cursor.x + size_arg.x) : (ctx->WindowPos.x + ctx->WindowSize.x - GetRightMargin());

        Vec2 min = { x1, ctx->Cursor.y };
        Vec2 max = { x2, ctx->Cursor.y + itemHeight };

        ItemSize(min, max, size_arg.x > 0.f);
        if (size_arg.x > 0.f) {
            ctx->LastItemMaxX = std::max(ctx->LastItemMaxX, x2);
        }

        if (ItemAdd(min, max, ++ctx->WidgetCount, false)) {
            GetWindowDrawList()->AddLine({ x1, y }, { x2, y }, GetColor(GuiCol_Separator), ctx->Style.SeparatorThickness);
        }
    }

    // 菜单栏与菜单（依赖 BeginPopup / EndPopup）
    inline bool BeginMenuBar() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return false;

        ctx->MenuBarStack++;
        if (!ctx->CurrentWindow || !(ctx->CurrentWindowFlags & ShadowWindowFlags_MenuBar)) {
            ctx->MenuStateStack.push_back({ false });
            return false;
        }

        // 暂时弹出 Begin 压入的内容区专属剪裁区域，回到受主窗口保护的层级，防止菜单栏被误切
        PopClipRect();

        ctx->BackupMenuBarCursor = ctx->Cursor;
        ctx->BackupMenuBarLastItemMaxX = ctx->LastItemMaxX;
        ctx->BackupMenuBarClipMin = ctx->ClipMin;
        ctx->BackupMenuBarClipMax = ctx->ClipMax;
        ctx->BackupMenuBarClippingEnabled = ctx->ClippingEnabled;

        float titleBarHeight = (ctx->CurrentWindowFlags & ShadowWindowFlags_NoTitleBar) ? 0.f : std::max(ctx->Style.TitleBarMinHeight, ctx->ItemHeight + ctx->Style.TitleBarPaddingY);

        // 与 Dear ImGui 一致：菜单栏高度等于 ItemHeight，菜单项本身占满菜单栏高度
        float menuBarHeight = ctx->ItemHeight;
        float menuBarInsetX = std::max(GetEffectiveWindowPaddingX(), CalcRoundedCornerInsetAtOffset(ctx->CurrentWindowRounding, titleBarHeight));

        SetCursorScreenPos({ ctx->WindowPos.x + menuBarInsetX, ctx->WindowPos.y + titleBarHeight });
        ctx->LastItemMaxX = ctx->Cursor.x;

        PushClipRect({ ctx->WindowPos.x + menuBarInsetX, ctx->WindowPos.y + titleBarHeight }, { std::max(ctx->WindowPos.x + menuBarInsetX, ctx->WindowPos.x + ctx->WindowSize.x - menuBarInsetX), ctx->WindowPos.y + titleBarHeight + menuBarHeight });

        ctx->MenuStateStack.push_back({ true });
        return true;
    }

    inline void EndMenuBar() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;
        if (ctx->MenuStateStack.empty()) return;

        MenuState state = ctx->MenuStateStack.back();
        ctx->MenuStateStack.pop_back();

        if (state.IsOpen) {
            if (ctx->CurrentWindow && ctx->CurrentWindow->Id == ctx->ActiveMenuBarWindowId) {
                if (ctx->MenuBarClickPending) {
                    ctx->MenuBarClickPending = false;
                    if (ctx->MouseClicked) {
                        ctx->ActivePopups.clear();
                        ResetMenuBarState();
                        ctx->MouseClicked = false;
                    }
                }
                if (ctx->CurrentWindow->Id == ctx->ActiveMenuBarWindowId) {
                    float titleBarHeight = (ctx->CurrentWindowFlags & ShadowWindowFlags_NoTitleBar) ? 0.f : std::max(ctx->Style.TitleBarMinHeight, ctx->ItemHeight + ctx->Style.TitleBarPaddingY);
                    float menuBarHeight = ctx->ItemHeight;
                    float menuBarInsetX = std::max(GetEffectiveWindowPaddingX(), CalcRoundedCornerInsetAtOffset(ctx->CurrentWindowRounding, titleBarHeight));
                    ctx->ActiveMenuBarMin = { ctx->WindowPos.x + menuBarInsetX, ctx->WindowPos.y + titleBarHeight };
                    ctx->ActiveMenuBarMax = { ctx->LastItemMaxX, ctx->WindowPos.y + titleBarHeight + menuBarHeight };
                }
            }

            PopClipRect();
            SetCursorScreenPos(ctx->BackupMenuBarCursor);
            ctx->LastItemMaxX = ctx->BackupMenuBarLastItemMaxX;

            // 菜单栏绘制完毕，重新压入内容区专属剪裁区域，继续保护下方滚动内容
            Vec2 contentClipMin, contentClipMax;
            GetWindowContentClipRect(contentClipMin, contentClipMax);
            PushClipRect(contentClipMin, contentClipMax);
        }
        ctx->MenuBarStack--;
    }

    inline bool BeginMenu(std::string_view name, bool enabled = true) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return false;

        ctx->MenuStack++;
        std::string_view display; size_t id; ParseLabel(name, display, id);

        bool in_menubar = (ctx->MenuBarStack > 0 && ctx->MenuStack == 1);
        float textWidth = MeasureTextSize(display).x;
        float paddingX = ctx->Style.FramePadding.x * 2.f;
        float arrowSize = ctx->ItemHeight * ctx->Style.MenuArrowSizeRatio;

        float minWidth;
        Vec2 itemSize;
        if (in_menubar) {
            minWidth = textWidth + paddingX;
            itemSize = { minWidth, ctx->ItemHeight };
        }
        else {
            minWidth = textWidth + paddingX + arrowSize + ctx->Style.MenuArrowSpacing;
            float availableWidth = ctx->WindowSize.x - GetEffectiveWindowPaddingX() * 2.f;
            itemSize = { std::max(minWidth, availableWidth), ctx->ItemHeight };
        }

        bool disabled = IsDisabled() || !enabled;

        Vec2 pos;
        if (in_menubar) {
            pos = { ctx->LastItemMaxX, ctx->Cursor.y };
            SetCursorScreenPos(pos);
        }
        else {
            pos = ctx->Cursor;
        }

        bool hovered = !disabled && IsMouseHovering(pos, itemSize);
        if (hovered && !in_menubar) {
            while (ctx->ActivePopups.size() > ctx->PopupStack.size()) {
                ctx->ActivePopups.pop_back();
            }
        }
        if (hovered && ctx->MouseDown) ctx->ActiveId = id;

        bool clicked = hovered && ctx->MouseClicked;
        bool is_open = IsPopupOpen(id);

        if (hovered && is_open && clicked && in_menubar) {
            ctx->ActivePopups.clear();
            ResetMenuBarState();
            ctx->MouseClicked = false;
            ctx->IsDragging = false;
            is_open = false;
        }
        else if (hovered && !is_open) {
            if (clicked || (in_menubar && ctx->MenuBarClickedThisFrame &&
                ctx->CurrentWindow && ctx->CurrentWindow->Id == ctx->ActiveMenuBarWindowId)) {
                if (in_menubar) {
                    ctx->ActivePopups.clear();
                    ctx->MenuBarClickedThisFrame = true;
                    ctx->MenuBarClickPending = false;
                    ctx->ActiveMenuBarWindowId = ctx->CurrentWindow ? ctx->CurrentWindow->Id : 0;
                    if (clicked) {
                        ctx->MouseClicked = false;
                        ctx->IsDragging = false;
                    }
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
            if (!in_menubar && IsInDirectAutoSizingPopup()) {
                ctx->PopupStack.back().RightAlignCmds.push_back({ GetWindowDrawList()->GetCmdBuffer().size(), RightAlignCmdType::RectBackground, pos.x + itemSize.x, GetEffectiveWindowPaddingX() });
            }
            GetWindowDrawList()->AddRectFilled(pos, itemSize, bgColor, ctx->Style.FrameRounding);
        }

        GetWindowDrawList()->AddText({ pos.x + ctx->Style.FramePadding.x, pos.y + ctx->Style.FramePadding.y }, textColor, display);

        if (!in_menubar) {
            float centerY = pos.y + itemSize.y * 0.5f;
            float arrowX = pos.x + itemSize.x - arrowSize - ctx->Style.FramePadding.x;
            Vec2 p1 = { arrowX + arrowSize * 0.25f, centerY - arrowSize * 0.5f };
            Vec2 p2 = { arrowX + arrowSize * 0.75f, centerY };
            Vec2 p3 = { arrowX + arrowSize * 0.25f, centerY + arrowSize * 0.5f };
            Color triCol = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);
            if (IsInDirectAutoSizingPopup()) {
                ctx->PopupStack.back().RightAlignCmds.push_back({ GetWindowDrawList()->GetCmdBuffer().size(), RightAlignCmdType::TriangleArrow, pos.x + itemSize.x, GetEffectiveWindowPaddingX() });
            }
            GetWindowDrawList()->AddTriangleFilled(p1, p2, p3, triCol);
        }

        if (in_menubar) {
            ctx->LastItemMaxX = pos.x + itemSize.x;
            SetLastItemInfo(pos, { pos.x + itemSize.x, pos.y + itemSize.y }, id, disabled);
        }
        else {
            SetLastItemInfo(pos, { pos.x + itemSize.x, pos.y + itemSize.y }, id, disabled);
            ctx->LastItemMaxX = pos.x + itemSize.x;
            if (IsInDirectAutoSizingPopup()) {
                ctx->PopupStack.back().PopupMaxX = std::max(ctx->PopupStack.back().PopupMaxX, pos.x + minWidth);
            }
            SetCursorPosY(GetCursorPosY() + itemSize.y);
            SetCursorPosX(ctx->IndentX);
        }

        bool popup_ret = false;
        if (is_open) {
            if (in_menubar) {
                SetNextWindowPos({ pos.x, pos.y + itemSize.y });
            }
            else {
                SetNextWindowPos({ pos.x + itemSize.x, pos.y });
            }
            PushStyleVar(GuiStyleVar_WindowPadding, { ctx->Style.FramePadding.x, ctx->Style.FramePadding.y });
            popup_ret = BeginPopup(name, ShadowWindowFlags_NoMove | ShadowWindowFlags_NoTitleBar | ShadowWindowFlags_NoScrollbar | ShadowWindowFlags_NoResize);

            if (!popup_ret) {
                PopStyleVar();
                is_open = false;
            }
        }

        ctx->MenuStateStack.push_back({ popup_ret });
        return popup_ret;
    }

    inline void EndMenu() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;
        if (ctx->MenuStateStack.empty()) return;

        MenuState state = ctx->MenuStateStack.back();
        ctx->MenuStateStack.pop_back();

        if (state.IsOpen) {
            EndPopup();
            PopStyleVar();
        }

        ctx->MenuStack--;
    }

    inline bool MenuItem(std::string_view name, std::string_view shortcut = "", bool* p_selected = nullptr, bool enabled = true) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return false;

        std::string_view display; size_t id; ParseLabel(name, display, id);

        bool in_menubar = (ctx->MenuBarStack > 0 && ctx->MenuStack == 0);

        float textWidth = MeasureTextSize(display).x;
        float shortcutWidth = shortcut.empty() ? 0.f : MeasureTextSize(shortcut).x;
        float paddingX = ctx->Style.FramePadding.x * 2.f;

        float minWidth;
        Vec2 itemSize;
        if (in_menubar) {
            minWidth = textWidth + paddingX;
            itemSize = { minWidth, ctx->ItemHeight };
        }
        else {
            minWidth = textWidth + (shortcutWidth > 0.f ? shortcutWidth + ctx->Style.MenuShortcutSpacing : 0.f) + paddingX;
            float availableWidth = ctx->WindowSize.x - GetEffectiveWindowPaddingX() * 2.f;
            itemSize = { std::max(minWidth, availableWidth), ctx->ItemHeight };
        }

        bool disabled = IsDisabled() || !enabled;

        Vec2 pos;
        if (in_menubar) {
            pos = { ctx->LastItemMaxX, ctx->Cursor.y };
            SetCursorScreenPos(pos);
        }
        else {
            pos = ctx->Cursor;
        }

        bool hovered = !disabled && IsMouseHovering(pos, itemSize);
        if (hovered && !in_menubar) {
            while (ctx->ActivePopups.size() > ctx->PopupStack.size()) {
                ctx->ActivePopups.pop_back();
            }
        }
        if (hovered && ctx->MouseDown) ctx->ActiveId = id;

        bool clicked = hovered && ctx->MouseClicked;
        bool selected = p_selected ? *p_selected : false;

        if (clicked) {
            if (p_selected) *p_selected = !*p_selected;
            ctx->ActivePopups.clear();
            ResetMenuBarState();
            ctx->MouseClicked = false;
        }

        Color textColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);
        Color bgColor = (hovered || selected) ? GetColor(GuiCol_FrameBgHovered) : GetColor(GuiCol_Transparent);

        if (bgColor.a > 0.0f) {
            if (!in_menubar && IsInDirectAutoSizingPopup()) {
                ctx->PopupStack.back().RightAlignCmds.push_back({ GetWindowDrawList()->GetCmdBuffer().size(), RightAlignCmdType::RectBackground, pos.x + itemSize.x, GetEffectiveWindowPaddingX() });
            }
            GetWindowDrawList()->AddRectFilled(pos, itemSize, bgColor, ctx->Style.FrameRounding);
        }

        GetWindowDrawList()->AddText({ pos.x + ctx->Style.FramePadding.x, pos.y + ctx->Style.FramePadding.y }, textColor, display);

        if (!shortcut.empty() && !in_menubar) {
            Color shortcutColor = GetColor(GuiCol_TextDisabled);
            if (IsInDirectAutoSizingPopup()) {
                ctx->PopupStack.back().RightAlignCmds.push_back({ GetWindowDrawList()->GetCmdBuffer().size(), RightAlignCmdType::TextShortcut, pos.x + itemSize.x, GetEffectiveWindowPaddingX() });
            }
            GetWindowDrawList()->AddText({ pos.x + itemSize.x - shortcutWidth - ctx->Style.FramePadding.x, pos.y + ctx->Style.FramePadding.y }, shortcutColor, shortcut);
        }

        if (in_menubar) {
            ctx->LastItemMaxX = pos.x + itemSize.x;
            SetLastItemInfo(pos, { pos.x + itemSize.x, pos.y + itemSize.y }, id, disabled);
        }
        else {
            SetLastItemInfo(pos, { pos.x + itemSize.x, pos.y + itemSize.y }, id, disabled);
            ctx->LastItemMaxX = pos.x + itemSize.x;
            if (IsInDirectAutoSizingPopup()) {
                ctx->PopupStack.back().PopupMaxX = std::max(ctx->PopupStack.back().PopupMaxX, pos.x + minWidth);
            }
            SetCursorPosY(GetCursorPosY() + itemSize.y);
            SetCursorPosX(ctx->IndentX);
        }

        return clicked;
    }

    // 标签页
    inline bool BeginTabBar(std::string_view name, ShadowTabBarFlags flags = ShadowTabBarFlags_None) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return false;

        std::string_view display; size_t id; ParseLabel(name, display, id);
        ctx->TabBarStack++;

        TabBarState state{};
        state.ParentTabBarId = ctx->CurrentTabBarId;
        state.ParentTabBarFlags = ctx->CurrentTabBarFlags;
        state.ParentTabBarOrigin = ctx->TabBarOrigin;
        state.ParentTabBarViewWidth = ctx->TabBarViewWidth;
        state.ParentTabBarContentWidthAccum = ctx->TabBarContentWidthAccum;
        state.ParentTabBarNeedsScrollbar = ctx->TabBarNeedsScrollbar;
        state.ParentInActiveTab = ctx->InActiveTab;
        state.ParentIsScrollApplied = ctx->IsScrollApplied;

        if (!ctx->InActiveTab) {
            state.Skipped = true;
            ctx->TabBarStateStack.push_back(state);
            return false;
        }

        const bool isTopLevelTabBar = ctx->TabBarStateStack.empty() &&
            ctx->ListBoxStateStack.empty() &&
            !ctx->InTooltip &&
            (ctx->Cursor.y + (ctx->IsScrollApplied ? ctx->ScrollY : 0.f) <= ctx->ContentStartY + 0.5f);
        state.IsTopLevelTabBar = isTopLevelTabBar;

        ctx->CurrentTabBarFlags = flags;
        ctx->CurrentTabBarId = id;

        if (!ctx->MouseDown && ctx->DraggingTabBarId == id) {
            ctx->DraggingTabId = 0;
            ctx->DraggingTabBarId = 0;
            ctx->DraggingTabDisplayInfo.id = 0;
        }

        if (isTopLevelTabBar && ctx->IsScrollApplied) {
            // 暂时撤销滚动：TabBar 作为固定在顶部的头组件，不应当跟随页面内容滚动
            SetCursorPosY(GetCursorPosY() + ctx->ScrollY);
        }

        ctx->TabCursor = ctx->Cursor;
        ctx->TabBarOrigin = ctx->Cursor;

        bool fittingScroll = (flags & ShadowTabBarFlags_FittingPolicyScroll) != 0;
        bool noScrollbar = (flags & ShadowTabBarFlags_NoScrollbar) != 0;

        auto itContentWidth = ctx->TabBarContentWidth.find(id);
        float prevContentWidth = (itContentWidth != ctx->TabBarContentWidth.end()) ? itContentWidth->second : 0.f;
        float rightEdgeX = ctx->WindowPos.x + ctx->WindowSize.x - GetEffectiveWindowPaddingX();
        if (!isTopLevelTabBar && ctx->CurrentScrollbarWidth > 0.f) {
            rightEdgeX -= (ctx->CurrentScrollbarWidth + ctx->Style.ScrollbarMargin);
        }
        float viewWidth = std::max(0.f, rightEdgeX - ctx->Cursor.x);
        ctx->TabBarViewWidth = viewWidth;
        bool needsScrollbar = fittingScroll && !noScrollbar && (prevContentWidth > viewWidth);
        ctx->TabBarNeedsScrollbar = needsScrollbar;

        {
            auto& order = ctx->TabOrderMap[id];
            auto& layout = ctx->TabBarLayoutX[id];
            layout.clear();
            if (layout.capacity() < order.size()) {
                layout.reserve(order.size());
            }
            float accum = 0.f;
            for (size_t oid : order) {
                layout.emplace_back(oid, accum);
                float w = 0.f;
                auto itw = ctx->TabWidthCache.find(oid);
                if (itw != ctx->TabWidthCache.end()) w = itw->second;
                accum += w + ctx->Style.TabBarTabSpacing;
            }
        }

        ctx->TabBarContentWidthAccum = 0.f;

        if (ctx->DraggingTabBarId == id) {
            ctx->DraggingTabDisplayInfo.id = 0;
        }
        ctx->TabAppearedThisFrame[id].clear();

        SetCursorPosY(GetCursorPosY() + ctx->ItemHeight + ctx->Style.ItemSpacing.y);

        float scrollbarReserve = needsScrollbar ? (ctx->Style.ScrollbarSize + ctx->Style.TabBarScrollbarReserve) : 0.f;
        SetCursorPosY(GetCursorPosY() + scrollbarReserve);

        if (isTopLevelTabBar) {
            DrawRectFilledClippedToRoundedRect(GetWindowDrawList(), { ctx->WindowPos.x, ctx->Cursor.y }, { ctx->WindowSize.x, ctx->Style.TabBarSeparatorHeight }, ctx->WindowPos, ctx->WindowSize, ctx->CurrentWindowRounding, GetColor(GuiCol_Separator));
        }
        else {
            GetWindowDrawList()->AddRectFilled({ ctx->TabBarOrigin.x, ctx->Cursor.y }, { viewWidth, ctx->Style.TabBarSeparatorHeight }, GetColor(GuiCol_Separator));
        }
        SetCursorPosY(GetCursorPosY() + ctx->Style.TabBarSeparatorHeight + ctx->Style.WindowPadding.y);

        if (isTopLevelTabBar) {
            ctx->ContentStartY = ctx->Cursor.y;
            GetWindowContentClipRect(state.BodyClipMin, state.BodyClipMax);
        }
        else {
            Vec2 winClipMin, winClipMax;
            GetWindowContentClipRect(winClipMin, winClipMax, ctx->CurrentScrollbarWidth);
            state.BodyClipMin = { winClipMin.x, std::max(winClipMin.y, ctx->Cursor.y) };
            state.BodyClipMax = { winClipMax.x, std::max(state.BodyClipMin.y, winClipMax.y) };
        }

        ctx->TabBarStateStack.push_back(state);

        // 压入 TabBar 专属的内容剪裁框，阻断内部控件越界
        PushClipRect(state.BodyClipMin, state.BodyClipMax);

        if (isTopLevelTabBar && state.ParentIsScrollApplied) {
            // 重新应用滚动，使 TabBar 内部的子控件开始滚动
            SetCursorPosY(GetCursorPosY() - ctx->ScrollY);
            ctx->IsScrollApplied = true;
        }

        ctx->LineStartY = ctx->Cursor.y;
        ctx->LineMaxY = ctx->Cursor.y;
        ctx->SameLineActive = false;

        return true;
    }

    inline void EndTabBar() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        ctx->TabBarStack--;
        if (ctx->TabBarStateStack.empty()) return;

        TabBarState state = ctx->TabBarStateStack.back();
        if (state.Skipped) {
            ctx->TabBarStateStack.pop_back();
            ctx->CurrentTabBarId = state.ParentTabBarId;
            ctx->CurrentTabBarFlags = state.ParentTabBarFlags;
            ctx->TabBarOrigin = state.ParentTabBarOrigin;
            ctx->TabBarViewWidth = state.ParentTabBarViewWidth;
            ctx->TabBarContentWidthAccum = state.ParentTabBarContentWidthAccum;
            ctx->TabBarNeedsScrollbar = state.ParentTabBarNeedsScrollbar;
            ctx->InActiveTab = state.ParentInActiveTab;
            ctx->IsScrollApplied = state.ParentIsScrollApplied;
            return;
        }

        size_t tabBarId = ctx->CurrentTabBarId;
        bool fittingScroll = (ctx->CurrentTabBarFlags & ShadowTabBarFlags_FittingPolicyScroll) != 0;
        bool reorderable = (ctx->CurrentTabBarFlags & ShadowTabBarFlags_Reorderable) != 0;
        bool noScrollbar = (ctx->CurrentTabBarFlags & ShadowTabBarFlags_NoScrollbar) != 0;

        // 在绘制 TabBar 自身的水平滚动条和拖拽头部前，先弹出它专属的内容剪裁框
        PopClipRect();

        float contentWidth = ctx->TabBarContentWidthAccum;
        ctx->TabBarContentWidth[tabBarId] = contentWidth;

        float viewWidth = ctx->TabBarViewWidth;
        float maxScrollX = GetScrollMaxX();
        float& scrollX = ctx->TabBarScrollX[tabBarId];
        scrollX = std::clamp(scrollX, 0.f, maxScrollX);

        Vec2 tabRowPos = ctx->TabBarOrigin;
        Vec2 tabRowSize = { viewWidth, ctx->ItemHeight };
        bool hoveringTabRow = IsMouseHovering(tabRowPos, tabRowSize);
        bool overListBox = (ctx->HoveredListBoxIdPreviousFrame != 0);

        if (reorderable && ctx->DraggingTabId != 0 && ctx->DraggingTabBarId == tabBarId) {
            if (ctx->MouseDown) {
                ctx->DraggingTabCurrentX = ctx->MousePos.x - ctx->DraggingTabGrabOffsetX;

                auto& order = ctx->TabOrderMap[tabBarId];
                auto& layout = ctx->TabBarLayoutX[tabBarId];
                auto findLayoutX = [&layout](size_t targetId, float& outX) -> bool {
                    for (const auto& [oid, x] : layout) {
                        if (oid == targetId) {
                            outX = x;
                            return true;
                        }
                    }
                    return false;
                    };

                auto itSelf = std::find(order.begin(), order.end(), ctx->DraggingTabId);
                if (itSelf != order.end()) {
                    size_t selfIdx = static_cast<size_t>(itSelf - order.begin());

                    float selfWidth = 0.f;
                    auto itw = ctx->TabWidthCache.find(ctx->DraggingTabId);
                    if (itw != ctx->TabWidthCache.end()) selfWidth = itw->second;

                    float draggedLogicalX = (ctx->DraggingTabCurrentX - ctx->TabBarOrigin.x) + scrollX;
                    float draggedCenterX = draggedLogicalX + selfWidth * 0.5f;

                    if (selfIdx > 0) {
                        size_t leftId = order[selfIdx - 1];
                        float leftX = 0.f;
                        if (findLayoutX(leftId, leftX)) {
                            float leftWidth = 0.f;
                            auto itlw = ctx->TabWidthCache.find(leftId);
                            if (itlw != ctx->TabWidthCache.end()) leftWidth = itlw->second;
                            float leftCenter = leftX + leftWidth * 0.5f;
                            if (draggedCenterX < leftCenter) {
                                std::swap(order[selfIdx - 1], order[selfIdx]);
                            }
                        }
                    }

                    itSelf = std::find(order.begin(), order.end(), ctx->DraggingTabId);
                    selfIdx = static_cast<size_t>(itSelf - order.begin());
                    if (selfIdx + 1 < order.size()) {
                        size_t rightId = order[selfIdx + 1];
                        float rightX = 0.f;
                        if (findLayoutX(rightId, rightX)) {
                            float rightWidth = 0.f;
                            auto itrw = ctx->TabWidthCache.find(rightId);
                            if (itrw != ctx->TabWidthCache.end()) rightWidth = itrw->second;
                            float rightCenter = rightX + rightWidth * 0.5f;
                            if (draggedCenterX > rightCenter) {
                                std::swap(order[selfIdx], order[selfIdx + 1]);
                            }
                        }
                    }
                }
            }
            else {
                ctx->DraggingTabId = 0;
                ctx->DraggingTabBarId = 0;
                ctx->DraggingTabDisplayInfo.id = 0;
            }
        }

        if (reorderable && ctx->DraggingTabId != 0 && ctx->DraggingTabBarId == tabBarId && ctx->DraggingTabDisplayInfo.id == ctx->DraggingTabId) {
            const auto& tabInfo = ctx->DraggingTabDisplayInfo;
            Vec2 clipMin = { ctx->TabBarOrigin.x - 1.f, ctx->TabBarOrigin.y - 1.f };
            Vec2 clipMax = { ctx->TabBarOrigin.x + ctx->TabBarViewWidth + 1.f, ctx->TabBarOrigin.y + tabInfo.size.y + 1.f };

            Color bgColor = GetColor(GuiCol_TabActive);
            Color textColor = GetColor(GuiCol_TextHighlight);

            if (tabInfo.font) {
                if (tabInfo.noSDF) PushFontNoSDF(tabInfo.font, tabInfo.fontScale);
                else PushFont(tabInfo.font, tabInfo.fontScale);
            }

            PushClipRect(clipMin, clipMax);
            GetWindowDrawList()->AddRectFilled(tabInfo.pos, tabInfo.size, bgColor, ctx->Style.TabRounding, ShadowDrawFlags_RoundCornersTop);
            GetWindowDrawList()->AddText({ tabInfo.pos.x + ctx->Style.TabExtraWidth / 2.f, tabInfo.pos.y + ctx->Style.FramePadding.y }, textColor, tabInfo.display);
            PopClipRect();

            if (tabInfo.font) { PopFont(); }
        }

        float scrollBarTop = 0.f, scrollBarBottom = 0.f;
        if (fittingScroll && !noScrollbar && ctx->TabBarNeedsScrollbar) {
            float barHeight = ctx->Style.ScrollbarSize;
            Vec2 trackPos = { tabRowPos.x, tabRowPos.y + ctx->ItemHeight + 2.f };
            Vec2 trackSize = { viewWidth, barHeight };

            GetWindowDrawList()->AddRectFilled(trackPos, trackSize, GetColor(GuiCol_FrameBg), ctx->Style.ScrollbarRounding);

            float thumbWidth = (contentWidth > 0.f)
                ? std::min(trackSize.x, std::max(ctx->Style.ScrollbarThumbMinSize, (viewWidth / contentWidth) * trackSize.x))
                : trackSize.x;
            float thumbX = trackPos.x + (maxScrollX > 0.f ? (scrollX / maxScrollX) * (trackSize.x - thumbWidth) : 0.f);
            Vec2 thumbPos = { thumbX, trackPos.y };
            Vec2 thumbSize = { thumbWidth, barHeight };

            bool canHoverTabScroll = CanMouseHoverCurrentContext(false);
            bool hoveringThumb = canHoverTabScroll && IsMouseHoveringRaw(thumbPos, thumbSize);
            bool hoveringTrack = canHoverTabScroll && IsMouseHoveringRaw(trackPos, trackSize);

            size_t selfWindowId = ctx->CurrentWindow ? ctx->CurrentWindow->Id : 0;
            bool blockTabScroll = overListBox || ctx->IsResizing || ctx->IsDraggingScrollbar || IsAnyOtherWindowDragging(selfWindowId);
            if (!blockTabScroll) {
                if (ctx->MouseClicked && hoveringThumb) {
                    ctx->DraggingTabBarScrollId = tabBarId;
                    ctx->ActiveDragWindowId = selfWindowId;
                    ctx->TabBarScrollDragOffset = ctx->MousePos.x - thumbPos.x;
                    ctx->IsDragging = false;
                    ctx->MouseClicked = false;
                }
                else if (ctx->MouseClicked && hoveringTrack) {
                    if (ctx->MousePos.x < thumbPos.x) scrollX -= viewWidth * 0.5f;
                    else scrollX += viewWidth * 0.5f;
                    scrollX = std::clamp(scrollX, 0.f, maxScrollX);
                    ctx->IsDragging = false;
                    ctx->MouseClicked = false;
                }
            }

            if (ctx->DraggingTabBarScrollId == tabBarId) {
                if (ctx->MouseDown) {
                    float newThumbX = ctx->MousePos.x - ctx->TabBarScrollDragOffset;
                    float ratio = (newThumbX - trackPos.x) / std::max(1.f, trackSize.x - thumbWidth);
                    scrollX = std::clamp(ratio * maxScrollX, 0.f, maxScrollX);
                }
                else {
                    ctx->DraggingTabBarScrollId = 0;
                }
            }

            Color thumbColor = (ctx->DraggingTabBarScrollId == tabBarId)
                ? GetColor(GuiCol_SliderGrab)
                : (hoveringThumb ? GetColor(GuiCol_FrameBgHovered) : GetColor(GuiCol_Border));
            GetWindowDrawList()->AddRectFilled(thumbPos, thumbSize, thumbColor, ctx->Style.ScrollbarRounding);

            bool hoveringForWheel = hoveringTabRow || hoveringTrack;

            if (hoveringForWheel && ctx->MouseWheel != 0.f && !overListBox) {
                scrollX -= ctx->MouseWheel * ctx->Style.TabBarScrollSpeed;
                scrollX = std::clamp(scrollX, 0.f, maxScrollX);
                ctx->MouseWheel = 0.f;
            }

            scrollBarTop = trackPos.y;
            scrollBarBottom = trackPos.y + trackSize.y;
        }
        else if (fittingScroll) {
            if (hoveringTabRow && ctx->MouseWheel != 0.f && !overListBox) {
                scrollX -= ctx->MouseWheel * ctx->Style.TabBarScrollSpeed;
                scrollX = std::clamp(scrollX, 0.f, maxScrollX);
                ctx->MouseWheel = 0.f;
            }
            if (ctx->DraggingTabBarScrollId == tabBarId) {
                ctx->DraggingTabBarScrollId = 0;
            }
        }
        else if (ctx->DraggingTabBarScrollId == tabBarId) {
            ctx->DraggingTabBarScrollId = 0;
        }

        float unionTop = tabRowPos.y;
        float unionBottom = (scrollBarBottom > 0) ? scrollBarBottom : (tabRowPos.y + ctx->ItemHeight);
        Vec2 fullTabBarRectPos = { tabRowPos.x, unionTop };
        Vec2 fullTabBarRectSize = { viewWidth, unionBottom - unionTop };
        ctx->TabBarHoverRectsPending.push_back({ fullTabBarRectPos, fullTabBarRectSize });

        ctx->TabBarStateStack.pop_back();
        ctx->CurrentTabBarId = state.ParentTabBarId;
        ctx->CurrentTabBarFlags = state.ParentTabBarFlags;
        ctx->TabBarOrigin = state.ParentTabBarOrigin;
        ctx->TabBarViewWidth = state.ParentTabBarViewWidth;
        ctx->TabBarContentWidthAccum = state.ParentTabBarContentWidthAccum;
        ctx->TabBarNeedsScrollbar = state.ParentTabBarNeedsScrollbar;
        ctx->InActiveTab = state.ParentInActiveTab;
        ctx->IsScrollApplied = state.ParentIsScrollApplied;
    }

    inline bool BeginTabItem(std::string_view name) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return false;

        ctx->TabItemStack++;
        if (ctx->TabBarStateStack.empty() || ctx->TabBarStateStack.back().Skipped) {
            ctx->InActiveTab = false;
            return false;
        }

        TabBarState& tabBar = ctx->TabBarStateStack.back();
        std::string_view display; size_t id; ParseLabel(name, display, id);

        size_t tabBarId = ctx->CurrentTabBarId;
        bool reorderable = (ctx->CurrentTabBarFlags & ShadowTabBarFlags_Reorderable) != 0;
        bool fittingScroll = (ctx->CurrentTabBarFlags & ShadowTabBarFlags_FittingPolicyScroll) != 0;

        auto& order = ctx->TabOrderMap[tabBarId];
        if (std::find(order.begin(), order.end(), id) == order.end()) {
            order.push_back(id);
        }
        ctx->TabAppearedThisFrame[tabBarId].push_back(id);

        Vec2 tabSize = MeasureTextSize(display);
        tabSize.x += ctx->Style.TabExtraWidth; tabSize.y = ctx->ItemHeight;

        ctx->TabWidthCache[id] = tabSize.x;

        float offsetX = 0.f;
        auto& layout = ctx->TabBarLayoutX[tabBarId];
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
                auto itw = ctx->TabWidthCache.find(oid);
                if (itw != ctx->TabWidthCache.end()) w = itw->second;
                maxEnd = std::max(maxEnd, x + w + ctx->Style.TabBarTabSpacing);
            }
            offsetX = maxEnd;
            layout.emplace_back(id, offsetX);
        }

        float scrollX = fittingScroll ? ctx->TabBarScrollX[tabBarId] : 0.f;

        bool isDraggingSelf = reorderable && ctx->DraggingTabId == id && ctx->DraggingTabBarId == tabBarId;

        Vec2 tabPos;
        if (isDraggingSelf) {
            tabPos = { ctx->DraggingTabCurrentX, ctx->TabBarOrigin.y };
        }
        else {
            tabPos = { ctx->TabBarOrigin.x + offsetX - scrollX, ctx->TabBarOrigin.y };
        }

        // 暂时弹出 BeginTabBar 压入的专属内容剪裁框，回到不受限的层级以便绘制 Header
        PopClipRect();

        ctx->TabBarContentWidthAccum += tabSize.x + ctx->Style.TabBarTabSpacing;

        Vec2 clipMin = { ctx->TabBarOrigin.x - 1.f, ctx->TabBarOrigin.y - 1.f };
        Vec2 clipMax = { ctx->TabBarOrigin.x + ctx->TabBarViewWidth + 1.f, ctx->TabBarOrigin.y + tabSize.y + 1.f };
        bool tabVisible = !(tabPos.x + tabSize.x < ctx->TabBarOrigin.x || tabPos.x > ctx->TabBarOrigin.x + ctx->TabBarViewWidth);

        bool hovered = tabVisible && IsMouseHovering(tabPos, tabSize) && IsRectVisible(tabPos, tabSize);

        size_t& currentActiveTabId = ctx->ActiveTabIdMap[tabBarId];

        if (hovered && ctx->MouseClicked) {
            if (currentActiveTabId != id) {
                ctx->FocusedSliderId = 0;
                ctx->ActiveInputId = 0;
                if (tabBar.IsTopLevelTabBar) {
                    ctx->ScrollY = 0.f;
                }
            }
            currentActiveTabId = id;

            if (reorderable) {
                ctx->DraggingTabId = id;
                ctx->ActiveDragWindowId = ctx->CurrentWindow ? ctx->CurrentWindow->Id : 0;
                ctx->DraggingTabBarId = tabBarId;
                ctx->DraggingTabGrabOffsetX = ctx->MousePos.x - tabPos.x;
                ctx->DraggingTabCurrentX = tabPos.x;
                isDraggingSelf = true;
            }
            ctx->IsDragging = false;
            ctx->MouseClicked = false;
        }

        if (isDraggingSelf) {
            ShadowFont currentFont = ctx->DefaultFont;
            float currentScale = 1.0f;
            bool currentNoSDF = false;
            if (!ctx->FontStack.empty()) {
                currentFont = ctx->FontStack.back().Font;
                currentScale = ctx->FontStack.back().Scale;
                currentNoSDF = ctx->FontStack.back().NoSDF;
            }

            ctx->DraggingTabDisplayInfo.id = id;
            ctx->DraggingTabDisplayInfo.pos = tabPos;
            ctx->DraggingTabDisplayInfo.size = tabSize;
            ctx->DraggingTabDisplayInfo.display.assign(display);
            ctx->DraggingTabDisplayInfo.font = currentFont;
            ctx->DraggingTabDisplayInfo.fontScale = currentScale;
            ctx->DraggingTabDisplayInfo.noSDF = currentNoSDF;
        }

        if (currentActiveTabId == 0) currentActiveTabId = id;

        bool isSelected = (currentActiveTabId == id);
        bool showBody = isSelected && !tabBar.HasActiveTabBodyThisFrame;
        if (showBody) {
            tabBar.HasActiveTabBodyThisFrame = true;
        }
        ctx->InActiveTab = showBody;

        if (!isDraggingSelf) {
            Color bgColor = isSelected ? GetColor(GuiCol_TabActive) : (hovered ? GetColor(GuiCol_TabHovered) : GetColor(GuiCol_Tab));
            Color textColor = isSelected ? GetColor(GuiCol_TextHighlight) : GetColor(GuiCol_TextDisabled);

            if (tabVisible) {
                PushClipRect(clipMin, clipMax);
                GetWindowDrawList()->AddRectFilled(tabPos, tabSize, bgColor, ctx->Style.TabRounding, ShadowDrawFlags_RoundCornersTop);
                GetWindowDrawList()->AddText({ tabPos.x + ctx->Style.TabExtraWidth / 2.f, tabPos.y + ctx->Style.FramePadding.y }, textColor, display);
                PopClipRect();
            }
        }

        // Header 画完了，恢复压入 BeginTabBar 的内容剪裁框
        PushClipRect(tabBar.BodyClipMin, tabBar.BodyClipMax);

        if (showBody) {
            float activeScrollbarWidth = ctx->CurrentScrollbarWidth;
            Vec2 tabItemClipMin = tabBar.BodyClipMin;
            Vec2 tabItemClipMax = tabBar.BodyClipMax;
            if (tabBar.IsTopLevelTabBar && activeScrollbarWidth > 0.f) {
                GetWindowContentClipRect(tabItemClipMin, tabItemClipMax, activeScrollbarWidth);
            }
            PushClipRect(tabItemClipMin, tabItemClipMax);
        }

        return showBody;
    }

    inline void EndTabItem() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        ctx->TabItemStack--;
        if (ctx->TabBarStateStack.empty() || ctx->TabBarStateStack.back().Skipped) {
            if (!ctx->TabBarStateStack.empty()) {
                ctx->InActiveTab = ctx->TabBarStateStack.back().ParentInActiveTab;
            }
            return;
        }

        if (ctx->InActiveTab) {
            PopClipRect(); // 当前页结束，弹出页面内部专用的剪裁区域
        }

        ctx->InActiveTab = ctx->TabBarStateStack.back().ParentInActiveTab;
    }

    // 列表框与虚拟列表裁剪
    inline bool BeginListBox(std::string_view name, Vec2 size) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return false;

        ctx->ListBoxStack++;
        if (!ctx->InActiveTab) return false;
        std::string_view display; size_t id; ParseLabel(name, display, id);
        ctx->WidgetCount++;

        float boxWidth = size.x;
        if (boxWidth <= 0.f) {
            boxWidth = std::max(10.f, ctx->WindowPos.x + ctx->WindowSize.x - GetRightMargin() - ctx->Cursor.x);
        }
        float boxHeight = size.y;
        if (boxHeight <= 0.f) {
            boxHeight = ctx->ItemHeight * ctx->Style.ListBoxDefaultHeightItems;
        }

        if (!display.empty()) {
            if (IsRectVisible(ctx->Cursor, { boxWidth, ctx->ItemHeight })) {
                GetWindowDrawList()->AddText({ ctx->Cursor.x, ctx->Cursor.y + ctx->Style.FramePadding.y }, GetColor(GuiCol_Text), display);
            }
            SetCursorPosY(GetCursorPosY() + ctx->ItemHeight + ctx->Style.ItemSpacing.y);
        }

        Vec2 boxPos = ctx->Cursor;
        ListBoxState backup;
        backup.ParentWindowPos = ctx->WindowPos;
        backup.ParentWindowSize = ctx->WindowSize;
        backup.ParentCursor = ctx->Cursor;
        backup.ParentContentStartY = ctx->ContentStartY;
        backup.ParentScrollY = ctx->ScrollY;
        backup.ParentContentHeight = ctx->ContentHeight;
        backup.ParentIsScrollApplied = ctx->IsScrollApplied;
        backup.ParentWindowFlags = ctx->CurrentWindowFlags;
        backup.ParentCurrentScrollbarWidth = ctx->CurrentScrollbarWidth;
        backup.ParentIndentX = ctx->IndentX;
        backup.ParentLineStartY = ctx->LineStartY;
        backup.ParentLineMaxY = ctx->LineMaxY;
        backup.ParentSameLineActive = ctx->SameLineActive;
        backup.ParentWindowRounding = ctx->CurrentWindowRounding;
        backup.Id = id;
        backup.Pos = boxPos;
        backup.Size = { boxWidth, boxHeight };
        backup.Skipped = false;

        if (!IsRectVisible(boxPos, { boxWidth, boxHeight })) {
            if (!ctx->MouseDown && ctx->DraggingListBoxScrollId == id) {
                ctx->DraggingListBoxScrollId = 0;
            }
            backup.Skipped = true;
            ctx->ListBoxStateStack.push_back(backup);
            return false;
        }

        ctx->ListBoxStateStack.push_back(backup);
        ctx->IndentX = 0.f;

        GetWindowDrawList()->AddRectFilled(boxPos, { boxWidth, boxHeight }, GetColor(GuiCol_FrameBg), ctx->Style.ChildRounding);
        GetWindowDrawList()->AddRect(boxPos, { boxWidth, boxHeight }, GetColor(GuiCol_Border), 1.0f, ctx->Style.ChildRounding);

        const float effectiveChildRounding = CalcEffectiveRounding(ctx->Style.ChildRounding, { boxWidth, boxHeight });
        const float safePad = CalcRoundedCornerSafePadding(effectiveChildRounding);
        ctx->WindowPos = boxPos;
        ctx->WindowSize = { boxWidth, boxHeight };
        ctx->CurrentWindowRounding = effectiveChildRounding;
        ctx->CurrentWindowFlags = ShadowWindowFlags_NoResize | ShadowWindowFlags_NoMove | ShadowWindowFlags_NoTitleBar;
        PushStyleVar(GuiStyleVar_WindowPadding, { ctx->Style.FramePadding.x, ctx->Style.FramePadding.y });

        SetCursorScreenPos({ boxPos.x + GetEffectiveWindowPaddingX() + ctx->IndentX, boxPos.y + GetEffectiveWindowPaddingY() });
        ctx->ContentStartY = ctx->Cursor.y;
        ctx->LineStartY = ctx->Cursor.y;
        ctx->LineMaxY = ctx->Cursor.y;
        ctx->SameLineActive = false;

        float maxScroll = GetScrollMaxY();
        float& scrollY = ctx->ListBoxScrollY[id];
        scrollY = std::clamp(scrollY, 0.f, maxScroll);
        ctx->ScrollY = scrollY;
        ctx->IsScrollApplied = true;

        if (maxScroll > 0.f) {
            ctx->CurrentScrollbarWidth = ctx->Style.ScrollbarSize;
        }
        else {
            ctx->CurrentScrollbarWidth = 0.f;
        }

        bool hoveringListBox = IsMouseHovering(boxPos, { boxWidth, boxHeight });
        if (hoveringListBox) {
            ctx->HoveredListBoxIdCurrentFrame = id;
            bool allowWheel = (ctx->HoveredListBoxIdPreviousFrame == 0 || ctx->HoveredListBoxIdPreviousFrame == id);
            if (allowWheel && ctx->MouseWheel != 0.f) {
                scrollY -= ctx->MouseWheel * ctx->Style.ScrollSpeed;
                scrollY = std::clamp(scrollY, 0.f, maxScroll);
                ctx->ScrollY = scrollY;
                ctx->MouseWheel = 0.f;
            }
        }

        SetCursorPosY(GetCursorPosY() - ctx->ScrollY);
        PushClipRect({ boxPos.x + safePad, boxPos.y + safePad }, { std::max(boxPos.x + safePad, boxPos.x + boxWidth - safePad), std::max(boxPos.y + safePad, boxPos.y + boxHeight - safePad) });

        return true;
    }

    inline void EndListBox() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        ctx->ListBoxStack--;

        if (!ctx->InActiveTab) return;
        if (ctx->ListBoxStateStack.empty()) return;

        ListBoxState backup = ctx->ListBoxStateStack.back();
        if (backup.Skipped) {
            ctx->ListBoxStateStack.pop_back();
            SetLastItemInfo(backup.Pos, { backup.Pos.x + backup.Size.x, backup.Pos.y + backup.Size.y }, backup.Id, false);
            ctx->LastItemMaxX = backup.Pos.x + backup.Size.x;
            if (IsInDirectAutoSizingPopup()) {
                ctx->PopupStack.back().PopupMaxX = std::max(ctx->PopupStack.back().PopupMaxX, backup.Pos.x + backup.Size.x);
            }
            SetCursorPosY(GetCursorPosY() + backup.Size.y + ctx->Style.ItemSpacing.y);
            SetCursorPosX(ctx->IndentX);
            return;
        }
        // 暂时不 pop，先更新内容高度，让 GetScrollMaxY() 能读取到正确的 ListBox 上下文

        const float effectiveChildRounding = ctx->CurrentWindowRounding;
        float actualCursorY = ctx->Cursor.y + (ctx->IsScrollApplied ? ctx->ScrollY : 0.f);
        ctx->ListBoxContentHeight[backup.Id] = actualCursorY - ctx->ContentStartY + GetEffectiveWindowPaddingY();

        float maxScroll = GetScrollMaxY();   // 此时栈顶仍是 backup，返回该 ListBox 的 maxScroll
        float viewHeight = backup.Size.y;
        float contentHeight = ctx->ListBoxContentHeight[backup.Id];

        ctx->ListBoxStateStack.pop_back();

        PopClipRect();
        float& scrollY = ctx->ListBoxScrollY[backup.Id];
        scrollY = std::clamp(scrollY, 0.f, maxScroll);

        ctx->CurrentScrollbarWidth = 0.f;

        if (contentHeight > viewHeight) {
            float scrollbarWidth = ctx->Style.ScrollbarSize;
            float scrollbarMarginRight = ctx->Style.ScrollbarMargin;
            float insetY = CalcRoundedCornerInsetAtOffset(effectiveChildRounding, scrollbarMarginRight);

            Vec2 trackPos = { backup.Pos.x + backup.Size.x - scrollbarWidth - scrollbarMarginRight, backup.Pos.y + insetY };
            Vec2 trackSize = { scrollbarWidth, std::max(0.f, viewHeight - insetY * 2.f) };

            if (trackSize.y > 0.f) {
                GetWindowDrawList()->AddRectFilled(trackPos, trackSize, GetColor(GuiCol_FrameBg), ctx->Style.ScrollbarRounding);

                float thumbHeight = std::min(trackSize.y, std::max(ctx->Style.ScrollbarThumbMinSize, (viewHeight / contentHeight) * trackSize.y));
                float thumbY = trackPos.y + (maxScroll > 0.f ? (scrollY / maxScroll) * (trackSize.y - thumbHeight) : 0.f);
                Vec2 thumbPos = { trackPos.x, thumbY };
                Vec2 thumbSize = { scrollbarWidth, thumbHeight };

                bool canHoverListScroll = CanMouseHoverCurrentContext(false);
                bool hoveringThumb = canHoverListScroll && IsMouseHoveringRaw(thumbPos, thumbSize);
                bool hoveringTrack = canHoverListScroll && IsMouseHoveringRaw(trackPos, trackSize);

                if (ctx->MouseClicked && hoveringThumb) {
                    ctx->DraggingListBoxScrollId = backup.Id;
                    ctx->ActiveDragWindowId = ctx->CurrentWindow ? ctx->CurrentWindow->Id : 0;
                    ctx->ListBoxScrollDragOffset = ctx->MousePos.y - thumbPos.y;
                    ctx->IsDragging = false;
                    ctx->MouseClicked = false;
                }
                else if (ctx->MouseClicked && hoveringTrack) {
                    if (ctx->MousePos.y < thumbPos.y) scrollY -= viewHeight;
                    else scrollY += viewHeight;
                    scrollY = std::clamp(scrollY, 0.f, maxScroll);
                    ctx->IsDragging = false;
                    ctx->MouseClicked = false;
                }

                if (ctx->DraggingListBoxScrollId == backup.Id) {
                    if (ctx->MouseDown) {
                        float newThumbY = ctx->MousePos.y - ctx->ListBoxScrollDragOffset;
                        float ratio = (newThumbY - trackPos.y) / std::max(1.f, trackSize.y - thumbHeight);
                        scrollY = std::clamp(ratio * maxScroll, 0.f, maxScroll);
                    }
                    else {
                        ctx->DraggingListBoxScrollId = 0;
                    }
                }

                Color thumbColor = (ctx->DraggingListBoxScrollId == backup.Id)
                    ? GetColor(GuiCol_SliderGrab)
                    : (hoveringThumb ? GetColor(GuiCol_FrameBgHovered) : GetColor(GuiCol_Border));
                GetWindowDrawList()->AddRectFilled(thumbPos, thumbSize, thumbColor, ctx->Style.ScrollbarRounding);
            }
            else if (ctx->DraggingListBoxScrollId == backup.Id) {
                ctx->DraggingListBoxScrollId = 0;
            }
        }
        else {
            if (ctx->DraggingListBoxScrollId == backup.Id) {
                ctx->DraggingListBoxScrollId = 0;
            }
        }

        ctx->WindowPos = backup.ParentWindowPos;
        ctx->WindowSize = backup.ParentWindowSize;
        SetCursorScreenPos(backup.ParentCursor);
        ctx->ContentStartY = backup.ParentContentStartY;
        ctx->ScrollY = backup.ParentScrollY;
        ctx->ContentHeight = backup.ParentContentHeight;
        ctx->IsScrollApplied = backup.ParentIsScrollApplied;
        ctx->CurrentWindowFlags = backup.ParentWindowFlags;
        ctx->CurrentScrollbarWidth = backup.ParentCurrentScrollbarWidth;
        PopStyleVar();
        ctx->CurrentWindowRounding = backup.ParentWindowRounding;
        ctx->IndentX = backup.ParentIndentX;

        ctx->LineStartY = backup.ParentLineStartY;
        ctx->LineMaxY = backup.ParentLineMaxY;
        ctx->SameLineActive = backup.ParentSameLineActive;

        SetLastItemInfo(backup.Pos, { backup.Pos.x + backup.Size.x, backup.Pos.y + backup.Size.y }, backup.Id, false);
        ctx->LastItemMaxX = backup.Pos.x + backup.Size.x;
        if (IsInDirectAutoSizingPopup()) {
            ctx->PopupStack.back().PopupMaxX = std::max(ctx->PopupStack.back().PopupMaxX, backup.Pos.x + backup.Size.x);
        }

        SetCursorPosY(GetCursorPosY() + backup.Size.y + ctx->Style.ItemSpacing.y);
        SetCursorPosX(ctx->IndentX);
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
            GuiContext* ctx = GetCurrentContext();
            if (!ctx) return;

            if (ItemsCount > 0 && ItemsHeight > 0.0f) {
                SetCursorPosY(StartPosY + static_cast<float>(ItemsCount) * ItemsHeight);
                SetCursorPosX(ctx->IndentX);
                ctx->SameLineActive = false;
                ctx->LineStartY = ctx->Cursor.y;
                ctx->LineMaxY = ctx->Cursor.y;
            }
            ItemsCount = 0;
        }

        bool Step() {
            GuiContext* ctx = GetCurrentContext();
            if (!ctx || !ctx->InActiveTab || ItemsCount <= 0) {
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
                ItemsHeight = (measuredHeight > 0.0f) ? measuredHeight : (ctx->ItemHeight + ctx->Style.ItemSpacing.y);
            }

            if (StepNo >= 2) {
                End();
                return false;
            }

            float scrollY = ctx->IsScrollApplied ? ctx->ScrollY : 0.0f;
            float startScreenY = ctx->ContentStartY + StartPosY - scrollY;

            float clipMinY = ctx->ClippingEnabled ? ctx->ClipMin.y : ctx->WindowPos.y;
            float clipMaxY = ctx->ClippingEnabled ? ctx->ClipMax.y : (ctx->WindowPos.y + ctx->WindowSize.y);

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
            SetCursorPosX(ctx->IndentX);
            ctx->SameLineActive = false;
            return true;
        }
    };

    // 树节点
    inline bool TreeNode(std::string_view name, ShadowTreeNodeFlags flags = ShadowTreeNodeFlags_None, Vec2 size_arg = { 0.f, 0.f }) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return false;

        // 无条件压栈：与其他 Begin 函数一致，用户必须在 if 作用域外调用 TreePop()
        ctx->TreeNodeStack++;

        std::string_view display; size_t id; ParseLabel(name, display, id);
        ctx->WidgetCount++;

        bool noIndent = (flags & ShadowTreeNodeFlags_NoIndent) != 0;
        ctx->TreeNodeNoIndentStack.push_back(noIndent);

        if (!ctx->InActiveTab) {
            if (!noIndent) {
                ctx->IndentX += ctx->Style.TreeNodeIndent;
            }
            SetCursorPosX(ctx->IndentX);
            return false;
        }

        if (ctx->TreeNodeOpenStates.find(id) == ctx->TreeNodeOpenStates.end()) {
            ctx->TreeNodeOpenStates[id] = (flags & ShadowTreeNodeFlags_DefaultOpen) != 0;
        }

        bool isOpen = ctx->TreeNodeOpenStates[id];
        bool isFramed = (flags & ShadowTreeNodeFlags_Framed) != 0;
        bool isFitText = (flags & ShadowTreeNodeFlags_FitText) != 0;

        float itemHeight = size_arg.y > 0.f ? size_arg.y : ctx->ItemHeight;
        bool disabled = IsDisabled();
        Vec2 pos = ctx->Cursor;

        float arrowSize = itemHeight * ctx->Style.TreeNodeArrowSizeRatio;
        float textWidth = (isFramed && !isFitText && size_arg.x <= 0.f) ? 0.f : MeasureTextSize(display).x;
        Vec2 interactSize = { arrowSize + ctx->Style.LabelSpacing + textWidth, itemHeight };

        if (isFramed) {
            if (isFitText) {
                interactSize.x = ctx->Style.FramePadding.x + arrowSize + ctx->Style.TreeNodeTextSpacing + textWidth + ctx->Style.FramePadding.x;
            }
            else {
                float rightMargin = GetRightMargin();
                interactSize.x = std::max(interactSize.x, ctx->WindowPos.x + ctx->WindowSize.x - rightMargin - ctx->Cursor.x);
            }
        }

        if (size_arg.x > 0.f) interactSize.x = size_arg.x;

        Vec2 min = pos;
        Vec2 max = { pos.x + interactSize.x, pos.y + itemHeight };

        ItemSize(min, max);
        if (!noIndent) {
            ctx->IndentX += ctx->Style.TreeNodeIndent;
            SetCursorPosX(ctx->IndentX);
        }

        if (!ItemAdd(min, max, id, disabled)) {
            return isOpen;
        }

        bool hovered = !disabled && IsMouseHovering(pos, interactSize);
        if (hovered && ctx->MouseDown) {
            ctx->ActiveId = id;
        }

        if (hovered && ctx->MouseClicked) {
            isOpen = !isOpen;
            ctx->TreeNodeOpenStates[id] = isOpen;
            ctx->MouseClicked = false;
        }

        Color textColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);
        Color arrowColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);
        if (hovered && !disabled) {
            textColor = GetColor(GuiCol_TextHighlight);
            arrowColor = GetColor(GuiCol_TextHighlight);
        }

        if (isFramed) {
            Color bgColor = disabled ? GetColor(GuiCol_ControlDisabled) : (hovered ? GetColor(GuiCol_FrameBgHovered) : GetColor(GuiCol_FrameBg));
            GetWindowDrawList()->AddRectFilled(pos, interactSize, bgColor, ctx->Style.FrameRounding);
        }

        float centerY = pos.y + itemHeight * 0.5f;
        float arrowX = pos.x + (isFramed ? ctx->Style.FramePadding.x : 0.f);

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

        float textStartX = std::round(arrowX + arrowSize + ctx->Style.TreeNodeTextSpacing);
        GetWindowDrawList()->AddText({ textStartX, pos.y + ctx->Style.FramePadding.y + (itemHeight - ctx->ItemHeight) * 0.5f }, textColor, display);

        return isOpen;
    }

    inline void TreePop() {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        // 无条件弹出：与 TreeNode 头部无条件压栈对应，用户必须在 if 作用域外调用
        ctx->TreeNodeStack--;

        bool noIndent = false;
        if (!ctx->TreeNodeNoIndentStack.empty()) {
            noIndent = ctx->TreeNodeNoIndentStack.back();
            ctx->TreeNodeNoIndentStack.pop_back();
        }

        if (!noIndent) {
            ctx->IndentX = std::max(0.f, ctx->IndentX - ctx->Style.TreeNodeIndent);
        }

        SetCursorPosX(ctx->IndentX);
    }

    // 5. 控件 (Widgets)
    // 文本与提示
    inline void Text(std::string_view text, Vec2 size_arg = { 0.f, 0.f }) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx || !ctx->InActiveTab) return;

        float itemHeight = size_arg.y > 0.f ? size_arg.y : ctx->ItemHeight;
        bool disabled = IsDisabled();
        Vec2 pos = ctx->Cursor;

        float itemWidth = size_arg.x > 0.f ? size_arg.x : MeasureTextSize(text).x;

        Vec2 min = pos;
        Vec2 max = { pos.x + itemWidth, pos.y + itemHeight };

        ItemSize(min, max);
        if (!ItemAdd(min, max, ++ctx->WidgetCount, disabled)) {
            return;
        }

        Color drawColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);

        GetWindowDrawList()->AddText({ pos.x, pos.y + ctx->Style.FramePadding.y + (itemHeight - ctx->ItemHeight) * 0.5f }, drawColor, text);
    }

    inline void TextDisabled(std::string_view text, Vec2 size_arg = { 0.f, 0.f }) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx || !ctx->InActiveTab) return;

        float itemHeight = size_arg.y > 0.f ? size_arg.y : ctx->ItemHeight;
        Vec2 pos = ctx->Cursor;

        float itemWidth = size_arg.x > 0.f ? size_arg.x : MeasureTextSize(text).x;

        Vec2 min = pos;
        Vec2 max = { pos.x + itemWidth, pos.y + itemHeight };

        ItemSize(min, max);
        if (!ItemAdd(min, max, ++ctx->WidgetCount, true)) {
            return;
        }

        Color drawColor = GetColor(GuiCol_TextDisabled);
        GetWindowDrawList()->AddText({ pos.x, pos.y + ctx->Style.FramePadding.y + (itemHeight - ctx->ItemHeight) * 0.5f }, drawColor, text);
    }

    inline void TextColored(Color color, std::string_view text, Vec2 size_arg = { 0.f, 0.f }) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx || !ctx->InActiveTab) return;

        float itemHeight = size_arg.y > 0.f ? size_arg.y : ctx->ItemHeight;
        bool disabled = IsDisabled();
        Vec2 pos = ctx->Cursor;

        float itemWidth = size_arg.x > 0.f ? size_arg.x : MeasureTextSize(text).x;

        Vec2 min = pos;
        Vec2 max = { pos.x + itemWidth, pos.y + itemHeight };

        ItemSize(min, max);
        if (!ItemAdd(min, max, ++ctx->WidgetCount, disabled)) {
            return;
        }

        Color drawColor = GetColor(color);

        GetWindowDrawList()->AddText({ pos.x, pos.y + ctx->Style.FramePadding.y + (itemHeight - ctx->ItemHeight) * 0.5f }, drawColor, text);
    }

    inline void TextWrapped(Color color, std::string_view text, Vec2 size_arg = { 0.f, 0.f }) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx || !ctx->InActiveTab) return;

        bool disabled = IsDisabled();

        Color drawColor = GetColor(color);

        float wrapMaxX = ctx->WindowPos.x + ctx->WindowSize.x - GetRightMargin();
        if (ctx->ClippingEnabled) {
            wrapMaxX = std::min(wrapMaxX, ctx->ClipMax.x);
        }

        if (!ctx->TextWrapPosStack.empty()) {
            wrapMaxX = ctx->TextWrapPosStack.back();
        }

        float maxLineWidth = wrapMaxX - ctx->Cursor.x;
        if (size_arg.x > 0.f) maxLineWidth = size_arg.x;
        if (maxLineWidth <= 1.0f) maxLineWidth = 1.0f;

        const float startX = ctx->Cursor.x;
        const float startY = ctx->Cursor.y;
        float minLineX = startX;
        float maxLineX = startX;

        size_t lineStart = 0;
        size_t lineEnd = 0;
        float currentLineWidth = 0.f;

        auto MeasureSliceFn = [](std::string_view sv) -> Vec2 {
            return MeasureTextSize(sv);
            };

        auto FlushLine = [&](bool addSpacing) {
            if (lineEnd > lineStart) {
                std::string_view lineView = text.substr(lineStart, lineEnd - lineStart);
                if (IsRectVisible(ctx->Cursor, { currentLineWidth, ctx->ItemHeight })) {
                    GetWindowDrawList()->AddText({ ctx->Cursor.x, ctx->Cursor.y + ctx->Style.FramePadding.y }, drawColor, lineView);
                }
                minLineX = std::min(minLineX, ctx->Cursor.x);
                maxLineX = std::max(maxLineX, ctx->Cursor.x + currentLineWidth);
            }
            if (addSpacing) {
                SetCursorPosY(GetCursorPosY() + ctx->ItemHeight + ctx->Style.ItemSpacing.y);
                SetCursorPosX(ctx->IndentX);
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
            SetCursorPosY(GetCursorPosY() + ctx->ItemHeight + ctx->Style.ItemSpacing.y);
        }

        float finalY = (ctx->Cursor.y > startY) ? (ctx->Cursor.y - ctx->Style.ItemSpacing.y) : startY;
        float blockHeight = finalY - startY;
        if (size_arg.y > 0.f && size_arg.y > blockHeight) {
            finalY = startY + size_arg.y;
        }

        Vec2 min = { minLineX, startY };
        Vec2 max = { maxLineX, finalY };
        SetCursorScreenPos({ startX, startY });
        ItemSize(min, max);
        ItemAdd(min, max, ++ctx->WidgetCount, disabled);
    }

    inline void HelpMarker(std::string_view desc, std::string_view text = "(?)", float textWrap = 200.f, bool noWrap = false, ShadowFont font = {}, float fontScale = 1.0f) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx || !ctx->InActiveTab) return;

        std::string_view effectiveMarker = text.empty() ? std::string_view("(?)") : text;

        bool pushedFont = false;
        if (font) {
            PushFont(font, fontScale > 0.f ? fontScale : 1.0f);
            pushedFont = true;
        }
        else if (fontScale > 0.f && fontScale != 1.0f) {
            ShadowFont curFont = !ctx->FontStack.empty() ? ctx->FontStack.back().Font : ctx->DefaultFont;
            float curScale = !ctx->FontStack.empty() ? ctx->FontStack.back().Scale : 1.0f;
            bool curNoSDF = !ctx->FontStack.empty() ? ctx->FontStack.back().NoSDF : false;
            if (curFont) {
                if (curNoSDF) PushFontNoSDF(curFont, curScale * fontScale);
                else PushFont(curFont, curScale * fontScale);
                pushedFont = true;
            }
        }

        if (noWrap) {
            if (!ctx->SameLineActive && ctx->LastItemMaxX > ctx->Cursor.x) {
                SameLine();
            }
        }
        else {
            float markerWidth = MeasureTextSize(effectiveMarker).x;
            float safePad = CalcRoundedCornerSafePadding(ctx->CurrentWindowRounding);
            float scrollbarReserve = (ctx->CurrentScrollbarWidth > 0.f) ? (ctx->CurrentScrollbarWidth + ctx->Style.ScrollbarMargin) : 0.f;
            float rightInset = std::max(safePad, scrollbarReserve);
            float rightBoundaryX = ctx->WindowPos.x + ctx->WindowSize.x - rightInset;
            if (ctx->ClippingEnabled) {
                rightBoundaryX = std::min(rightBoundaryX, ctx->ClipMax.x);
            }

            bool inAutoSizingPopup = IsInDirectAutoSizingPopup();
            if (ctx->SameLineActive) {
                if (inAutoSizingPopup) {
                    if (ctx->Cursor.x > ctx->PopupStack.back().PopupMaxX + ctx->Style.ItemSpacing.x + 0.5f) {
                        NewLine();
                    }
                }
                else if (ctx->Cursor.x + markerWidth > rightBoundaryX) {
                    NewLine();
                }
            }
            else if (ctx->LastItemMaxX > ctx->Cursor.x) {
                if (inAutoSizingPopup) {
                    if (ctx->LastItemMaxX <= ctx->PopupStack.back().PopupMaxX + 0.5f) {
                        SameLine();
                    }
                }
                else if (ctx->LastItemMaxX + ctx->Style.ItemSpacing.x + markerWidth <= rightBoundaryX) {
                    SameLine();
                }
            }
        }

        TextColored(ctx->Style.Colors[GuiCol_TextDisabled], effectiveMarker);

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

    // 按钮与图像
    inline bool Button(std::string_view name, Vec2 size_arg = { 0.f, 0.f }) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx || !ctx->InActiveTab) return false;

        std::string_view display; size_t id; ParseLabel(name, display, id);
        ctx->WidgetCount++;

        float itemHeight = size_arg.y > 0.f ? size_arg.y : ctx->ItemHeight;
        bool disabled = IsDisabled();
        Vec2 pos = ctx->Cursor;

        Vec2 size = { size_arg.x > 0.f ? size_arg.x : (MeasureTextSize(display).x + ctx->Style.FramePadding.x * 2.f), itemHeight };

        Vec2 min = pos;
        Vec2 max = { pos.x + size.x, pos.y + size.y };

        ItemSize(min, max);
        if (!ItemAdd(min, max, id, disabled)) {
            return false;
        }

        bool hovered = !disabled && IsMouseHovering(pos, size);
        bool clicked = hovered && ctx->MouseClicked;

        if (hovered && ctx->MouseDown) {
            ctx->ActiveId = id;
        }
        if (clicked) {
            ctx->IsDragging = false;
        }

        Color bgColor = disabled ? GetColor(GuiCol_ControlDisabled) : (hovered ? GetColor(GuiCol_ButtonHovered) : GetColor(GuiCol_Button));
        Color textColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);

        GetWindowDrawList()->AddRectFilled(pos, size, bgColor, ctx->Style.FrameRounding);
        GetWindowDrawList()->AddText({ pos.x + ctx->Style.FramePadding.x, pos.y + ctx->Style.FramePadding.y + (size.y - ctx->ItemHeight) * 0.5f }, textColor, display);

        return clicked;
    }

    inline void Image(ShadowTexture texture, Vec2 size, Color color = { 1.f, 1.f, 1.f, 1.f }) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx || !ctx->InActiveTab) return;

        ctx->WidgetCount++;

        bool disabled = IsDisabled();
        Vec2 pos = ctx->Cursor;
        Vec2 min = pos;
        Vec2 max = { pos.x + size.x, pos.y + size.y };

        ItemSize(min, max);
        if (!ItemAdd(min, max, ++ctx->WidgetCount, disabled)) {
            return;
        }

        Color drawColor = GetColor(color);

        GetWindowDrawList()->AddTexture(pos, size, drawColor, texture);
    }

    inline bool ImageButton(std::string_view name, ShadowTexture texture, Vec2 size) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx || !ctx->InActiveTab) return false;

        std::string_view display; size_t id; ParseLabel(name, display, id);
        ctx->WidgetCount++;

        Vec2 btnSize = { size.x > 0.f ? size.x : ctx->ItemHeight, size.y > 0.f ? size.y : ctx->ItemHeight };
        bool disabled = IsDisabled();
        Vec2 pos = ctx->Cursor;
        Vec2 min = pos;
        Vec2 max = { pos.x + btnSize.x, pos.y + btnSize.y };

        ItemSize(min, max);
        if (!ItemAdd(min, max, id, disabled)) {
            return false;
        }

        bool hovered = !disabled && IsMouseHovering(pos, btnSize);
        bool clicked = hovered && ctx->MouseClicked;

        if (hovered && ctx->MouseDown) {
            ctx->ActiveId = id;
        }
        if (clicked) {
            ctx->IsDragging = false;
        }

        Color bgColor = disabled ? GetColor(GuiCol_ControlDisabled) : (hovered ? GetColor(GuiCol_ButtonHovered) : GetColor(GuiCol_Button));
        Color tintColor = GetColor({ 1.f, 1.f, 1.f, 1.f });

        GetWindowDrawList()->AddRectFilled(pos, btnSize, bgColor, ctx->Style.FrameRounding);
        GetWindowDrawList()->AddTexture(pos, btnSize, tintColor, texture);

        return clicked;
    }

    // 选择与开关
    inline bool Checkbox(std::string_view name, bool* value, Vec2 size_arg = { 0.f, 0.f }) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx || !ctx->InActiveTab) return false;

        std::string_view display; size_t id; ParseLabel(name, display, id);
        ctx->WidgetCount++;

        float itemHeight = size_arg.y > 0.f ? size_arg.y : ctx->ItemHeight;
        Vec2 boxSize = { size_arg.x > 0.f ? size_arg.x : itemHeight, itemHeight };
        bool disabled = IsDisabled();
        Vec2 pos = ctx->Cursor;

        float textWidth = MeasureTextSize(display).x;
        Vec2 interactSize = { boxSize.x + ctx->Style.LabelSpacing + textWidth, itemHeight };

        Vec2 min = pos;
        Vec2 max = { pos.x + interactSize.x, pos.y + itemHeight };

        ItemSize(min, max);
        if (!ItemAdd(min, max, id, disabled)) {
            return false;
        }

        bool hovered = !disabled && IsMouseHovering(pos, interactSize);

        if (hovered && ctx->MouseDown) {
            ctx->ActiveId = id;
        }

        if (hovered && ctx->MouseClicked) {
            ctx->IsDragging = false;
            *value = !(*value);
        }

        Color bgColor = disabled ? GetColor(GuiCol_ControlDisabled) : (hovered ? GetColor(GuiCol_FrameBgHovered) : GetColor(GuiCol_FrameBg));
        GetWindowDrawList()->AddRectFilled(pos, boxSize, bgColor, ctx->Style.FrameRounding);

        if (*value) {
            float checkPad = boxSize.x * ctx->Style.CheckboxCheckPaddingRatio;
            Color checkCol = GetColor(GuiCol_CheckMark);
            float checkRounding = ctx->Style.FrameRounding > 0.f ? std::max(0.0f, ctx->Style.FrameRounding - checkPad) : 0.0f;
            GetWindowDrawList()->AddRectFilled({ pos.x + checkPad, pos.y + checkPad }, { boxSize.x - checkPad * 2.f, boxSize.y - checkPad * 2.f }, checkCol, checkRounding);
        }

        Color textColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);
        GetWindowDrawList()->AddText({ pos.x + boxSize.x + ctx->Style.LabelSpacing, pos.y + ctx->Style.FramePadding.y + (itemHeight - ctx->ItemHeight) * 0.5f }, textColor, display);

        return *value;
    }

    inline bool Switch(std::string_view name, bool* value, Vec2 size_arg = { 0.f, 0.f }) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx || !ctx->InActiveTab) return false;

        std::string_view display; size_t id; ParseLabel(name, display, id);
        ctx->WidgetCount++;

        float itemHeight = size_arg.y > 0.f ? size_arg.y : ctx->ItemHeight;
        float padding = ctx->Style.SwitchPadding;
        float knobSize = itemHeight - padding * 2.f;
        float width = size_arg.x > 0.f ? size_arg.x : (knobSize * 2.f + padding * 2.f);
        Vec2 boxSize = { width, itemHeight };
        bool disabled = IsDisabled();
        Vec2 pos = ctx->Cursor;

        float textWidth = MeasureTextSize(display).x;
        Vec2 interactSize = { textWidth + ctx->Style.LabelSpacing + boxSize.x, itemHeight };

        Vec2 min = pos;
        Vec2 max = { pos.x + interactSize.x, pos.y + itemHeight };

        ItemSize(min, max);
        if (!ItemAdd(min, max, id, disabled)) {
            return false;
        }

        bool hovered = !disabled && IsMouseHovering(pos, interactSize);
        if (hovered && ctx->MouseDown) { ctx->ActiveId = id; }
        if (hovered && ctx->MouseClicked) { ctx->IsDragging = false; *value = !(*value); }

        Color textColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);
        GetWindowDrawList()->AddText({ pos.x, pos.y + ctx->Style.FramePadding.y + (itemHeight - ctx->ItemHeight) * 0.5f }, textColor, display);

        Vec2 boxPos = { pos.x + textWidth + ctx->Style.LabelSpacing, pos.y };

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

        float switchRounding = ctx->Style.FrameRounding > 0.0f ? ctx->Style.FrameRounding : (boxSize.y * 0.5f);
        GetWindowDrawList()->AddRectFilled(boxPos, boxSize, bgColor, switchRounding);

        Color knobColor = GetColor(GuiCol_SwitchKnob);

        float knobX = *value ? (boxPos.x + width - padding - knobSize) : (boxPos.x + padding);
        float knobRounding = ctx->Style.FrameRounding > 0.0f ? std::max(0.0f, ctx->Style.FrameRounding - padding) : (knobSize * 0.5f);
        GetWindowDrawList()->AddRectFilled({ knobX, boxPos.y + padding }, { knobSize, knobSize }, knobColor, knobRounding);

        return *value;
    }

    inline bool Selectable(std::string_view name, bool* p_selected = nullptr, Vec2 size_arg = { 0.f, 0.f }) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx || !ctx->InActiveTab) return false;

        std::string_view display; size_t id; ParseLabel(name, display, id);
        ctx->WidgetCount++;

        float rightMargin = GetRightMargin();
        float width = size_arg.x > 0.f ? size_arg.x : std::max(10.f, ctx->WindowPos.x + ctx->WindowSize.x - rightMargin - ctx->Cursor.x);
        float itemHeight = size_arg.y > 0.f ? size_arg.y : ctx->ItemHeight;
        Vec2 size = { width, itemHeight };

        bool disabled = IsDisabled();
        Vec2 pos = ctx->Cursor;
        Vec2 min = pos;
        Vec2 max = { pos.x + size.x, pos.y + size.y };

        ItemSize(min, max, size_arg.x > 0.f);
        if (size_arg.x <= 0.f && IsInDirectAutoSizingPopup()) {
            float minContentWidth = MeasureTextSize(display).x + ctx->Style.FramePadding.x * 2.f;
            ctx->PopupStack.back().PopupMaxX = std::max(ctx->PopupStack.back().PopupMaxX, pos.x + minContentWidth);
        }
        if (!ItemAdd(min, max, id, disabled)) {
            return false;
        }

        bool hovered = !disabled && IsMouseHovering(pos, size);
        if (hovered && ctx->MouseDown) { ctx->ActiveId = id; }
        bool clicked = hovered && ctx->MouseClicked;

        if (clicked) {
            ctx->IsDragging = false;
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
            if (size_arg.x <= 0.f && IsInDirectAutoSizingPopup()) {
                ctx->PopupStack.back().RightAlignCmds.push_back({ GetWindowDrawList()->GetCmdBuffer().size(), RightAlignCmdType::RectBackground, pos.x + size.x, rightMargin });
            }
            GetWindowDrawList()->AddRectFilled(pos, size, bgColor, ctx->Style.FrameRounding);
        }

        Color textColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);
        GetWindowDrawList()->AddText({ pos.x + ctx->Style.FramePadding.x, pos.y + ctx->Style.FramePadding.y + (itemHeight - ctx->ItemHeight) * 0.5f }, textColor, display);

        return clicked;
    }

    inline bool Selectable(std::string_view name, bool selected, Vec2 size_arg = { 0.f, 0.f }) {
        bool temp = selected;
        return Selectable(name, &temp, size_arg);
    }

    // 文本与数值输入
    inline bool InputTextEx(size_t id, Vec2 pos, Vec2 size, std::string& text, ShadowInputTextFlags flags = 0, bool is_popup = false, std::string_view hint = "") {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return false;

        bool disabled = IsDisabled();
        (void)is_popup;
        bool hovered = IsMouseHovering(pos, size);

        bool isReadOnly = (flags & ShadowInputTextFlags_ReadOnly) != 0;
        bool isPassword = (flags & ShadowInputTextFlags_Password) != 0;
        bool alignCenter = (flags & ShadowInputTextFlags_AlignCenter) != 0;

        if (ctx->MouseClicked) {
            if (hovered && !disabled) {
                ctx->IsDragging = false;
                ctx->ActiveInputId = id;
                ctx->ActiveId = id;
                ctx->InputCursorPos = static_cast<int>(text.size());
                ctx->InputSelectionStart = -1;
                ctx->InputSelectionEnd = -1;
                ctx->MouseClicked = false;

                if (flags & ShadowInputTextFlags_AutoSelectAll) {
                    ctx->InputSelectionStart = 0;
                    ctx->InputSelectionEnd = static_cast<int>(text.size());
                    ctx->InputCursorPos = static_cast<int>(text.size());
                }
            }
            else if (ctx->ActiveInputId == id) {
                ctx->ActiveInputId = 0;
            }
        }

        bool isActive = (ctx->ActiveInputId == id) && !disabled;
        if (isActive) {
            ctx->ActiveId = id;
        }
        if (!disabled && hovered) {
            ctx->MouseCursor = ShadowMouseCursor_TextInput;
        }
        bool valueChanged = false;

        if (isActive) {
            ctx->InputCursorPos = Utf8AlignPos(text, ctx->InputCursorPos);
            if (ctx->InputSelectionStart != -1) {
                ctx->InputSelectionStart = Utf8AlignPos(text, ctx->InputSelectionStart);
            }
            if (ctx->InputSelectionEnd != -1) {
                ctx->InputSelectionEnd = Utf8AlignPos(text, ctx->InputSelectionEnd);
            }

            bool ctrlDown = ctx->KeyStates[ShadowKey_LeftCtrl] || ctx->KeyStates[ShadowKey_RightCtrl];
            bool shiftDown = ctx->KeyStates[ShadowKey_LeftShift] || ctx->KeyStates[ShadowKey_RightShift];

            auto DeleteSelection = [&]() {
                if (isReadOnly) return false;
                if (ctx->InputSelectionStart != -1 && ctx->InputSelectionEnd != -1 && ctx->InputSelectionStart != ctx->InputSelectionEnd) {
                    int s = Utf8AlignPos(text, std::min(ctx->InputSelectionStart, ctx->InputSelectionEnd));
                    int e = Utf8AlignPos(text, std::max(ctx->InputSelectionStart, ctx->InputSelectionEnd));
                    text.erase(s, e - s);
                    ctx->InputCursorPos = s;
                    ctx->InputSelectionStart = ctx->InputSelectionEnd = -1;
                    valueChanged = true;
                    return true;
                }
                return false;
                };

            if (!isReadOnly) {
                for (uint32_t cp : ctx->InputChars) {
                    if (!FilterInputCodepoint(cp, flags)) continue;

                    DeleteSelection();
                    std::string utf8Char;
                    AppendCodepointUTF8(utf8Char, cp);
                    text.insert(ctx->InputCursorPos, utf8Char);
                    ctx->InputCursorPos += static_cast<int>(utf8Char.size());
                    valueChanged = true;
                }
            }

            if (ctrlDown) {
                if (ctx->KeyPressed[ShadowKey_A]) {
                    ctx->InputSelectionStart = 0;
                    ctx->InputSelectionEnd = static_cast<int>(text.size());
                    ctx->InputCursorPos = static_cast<int>(text.size());
                }
                if (ctx->KeyPressed[ShadowKey_C] || ctx->KeyPressed[ShadowKey_X]) {
                    if (!isPassword) {
                        if (ctx->InputSelectionStart != -1 && ctx->InputSelectionEnd != -1 && ctx->InputSelectionStart != ctx->InputSelectionEnd) {
                            int s = Utf8AlignPos(text, std::min(ctx->InputSelectionStart, ctx->InputSelectionEnd));
                            int e = Utf8AlignPos(text, std::max(ctx->InputSelectionStart, ctx->InputSelectionEnd));
                            SetClipboardText(text.substr(s, e - s));
                            if (ctx->KeyPressed[ShadowKey_X] && !isReadOnly) DeleteSelection();
                        }
                        else if (ctx->KeyPressed[ShadowKey_C]) {
                            SetClipboardText(text);
                        }
                    }
                }
                if (ctx->KeyPressed[ShadowKey_V] && !isReadOnly) {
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
                            text.insert(ctx->InputCursorPos, filtered);
                            ctx->InputCursorPos += static_cast<int>(filtered.size());
                            valueChanged = true;
                        }
                    }
                }
            }
            else {
                if (ctx->KeyPressed[ShadowKey_LeftArrow]) {
                    if (shiftDown) { if (ctx->InputSelectionStart == -1) ctx->InputSelectionStart = ctx->InputCursorPos; }
                    else { ctx->InputSelectionStart = ctx->InputSelectionEnd = -1; }
                    ctx->InputCursorPos = Utf8PrevCharPos(text, ctx->InputCursorPos);
                    if (shiftDown) ctx->InputSelectionEnd = ctx->InputCursorPos;
                }
                if (ctx->KeyPressed[ShadowKey_RightArrow]) {
                    if (shiftDown) { if (ctx->InputSelectionStart == -1) ctx->InputSelectionStart = ctx->InputCursorPos; }
                    else { ctx->InputSelectionStart = ctx->InputSelectionEnd = -1; }
                    ctx->InputCursorPos = Utf8NextCharPos(text, ctx->InputCursorPos);
                    if (shiftDown) ctx->InputSelectionEnd = ctx->InputCursorPos;
                }
                if (ctx->KeyPressed[ShadowKey_Backspace] && !isReadOnly) {
                    if (!DeleteSelection() && ctx->InputCursorPos > 0) {
                        int prevPos = Utf8PrevCharPos(text, ctx->InputCursorPos);
                        text.erase(prevPos, ctx->InputCursorPos - prevPos);
                        ctx->InputCursorPos = prevPos;
                        valueChanged = true;
                    }
                }
                if (ctx->KeyPressed[ShadowKey_Delete] && !isReadOnly) {
                    if (!DeleteSelection() && ctx->InputCursorPos < static_cast<int>(text.size())) {
                        int nextPos = Utf8NextCharPos(text, ctx->InputCursorPos);
                        text.erase(ctx->InputCursorPos, nextPos - ctx->InputCursorPos);
                        valueChanged = true;
                    }
                }
                if (ctx->KeyPressed[ShadowKey_Home]) {
                    if (shiftDown) { if (ctx->InputSelectionStart == -1) ctx->InputSelectionStart = ctx->InputCursorPos; }
                    else { ctx->InputSelectionStart = ctx->InputSelectionEnd = -1; }
                    ctx->InputCursorPos = 0;
                    if (shiftDown) ctx->InputSelectionEnd = ctx->InputCursorPos;
                }
                if (ctx->KeyPressed[ShadowKey_End]) {
                    if (shiftDown) { if (ctx->InputSelectionStart == -1) ctx->InputSelectionStart = ctx->InputCursorPos; }
                    else { ctx->InputSelectionStart = ctx->InputSelectionEnd = -1; }
                    ctx->InputCursorPos = static_cast<int>(text.size());
                    if (shiftDown) ctx->InputSelectionEnd = ctx->InputCursorPos;
                }
                if (ctx->KeyPressed[ShadowKey_Enter] || ctx->KeyPressed[ShadowKey_KeypadEnter] || ctx->KeyPressed[ShadowKey_Escape]) {
                    if (ctx->KeyPressed[ShadowKey_Escape] && (flags & ShadowInputTextFlags_EscapeClearsAll)) {
                        if (!text.empty() && !isReadOnly) {
                            text.clear();
                            ctx->InputCursorPos = 0;
                            ctx->InputSelectionStart = -1;
                            ctx->InputSelectionEnd = -1;
                            valueChanged = true;
                        }
                        else {
                            ctx->ActiveInputId = 0;
                        }
                    }
                    else {
                        ctx->ActiveInputId = 0;
                    }
                }
            }

            isActive = (ctx->ActiveInputId == id) && !disabled;
        }

        if (!IsRectVisible(pos, size)) {
            return valueChanged;
        }

        Color bgColor = disabled ? GetColor(GuiCol_ControlDisabled) : (isActive ? GetColor(GuiCol_FrameBgHovered) : (hovered ? GetColor(GuiCol_FrameBgHovered) : GetColor(GuiCol_FrameBg)));
        GetWindowDrawList()->AddRectFilled(pos, size, bgColor, ctx->Style.FrameRounding);

        PushClipRect(pos, { pos.x + size.x, pos.y + size.y });

        float visClipMinX = ctx->ClippingEnabled ? ctx->ClipMin.x : pos.x;
        float visClipMaxX = ctx->ClippingEnabled ? ctx->ClipMax.x : (pos.x + size.x);
        if (visClipMinX >= visClipMaxX || (ctx->ClippingEnabled && ctx->ClipMin.y >= ctx->ClipMax.y)) {
            PopClipRect();
            return valueChanged;
        }

        float maxTextWidth = std::max(0.f, size.x - ctx->Style.FramePadding.x * 2.f);
        float textXBase = pos.x + ctx->Style.FramePadding.x;
        float textY = pos.y + ctx->Style.FramePadding.y;

        if (text.empty()) {
            if (!isActive && !hint.empty()) {
                Color hintColor = GetColor(GuiCol_TextDisabled);
                float hintX = textXBase;
                if (alignCenter) {
                    float hintW = MeasureTextSize(hint).x;
                    if (hintW < maxTextWidth) {
                        hintX = textXBase + (maxTextWidth - hintW) * 0.5f;
                    }
                }
                GetWindowDrawList()->AddText({ hintX, textY }, hintColor, hint);
            }
            if (isActive) {
                float cursorX = alignCenter ? (textXBase + maxTextWidth * 0.5f) : textXBase;
                if (!isReadOnly) {
                    ctx->ImeDataPending.WantVisible = true;
                    ctx->ImeDataPending.InputPos = { cursorX, textY };
                    ctx->ImeDataPending.InputLineHeight = size.y;
                }
                uint64_t currentMS = static_cast<uint64_t>(ctx->RealTimeSeconds * 1000.0);
                if ((currentMS / ctx->Style.InputTextCursorBlinkIntervalMS) % 2 == 0) {
                    Color cursorColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);
                    GetWindowDrawList()->AddRectFilled({ cursorX, textY }, { ctx->Style.InputTextCursorWidth, size.y - ctx->Style.InputTextSelectionPaddingY * 2.f }, cursorColor);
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
                    float drawX = textXBase;
                    if (alignCenter) {
                        float starsW = MeasureTextSize(stars).x;
                        if (starsW < maxTextWidth) {
                            drawX = textXBase + (maxTextWidth - starsW) * 0.5f;
                        }
                    }
                    Color textColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);
                    GetWindowDrawList()->AddText({ drawX, textY }, textColor, stars);
                }
                PopClipRect();
                return valueChanged;
            }

            size_t cursorByte = static_cast<size_t>(Utf8AlignPos(text, ctx->InputCursorPos));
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
            if (alignCenter && visStartChar == 0 && curWOrLeftW <= maxTextWidth) {
                size_t maxBoxCheckStars = static_cast<size_t>(std::max(0.0f, std::ceil(maxTextWidth / starWStep))) + INPUT_TEXT_PASSWORD_EXTRA_CHARS;
                size_t afterBoxCheck = remainingBytes > 0
                    ? Utf8CountCodepointsUpTo(std::string_view(text).substr(cursorByte), remainingBytes, maxBoxCheckStars + 1)
                    : 0;
                if (afterBoxCheck <= maxBoxCheckStars) {
                    size_t totalChars = cursorChars + afterBoxCheck;
                    std::string allStars(totalChars, '*');
                    float fullW = curWOrLeftW + MeasureTextSize(std::string_view(allStars).substr(cursorChars)).x;
                    if (fullW <= maxTextWidth) {
                        visStartX = textXBase + (maxTextWidth - fullW) * 0.5f;
                        cursorScreenX = visStartX + curWOrLeftW;
                        reachedTextEnd = true;
                        visStars = std::move(allStars);
                        visEndChar = totalChars;
                    }
                }
            }
            if (!visStars.empty()) {
                if (visStartX >= visClipMaxX) {
                    visStars.clear();
                    visEndChar = visStartChar;
                    reachedTextEnd = false;
                }
                else {
                    size_t origSize = visStars.size();
                    size_t visEndInStars = FindUtf8PrefixEndByWidth(visStars, 0, visClipMaxX - visStartX, MeasureSliceFn);
                    if (visEndInStars < origSize) {
                        reachedTextEnd = false;
                    }
                    visEndChar = visStartChar + visEndInStars;
                    visStars.resize(visEndInStars);
                }
            }

            if (!isReadOnly) {
                ctx->ImeDataPending.WantVisible = true;
                ctx->ImeDataPending.InputPos = { cursorScreenX, textY };
                ctx->ImeDataPending.InputLineHeight = size.y;
            }

            if (ctx->InputSelectionStart != -1 && ctx->InputSelectionEnd != -1 && ctx->InputSelectionStart != ctx->InputSelectionEnd) {
                size_t selMinByte = static_cast<size_t>(Utf8AlignPos(text, std::min(ctx->InputSelectionStart, ctx->InputSelectionEnd)));
                size_t selMaxByte = static_cast<size_t>(Utf8AlignPos(text, std::max(ctx->InputSelectionStart, ctx->InputSelectionEnd)));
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
                    selStartX = std::clamp(selStartX, visClipMinX, visClipMaxX);
                    selEndX = std::clamp(selEndX, visClipMinX, visClipMaxX);
                    if (selEndX > selStartX) {
                        GetWindowDrawList()->AddRectFilled({ selStartX, pos.y + ctx->Style.InputTextSelectionPaddingY }, { selEndX - selStartX, size.y - ctx->Style.InputTextSelectionPaddingY * 2.f }, GetColor(GuiCol_SliderGrab));
                    }
                }
            }

            if (!visStars.empty()) {
                Color textColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);
                GetWindowDrawList()->AddText({ visStartX, textY }, textColor, visStars);
            }

            uint64_t currentMS = static_cast<uint64_t>(ctx->RealTimeSeconds * 1000.0);
            if ((currentMS / ctx->Style.InputTextCursorBlinkIntervalMS) % 2 == 0) {
                Color cursorColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);
                GetWindowDrawList()->AddRectFilled({ cursorScreenX, textY }, { ctx->Style.InputTextCursorWidth, size.y - ctx->Style.InputTextSelectionPaddingY * 2.f }, cursorColor);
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
            if (alignCenter) {
                size_t fitEnd = FindUtf8PrefixEndByWidth(sv, 0, maxTextWidth, MeasureSliceFn);
                if (fitEnd == sv.size()) {
                    float fullW = MeasureTextSize(sv).x;
                    if (fullW <= maxTextWidth) {
                        visStartX = textXBase + (maxTextWidth - fullW) * 0.5f;
                    }
                }
            }
            visEndByte = (visStartX < visClipMaxX) ? FindUtf8PrefixEndByWidth(sv, 0, visClipMaxX - visStartX, MeasureSliceFn) : 0;
        }
        else {
            size_t cursorByte = static_cast<size_t>(Utf8AlignPos(sv, ctx->InputCursorPos));
            float needLeftWidth = std::max(maxTextWidth, (textXBase + maxTextWidth) - visClipMinX);
            float curWOrLeftW = 0.0f;
            visStartByte = FindUtf8SuffixStartByWidth(sv, cursorByte, needLeftWidth, curWOrLeftW, MeasureSliceFn);

            if (visStartByte == 0 && curWOrLeftW <= maxTextWidth) {
                visStartX = textXBase;
                if (alignCenter) {
                    float rightMaxW = maxTextWidth - curWOrLeftW;
                    size_t rightEndByte = FindUtf8PrefixEndByWidth(sv, cursorByte, rightMaxW, MeasureSliceFn);
                    if (rightEndByte == sv.size()) {
                        float fullW = curWOrLeftW + MeasureTextSize(sv.substr(cursorByte)).x;
                        if (fullW <= maxTextWidth) {
                            visStartX = textXBase + (maxTextWidth - fullW) * 0.5f;
                        }
                    }
                }
                cursorScreenX = visStartX + curWOrLeftW;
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
                ctx->ImeDataPending.WantVisible = true;
                ctx->ImeDataPending.InputPos = { cursorScreenX, textY };
                ctx->ImeDataPending.InputLineHeight = size.y;
            }

            if (ctx->InputSelectionStart != -1 && ctx->InputSelectionEnd != -1 && ctx->InputSelectionStart != ctx->InputSelectionEnd) {
                size_t selMinByte = static_cast<size_t>(Utf8AlignPos(sv, std::min(ctx->InputSelectionStart, ctx->InputSelectionEnd)));
                size_t selMaxByte = static_cast<size_t>(Utf8AlignPos(sv, std::max(ctx->InputSelectionStart, ctx->InputSelectionEnd)));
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
                    selStartX = std::clamp(selStartX, visClipMinX, visClipMaxX);
                    selEndX = std::clamp(selEndX, visClipMinX, visClipMaxX);
                    if (selEndX > selStartX) {
                        GetWindowDrawList()->AddRectFilled({ selStartX, pos.y + ctx->Style.InputTextSelectionPaddingY }, { selEndX - selStartX, size.y - ctx->Style.InputTextSelectionPaddingY * 2.f }, GetColor(GuiCol_SliderGrab));
                    }
                }
            }
        }

        if (visEndByte > visStartByte) {
            Color textColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);
            GetWindowDrawList()->AddText({ visStartX, textY }, textColor, sv.substr(visStartByte, visEndByte - visStartByte));
        }

        if (isActive) {
            uint64_t currentMS = static_cast<uint64_t>(ctx->RealTimeSeconds * 1000.0);

            if ((currentMS / ctx->Style.InputTextCursorBlinkIntervalMS) % 2 == 0) {
                Color cursorColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);
                GetWindowDrawList()->AddRectFilled({ cursorScreenX, textY }, { ctx->Style.InputTextCursorWidth, size.y - ctx->Style.InputTextSelectionPaddingY * 2.f }, cursorColor);
            }
        }
        PopClipRect();

        return valueChanged;
    }

    inline bool InputTextWithHint(std::string_view name, std::string_view hint, std::string& text, ShadowInputTextFlags flags = 0, Vec2 size_arg = { 0.f, 0.f }) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx || !ctx->InActiveTab) return false;

        std::string_view display; size_t id; ParseLabel(name, display, id);
        ctx->WidgetCount++;

        float itemHeight = size_arg.y > 0.f ? size_arg.y : ctx->ItemHeight;
        bool disabled = IsDisabled();
        bool noName = (flags & ShadowInputTextFlags_NoName) != 0;

        float controlOffsetX = GetControlOffsetX();
        float rightMargin = GetRightMargin();

        Vec2 pos = ctx->Cursor;
        Vec2 boxPos;
        float boxWidth;

        if (noName) {
            boxPos = pos;
            boxWidth = std::max(ctx->Style.InputTextMinWidth, ctx->WindowPos.x + ctx->WindowSize.x - rightMargin - boxPos.x);
        }
        else {
            boxPos = { ctx->WindowPos.x + controlOffsetX, pos.y };
            boxWidth = std::max(ctx->Style.InputTextMinWidth, ctx->WindowSize.x - controlOffsetX - rightMargin);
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
            GetWindowDrawList()->AddText({ pos.x, pos.y + ctx->Style.FramePadding.y + (itemHeight - ctx->ItemHeight) * 0.5f }, textColor, display);
        }

        bool changed = InputTextEx(id, boxPos, boxSize, text, flags, false, hint);
        return changed;
    }

    inline bool InputText(std::string_view name, std::string& text, ShadowInputTextFlags flags = 0, Vec2 size_arg = { 0.f, 0.f }) {
        return InputTextWithHint(name, "", text, flags, size_arg);
    }

    inline bool InputFloat(std::string_view name, float* v, float step = 0.0f, float step_fast = 0.0f, std::string_view format = "{:.3f}", ShadowInputTextFlags flags = 0, Vec2 size_arg = { 0.f, 0.f }) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx || !ctx->InActiveTab) return false;

        std::string_view display; size_t id; ParseLabel(name, display, id);
        ctx->WidgetCount++;
        PushID(name);

        float itemHeight = size_arg.y > 0.f ? size_arg.y : ctx->ItemHeight;
        bool disabled = IsDisabled();
        bool noName = (flags & ShadowInputTextFlags_NoName) != 0;

        float controlOffsetX = GetControlOffsetX();
        float rightMargin = GetRightMargin();

        Vec2 pos = ctx->Cursor;
        Vec2 boxPos;
        float boxWidth;

        if (noName) {
            boxPos = pos;
            boxWidth = std::max(ctx->Style.InputTextMinWidth, ctx->WindowPos.x + ctx->WindowSize.x - rightMargin - boxPos.x);
        }
        else {
            boxPos = { ctx->WindowPos.x + controlOffsetX, pos.y };
            boxWidth = std::max(ctx->Style.InputTextMinWidth, ctx->WindowSize.x - controlOffsetX - rightMargin);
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
            GetWindowDrawList()->AddText({ pos.x, pos.y + ctx->Style.FramePadding.y + (itemHeight - ctx->ItemHeight) * 0.5f }, textColor, display);
        }

        size_t inputId = GetID("##InputFloatText");

        if (ctx->ActiveInputId != inputId) {
            if ((flags & ShadowInputTextFlags_DisplayEmptyRefVal) && std::abs(*v) < ctx->Style.InputFloatEmptyThreshold) {
                ctx->InputBuffers[inputId] = "";
            }
            else {
                ctx->InputBuffers[inputId] = std::vformat(format, std::make_format_args(*v));
            }
        }

        ShadowInputTextFlags effectiveFlags = flags | ShadowInputTextFlags_CharsScientific;

        bool changed = InputTextEx(inputId, boxPos, boxSize, ctx->InputBuffers[inputId], effectiveFlags);
        bool valueChanged = false;

        if (changed && !disabled) {
            std::string& str = ctx->InputBuffers[inputId];
            if (str.empty() && (flags & ShadowInputTextFlags_ParseEmptyRefVal)) {
                *v = 0.0f;
                valueChanged = true;
            }
            else if (!str.empty()) {
                float parsed;
                auto [ptr, ec] = std::from_chars(str.data(), str.data() + str.size(), parsed);
                if (ec == std::errc() && ptr == str.data() + str.size()) {
                    *v = parsed;
                    valueChanged = true;
                }
            }
        }

        if (ctx->ActiveInputId == inputId) {
            ctx->ActiveId = id;
        }

        PopID();
        return valueChanged;
    }

    // 滑块
    inline void Slider(std::string_view name, float* value, float min_val, float max_val, float step = 0.f, ShadowSliderFlags flags = ShadowSliderFlags_None, Vec2 size_arg = { 0.f, 0.f }) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx || !ctx->InActiveTab) return;

        std::string_view display; size_t id; ParseLabel(name, display, id);
        ctx->WidgetCount++;
        PushID(name);

        float itemHeight = size_arg.y > 0.f ? size_arg.y : ctx->ItemHeight;
        bool disabled = IsDisabled();
        bool noText = (flags & ShadowSliderFlags_NoText) != 0;
        bool noRightAlign = (flags & ShadowSliderFlags_NoRightAlign) != 0;

        Vec2 pos = ctx->Cursor;

        float textWidth = 0.f;
        if (!noText && noRightAlign) {
            textWidth = MeasureTextSize(display).x;
        }

        size_t sliderInputId = GetID("##SliderInput");

        int prec = ctx->Style.SliderDefaultPrecision;
        if (step > 0.f) {
            prec = 0;
            float temp = step;
            while (temp < 0.999f && prec < 5) {
                temp *= 10.0f;
                prec++;
            }
        }

        const ShadowFont curFont = !ctx->FontStack.empty() ? ctx->FontStack.back().Font : ctx->DefaultFont;
        const float curFontScale = !ctx->FontStack.empty() ? ctx->FontStack.back().Scale : 1.0f;
        const bool curNoSDF = !ctx->FontStack.empty() ? ctx->FontStack.back().NoSDF : false;
        const SliderInputWidthKey widthKey{
            min_val, max_val, prec, curFont, curFontScale, curNoSDF,
            ctx->Style.FramePadding.x, ctx->Style.SliderInputExtraWidth
        };

        auto it_width = ctx->SliderInputWidthCache.find(sliderInputId);
        auto it_key = ctx->SliderInputWidthKeyCache.find(sliderInputId);
        if (it_width == ctx->SliderInputWidthCache.end() || it_key == ctx->SliderInputWidthKeyCache.end() || it_key->second != widthKey) {
            std::string minStr = std::format("{:.{}f}", min_val, prec);
            std::string maxStr = std::format("{:.{}f}", max_val, prec);
            float wMin = MeasureTextSize(minStr).x;
            float wMax = MeasureTextSize(maxStr).x;
            ctx->SliderInputWidthCache[sliderInputId] = std::max(wMin, wMax) + ctx->Style.FramePadding.x * 2.f + ctx->Style.SliderInputExtraWidth;
            ctx->SliderInputWidthKeyCache[sliderInputId] = widthKey;
        }
        float valBoxWidth = ctx->SliderInputWidthCache[sliderInputId];

        float controlOffsetX = GetControlOffsetX();
        float rightMargin = GetRightMargin();

        Vec2 sliderPos;
        float sliderWidth;

        if (noRightAlign) {
            sliderPos = { pos.x + (noText ? 0.f : textWidth + 10.f), pos.y };
            sliderWidth = std::max(ctx->Style.SliderMinWidth, ctx->WindowPos.x + ctx->WindowSize.x - rightMargin - sliderPos.x - valBoxWidth - ctx->Style.ItemSpacing.x);
        }
        else {
            sliderPos = { ctx->WindowPos.x + controlOffsetX, pos.y };
            sliderWidth = std::max(ctx->Style.SliderMinWidth, ctx->WindowSize.x - controlOffsetX - valBoxWidth - ctx->Style.ItemSpacing.x - rightMargin);
        }

        if (size_arg.x > 0.f) sliderWidth = size_arg.x;

        Vec2 size = { sliderWidth, itemHeight };
        Vec2 valBoxPos = { sliderPos.x + sliderWidth + ctx->Style.ItemSpacing.x, sliderPos.y };
        Vec2 valBoxSize = { valBoxWidth, itemHeight };
        Vec2 min = { std::min(pos.x, sliderPos.x), pos.y };
        Vec2 max = { valBoxPos.x + valBoxSize.x, pos.y + itemHeight };

        ItemSize(min, max);
        if (!ItemAdd(min, max, id, disabled)) {
            PopID();
            return;
        }

        if (ctx->ActiveInputId != sliderInputId) {
            ctx->InputBuffers[sliderInputId] = std::format("{:.{}f}", *value, prec);
        }

        Color textColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);
        if (!noText) {
            GetWindowDrawList()->AddText({ pos.x, pos.y + ctx->Style.FramePadding.y + (itemHeight - ctx->ItemHeight) * 0.5f }, textColor, display);
        }

        bool hovered = !disabled && IsMouseHovering(sliderPos, size);

        if (!disabled && ctx->MouseClicked) {
            if (hovered) {
                ctx->DraggingSliderId = id;
                ctx->ActiveDragWindowId = ctx->CurrentWindow ? ctx->CurrentWindow->Id : 0;
                ctx->FocusedSliderId = id;
                ctx->ActiveId = id;
                ctx->IsDragging = false;
            }
            else if (ctx->FocusedSliderId == id) ctx->FocusedSliderId = 0;
        }

        if (!ctx->MouseDown && ctx->DraggingSliderId == id) ctx->DraggingSliderId = 0;

        if (!disabled && ctx->DraggingSliderId == id) {
            ctx->ActiveId = id;
            float ratio = std::clamp((ctx->MousePos.x - sliderPos.x) / sliderWidth, 0.f, 1.f);
            float newVal = min_val + ratio * (max_val - min_val);
            if (step > 0.f) newVal = std::round(newVal / step) * step;
            *value = std::clamp(newVal, min_val, max_val);
        }

        if (!disabled && ctx->FocusedSliderId == id) {
            if (ctx->KeyPressed[ShadowKey_LeftArrow]) {
                float modifyVal = *value - (step > 0.f ? step : (max_val - min_val) * ctx->Style.SliderKeyboardStepRatio);
                if (step > 0.f) modifyVal = std::round(modifyVal / step) * step;
                *value = std::clamp(modifyVal, min_val, max_val);
            }
            if (ctx->KeyPressed[ShadowKey_RightArrow]) {
                float modifyVal = *value + (step > 0.f ? step : (max_val - min_val) * ctx->Style.SliderKeyboardStepRatio);
                if (step > 0.f) modifyVal = std::round(modifyVal / step) * step;
                *value = std::clamp(modifyVal, min_val, max_val);
            }
        }

        Color bgColor = disabled ? GetColor(GuiCol_ControlDisabled) : (hovered ? GetColor(GuiCol_FrameBgHovered) : GetColor(GuiCol_FrameBg));
        GetWindowDrawList()->AddRectFilled(sliderPos, size, bgColor, ctx->Style.FrameRounding);

        float fillWidth = std::clamp((*value - min_val) / (max_val - min_val), 0.f, 1.f) * sliderWidth;
        Color grabCol = GetColor(GuiCol_SliderGrab);
        GetWindowDrawList()->AddRectFilled(sliderPos, { fillWidth, size.y }, grabCol, ctx->Style.FrameRounding, ShadowDrawFlags_RoundCornersLeft);

        float knobWidth = ctx->Style.SliderKnobWidth;
        float knobX = sliderPos.x + fillWidth - knobWidth * 0.5f;
        knobX = std::clamp(knobX, sliderPos.x, sliderPos.x + sliderWidth - knobWidth);

        if (ctx->FocusedSliderId == id) {
            Color border = GetColor(GuiCol_Border);
            GetWindowDrawList()->AddRect(sliderPos, size, border, ctx->Style.SliderFocusBorderThickness, ctx->Style.FrameRounding);
        }

        Color knobCol = GetColor(GuiCol_SliderKnob);
        GetWindowDrawList()->AddRectFilled({ knobX, sliderPos.y }, { knobWidth, size.y }, knobCol, ctx->Style.GrabRounding);

        bool changed = InputTextEx(sliderInputId, valBoxPos, valBoxSize, ctx->InputBuffers[sliderInputId], ShadowInputTextFlags_CharsDecimal | ShadowInputTextFlags_AlignCenter);

        if (changed && !disabled) {
            const std::string& str = ctx->InputBuffers[sliderInputId];
            float newVal;
            auto [ptr, ec] = std::from_chars(str.data(), str.data() + str.size(), newVal);

            if (ec == std::errc() && ptr == str.data() + str.size()) {
                if (step > 0.f) newVal = std::round(newVal / step) * step;
                *value = std::clamp(newVal, min_val, max_val);
            }
        }

        if (ctx->ActiveInputId == sliderInputId) {
            ctx->ActiveId = id;
        }

        PopID();
    }

    // 下拉框
    inline bool RenderComboPopup(int* current_item, const std::vector<std::string>& items, float boxWidth) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return false;

        bool toggled = false;
        PushStyleVar(GuiStyleVar_WindowPadding, { 0.f, 0.f });

        if (BeginPopup("##ComboPopup", ShadowWindowFlags_NoMove)) {
            float popupWidth = boxWidth > 0.f ? boxWidth : ctx->WindowSize.x;
            for (size_t i = 0; i < items.size(); ++i) {
                Vec2 itemPos = ctx->Cursor;
                bool itemHovered = IsMouseHovering(itemPos, { popupWidth, ctx->ItemHeight });
                bool isCurrentItem = (*current_item == static_cast<int>(i));

                if (itemHovered) {
                    GetWindowDrawList()->AddRectFilled(itemPos, { popupWidth, ctx->ItemHeight }, GetColor(GuiCol_FrameBgHovered), ctx->Style.FrameRounding);
                    if (ctx->MouseClicked) {
                        *current_item = static_cast<int>(i);
                        CloseCurrentPopup();
                        ctx->MouseClicked = false;
                        toggled = true;
                    }
                }
                else if (isCurrentItem) {
                    GetWindowDrawList()->AddRectFilled(itemPos, { popupWidth, ctx->ItemHeight }, GetColor(GuiCol_DropdownActive), ctx->Style.FrameRounding);
                }

                Color textCol = isCurrentItem ? GetColor(GuiCol_TextHighlight) : GetColor(GuiCol_Text);
                GetWindowDrawList()->AddText({ itemPos.x + ctx->Style.FramePadding.x, itemPos.y + ctx->Style.FramePadding.y }, textCol, items[i]);

                SetCursorPosY(GetCursorPosY() + ctx->ItemHeight);
            }
            ctx->LastItemMaxX = ctx->Cursor.x + popupWidth;
            ctx->PopupStack.back().PopupMaxX = ctx->Cursor.x + popupWidth;
        }
        EndPopup();
        PopStyleVar();
        return toggled;
    }

    inline bool Combo(std::string_view name, int* current_item, const std::vector<std::string>& items, ShadowComboFlags flags = ShadowComboFlags_None, Vec2 size_arg = { 0.f, 0.f }) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx || !ctx->InActiveTab) return false;

        std::string_view display; size_t id; ParseLabel(name, display, id);
        ctx->WidgetCount++;
        PushID(name);

        float itemHeight = size_arg.y > 0.f ? size_arg.y : ctx->ItemHeight;
        bool disabled = IsDisabled();
        bool noText = (flags & ShadowComboFlags_NoText) != 0;
        bool noRightAlign = (flags & ShadowComboFlags_NoRightAlign) != 0;
        bool fitText = (flags & ShadowComboFlags_FitText) != 0;

        Vec2 pos = ctx->Cursor;

        float textWidth = 0.f;
        if (!noText && noRightAlign) {
            textWidth = MeasureTextSize(display).x;
        }

        float controlOffsetX = GetControlOffsetX();
        float rightMargin = GetRightMargin();

        float triSize = itemHeight * ctx->Style.ComboArrowSizeRatio;
        std::string_view currentTextView = (*current_item >= 0 && *current_item < static_cast<int>(items.size())) ? std::string_view(items[*current_item]) : std::string_view("Unknown");

        float boxWidth;
        if (size_arg.x > 0.f) {
            boxWidth = size_arg.x;
        }
        else {
            if (fitText) {
                boxWidth = ctx->Style.FramePadding.x + MeasureTextSize(currentTextView).x + ctx->Style.FramePadding.x + triSize + ctx->Style.FramePadding.x;
            }
            else {
                if (noRightAlign) {
                    float startX = ctx->Cursor.x + (noText ? 0.f : textWidth + ctx->Style.LabelSpacing);
                    boxWidth = std::max(ctx->Style.ComboMinWidthNoRightAlign, ctx->WindowPos.x + ctx->WindowSize.x - rightMargin - startX);
                }
                else {
                    boxWidth = std::max(ctx->Style.ComboMinWidth, ctx->WindowSize.x - controlOffsetX - rightMargin);
                }
            }
        }

        Vec2 boxPos;
        if (noRightAlign) {
            boxPos = { pos.x + (noText ? 0.f : textWidth + ctx->Style.LabelSpacing), pos.y };
        }
        else {
            if (fitText) {
                boxPos = { ctx->WindowPos.x + ctx->WindowSize.x - rightMargin - boxWidth, pos.y };
            }
            else {
                boxPos = { ctx->WindowPos.x + controlOffsetX, pos.y };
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
            GetWindowDrawList()->AddText({ pos.x, pos.y + ctx->Style.FramePadding.y + (itemHeight - ctx->ItemHeight) * 0.5f }, textColor, display);
        }

        bool hovered = !disabled && IsMouseHovering(boxPos, boxSize);
        if (hovered && ctx->MouseDown) {
            ctx->ActiveId = id;
        }
        bool toggled = false;

        if (hovered && ctx->MouseClicked) {
            ctx->IsDragging = false;

            if (IsPopupOpen("##ComboPopup")) {
                CloseCurrentPopup();
            }
            else {
                OpenPopup("##ComboPopup");
                SetNextWindowPos({ boxPos.x, boxPos.y + boxSize.y });
                SetNextWindowSize({ boxWidth, items.size() * ctx->ItemHeight });
            }
            ctx->MouseClicked = false;
            toggled = true;
        }

        Color bgColor = disabled ? GetColor(GuiCol_ControlDisabled) : (hovered ? GetColor(GuiCol_FrameBgHovered) : GetColor(GuiCol_FrameBg));
        GetWindowDrawList()->AddRectFilled(boxPos, boxSize, bgColor, ctx->Style.FrameRounding);
        GetWindowDrawList()->AddText({ boxPos.x + ctx->Style.FramePadding.x, boxPos.y + ctx->Style.FramePadding.y + (itemHeight - ctx->ItemHeight) * 0.5f }, textColor, currentTextView);

        Vec2 triPos = { boxPos.x + boxSize.x - ctx->Style.FramePadding.x - triSize, boxPos.y + boxSize.y / 2.f - triSize / 2.f };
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

    // 颜色选择器
    inline void ApplyHexInput(size_t hexId) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        auto it = ctx->InputBuffers.find(hexId);
        if (it == ctx->InputBuffers.end()) return;
        const std::string& hex = it->second;

        if (hex.size() < 6) return;

        uint8_t rgba[4] = { 0, 0, 0, 0 };
        size_t count = std::min(hex.size() / 2, size_t(4));
        for (size_t i = 0; i < count; ++i) {
            uint8_t val = 0;
            auto [ptr, ec] = std::from_chars(hex.data() + i * 2, hex.data() + i * 2 + 2, val, 16);
            if (ec != std::errc() || ptr != hex.data() + i * 2 + 2) {
                return;
            }
            rgba[i] = val;
        }

        *ctx->ColorPickerR = rgba[0] / 255.f;
        *ctx->ColorPickerG = rgba[1] / 255.f;
        *ctx->ColorPickerB = rgba[2] / 255.f;
        if (count == 4 && ctx->ColorPickerA) *ctx->ColorPickerA = rgba[3] / 255.f;

        RGBtoHSV(*ctx->ColorPickerR, *ctx->ColorPickerG, *ctx->ColorPickerB,
            ctx->ColorPickerH, ctx->ColorPickerS, ctx->ColorPickerV);
    }

    inline void RenderColorPickerPopup(float* r, float* g, float* b, float* a) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        PushStyleVar(GuiStyleVar_WindowPadding, { 0.f, 0.f });

        if (BeginPopup("##ColorPickerPopup")) {
            float safePad = CalcRoundedCornerSafePadding(ctx->CurrentWindowRounding);
            float padding = std::max(ctx->Style.CPPadding, safePad);
            float svSize = ctx->Style.CPSVSize;
            float hueWidth = ctx->Style.CPHueWidth;
            float alphaWidth = ctx->Style.CPAlphaWidth;
            float spacing = ctx->Style.CPSpacing;

            float hexBoxHeight = std::max(ctx->Style.ColorPickerHexBoxMinHeight, ctx->ItemHeight + ctx->Style.ColorPickerHexBoxExtraHeight);
            float popupWidth = padding * 2.f + svSize + spacing * 2.f + hueWidth + alphaWidth;
            float popupHeight = padding * 2.f + svSize + spacing + hexBoxHeight;

            Vec2 popupPos = ctx->WindowPos;
            Vec2 svPos = { popupPos.x + padding, popupPos.y + padding };
            Vec2 huePos = { svPos.x + svSize + spacing, svPos.y };
            Vec2 alphaPos = { huePos.x + hueWidth + spacing, svPos.y };
            Vec2 hexPos = { svPos.x, svPos.y + svSize + spacing };
            Vec2 hexSize = { popupWidth - padding * 2.f, hexBoxHeight };

            bool svHovered = IsMouseHovering(svPos, { svSize, svSize });
            bool hueHovered = IsMouseHovering(huePos, { hueWidth, svSize });
            bool alphaHovered = IsMouseHovering(alphaPos, { alphaWidth, svSize });

            if (ctx->MouseDown) {
                if (!ctx->IsDraggingSV && !ctx->IsDraggingHue && !ctx->IsDraggingAlpha) {
                    if (ctx->MouseClicked) {
                        if (svHovered) {
                            ctx->IsDraggingSV = true;
                            ctx->IsDragging = false;
                            ctx->MouseClicked = false;
                        }
                        else if (hueHovered) {
                            ctx->IsDraggingHue = true;
                            ctx->IsDragging = false;
                            ctx->MouseClicked = false;
                        }
                        else if (alphaHovered) {
                            ctx->IsDraggingAlpha = true;
                            ctx->IsDragging = false;
                            ctx->MouseClicked = false;
                        }
                    }
                }

                if (ctx->IsDraggingSV) {
                    ctx->ColorPickerS = std::clamp((ctx->MousePos.x - svPos.x) / svSize, 0.f, 1.f);
                    ctx->ColorPickerV = 1.0f - std::clamp((ctx->MousePos.y - svPos.y) / svSize, 0.f, 1.f);
                    HSVtoRGB(ctx->ColorPickerH, ctx->ColorPickerS, ctx->ColorPickerV, *r, *g, *b);
                }
                else if (ctx->IsDraggingHue) {
                    ctx->ColorPickerH = std::clamp((ctx->MousePos.y - huePos.y) / svSize, 0.f, 1.f);
                    HSVtoRGB(ctx->ColorPickerH, ctx->ColorPickerS, ctx->ColorPickerV, *r, *g, *b);
                }
                else if (ctx->IsDraggingAlpha) {
                    if (a) {
                        *a = 1.0f - std::clamp((ctx->MousePos.y - alphaPos.y) / svSize, 0.f, 1.f);
                    }
                }
            }
            else {
                ctx->IsDraggingSV = false;
                ctx->IsDraggingHue = false;
                ctx->IsDraggingAlpha = false;
            }

            Color cbLight = GetColor(GuiCol_CheckerboardLight);
            Color cbDark = GetColor(GuiCol_CheckerboardDark);
            int checkerSize = ctx->Style.ColorPickerCheckerSize;

            float pickerAlpha = GetColor(GuiCol_ColorPickerLight).a;
            Color shadowCol = GetColor(GuiCol_ColorPickerShadow);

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
            if (ctx->ActiveInputId != hexId) {
                auto toByte = [](float v) noexcept -> uint8_t {
                    if (std::isnan(v)) return 0;
                    return static_cast<uint8_t>(std::round(std::clamp(v, 0.0f, 1.0f) * 255.0f));
                    };
                uint8_t r8 = toByte(*r);
                uint8_t g8 = toByte(*g);
                uint8_t b8 = toByte(*b);
                uint8_t a8 = a ? toByte(*a) : 255;
                ctx->InputBuffers[hexId] = std::format("{:02X}{:02X}{:02X}{:02X}", r8, g8, b8, a8);
            }

            bool hexChanged = InputTextEx(hexId, hexPos, hexSize, ctx->InputBuffers[hexId], ShadowInputTextFlags_CharsHexadecimal | ShadowInputTextFlags_CharsUppercase, true);
            if (hexChanged) {
                ApplyHexInput(hexId);
            }

            // 绘制 SV 选择器的 Cursor
            Vec2 cursorSV = { svPos.x + ctx->ColorPickerS * svSize, svPos.y + (1.f - ctx->ColorPickerV) * svSize };
            float cursorOuterHalf = ctx->Style.ColorPickerCursorSize * 0.5f;
            float cursorInnerHalf = ctx->Style.ColorPickerCursorInnerSize * 0.5f;
            float cursorCenterHalf = ctx->Style.ColorPickerCursorCenterSize * 0.5f;
            GetWindowDrawList()->AddRect({ cursorSV.x - cursorOuterHalf, cursorSV.y - cursorOuterHalf }, { ctx->Style.ColorPickerCursorSize, ctx->Style.ColorPickerCursorSize }, GetColor(GuiCol_ColorPickerDark));
            GetWindowDrawList()->AddRect({ cursorSV.x - cursorInnerHalf, cursorSV.y - cursorInnerHalf }, { ctx->Style.ColorPickerCursorInnerSize, ctx->Style.ColorPickerCursorInnerSize }, GetColor(GuiCol_ColorPickerLight));
            GetWindowDrawList()->AddRectFilled({ cursorSV.x - cursorCenterHalf, cursorSV.y - cursorCenterHalf }, { ctx->Style.ColorPickerCursorCenterSize, ctx->Style.ColorPickerCursorCenterSize }, { *r, *g, *b, pickerAlpha });

            // 绘制 Hue 选择器的 Cursor
            Vec2 cursorHue = { huePos.x - cursorCenterHalf, huePos.y + ctx->ColorPickerH * svSize - cursorCenterHalf };
            GetWindowDrawList()->AddRect(cursorHue, { hueWidth + ctx->Style.ColorPickerCursorCenterSize, ctx->Style.ColorPickerCursorCenterSize }, GetColor(GuiCol_ColorPickerDark));
            GetWindowDrawList()->AddRect({ cursorHue.x + ctx->Style.SliderFocusBorderThickness, cursorHue.y + ctx->Style.SliderFocusBorderThickness }, { hueWidth + ctx->Style.ColorPickerCursorCenterSize - ctx->Style.SliderFocusBorderThickness * 2.f, ctx->Style.ColorPickerCursorCenterSize - ctx->Style.SliderFocusBorderThickness * 2.f }, GetColor(GuiCol_ColorPickerLight));

            if (a) {
                Vec2 cursorAlpha = { alphaPos.x - cursorCenterHalf, alphaPos.y + (1.f - *a) * svSize - cursorCenterHalf };
                GetWindowDrawList()->AddRect(cursorAlpha, { alphaWidth + ctx->Style.ColorPickerCursorCenterSize, ctx->Style.ColorPickerCursorCenterSize }, GetColor(GuiCol_ColorPickerDark));
                GetWindowDrawList()->AddRect({ cursorAlpha.x + ctx->Style.SliderFocusBorderThickness, cursorAlpha.y + ctx->Style.SliderFocusBorderThickness }, { alphaWidth + ctx->Style.ColorPickerCursorCenterSize - ctx->Style.SliderFocusBorderThickness * 2.f, ctx->Style.ColorPickerCursorCenterSize - ctx->Style.SliderFocusBorderThickness * 2.f }, GetColor(GuiCol_ColorPickerLight));
            }

            SetCursorScreenPos({ ctx->Cursor.x, popupPos.y + popupHeight - safePad });
            ctx->LastItemMaxX = popupPos.x + popupWidth - safePad;
            ctx->PopupStack.back().PopupMaxX = popupPos.x + popupWidth - safePad;
        }

        EndPopup();
        PopStyleVar();
    }

    inline void ColorPicker(std::string_view name, float* r, float* g, float* b, float* a, ShadowColorPickerFlags flags = ShadowColorPickerFlags_None, Vec2 size_arg = { 0.f, 0.f }) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx || !ctx->InActiveTab) return;

        std::string_view display; size_t id; ParseLabel(name, display, id);
        ctx->WidgetCount++;
        PushID(name);

        float itemHeight = size_arg.y > 0.f ? size_arg.y : ctx->ItemHeight;
        bool disabled = IsDisabled();
        bool noText = (flags & ShadowColorPickerFlags_NoText) != 0;
        bool noRightAlign = (flags & ShadowColorPickerFlags_NoRightAlign) != 0;

        Vec2 pos = ctx->Cursor;
        Vec2 boxSize = { size_arg.x > 0.f ? size_arg.x : itemHeight, itemHeight };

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
            boxPos = { ctx->WindowPos.x + ctx->WindowSize.x - rightMargin - boxSize.x, pos.y };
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
            GetWindowDrawList()->AddText({ pos.x, pos.y + ctx->Style.FramePadding.y + (itemHeight - ctx->ItemHeight) * 0.5f }, textColor, display);
        }

        bool hovered = !disabled && IsMouseHovering(boxPos, boxSize);

        if (hovered && ctx->MouseDown) {
            ctx->ActiveId = id;
        }

        if (hovered && ctx->MouseClicked) {
            ctx->IsDragging = false;

            if (IsPopupOpen("##ColorPickerPopup")) {
                CloseCurrentPopup();
            }
            else {
                OpenPopup("##ColorPickerPopup");

                ctx->ColorPickerR = r; ctx->ColorPickerG = g; ctx->ColorPickerB = b; ctx->ColorPickerA = a;
                RGBtoHSV(*r, *g, *b, ctx->ColorPickerH, ctx->ColorPickerS, ctx->ColorPickerV);

                float padding = ctx->Style.CPPadding;
                float svSize = ctx->Style.CPSVSize;
                float hueWidth = ctx->Style.CPHueWidth;
                float alphaWidth = ctx->Style.CPAlphaWidth;
                float spacing = ctx->Style.CPSpacing;

                float hexBoxHeight = std::max(ctx->Style.ColorPickerHexBoxMinHeight, ctx->ItemHeight + ctx->Style.ColorPickerHexBoxExtraHeight);
                float popupWidth = padding * 2.f + svSize + spacing * 2.f + hueWidth + alphaWidth;
                float popupHeight = padding * 2.f + svSize + spacing + hexBoxHeight;
                float safePad = CalcRoundedCornerSafePadding(CalcEffectiveRounding(ctx->Style.PopupRounding, { popupWidth, popupHeight }));
                if (safePad > padding) {
                    float extra = (safePad - padding) * 2.f;
                    popupWidth += extra;
                    popupHeight += extra;
                }

                SetNextWindowPos({ boxPos.x + boxSize.x + ctx->Style.ItemSpacing.x, boxPos.y + itemHeight + ctx->Style.PopupHeightExtra });
                SetNextWindowSize({ popupWidth, popupHeight });
            }
            ctx->MouseClicked = false;
        }

        float globalAlpha = GetColor(GuiCol_ColorPickerLight).a;

        Color cbLight = GetColor(GuiCol_CheckerboardLight);
        Color cbDark = GetColor(GuiCol_CheckerboardDark);

        float currentA = a ? *a : 1.0f;
        int checkerSize = ctx->Style.ColorPickerCheckerSize;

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
            GetWindowDrawList()->AddRect(boxPos, boxSize, border, 1.0f, ctx->Style.FrameRounding);
        }

        RenderColorPickerPopup(r, g, b, a);

        PopID();
    }

    inline void ColorPicker(std::string_view name, Color* color, ShadowColorPickerFlags flags = ShadowColorPickerFlags_None, Vec2 size_arg = { 0.f, 0.f }) {
        if (color) {
            ColorPicker(name, &color->r, &color->g, &color->b, &color->a, flags, size_arg);
        }
    }

    // 热键绑定
    inline void RenderHotkeyModePopup(HotkeyMode* hotkey_mode) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        static constexpr std::array<std::string_view, 5> modeStrs = { "None", "Hold On", "Toggle On", "Hold Off", "Always On" };
        PushStyleVar(GuiStyleVar_WindowPadding, { 0.f, 0.f });

        // 限制其拖拽
        if (BeginPopup("##HotkeyModePopup", ShadowWindowFlags_NoMove)) {
            for (size_t i = 0; i < modeStrs.size(); ++i) {
                Vec2 itemPos = ctx->Cursor;
                bool itemHovered = IsMouseHovering(itemPos, { ctx->Style.HotkeyModePopupWidth, ctx->ItemHeight });
                bool isCurrentItem = (*hotkey_mode == static_cast<HotkeyMode>(i));

                if (itemHovered) {
                    GetWindowDrawList()->AddRectFilled(itemPos, { ctx->Style.HotkeyModePopupWidth, ctx->ItemHeight }, GetColor(GuiCol_FrameBgHovered), ctx->Style.FrameRounding);
                    if (ctx->MouseClicked) {
                        *hotkey_mode = static_cast<HotkeyMode>(i);
                        CloseCurrentPopup();
                        ctx->MouseClicked = false;
                    }
                }
                else if (isCurrentItem) {
                    GetWindowDrawList()->AddRectFilled(itemPos, { ctx->Style.HotkeyModePopupWidth, ctx->ItemHeight }, GetColor(GuiCol_DropdownActive), ctx->Style.FrameRounding);
                }

                Color textCol = isCurrentItem ? GetColor(GuiCol_TextHighlight) : GetColor(GuiCol_Text);
                GetWindowDrawList()->AddText({ itemPos.x + ctx->Style.FramePadding.x, itemPos.y + ctx->Style.FramePadding.y }, textCol, modeStrs[i]);

                SetCursorPosY(GetCursorPosY() + ctx->ItemHeight);
            }
            ctx->LastItemMaxX = ctx->Cursor.x + ctx->Style.HotkeyModePopupWidth;
            ctx->PopupStack.back().PopupMaxX = ctx->Cursor.x + ctx->Style.HotkeyModePopupWidth;
        }
        EndPopup();
        PopStyleVar();
    }

    inline bool HotKey(std::string_view name, int* hotkey, ShadowHotkeyFlags flags = ShadowHotkeyFlags_None, Vec2 size_arg = { 0.f, 0.f }) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return false;

        RegisterHotkey(hotkey, nullptr, nullptr);

        if (!ctx->InActiveTab) return false;
        std::string_view display; size_t id; ParseLabel(name, display, id);
        ctx->WidgetCount++;

        float itemHeight = size_arg.y > 0.f ? size_arg.y : ctx->ItemHeight;
        bool disabled = IsDisabled();
        bool noText = (flags & ShadowHotkeyFlags_NoText) != 0;
        bool noRightAlign = (flags & ShadowHotkeyFlags_NoRightAlign) != 0;

        Vec2 pos = ctx->Cursor;
        float textWidth = 0.f;
        if (!noText && noRightAlign) {
            textWidth = MeasureTextSize(display).x;
        }

        bool isAssigning = (ctx->AssigningHotkey == hotkey);
        std::string keyName = isAssigning ? "[Press Key]" : std::format("[{}]", GetKeyName(*hotkey));

        Vec2 btnSize = { size_arg.x > 0.f ? size_arg.x : (MeasureTextSize(keyName).x + ctx->Style.FramePadding.x * 2.f), itemHeight };
        Vec2 btnPos;

        if (noRightAlign) {
            btnPos = { pos.x + (noText ? 0.f : textWidth + ctx->Style.LabelSpacing), pos.y };
        }
        else {
            float rightMargin = GetRightMargin();
            btnPos = { ctx->WindowPos.x + ctx->WindowSize.x - rightMargin - btnSize.x, pos.y };
        }

        Vec2 min = { std::min(pos.x, btnPos.x), pos.y };
        Vec2 max = { btnPos.x + btnSize.x, pos.y + itemHeight };

        ItemSize(min, max);
        if (!ItemAdd(min, max, id, disabled)) {
            return (*hotkey > ShadowKey_None && *hotkey < ShadowKey_COUNT) && ctx->KeyStates[*hotkey];
        }

        Color textColor = disabled ? GetColor(GuiCol_TextDisabled) : GetColor(GuiCol_Text);

        if (!noText) {
            GetWindowDrawList()->AddText({ pos.x, pos.y + ctx->Style.FramePadding.y + (itemHeight - ctx->ItemHeight) * 0.5f }, textColor, display);
        }

        bool btnHovered = !disabled && IsMouseHovering(btnPos, btnSize);
        if (btnHovered && ctx->MouseDown) {
            ctx->ActiveId = id;
        }
        if (btnHovered && ctx->MouseClicked) {
            ctx->IsDragging = false;
            ctx->AssigningHotkey = hotkey;
            ctx->MouseClicked = false;
        }

        Color bgColor = disabled ? GetColor(GuiCol_ControlDisabled) : (btnHovered ? GetColor(GuiCol_ButtonHovered) : GetColor(GuiCol_Button));
        GetWindowDrawList()->AddRectFilled(btnPos, btnSize, bgColor, ctx->Style.FrameRounding);
        GetWindowDrawList()->AddText({ btnPos.x + ctx->Style.FramePadding.x, btnPos.y + ctx->Style.FramePadding.y + (itemHeight - ctx->ItemHeight) * 0.5f }, textColor, keyName);

        return (*hotkey > ShadowKey_None && *hotkey < ShadowKey_COUNT) && ctx->KeyStates[*hotkey];
    }

    inline void HotKey(std::string_view name, int* hotkey, bool* is_active, HotkeyMode* hotkey_mode, ShadowHotkeyFlags flags = ShadowHotkeyFlags_None, Vec2 size_arg = { 0.f, 0.f }) {
        GuiContext* ctx = GetCurrentContext();
        if (!ctx) return;

        RegisterHotkey(hotkey, hotkey_mode, is_active);

        if (!ctx->InActiveTab) return;
        std::string_view display; size_t id; ParseLabel(name, display, id);
        ctx->WidgetCount++;
        PushID(name);

        float itemHeight = size_arg.y > 0.f ? size_arg.y : ctx->ItemHeight;
        bool disabled = IsDisabled();
        bool noText = (flags & ShadowHotkeyFlags_NoText) != 0;
        bool noRightAlign = (flags & ShadowHotkeyFlags_NoRightAlign) != 0;
        bool noStateDisplay = (flags & ShadowHotkeyFlags_NoStateDisplay) != 0;

        Vec2 pos = ctx->Cursor;

        float textWidth = 0.f;
        if (!noText && noRightAlign) {
            textWidth = MeasureTextSize(display).x;
        }

        bool isAssigning = (ctx->AssigningHotkey == hotkey);
        static constexpr std::array<std::string_view, 5> modeStrs = { "None", "Hold On", "Toggle On", "Hold Off", "Always On" };

        std::string keyName = isAssigning ? "[Press Key]" : std::format("[{}]", GetKeyName(*hotkey));
        Vec2 btnSize = { size_arg.x > 0.f ? size_arg.x : (MeasureTextSize(keyName).x + ctx->Style.FramePadding.x * 2.f), itemHeight };

        float dotSize = std::max(ctx->Style.HotkeyDotSizeMin, itemHeight * ctx->Style.HotkeyDotSizeRatio);
        float dotOffset = (itemHeight - dotSize) / 2.f;

        Vec2 btnPos;
        if (noRightAlign) {
            btnPos = { pos.x + (noText ? 0.f : textWidth + ctx->Style.LabelSpacing), pos.y };
        }
        else {
            float rightMargin = GetRightMargin();
            if (noStateDisplay) {
                btnPos = { ctx->WindowPos.x + ctx->WindowSize.x - rightMargin - btnSize.x, pos.y };
            }
            else {
                btnPos = { ctx->WindowPos.x + ctx->WindowSize.x - rightMargin - dotSize - ctx->Style.ItemSpacing.x - btnSize.x, pos.y };
            }
        }

        float maxX = noStateDisplay ? (btnPos.x + btnSize.x) : (btnPos.x + btnSize.x + ctx->Style.ItemSpacing.x + dotSize);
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
            GetWindowDrawList()->AddText({ pos.x, pos.y + ctx->Style.FramePadding.y + (itemHeight - ctx->ItemHeight) * 0.5f }, textColor, display);
        }

        bool btnHovered = !disabled && IsMouseHovering(btnPos, btnSize);
        if (btnHovered && ctx->MouseDown) {
            ctx->ActiveId = id;
        }

        if (btnHovered) {
            if (ctx->MouseClicked) {
                ctx->IsDragging = false;
                ctx->AssigningHotkey = hotkey;
                ctx->MouseClicked = false;
            }
            else if (ctx->RightMouseClicked) {
                ctx->IsDragging = false;

                if (IsPopupOpen("##HotkeyModePopup")) {
                    CloseCurrentPopup();
                }
                else {
                    OpenPopup("##HotkeyModePopup");
                    SetNextWindowPos({ btnPos.x, btnPos.y + btnSize.y });
                    SetNextWindowSize({ ctx->Style.HotkeyModePopupWidth, modeStrs.size() * ctx->ItemHeight });
                }
                ctx->RightMouseClicked = false;
            }
        }

        Color bgColor = disabled ? GetColor(GuiCol_ControlDisabled) : (btnHovered ? GetColor(GuiCol_ButtonHovered) : GetColor(GuiCol_Button));
        GetWindowDrawList()->AddRectFilled(btnPos, btnSize, bgColor, ctx->Style.FrameRounding);
        GetWindowDrawList()->AddText({ btnPos.x + ctx->Style.FramePadding.x, btnPos.y + ctx->Style.FramePadding.y + (itemHeight - ctx->ItemHeight) * 0.5f }, textColor, keyName);

        RenderHotkeyModePopup(hotkey_mode);

        bool validKey = (*hotkey > ShadowKey_None && *hotkey < ShadowKey_COUNT);
        switch (*hotkey_mode) {
        case HotkeyMode::None:      *is_active = false; break;
        case HotkeyMode::HoldOn:    *is_active = validKey && ctx->KeyStates[*hotkey]; break;
        case HotkeyMode::HoldOff:   *is_active = validKey && !ctx->KeyStates[*hotkey]; break;
        case HotkeyMode::ToggleOn:  *is_active = validKey && ctx->HotkeyToggles[*hotkey]; break;
        case HotkeyMode::AlwaysOn:  *is_active = true; break;
        }

        if (!noStateDisplay) {
            Color indicatorColor = GetColor(*is_active ? GuiCol_ActiveIndicator : GuiCol_InactiveIndicator);
            GetWindowDrawList()->AddRectFilled({ btnPos.x + btnSize.x + ctx->Style.ItemSpacing.x, pos.y + dotOffset }, { dotSize, dotSize }, indicatorColor, ctx->Style.FrameRounding);
        }

        PopID();
    }
}