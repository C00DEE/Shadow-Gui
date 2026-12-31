#pragma once
// #include <windows.h>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <cmath>
#include <deque>
#include <filesystem>
#include <fstream>
#include <algorithm>
#include <atomic>

#include "../external/CppSDK/SDK/Basic.hpp"
#include "../external/CppSDK/SDK/CoreUObject_classes.hpp"
#include "../external/CppSDK/SDK/Engine_classes.hpp"
#include "Shadow_Texture.h"
#include "Shadow.h"

namespace Shadow {
    // 纹理退役池初始预留容量
    constexpr size_t TEXTURE_RETIRED_POOL_RESERVE = 64;

    // UFunction 标志位定义
    constexpr int32_t FUNCTION_FLAG_NATIVE = 0x00000400; // FUNC_Native

    // 通用标志位定义 (UObject Flags & Internal GC Flags)
    constexpr uint32_t OBJECT_FLAG_PUBLIC = 0x00000001; // RF_Public
    constexpr uint32_t OBJECT_FLAG_STANDALONE = 0x00000002; // RF_Standalone
    constexpr uint32_t OBJECT_FLAG_TRANSIENT = 0x00000040; // RF_Transient
    constexpr uint32_t OBJECT_FLAG_TAG_GARBAGE_TEMP = 0x00000100; // RF_TagGarbageTemp
    constexpr uint32_t OBJECT_FLAG_DESTROYED_MASK = 0x40000000 | 0x80000000; // RF_BeginDestroyed | RF_FinishDestroyed

    constexpr int32_t INTERNAL_FLAG_NONE = 0;
    constexpr int32_t INTERNAL_FLAG_GARBAGE = 1 << 27; // 0x08000000
    constexpr int32_t INTERNAL_FLAG_PERSISTENT_GARBAGE = 1 << 28; // 0x10000000
    constexpr int32_t INTERNAL_FLAG_ROOTSET = 1 << 30; // 0x40000000
    constexpr int32_t INTERNAL_FLAG_PENDING_KILL = 1 << 31; // 0x80000000

    constexpr int32_t INTERNAL_FLAGS_GARBAGE_MASK =
        INTERNAL_FLAG_GARBAGE |
        INTERNAL_FLAG_PERSISTENT_GARBAGE |
        INTERNAL_FLAG_PENDING_KILL;

    // UE5.8+ 检测与 EInternalObjectFlags 标志位定义
    constexpr int32_t UE58_INTERNAL_FLAG_GARBAGE = 1 << 21;     // 0x00200000
    constexpr int32_t UE58_INTERNAL_FLAG_UNREACHABLE = 1 << 28; // 0x10000000
    constexpr int32_t UE58_INTERNAL_FLAG_ROOTSET = 1 << 30;     // 0x40000000

    constexpr int32_t UE58_INTERNAL_FLAGS_GARBAGE_MASK =
        UE58_INTERNAL_FLAG_GARBAGE |
        UE58_INTERNAL_FLAG_UNREACHABLE;

    // 几何数学常量
    constexpr float MATH_PI = 3.14159265358979323846f;
    constexpr float RAD_TO_DEG = 180.0f / MATH_PI;
    constexpr float TRIANGLE_LINE_EPSILON = 0.5f;
    constexpr float TRIANGLE_INTERPOLATE_EPSILON = 0.001f;

    // CPU 抗锯齿配置常量
    constexpr float AA_FRINGE_SIZE = 1.0f;
    constexpr float AA_HALF_FRINGE_SIZE = 0.5f;
    constexpr float AA_GEOM_EPSILON = 1e-4f;
    constexpr float AA_AXIS_ALIGN_EPSILON = 1e-3f;
    constexpr float AA_COVERAGE_EPSILON = 1e-3f;
    constexpr float AA_FULL_COVERAGE_THRESHOLD = 1.0f - 1e-3f;
    constexpr float AA_TRIANGLE_QUANT_STEP = 1.0f / 32.0f;
    constexpr float AA_LINE_QUANT_STEP = 1.0f / 32.0f;
    constexpr float AA_TRIANGLE_MITER_MIN_DOT = 0.1f;
    constexpr float AA_TRIANGLE_MITER_MAX_LIMIT = 2.5f;
    constexpr float AA_THICKNESS_HALF_RATIO = 0.5f;
    constexpr int AA_MAX_CLIP_POLY_VERTS = 12;

    constexpr float DUMPER7_DEFAULT_GAMMA = 1.0f;
    constexpr float DUMPER7_MIN_GAMMA_DIFF = 0.0001f;

    // 通用底层 FUObjectItem 映射与探针
    struct FUObjectItemInternal {
        SDK::UObject* Object;
        int32_t       Flags;
        int32_t       ClusterRootIndex;
        int32_t       SerialNumber;
    };

    static_assert(sizeof(FUObjectItemInternal) == sizeof(SDK::FUObjectItem),
        "FUObjectItem size mismatch! Please verify SDK::FUObjectItem");

    // UE5.8+ 底层 FUObjectItem 内存布局映射 (24 字节)
    struct FUObjectItemUE58 {
        int32_t       RefCount;
        int32_t       Flags;
        SDK::UObject* Object;
        int32_t       SerialNumber;
        int32_t       ClusterRootIndex;
    };

    static_assert(sizeof(FUObjectItemUE58) == sizeof(SDK::FUObjectItem),
        "FUObjectItemUE58 size mismatch! Please verify SDK::FUObjectItem");

    // 虚幻引擎原生底层 FScriptArray 内存布局映射 (16 字节)
    struct FScriptArrayHelper {
        void* Data = nullptr;
        int32_t NumElements = 0;
        int32_t MaxElements = 0;
    };
    static_assert(sizeof(FScriptArrayHelper) == 0x10, "FScriptArrayHelper size mismatch!");

    // 映射 UKismetRenderingLibrary::ImportBufferAsTexture2D 调用的原生 Parms 结构体 (32 字节)
    struct FImportBufferAsTexture2DParams {
        SDK::UObject* WorldContextObject;
        FScriptArrayHelper ImageBuffer;
        SDK::UTexture2D* ReturnValue;
    };
    static_assert(sizeof(FImportBufferAsTexture2DParams) == 0x20, "FImportBufferAsTexture2DParams size mismatch!");

    // 后端状态与对象池
    inline SDK::UCanvas* s_CurrentCanvas = nullptr;
    inline double s_RealTimeSeconds = 0.0;
    inline double s_DeltaTime = 0.0;

    inline SDK::UWorld* s_CachedWorld = nullptr;
    inline std::unordered_map<const void*, SDK::UTexture2D*> s_BufferTextureCache;
    inline std::unordered_map<std::wstring, SDK::UTexture2D*> s_FileTextureCache;
    inline std::vector<SDK::UTexture2D*> s_RetiredTextures;

    inline std::unordered_set<std::wstring> s_PermanentPathPool;
    inline std::unordered_map<std::wstring, SDK::UFont*> s_FileFontCache;
    inline std::unordered_map<const void*, SDK::UFont*> s_BufferFontCache;
    inline std::deque<SDK::FTypefaceEntry> s_PermanentTypefaceEntries;
    inline std::unordered_map<SDK::UFont*, int32_t> s_FontOriginalSizes;

    // 避开 Dumper-7 的 SDK::TArray 内存泄露，直接构造虚幻引擎底层参数布局调用 ProcessEvent
    inline SDK::UTexture2D* ImportBufferAsTexture2D(SDK::UWorld* World, const unsigned char* BufferData, size_t BufferSize) {
        if (!World || !BufferData || BufferSize == 0) {
            return nullptr;
        }

        static SDK::UFunction* Func = nullptr;
        if (!Func) {
            SDK::UClass* Clazz = SDK::UKismetRenderingLibrary::StaticClass();
            if (Clazz) {
                Func = Clazz->GetFunction("KismetRenderingLibrary", "ImportBufferAsTexture2D");
            }
            if (!Func) {
                Func = static_cast<SDK::UFunction*>(SDK::UObject::FindObjectFastImpl("ImportBufferAsTexture2D"));
            }
        }

        if (!Func) {
            return nullptr;
        }

        SDK::UObject* DefaultObj = SDK::UKismetRenderingLibrary::GetDefaultObj();
        if (!DefaultObj) {
            return nullptr;
        }

        FImportBufferAsTexture2DParams Parms{};
        Parms.WorldContextObject = World;
        Parms.ImageBuffer.Data = const_cast<unsigned char*>(BufferData);
        Parms.ImageBuffer.NumElements = static_cast<int32_t>(BufferSize);
        Parms.ImageBuffer.MaxElements = static_cast<int32_t>(BufferSize);
        Parms.ReturnValue = nullptr;

        const auto OriginalFlags = Func->FunctionFlags;
        Func->FunctionFlags |= FUNCTION_FLAG_NATIVE;

        DefaultObj->ProcessEvent(Func, &Parms);

        Func->FunctionFlags = OriginalFlags;

        return Parms.ReturnValue;
    }

    inline SDK::FUObjectItem* GetRawObjectItem(SDK::UObject* Obj) {
        if (!Obj) {
            return nullptr;
        }

        SDK::TUObjectArray* ObjectsArray = SDK::UObject::GObjects.GetTypedPtr();
        if (!ObjectsArray) {
            return nullptr;
        }

        const int32_t Index = Obj->Index;
        if (Index < 0 || Index >= ObjectsArray->NumElements) {
            return nullptr;
        }

        const int32_t ChunkIndex = Index / SDK::TUObjectArray::ElementsPerChunk;
        const int32_t InChunkIdx = Index % SDK::TUObjectArray::ElementsPerChunk;

        if (ObjectsArray->NumChunks > 0 && ChunkIndex >= ObjectsArray->NumChunks) {
            return nullptr;
        }

        SDK::FUObjectItem** DecryptedChunks = ObjectsArray->GetDecrytedObjPtr();
        if (!DecryptedChunks) {
            return nullptr;
        }

        SDK::FUObjectItem* ChunkPtr = DecryptedChunks[ChunkIndex];
        if (!ChunkPtr) {
            return nullptr;
        }

        return &ChunkPtr[InChunkIdx];
    }

    inline FUObjectItemInternal* GetObjectItem(SDK::UObject* Obj) {
        return reinterpret_cast<FUObjectItemInternal*>(GetRawObjectItem(Obj));
    }

    inline FUObjectItemUE58* GetObjectItemUE58(SDK::UObject* Obj) {
        return reinterpret_cast<FUObjectItemUE58*>(GetRawObjectItem(Obj));
    }

    enum class UObjectItemLayout : int32_t {
        Unknown = 0,
        Classic = 1,
        ModernUE58 = 2
    };

    inline std::atomic<int32_t> s_ObjectItemLayout{ static_cast<int32_t>(UObjectItemLayout::Unknown) };

    inline UObjectItemLayout TryProbeObjectItemLayout(SDK::UObject* Candidate) {
        if (!Candidate) {
            return UObjectItemLayout::Unknown;
        }

        SDK::FUObjectItem* Raw = GetRawObjectItem(Candidate);
        if (!Raw) {
            return UObjectItemLayout::Unknown;
        }

        const auto* Classic = reinterpret_cast<const FUObjectItemInternal*>(Raw);
        if (Classic->Object == Candidate) {
            return UObjectItemLayout::Classic;
        }

        const auto* Modern = reinterpret_cast<const FUObjectItemUE58*>(Raw);
        if (Modern->Object == Candidate) {
            return UObjectItemLayout::ModernUE58;
        }

        return UObjectItemLayout::Unknown;
    }

    inline bool IsUE58UObjectItemLayout(SDK::UObject* HintObj = nullptr) {
        const int32_t Cached = s_ObjectItemLayout.load(std::memory_order_acquire);
        if (Cached != static_cast<int32_t>(UObjectItemLayout::Unknown)) {
            return Cached == static_cast<int32_t>(UObjectItemLayout::ModernUE58);
        }

        SDK::UObject* Candidates[] = {
            HintObj,
            static_cast<SDK::UObject*>(SDK::UFont::StaticClass()),
            static_cast<SDK::UObject*>(SDK::UEngine::GetEngine()),
            static_cast<SDK::UObject*>(SDK::UWorld::GetWorld())
        };

        for (SDK::UObject* Candidate : Candidates) {
            const UObjectItemLayout Detected = TryProbeObjectItemLayout(Candidate);
            if (Detected != UObjectItemLayout::Unknown) {
                s_ObjectItemLayout.store(static_cast<int32_t>(Detected), std::memory_order_release);
                return Detected == UObjectItemLayout::ModernUE58;
            }
        }

        return false;
    }

    // 判断 Texture 是否处于存活可渲染状态
    inline bool IsObjectAliveAndValid(SDK::UObject* Obj) {
        if (!Obj) {
            return false;
        }

        const uint32_t ObjFlags = *reinterpret_cast<uint32_t*>(&Obj->Flags);
        if (ObjFlags & OBJECT_FLAG_DESTROYED_MASK) {
            return false;
        }

        if (IsUE58UObjectItemLayout(Obj)) {
            FUObjectItemUE58* Item = GetObjectItemUE58(Obj);
            if (Item) {
                // 如果对象被 GhostObject 隐藏过，Item->Object 会变为 nullptr。
                // 只要它没有被其他新对象占用，我们就认为该对象依然存活。
                if (Item->Object != nullptr && Item->Object != Obj) {
                    return false;
                }
                if (Item->Flags & UE58_INTERNAL_FLAGS_GARBAGE_MASK) {
                    return false;
                }
            }
            return true;
        }

        FUObjectItemInternal* Item = GetObjectItem(Obj);
        if (Item) {
            // 如果对象被 GhostObject 隐藏过，Item->Object 会变为 nullptr。
            // 只要它没有被其他新对象占用，我们就认为该对象依然存活。
            if (Item->Object != nullptr && Item->Object != Obj) {
                return false;
            }
            if (Item->Flags & INTERNAL_FLAGS_GARBAGE_MASK) {
                return false;
            }
        }

        return true;
    }

    // 剔除瞬态标志，打上 Standalone 与 RootSet
    inline void InternalSolidifyBase(SDK::UObject* Obj) {
        if (!Obj) {
            return;
        }

        *(uint32_t*)(&Obj->Flags) &= ~(OBJECT_FLAG_TRANSIENT | OBJECT_FLAG_TAG_GARBAGE_TEMP);
        *(uint32_t*)(&Obj->Flags) |= (OBJECT_FLAG_PUBLIC | OBJECT_FLAG_STANDALONE);

        if (IsUE58UObjectItemLayout(Obj)) {
            FUObjectItemUE58* Item = GetObjectItemUE58(Obj);
            if (Item && Item->Object == Obj) {
                Item->Flags &= ~UE58_INTERNAL_FLAGS_GARBAGE_MASK;
                Item->Flags |= UE58_INTERNAL_FLAG_ROOTSET;
            }
            return;
        }

        FUObjectItemInternal* Item = GetObjectItem(Obj);
        if (Item && Item->Object == Obj) {
            Item->Flags &= ~INTERNAL_FLAGS_GARBAGE_MASK;
            Item->Flags |= INTERNAL_FLAG_ROOTSET;
        }
    }

    // 将对象从全局池中抹除，使引擎在退出时彻底忽略它，阻止 FMemory::Free 释放 CRT 内存
    inline void GhostObject(SDK::UObject* Obj) {
        if (!Obj) {
            return;
        }

        if (IsUE58UObjectItemLayout(Obj)) {
            FUObjectItemUE58* Item = GetObjectItemUE58(Obj);
            if (Item && Item->Object == Obj) {
                Item->Object = nullptr; // 引擎从此失去对该对象的记忆
                Item->Flags = 0;
                Item->RefCount = 0;
            }
            return;
        }

        FUObjectItemInternal* Item = GetObjectItem(Obj);
        if (Item && Item->Object == Obj) {
            Item->Object = nullptr; // 引擎从此失去对该对象的记忆
            Item->Flags = 0;
        }
    }

    // 针对 Texture2D 的专用固化（包含显存流送与 UI 组别锁定）
    inline void SolidifyTexture(SDK::UTexture2D* Texture) {
        if (!Texture) {
            return;
        }

        InternalSolidifyBase(Texture);
        Texture->bTemporarilyDisableStreaming = 1;
        Texture->NeverStream = 1; // 永久禁止流送系统卸载纹理资源
        Texture->LODGroup = SDK::ETextureGroup::TEXTUREGROUP_UI;

        // 将纹理从全局对象数组中隐藏，防止引擎 GC 回收其内存并复用地址导致纹理互换
        GhostObject(Texture);
    }

    // 移除 Standalone 与 RootSet 标志，允许引擎 GC 正常回收对象
    inline void InternalUnsolidifyBase(SDK::UObject* Obj) {
        if (!Obj) {
            return;
        }

        *(uint32_t*)(&Obj->Flags) &= ~(OBJECT_FLAG_PUBLIC | OBJECT_FLAG_STANDALONE);
        *(uint32_t*)(&Obj->Flags) |= OBJECT_FLAG_TRANSIENT;

        if (IsUE58UObjectItemLayout(Obj)) {
            FUObjectItemUE58* Item = GetObjectItemUE58(Obj);
            if (Item && Item->Object == Obj) {
                Item->Flags &= ~UE58_INTERNAL_FLAG_ROOTSET;
            }
            return;
        }

        FUObjectItemInternal* Item = GetObjectItem(Obj);
        if (Item && Item->Object == Obj) {
            Item->Flags &= ~INTERNAL_FLAG_ROOTSET;
        }
    }

    // 针对 Texture2D 的解除固化（恢复显存流送限制并允许 GC 回收）
    inline void UnsolidifyTexture(SDK::UTexture2D* Texture) {
        if (!Texture) {
            return;
        }

        InternalUnsolidifyBase(Texture);
        Texture->bTemporarilyDisableStreaming = 0;
    }

    // 将旧缓存中的纹理指针移入退役池。
    inline void RetireTexturePointer(SDK::UTexture2D* Texture) {
        if (!Texture) {
            return;
        }

        if (s_RetiredTextures.capacity() < TEXTURE_RETIRED_POOL_RESERVE) {
            s_RetiredTextures.reserve(TEXTURE_RETIRED_POOL_RESERVE);
        }

        s_RetiredTextures.push_back(Texture);
    }

    // 检查并自动维护 World 变动（关卡切换时清空易失的 Texture 显存缓存）
    inline SDK::UWorld* GetReadyWorld() {
        SDK::UWorld* CurrentWorld = SDK::UWorld::GetWorld();
        if (!CurrentWorld || !CurrentWorld->OwningGameInstance || !CurrentWorld->PersistentLevel) {
            return nullptr;
        }

        if (CurrentWorld != s_CachedWorld) {
            s_CachedWorld = CurrentWorld;
            for (auto& Pair : s_BufferTextureCache) {
                RetireTexturePointer(Pair.second);
            }
            s_BufferTextureCache.clear();

            for (auto& Pair : s_FileTextureCache) {
                RetireTexturePointer(Pair.second);
            }
            s_FileTextureCache.clear();
        }

        return CurrentWorld;
    }

    // 获取持久化 Outer 容器
    inline SDK::UObject* GetPersistentOuter() {
        SDK::UObject* TransientPkg = SDK::UObject::FindObjectFastImpl("Transient");
        if (TransientPkg) {
            return TransientPkg;
        }

        SDK::UWorld* World = SDK::UWorld::GetWorld();
        if (World && World->OwningGameInstance) {
            return World->OwningGameInstance;
        }

        return World;
    }

    // 永久缓存字符串指针，杜绝 FreeType 读取到悬垂路径
    inline const wchar_t* GetPermanentPathPtr(const std::wstring& Path) {
        auto Pair = s_PermanentPathPool.insert(Path);
        return Pair.first->c_str();
    }

    // 创建 Slate 专用的全局持久 Runtime UFont 实例
    inline SDK::UFont* CreatePermanentRuntimeFont() {
        SDK::UClass* FontClass = SDK::UFont::StaticClass();
        if (!FontClass) {
            return nullptr;
        }

        SDK::UObject* Outer = GetPersistentOuter();
        if (!Outer) {
            return nullptr;
        }

        SDK::UObject* NewObj = SDK::UGameplayStatics::SpawnObject(FontClass, Outer);
        return static_cast<SDK::UFont*>(NewObj);
    }

    struct ScopedFontScale {
        SDK::UFont* Font = nullptr;
        int32_t OriginalSize = 0;
        bool NoSDF = false;
        float CalculatedScale = 1.0f;

        ScopedFontScale(SDK::UFont* font, float fontScale = 1.0f, bool noSDF = false) {
            if (!font) return;
            Font = font;
            NoSDF = noSDF;

            // 查找或记录该字体最初的未缩放基础字号
            auto it = s_FontOriginalSizes.find(font);
            if (it == s_FontOriginalSizes.end()) {
                OriginalSize = font->LegacyFontSize;
                s_FontOriginalSizes[font] = OriginalSize;
            }
            else {
                OriginalSize = it->second;
            }

            const auto& style = Shadow::GetStyle();
            int32_t baseSize = OriginalSize > 0 ? OriginalSize : static_cast<int32_t>(style.FallbackFontSize);
            float finalScale = fontScale * style.FontScaleDpi;

            if (NoSDF) {
                if (font->LegacyFontSize != static_cast<int32_t>(style.NoSDFFontBaseSize)) {
                    font->LegacyFontSize = static_cast<int32_t>(style.NoSDFFontBaseSize);
                }
                float desiredSize = std::clamp(static_cast<float>(baseSize) * finalScale, style.FontSizeMin, style.FontSizeMax);
                CalculatedScale = desiredSize / style.NoSDFFontBaseSize;
            }
            else {
                int32_t targetSize = std::clamp(static_cast<int32_t>(baseSize * finalScale), static_cast<int32_t>(style.FontSizeMin), static_cast<int32_t>(style.FontSizeMax));
                font->LegacyFontSize = targetSize;
                CalculatedScale = 1.0f;
            }
        }

        ~ScopedFontScale() {
            if (Font && !NoSDF) {
                Font->LegacyFontSize = OriginalSize;
            }
        }
    };

    // 后端资源加载真实实现函数
    inline ShadowTexture Dumper7_LoadTextureFromBuffer(const unsigned char* BufferData, size_t BufferSize) {
        if (!BufferData || BufferSize == 0) {
            return ShadowTexture{};
        }

        SDK::UWorld* World = GetReadyWorld();
        if (!World) {
            return ShadowTexture{};
        }

        auto It = s_BufferTextureCache.find(BufferData);
        if (It != s_BufferTextureCache.end()) {
            if (IsObjectAliveAndValid(It->second)) {
                return ShadowTexture{ It->second };
            }
            s_BufferTextureCache.erase(It);
        }

        SDK::UTexture2D* LoadedTexture = ImportBufferAsTexture2D(World, BufferData, BufferSize);

        if (LoadedTexture) {
            SolidifyTexture(LoadedTexture);
            s_BufferTextureCache[BufferData] = LoadedTexture;
        }

        return ShadowTexture{ LoadedTexture };
    }

    inline ShadowTexture Dumper7_LoadTextureFromFile(const wchar_t* FilePath) {
        if (!FilePath) {
            return ShadowTexture{};
        }

        SDK::UWorld* World = GetReadyWorld();
        if (!World) {
            return ShadowTexture{};
        }

        auto It = s_FileTextureCache.find(FilePath);
        if (It != s_FileTextureCache.end()) {
            return ShadowTexture{ It->second };
        }

        SDK::FString PathStr(FilePath);
        SDK::UTexture2D* LoadedTexture = SDK::UKismetRenderingLibrary::ImportFileAsTexture2D(World, PathStr);
        if (LoadedTexture) {
            SolidifyTexture(LoadedTexture);
            s_FileTextureCache[FilePath] = LoadedTexture;
        }

        return ShadowTexture{ LoadedTexture };
    }

    inline ShadowFont Dumper7_LoadFontFromFile(const wchar_t* FilePath, int32_t FontSize = DEFAULT_FONT_SIZE) {
        if (!FilePath) {
            return ShadowFont{};
        }

        auto It = s_FileFontCache.find(FilePath);
        if (It != s_FileFontCache.end()) {
            return ShadowFont{ It->second };
        }

        SDK::UFont* NewFont = CreatePermanentRuntimeFont();
        if (!NewFont) {
            return ShadowFont{};
        }

        NewFont->FontCacheType = SDK::EFontCacheType::Runtime;

        if (FontSize >= MIN_VALID_FONT_SIZE) {
            NewFont->LegacyFontSize = FontSize;
        }

        const wchar_t* SafePathPtr = GetPermanentPathPtr(FilePath);

        SDK::FTypefaceEntry& Entry = s_PermanentTypefaceEntries.emplace_back();
        Entry.Name = SDK::FName();
        Entry.Font.FontFilename = SDK::FString(SafePathPtr);
        Entry.Font.Hinting = SDK::EFontHinting::Default;
        Entry.Font.LoadingPolicy = SDK::EFontLoadingPolicy::LazyLoad;
        Entry.Font.SubFaceIndex = 0;
        Entry.Font.FontFaceAsset = nullptr;

        *reinterpret_cast<FScriptArrayHelper*>(&NewFont->CompositeFont.DefaultTypeface.Fonts) = { &Entry, 1, 1 };

        GhostObject(NewFont);
        s_FileFontCache[FilePath] = NewFont;

        return ShadowFont{ NewFont };
    }

    inline ShadowFont Dumper7_LoadFontFromBuffer(const unsigned char* BufferData, size_t BufferSize, int32_t FontSize = DEFAULT_FONT_SIZE) {
        if (!BufferData || BufferSize == 0) {
            return ShadowFont{};
        }

        auto It = s_BufferFontCache.find(BufferData);
        if (It != s_BufferFontCache.end()) {
            return ShadowFont{ It->second };
        }

        std::filesystem::path TempDir = std::filesystem::temp_directory_path();
        std::wstring TempFileName = L"mod_font_" + std::to_wstring(reinterpret_cast<uintptr_t>(BufferData)) + L".ttf";
        std::filesystem::path TempFilePath = TempDir / TempFileName;

        if (!std::filesystem::exists(TempFilePath)) {
            std::ofstream Out(TempFilePath, std::ios::binary);
            if (!Out.is_open()) {
                return ShadowFont{};
            }
            Out.write(reinterpret_cast<const char*>(BufferData), BufferSize);
            Out.close();
        }

        ShadowFont LoadedFont = Dumper7_LoadFontFromFile(TempFilePath.c_str(), FontSize);
        if (LoadedFont) {
            s_BufferFontCache[BufferData] = static_cast<SDK::UFont*>(LoadedFont.NativePtr);
        }

        return LoadedFont;
    }

    // 后端文本尺寸测量实现
    inline Vec2 Dumper7_MeasureText(ShadowFont shadowFont, float fontScale, bool noSDF, std::string_view text) {
        SDK::UFont* font = static_cast<SDK::UFont*>(shadowFont.NativePtr);
        if (!s_CurrentCanvas || !font || text.empty()) {
            return { 0.f, 0.f };
        }

        ScopedFontScale fontGuard(font, fontScale, noSDF);
        SDK::FVector2D scale{ fontGuard.CalculatedScale, fontGuard.CalculatedScale };

        std::wstring wstr = Shadow::ToWString(text);
        SDK::FVector2D size = s_CurrentCanvas->K2_TextSize(font, SDK::FString(wstr.c_str()), scale);
        return { static_cast<float>(size.X), static_cast<float>(size.Y) };
    }

    inline SDK::UTexture2D* GetCircleTexture(float radius) {
        if (radius <= 0.0f) return nullptr;
        float diameter = radius * 2.0f;
        if (diameter <= 16.0f) {
            return static_cast<SDK::UTexture2D*>(Dumper7_LoadTextureFromBuffer(Shadow_Texture::CircleFilled_16, sizeof(Shadow_Texture::CircleFilled_16)).NativePtr);
        }
        else if (diameter <= 32.0f) {
            return static_cast<SDK::UTexture2D*>(Dumper7_LoadTextureFromBuffer(Shadow_Texture::CircleFilled_32, sizeof(Shadow_Texture::CircleFilled_32)).NativePtr);
        }
        else if (diameter <= 64.0f) {
            return static_cast<SDK::UTexture2D*>(Dumper7_LoadTextureFromBuffer(Shadow_Texture::CircleFilled_64, sizeof(Shadow_Texture::CircleFilled_64)).NativePtr);
        }
        else if (diameter <= 128.0f) {
            return static_cast<SDK::UTexture2D*>(Dumper7_LoadTextureFromBuffer(Shadow_Texture::CircleFilled_128, sizeof(Shadow_Texture::CircleFilled_128)).NativePtr);
        }
        else if (diameter <= 256.0f) {
            return static_cast<SDK::UTexture2D*>(Dumper7_LoadTextureFromBuffer(Shadow_Texture::CircleFilled_256, sizeof(Shadow_Texture::CircleFilled_256)).NativePtr);
        }
        else if (diameter <= 512.0f) {
            return static_cast<SDK::UTexture2D*>(Dumper7_LoadTextureFromBuffer(Shadow_Texture::CircleFilled_512, sizeof(Shadow_Texture::CircleFilled_512)).NativePtr);
        }
        else {
            return static_cast<SDK::UTexture2D*>(Dumper7_LoadTextureFromBuffer(Shadow_Texture::CircleFilled_1024, sizeof(Shadow_Texture::CircleFilled_1024)).NativePtr);
        }
    }

    // 按覆盖率缩放颜色 Alpha
    inline Color Dumper7_ScaleColorAlpha(Color color, float coverage) {
        Color out = color;
        out.a *= std::clamp(coverage, 0.0f, 1.0f);
        return out;
    }

    // 使用覆盖率直接发射无纹理纯色矩形（调用链最终进入 InternalDrawRectFilled）
    inline void InternalDrawAACoverageRect(float x, float y, float w, float h, Color color, float coverage, bool clipEnabled, Vec2 clipMin, Vec2 clipMax) {
        if (!s_CurrentCanvas || w <= 0.0f || h <= 0.0f || coverage <= AA_COVERAGE_EPSILON) return;
        SDK::UTexture* tex = s_CurrentCanvas->DefaultTexture;
        if (!tex) return;

        Color drawCol = (coverage >= AA_FULL_COVERAGE_THRESHOLD) ? color : Dumper7_ScaleColorAlpha(color, coverage);
        if (drawCol.a <= AA_COVERAGE_EPSILON) return;

        if (clipEnabled) {
            if (x + w <= clipMin.x || x >= clipMax.x || y + h <= clipMin.y || y >= clipMax.y) return;
            if (x < clipMin.x) { w -= (clipMin.x - x); x = clipMin.x; }
            if (y < clipMin.y) { h -= (clipMin.y - y); y = clipMin.y; }
            if (x + w > clipMax.x) w = clipMax.x - x;
            if (y + h > clipMax.y) h = clipMax.y - y;
            if (w <= 0.0f || h <= 0.0f) return;
        }

        SDK::FLinearColor ueColor{ drawCol.r, drawCol.g, drawCol.b, drawCol.a };
        SDK::FVector2D uePos{ x, y };
        SDK::FVector2D ueSize{ w, h };

        s_CurrentCanvas->K2_DrawTexture(
            tex, uePos, ueSize,
            SDK::FVector2D{ 0.0f, 0.0f }, SDK::FVector2D{ 1.0f, 1.0f },
            ueColor, SDK::EBlendMode::BLEND_Translucent, 0.0f, SDK::FVector2D{ 0.0f, 0.0f }
        );
    }

    // 将逐行收集的全覆盖水平跨度按最大面积合并为二维矩形后统一发射，消除 1px 高条带接缝并降低 DrawCall
    template <typename EmitRectFn>
    inline void InternalEmitCoalescedSolidRects(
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
    inline void InternalDrawAxisAlignedLineAA(bool isHorizontal, float startAxis, float endAxis, float fixedCenter, float thickness, Color color, bool clipEnabled, Vec2 clipMin, Vec2 clipMax) {
        if (thickness <= 0.0f) return;
        if (startAxis > endAxis) std::swap(startAxis, endAxis);
        float len = endAxis - startAxis;
        if (len <= AA_GEOM_EPSILON) return;

        float halfThick = thickness * AA_THICKNESS_HALF_RATIO;
        float fringeExtent = (thickness >= AA_FRINGE_SIZE) ? (halfThick + AA_HALF_FRINGE_SIZE) : AA_FRINGE_SIZE;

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
            float cov = (thickness >= AA_FRINGE_SIZE)
                ? std::clamp(halfThick + AA_HALF_FRINGE_SIZE - dPerp, 0.0f, 1.0f)
                : (std::clamp(AA_FRINGE_SIZE - dPerp, 0.0f, 1.0f) * (thickness / AA_FRINGE_SIZE));

            if (cov >= AA_FULL_COVERAGE_THRESHOLD) {
                coreStart = std::min(coreStart, p);
                coreEnd = std::max(coreEnd, p + 1);
            }
            else if (cov > AA_COVERAGE_EPSILON) {
                if (isHorizontal) {
                    InternalDrawAACoverageRect(startAxis, static_cast<float>(p), len, 1.0f, color, cov, clipEnabled, clipMin, clipMax);
                }
                else {
                    InternalDrawAACoverageRect(static_cast<float>(p), startAxis, 1.0f, len, color, cov, clipEnabled, clipMin, clipMax);
                }
            }
        }

        if (coreStart < coreEnd) {
            float coreSpan = static_cast<float>(coreEnd - coreStart);
            if (isHorizontal) {
                InternalDrawAACoverageRect(startAxis, static_cast<float>(coreStart), len, coreSpan, color, 1.0f, clipEnabled, clipMin, clipMax);
            }
            else {
                InternalDrawAACoverageRect(static_cast<float>(coreStart), startAxis, coreSpan, len, color, 1.0f, clipEnabled, clipMin, clipMax);
            }
        }
    }

    // 圆角象限圆环解析抗锯齿光栅化（彻底消除圆弧分段棱角与接缝叠色）
    inline void InternalDrawCornerArcAA(Vec2 center, float radius, float thickness, Color color, int xMin, int xMax, int yMin, int yMax, bool clipEnabled, Vec2 clipMin, Vec2 clipMax) {
        if (radius <= 0.0f || thickness <= 0.0f) return;

        if (clipEnabled) {
            xMin = std::max(xMin, static_cast<int>(std::floor(clipMin.x)));
            xMax = std::min(xMax, static_cast<int>(std::ceil(clipMax.x)));
            yMin = std::max(yMin, static_cast<int>(std::floor(clipMin.y)));
            yMax = std::min(yMax, static_cast<int>(std::ceil(clipMax.y)));
        }
        if (xMin >= xMax || yMin >= yMax) return;

        float halfThick = thickness * AA_THICKNESS_HALF_RATIO;
        bool thinStroke = (thickness < AA_FRINGE_SIZE);
        float alphaScale = thinStroke ? (thickness / AA_FRINGE_SIZE) : 1.0f;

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
                    cov = std::clamp(AA_FRINGE_SIZE - std::abs(d - radius), 0.0f, 1.0f) * alphaScale;
                }
                else {
                    float dOut = (radius + halfThick) - d;
                    float dIn = d - (radius - halfThick);
                    float signedDist = (radius > halfThick) ? std::min(dOut, dIn) : dOut;
                    cov = std::clamp(signedDist + AA_HALF_FRINGE_SIZE, 0.0f, 1.0f);
                }

                if (cov <= AA_COVERAGE_EPSILON) cov = 0.0f;
                else if (cov >= AA_FULL_COVERAGE_THRESHOLD) cov = 1.0f;

                if (hasRun) {
                    bool runFull = (runCov >= AA_FULL_COVERAGE_THRESHOLD);
                    bool curFull = (cov >= AA_FULL_COVERAGE_THRESHOLD);
                    bool bothFull = (runFull && curFull);
                    bool closeCov = (!runFull && !curFull && cov > 0.0f && std::abs(cov - runCov) <= AA_LINE_QUANT_STEP);
                    if (bothFull || closeCov) {
                        continue;
                    }
                    InternalDrawAACoverageRect(static_cast<float>(runStart), static_cast<float>(y), static_cast<float>(x - runStart), 1.0f, color, runCov, clipEnabled, clipMin, clipMax);
                    hasRun = false;
                }

                if (cov > 0.0f) {
                    runStart = x;
                    runCov = cov;
                    hasRun = true;
                }
            }

            if (hasRun) {
                InternalDrawAACoverageRect(static_cast<float>(runStart), static_cast<float>(y), static_cast<float>(xMax - runStart), 1.0f, color, runCov, clipEnabled, clipMin, clipMax);
            }
        }
    }

    // 凸多边形单半平面裁剪（用于扫描带像素精确覆盖面积求解）
    inline int ClipConvexPolyAgainstAxisHalfPlane(const Vec2* inPts, int inCount, Vec2* outPts, int axis, bool keepGreater, float planeVal) {
        if (inCount < 3) return 0;
        int outCount = 0;

        auto Coord = [axis](const Vec2& p) -> float {
            return (axis == 0) ? p.x : p.y;
            };
        auto IsInside = [keepGreater, planeVal](float v) -> bool {
            return keepGreater ? (v >= planeVal) : (v <= planeVal);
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
                float t = (std::abs(denom) > AA_GEOM_EPSILON) ? ((planeVal - prevVal) / denom) : 0.0f;
                t = std::clamp(t, 0.0f, 1.0f);
                if (outCount < AA_MAX_CLIP_POLY_VERTS) {
                    outPts[outCount++] = { prev.x + t * (curr.x - prev.x), prev.y + t * (curr.y - prev.y) };
                }
            }
            if (currIn && outCount < AA_MAX_CLIP_POLY_VERTS) {
                outPts[outCount++] = curr;
            }

            prev = curr;
            prevVal = currVal;
            prevIn = currIn;
        }
        return outCount;
    }

    inline float ComputeConvexPolyArea(const Vec2* pts, int count) {
        if (count < 3) return 0.0f;
        float sum = 0.0f;
        for (int i = 0; i < count; ++i) {
            int next = (i + 1 == count) ? 0 : (i + 1);
            sum += pts[i].x * pts[next].y - pts[next].x * pts[i].y;
        }
        return std::abs(sum) * 0.5f;
    }

    // 计算凸多边形与水平线 y = lineY 相交的 X 区间 [outMinX, outMaxX]
    inline bool IntersectConvexPolyHorizontalLine(const Vec2* pts, int count, float lineY, float& outMinX, float& outMaxX) {
        if (count < 3) return false;
        bool found = false;
        float minX = 0.0f;
        float maxX = 0.0f;

        for (int i = 0; i < count; ++i) {
            const Vec2& a = pts[i];
            const Vec2& b = pts[(i + 1 == count) ? 0 : (i + 1)];
            if ((a.y <= lineY && b.y >= lineY) || (b.y <= lineY && a.y >= lineY)) {
                float dy = b.y - a.y;
                if (std::abs(dy) <= AA_GEOM_EPSILON) {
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
    inline float ComputeRowPolyPixelCoverage(const Vec2* rowPts, int rowCount, int px) {
        if (rowCount < 3) return 0.0f;
        Vec2 bufA[AA_MAX_CLIP_POLY_VERTS]{};
        Vec2 bufB[AA_MAX_CLIP_POLY_VERTS]{};
        int cA = ClipConvexPolyAgainstAxisHalfPlane(rowPts, rowCount, bufA, 0, true, static_cast<float>(px));
        if (cA < 3) return 0.0f;
        int cB = ClipConvexPolyAgainstAxisHalfPlane(bufA, cA, bufB, 0, false, static_cast<float>(px + 1));
        if (cB < 3) return 0.0f;
        return std::clamp(ComputeConvexPolyArea(bufB, cB), 0.0f, 1.0f);
    }

    // 构建三角形外扩凹陷-自由（Bevel 限幅）凸包，以及内心等距内缩内孔
    inline void BuildTriangleStrokePolygons(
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
        if (lens[0] <= AA_GEOM_EPSILON || lens[1] <= AA_GEOM_EPSILON || lens[2] <= AA_GEOM_EPSILON) return;

        float cross = edges[0].x * edges[1].y - edges[0].y * edges[1].x;
        float area2 = std::abs(cross);
        float perimeter = lens[0] + lens[1] + lens[2];
        if (area2 <= AA_GEOM_EPSILON || perimeter <= AA_GEOM_EPSILON) return;

        float sign = (cross > 0.0f) ? 1.0f : -1.0f;
        Vec2 unitEdges[3]{};
        Vec2 outNormals[3]{};
        for (int i = 0; i < 3; ++i) {
            unitEdges[i] = { edges[i].x / lens[i], edges[i].y / lens[i] };
            outNormals[i] = { sign * unitEdges[i].y, -sign * unitEdges[i].x };
        }

        float miterLimitDist = halfThick * AA_TRIANGLE_MITER_MAX_LIMIT;
        for (int i = 0; i < 3; ++i) {
            int prev = (i == 0) ? 2 : (i - 1);
            float nx = outNormals[prev].x + outNormals[i].x;
            float ny = outNormals[prev].y + outNormals[i].y;
            float nlen = std::sqrt(nx * nx + ny * ny);
            if (nlen <= AA_GEOM_EPSILON) {
                outOuterPoly[outOuterCount++] = { pts[i].x + outNormals[prev].x * halfThick, pts[i].y + outNormals[prev].y * halfThick };
                outOuterPoly[outOuterCount++] = { pts[i].x + outNormals[i].x * halfThick, pts[i].y + outNormals[i].y * halfThick };
                continue;
            }
            nx /= nlen;
            ny /= nlen;

            float dot = nx * outNormals[i].x + ny * outNormals[i].y;
            if (dot > AA_TRIANGLE_MITER_MIN_DOT && (1.0f / dot) <= AA_TRIANGLE_MITER_MAX_LIMIT) {
                float miterDist = halfThick / dot;
                outOuterPoly[outOuterCount++] = { pts[i].x + nx * miterDist, pts[i].y + ny * miterDist };
            }
            else {
                // 超尖锐顶角采用连续 Bevel 切角，避免长尖刺与凹角
                float projPrev = unitEdges[prev].x * nx + unitEdges[prev].y * ny;
                float projCurr = unitEdges[i].x * nx + unitEdges[i].y * ny;
                if (projPrev > AA_GEOM_EPSILON && projCurr < -AA_GEOM_EPSILON) {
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
        if (inradius > halfThick + AA_GEOM_EPSILON) {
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
    inline void InternalDrawConvexPolyWithOptionalHoleAA(
        const Vec2* outerPoly, int outerCount,
        const Vec2* innerTri, bool hasInner,
        Color color, float alphaScale,
        bool clipEnabled, Vec2 clipMin, Vec2 clipMax)
    {
        if (outerCount < 3 || alphaScale <= AA_COVERAGE_EPSILON) return;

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

            Vec2 outerTmp[AA_MAX_CLIP_POLY_VERTS]{};
            Vec2 outerRow[AA_MAX_CLIP_POLY_VERTS]{};
            int c1 = ClipConvexPolyAgainstAxisHalfPlane(outerPoly, outerCount, outerTmp, 1, true, yTop);
            if (c1 < 3) continue;
            int outerRowCount = ClipConvexPolyAgainstAxisHalfPlane(outerTmp, c1, outerRow, 1, false, yBot);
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
            if (IntersectConvexPolyHorizontalLine(outerPoly, outerCount, yTop, oTopL, oTopR) &&
                IntersectConvexPolyHorizontalLine(outerPoly, outerCount, yBot, oBotL, oBotR)) {
                int cL = static_cast<int>(std::ceil(std::max(oTopL, oBotL)));
                int cR = static_cast<int>(std::floor(std::min(oTopR, oBotR)));
                if (cL < cR) {
                    outerCoreStart = std::clamp(cL, xStart, xEnd);
                    outerCoreEnd = std::clamp(cR, xStart, xEnd);
                }
            }

            // 计算内孔三角形在当前行的裁剪多边形与全空区间 [innerCoreStart, innerCoreEnd)
            Vec2 innerRow[AA_MAX_CLIP_POLY_VERTS]{};
            int innerRowCount = 0;
            int innerMinPx = xEnd;
            int innerMaxPx = xStart;
            int innerCoreStart = xEnd;
            int innerCoreEnd = xStart;

            if (hasInner) {
                Vec2 innerTmp[AA_MAX_CLIP_POLY_VERTS]{};
                int ic1 = ClipConvexPolyAgainstAxisHalfPlane(innerTri, 3, innerTmp, 1, true, yTop);
                if (ic1 >= 3) {
                    innerRowCount = ClipConvexPolyAgainstAxisHalfPlane(innerTmp, ic1, innerRow, 1, false, yBot);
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
                    if (IntersectConvexPolyHorizontalLine(innerTri, 3, yTop, iTopL, iTopR) &&
                        IntersectConvexPolyHorizontalLine(innerTri, 3, yBot, iBotL, iBotR)) {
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
                        : ComputeRowPolyPixelCoverage(outerRow, outerRowCount, px);
                    float iArea = 0.0f;
                    if (innerRowCount >= 3 && px >= innerMinPx && px < innerMaxPx) {
                        iArea = (px >= innerCoreStart && px < innerCoreEnd)
                            ? 1.0f
                            : ComputeRowPolyPixelCoverage(innerRow, innerRowCount, px);
                    }

                    float rawCov = std::clamp(oArea - iArea, 0.0f, 1.0f);
                    if (rawCov <= AA_COVERAGE_EPSILON) rawCov = 0.0f;
                    else if (rawCov >= AA_FULL_COVERAGE_THRESHOLD) rawCov = 1.0f;

                    if (hasRun) {
                        bool runFull = (runRawCov >= AA_FULL_COVERAGE_THRESHOLD);
                        bool curFull = (rawCov >= AA_FULL_COVERAGE_THRESHOLD);
                        bool bothFull = (runFull && curFull);
                        bool closeCov = (!runFull && !curFull && rawCov > 0.0f && std::abs(rawCov - runRawCov) <= AA_TRIANGLE_QUANT_STEP);
                        if (bothFull || closeCov) {
                            continue;
                        }
                        if (runFull) {
                            AddSolidSpan(y, runStart, px);
                        }
                        else {
                            InternalDrawAACoverageRect(static_cast<float>(runStart), yTop, static_cast<float>(px - runStart), 1.0f, color, runRawCov * alphaScale, clipEnabled, clipMin, clipMax);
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
                    if (runRawCov >= AA_FULL_COVERAGE_THRESHOLD) {
                        AddSolidSpan(y, runStart, rxEnd);
                    }
                    else {
                        InternalDrawAACoverageRect(static_cast<float>(runStart), yTop, static_cast<float>(rxEnd - runStart), 1.0f, color, runRawCov * alphaScale, clipEnabled, clipMin, clipMax);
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

        InternalEmitCoalescedSolidRects(solidRowSpans, startY, [&](float x, float y, float w, float h) {
            InternalDrawAACoverageRect(x, y, w, h, color, alphaScale, clipEnabled, clipMin, clipMax);
            });
    }

    inline void InternalDrawLine(Vec2 start, Vec2 end, Color color, float thickness, bool clipEnabled, Vec2 clipMin, Vec2 clipMax, SDK::UTexture* texture = nullptr) {
        if (!s_CurrentCanvas || thickness <= 0.0f) return;

        // 自定义纹理线段保持原有的旋转贴图拉伸渲染路径
        if (texture != nullptr) {
            if (clipEnabled) {
                float dx = end.x - start.x;
                float dy = end.y - start.y;
                float t0 = 0.0f, t1 = 1.0f;

                auto ClipTest = [](float p, float q, float& t0, float& t1) -> bool {
                    if (p == 0.0f) {
                        return q >= 0.0f;
                    }
                    float r = q / p;
                    if (p < 0.0f) {
                        if (r > t1) return false;
                        if (r > t0) t0 = r;
                    }
                    else {
                        if (r < t0) return false;
                        if (r < t1) t1 = r;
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
            float length = std::sqrt(dx * dx + dy * dy);
            if (length <= 0.0f) return;

            float angle = std::atan2(dy, dx) * RAD_TO_DEG;

            SDK::FVector2D uePos{ static_cast<float>(start.x), static_cast<float>(start.y) };
            SDK::FVector2D ueSize{ static_cast<float>(length), static_cast<float>(thickness) };
            SDK::FLinearColor ueColor{ color.r, color.g, color.b, color.a };

            s_CurrentCanvas->K2_DrawTexture(
                texture,
                uePos, ueSize,
                SDK::FVector2D{ 0.0f, 0.0f }, SDK::FVector2D{ 1.0f, 1.0f },
                ueColor, SDK::EBlendMode::BLEND_Translucent,
                angle, SDK::FVector2D{ 0.0f, 0.5f }
            );
            return;
        }

        if (!s_CurrentCanvas->DefaultTexture) return;

        float dx = end.x - start.x;
        float dy = end.y - start.y;
        float len = std::sqrt(dx * dx + dy * dy);
        if (len <= AA_GEOM_EPSILON) return;

        // 水平/垂直直线快速路径
        if (std::abs(dy) <= AA_AXIS_ALIGN_EPSILON) {
            InternalDrawAxisAlignedLineAA(true, start.x, end.x, (start.y + end.y) * AA_THICKNESS_HALF_RATIO, thickness, color, clipEnabled, clipMin, clipMax);
            return;
        }
        if (std::abs(dx) <= AA_AXIS_ALIGN_EPSILON) {
            InternalDrawAxisAlignedLineAA(false, start.y, end.y, (start.x + end.x) * AA_THICKNESS_HALF_RATIO, thickness, color, clipEnabled, clipMin, clipMax);
            return;
        }

        // 先对包围盒/可视段按带裕量的裁剪矩形做 Liang-Barsky 裁剪，保持原始端点供距离计算
        Vec2 visStart = start;
        Vec2 visEnd = end;
        float halfWidth = thickness * AA_THICKNESS_HALF_RATIO;
        float outerDist = (thickness >= AA_FRINGE_SIZE) ? (halfWidth + AA_HALF_FRINGE_SIZE) : AA_FRINGE_SIZE;
        float margin = outerDist + AA_HALF_FRINGE_SIZE;

        if (clipEnabled) {
            float t0 = 0.0f, t1 = 1.0f;
            auto ClipTestMargin = [](float p, float q, float& t0, float& t1) -> bool {
                if (p == 0.0f) return q >= 0.0f;
                float r = q / p;
                if (p < 0.0f) {
                    if (r > t1) return false;
                    if (r > t0) t0 = r;
                }
                else {
                    if (r < t0) return false;
                    if (r < t1) t1 = r;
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
        bool thinLine = (thickness < AA_FRINGE_SIZE);
        float thinAlphaScale = thinLine ? (thickness / AA_FRINGE_SIZE) : 1.0f;

        if (std::abs(dx) >= std::abs(dy)) {
            int xStart = static_cast<int>(std::floor(std::min(visStart.x, visEnd.x) - margin));
            int xEnd = static_cast<int>(std::ceil(std::max(visStart.x, visEnd.x) + margin));
            if (clipEnabled) {
                xStart = std::max(xStart, static_cast<int>(std::floor(clipMin.x)));
                xEnd = std::min(xEnd, static_cast<int>(std::ceil(clipMax.x)));
            }
            if (xStart >= xEnd) return;

            float yReach = outerDist / std::abs(tx) + AA_FRINGE_SIZE;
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
                        if (capDist < AA_HALF_FRINGE_SIZE) {
                            float perpCov = thinLine
                                ? (std::clamp(AA_FRINGE_SIZE - dPerp, 0.0f, 1.0f) * thinAlphaScale)
                                : std::clamp(halfWidth + AA_HALF_FRINGE_SIZE - dPerp, 0.0f, 1.0f);
                            float capCov = std::clamp(AA_HALF_FRINGE_SIZE - capDist, 0.0f, 1.0f);
                            cov = perpCov * capCov;
                        }
                    }

                    if (cov <= AA_COVERAGE_EPSILON) cov = 0.0f;
                    else if (cov >= AA_FULL_COVERAGE_THRESHOLD) cov = 1.0f;

                    if (hasRun) {
                        bool runFull = (runCov >= AA_FULL_COVERAGE_THRESHOLD);
                        bool curFull = (cov >= AA_FULL_COVERAGE_THRESHOLD);
                        bool bothFull = (runFull && curFull);
                        bool closeCov = (!runFull && !curFull && cov > 0.0f && std::abs(cov - runCov) <= AA_LINE_QUANT_STEP);
                        if (bothFull || closeCov) {
                            continue;
                        }
                        InternalDrawAACoverageRect(static_cast<float>(x), static_cast<float>(runStart), 1.0f, static_cast<float>(y - runStart), color, runCov, clipEnabled, clipMin, clipMax);
                        hasRun = false;
                    }

                    if (cov > 0.0f) {
                        runStart = y;
                        runCov = cov;
                        hasRun = true;
                    }
                }

                if (hasRun) {
                    InternalDrawAACoverageRect(static_cast<float>(x), static_cast<float>(runStart), 1.0f, static_cast<float>(yEnd - runStart), color, runCov, clipEnabled, clipMin, clipMax);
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

            float xReach = outerDist / std::abs(ty) + AA_FRINGE_SIZE;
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
                        if (capDist < AA_HALF_FRINGE_SIZE) {
                            float perpCov = thinLine
                                ? (std::clamp(AA_FRINGE_SIZE - dPerp, 0.0f, 1.0f) * thinAlphaScale)
                                : std::clamp(halfWidth + AA_HALF_FRINGE_SIZE - dPerp, 0.0f, 1.0f);
                            float capCov = std::clamp(AA_HALF_FRINGE_SIZE - capDist, 0.0f, 1.0f);
                            cov = perpCov * capCov;
                        }
                    }

                    if (cov <= AA_COVERAGE_EPSILON) cov = 0.0f;
                    else if (cov >= AA_FULL_COVERAGE_THRESHOLD) cov = 1.0f;

                    if (hasRun) {
                        bool runFull = (runCov >= AA_FULL_COVERAGE_THRESHOLD);
                        bool curFull = (cov >= AA_FULL_COVERAGE_THRESHOLD);
                        bool bothFull = (runFull && curFull);
                        bool closeCov = (!runFull && !curFull && cov > 0.0f && std::abs(cov - runCov) <= AA_LINE_QUANT_STEP);
                        if (bothFull || closeCov) {
                            continue;
                        }
                        InternalDrawAACoverageRect(static_cast<float>(runStart), static_cast<float>(y), static_cast<float>(x - runStart), 1.0f, color, runCov, clipEnabled, clipMin, clipMax);
                        hasRun = false;
                    }

                    if (cov > 0.0f) {
                        runStart = x;
                        runCov = cov;
                        hasRun = true;
                    }
                }

                if (hasRun) {
                    InternalDrawAACoverageRect(static_cast<float>(runStart), static_cast<float>(y), static_cast<float>(xEnd - runStart), 1.0f, color, runCov, clipEnabled, clipMin, clipMax);
                }
            }
        }
    }

    inline Color Dumper7_ApplyGamma(Color col, float gamma) {
        if (std::abs(gamma - DUMPER7_DEFAULT_GAMMA) < DUMPER7_MIN_GAMMA_DIFF || gamma <= 0.0f) {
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

    inline void InternalDrawPolyline(
        const std::vector<Vec2>& points,
        const std::vector<Color>& colors,
        Color uniformColor,
        float thickness,
        bool closed,
        bool clipEnabled,
        Vec2 clipMin,
        Vec2 clipMax,
        float gamma,
        SDK::UTexture* texture = nullptr)
    {
        if (!s_CurrentCanvas || points.size() < 2 || thickness <= 0.0f) {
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
                    const Color c0 = Dumper7_ApplyGamma(colors[i], gamma);
                    const Color c1 = Dumper7_ApplyGamma(colors[j], gamma);
                    segCol = {
                        (c0.r + c1.r) * 0.5f,
                        (c0.g + c1.g) * 0.5f,
                        (c0.b + c1.b) * 0.5f,
                        (c0.a + c1.a) * 0.5f
                    };
                }
                InternalDrawLine(points[i], points[j], segCol, thickness, clipEnabled, clipMin, clipMax, texture);
            }
            return;
        }

        if (!s_CurrentCanvas->DefaultTexture) {
            return;
        }

        const float halfThick = thickness * AA_THICKNESS_HALF_RATIO;
        const bool thinLine = (thickness < AA_FRINGE_SIZE);
        const float thinAlphaScale = thinLine ? (thickness / AA_FRINGE_SIZE) : 1.0f;
        const float outerDist = thinLine ? AA_FRINGE_SIZE : (halfThick + AA_HALF_FRINGE_SIZE);
        const float outerDistSq = outerDist * outerDist;
        const float margin = outerDist + AA_HALF_FRINGE_SIZE;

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

        if (s_CurrentCanvas->SizeX > 0 && s_CurrentCanvas->SizeY > 0) {
            startX = std::max(startX, 0);
            startY = std::max(startY, 0);
            endX = std::min(endX, static_cast<int>(s_CurrentCanvas->SizeX));
            endY = std::min(endY, static_cast<int>(s_CurrentCanvas->SizeY));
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

        struct PolySeg {
            Vec2 p0;
            float dx;
            float dy;
            float invLenSq;
            Color c0;
            Color c1;
            int minX;
            int maxX;
        };

        std::vector<PolySeg> segs;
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
            if (lenSq <= AA_GEOM_EPSILON * AA_GEOM_EPSILON) {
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
                c0 = Dumper7_ApplyGamma(colors[i], gamma);
                c1 = Dumper7_ApplyGamma(colors[j], gamma);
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
                const PolySeg& seg = segs[segIdx];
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
                        ? (std::clamp(AA_FRINGE_SIZE - d, 0.0f, 1.0f) * thinAlphaScale)
                        : std::clamp(halfThick + AA_HALF_FRINGE_SIZE - d, 0.0f, 1.0f);
                }

                if (cov <= AA_COVERAGE_EPSILON) cov = 0.0f;
                else if (cov >= AA_FULL_COVERAGE_THRESHOLD) cov = 1.0f;

                const Color pxCol = hasPerVertexColor ? rowColors[localIdx] : uniformColor;

                if (hasRun) {
                    const bool sameColor = !hasPerVertexColor || (
                        std::abs(pxCol.r - runCol.r) <= AA_LINE_QUANT_STEP &&
                        std::abs(pxCol.g - runCol.g) <= AA_LINE_QUANT_STEP &&
                        std::abs(pxCol.b - runCol.b) <= AA_LINE_QUANT_STEP &&
                        std::abs(pxCol.a - runCol.a) <= AA_LINE_QUANT_STEP);

                    const bool runFull = (runCov >= AA_FULL_COVERAGE_THRESHOLD);
                    const bool curFull = (cov >= AA_FULL_COVERAGE_THRESHOLD);
                    const bool bothFull = (runFull && curFull);
                    const bool closeCov = (!runFull && !curFull && cov > 0.0f && std::abs(cov - runCov) <= AA_LINE_QUANT_STEP);
                    if (sameColor && (bothFull || closeCov)) {
                        continue;
                    }
                    InternalDrawAACoverageRect(static_cast<float>(runStart), static_cast<float>(y), static_cast<float>(x - runStart), 1.0f, runCol, runCov, clipEnabled, clipMin, clipMax);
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
                InternalDrawAACoverageRect(static_cast<float>(runStart), static_cast<float>(y), static_cast<float>(rowMaxX - runStart), 1.0f, runCol, runCov, clipEnabled, clipMin, clipMax);
            }
        }
    }

    inline void InternalDrawRect(Vec2 pos, Vec2 size, Color color, float thickness, bool clipEnabled, Vec2 clipMin, Vec2 clipMax, float rounding, ShadowDrawFlags flags, SDK::UTexture* texture = nullptr) {
        if (!s_CurrentCanvas) return;
        if (size.x <= 0.f || size.y <= 0.f || thickness <= 0.f) return;

        float halfThick = thickness * AA_THICKNESS_HALF_RATIO;
        if (clipEnabled) {
            float margin = halfThick + AA_FRINGE_SIZE;
            if (pos.x + size.x + margin < clipMin.x || pos.x - margin > clipMax.x ||
                pos.y + size.y + margin < clipMin.y || pos.y - margin > clipMax.y)
                return;
        }

        bool roundTL = (flags & ShadowDrawFlags_RoundCornersTopLeft) && !(flags & ShadowDrawFlags_RoundCornersNone);
        bool roundTR = (flags & ShadowDrawFlags_RoundCornersTopRight) && !(flags & ShadowDrawFlags_RoundCornersNone);
        bool roundBL = (flags & ShadowDrawFlags_RoundCornersBottomLeft) && !(flags & ShadowDrawFlags_RoundCornersNone);
        bool roundBR = (flags & ShadowDrawFlags_RoundCornersBottomRight) && !(flags & ShadowDrawFlags_RoundCornersNone);

        if (rounding <= 0.0f || (!roundTL && !roundTR && !roundBL && !roundBR)) {
            InternalDrawLine({ pos.x - halfThick, pos.y }, { pos.x + size.x + halfThick, pos.y }, color, thickness, clipEnabled, clipMin, clipMax, texture);
            InternalDrawLine({ pos.x - halfThick, pos.y + size.y }, { pos.x + size.x + halfThick, pos.y + size.y }, color, thickness, clipEnabled, clipMin, clipMax, texture);
            InternalDrawLine({ pos.x, pos.y + halfThick }, { pos.x, pos.y + size.y - halfThick }, color, thickness, clipEnabled, clipMin, clipMax, texture);
            InternalDrawLine({ pos.x + size.x, pos.y + halfThick }, { pos.x + size.x, pos.y + size.y - halfThick }, color, thickness, clipEnabled, clipMin, clipMax, texture);
            return;
        }

        float r = std::min(rounding, std::min(size.x, size.y) * 0.5f);

        // 自定义纹理时沿用原折线路径
        if (texture != nullptr) {
            float r_tl = roundTL ? r : 0.0f;
            float r_tr = roundTR ? r : 0.0f;
            float r_bl = roundBL ? r : 0.0f;
            float r_br = roundBR ? r : 0.0f;

            InternalDrawLine({ pos.x + r_tl, pos.y }, { pos.x + size.x - r_tr, pos.y }, color, thickness, clipEnabled, clipMin, clipMax, texture);
            InternalDrawLine({ pos.x + r_bl, pos.y + size.y }, { pos.x + size.x - r_br, pos.y + size.y }, color, thickness, clipEnabled, clipMin, clipMax, texture);
            InternalDrawLine({ pos.x, pos.y + r_tl }, { pos.x, pos.y + size.y - r_bl }, color, thickness, clipEnabled, clipMin, clipMax, texture);
            InternalDrawLine({ pos.x + size.x, pos.y + r_tr }, { pos.x + size.x, pos.y + size.y - r_br }, color, thickness, clipEnabled, clipMin, clipMax, texture);

            int segments = RECT_ROUNDING_SEGMENTS;

            auto DrawCorner = [&](Vec2 center, float radius, float startAngle, float endAngle) {
                if (radius <= 0.f) return;
                for (int i = 0; i < segments; ++i) {
                    float t0 = (float)i / segments;
                    float t1 = (float)(i + 1) / segments;
                    float a0 = startAngle + t0 * (endAngle - startAngle);
                    float a1 = startAngle + t1 * (endAngle - startAngle);
                    InternalDrawLine(
                        { center.x + radius * std::cos(a0), center.y - radius * std::sin(a0) },
                        { center.x + radius * std::cos(a1), center.y - radius * std::sin(a1) },
                        color, thickness, clipEnabled, clipMin, clipMax, texture
                    );
                }
                };

            if (roundTL) DrawCorner({ pos.x + r, pos.y + r }, r, MATH_PI / 2.0f, MATH_PI);
            if (roundTR) DrawCorner({ pos.x + size.x - r, pos.y + r }, r, 0.0f, MATH_PI / 2.0f);
            if (roundBL) DrawCorner({ pos.x + r, pos.y + size.y - r }, r, MATH_PI, 3.0f * MATH_PI / 2.0f);
            if (roundBR) DrawCorner({ pos.x + size.x - r, pos.y + size.y - r }, r, 3.0f * MATH_PI / 2.0f, 2.0f * MATH_PI);
            return;
        }

        // 无自定义纹理时，直边与圆角弧线在整像素边界精确切分并按圆环解析抗锯齿光栅化
        float outerExtent = r + ((thickness >= AA_FRINGE_SIZE) ? (halfThick + AA_HALF_FRINGE_SIZE) : AA_FRINGE_SIZE);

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
            InternalDrawAxisAlignedLineAA(true, topX0, topX1, pos.y, thickness, color, clipEnabled, clipMin, clipMax);
        }
        if (botX1 > botX0) {
            InternalDrawAxisAlignedLineAA(true, botX0, botX1, pos.y + size.y, thickness, color, clipEnabled, clipMin, clipMax);
        }
        if (leftY1 > leftY0) {
            InternalDrawAxisAlignedLineAA(false, leftY0, leftY1, pos.x, thickness, color, clipEnabled, clipMin, clipMax);
        }
        if (rightY1 > rightY0) {
            InternalDrawAxisAlignedLineAA(false, rightY0, rightY1, pos.x + size.x, thickness, color, clipEnabled, clipMin, clipMax);
        }

        if (roundTL) {
            InternalDrawCornerArcAA(cTL, r, thickness, color,
                static_cast<int>(std::floor(cTL.x - outerExtent)), static_cast<int>(splitX_TL),
                static_cast<int>(std::floor(cTL.y - outerExtent)), static_cast<int>(splitY_TL),
                clipEnabled, clipMin, clipMax);
        }
        if (roundTR) {
            InternalDrawCornerArcAA(cTR, r, thickness, color,
                static_cast<int>(splitX_TR), static_cast<int>(std::ceil(cTR.x + outerExtent)),
                static_cast<int>(std::floor(cTR.y - outerExtent)), static_cast<int>(splitY_TR),
                clipEnabled, clipMin, clipMax);
        }
        if (roundBR) {
            InternalDrawCornerArcAA(cBR, r, thickness, color,
                static_cast<int>(splitX_BR), static_cast<int>(std::ceil(cBR.x + outerExtent)),
                static_cast<int>(splitY_BR), static_cast<int>(std::ceil(cBR.y + outerExtent)),
                clipEnabled, clipMin, clipMax);
        }
        if (roundBL) {
            InternalDrawCornerArcAA(cBL, r, thickness, color,
                static_cast<int>(std::floor(cBL.x - outerExtent)), static_cast<int>(splitX_BL),
                static_cast<int>(splitY_BL), static_cast<int>(std::ceil(cBL.y + outerExtent)),
                clipEnabled, clipMin, clipMax);
        }
    }

    inline void InternalDrawRectFilled(Vec2 pos, Vec2 size, Color color, bool clipEnabled, Vec2 clipMin, Vec2 clipMax, float rounding, ShadowDrawFlags flags, SDK::UTexture* texture = nullptr) {
        if (!s_CurrentCanvas) return;

        bool roundTL = (flags & ShadowDrawFlags_RoundCornersTopLeft) && !(flags & ShadowDrawFlags_RoundCornersNone);
        bool roundTR = (flags & ShadowDrawFlags_RoundCornersTopRight) && !(flags & ShadowDrawFlags_RoundCornersNone);
        bool roundBL = (flags & ShadowDrawFlags_RoundCornersBottomLeft) && !(flags & ShadowDrawFlags_RoundCornersNone);
        bool roundBR = (flags & ShadowDrawFlags_RoundCornersBottomRight) && !(flags & ShadowDrawFlags_RoundCornersNone);

        if (rounding > 0.0f && texture == nullptr && (roundTL || roundTR || roundBL || roundBR)) {
            float r = std::min(rounding, std::min(size.x, size.y) * 0.5f);
            SDK::UTexture2D* circleTex = GetCircleTexture(r);
            if (circleTex && IsObjectAliveAndValid(circleTex)) {
                float w = size.x;
                float h = size.y;

                SDK::UTexture* defTex = s_CurrentCanvas->DefaultTexture;
                if (!defTex) return;

                auto DrawPiece = [&](float x, float y, float piece_w, float piece_h, float u0, float v0, float u1, float v1, SDK::UTexture* tex) {
                    if (!tex) return;
                    if (piece_w <= 0.f || piece_h <= 0.f) return;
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

                    SDK::FLinearColor ueColor{ color.r, color.g, color.b, color.a };
                    SDK::FVector2D uePos{ static_cast<float>(drawPos.x), static_cast<float>(drawPos.y) };
                    SDK::FVector2D ueSize{ static_cast<float>(drawSize.x), static_cast<float>(drawSize.y) };
                    SDK::FVector2D ueUV0{ static_cast<float>(drawUV0.x), static_cast<float>(drawUV0.y) };
                    SDK::FVector2D ueUVSize{ static_cast<float>(drawUV1.x - drawUV0.x), static_cast<float>(drawUV1.y - drawUV0.y) };

                    s_CurrentCanvas->K2_DrawTexture(
                        tex, uePos, ueSize,
                        ueUV0, ueUVSize,
                        ueColor, SDK::EBlendMode::BLEND_Translucent, 0.0f, SDK::FVector2D{ 0.0f, 0.0f }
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

        SDK::UTexture* tex = texture ? texture : s_CurrentCanvas->DefaultTexture;
        if (!tex) return;

        if (clipEnabled) {
            if (pos.x + size.x <= clipMin.x || pos.x >= clipMax.x || pos.y + size.y <= clipMin.y || pos.y >= clipMax.y) return;
            if (pos.x < clipMin.x) { size.x -= (clipMin.x - pos.x); pos.x = clipMin.x; }
            if (pos.y < clipMin.y) { size.y -= (clipMin.y - pos.y); pos.y = clipMin.y; }
            if (pos.x + size.x > clipMax.x) size.x = clipMax.x - pos.x;
            if (pos.y + size.y > clipMax.y) size.y = clipMax.y - pos.y;
            if (size.x <= 0.f || size.y <= 0.f) return;
        }

        SDK::FLinearColor ueColor{ color.r, color.g, color.b, color.a };
        SDK::FVector2D uePos{ static_cast<float>(pos.x), static_cast<float>(pos.y) };
        SDK::FVector2D ueSize{ static_cast<float>(size.x), static_cast<float>(size.y) };

        s_CurrentCanvas->K2_DrawTexture(
            tex, uePos, ueSize,
            SDK::FVector2D{ 0.0f, 0.0f }, SDK::FVector2D{ 1.0f, 1.0f },
            ueColor, SDK::EBlendMode::BLEND_Translucent, 0.0f, SDK::FVector2D{ 0.0f, 0.0f }
        );
    }

    inline void InternalDrawText(const std::string& text, Vec2 pos, Color color, SDK::UFont* font, float fontScale, Color textShadowColor, Color textOutlineColor, bool textOutline, bool noSDF = false) {
        if (!s_CurrentCanvas || !font) return;

        ScopedFontScale fontGuard(font, fontScale, noSDF);

        SDK::FVector2D scale{ fontGuard.CalculatedScale, fontGuard.CalculatedScale };
        SDK::FLinearColor ueColor{ color.r, color.g, color.b, color.a };
        SDK::FVector2D uePos{ static_cast<float>(pos.x), static_cast<float>(pos.y) };

        SDK::FLinearColor shadow{ textShadowColor.r, textShadowColor.g, textShadowColor.b, textShadowColor.a };
        SDK::FLinearColor outline{ textOutlineColor.r, textOutlineColor.g, textOutlineColor.b, textOutlineColor.a };
        SDK::FVector2D shadowOff{ Shadow::GetStyle().TextShadowOffsetX, Shadow::GetStyle().TextShadowOffsetY };

        std::wstring wstr = Shadow::ToWString(text);
        s_CurrentCanvas->K2_DrawText(font, SDK::FString(wstr.c_str()), uePos, scale, ueColor, 0.0f, shadow, shadowOff, false, false, textOutline, outline);
    }

    inline void InternalDrawTriangleFilled(Vec2 p1, Vec2 p2, Vec2 p3, Color color, bool clipEnabled, Vec2 clipMin, Vec2 clipMax, SDK::UTexture* texture = nullptr) {
        if (!s_CurrentCanvas) return;

        // 自定义纹理保留原填充扫描线
        if (texture != nullptr) {
            Vec2 v[3] = { p1, p2, p3 };
            if (v[0].y > v[1].y) std::swap(v[0], v[1]);
            if (v[0].y > v[2].y) std::swap(v[0], v[2]);
            if (v[1].y > v[2].y) std::swap(v[1], v[2]);
            if (std::abs(v[0].y - v[2].y) < TRIANGLE_LINE_EPSILON) return;

            auto interpolateX = [](float y, const Vec2& a, const Vec2& b) {
                if (std::abs(a.y - b.y) < TRIANGLE_INTERPOLATE_EPSILON) return (a.x + b.x) * 0.5f;
                return a.x + (b.x - a.x) * (y - a.y) / (b.y - a.y);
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
                    InternalDrawRectFilled({ x_min, static_cast<float>(y) }, { w, 1.0f }, color, clipEnabled, clipMin, clipMax, 0.0f, ShadowDrawFlags_RoundCornersNone, texture);
                }
            }
            return;
        }

        float area2 = std::abs((p2.x - p1.x) * (p3.y - p1.y) - (p2.y - p1.y) * (p3.x - p1.x));
        if (area2 <= AA_GEOM_EPSILON) return;

        const Vec2 tri[3] = { p1, p2, p3 };
        InternalDrawConvexPolyWithOptionalHoleAA(tri, 3, nullptr, false, color, 1.0f, clipEnabled, clipMin, clipMax);
    }

    inline void InternalDrawTriangle(Vec2 p1, Vec2 p2, Vec2 p3, Color color, float thickness, bool clipEnabled, Vec2 clipMin, Vec2 clipMax, SDK::UTexture* texture = nullptr) {
        if (!s_CurrentCanvas || thickness <= 0.0f) return;

        if (texture != nullptr) {
            InternalDrawLine(p1, p2, color, thickness, clipEnabled, clipMin, clipMax, texture);
            InternalDrawLine(p2, p3, color, thickness, clipEnabled, clipMin, clipMax, texture);
            InternalDrawLine(p3, p1, color, thickness, clipEnabled, clipMin, clipMax, texture);
            return;
        }

        float effectiveHalfThick = (thickness >= AA_FRINGE_SIZE) ? (thickness * AA_THICKNESS_HALF_RATIO) : AA_HALF_FRINGE_SIZE;
        float alphaScale = (thickness >= AA_FRINGE_SIZE) ? 1.0f : (thickness / AA_FRINGE_SIZE);

        Vec2 outerPoly[AA_MAX_CLIP_POLY_VERTS]{};
        int outerCount = 0;
        Vec2 innerTri[3]{};
        bool hasInner = false;

        BuildTriangleStrokePolygons(p1, p2, p3, effectiveHalfThick, outerPoly, outerCount, innerTri, hasInner);
        if (outerCount < 3) return;

        InternalDrawConvexPolyWithOptionalHoleAA(outerPoly, outerCount, innerTri, hasInner, color, alphaScale, clipEnabled, clipMin, clipMax);
    }

    inline void InternalDrawConcavePolyFilled(
        const std::vector<Vec2>& points,
        Color color,
        bool clipEnabled,
        Vec2 clipMin,
        Vec2 clipMax,
        SDK::UTexture* texture = nullptr)
    {
        if (!s_CurrentCanvas || points.size() < 3) {
            return;
        }
        if (texture == nullptr && !s_CurrentCanvas->DefaultTexture) {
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

        constexpr float margin = AA_HALF_FRINGE_SIZE + 0.5f;
        int startX = static_cast<int>(std::floor(bbMinX - margin));
        int endX = static_cast<int>(std::ceil(bbMaxX + margin));
        int startY = static_cast<int>(std::floor(bbMinY - margin));
        int endY = static_cast<int>(std::ceil(bbMaxY + margin));

        if (s_CurrentCanvas->SizeX > 0 && s_CurrentCanvas->SizeY > 0) {
            startX = std::max(startX, 0);
            startY = std::max(startY, 0);
            endX = std::min(endX, static_cast<int>(s_CurrentCanvas->SizeX));
            endY = std::min(endY, static_cast<int>(s_CurrentCanvas->SizeY));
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

        struct PolyEdge {
            Vec2 p0;
            Vec2 p1;
            float dx;
            float dy;
            float invLenSq;
            int minX;
            int maxX;
        };

        std::vector<PolyEdge> edges;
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
            if (lenSq <= AA_GEOM_EPSILON * AA_GEOM_EPSILON) {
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

        constexpr float fringeRadiusSq = AA_HALF_FRINGE_SIZE * AA_HALF_FRINGE_SIZE;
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
            if (rxStart >= rxEnd || cov <= AA_COVERAGE_EPSILON) return;
            if (cov >= AA_FULL_COVERAGE_THRESHOLD) {
                AddSolidSpan(yRow, rxStart, rxEnd);
                return;
            }
            if (texture == nullptr) {
                InternalDrawAACoverageRect(static_cast<float>(rxStart), static_cast<float>(yRow), static_cast<float>(rxEnd - rxStart), 1.0f, color, cov, clipEnabled, clipMin, clipMax);
            }
            else {
                Color drawCol = Dumper7_ScaleColorAlpha(color, cov);
                InternalDrawRectFilled({ static_cast<float>(rxStart), static_cast<float>(yRow) }, { static_cast<float>(rxEnd - rxStart), 1.0f }, drawCol, clipEnabled, clipMin, clipMax, 0.0f, ShadowDrawFlags_RoundCornersNone, texture);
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
                const PolyEdge& e = edges[edgeIdx];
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
                const PolyEdge& e = edges[edgeIdx];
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
                    cov = std::clamp(signedDist + AA_HALF_FRINGE_SIZE, 0.0f, 1.0f);
                }

                if (cov <= AA_COVERAGE_EPSILON) cov = 0.0f;
                else if (cov >= AA_FULL_COVERAGE_THRESHOLD) cov = 1.0f;

                if (hasRun) {
                    const bool runFull = (runCov >= AA_FULL_COVERAGE_THRESHOLD);
                    const bool curFull = (cov >= AA_FULL_COVERAGE_THRESHOLD);
                    const bool bothFull = (runFull && curFull);
                    const bool closeCov = (!runFull && !curFull && cov > 0.0f && std::abs(cov - runCov) <= AA_TRIANGLE_QUANT_STEP);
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

        InternalEmitCoalescedSolidRects(solidRowSpans, startY, [&](float x, float y, float w, float h) {
            if (texture == nullptr) {
                InternalDrawAACoverageRect(x, y, w, h, color, 1.0f, clipEnabled, clipMin, clipMax);
            }
            else {
                InternalDrawRectFilled({ x, y }, { w, h }, color, clipEnabled, clipMin, clipMax, 0.0f, ShadowDrawFlags_RoundCornersNone, texture);
            }
            });
    }

    inline void InternalDrawConvexPolyFilled(
        const std::vector<Vec2>& points,
        Color color,
        bool clipEnabled,
        Vec2 clipMin,
        Vec2 clipMax,
        SDK::UTexture* texture = nullptr)
    {
        if (!s_CurrentCanvas || points.size() < 3) {
            return;
        }
        if (texture == nullptr && points.size() <= 8) {
            InternalDrawConvexPolyWithOptionalHoleAA(points.data(), static_cast<int>(points.size()), nullptr, false, color, 1.0f, clipEnabled, clipMin, clipMax);
            return;
        }
        InternalDrawConcavePolyFilled(points, color, clipEnabled, clipMin, clipMax, texture);
    }

    // 后端函数注册表绑定
    inline void Dumper7_RegisterBackendCallbacks() {
        if (GuiContext* ctx = Shadow::GetCurrentContext()) {
            ctx->TextSizeFn = &Dumper7_MeasureText;
            ctx->LoadTextureFromBufferCallback = &Dumper7_LoadTextureFromBuffer;
            ctx->LoadTextureFromFileCallback = &Dumper7_LoadTextureFromFile;
            ctx->LoadFontFromFileCallback = &Dumper7_LoadFontFromFile;
            ctx->LoadFontFromBufferCallback = &Dumper7_LoadFontFromBuffer;
        }
    }

    // 静态自动注册器：只要当前单元包含该头文件，便在进入 main/DllMain 阶段完成默认绑定
    struct Dumper7_BackendAutoRegister {
        Dumper7_BackendAutoRegister() {
            Dumper7_RegisterBackendCallbacks();
        }
    };
    inline Dumper7_BackendAutoRegister s_Dumper7_BackendAutoRegister;

    inline void Dumper7_NewFrame(SDK::UCanvas* Canvas) {
        s_CurrentCanvas = Canvas;

        if (auto world = SDK::UWorld::GetWorld()) {
            s_RealTimeSeconds = SDK::UGameplayStatics::GetRealTimeSeconds(world);
            s_DeltaTime = SDK::UGameplayStatics::GetWorldDeltaSeconds(world);
        }
        else {
            s_RealTimeSeconds = 0.0;
            s_DeltaTime = 0.0;
        }

        GuiContext* ctx = Shadow::GetCurrentContext();
        if (!ctx) {
            return;
        }

        // 若默认字体未初始化，自动获取引擎内置的大字体
        if (!ctx->DefaultFont) {
            if (SDK::UEngine::GetEngine()) {
                ctx->DefaultFont = ShadowFont{ SDK::UEngine::GetEngine()->LargeFont };
            }
        }

        // 每次进入帧时确保绑定后端接口
        Dumper7_RegisterBackendCallbacks();

        // 同步时间与显示尺寸参数
        ctx->RealTimeSeconds = s_RealTimeSeconds;
        ctx->DeltaTime = s_DeltaTime;

        ShadowIO& io = Shadow::GetIO();
        io.DisplaySize = {
            Canvas ? static_cast<float>(Canvas->SizeX) : 0.0f,
            Canvas ? static_cast<float>(Canvas->SizeY) : 0.0f
        };
        io.DeltaTime = static_cast<float>(s_DeltaTime);
        io.BackendRenderer = BackendRenderer::Dumper7;
    }

    inline void Dumper7_RenderDrawData(const ShadowDrawData* drawData) {
        if (!drawData || !drawData->Valid || !s_CurrentCanvas) {
            return;
        }

        for (const ShadowDrawList* cmdList : drawData->CmdLists) {
            if (!cmdList) continue;
            for (const auto& cmd : cmdList->CmdBuffer) {
                Color drawCol = Dumper7_ApplyGamma(cmd.color, cmd.gamma);

                switch (cmd.type) {
                case ShadowDrawCmdType::Line:
                    InternalDrawLine(cmd.pos, cmd.size, drawCol, cmd.thickness, cmd.clippingEnabled, cmd.clipMin, cmd.clipMax, static_cast<SDK::UTexture*>(cmd.texture.NativePtr));
                    break;
                case ShadowDrawCmdType::Rect:
                    InternalDrawRect(cmd.pos, cmd.size, drawCol, cmd.thickness, cmd.clippingEnabled, cmd.clipMin, cmd.clipMax, cmd.rounding, cmd.flags, static_cast<SDK::UTexture*>(cmd.texture.NativePtr));
                    break;
                case ShadowDrawCmdType::RectFilled:
                case ShadowDrawCmdType::Texture:
                    InternalDrawRectFilled(cmd.pos, cmd.size, drawCol, cmd.clippingEnabled, cmd.clipMin, cmd.clipMax, cmd.rounding, cmd.flags, static_cast<SDK::UTexture*>(cmd.texture.NativePtr));
                    break;
                case ShadowDrawCmdType::CircleFilled: {
                    float radius = cmd.size.x;
                    if (radius > 0.0f) {
                        SDK::UTexture2D* circleTex = GetCircleTexture(radius);
                        if (circleTex) {
                            float diameter = radius * 2.0f;
                            Vec2 p = { cmd.pos.x - radius, cmd.pos.y - radius };
                            Vec2 sz = { diameter, diameter };
                            InternalDrawRectFilled(p, sz, drawCol, cmd.clippingEnabled, cmd.clipMin, cmd.clipMax, 0.0f, ShadowDrawFlags_RoundCornersNone, circleTex);
                        }
                    }
                    break;
                }
                case ShadowDrawCmdType::Text: {
                    Color textShadowCol = Dumper7_ApplyGamma(cmd.textShadowColor, cmd.gamma);
                    Color textOutlineCol = Dumper7_ApplyGamma(cmd.textOutlineColor, cmd.gamma);
                    InternalDrawText(cmd.text, cmd.pos, drawCol, static_cast<SDK::UFont*>(cmd.font.NativePtr), cmd.fontScale, textShadowCol, textOutlineCol, cmd.textOutline, cmd.noSDF);
                    break;
                }
                case ShadowDrawCmdType::TriangleFilled:
                    InternalDrawTriangleFilled(cmd.p1, cmd.p2, cmd.p3, drawCol, cmd.clippingEnabled, cmd.clipMin, cmd.clipMax, static_cast<SDK::UTexture*>(cmd.texture.NativePtr));
                    break;
                case ShadowDrawCmdType::Triangle:
                    InternalDrawTriangle(cmd.p1, cmd.p2, cmd.p3, drawCol, cmd.thickness, cmd.clippingEnabled, cmd.clipMin, cmd.clipMax, static_cast<SDK::UTexture*>(cmd.texture.NativePtr));
                    break;
                case ShadowDrawCmdType::Polyline:
                    InternalDrawPolyline(cmd.points, cmd.colors, drawCol, cmd.thickness, cmd.closed, cmd.clippingEnabled, cmd.clipMin, cmd.clipMax, cmd.gamma, static_cast<SDK::UTexture*>(cmd.texture.NativePtr));
                    break;
                case ShadowDrawCmdType::ConvexPolyFilled:
                    InternalDrawConvexPolyFilled(cmd.points, drawCol, cmd.clippingEnabled, cmd.clipMin, cmd.clipMax, static_cast<SDK::UTexture*>(cmd.texture.NativePtr));
                    break;
                case ShadowDrawCmdType::ConcavePolyFilled:
                    InternalDrawConcavePolyFilled(cmd.points, drawCol, cmd.clippingEnabled, cmd.clipMin, cmd.clipMax, static_cast<SDK::UTexture*>(cmd.texture.NativePtr));
                    break;
                }
            }
        }
    }
} // namespace Shadow