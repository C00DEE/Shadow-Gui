#pragma once

// #define WIN32_LEAN_AND_MEAN
// #include <windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <d3dcompiler.h>
#include <DirectXMath.h>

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

#pragma comment(lib, "d3d12.lib")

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
    constexpr uint32_t SRV_DESCRIPTOR_HEAP_CAPACITY = 512;
    constexpr uint32_t MAX_FRAME_CONTEXTS = 4;
    constexpr float DX12_DEFAULT_GAMMA = 1.0f;
    constexpr float DX12_MIN_GAMMA_DIFF = 0.0001f;
    constexpr float DX12_MIN_ALPHA_THRESHOLD = 0.001f;
    constexpr float DX12_TEXT_OUTLINE_OFFSET = 1.0f;

    constexpr const wchar_t* DX12_COMPILER_DLL_NAME = L"d3dcompiler_47.dll";
    constexpr const char* DX12_COMPILE_PROC_NAME = "D3DCompile";
    using DX12_D3DCompileFn = HRESULT(WINAPI*)(
        LPCVOID pSrcData,
        SIZE_T SrcDataSize,
        LPCSTR pSourceName,
        const D3D_SHADER_MACRO* pDefines,
        ID3DInclude* pInclude,
        LPCSTR pEntrypoint,
        LPCSTR pTarget,
        UINT Flags1,
        UINT Flags2,
        ID3DBlob** ppCode,
        ID3DBlob** ppErrorMsgs
        );

    // DX12 顶点格式
    struct DX12Vertex {
        Vec2 pos;
        Vec2 uv;
        Color col;
    };

    // 正交投影常量缓冲结构 (16字节对齐)
    struct alignas(16) DX12ConstantBuffer {
        float mvp[4][4];
    };

    // 绘制批次描述项
    struct DX12DrawBatch {
        uint32_t startIndex = 0;
        uint32_t indexCount = 0;
        D3D12_GPU_DESCRIPTOR_HANDLE gpuSrvHandle{};
        D3D12_RECT scissorRect{};
        float gamma = DX12_DEFAULT_GAMMA;
    };

    // 字形度量缓存项
    struct DX12Glyph {
        float width;       // 烘焙位图宽度
        float height;      // 烘焙位图高度
        float xOff;        // X 轴基线偏移
        float yOff;        // Y 轴基线偏移
        float xAdvance;    // 字符水平推进量
        Vec2 uv0;          // 图集左上角 UV
        Vec2 uv1;          // 图集右下角 UV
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

    // 字体资源封装结构体 (支持多尺寸动态无损矢量光栅化)
    struct DX12FontResource {
        stbtt_fontinfo FontInfo{};
        std::vector<unsigned char> FontBuffer;
        int BaseFontSize = DEFAULT_FALLBACK_FONT_SIZE;
        int Ascent = 0;
        int Descent = 0;
        int LineGap = 0;

        int AtlasWidth = ATLAS_DEFAULT_WIDTH;
        int AtlasHeight = ATLAS_DEFAULT_HEIGHT;
        std::vector<unsigned char> AtlasPixels;
        int CurrentShelfX = ATLAS_PADDING;
        int CurrentShelfY = ATLAS_PADDING;
        int CurrentShelfH = 0;
        int DirtyMinY = AtlasHeight;
        int DirtyMaxY = 0;
        bool AtlasDirty = false;

        ID3D12Resource* AtlasTexture = nullptr;
        ID3D12Resource* UploadBuffer = nullptr;
        D3D12_CPU_DESCRIPTOR_HANDLE CpuSrvHandle{};
        D3D12_GPU_DESCRIPTOR_HANDLE GpuSrvHandle{};
        uint32_t DescriptorIndex = 0;
        std::unordered_map<GlyphKey, DX12Glyph, GlyphKeyHasher> Glyphs;

        ~DX12FontResource() {
            if (UploadBuffer) { UploadBuffer->Release(); UploadBuffer = nullptr; }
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

    // 自定义纹理封装结构体
    struct DX12TextureObject {
        ID3D12Resource* TextureResource = nullptr;
        ID3D12Resource* UploadResource = nullptr;
        D3D12_CPU_DESCRIPTOR_HANDLE CpuSrvHandle{};
        D3D12_GPU_DESCRIPTOR_HANDLE GpuSrvHandle{};
        uint32_t DescriptorIndex = 0;
        bool NeedsUpload = false;
        UINT Width = 0;
        UINT Height = 0;
        UINT RowPitch = 0;

        ~DX12TextureObject() {
            if (UploadResource) { UploadResource->Release(); UploadResource = nullptr; }
            if (TextureResource) { TextureResource->Release(); TextureResource = nullptr; }
        }
    };

    // 帧缓冲上下文结构
    struct DX12FrameContext {
        ID3D12CommandAllocator* CommandAllocator = nullptr;
        ID3D12Resource* VertexBuffer = nullptr;
        ID3D12Resource* IndexBuffer = nullptr;
        size_t VertexBufferSize = INITIAL_VERTEX_BUFFER_SIZE;
        size_t IndexBufferSize = INITIAL_INDEX_BUFFER_SIZE;
        uint8_t* VertexMappedData = nullptr;
        uint8_t* IndexMappedData = nullptr;
    };

    // 后端全局状态
    inline ID3D12Device* g_DX12_Device = nullptr;
    inline ID3D12CommandQueue* g_DX12_CommandQueue = nullptr;
    inline DXGI_FORMAT g_DX12_RtvFormat = DXGI_FORMAT_R8G8B8A8_UNORM;

    inline uint32_t g_DX12_NumFramesInFlight = 2;
    inline DX12FrameContext g_DX12_Frames[MAX_FRAME_CONTEXTS]{};

    inline ID3D12RootSignature* g_DX12_RootSignature = nullptr;
    inline ID3D12PipelineState* g_DX12_PipelineState = nullptr;

    inline ID3D12DescriptorHeap* g_DX12_SrvDescriptorHeap = nullptr;
    inline uint32_t g_DX12_SrvDescriptorSize = 0;
    inline uint32_t g_DX12_SrvDescriptorAllocated = 0;

    // 独立可信的 1x1 纯白纹理及其上传缓冲 (完全异步伴随主帧，零阻塞)
    inline ID3D12Resource* g_DX12_WhiteTexture = nullptr;
    inline ID3D12Resource* g_DX12_WhiteUploadBuffer = nullptr;
    inline D3D12_CPU_DESCRIPTOR_HANDLE g_DX12_WhiteSrvCpuHandle{};
    inline D3D12_GPU_DESCRIPTOR_HANDLE g_DX12_WhiteSrvGpuHandle{};
    inline bool g_DX12_WhiteTextureUploaded = false;

    inline std::vector<std::unique_ptr<DX12FontResource>> g_DX12_FontPool;
    inline std::unordered_map<FontFileCacheKey, ShadowFont, FontFileCacheHasher> g_DX12_FileFontCache;
    inline std::unordered_map<FontBufferCacheKey, ShadowFont, FontBufferCacheHasher> g_DX12_BufferFontCache;

    inline std::vector<std::unique_ptr<DX12TextureObject>> g_DX12_TexturePool;
    inline std::unordered_map<std::wstring, ShadowTexture> g_DX12_FileTextureCache;
    inline std::unordered_map<const void*, ShadowTexture> g_DX12_BufferTextureCache;

    // 描述符分配函数
    inline bool DX12_AllocateSrvDescriptor(D3D12_CPU_DESCRIPTOR_HANDLE* outCpuHandle, D3D12_GPU_DESCRIPTOR_HANDLE* outGpuHandle, uint32_t* outIndex) {
        if (!g_DX12_SrvDescriptorHeap || g_DX12_SrvDescriptorAllocated >= SRV_DESCRIPTOR_HEAP_CAPACITY) {
            return false;
        }

        uint32_t index = g_DX12_SrvDescriptorAllocated++;
        D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle = g_DX12_SrvDescriptorHeap->GetCPUDescriptorHandleForHeapStart();
        cpuHandle.ptr += static_cast<SIZE_T>(index) * g_DX12_SrvDescriptorSize;

        D3D12_GPU_DESCRIPTOR_HANDLE gpuHandle = g_DX12_SrvDescriptorHeap->GetGPUDescriptorHandleForHeapStart();
        gpuHandle.ptr += static_cast<UINT64>(index) * g_DX12_SrvDescriptorSize;

        if (outCpuHandle) *outCpuHandle = cpuHandle;
        if (outGpuHandle) *outGpuHandle = gpuHandle;
        if (outIndex) *outIndex = index;
        return true;
    }

    // 按比例缩放浮点 Color 的 Alpha 通道（用于抗锯齿边缘覆盖率衰减）
    inline Color DX12_ScaleColorAlpha(Color col, float alphaScale) {
        Color out = col;
        out.a *= std::clamp(alphaScale, 0.0f, 1.0f);
        return out;
    }

    // UTF-8 解码为 UTF-32
    inline uint32_t DX12_DecodeUTF8(const char*& text, const char* end) {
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

    // 按目标像素高度光栅化字形
    inline const DX12Glyph* DX12_GetOrBakeGlyph(DX12FontResource* font, uint32_t codepoint, int pixelHeight) {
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
            std::fill(font->AtlasPixels.begin(), font->AtlasPixels.end(), static_cast<unsigned char>(0));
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
            stbtt_MakeGlyphBitmap(
                &font->FontInfo,
                &font->AtlasPixels[static_cast<size_t>(atlasY) * font->AtlasWidth + atlasX],
                glyphWidth,
                glyphHeight,
                font->AtlasWidth,
                scale,
                scale,
                glyphIndex);

            font->DirtyMinY = std::min(font->DirtyMinY, atlasY);
            font->DirtyMaxY = std::max(font->DirtyMaxY, atlasY + glyphHeight);
            font->AtlasDirty = true;
        }

        font->CurrentShelfX += glyphWidth + ATLAS_PADDING;
        if (glyphHeight > font->CurrentShelfH) {
            font->CurrentShelfH = glyphHeight;
        }

        DX12Glyph glyph{};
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

    // 提交 RGBA 图集到 GPU 显存
    inline void DX12_UpdateAtlasTexture(DX12FontResource* font, ID3D12GraphicsCommandList* cmdList) {
        if (!font || !g_DX12_Device || !cmdList) return;
        bool isInitialCreate = (font->AtlasTexture == nullptr);
        if (!isInitialCreate && !font->AtlasDirty) return;

        UINT rowPitch = (font->AtlasWidth + D3D12_TEXTURE_DATA_PITCH_ALIGNMENT - 1) & ~(D3D12_TEXTURE_DATA_PITCH_ALIGNMENT - 1);
        UINT uploadBufferSize = rowPitch * font->AtlasHeight;

        if (isInitialCreate) {
            D3D12_HEAP_PROPERTIES defaultHeapProps{};
            defaultHeapProps.Type = D3D12_HEAP_TYPE_DEFAULT;

            D3D12_RESOURCE_DESC texDesc{};
            texDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
            texDesc.Width = font->AtlasWidth;
            texDesc.Height = font->AtlasHeight;
            texDesc.DepthOrArraySize = 1;
            texDesc.MipLevels = 1;
            texDesc.Format = DXGI_FORMAT_R8_UNORM;
            texDesc.SampleDesc.Count = 1;
            texDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;

            if (FAILED(g_DX12_Device->CreateCommittedResource(&defaultHeapProps, D3D12_HEAP_FLAG_NONE, &texDesc, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&font->AtlasTexture)))) {
                return;
            }

            D3D12_HEAP_PROPERTIES uploadHeapProps{};
            uploadHeapProps.Type = D3D12_HEAP_TYPE_UPLOAD;

            D3D12_RESOURCE_DESC bufDesc{};
            bufDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
            bufDesc.Width = uploadBufferSize;
            bufDesc.Height = 1;
            bufDesc.DepthOrArraySize = 1;
            bufDesc.MipLevels = 1;
            bufDesc.Format = DXGI_FORMAT_UNKNOWN;
            bufDesc.SampleDesc.Count = 1;
            bufDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

            if (FAILED(g_DX12_Device->CreateCommittedResource(&uploadHeapProps, D3D12_HEAP_FLAG_NONE, &bufDesc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&font->UploadBuffer)))) {
                return;
            }

            if (!DX12_AllocateSrvDescriptor(&font->CpuSrvHandle, &font->GpuSrvHandle, &font->DescriptorIndex)) {
                return;
            }

            D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
            srvDesc.Format = DXGI_FORMAT_R8_UNORM;
            srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
            srvDesc.Shader4ComponentMapping = D3D12_ENCODE_SHADER_4_COMPONENT_MAPPING(
                D3D12_SHADER_COMPONENT_MAPPING_FORCE_VALUE_1,
                D3D12_SHADER_COMPONENT_MAPPING_FORCE_VALUE_1,
                D3D12_SHADER_COMPONENT_MAPPING_FORCE_VALUE_1,
                D3D12_SHADER_COMPONENT_MAPPING_FROM_MEMORY_COMPONENT_0);
            srvDesc.Texture2D.MipLevels = 1;

            g_DX12_Device->CreateShaderResourceView(font->AtlasTexture, &srvDesc, font->CpuSrvHandle);
        }
        else {
            D3D12_RESOURCE_BARRIER barrier{};
            barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
            barrier.Transition.pResource = font->AtlasTexture;
            barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
            barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
            barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_DEST;
            cmdList->ResourceBarrier(1, &barrier);
        }

        int copyMinY = isInitialCreate ? 0 : std::clamp(font->DirtyMinY, 0, font->AtlasHeight);
        int copyMaxY = isInitialCreate ? font->AtlasHeight : std::clamp(font->DirtyMaxY, 0, font->AtlasHeight);

        if (copyMaxY > copyMinY) {
            void* mappedData = nullptr;
            D3D12_RANGE readRange{ 0, 0 };
            if (SUCCEEDED(font->UploadBuffer->Map(0, &readRange, &mappedData))) {
                if (rowPitch == static_cast<UINT>(font->AtlasWidth)) {
                    size_t offset = static_cast<size_t>(copyMinY) * font->AtlasWidth;
                    size_t copyBytes = static_cast<size_t>(copyMaxY - copyMinY) * font->AtlasWidth;
                    memcpy(static_cast<uint8_t*>(mappedData) + offset, font->AtlasPixels.data() + offset, copyBytes);
                }
                else {
                    for (int y = copyMinY; y < copyMaxY; ++y) {
                        memcpy(static_cast<uint8_t*>(mappedData) + static_cast<size_t>(y) * rowPitch,
                            font->AtlasPixels.data() + static_cast<size_t>(y) * font->AtlasWidth,
                            font->AtlasWidth);
                    }
                }
                font->UploadBuffer->Unmap(0, nullptr);
            }

            D3D12_TEXTURE_COPY_LOCATION srcLocation{};
            srcLocation.pResource = font->UploadBuffer;
            srcLocation.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
            srcLocation.PlacedFootprint.Offset = 0;
            srcLocation.PlacedFootprint.Footprint.Format = DXGI_FORMAT_R8_UNORM;
            srcLocation.PlacedFootprint.Footprint.Width = font->AtlasWidth;
            srcLocation.PlacedFootprint.Footprint.Height = font->AtlasHeight;
            srcLocation.PlacedFootprint.Footprint.Depth = 1;
            srcLocation.PlacedFootprint.Footprint.RowPitch = rowPitch;

            D3D12_TEXTURE_COPY_LOCATION dstLocation{};
            dstLocation.pResource = font->AtlasTexture;
            dstLocation.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
            dstLocation.SubresourceIndex = 0;

            D3D12_BOX srcBox{ 0, static_cast<UINT>(copyMinY), 0, static_cast<UINT>(font->AtlasWidth), static_cast<UINT>(copyMaxY), 1 };
            cmdList->CopyTextureRegion(&dstLocation, 0, static_cast<UINT>(copyMinY), 0, &srcLocation, &srcBox);
        }

        D3D12_RESOURCE_BARRIER barrier{};
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        barrier.Transition.pResource = font->AtlasTexture;
        barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
        barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
        cmdList->ResourceBarrier(1, &barrier);

        font->DirtyMinY = font->AtlasHeight;
        font->DirtyMaxY = 0;
        font->AtlasDirty = false;
    }

    // 准确文本尺寸测量
    inline Vec2 DX12_MeasureText(ShadowFont shadowFont, float fontScale, bool noSDF, std::string_view text) {
        if (!shadowFont.NativePtr || text.empty()) {
            return { 0.f, 0.f };
        }

        auto* font = static_cast<DX12FontResource*>(shadowFont.NativePtr);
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
            uint32_t cp = DX12_DecodeUTF8(p, end);
            if (cp == 0) break;
            const DX12Glyph* g = DX12_GetOrBakeGlyph(font, cp, targetPixelHeight);
            if (g) {
                width += g->xAdvance;
            }
        }

        return { width, fontLineHeight };
    }

    // 从内存装载纹理
    inline ShadowTexture DX12_LoadTextureFromBuffer(const unsigned char* BufferData, size_t BufferSize) {
        if (!BufferData || BufferSize == 0 || !g_DX12_Device) return ShadowTexture{};

        auto it = g_DX12_BufferTextureCache.find(BufferData);
        if (it != g_DX12_BufferTextureCache.end()) return it->second;

        int width = 0, height = 0, channels = 0;
        unsigned char* image = nullptr;

        if (BufferSize == 4) {
            width = 1;
            height = 1;
            channels = 4;
            image = static_cast<unsigned char*>(malloc(4));
            if (image) memcpy(image, BufferData, 4);
        }
        else {
            image = stbi_load_from_memory(BufferData, static_cast<int>(BufferSize), &width, &height, &channels, 4);
        }

        if (!image) return ShadowTexture{};

        UINT rowPitch = (width * RGBA_BYTES_PER_PIXEL + D3D12_TEXTURE_DATA_PITCH_ALIGNMENT - 1) & ~(D3D12_TEXTURE_DATA_PITCH_ALIGNMENT - 1);
        UINT uploadBufferSize = rowPitch * height;

        auto texObj = std::make_unique<DX12TextureObject>();
        texObj->Width = width;
        texObj->Height = height;
        texObj->RowPitch = rowPitch;

        D3D12_HEAP_PROPERTIES defaultHeapProps{};
        defaultHeapProps.Type = D3D12_HEAP_TYPE_DEFAULT;

        D3D12_RESOURCE_DESC texDesc{};
        texDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        texDesc.Width = width;
        texDesc.Height = height;
        texDesc.DepthOrArraySize = 1;
        texDesc.MipLevels = 1;
        texDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        texDesc.SampleDesc.Count = 1;
        texDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;

        if (FAILED(g_DX12_Device->CreateCommittedResource(&defaultHeapProps, D3D12_HEAP_FLAG_NONE, &texDesc, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&texObj->TextureResource)))) {
            free(image);
            return ShadowTexture{};
        }

        D3D12_HEAP_PROPERTIES uploadHeapProps{};
        uploadHeapProps.Type = D3D12_HEAP_TYPE_UPLOAD;

        D3D12_RESOURCE_DESC bufDesc{};
        bufDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        bufDesc.Width = uploadBufferSize;
        bufDesc.Height = 1;
        bufDesc.DepthOrArraySize = 1;
        bufDesc.MipLevels = 1;
        bufDesc.Format = DXGI_FORMAT_UNKNOWN;
        bufDesc.SampleDesc.Count = 1;
        bufDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

        if (FAILED(g_DX12_Device->CreateCommittedResource(&uploadHeapProps, D3D12_HEAP_FLAG_NONE, &bufDesc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&texObj->UploadResource)))) {
            free(image);
            return ShadowTexture{};
        }

        void* mappedData = nullptr;
        D3D12_RANGE readRange{ 0, 0 };
        if (SUCCEEDED(texObj->UploadResource->Map(0, &readRange, &mappedData))) {
            for (int y = 0; y < height; ++y) {
                memcpy(static_cast<uint8_t*>(mappedData) + y * rowPitch, image + y * width * RGBA_BYTES_PER_PIXEL, width * RGBA_BYTES_PER_PIXEL);
            }
            texObj->UploadResource->Unmap(0, nullptr);
        }
        free(image);

        if (!DX12_AllocateSrvDescriptor(&texObj->CpuSrvHandle, &texObj->GpuSrvHandle, &texObj->DescriptorIndex)) {
            return ShadowTexture{};
        }

        D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
        srvDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
        srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
        srvDesc.Texture2D.MipLevels = 1;
        g_DX12_Device->CreateShaderResourceView(texObj->TextureResource, &srvDesc, texObj->CpuSrvHandle);

        texObj->NeedsUpload = true;

        ShadowTexture tex{ texObj.get() };
        g_DX12_BufferTextureCache[BufferData] = tex;
        g_DX12_TexturePool.push_back(std::move(texObj));
        return tex;
    }

    // 从文件装载纹理
    inline ShadowTexture DX12_LoadTextureFromFile(const wchar_t* FilePath) {
        if (!FilePath || !g_DX12_Device) return ShadowTexture{};

        auto it = g_DX12_FileTextureCache.find(FilePath);
        if (it != g_DX12_FileTextureCache.end()) return it->second;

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

        ShadowTexture tex = DX12_LoadTextureFromBuffer(buffer.data(), buffer.size());
        if (tex) {
            g_DX12_FileTextureCache[FilePath] = tex;
        }
        return tex;
    }

    // 从内存装载字体
    inline ShadowFont DX12_LoadFontFromBuffer(const unsigned char* BufferData, size_t BufferSize, int32_t FontSize = DEFAULT_FONT_SIZE) {
        if (!BufferData || BufferSize == 0) return ShadowFont{};

        const auto& style = Shadow::GetStyle();
        int targetFontSize = (FontSize >= MIN_VALID_FONT_SIZE) ? FontSize : static_cast<int>(style.FallbackFontSize);
        if (targetFontSize <= 0) targetFontSize = DEFAULT_FALLBACK_FONT_SIZE;

        FontBufferCacheKey key{ BufferData, targetFontSize };
        auto it = g_DX12_BufferFontCache.find(key);
        if (it != g_DX12_BufferFontCache.end()) return it->second;

        auto fontRes = std::make_unique<DX12FontResource>();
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

        fontRes->AtlasPixels.assign(static_cast<size_t>(fontRes->AtlasWidth * fontRes->AtlasHeight), 0);

        for (uint32_t c = 32; c <= 126; ++c) {
            DX12_GetOrBakeGlyph(fontRes.get(), c, targetFontSize);
        }

        ShadowFont shadowFont{ fontRes.get() };
        g_DX12_BufferFontCache[key] = shadowFont;
        g_DX12_FontPool.push_back(std::move(fontRes));
        return shadowFont;
    }

    // 从文件装载字体
    inline ShadowFont DX12_LoadFontFromFile(const wchar_t* FilePath, int32_t FontSize = DEFAULT_FONT_SIZE) {
        if (!FilePath) return ShadowFont{};

        const auto& style = Shadow::GetStyle();
        int targetFontSize = (FontSize >= MIN_VALID_FONT_SIZE) ? FontSize : static_cast<int>(style.FallbackFontSize);
        if (targetFontSize <= 0) targetFontSize = DEFAULT_FALLBACK_FONT_SIZE;

        FontFileCacheKey key{ FilePath, targetFontSize };
        auto it = g_DX12_FileFontCache.find(key);
        if (it != g_DX12_FileFontCache.end()) return it->second;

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

        auto fontRes = std::make_unique<DX12FontResource>();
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

        fontRes->AtlasPixels.assign(static_cast<size_t>(fontRes->AtlasWidth * fontRes->AtlasHeight), 0);

        for (uint32_t c = 32; c <= 126; ++c) {
            DX12_GetOrBakeGlyph(fontRes.get(), c, targetFontSize);
        }

        ShadowFont shadowFont{ fontRes.get() };
        g_DX12_FileFontCache[key] = shadowFont;
        g_DX12_FontPool.push_back(std::move(fontRes));
        return shadowFont;
    }

    inline void DX12_RegisterBackendCallbacks() {
        if (GuiContext* ctx = Shadow::GetCurrentContext()) {
            ctx->TextSizeFn = &DX12_MeasureText;
            ctx->LoadTextureFromBufferCallback = &DX12_LoadTextureFromBuffer;
            ctx->LoadTextureFromFileCallback = &DX12_LoadTextureFromFile;
            ctx->LoadFontFromFileCallback = &DX12_LoadFontFromFile;
            ctx->LoadFontFromBufferCallback = &DX12_LoadFontFromBuffer;
            ctx->BackendSupportsTextPixelClipping = true;
        }
    }

    // 创建管线与设备对象 (完全移除 CPU 阻塞等待，改为随主帧平滑上传)
    inline bool DX12_CreateDeviceObjects() {
        if (!g_DX12_Device) return false;

        // 1. 创建 SRV 描述符堆
        D3D12_DESCRIPTOR_HEAP_DESC heapDesc{};
        heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
        heapDesc.NumDescriptors = SRV_DESCRIPTOR_HEAP_CAPACITY;
        heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;

        if (FAILED(g_DX12_Device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&g_DX12_SrvDescriptorHeap)))) {
            return false;
        }
        g_DX12_SrvDescriptorSize = g_DX12_Device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
        g_DX12_SrvDescriptorAllocated = 0;

        // 2. 创建 1x1 纯白纹理与 Upload 缓冲区 (准备随首帧渲染命令流上传)
        D3D12_HEAP_PROPERTIES defaultHeapProps{};
        defaultHeapProps.Type = D3D12_HEAP_TYPE_DEFAULT;

        D3D12_RESOURCE_DESC whiteTexDesc{};
        whiteTexDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        whiteTexDesc.Width = 1;
        whiteTexDesc.Height = 1;
        whiteTexDesc.DepthOrArraySize = 1;
        whiteTexDesc.MipLevels = 1;
        whiteTexDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        whiteTexDesc.SampleDesc.Count = 1;
        whiteTexDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;

        if (FAILED(g_DX12_Device->CreateCommittedResource(&defaultHeapProps, D3D12_HEAP_FLAG_NONE, &whiteTexDesc, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&g_DX12_WhiteTexture)))) {
            return false;
        }

        D3D12_HEAP_PROPERTIES uploadHeapProps{};
        uploadHeapProps.Type = D3D12_HEAP_TYPE_UPLOAD;

        D3D12_RESOURCE_DESC whiteBufDesc{};
        whiteBufDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        whiteBufDesc.Width = D3D12_TEXTURE_DATA_PITCH_ALIGNMENT;
        whiteBufDesc.Height = 1;
        whiteBufDesc.DepthOrArraySize = 1;
        whiteBufDesc.MipLevels = 1;
        whiteBufDesc.Format = DXGI_FORMAT_UNKNOWN;
        whiteBufDesc.SampleDesc.Count = 1;
        whiteBufDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

        if (FAILED(g_DX12_Device->CreateCommittedResource(&uploadHeapProps, D3D12_HEAP_FLAG_NONE, &whiteBufDesc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&g_DX12_WhiteUploadBuffer)))) {
            return false;
        }

        void* pMappedWhite = nullptr;
        D3D12_RANGE readRange{ 0, 0 };
        if (SUCCEEDED(g_DX12_WhiteUploadBuffer->Map(0, &readRange, &pMappedWhite))) {
            uint32_t whitePixel = 0xFFFFFFFF;
            memcpy(pMappedWhite, &whitePixel, sizeof(uint32_t));
            g_DX12_WhiteUploadBuffer->Unmap(0, nullptr);
        }

        // Slot 0 永久绑定纯白贴图
        DX12_AllocateSrvDescriptor(&g_DX12_WhiteSrvCpuHandle, &g_DX12_WhiteSrvGpuHandle, nullptr);
        D3D12_SHADER_RESOURCE_VIEW_DESC whiteSrvDesc{};
        whiteSrvDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        whiteSrvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
        whiteSrvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
        whiteSrvDesc.Texture2D.MipLevels = 1;
        g_DX12_Device->CreateShaderResourceView(g_DX12_WhiteTexture, &whiteSrvDesc, g_DX12_WhiteSrvCpuHandle);
        g_DX12_WhiteTextureUploaded = false;

        // 3. 创建 Root Signature (3 个参数：矩阵根常量、SRV描述符表、Gamma根常量)
        D3D12_DESCRIPTOR_RANGE descRange{};
        descRange.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
        descRange.NumDescriptors = 1;
        descRange.BaseShaderRegister = 0;
        descRange.RegisterSpace = 0;
        descRange.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

        D3D12_ROOT_PARAMETER rootParams[3]{};
        rootParams[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
        rootParams[0].Constants.ShaderRegister = 0;
        rootParams[0].Constants.RegisterSpace = 0;
        rootParams[0].Constants.Num32BitValues = 16;
        rootParams[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;

        rootParams[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
        rootParams[1].DescriptorTable.NumDescriptorRanges = 1;
        rootParams[1].DescriptorTable.pDescriptorRanges = &descRange;
        rootParams[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

        rootParams[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
        rootParams[2].Constants.ShaderRegister = 0;
        rootParams[2].Constants.RegisterSpace = 0;
        rootParams[2].Constants.Num32BitValues = 1;
        rootParams[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

        D3D12_STATIC_SAMPLER_DESC samplerDesc{};
        samplerDesc.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
        samplerDesc.AddressU = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
        samplerDesc.AddressV = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
        samplerDesc.AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
        samplerDesc.MipLODBias = 0.0f;
        samplerDesc.MaxAnisotropy = 0;
        samplerDesc.ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;
        samplerDesc.BorderColor = D3D12_STATIC_BORDER_COLOR_TRANSPARENT_BLACK;
        samplerDesc.MinLOD = 0.0f;
        samplerDesc.MaxLOD = 0.0f;
        samplerDesc.ShaderRegister = 0;
        samplerDesc.RegisterSpace = 0;
        samplerDesc.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

        D3D12_ROOT_SIGNATURE_DESC rootSigDesc{};
        rootSigDesc.NumParameters = 3;
        rootSigDesc.pParameters = rootParams;
        rootSigDesc.NumStaticSamplers = 1;
        rootSigDesc.pStaticSamplers = &samplerDesc;
        rootSigDesc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

        ID3DBlob* signatureBlob = nullptr;
        ID3DBlob* errorBlob = nullptr;
        if (FAILED(D3D12SerializeRootSignature(&rootSigDesc, D3D_ROOT_SIGNATURE_VERSION_1, &signatureBlob, &errorBlob))) {
            if (errorBlob) errorBlob->Release();
            return false;
        }

        if (FAILED(g_DX12_Device->CreateRootSignature(0, signatureBlob->GetBufferPointer(), signatureBlob->GetBufferSize(), IID_PPV_ARGS(&g_DX12_RootSignature)))) {
            signatureBlob->Release();
            return false;
        }
        signatureBlob->Release();

        // 4. 编译 Shader（运行时动态获取 D3DCompile，避免静态导入表在 Manual Map 下解析异常）
        HMODULE hCompiler = ::GetModuleHandleW(DX12_COMPILER_DLL_NAME);
        if (!hCompiler) {
            hCompiler = ::LoadLibraryW(DX12_COMPILER_DLL_NAME);
        }
        if (!hCompiler) {
            return false;
        }

        auto compileFn = reinterpret_cast<DX12_D3DCompileFn>(::GetProcAddress(hCompiler, DX12_COMPILE_PROC_NAME));
        if (!compileFn) {
            return false;
        }

        const char* vertexShaderHLSL =
            "cbuffer ProjectionBuffer : register(b0) {\n"
            "    float4x4 ProjectionMatrix;\n"
            "};\n"
            "struct VS_INPUT {\n"
            "    float2 pos : POSITION;\n"
            "    float2 uv  : TEXCOORD0;\n"
            "    float4 col : COLOR0;\n"
            "};\n"
            "struct PS_INPUT {\n"
            "    float4 pos : SV_POSITION;\n"
            "    float2 uv  : TEXCOORD0;\n"
            "    float4 col : COLOR0;\n"
            "};\n"
            "PS_INPUT main(VS_INPUT input) {\n"
            "    PS_INPUT output;\n"
            "    output.pos = mul(ProjectionMatrix, float4(input.pos.xy, 0.f, 1.f));\n"
            "    output.col = input.col;\n"
            "    output.uv  = input.uv;\n"
            "    return output;\n"
            "}\n";

        const char* pixelShaderHLSL =
            "cbuffer GammaBuffer : register(b0) {\n"
            "    float InvGamma;\n"
            "};\n"
            "struct PS_INPUT {\n"
            "    float4 pos : SV_POSITION;\n"
            "    float2 uv  : TEXCOORD0;\n"
            "    float4 col : COLOR0;\n"
            "};\n"
            "SamplerState Sampler : register(s0);\n"
            "Texture2D Texture : register(t0);\n"
            "float4 main(PS_INPUT input) : SV_Target {\n"
            "    float4 texColor = Texture.Sample(Sampler, input.uv);\n"
            "    float4 outColor = input.col * texColor;\n"
            "    outColor.rgb = pow(max(outColor.rgb, 0.0f), InvGamma);\n"
            "    return outColor;\n"
            "}\n";

        ID3DBlob* vsBlob = nullptr;
        if (FAILED(compileFn(vertexShaderHLSL, strlen(vertexShaderHLSL), nullptr, nullptr, nullptr, "main", "vs_5_0", 0, 0, &vsBlob, nullptr))) {
            return false;
        }

        ID3DBlob* psBlob = nullptr;
        if (FAILED(compileFn(pixelShaderHLSL, strlen(pixelShaderHLSL), nullptr, nullptr, nullptr, "main", "ps_5_0", 0, 0, &psBlob, nullptr))) {
            vsBlob->Release();
            return false;
        }

        D3D12_INPUT_ELEMENT_DESC inputElements[] = {
            { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT,       0, offsetof(DX12Vertex, pos), D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
            { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,       0, offsetof(DX12Vertex, uv),  D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
            { "COLOR",    0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, offsetof(DX12Vertex, col), D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
        };

        // 5. 创建 PSO
        D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc{};
        psoDesc.pRootSignature = g_DX12_RootSignature;
        psoDesc.VS = { vsBlob->GetBufferPointer(), vsBlob->GetBufferSize() };
        psoDesc.PS = { psBlob->GetBufferPointer(), psBlob->GetBufferSize() };
        psoDesc.InputLayout = { inputElements, 3 };
        psoDesc.SampleMask = UINT_MAX;
        psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
        psoDesc.NumRenderTargets = 1;
        psoDesc.RTVFormats[0] = g_DX12_RtvFormat;
        psoDesc.SampleDesc.Count = 1;

        psoDesc.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
        psoDesc.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
        psoDesc.RasterizerState.DepthClipEnable = TRUE;

        psoDesc.BlendState.RenderTarget[0].BlendEnable = TRUE;
        psoDesc.BlendState.RenderTarget[0].SrcBlend = D3D12_BLEND_SRC_ALPHA;
        psoDesc.BlendState.RenderTarget[0].DestBlend = D3D12_BLEND_INV_SRC_ALPHA;
        psoDesc.BlendState.RenderTarget[0].BlendOp = D3D12_BLEND_OP_ADD;
        psoDesc.BlendState.RenderTarget[0].SrcBlendAlpha = D3D12_BLEND_ONE;
        psoDesc.BlendState.RenderTarget[0].DestBlendAlpha = D3D12_BLEND_INV_SRC_ALPHA;
        psoDesc.BlendState.RenderTarget[0].BlendOpAlpha = D3D12_BLEND_OP_ADD;
        psoDesc.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;

        psoDesc.DepthStencilState.DepthEnable = FALSE;
        psoDesc.DepthStencilState.StencilEnable = FALSE;

        HRESULT hr = g_DX12_Device->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&g_DX12_PipelineState));
        vsBlob->Release();
        psBlob->Release();
        if (FAILED(hr)) return false;

        return true;
    }

    inline void DX12_InvalidateDeviceObjects() {
        if (g_DX12_WhiteUploadBuffer) { g_DX12_WhiteUploadBuffer->Release(); g_DX12_WhiteUploadBuffer = nullptr; }
        if (g_DX12_WhiteTexture) { g_DX12_WhiteTexture->Release(); g_DX12_WhiteTexture = nullptr; }
        g_DX12_WhiteTextureUploaded = false;

        if (g_DX12_PipelineState) { g_DX12_PipelineState->Release(); g_DX12_PipelineState = nullptr; }
        if (g_DX12_RootSignature) { g_DX12_RootSignature->Release(); g_DX12_RootSignature = nullptr; }
        if (g_DX12_SrvDescriptorHeap) { g_DX12_SrvDescriptorHeap->Release(); g_DX12_SrvDescriptorHeap = nullptr; }

        for (uint32_t i = 0; i < g_DX12_NumFramesInFlight; ++i) {
            auto& fc = g_DX12_Frames[i];
            if (fc.VertexBuffer) {
                fc.VertexBuffer->Unmap(0, nullptr);
                fc.VertexBuffer->Release();
                fc.VertexBuffer = nullptr;
            }
            if (fc.IndexBuffer) {
                fc.IndexBuffer->Unmap(0, nullptr);
                fc.IndexBuffer->Release();
                fc.IndexBuffer = nullptr;
            }
            if (fc.CommandAllocator) {
                fc.CommandAllocator->Release();
                fc.CommandAllocator = nullptr;
            }
            fc.VertexMappedData = nullptr;
            fc.IndexMappedData = nullptr;
        }

        for (auto& f : g_DX12_FontPool) {
            if (f->UploadBuffer) { f->UploadBuffer->Release(); f->UploadBuffer = nullptr; }
            if (f->AtlasTexture) { f->AtlasTexture->Release(); f->AtlasTexture = nullptr; }
            f->AtlasDirty = true;
        }

        g_DX12_TexturePool.clear();
        g_DX12_FileTextureCache.clear();
        g_DX12_BufferTextureCache.clear();
    }

    inline bool DX12_Init(ID3D12Device* device, ID3D12CommandQueue* commandQueue, uint32_t numFramesInFlight, DXGI_FORMAT rtvFormat = DXGI_FORMAT_R8G8B8A8_UNORM) {
        g_DX12_Device = device;
        g_DX12_CommandQueue = commandQueue;
        g_DX12_NumFramesInFlight = std::clamp(numFramesInFlight, 1u, MAX_FRAME_CONTEXTS);
        g_DX12_RtvFormat = rtvFormat;

        DX12_RegisterBackendCallbacks();

        if (!DX12_CreateDeviceObjects()) {
            return false;
        }

        for (uint32_t i = 0; i < g_DX12_NumFramesInFlight; ++i) {
            if (FAILED(g_DX12_Device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&g_DX12_Frames[i].CommandAllocator)))) {
                return false;
            }
        }

        return true;
    }

    inline void DX12_Shutdown() {
        DX12_InvalidateDeviceObjects();
        g_DX12_FontPool.clear();
        g_DX12_FileFontCache.clear();
        g_DX12_BufferFontCache.clear();
        g_DX12_Device = nullptr;
        g_DX12_CommandQueue = nullptr;
    }

    inline void DX12_NewFrame() {
        if (!g_DX12_PipelineState) {
            DX12_CreateDeviceObjects();
        }

        DX12_RegisterBackendCallbacks();

        ShadowIO& io = Shadow::GetIO();
        io.BackendRenderer = BackendRenderer::DX12;

        if (GuiContext* ctx = Shadow::GetCurrentContext(); ctx && !ctx->DefaultFont) {
            ctx->DefaultFont = DX12_LoadFontFromFile(L"C:\\Windows\\Fonts\\msyh.ttc", DEFAULT_FALLBACK_FONT_SIZE);
            if (!ctx->DefaultFont) {
                ctx->DefaultFont = DX12_LoadFontFromFile(L"C:\\Windows\\Fonts\\simhei.ttf", DEFAULT_FALLBACK_FONT_SIZE);
            }
            if (!ctx->DefaultFont) {
                ctx->DefaultFont = DX12_LoadFontFromFile(L"C:\\Windows\\Fonts\\arial.ttf", DEFAULT_FALLBACK_FONT_SIZE);
            }
        }
    }

    struct DX12TextGlyphQuad {
        float x0, y0, x1, y1;
        Vec2 uv0, uv1;
    };

    // 几何生成与批次合并构建器
    struct DX12MeshBuilder {
        std::vector<DX12Vertex> Vertices;
        std::vector<uint32_t> Indices;
        std::vector<DX12DrawBatch> Batches;
        std::vector<Vec2> TempPoints;
        std::vector<Vec2> TempStrokePoints;
        std::vector<Color> TempStrokeColors;
        std::vector<Vec2> TempTangents;
        std::vector<Vec2> TempNormals;
        std::vector<DX12TextGlyphQuad> TempTextQuads;

        void Clear() {
            Vertices.clear();
            Indices.clear();
            Batches.clear();
        }

        void EnsureBatch(D3D12_GPU_DESCRIPTOR_HANDLE gpuSrv, const D3D12_RECT& scissor, float gamma) {
            if (!Batches.empty()) {
                auto& last = Batches.back();
                if (last.gpuSrvHandle.ptr == gpuSrv.ptr &&
                    last.scissorRect.left == scissor.left &&
                    last.scissorRect.top == scissor.top &&
                    last.scissorRect.right == scissor.right &&
                    last.scissorRect.bottom == scissor.bottom &&
                    std::abs(last.gamma - gamma) < DX12_MIN_GAMMA_DIFF) {
                    return;
                }
            }
            DX12DrawBatch newBatch{};
            newBatch.startIndex = static_cast<uint32_t>(Indices.size());
            newBatch.indexCount = 0;
            newBatch.gpuSrvHandle = gpuSrv;
            newBatch.scissorRect = scissor;
            newBatch.gamma = gamma;
            Batches.push_back(newBatch);
        }

        void AddVertex(Vec2 pos, Vec2 uv, Color col) {
            Vertices.push_back({ pos, uv, col });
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

        void BuildThickLine(Vec2 p0, Vec2 p1, Color col, float thickness) {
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

            Color fringeCol = col;
            fringeCol.a = 0.0f;

            if (thickness < AA_FRINGE_SIZE) {
                Color coreCol = DX12_ScaleColorAlpha(col, thickness / AA_FRINGE_SIZE);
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

        // 开放/闭合折线均匀描边 (支持逐顶点渐变色、端帽与外轮廓连续抗锯齿，无内部接缝)
        void BuildPolylineStroke(const Vec2* points, const Color* colors, size_t pointCount, Color col, bool closed, float thickness) {
            if (!points || pointCount < 2 || thickness <= 0.0f) return;

            TempStrokePoints.clear();
            TempStrokeColors.clear();
            TempStrokePoints.reserve(pointCount);
            if (colors) TempStrokeColors.reserve(pointCount);

            TempStrokePoints.push_back(points[0]);
            if (colors) TempStrokeColors.push_back(colors[0]);

            for (size_t i = 1; i < pointCount; ++i) {
                float dx = points[i].x - TempStrokePoints.back().x;
                float dy = points[i].y - TempStrokePoints.back().y;
                if (dx * dx + dy * dy > AA_GEOM_EPSILON_SQ) {
                    TempStrokePoints.push_back(points[i]);
                    if (colors) TempStrokeColors.push_back(colors[i]);
                }
                else if (!closed && i + 1 == pointCount && TempStrokePoints.size() >= 2) {
                    TempStrokePoints.back() = points[i];
                    if (colors) TempStrokeColors.back() = colors[i];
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

            if (thickness < AA_FRINGE_SIZE) {
                float alphaScale = thickness / AA_FRINGE_SIZE;
                float halfOuter = AA_FRINGE_SIZE;

                for (size_t i = 0; i < count; ++i) {
                    Color vCol = colors ? TempStrokeColors[i] : col;
                    Color coreCol = DX12_ScaleColorAlpha(vCol, alphaScale);
                    Color fringeCol = vCol;
                    fringeCol.a = 0.0f;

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
                Color vCol = colors ? TempStrokeColors[i] : col;
                Color fringeCol = vCol;
                fringeCol.a = 0.0f;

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

        void BuildPolylineStroke(const std::vector<Vec2>& points, Color col, float thickness) {
            BuildPolylineStroke(points.data(), nullptr, points.size(), col, true, thickness);
        }

        void BuildConvexPolyFilledAA(const std::vector<Vec2>& points, Color col, float minHalfExtent) {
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
            Color coreCol = (alphaScale < 1.0f) ? DX12_ScaleColorAlpha(col, alphaScale) : col;
            Color fringeCol = col;
            fringeCol.a = 0.0f;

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

        void BuildConvexPolyFilled(const std::vector<Vec2>& points, Color col) {
            if (points.size() < 3) return;
            TempPoints.assign(points.begin(), points.end());
            float minHalf = PreparePolygonAndCalcHalfExtent(TempPoints);
            if (minHalf <= AA_GEOM_EPSILON) return;
            BuildConvexPolyFilledAA(TempPoints, col, minHalf);
        }

        void BuildConcavePolyFilledAA(const std::vector<Vec2>& points, Color col) {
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
            Color coreCol = (alphaScale < 1.0f) ? DX12_ScaleColorAlpha(col, alphaScale) : col;
            Color fringeCol = col;
            fringeCol.a = 0.0f;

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

        void BuildRect(Vec2 pos, Vec2 size, Color col, float thickness, float rounding, ShadowDrawFlags flags) {
            if (size.x <= 0.f || size.y <= 0.f || thickness <= 0.f) return;

            bool roundTL = (flags & ShadowDrawFlags_RoundCornersTopLeft) && !(flags & ShadowDrawFlags_RoundCornersNone);
            bool roundTR = (flags & ShadowDrawFlags_RoundCornersTopRight) && !(flags & ShadowDrawFlags_RoundCornersNone);
            bool roundBL = (flags & ShadowDrawFlags_RoundCornersBottomLeft) && !(flags & ShadowDrawFlags_RoundCornersNone);
            bool roundBR = (flags & ShadowDrawFlags_RoundCornersBottomRight) && !(flags & ShadowDrawFlags_RoundCornersNone);

            float r = std::min(rounding, std::min(size.x, size.y) * 0.5f);
            float r_tl = roundTL ? r : 0.0f;
            float r_tr = roundTR ? r : 0.0f;
            float r_br = roundBR ? r : 0.0f;
            float r_bl = roundBL ? r : 0.0f;

            TempPoints.clear();
            TempPoints.reserve((CORNER_ROUNDING_SEGMENTS + 1) * 4);

            auto AppendCorner = [&](Vec2 center, float radius, float startAngle, float endAngle, Vec2 sharpCorner) {
                if (radius <= 0.0f) {
                    TempPoints.push_back(sharpCorner);
                    return;
                }
                int segs = CORNER_ROUNDING_SEGMENTS;
                for (int i = 0; i <= segs; ++i) {
                    float t = static_cast<float>(i) / static_cast<float>(segs);
                    float a = startAngle + t * (endAngle - startAngle);
                    TempPoints.push_back({ center.x + radius * std::cos(a), center.y - radius * std::sin(a) });
                }
                };

            // 顺时针构建严格外围环形点集 (TL -> TR -> BR -> BL)
            AppendCorner({ pos.x + r_tl, pos.y + r_tl }, r_tl, MATH_PI, MATH_PI * 0.5f, pos);
            AppendCorner({ pos.x + size.x - r_tr, pos.y + r_tr }, r_tr, MATH_PI * 0.5f, 0.0f, { pos.x + size.x, pos.y });
            AppendCorner({ pos.x + size.x - r_br, pos.y + size.y - r_br }, r_br, 0.0f, -MATH_PI * 0.5f, { pos.x + size.x, pos.y + size.y });
            AppendCorner({ pos.x + r_bl, pos.y + size.y - r_bl }, r_bl, -MATH_PI * 0.5f, -MATH_PI, { pos.x, pos.y + size.y });

            BuildPolylineStroke(TempPoints, col, thickness);
        }

        void BuildRectFilled(Vec2 pos, Vec2 size, Color col, float rounding, ShadowDrawFlags flags) {
            if (size.x <= 0.f || size.y <= 0.f) return;

            bool roundTL = (flags & ShadowDrawFlags_RoundCornersTopLeft) && !(flags & ShadowDrawFlags_RoundCornersNone);
            bool roundTR = (flags & ShadowDrawFlags_RoundCornersTopRight) && !(flags & ShadowDrawFlags_RoundCornersNone);
            bool roundBL = (flags & ShadowDrawFlags_RoundCornersBottomLeft) && !(flags & ShadowDrawFlags_RoundCornersNone);
            bool roundBR = (flags & ShadowDrawFlags_RoundCornersBottomRight) && !(flags & ShadowDrawFlags_RoundCornersNone);

            float r = std::min(rounding, std::min(size.x, size.y) * 0.5f);
            float r_tl = roundTL ? r : 0.0f;
            float r_tr = roundTR ? r : 0.0f;
            float r_br = roundBR ? r : 0.0f;
            float r_bl = roundBL ? r : 0.0f;

            if (r <= 0.0f || (!roundTL && !roundTR && !roundBL && !roundBR)) {
                uint32_t idx = static_cast<uint32_t>(Vertices.size());
                AddVertex(pos, { 0.f, 0.f }, col);
                AddVertex({ pos.x + size.x, pos.y }, { 1.f, 0.f }, col);
                AddVertex({ pos.x + size.x, pos.y + size.y }, { 1.f, 1.f }, col);
                AddVertex({ pos.x, pos.y + size.y }, { 0.f, 1.f }, col);

                AddTriangleIndices(idx, idx + 1, idx + 2);
                AddTriangleIndices(idx, idx + 2, idx + 3);
                return;
            }

            TempPoints.clear();
            TempPoints.reserve((CORNER_ROUNDING_SEGMENTS + 1) * 4);

            auto AppendCorner = [&](Vec2 center, float radius, float startAngle, float endAngle, Vec2 sharpCorner) {
                if (radius <= 0.0f) {
                    TempPoints.push_back(sharpCorner);
                    return;
                }
                int segs = CORNER_ROUNDING_SEGMENTS;
                for (int i = 0; i <= segs; ++i) {
                    float t = static_cast<float>(i) / static_cast<float>(segs);
                    float a = startAngle + t * (endAngle - startAngle);
                    TempPoints.push_back({ center.x + radius * std::cos(a), center.y - radius * std::sin(a) });
                }
                };

            // 顺时针收集多边形外沿顶点
            AppendCorner({ pos.x + r_tl, pos.y + r_tl }, r_tl, MATH_PI, MATH_PI * 0.5f, pos);
            AppendCorner({ pos.x + size.x - r_tr, pos.y + r_tr }, r_tr, MATH_PI * 0.5f, 0.0f, { pos.x + size.x, pos.y });
            AppendCorner({ pos.x + size.x - r_br, pos.y + size.y - r_br }, r_br, 0.0f, -MATH_PI * 0.5f, { pos.x + size.x, pos.y + size.y });
            AppendCorner({ pos.x + r_bl, pos.y + size.y - r_bl }, r_bl, -MATH_PI * 0.5f, -MATH_PI, { pos.x, pos.y + size.y });

            DeduplicateClosedPoints(TempPoints);
            BuildConvexPolyFilledAA(TempPoints, col, std::min(size.x, size.y) * THICKNESS_HALF_RATIO);
        }

        void BuildTriangleFilled(Vec2 p1, Vec2 p2, Vec2 p3, Color col) {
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
            Color coreCol = (alphaScale < 1.0f) ? DX12_ScaleColorAlpha(col, alphaScale) : col;
            Color fringeCol = col;
            fringeCol.a = 0.0f;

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

        void BuildCircleFilled(Vec2 center, float radius, Color col) {
            if (radius <= 0.0f) return;

            int segs = std::clamp(
                static_cast<int>(std::ceil((2.0f * MATH_PI * radius) / CIRCLE_PIXELS_PER_SEGMENT)),
                CIRCLE_MIN_SEGMENTS,
                CIRCLE_MAX_SEGMENTS
            );

            Color fringeCol = col;
            fringeCol.a = 0.0f;

            if (radius <= AA_HALF_FRINGE_SIZE) {
                Color coreCol = DX12_ScaleColorAlpha(col, radius / AA_HALF_FRINGE_SIZE);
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

    inline DX12MeshBuilder g_DX12_MeshBuilder;

    // 渲染后端核心执行逻辑 (frameIndex 严格与外部受 Fence 同步的 BackBuffer 槽位 1:1 绑定)
    inline void DX12_RenderDrawData(const ShadowDrawData* drawData, ID3D12GraphicsCommandList* cmdList, uint32_t frameIndex) {
        if (!drawData || !drawData->Valid || !cmdList || !g_DX12_Device) return;
        if (drawData->DisplaySize.x <= 0.f || drawData->DisplaySize.y <= 0.f) return;

        uint32_t currentFrame = frameIndex % g_DX12_NumFramesInFlight;

        // 首帧在主命令流中执行 1x1 白纹理上传并切换屏障
        if (!g_DX12_WhiteTextureUploaded && g_DX12_WhiteTexture && g_DX12_WhiteUploadBuffer) {
            D3D12_TEXTURE_COPY_LOCATION srcLoc{};
            srcLoc.pResource = g_DX12_WhiteUploadBuffer;
            srcLoc.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
            srcLoc.PlacedFootprint.Offset = 0;
            srcLoc.PlacedFootprint.Footprint.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
            srcLoc.PlacedFootprint.Footprint.Width = 1;
            srcLoc.PlacedFootprint.Footprint.Height = 1;
            srcLoc.PlacedFootprint.Footprint.Depth = 1;
            srcLoc.PlacedFootprint.Footprint.RowPitch = D3D12_TEXTURE_DATA_PITCH_ALIGNMENT;

            D3D12_TEXTURE_COPY_LOCATION dstLoc{};
            dstLoc.pResource = g_DX12_WhiteTexture;
            dstLoc.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
            dstLoc.SubresourceIndex = 0;

            cmdList->CopyTextureRegion(&dstLoc, 0, 0, 0, &srcLoc, nullptr);

            D3D12_RESOURCE_BARRIER barrier{};
            barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
            barrier.Transition.pResource = g_DX12_WhiteTexture;
            barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
            barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
            barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
            cmdList->ResourceBarrier(1, &barrier);

            g_DX12_WhiteTextureUploaded = true;
        }

        // 伴随主命令列表安全提交外部纹理上传
        for (auto& tex : g_DX12_TexturePool) {
            if (tex->NeedsUpload && tex->TextureResource && tex->UploadResource) {
                D3D12_TEXTURE_COPY_LOCATION srcLoc{};
                srcLoc.pResource = tex->UploadResource;
                srcLoc.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
                srcLoc.PlacedFootprint.Offset = 0;
                srcLoc.PlacedFootprint.Footprint.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
                srcLoc.PlacedFootprint.Footprint.Width = tex->Width;
                srcLoc.PlacedFootprint.Footprint.Height = tex->Height;
                srcLoc.PlacedFootprint.Footprint.Depth = 1;
                srcLoc.PlacedFootprint.Footprint.RowPitch = tex->RowPitch;

                D3D12_TEXTURE_COPY_LOCATION dstLoc{};
                dstLoc.pResource = tex->TextureResource;
                dstLoc.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
                dstLoc.SubresourceIndex = 0;

                cmdList->CopyTextureRegion(&dstLoc, 0, 0, 0, &srcLoc, nullptr);

                D3D12_RESOURCE_BARRIER barrier{};
                barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
                barrier.Transition.pResource = tex->TextureResource;
                barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
                barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
                barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
                cmdList->ResourceBarrier(1, &barrier);

                tex->NeedsUpload = false;
            }
        }

        const auto& globalStyle = Shadow::GetStyle();

        // 第一阶段：预扫描并按需动态矢量光栅化字符
        for (const ShadowDrawList* cmdListPtr : drawData->CmdLists) {
            if (!cmdListPtr) continue;
            for (const auto& cmd : cmdListPtr->CmdBuffer) {
                if (cmd.type == ShadowDrawCmdType::Text && cmd.font.NativePtr && !cmd.text.empty()) {
                    auto* font = static_cast<DX12FontResource*>(cmd.font.NativePtr);
                    int targetPixelHeight = std::max(MIN_TARGET_PIXEL_HEIGHT, static_cast<int>(std::round(font->BaseFontSize * cmd.fontScale * globalStyle.FontScaleDpi)));

                    const char* p = cmd.text.data();
                    const char* end = p + cmd.text.size();
                    while (p < end) {
                        uint32_t cp = DX12_DecodeUTF8(p, end);
                        if (cp == 0) break;
                        DX12_GetOrBakeGlyph(font, cp, targetPixelHeight);
                    }
                }
            }
        }

        // 第二阶段：提交脏图集到 GPU 显存
        for (auto& font : g_DX12_FontPool) {
            if (font->AtlasDirty || !font->AtlasTexture) {
                DX12_UpdateAtlasTexture(font.get(), cmdList);
            }
        }

        // 第三阶段：收集图元并进行批次合并
        g_DX12_MeshBuilder.Clear();

        for (const ShadowDrawList* cmdListPtr : drawData->CmdLists) {
            if (!cmdListPtr) continue;
            for (const auto& cmd : cmdListPtr->CmdBuffer) {
                D3D12_RECT scissor{ 0, 0, static_cast<LONG>(drawData->DisplaySize.x), static_cast<LONG>(drawData->DisplaySize.y) };
                if (cmd.clippingEnabled) {
                    scissor.left = std::max(0L, static_cast<LONG>(cmd.clipMin.x));
                    scissor.top = std::max(0L, static_cast<LONG>(cmd.clipMin.y));
                    scissor.right = std::min(static_cast<LONG>(drawData->DisplaySize.x), static_cast<LONG>(cmd.clipMax.x));
                    scissor.bottom = std::min(static_cast<LONG>(drawData->DisplaySize.y), static_cast<LONG>(cmd.clipMax.y));
                    if (scissor.right <= scissor.left || scissor.bottom <= scissor.top) continue;
                }

                D3D12_GPU_DESCRIPTOR_HANDLE gpuSrv = g_DX12_WhiteSrvGpuHandle;
                if (cmd.texture.NativePtr) {
                    auto* pTexObj = static_cast<DX12TextureObject*>(cmd.texture.NativePtr);
                    gpuSrv = pTexObj->GpuSrvHandle;
                }

                switch (cmd.type) {
                case ShadowDrawCmdType::Line:
                    g_DX12_MeshBuilder.EnsureBatch(gpuSrv, scissor, cmd.gamma);
                    g_DX12_MeshBuilder.BuildThickLine(cmd.pos, cmd.size, cmd.color, cmd.thickness);
                    break;
                case ShadowDrawCmdType::Rect:
                    g_DX12_MeshBuilder.EnsureBatch(gpuSrv, scissor, cmd.gamma);
                    g_DX12_MeshBuilder.BuildRect(cmd.pos, cmd.size, cmd.color, cmd.thickness, cmd.rounding, cmd.flags);
                    break;
                case ShadowDrawCmdType::RectFilled:
                    g_DX12_MeshBuilder.EnsureBatch(gpuSrv, scissor, cmd.gamma);
                    g_DX12_MeshBuilder.BuildRectFilled(cmd.pos, cmd.size, cmd.color, cmd.rounding, cmd.flags);
                    break;
                case ShadowDrawCmdType::Texture: {
                    g_DX12_MeshBuilder.EnsureBatch(gpuSrv, scissor, cmd.gamma);
                    uint32_t idx = static_cast<uint32_t>(g_DX12_MeshBuilder.Vertices.size());
                    g_DX12_MeshBuilder.AddVertex(cmd.pos, { TEXTURE_DEFAULT_UV_MIN, TEXTURE_DEFAULT_UV_MIN }, cmd.color);
                    g_DX12_MeshBuilder.AddVertex({ cmd.pos.x + cmd.size.x, cmd.pos.y }, { TEXTURE_DEFAULT_UV_MAX, TEXTURE_DEFAULT_UV_MIN }, cmd.color);
                    g_DX12_MeshBuilder.AddVertex({ cmd.pos.x + cmd.size.x, cmd.pos.y + cmd.size.y }, { TEXTURE_DEFAULT_UV_MAX, TEXTURE_DEFAULT_UV_MAX }, cmd.color);
                    g_DX12_MeshBuilder.AddVertex({ cmd.pos.x, cmd.pos.y + cmd.size.y }, { TEXTURE_DEFAULT_UV_MIN, TEXTURE_DEFAULT_UV_MAX }, cmd.color);
                    g_DX12_MeshBuilder.AddTriangleIndices(idx, idx + 1, idx + 2);
                    g_DX12_MeshBuilder.AddTriangleIndices(idx, idx + 2, idx + 3);
                    break;
                }
                case ShadowDrawCmdType::CircleFilled:
                    g_DX12_MeshBuilder.EnsureBatch(gpuSrv, scissor, cmd.gamma);
                    g_DX12_MeshBuilder.BuildCircleFilled(cmd.pos, cmd.size.x, cmd.color);
                    break;
                case ShadowDrawCmdType::Triangle:
                    g_DX12_MeshBuilder.EnsureBatch(gpuSrv, scissor, cmd.gamma);
                    g_DX12_MeshBuilder.TempPoints.clear();
                    g_DX12_MeshBuilder.TempPoints.push_back(cmd.p1);
                    g_DX12_MeshBuilder.TempPoints.push_back(cmd.p2);
                    g_DX12_MeshBuilder.TempPoints.push_back(cmd.p3);
                    g_DX12_MeshBuilder.BuildPolylineStroke(g_DX12_MeshBuilder.TempPoints, cmd.color, cmd.thickness);
                    break;
                case ShadowDrawCmdType::TriangleFilled:
                    g_DX12_MeshBuilder.EnsureBatch(gpuSrv, scissor, cmd.gamma);
                    g_DX12_MeshBuilder.BuildTriangleFilled(cmd.p1, cmd.p2, cmd.p3, cmd.color);
                    break;
                case ShadowDrawCmdType::Polyline:
                    g_DX12_MeshBuilder.EnsureBatch(gpuSrv, scissor, cmd.gamma);
                    g_DX12_MeshBuilder.BuildPolylineStroke(cmd.points.data(), cmd.colors.empty() ? nullptr : cmd.colors.data(), cmd.points.size(), cmd.color, cmd.closed, cmd.thickness);
                    break;
                case ShadowDrawCmdType::ConvexPolyFilled:
                    g_DX12_MeshBuilder.EnsureBatch(gpuSrv, scissor, cmd.gamma);
                    g_DX12_MeshBuilder.BuildConvexPolyFilled(cmd.points, cmd.color);
                    break;
                case ShadowDrawCmdType::ConcavePolyFilled:
                    g_DX12_MeshBuilder.EnsureBatch(gpuSrv, scissor, cmd.gamma);
                    g_DX12_MeshBuilder.BuildConcavePolyFilledAA(cmd.points, cmd.color);
                    break;
                case ShadowDrawCmdType::Text: {
                    if (!cmd.font.NativePtr || cmd.text.empty()) break;
                    auto* font = static_cast<DX12FontResource*>(cmd.font.NativePtr);
                    int targetPixelHeight = std::max(MIN_TARGET_PIXEL_HEIGHT, static_cast<int>(std::round(font->BaseFontSize * cmd.fontScale * globalStyle.FontScaleDpi)));

                    g_DX12_MeshBuilder.EnsureBatch(font->GpuSrvHandle, scissor, cmd.gamma);

                    bool hasShadow = cmd.textShadowColor.a > DX12_MIN_ALPHA_THRESHOLD;
                    bool hasOutline = cmd.textOutline && cmd.textOutlineColor.a > DX12_MIN_ALPHA_THRESHOLD;

                    auto EmitQuads = [&](float offX, float offY, Color col) {
                        for (const auto& q : g_DX12_MeshBuilder.TempTextQuads) {
                            uint32_t vidx = static_cast<uint32_t>(g_DX12_MeshBuilder.Vertices.size());
                            g_DX12_MeshBuilder.AddVertex({ q.x0 + offX, q.y0 + offY }, { q.uv0.x, q.uv0.y }, col);
                            g_DX12_MeshBuilder.AddVertex({ q.x1 + offX, q.y0 + offY }, { q.uv1.x, q.uv0.y }, col);
                            g_DX12_MeshBuilder.AddVertex({ q.x1 + offX, q.y1 + offY }, { q.uv1.x, q.uv1.y }, col);
                            g_DX12_MeshBuilder.AddVertex({ q.x0 + offX, q.y1 + offY }, { q.uv0.x, q.uv1.y }, col);

                            g_DX12_MeshBuilder.AddTriangleIndices(vidx, vidx + 1, vidx + 2);
                            g_DX12_MeshBuilder.AddTriangleIndices(vidx, vidx + 2, vidx + 3);
                        }
                        };

                    if (hasShadow || hasOutline) {
                        g_DX12_MeshBuilder.TempTextQuads.clear();
                        const char* p = cmd.text.data();
                        const char* end = p + cmd.text.size();
                        float curX = cmd.pos.x;
                        float curY = cmd.pos.y;

                        while (p < end) {
                            uint32_t cp = DX12_DecodeUTF8(p, end);
                            if (cp == 0) break;

                            const DX12Glyph* g = DX12_GetOrBakeGlyph(font, cp, targetPixelHeight);
                            if (g) {
                                if (g->width > 0.f && g->height > 0.f) {
                                    float x0 = std::floor(curX + g->xOff);
                                    float y0 = std::floor(curY + g->yOff);
                                    g_DX12_MeshBuilder.TempTextQuads.push_back({ x0, y0, x0 + g->width, y0 + g->height, g->uv0, g->uv1 });
                                }
                                curX += g->xAdvance;
                            }
                        }

                        if (hasShadow) {
                            EmitQuads(globalStyle.TextShadowOffsetX, globalStyle.TextShadowOffsetY, cmd.textShadowColor);
                        }
                        if (hasOutline) {
                            EmitQuads(-DX12_TEXT_OUTLINE_OFFSET, 0.f, cmd.textOutlineColor);
                            EmitQuads(DX12_TEXT_OUTLINE_OFFSET, 0.f, cmd.textOutlineColor);
                            EmitQuads(0.f, -DX12_TEXT_OUTLINE_OFFSET, cmd.textOutlineColor);
                            EmitQuads(0.f, DX12_TEXT_OUTLINE_OFFSET, cmd.textOutlineColor);
                        }
                        EmitQuads(0.f, 0.f, cmd.color);
                    }
                    else {
                        const char* p = cmd.text.data();
                        const char* end = p + cmd.text.size();
                        float curX = cmd.pos.x;
                        float curY = cmd.pos.y;

                        while (p < end) {
                            uint32_t cp = DX12_DecodeUTF8(p, end);
                            if (cp == 0) break;

                            const DX12Glyph* g = DX12_GetOrBakeGlyph(font, cp, targetPixelHeight);
                            if (g) {
                                if (g->width > 0.f && g->height > 0.f) {
                                    float x0 = std::floor(curX + g->xOff);
                                    float y0 = std::floor(curY + g->yOff);
                                    float x1 = x0 + g->width;
                                    float y1 = y0 + g->height;

                                    uint32_t vidx = static_cast<uint32_t>(g_DX12_MeshBuilder.Vertices.size());
                                    g_DX12_MeshBuilder.AddVertex({ x0, y0 }, { g->uv0.x, g->uv0.y }, cmd.color);
                                    g_DX12_MeshBuilder.AddVertex({ x1, y0 }, { g->uv1.x, g->uv0.y }, cmd.color);
                                    g_DX12_MeshBuilder.AddVertex({ x1, y1 }, { g->uv1.x, g->uv1.y }, cmd.color);
                                    g_DX12_MeshBuilder.AddVertex({ x0, y1 }, { g->uv0.x, g->uv1.y }, cmd.color);

                                    g_DX12_MeshBuilder.AddTriangleIndices(vidx, vidx + 1, vidx + 2);
                                    g_DX12_MeshBuilder.AddTriangleIndices(vidx, vidx + 2, vidx + 3);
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

        if (g_DX12_MeshBuilder.Vertices.empty() || g_DX12_MeshBuilder.Indices.empty()) {
            return;
        }

        // 第四阶段：整帧单次上传顶点与索引数据
        auto& fc = g_DX12_Frames[currentFrame];

        size_t requiredVbSize = g_DX12_MeshBuilder.Vertices.size() * sizeof(DX12Vertex);
        if (!fc.VertexBuffer || fc.VertexBufferSize < g_DX12_MeshBuilder.Vertices.size()) {
            if (fc.VertexBuffer) {
                fc.VertexBuffer->Unmap(0, nullptr);
                fc.VertexBuffer->Release();
                fc.VertexBuffer = nullptr;
            }
            fc.VertexBufferSize = g_DX12_MeshBuilder.Vertices.size() + INITIAL_VERTEX_BUFFER_SIZE;

            D3D12_HEAP_PROPERTIES uploadHeapProps{};
            uploadHeapProps.Type = D3D12_HEAP_TYPE_UPLOAD;

            D3D12_RESOURCE_DESC desc{};
            desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
            desc.Width = fc.VertexBufferSize * sizeof(DX12Vertex);
            desc.Height = 1;
            desc.DepthOrArraySize = 1;
            desc.MipLevels = 1;
            desc.Format = DXGI_FORMAT_UNKNOWN;
            desc.SampleDesc.Count = 1;
            desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

            g_DX12_Device->CreateCommittedResource(&uploadHeapProps, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&fc.VertexBuffer));
            D3D12_RANGE readRange{ 0, 0 };
            fc.VertexBuffer->Map(0, &readRange, reinterpret_cast<void**>(&fc.VertexMappedData));
        }

        size_t requiredIbSize = g_DX12_MeshBuilder.Indices.size() * sizeof(uint32_t);
        if (!fc.IndexBuffer || fc.IndexBufferSize < g_DX12_MeshBuilder.Indices.size()) {
            if (fc.IndexBuffer) {
                fc.IndexBuffer->Unmap(0, nullptr);
                fc.IndexBuffer->Release();
                fc.IndexBuffer = nullptr;
            }
            fc.IndexBufferSize = g_DX12_MeshBuilder.Indices.size() + INITIAL_INDEX_BUFFER_SIZE;

            D3D12_HEAP_PROPERTIES uploadHeapProps{};
            uploadHeapProps.Type = D3D12_HEAP_TYPE_UPLOAD;

            D3D12_RESOURCE_DESC desc{};
            desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
            desc.Width = fc.IndexBufferSize * sizeof(uint32_t);
            desc.Height = 1;
            desc.DepthOrArraySize = 1;
            desc.MipLevels = 1;
            desc.Format = DXGI_FORMAT_UNKNOWN;
            desc.SampleDesc.Count = 1;
            desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

            g_DX12_Device->CreateCommittedResource(&uploadHeapProps, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&fc.IndexBuffer));
            D3D12_RANGE readRange{ 0, 0 };
            fc.IndexBuffer->Map(0, &readRange, reinterpret_cast<void**>(&fc.IndexMappedData));
        }

        if (fc.VertexMappedData) {
            memcpy(fc.VertexMappedData, g_DX12_MeshBuilder.Vertices.data(), requiredVbSize);
        }
        if (fc.IndexMappedData) {
            memcpy(fc.IndexMappedData, g_DX12_MeshBuilder.Indices.data(), requiredIbSize);
        }

        // 第五阶段：设置管线状态并批量 DrawIndexedInstanced
        D3D12_VIEWPORT vp{};
        vp.Width = drawData->DisplaySize.x;
        vp.Height = drawData->DisplaySize.y;
        vp.MinDepth = 0.0f;
        vp.MaxDepth = 1.0f;
        cmdList->RSSetViewports(1, &vp);

        D3D12_VERTEX_BUFFER_VIEW vbView{};
        vbView.BufferLocation = fc.VertexBuffer->GetGPUVirtualAddress();
        vbView.SizeInBytes = static_cast<UINT>(requiredVbSize);
        vbView.StrideInBytes = sizeof(DX12Vertex);
        cmdList->IASetVertexBuffers(0, 1, &vbView);

        D3D12_INDEX_BUFFER_VIEW ibView{};
        ibView.BufferLocation = fc.IndexBuffer->GetGPUVirtualAddress();
        ibView.SizeInBytes = static_cast<UINT>(requiredIbSize);
        ibView.Format = DXGI_FORMAT_R32_UINT;
        cmdList->IASetIndexBuffer(&ibView);

        cmdList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        cmdList->SetPipelineState(g_DX12_PipelineState);
        cmdList->SetGraphicsRootSignature(g_DX12_RootSignature);

        ID3D12DescriptorHeap* heaps[] = { g_DX12_SrvDescriptorHeap };
        cmdList->SetDescriptorHeaps(1, heaps);

        float L = 0.0f;
        float R = drawData->DisplaySize.x;
        float T = 0.0f;
        float B = drawData->DisplaySize.y;
        float mvp[4][4] = {
            { 2.0f / (R - L),    0.0f,              0.0f, 0.0f },
            { 0.0f,              2.0f / (T - B),    0.0f, 0.0f },
            { 0.0f,              0.0f,              0.5f, 0.0f },
            { (R + L) / (L - R), (T + B) / (B - T), 0.5f, 1.0f },
        };
        cmdList->SetGraphicsRoot32BitConstants(0, 16, mvp, 0);

        float lastBatchGamma = -1.0f;
        for (const auto& batch : g_DX12_MeshBuilder.Batches) {
            if (batch.indexCount == 0) continue;
            if (std::abs(batch.gamma - lastBatchGamma) >= DX12_MIN_GAMMA_DIFF) {
                lastBatchGamma = batch.gamma;
                float invGamma = (batch.gamma > DX12_MIN_GAMMA_DIFF) ? (1.0f / batch.gamma) : (1.0f / DX12_DEFAULT_GAMMA);
                cmdList->SetGraphicsRoot32BitConstants(2, 1, &invGamma, 0);
            }

            cmdList->RSSetScissorRects(1, &batch.scissorRect);
            cmdList->SetGraphicsRootDescriptorTable(1, batch.gpuSrvHandle);
            cmdList->DrawIndexedInstanced(batch.indexCount, 1, batch.startIndex, 0, 0);
        }
    }
} // namespace Shadow