#pragma once

#include <vulkan/vulkan.h>

#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>
#include <cmath>
#include <algorithm>
#include <memory>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <cstdarg>

#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#include "../misc/stb/stb_image.h"

#define STB_TRUETYPE_IMPLEMENTATION
#include "../misc/stb/stb_truetype.h"

#include "Shadow.h"

namespace Shadow {
    // 渲染管线与资源配置常量
    constexpr size_t VK_INITIAL_VERTEX_BUFFER_SIZE = 8192;
    constexpr size_t VK_INITIAL_INDEX_BUFFER_SIZE = 16384;
    constexpr int VK_ATLAS_DEFAULT_WIDTH = 2048;
    constexpr int VK_ATLAS_DEFAULT_HEIGHT = 2048;
    constexpr int VK_ATLAS_PADDING = 1;
    constexpr float VK_MATH_PI = 3.14159265358979323846f;
    constexpr int VK_CIRCLE_MIN_SEGMENTS = 16;
    constexpr int VK_CIRCLE_MAX_SEGMENTS = 128;
    constexpr float VK_CIRCLE_PIXELS_PER_SEGMENT = 3.0f;
    constexpr float VK_AA_FRINGE_SIZE = 1.0f;
    constexpr float VK_AA_HALF_FRINGE_SIZE = 0.5f;
    constexpr float VK_AA_GEOM_EPSILON = 1e-4f;
    constexpr float VK_AA_GEOM_EPSILON_SQ = 1e-6f;
    constexpr float VK_AA_TRIANGLE_MIN_INRADIUS_RATIO = 0.95f;
    constexpr float VK_AA_LINE_CAP_MIN_RATIO = 0.5f;
    constexpr int VK_CORNER_ROUNDING_SEGMENTS = 8;
    constexpr float VK_THICKNESS_HALF_RATIO = 0.5f;
    constexpr float VK_TEXTURE_DEFAULT_UV_MIN = 0.0f;
    constexpr float VK_TEXTURE_DEFAULT_UV_MAX = 1.0f;
    constexpr int VK_RGBA_BYTES_PER_PIXEL = 4;
    constexpr int VK_MIN_TARGET_PIXEL_HEIGHT = 1;
    constexpr int VK_DEFAULT_FALLBACK_FONT_SIZE = 14;
    constexpr float VK_MITER_MIN_DOT_THRESHOLD = 0.1f;
    constexpr float VK_MITER_MAX_LIMIT = 2.0f;
    constexpr uint32_t VK_DESCRIPTOR_POOL_CAPACITY = 512;
    constexpr uint32_t VK_MAX_FRAME_CONTEXTS = 8;
    constexpr float VK_DEFAULT_GAMMA = 1.0f;
    constexpr float VK_MIN_GAMMA_DIFF = 0.0001f;
    constexpr float VK_MIN_ALPHA_THRESHOLD = 0.001f;
    constexpr float VK_TEXT_OUTLINE_OFFSET = 1.0f;

    constexpr size_t VK_LOG_BUFFER_SIZE = 512;

    using VulkanLogFn = void(*)(const char* msg);
    inline VulkanLogFn g_VK_LogCallback = nullptr;

    inline void VK_SetLogCallback(VulkanLogFn fn) {
        g_VK_LogCallback = fn;
    }

    inline void VK_LogDebug(const char* fmt, ...) {
        char buf[VK_LOG_BUFFER_SIZE]{};
        va_list args;
        va_start(args, fmt);
        vsnprintf(buf, sizeof(buf) - 1, fmt, args);
        va_end(args);
        if (g_VK_LogCallback) {
            g_VK_LogCallback(buf);
        }
        else {
            std::fprintf(stderr, "%s", buf);
        }
    }

    using VulkanLoaderFn = PFN_vkVoidFunction(*)(const char* name, void* userData);

    // Vulkan 函数表（支持通过外部 Loader 在 Hook 模式下绕过层直调驱动）
    struct VulkanFunctions {
        PFN_vkGetPhysicalDeviceProperties       vkGetPhysicalDeviceProperties = nullptr;
        PFN_vkGetPhysicalDeviceMemoryProperties vkGetPhysicalDeviceMemoryProperties = nullptr;

        PFN_vkAllocateCommandBuffers            vkAllocateCommandBuffers = nullptr;
        PFN_vkAllocateDescriptorSets            vkAllocateDescriptorSets = nullptr;
        PFN_vkAllocateMemory                    vkAllocateMemory = nullptr;
        PFN_vkBeginCommandBuffer                vkBeginCommandBuffer = nullptr;
        PFN_vkBindBufferMemory                  vkBindBufferMemory = nullptr;
        PFN_vkBindImageMemory                   vkBindImageMemory = nullptr;
        PFN_vkCmdBindDescriptorSets             vkCmdBindDescriptorSets = nullptr;
        PFN_vkCmdBindIndexBuffer                vkCmdBindIndexBuffer = nullptr;
        PFN_vkCmdBindPipeline                   vkCmdBindPipeline = nullptr;
        PFN_vkCmdBindVertexBuffers              vkCmdBindVertexBuffers = nullptr;
        PFN_vkCmdCopyBufferToImage              vkCmdCopyBufferToImage = nullptr;
        PFN_vkCmdDrawIndexed                    vkCmdDrawIndexed = nullptr;
        PFN_vkCmdPipelineBarrier                vkCmdPipelineBarrier = nullptr;
        PFN_vkCmdPushConstants                  vkCmdPushConstants = nullptr;
        PFN_vkCmdSetScissor                     vkCmdSetScissor = nullptr;
        PFN_vkCmdSetViewport                    vkCmdSetViewport = nullptr;
        PFN_vkCreateBuffer                      vkCreateBuffer = nullptr;
        PFN_vkCreateCommandPool                 vkCreateCommandPool = nullptr;
        PFN_vkCreateDescriptorPool              vkCreateDescriptorPool = nullptr;
        PFN_vkCreateDescriptorSetLayout         vkCreateDescriptorSetLayout = nullptr;
        PFN_vkCreateGraphicsPipelines           vkCreateGraphicsPipelines = nullptr;
        PFN_vkCreateImage                       vkCreateImage = nullptr;
        PFN_vkCreateImageView                   vkCreateImageView = nullptr;
        PFN_vkCreatePipelineLayout              vkCreatePipelineLayout = nullptr;
        PFN_vkCreateSampler                     vkCreateSampler = nullptr;
        PFN_vkCreateShaderModule                vkCreateShaderModule = nullptr;
        PFN_vkDestroyBuffer                     vkDestroyBuffer = nullptr;
        PFN_vkDestroyCommandPool                vkDestroyCommandPool = nullptr;
        PFN_vkDestroyDescriptorPool             vkDestroyDescriptorPool = nullptr;
        PFN_vkDestroyDescriptorSetLayout        vkDestroyDescriptorSetLayout = nullptr;
        PFN_vkDestroyImage                      vkDestroyImage = nullptr;
        PFN_vkDestroyImageView                  vkDestroyImageView = nullptr;
        PFN_vkDestroyPipeline                   vkDestroyPipeline = nullptr;
        PFN_vkDestroyPipelineLayout             vkDestroyPipelineLayout = nullptr;
        PFN_vkDestroySampler                    vkDestroySampler = nullptr;
        PFN_vkDestroyShaderModule               vkDestroyShaderModule = nullptr;
        PFN_vkEndCommandBuffer                  vkEndCommandBuffer = nullptr;
        PFN_vkFlushMappedMemoryRanges           vkFlushMappedMemoryRanges = nullptr;
        PFN_vkFreeCommandBuffers                vkFreeCommandBuffers = nullptr;
        PFN_vkFreeDescriptorSets                vkFreeDescriptorSets = nullptr;
        PFN_vkFreeMemory                        vkFreeMemory = nullptr;
        PFN_vkGetBufferMemoryRequirements       vkGetBufferMemoryRequirements = nullptr;
        PFN_vkGetImageMemoryRequirements        vkGetImageMemoryRequirements = nullptr;
        PFN_vkMapMemory                         vkMapMemory = nullptr;
        PFN_vkQueueSubmit                       vkQueueSubmit = nullptr;
        PFN_vkQueueWaitIdle                     vkQueueWaitIdle = nullptr;
        PFN_vkResetCommandPool                  vkResetCommandPool = nullptr;
        PFN_vkUnmapMemory                       vkUnmapMemory = nullptr;
        PFN_vkUpdateDescriptorSets              vkUpdateDescriptorSets = nullptr;

        bool Load(VulkanLoaderFn loader, void* userData) {
            if (!loader) return false;
#define SHADOW_VK_LOAD(fn) \
            fn = reinterpret_cast<PFN_##fn>(loader(#fn, userData)); \
            if (!fn) return false;

            SHADOW_VK_LOAD(vkGetPhysicalDeviceProperties);
            SHADOW_VK_LOAD(vkGetPhysicalDeviceMemoryProperties);
            SHADOW_VK_LOAD(vkAllocateCommandBuffers);
            SHADOW_VK_LOAD(vkAllocateDescriptorSets);
            SHADOW_VK_LOAD(vkAllocateMemory);
            SHADOW_VK_LOAD(vkBeginCommandBuffer);
            SHADOW_VK_LOAD(vkBindBufferMemory);
            SHADOW_VK_LOAD(vkBindImageMemory);
            SHADOW_VK_LOAD(vkCmdBindDescriptorSets);
            SHADOW_VK_LOAD(vkCmdBindIndexBuffer);
            SHADOW_VK_LOAD(vkCmdBindPipeline);
            SHADOW_VK_LOAD(vkCmdBindVertexBuffers);
            SHADOW_VK_LOAD(vkCmdCopyBufferToImage);
            SHADOW_VK_LOAD(vkCmdDrawIndexed);
            SHADOW_VK_LOAD(vkCmdPipelineBarrier);
            SHADOW_VK_LOAD(vkCmdPushConstants);
            SHADOW_VK_LOAD(vkCmdSetScissor);
            SHADOW_VK_LOAD(vkCmdSetViewport);
            SHADOW_VK_LOAD(vkCreateBuffer);
            SHADOW_VK_LOAD(vkCreateCommandPool);
            SHADOW_VK_LOAD(vkCreateDescriptorPool);
            SHADOW_VK_LOAD(vkCreateDescriptorSetLayout);
            SHADOW_VK_LOAD(vkCreateGraphicsPipelines);
            SHADOW_VK_LOAD(vkCreateImage);
            SHADOW_VK_LOAD(vkCreateImageView);
            SHADOW_VK_LOAD(vkCreatePipelineLayout);
            SHADOW_VK_LOAD(vkCreateSampler);
            SHADOW_VK_LOAD(vkCreateShaderModule);
            SHADOW_VK_LOAD(vkDestroyBuffer);
            SHADOW_VK_LOAD(vkDestroyCommandPool);
            SHADOW_VK_LOAD(vkDestroyDescriptorPool);
            SHADOW_VK_LOAD(vkDestroyDescriptorSetLayout);
            SHADOW_VK_LOAD(vkDestroyImage);
            SHADOW_VK_LOAD(vkDestroyImageView);
            SHADOW_VK_LOAD(vkDestroyPipeline);
            SHADOW_VK_LOAD(vkDestroyPipelineLayout);
            SHADOW_VK_LOAD(vkDestroySampler);
            SHADOW_VK_LOAD(vkDestroyShaderModule);
            SHADOW_VK_LOAD(vkEndCommandBuffer);
            SHADOW_VK_LOAD(vkFlushMappedMemoryRanges);
            SHADOW_VK_LOAD(vkFreeCommandBuffers);
            SHADOW_VK_LOAD(vkFreeDescriptorSets);
            SHADOW_VK_LOAD(vkFreeMemory);
            SHADOW_VK_LOAD(vkGetBufferMemoryRequirements);
            SHADOW_VK_LOAD(vkGetImageMemoryRequirements);
            SHADOW_VK_LOAD(vkMapMemory);
            SHADOW_VK_LOAD(vkQueueSubmit);
            SHADOW_VK_LOAD(vkQueueWaitIdle);
            SHADOW_VK_LOAD(vkResetCommandPool);
            SHADOW_VK_LOAD(vkUnmapMemory);
            SHADOW_VK_LOAD(vkUpdateDescriptorSets);
#undef SHADOW_VK_LOAD
            return true;
        }
    };

    // Vulkan 顶点格式
    struct VulkanVertex {
        Vec2 pos;
        Vec2 uv;
        Color col;
    };

    // 合并批次描述项
    struct VulkanDrawBatch {
        uint32_t startIndex = 0;
        uint32_t indexCount = 0;
        VkDescriptorSet descriptorSet = VK_NULL_HANDLE;
        VkRect2D scissorRect{};
        float gamma = VK_DEFAULT_GAMMA;
    };

    // 字形度量缓存项
    struct VulkanGlyph {
        float width;
        float height;
        float xOff;
        float yOff;
        float xAdvance;
        Vec2 uv0;
        Vec2 uv1;
    };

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

    // 字体资源封装结构体（每帧独立 Staging Buffer，支持零阻塞异步增量上传）
    struct VulkanFontResource {
        stbtt_fontinfo FontInfo{};
        std::vector<unsigned char> FontBuffer;
        int BaseFontSize = VK_DEFAULT_FALLBACK_FONT_SIZE;
        int Ascent = 0;
        int Descent = 0;
        int LineGap = 0;

        int AtlasWidth = VK_ATLAS_DEFAULT_WIDTH;
        int AtlasHeight = VK_ATLAS_DEFAULT_HEIGHT;
        std::vector<unsigned char> AtlasPixels;
        int CurrentShelfX = VK_ATLAS_PADDING;
        int CurrentShelfY = VK_ATLAS_PADDING;
        int CurrentShelfH = 0;
        int DirtyMinY = AtlasHeight;
        int DirtyMaxY = 0;
        bool AtlasDirty = false;

        VkImage AtlasImage = VK_NULL_HANDLE;
        VkDeviceMemory AtlasMemory = VK_NULL_HANDLE;
        VkImageView AtlasImageView = VK_NULL_HANDLE;
        VkDescriptorSet DescriptorSet = VK_NULL_HANDLE;
        VkImageLayout CurrentLayout = VK_IMAGE_LAYOUT_UNDEFINED;

        VkBuffer UploadBuffers[VK_MAX_FRAME_CONTEXTS]{};
        VkDeviceMemory UploadMemories[VK_MAX_FRAME_CONTEXTS]{};
        void* UploadMapped[VK_MAX_FRAME_CONTEXTS]{};

        std::unordered_map<GlyphKey, VulkanGlyph, GlyphKeyHasher> Glyphs;
    };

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
    struct VulkanTextureObject {
        VkImage Image = VK_NULL_HANDLE;
        VkDeviceMemory Memory = VK_NULL_HANDLE;
        VkImageView ImageView = VK_NULL_HANDLE;
        VkDescriptorSet DescriptorSet = VK_NULL_HANDLE;

        VkBuffer UploadBuffer = VK_NULL_HANDLE;
        VkDeviceMemory UploadMemory = VK_NULL_HANDLE;
        uint32_t UploadCleanupCountdown = 0;

        bool NeedsUpload = false;
        uint32_t Width = 0;
        uint32_t Height = 0;
    };

    // 帧顶点/索引缓冲上下文
    struct VulkanFrameContext {
        VkBuffer VertexBuffer = VK_NULL_HANDLE;
        VkDeviceMemory VertexMemory = VK_NULL_HANDLE;
        size_t VertexBufferSize = VK_INITIAL_VERTEX_BUFFER_SIZE;
        uint8_t* VertexMappedData = nullptr;

        VkBuffer IndexBuffer = VK_NULL_HANDLE;
        VkDeviceMemory IndexMemory = VK_NULL_HANDLE;
        size_t IndexBufferSize = VK_INITIAL_INDEX_BUFFER_SIZE;
        uint8_t* IndexMappedData = nullptr;
    };

    // 内嵌 SPIR-V 顶点着色器 (pos, uv, col + push_constant { vec2 uScale; vec2 uTranslate; })
    inline constexpr uint32_t g_VK_VertShaderSPV[] = {
        0x07230203,0x00010000,0x0008000b,0x0000002e,0x00000000,0x00020011,0x00000001,0x0006000b,
        0x00000001,0x4c534c47,0x6474732e,0x3035342e,0x00000000,0x0003000e,0x00000000,0x00000001,
        0x000a000f,0x00000000,0x00000004,0x6e69616d,0x00000000,0x0000000b,0x0000000f,0x00000015,
        0x0000001b,0x0000001c,0x00030003,0x00000002,0x000001c2,0x00040005,0x00000004,0x6e69616d,
        0x00000000,0x00030005,0x00000009,0x00000000,0x00050006,0x00000009,0x00000000,0x6f6c6f43,
        0x00000072,0x00040006,0x00000009,0x00000001,0x00005655,0x00030005,0x0000000b,0x0074754f,
        0x00040005,0x0000000f,0x6c6f4361,0x0000726f,0x00030005,0x00000015,0x00565561,0x00060005,
        0x00000019,0x505f6c67,0x65567265,0x78657472,0x00000000,0x00060006,0x00000019,0x00000000,
        0x505f6c67,0x7469736f,0x006e6f69,0x00030005,0x0000001b,0x00000000,0x00040005,0x0000001c,
        0x736f5061,0x00000000,0x00060005,0x0000001e,0x73755075,0x6e6f4368,0x6e617473,0x00000074,
        0x00050006,0x0000001e,0x00000000,0x61635375,0x0000656c,0x00060006,0x0000001e,0x00000001,
        0x61725475,0x616c736e,0x00006574,0x00030005,0x00000020,0x00006370,0x00040047,0x0000000b,
        0x0000001e,0x00000000,0x00040047,0x0000000f,0x0000001e,0x00000002,0x00040047,0x00000015,
        0x0000001e,0x00000001,0x00030047,0x00000019,0x00000002,0x00050048,0x00000019,0x00000000,
        0x0000000b,0x00000000,0x00040047,0x0000001c,0x0000001e,0x00000000,0x00030047,0x0000001e,
        0x00000002,0x00050048,0x0000001e,0x00000000,0x00000023,0x00000000,0x00050048,0x0000001e,
        0x00000001,0x00000023,0x00000008,0x00020013,0x00000002,0x00030021,0x00000003,0x00000002,
        0x00030016,0x00000006,0x00000020,0x00040017,0x00000007,0x00000006,0x00000004,0x00040017,
        0x00000008,0x00000006,0x00000002,0x0004001e,0x00000009,0x00000007,0x00000008,0x00040020,
        0x0000000a,0x00000003,0x00000009,0x0004003b,0x0000000a,0x0000000b,0x00000003,0x00040015,
        0x0000000c,0x00000020,0x00000001,0x0004002b,0x0000000c,0x0000000d,0x00000000,0x00040020,
        0x0000000e,0x00000001,0x00000007,0x0004003b,0x0000000e,0x0000000f,0x00000001,0x00040020,
        0x00000011,0x00000003,0x00000007,0x0004002b,0x0000000c,0x00000013,0x00000001,0x00040020,
        0x00000014,0x00000001,0x00000008,0x0004003b,0x00000014,0x00000015,0x00000001,0x00040020,
        0x00000017,0x00000003,0x00000008,0x0003001e,0x00000019,0x00000007,0x00040020,0x0000001a,
        0x00000003,0x00000019,0x0004003b,0x0000001a,0x0000001b,0x00000003,0x0004003b,0x00000014,
        0x0000001c,0x00000001,0x0004001e,0x0000001e,0x00000008,0x00000008,0x00040020,0x0000001f,
        0x00000009,0x0000001e,0x0004003b,0x0000001f,0x00000020,0x00000009,0x00040020,0x00000021,
        0x00000009,0x00000008,0x0004002b,0x00000006,0x00000028,0x00000000,0x0004002b,0x00000006,
        0x00000029,0x3f800000,0x00050036,0x00000002,0x00000004,0x00000000,0x00000003,0x000200f8,
        0x00000005,0x0004003d,0x00000007,0x00000010,0x0000000f,0x00050041,0x00000011,0x00000012,
        0x0000000b,0x0000000d,0x0003003e,0x00000012,0x00000010,0x0004003d,0x00000008,0x00000016,
        0x00000015,0x00050041,0x00000017,0x00000018,0x0000000b,0x00000013,0x0003003e,0x00000018,
        0x00000016,0x0004003d,0x00000008,0x0000001d,0x0000001c,0x00050041,0x00000021,0x00000022,
        0x00000020,0x0000000d,0x0004003d,0x00000008,0x00000023,0x00000022,0x00050085,0x00000008,
        0x00000024,0x0000001d,0x00000023,0x00050041,0x00000021,0x00000025,0x00000020,0x00000013,
        0x0004003d,0x00000008,0x00000026,0x00000025,0x00050081,0x00000008,0x00000027,0x00000024,
        0x00000026,0x00050051,0x00000006,0x0000002a,0x00000027,0x00000000,0x00050051,0x00000006,
        0x0000002b,0x00000027,0x00000001,0x00070050,0x00000007,0x0000002c,0x0000002a,0x0000002b,
        0x00000028,0x00000029,0x00050041,0x00000011,0x0000002d,0x0000001b,0x0000000d,0x0003003e,
        0x0000002d,0x0000002c,0x000100fd,0x00010038
    };

    // 内嵌 SPIR-V 片段着色器：
    // outColor = In.Color * texture(sampler2D(_Texture, _Sampler), In.UV.st);
    // fColor = vec4(pow(max(outColor.rgb, vec3(0.0)), vec3(pc.uInvGamma)), outColor.a);
    inline constexpr uint32_t g_VK_FragShaderSPV[] = {
        0x07230203,0x00010000,0x0008000b,0x00000036,0x00000000,0x00020011,0x00000001,0x0006000b,
        0x00000001,0x4c534c47,0x6474732e,0x3035342e,0x00000000,0x0003000e,0x00000000,0x00000001,
        0x0007000f,0x00000004,0x00000004,0x6e69616d,0x00000000,0x00000009,0x0000000d,0x00030010,
        0x00000004,0x00000007,0x00030003,0x00000002,0x000001c2,0x00040005,0x00000004,0x6e69616d,
        0x00000000,0x00040005,0x00000009,0x6c6f4366,0x0000726f,0x00030005,0x0000000b,0x00000000,
        0x00050006,0x0000000b,0x00000000,0x6f6c6f43,0x00000072,0x00040006,0x0000000b,0x00000001,
        0x00005655,0x00030005,0x0000000d,0x00006e49,0x00050005,0x00000015,0x7865545f,0x65727574,
        0x00000000,0x00040047,0x00000009,0x0000001e,0x00000000,0x00040047,0x0000000d,0x0000001e,
        0x00000000,0x00040047,0x00000015,0x00000021,0x00000000,0x00040047,0x00000015,0x00000022,
        0x00000000,0x00030047,0x00000024,0x00000002,0x00050048,0x00000024,0x00000000,0x00000023,
        0x00000000,0x00050048,0x00000024,0x00000001,0x00000023,0x00000008,0x00050048,0x00000024,
        0x00000002,0x00000023,0x00000010,0x00020013,0x00000002,0x00030021,0x00000003,0x00000002,
        0x00030016,0x00000006,0x00000020,0x00040017,0x00000007,0x00000006,0x00000004,0x00040020,
        0x00000008,0x00000003,0x00000007,0x0004003b,0x00000008,0x00000009,0x00000003,0x00040017,
        0x0000000a,0x00000006,0x00000002,0x0004001e,0x0000000b,0x00000007,0x0000000a,0x00040020,
        0x0000000c,0x00000001,0x0000000b,0x0004003b,0x0000000c,0x0000000d,0x00000001,0x00040015,
        0x0000000e,0x00000020,0x00000001,0x0004002b,0x0000000e,0x0000000f,0x00000000,0x00040020,
        0x00000010,0x00000001,0x00000007,0x00090019,0x00000013,0x00000006,0x00000001,0x00000000,
        0x00000000,0x00000000,0x00000001,0x00000000,0x0003001b,0x0000001b,0x00000013,0x00040020,
        0x00000014,0x00000000,0x0000001b,0x0004003b,0x00000014,0x00000015,0x00000000,0x0004002b,
        0x0000000e,0x0000001d,0x00000001,0x00040020,0x0000001e,0x00000001,0x0000000a,0x00040017,
        0x00000023,0x00000006,0x00000003,0x0005001e,0x00000024,0x0000000a,0x0000000a,0x00000006,
        0x00040020,0x00000025,0x00000009,0x00000024,0x0004003b,0x00000025,0x00000026,0x00000009,
        0x0004002b,0x0000000e,0x00000027,0x00000002,0x00040020,0x00000028,0x00000009,0x00000006,
        0x0004002b,0x00000006,0x00000029,0x00000000,0x0006002c,0x00000023,0x0000002a,0x00000029,
        0x00000029,0x00000029,0x00050036,0x00000002,0x00000004,0x00000000,0x00000003,0x000200f8,
        0x00000005,0x00050041,0x00000010,0x00000011,0x0000000d,0x0000000f,0x0004003d,0x00000007,
        0x00000012,0x00000011,0x0004003d,0x0000001b,0x0000001c,0x00000015,0x00050041,0x0000001e,
        0x0000001f,0x0000000d,0x0000001d,0x0004003d,0x0000000a,0x00000020,0x0000001f,0x00050057,
        0x00000007,0x00000021,0x0000001c,0x00000020,0x00050085,0x00000007,0x00000022,0x00000012,
        0x00000021,0x0008004f,0x00000023,0x0000002b,0x00000022,0x00000022,0x00000000,0x00000001,
        0x00000002,0x0007000c,0x00000023,0x0000002c,0x00000001,0x00000028,0x0000002b,0x0000002a,
        0x00050041,0x00000028,0x0000002d,0x00000026,0x00000027,0x0004003d,0x00000006,0x0000002e,
        0x0000002d,0x00060050,0x00000023,0x0000002f,0x0000002e,0x0000002e,0x0000002e,0x0007000c,
        0x00000023,0x00000030,0x00000001,0x0000001a,0x0000002c,0x0000002f,0x00050051,0x00000006,
        0x00000031,0x00000022,0x00000003,0x00050051,0x00000006,0x00000032,0x00000030,0x00000000,
        0x00050051,0x00000006,0x00000033,0x00000030,0x00000001,0x00050051,0x00000006,0x00000034,
        0x00000030,0x00000002,0x00070050,0x00000007,0x00000035,0x00000032,0x00000033,0x00000034,
        0x00000031,0x0003003e,0x00000009,0x00000035,0x000100fd,0x00010038
    };

    // 后端全局状态
    inline VkInstance g_VK_Instance = VK_NULL_HANDLE;
    inline VkPhysicalDevice g_VK_PhysicalDevice = VK_NULL_HANDLE;
    inline VkDevice g_VK_Device = VK_NULL_HANDLE;
    inline VkQueue g_VK_Queue = VK_NULL_HANDLE;
    inline uint32_t g_VK_QueueFamily = 0;
    inline VkRenderPass g_VK_RenderPass = VK_NULL_HANDLE;
    inline VkFormat g_VK_SwapchainFormat = VK_FORMAT_UNDEFINED;
    inline bool g_VK_IsLinearFramebuffer = false;

    inline VulkanFunctions g_VK_Fn{};
    inline VkDeviceSize g_VK_NonCoherentAtomSize = 64;
    inline uint32_t g_VK_NumFramesInFlight = 2;
    inline VulkanFrameContext g_VK_Frames[VK_MAX_FRAME_CONTEXTS]{};

    inline VkDescriptorPool g_VK_DescriptorPool = VK_NULL_HANDLE;
    inline VkDescriptorSetLayout g_VK_DescriptorSetLayoutTexture = VK_NULL_HANDLE;
    inline VkPipelineLayout g_VK_PipelineLayout = VK_NULL_HANDLE;
    inline VkPipeline g_VK_Pipeline = VK_NULL_HANDLE;
    inline VkShaderModule g_VK_ShaderModuleVert = VK_NULL_HANDLE;
    inline VkShaderModule g_VK_ShaderModuleFrag = VK_NULL_HANDLE;
    inline VkSampler g_VK_SamplerLinear = VK_NULL_HANDLE;

    // 回退同步上传命令池/缓冲区（仅当外部未在 RenderPass 前调用 Vulkan_RecordUploads 时使用）
    inline VkCommandPool g_VK_TexCommandPool = VK_NULL_HANDLE;
    inline VkCommandBuffer g_VK_TexCommandBuffer = VK_NULL_HANDLE;

    // 1x1 纯白纹理
    inline VkImage g_VK_WhiteImage = VK_NULL_HANDLE;
    inline VkDeviceMemory g_VK_WhiteMemory = VK_NULL_HANDLE;
    inline VkImageView g_VK_WhiteImageView = VK_NULL_HANDLE;
    inline VkDescriptorSet g_VK_WhiteDescriptorSet = VK_NULL_HANDLE;
    inline VkBuffer g_VK_WhiteUploadBuffer = VK_NULL_HANDLE;
    inline VkDeviceMemory g_VK_WhiteUploadMemory = VK_NULL_HANDLE;
    inline bool g_VK_WhiteTextureUploaded = false;
    inline const ShadowDrawData* g_VK_UploadedDrawData = nullptr;

    inline std::vector<std::unique_ptr<VulkanFontResource>> g_VK_FontPool;
    inline std::unordered_map<FontFileCacheKey, ShadowFont, FontFileCacheHasher> g_VK_FileFontCache;
    inline std::unordered_map<FontBufferCacheKey, ShadowFont, FontBufferCacheHasher> g_VK_BufferFontCache;

    inline std::vector<std::unique_ptr<VulkanTextureObject>> g_VK_TexturePool;
    inline std::unordered_map<std::wstring, ShadowTexture> g_VK_FileTextureCache;
    inline std::unordered_map<const void*, ShadowTexture> g_VK_BufferTextureCache;

#if !defined(VK_NO_PROTOTYPES)
    inline PFN_vkVoidFunction VK_DefaultLoader(const char* name, void* userData) {
        if (userData) {
            if (PFN_vkVoidFunction fn = ::vkGetDeviceProcAddr(static_cast<VkDevice>(userData), name)) {
                return fn;
            }
        }
        if (g_VK_Instance) {
            if (PFN_vkVoidFunction fn = ::vkGetInstanceProcAddr(g_VK_Instance, name)) {
                return fn;
            }
        }
        return ::vkGetInstanceProcAddr(VK_NULL_HANDLE, name);
    }
#endif

    inline bool VK_IsLinearFormat(VkFormat format) {
        switch (format) {
        case VK_FORMAT_R8G8B8A8_SRGB:
        case VK_FORMAT_B8G8R8A8_SRGB:
        case VK_FORMAT_A8B8G8R8_SRGB_PACK32:
        case VK_FORMAT_R16G16B16A16_SFLOAT:
        case VK_FORMAT_R32G32B32A32_SFLOAT:
            return true;
        default:
            return false;
        }
    }

    inline VkDeviceSize VK_AlignSize(VkDeviceSize size, VkDeviceSize alignment) {
        if (alignment == 0) return size;
        return (size + alignment - 1) & ~(alignment - 1);
    }

    inline uint32_t VK_FindMemoryType(VkMemoryPropertyFlags properties, uint32_t typeBits) {
        VkPhysicalDeviceMemoryProperties memProps{};
        g_VK_Fn.vkGetPhysicalDeviceMemoryProperties(g_VK_PhysicalDevice, &memProps);
        for (uint32_t i = 0; i < memProps.memoryTypeCount; ++i) {
            if ((typeBits & (1u << i)) && (memProps.memoryTypes[i].propertyFlags & properties) == properties) {
                return i;
            }
        }
        return UINT32_MAX;
    }

    inline bool VK_CreateBufferAndAlloc(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags memFlags, VkBuffer* outBuf, VkDeviceMemory* outMem) {
        VkBufferCreateInfo bufInfo{};
        bufInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        bufInfo.size = size;
        bufInfo.usage = usage;
        bufInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

        VkResult res = g_VK_Fn.vkCreateBuffer(g_VK_Device, &bufInfo, nullptr, outBuf);
        if (res != VK_SUCCESS) {
            VK_LogDebug("[ShadowVulkan] vkCreateBuffer failed: %d\n", static_cast<int>(res));
            return false;
        }

        VkMemoryRequirements req{};
        g_VK_Fn.vkGetBufferMemoryRequirements(g_VK_Device, *outBuf, &req);

        uint32_t memType = VK_FindMemoryType(memFlags, req.memoryTypeBits);
        if (memType == UINT32_MAX) {
            VK_LogDebug("[ShadowVulkan] VK_CreateBufferAndAlloc: VK_FindMemoryType failed (flags=0x%X, typeBits=0x%X)\n",
                static_cast<unsigned int>(memFlags), static_cast<unsigned int>(req.memoryTypeBits));
            g_VK_Fn.vkDestroyBuffer(g_VK_Device, *outBuf, nullptr);
            *outBuf = VK_NULL_HANDLE;
            return false;
        }

        VkMemoryAllocateInfo allocInfo{};
        allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        allocInfo.allocationSize = req.size;
        allocInfo.memoryTypeIndex = memType;

        res = g_VK_Fn.vkAllocateMemory(g_VK_Device, &allocInfo, nullptr, outMem);
        if (res != VK_SUCCESS) {
            VK_LogDebug("[ShadowVulkan] vkAllocateMemory(buffer) failed: %d\n", static_cast<int>(res));
            g_VK_Fn.vkDestroyBuffer(g_VK_Device, *outBuf, nullptr);
            *outBuf = VK_NULL_HANDLE;
            return false;
        }

        res = g_VK_Fn.vkBindBufferMemory(g_VK_Device, *outBuf, *outMem, 0);
        if (res != VK_SUCCESS) {
            VK_LogDebug("[ShadowVulkan] vkBindBufferMemory failed: %d\n", static_cast<int>(res));
            g_VK_Fn.vkFreeMemory(g_VK_Device, *outMem, nullptr);
            g_VK_Fn.vkDestroyBuffer(g_VK_Device, *outBuf, nullptr);
            *outMem = VK_NULL_HANDLE;
            *outBuf = VK_NULL_HANDLE;
            return false;
        }

        return true;
    }

    inline VkDescriptorSet VK_AllocateTextureDescriptorSet(VkImageView imageView) {
        if (!g_VK_DescriptorPool || !g_VK_DescriptorSetLayoutTexture || !g_VK_SamplerLinear || !imageView) {
            VK_LogDebug("[ShadowVulkan] VK_AllocateTextureDescriptorSet invalid state: pool=%p layout=%p sampler=%p view=%p\n",
                g_VK_DescriptorPool, g_VK_DescriptorSetLayoutTexture, g_VK_SamplerLinear, imageView);
            return VK_NULL_HANDLE;
        }

        VkDescriptorSetAllocateInfo allocInfo{};
        allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
        allocInfo.descriptorPool = g_VK_DescriptorPool;
        allocInfo.descriptorSetCount = 1;
        allocInfo.pSetLayouts = &g_VK_DescriptorSetLayoutTexture;

        VkDescriptorSet ds = VK_NULL_HANDLE;
        VkResult res = g_VK_Fn.vkAllocateDescriptorSets(g_VK_Device, &allocInfo, &ds);
        if (res != VK_SUCCESS) {
            VK_LogDebug("[ShadowVulkan] vkAllocateDescriptorSets(texture) failed: %d\n", static_cast<int>(res));
            return VK_NULL_HANDLE;
        }

        VkDescriptorImageInfo imgInfo{};
        imgInfo.sampler = g_VK_SamplerLinear;
        imgInfo.imageView = imageView;
        imgInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

        VkWriteDescriptorSet write{};
        write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        write.dstSet = ds;
        write.dstBinding = 0;
        write.descriptorCount = 1;
        write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        write.pImageInfo = &imgInfo;
        g_VK_Fn.vkUpdateDescriptorSets(g_VK_Device, 1, &write, 0, nullptr);

        return ds;
    }

    // 按比例缩放浮点 Color 的 Alpha 通道（用于抗锯齿边缘覆盖率衰减）
    inline Color VK_ScaleColorAlpha(Color col, float alphaScale) {
        Color out = col;
        out.a *= std::clamp(alphaScale, 0.0f, 1.0f);
        return out;
    }

    // UTF-8 解码为 UTF-32 Codepoint
    inline uint32_t VK_DecodeUTF8(const char*& text, const char* end) {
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

    // 按目标物理像素高度按需光栅化矢量字形
    inline const VulkanGlyph* VK_GetOrBakeGlyph(VulkanFontResource* font, uint32_t codepoint, int pixelHeight) {
        if (!font) return nullptr;
        if (pixelHeight < VK_MIN_TARGET_PIXEL_HEIGHT) {
            pixelHeight = VK_MIN_TARGET_PIXEL_HEIGHT;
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

        if (font->CurrentShelfX + glyphWidth + VK_ATLAS_PADDING >= font->AtlasWidth) {
            font->CurrentShelfY += font->CurrentShelfH + VK_ATLAS_PADDING;
            font->CurrentShelfX = VK_ATLAS_PADDING;
            font->CurrentShelfH = 0;
        }

        if (font->CurrentShelfY + glyphHeight + VK_ATLAS_PADDING >= font->AtlasHeight) {
            font->Glyphs.clear();
            std::fill(font->AtlasPixels.begin(), font->AtlasPixels.end(), static_cast<unsigned char>(0));
            font->CurrentShelfX = VK_ATLAS_PADDING;
            font->CurrentShelfY = VK_ATLAS_PADDING;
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

        font->CurrentShelfX += glyphWidth + VK_ATLAS_PADDING;
        if (glyphHeight > font->CurrentShelfH) {
            font->CurrentShelfH = glyphHeight;
        }

        VulkanGlyph glyph{};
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

    // 在 RenderPass 外部录制字体图集上传与布局屏障
    inline void VK_RecordFontAtlasUpload(VulkanFontResource* font, VkCommandBuffer cmdBuf, uint32_t frameSlot) {
        if (!font || !g_VK_Device || !cmdBuf) return;

        bool isInitialCreate = (font->AtlasImage == VK_NULL_HANDLE);
        if (!isInitialCreate && !font->AtlasDirty && font->CurrentLayout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) {
            return;
        }

        if (isInitialCreate) {
            VkImageCreateInfo imgInfo{};
            imgInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
            imgInfo.imageType = VK_IMAGE_TYPE_2D;
            imgInfo.format = VK_FORMAT_R8_UNORM;
            imgInfo.extent = { static_cast<uint32_t>(font->AtlasWidth), static_cast<uint32_t>(font->AtlasHeight), 1 };
            imgInfo.mipLevels = 1;
            imgInfo.arrayLayers = 1;
            imgInfo.samples = VK_SAMPLE_COUNT_1_BIT;
            imgInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
            imgInfo.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
            imgInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
            imgInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

            if (g_VK_Fn.vkCreateImage(g_VK_Device, &imgInfo, nullptr, &font->AtlasImage) != VK_SUCCESS) {
                return;
            }

            VkMemoryRequirements req{};
            g_VK_Fn.vkGetImageMemoryRequirements(g_VK_Device, font->AtlasImage, &req);
            uint32_t memType = VK_FindMemoryType(VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, req.memoryTypeBits);
            if (memType == UINT32_MAX) return;

            VkMemoryAllocateInfo allocInfo{};
            allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
            allocInfo.allocationSize = req.size;
            allocInfo.memoryTypeIndex = memType;
            if (g_VK_Fn.vkAllocateMemory(g_VK_Device, &allocInfo, nullptr, &font->AtlasMemory) != VK_SUCCESS) {
                return;
            }
            if (g_VK_Fn.vkBindImageMemory(g_VK_Device, font->AtlasImage, font->AtlasMemory, 0) != VK_SUCCESS) {
                return;
            }

            VkImageViewCreateInfo viewInfo{};
            viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
            viewInfo.image = font->AtlasImage;
            viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
            viewInfo.format = VK_FORMAT_R8_UNORM;
            viewInfo.components.r = VK_COMPONENT_SWIZZLE_ONE;
            viewInfo.components.g = VK_COMPONENT_SWIZZLE_ONE;
            viewInfo.components.b = VK_COMPONENT_SWIZZLE_ONE;
            viewInfo.components.a = VK_COMPONENT_SWIZZLE_R;
            viewInfo.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };

            if (g_VK_Fn.vkCreateImageView(g_VK_Device, &viewInfo, nullptr, &font->AtlasImageView) != VK_SUCCESS) {
                return;
            }

            font->DescriptorSet = VK_AllocateTextureDescriptorSet(font->AtlasImageView);
            font->CurrentLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        }
        else if (font->DescriptorSet == VK_NULL_HANDLE && font->AtlasImageView != VK_NULL_HANDLE) {
            font->DescriptorSet = VK_AllocateTextureDescriptorSet(font->AtlasImageView);
        }

        if (!font->UploadBuffers[frameSlot]) {
            VkDeviceSize stagingSize = VK_AlignSize(static_cast<VkDeviceSize>(font->AtlasWidth) * font->AtlasHeight, g_VK_NonCoherentAtomSize);
            if (!VK_CreateBufferAndAlloc(stagingSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT, &font->UploadBuffers[frameSlot], &font->UploadMemories[frameSlot])) {
                return;
            }
            g_VK_Fn.vkMapMemory(g_VK_Device, font->UploadMemories[frameSlot], 0, VK_WHOLE_SIZE, 0, &font->UploadMapped[frameSlot]);
        }

        bool needFullCopy = (font->CurrentLayout == VK_IMAGE_LAYOUT_UNDEFINED);
        int copyMinY = needFullCopy ? 0 : std::clamp(font->DirtyMinY, 0, font->AtlasHeight);
        int copyMaxY = needFullCopy ? font->AtlasHeight : std::clamp(font->DirtyMaxY, 0, font->AtlasHeight);

        VkPipelineStageFlags srcStage = (font->CurrentLayout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)
            ? VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT
            : VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;

        VkImageMemoryBarrier toDst{};
        toDst.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        toDst.srcAccessMask = (font->CurrentLayout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) ? VK_ACCESS_SHADER_READ_BIT : 0;
        toDst.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        toDst.oldLayout = font->CurrentLayout;
        toDst.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        toDst.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        toDst.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        toDst.image = font->AtlasImage;
        toDst.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
        g_VK_Fn.vkCmdPipelineBarrier(cmdBuf, srcStage, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1, &toDst);

        if (copyMaxY > copyMinY && font->UploadMapped[frameSlot]) {
            size_t offset = static_cast<size_t>(copyMinY) * font->AtlasWidth;
            size_t copyBytes = static_cast<size_t>(copyMaxY - copyMinY) * font->AtlasWidth;
            memcpy(static_cast<uint8_t*>(font->UploadMapped[frameSlot]) + offset, font->AtlasPixels.data() + offset, copyBytes);

            VkMappedMemoryRange range{};
            range.sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
            range.memory = font->UploadMemories[frameSlot];
            range.offset = 0;
            range.size = VK_WHOLE_SIZE;
            g_VK_Fn.vkFlushMappedMemoryRanges(g_VK_Device, 1, &range);

            VkBufferImageCopy region{};
            region.bufferOffset = offset;
            region.bufferRowLength = static_cast<uint32_t>(font->AtlasWidth);
            region.bufferImageHeight = static_cast<uint32_t>(copyMaxY - copyMinY);
            region.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
            region.imageOffset = { 0, copyMinY, 0 };
            region.imageExtent = { static_cast<uint32_t>(font->AtlasWidth), static_cast<uint32_t>(copyMaxY - copyMinY), 1 };
            g_VK_Fn.vkCmdCopyBufferToImage(cmdBuf, font->UploadBuffers[frameSlot], font->AtlasImage, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
        }

        VkImageMemoryBarrier toShader{};
        toShader.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        toShader.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        toShader.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
        toShader.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        toShader.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        toShader.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        toShader.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        toShader.image = font->AtlasImage;
        toShader.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
        g_VK_Fn.vkCmdPipelineBarrier(cmdBuf, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, nullptr, 0, nullptr, 1, &toShader);

        font->CurrentLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        font->DirtyMinY = font->AtlasHeight;
        font->DirtyMaxY = 0;
        font->AtlasDirty = false;
    }

    // 准确文本尺寸测量
    inline Vec2 VK_MeasureText(ShadowFont shadowFont, float fontScale, bool noSDF, std::string_view text) {
        if (!shadowFont.NativePtr || text.empty()) {
            return { 0.f, 0.f };
        }

        auto* font = static_cast<VulkanFontResource*>(shadowFont.NativePtr);
        const auto& style = Shadow::GetStyle();
        int targetPixelHeight = std::max(VK_MIN_TARGET_PIXEL_HEIGHT, static_cast<int>(std::round(font->BaseFontSize * fontScale * style.FontScaleDpi)));

        float scale = stbtt_ScaleForPixelHeight(&font->FontInfo, static_cast<float>(targetPixelHeight));
        float fontLineHeight = static_cast<float>(font->Ascent - font->Descent) * scale;
        if (fontLineHeight <= 0.0f) {
            fontLineHeight = static_cast<float>(targetPixelHeight);
        }

        float width = 0.0f;
        const char* p = text.data();
        const char* end = p + text.size();

        while (p < end) {
            uint32_t cp = VK_DecodeUTF8(p, end);
            if (cp == 0) break;
            const VulkanGlyph* g = VK_GetOrBakeGlyph(font, cp, targetPixelHeight);
            if (g) {
                width += g->xAdvance;
            }
        }

        return { width, fontLineHeight };
    }

    // 从内存装载纹理
    inline ShadowTexture VK_LoadTextureFromBuffer(const unsigned char* BufferData, size_t BufferSize) {
        if (!BufferData || BufferSize == 0 || !g_VK_Device) return ShadowTexture{};

        auto it = g_VK_BufferTextureCache.find(BufferData);
        if (it != g_VK_BufferTextureCache.end()) return it->second;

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

        auto texObj = std::make_unique<VulkanTextureObject>();
        texObj->Width = static_cast<uint32_t>(width);
        texObj->Height = static_cast<uint32_t>(height);

        VkImageCreateInfo imgInfo{};
        imgInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
        imgInfo.imageType = VK_IMAGE_TYPE_2D;
        imgInfo.format = VK_FORMAT_R8G8B8A8_UNORM;
        imgInfo.extent = { texObj->Width, texObj->Height, 1 };
        imgInfo.mipLevels = 1;
        imgInfo.arrayLayers = 1;
        imgInfo.samples = VK_SAMPLE_COUNT_1_BIT;
        imgInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
        imgInfo.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        imgInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        imgInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

        if (g_VK_Fn.vkCreateImage(g_VK_Device, &imgInfo, nullptr, &texObj->Image) != VK_SUCCESS) {
            free(image);
            return ShadowTexture{};
        }

        VkMemoryRequirements req{};
        g_VK_Fn.vkGetImageMemoryRequirements(g_VK_Device, texObj->Image, &req);
        uint32_t memType = VK_FindMemoryType(VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, req.memoryTypeBits);
        if (memType == UINT32_MAX) {
            g_VK_Fn.vkDestroyImage(g_VK_Device, texObj->Image, nullptr);
            free(image);
            return ShadowTexture{};
        }

        VkMemoryAllocateInfo allocInfo{};
        allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        allocInfo.allocationSize = req.size;
        allocInfo.memoryTypeIndex = memType;
        if (g_VK_Fn.vkAllocateMemory(g_VK_Device, &allocInfo, nullptr, &texObj->Memory) != VK_SUCCESS ||
            g_VK_Fn.vkBindImageMemory(g_VK_Device, texObj->Image, texObj->Memory, 0) != VK_SUCCESS) {
            if (texObj->Memory) g_VK_Fn.vkFreeMemory(g_VK_Device, texObj->Memory, nullptr);
            g_VK_Fn.vkDestroyImage(g_VK_Device, texObj->Image, nullptr);
            free(image);
            return ShadowTexture{};
        }

        VkImageViewCreateInfo viewInfo{};
        viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        viewInfo.image = texObj->Image;
        viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        viewInfo.format = VK_FORMAT_R8G8B8A8_UNORM;
        viewInfo.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
        if (g_VK_Fn.vkCreateImageView(g_VK_Device, &viewInfo, nullptr, &texObj->ImageView) != VK_SUCCESS) {
            g_VK_Fn.vkFreeMemory(g_VK_Device, texObj->Memory, nullptr);
            g_VK_Fn.vkDestroyImage(g_VK_Device, texObj->Image, nullptr);
            free(image);
            return ShadowTexture{};
        }

        VkDeviceSize imageBytes = static_cast<VkDeviceSize>(width) * height * VK_RGBA_BYTES_PER_PIXEL;
        VkDeviceSize stagingSize = VK_AlignSize(imageBytes, g_VK_NonCoherentAtomSize);
        if (!VK_CreateBufferAndAlloc(stagingSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT, &texObj->UploadBuffer, &texObj->UploadMemory)) {
            g_VK_Fn.vkDestroyImageView(g_VK_Device, texObj->ImageView, nullptr);
            g_VK_Fn.vkFreeMemory(g_VK_Device, texObj->Memory, nullptr);
            g_VK_Fn.vkDestroyImage(g_VK_Device, texObj->Image, nullptr);
            free(image);
            return ShadowTexture{};
        }

        void* mapped = nullptr;
        if (g_VK_Fn.vkMapMemory(g_VK_Device, texObj->UploadMemory, 0, VK_WHOLE_SIZE, 0, &mapped) == VK_SUCCESS) {
            memcpy(mapped, image, static_cast<size_t>(imageBytes));
            VkMappedMemoryRange range{};
            range.sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
            range.memory = texObj->UploadMemory;
            range.offset = 0;
            range.size = VK_WHOLE_SIZE;
            g_VK_Fn.vkFlushMappedMemoryRanges(g_VK_Device, 1, &range);
            g_VK_Fn.vkUnmapMemory(g_VK_Device, texObj->UploadMemory);
        }
        free(image);

        texObj->DescriptorSet = VK_AllocateTextureDescriptorSet(texObj->ImageView);
        texObj->NeedsUpload = true;

        ShadowTexture tex{ texObj.get() };
        g_VK_BufferTextureCache[BufferData] = tex;
        g_VK_TexturePool.push_back(std::move(texObj));
        return tex;
    }

    // 从文件装载纹理
    inline ShadowTexture VK_LoadTextureFromFile(const wchar_t* FilePath) {
        if (!FilePath || !g_VK_Device) return ShadowTexture{};

        auto it = g_VK_FileTextureCache.find(FilePath);
        if (it != g_VK_FileTextureCache.end()) return it->second;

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

        ShadowTexture tex = VK_LoadTextureFromBuffer(buffer.data(), buffer.size());
        if (tex) {
            g_VK_FileTextureCache[FilePath] = tex;
        }
        return tex;
    }

    // 从内存装载字体
    inline ShadowFont VK_LoadFontFromBuffer(const unsigned char* BufferData, size_t BufferSize, int32_t FontSize = DEFAULT_FONT_SIZE) {
        if (!BufferData || BufferSize == 0) return ShadowFont{};

        const auto& style = Shadow::GetStyle();
        int targetFontSize = (FontSize >= MIN_VALID_FONT_SIZE) ? FontSize : static_cast<int>(style.FallbackFontSize);
        if (targetFontSize <= 0) targetFontSize = VK_DEFAULT_FALLBACK_FONT_SIZE;

        FontBufferCacheKey key{ BufferData, targetFontSize };
        auto it = g_VK_BufferFontCache.find(key);
        if (it != g_VK_BufferFontCache.end()) return it->second;

        auto fontRes = std::make_unique<VulkanFontResource>();
        fontRes->FontBuffer.assign(BufferData, BufferData + BufferSize);

        int fontOffset = stbtt_GetFontOffsetForIndex(fontRes->FontBuffer.data(), 0);
        if (fontOffset < 0) fontOffset = 0;

        if (!stbtt_InitFont(&fontRes->FontInfo, fontRes->FontBuffer.data(), fontOffset)) {
            return ShadowFont{};
        }

        fontRes->BaseFontSize = targetFontSize;
        stbtt_GetFontVMetrics(&fontRes->FontInfo, &fontRes->Ascent, &fontRes->Descent, &fontRes->LineGap);

        fontRes->AtlasPixels.assign(static_cast<size_t>(fontRes->AtlasWidth * fontRes->AtlasHeight), 0);

        for (uint32_t c = 32; c <= 126; ++c) {
            VK_GetOrBakeGlyph(fontRes.get(), c, targetFontSize);
        }

        ShadowFont shadowFont{ fontRes.get() };
        g_VK_BufferFontCache[key] = shadowFont;
        g_VK_FontPool.push_back(std::move(fontRes));
        return shadowFont;
    }

    // 从文件装载字体
    inline ShadowFont VK_LoadFontFromFile(const wchar_t* FilePath, int32_t FontSize = DEFAULT_FONT_SIZE) {
        if (!FilePath) return ShadowFont{};

        const auto& style = Shadow::GetStyle();
        int targetFontSize = (FontSize >= MIN_VALID_FONT_SIZE) ? FontSize : static_cast<int>(style.FallbackFontSize);
        if (targetFontSize <= 0) targetFontSize = VK_DEFAULT_FALLBACK_FONT_SIZE;

        FontFileCacheKey key{ FilePath, targetFontSize };
        auto it = g_VK_FileFontCache.find(key);
        if (it != g_VK_FileFontCache.end()) return it->second;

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

        auto fontRes = std::make_unique<VulkanFontResource>();
        fontRes->FontBuffer = std::move(buffer);

        int fontOffset = stbtt_GetFontOffsetForIndex(fontRes->FontBuffer.data(), 0);
        if (fontOffset < 0) fontOffset = 0;

        if (!stbtt_InitFont(&fontRes->FontInfo, fontRes->FontBuffer.data(), fontOffset)) {
            return ShadowFont{};
        }

        fontRes->BaseFontSize = targetFontSize;
        stbtt_GetFontVMetrics(&fontRes->FontInfo, &fontRes->Ascent, &fontRes->Descent, &fontRes->LineGap);

        fontRes->AtlasPixels.assign(static_cast<size_t>(fontRes->AtlasWidth * fontRes->AtlasHeight), 0);

        for (uint32_t c = 32; c <= 126; ++c) {
            VK_GetOrBakeGlyph(fontRes.get(), c, targetFontSize);
        }

        ShadowFont shadowFont{ fontRes.get() };
        g_VK_FileFontCache[key] = shadowFont;
        g_VK_FontPool.push_back(std::move(fontRes));
        return shadowFont;
    }

    inline void VK_RegisterBackendCallbacks() {
        if (GuiContext* ctx = Shadow::GetCurrentContext()) {
            ctx->TextSizeFn = &VK_MeasureText;
            ctx->LoadTextureFromBufferCallback = &VK_LoadTextureFromBuffer;
            ctx->LoadTextureFromFileCallback = &VK_LoadTextureFromFile;
            ctx->LoadFontFromFileCallback = &VK_LoadFontFromFile;
            ctx->LoadFontFromBufferCallback = &VK_LoadFontFromBuffer;
            ctx->BackendSupportsTextPixelClipping = true;
        }
    }

    inline bool VK_CreateGraphicsPipeline(VkRenderPass renderPass, VkFormat swapchainFormat) {
        if (!g_VK_Device || !renderPass || !g_VK_PipelineLayout || !g_VK_ShaderModuleVert || !g_VK_ShaderModuleFrag) {
            VK_LogDebug("[ShadowVulkan] VK_CreateGraphicsPipeline invalid state: dev=%p rp=%p layout=%p vert=%p frag=%p\n",
                g_VK_Device, renderPass, g_VK_PipelineLayout, g_VK_ShaderModuleVert, g_VK_ShaderModuleFrag);
            return false;
        }

        if (g_VK_Pipeline) {
            g_VK_Fn.vkDestroyPipeline(g_VK_Device, g_VK_Pipeline, nullptr);
            g_VK_Pipeline = VK_NULL_HANDLE;
        }

        g_VK_RenderPass = renderPass;
        g_VK_SwapchainFormat = swapchainFormat;
        g_VK_IsLinearFramebuffer = VK_IsLinearFormat(swapchainFormat);

        VkPipelineShaderStageCreateInfo stages[2]{};
        stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
        stages[0].module = g_VK_ShaderModuleVert;
        stages[0].pName = "main";
        stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
        stages[1].module = g_VK_ShaderModuleFrag;
        stages[1].pName = "main";

        VkVertexInputBindingDescription bindingDesc{};
        bindingDesc.binding = 0;
        bindingDesc.stride = sizeof(VulkanVertex);
        bindingDesc.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

        VkVertexInputAttributeDescription attrDesc[3]{};
        attrDesc[0].location = 0;
        attrDesc[0].binding = 0;
        attrDesc[0].format = VK_FORMAT_R32G32_SFLOAT;
        attrDesc[0].offset = offsetof(VulkanVertex, pos);
        attrDesc[1].location = 1;
        attrDesc[1].binding = 0;
        attrDesc[1].format = VK_FORMAT_R32G32_SFLOAT;
        attrDesc[1].offset = offsetof(VulkanVertex, uv);
        attrDesc[2].location = 2;
        attrDesc[2].binding = 0;
        attrDesc[2].format = VK_FORMAT_R32G32B32A32_SFLOAT;
        attrDesc[2].offset = offsetof(VulkanVertex, col);

        VkPipelineVertexInputStateCreateInfo vertexInput{};
        vertexInput.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
        vertexInput.vertexBindingDescriptionCount = 1;
        vertexInput.pVertexBindingDescriptions = &bindingDesc;
        vertexInput.vertexAttributeDescriptionCount = 3;
        vertexInput.pVertexAttributeDescriptions = attrDesc;

        VkPipelineInputAssemblyStateCreateInfo ia{};
        ia.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
        ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

        VkPipelineViewportStateCreateInfo viewport{};
        viewport.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
        viewport.viewportCount = 1;
        viewport.scissorCount = 1;

        VkPipelineRasterizationStateCreateInfo raster{};
        raster.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
        raster.polygonMode = VK_POLYGON_MODE_FILL;
        raster.cullMode = VK_CULL_MODE_NONE;
        raster.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
        raster.lineWidth = 1.0f;

        VkPipelineMultisampleStateCreateInfo ms{};
        ms.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
        ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

        VkPipelineColorBlendAttachmentState colorAttachment{};
        colorAttachment.blendEnable = VK_TRUE;
        colorAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
        colorAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        colorAttachment.colorBlendOp = VK_BLEND_OP_ADD;
        colorAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        colorAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        colorAttachment.alphaBlendOp = VK_BLEND_OP_ADD;
        colorAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

        VkPipelineDepthStencilStateCreateInfo depth{};
        depth.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;

        VkPipelineColorBlendStateCreateInfo blend{};
        blend.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
        blend.attachmentCount = 1;
        blend.pAttachments = &colorAttachment;

        VkDynamicState dynStates[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
        VkPipelineDynamicStateCreateInfo dynInfo{};
        dynInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
        dynInfo.dynamicStateCount = 2;
        dynInfo.pDynamicStates = dynStates;

        VkGraphicsPipelineCreateInfo pipelineInfo{};
        pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
        pipelineInfo.stageCount = 2;
        pipelineInfo.pStages = stages;
        pipelineInfo.pVertexInputState = &vertexInput;
        pipelineInfo.pInputAssemblyState = &ia;
        pipelineInfo.pViewportState = &viewport;
        pipelineInfo.pRasterizationState = &raster;
        pipelineInfo.pMultisampleState = &ms;
        pipelineInfo.pDepthStencilState = &depth;
        pipelineInfo.pColorBlendState = &blend;
        pipelineInfo.pDynamicState = &dynInfo;
        pipelineInfo.layout = g_VK_PipelineLayout;
        pipelineInfo.renderPass = renderPass;
        pipelineInfo.subpass = 0;

        VkResult res = g_VK_Fn.vkCreateGraphicsPipelines(g_VK_Device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &g_VK_Pipeline);
        if (res != VK_SUCCESS) {
            VkPhysicalDeviceProperties props{};
            if (g_VK_Fn.vkGetPhysicalDeviceProperties && g_VK_PhysicalDevice) {
                g_VK_Fn.vkGetPhysicalDeviceProperties(g_VK_PhysicalDevice, &props);
            }
            VK_LogDebug("[ShadowVulkan] vkCreateGraphicsPipelines failed: %d | gpu=%s (vendor=0x%X dev=0x%X) | rp=%p layout=%p vert=%p frag=%p fmt=%d\n",
                static_cast<int>(res),
                props.deviceName,
                static_cast<unsigned int>(props.vendorID),
                static_cast<unsigned int>(props.deviceID),
                renderPass,
                g_VK_PipelineLayout,
                g_VK_ShaderModuleVert,
                g_VK_ShaderModuleFrag,
                static_cast<int>(swapchainFormat));
            return false;
        }
        return true;
    }

    // 创建管线与设备对象
    inline bool VK_CreateDeviceObjects() {
        if (!g_VK_Device || !g_VK_PhysicalDevice) {
            VK_LogDebug("[ShadowVulkan] VK_CreateDeviceObjects invalid device=%p pd=%p\n", g_VK_Device, g_VK_PhysicalDevice);
            return false;
        }

        VkPhysicalDeviceProperties props{};
        g_VK_Fn.vkGetPhysicalDeviceProperties(g_VK_PhysicalDevice, &props);
        g_VK_NonCoherentAtomSize = std::max<VkDeviceSize>(props.limits.nonCoherentAtomSize, 1);

        // 1. 创建描述符池
        VkDescriptorPoolSize poolSizes[] = {
            { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_DESCRIPTOR_POOL_CAPACITY },
        };
        VkDescriptorPoolCreateInfo poolInfo{};
        poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
        poolInfo.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
        poolInfo.maxSets = VK_DESCRIPTOR_POOL_CAPACITY;
        poolInfo.poolSizeCount = 1;
        poolInfo.pPoolSizes = poolSizes;
        VkResult res = g_VK_Fn.vkCreateDescriptorPool(g_VK_Device, &poolInfo, nullptr, &g_VK_DescriptorPool);
        if (res != VK_SUCCESS) {
            VK_LogDebug("[ShadowVulkan] vkCreateDescriptorPool failed: %d\n", static_cast<int>(res));
            return false;
        }

        // 2. 创建描述符集布局 (set=0: COMBINED_IMAGE_SAMPLER)
        {
            VkDescriptorSetLayoutBinding binding{};
            binding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
            binding.descriptorCount = 1;
            binding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

            VkDescriptorSetLayoutCreateInfo info{};
            info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
            info.bindingCount = 1;
            info.pBindings = &binding;
            res = g_VK_Fn.vkCreateDescriptorSetLayout(g_VK_Device, &info, nullptr, &g_VK_DescriptorSetLayoutTexture);
            if (res != VK_SUCCESS) {
                VK_LogDebug("[ShadowVulkan] vkCreateDescriptorSetLayout(texture) failed: %d\n", static_cast<int>(res));
                return false;
            }
        }

        // 3. 创建线性采样器
        {
            VkSamplerCreateInfo samplerInfo{};
            samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
            samplerInfo.magFilter = VK_FILTER_LINEAR;
            samplerInfo.minFilter = VK_FILTER_LINEAR;
            samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
            samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
            samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
            samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
            samplerInfo.minLod = -1000.0f;
            samplerInfo.maxLod = 1000.0f;
            samplerInfo.maxAnisotropy = 1.0f;
            res = g_VK_Fn.vkCreateSampler(g_VK_Device, &samplerInfo, nullptr, &g_VK_SamplerLinear);
            if (res != VK_SUCCESS) {
                VK_LogDebug("[ShadowVulkan] vkCreateSampler failed: %d\n", static_cast<int>(res));
                return false;
            }
        }

        // 4. 创建管线布局 (PushConstant 20 bytes: uScale[2], uTranslate[2], uInvGamma[1])
        {
            VkPushConstantRange pushRange{};
            pushRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
            pushRange.offset = 0;
            pushRange.size = sizeof(float) * 5;

            VkPipelineLayoutCreateInfo layoutInfo{};
            layoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
            layoutInfo.setLayoutCount = 1;
            layoutInfo.pSetLayouts = &g_VK_DescriptorSetLayoutTexture;
            layoutInfo.pushConstantRangeCount = 1;
            layoutInfo.pPushConstantRanges = &pushRange;
            res = g_VK_Fn.vkCreatePipelineLayout(g_VK_Device, &layoutInfo, nullptr, &g_VK_PipelineLayout);
            if (res != VK_SUCCESS) {
                VK_LogDebug("[ShadowVulkan] vkCreatePipelineLayout failed: %d\n", static_cast<int>(res));
                return false;
            }
        }

        // 5. 创建着色器模块
        {
            VkShaderModuleCreateInfo vertInfo{};
            vertInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
            vertInfo.codeSize = sizeof(g_VK_VertShaderSPV);
            vertInfo.pCode = g_VK_VertShaderSPV;
            res = g_VK_Fn.vkCreateShaderModule(g_VK_Device, &vertInfo, nullptr, &g_VK_ShaderModuleVert);
            if (res != VK_SUCCESS) {
                VK_LogDebug("[ShadowVulkan] vkCreateShaderModule(vert) failed: %d\n", static_cast<int>(res));
                return false;
            }

            VkShaderModuleCreateInfo fragInfo{};
            fragInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
            fragInfo.codeSize = sizeof(g_VK_FragShaderSPV);
            fragInfo.pCode = g_VK_FragShaderSPV;
            res = g_VK_Fn.vkCreateShaderModule(g_VK_Device, &fragInfo, nullptr, &g_VK_ShaderModuleFrag);
            if (res != VK_SUCCESS) {
                VK_LogDebug("[ShadowVulkan] vkCreateShaderModule(frag) failed: %d\n", static_cast<int>(res));
                return false;
            }
        }

        // 6. 创建图形管线
        if (g_VK_RenderPass != VK_NULL_HANDLE) {
            if (!VK_CreateGraphicsPipeline(g_VK_RenderPass, g_VK_SwapchainFormat)) {
                return false;
            }
        }

        // 7. 创建 1x1 纯白纹理及上传缓冲
        {
            VkImageCreateInfo imgInfo{};
            imgInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
            imgInfo.imageType = VK_IMAGE_TYPE_2D;
            imgInfo.format = VK_FORMAT_R8G8B8A8_UNORM;
            imgInfo.extent = { 1, 1, 1 };
            imgInfo.mipLevels = 1;
            imgInfo.arrayLayers = 1;
            imgInfo.samples = VK_SAMPLE_COUNT_1_BIT;
            imgInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
            imgInfo.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
            imgInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
            imgInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
            res = g_VK_Fn.vkCreateImage(g_VK_Device, &imgInfo, nullptr, &g_VK_WhiteImage);
            if (res != VK_SUCCESS) {
                VK_LogDebug("[ShadowVulkan] vkCreateImage(white) failed: %d\n", static_cast<int>(res));
                return false;
            }

            VkMemoryRequirements req{};
            g_VK_Fn.vkGetImageMemoryRequirements(g_VK_Device, g_VK_WhiteImage, &req);
            uint32_t memType = VK_FindMemoryType(VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, req.memoryTypeBits);
            if (memType == UINT32_MAX) {
                VK_LogDebug("[ShadowVulkan] VK_FindMemoryType(white image) failed: typeBits=0x%X\n",
                    static_cast<unsigned int>(req.memoryTypeBits));
                return false;
            }

            VkMemoryAllocateInfo allocInfo{};
            allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
            allocInfo.allocationSize = req.size;
            allocInfo.memoryTypeIndex = memType;
            res = g_VK_Fn.vkAllocateMemory(g_VK_Device, &allocInfo, nullptr, &g_VK_WhiteMemory);
            if (res != VK_SUCCESS) {
                VK_LogDebug("[ShadowVulkan] vkAllocateMemory(white) failed: %d\n", static_cast<int>(res));
                return false;
            }
            res = g_VK_Fn.vkBindImageMemory(g_VK_Device, g_VK_WhiteImage, g_VK_WhiteMemory, 0);
            if (res != VK_SUCCESS) {
                VK_LogDebug("[ShadowVulkan] vkBindImageMemory(white) failed: %d\n", static_cast<int>(res));
                return false;
            }

            VkImageViewCreateInfo viewInfo{};
            viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
            viewInfo.image = g_VK_WhiteImage;
            viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
            viewInfo.format = VK_FORMAT_R8G8B8A8_UNORM;
            viewInfo.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
            res = g_VK_Fn.vkCreateImageView(g_VK_Device, &viewInfo, nullptr, &g_VK_WhiteImageView);
            if (res != VK_SUCCESS) {
                VK_LogDebug("[ShadowVulkan] vkCreateImageView(white) failed: %d\n", static_cast<int>(res));
                return false;
            }

            g_VK_WhiteDescriptorSet = VK_AllocateTextureDescriptorSet(g_VK_WhiteImageView);
            if (!g_VK_WhiteDescriptorSet) return false;

            VkDeviceSize stagingSize = VK_AlignSize(sizeof(uint32_t), g_VK_NonCoherentAtomSize);
            if (!VK_CreateBufferAndAlloc(stagingSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT, &g_VK_WhiteUploadBuffer, &g_VK_WhiteUploadMemory)) {
                return false;
            }

            void* mapped = nullptr;
            if (g_VK_Fn.vkMapMemory(g_VK_Device, g_VK_WhiteUploadMemory, 0, VK_WHOLE_SIZE, 0, &mapped) == VK_SUCCESS) {
                uint32_t whitePixel = 0xFFFFFFFF;
                memcpy(mapped, &whitePixel, sizeof(uint32_t));
                VkMappedMemoryRange range{};
                range.sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
                range.memory = g_VK_WhiteUploadMemory;
                range.offset = 0;
                range.size = VK_WHOLE_SIZE;
                g_VK_Fn.vkFlushMappedMemoryRanges(g_VK_Device, 1, &range);
                g_VK_Fn.vkUnmapMemory(g_VK_Device, g_VK_WhiteUploadMemory);
            }
            g_VK_WhiteTextureUploaded = false;
        }

        // 8. 创建回退用上传命令池/缓冲区
        {
            VkCommandPoolCreateInfo cpInfo{};
            cpInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
            cpInfo.queueFamilyIndex = g_VK_QueueFamily;
            res = g_VK_Fn.vkCreateCommandPool(g_VK_Device, &cpInfo, nullptr, &g_VK_TexCommandPool);
            if (res != VK_SUCCESS) {
                VK_LogDebug("[ShadowVulkan] vkCreateCommandPool(tex) failed: %d\n", static_cast<int>(res));
                return false;
            }

            VkCommandBufferAllocateInfo cbInfo{};
            cbInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
            cbInfo.commandPool = g_VK_TexCommandPool;
            cbInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
            cbInfo.commandBufferCount = 1;
            res = g_VK_Fn.vkAllocateCommandBuffers(g_VK_Device, &cbInfo, &g_VK_TexCommandBuffer);
            if (res != VK_SUCCESS) {
                VK_LogDebug("[ShadowVulkan] vkAllocateCommandBuffers(tex) failed: %d\n", static_cast<int>(res));
                return false;
            }
        }

        return true;
    }

    inline void VK_DestroyFontDeviceObjects(VulkanFontResource* f) {
        if (!f || !g_VK_Device) return;
        for (uint32_t i = 0; i < VK_MAX_FRAME_CONTEXTS; ++i) {
            if (f->UploadBuffers[i]) {
                if (f->UploadMapped[i]) {
                    g_VK_Fn.vkUnmapMemory(g_VK_Device, f->UploadMemories[i]);
                    f->UploadMapped[i] = nullptr;
                }
                g_VK_Fn.vkDestroyBuffer(g_VK_Device, f->UploadBuffers[i], nullptr);
                f->UploadBuffers[i] = VK_NULL_HANDLE;
            }
            if (f->UploadMemories[i]) {
                g_VK_Fn.vkFreeMemory(g_VK_Device, f->UploadMemories[i], nullptr);
                f->UploadMemories[i] = VK_NULL_HANDLE;
            }
        }
        if (f->AtlasImageView) { g_VK_Fn.vkDestroyImageView(g_VK_Device, f->AtlasImageView, nullptr); f->AtlasImageView = VK_NULL_HANDLE; }
        if (f->AtlasImage) { g_VK_Fn.vkDestroyImage(g_VK_Device, f->AtlasImage, nullptr); f->AtlasImage = VK_NULL_HANDLE; }
        if (f->AtlasMemory) { g_VK_Fn.vkFreeMemory(g_VK_Device, f->AtlasMemory, nullptr); f->AtlasMemory = VK_NULL_HANDLE; }
        f->DescriptorSet = VK_NULL_HANDLE;
        f->CurrentLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        f->AtlasDirty = true;
    }

    inline void VK_DestroyTextureObject(VulkanTextureObject* tex) {
        if (!tex || !g_VK_Device) return;
        if (tex->UploadBuffer) { g_VK_Fn.vkDestroyBuffer(g_VK_Device, tex->UploadBuffer, nullptr); tex->UploadBuffer = VK_NULL_HANDLE; }
        if (tex->UploadMemory) { g_VK_Fn.vkFreeMemory(g_VK_Device, tex->UploadMemory, nullptr); tex->UploadMemory = VK_NULL_HANDLE; }
        if (tex->ImageView) { g_VK_Fn.vkDestroyImageView(g_VK_Device, tex->ImageView, nullptr); tex->ImageView = VK_NULL_HANDLE; }
        if (tex->Image) { g_VK_Fn.vkDestroyImage(g_VK_Device, tex->Image, nullptr); tex->Image = VK_NULL_HANDLE; }
        if (tex->Memory) { g_VK_Fn.vkFreeMemory(g_VK_Device, tex->Memory, nullptr); tex->Memory = VK_NULL_HANDLE; }
        tex->DescriptorSet = VK_NULL_HANDLE;
    }

    inline void Vulkan_InvalidateDeviceObjects() {
        if (!g_VK_Device) return;

        g_VK_UploadedDrawData = nullptr;

        if (g_VK_TexCommandBuffer) {
            g_VK_Fn.vkFreeCommandBuffers(g_VK_Device, g_VK_TexCommandPool, 1, &g_VK_TexCommandBuffer);
            g_VK_TexCommandBuffer = VK_NULL_HANDLE;
        }
        if (g_VK_TexCommandPool) {
            g_VK_Fn.vkDestroyCommandPool(g_VK_Device, g_VK_TexCommandPool, nullptr);
            g_VK_TexCommandPool = VK_NULL_HANDLE;
        }

        if (g_VK_WhiteUploadBuffer) { g_VK_Fn.vkDestroyBuffer(g_VK_Device, g_VK_WhiteUploadBuffer, nullptr); g_VK_WhiteUploadBuffer = VK_NULL_HANDLE; }
        if (g_VK_WhiteUploadMemory) { g_VK_Fn.vkFreeMemory(g_VK_Device, g_VK_WhiteUploadMemory, nullptr); g_VK_WhiteUploadMemory = VK_NULL_HANDLE; }
        if (g_VK_WhiteImageView) { g_VK_Fn.vkDestroyImageView(g_VK_Device, g_VK_WhiteImageView, nullptr); g_VK_WhiteImageView = VK_NULL_HANDLE; }
        if (g_VK_WhiteImage) { g_VK_Fn.vkDestroyImage(g_VK_Device, g_VK_WhiteImage, nullptr); g_VK_WhiteImage = VK_NULL_HANDLE; }
        if (g_VK_WhiteMemory) { g_VK_Fn.vkFreeMemory(g_VK_Device, g_VK_WhiteMemory, nullptr); g_VK_WhiteMemory = VK_NULL_HANDLE; }
        g_VK_WhiteDescriptorSet = VK_NULL_HANDLE;
        g_VK_WhiteTextureUploaded = false;

        for (uint32_t i = 0; i < VK_MAX_FRAME_CONTEXTS; ++i) {
            auto& fc = g_VK_Frames[i];
            if (fc.VertexBuffer) {
                if (fc.VertexMappedData) {
                    g_VK_Fn.vkUnmapMemory(g_VK_Device, fc.VertexMemory);
                    fc.VertexMappedData = nullptr;
                }
                g_VK_Fn.vkDestroyBuffer(g_VK_Device, fc.VertexBuffer, nullptr);
                fc.VertexBuffer = VK_NULL_HANDLE;
            }
            if (fc.VertexMemory) {
                g_VK_Fn.vkFreeMemory(g_VK_Device, fc.VertexMemory, nullptr);
                fc.VertexMemory = VK_NULL_HANDLE;
            }
            if (fc.IndexBuffer) {
                if (fc.IndexMappedData) {
                    g_VK_Fn.vkUnmapMemory(g_VK_Device, fc.IndexMemory);
                    fc.IndexMappedData = nullptr;
                }
                g_VK_Fn.vkDestroyBuffer(g_VK_Device, fc.IndexBuffer, nullptr);
                fc.IndexBuffer = VK_NULL_HANDLE;
            }
            if (fc.IndexMemory) {
                g_VK_Fn.vkFreeMemory(g_VK_Device, fc.IndexMemory, nullptr);
                fc.IndexMemory = VK_NULL_HANDLE;
            }
        }

        for (auto& f : g_VK_FontPool) {
            VK_DestroyFontDeviceObjects(f.get());
        }

        for (auto& tex : g_VK_TexturePool) {
            VK_DestroyTextureObject(tex.get());
        }
        g_VK_TexturePool.clear();
        g_VK_FileTextureCache.clear();
        g_VK_BufferTextureCache.clear();

        if (g_VK_Pipeline) { g_VK_Fn.vkDestroyPipeline(g_VK_Device, g_VK_Pipeline, nullptr); g_VK_Pipeline = VK_NULL_HANDLE; }
        if (g_VK_PipelineLayout) { g_VK_Fn.vkDestroyPipelineLayout(g_VK_Device, g_VK_PipelineLayout, nullptr); g_VK_PipelineLayout = VK_NULL_HANDLE; }
        if (g_VK_ShaderModuleVert) { g_VK_Fn.vkDestroyShaderModule(g_VK_Device, g_VK_ShaderModuleVert, nullptr); g_VK_ShaderModuleVert = VK_NULL_HANDLE; }
        if (g_VK_ShaderModuleFrag) { g_VK_Fn.vkDestroyShaderModule(g_VK_Device, g_VK_ShaderModuleFrag, nullptr); g_VK_ShaderModuleFrag = VK_NULL_HANDLE; }
        if (g_VK_SamplerLinear) { g_VK_Fn.vkDestroySampler(g_VK_Device, g_VK_SamplerLinear, nullptr); g_VK_SamplerLinear = VK_NULL_HANDLE; }
        if (g_VK_DescriptorSetLayoutTexture) { g_VK_Fn.vkDestroyDescriptorSetLayout(g_VK_Device, g_VK_DescriptorSetLayoutTexture, nullptr); g_VK_DescriptorSetLayoutTexture = VK_NULL_HANDLE; }
        if (g_VK_DescriptorPool) { g_VK_Fn.vkDestroyDescriptorPool(g_VK_Device, g_VK_DescriptorPool, nullptr); g_VK_DescriptorPool = VK_NULL_HANDLE; }
    }

    inline bool Vulkan_Init(
        VkInstance instance,
        VkPhysicalDevice physicalDevice,
        VkDevice device,
        VkQueue queue,
        uint32_t queueFamily,
        VkRenderPass renderPass,
        uint32_t numFramesInFlight,
        VkFormat swapchainFormat,
        VulkanLoaderFn customLoader,
        void* customLoaderUserData = nullptr)
    {
        if (!customLoader) {
            return false;
        }

        g_VK_Instance = instance;
        g_VK_PhysicalDevice = physicalDevice;
        g_VK_Device = device;
        g_VK_Queue = queue;
        g_VK_QueueFamily = queueFamily;
        g_VK_RenderPass = renderPass;
        g_VK_SwapchainFormat = swapchainFormat;
        g_VK_IsLinearFramebuffer = VK_IsLinearFormat(swapchainFormat);
        g_VK_NumFramesInFlight = std::clamp(numFramesInFlight, 1u, VK_MAX_FRAME_CONTEXTS);

        if (!g_VK_Fn.Load(customLoader, customLoaderUserData)) {
            return false;
        }

        VK_RegisterBackendCallbacks();
        if (!VK_CreateDeviceObjects()) {
            Vulkan_InvalidateDeviceObjects();
            return false;
        }
        return true;
    }

#if !defined(VK_NO_PROTOTYPES)
    inline bool Vulkan_Init(
        VkInstance instance,
        VkPhysicalDevice physicalDevice,
        VkDevice device,
        VkQueue queue,
        uint32_t queueFamily,
        VkRenderPass renderPass,
        uint32_t numFramesInFlight,
        VkFormat swapchainFormat = VK_FORMAT_B8G8R8A8_UNORM)
    {
        return Vulkan_Init(
            instance,
            physicalDevice,
            device,
            queue,
            queueFamily,
            renderPass,
            numFramesInFlight,
            swapchainFormat,
            &VK_DefaultLoader,
            device
        );
    }
#endif

    inline bool Vulkan_SetRenderPass(VkRenderPass renderPass, VkFormat swapchainFormat) {
        return VK_CreateGraphicsPipeline(renderPass, swapchainFormat);
    }

    inline void Vulkan_Shutdown() {
        Vulkan_InvalidateDeviceObjects();
        g_VK_FontPool.clear();
        g_VK_FileFontCache.clear();
        g_VK_BufferFontCache.clear();
        if (GuiContext* ctx = Shadow::GetCurrentContext()) {
            ctx->DefaultFont = ShadowFont{};
        }
        g_VK_Device = VK_NULL_HANDLE;
        g_VK_PhysicalDevice = VK_NULL_HANDLE;
        g_VK_Instance = VK_NULL_HANDLE;
        g_VK_Queue = VK_NULL_HANDLE;
        g_VK_RenderPass = VK_NULL_HANDLE;
    }

    inline void Vulkan_NewFrame() {
        g_VK_UploadedDrawData = nullptr;

        if (!g_VK_PipelineLayout && g_VK_Device) {
            VK_CreateDeviceObjects();
        }

        VK_RegisterBackendCallbacks();

        ShadowIO& io = Shadow::GetIO();
        io.BackendRenderer = BackendRenderer::Vulkan;

        if (GuiContext* ctx = Shadow::GetCurrentContext(); ctx && !ctx->DefaultFont) {
            ctx->DefaultFont = VK_LoadFontFromFile(L"C:\\Windows\\Fonts\\msyh.ttc", VK_DEFAULT_FALLBACK_FONT_SIZE);
            if (!ctx->DefaultFont) {
                ctx->DefaultFont = VK_LoadFontFromFile(L"C:\\Windows\\Fonts\\simhei.ttf", VK_DEFAULT_FALLBACK_FONT_SIZE);
            }
            if (!ctx->DefaultFont) {
                ctx->DefaultFont = VK_LoadFontFromFile(L"C:\\Windows\\Fonts\\arial.ttf", VK_DEFAULT_FALLBACK_FONT_SIZE);
            }
        }
    }

    struct VulkanTextGlyphQuad {
        float x0, y0, x1, y1;
        Vec2 uv0, uv1;
    };

    // 几何生成与批次合并构建器
    struct VulkanMeshBuilder {
        std::vector<VulkanVertex> Vertices;
        std::vector<uint32_t> Indices;
        std::vector<VulkanDrawBatch> Batches;
        std::vector<Vec2> TempPoints;
        std::vector<Vec2> TempStrokePoints;
        std::vector<Color> TempStrokeColors;
        std::vector<Vec2> TempTangents;
        std::vector<Vec2> TempNormals;
        std::vector<VulkanTextGlyphQuad> TempTextQuads;

        void Clear() {
            Vertices.clear();
            Indices.clear();
            Batches.clear();
        }

        void EnsureBatch(VkDescriptorSet descriptorSet, const VkRect2D& scissor, float gamma) {
            if (!Batches.empty()) {
                auto& last = Batches.back();
                if (last.descriptorSet == descriptorSet &&
                    last.scissorRect.offset.x == scissor.offset.x &&
                    last.scissorRect.offset.y == scissor.offset.y &&
                    last.scissorRect.extent.width == scissor.extent.width &&
                    last.scissorRect.extent.height == scissor.extent.height &&
                    std::abs(last.gamma - gamma) < VK_MIN_GAMMA_DIFF) {
                    return;
                }
            }
            VulkanDrawBatch newBatch{};
            newBatch.startIndex = static_cast<uint32_t>(Indices.size());
            newBatch.indexCount = 0;
            newBatch.descriptorSet = descriptorSet;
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
                if (dx * dx + dy * dy > VK_AA_GEOM_EPSILON_SQ) {
                    points[writeIdx++] = points[i];
                }
            }
            points.resize(writeIdx);
            while (points.size() > 1) {
                float dx = points.back().x - points.front().x;
                float dy = points.back().y - points.front().y;
                if (dx * dx + dy * dy <= VK_AA_GEOM_EPSILON_SQ) {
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
            if (len <= VK_AA_GEOM_EPSILON) return;

            float tx = dx / len;
            float ty = dy / len;
            float nx = -ty;
            float ny = tx;

            float capInset = std::min(VK_AA_HALF_FRINGE_SIZE, len * VK_AA_LINE_CAP_MIN_RATIO);
            float capOutset = VK_AA_FRINGE_SIZE - capInset;
            Vec2 p0In{ p0.x + tx * capInset, p0.y + ty * capInset };
            Vec2 p1In{ p1.x - tx * capInset, p1.y - ty * capInset };
            Vec2 p0Out{ p0.x - tx * capOutset, p0.y - ty * capOutset };
            Vec2 p1Out{ p1.x + tx * capOutset, p1.y + ty * capOutset };

            Color fringeCol = col;
            fringeCol.a = 0.0f;

            if (thickness < VK_AA_FRINGE_SIZE) {
                Color coreCol = VK_ScaleColorAlpha(col, thickness / VK_AA_FRINGE_SIZE);
                float halfOuter = VK_AA_FRINGE_SIZE;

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

            float halfInner = (thickness - VK_AA_FRINGE_SIZE) * VK_THICKNESS_HALF_RATIO;
            float halfOuter = halfInner + VK_AA_FRINGE_SIZE;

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
                if (dx * dx + dy * dy > VK_AA_GEOM_EPSILON_SQ) {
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
                    if (dx * dx + dy * dy <= VK_AA_GEOM_EPSILON_SQ) {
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
                if (len > VK_AA_GEOM_EPSILON) {
                    TempTangents[i] = { dx / len, dy / len };
                    TempNormals[i] = { dy / len, -dx / len };
                }
                else {
                    TempTangents[i] = { 1.f, 0.f };
                    TempNormals[i] = { 0.f, -1.f };
                }
            }

            uint32_t baseIdx = static_cast<uint32_t>(Vertices.size());

            if (thickness < VK_AA_FRINGE_SIZE) {
                float alphaScale = thickness / VK_AA_FRINGE_SIZE;
                float halfOuter = VK_AA_FRINGE_SIZE;

                for (size_t i = 0; i < count; ++i) {
                    Color vCol = colors ? TempStrokeColors[i] : col;
                    Color coreCol = VK_ScaleColorAlpha(vCol, alphaScale);
                    Color fringeCol = vCol;
                    fringeCol.a = 0.0f;

                    if (!closed && i == 0) {
                        float capInset = std::min(VK_AA_HALF_FRINGE_SIZE, segLen0 * 0.25f);
                        float capOutset = VK_AA_FRINGE_SIZE - capInset;
                        Vec2 pIn{ TempStrokePoints[0].x + TempTangents[0].x * capInset, TempStrokePoints[0].y + TempTangents[0].y * capInset };
                        Vec2 pOut{ TempStrokePoints[0].x - TempTangents[0].x * capOutset, TempStrokePoints[0].y - TempTangents[0].y * capOutset };

                        AddVertex({ pOut.x + TempNormals[0].x * halfOuter, pOut.y + TempNormals[0].y * halfOuter }, { 0.f, 0.f }, fringeCol);
                        AddVertex(pIn, { 0.f, 0.f }, coreCol);
                        AddVertex({ pOut.x - TempNormals[0].x * halfOuter, pOut.y - TempNormals[0].y * halfOuter }, { 0.f, 0.f }, fringeCol);
                        AddTriangleIndices(baseIdx + 0, baseIdx + 1, baseIdx + 2);
                    }
                    else if (!closed && i + 1 == count) {
                        size_t lastSeg = segCount - 1;
                        float capInset = std::min(VK_AA_HALF_FRINGE_SIZE, segLenLast * 0.25f);
                        float capOutset = VK_AA_FRINGE_SIZE - capInset;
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
                        if (nlen > VK_AA_GEOM_EPSILON) {
                            nx /= nlen;
                            ny /= nlen;
                        }
                        else {
                            nx = TempNormals[curr].x;
                            ny = TempNormals[curr].y;
                        }

                        float dot = nx * TempNormals[curr].x + ny * TempNormals[curr].y;
                        float miter = (dot > VK_MITER_MIN_DOT_THRESHOLD) ? std::min(1.0f / dot, VK_MITER_MAX_LIMIT) : VK_MITER_MAX_LIMIT;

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

            float halfInner = (thickness - VK_AA_FRINGE_SIZE) * VK_THICKNESS_HALF_RATIO;
            float halfOuter = halfInner + VK_AA_FRINGE_SIZE;

            for (size_t i = 0; i < count; ++i) {
                Color vCol = colors ? TempStrokeColors[i] : col;
                Color fringeCol = vCol;
                fringeCol.a = 0.0f;

                if (!closed && i == 0) {
                    float capInset = std::min(VK_AA_HALF_FRINGE_SIZE, segLen0 * 0.25f);
                    float capOutset = VK_AA_FRINGE_SIZE - capInset;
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
                    float capInset = std::min(VK_AA_HALF_FRINGE_SIZE, segLenLast * 0.25f);
                    float capOutset = VK_AA_FRINGE_SIZE - capInset;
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
                    if (nlen > VK_AA_GEOM_EPSILON) {
                        nx /= nlen;
                        ny /= nlen;
                    }
                    else {
                        nx = TempNormals[curr].x;
                        ny = TempNormals[curr].y;
                    }

                    float dot = nx * TempNormals[curr].x + ny * TempNormals[curr].y;
                    float miter = (dot > VK_MITER_MIN_DOT_THRESHOLD) ? std::min(1.0f / dot, VK_MITER_MAX_LIMIT) : VK_MITER_MAX_LIMIT;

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
            if (count < 3 || minHalfExtent <= VK_AA_GEOM_EPSILON) return;

            TempNormals.resize(count);
            for (size_t i = 0; i < count; ++i) {
                size_t next = (i + 1 == count) ? 0 : (i + 1);
                float dx = points[next].x - points[i].x;
                float dy = points[next].y - points[i].y;
                float len = std::sqrt(dx * dx + dy * dy);
                if (len > VK_AA_GEOM_EPSILON) {
                    TempNormals[i] = { dy / len, -dx / len };
                }
                else {
                    TempNormals[i] = { 0.f, 0.f };
                }
            }

            float innerInset = std::min(VK_AA_HALF_FRINGE_SIZE, minHalfExtent * VK_AA_TRIANGLE_MIN_INRADIUS_RATIO);
            float outerOutset = VK_AA_FRINGE_SIZE - innerInset;
            float alphaScale = std::clamp(minHalfExtent / VK_AA_HALF_FRINGE_SIZE, 0.0f, 1.0f);
            Color coreCol = (alphaScale < 1.0f) ? VK_ScaleColorAlpha(col, alphaScale) : col;
            Color fringeCol = col;
            fringeCol.a = 0.0f;

            uint32_t baseIdx = static_cast<uint32_t>(Vertices.size());
            for (size_t i = 0; i < count; ++i) {
                size_t prev = (i == 0) ? (count - 1) : (i - 1);
                float nx = TempNormals[prev].x + TempNormals[i].x;
                float ny = TempNormals[prev].y + TempNormals[i].y;
                float nlen = std::sqrt(nx * nx + ny * ny);
                if (nlen > VK_AA_GEOM_EPSILON) {
                    nx /= nlen;
                    ny /= nlen;
                }
                else {
                    nx = TempNormals[i].x;
                    ny = TempNormals[i].y;
                }

                float dot = nx * TempNormals[i].x + ny * TempNormals[i].y;
                float miter = (dot > VK_MITER_MIN_DOT_THRESHOLD) ? std::min(1.0f / dot, VK_MITER_MAX_LIMIT) : VK_MITER_MAX_LIMIT;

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
            if (minHalf <= VK_AA_GEOM_EPSILON) return;
            BuildConvexPolyFilledAA(TempPoints, col, minHalf);
        }

        void BuildConcavePolyFilledAA(const std::vector<Vec2>& points, Color col) {
            if (points.size() < 3) return;
            TempPoints.assign(points.begin(), points.end());
            float minHalfExtent = PreparePolygonAndCalcHalfExtent(TempPoints);
            size_t count = TempPoints.size();
            if (count < 3 || minHalfExtent <= VK_AA_GEOM_EPSILON) return;

            TempNormals.resize(count);
            for (size_t i = 0; i < count; ++i) {
                size_t next = (i + 1 == count) ? 0 : (i + 1);
                float dx = TempPoints[next].x - TempPoints[i].x;
                float dy = TempPoints[next].y - TempPoints[i].y;
                float len = std::sqrt(dx * dx + dy * dy);
                TempNormals[i] = (len > VK_AA_GEOM_EPSILON) ? Vec2{ dy / len, -dx / len } : Vec2{ 0.f, 0.f };
            }

            float innerInset = std::min(VK_AA_HALF_FRINGE_SIZE, minHalfExtent * VK_AA_TRIANGLE_MIN_INRADIUS_RATIO);
            float outerOutset = VK_AA_FRINGE_SIZE - innerInset;
            float alphaScale = std::clamp(minHalfExtent / VK_AA_HALF_FRINGE_SIZE, 0.0f, 1.0f);
            Color coreCol = (alphaScale < 1.0f) ? VK_ScaleColorAlpha(col, alphaScale) : col;
            Color fringeCol = col;
            fringeCol.a = 0.0f;

            std::vector<Vec2> innerPts(count);
            std::vector<Vec2> outerPts(count);
            for (size_t i = 0; i < count; ++i) {
                size_t prev = (i == 0) ? (count - 1) : (i - 1);
                float nx = TempNormals[prev].x + TempNormals[i].x;
                float ny = TempNormals[prev].y + TempNormals[i].y;
                float nlen = std::sqrt(nx * nx + ny * ny);
                if (nlen > VK_AA_GEOM_EPSILON) {
                    nx /= nlen;
                    ny /= nlen;
                }
                else {
                    nx = TempNormals[i].x;
                    ny = TempNormals[i].y;
                }
                float dot = nx * TempNormals[i].x + ny * TempNormals[i].y;
                float miter = (dot > VK_MITER_MIN_DOT_THRESHOLD) ? std::min(1.0f / dot, VK_MITER_MAX_LIMIT) : VK_MITER_MAX_LIMIT;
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
            TempPoints.reserve((VK_CORNER_ROUNDING_SEGMENTS + 1) * 4);

            auto AppendCorner = [&](Vec2 center, float radius, float startAngle, float endAngle, Vec2 sharpCorner) {
                if (radius <= 0.0f) {
                    TempPoints.push_back(sharpCorner);
                    return;
                }
                int segs = VK_CORNER_ROUNDING_SEGMENTS;
                for (int i = 0; i <= segs; ++i) {
                    float t = static_cast<float>(i) / static_cast<float>(segs);
                    float a = startAngle + t * (endAngle - startAngle);
                    TempPoints.push_back({ center.x + radius * std::cos(a), center.y - radius * std::sin(a) });
                }
                };

            AppendCorner({ pos.x + r_tl, pos.y + r_tl }, r_tl, VK_MATH_PI, VK_MATH_PI * 0.5f, pos);
            AppendCorner({ pos.x + size.x - r_tr, pos.y + r_tr }, r_tr, VK_MATH_PI * 0.5f, 0.0f, { pos.x + size.x, pos.y });
            AppendCorner({ pos.x + size.x - r_br, pos.y + size.y - r_br }, r_br, 0.0f, -VK_MATH_PI * 0.5f, { pos.x + size.x, pos.y + size.y });
            AppendCorner({ pos.x + r_bl, pos.y + size.y - r_bl }, r_bl, -VK_MATH_PI * 0.5f, -VK_MATH_PI, { pos.x, pos.y + size.y });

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
            TempPoints.reserve((VK_CORNER_ROUNDING_SEGMENTS + 1) * 4);

            auto AppendCorner = [&](Vec2 center, float radius, float startAngle, float endAngle, Vec2 sharpCorner) {
                if (radius <= 0.0f) {
                    TempPoints.push_back(sharpCorner);
                    return;
                }
                int segs = VK_CORNER_ROUNDING_SEGMENTS;
                for (int i = 0; i <= segs; ++i) {
                    float t = static_cast<float>(i) / static_cast<float>(segs);
                    float a = startAngle + t * (endAngle - startAngle);
                    TempPoints.push_back({ center.x + radius * std::cos(a), center.y - radius * std::sin(a) });
                }
                };

            AppendCorner({ pos.x + r_tl, pos.y + r_tl }, r_tl, VK_MATH_PI, VK_MATH_PI * 0.5f, pos);
            AppendCorner({ pos.x + size.x - r_tr, pos.y + r_tr }, r_tr, VK_MATH_PI * 0.5f, 0.0f, { pos.x + size.x, pos.y });
            AppendCorner({ pos.x + size.x - r_br, pos.y + size.y - r_br }, r_br, 0.0f, -VK_MATH_PI * 0.5f, { pos.x + size.x, pos.y + size.y });
            AppendCorner({ pos.x + r_bl, pos.y + size.y - r_bl }, r_bl, -VK_MATH_PI * 0.5f, -VK_MATH_PI, { pos.x, pos.y + size.y });

            DeduplicateClosedPoints(TempPoints);
            BuildConvexPolyFilledAA(TempPoints, col, std::min(size.x, size.y) * VK_THICKNESS_HALF_RATIO);
        }

        void BuildTriangleFilled(Vec2 p1, Vec2 p2, Vec2 p3, Color col) {
            Vec2 e0{ p2.x - p1.x, p2.y - p1.y };
            Vec2 e1{ p3.x - p2.x, p3.y - p2.y };
            Vec2 e2{ p1.x - p3.x, p1.y - p3.y };

            float len0 = std::sqrt(e0.x * e0.x + e0.y * e0.y);
            float len1 = std::sqrt(e1.x * e1.x + e1.y * e1.y);
            float len2 = std::sqrt(e2.x * e2.x + e2.y * e2.y);
            if (len0 <= VK_AA_GEOM_EPSILON || len1 <= VK_AA_GEOM_EPSILON || len2 <= VK_AA_GEOM_EPSILON) return;

            float cross = e0.x * e1.y - e0.y * e1.x;
            float area2 = std::abs(cross);
            float perimeter = len0 + len1 + len2;
            if (area2 <= VK_AA_GEOM_EPSILON || perimeter <= VK_AA_GEOM_EPSILON) return;

            float inradius = area2 / perimeter;
            float innerInset = std::min(VK_AA_HALF_FRINGE_SIZE, inradius * VK_AA_TRIANGLE_MIN_INRADIUS_RATIO);
            float outerOutset = VK_AA_FRINGE_SIZE - innerInset;
            float alphaScale = std::clamp(inradius / VK_AA_HALF_FRINGE_SIZE, 0.0f, 1.0f);
            Color coreCol = (alphaScale < 1.0f) ? VK_ScaleColorAlpha(col, alphaScale) : col;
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
                if (nlen > VK_AA_GEOM_EPSILON) {
                    nx /= nlen;
                    ny /= nlen;
                }
                else {
                    nx = edgeNormals[i].x;
                    ny = edgeNormals[i].y;
                }
                float dot = nx * edgeNormals[i].x + ny * edgeNormals[i].y;
                float miter = (dot > VK_MITER_MIN_DOT_THRESHOLD) ? std::min(1.0f / dot, VK_MITER_MAX_LIMIT) : VK_MITER_MAX_LIMIT;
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
                static_cast<int>(std::ceil((2.0f * VK_MATH_PI * radius) / VK_CIRCLE_PIXELS_PER_SEGMENT)),
                VK_CIRCLE_MIN_SEGMENTS,
                VK_CIRCLE_MAX_SEGMENTS
            );

            Color fringeCol = col;
            fringeCol.a = 0.0f;

            if (radius <= VK_AA_HALF_FRINGE_SIZE) {
                Color coreCol = VK_ScaleColorAlpha(col, radius / VK_AA_HALF_FRINGE_SIZE);
                float rOuter = radius + VK_AA_HALF_FRINGE_SIZE;

                uint32_t centerIdx = static_cast<uint32_t>(Vertices.size());
                AddVertex(center, { 0.5f, 0.5f }, coreCol);

                for (int i = 0; i < segs; ++i) {
                    float a = (static_cast<float>(i) / static_cast<float>(segs)) * 2.0f * VK_MATH_PI;
                    AddVertex({ center.x + rOuter * std::cos(a), center.y + rOuter * std::sin(a) }, { 0.5f, 0.5f }, fringeCol);
                }

                for (int i = 0; i < segs; ++i) {
                    int next = (i + 1 == segs) ? 0 : (i + 1);
                    AddTriangleIndices(centerIdx, centerIdx + 1 + static_cast<uint32_t>(i), centerIdx + 1 + static_cast<uint32_t>(next));
                }
                return;
            }

            float rInner = radius - VK_AA_HALF_FRINGE_SIZE;
            float rOuter = radius + VK_AA_HALF_FRINGE_SIZE;

            uint32_t centerIdx = static_cast<uint32_t>(Vertices.size());
            AddVertex(center, { 0.5f, 0.5f }, col);
            uint32_t ringBase = centerIdx + 1;

            for (int i = 0; i < segs; ++i) {
                float a = (static_cast<float>(i) / static_cast<float>(segs)) * 2.0f * VK_MATH_PI;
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

    inline VulkanMeshBuilder g_VK_MeshBuilder;

    // 在 RenderPass 开始前调用：预光栅化所需字形并无阻塞录制所有资源上传与屏障
    inline void Vulkan_RecordUploads(const ShadowDrawData* drawData, VkCommandBuffer cmdBuf, uint32_t frameIndex) {
        if (!drawData || !drawData->Valid || !cmdBuf || !g_VK_Device) return;
        if (drawData->DisplaySize.x <= 0.f || drawData->DisplaySize.y <= 0.f) return;

        uint32_t currentFrame = frameIndex % g_VK_NumFramesInFlight;

        // 1. 1x1 纯白纹理首帧上传
        if (!g_VK_WhiteTextureUploaded && g_VK_WhiteImage && g_VK_WhiteUploadBuffer) {
            VkImageMemoryBarrier toDst{};
            toDst.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
            toDst.srcAccessMask = 0;
            toDst.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
            toDst.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
            toDst.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
            toDst.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            toDst.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            toDst.image = g_VK_WhiteImage;
            toDst.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
            g_VK_Fn.vkCmdPipelineBarrier(cmdBuf, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1, &toDst);

            VkBufferImageCopy region{};
            region.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
            region.imageExtent = { 1, 1, 1 };
            g_VK_Fn.vkCmdCopyBufferToImage(cmdBuf, g_VK_WhiteUploadBuffer, g_VK_WhiteImage, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);

            VkImageMemoryBarrier toShader{};
            toShader.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
            toShader.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
            toShader.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
            toShader.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
            toShader.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            toShader.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            toShader.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            toShader.image = g_VK_WhiteImage;
            toShader.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
            g_VK_Fn.vkCmdPipelineBarrier(cmdBuf, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, nullptr, 0, nullptr, 1, &toShader);

            g_VK_WhiteTextureUploaded = true;
        }

        // 2. 外部自定义纹理上传 & 过期 Staging Buffer 延迟释放
        for (auto& tex : g_VK_TexturePool) {
            if (tex->NeedsUpload && tex->Image && tex->UploadBuffer) {
                VkImageMemoryBarrier toDst{};
                toDst.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
                toDst.srcAccessMask = 0;
                toDst.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
                toDst.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
                toDst.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
                toDst.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
                toDst.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
                toDst.image = tex->Image;
                toDst.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
                g_VK_Fn.vkCmdPipelineBarrier(cmdBuf, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1, &toDst);

                VkBufferImageCopy region{};
                region.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
                region.imageExtent = { tex->Width, tex->Height, 1 };
                g_VK_Fn.vkCmdCopyBufferToImage(cmdBuf, tex->UploadBuffer, tex->Image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);

                VkImageMemoryBarrier toShader{};
                toShader.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
                toShader.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
                toShader.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
                toShader.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
                toShader.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
                toShader.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
                toShader.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
                toShader.image = tex->Image;
                toShader.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
                g_VK_Fn.vkCmdPipelineBarrier(cmdBuf, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, nullptr, 0, nullptr, 1, &toShader);

                tex->NeedsUpload = false;
                tex->UploadCleanupCountdown = g_VK_NumFramesInFlight + 1;
            }
            else if (tex->UploadCleanupCountdown > 0) {
                tex->UploadCleanupCountdown--;
                if (tex->UploadCleanupCountdown == 0) {
                    if (tex->UploadBuffer) { g_VK_Fn.vkDestroyBuffer(g_VK_Device, tex->UploadBuffer, nullptr); tex->UploadBuffer = VK_NULL_HANDLE; }
                    if (tex->UploadMemory) { g_VK_Fn.vkFreeMemory(g_VK_Device, tex->UploadMemory, nullptr); tex->UploadMemory = VK_NULL_HANDLE; }
                }
            }
        }

        // 3. 预扫描文本命令并按需光栅化字符
        const auto& globalStyle = Shadow::GetStyle();
        for (const ShadowDrawList* cmdListPtr : drawData->CmdLists) {
            if (!cmdListPtr) continue;
            for (const auto& cmd : cmdListPtr->CmdBuffer) {
                if (cmd.type == ShadowDrawCmdType::Text && cmd.font.NativePtr && !cmd.text.empty()) {
                    auto* font = static_cast<VulkanFontResource*>(cmd.font.NativePtr);
                    int targetPixelHeight = std::max(VK_MIN_TARGET_PIXEL_HEIGHT, static_cast<int>(std::round(font->BaseFontSize * cmd.fontScale * globalStyle.FontScaleDpi)));

                    const char* p = cmd.text.data();
                    const char* end = p + cmd.text.size();
                    while (p < end) {
                        uint32_t cp = VK_DecodeUTF8(p, end);
                        if (cp == 0) break;
                        VK_GetOrBakeGlyph(font, cp, targetPixelHeight);
                    }
                }
            }
        }

        // 4. 提交所有脏字体图集上传命令
        for (auto& font : g_VK_FontPool) {
            if (font->AtlasDirty || font->AtlasImage == VK_NULL_HANDLE || font->CurrentLayout == VK_IMAGE_LAYOUT_UNDEFINED) {
                VK_RecordFontAtlasUpload(font.get(), cmdBuf, currentFrame);
            }
        }

        g_VK_UploadedDrawData = drawData;
    }

    // 回退辅助：若外部未提前调用 Vulkan_RecordUploads，则在独立命令缓冲中完成上传
    inline void VK_FlushPendingUploadsFallback(const ShadowDrawData* drawData, uint32_t frameSlot) {
        bool hasPending = (!g_VK_WhiteTextureUploaded && g_VK_WhiteImage && g_VK_WhiteUploadBuffer);
        if (!hasPending) {
            for (const auto& tex : g_VK_TexturePool) {
                if (tex->NeedsUpload) { hasPending = true; break; }
            }
        }
        if (!hasPending) {
            for (const auto& font : g_VK_FontPool) {
                if (font->AtlasDirty || font->AtlasImage == VK_NULL_HANDLE || font->CurrentLayout == VK_IMAGE_LAYOUT_UNDEFINED) {
                    hasPending = true;
                    break;
                }
            }
        }

        if (!hasPending || !g_VK_TexCommandPool || !g_VK_TexCommandBuffer || !g_VK_Queue) {
            return;
        }

        g_VK_Fn.vkResetCommandPool(g_VK_Device, g_VK_TexCommandPool, 0);
        VkCommandBufferBeginInfo beginInfo{};
        beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        if (g_VK_Fn.vkBeginCommandBuffer(g_VK_TexCommandBuffer, &beginInfo) != VK_SUCCESS) {
            return;
        }

        Vulkan_RecordUploads(drawData, g_VK_TexCommandBuffer, frameSlot);

        g_VK_Fn.vkEndCommandBuffer(g_VK_TexCommandBuffer);
        VkSubmitInfo submitInfo{};
        submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submitInfo.commandBufferCount = 1;
        submitInfo.pCommandBuffers = &g_VK_TexCommandBuffer;
        if (g_VK_Fn.vkQueueSubmit(g_VK_Queue, 1, &submitInfo, VK_NULL_HANDLE) == VK_SUCCESS) {
            g_VK_Fn.vkQueueWaitIdle(g_VK_Queue);
        }
    }

    // 在 RenderPass 内部调用：收集图元、上传顶点/索引缓冲并提交批量 DrawIndexed
    inline void Vulkan_RenderDrawData(const ShadowDrawData* drawData, VkCommandBuffer cmdBuf, uint32_t frameIndex) {
        if (!drawData || !drawData->Valid || !cmdBuf || !g_VK_Device || !g_VK_Pipeline) return;
        if (drawData->DisplaySize.x <= 0.f || drawData->DisplaySize.y <= 0.f) return;

        uint32_t currentFrame = frameIndex % g_VK_NumFramesInFlight;
        const auto& globalStyle = Shadow::GetStyle();

        // 若调用方未在 RenderPass 外部提前调用 Vulkan_RecordUploads，此处通过回退路径补齐烘焙与上传
        bool uploadsAlreadyRecorded = (g_VK_UploadedDrawData == drawData);
        g_VK_UploadedDrawData = nullptr;
        if (!uploadsAlreadyRecorded) {
            for (const ShadowDrawList* cmdListPtr : drawData->CmdLists) {
                if (!cmdListPtr) continue;
                for (const auto& cmd : cmdListPtr->CmdBuffer) {
                    if (cmd.type == ShadowDrawCmdType::Text && cmd.font.NativePtr && !cmd.text.empty()) {
                        auto* font = static_cast<VulkanFontResource*>(cmd.font.NativePtr);
                        int targetPixelHeight = std::max(VK_MIN_TARGET_PIXEL_HEIGHT, static_cast<int>(std::round(font->BaseFontSize * cmd.fontScale * globalStyle.FontScaleDpi)));

                        const char* p = cmd.text.data();
                        const char* end = p + cmd.text.size();
                        while (p < end) {
                            uint32_t cp = VK_DecodeUTF8(p, end);
                            if (cp == 0) break;
                            VK_GetOrBakeGlyph(font, cp, targetPixelHeight);
                        }
                    }
                }
            }
            VK_FlushPendingUploadsFallback(drawData, currentFrame);
        }

        // 收集图元并合并批次
        g_VK_MeshBuilder.Clear();

        for (const ShadowDrawList* cmdListPtr : drawData->CmdLists) {
            if (!cmdListPtr) continue;
            for (const auto& cmd : cmdListPtr->CmdBuffer) {
                int32_t sLeft = 0;
                int32_t sTop = 0;
                int32_t sRight = static_cast<int32_t>(drawData->DisplaySize.x);
                int32_t sBottom = static_cast<int32_t>(drawData->DisplaySize.y);
                if (cmd.clippingEnabled) {
                    sLeft = std::max<int32_t>(0, static_cast<int32_t>(cmd.clipMin.x));
                    sTop = std::max<int32_t>(0, static_cast<int32_t>(cmd.clipMin.y));
                    sRight = std::min<int32_t>(static_cast<int32_t>(drawData->DisplaySize.x), static_cast<int32_t>(cmd.clipMax.x));
                    sBottom = std::min<int32_t>(static_cast<int32_t>(drawData->DisplaySize.y), static_cast<int32_t>(cmd.clipMax.y));
                    if (sRight <= sLeft || sBottom <= sTop) continue;
                }
                VkRect2D scissor{
                    { sLeft, sTop },
                    { static_cast<uint32_t>(sRight - sLeft), static_cast<uint32_t>(sBottom - sTop) }
                };

                VkDescriptorSet texDS = g_VK_WhiteDescriptorSet;
                if (cmd.texture.NativePtr) {
                    auto* pTexObj = static_cast<VulkanTextureObject*>(cmd.texture.NativePtr);
                    if (pTexObj->DescriptorSet) {
                        texDS = pTexObj->DescriptorSet;
                    }
                }

                switch (cmd.type) {
                case ShadowDrawCmdType::Line:
                    g_VK_MeshBuilder.EnsureBatch(texDS, scissor, cmd.gamma);
                    g_VK_MeshBuilder.BuildThickLine(cmd.pos, cmd.size, cmd.color, cmd.thickness);
                    break;
                case ShadowDrawCmdType::Rect:
                    g_VK_MeshBuilder.EnsureBatch(texDS, scissor, cmd.gamma);
                    g_VK_MeshBuilder.BuildRect(cmd.pos, cmd.size, cmd.color, cmd.thickness, cmd.rounding, cmd.flags);
                    break;
                case ShadowDrawCmdType::RectFilled:
                    g_VK_MeshBuilder.EnsureBatch(texDS, scissor, cmd.gamma);
                    g_VK_MeshBuilder.BuildRectFilled(cmd.pos, cmd.size, cmd.color, cmd.rounding, cmd.flags);
                    break;
                case ShadowDrawCmdType::Texture: {
                    g_VK_MeshBuilder.EnsureBatch(texDS, scissor, cmd.gamma);
                    uint32_t idx = static_cast<uint32_t>(g_VK_MeshBuilder.Vertices.size());
                    g_VK_MeshBuilder.AddVertex(cmd.pos, { VK_TEXTURE_DEFAULT_UV_MIN, VK_TEXTURE_DEFAULT_UV_MIN }, cmd.color);
                    g_VK_MeshBuilder.AddVertex({ cmd.pos.x + cmd.size.x, cmd.pos.y }, { VK_TEXTURE_DEFAULT_UV_MAX, VK_TEXTURE_DEFAULT_UV_MIN }, cmd.color);
                    g_VK_MeshBuilder.AddVertex({ cmd.pos.x + cmd.size.x, cmd.pos.y + cmd.size.y }, { VK_TEXTURE_DEFAULT_UV_MAX, VK_TEXTURE_DEFAULT_UV_MAX }, cmd.color);
                    g_VK_MeshBuilder.AddVertex({ cmd.pos.x, cmd.pos.y + cmd.size.y }, { VK_TEXTURE_DEFAULT_UV_MIN, VK_TEXTURE_DEFAULT_UV_MAX }, cmd.color);
                    g_VK_MeshBuilder.AddTriangleIndices(idx, idx + 1, idx + 2);
                    g_VK_MeshBuilder.AddTriangleIndices(idx, idx + 2, idx + 3);
                    break;
                }
                case ShadowDrawCmdType::CircleFilled:
                    g_VK_MeshBuilder.EnsureBatch(texDS, scissor, cmd.gamma);
                    g_VK_MeshBuilder.BuildCircleFilled(cmd.pos, cmd.size.x, cmd.color);
                    break;
                case ShadowDrawCmdType::Triangle:
                    g_VK_MeshBuilder.EnsureBatch(texDS, scissor, cmd.gamma);
                    g_VK_MeshBuilder.TempPoints.clear();
                    g_VK_MeshBuilder.TempPoints.push_back(cmd.p1);
                    g_VK_MeshBuilder.TempPoints.push_back(cmd.p2);
                    g_VK_MeshBuilder.TempPoints.push_back(cmd.p3);
                    g_VK_MeshBuilder.BuildPolylineStroke(g_VK_MeshBuilder.TempPoints, cmd.color, cmd.thickness);
                    break;
                case ShadowDrawCmdType::TriangleFilled:
                    g_VK_MeshBuilder.EnsureBatch(texDS, scissor, cmd.gamma);
                    g_VK_MeshBuilder.BuildTriangleFilled(cmd.p1, cmd.p2, cmd.p3, cmd.color);
                    break;
                case ShadowDrawCmdType::Polyline:
                    g_VK_MeshBuilder.EnsureBatch(texDS, scissor, cmd.gamma);
                    g_VK_MeshBuilder.BuildPolylineStroke(cmd.points.data(), cmd.colors.empty() ? nullptr : cmd.colors.data(), cmd.points.size(), cmd.color, cmd.closed, cmd.thickness);
                    break;
                case ShadowDrawCmdType::ConvexPolyFilled:
                    g_VK_MeshBuilder.EnsureBatch(texDS, scissor, cmd.gamma);
                    g_VK_MeshBuilder.BuildConvexPolyFilled(cmd.points, cmd.color);
                    break;
                case ShadowDrawCmdType::ConcavePolyFilled:
                    g_VK_MeshBuilder.EnsureBatch(texDS, scissor, cmd.gamma);
                    g_VK_MeshBuilder.BuildConcavePolyFilledAA(cmd.points, cmd.color);
                    break;
                case ShadowDrawCmdType::Text: {
                    if (!cmd.font.NativePtr || cmd.text.empty()) break;
                    auto* font = static_cast<VulkanFontResource*>(cmd.font.NativePtr);
                    if (!font->DescriptorSet) break;
                    int targetPixelHeight = std::max(VK_MIN_TARGET_PIXEL_HEIGHT, static_cast<int>(std::round(font->BaseFontSize * cmd.fontScale * globalStyle.FontScaleDpi)));

                    g_VK_MeshBuilder.EnsureBatch(font->DescriptorSet, scissor, cmd.gamma);

                    bool hasShadow = cmd.textShadowColor.a > VK_MIN_ALPHA_THRESHOLD;
                    bool hasOutline = cmd.textOutline && cmd.textOutlineColor.a > VK_MIN_ALPHA_THRESHOLD;

                    auto EmitQuads = [&](float offX, float offY, Color col) {
                        for (const auto& q : g_VK_MeshBuilder.TempTextQuads) {
                            uint32_t vidx = static_cast<uint32_t>(g_VK_MeshBuilder.Vertices.size());
                            g_VK_MeshBuilder.AddVertex({ q.x0 + offX, q.y0 + offY }, { q.uv0.x, q.uv0.y }, col);
                            g_VK_MeshBuilder.AddVertex({ q.x1 + offX, q.y0 + offY }, { q.uv1.x, q.uv0.y }, col);
                            g_VK_MeshBuilder.AddVertex({ q.x1 + offX, q.y1 + offY }, { q.uv1.x, q.uv1.y }, col);
                            g_VK_MeshBuilder.AddVertex({ q.x0 + offX, q.y1 + offY }, { q.uv0.x, q.uv1.y }, col);

                            g_VK_MeshBuilder.AddTriangleIndices(vidx, vidx + 1, vidx + 2);
                            g_VK_MeshBuilder.AddTriangleIndices(vidx, vidx + 2, vidx + 3);
                        }
                        };

                    if (hasShadow || hasOutline) {
                        g_VK_MeshBuilder.TempTextQuads.clear();
                        const char* p = cmd.text.data();
                        const char* end = p + cmd.text.size();
                        float curX = cmd.pos.x;
                        float curY = cmd.pos.y;

                        while (p < end) {
                            uint32_t cp = VK_DecodeUTF8(p, end);
                            if (cp == 0) break;

                            const VulkanGlyph* g = VK_GetOrBakeGlyph(font, cp, targetPixelHeight);
                            if (g) {
                                if (g->width > 0.f && g->height > 0.f) {
                                    float x0 = std::floor(curX + g->xOff);
                                    float y0 = std::floor(curY + g->yOff);
                                    g_VK_MeshBuilder.TempTextQuads.push_back({ x0, y0, x0 + g->width, y0 + g->height, g->uv0, g->uv1 });
                                }
                                curX += g->xAdvance;
                            }
                        }

                        if (hasShadow) {
                            EmitQuads(globalStyle.TextShadowOffsetX, globalStyle.TextShadowOffsetY, cmd.textShadowColor);
                        }
                        if (hasOutline) {
                            EmitQuads(-VK_TEXT_OUTLINE_OFFSET, 0.f, cmd.textOutlineColor);
                            EmitQuads(VK_TEXT_OUTLINE_OFFSET, 0.f, cmd.textOutlineColor);
                            EmitQuads(0.f, -VK_TEXT_OUTLINE_OFFSET, cmd.textOutlineColor);
                            EmitQuads(0.f, VK_TEXT_OUTLINE_OFFSET, cmd.textOutlineColor);
                        }
                        EmitQuads(0.f, 0.f, cmd.color);
                    }
                    else {
                        const char* p = cmd.text.data();
                        const char* end = p + cmd.text.size();
                        float curX = cmd.pos.x;
                        float curY = cmd.pos.y;

                        while (p < end) {
                            uint32_t cp = VK_DecodeUTF8(p, end);
                            if (cp == 0) break;

                            const VulkanGlyph* g = VK_GetOrBakeGlyph(font, cp, targetPixelHeight);
                            if (g) {
                                if (g->width > 0.f && g->height > 0.f) {
                                    float x0 = std::floor(curX + g->xOff);
                                    float y0 = std::floor(curY + g->yOff);
                                    float x1 = x0 + g->width;
                                    float y1 = y0 + g->height;

                                    uint32_t vidx = static_cast<uint32_t>(g_VK_MeshBuilder.Vertices.size());
                                    g_VK_MeshBuilder.AddVertex({ x0, y0 }, { g->uv0.x, g->uv0.y }, cmd.color);
                                    g_VK_MeshBuilder.AddVertex({ x1, y0 }, { g->uv1.x, g->uv0.y }, cmd.color);
                                    g_VK_MeshBuilder.AddVertex({ x1, y1 }, { g->uv1.x, g->uv1.y }, cmd.color);
                                    g_VK_MeshBuilder.AddVertex({ x0, y1 }, { g->uv0.x, g->uv1.y }, cmd.color);

                                    g_VK_MeshBuilder.AddTriangleIndices(vidx, vidx + 1, vidx + 2);
                                    g_VK_MeshBuilder.AddTriangleIndices(vidx, vidx + 2, vidx + 3);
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

        if (g_VK_MeshBuilder.Vertices.empty() || g_VK_MeshBuilder.Indices.empty()) {
            return;
        }

        // 整帧单次上传顶点与索引数据
        auto& fc = g_VK_Frames[currentFrame];

        size_t requiredVbSize = g_VK_MeshBuilder.Vertices.size() * sizeof(VulkanVertex);
        if (!fc.VertexBuffer || fc.VertexBufferSize < g_VK_MeshBuilder.Vertices.size()) {
            if (fc.VertexBuffer) {
                if (fc.VertexMappedData) {
                    g_VK_Fn.vkUnmapMemory(g_VK_Device, fc.VertexMemory);
                    fc.VertexMappedData = nullptr;
                }
                g_VK_Fn.vkDestroyBuffer(g_VK_Device, fc.VertexBuffer, nullptr);
                fc.VertexBuffer = VK_NULL_HANDLE;
            }
            if (fc.VertexMemory) {
                g_VK_Fn.vkFreeMemory(g_VK_Device, fc.VertexMemory, nullptr);
                fc.VertexMemory = VK_NULL_HANDLE;
            }
            fc.VertexBufferSize = g_VK_MeshBuilder.Vertices.size() + VK_INITIAL_VERTEX_BUFFER_SIZE;
            VkDeviceSize allocSize = VK_AlignSize(fc.VertexBufferSize * sizeof(VulkanVertex), g_VK_NonCoherentAtomSize);
            if (!VK_CreateBufferAndAlloc(allocSize, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT, &fc.VertexBuffer, &fc.VertexMemory)) {
                return;
            }
            g_VK_Fn.vkMapMemory(g_VK_Device, fc.VertexMemory, 0, VK_WHOLE_SIZE, 0, reinterpret_cast<void**>(&fc.VertexMappedData));
        }

        size_t requiredIbSize = g_VK_MeshBuilder.Indices.size() * sizeof(uint32_t);
        if (!fc.IndexBuffer || fc.IndexBufferSize < g_VK_MeshBuilder.Indices.size()) {
            if (fc.IndexBuffer) {
                if (fc.IndexMappedData) {
                    g_VK_Fn.vkUnmapMemory(g_VK_Device, fc.IndexMemory);
                    fc.IndexMappedData = nullptr;
                }
                g_VK_Fn.vkDestroyBuffer(g_VK_Device, fc.IndexBuffer, nullptr);
                fc.IndexBuffer = VK_NULL_HANDLE;
            }
            if (fc.IndexMemory) {
                g_VK_Fn.vkFreeMemory(g_VK_Device, fc.IndexMemory, nullptr);
                fc.IndexMemory = VK_NULL_HANDLE;
            }
            fc.IndexBufferSize = g_VK_MeshBuilder.Indices.size() + VK_INITIAL_INDEX_BUFFER_SIZE;
            VkDeviceSize allocSize = VK_AlignSize(fc.IndexBufferSize * sizeof(uint32_t), g_VK_NonCoherentAtomSize);
            if (!VK_CreateBufferAndAlloc(allocSize, VK_BUFFER_USAGE_INDEX_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT, &fc.IndexBuffer, &fc.IndexMemory)) {
                return;
            }
            g_VK_Fn.vkMapMemory(g_VK_Device, fc.IndexMemory, 0, VK_WHOLE_SIZE, 0, reinterpret_cast<void**>(&fc.IndexMappedData));
        }

        if (fc.VertexMappedData) {
            memcpy(fc.VertexMappedData, g_VK_MeshBuilder.Vertices.data(), requiredVbSize);
        }
        if (fc.IndexMappedData) {
            memcpy(fc.IndexMappedData, g_VK_MeshBuilder.Indices.data(), requiredIbSize);
        }

        VkMappedMemoryRange flushRanges[2]{};
        flushRanges[0].sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
        flushRanges[0].memory = fc.VertexMemory;
        flushRanges[0].offset = 0;
        flushRanges[0].size = VK_WHOLE_SIZE;
        flushRanges[1].sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
        flushRanges[1].memory = fc.IndexMemory;
        flushRanges[1].offset = 0;
        flushRanges[1].size = VK_WHOLE_SIZE;
        g_VK_Fn.vkFlushMappedMemoryRanges(g_VK_Device, 2, flushRanges);

        // 绑定管线状态
        g_VK_Fn.vkCmdBindPipeline(cmdBuf, VK_PIPELINE_BIND_POINT_GRAPHICS, g_VK_Pipeline);

        VkDeviceSize vbOffset = 0;
        g_VK_Fn.vkCmdBindVertexBuffers(cmdBuf, 0, 1, &fc.VertexBuffer, &vbOffset);
        g_VK_Fn.vkCmdBindIndexBuffer(cmdBuf, fc.IndexBuffer, 0, VK_INDEX_TYPE_UINT32);

        VkViewport vp{};
        vp.x = 0.0f;
        vp.y = 0.0f;
        vp.width = drawData->DisplaySize.x;
        vp.height = drawData->DisplaySize.y;
        vp.minDepth = 0.0f;
        vp.maxDepth = 1.0f;
        g_VK_Fn.vkCmdSetViewport(cmdBuf, 0, 1, &vp);

        float pushConstants[5] = {
            2.0f / drawData->DisplaySize.x,
            2.0f / drawData->DisplaySize.y,
            -1.0f,
            -1.0f,
            1.0f
        };

        VkDescriptorSet lastDS = VK_NULL_HANDLE;
        float lastBatchGamma = -1.0f;

        for (const auto& batch : g_VK_MeshBuilder.Batches) {
            if (batch.indexCount == 0) continue;

            if (std::abs(batch.gamma - lastBatchGamma) >= VK_MIN_GAMMA_DIFF) {
                lastBatchGamma = batch.gamma;
                float invGamma = (batch.gamma > VK_MIN_GAMMA_DIFF) ? (1.0f / batch.gamma) : (1.0f / VK_DEFAULT_GAMMA);
                if (g_VK_IsLinearFramebuffer) {
                    invGamma *= 2.2f;
                }
                pushConstants[4] = invGamma;
                g_VK_Fn.vkCmdPushConstants(
                    cmdBuf,
                    g_VK_PipelineLayout,
                    VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                    0,
                    sizeof(pushConstants),
                    pushConstants
                );
            }

            g_VK_Fn.vkCmdSetScissor(cmdBuf, 0, 1, &batch.scissorRect);

            VkDescriptorSet bindDS = batch.descriptorSet ? batch.descriptorSet : g_VK_WhiteDescriptorSet;
            if (bindDS != lastDS) {
                lastDS = bindDS;
                g_VK_Fn.vkCmdBindDescriptorSets(cmdBuf, VK_PIPELINE_BIND_POINT_GRAPHICS, g_VK_PipelineLayout, 0, 1, &bindDS, 0, nullptr);
            }

            g_VK_Fn.vkCmdDrawIndexed(cmdBuf, batch.indexCount, 1, batch.startIndex, 0, 0);
        }

        // 恢复全屏 Scissor，避免动态状态污染宿主后续渲染
        VkRect2D fullScissor{
            { 0, 0 },
            { static_cast<uint32_t>(drawData->DisplaySize.x), static_cast<uint32_t>(drawData->DisplaySize.y) }
        };
        g_VK_Fn.vkCmdSetScissor(cmdBuf, 0, 1, &fullScissor);
    }
} // namespace Shadow