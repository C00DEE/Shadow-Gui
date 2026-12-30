#pragma once

#include "CoreMinimal.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "CanvasItem.h"
#include "Misc/FileHelper.h"
#include "Misc/App.h"
#include "HAL/PlatformFileManager.h"
#include "Framework/Application/SlateApplication.h"
#include "Input/Events.h"
#include "UnrealClient.h"

// 启用 Shadow 的 UE 原生适配分支
#ifndef SHADOW_USE_UE_NATIVE
#define SHADOW_USE_UE_NATIVE
#endif

#include "Shadow_Texture.h"
#include "Shadow.h"
#include "Shadow_Demo.h"

#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <cmath>
#include <deque>

namespace Shadow {
    // 常量配置
    constexpr float NATIVE_MATH_PI = 3.14159265358979323846f;
    constexpr float NATIVE_RAD_TO_DEG = 180.0f / NATIVE_MATH_PI;
    constexpr float NATIVE_TRIANGLE_LINE_EPSILON = 0.5f;
    constexpr float NATIVE_TRIANGLE_INTERPOLATE_EPSILON = 0.001f;

    // CPU 抗锯齿配置常量
    constexpr float NATIVE_AA_FRINGE_SIZE = 1.0f;
    constexpr float NATIVE_AA_HALF_FRINGE_SIZE = 0.5f;
    constexpr float NATIVE_AA_GEOM_EPSILON = 1e-4f;
    constexpr float NATIVE_AA_AXIS_ALIGN_EPSILON = 1e-3f;
    constexpr float NATIVE_AA_COVERAGE_EPSILON = 1e-3f;
    constexpr float NATIVE_AA_FULL_COVERAGE_THRESHOLD = 1.0f - 1e-3f;
    constexpr float NATIVE_AA_TRIANGLE_QUANT_STEP = 1.0f / 32.0f;
    constexpr float NATIVE_AA_LINE_QUANT_STEP = 1.0f / 32.0f;
    constexpr float NATIVE_AA_TRIANGLE_MITER_MIN_DOT = 0.1f;
    constexpr float NATIVE_AA_TRIANGLE_MITER_MAX_LIMIT = 2.5f;
    constexpr float NATIVE_AA_THICKNESS_HALF_RATIO = 0.5f;
    constexpr int NATIVE_AA_MAX_CLIP_POLY_VERTS = 12;

    // 后端全局状态与缓存池
    inline UCanvas* s_NativeCurrentCanvas = nullptr;
    inline double s_NativeRealTimeSeconds = 0.0;
    inline double s_NativeDeltaTime = 0.0;

    inline TWeakObjectPtr<UWorld> s_NativeCachedWorld = nullptr;
    inline std::unordered_map<const void*, TWeakObjectPtr<UTexture2D>> s_NativeBufferTextureCache;
    inline std::unordered_map<std::wstring, TWeakObjectPtr<UTexture2D>> s_NativeFileTextureCache;

    inline std::unordered_set<std::wstring> s_NativePermanentPathPool;
    inline std::unordered_map<std::wstring, TWeakObjectPtr<UFont>> s_NativeFileFontCache;
    inline std::unordered_map<const void*, TWeakObjectPtr<UFont>> s_NativeBufferFontCache;
    inline std::deque<FTypefaceEntry> s_NativePermanentTypefaceEntries;
    inline std::unordered_map<UFont*, int32_t> s_NativeFontOriginalSizes;

    constexpr float NATIVE_DEFAULT_GAMMA = 1.0f;
    constexpr float NATIVE_MIN_GAMMA_DIFF = 0.0001f;

    // 基础辅助函数
    inline UWorld* Native_GetReadyWorld() {
        if (!s_NativeCurrentCanvas) {
            return nullptr;
        }

        UWorld* CurrentWorld = s_NativeCurrentCanvas->GetWorld();
        if (!CurrentWorld) {
            if (GEngine) {
                CurrentWorld = GEngine->GetCurrentPlayWorld();
            }
        }

        if (CurrentWorld && CurrentWorld != s_NativeCachedWorld.Get()) {
            s_NativeCachedWorld = CurrentWorld;
            s_NativeBufferTextureCache.clear();
            s_NativeFileTextureCache.clear();
        }

        return CurrentWorld;
    }

    inline const wchar_t* Native_GetPermanentPathPtr(const std::wstring& Path) {
        auto Pair = s_NativePermanentPathPool.insert(Path);
        return Pair.first->c_str();
    }

    inline UFont* Native_CreatePermanentRuntimeFont() {
        UClass* FontClass = UFont::StaticClass();
        if (!FontClass) {
            return nullptr;
        }

        UObject* Outer = GetTransientPackage();
        if (!Outer) {
            return nullptr;
        }

        UFont* NewFont = NewObject<UFont>(Outer, FontClass, NAME_None, RF_Transient | RF_Public);
        if (NewFont) {
            NewFont->AddToRoot();
        }
        return NewFont;
    }

    struct ScopedNativeFontScale {
        UFont* Font = nullptr;
        int32_t OriginalSize = 0;
        bool NoSDF = false;
        float CalculatedScale = 1.0f;

        ScopedNativeFontScale(UFont* InFont, float InFontScale = 1.0f, bool InNoSDF = false) {
            if (!InFont) return;
            Font = InFont;
            NoSDF = InNoSDF;

            auto it = s_NativeFontOriginalSizes.find(Font);
            if (it == s_NativeFontOriginalSizes.end()) {
                OriginalSize = Font->LegacyFontSize;
                s_NativeFontOriginalSizes[Font] = OriginalSize;
            }
            else {
                OriginalSize = it->second;
            }

            const auto& Style = Shadow::GetStyle();
            int32_t BaseSize = OriginalSize > 0 ? OriginalSize : static_cast<int32_t>(Style.FallbackFontSize);
            float FinalScale = InFontScale * Style.FontScaleDpi;

            if (NoSDF) {
                if (Font->LegacyFontSize != static_cast<int32_t>(Style.NoSDFFontBaseSize)) {
                    Font->LegacyFontSize = static_cast<int32_t>(Style.NoSDFFontBaseSize);
                }
                float DesiredSize = std::clamp(static_cast<float>(BaseSize) * FinalScale, Style.FontSizeMin, Style.FontSizeMax);
                CalculatedScale = DesiredSize / Style.NoSDFFontBaseSize;
            }
            else {
                int32_t TargetSize = std::clamp(static_cast<int32_t>(BaseSize * FinalScale), static_cast<int32_t>(Style.FontSizeMin), static_cast<int32_t>(Style.FontSizeMax));
                Font->LegacyFontSize = TargetSize;
                CalculatedScale = 1.0f;
            }
        }

        ~ScopedNativeFontScale() {
            if (Font && !NoSDF) {
                Font->LegacyFontSize = OriginalSize;
            }
        }
    };

    // 资源加载回调实现
    inline ShadowTexture Native_LoadTextureFromBuffer(const unsigned char* BufferData, size_t BufferSize) {
        if (!BufferData || BufferSize == 0) {
            return ShadowTexture{};
        }

        UWorld* World = Native_GetReadyWorld();
        if (!World) {
            return ShadowTexture{};
        }

        auto It = s_NativeBufferTextureCache.find(BufferData);
        if (It != s_NativeBufferTextureCache.end() && It->second.IsValid()) {
            return ShadowTexture{ It->second.Get() };
        }

        TArray<uint8> RawBuffer;
        RawBuffer.Append(BufferData, static_cast<int32>(BufferSize));

        UTexture2D* LoadedTexture = UKismetRenderingLibrary::ImportBufferAsTexture2D(World, RawBuffer);
        if (LoadedTexture) {
            LoadedTexture->AddToRoot();
            LoadedTexture->NeverStream = true;
            LoadedTexture->LODGroup = TEXTUREGROUP_UI;
            LoadedTexture->UpdateResource();

            s_NativeBufferTextureCache[BufferData] = LoadedTexture;
        }

        return ShadowTexture{ LoadedTexture };
    }

    inline ShadowTexture Native_LoadTextureFromFile(const wchar_t* FilePath) {
        if (!FilePath) {
            return ShadowTexture{};
        }

        UWorld* World = Native_GetReadyWorld();
        if (!World) {
            return ShadowTexture{};
        }

        auto It = s_NativeFileTextureCache.find(FilePath);
        if (It != s_NativeFileTextureCache.end() && It->second.IsValid()) {
            return ShadowTexture{ It->second.Get() };
        }

        FString PathStr(FilePath);
        UTexture2D* LoadedTexture = UKismetRenderingLibrary::ImportFileAsTexture2D(World, PathStr);
        if (LoadedTexture) {
            LoadedTexture->AddToRoot();
            LoadedTexture->NeverStream = true;
            LoadedTexture->LODGroup = TEXTUREGROUP_UI;
            LoadedTexture->UpdateResource();

            s_NativeFileTextureCache[FilePath] = LoadedTexture;
        }

        return ShadowTexture{ LoadedTexture };
    }

    inline ShadowFont Native_LoadFontFromFile(const wchar_t* FilePath, int32_t FontSize = DEFAULT_FONT_SIZE) {
        if (!FilePath) {
            return ShadowFont{};
        }

        auto It = s_NativeFileFontCache.find(FilePath);
        if (It != s_NativeFileFontCache.end() && It->second.IsValid()) {
            return ShadowFont{ It->second.Get() };
        }

        UFont* NewFont = Native_CreatePermanentRuntimeFont();
        if (!NewFont) {
            return ShadowFont{};
        }

        NewFont->FontCacheType = EFontCacheType::Runtime;
        if (FontSize >= MIN_VALID_FONT_SIZE) {
            NewFont->LegacyFontSize = FontSize;
        }

        const wchar_t* SafePathPtr = Native_GetPermanentPathPtr(FilePath);

        FTypefaceEntry& Entry = s_NativePermanentTypefaceEntries.emplace_back();
        Entry.Name = NAME_None;
        Entry.Font = FFontData(FString(SafePathPtr), EFontHinting::Default, EFontLoadingPolicy::LazyLoad);

        NewFont->CompositeFont.DefaultTypeface.Fonts.Add(Entry);

        s_NativeFileFontCache[FilePath] = NewFont;
        return ShadowFont{ NewFont };
    }

    inline ShadowFont Native_LoadFontFromBuffer(const unsigned char* BufferData, size_t BufferSize, int32_t FontSize = DEFAULT_FONT_SIZE) {
        if (!BufferData || BufferSize == 0) {
            return ShadowFont{};
        }

        auto It = s_NativeBufferFontCache.find(BufferData);
        if (It != s_NativeBufferFontCache.end() && It->second.IsValid()) {
            return ShadowFont{ It->second.Get() };
        }

        FString TempDir = FPaths::ProjectSavedDir() / TEXT("TempFonts");
        IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
        if (!PlatformFile.DirectoryExists(*TempDir)) {
            PlatformFile.CreateDirectoryTree(*TempDir);
        }

        FString TempFilePath = TempDir / FString::Printf(TEXT("native_font_%p.ttf"), BufferData);

        if (!PlatformFile.FileExists(*TempFilePath)) {
            TArray<uint8> FontData;
            FontData.Append(BufferData, static_cast<int32>(BufferSize));
            FFileHelper::SaveArrayToFile(FontData, *TempFilePath);
        }

        ShadowFont LoadedFont = Native_LoadFontFromFile(*TempFilePath, FontSize);
        if (LoadedFont) {
            s_NativeBufferFontCache[BufferData] = static_cast<UFont*>(LoadedFont.NativePtr);
        }

        return LoadedFont;
    }

    inline Vec2 Native_MeasureText(ShadowFont shadowFont, float fontScale, bool noSDF, std::string_view text) {
        UFont* Font = static_cast<UFont*>(shadowFont.NativePtr);
        if (!s_NativeCurrentCanvas || !Font || text.empty()) {
            return { 0.f, 0.f };
        }

        ScopedNativeFontScale FontGuard(Font, fontScale, noSDF);
        FVector2D Scale{ FontGuard.CalculatedScale, FontGuard.CalculatedScale };

        FUTF8ToTCHAR Conv(text.data(), static_cast<int32>(text.size()));
        FString Str(Conv.Length(), Conv.Get());
        FVector2D OutSize = s_NativeCurrentCanvas->K2_TextSize(Font, Str, Scale);
        return { static_cast<float>(OutSize.X), static_cast<float>(OutSize.Y) };
    }

    inline UTexture2D* Native_GetCircleTexture(float radius) {
        if (radius <= 0.0f) return nullptr;
        float diameter = radius * 2.0f;
        if (diameter <= 16.0f) {
            return static_cast<UTexture2D*>(Native_LoadTextureFromBuffer(Shadow_Texture::CircleFilled_16, sizeof(Shadow_Texture::CircleFilled_16)).NativePtr);
        }
        else if (diameter <= 32.0f) {
            return static_cast<UTexture2D*>(Native_LoadTextureFromBuffer(Shadow_Texture::CircleFilled_32, sizeof(Shadow_Texture::CircleFilled_32)).NativePtr);
        }
        else if (diameter <= 64.0f) {
            return static_cast<UTexture2D*>(Native_LoadTextureFromBuffer(Shadow_Texture::CircleFilled_64, sizeof(Shadow_Texture::CircleFilled_64)).NativePtr);
        }
        else if (diameter <= 128.0f) {
            return static_cast<UTexture2D*>(Native_LoadTextureFromBuffer(Shadow_Texture::CircleFilled_128, sizeof(Shadow_Texture::CircleFilled_128)).NativePtr);
        }
        else if (diameter <= 256.0f) {
            return static_cast<UTexture2D*>(Native_LoadTextureFromBuffer(Shadow_Texture::CircleFilled_256, sizeof(Shadow_Texture::CircleFilled_256)).NativePtr);
        }
        else if (diameter <= 512.0f) {
            return static_cast<UTexture2D*>(Native_LoadTextureFromBuffer(Shadow_Texture::CircleFilled_512, sizeof(Shadow_Texture::CircleFilled_512)).NativePtr);
        }
        else {
            return static_cast<UTexture2D*>(Native_LoadTextureFromBuffer(Shadow_Texture::CircleFilled_1024, sizeof(Shadow_Texture::CircleFilled_1024)).NativePtr);
        }
    }

    // 按覆盖率缩放颜色 Alpha
    inline Color Native_ScaleColorAlpha(Color color, float coverage) {
        Color out = color;
        out.a *= std::clamp(coverage, 0.0f, 1.0f);
        return out;
    }

    // 使用覆盖率直接发射无纹理纯色矩形
    inline void Native_DrawAACoverageRect(float x, float y, float w, float h, Color color, float coverage, bool clipEnabled, Vec2 clipMin, Vec2 clipMax) {
        if (!s_NativeCurrentCanvas || w <= 0.0f || h <= 0.0f || coverage <= NATIVE_AA_COVERAGE_EPSILON) return;
        UTexture* Tex = s_NativeCurrentCanvas->DefaultTexture;
        if (!Tex) return;

        Color drawCol = (coverage >= NATIVE_AA_FULL_COVERAGE_THRESHOLD) ? color : Native_ScaleColorAlpha(color, coverage);
        if (drawCol.a <= NATIVE_AA_COVERAGE_EPSILON) return;

        if (clipEnabled) {
            if (x + w <= clipMin.x || x >= clipMax.x || y + h <= clipMin.y || y >= clipMax.y) return;
            if (x < clipMin.x) { w -= (clipMin.x - x); x = clipMin.x; }
            if (y < clipMin.y) { h -= (clipMin.y - y); y = clipMin.y; }
            if (x + w > clipMax.x) w = clipMax.x - x;
            if (y + h > clipMax.y) h = clipMax.y - y;
            if (w <= 0.0f || h <= 0.0f) return;
        }

        FLinearColor UEColor{ drawCol.r, drawCol.g, drawCol.b, drawCol.a };
        FVector2D UEPos{ x, y };
        FVector2D UESize{ w, h };

        s_NativeCurrentCanvas->K2_DrawTexture(
            Tex, UEPos, UESize,
            FVector2D{ 0.0f, 0.0f }, FVector2D{ 1.0f, 1.0f },
            UEColor, BLEND_Translucent, 0.0f, FVector2D{ 0.0f, 0.0f }
        );
    }

    // 将逐行收集的全覆盖水平跨度按最大面积合并为二维矩形后统一发射，消除 1px 高条带接缝并降低 DrawCall
    template <typename EmitRectFn>
    inline void Native_EmitCoalescedSolidRects(
        std::vector<std::vector<std::pair<int, int>>>& rowSpans,
        int startY,
        EmitRectFn&& emitRect)
    {
        const int rowCount = static_cast<int>(rowSpans.size());
        if (rowCount <= 0) return;

        std::vector<int> matchedIdx(static_cast<size_t>(rowCount), -1);

        for (int r0 = 0; r0 < rowCount; ++r0) {
            while (!rowSpans[static_cast<size_t>(r0)].empty()) {
                const auto seed = rowSpans[static_cast<size_t>(r0)].front();
                int curX0 = seed.first;
                int curX1 = seed.second;
                if (curX1 <= curX0) {
                    rowSpans[static_cast<size_t>(r0)].erase(rowSpans[static_cast<size_t>(r0)].begin());
                    continue;
                }

                int bestX0 = curX0;
                int bestX1 = curX1;
                int bestR1 = r0 + 1;
                int bestArea = curX1 - curX0;
                matchedIdx[static_cast<size_t>(r0)] = 0;

                for (int r = r0 + 1; r < rowCount; ++r) {
                    const auto& spans = rowSpans[static_cast<size_t>(r)];
                    int bestOverlap = 0;
                    int bestIdx = -1;
                    int nextX0 = curX0;
                    int nextX1 = curX1;

                    for (int sIdx = 0; sIdx < static_cast<int>(spans.size()); ++sIdx) {
                        const int ix0 = spans[static_cast<size_t>(sIdx)].first;
                        const int ix1 = spans[static_cast<size_t>(sIdx)].second;
                        if (ix1 <= curX0) continue;
                        if (ix0 >= curX1) break;
                        const int ovX0 = std::max(curX0, ix0);
                        const int ovX1 = std::min(curX1, ix1);
                        const int ov = ovX1 - ovX0;
                        if (ov > bestOverlap) {
                            bestOverlap = ov;
                            bestIdx = sIdx;
                            nextX0 = ovX0;
                            nextX1 = ovX1;
                        }
                    }

                    if (bestIdx < 0 || bestOverlap <= 0) {
                        break;
                    }

                    curX0 = nextX0;
                    curX1 = nextX1;
                    matchedIdx[static_cast<size_t>(r)] = bestIdx;

                    const int area = (curX1 - curX0) * (r - r0 + 1);
                    if (area >= bestArea) {
                        bestArea = area;
                        bestX0 = curX0;
                        bestX1 = curX1;
                        bestR1 = r + 1;
                    }

                    if ((curX1 - curX0) * (rowCount - r0) <= bestArea) {
                        break;
                    }
                }

                emitRect(
                    static_cast<float>(bestX0),
                    static_cast<float>(startY + r0),
                    static_cast<float>(bestX1 - bestX0),
                    static_cast<float>(bestR1 - r0)
                );

                for (int r = r0; r < bestR1; ++r) {
                    auto& spans = rowSpans[static_cast<size_t>(r)];
                    const int sIdx = matchedIdx[static_cast<size_t>(r)];
                    const int a = spans[static_cast<size_t>(sIdx)].first;
                    const int b = spans[static_cast<size_t>(sIdx)].second;

                    if (a == bestX0 && b == bestX1) {
                        spans.erase(spans.begin() + sIdx);
                    }
                    else if (a == bestX0) {
                        spans[static_cast<size_t>(sIdx)].first = bestX1;
                    }
                    else if (b == bestX1) {
                        spans[static_cast<size_t>(sIdx)].second = bestX0;
                    }
                    else {
                        spans[static_cast<size_t>(sIdx)].second = bestX0;
                        spans.insert(spans.begin() + sIdx + 1, { bestX1, b });
                    }
                }
            }
        }
    }

    // 水平/垂直无旋转直线（支持子像素位置与 <1px 线宽抗锯齿，整像素对齐时仅 1 次调用）
    inline void Native_DrawAxisAlignedLineAA(bool isHorizontal, float startAxis, float endAxis, float fixedCenter, float thickness, Color color, bool clipEnabled, Vec2 clipMin, Vec2 clipMax) {
        if (thickness <= 0.0f) return;
        if (startAxis > endAxis) std::swap(startAxis, endAxis);
        float len = endAxis - startAxis;
        if (len <= NATIVE_AA_GEOM_EPSILON) return;

        float halfThick = thickness * NATIVE_AA_THICKNESS_HALF_RATIO;
        float fringeExtent = (thickness >= NATIVE_AA_FRINGE_SIZE) ? (halfThick + NATIVE_AA_HALF_FRINGE_SIZE) : NATIVE_AA_FRINGE_SIZE;

        int perpStart = static_cast<int>(std::floor(fixedCenter - fringeExtent));
        int perpEnd = static_cast<int>(std::ceil(fixedCenter + fringeExtent));

        if (clipEnabled) {
            if (isHorizontal) {
                startAxis = std::max(startAxis, clipMin.x);
                endAxis = std::min(endAxis, clipMax.x);
                perpStart = std::max(perpStart, static_cast<int>(std::floor(clipMin.y)));
                perpEnd = std::min(perpEnd, static_cast<int>(std::ceil(clipMax.y)));
            }
            else {
                startAxis = std::max(startAxis, clipMin.y);
                endAxis = std::min(endAxis, clipMax.y);
                perpStart = std::max(perpStart, static_cast<int>(std::floor(clipMin.x)));
                perpEnd = std::min(perpEnd, static_cast<int>(std::ceil(clipMax.x)));
            }
            len = endAxis - startAxis;
            if (len <= 0.0f || perpStart >= perpEnd) return;
        }

        int coreStart = perpEnd;
        int coreEnd = perpStart;

        for (int p = perpStart; p < perpEnd; ++p) {
            float dPerp = std::abs((static_cast<float>(p) + 0.5f) - fixedCenter);
            float cov = (thickness >= NATIVE_AA_FRINGE_SIZE)
                ? std::clamp(halfThick + NATIVE_AA_HALF_FRINGE_SIZE - dPerp, 0.0f, 1.0f)
                : (std::clamp(NATIVE_AA_FRINGE_SIZE - dPerp, 0.0f, 1.0f) * (thickness / NATIVE_AA_FRINGE_SIZE));

            if (cov >= NATIVE_AA_FULL_COVERAGE_THRESHOLD) {
                coreStart = std::min(coreStart, p);
                coreEnd = std::max(coreEnd, p + 1);
            }
            else if (cov > NATIVE_AA_COVERAGE_EPSILON) {
                if (isHorizontal) {
                    Native_DrawAACoverageRect(startAxis, static_cast<float>(p), len, 1.0f, color, cov, clipEnabled, clipMin, clipMax);
                }
                else {
                    Native_DrawAACoverageRect(static_cast<float>(p), startAxis, 1.0f, len, color, cov, clipEnabled, clipMin, clipMax);
                }
            }
        }

        if (coreStart < coreEnd) {
            float coreSpan = static_cast<float>(coreEnd - coreStart);
            if (isHorizontal) {
                Native_DrawAACoverageRect(startAxis, static_cast<float>(coreStart), len, coreSpan, color, 1.0f, clipEnabled, clipMin, clipMax);
            }
            else {
                Native_DrawAACoverageRect(static_cast<float>(coreStart), startAxis, coreSpan, len, color, 1.0f, clipEnabled, clipMin, clipMax);
            }
        }
    }

    // 圆角象限圆环解析抗锯齿光栅化（彻底消除圆弧分段棱角与接缝叠色）
    inline void Native_DrawCornerArcAA(Vec2 center, float radius, float thickness, Color color, int xMin, int xMax, int yMin, int yMax, bool clipEnabled, Vec2 clipMin, Vec2 clipMax) {
        if (radius <= 0.0f || thickness <= 0.0f) return;

        if (clipEnabled) {
            xMin = std::max(xMin, static_cast<int>(std::floor(clipMin.x)));
            xMax = std::min(xMax, static_cast<int>(std::ceil(clipMax.x)));
            yMin = std::max(yMin, static_cast<int>(std::floor(clipMin.y)));
            yMax = std::min(yMax, static_cast<int>(std::ceil(clipMax.y)));
        }
        if (xMin >= xMax || yMin >= yMax) return;

        float halfThick = thickness * NATIVE_AA_THICKNESS_HALF_RATIO;
        bool thinStroke = (thickness < NATIVE_AA_FRINGE_SIZE);
        float alphaScale = thinStroke ? (thickness / NATIVE_AA_FRINGE_SIZE) : 1.0f;

        for (int y = yMin; y < yMax; ++y) {
            float dy = (static_cast<float>(y) + 0.5f) - center.y;
            float dy2 = dy * dy;

            int runStart = xMin;
            float runCov = 0.0f;
            bool hasRun = false;

            for (int x = xMin; x < xMax; ++x) {
                float dx = (static_cast<float>(x) + 0.5f) - center.x;
                float d = std::sqrt(dx * dx + dy2);

                float cov = 0.0f;
                if (thinStroke) {
                    cov = std::clamp(NATIVE_AA_FRINGE_SIZE - std::abs(d - radius), 0.0f, 1.0f) * alphaScale;
                }
                else {
                    float dOut = (radius + halfThick) - d;
                    float dIn = d - (radius - halfThick);
                    float signedDist = (radius > halfThick) ? std::min(dOut, dIn) : dOut;
                    cov = std::clamp(signedDist + NATIVE_AA_HALF_FRINGE_SIZE, 0.0f, 1.0f);
                }

                if (cov <= NATIVE_AA_COVERAGE_EPSILON) cov = 0.0f;
                else if (cov >= NATIVE_AA_FULL_COVERAGE_THRESHOLD) cov = 1.0f;

                if (hasRun) {
                    bool runFull = (runCov >= NATIVE_AA_FULL_COVERAGE_THRESHOLD);
                    bool curFull = (cov >= NATIVE_AA_FULL_COVERAGE_THRESHOLD);
                    bool bothFull = (runFull && curFull);
                    bool closeCov = (!runFull && !curFull && cov > 0.0f && std::abs(cov - runCov) <= NATIVE_AA_LINE_QUANT_STEP);
                    if (bothFull || closeCov) {
                        continue;
                    }
                    Native_DrawAACoverageRect(static_cast<float>(runStart), static_cast<float>(y), static_cast<float>(x - runStart), 1.0f, color, runCov, clipEnabled, clipMin, clipMax);
                    hasRun = false;
                }

                if (cov > 0.0f) {
                    runStart = x;
                    runCov = cov;
                    hasRun = true;
                }
            }

            if (hasRun) {
                Native_DrawAACoverageRect(static_cast<float>(runStart), static_cast<float>(y), static_cast<float>(xMax - runStart), 1.0f, color, runCov, clipEnabled, clipMin, clipMax);
            }
        }
    }

    // 凸多边形单半平面裁剪（用于扫描带像素精确覆盖面积求解）
    inline int Native_ClipConvexPolyAgainstAxisHalfPlane(const Vec2* inPts, int inCount, Vec2* outPts, int axis, bool keepGreater, float planeVal) {
        if (inCount < 3) return 0;
        int outCount = 0;

        auto Coord = [axis](const Vec2& pt) -> float {
            return (axis == 0) ? pt.x : pt.y;
            };
        auto IsInside = [keepGreater, planeVal](float val) -> bool {
            return keepGreater ? (val >= planeVal) : (val <= planeVal);
            };

        Vec2 prev = inPts[inCount - 1];
        float prevVal = Coord(prev);
        bool prevIn = IsInside(prevVal);

        for (int i = 0; i < inCount; ++i) {
            Vec2 curr = inPts[i];
            float currVal = Coord(curr);
            bool currIn = IsInside(currVal);

            if (currIn != prevIn) {
                float denom = currVal - prevVal;
                float t = (std::abs(denom) > NATIVE_AA_GEOM_EPSILON) ? ((planeVal - prevVal) / denom) : 0.0f;
                t = std::clamp(t, 0.0f, 1.0f);
                if (outCount < NATIVE_AA_MAX_CLIP_POLY_VERTS) {
                    outPts[outCount++] = { prev.x + t * (curr.x - prev.x), prev.y + t * (curr.y - prev.y) };
                }
            }
            if (currIn && outCount < NATIVE_AA_MAX_CLIP_POLY_VERTS) {
                outPts[outCount++] = curr;
            }

            prev = curr;
            prevVal = currVal;
            prevIn = currIn;
        }
        return outCount;
    }

    inline float Native_ComputeConvexPolyArea(const Vec2* pts, int count) {
        if (count < 3) return 0.0f;
        float sum = 0.0f;
        for (int i = 0; i < count; ++i) {
            int next = (i + 1 == count) ? 0 : (i + 1);
            sum += pts[i].x * pts[next].y - pts[next].x * pts[i].y;
        }
        return std::abs(sum) * 0.5f;
    }

    // 计算凸多边形与水平线 y = lineY 相交的 X 区间 [outMinX, outMaxX]
    inline bool Native_IntersectConvexPolyHorizontalLine(const Vec2* pts, int count, float lineY, float& outMinX, float& outMaxX) {
        if (count < 3) return false;
        bool found = false;
        float minX = 0.0f;
        float maxX = 0.0f;

        for (int i = 0; i < count; ++i) {
            const Vec2& a = pts[i];
            const Vec2& b = pts[(i + 1 == count) ? 0 : (i + 1)];
            if ((a.y <= lineY && b.y >= lineY) || (b.y <= lineY && a.y >= lineY)) {
                float dy = b.y - a.y;
                if (std::abs(dy) <= NATIVE_AA_GEOM_EPSILON) {
                    if (!found) {
                        minX = std::min(a.x, b.x);
                        maxX = std::max(a.x, b.x);
                        found = true;
                    }
                    else {
                        minX = std::min(minX, std::min(a.x, b.x));
                        maxX = std::max(maxX, std::max(a.x, b.x));
                    }
                }
                else {
                    float t = std::clamp((lineY - a.y) / dy, 0.0f, 1.0f);
                    float ix = a.x + t * (b.x - a.x);
                    if (!found) {
                        minX = maxX = ix;
                        found = true;
                    }
                    else {
                        minX = std::min(minX, ix);
                        maxX = std::max(maxX, ix);
                    }
                }
            }
        }
        if (found) {
            outMinX = minX;
            outMaxX = maxX;
        }
        return found;
    }

    // 计算某行裁剪后的凸多边形在单位像素列 [px, px + 1] 内的精确覆盖面积
    inline float Native_ComputeRowPolyPixelCoverage(const Vec2* rowPts, int rowCount, int px) {
        if (rowCount < 3) return 0.0f;
        Vec2 bufA[NATIVE_AA_MAX_CLIP_POLY_VERTS]{};
        Vec2 bufB[NATIVE_AA_MAX_CLIP_POLY_VERTS]{};
        int cA = Native_ClipConvexPolyAgainstAxisHalfPlane(rowPts, rowCount, bufA, 0, true, static_cast<float>(px));
        if (cA < 3) return 0.0f;
        int cB = Native_ClipConvexPolyAgainstAxisHalfPlane(bufA, cA, bufB, 0, false, static_cast<float>(px + 1));
        if (cB < 3) return 0.0f;
        return std::clamp(Native_ComputeConvexPolyArea(bufB, cB), 0.0f, 1.0f);
    }

    // 构建三角形外扩（Bevel 限幅）凸包，以及内心等距内缩内孔
    inline void Native_BuildTriangleStrokePolygons(
        Vec2 p1, Vec2 p2, Vec2 p3, float halfThick,
        Vec2* outOuterPoly, int& outOuterCount,
        Vec2* outInnerTri, bool& outHasInner)
    {
        outOuterCount = 0;
        outHasInner = false;

        const Vec2 pts[3] = { p1, p2, p3 };
        Vec2 edges[3] = {
            { p2.x - p1.x, p2.y - p1.y },
            { p3.x - p2.x, p3.y - p2.y },
            { p1.x - p3.x, p1.y - p3.y }
        };

        float lens[3] = {
            std::sqrt(edges[0].x * edges[0].x + edges[0].y * edges[0].y),
            std::sqrt(edges[1].x * edges[1].x + edges[1].y * edges[1].y),
            std::sqrt(edges[2].x * edges[2].x + edges[2].y * edges[2].y)
        };
        if (lens[0] <= NATIVE_AA_GEOM_EPSILON || lens[1] <= NATIVE_AA_GEOM_EPSILON || lens[2] <= NATIVE_AA_GEOM_EPSILON) return;

        float cross = edges[0].x * edges[1].y - edges[0].y * edges[1].x;
        float area2 = std::abs(cross);
        float perimeter = lens[0] + lens[1] + lens[2];
        if (area2 <= NATIVE_AA_GEOM_EPSILON || perimeter <= NATIVE_AA_GEOM_EPSILON) return;

        float sign = (cross > 0.0f) ? 1.0f : -1.0f;
        Vec2 unitEdges[3]{};
        Vec2 outNormals[3]{};
        for (int i = 0; i < 3; ++i) {
            unitEdges[i] = { edges[i].x / lens[i], edges[i].y / lens[i] };
            outNormals[i] = { sign * unitEdges[i].y, -sign * unitEdges[i].x };
        }

        float miterLimitDist = halfThick * NATIVE_AA_TRIANGLE_MITER_MAX_LIMIT;
        for (int i = 0; i < 3; ++i) {
            int prev = (i == 0) ? 2 : (i - 1);
            float nx = outNormals[prev].x + outNormals[i].x;
            float ny = outNormals[prev].y + outNormals[i].y;
            float nlen = std::sqrt(nx * nx + ny * ny);
            if (nlen <= NATIVE_AA_GEOM_EPSILON) {
                outOuterPoly[outOuterCount++] = { pts[i].x + outNormals[prev].x * halfThick, pts[i].y + outNormals[prev].y * halfThick };
                outOuterPoly[outOuterCount++] = { pts[i].x + outNormals[i].x * halfThick, pts[i].y + outNormals[i].y * halfThick };
                continue;
            }
            nx /= nlen;
            ny /= nlen;

            float dot = nx * outNormals[i].x + ny * outNormals[i].y;
            if (dot > NATIVE_AA_TRIANGLE_MITER_MIN_DOT && (1.0f / dot) <= NATIVE_AA_TRIANGLE_MITER_MAX_LIMIT) {
                float miterDist = halfThick / dot;
                outOuterPoly[outOuterCount++] = { pts[i].x + nx * miterDist, pts[i].y + ny * miterDist };
            }
            else {
                // 超尖锐顶角采用连续 Bevel 切角，避免长尖刺与凹角
                float projPrev = unitEdges[prev].x * nx + unitEdges[prev].y * ny;
                float projCurr = unitEdges[i].x * nx + unitEdges[i].y * ny;
                if (projPrev > NATIVE_AA_GEOM_EPSILON && projCurr < -NATIVE_AA_GEOM_EPSILON) {
                    float tPrev = (miterLimitDist - halfThick * dot) / projPrev;
                    float sCurr = (miterLimitDist - halfThick * dot) / projCurr;
                    outOuterPoly[outOuterCount++] = {
                        pts[i].x + outNormals[prev].x * halfThick + unitEdges[prev].x * tPrev,
                        pts[i].y + outNormals[prev].y * halfThick + unitEdges[prev].y * tPrev
                    };
                    outOuterPoly[outOuterCount++] = {
                        pts[i].x + outNormals[i].x * halfThick + unitEdges[i].x * sCurr,
                        pts[i].y + outNormals[i].y * halfThick + unitEdges[i].y * sCurr
                    };
                }
                else {
                    outOuterPoly[outOuterCount++] = { pts[i].x + outNormals[prev].x * halfThick, pts[i].y + outNormals[prev].y * halfThick };
                    outOuterPoly[outOuterCount++] = { pts[i].x + outNormals[i].x * halfThick, pts[i].y + outNormals[i].y * halfThick };
                }
            }
        }

        float inradius = area2 / perimeter;
        if (inradius > halfThick + NATIVE_AA_GEOM_EPSILON) {
            outHasInner = true;
            Vec2 incenter{
                (lens[1] * p1.x + lens[2] * p2.x + lens[0] * p3.x) / perimeter,
                (lens[1] * p1.y + lens[2] * p2.y + lens[0] * p3.y) / perimeter
            };
            float k = (inradius - halfThick) / inradius;
            outInnerTri[0] = { incenter.x + k * (p1.x - incenter.x), incenter.y + k * (p1.y - incenter.y) };
            outInnerTri[1] = { incenter.x + k * (p2.x - incenter.x), incenter.y + k * (p2.y - incenter.y) };
            outInnerTri[2] = { incenter.x + k * (p3.x - incenter.x), incenter.y + k * (p3.y - incenter.y) };
        }
    }

    // 凸多边形（可选镂空内三角）解析抗锯齿扫描带光栅化
    inline void Native_DrawConvexPolyWithOptionalHoleAA(
        const Vec2* outerPoly, int outerCount,
        const Vec2* innerTri, bool hasInner,
        Color color, float alphaScale,
        bool clipEnabled, Vec2 clipMin, Vec2 clipMax)
    {
        if (outerCount < 3 || alphaScale <= NATIVE_AA_COVERAGE_EPSILON) return;

        float minY = outerPoly[0].y;
        float maxY = outerPoly[0].y;
        for (int i = 1; i < outerCount; ++i) {
            minY = std::min(minY, outerPoly[i].y);
            maxY = std::max(maxY, outerPoly[i].y);
        }

        int startY = static_cast<int>(std::floor(minY));
        int endY = static_cast<int>(std::ceil(maxY));
        if (clipEnabled) {
            startY = std::max(startY, static_cast<int>(std::floor(clipMin.y)));
            endY = std::min(endY, static_cast<int>(std::ceil(clipMax.y)));
        }
        if (startY >= endY) return;

        std::vector<std::vector<std::pair<int, int>>> solidRowSpans(static_cast<size_t>(endY - startY));

        auto AddSolidSpan = [&](int yRow, int rxStart, int rxEnd) {
            if (rxStart >= rxEnd) return;
            auto& spans = solidRowSpans[static_cast<size_t>(yRow - startY)];
            if (!spans.empty() && spans.back().second == rxStart) {
                spans.back().second = rxEnd;
            }
            else {
                spans.emplace_back(rxStart, rxEnd);
            }
            };

        for (int y = startY; y < endY; ++y) {
            float yTop = static_cast<float>(y);
            float yBot = static_cast<float>(y + 1);

            Vec2 outerTmp[NATIVE_AA_MAX_CLIP_POLY_VERTS]{};
            Vec2 outerRow[NATIVE_AA_MAX_CLIP_POLY_VERTS]{};
            int c1 = Native_ClipConvexPolyAgainstAxisHalfPlane(outerPoly, outerCount, outerTmp, 1, true, yTop);
            if (c1 < 3) continue;
            int outerRowCount = Native_ClipConvexPolyAgainstAxisHalfPlane(outerTmp, c1, outerRow, 1, false, yBot);
            if (outerRowCount < 3) continue;

            float rowMinX = outerRow[0].x;
            float rowMaxX = outerRow[0].x;
            for (int i = 1; i < outerRowCount; ++i) {
                rowMinX = std::min(rowMinX, outerRow[i].x);
                rowMaxX = std::max(rowMaxX, outerRow[i].x);
            }

            int xStart = static_cast<int>(std::floor(rowMinX));
            int xEnd = static_cast<int>(std::ceil(rowMaxX));
            if (clipEnabled) {
                xStart = std::max(xStart, static_cast<int>(std::floor(clipMin.x)));
                xEnd = std::min(xEnd, static_cast<int>(std::ceil(clipMax.x)));
            }
            if (xStart >= xEnd) continue;

            // 计算外包络在当前行垂直全覆盖区间 [outerCoreStart, outerCoreEnd)
            float oTopL = 0.0f, oTopR = 0.0f, oBotL = 0.0f, oBotR = 0.0f;
            int outerCoreStart = xEnd;
            int outerCoreEnd = xStart;
            if (Native_IntersectConvexPolyHorizontalLine(outerPoly, outerCount, yTop, oTopL, oTopR) &&
                Native_IntersectConvexPolyHorizontalLine(outerPoly, outerCount, yBot, oBotL, oBotR)) {
                int cL = static_cast<int>(std::ceil(std::max(oTopL, oBotL)));
                int cR = static_cast<int>(std::floor(std::min(oTopR, oBotR)));
                if (cL < cR) {
                    outerCoreStart = std::clamp(cL, xStart, xEnd);
                    outerCoreEnd = std::clamp(cR, xStart, xEnd);
                }
            }

            // 计算内孔三角形在当前行的裁剪多边形与全空区间 [innerCoreStart, innerCoreEnd)
            Vec2 innerRow[NATIVE_AA_MAX_CLIP_POLY_VERTS]{};
            int innerRowCount = 0;
            int innerMinPx = xEnd;
            int innerMaxPx = xStart;
            int innerCoreStart = xEnd;
            int innerCoreEnd = xStart;

            if (hasInner) {
                Vec2 innerTmp[NATIVE_AA_MAX_CLIP_POLY_VERTS]{};
                int ic1 = Native_ClipConvexPolyAgainstAxisHalfPlane(innerTri, 3, innerTmp, 1, true, yTop);
                if (ic1 >= 3) {
                    innerRowCount = Native_ClipConvexPolyAgainstAxisHalfPlane(innerTmp, ic1, innerRow, 1, false, yBot);
                }
                if (innerRowCount >= 3) {
                    float iMinX = innerRow[0].x;
                    float iMaxX = innerRow[0].x;
                    for (int i = 1; i < innerRowCount; ++i) {
                        iMinX = std::min(iMinX, innerRow[i].x);
                        iMaxX = std::max(iMaxX, innerRow[i].x);
                    }
                    innerMinPx = std::clamp(static_cast<int>(std::floor(iMinX)), xStart, xEnd);
                    innerMaxPx = std::clamp(static_cast<int>(std::ceil(iMaxX)), xStart, xEnd);

                    float iTopL = 0.0f, iTopR = 0.0f, iBotL = 0.0f, iBotR = 0.0f;
                    if (Native_IntersectConvexPolyHorizontalLine(innerTri, 3, yTop, iTopL, iTopR) &&
                        Native_IntersectConvexPolyHorizontalLine(innerTri, 3, yBot, iBotL, iBotR)) {
                        int icL = static_cast<int>(std::ceil(std::max(iTopL, iBotL)));
                        int icR = static_cast<int>(std::floor(std::min(iTopR, iBotR)));
                        if (icL < icR) {
                            innerCoreStart = std::clamp(icL, xStart, xEnd);
                            innerCoreEnd = std::clamp(icR, xStart, xEnd);
                        }
                    }
                }
            }

            // 按水平区间发射边缘 AA 跨度（合并相近透明度像素）
            auto EmitFringeRange = [&](int rxStart, int rxEnd) {
                if (rxStart >= rxEnd) return;
                int runStart = rxStart;
                float runRawCov = 0.0f;
                bool hasRun = false;

                for (int px = rxStart; px < rxEnd; ++px) {
                    float oArea = (px >= outerCoreStart && px < outerCoreEnd)
                        ? 1.0f
                        : Native_ComputeRowPolyPixelCoverage(outerRow, outerRowCount, px);
                    float iArea = 0.0f;
                    if (innerRowCount >= 3 && px >= innerMinPx && px < innerMaxPx) {
                        iArea = (px >= innerCoreStart && px < innerCoreEnd)
                            ? 1.0f
                            : Native_ComputeRowPolyPixelCoverage(innerRow, innerRowCount, px);
                    }

                    float rawCov = std::clamp(oArea - iArea, 0.0f, 1.0f);
                    if (rawCov <= NATIVE_AA_COVERAGE_EPSILON) rawCov = 0.0f;
                    else if (rawCov >= NATIVE_AA_FULL_COVERAGE_THRESHOLD) rawCov = 1.0f;

                    if (hasRun) {
                        bool runFull = (runRawCov >= NATIVE_AA_FULL_COVERAGE_THRESHOLD);
                        bool curFull = (rawCov >= NATIVE_AA_FULL_COVERAGE_THRESHOLD);
                        bool bothFull = (runFull && curFull);
                        bool closeCov = (!runFull && !curFull && rawCov > 0.0f && std::abs(rawCov - runRawCov) <= NATIVE_AA_TRIANGLE_QUANT_STEP);
                        if (bothFull || closeCov) {
                            continue;
                        }
                        if (runFull) {
                            AddSolidSpan(y, runStart, px);
                        }
                        else {
                            Native_DrawAACoverageRect(static_cast<float>(runStart), yTop, static_cast<float>(px - runStart), 1.0f, color, runRawCov * alphaScale, clipEnabled, clipMin, clipMax);
                        }
                        hasRun = false;
                    }

                    if (rawCov > 0.0f) {
                        runStart = px;
                        runRawCov = rawCov;
                        hasRun = true;
                    }
                }

                if (hasRun) {
                    if (runRawCov >= NATIVE_AA_FULL_COVERAGE_THRESHOLD) {
                        AddSolidSpan(y, runStart, rxEnd);
                    }
                    else {
                        Native_DrawAACoverageRect(static_cast<float>(runStart), yTop, static_cast<float>(rxEnd - runStart), 1.0f, color, runRawCov * alphaScale, clipEnabled, clipMin, clipMax);
                    }
                }
                };

            if (outerCoreStart < outerCoreEnd) {
                EmitFringeRange(xStart, outerCoreStart);

                if (innerRowCount < 3 || innerMaxPx <= outerCoreStart || innerMinPx >= outerCoreEnd) {
                    AddSolidSpan(y, outerCoreStart, outerCoreEnd);
                }
                else {
                    int solidLeftEnd = std::min(outerCoreEnd, innerMinPx);
                    if (outerCoreStart < solidLeftEnd) {
                        AddSolidSpan(y, outerCoreStart, solidLeftEnd);
                    }

                    int holeL = std::max(outerCoreStart, innerMinPx);
                    int holeR = std::min(outerCoreEnd, innerMaxPx);
                    if (innerCoreStart < innerCoreEnd) {
                        int skipL = std::max(holeL, innerCoreStart);
                        int skipR = std::min(holeR, innerCoreEnd);
                        EmitFringeRange(holeL, std::min(holeR, skipL));
                        // [skipL, skipR) 处于内外均 100% 覆盖的空心区（coverage = 0），直接 O(1) 跳过
                        EmitFringeRange(std::max(holeL, skipR), holeR);
                    }
                    else {
                        EmitFringeRange(holeL, holeR);
                    }

                    int solidRightStart = std::max(outerCoreStart, innerMaxPx);
                    if (solidRightStart < outerCoreEnd) {
                        AddSolidSpan(y, solidRightStart, outerCoreEnd);
                    }
                }

                EmitFringeRange(outerCoreEnd, xEnd);
            }
            else {
                EmitFringeRange(xStart, xEnd);
            }
        }

        Native_EmitCoalescedSolidRects(solidRowSpans, startY, [&](float x, float y, float w, float h) {
            Native_DrawAACoverageRect(x, y, w, h, color, alphaScale, clipEnabled, clipMin, clipMax);
            });
    }

    // 渲染图元底层实现
    inline void Native_DrawLine(Vec2 start, Vec2 end, Color color, float thickness, bool clipEnabled, Vec2 clipMin, Vec2 clipMax, UTexture* texture = nullptr) {
        if (!s_NativeCurrentCanvas || thickness <= 0.0f) return;

        // 自定义纹理线段保持原有的旋转贴图拉伸渲染路径
        if (texture != nullptr) {
            if (clipEnabled) {
                float dx = end.x - start.x;
                float dy = end.y - start.y;
                float t0 = 0.0f, t1 = 1.0f;

                auto ClipTest = [](float p, float q, float& InT0, float& InT1) -> bool {
                    if (p == 0.0f) {
                        return q >= 0.0f;
                    }
                    float r = q / p;
                    if (p < 0.0f) {
                        if (r > InT1) return false;
                        if (r > InT0) InT0 = r;
                    }
                    else {
                        if (r < InT0) return false;
                        if (r < InT1) InT1 = r;
                    }
                    return true;
                    };

                if (!ClipTest(-dx, start.x - clipMin.x, t0, t1)) return;
                if (!ClipTest(dx, clipMax.x - start.x, t0, t1)) return;
                if (!ClipTest(-dy, start.y - clipMin.y, t0, t1)) return;
                if (!ClipTest(dy, clipMax.y - start.y, t0, t1)) return;

                if (t1 < 1.0f) {
                    end.x = start.x + t1 * dx;
                    end.y = start.y + t1 * dy;
                }
                if (t0 > 0.0f) {
                    start.x += t0 * dx;
                    start.y += t0 * dy;
                }
            }

            float dx = end.x - start.x;
            float dy = end.y - start.y;
            float Length = std::sqrt(dx * dx + dy * dy);
            if (Length <= 0.0f) return;

            float Angle = std::atan2(dy, dx) * NATIVE_RAD_TO_DEG;

            FVector2D UEPos{ static_cast<float>(start.x), static_cast<float>(start.y) };
            FVector2D UESize{ static_cast<float>(Length), static_cast<float>(thickness) };
            FLinearColor UEColor{ color.r, color.g, color.b, color.a };

            s_NativeCurrentCanvas->K2_DrawTexture(
                texture,
                UEPos, UESize,
                FVector2D{ 0.0f, 0.0f }, FVector2D{ 1.0f, 1.0f },
                UEColor, BLEND_Translucent,
                Angle, FVector2D{ 0.0f, 0.5f }
            );
            return;
        }

        if (!s_NativeCurrentCanvas->DefaultTexture) return;

        float dx = end.x - start.x;
        float dy = end.y - start.y;
        float len = std::sqrt(dx * dx + dy * dy);
        if (len <= NATIVE_AA_GEOM_EPSILON) return;

        // 水平/垂直直线快速路径
        if (std::abs(dy) <= NATIVE_AA_AXIS_ALIGN_EPSILON) {
            Native_DrawAxisAlignedLineAA(true, start.x, end.x, (start.y + end.y) * NATIVE_AA_THICKNESS_HALF_RATIO, thickness, color, clipEnabled, clipMin, clipMax);
            return;
        }
        if (std::abs(dx) <= NATIVE_AA_AXIS_ALIGN_EPSILON) {
            Native_DrawAxisAlignedLineAA(false, start.y, end.y, (start.x + end.x) * NATIVE_AA_THICKNESS_HALF_RATIO, thickness, color, clipEnabled, clipMin, clipMax);
            return;
        }

        // 先对可视段按带裕量的裁剪矩形做 Liang-Barsky 裁剪，保持原始端点供距离计算
        Vec2 visStart = start;
        Vec2 visEnd = end;
        float halfWidth = thickness * NATIVE_AA_THICKNESS_HALF_RATIO;
        float outerDist = (thickness >= NATIVE_AA_FRINGE_SIZE) ? (halfWidth + NATIVE_AA_HALF_FRINGE_SIZE) : NATIVE_AA_FRINGE_SIZE;
        float margin = outerDist + NATIVE_AA_HALF_FRINGE_SIZE;

        if (clipEnabled) {
            float t0 = 0.0f, t1 = 1.0f;
            auto ClipTestMargin = [](float p, float q, float& InT0, float& InT1) -> bool {
                if (p == 0.0f) return q >= 0.0f;
                float r = q / p;
                if (p < 0.0f) {
                    if (r > InT1) return false;
                    if (r > InT0) InT0 = r;
                }
                else {
                    if (r < InT0) return false;
                    if (r < InT1) InT1 = r;
                }
                return true;
                };

            if (!ClipTestMargin(-dx, start.x - (clipMin.x - margin), t0, t1)) return;
            if (!ClipTestMargin(dx, (clipMax.x + margin) - start.x, t0, t1)) return;
            if (!ClipTestMargin(-dy, start.y - (clipMin.y - margin), t0, t1)) return;
            if (!ClipTestMargin(dy, (clipMax.y + margin) - start.y, t0, t1)) return;

            if (t1 < 1.0f) {
                visEnd.x = start.x + t1 * dx;
                visEnd.y = start.y + t1 * dy;
            }
            if (t0 > 0.0f) {
                visStart.x = start.x + t0 * dx;
                visStart.y = start.y + t0 * dy;
            }
        }

        float tx = dx / len;
        float ty = dy / len;
        float nx = -ty;
        float ny = tx;
        bool thinLine = (thickness < NATIVE_AA_FRINGE_SIZE);
        float thinAlphaScale = thinLine ? (thickness / NATIVE_AA_FRINGE_SIZE) : 1.0f;

        if (std::abs(dx) >= std::abs(dy)) {
            int xStart = static_cast<int>(std::floor(std::min(visStart.x, visEnd.x) - margin));
            int xEnd = static_cast<int>(std::ceil(std::max(visStart.x, visEnd.x) + margin));
            if (clipEnabled) {
                xStart = std::max(xStart, static_cast<int>(std::floor(clipMin.x)));
                xEnd = std::min(xEnd, static_cast<int>(std::ceil(clipMax.x)));
            }
            if (xStart >= xEnd) return;

            float yReach = outerDist / std::abs(tx) + NATIVE_AA_FRINGE_SIZE;
            for (int x = xStart; x < xEnd; ++x) {
                float px = static_cast<float>(x) + 0.5f;
                float tProj = std::clamp((px - start.x) / dx, 0.0f, 1.0f);
                float yApprox = start.y + tProj * dy;

                int yStart = static_cast<int>(std::floor(yApprox - yReach));
                int yEnd = static_cast<int>(std::ceil(yApprox + yReach));
                if (clipEnabled) {
                    yStart = std::max(yStart, static_cast<int>(std::floor(clipMin.y)));
                    yEnd = std::min(yEnd, static_cast<int>(std::ceil(clipMax.y)));
                }
                if (yStart >= yEnd) continue;

                int runStart = yStart;
                float runCov = 0.0f;
                bool hasRun = false;

                for (int y = yStart; y < yEnd; ++y) {
                    float rx = px - start.x;
                    float ry = (static_cast<float>(y) + 0.5f) - start.y;

                    float dPerp = std::abs(rx * nx + ry * ny);
                    float cov = 0.0f;
                    if (dPerp < outerDist) {
                        float dPara = rx * tx + ry * ty;
                        float capDist = std::max(-dPara, dPara - len);
                        if (capDist < NATIVE_AA_HALF_FRINGE_SIZE) {
                            float perpCov = thinLine
                                ? (std::clamp(NATIVE_AA_FRINGE_SIZE - dPerp, 0.0f, 1.0f) * thinAlphaScale)
                                : std::clamp(halfWidth + NATIVE_AA_HALF_FRINGE_SIZE - dPerp, 0.0f, 1.0f);
                            float capCov = std::clamp(NATIVE_AA_HALF_FRINGE_SIZE - capDist, 0.0f, 1.0f);
                            cov = perpCov * capCov;
                        }
                    }

                    if (cov <= NATIVE_AA_COVERAGE_EPSILON) cov = 0.0f;
                    else if (cov >= NATIVE_AA_FULL_COVERAGE_THRESHOLD) cov = 1.0f;

                    if (hasRun) {
                        bool runFull = (runCov >= NATIVE_AA_FULL_COVERAGE_THRESHOLD);
                        bool curFull = (cov >= NATIVE_AA_FULL_COVERAGE_THRESHOLD);
                        bool bothFull = (runFull && curFull);
                        bool closeCov = (!runFull && !curFull && cov > 0.0f && std::abs(cov - runCov) <= NATIVE_AA_LINE_QUANT_STEP);
                        if (bothFull || closeCov) {
                            continue;
                        }
                        Native_DrawAACoverageRect(static_cast<float>(x), static_cast<float>(runStart), 1.0f, static_cast<float>(y - runStart), color, runCov, clipEnabled, clipMin, clipMax);
                        hasRun = false;
                    }

                    if (cov > 0.0f) {
                        runStart = y;
                        runCov = cov;
                        hasRun = true;
                    }
                }

                if (hasRun) {
                    Native_DrawAACoverageRect(static_cast<float>(x), static_cast<float>(runStart), 1.0f, static_cast<float>(yEnd - runStart), color, runCov, clipEnabled, clipMin, clipMax);
                }
            }
        }
        else {
            int yStart = static_cast<int>(std::floor(std::min(visStart.y, visEnd.y) - margin));
            int yEnd = static_cast<int>(std::ceil(std::max(visStart.y, visEnd.y) + margin));
            if (clipEnabled) {
                yStart = std::max(yStart, static_cast<int>(std::floor(clipMin.y)));
                yEnd = std::min(yEnd, static_cast<int>(std::ceil(clipMax.y)));
            }
            if (yStart >= yEnd) return;

            float xReach = outerDist / std::abs(ty) + NATIVE_AA_FRINGE_SIZE;
            for (int y = yStart; y < yEnd; ++y) {
                float py = static_cast<float>(y) + 0.5f;
                float tProj = std::clamp((py - start.y) / dy, 0.0f, 1.0f);
                float xApprox = start.x + tProj * dx;

                int xStart = static_cast<int>(std::floor(xApprox - xReach));
                int xEnd = static_cast<int>(std::ceil(xApprox + xReach));
                if (clipEnabled) {
                    xStart = std::max(xStart, static_cast<int>(std::floor(clipMin.x)));
                    xEnd = std::min(xEnd, static_cast<int>(std::ceil(clipMax.x)));
                }
                if (xStart >= xEnd) continue;

                int runStart = xStart;
                float runCov = 0.0f;
                bool hasRun = false;

                for (int x = xStart; x < xEnd; ++x) {
                    float rx = (static_cast<float>(x) + 0.5f) - start.x;
                    float ry = py - start.y;

                    float dPerp = std::abs(rx * nx + ry * ny);
                    float cov = 0.0f;
                    if (dPerp < outerDist) {
                        float dPara = rx * tx + ry * ty;
                        float capDist = std::max(-dPara, dPara - len);
                        if (capDist < NATIVE_AA_HALF_FRINGE_SIZE) {
                            float perpCov = thinLine
                                ? (std::clamp(NATIVE_AA_FRINGE_SIZE - dPerp, 0.0f, 1.0f) * thinAlphaScale)
                                : std::clamp(halfWidth + NATIVE_AA_HALF_FRINGE_SIZE - dPerp, 0.0f, 1.0f);
                            float capCov = std::clamp(NATIVE_AA_HALF_FRINGE_SIZE - capDist, 0.0f, 1.0f);
                            cov = perpCov * capCov;
                        }
                    }

                    if (cov <= NATIVE_AA_COVERAGE_EPSILON) cov = 0.0f;
                    else if (cov >= NATIVE_AA_FULL_COVERAGE_THRESHOLD) cov = 1.0f;

                    if (hasRun) {
                        bool runFull = (runCov >= NATIVE_AA_FULL_COVERAGE_THRESHOLD);
                        bool curFull = (cov >= NATIVE_AA_FULL_COVERAGE_THRESHOLD);
                        bool bothFull = (runFull && curFull);
                        bool closeCov = (!runFull && !curFull && cov > 0.0f && std::abs(cov - runCov) <= NATIVE_AA_LINE_QUANT_STEP);
                        if (bothFull || closeCov) {
                            continue;
                        }
                        Native_DrawAACoverageRect(static_cast<float>(runStart), static_cast<float>(y), static_cast<float>(x - runStart), 1.0f, color, runCov, clipEnabled, clipMin, clipMax);
                        hasRun = false;
                    }

                    if (cov > 0.0f) {
                        runStart = x;
                        runCov = cov;
                        hasRun = true;
                    }
                }

                if (hasRun) {
                    Native_DrawAACoverageRect(static_cast<float>(runStart), static_cast<float>(y), static_cast<float>(xEnd - runStart), 1.0f, color, runCov, clipEnabled, clipMin, clipMax);
                }
            }
        }
    }

    inline void Native_DrawPolyline(
        const std::vector<Vec2>& points,
        const std::vector<Color>& colors,
        Color uniformColor,
        float thickness,
        bool closed,
        bool clipEnabled,
        Vec2 clipMin,
        Vec2 clipMax,
        float gamma,
        UTexture* texture = nullptr)
    {
        if (!s_NativeCurrentCanvas || points.size() < 2 || thickness <= 0.0f) {
            return;
        }

        const size_t n = points.size();
        const bool isClosed = closed && (n > 2);
        const size_t segCount = isClosed ? n : (n - 1);
        const bool hasPerVertexColor = (colors.size() == n);

        if (texture != nullptr) {
            for (size_t i = 0; i < segCount; ++i) {
                const size_t j = (i + 1) % n;
                Color segCol = uniformColor;
                if (hasPerVertexColor) {
                    const Color c0 = Native_ApplyGamma(colors[i], gamma);
                    const Color c1 = Native_ApplyGamma(colors[j], gamma);
                    segCol = {
                        (c0.r + c1.r) * 0.5f,
                        (c0.g + c1.g) * 0.5f,
                        (c0.b + c1.b) * 0.5f,
                        (c0.a + c1.a) * 0.5f
                    };
                }
                Native_DrawLine(points[i], points[j], segCol, thickness, clipEnabled, clipMin, clipMax, texture);
            }
            return;
        }

        if (!s_NativeCurrentCanvas->DefaultTexture) {
            return;
        }

        const float halfThick = thickness * NATIVE_AA_THICKNESS_HALF_RATIO;
        const bool thinLine = (thickness < NATIVE_AA_FRINGE_SIZE);
        const float thinAlphaScale = thinLine ? (thickness / NATIVE_AA_FRINGE_SIZE) : 1.0f;
        const float outerDist = thinLine ? NATIVE_AA_FRINGE_SIZE : (halfThick + NATIVE_AA_HALF_FRINGE_SIZE);
        const float outerDistSq = outerDist * outerDist;
        const float margin = outerDist + NATIVE_AA_HALF_FRINGE_SIZE;

        float bbMinX = points[0].x;
        float bbMaxX = points[0].x;
        float bbMinY = points[0].y;
        float bbMaxY = points[0].y;
        for (size_t i = 1; i < n; ++i) {
            bbMinX = std::min(bbMinX, points[i].x);
            bbMaxX = std::max(bbMaxX, points[i].x);
            bbMinY = std::min(bbMinY, points[i].y);
            bbMaxY = std::max(bbMaxY, points[i].y);
        }

        int startX = static_cast<int>(std::floor(bbMinX - margin));
        int endX = static_cast<int>(std::ceil(bbMaxX + margin));
        int startY = static_cast<int>(std::floor(bbMinY - margin));
        int endY = static_cast<int>(std::ceil(bbMaxY + margin));

        if (s_NativeCurrentCanvas->SizeX > 0 && s_NativeCurrentCanvas->SizeY > 0) {
            startX = std::max(startX, 0);
            startY = std::max(startY, 0);
            endX = std::min(endX, static_cast<int>(s_NativeCurrentCanvas->SizeX));
            endY = std::min(endY, static_cast<int>(s_NativeCurrentCanvas->SizeY));
        }

        if (clipEnabled) {
            startX = std::max(startX, static_cast<int>(std::floor(clipMin.x)));
            startY = std::max(startY, static_cast<int>(std::floor(clipMin.y)));
            endX = std::min(endX, static_cast<int>(std::ceil(clipMax.x)));
            endY = std::min(endY, static_cast<int>(std::ceil(clipMax.y)));
        }

        if (startX >= endX || startY >= endY) {
            return;
        }

        struct NativePolySeg {
            Vec2 p0;
            float dx;
            float dy;
            float invLenSq;
            Color c0;
            Color c1;
            int minX;
            int maxX;
        };

        std::vector<NativePolySeg> segs;
        segs.reserve(segCount);

        const int rowCount = endY - startY;
        std::vector<std::vector<uint32_t>> rowBuckets(static_cast<size_t>(rowCount));

        for (size_t i = 0; i < segCount; ++i) {
            const size_t j = (i + 1) % n;
            const Vec2& p0 = points[i];
            const Vec2& p1 = points[j];
            const float dx = p1.x - p0.x;
            const float dy = p1.y - p0.y;
            const float lenSq = dx * dx + dy * dy;
            if (lenSq <= NATIVE_AA_GEOM_EPSILON * NATIVE_AA_GEOM_EPSILON) {
                continue;
            }

            const int sMinX = std::max(startX, static_cast<int>(std::floor(std::min(p0.x, p1.x) - margin)));
            const int sMaxX = std::min(endX, static_cast<int>(std::ceil(std::max(p0.x, p1.x) + margin)));
            const int sMinY = std::max(startY, static_cast<int>(std::floor(std::min(p0.y, p1.y) - margin)));
            const int sMaxY = std::min(endY, static_cast<int>(std::ceil(std::max(p0.y, p1.y) + margin)));
            if (sMinX >= sMaxX || sMinY >= sMaxY) {
                continue;
            }

            const uint32_t segIdx = static_cast<uint32_t>(segs.size());
            Color c0 = uniformColor;
            Color c1 = uniformColor;
            if (hasPerVertexColor) {
                c0 = Native_ApplyGamma(colors[i], gamma);
                c1 = Native_ApplyGamma(colors[j], gamma);
            }
            segs.push_back({ p0, dx, dy, 1.0f / lenSq, c0, c1, sMinX, sMaxX });

            for (int y = sMinY; y < sMaxY; ++y) {
                rowBuckets[static_cast<size_t>(y - startY)].push_back(segIdx);
            }
        }

        if (segs.empty()) {
            return;
        }

        std::vector<float> rowBestDistSq;
        std::vector<Color> rowColors;

        for (int y = startY; y < endY; ++y) {
            const auto& bucket = rowBuckets[static_cast<size_t>(y - startY)];
            if (bucket.empty()) {
                continue;
            }

            int rowMinX = endX;
            int rowMaxX = startX;
            for (uint32_t segIdx : bucket) {
                rowMinX = std::min(rowMinX, segs[segIdx].minX);
                rowMaxX = std::max(rowMaxX, segs[segIdx].maxX);
            }
            if (rowMinX >= rowMaxX) {
                continue;
            }

            const int rowWidth = rowMaxX - rowMinX;
            rowBestDistSq.assign(static_cast<size_t>(rowWidth), outerDistSq);
            if (hasPerVertexColor) {
                rowColors.assign(static_cast<size_t>(rowWidth), uniformColor);
            }

            const float py = static_cast<float>(y) + 0.5f;
            for (uint32_t segIdx : bucket) {
                const NativePolySeg& seg = segs[segIdx];
                for (int x = seg.minX; x < seg.maxX; ++x) {
                    const float px = static_cast<float>(x) + 0.5f;
                    const float rx = px - seg.p0.x;
                    const float ry = py - seg.p0.y;
                    const float t = std::clamp((rx * seg.dx + ry * seg.dy) * seg.invLenSq, 0.0f, 1.0f);
                    const float qx = rx - t * seg.dx;
                    const float qy = ry - t * seg.dy;
                    const float distSq = qx * qx + qy * qy;
                    const size_t localIdx = static_cast<size_t>(x - rowMinX);
                    if (distSq < rowBestDistSq[localIdx]) {
                        rowBestDistSq[localIdx] = distSq;
                        if (hasPerVertexColor) {
                            rowColors[localIdx] = {
                                seg.c0.r + (seg.c1.r - seg.c0.r) * t,
                                seg.c0.g + (seg.c1.g - seg.c0.g) * t,
                                seg.c0.b + (seg.c1.b - seg.c0.b) * t,
                                seg.c0.a + (seg.c1.a - seg.c0.a) * t
                            };
                        }
                    }
                }
            }

            int runStart = rowMinX;
            float runCov = 0.0f;
            Color runCol = uniformColor;
            bool hasRun = false;

            for (int x = rowMinX; x < rowMaxX; ++x) {
                const size_t localIdx = static_cast<size_t>(x - rowMinX);
                const float distSq = rowBestDistSq[localIdx];
                float cov = 0.0f;
                if (distSq < outerDistSq) {
                    const float d = std::sqrt(distSq);
                    cov = thinLine
                        ? (std::clamp(NATIVE_AA_FRINGE_SIZE - d, 0.0f, 1.0f) * thinAlphaScale)
                        : std::clamp(halfThick + NATIVE_AA_HALF_FRINGE_SIZE - d, 0.0f, 1.0f);
                }

                if (cov <= NATIVE_AA_COVERAGE_EPSILON) cov = 0.0f;
                else if (cov >= NATIVE_AA_FULL_COVERAGE_THRESHOLD) cov = 1.0f;

                const Color pxCol = hasPerVertexColor ? rowColors[localIdx] : uniformColor;

                if (hasRun) {
                    const bool sameColor = !hasPerVertexColor || (
                        std::abs(pxCol.r - runCol.r) <= NATIVE_AA_LINE_QUANT_STEP &&
                        std::abs(pxCol.g - runCol.g) <= NATIVE_AA_LINE_QUANT_STEP &&
                        std::abs(pxCol.b - runCol.b) <= NATIVE_AA_LINE_QUANT_STEP &&
                        std::abs(pxCol.a - runCol.a) <= NATIVE_AA_LINE_QUANT_STEP);

                    const bool runFull = (runCov >= NATIVE_AA_FULL_COVERAGE_THRESHOLD);
                    const bool curFull = (cov >= NATIVE_AA_FULL_COVERAGE_THRESHOLD);
                    const bool bothFull = (runFull && curFull);
                    const bool closeCov = (!runFull && !curFull && cov > 0.0f && std::abs(cov - runCov) <= NATIVE_AA_LINE_QUANT_STEP);
                    if (sameColor && (bothFull || closeCov)) {
                        continue;
                    }
                    Native_DrawAACoverageRect(static_cast<float>(runStart), static_cast<float>(y), static_cast<float>(x - runStart), 1.0f, runCol, runCov, clipEnabled, clipMin, clipMax);
                    hasRun = false;
                }

                if (cov > 0.0f) {
                    runStart = x;
                    runCov = cov;
                    runCol = pxCol;
                    hasRun = true;
                }
            }

            if (hasRun) {
                Native_DrawAACoverageRect(static_cast<float>(runStart), static_cast<float>(y), static_cast<float>(rowMaxX - runStart), 1.0f, runCol, runCov, clipEnabled, clipMin, clipMax);
            }
        }
    }

    inline void Native_DrawRect(Vec2 pos, Vec2 size, Color color, float thickness, bool clipEnabled, Vec2 clipMin, Vec2 clipMax, float rounding, ShadowDrawFlags flags, UTexture* texture = nullptr) {
        if (!s_NativeCurrentCanvas || size.x <= 0.f || size.y <= 0.f || thickness <= 0.f) return;

        float halfThick = thickness * NATIVE_AA_THICKNESS_HALF_RATIO;
        if (clipEnabled) {
            float margin = halfThick + NATIVE_AA_FRINGE_SIZE;
            if (pos.x + size.x + margin < clipMin.x || pos.x - margin > clipMax.x ||
                pos.y + size.y + margin < clipMin.y || pos.y - margin > clipMax.y) {
                return;
            }
        }

        bool roundTL = (flags & ShadowDrawFlags_RoundCornersTopLeft) && !(flags & ShadowDrawFlags_RoundCornersNone);
        bool roundTR = (flags & ShadowDrawFlags_RoundCornersTopRight) && !(flags & ShadowDrawFlags_RoundCornersNone);
        bool roundBL = (flags & ShadowDrawFlags_RoundCornersBottomLeft) && !(flags & ShadowDrawFlags_RoundCornersNone);
        bool roundBR = (flags & ShadowDrawFlags_RoundCornersBottomRight) && !(flags & ShadowDrawFlags_RoundCornersNone);

        if (rounding <= 0.0f || (!roundTL && !roundTR && !roundBL && !roundBR)) {
            Native_DrawLine({ pos.x - halfThick, pos.y }, { pos.x + size.x + halfThick, pos.y }, color, thickness, clipEnabled, clipMin, clipMax, texture);
            Native_DrawLine({ pos.x - halfThick, pos.y + size.y }, { pos.x + size.x + halfThick, pos.y + size.y }, color, thickness, clipEnabled, clipMin, clipMax, texture);
            Native_DrawLine({ pos.x, pos.y + halfThick }, { pos.x, pos.y + size.y - halfThick }, color, thickness, clipEnabled, clipMin, clipMax, texture);
            Native_DrawLine({ pos.x + size.x, pos.y + halfThick }, { pos.x + size.x, pos.y + size.y - halfThick }, color, thickness, clipEnabled, clipMin, clipMax, texture);
            return;
        }

        float r = std::min(rounding, std::min(size.x, size.y) * 0.5f);

        // 自定义纹理时沿用原折线路径
        if (texture != nullptr) {
            float r_tl = roundTL ? r : 0.0f;
            float r_tr = roundTR ? r : 0.0f;
            float r_bl = roundBL ? r : 0.0f;
            float r_br = roundBR ? r : 0.0f;

            Native_DrawLine({ pos.x + r_tl, pos.y }, { pos.x + size.x - r_tr, pos.y }, color, thickness, clipEnabled, clipMin, clipMax, texture);
            Native_DrawLine({ pos.x + r_bl, pos.y + size.y }, { pos.x + size.x - r_br, pos.y + size.y }, color, thickness, clipEnabled, clipMin, clipMax, texture);
            Native_DrawLine({ pos.x, pos.y + r_tl }, { pos.x, pos.y + size.y - r_bl }, color, thickness, clipEnabled, clipMin, clipMax, texture);
            Native_DrawLine({ pos.x + size.x, pos.y + r_tr }, { pos.x + size.x, pos.y + size.y - r_br }, color, thickness, clipEnabled, clipMin, clipMax, texture);

            int segments = RECT_ROUNDING_SEGMENTS;
            auto DrawCorner = [&](Vec2 cCenter, float cRadius, float startAngle, float endAngle) {
                if (cRadius <= 0.f) return;
                for (int i = 0; i < segments; ++i) {
                    float t0 = (float)i / segments;
                    float t1 = (float)(i + 1) / segments;
                    float a0 = startAngle + t0 * (endAngle - startAngle);
                    float a1 = startAngle + t1 * (endAngle - startAngle);
                    Native_DrawLine(
                        { cCenter.x + cRadius * std::cos(a0), cCenter.y - cRadius * std::sin(a0) },
                        { cCenter.x + cRadius * std::cos(a1), cCenter.y - cRadius * std::sin(a1) },
                        color, thickness, clipEnabled, clipMin, clipMax, texture
                    );
                }
                };

            if (roundTL) DrawCorner({ pos.x + r, pos.y + r }, r, NATIVE_MATH_PI / 2.0f, NATIVE_MATH_PI);
            if (roundTR) DrawCorner({ pos.x + size.x - r, pos.y + r }, r, 0.0f, NATIVE_MATH_PI / 2.0f);
            if (roundBL) DrawCorner({ pos.x + r, pos.y + size.y - r }, r, NATIVE_MATH_PI, 3.0f * NATIVE_MATH_PI / 2.0f);
            if (roundBR) DrawCorner({ pos.x + size.x - r, pos.y + size.y - r }, r, 3.0f * NATIVE_MATH_PI / 2.0f, 2.0f * NATIVE_MATH_PI);
            return;
        }

        // 无自定义纹理时，直边与圆角弧线在整像素边界精确切分并按圆环解析抗锯齿光栅化
        float outerExtent = r + ((thickness >= NATIVE_AA_FRINGE_SIZE) ? (halfThick + NATIVE_AA_HALF_FRINGE_SIZE) : NATIVE_AA_FRINGE_SIZE);

        Vec2 cTL{ pos.x + r, pos.y + r };
        Vec2 cTR{ pos.x + size.x - r, pos.y + r };
        Vec2 cBR{ pos.x + size.x - r, pos.y + size.y - r };
        Vec2 cBL{ pos.x + r, pos.y + size.y - r };

        float splitX_TL = std::floor(cTL.x + 0.5f);
        float splitY_TL = std::floor(cTL.y + 0.5f);
        float splitX_TR = std::floor(cTR.x + 0.5f);
        float splitY_TR = std::floor(cTR.y + 0.5f);
        float splitX_BR = std::floor(cBR.x + 0.5f);
        float splitY_BR = std::floor(cBR.y + 0.5f);
        float splitX_BL = std::floor(cBL.x + 0.5f);
        float splitY_BL = std::floor(cBL.y + 0.5f);

        float topX0 = roundTL ? splitX_TL : (pos.x - halfThick);
        float topX1 = roundTR ? splitX_TR : (pos.x + size.x + halfThick);
        float botX0 = roundBL ? splitX_BL : (pos.x - halfThick);
        float botX1 = roundBR ? splitX_BR : (pos.x + size.x + halfThick);
        float leftY0 = roundTL ? splitY_TL : (pos.y + halfThick);
        float leftY1 = roundBL ? splitY_BL : (pos.y + size.y - halfThick);
        float rightY0 = roundTR ? splitY_TR : (pos.y + halfThick);
        float rightY1 = roundBR ? splitY_BR : (pos.y + size.y - halfThick);

        if (topX1 > topX0) {
            Native_DrawAxisAlignedLineAA(true, topX0, topX1, pos.y, thickness, color, clipEnabled, clipMin, clipMax);
        }
        if (botX1 > botX0) {
            Native_DrawAxisAlignedLineAA(true, botX0, botX1, pos.y + size.y, thickness, color, clipEnabled, clipMin, clipMax);
        }
        if (leftY1 > leftY0) {
            Native_DrawAxisAlignedLineAA(false, leftY0, leftY1, pos.x, thickness, color, clipEnabled, clipMin, clipMax);
        }
        if (rightY1 > rightY0) {
            Native_DrawAxisAlignedLineAA(false, rightY0, rightY1, pos.x + size.x, thickness, color, clipEnabled, clipMin, clipMax);
        }

        if (roundTL) {
            Native_DrawCornerArcAA(cTL, r, thickness, color,
                static_cast<int>(std::floor(cTL.x - outerExtent)), static_cast<int>(splitX_TL),
                static_cast<int>(std::floor(cTL.y - outerExtent)), static_cast<int>(splitY_TL),
                clipEnabled, clipMin, clipMax);
        }
        if (roundTR) {
            Native_DrawCornerArcAA(cTR, r, thickness, color,
                static_cast<int>(splitX_TR), static_cast<int>(std::ceil(cTR.x + outerExtent)),
                static_cast<int>(std::floor(cTR.y - outerExtent)), static_cast<int>(splitY_TR),
                clipEnabled, clipMin, clipMax);
        }
        if (roundBR) {
            Native_DrawCornerArcAA(cBR, r, thickness, color,
                static_cast<int>(splitX_BR), static_cast<int>(std::ceil(cBR.x + outerExtent)),
                static_cast<int>(splitY_BR), static_cast<int>(std::ceil(cBR.y + outerExtent)),
                clipEnabled, clipMin, clipMax);
        }
        if (roundBL) {
            Native_DrawCornerArcAA(cBL, r, thickness, color,
                static_cast<int>(std::floor(cBL.x - outerExtent)), static_cast<int>(splitX_BL),
                static_cast<int>(splitY_BL), static_cast<int>(std::ceil(cBL.y + outerExtent)),
                clipEnabled, clipMin, clipMax);
        }
    }

    inline void Native_DrawRectFilled(Vec2 pos, Vec2 size, Color color, bool clipEnabled, Vec2 clipMin, Vec2 clipMax, float rounding, ShadowDrawFlags flags, UTexture* texture = nullptr) {
        if (!s_NativeCurrentCanvas) return;

        bool roundTL = (flags & ShadowDrawFlags_RoundCornersTopLeft) && !(flags & ShadowDrawFlags_RoundCornersNone);
        bool roundTR = (flags & ShadowDrawFlags_RoundCornersTopRight) && !(flags & ShadowDrawFlags_RoundCornersNone);
        bool roundBL = (flags & ShadowDrawFlags_RoundCornersBottomLeft) && !(flags & ShadowDrawFlags_RoundCornersNone);
        bool roundBR = (flags & ShadowDrawFlags_RoundCornersBottomRight) && !(flags & ShadowDrawFlags_RoundCornersNone);

        if (rounding > 0.0f && texture == nullptr && (roundTL || roundTR || roundBL || roundBR)) {
            float r = std::min(rounding, std::min(size.x, size.y) * 0.5f);
            UTexture2D* circleTex = Native_GetCircleTexture(r);
            if (circleTex && IsValid(circleTex)) {
                float w = size.x;
                float h = size.y;

                UTexture* defTex = s_NativeCurrentCanvas->DefaultTexture;
                if (!defTex) return;

                auto DrawPiece = [&](float x, float y, float piece_w, float piece_h, float u0, float v0, float u1, float v1, UTexture* tex) {
                    if (!tex || piece_w <= 0.f || piece_h <= 0.f) return;
                    Vec2 drawPos = { pos.x + x, pos.y + y };
                    Vec2 drawSize = { piece_w, piece_h };
                    Vec2 drawUV0 = { u0, v0 };
                    Vec2 drawUV1 = { u1, v1 };

                    if (clipEnabled) {
                        if (drawPos.x + drawSize.x <= clipMin.x || drawPos.x >= clipMax.x ||
                            drawPos.y + drawSize.y <= clipMin.y || drawPos.y >= clipMax.y) return;

                        if (drawPos.x < clipMin.x) {
                            float cut = clipMin.x - drawPos.x;
                            float cutUV = cut / drawSize.x * (drawUV1.x - drawUV0.x);
                            drawUV0.x += cutUV;
                            drawSize.x -= cut;
                            drawPos.x = clipMin.x;
                        }
                        if (drawPos.y < clipMin.y) {
                            float cut = clipMin.y - drawPos.y;
                            float cutUV = cut / drawSize.y * (drawUV1.y - drawUV0.y);
                            drawUV0.y += cutUV;
                            drawSize.y -= cut;
                            drawPos.y = clipMin.y;
                        }
                        if (drawPos.x + drawSize.x > clipMax.x) {
                            float cut = drawPos.x + drawSize.x - clipMax.x;
                            float cutUV = cut / drawSize.x * (drawUV1.x - drawUV0.x);
                            drawUV1.x -= cutUV;
                            drawSize.x = clipMax.x - drawPos.x;
                        }
                        if (drawPos.y + drawSize.y > clipMax.y) {
                            float cut = drawPos.y + drawSize.y - clipMax.y;
                            float cutUV = cut / drawSize.y * (drawUV1.y - drawUV0.y);
                            drawUV1.y -= cutUV;
                            drawSize.y = clipMax.y - drawPos.y;
                        }
                        if (drawSize.x <= 0.f || drawSize.y <= 0.f) return;
                    }

                    FLinearColor UEColor{ color.r, color.g, color.b, color.a };
                    FVector2D UEPos{ static_cast<float>(drawPos.x), static_cast<float>(drawPos.y) };
                    FVector2D UESize{ static_cast<float>(drawSize.x), static_cast<float>(drawSize.y) };
                    FVector2D UEUV0{ static_cast<float>(drawUV0.x), static_cast<float>(drawUV0.y) };
                    FVector2D UEUVSize{ static_cast<float>(drawUV1.x - drawUV0.x), static_cast<float>(drawUV1.y - drawUV0.y) };

                    s_NativeCurrentCanvas->K2_DrawTexture(
                        tex, UEPos, UESize,
                        UEUV0, UEUVSize,
                        UEColor, BLEND_Translucent, 0.0f, FVector2D{ 0.0f, 0.0f }
                    );
                    };

                // 1. 左上角
                if (roundTL) DrawPiece(0, 0, r, r, 0.0f, 0.0f, 0.5f, 0.5f, circleTex);
                else DrawPiece(0, 0, r, r, 0.0f, 0.0f, 1.0f, 1.0f, defTex);

                // 2. 右上角
                if (roundTR) DrawPiece(w - r, 0, r, r, 0.5f, 0.0f, 1.0f, 0.5f, circleTex);
                else DrawPiece(w - r, 0, r, r, 0.0f, 0.0f, 1.0f, 1.0f, defTex);

                // 3. 左下角
                if (roundBL) DrawPiece(0, h - r, r, r, 0.0f, 0.5f, 0.5f, 1.0f, circleTex);
                else DrawPiece(0, h - r, r, r, 0.0f, 0.0f, 1.0f, 1.0f, defTex);

                // 4. 右下角
                if (roundBR) DrawPiece(w - r, h - r, r, r, 0.5f, 0.5f, 1.0f, 1.0f, circleTex);
                else DrawPiece(w - r, h - r, r, r, 0.0f, 0.0f, 1.0f, 1.0f, defTex);

                // 5. 上边缘
                if (w - 2 * r > 0) DrawPiece(r, 0, w - 2 * r, r, 0.0f, 0.0f, 1.0f, 1.0f, defTex);

                // 6. 下边缘
                if (w - 2 * r > 0) DrawPiece(r, h - r, w - 2 * r, r, 0.0f, 0.0f, 1.0f, 1.0f, defTex);

                // 7. 左边缘
                if (h - 2 * r > 0) DrawPiece(0, r, r, h - 2 * r, 0.0f, 0.0f, 1.0f, 1.0f, defTex);

                // 8. 右边缘
                if (h - 2 * r > 0) DrawPiece(w - r, r, r, h - 2 * r, 0.0f, 0.0f, 1.0f, 1.0f, defTex);

                // 9. 中心区域
                if (w - 2 * r > 0 && h - 2 * r > 0) DrawPiece(r, r, w - 2 * r, h - 2 * r, 0.0f, 0.0f, 1.0f, 1.0f, defTex);

                return;
            }
        }

        UTexture* Tex = texture ? texture : s_NativeCurrentCanvas->DefaultTexture;
        if (!Tex) return;

        if (clipEnabled) {
            if (pos.x + size.x <= clipMin.x || pos.x >= clipMax.x || pos.y + size.y <= clipMin.y || pos.y >= clipMax.y) return;
            if (pos.x < clipMin.x) { size.x -= (clipMin.x - pos.x); pos.x = clipMin.x; }
            if (pos.y < clipMin.y) { size.y -= (clipMin.y - pos.y); pos.y = clipMin.y; }
            if (pos.x + size.x > clipMax.x) size.x = clipMax.x - pos.x;
            if (pos.y + size.y > clipMax.y) size.y = clipMax.y - pos.y;
            if (size.x <= 0.f || size.y <= 0.f) return;
        }

        FLinearColor UEColor{ color.r, color.g, color.b, color.a };
        FVector2D UEPos{ static_cast<float>(pos.x), static_cast<float>(pos.y) };
        FVector2D UESize{ static_cast<float>(size.x), static_cast<float>(size.y) };

        s_NativeCurrentCanvas->K2_DrawTexture(
            Tex, UEPos, UESize,
            FVector2D{ 0.0f, 0.0f }, FVector2D{ 1.0f, 1.0f },
            UEColor, BLEND_Translucent, 0.0f, FVector2D{ 0.0f, 0.0f }
        );
    }

    inline void Native_DrawText(const std::string& text, Vec2 pos, Color color, UFont* font, float fontScale, Color textShadowColor, Color textOutlineColor, bool textOutline, bool noSDF = false) {
        if (!s_NativeCurrentCanvas || !font) return;

        ScopedNativeFontScale FontGuard(font, fontScale, noSDF);

        FVector2D Scale{ FontGuard.CalculatedScale, FontGuard.CalculatedScale };
        FLinearColor UEColor{ color.r, color.g, color.b, color.a };
        FVector2D UEPos{ static_cast<float>(pos.x), static_cast<float>(pos.y) };

        FLinearColor ShadowColor{ textShadowColor.r, textShadowColor.g, textShadowColor.b, textShadowColor.a };
        FLinearColor OutlineColor{ textOutlineColor.r, textOutlineColor.g, textOutlineColor.b, textOutlineColor.a };
        FVector2D ShadowOff{ Shadow::GetStyle().TextShadowOffsetX, Shadow::GetStyle().TextShadowOffsetY };

        FUTF8ToTCHAR Conv(text.data(), static_cast<int32>(text.size()));
        FString Str(Conv.Length(), Conv.Get());
        s_NativeCurrentCanvas->K2_DrawText(font, Str, UEPos, Scale, UEColor, 0.0f, ShadowColor, ShadowOff, false, false, textOutline, OutlineColor);
    }

    inline void Native_DrawTriangleFilled(Vec2 p1, Vec2 p2, Vec2 p3, Color color, bool clipEnabled, Vec2 clipMin, Vec2 clipMax, UTexture* texture = nullptr) {
        if (!s_NativeCurrentCanvas) return;

        // 自定义纹理保留原填充扫描线
        if (texture != nullptr) {
            Vec2 v[3] = { p1, p2, p3 };
            if (v[0].y > v[1].y) std::swap(v[0], v[1]);
            if (v[0].y > v[2].y) std::swap(v[0], v[2]);
            if (v[1].y > v[2].y) std::swap(v[1], v[2]);
            if (std::abs(v[0].y - v[2].y) < NATIVE_TRIANGLE_LINE_EPSILON) return;

            auto interpolateX = [](float targetY, const Vec2& a, const Vec2& b) {
                if (std::abs(a.y - b.y) < NATIVE_TRIANGLE_INTERPOLATE_EPSILON) return (a.x + b.x) * 0.5f;
                return a.x + (b.x - a.x) * (targetY - a.y) / (b.y - a.y);
                };

            int startY = static_cast<int>(std::round(v[0].y));
            int endY = static_cast<int>(std::round(v[2].y));

            for (int y = startY; y < endY; ++y) {
                float fy = static_cast<float>(y) + 0.5f;
                float xa = interpolateX(fy, v[0], v[2]);
                float xb = (fy < v[1].y) ? interpolateX(fy, v[0], v[1]) : interpolateX(fy, v[1], v[2]);
                if (xa > xb) std::swap(xa, xb);

                float x_min = std::ceil(xa - 0.5f);
                float x_max = std::floor(xb - 0.5f);
                float w = x_max - x_min + 1.0f;

                if (w > 0.0f) {
                    Native_DrawRectFilled({ x_min, static_cast<float>(y) }, { w, 1.0f }, color, clipEnabled, clipMin, clipMax, 0.0f, ShadowDrawFlags_RoundCornersNone, texture);
                }
            }
            return;
        }

        float area2 = std::abs((p2.x - p1.x) * (p3.y - p1.y) - (p2.y - p1.y) * (p3.x - p1.x));
        if (area2 <= NATIVE_AA_GEOM_EPSILON) return;

        const Vec2 tri[3] = { p1, p2, p3 };
        Native_DrawConvexPolyWithOptionalHoleAA(tri, 3, nullptr, false, color, 1.0f, clipEnabled, clipMin, clipMax);
    }

    inline void Native_DrawTriangle(Vec2 p1, Vec2 p2, Vec2 p3, Color color, float thickness, bool clipEnabled, Vec2 clipMin, Vec2 clipMax, UTexture* texture = nullptr) {
        if (!s_NativeCurrentCanvas || thickness <= 0.0f) return;

        if (texture != nullptr) {
            Native_DrawLine(p1, p2, color, thickness, clipEnabled, clipMin, clipMax, texture);
            Native_DrawLine(p2, p3, color, thickness, clipEnabled, clipMin, clipMax, texture);
            Native_DrawLine(p3, p1, color, thickness, clipEnabled, clipMin, clipMax, texture);
            return;
        }

        float effectiveHalfThick = (thickness >= NATIVE_AA_FRINGE_SIZE) ? (thickness * NATIVE_AA_THICKNESS_HALF_RATIO) : NATIVE_AA_HALF_FRINGE_SIZE;
        float alphaScale = (thickness >= NATIVE_AA_FRINGE_SIZE) ? 1.0f : (thickness / NATIVE_AA_FRINGE_SIZE);

        Vec2 outerPoly[NATIVE_AA_MAX_CLIP_POLY_VERTS]{};
        int outerCount = 0;
        Vec2 innerTri[3]{};
        bool hasInner = false;

        Native_BuildTriangleStrokePolygons(p1, p2, p3, effectiveHalfThick, outerPoly, outerCount, innerTri, hasInner);
        if (outerCount < 3) return;

        Native_DrawConvexPolyWithOptionalHoleAA(outerPoly, outerCount, innerTri, hasInner, color, alphaScale, clipEnabled, clipMin, clipMax);
    }

    inline void Native_DrawConcavePolyFilled(
        const std::vector<Vec2>& points,
        Color color,
        bool clipEnabled,
        Vec2 clipMin,
        Vec2 clipMax,
        UTexture* texture = nullptr)
    {
        if (!s_NativeCurrentCanvas || points.size() < 3) {
            return;
        }
        if (texture == nullptr && !s_NativeCurrentCanvas->DefaultTexture) {
            return;
        }

        const size_t n = points.size();
        float bbMinX = points[0].x;
        float bbMaxX = points[0].x;
        float bbMinY = points[0].y;
        float bbMaxY = points[0].y;
        for (size_t i = 1; i < n; ++i) {
            bbMinX = std::min(bbMinX, points[i].x);
            bbMaxX = std::max(bbMaxX, points[i].x);
            bbMinY = std::min(bbMinY, points[i].y);
            bbMaxY = std::max(bbMaxY, points[i].y);
        }

        constexpr float margin = NATIVE_AA_HALF_FRINGE_SIZE + 0.5f;
        int startX = static_cast<int>(std::floor(bbMinX - margin));
        int endX = static_cast<int>(std::ceil(bbMaxX + margin));
        int startY = static_cast<int>(std::floor(bbMinY - margin));
        int endY = static_cast<int>(std::ceil(bbMaxY + margin));

        if (s_NativeCurrentCanvas->SizeX > 0 && s_NativeCurrentCanvas->SizeY > 0) {
            startX = std::max(startX, 0);
            startY = std::max(startY, 0);
            endX = std::min(endX, static_cast<int>(s_NativeCurrentCanvas->SizeX));
            endY = std::min(endY, static_cast<int>(s_NativeCurrentCanvas->SizeY));
        }

        if (clipEnabled) {
            startX = std::max(startX, static_cast<int>(std::floor(clipMin.x)));
            startY = std::max(startY, static_cast<int>(std::floor(clipMin.y)));
            endX = std::min(endX, static_cast<int>(std::ceil(clipMax.x)));
            endY = std::min(endY, static_cast<int>(std::ceil(clipMax.y)));
        }

        if (startX >= endX || startY >= endY) {
            return;
        }

        struct NativePolyEdge {
            Vec2 p0;
            Vec2 p1;
            float dx;
            float dy;
            float invLenSq;
            int minX;
            int maxX;
        };

        std::vector<NativePolyEdge> edges;
        edges.reserve(n);

        const int rowCount = endY - startY;
        std::vector<std::vector<uint32_t>> rowBuckets(static_cast<size_t>(rowCount));
        std::vector<std::vector<std::pair<int, int>>> solidRowSpans(static_cast<size_t>(rowCount));

        for (size_t i = 0; i < n; ++i) {
            const Vec2& p0 = points[i];
            const Vec2& p1 = points[(i + 1 == n) ? 0 : (i + 1)];
            const float dx = p1.x - p0.x;
            const float dy = p1.y - p0.y;
            const float lenSq = dx * dx + dy * dy;
            if (lenSq <= NATIVE_AA_GEOM_EPSILON * NATIVE_AA_GEOM_EPSILON) {
                continue;
            }

            const int sMinY = std::max(startY, static_cast<int>(std::floor(std::min(p0.y, p1.y) - margin)));
            const int sMaxY = std::min(endY, static_cast<int>(std::ceil(std::max(p0.y, p1.y) + margin)));
            if (sMinY >= sMaxY) {
                continue;
            }

            // 注意：即使边整体在 startX 左侧，也必须保留用于奇偶交点计数，仅跳过其距离场循环
            const int sMinX = std::max(startX, static_cast<int>(std::floor(std::min(p0.x, p1.x) - margin)));
            const int sMaxX = std::min(endX, static_cast<int>(std::ceil(std::max(p0.x, p1.x) + margin)));

            const uint32_t edgeIdx = static_cast<uint32_t>(edges.size());
            edges.push_back({ p0, p1, dx, dy, 1.0f / lenSq, sMinX, sMaxX });

            for (int y = sMinY; y < sMaxY; ++y) {
                rowBuckets[static_cast<size_t>(y - startY)].push_back(edgeIdx);
            }
        }

        if (edges.empty()) {
            return;
        }

        constexpr float fringeRadiusSq = NATIVE_AA_HALF_FRINGE_SIZE * NATIVE_AA_HALF_FRINGE_SIZE;
        std::vector<float> crossX;
        std::vector<float> rowBestDistSq;

        auto AddSolidSpan = [&](int yRow, int rxStart, int rxEnd) {
            if (rxStart >= rxEnd) return;
            auto& spans = solidRowSpans[static_cast<size_t>(yRow - startY)];
            if (!spans.empty() && spans.back().second == rxStart) {
                spans.back().second = rxEnd;
            }
            else {
                spans.emplace_back(rxStart, rxEnd);
            }
            };

        auto EmitRun = [&](int rxStart, int rxEnd, int yRow, float cov) {
            if (rxStart >= rxEnd || cov <= NATIVE_AA_COVERAGE_EPSILON) return;
            if (cov >= NATIVE_AA_FULL_COVERAGE_THRESHOLD) {
                AddSolidSpan(yRow, rxStart, rxEnd);
                return;
            }
            if (texture == nullptr) {
                Native_DrawAACoverageRect(static_cast<float>(rxStart), static_cast<float>(yRow), static_cast<float>(rxEnd - rxStart), 1.0f, color, cov, clipEnabled, clipMin, clipMax);
            }
            else {
                Color drawCol = Native_ScaleColorAlpha(color, cov);
                Native_DrawRectFilled({ static_cast<float>(rxStart), static_cast<float>(yRow) }, { static_cast<float>(rxEnd - rxStart), 1.0f }, drawCol, clipEnabled, clipMin, clipMax, 0.0f, ShadowDrawFlags_RoundCornersNone, texture);
            }
            };

        for (int y = startY; y < endY; ++y) {
            const auto& bucket = rowBuckets[static_cast<size_t>(y - startY)];
            if (bucket.empty()) {
                continue;
            }

            const float py = static_cast<float>(y) + 0.5f;
            crossX.clear();
            int rowMinX = endX;
            int rowMaxX = startX;

            for (uint32_t edgeIdx : bucket) {
                const NativePolyEdge& e = edges[edgeIdx];
                if (e.minX < e.maxX) {
                    rowMinX = std::min(rowMinX, e.minX);
                    rowMaxX = std::max(rowMaxX, e.maxX);
                }
                if ((e.p0.y <= py && e.p1.y > py) || (e.p1.y <= py && e.p0.y > py)) {
                    const float t = (py - e.p0.y) / e.dy;
                    crossX.push_back(e.p0.x + t * e.dx);
                }
            }

            if (crossX.size() >= 2) {
                std::sort(crossX.begin(), crossX.end());
                if (crossX.size() & 1u) {
                    crossX.pop_back();
                }
                if (!crossX.empty()) {
                    const int cMin = std::clamp(static_cast<int>(std::floor(crossX.front() - margin)), startX, endX);
                    const int cMax = std::clamp(static_cast<int>(std::ceil(crossX.back() + margin)), startX, endX);
                    rowMinX = std::min(rowMinX, cMin);
                    rowMaxX = std::max(rowMaxX, cMax);
                }
            }
            else {
                crossX.clear();
            }

            if (rowMinX >= rowMaxX) {
                continue;
            }

            const int rowWidth = rowMaxX - rowMinX;
            rowBestDistSq.assign(static_cast<size_t>(rowWidth), fringeRadiusSq);

            for (uint32_t edgeIdx : bucket) {
                const NativePolyEdge& e = edges[edgeIdx];
                if (e.minX >= e.maxX) continue;
                for (int x = e.minX; x < e.maxX; ++x) {
                    const float px = static_cast<float>(x) + 0.5f;
                    const float rx = px - e.p0.x;
                    const float ry = py - e.p0.y;
                    const float t = std::clamp((rx * e.dx + ry * e.dy) * e.invLenSq, 0.0f, 1.0f);
                    const float qx = rx - t * e.dx;
                    const float qy = ry - t * e.dy;
                    const float distSq = qx * qx + qy * qy;
                    const size_t localIdx = static_cast<size_t>(x - rowMinX);
                    if (distSq < rowBestDistSq[localIdx]) {
                        rowBestDistSq[localIdx] = distSq;
                    }
                }
            }

            size_t cIdx = 0;
            int runStart = rowMinX;
            float runCov = 0.0f;
            bool hasRun = false;

            for (int x = rowMinX; x < rowMaxX; ++x) {
                const float px = static_cast<float>(x) + 0.5f;
                while (cIdx < crossX.size() && crossX[cIdx] <= px) {
                    ++cIdx;
                }
                const bool inside = (cIdx & 1u) != 0;
                const float distSq = rowBestDistSq[static_cast<size_t>(x - rowMinX)];

                float cov;
                if (distSq >= fringeRadiusSq) {
                    cov = inside ? 1.0f : 0.0f;
                }
                else {
                    const float d = std::sqrt(distSq);
                    const float signedDist = inside ? d : -d;
                    cov = std::clamp(signedDist + NATIVE_AA_HALF_FRINGE_SIZE, 0.0f, 1.0f);
                }

                if (cov <= NATIVE_AA_COVERAGE_EPSILON) cov = 0.0f;
                else if (cov >= NATIVE_AA_FULL_COVERAGE_THRESHOLD) cov = 1.0f;

                if (hasRun) {
                    const bool runFull = (runCov >= NATIVE_AA_FULL_COVERAGE_THRESHOLD);
                    const bool curFull = (cov >= NATIVE_AA_FULL_COVERAGE_THRESHOLD);
                    const bool bothFull = (runFull && curFull);
                    const bool closeCov = (!runFull && !curFull && cov > 0.0f && std::abs(cov - runCov) <= NATIVE_AA_TRIANGLE_QUANT_STEP);
                    if (bothFull || closeCov) {
                        continue;
                    }
                    EmitRun(runStart, x, y, runCov);
                    hasRun = false;
                }

                if (cov > 0.0f) {
                    runStart = x;
                    runCov = cov;
                    hasRun = true;
                }
            }

            if (hasRun) {
                EmitRun(runStart, rowMaxX, y, runCov);
            }
        }

        Native_EmitCoalescedSolidRects(solidRowSpans, startY, [&](float x, float y, float w, float h) {
            if (texture == nullptr) {
                Native_DrawAACoverageRect(x, y, w, h, color, 1.0f, clipEnabled, clipMin, clipMax);
            }
            else {
                Native_DrawRectFilled({ x, y }, { w, h }, color, clipEnabled, clipMin, clipMax, 0.0f, ShadowDrawFlags_RoundCornersNone, texture);
            }
            });
    }

    inline void Native_DrawConvexPolyFilled(
        const std::vector<Vec2>& points,
        Color color,
        bool clipEnabled,
        Vec2 clipMin,
        Vec2 clipMax,
        UTexture* texture = nullptr)
    {
        if (!s_NativeCurrentCanvas || points.size() < 3) {
            return;
        }
        if (texture == nullptr && points.size() <= 8) {
            Native_DrawConvexPolyWithOptionalHoleAA(points.data(), static_cast<int>(points.size()), nullptr, false, color, 1.0f, clipEnabled, clipMin, clipMax);
            return;
        }
        Native_DrawConcavePolyFilled(points, color, clipEnabled, clipMin, clipMax, texture);
    }

    // 鼠标坐标精准捕获与同步
    inline void Native_UpdateMousePos(FViewport* Viewport) {
        if (!Viewport) {
            return;
        }

        // 1. 优先获取 Viewport 内部渲染客户区坐标 (与 UCanvas 渲染分辨率 1:1 像素对齐)
        FIntPoint LocalMousePos;
        Viewport->GetMousePos(LocalMousePos, true);
        if (LocalMousePos.X >= 0 && LocalMousePos.Y >= 0 &&
            LocalMousePos.X <= Viewport->GetSizeXY().X &&
            LocalMousePos.Y <= Viewport->GetSizeXY().Y) {
            Shadow::AddMousePosEvent(static_cast<float>(LocalMousePos.X), static_cast<float>(LocalMousePos.Y));
            return;
        }

        // 2. 备用映射：将 Slate 桌面屏幕绝对坐标转换为 Viewport 视口像素坐标
        if (FSlateApplication::IsInitialized()) {
            FVector2D CursorPos = FSlateApplication::Get().GetCursorPos();
            FIntPoint DesktopPoint(FMath::RoundToInt(CursorPos.X), FMath::RoundToInt(CursorPos.Y));
            FVector2D ViewportLocalPos = Viewport->VirtualDesktopPixelToViewport(DesktopPoint);
            Shadow::AddMousePosEvent(static_cast<float>(ViewportLocalPos.X), static_cast<float>(ViewportLocalPos.Y));
        }
    }

    // 后端生命周期绑定
    inline void Native_RegisterBackendCallbacks() {
        Shadow::g_Ctx.TextSizeFn = &Native_MeasureText;
        Shadow::g_Ctx.LoadTextureFromBufferCallback = &Native_LoadTextureFromBuffer;
        Shadow::g_Ctx.LoadTextureFromFileCallback = &Native_LoadTextureFromFile;
        Shadow::g_Ctx.LoadFontFromFileCallback = &Native_LoadFontFromFile;
        Shadow::g_Ctx.LoadFontFromBufferCallback = &Native_LoadFontFromBuffer;
    }

    inline void Native_NewFrame(UCanvas* Canvas, FViewport* Viewport = nullptr) {
        s_NativeCurrentCanvas = Canvas;

        // 使用 FApp 单调高精度时钟，杜绝受游戏 World 暂停或时间膨胀影响导致 UI 连发与光标闪烁停滞
        s_NativeRealTimeSeconds = FApp::GetCurrentTime();
        s_NativeDeltaTime = FApp::GetDeltaTime();

        if (!Shadow::g_Ctx.DefaultFont) {
            if (GEngine) {
                Shadow::g_Ctx.DefaultFont = ShadowFont{ GEngine->GetLargeFont() };
            }
        }

        Native_RegisterBackendCallbacks();

        // 每一帧在渲染前无条件精准更新光标位置
        Native_UpdateMousePos(Viewport);

        // 每一帧持续同步修饰键（Ctrl、Shift、Alt），杜绝快捷键判断失灵
        if (FSlateApplication::IsInitialized()) {
            const FModifierKeysState& ModifierKeys = FSlateApplication::Get().GetModifierKeys();
            if (ModifierKeys.IsControlDown()) {
                if (!Shadow::g_Ctx.KeyStates[ShadowKey_RightCtrl]) {
                    Shadow::g_Ctx.KeyStates[ShadowKey_LeftCtrl] = true;
                }
            }
            else {
                Shadow::g_Ctx.KeyStates[ShadowKey_LeftCtrl] = false;
                Shadow::g_Ctx.KeyStates[ShadowKey_RightCtrl] = false;
            }

            if (ModifierKeys.IsShiftDown()) {
                if (!Shadow::g_Ctx.KeyStates[ShadowKey_RightShift]) {
                    Shadow::g_Ctx.KeyStates[ShadowKey_LeftShift] = true;
                }
            }
            else {
                Shadow::g_Ctx.KeyStates[ShadowKey_LeftShift] = false;
                Shadow::g_Ctx.KeyStates[ShadowKey_RightShift] = false;
            }

            if (ModifierKeys.IsAltDown()) {
                if (!Shadow::g_Ctx.KeyStates[ShadowKey_RightAlt]) {
                    Shadow::g_Ctx.KeyStates[ShadowKey_LeftAlt] = true;
                }
            }
            else {
                Shadow::g_Ctx.KeyStates[ShadowKey_LeftAlt] = false;
                Shadow::g_Ctx.KeyStates[ShadowKey_RightAlt] = false;
            }
        }

        Shadow::g_Ctx.RealTimeSeconds = s_NativeRealTimeSeconds;
        Shadow::g_Ctx.DeltaTime = s_NativeDeltaTime;

        ShadowIO& IO = Shadow::GetIO();
        IO.DisplaySize = {
            Canvas ? static_cast<float>(Canvas->SizeX) : 0.0f,
            Canvas ? static_cast<float>(Canvas->SizeY) : 0.0f
        };
        IO.DeltaTime = static_cast<float>(s_NativeDeltaTime);
        IO.BackendRenderer = BackendRenderer::Native;
    }

    inline Color Native_ApplyGamma(Color col, float gamma) {
        if (std::abs(gamma - NATIVE_DEFAULT_GAMMA) < NATIVE_MIN_GAMMA_DIFF || gamma <= 0.0f) {
            return col;
        }
        float invGamma = 1.0f / gamma;
        return Color{
            std::pow(std::max(0.0f, col.r), invGamma),
            std::pow(std::max(0.0f, col.g), invGamma),
            std::pow(std::max(0.0f, col.b), invGamma),
            col.a
        };
    }

    inline void Native_RenderDrawData(const ShadowDrawData* drawData) {
        if (!drawData || !drawData->Valid || !s_NativeCurrentCanvas) {
            return;
        }

        for (const ShadowDrawList* cmdList : drawData->CmdLists) {
            if (!cmdList) continue;
            for (const auto& cmd : cmdList->CmdBuffer) {
                Color drawCol = Native_ApplyGamma(cmd.color, cmd.gamma);

                switch (cmd.type) {
                case ShadowDrawCmdType::Line:
                    Native_DrawLine(cmd.pos, cmd.size, drawCol, cmd.thickness, cmd.clippingEnabled, cmd.clipMin, cmd.clipMax, static_cast<UTexture*>(cmd.texture.NativePtr));
                    break;
                case ShadowDrawCmdType::Rect:
                    Native_DrawRect(cmd.pos, cmd.size, drawCol, cmd.thickness, cmd.clippingEnabled, cmd.clipMin, cmd.clipMax, cmd.rounding, cmd.flags, static_cast<UTexture*>(cmd.texture.NativePtr));
                    break;
                case ShadowDrawCmdType::RectFilled:
                case ShadowDrawCmdType::Texture:
                    Native_DrawRectFilled(cmd.pos, cmd.size, drawCol, cmd.clippingEnabled, cmd.clipMin, cmd.clipMax, cmd.rounding, cmd.flags, static_cast<UTexture*>(cmd.texture.NativePtr));
                    break;
                case ShadowDrawCmdType::CircleFilled: {
                    float radius = cmd.size.x;
                    if (radius > 0.0f) {
                        UTexture2D* circleTex = Native_GetCircleTexture(radius);
                        if (circleTex) {
                            float diameter = radius * 2.0f;
                            Vec2 p = { cmd.pos.x - radius, cmd.pos.y - radius };
                            Vec2 sz = { diameter, diameter };
                            Native_DrawRectFilled(p, sz, drawCol, cmd.clippingEnabled, cmd.clipMin, cmd.clipMax, 0.0f, ShadowDrawFlags_RoundCornersNone, circleTex);
                        }
                    }
                    break;
                }
                case ShadowDrawCmdType::Text: {
                    Color textShadowCol = Native_ApplyGamma(cmd.textShadowColor, cmd.gamma);
                    Color textOutlineCol = Native_ApplyGamma(cmd.textOutlineColor, cmd.gamma);
                    Native_DrawText(cmd.text, cmd.pos, drawCol, static_cast<UFont*>(cmd.font.NativePtr), cmd.fontScale, textShadowCol, textOutlineCol, cmd.textOutline, cmd.noSDF);
                    break;
                }
                case ShadowDrawCmdType::TriangleFilled:
                    Native_DrawTriangleFilled(cmd.p1, cmd.p2, cmd.p3, drawCol, cmd.clippingEnabled, cmd.clipMin, cmd.clipMax, static_cast<UTexture*>(cmd.texture.NativePtr));
                    break;
                case ShadowDrawCmdType::Triangle:
                    Native_DrawTriangle(cmd.p1, cmd.p2, cmd.p3, drawCol, cmd.thickness, cmd.clippingEnabled, cmd.clipMin, cmd.clipMax, static_cast<UTexture*>(cmd.texture.NativePtr));
                    break;
                case ShadowDrawCmdType::Polyline:
                    Native_DrawPolyline(cmd.points, cmd.colors, drawCol, cmd.thickness, cmd.closed, cmd.clippingEnabled, cmd.clipMin, cmd.clipMax, cmd.gamma, static_cast<UTexture*>(cmd.texture.NativePtr));
                    break;
                case ShadowDrawCmdType::ConvexPolyFilled:
                    Native_DrawConvexPolyFilled(cmd.points, drawCol, cmd.clippingEnabled, cmd.clipMin, cmd.clipMax, static_cast<UTexture*>(cmd.texture.NativePtr));
                    break;
                case ShadowDrawCmdType::ConcavePolyFilled:
                    Native_DrawConcavePolyFilled(cmd.points, drawCol, cmd.clippingEnabled, cmd.clipMin, cmd.clipMax, static_cast<UTexture*>(cmd.texture.NativePtr));
                    break;
                }
            }
        }
    }

    // Native 后端透传按键列表与配置常量
    inline std::vector<ShadowKey> s_NativeAllowedKeys;

    inline void Native_SetAllowedKeys(const std::vector<ShadowKey>& keys) {
        s_NativeAllowedKeys = keys;
    }

    inline bool Native_IsKeyAllowed(ShadowKey key) {
        return std::find(s_NativeAllowedKeys.begin(), s_NativeAllowedKeys.end(), key) != s_NativeAllowedKeys.end();
    }

    // 稳健键码映射函数 (直接将 UE FKey 转换为平台无关 ShadowKey)
    inline ShadowKey Native_GetShadowKey(const FKey& Key) {
        if (Key == EKeys::LeftMouseButton)   return ShadowKey_MouseLeft;
        if (Key == EKeys::RightMouseButton)  return ShadowKey_MouseRight;
        if (Key == EKeys::MiddleMouseButton) return ShadowKey_MouseMiddle;
        if (Key == EKeys::ThumbMouseButton)  return ShadowKey_MouseX1;
        if (Key == EKeys::ThumbMouseButton2) return ShadowKey_MouseX2;

        if (Key == EKeys::Tab)               return ShadowKey_Tab;
        if (Key == EKeys::Left)              return ShadowKey_LeftArrow;
        if (Key == EKeys::Right)             return ShadowKey_RightArrow;
        if (Key == EKeys::Up)                return ShadowKey_UpArrow;
        if (Key == EKeys::Down)              return ShadowKey_DownArrow;
        if (Key == EKeys::PageUp)            return ShadowKey_PageUp;
        if (Key == EKeys::PageDown)          return ShadowKey_PageDown;
        if (Key == EKeys::Home)              return ShadowKey_Home;
        if (Key == EKeys::End)               return ShadowKey_End;
        if (Key == EKeys::Insert)            return ShadowKey_Insert;
        if (Key == EKeys::Delete)            return ShadowKey_Delete;
        if (Key == EKeys::BackSpace)         return ShadowKey_Backspace;
        if (Key == EKeys::SpaceBar)          return ShadowKey_Space;
        if (Key == EKeys::Enter)             return ShadowKey_Enter;
        if (Key == EKeys::Escape)            return ShadowKey_Escape;

        if (Key == EKeys::LeftControl)       return ShadowKey_LeftCtrl;
        if (Key == EKeys::RightControl)      return ShadowKey_RightCtrl;
        if (Key == EKeys::LeftShift)         return ShadowKey_LeftShift;
        if (Key == EKeys::RightShift)        return ShadowKey_RightShift;
        if (Key == EKeys::LeftAlt)           return ShadowKey_LeftAlt;
        if (Key == EKeys::RightAlt)          return ShadowKey_RightAlt;
        if (Key == EKeys::LeftCommand)       return ShadowKey_LeftSuper;
        if (Key == EKeys::RightCommand)      return ShadowKey_RightSuper;
        if (Key == EKeys::CapsLock)          return ShadowKey_CapsLock;
        if (Key == EKeys::ScrollLock)        return ShadowKey_ScrollLock;
        if (Key == EKeys::NumLock)           return ShadowKey_NumLock;
        if (Key == EKeys::Pause)             return ShadowKey_Pause;

        if (Key == EKeys::Zero)              return ShadowKey_0;
        if (Key == EKeys::One)               return ShadowKey_1;
        if (Key == EKeys::Two)               return ShadowKey_2;
        if (Key == EKeys::Three)             return ShadowKey_3;
        if (Key == EKeys::Four)              return ShadowKey_4;
        if (Key == EKeys::Five)              return ShadowKey_5;
        if (Key == EKeys::Six)               return ShadowKey_6;
        if (Key == EKeys::Seven)             return ShadowKey_7;
        if (Key == EKeys::Eight)             return ShadowKey_8;
        if (Key == EKeys::Nine)              return ShadowKey_9;

        if (Key == EKeys::A)                 return ShadowKey_A;
        if (Key == EKeys::B)                 return ShadowKey_B;
        if (Key == EKeys::C)                 return ShadowKey_C;
        if (Key == EKeys::D)                 return ShadowKey_D;
        if (Key == EKeys::E)                 return ShadowKey_E;
        if (Key == EKeys::F)                 return ShadowKey_F;
        if (Key == EKeys::G)                 return ShadowKey_G;
        if (Key == EKeys::H)                 return ShadowKey_H;
        if (Key == EKeys::I)                 return ShadowKey_I;
        if (Key == EKeys::J)                 return ShadowKey_J;
        if (Key == EKeys::K)                 return ShadowKey_K;
        if (Key == EKeys::L)                 return ShadowKey_L;
        if (Key == EKeys::M)                 return ShadowKey_M;
        if (Key == EKeys::N)                 return ShadowKey_N;
        if (Key == EKeys::O)                 return ShadowKey_O;
        if (Key == EKeys::P)                 return ShadowKey_P;
        if (Key == EKeys::Q)                 return ShadowKey_Q;
        if (Key == EKeys::R)                 return ShadowKey_R;
        if (Key == EKeys::S)                 return ShadowKey_S;
        if (Key == EKeys::T)                 return ShadowKey_T;
        if (Key == EKeys::U)                 return ShadowKey_U;
        if (Key == EKeys::V)                 return ShadowKey_V;
        if (Key == EKeys::W)                 return ShadowKey_W;
        if (Key == EKeys::X)                 return ShadowKey_X;
        if (Key == EKeys::Y)                 return ShadowKey_Y;
        if (Key == EKeys::Z)                 return ShadowKey_Z;

        if (Key == EKeys::F1)                return ShadowKey_F1;
        if (Key == EKeys::F2)                return ShadowKey_F2;
        if (Key == EKeys::F3)                return ShadowKey_F3;
        if (Key == EKeys::F4)                return ShadowKey_F4;
        if (Key == EKeys::F5)                return ShadowKey_F5;
        if (Key == EKeys::F6)                return ShadowKey_F6;
        if (Key == EKeys::F7)                return ShadowKey_F7;
        if (Key == EKeys::F8)                return ShadowKey_F8;
        if (Key == EKeys::F9)                return ShadowKey_F9;
        if (Key == EKeys::F10)               return ShadowKey_F10;
        if (Key == EKeys::F11)               return ShadowKey_F11;
        if (Key == EKeys::F12)               return ShadowKey_F12;

        if (Key == EKeys::NumPadZero)        return ShadowKey_Keypad0;
        if (Key == EKeys::NumPadOne)         return ShadowKey_Keypad1;
        if (Key == EKeys::NumPadTwo)         return ShadowKey_Keypad2;
        if (Key == EKeys::NumPadThree)       return ShadowKey_Keypad3;
        if (Key == EKeys::NumPadFour)        return ShadowKey_Keypad4;
        if (Key == EKeys::NumPadFive)        return ShadowKey_Keypad5;
        if (Key == EKeys::NumPadSix)         return ShadowKey_Keypad6;
        if (Key == EKeys::NumPadSeven)       return ShadowKey_Keypad7;
        if (Key == EKeys::NumPadEight)       return ShadowKey_Keypad8;
        if (Key == EKeys::NumPadNine)        return ShadowKey_Keypad9;
        if (Key == EKeys::Decimal)           return ShadowKey_KeypadDecimal;
        if (Key == EKeys::Divide)            return ShadowKey_KeypadDivide;
        if (Key == EKeys::Multiply)          return ShadowKey_KeypadMultiply;
        if (Key == EKeys::Subtract)          return ShadowKey_KeypadSubtract;
        if (Key == EKeys::Add)               return ShadowKey_KeypadAdd;

        if (Key == EKeys::Apostrophe)        return ShadowKey_Apostrophe;
        if (Key == EKeys::Comma)             return ShadowKey_Comma;
        if (Key == EKeys::Hyphen)            return ShadowKey_Minus;
        if (Key == EKeys::Period)            return ShadowKey_Period;
        if (Key == EKeys::Slash)             return ShadowKey_Slash;
        if (Key == EKeys::Semicolon)         return ShadowKey_Semicolon;
        if (Key == EKeys::Equals)            return ShadowKey_Equal;
        if (Key == EKeys::LeftBracket)       return ShadowKey_LeftBracket;
        if (Key == EKeys::Backslash)         return ShadowKey_Backslash;
        if (Key == EKeys::RightBracket)      return ShadowKey_RightBracket;
        if (Key == EKeys::Tilde)             return ShadowKey_GraveAccent;

        // 单字符键名兜底映射
        FString NameStr = Key.GetFName().ToString();
        if (NameStr.Len() == 1) {
            TCHAR Ch = NameStr[0];
            if (Ch >= 'a' && Ch <= 'z') {
                return ShadowKey_A + static_cast<ShadowKey>(Ch - 'a');
            }
            if (Ch >= 'A' && Ch <= 'Z') {
                return ShadowKey_A + static_cast<ShadowKey>(Ch - 'A');
            }
            if (Ch >= '0' && Ch <= '9') {
                return ShadowKey_0 + static_cast<ShadowKey>(Ch - '0');
            }
        }

        return ShadowKey_None;
    }

    // 原生统一输入处理实现
    inline bool Native_InputKey(const FInputKeyEventArgs& EventArgs, bool bMenuOpen) {
        ShadowKey key = Native_GetShadowKey(EventArgs.Key);

        // 菜单关闭时，响应已注册的全局热键状态更新并放行给游戏
        if (!bMenuOpen) {
            if (key != ShadowKey_None && IsHotkeyRegistered(key)) {
                if (EventArgs.Event == IE_Pressed || EventArgs.Event == IE_Repeat) {
                    Shadow::AddKeyEvent(key, true, EventArgs.Event == IE_Repeat);
                }
                else if (EventArgs.Event == IE_Released) {
                    Shadow::AddKeyEvent(key, false);
                }
            }
            return false;
        }

        // 同步修饰键
        if (FSlateApplication::IsInitialized()) {
            const FModifierKeysState& ModifierKeys = FSlateApplication::Get().GetModifierKeys();
            if (ModifierKeys.IsControlDown()) {
                if (!Shadow::g_Ctx.KeyStates[ShadowKey_RightCtrl]) {
                    Shadow::g_Ctx.KeyStates[ShadowKey_LeftCtrl] = true;
                }
            }
            else {
                Shadow::g_Ctx.KeyStates[ShadowKey_LeftCtrl] = false;
                Shadow::g_Ctx.KeyStates[ShadowKey_RightCtrl] = false;
            }

            if (ModifierKeys.IsShiftDown()) {
                if (!Shadow::g_Ctx.KeyStates[ShadowKey_RightShift]) {
                    Shadow::g_Ctx.KeyStates[ShadowKey_LeftShift] = true;
                }
            }
            else {
                Shadow::g_Ctx.KeyStates[ShadowKey_LeftShift] = false;
                Shadow::g_Ctx.KeyStates[ShadowKey_RightShift] = false;
            }

            if (ModifierKeys.IsAltDown()) {
                if (!Shadow::g_Ctx.KeyStates[ShadowKey_RightAlt]) {
                    Shadow::g_Ctx.KeyStates[ShadowKey_LeftAlt] = true;
                }
            }
            else {
                Shadow::g_Ctx.KeyStates[ShadowKey_LeftAlt] = false;
                Shadow::g_Ctx.KeyStates[ShadowKey_RightAlt] = false;
            }
        }

        bool bIsMouseKey = (EventArgs.Key == EKeys::LeftMouseButton ||
            EventArgs.Key == EKeys::RightMouseButton ||
            EventArgs.Key == EKeys::MiddleMouseButton ||
            EventArgs.Key == EKeys::ThumbMouseButton ||
            EventArgs.Key == EKeys::ThumbMouseButton2);

        // 鼠标按键处理
        if (bIsMouseKey) {
            ShadowMouseButton mouseBtn = ShadowMouseButton_Left;
            if (EventArgs.Key == EKeys::RightMouseButton)       mouseBtn = ShadowMouseButton_Right;
            else if (EventArgs.Key == EKeys::MiddleMouseButton) mouseBtn = ShadowMouseButton_Middle;
            else if (EventArgs.Key == EKeys::ThumbMouseButton)  mouseBtn = 3;
            else if (EventArgs.Key == EKeys::ThumbMouseButton2) mouseBtn = 4;

            if (EventArgs.Event == IE_Pressed || EventArgs.Event == IE_DoubleClick) {
                Native_UpdateMousePos(EventArgs.Viewport);
                Shadow::AddMouseButtonEvent(mouseBtn, true);
            }
            else if (EventArgs.Event == IE_Released) {
                Shadow::AddMouseButtonEvent(mouseBtn, false);
            }

            return true;
        }

        // 键盘按键与连击事件处理
        if (key != ShadowKey_None) {
            if (EventArgs.Event == IE_Pressed || EventArgs.Event == IE_Repeat) {
                bool isRepeat = (EventArgs.Event == IE_Repeat);
                if (Shadow::AddKeyEvent(key, true, isRepeat)) {
                    return true;
                }

                if (Shadow::g_Ctx.ActiveInputId == 0 && Native_IsKeyAllowed(key)) {
                    return false;
                }
                return true;
            }
            else if (EventArgs.Event == IE_Released) {
                Shadow::AddKeyEvent(key, false);

                if (Shadow::g_Ctx.ActiveInputId == 0 && Native_IsKeyAllowed(key)) {
                    return false;
                }
                return true;
            }
        }

        return true;
    }

    inline bool Native_InputAxis(FViewport* InViewport, FInputDeviceId InputDevice, FKey Key, float Delta, float DeltaTime, int32 NumSamples, bool bGamepad, bool bMenuOpen) {
        (void)InViewport;
        (void)InputDevice;
        (void)DeltaTime;
        (void)NumSamples;
        (void)bGamepad;

        if (!bMenuOpen) {
            return false;
        }

        // 鼠标滚轮响应
        if (Key == EKeys::MouseWheelAxis) {
            Shadow::AddMouseWheelEvent(Delta);
            return true;
        }

        return true;
    }

    inline bool Native_InputChar(FViewport* InViewport, int32 ControllerId, TCHAR Character, bool bMenuOpen) {
        (void)InViewport;
        (void)ControllerId;

        if (!bMenuOpen) {
            return false;
        }

        // 传递可打印字符（支持中文、日文及 UTF-16 代理对等完整 Unicode）
        if constexpr (sizeof(TCHAR) == 2) {
            Shadow::AddInputCharacterUTF16(static_cast<unsigned short>(Character));
        }
        else {
            Shadow::AddInputCharacter(static_cast<unsigned int>(Character));
        }

        return true;
    }
} // namespace Shadow