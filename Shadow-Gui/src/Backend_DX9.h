#pragma once

// #define WIN32_LEAN_AND_MEAN
// #include <windows.h>
#include <d3d9.h>
#include <d3dcompiler.h>
#pragma comment(lib, "d3dcompiler.lib")
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>
#include <cmath>
#include <algorithm>
#include <memory>
#include <cstdint>

#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#include "../misc/stb/stb_image.h"

#define STB_TRUETYPE_IMPLEMENTATION
#include "../misc/stb/stb_truetype.h"

#include "Shadow.h"

#pragma comment(lib, "d3d9.lib")

namespace Shadow {
    // 渲染管线与资源配置常量
    constexpr size_t INITIAL_VERTEX_BUFFER_SIZE = 8192;
    constexpr size_t INITIAL_INDEX_BUFFER_SIZE = 16384;
    constexpr int ATLAS_DEFAULT_WIDTH = 2048;
    constexpr int ATLAS_DEFAULT_HEIGHT = 2048;
    constexpr int ATLAS_PADDING = 1;
    constexpr float MATH_PI = 3.14159265358979323846f;
    constexpr int CIRCLE_MIN_SEGMENTS = 16;
    constexpr int CIRCLE_MAX_SEGMENTS = 128;
    constexpr float CIRCLE_PIXELS_PER_SEGMENT = 3.0f;
    constexpr float AA_FRINGE_SIZE = 1.0f;
    constexpr float AA_HALF_FRINGE_SIZE = 0.5f;
    constexpr float AA_GEOM_EPSILON = 1e-4f;
    constexpr float AA_GEOM_EPSILON_SQ = 1e-6f;
    constexpr float AA_TRIANGLE_MIN_INRADIUS_RATIO = 0.95f;
    constexpr float AA_LINE_CAP_MIN_RATIO = 0.5f;
    constexpr int CORNER_ROUNDING_SEGMENTS = 8;
    constexpr float THICKNESS_HALF_RATIO = 0.5f;
    constexpr float TEXTURE_DEFAULT_UV_MIN = 0.0f;
    constexpr float TEXTURE_DEFAULT_UV_MAX = 1.0f;
    constexpr int RGBA_BYTES_PER_PIXEL = 4;
    constexpr unsigned char COLOR_CHANNEL_MAX = 255;
    constexpr int MIN_TARGET_PIXEL_HEIGHT = 1;
    constexpr int DEFAULT_FALLBACK_FONT_SIZE = 14;
    constexpr float MITER_MIN_DOT_THRESHOLD = 0.1f;
    constexpr float MITER_MAX_LIMIT = 2.0f;
    constexpr float DX9_HALF_PIXEL_OFFSET = -0.5f;
    constexpr float DX9_DEFAULT_GAMMA = 1.0f;
    constexpr float DX9_MIN_GAMMA_DIFF = 0.0001f;
    constexpr float DX9_MIN_ALPHA_THRESHOLD = 0.001f;
    constexpr float DX9_TEXT_OUTLINE_OFFSET = 1.0f;

    // DX9 屏幕空间顶点格式 (D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1)
    struct DX9Vertex {
        float x, y, z, rhw;
        D3DCOLOR col;
        float u, v;
    };
    constexpr DWORD D3DFVF_DX9VERTEX = (D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);

    // 合并批次描述项
    struct DX9DrawBatch {
        uint32_t startIndex = 0;
        uint32_t indexCount = 0;
        IDirect3DTexture9* pTexture = nullptr;
        RECT scissorRect{};
        float gamma = DX9_DEFAULT_GAMMA;
    };

    // 字形度量缓存项
    struct DX9Glyph {
        float width;
        float height;
        float xOff;
        float yOff;
        float xAdvance;
        Vec2 uv0;
        Vec2 uv1;
    };

    // 字符与字号双维度复合键
    struct GlyphKey {
        uint32_t Codepoint;
        int PixelHeight;

        bool operator==(const GlyphKey& other) const noexcept {
            return Codepoint == other.Codepoint && PixelHeight == other.PixelHeight;
        }
    };

    struct GlyphKeyHasher {
        size_t operator()(const GlyphKey& k) const noexcept {
            return std::hash<uint32_t>()(k.Codepoint) ^ (std::hash<int>()(k.PixelHeight) << 16);
        }
    };

    // 字体资源封装结构体 (支持动态多尺寸按需矢量光栅化)
    struct DX9FontResource {
        stbtt_fontinfo FontInfo{};
        std::vector<unsigned char> FontBuffer;
        int BaseFontSize = DEFAULT_FALLBACK_FONT_SIZE;
        int Ascent = 0;
        int Descent = 0;
        int LineGap = 0;

        int AtlasWidth = ATLAS_DEFAULT_WIDTH;
        int AtlasHeight = ATLAS_DEFAULT_HEIGHT;
        std::vector<uint32_t> AtlasPixels;
        int CurrentShelfX = ATLAS_PADDING;
        int CurrentShelfY = ATLAS_PADDING;
        int CurrentShelfH = 0;
        int DirtyMinY = AtlasHeight;
        int DirtyMaxY = 0;
        bool AtlasDirty = false;

        IDirect3DTexture9* AtlasTexture = nullptr;
        std::unordered_map<GlyphKey, DX9Glyph, GlyphKeyHasher> Glyphs;

        ~DX9FontResource() {
            if (AtlasTexture) { AtlasTexture->Release(); AtlasTexture = nullptr; }
        }
    };

    // 字体复合缓存键
    struct FontBufferCacheKey {
        const void* BufferPtr;
        int32_t FontSize;
        bool operator==(const FontBufferCacheKey& o) const {
            return BufferPtr == o.BufferPtr && FontSize == o.FontSize;
        }
    };

    struct FontBufferCacheHasher {
        size_t operator()(const FontBufferCacheKey& k) const noexcept {
            return std::hash<const void*>()(k.BufferPtr) ^ (std::hash<int>()(k.FontSize) << 1);
        }
    };

    struct FontFileCacheKey {
        std::wstring FilePath;
        int32_t FontSize;
        bool operator==(const FontFileCacheKey& o) const {
            return FilePath == o.FilePath && FontSize == o.FontSize;
        }
    };

    struct FontFileCacheHasher {
        size_t operator()(const FontFileCacheKey& k) const noexcept {
            return std::hash<std::wstring>()(k.FilePath) ^ (std::hash<int>()(k.FontSize) << 1);
        }
    };

    // 后端全局状态
    inline IDirect3DDevice9* g_DX9_Device = nullptr;
    inline IDirect3DPixelShader9* g_DX9_PixelShader = nullptr;

    inline IDirect3DVertexBuffer9* g_DX9_VB = nullptr;
    inline IDirect3DIndexBuffer9* g_DX9_IB = nullptr;
    inline size_t g_DX9_VertexBufferSize = INITIAL_VERTEX_BUFFER_SIZE;
    inline size_t g_DX9_IndexBufferSize = INITIAL_INDEX_BUFFER_SIZE;

    inline IDirect3DTexture9* g_DX9_WhiteTexture = nullptr;

    inline std::vector<std::unique_ptr<DX9FontResource>> g_DX9_FontPool;
    inline std::unordered_map<FontFileCacheKey, ShadowFont, FontFileCacheHasher> g_DX9_FileFontCache;
    inline std::unordered_map<FontBufferCacheKey, ShadowFont, FontBufferCacheHasher> g_DX9_BufferFontCache;

    inline std::vector<IDirect3DTexture9*> g_DX9_TexturePool;
    inline std::unordered_map<std::wstring, ShadowTexture> g_DX9_FileTextureCache;
    inline std::unordered_map<const void*, ShadowTexture> g_DX9_BufferTextureCache;

    // 颜色转换：Color (浮点 RGBA) 转换为 D3DCOLOR (0xAARRGGBB)
    inline D3DCOLOR DX9_ToD3DColor(Color col) {
        auto Clamp255 = [](float f) -> DWORD {
            int n = static_cast<int>(f * 255.0f);
            return static_cast<DWORD>(std::clamp(n, 0, 255));
            };
        return (Clamp255(col.a) << 24) | (Clamp255(col.r) << 16) | (Clamp255(col.g) << 8) | Clamp255(col.b);
    }

    // 按比例缩放 D3DCOLOR 的 Alpha 通道（用于抗锯齿边缘覆盖率衰减）
    inline D3DCOLOR DX9_ScaleD3DColorAlpha(D3DCOLOR col, float alphaScale) {
        DWORD a = (col >> 24) & 0xFF;
        DWORD scaledA = static_cast<DWORD>(std::clamp(std::round(static_cast<float>(a) * alphaScale), 0.0f, static_cast<float>(COLOR_CHANNEL_MAX)));
        return (scaledA << 24) | (col & 0x00FFFFFF);
    }

    // UTF-8 解码为 UTF-32 Codepoint
    inline uint32_t DX9_DecodeUTF8(const char*& text, const char* end) {
        if (text >= end) return 0;
        unsigned char c = static_cast<unsigned char>(*text++);
        if (c < 0x80) return c;
        if ((c & 0xE0) == 0xC0) {
            if (text >= end) return 0;
            return ((c & 0x1F) << 6) | (static_cast<unsigned char>(*text++) & 0x3F);
        }
        if ((c & 0xF0) == 0xE0) {
            if (text + 1 >= end) return 0;
            uint32_t cp = ((c & 0x0F) << 12);
            cp |= (static_cast<unsigned char>(*text++) & 0x3F) << 6;
            cp |= (static_cast<unsigned char>(*text++) & 0x3F);
            return cp;
        }
        if ((c & 0xF8) == 0xF0) {
            if (text + 2 >= end) return 0;
            uint32_t cp = ((c & 0x07) << 18);
            cp |= (static_cast<unsigned char>(*text++) & 0x3F) << 12;
            cp |= (static_cast<unsigned char>(*text++) & 0x3F) << 6;
            cp |= (static_cast<unsigned char>(*text++) & 0x3F);
            return cp;
        }
        return c;
    }

    // 根据物理像素高度按需光栅化矢量字形
    inline const DX9Glyph* DX9_GetOrBakeGlyph(DX9FontResource* font, uint32_t codepoint, int pixelHeight) {
        if (!font) return nullptr;
        if (pixelHeight < MIN_TARGET_PIXEL_HEIGHT) {
            pixelHeight = MIN_TARGET_PIXEL_HEIGHT;
        }

        GlyphKey key{ codepoint, pixelHeight };
        auto it = font->Glyphs.find(key);
        if (it != font->Glyphs.end()) {
            return &it->second;
        }

        float scale = stbtt_ScaleForPixelHeight(&font->FontInfo, static_cast<float>(pixelHeight));

        int glyphIndex = stbtt_FindGlyphIndex(&font->FontInfo, static_cast<int>(codepoint));
        if (glyphIndex == 0 && codepoint != ' ') {
            glyphIndex = stbtt_FindGlyphIndex(&font->FontInfo, '?');
        }

        int advanceWidth = 0, leftSideBearing = 0;
        stbtt_GetGlyphHMetrics(&font->FontInfo, glyphIndex, &advanceWidth, &leftSideBearing);

        int ix0 = 0, iy0 = 0, ix1 = 0, iy1 = 0;
        stbtt_GetGlyphBitmapBox(&font->FontInfo, glyphIndex, scale, scale, &ix0, &iy0, &ix1, &iy1);

        int glyphWidth = ix1 - ix0;
        int glyphHeight = iy1 - iy0;

        if (font->CurrentShelfX + glyphWidth + ATLAS_PADDING >= font->AtlasWidth) {
            font->CurrentShelfY += font->CurrentShelfH + ATLAS_PADDING;
            font->CurrentShelfX = ATLAS_PADDING;
            font->CurrentShelfH = 0;
        }

        if (font->CurrentShelfY + glyphHeight + ATLAS_PADDING >= font->AtlasHeight) {
            font->Glyphs.clear();
            std::fill(font->AtlasPixels.begin(), font->AtlasPixels.end(), 0x00FFFFFF);
            font->CurrentShelfX = ATLAS_PADDING;
            font->CurrentShelfY = ATLAS_PADDING;
            font->CurrentShelfH = 0;
            font->DirtyMinY = 0;
            font->DirtyMaxY = font->AtlasHeight;
            font->AtlasDirty = true;
        }

        int atlasX = font->CurrentShelfX;
        int atlasY = font->CurrentShelfY;

        if (glyphWidth > 0 && glyphHeight > 0) {
            std::vector<unsigned char> tempAlpha(glyphWidth * glyphHeight, 0);
            stbtt_MakeGlyphBitmap(&font->FontInfo, tempAlpha.data(), glyphWidth, glyphHeight, glyphWidth, scale, scale, glyphIndex);

            for (int r = 0; r < glyphHeight; ++r) {
                for (int c = 0; c < glyphWidth; ++c) {
                    unsigned char alpha = tempAlpha[r * glyphWidth + c];
                    size_t dstIdx = static_cast<size_t>((atlasY + r) * font->AtlasWidth + (atlasX + c));
                    // 存储为 0xAARRGGBB (ARGB)
                    font->AtlasPixels[dstIdx] = (static_cast<uint32_t>(alpha) << 24) | 0x00FFFFFF;
                }
            }

            font->DirtyMinY = std::min(font->DirtyMinY, atlasY);
            font->DirtyMaxY = std::max(font->DirtyMaxY, atlasY + glyphHeight);
            font->AtlasDirty = true;
        }

        font->CurrentShelfX += glyphWidth + ATLAS_PADDING;
        if (glyphHeight > font->CurrentShelfH) {
            font->CurrentShelfH = glyphHeight;
        }

        DX9Glyph glyph{};
        glyph.width = static_cast<float>(glyphWidth);
        glyph.height = static_cast<float>(glyphHeight);
        glyph.xAdvance = static_cast<float>(advanceWidth) * scale;
        glyph.xOff = static_cast<float>(ix0);
        glyph.yOff = static_cast<float>(iy0) + static_cast<float>(font->Ascent) * scale;
        glyph.uv0 = { static_cast<float>(atlasX) / static_cast<float>(font->AtlasWidth), static_cast<float>(atlasY) / static_cast<float>(font->AtlasHeight) };
        glyph.uv1 = { static_cast<float>(atlasX + glyphWidth) / static_cast<float>(font->AtlasWidth), static_cast<float>(atlasY + glyphHeight) / static_cast<float>(font->AtlasHeight) };

        auto [insertedIt, _] = font->Glyphs.emplace(key, glyph);
        return &insertedIt->second;
    }

    // 将图集提交上传至 DX9 纹理 (使用 D3DPOOL_MANAGED 托管池，Reset 期间无需销毁)
    inline void DX9_UpdateAtlasTexture(DX9FontResource* font) {
        if (!font || !g_DX9_Device) return;
        bool isInitialCreate = (font->AtlasTexture == nullptr);
        if (!isInitialCreate && !font->AtlasDirty) return;

        if (isInitialCreate) {
            if (FAILED(g_DX9_Device->CreateTexture(
                font->AtlasWidth, font->AtlasHeight, 1, 0,
                D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &font->AtlasTexture, nullptr))) {
                return;
            }
        }

        int copyMinY = isInitialCreate ? 0 : std::clamp(font->DirtyMinY, 0, font->AtlasHeight);
        int copyMaxY = isInitialCreate ? font->AtlasHeight : std::clamp(font->DirtyMaxY, 0, font->AtlasHeight);

        if (copyMaxY > copyMinY) {
            RECT dirtyRect{ 0, copyMinY, font->AtlasWidth, copyMaxY };
            D3DLOCKED_RECT lockedRect;
            if (SUCCEEDED(font->AtlasTexture->LockRect(0, &lockedRect, isInitialCreate ? nullptr : &dirtyRect, 0))) {
                for (int y = copyMinY; y < copyMaxY; ++y) {
                    memcpy(
                        static_cast<unsigned char*>(lockedRect.pBits) + (y - copyMinY) * lockedRect.Pitch,
                        font->AtlasPixels.data() + static_cast<size_t>(y) * font->AtlasWidth,
                        static_cast<size_t>(font->AtlasWidth) * sizeof(uint32_t)
                    );
                }
                font->AtlasTexture->UnlockRect(0);
            }
        }

        font->DirtyMinY = font->AtlasHeight;
        font->DirtyMaxY = 0;
        font->AtlasDirty = false;
    }

    // 准确文本尺寸度量
    inline Vec2 DX9_MeasureText(ShadowFont shadowFont, float fontScale, bool noSDF, std::string_view text) {
        if (!shadowFont.NativePtr || text.empty()) {
            return { 0.f, 0.f };
        }

        auto* font = static_cast<DX9FontResource*>(shadowFont.NativePtr);
        const auto& style = Shadow::GetStyle();
        int targetPixelHeight = std::max(MIN_TARGET_PIXEL_HEIGHT, static_cast<int>(std::round(font->BaseFontSize * fontScale * style.FontScaleDpi)));

        float scale = stbtt_ScaleForPixelHeight(&font->FontInfo, static_cast<float>(targetPixelHeight));
        float fontLineHeight = static_cast<float>(font->Ascent - font->Descent) * scale;
        if (fontLineHeight <= 0.0f) {
            fontLineHeight = static_cast<float>(targetPixelHeight);
        }

        float width = 0.0f;
        const char* p = text.data();
        const char* end = p + text.size();

        while (p < end) {
            uint32_t cp = DX9_DecodeUTF8(p, end);
            if (cp == 0) break;
            const DX9Glyph* g = DX9_GetOrBakeGlyph(font, cp, targetPixelHeight);
            if (g) {
                width += g->xAdvance;
            }
        }

        return { width, fontLineHeight };
    }

    inline ShadowTexture DX9_LoadTextureFromBuffer(const unsigned char* BufferData, size_t BufferSize) {
        if (!BufferData || BufferSize == 0 || !g_DX9_Device) return ShadowTexture{};

        auto it = g_DX9_BufferTextureCache.find(BufferData);
        if (it != g_DX9_BufferTextureCache.end()) return it->second;

        int width = 0, height = 0, channels = 0;
        unsigned char* image = stbi_load_from_memory(BufferData, static_cast<int>(BufferSize), &width, &height, &channels, 4);
        if (!image) return ShadowTexture{};

        IDirect3DTexture9* pTexture = nullptr;
        HRESULT hr = g_DX9_Device->CreateTexture(width, height, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &pTexture, nullptr);
        if (FAILED(hr)) {
            stbi_image_free(image);
            return ShadowTexture{};
        }

        D3DLOCKED_RECT lockedRect;
        if (SUCCEEDED(pTexture->LockRect(0, &lockedRect, nullptr, 0))) {
            for (int y = 0; y < height; ++y) {
                uint32_t* pDst = reinterpret_cast<uint32_t*>(static_cast<unsigned char*>(lockedRect.pBits) + y * lockedRect.Pitch);
                const unsigned char* pSrc = image + y * width * 4;
                for (int x = 0; x < width; ++x) {
                    unsigned char r = pSrc[x * 4 + 0];
                    unsigned char g = pSrc[x * 4 + 1];
                    unsigned char b = pSrc[x * 4 + 2];
                    unsigned char a = pSrc[x * 4 + 3];
                    // RGBA 转化为 D3DFMT_A8R8G8B8 (ARGB)
                    pDst[x] = (static_cast<uint32_t>(a) << 24) | (static_cast<uint32_t>(r) << 16) | (static_cast<uint32_t>(g) << 8) | static_cast<uint32_t>(b);
                }
            }
            pTexture->UnlockRect(0);
        }

        stbi_image_free(image);

        g_DX9_TexturePool.push_back(pTexture);
        ShadowTexture tex{ pTexture };
        g_DX9_BufferTextureCache[BufferData] = tex;
        return tex;
    }

    inline ShadowTexture DX9_LoadTextureFromFile(const wchar_t* FilePath) {
        if (!FilePath || !g_DX9_Device) return ShadowTexture{};

        auto it = g_DX9_FileTextureCache.find(FilePath);
        if (it != g_DX9_FileTextureCache.end()) return it->second;

        FILE* f = nullptr;
        _wfopen_s(&f, FilePath, L"rb");
        if (!f) return ShadowTexture{};

        fseek(f, 0, SEEK_END);
        long size = ftell(f);
        fseek(f, 0, SEEK_SET);

        if (size <= 0) {
            fclose(f);
            return ShadowTexture{};
        }

        std::vector<unsigned char> buffer(size);
        fread(buffer.data(), 1, size, f);
        fclose(f);

        ShadowTexture tex = DX9_LoadTextureFromBuffer(buffer.data(), buffer.size());
        if (tex) {
            g_DX9_FileTextureCache[FilePath] = tex;
        }
        return tex;
    }

    inline ShadowFont DX9_LoadFontFromBuffer(const unsigned char* BufferData, size_t BufferSize, int32_t FontSize = DEFAULT_FONT_SIZE) {
        if (!BufferData || BufferSize == 0) return ShadowFont{};

        const auto& style = Shadow::GetStyle();
        int targetFontSize = (FontSize >= MIN_VALID_FONT_SIZE) ? FontSize : static_cast<int>(style.FallbackFontSize);
        if (targetFontSize <= 0) targetFontSize = DEFAULT_FALLBACK_FONT_SIZE;

        FontBufferCacheKey key{ BufferData, targetFontSize };
        auto it = g_DX9_BufferFontCache.find(key);
        if (it != g_DX9_BufferFontCache.end()) return it->second;

        auto fontRes = std::make_unique<DX9FontResource>();
        fontRes->FontBuffer.assign(BufferData, BufferData + BufferSize);

        int fontOffset = stbtt_GetFontOffsetForIndex(fontRes->FontBuffer.data(), 0);
        if (fontOffset < 0) {
            fontOffset = 0;
        }

        if (!stbtt_InitFont(&fontRes->FontInfo, fontRes->FontBuffer.data(), fontOffset)) {
            return ShadowFont{};
        }

        fontRes->BaseFontSize = targetFontSize;
        stbtt_GetFontVMetrics(&fontRes->FontInfo, &fontRes->Ascent, &fontRes->Descent, &fontRes->LineGap);

        fontRes->AtlasPixels.resize(static_cast<size_t>(fontRes->AtlasWidth * fontRes->AtlasHeight), 0x00FFFFFF);

        for (uint32_t c = 32; c <= 126; ++c) {
            DX9_GetOrBakeGlyph(fontRes.get(), c, targetFontSize);
        }

        ShadowFont shadowFont{ fontRes.get() };
        g_DX9_BufferFontCache[key] = shadowFont;
        g_DX9_FontPool.push_back(std::move(fontRes));
        return shadowFont;
    }

    inline ShadowFont DX9_LoadFontFromFile(const wchar_t* FilePath, int32_t FontSize = DEFAULT_FONT_SIZE) {
        if (!FilePath) return ShadowFont{};

        const auto& style = Shadow::GetStyle();
        int targetFontSize = (FontSize >= MIN_VALID_FONT_SIZE) ? FontSize : static_cast<int>(style.FallbackFontSize);
        if (targetFontSize <= 0) targetFontSize = DEFAULT_FALLBACK_FONT_SIZE;

        FontFileCacheKey key{ FilePath, targetFontSize };
        auto it = g_DX9_FileFontCache.find(key);
        if (it != g_DX9_FileFontCache.end()) return it->second;

        FILE* f = nullptr;
        _wfopen_s(&f, FilePath, L"rb");
        if (!f) return ShadowFont{};

        fseek(f, 0, SEEK_END);
        long size = ftell(f);
        fseek(f, 0, SEEK_SET);

        if (size <= 0) {
            fclose(f);
            return ShadowFont{};
        }

        std::vector<unsigned char> buffer(size);
        fread(buffer.data(), 1, size, f);
        fclose(f);

        auto fontRes = std::make_unique<DX9FontResource>();
        fontRes->FontBuffer = std::move(buffer);

        int fontOffset = stbtt_GetFontOffsetForIndex(fontRes->FontBuffer.data(), 0);
        if (fontOffset < 0) {
            fontOffset = 0;
        }

        if (!stbtt_InitFont(&fontRes->FontInfo, fontRes->FontBuffer.data(), fontOffset)) {
            return ShadowFont{};
        }

        fontRes->BaseFontSize = targetFontSize;
        stbtt_GetFontVMetrics(&fontRes->FontInfo, &fontRes->Ascent, &fontRes->Descent, &fontRes->LineGap);

        fontRes->AtlasPixels.resize(static_cast<size_t>(fontRes->AtlasWidth * fontRes->AtlasHeight), 0x00FFFFFF);

        for (uint32_t c = 32; c <= 126; ++c) {
            DX9_GetOrBakeGlyph(fontRes.get(), c, targetFontSize);
        }

        ShadowFont shadowFont{ fontRes.get() };
        g_DX9_FileFontCache[key] = shadowFont;
        g_DX9_FontPool.push_back(std::move(fontRes));
        return shadowFont;
    }

    inline void DX9_RegisterBackendCallbacks() {
        if (GuiContext* ctx = Shadow::GetCurrentContext()) {
            ctx->TextSizeFn = &DX9_MeasureText;
            ctx->LoadTextureFromBufferCallback = &DX9_LoadTextureFromBuffer;
            ctx->LoadTextureFromFileCallback = &DX9_LoadTextureFromFile;
            ctx->LoadFontFromFileCallback = &DX9_LoadFontFromFile;
            ctx->LoadFontFromBufferCallback = &DX9_LoadFontFromBuffer;
            ctx->BackendSupportsTextPixelClipping = true;
        }
    }

    // 创建动态资源（VB / IB / 1x1 白纹理）
    inline bool DX9_CreateDeviceObjects() {
        if (!g_DX9_Device) return false;

        if (!g_DX9_WhiteTexture) {
            if (FAILED(g_DX9_Device->CreateTexture(1, 1, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &g_DX9_WhiteTexture, nullptr))) {
                return false;
            }
            D3DLOCKED_RECT lr;
            if (SUCCEEDED(g_DX9_WhiteTexture->LockRect(0, &lr, nullptr, 0))) {
                *reinterpret_cast<uint32_t*>(lr.pBits) = 0xFFFFFFFF;
                g_DX9_WhiteTexture->UnlockRect(0);
            }
        }

        if (!g_DX9_PixelShader) {
            const char* pixelShaderHLSL =
                "sampler2D TextureSampler : register(s0);\n"
                "float4 GammaParams : register(c0);\n"
                "struct PS_INPUT {\n"
                "    float4 col : COLOR0;\n"
                "    float2 uv  : TEXCOORD0;\n"
                "};\n"
                "float4 main(PS_INPUT input) : COLOR0 {\n"
                "    float4 texColor = tex2D(TextureSampler, input.uv);\n"
                "    float4 outColor = input.col * texColor;\n"
                "    outColor.rgb = pow(max(outColor.rgb, 0.0f), GammaParams.x);\n"
                "    return outColor;\n"
                "}\n";

            ID3DBlob* psBlob = nullptr;
            if (FAILED(D3DCompile(pixelShaderHLSL, strlen(pixelShaderHLSL), nullptr, nullptr, nullptr, "main", "ps_2_0", 0, 0, &psBlob, nullptr))) {
                return false;
            }
            HRESULT hr = g_DX9_Device->CreatePixelShader(reinterpret_cast<const DWORD*>(psBlob->GetBufferPointer()), &g_DX9_PixelShader);
            psBlob->Release();
            if (FAILED(hr)) return false;
        }

        return true;
    }

    // 释放默认池（D3DPOOL_DEFAULT）资源，供 Reset 之前调用
    inline void DX9_InvalidateDeviceObjects() {
        if (g_DX9_VB) { g_DX9_VB->Release(); g_DX9_VB = nullptr; }
        if (g_DX9_IB) { g_DX9_IB->Release(); g_DX9_IB = nullptr; }
        if (g_DX9_PixelShader) { g_DX9_PixelShader->Release(); g_DX9_PixelShader = nullptr; }
    }

    inline bool DX9_Init(IDirect3DDevice9* device) {
        g_DX9_Device = device;

        DX9_RegisterBackendCallbacks();
        return DX9_CreateDeviceObjects();
    }

    inline void DX9_Shutdown() {
        DX9_InvalidateDeviceObjects();
        if (g_DX9_WhiteTexture) { g_DX9_WhiteTexture->Release(); g_DX9_WhiteTexture = nullptr; }

        g_DX9_FontPool.clear();
        g_DX9_FileFontCache.clear();
        g_DX9_BufferFontCache.clear();

        for (auto* tex : g_DX9_TexturePool) {
            if (tex) tex->Release();
        }
        g_DX9_TexturePool.clear();
        g_DX9_FileTextureCache.clear();
        g_DX9_BufferTextureCache.clear();

        g_DX9_Device = nullptr;
    }

    inline void DX9_NewFrame() {
        if (!g_DX9_WhiteTexture) {
            DX9_CreateDeviceObjects();
        }

        DX9_RegisterBackendCallbacks();

        ShadowIO& io = Shadow::GetIO();
        io.BackendRenderer = BackendRenderer::DX9;

        if (GuiContext* ctx = Shadow::GetCurrentContext(); ctx && !ctx->DefaultFont) {
            ctx->DefaultFont = DX9_LoadFontFromFile(L"C:\\Windows\\Fonts\\msyh.ttc", DEFAULT_FALLBACK_FONT_SIZE);
            if (!ctx->DefaultFont) {
                ctx->DefaultFont = DX9_LoadFontFromFile(L"C:\\Windows\\Fonts\\simhei.ttf", DEFAULT_FALLBACK_FONT_SIZE);
            }
            if (!ctx->DefaultFont) {
                ctx->DefaultFont = DX9_LoadFontFromFile(L"C:\\Windows\\Fonts\\arial.ttf", DEFAULT_FALLBACK_FONT_SIZE);
            }
        }
    }

    struct DX9TextGlyphQuad {
        float x0, y0, x1, y1;
        Vec2 uv0, uv1;
    };

    // 内部几何生成与批次合并构建器
    struct DX9MeshBuilder {
        std::vector<DX9Vertex> Vertices;
        std::vector<uint32_t> Indices;
        std::vector<DX9DrawBatch> Batches;
        std::vector<Vec2> TempPoints;
        std::vector<Vec2> TempStrokePoints;
        std::vector<D3DCOLOR> TempStrokeColors;
        std::vector<Vec2> TempTangents;
        std::vector<Vec2> TempNormals;
        std::vector<DX9TextGlyphQuad> TempTextQuads;

        void Clear() {
            Vertices.clear();
            Indices.clear();
            Batches.clear();
        }

        void EnsureBatch(IDirect3DTexture9* pTexture, const RECT& scissor, float gamma) {
            if (!Batches.empty()) {
                auto& last = Batches.back();
                if (last.pTexture == pTexture &&
                    last.scissorRect.left == scissor.left &&
                    last.scissorRect.top == scissor.top &&
                    last.scissorRect.right == scissor.right &&
                    last.scissorRect.bottom == scissor.bottom &&
                    std::abs(last.gamma - gamma) < DX9_MIN_GAMMA_DIFF) {
                    return;
                }
            }
            DX9DrawBatch newBatch{};
            newBatch.startIndex = static_cast<uint32_t>(Indices.size());
            newBatch.indexCount = 0;
            newBatch.pTexture = pTexture;
            newBatch.scissorRect = scissor;
            newBatch.gamma = gamma;
            Batches.push_back(newBatch);
        }

        void AddVertex(Vec2 pos, Vec2 uv, D3DCOLOR col) {
            // 施加 DX9 -0.5f 像素偏移校准，实现 100% 锐利清晰度
            Vertices.push_back({ pos.x + DX9_HALF_PIXEL_OFFSET, pos.y + DX9_HALF_PIXEL_OFFSET, 0.0f, 1.0f, col, uv.x, uv.y });
        }

        void AddTriangleIndices(uint32_t i0, uint32_t i1, uint32_t i2) {
            Indices.push_back(i0);
            Indices.push_back(i1);
            Indices.push_back(i2);
            if (!Batches.empty()) {
                Batches.back().indexCount += 3;
            }
        }

        void DeduplicateClosedPoints(std::vector<Vec2>& points) {
            if (points.size() < 2) return;
            size_t writeIdx = 1;
            for (size_t i = 1; i < points.size(); ++i) {
                float dx = points[i].x - points[writeIdx - 1].x;
                float dy = points[i].y - points[writeIdx - 1].y;
                if (dx * dx + dy * dy > AA_GEOM_EPSILON_SQ) {
                    points[writeIdx++] = points[i];
                }
            }
            points.resize(writeIdx);
            while (points.size() > 1) {
                float dx = points.back().x - points.front().x;
                float dy = points.back().y - points.front().y;
                if (dx * dx + dy * dy <= AA_GEOM_EPSILON_SQ) {
                    points.pop_back();
                }
                else {
                    break;
                }
            }
        }

        void BuildThickLine(Vec2 p0, Vec2 p1, D3DCOLOR col, float thickness) {
            if (thickness <= 0.0f) return;
            float dx = p1.x - p0.x;
            float dy = p1.y - p0.y;
            float len = std::sqrt(dx * dx + dy * dy);
            if (len <= AA_GEOM_EPSILON) return;

            float tx = dx / len;
            float ty = dy / len;
            float nx = -ty;
            float ny = tx;

            float capInset = std::min(AA_HALF_FRINGE_SIZE, len * AA_LINE_CAP_MIN_RATIO);
            float capOutset = AA_FRINGE_SIZE - capInset;
            Vec2 p0In{ p0.x + tx * capInset, p0.y + ty * capInset };
            Vec2 p1In{ p1.x - tx * capInset, p1.y - ty * capInset };
            Vec2 p0Out{ p0.x - tx * capOutset, p0.y - ty * capOutset };
            Vec2 p1Out{ p1.x + tx * capOutset, p1.y + ty * capOutset };
            D3DCOLOR fringeCol = col & 0x00FFFFFF;

            if (thickness < AA_FRINGE_SIZE) {
                D3DCOLOR coreCol = DX9_ScaleD3DColorAlpha(col, thickness / AA_FRINGE_SIZE);
                float halfOuter = AA_FRINGE_SIZE;

                uint32_t idx = static_cast<uint32_t>(Vertices.size());
                AddVertex(p0In, { 0.f, 0.f }, coreCol);
                AddVertex(p1In, { 0.f, 0.f }, coreCol);
                AddVertex({ p0Out.x + nx * halfOuter, p0Out.y + ny * halfOuter }, { 0.f, 0.f }, fringeCol);
                AddVertex({ p0Out.x - nx * halfOuter, p0Out.y - ny * halfOuter }, { 0.f, 0.f }, fringeCol);
                AddVertex({ p1Out.x - nx * halfOuter, p1Out.y - ny * halfOuter }, { 0.f, 0.f }, fringeCol);
                AddVertex({ p1Out.x + nx * halfOuter, p1Out.y + ny * halfOuter }, { 0.f, 0.f }, fringeCol);

                AddTriangleIndices(idx + 0, idx + 1, idx + 5);
                AddTriangleIndices(idx + 0, idx + 5, idx + 2);
                AddTriangleIndices(idx + 0, idx + 3, idx + 4);
                AddTriangleIndices(idx + 0, idx + 4, idx + 1);
                AddTriangleIndices(idx + 0, idx + 2, idx + 3);
                AddTriangleIndices(idx + 1, idx + 4, idx + 5);
                return;
            }

            float halfInner = (thickness - AA_FRINGE_SIZE) * THICKNESS_HALF_RATIO;
            float halfOuter = halfInner + AA_FRINGE_SIZE;

            uint32_t idx = static_cast<uint32_t>(Vertices.size());
            AddVertex({ p0In.x + nx * halfInner, p0In.y + ny * halfInner }, { 0.f, 0.f }, col);
            AddVertex({ p0In.x - nx * halfInner, p0In.y - ny * halfInner }, { 0.f, 0.f }, col);
            AddVertex({ p1In.x - nx * halfInner, p1In.y - ny * halfInner }, { 0.f, 0.f }, col);
            AddVertex({ p1In.x + nx * halfInner, p1In.y + ny * halfInner }, { 0.f, 0.f }, col);

            AddVertex({ p0Out.x + nx * halfOuter, p0Out.y + ny * halfOuter }, { 0.f, 0.f }, fringeCol);
            AddVertex({ p0Out.x - nx * halfOuter, p0Out.y - ny * halfOuter }, { 0.f, 0.f }, fringeCol);
            AddVertex({ p1Out.x - nx * halfOuter, p1Out.y - ny * halfOuter }, { 0.f, 0.f }, fringeCol);
            AddVertex({ p1Out.x + nx * halfOuter, p1Out.y + ny * halfOuter }, { 0.f, 0.f }, fringeCol);

            AddTriangleIndices(idx + 0, idx + 1, idx + 2);
            AddTriangleIndices(idx + 0, idx + 2, idx + 3);
            AddTriangleIndices(idx + 0, idx + 3, idx + 7);
            AddTriangleIndices(idx + 0, idx + 7, idx + 4);
            AddTriangleIndices(idx + 1, idx + 5, idx + 6);
            AddTriangleIndices(idx + 1, idx + 6, idx + 2);
            AddTriangleIndices(idx + 0, idx + 4, idx + 5);
            AddTriangleIndices(idx + 0, idx + 5, idx + 1);
            AddTriangleIndices(idx + 3, idx + 2, idx + 6);
            AddTriangleIndices(idx + 3, idx + 6, idx + 7);
        }

        void BuildPolylineStroke(const Vec2* points, const Color* colors, size_t pointCount, D3DCOLOR col, bool closed, float thickness) {
            if (!points || pointCount < 2 || thickness <= 0.0f) return;

            TempStrokePoints.clear();
            TempStrokeColors.clear();
            TempStrokePoints.reserve(pointCount);
            if (colors) TempStrokeColors.reserve(pointCount);

            TempStrokePoints.push_back(points[0]);
            if (colors) TempStrokeColors.push_back(DX9_ToD3DColor(colors[0]));

            for (size_t i = 1; i < pointCount; ++i) {
                float dx = points[i].x - TempStrokePoints.back().x;
                float dy = points[i].y - TempStrokePoints.back().y;
                if (dx * dx + dy * dy > AA_GEOM_EPSILON_SQ) {
                    TempStrokePoints.push_back(points[i]);
                    if (colors) TempStrokeColors.push_back(DX9_ToD3DColor(colors[i]));
                }
                else if (!closed && i + 1 == pointCount && TempStrokePoints.size() >= 2) {
                    TempStrokePoints.back() = points[i];
                    if (colors) TempStrokeColors.back() = DX9_ToD3DColor(colors[i]);
                }
            }

            if (closed) {
                while (TempStrokePoints.size() > 1) {
                    float dx = TempStrokePoints.back().x - TempStrokePoints.front().x;
                    float dy = TempStrokePoints.back().y - TempStrokePoints.front().y;
                    if (dx * dx + dy * dy <= AA_GEOM_EPSILON_SQ) {
                        TempStrokePoints.pop_back();
                        if (colors) TempStrokeColors.pop_back();
                    }
                    else {
                        break;
                    }
                }
            }

            size_t count = TempStrokePoints.size();
            if (count < 2) return;
            if (count == 2) closed = false;

            size_t segCount = closed ? count : (count - 1);
            TempTangents.resize(segCount);
            TempNormals.resize(segCount);

            float segLen0 = 0.0f;
            float segLenLast = 0.0f;
            for (size_t i = 0; i < segCount; ++i) {
                size_t next = (i + 1 == count) ? 0 : (i + 1);
                float dx = TempStrokePoints[next].x - TempStrokePoints[i].x;
                float dy = TempStrokePoints[next].y - TempStrokePoints[i].y;
                float len = std::sqrt(dx * dx + dy * dy);
                if (i == 0) segLen0 = len;
                if (i + 1 == segCount) segLenLast = len;
                if (len > AA_GEOM_EPSILON) {
                    TempTangents[i] = { dx / len, dy / len };
                    TempNormals[i] = { dy / len, -dx / len };
                }
                else {
                    TempTangents[i] = { 1.f, 0.f };
                    TempNormals[i] = { 0.f, -1.f };
                }
            }

            uint32_t baseIdx = static_cast<uint32_t>(Vertices.size());
            bool thinStroke = (thickness < AA_FRINGE_SIZE);

            if (thinStroke) {
                float alphaScale = thickness / AA_FRINGE_SIZE;
                float halfOuter = AA_FRINGE_SIZE;

                for (size_t i = 0; i < count; ++i) {
                    D3DCOLOR vCol = colors ? TempStrokeColors[i] : col;
                    D3DCOLOR coreCol = DX9_ScaleD3DColorAlpha(vCol, alphaScale);
                    D3DCOLOR fringeCol = vCol & 0x00FFFFFF;

                    if (!closed && i == 0) {
                        float capInset = std::min(AA_HALF_FRINGE_SIZE, segLen0 * 0.25f);
                        float capOutset = AA_FRINGE_SIZE - capInset;
                        Vec2 pIn{ TempStrokePoints[0].x + TempTangents[0].x * capInset, TempStrokePoints[0].y + TempTangents[0].y * capInset };
                        Vec2 pOut{ TempStrokePoints[0].x - TempTangents[0].x * capOutset, TempStrokePoints[0].y - TempTangents[0].y * capOutset };

                        AddVertex({ pOut.x + TempNormals[0].x * halfOuter, pOut.y + TempNormals[0].y * halfOuter }, { 0.f, 0.f }, fringeCol);
                        AddVertex(pIn, { 0.f, 0.f }, coreCol);
                        AddVertex({ pOut.x - TempNormals[0].x * halfOuter, pOut.y - TempNormals[0].y * halfOuter }, { 0.f, 0.f }, fringeCol);
                        AddTriangleIndices(baseIdx + 0, baseIdx + 1, baseIdx + 2);
                    }
                    else if (!closed && i + 1 == count) {
                        size_t lastSeg = segCount - 1;
                        float capInset = std::min(AA_HALF_FRINGE_SIZE, segLenLast * 0.25f);
                        float capOutset = AA_FRINGE_SIZE - capInset;
                        Vec2 pIn{ TempStrokePoints[i].x - TempTangents[lastSeg].x * capInset, TempStrokePoints[i].y - TempTangents[lastSeg].y * capInset };
                        Vec2 pOut{ TempStrokePoints[i].x + TempTangents[lastSeg].x * capOutset, TempStrokePoints[i].y + TempTangents[lastSeg].y * capOutset };

                        uint32_t vi = baseIdx + static_cast<uint32_t>(i * 3);
                        AddVertex({ pOut.x + TempNormals[lastSeg].x * halfOuter, pOut.y + TempNormals[lastSeg].y * halfOuter }, { 0.f, 0.f }, fringeCol);
                        AddVertex(pIn, { 0.f, 0.f }, coreCol);
                        AddVertex({ pOut.x - TempNormals[lastSeg].x * halfOuter, pOut.y - TempNormals[lastSeg].y * halfOuter }, { 0.f, 0.f }, fringeCol);
                        AddTriangleIndices(vi + 0, vi + 1, vi + 2);
                    }
                    else {
                        size_t prev = (i == 0) ? (segCount - 1) : (i - 1);
                        size_t curr = i;
                        float nx = TempNormals[prev].x + TempNormals[curr].x;
                        float ny = TempNormals[prev].y + TempNormals[curr].y;
                        float nlen = std::sqrt(nx * nx + ny * ny);
                        if (nlen > AA_GEOM_EPSILON) {
                            nx /= nlen;
                            ny /= nlen;
                        }
                        else {
                            nx = TempNormals[curr].x;
                            ny = TempNormals[curr].y;
                        }

                        float dot = nx * TempNormals[curr].x + ny * TempNormals[curr].y;
                        float miter = (dot > MITER_MIN_DOT_THRESHOLD) ? std::min(1.0f / dot, MITER_MAX_LIMIT) : MITER_MAX_LIMIT;

                        float offX = nx * halfOuter * miter;
                        float offY = ny * halfOuter * miter;

                        AddVertex({ TempStrokePoints[i].x + offX, TempStrokePoints[i].y + offY }, { 0.f, 0.f }, fringeCol);
                        AddVertex(TempStrokePoints[i], { 0.f, 0.f }, coreCol);
                        AddVertex({ TempStrokePoints[i].x - offX, TempStrokePoints[i].y - offY }, { 0.f, 0.f }, fringeCol);
                    }
                }

                for (size_t i = 0; i < segCount; ++i) {
                    uint32_t next = static_cast<uint32_t>((i + 1 == count) ? 0 : (i + 1));
                    uint32_t v0_i = baseIdx + static_cast<uint32_t>(i * 3);
                    uint32_t v1_i = v0_i + 1;
                    uint32_t v2_i = v0_i + 2;
                    uint32_t v0_n = baseIdx + static_cast<uint32_t>(next * 3);
                    uint32_t v1_n = v0_n + 1;
                    uint32_t v2_n = v0_n + 2;

                    AddTriangleIndices(v0_i, v1_i, v1_n);
                    AddTriangleIndices(v0_i, v1_n, v0_n);
                    AddTriangleIndices(v1_i, v2_i, v2_n);
                    AddTriangleIndices(v1_i, v2_n, v1_n);
                }
                return;
            }

            float halfInner = (thickness - AA_FRINGE_SIZE) * THICKNESS_HALF_RATIO;
            float halfOuter = halfInner + AA_FRINGE_SIZE;

            for (size_t i = 0; i < count; ++i) {
                D3DCOLOR vCol = colors ? TempStrokeColors[i] : col;
                D3DCOLOR fringeCol = vCol & 0x00FFFFFF;

                if (!closed && i == 0) {
                    float capInset = std::min(AA_HALF_FRINGE_SIZE, segLen0 * 0.25f);
                    float capOutset = AA_FRINGE_SIZE - capInset;
                    Vec2 pIn{ TempStrokePoints[0].x + TempTangents[0].x * capInset, TempStrokePoints[0].y + TempTangents[0].y * capInset };
                    Vec2 pOut{ TempStrokePoints[0].x - TempTangents[0].x * capOutset, TempStrokePoints[0].y - TempTangents[0].y * capOutset };

                    AddVertex({ pOut.x + TempNormals[0].x * halfOuter, pOut.y + TempNormals[0].y * halfOuter }, { 0.f, 0.f }, fringeCol);
                    AddVertex({ pIn.x + TempNormals[0].x * halfInner, pIn.y + TempNormals[0].y * halfInner }, { 0.f, 0.f }, vCol);
                    AddVertex({ pIn.x - TempNormals[0].x * halfInner, pIn.y - TempNormals[0].y * halfInner }, { 0.f, 0.f }, vCol);
                    AddVertex({ pOut.x - TempNormals[0].x * halfOuter, pOut.y - TempNormals[0].y * halfOuter }, { 0.f, 0.f }, fringeCol);
                    AddTriangleIndices(baseIdx + 1, baseIdx + 0, baseIdx + 3);
                    AddTriangleIndices(baseIdx + 1, baseIdx + 3, baseIdx + 2);
                }
                else if (!closed && i + 1 == count) {
                    size_t lastSeg = segCount - 1;
                    float capInset = std::min(AA_HALF_FRINGE_SIZE, segLenLast * 0.25f);
                    float capOutset = AA_FRINGE_SIZE - capInset;
                    Vec2 pIn{ TempStrokePoints[i].x - TempTangents[lastSeg].x * capInset, TempStrokePoints[i].y - TempTangents[lastSeg].y * capInset };
                    Vec2 pOut{ TempStrokePoints[i].x + TempTangents[lastSeg].x * capOutset, TempStrokePoints[i].y + TempTangents[lastSeg].y * capOutset };

                    uint32_t vi = baseIdx + static_cast<uint32_t>(i * 4);
                    AddVertex({ pOut.x + TempNormals[lastSeg].x * halfOuter, pOut.y + TempNormals[lastSeg].y * halfOuter }, { 0.f, 0.f }, fringeCol);
                    AddVertex({ pIn.x + TempNormals[lastSeg].x * halfInner, pIn.y + TempNormals[lastSeg].y * halfInner }, { 0.f, 0.f }, vCol);
                    AddVertex({ pIn.x - TempNormals[lastSeg].x * halfInner, pIn.y - TempNormals[lastSeg].y * halfInner }, { 0.f, 0.f }, vCol);
                    AddVertex({ pOut.x - TempNormals[lastSeg].x * halfOuter, pOut.y - TempNormals[lastSeg].y * halfOuter }, { 0.f, 0.f }, fringeCol);
                    AddTriangleIndices(vi + 1, vi + 2, vi + 3);
                    AddTriangleIndices(vi + 1, vi + 3, vi + 0);
                }
                else {
                    size_t prev = (i == 0) ? (segCount - 1) : (i - 1);
                    size_t curr = i;
                    float nx = TempNormals[prev].x + TempNormals[curr].x;
                    float ny = TempNormals[prev].y + TempNormals[curr].y;
                    float nlen = std::sqrt(nx * nx + ny * ny);
                    if (nlen > AA_GEOM_EPSILON) {
                        nx /= nlen;
                        ny /= nlen;
                    }
                    else {
                        nx = TempNormals[curr].x;
                        ny = TempNormals[curr].y;
                    }

                    float dot = nx * TempNormals[curr].x + ny * TempNormals[curr].y;
                    float miter = (dot > MITER_MIN_DOT_THRESHOLD) ? std::min(1.0f / dot, MITER_MAX_LIMIT) : MITER_MAX_LIMIT;

                    float inOffX = nx * halfInner * miter;
                    float inOffY = ny * halfInner * miter;
                    float outOffX = nx * halfOuter * miter;
                    float outOffY = ny * halfOuter * miter;

                    AddVertex({ TempStrokePoints[i].x + outOffX, TempStrokePoints[i].y + outOffY }, { 0.f, 0.f }, fringeCol);
                    AddVertex({ TempStrokePoints[i].x + inOffX, TempStrokePoints[i].y + inOffY }, { 0.f, 0.f }, vCol);
                    AddVertex({ TempStrokePoints[i].x - inOffX, TempStrokePoints[i].y - inOffY }, { 0.f, 0.f }, vCol);
                    AddVertex({ TempStrokePoints[i].x - outOffX, TempStrokePoints[i].y - outOffY }, { 0.f, 0.f }, fringeCol);
                }
            }

            for (size_t i = 0; i < segCount; ++i) {
                uint32_t next = static_cast<uint32_t>((i + 1 == count) ? 0 : (i + 1));
                uint32_t v0_i = baseIdx + static_cast<uint32_t>(i * 4);
                uint32_t v1_i = v0_i + 1;
                uint32_t v2_i = v0_i + 2;
                uint32_t v3_i = v0_i + 3;
                uint32_t v0_n = baseIdx + static_cast<uint32_t>(next * 4);
                uint32_t v1_n = v0_n + 1;
                uint32_t v2_n = v0_n + 2;
                uint32_t v3_n = v0_n + 3;

                AddTriangleIndices(v0_i, v1_i, v1_n);
                AddTriangleIndices(v0_i, v1_n, v0_n);
                AddTriangleIndices(v1_i, v2_i, v2_n);
                AddTriangleIndices(v1_i, v2_n, v1_n);
                AddTriangleIndices(v2_i, v3_i, v3_n);
                AddTriangleIndices(v2_i, v3_n, v2_n);
            }
        }

        void BuildPolylineStroke(const std::vector<Vec2>& points, D3DCOLOR col, float thickness) {
            BuildPolylineStroke(points.data(), nullptr, points.size(), col, true, thickness);
        }

        void BuildConvexPolyFilledAA(const std::vector<Vec2>& points, D3DCOLOR col, float minHalfExtent) {
            size_t count = points.size();
            if (count < 3 || minHalfExtent <= AA_GEOM_EPSILON) return;

            TempNormals.resize(count);
            for (size_t i = 0; i < count; ++i) {
                size_t next = (i + 1 == count) ? 0 : (i + 1);
                float dx = points[next].x - points[i].x;
                float dy = points[next].y - points[i].y;
                float len = std::sqrt(dx * dx + dy * dy);
                if (len > AA_GEOM_EPSILON) {
                    TempNormals[i] = { dy / len, -dx / len };
                }
                else {
                    TempNormals[i] = { 0.f, 0.f };
                }
            }

            float innerInset = std::min(AA_HALF_FRINGE_SIZE, minHalfExtent * AA_TRIANGLE_MIN_INRADIUS_RATIO);
            float outerOutset = AA_FRINGE_SIZE - innerInset;
            float alphaScale = std::clamp(minHalfExtent / AA_HALF_FRINGE_SIZE, 0.0f, 1.0f);
            D3DCOLOR coreCol = (alphaScale < 1.0f) ? DX9_ScaleD3DColorAlpha(col, alphaScale) : col;
            D3DCOLOR fringeCol = col & 0x00FFFFFF;

            uint32_t baseIdx = static_cast<uint32_t>(Vertices.size());
            for (size_t i = 0; i < count; ++i) {
                size_t prev = (i == 0) ? (count - 1) : (i - 1);
                float nx = TempNormals[prev].x + TempNormals[i].x;
                float ny = TempNormals[prev].y + TempNormals[i].y;
                float nlen = std::sqrt(nx * nx + ny * ny);
                if (nlen > AA_GEOM_EPSILON) {
                    nx /= nlen;
                    ny /= nlen;
                }
                else {
                    nx = TempNormals[i].x;
                    ny = TempNormals[i].y;
                }

                float dot = nx * TempNormals[i].x + ny * TempNormals[i].y;
                float miter = (dot > MITER_MIN_DOT_THRESHOLD) ? std::min(1.0f / dot, MITER_MAX_LIMIT) : MITER_MAX_LIMIT;

                AddVertex({ points[i].x - nx * innerInset * miter, points[i].y - ny * innerInset * miter }, { 0.5f, 0.5f }, coreCol);
                AddVertex({ points[i].x + nx * outerOutset * miter, points[i].y + ny * outerOutset * miter }, { 0.5f, 0.5f }, fringeCol);
            }

            for (size_t i = 2; i < count; ++i) {
                AddTriangleIndices(
                    baseIdx,
                    baseIdx + static_cast<uint32_t>((i - 1) * 2),
                    baseIdx + static_cast<uint32_t>(i * 2)
                );
            }

            for (size_t i = 0; i < count; ++i) {
                uint32_t next = static_cast<uint32_t>((i + 1 == count) ? 0 : (i + 1));
                uint32_t in0 = baseIdx + static_cast<uint32_t>(i * 2);
                uint32_t out0 = in0 + 1;
                uint32_t in1 = baseIdx + next * 2;
                uint32_t out1 = in1 + 1;

                AddTriangleIndices(in0, out0, out1);
                AddTriangleIndices(in0, out1, in1);
            }
        }

        float PreparePolygonAndCalcHalfExtent(std::vector<Vec2>& points) {
            DeduplicateClosedPoints(points);
            const size_t count = points.size();
            if (count < 3) return 0.0f;

            float minX = points[0].x, maxX = points[0].x;
            float minY = points[0].y, maxY = points[0].y;
            double area2 = 0.0;
            double perimeter = 0.0;
            for (size_t i = 0; i < count; ++i) {
                const size_t next = (i + 1 == count) ? 0 : (i + 1);
                minX = std::min(minX, points[i].x);
                maxX = std::max(maxX, points[i].x);
                minY = std::min(minY, points[i].y);
                maxY = std::max(maxY, points[i].y);
                area2 += static_cast<double>(points[i].x) * static_cast<double>(points[next].y)
                    - static_cast<double>(points[next].x) * static_cast<double>(points[i].y);
                const double dx = static_cast<double>(points[next].x) - static_cast<double>(points[i].x);
                const double dy = static_cast<double>(points[next].y) - static_cast<double>(points[i].y);
                perimeter += std::sqrt(dx * dx + dy * dy);
            }
            if (std::abs(area2) <= 1e-4 || perimeter <= 1e-6) return 0.0f;
            if (area2 < 0.0) {
                std::reverse(points.begin(), points.end());
            }
            const float bboxHalf = std::min(maxX - minX, maxY - minY) * 0.5f;
            return std::min(static_cast<float>(std::abs(area2) / perimeter), bboxHalf);
        }

        void BuildConvexPolyFilled(const std::vector<Vec2>& points, D3DCOLOR col) {
            if (points.size() < 3) return;
            TempPoints.assign(points.begin(), points.end());
            float minHalf = PreparePolygonAndCalcHalfExtent(TempPoints);
            if (minHalf <= AA_GEOM_EPSILON) return;
            BuildConvexPolyFilledAA(TempPoints, col, minHalf);
        }

        void BuildConcavePolyFilledAA(const std::vector<Vec2>& points, D3DCOLOR col) {
            if (points.size() < 3) return;
            TempPoints.assign(points.begin(), points.end());
            float minHalfExtent = PreparePolygonAndCalcHalfExtent(TempPoints);
            size_t count = TempPoints.size();
            if (count < 3 || minHalfExtent <= AA_GEOM_EPSILON) return;

            TempNormals.resize(count);
            for (size_t i = 0; i < count; ++i) {
                size_t next = (i + 1 == count) ? 0 : (i + 1);
                float dx = TempPoints[next].x - TempPoints[i].x;
                float dy = TempPoints[next].y - TempPoints[i].y;
                float len = std::sqrt(dx * dx + dy * dy);
                TempNormals[i] = (len > AA_GEOM_EPSILON) ? Vec2{ dy / len, -dx / len } : Vec2{ 0.f, 0.f };
            }

            float innerInset = std::min(AA_HALF_FRINGE_SIZE, minHalfExtent * AA_TRIANGLE_MIN_INRADIUS_RATIO);
            float outerOutset = AA_FRINGE_SIZE - innerInset;
            float alphaScale = std::clamp(minHalfExtent / AA_HALF_FRINGE_SIZE, 0.0f, 1.0f);
            D3DCOLOR coreCol = (alphaScale < 1.0f) ? DX9_ScaleD3DColorAlpha(col, alphaScale) : col;
            D3DCOLOR fringeCol = col & 0x00FFFFFF;

            std::vector<Vec2> innerPts(count);
            std::vector<Vec2> outerPts(count);
            for (size_t i = 0; i < count; ++i) {
                size_t prev = (i == 0) ? (count - 1) : (i - 1);
                float nx = TempNormals[prev].x + TempNormals[i].x;
                float ny = TempNormals[prev].y + TempNormals[i].y;
                float nlen = std::sqrt(nx * nx + ny * ny);
                if (nlen > AA_GEOM_EPSILON) {
                    nx /= nlen;
                    ny /= nlen;
                }
                else {
                    nx = TempNormals[i].x;
                    ny = TempNormals[i].y;
                }
                float dot = nx * TempNormals[i].x + ny * TempNormals[i].y;
                float miter = (dot > MITER_MIN_DOT_THRESHOLD) ? std::min(1.0f / dot, MITER_MAX_LIMIT) : MITER_MAX_LIMIT;
                innerPts[i] = { TempPoints[i].x - nx * innerInset * miter, TempPoints[i].y - ny * innerInset * miter };
                outerPts[i] = { TempPoints[i].x + nx * outerOutset * miter, TempPoints[i].y + ny * outerOutset * miter };
            }

            double innerArea2 = 0.0;
            for (size_t i = 0; i < count; ++i) {
                size_t next = (i + 1 == count) ? 0 : (i + 1);
                innerArea2 += static_cast<double>(innerPts[i].x) * static_cast<double>(innerPts[next].y)
                    - static_cast<double>(innerPts[next].x) * static_cast<double>(innerPts[i].y);
            }
            if (innerArea2 <= 1e-4) {
                innerPts = TempPoints;
            }

            uint32_t baseIdx = static_cast<uint32_t>(Vertices.size());
            for (size_t i = 0; i < count; ++i) {
                AddVertex(innerPts[i], { 0.5f, 0.5f }, coreCol);
                AddVertex(outerPts[i], { 0.5f, 0.5f }, fringeCol);
            }

            // 耳切法剖分内部简单多边形（无内部抗锯齿裂纹）
            std::vector<uint32_t> ring(count);
            for (size_t i = 0; i < count; ++i) ring[i] = static_cast<uint32_t>(i);

            size_t m = ring.size();
            size_t idx = 0;
            size_t failCount = 0;
            while (m > 3) {
                size_t prevPos = (idx + m - 1) % m;
                size_t currPos = idx % m;
                size_t nextPos = (idx + 1) % m;

                uint32_t iPrev = ring[prevPos];
                uint32_t iCurr = ring[currPos];
                uint32_t iNext = ring[nextPos];

                const Vec2& a = innerPts[iPrev];
                const Vec2& b = innerPts[iCurr];
                const Vec2& c = innerPts[iNext];

                float cross = (b.x - a.x) * (c.y - b.y) - (b.y - a.y) * (c.x - b.x);
                bool isEar = (cross > 1e-5f);
                if (isEar) {
                    for (size_t k = 0; k < m; ++k) {
                        uint32_t ik = ring[k];
                        if (ik == iPrev || ik == iCurr || ik == iNext) continue;
                        const Vec2& p = innerPts[ik];
                        float c1 = (b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x);
                        float c2 = (c.x - b.x) * (p.y - b.y) - (c.y - b.y) * (p.x - b.x);
                        float c3 = (a.x - c.x) * (p.y - c.y) - (a.y - c.y) * (p.x - c.x);
                        if (c1 >= -1e-4f && c2 >= -1e-4f && c3 >= -1e-4f) {
                            isEar = false;
                            break;
                        }
                    }
                }

                if (isEar || failCount >= m * 2) {
                    AddTriangleIndices(baseIdx + iPrev * 2, baseIdx + iCurr * 2, baseIdx + iNext * 2);
                    ring.erase(ring.begin() + static_cast<ptrdiff_t>(currPos));
                    --m;
                    idx = (currPos >= m) ? 0 : currPos;
                    failCount = 0;
                }
                else {
                    idx = (currPos + 1) % m;
                    failCount++;
                }
            }
            if (ring.size() == 3) {
                AddTriangleIndices(baseIdx + ring[0] * 2, baseIdx + ring[1] * 2, baseIdx + ring[2] * 2);
            }

            for (size_t i = 0; i < count; ++i) {
                uint32_t next = static_cast<uint32_t>((i + 1 == count) ? 0 : (i + 1));
                uint32_t in0 = baseIdx + static_cast<uint32_t>(i * 2);
                uint32_t out0 = in0 + 1;
                uint32_t in1 = baseIdx + next * 2;
                uint32_t out1 = in1 + 1;

                AddTriangleIndices(in0, out0, out1);
                AddTriangleIndices(in0, out1, in1);
            }
        }

        void BuildRect(Vec2 pos, Vec2 size, D3DCOLOR col, float thickness, float rounding, ShadowDrawFlags flags) {
            if (size.x <= 0.f || size.y <= 0.f || thickness <= 0.f) return;

            bool roundTL = (flags & ShadowDrawFlags_RoundCornersTopLeft) && !(flags & ShadowDrawFlags_RoundCornersNone);
            bool roundTR = (flags & ShadowDrawFlags_RoundCornersTopRight) && !(flags & ShadowDrawFlags_RoundCornersNone);
            bool roundBL = (flags & ShadowDrawFlags_RoundCornersBottomLeft) && !(flags & ShadowDrawFlags_RoundCornersNone);
            bool roundBR = (flags & ShadowDrawFlags_RoundCornersBottomRight) && !(flags & ShadowDrawFlags_RoundCornersNone);

            bool noRound = (rounding <= 0.0f) || (!roundTL && !roundTR && !roundBL && !roundBR);

            TempPoints.clear();
            TempPoints.reserve(noRound ? 4 : (CORNER_ROUNDING_SEGMENTS + 1) * 4);

            if (noRound) {
                TempPoints.push_back(pos);
                TempPoints.push_back({ pos.x + size.x, pos.y });
                TempPoints.push_back({ pos.x + size.x, pos.y + size.y });
                TempPoints.push_back({ pos.x, pos.y + size.y });
            }
            else {
                float r = std::min(rounding, std::min(size.x, size.y) * 0.5f);

                auto AppendArc = [&](Vec2 center, float radius, float startAngle, float endAngle) {
                    int segs = CORNER_ROUNDING_SEGMENTS;
                    for (int i = 0; i <= segs; ++i) {
                        float t = static_cast<float>(i) / static_cast<float>(segs);
                        float a = startAngle + t * (endAngle - startAngle);
                        TempPoints.push_back({ center.x + radius * std::cos(a), center.y - radius * std::sin(a) });
                    }
                    };

                if (roundTL) AppendArc({ pos.x + r, pos.y + r }, r, MATH_PI, MATH_PI * 0.5f);
                else TempPoints.push_back(pos);

                if (roundTR) AppendArc({ pos.x + size.x - r, pos.y + r }, r, MATH_PI * 0.5f, 0.0f);
                else TempPoints.push_back({ pos.x + size.x, pos.y });

                if (roundBR) AppendArc({ pos.x + size.x - r, pos.y + size.y - r }, r, 0.0f, -MATH_PI * 0.5f);
                else TempPoints.push_back({ pos.x + size.x, pos.y + size.y });

                if (roundBL) AppendArc({ pos.x + r, pos.y + size.y - r }, r, -MATH_PI * 0.5f, -MATH_PI);
                else TempPoints.push_back({ pos.x, pos.y + size.y });
            }

            BuildPolylineStroke(TempPoints, col, thickness);
        }

        void BuildRectFilled(Vec2 pos, Vec2 size, D3DCOLOR col, float rounding, ShadowDrawFlags flags) {
            if (size.x <= 0.f || size.y <= 0.f) return;

            bool roundTL = (flags & ShadowDrawFlags_RoundCornersTopLeft) && !(flags & ShadowDrawFlags_RoundCornersNone);
            bool roundTR = (flags & ShadowDrawFlags_RoundCornersTopRight) && !(flags & ShadowDrawFlags_RoundCornersNone);
            bool roundBL = (flags & ShadowDrawFlags_RoundCornersBottomLeft) && !(flags & ShadowDrawFlags_RoundCornersNone);
            bool roundBR = (flags & ShadowDrawFlags_RoundCornersBottomRight) && !(flags & ShadowDrawFlags_RoundCornersNone);

            if (rounding <= 0.0f || (!roundTL && !roundTR && !roundBL && !roundBR)) {
                uint32_t idx = static_cast<uint32_t>(Vertices.size());
                AddVertex(pos, { 0.f, 0.f }, col);
                AddVertex({ pos.x + size.x, pos.y }, { 1.f, 0.f }, col);
                AddVertex({ pos.x + size.x, pos.y + size.y }, { 1.f, 1.f }, col);
                AddVertex({ pos.x, pos.y + size.y }, { 0.f, 1.f }, col);

                AddTriangleIndices(idx, idx + 1, idx + 2);
                AddTriangleIndices(idx, idx + 2, idx + 3);
                return;
            }

            float r = std::min(rounding, std::min(size.x, size.y) * 0.5f);
            TempPoints.clear();
            TempPoints.reserve((CORNER_ROUNDING_SEGMENTS + 1) * 4);

            auto AppendArc = [&](Vec2 center, float radius, float startAngle, float endAngle) {
                int segs = CORNER_ROUNDING_SEGMENTS;
                for (int i = 0; i <= segs; ++i) {
                    float t = static_cast<float>(i) / static_cast<float>(segs);
                    float a = startAngle + t * (endAngle - startAngle);
                    TempPoints.push_back({ center.x + radius * std::cos(a), center.y - radius * std::sin(a) });
                }
                };

            if (roundTL) AppendArc({ pos.x + r, pos.y + r }, r, MATH_PI, MATH_PI * 0.5f);
            else TempPoints.push_back(pos);

            if (roundTR) AppendArc({ pos.x + size.x - r, pos.y + r }, r, MATH_PI * 0.5f, 0.0f);
            else TempPoints.push_back({ pos.x + size.x, pos.y });

            if (roundBR) AppendArc({ pos.x + size.x - r, pos.y + size.y - r }, r, 0.0f, -MATH_PI * 0.5f);
            else TempPoints.push_back({ pos.x + size.x, pos.y + size.y });

            if (roundBL) AppendArc({ pos.x + r, pos.y + size.y - r }, r, -MATH_PI * 0.5f, -MATH_PI);
            else TempPoints.push_back({ pos.x, pos.y + size.y });

            DeduplicateClosedPoints(TempPoints);
            BuildConvexPolyFilledAA(TempPoints, col, std::min(size.x, size.y) * THICKNESS_HALF_RATIO);
        }

        void BuildTriangleFilled(Vec2 p1, Vec2 p2, Vec2 p3, D3DCOLOR col) {
            Vec2 e0{ p2.x - p1.x, p2.y - p1.y };
            Vec2 e1{ p3.x - p2.x, p3.y - p2.y };
            Vec2 e2{ p1.x - p3.x, p1.y - p3.y };

            float len0 = std::sqrt(e0.x * e0.x + e0.y * e0.y);
            float len1 = std::sqrt(e1.x * e1.x + e1.y * e1.y);
            float len2 = std::sqrt(e2.x * e2.x + e2.y * e2.y);
            if (len0 <= AA_GEOM_EPSILON || len1 <= AA_GEOM_EPSILON || len2 <= AA_GEOM_EPSILON) return;

            float cross = e0.x * e1.y - e0.y * e1.x;
            float area2 = std::abs(cross);
            float perimeter = len0 + len1 + len2;
            if (area2 <= AA_GEOM_EPSILON || perimeter <= AA_GEOM_EPSILON) return;

            float inradius = area2 / perimeter;
            float innerInset = std::min(AA_HALF_FRINGE_SIZE, inradius * AA_TRIANGLE_MIN_INRADIUS_RATIO);
            float outerOutset = AA_FRINGE_SIZE - innerInset;
            float alphaScale = std::clamp(inradius / AA_HALF_FRINGE_SIZE, 0.0f, 1.0f);
            D3DCOLOR coreCol = (alphaScale < 1.0f) ? DX9_ScaleD3DColorAlpha(col, alphaScale) : col;
            D3DCOLOR fringeCol = col & 0x00FFFFFF;

            // 利用内心等距缩放性质精确内缩核心三角形，避免锐角退化反转
            Vec2 incenter{
                (len1 * p1.x + len2 * p2.x + len0 * p3.x) / perimeter,
                (len1 * p1.y + len2 * p2.y + len0 * p3.y) / perimeter
            };
            float k = (inradius - innerInset) / inradius;

            Vec2 innerPts[3] = {
                { incenter.x + k * (p1.x - incenter.x), incenter.y + k * (p1.y - incenter.y) },
                { incenter.x + k * (p2.x - incenter.x), incenter.y + k * (p2.y - incenter.y) },
                { incenter.x + k * (p3.x - incenter.x), incenter.y + k * (p3.y - incenter.y) }
            };

            float sign = (cross > 0.0f) ? 1.0f : -1.0f;
            Vec2 edgeNormals[3] = {
                { sign * e0.y / len0, -sign * e0.x / len0 },
                { sign * e1.y / len1, -sign * e1.x / len1 },
                { sign * e2.y / len2, -sign * e2.x / len2 }
            };

            const Vec2 origPts[3] = { p1, p2, p3 };
            Vec2 outerPts[3]{};
            for (int i = 0; i < 3; ++i) {
                int prev = (i == 0) ? 2 : (i - 1);
                float nx = edgeNormals[prev].x + edgeNormals[i].x;
                float ny = edgeNormals[prev].y + edgeNormals[i].y;
                float nlen = std::sqrt(nx * nx + ny * ny);
                if (nlen > AA_GEOM_EPSILON) {
                    nx /= nlen;
                    ny /= nlen;
                }
                else {
                    nx = edgeNormals[i].x;
                    ny = edgeNormals[i].y;
                }
                float dot = nx * edgeNormals[i].x + ny * edgeNormals[i].y;
                float miter = (dot > MITER_MIN_DOT_THRESHOLD) ? std::min(1.0f / dot, MITER_MAX_LIMIT) : MITER_MAX_LIMIT;
                outerPts[i] = { origPts[i].x + nx * outerOutset * miter, origPts[i].y + ny * outerOutset * miter };
            }

            uint32_t idx = static_cast<uint32_t>(Vertices.size());
            AddVertex(innerPts[0], { 0.f, 0.f }, coreCol);
            AddVertex(innerPts[1], { 0.f, 0.f }, coreCol);
            AddVertex(innerPts[2], { 0.f, 0.f }, coreCol);
            AddVertex(outerPts[0], { 0.f, 0.f }, fringeCol);
            AddVertex(outerPts[1], { 0.f, 0.f }, fringeCol);
            AddVertex(outerPts[2], { 0.f, 0.f }, fringeCol);

            AddTriangleIndices(idx + 0, idx + 1, idx + 2);
            AddTriangleIndices(idx + 0, idx + 3, idx + 4);
            AddTriangleIndices(idx + 0, idx + 4, idx + 1);
            AddTriangleIndices(idx + 1, idx + 4, idx + 5);
            AddTriangleIndices(idx + 1, idx + 5, idx + 2);
            AddTriangleIndices(idx + 2, idx + 5, idx + 3);
            AddTriangleIndices(idx + 2, idx + 3, idx + 0);
        }

        void BuildCircleFilled(Vec2 center, float radius, D3DCOLOR col) {
            if (radius <= 0.0f) return;

            int segs = std::clamp(
                static_cast<int>(std::ceil((2.0f * MATH_PI * radius) / CIRCLE_PIXELS_PER_SEGMENT)),
                CIRCLE_MIN_SEGMENTS,
                CIRCLE_MAX_SEGMENTS
            );

            D3DCOLOR fringeCol = col & 0x00FFFFFF;

            if (radius <= AA_HALF_FRINGE_SIZE) {
                D3DCOLOR coreCol = DX9_ScaleD3DColorAlpha(col, radius / AA_HALF_FRINGE_SIZE);
                float rOuter = radius + AA_HALF_FRINGE_SIZE;

                uint32_t centerIdx = static_cast<uint32_t>(Vertices.size());
                AddVertex(center, { 0.5f, 0.5f }, coreCol);

                for (int i = 0; i < segs; ++i) {
                    float a = (static_cast<float>(i) / static_cast<float>(segs)) * 2.0f * MATH_PI;
                    AddVertex({ center.x + rOuter * std::cos(a), center.y + rOuter * std::sin(a) }, { 0.5f, 0.5f }, fringeCol);
                }

                for (int i = 0; i < segs; ++i) {
                    int next = (i + 1 == segs) ? 0 : (i + 1);
                    AddTriangleIndices(centerIdx, centerIdx + 1 + static_cast<uint32_t>(i), centerIdx + 1 + static_cast<uint32_t>(next));
                }
                return;
            }

            float rInner = radius - AA_HALF_FRINGE_SIZE;
            float rOuter = radius + AA_HALF_FRINGE_SIZE;

            uint32_t centerIdx = static_cast<uint32_t>(Vertices.size());
            AddVertex(center, { 0.5f, 0.5f }, col);
            uint32_t ringBase = centerIdx + 1;

            for (int i = 0; i < segs; ++i) {
                float a = (static_cast<float>(i) / static_cast<float>(segs)) * 2.0f * MATH_PI;
                float cosA = std::cos(a);
                float sinA = std::sin(a);
                AddVertex({ center.x + rInner * cosA, center.y + rInner * sinA }, { 0.5f, 0.5f }, col);
                AddVertex({ center.x + rOuter * cosA, center.y + rOuter * sinA }, { 0.5f, 0.5f }, fringeCol);
            }

            for (int i = 0; i < segs; ++i) {
                int next = (i + 1 == segs) ? 0 : (i + 1);
                uint32_t in0 = ringBase + static_cast<uint32_t>(i * 2);
                uint32_t out0 = in0 + 1;
                uint32_t in1 = ringBase + static_cast<uint32_t>(next * 2);
                uint32_t out1 = in1 + 1;

                AddTriangleIndices(centerIdx, in0, in1);
                AddTriangleIndices(in0, out0, out1);
                AddTriangleIndices(in0, out1, in1);
            }
        }
    };

    inline DX9MeshBuilder g_DX9_MeshBuilder;

    // 渲染后端 DrawData 核心执行逻辑
    inline void DX9_RenderDrawData(const ShadowDrawData* drawData) {
        if (!drawData || !drawData->Valid || !g_DX9_Device) return;
        if (drawData->DisplaySize.x <= 0.f || drawData->DisplaySize.y <= 0.f) return;

        const auto& globalStyle = Shadow::GetStyle();

        // 第一阶段：预扫描文本命令，按目标尺寸按需光栅化
        for (const ShadowDrawList* cmdList : drawData->CmdLists) {
            if (!cmdList) continue;
            for (const auto& cmd : cmdList->CmdBuffer) {
                if (cmd.type == ShadowDrawCmdType::Text && cmd.font.NativePtr && !cmd.text.empty()) {
                    auto* font = static_cast<DX9FontResource*>(cmd.font.NativePtr);
                    int targetPixelHeight = std::max(MIN_TARGET_PIXEL_HEIGHT, static_cast<int>(std::round(font->BaseFontSize * cmd.fontScale * globalStyle.FontScaleDpi)));

                    const char* p = cmd.text.data();
                    const char* end = p + cmd.text.size();
                    while (p < end) {
                        uint32_t cp = DX9_DecodeUTF8(p, end);
                        if (cp == 0) break;
                        DX9_GetOrBakeGlyph(font, cp, targetPixelHeight);
                    }
                }
            }
        }

        // 第二阶段：提交脏图集至 DX9 纹理
        for (auto& font : g_DX9_FontPool) {
            if (font->AtlasDirty || !font->AtlasTexture) {
                DX9_UpdateAtlasTexture(font.get());
            }
        }

        // 第三阶段：收集顶点并进行批次合并
        g_DX9_MeshBuilder.Clear();

        for (const ShadowDrawList* cmdList : drawData->CmdLists) {
            if (!cmdList) continue;
            for (const auto& cmd : cmdList->CmdBuffer) {
                RECT scissor{ 0, 0, static_cast<LONG>(drawData->DisplaySize.x), static_cast<LONG>(drawData->DisplaySize.y) };
                if (cmd.clippingEnabled) {
                    scissor.left = std::max(0L, static_cast<LONG>(cmd.clipMin.x));
                    scissor.top = std::max(0L, static_cast<LONG>(cmd.clipMin.y));
                    scissor.right = std::min(static_cast<LONG>(drawData->DisplaySize.x), static_cast<LONG>(cmd.clipMax.x));
                    scissor.bottom = std::min(static_cast<LONG>(drawData->DisplaySize.y), static_cast<LONG>(cmd.clipMax.y));
                    if (scissor.right <= scissor.left || scissor.bottom <= scissor.top) continue;
                }

                IDirect3DTexture9* pTexture = static_cast<IDirect3DTexture9*>(cmd.texture.NativePtr);
                D3DCOLOR d3dCol = DX9_ToD3DColor(cmd.color);

                switch (cmd.type) {
                case ShadowDrawCmdType::Line:
                    g_DX9_MeshBuilder.EnsureBatch(pTexture, scissor, cmd.gamma);
                    g_DX9_MeshBuilder.BuildThickLine(cmd.pos, cmd.size, d3dCol, cmd.thickness);
                    break;
                case ShadowDrawCmdType::Rect:
                    g_DX9_MeshBuilder.EnsureBatch(pTexture, scissor, cmd.gamma);
                    g_DX9_MeshBuilder.BuildRect(cmd.pos, cmd.size, d3dCol, cmd.thickness, cmd.rounding, cmd.flags);
                    break;
                case ShadowDrawCmdType::RectFilled:
                    g_DX9_MeshBuilder.EnsureBatch(pTexture, scissor, cmd.gamma);
                    g_DX9_MeshBuilder.BuildRectFilled(cmd.pos, cmd.size, d3dCol, cmd.rounding, cmd.flags);
                    break;
                case ShadowDrawCmdType::Texture: {
                    g_DX9_MeshBuilder.EnsureBatch(pTexture, scissor, cmd.gamma);
                    uint32_t idx = static_cast<uint32_t>(g_DX9_MeshBuilder.Vertices.size());
                    g_DX9_MeshBuilder.AddVertex(cmd.pos, { TEXTURE_DEFAULT_UV_MIN, TEXTURE_DEFAULT_UV_MIN }, d3dCol);
                    g_DX9_MeshBuilder.AddVertex({ cmd.pos.x + cmd.size.x, cmd.pos.y }, { TEXTURE_DEFAULT_UV_MAX, TEXTURE_DEFAULT_UV_MIN }, d3dCol);
                    g_DX9_MeshBuilder.AddVertex({ cmd.pos.x + cmd.size.x, cmd.pos.y + cmd.size.y }, { TEXTURE_DEFAULT_UV_MAX, TEXTURE_DEFAULT_UV_MAX }, d3dCol);
                    g_DX9_MeshBuilder.AddVertex({ cmd.pos.x, cmd.pos.y + cmd.size.y }, { TEXTURE_DEFAULT_UV_MIN, TEXTURE_DEFAULT_UV_MAX }, d3dCol);
                    g_DX9_MeshBuilder.AddTriangleIndices(idx, idx + 1, idx + 2);
                    g_DX9_MeshBuilder.AddTriangleIndices(idx, idx + 2, idx + 3);
                    break;
                }
                case ShadowDrawCmdType::CircleFilled:
                    g_DX9_MeshBuilder.EnsureBatch(pTexture, scissor, cmd.gamma);
                    g_DX9_MeshBuilder.BuildCircleFilled(cmd.pos, cmd.size.x, d3dCol);
                    break;
                case ShadowDrawCmdType::Triangle:
                    g_DX9_MeshBuilder.EnsureBatch(pTexture, scissor, cmd.gamma);
                    g_DX9_MeshBuilder.TempPoints.clear();
                    g_DX9_MeshBuilder.TempPoints.push_back(cmd.p1);
                    g_DX9_MeshBuilder.TempPoints.push_back(cmd.p2);
                    g_DX9_MeshBuilder.TempPoints.push_back(cmd.p3);
                    g_DX9_MeshBuilder.BuildPolylineStroke(g_DX9_MeshBuilder.TempPoints, d3dCol, cmd.thickness);
                    break;
                case ShadowDrawCmdType::TriangleFilled:
                    g_DX9_MeshBuilder.EnsureBatch(pTexture, scissor, cmd.gamma);
                    g_DX9_MeshBuilder.BuildTriangleFilled(cmd.p1, cmd.p2, cmd.p3, d3dCol);
                    break;
                case ShadowDrawCmdType::Polyline:
                    g_DX9_MeshBuilder.EnsureBatch(pTexture, scissor, cmd.gamma);
                    g_DX9_MeshBuilder.BuildPolylineStroke(cmd.points.data(), cmd.colors.empty() ? nullptr : cmd.colors.data(), cmd.points.size(), d3dCol, cmd.closed, cmd.thickness);
                    break;
                case ShadowDrawCmdType::ConvexPolyFilled:
                    g_DX9_MeshBuilder.EnsureBatch(pTexture, scissor, cmd.gamma);
                    g_DX9_MeshBuilder.BuildConvexPolyFilled(cmd.points, d3dCol);
                    break;
                case ShadowDrawCmdType::ConcavePolyFilled:
                    g_DX9_MeshBuilder.EnsureBatch(pTexture, scissor, cmd.gamma);
                    g_DX9_MeshBuilder.BuildConcavePolyFilledAA(cmd.points, d3dCol);
                    break;
                case ShadowDrawCmdType::Text: {
                    if (!cmd.font.NativePtr || cmd.text.empty()) break;
                    auto* font = static_cast<DX9FontResource*>(cmd.font.NativePtr);
                    int targetPixelHeight = std::max(MIN_TARGET_PIXEL_HEIGHT, static_cast<int>(std::round(font->BaseFontSize * cmd.fontScale * globalStyle.FontScaleDpi)));

                    g_DX9_MeshBuilder.EnsureBatch(font->AtlasTexture, scissor, cmd.gamma);

                    bool hasShadow = cmd.textShadowColor.a > DX9_MIN_ALPHA_THRESHOLD;
                    bool hasOutline = cmd.textOutline && cmd.textOutlineColor.a > DX9_MIN_ALPHA_THRESHOLD;

                    auto EmitQuads = [&](float offX, float offY, D3DCOLOR col) {
                        for (const auto& q : g_DX9_MeshBuilder.TempTextQuads) {
                            uint32_t vidx = static_cast<uint32_t>(g_DX9_MeshBuilder.Vertices.size());
                            g_DX9_MeshBuilder.AddVertex({ q.x0 + offX, q.y0 + offY }, { q.uv0.x, q.uv0.y }, col);
                            g_DX9_MeshBuilder.AddVertex({ q.x1 + offX, q.y0 + offY }, { q.uv1.x, q.uv0.y }, col);
                            g_DX9_MeshBuilder.AddVertex({ q.x1 + offX, q.y1 + offY }, { q.uv1.x, q.uv1.y }, col);
                            g_DX9_MeshBuilder.AddVertex({ q.x0 + offX, q.y1 + offY }, { q.uv0.x, q.uv1.y }, col);

                            g_DX9_MeshBuilder.AddTriangleIndices(vidx, vidx + 1, vidx + 2);
                            g_DX9_MeshBuilder.AddTriangleIndices(vidx, vidx + 2, vidx + 3);
                        }
                        };

                    if (hasShadow || hasOutline) {
                        g_DX9_MeshBuilder.TempTextQuads.clear();
                        const char* p = cmd.text.data();
                        const char* end = p + cmd.text.size();
                        float curX = cmd.pos.x;
                        float curY = cmd.pos.y;

                        while (p < end) {
                            uint32_t cp = DX9_DecodeUTF8(p, end);
                            if (cp == 0) break;

                            const DX9Glyph* g = DX9_GetOrBakeGlyph(font, cp, targetPixelHeight);
                            if (g) {
                                if (g->width > 0.f && g->height > 0.f) {
                                    float x0 = std::floor(curX + g->xOff);
                                    float y0 = std::floor(curY + g->yOff);
                                    g_DX9_MeshBuilder.TempTextQuads.push_back({ x0, y0, x0 + g->width, y0 + g->height, g->uv0, g->uv1 });
                                }
                                curX += g->xAdvance;
                            }
                        }

                        if (hasShadow) {
                            EmitQuads(globalStyle.TextShadowOffsetX, globalStyle.TextShadowOffsetY, DX9_ToD3DColor(cmd.textShadowColor));
                        }
                        if (hasOutline) {
                            D3DCOLOR outlineCol = DX9_ToD3DColor(cmd.textOutlineColor);
                            EmitQuads(-DX9_TEXT_OUTLINE_OFFSET, 0.f, outlineCol);
                            EmitQuads(DX9_TEXT_OUTLINE_OFFSET, 0.f, outlineCol);
                            EmitQuads(0.f, -DX9_TEXT_OUTLINE_OFFSET, outlineCol);
                            EmitQuads(0.f, DX9_TEXT_OUTLINE_OFFSET, outlineCol);
                        }
                        EmitQuads(0.f, 0.f, d3dCol);
                    }
                    else {
                        const char* p = cmd.text.data();
                        const char* end = p + cmd.text.size();
                        float curX = cmd.pos.x;
                        float curY = cmd.pos.y;

                        while (p < end) {
                            uint32_t cp = DX9_DecodeUTF8(p, end);
                            if (cp == 0) break;

                            const DX9Glyph* g = DX9_GetOrBakeGlyph(font, cp, targetPixelHeight);
                            if (g) {
                                if (g->width > 0.f && g->height > 0.f) {
                                    float x0 = std::floor(curX + g->xOff);
                                    float y0 = std::floor(curY + g->yOff);
                                    float x1 = x0 + g->width;
                                    float y1 = y0 + g->height;

                                    uint32_t vidx = static_cast<uint32_t>(g_DX9_MeshBuilder.Vertices.size());
                                    g_DX9_MeshBuilder.AddVertex({ x0, y0 }, { g->uv0.x, g->uv0.y }, d3dCol);
                                    g_DX9_MeshBuilder.AddVertex({ x1, y0 }, { g->uv1.x, g->uv0.y }, d3dCol);
                                    g_DX9_MeshBuilder.AddVertex({ x1, y1 }, { g->uv1.x, g->uv1.y }, d3dCol);
                                    g_DX9_MeshBuilder.AddVertex({ x0, y1 }, { g->uv0.x, g->uv1.y }, d3dCol);

                                    g_DX9_MeshBuilder.AddTriangleIndices(vidx, vidx + 1, vidx + 2);
                                    g_DX9_MeshBuilder.AddTriangleIndices(vidx, vidx + 2, vidx + 3);
                                }
                                curX += g->xAdvance;
                            }
                        }
                    }
                    break;
                }
                }
            }
        }

        if (g_DX9_MeshBuilder.Vertices.empty() || g_DX9_MeshBuilder.Indices.empty()) {
            return;
        }

        // 第四阶段：整帧单次上传顶点与索引数据 (Single Lock-Unlock)
        if (!g_DX9_VB || g_DX9_VertexBufferSize < g_DX9_MeshBuilder.Vertices.size()) {
            if (g_DX9_VB) { g_DX9_VB->Release(); g_DX9_VB = nullptr; }
            g_DX9_VertexBufferSize = g_DX9_MeshBuilder.Vertices.size() + INITIAL_VERTEX_BUFFER_SIZE;
            if (FAILED(g_DX9_Device->CreateVertexBuffer(
                static_cast<UINT>(g_DX9_VertexBufferSize * sizeof(DX9Vertex)),
                D3DUSAGE_DYNAMIC | D3DUSAGE_WRITEONLY,
                D3DFVF_DX9VERTEX,
                D3DPOOL_DEFAULT,
                &g_DX9_VB,
                nullptr))) {
                return;
            }
        }

        if (!g_DX9_IB || g_DX9_IndexBufferSize < g_DX9_MeshBuilder.Indices.size()) {
            if (g_DX9_IB) { g_DX9_IB->Release(); g_DX9_IB = nullptr; }
            g_DX9_IndexBufferSize = g_DX9_MeshBuilder.Indices.size() + INITIAL_INDEX_BUFFER_SIZE;
            if (FAILED(g_DX9_Device->CreateIndexBuffer(
                static_cast<UINT>(g_DX9_IndexBufferSize * sizeof(uint32_t)),
                D3DUSAGE_DYNAMIC | D3DUSAGE_WRITEONLY,
                D3DFMT_INDEX32,
                D3DPOOL_DEFAULT,
                &g_DX9_IB,
                nullptr))) {
                return;
            }
        }

        void* vData = nullptr;
        if (SUCCEEDED(g_DX9_VB->Lock(0, static_cast<UINT>(g_DX9_MeshBuilder.Vertices.size() * sizeof(DX9Vertex)), &vData, D3DLOCK_DISCARD))) {
            memcpy(vData, g_DX9_MeshBuilder.Vertices.data(), g_DX9_MeshBuilder.Vertices.size() * sizeof(DX9Vertex));
            g_DX9_VB->Unlock();
        }

        void* iData = nullptr;
        if (SUCCEEDED(g_DX9_IB->Lock(0, static_cast<UINT>(g_DX9_MeshBuilder.Indices.size() * sizeof(uint32_t)), &iData, D3DLOCK_DISCARD))) {
            memcpy(iData, g_DX9_MeshBuilder.Indices.data(), g_DX9_MeshBuilder.Indices.size() * sizeof(uint32_t));
            g_DX9_IB->Unlock();
        }

        // 第五阶段：设置渲染状态
        D3DVIEWPORT9 vp{};
        vp.X = 0;
        vp.Y = 0;
        vp.Width = static_cast<DWORD>(drawData->DisplaySize.x);
        vp.Height = static_cast<DWORD>(drawData->DisplaySize.y);
        vp.MinZ = 0.0f;
        vp.MaxZ = 1.0f;
        g_DX9_Device->SetViewport(&vp);

        g_DX9_Device->SetPixelShader(g_DX9_PixelShader);
        g_DX9_Device->SetVertexShader(nullptr);
        g_DX9_Device->SetFVF(D3DFVF_DX9VERTEX);
        g_DX9_Device->SetStreamSource(0, g_DX9_VB, 0, sizeof(DX9Vertex));
        g_DX9_Device->SetIndices(g_DX9_IB);

        g_DX9_Device->SetRenderState(D3DRS_LIGHTING, FALSE);
        g_DX9_Device->SetRenderState(D3DRS_ZENABLE, FALSE);
        g_DX9_Device->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
        g_DX9_Device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
        g_DX9_Device->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
        g_DX9_Device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        g_DX9_Device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
        g_DX9_Device->SetRenderState(D3DRS_SCISSORTESTENABLE, TRUE);
        g_DX9_Device->SetRenderState(D3DRS_SHADEMODE, D3DSHADE_GOURAUD);

        g_DX9_Device->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
        g_DX9_Device->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
        g_DX9_Device->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
        g_DX9_Device->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);

        // 第六阶段：依序遍历合并批次进行绘制并应用动态 Gamma
        float lastBatchGamma = -1.0f;
        for (const auto& batch : g_DX9_MeshBuilder.Batches) {
            if (batch.indexCount == 0) continue;
            if (std::abs(batch.gamma - lastBatchGamma) >= DX9_MIN_GAMMA_DIFF) {
                lastBatchGamma = batch.gamma;
                float invGamma = (batch.gamma > DX9_MIN_GAMMA_DIFF) ? (1.0f / batch.gamma) : (1.0f / DX9_DEFAULT_GAMMA);
                float gammaData[4] = { invGamma, batch.gamma, 0.0f, 0.0f };
                g_DX9_Device->SetPixelShaderConstantF(0, gammaData, 1);
            }

            g_DX9_Device->SetScissorRect(&batch.scissorRect);
            IDirect3DTexture9* bindTex = batch.pTexture ? batch.pTexture : g_DX9_WhiteTexture;
            g_DX9_Device->SetTexture(0, bindTex);
            g_DX9_Device->DrawIndexedPrimitive(
                D3DPT_TRIANGLELIST,
                0,
                0,
                static_cast<UINT>(g_DX9_MeshBuilder.Vertices.size()),
                batch.startIndex,
                batch.indexCount / 3
            );
        }
    }
} // namespace Shadow