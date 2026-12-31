#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <utility>

#include "ce_runtime/common/tracelog.hpp"
#include "ce_runtime/rendering/renderers/sdl_gpu_renderer.hpp"

#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

namespace CE::Renderer::SDL_GPU_Renderer {
    namespace {
        constexpr SDL_GPUTextureUsageFlags kDepthTextureUsage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
        constexpr float kSkyboxHalfExtent = 1.001f;
        constexpr float kPi = 3.14159265358979323846f;
        constexpr float kHalfPi = kPi * 0.5f;
        constexpr int kShadowMapResolution = 2048;
        constexpr float kShadowExtent = 50.0f;

        struct Camera3DUniformData {
            glm::mat4 viewProjection{1.0f};
            glm::vec4 cameraPosition{0.0f, 0.0f, 0.0f, 1.0f};
        };

        struct Model3DUniformData {
            glm::mat4 model{1.0f};
            glm::mat4 normalMatrix{1.0f};
            glm::mat4 customMat4{1.0f};
            glm::vec4 customVec4[8]{};
            glm::ivec4 customInt4[4]{};
        };

        struct ShadowShaderData {
            glm::mat4 lightViewProjection{1.0f};
            glm::vec4 shadowParams{0.0f};
        };

        struct SkyboxFace {
            const Texture* texture = nullptr;
            glm::vec3 offset{0.0f};
            glm::vec3 rotation{0.0f};
            float textureRotation;
        };

        glm::vec4 ToColourVec4(const Colour& colour) {
            return glm::vec4(colour.r, colour.g, colour.b, colour.a);
        }

        glm::quat ToQuaternion(const glm::vec3& eulerRadians) {
            return glm::quat(eulerRadians);
        }

        [[maybe_unused]]
        float RoughnessToShininess(float roughness) {
            const float clamped = std::clamp(roughness, 0.0f, 1.0f);
            return std::max(2.0f, 128.0f - clamped * 120.0f);
        }

        bool HasSkyboxTextures(const CubeMap& skybox) {
            return skybox.front || skybox.back || skybox.left || skybox.right || skybox.top || skybox.bottom;
        }

        std::array<SDL_GPUTexture*, 6> GetSkyboxSourceTextures(const CubeMap& skybox) {
            std::array<SDL_GPUTexture*, 6> sourceTextures{};

        std::array<Texture*, 6> faces = {
            skybox.right,
            skybox.left,
            skybox.top,
            skybox.bottom,
            skybox.front,
            skybox.back
        };

        for (size_t i = 0; i < faces.size(); ++i) {
            Texture* face = faces[i];
            if (!face || !face->handle) {
                continue;
            }

            auto* texData = static_cast<SDLGPUTexData*>(face->handle);
            if (texData && texData->gpuTex) {
                sourceTextures[i] = texData->gpuTex;
            }
        }

            return sourceTextures;
        }

        SDL_GPUTextureFormat PickDepthFormat(SDL_GPUDevice* device) {
            constexpr std::array<SDL_GPUTextureFormat, 3> kCandidates = {
                SDL_GPU_TEXTUREFORMAT_D32_FLOAT, SDL_GPU_TEXTUREFORMAT_D24_UNORM, SDL_GPU_TEXTUREFORMAT_D16_UNORM};

            for (SDL_GPUTextureFormat format : kCandidates) {
                if (SDL_GPUTextureSupportsFormat(device, format, SDL_GPU_TEXTURETYPE_2D, kDepthTextureUsage)) {
                    return format;
                }
            }

            return SDL_GPU_TEXTUREFORMAT_INVALID;
        }
    } // namespace

    SDL_GPUGraphicsPipeline* SDL_GPU_Renderer::Create3DGraphicsPipeline(SDL_Window* window, SDL_GPUShader* vertexShader,
                                                                        SDL_GPUShader* fragmentShader, bool isSkybox,
                                                                        bool isTransparent, bool isDoubleSided) const {
        if (!mDevice || !window || !vertexShader || !fragmentShader || mDepthFormat == SDL_GPU_TEXTUREFORMAT_INVALID) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] Create3DGraphicsPipeline received invalid input");
            return nullptr;
        }

        SDL_GPUColorTargetDescription colorDesc{};
        // 3D is composited into the same offscreen target as 2D before the
        // final upscale pass.
        colorDesc.format = mRenderTextureFormat;

        SDL_GPUColorTargetBlendState blend{};
        blend.enable_blend = true;
        blend.src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
        blend.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        blend.color_blend_op = SDL_GPU_BLENDOP_ADD;
        blend.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        blend.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        blend.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
        blend.color_write_mask =
            SDL_GPU_COLORCOMPONENT_R | SDL_GPU_COLORCOMPONENT_G | SDL_GPU_COLORCOMPONENT_B | SDL_GPU_COLORCOMPONENT_A;
        colorDesc.blend_state = blend;

        SDL_GPUVertexBufferDescription vbDesc{};
        vbDesc.slot = 0;
        vbDesc.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;
        vbDesc.pitch = sizeof(GPUVertex3D);

        SDL_GPUVertexAttribute attrs[6]{};

        attrs[0].buffer_slot = 0;
        attrs[0].location = 0;
        attrs[0].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3;
        attrs[0].offset = static_cast<Uint32>(offsetof(GPUVertex3D, position));

        attrs[1].buffer_slot = 0;
        attrs[1].location = 1;
        attrs[1].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3;
        attrs[1].offset = static_cast<Uint32>(offsetof(GPUVertex3D, normal));

        attrs[2].buffer_slot = 0;
        attrs[2].location = 2;
        attrs[2].format = SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM;
        attrs[2].offset = static_cast<Uint32>(offsetof(GPUVertex3D, color));

        attrs[3].buffer_slot = 0;
        attrs[3].location = 3;
        attrs[3].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2;
        attrs[3].offset = static_cast<Uint32>(offsetof(GPUVertex3D, uv));

        attrs[4].buffer_slot = 0;
        attrs[4].location = 4;
        attrs[4].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3;
        attrs[4].offset = static_cast<Uint32>(offsetof(GPUVertex3D, tangent));

        attrs[5].buffer_slot = 0;
        attrs[5].location = 5;
        attrs[5].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT;
        attrs[5].offset = static_cast<Uint32>(offsetof(GPUVertex3D, tangentSign));

        SDL_GPUGraphicsPipelineCreateInfo pipelineCreateInfo{};
        pipelineCreateInfo.vertex_shader = vertexShader;
        pipelineCreateInfo.fragment_shader = fragmentShader;
        pipelineCreateInfo.vertex_input_state.num_vertex_buffers = 1;
        pipelineCreateInfo.vertex_input_state.vertex_buffer_descriptions = &vbDesc;
        pipelineCreateInfo.vertex_input_state.num_vertex_attributes = 6;
        pipelineCreateInfo.vertex_input_state.vertex_attributes = attrs;
        pipelineCreateInfo.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
        pipelineCreateInfo.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
        pipelineCreateInfo.rasterizer_state.cull_mode = (isSkybox || isDoubleSided) ? SDL_GPU_CULLMODE_NONE
                                                                                     : SDL_GPU_CULLMODE_BACK;
        pipelineCreateInfo.rasterizer_state.front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE;
        pipelineCreateInfo.rasterizer_state.enable_depth_clip = true;
        pipelineCreateInfo.multisample_state.sample_count = SDL_GPU_SAMPLECOUNT_1;
        pipelineCreateInfo.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS_OR_EQUAL;
        pipelineCreateInfo.depth_stencil_state.enable_depth_test = true;
        pipelineCreateInfo.depth_stencil_state.enable_depth_write = !(isSkybox || isTransparent);
        pipelineCreateInfo.target_info.color_target_descriptions = &colorDesc;
        pipelineCreateInfo.target_info.num_color_targets = 1;
        pipelineCreateInfo.target_info.depth_stencil_format = mDepthFormat;
        pipelineCreateInfo.target_info.has_depth_stencil_target = true;

        SDL_GPUGraphicsPipeline* pipeline = SDL_CreateGPUGraphicsPipeline(mDevice, &pipelineCreateInfo);
        if (!pipeline) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] Failed to create 3D graphics pipeline: {}", SDL_GetError());
        }

        return pipeline;
    }

    bool SDL_GPU_Renderer::EnsureSkyboxMesh() {
        if (mSkyboxMesh) {
            return true;
        }

        if (!mDevice) {
            return false;
        }

        auto* meshData = new SDLGPUMeshData();
        meshData->vertexCount = 4;
        meshData->indexCount = 6;

        const std::array<GPUVertex3D, 4> vertices = {{
            {glm::vec3(-1.0f, -1.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f), 0xFFFFFFFF, glm::vec2(1.0f, 1.0f),
             glm::vec3(1.0f, 0.0f, 0.0f), 1.0f},
            {glm::vec3(1.0f, -1.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f), 0xFFFFFFFF, glm::vec2(0.0f, 1.0f),
             glm::vec3(1.0f, 0.0f, 0.0f), 1.0f},
            {glm::vec3(1.0f, 1.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f), 0xFFFFFFFF, glm::vec2(0.0f, 0.0f),
             glm::vec3(1.0f, 0.0f, 0.0f), 1.0f},
            {glm::vec3(-1.0f, 1.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f), 0xFFFFFFFF, glm::vec2(1.0f, 0.0f),
             glm::vec3(1.0f, 0.0f, 0.0f), 1.0f},
        }};

        const std::array<uint32_t, 6> indices = {0, 1, 2, 2, 3, 0};

        SDL_GPUBufferCreateInfo vertexBufferInfo{};
        vertexBufferInfo.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
        vertexBufferInfo.size = static_cast<Uint32>(sizeof(GPUVertex3D) * vertices.size());
        meshData->vertexBuffer = SDL_CreateGPUBuffer(mDevice, &vertexBufferInfo);

        SDL_GPUBufferCreateInfo indexBufferInfo{};
        indexBufferInfo.usage = SDL_GPU_BUFFERUSAGE_INDEX;
        indexBufferInfo.size = static_cast<Uint32>(sizeof(uint32_t) * indices.size());
        meshData->indexBuffer = SDL_CreateGPUBuffer(mDevice, &indexBufferInfo);

        if (!meshData->vertexBuffer || !meshData->indexBuffer) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] Failed to create skybox mesh buffers");
            if (meshData->vertexBuffer) {
                SDL_ReleaseGPUBuffer(mDevice, meshData->vertexBuffer);
            }
            if (meshData->indexBuffer) {
                SDL_ReleaseGPUBuffer(mDevice, meshData->indexBuffer);
            }
            delete meshData;
            return false;
        }

        SDL_GPUTransferBufferCreateInfo vertexTransferInfo{};
        vertexTransferInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
        vertexTransferInfo.size = static_cast<Uint32>(sizeof(GPUVertex3D) * vertices.size());
        SDL_GPUTransferBuffer* vertexTransfer = SDL_CreateGPUTransferBuffer(mDevice, &vertexTransferInfo);

        SDL_GPUTransferBufferCreateInfo indexTransferInfo{};
        indexTransferInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
        indexTransferInfo.size = static_cast<Uint32>(sizeof(uint32_t) * indices.size());
        SDL_GPUTransferBuffer* indexTransfer = SDL_CreateGPUTransferBuffer(mDevice, &indexTransferInfo);

        if (!vertexTransfer || !indexTransfer) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] Failed to create skybox transfer buffers");
            if (vertexTransfer) {
                SDL_ReleaseGPUTransferBuffer(mDevice, vertexTransfer);
            }
            if (indexTransfer) {
                SDL_ReleaseGPUTransferBuffer(mDevice, indexTransfer);
            }
            SDL_ReleaseGPUBuffer(mDevice, meshData->vertexBuffer);
            SDL_ReleaseGPUBuffer(mDevice, meshData->indexBuffer);
            delete meshData;
            return false;
        }

        void* mappedVertices = SDL_MapGPUTransferBuffer(mDevice, vertexTransfer, false);
        SDL_memcpy(mappedVertices, vertices.data(), sizeof(GPUVertex3D) * vertices.size());
        SDL_UnmapGPUTransferBuffer(mDevice, vertexTransfer);

        void* mappedIndices = SDL_MapGPUTransferBuffer(mDevice, indexTransfer, false);
        SDL_memcpy(mappedIndices, indices.data(), sizeof(uint32_t) * indices.size());
        SDL_UnmapGPUTransferBuffer(mDevice, indexTransfer);

        SDL_GPUCommandBuffer* commandBuffer = SDL_AcquireGPUCommandBuffer(mDevice);
        if (!commandBuffer) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] Failed to acquire command buffer for skybox mesh upload");
            SDL_ReleaseGPUTransferBuffer(mDevice, vertexTransfer);
            SDL_ReleaseGPUTransferBuffer(mDevice, indexTransfer);
            SDL_ReleaseGPUBuffer(mDevice, meshData->vertexBuffer);
            SDL_ReleaseGPUBuffer(mDevice, meshData->indexBuffer);
            delete meshData;
            return false;
        }

        SDL_GPUCopyPass* copyPass = SDL_BeginGPUCopyPass(commandBuffer);
        if (!copyPass) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] Failed to begin copy pass for skybox mesh upload");
            SDL_ReleaseGPUTransferBuffer(mDevice, vertexTransfer);
            SDL_ReleaseGPUTransferBuffer(mDevice, indexTransfer);
            SDL_ReleaseGPUBuffer(mDevice, meshData->vertexBuffer);
            SDL_ReleaseGPUBuffer(mDevice, meshData->indexBuffer);
            delete meshData;
            return false;
        }

        SDL_GPUTransferBufferLocation vertexLocation{vertexTransfer, 0};
        SDL_GPUBufferRegion vertexRegion{meshData->vertexBuffer, 0, vertexTransferInfo.size};
        SDL_UploadToGPUBuffer(copyPass, &vertexLocation, &vertexRegion, true);

        SDL_GPUTransferBufferLocation indexLocation{indexTransfer, 0};
        SDL_GPUBufferRegion indexRegion{meshData->indexBuffer, 0, indexTransferInfo.size};
        SDL_UploadToGPUBuffer(copyPass, &indexLocation, &indexRegion, true);

        SDL_EndGPUCopyPass(copyPass);
        SDL_SubmitGPUCommandBuffer(commandBuffer);
        SDL_WaitForGPUIdle(mDevice);

        SDL_ReleaseGPUTransferBuffer(mDevice, vertexTransfer);
        SDL_ReleaseGPUTransferBuffer(mDevice, indexTransfer);

        mSkyboxMesh = meshData;
        return true;
    }

    bool SDL_GPU_Renderer::EnsureSkyboxCubemap(const CubeMap& skybox) {
        const auto sourceTextures = GetSkyboxSourceTextures(skybox);
        if (std::any_of(sourceTextures.begin(), sourceTextures.end(),
                        [](SDL_GPUTexture* tex) { return tex == nullptr; })) {
            return false;
        }

        const SDL_GPUTexture* referenceTexture = sourceTextures[0];
        if (!referenceTexture) {
            return false;
        }

        Texture* rightFace = skybox.right;
        if (!rightFace || rightFace->width <= 0 || rightFace->height <= 0) {
            return false;
        }

        const int faceSize = rightFace->width;
        if (rightFace->height != faceSize) {
            CE_LOG(LogLevel::Warn, "[SDL_GPU Renderer] Skybox faces are not square, using {}x{} as cubemap size",
                   rightFace->width, rightFace->height);
        }

        const bool cacheValid =
            mSkyboxCubeTexture && mSkyboxCubeSize == faceSize &&
            std::equal(mSkyboxFaceHandles.begin(), mSkyboxFaceHandles.end(), sourceTextures.begin());

        if (cacheValid && mSkyboxCubeSampler) {
            return true;
        }

        DestroySkyboxCubemap();

        SDL_GPUTextureCreateInfo cubeInfo{};
        cubeInfo.type = SDL_GPU_TEXTURETYPE_CUBE;
        cubeInfo.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
        cubeInfo.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
        cubeInfo.width = static_cast<Uint32>(faceSize);
        cubeInfo.height = static_cast<Uint32>(faceSize);
        cubeInfo.layer_count_or_depth = 6;
        cubeInfo.num_levels = 1;
        cubeInfo.sample_count = SDL_GPU_SAMPLECOUNT_1;

        mSkyboxCubeTexture = SDL_CreateGPUTexture(mDevice, &cubeInfo);
        if (!mSkyboxCubeTexture) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] Failed to create skybox cubemap: {}", SDL_GetError());
            return false;
        }

        if (!mSkyboxCubeSampler) {
            SDL_GPUSamplerCreateInfo sampInfo{};
            sampInfo.min_filter = SDL_GPU_FILTER_LINEAR;
            sampInfo.mag_filter = SDL_GPU_FILTER_LINEAR;
            sampInfo.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
            sampInfo.address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
            sampInfo.address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
            sampInfo.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
            mSkyboxCubeSampler = SDL_CreateGPUSampler(mDevice, &sampInfo);
            if (!mSkyboxCubeSampler) {
                CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] Failed to create skybox cubemap sampler: {}",
                       SDL_GetError());
                DestroySkyboxCubemap();
                return false;
            }
        }

        SDL_GPUCommandBuffer* commandBuffer = mCommandBuffer ? mCommandBuffer : SDL_AcquireGPUCommandBuffer(mDevice);
        if (!commandBuffer) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] Failed to acquire command buffer for skybox cubemap upload");
            DestroySkyboxCubemap();
            return false;
        }

        SDL_GPUCopyPass* copyPass = SDL_BeginGPUCopyPass(commandBuffer);
        if (!copyPass) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] Failed to begin copy pass for skybox cubemap upload");
            if (!mCommandBuffer) {
                SDL_ReleaseGPUTexture(mDevice, mSkyboxCubeTexture);
                mSkyboxCubeTexture = nullptr;
            }
            return false;
        }

        const std::array<SDL_GPUCubeMapFace, 6> faces = {
            {SDL_GPU_CUBEMAPFACE_POSITIVEX, SDL_GPU_CUBEMAPFACE_NEGATIVEX, SDL_GPU_CUBEMAPFACE_POSITIVEY,
             SDL_GPU_CUBEMAPFACE_NEGATIVEY, SDL_GPU_CUBEMAPFACE_POSITIVEZ, SDL_GPU_CUBEMAPFACE_NEGATIVEZ}};

        for (size_t i = 0; i < faces.size(); ++i) {
            SDL_GPUTextureLocation srcLoc{};
            srcLoc.texture = sourceTextures[i];
            srcLoc.mip_level = 0;
            srcLoc.layer = 0;

            SDL_GPUTextureLocation dstLoc{};
            dstLoc.texture = mSkyboxCubeTexture;
            dstLoc.mip_level = 0;
            dstLoc.layer = static_cast<Uint32>(faces[i]);

            SDL_CopyGPUTextureToTexture(copyPass, &srcLoc, &dstLoc, static_cast<Uint32>(faceSize),
                                        static_cast<Uint32>(faceSize), 1, false);
        }

        SDL_EndGPUCopyPass(copyPass);

        if (!mCommandBuffer) {
            SDL_SubmitGPUCommandBuffer(commandBuffer);
            SDL_WaitForGPUIdle(mDevice);
        }

        mSkyboxCubeSize = faceSize;
        mSkyboxFaceHandles = sourceTextures;
        return true;
    }

    void SDL_GPU_Renderer::DestroySkyboxCubemap() {
        if (mSkyboxCubeTexture) {
            SDL_ReleaseGPUTexture(mDevice, mSkyboxCubeTexture);
            mSkyboxCubeTexture = nullptr;
        }

        mSkyboxCubeSize = 0;
        mSkyboxFaceHandles.fill(nullptr);
    }

    void SDL_GPU_Renderer::DestroySkyboxMesh() {
        if (!mSkyboxMesh) {
            return;
        }

        if (mDevice) {
            if (mSkyboxMesh->vertexBuffer) {
                SDL_ReleaseGPUBuffer(mDevice, mSkyboxMesh->vertexBuffer);
            }
            if (mSkyboxMesh->indexBuffer) {
                SDL_ReleaseGPUBuffer(mDevice, mSkyboxMesh->indexBuffer);
            }
        }

        delete mSkyboxMesh;
        mSkyboxMesh = nullptr;
    }

    int SDL_GPU_Renderer::CreateDefault3DPipeline(SDL_Window* window) {
        mDepthFormat = PickDepthFormat(mDevice);
        if (mDepthFormat == SDL_GPU_TEXTUREFORMAT_INVALID) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] No supported depth format was found");
            return 7;
        }

        constexpr SDL_GPUTextureUsageFlags shadowUsage =
            SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
        constexpr std::array<SDL_GPUTextureFormat, 3> shadowDepthCandidates = {
            SDL_GPU_TEXTUREFORMAT_D32_FLOAT, SDL_GPU_TEXTUREFORMAT_D24_UNORM, SDL_GPU_TEXTUREFORMAT_D16_UNORM};
        for (SDL_GPUTextureFormat format : shadowDepthCandidates) {
            if (SDL_GPUTextureSupportsFormat(mDevice, format, SDL_GPU_TEXTURETYPE_2D, shadowUsage)) {
                mShadowDepthFormat = format;
                break;
            }
        }
        if (mShadowDepthFormat == SDL_GPU_TEXTUREFORMAT_INVALID) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] No sampleable depth format is available for shadows");
            return 7;
        }

        SDL_GPUTextureCreateInfo shadowTextureInfo{};
        shadowTextureInfo.type = SDL_GPU_TEXTURETYPE_2D;
        shadowTextureInfo.format = mShadowDepthFormat;
        shadowTextureInfo.usage = shadowUsage;
        shadowTextureInfo.width = kShadowMapResolution;
        shadowTextureInfo.height = kShadowMapResolution;
        shadowTextureInfo.layer_count_or_depth = 1;
        shadowTextureInfo.num_levels = 1;
        mShadowTexture = SDL_CreateGPUTexture(mDevice, &shadowTextureInfo);
        if (!mShadowTexture) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] Failed to create shadow map texture: {}", SDL_GetError());
            return 7;
        }

        mShadowVertexShader = Utils::LoadShader(mDevice, "standard_shadow.vert", 0, 2, 0, 0, mVFS);
        if (!mShadowVertexShader) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] Failed to load shadow vertex shader");
            DestroyDefault3DPipeline();
            return 8;
        }
        mShadowPipeline = CreateShadowPipeline(mShadowVertexShader);
        if (!mShadowPipeline) {
            DestroyDefault3DPipeline();
            return 8;
        }

        mDefault3DVertexShader = Utils::LoadShader(mDevice, "standard_3d.vert", 0, 2, 0, 0, mVFS);
        if (!mDefault3DVertexShader) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] Failed to load default 3D vertex shader");
            DestroyDefault3DPipeline();
            return 8;
        }

        mDefault3DFragmentShader = Utils::LoadShader(mDevice, "standard_3d.frag", 5, 3, 0, 0, mVFS);
        if (!mDefault3DFragmentShader) {
            SDL_ReleaseGPUShader(mDevice, mDefault3DVertexShader);
            mDefault3DVertexShader = nullptr;
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] Failed to load default 3D fragment shader");
            return 9;
        }

        m3DPipeline = Create3DGraphicsPipeline(window, mDefault3DVertexShader, mDefault3DFragmentShader, false, false);
        if (!m3DPipeline) {
            DestroyDefault3DPipeline();
            return 10;
        }

        mTransparent3DPipeline =
            Create3DGraphicsPipeline(window, mDefault3DVertexShader, mDefault3DFragmentShader, false, true);
        if (!mTransparent3DPipeline) {
            DestroyDefault3DPipeline();
            return 10;
        }

        mDoubleSided3DPipeline =
            Create3DGraphicsPipeline(window, mDefault3DVertexShader, mDefault3DFragmentShader, false, false, true);
        if (!mDoubleSided3DPipeline) {
            DestroyDefault3DPipeline();
            return 10;
        }

        mTransparentDoubleSided3DPipeline =
            Create3DGraphicsPipeline(window, mDefault3DVertexShader, mDefault3DFragmentShader, false, true, true);
        if (!mTransparentDoubleSided3DPipeline) {
            DestroyDefault3DPipeline();
            return 10;
        }

        mSkyboxFragmentShader = Utils::LoadShader(mDevice, "skybox_3d.frag", 1, 1, 0, 0, mVFS);
        if (!mSkyboxFragmentShader) {
            DestroyDefault3DPipeline();
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] Failed to load skybox fragment shader");
            return 11;
        }

        mSkyboxPipeline = Create3DGraphicsPipeline(window, mDefault3DVertexShader, mSkyboxFragmentShader, true, false);
        if (!mSkyboxPipeline) {
            DestroyDefault3DPipeline();
            return 12;
        }

        if (!EnsureSkyboxMesh()) {
            DestroyDefault3DPipeline();
            return 13;
        }

        if (!EnsureDepthTexture(window)) {
            DestroyDefault3DPipeline();
            return 14;
        }

        return 0;
    }

    void SDL_GPU_Renderer::DestroyDefault3DPipeline() {
        if (mShadowPipeline) {
            SDL_ReleaseGPUGraphicsPipeline(mDevice, mShadowPipeline);
            mShadowPipeline = nullptr;
        }
        if (mShadowVertexShader) {
            SDL_ReleaseGPUShader(mDevice, mShadowVertexShader);
            mShadowVertexShader = nullptr;
        }
        if (mShadowTexture) {
            SDL_ReleaseGPUTexture(mDevice, mShadowTexture);
            mShadowTexture = nullptr;
        }
        mShadowDepthFormat = SDL_GPU_TEXTUREFORMAT_INVALID;

        if (mDepthTexture) {
            SDL_ReleaseGPUTexture(mDevice, mDepthTexture);
            mDepthTexture = nullptr;
        }
        mDepthTextureWidth = 0;
        mDepthTextureHeight = 0;

        if (m3DPipeline) {
            SDL_ReleaseGPUGraphicsPipeline(mDevice, m3DPipeline);
            m3DPipeline = nullptr;
        }

        if (mTransparent3DPipeline) {
            SDL_ReleaseGPUGraphicsPipeline(mDevice, mTransparent3DPipeline);
            mTransparent3DPipeline = nullptr;
        }

        if (mDoubleSided3DPipeline) {
            SDL_ReleaseGPUGraphicsPipeline(mDevice, mDoubleSided3DPipeline);
            mDoubleSided3DPipeline = nullptr;
        }

        if (mTransparentDoubleSided3DPipeline) {
            SDL_ReleaseGPUGraphicsPipeline(mDevice, mTransparentDoubleSided3DPipeline);
            mTransparentDoubleSided3DPipeline = nullptr;
        }

        if (mSkyboxPipeline) {
            SDL_ReleaseGPUGraphicsPipeline(mDevice, mSkyboxPipeline);
            mSkyboxPipeline = nullptr;
        }

        if (mSkyboxFragmentShader) {
            SDL_ReleaseGPUShader(mDevice, mSkyboxFragmentShader);
            mSkyboxFragmentShader = nullptr;
        }

        if (mDefault3DVertexShader) {
            SDL_ReleaseGPUShader(mDevice, mDefault3DVertexShader);
            mDefault3DVertexShader = nullptr;
        }

        if (mDefault3DFragmentShader) {
            SDL_ReleaseGPUShader(mDevice, mDefault3DFragmentShader);
            mDefault3DFragmentShader = nullptr;
        }

        DestroySkyboxCubemap();
        DestroySkyboxMesh();
    }

    SDL_GPUGraphicsPipeline* SDL_GPU_Renderer::CreateShadowPipeline(SDL_GPUShader* vertexShader) const {
        if (!mDevice || !vertexShader || mShadowDepthFormat == SDL_GPU_TEXTUREFORMAT_INVALID) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] CreateShadowPipeline received invalid input");
            return nullptr;
        }

        SDL_GPUVertexBufferDescription vertexBuffer{};
        vertexBuffer.slot = 0;
        vertexBuffer.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;
        vertexBuffer.pitch = sizeof(GPUVertex3D);

        SDL_GPUVertexAttribute positionAttribute{};
        positionAttribute.buffer_slot = 0;
        positionAttribute.location = 0;
        positionAttribute.format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3;
        positionAttribute.offset = static_cast<Uint32>(offsetof(GPUVertex3D, position));

        SDL_GPUGraphicsPipelineCreateInfo pipelineInfo{};
        pipelineInfo.vertex_shader = vertexShader;
        pipelineInfo.vertex_input_state.num_vertex_buffers = 1;
        pipelineInfo.vertex_input_state.vertex_buffer_descriptions = &vertexBuffer;
        pipelineInfo.vertex_input_state.num_vertex_attributes = 1;
        pipelineInfo.vertex_input_state.vertex_attributes = &positionAttribute;
        pipelineInfo.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
        pipelineInfo.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
        pipelineInfo.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
        pipelineInfo.rasterizer_state.front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE;
        pipelineInfo.rasterizer_state.enable_depth_clip = true;
        pipelineInfo.multisample_state.sample_count = SDL_GPU_SAMPLECOUNT_1;
        pipelineInfo.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS_OR_EQUAL;
        pipelineInfo.depth_stencil_state.enable_depth_test = true;
        pipelineInfo.depth_stencil_state.enable_depth_write = true;
        pipelineInfo.target_info.depth_stencil_format = mShadowDepthFormat;
        pipelineInfo.target_info.has_depth_stencil_target = true;

        SDL_GPUGraphicsPipeline* pipeline = SDL_CreateGPUGraphicsPipeline(mDevice, &pipelineInfo);
        if (!pipeline) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] Failed to create shadow pipeline: {}", SDL_GetError());
        }
        return pipeline;
    }

    bool SDL_GPU_Renderer::EnsureDepthTexture(SDL_Window* window) {
        if (!mDevice || !window || mDepthFormat == SDL_GPU_TEXTUREFORMAT_INVALID) {
            return false;
        }

        const int width = std::max(static_cast<int>(pRenderSize.x), 1);
        const int height = std::max(static_cast<int>(pRenderSize.y), 1);

        if (mDepthTexture && mDepthTextureWidth == width && mDepthTextureHeight == height) {
            return true;
        }

        if (mDepthTexture) {
            SDL_ReleaseGPUTexture(mDevice, mDepthTexture);
            mDepthTexture = nullptr;
        }

        SDL_GPUTextureCreateInfo depthInfo{};
        depthInfo.type = SDL_GPU_TEXTURETYPE_2D;
        depthInfo.format = mDepthFormat;
        depthInfo.usage = kDepthTextureUsage;
        depthInfo.width = static_cast<Uint32>(width);
        depthInfo.height = static_cast<Uint32>(height);
        depthInfo.layer_count_or_depth = 1;
        depthInfo.num_levels = 1;

        mDepthTexture = SDL_CreateGPUTexture(mDevice, &depthInfo);
        if (!mDepthTexture) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] Failed to create depth texture: {}", SDL_GetError());
            mDepthTextureWidth = 0;
            mDepthTextureHeight = 0;
            return false;
        }

        mDepthTextureWidth = width;
        mDepthTextureHeight = height;
        return true;
    }

    SDL_GPUTexture* SDL_GPU_Renderer::EnsureRenderTargetDepthTexture(SDLGPURenderTargetData& rtData) {
        if (!mDevice || mDepthFormat == SDL_GPU_TEXTUREFORMAT_INVALID) {
            return nullptr;
        }

        if (rtData.depthTex) {
            return rtData.depthTex;
        }

        const int width = std::max(rtData.width, 1);
        const int height = std::max(rtData.height, 1);

        SDL_GPUTextureCreateInfo depthInfo{};
        depthInfo.type = SDL_GPU_TEXTURETYPE_2D;
        depthInfo.format = mDepthFormat;
        depthInfo.usage = kDepthTextureUsage;
        depthInfo.width = static_cast<Uint32>(width);
        depthInfo.height = static_cast<Uint32>(height);
        depthInfo.layer_count_or_depth = 1;
        depthInfo.num_levels = 1;

        rtData.depthTex = SDL_CreateGPUTexture(mDevice, &depthInfo);
        if (!rtData.depthTex) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] Failed to create render target depth texture: {}",
                   SDL_GetError());
            return nullptr;
        }

        return rtData.depthTex;
    }

    glm::mat4 SDL_GPU_Renderer::BuildTransformMatrix(const Transform3D& transform) {
        const glm::mat4 translation = glm::translate(glm::mat4(1.0f), transform.position);
        const glm::mat4 rotation = glm::mat4_cast(ToQuaternion(transform.rotation));
        const glm::mat4 scale = glm::scale(glm::mat4(1.0f), transform.scale);
        return translation * rotation * scale;
    }

    glm::mat4 SDL_GPU_Renderer::BuildViewProjectionMatrix(const Camera3D& camera, float aspectRatio) const {
        const float resolvedAspect = camera.aspectOverride > 0.0001f ? camera.aspectOverride : aspectRatio;

        glm::mat4 view{1.0f};
        if (camera.useTarget) {
            view = glm::lookAt(camera.position, camera.target, camera.up);
        } else {
            const glm::mat4 cameraWorld =
                glm::translate(glm::mat4(1.0f), camera.position) * glm::mat4_cast(ToQuaternion(camera.rotation));
            view = glm::inverse(cameraWorld);
        }

        glm::mat4 projection{1.0f};
        if (camera.projection == Camera3D::ProjectionMode::Orthographic) {
            const float halfWidth = camera.orthoSize * resolvedAspect;
            projection =
                glm::ortho(-halfWidth, halfWidth, -camera.orthoSize, camera.orthoSize, camera.nearClip, camera.farClip);
        } else {
            projection = glm::perspective(camera.fov, resolvedAspect, camera.nearClip, camera.farClip);
        }

        return projection * view;
    }

    GPUMesh* SDL_GPU_Renderer::CreateGPUMesh(MeshData& mesh) {
        if (!mDevice) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] CreateGPUMesh called before Init");
            return nullptr;
        }

        if (mesh.vertices.empty() || mesh.indices.empty()) {
            CE_LOG(LogLevel::Warn, "[SDL_GPU Renderer] CreateGPUMesh called with an empty mesh");
            return nullptr;
        }

        auto* meshData = new SDLGPUMeshData();
        meshData->vertexCount = static_cast<uint32_t>(mesh.vertices.size());
        meshData->indexCount = static_cast<uint32_t>(mesh.indices.size());

        std::vector<GPUVertex3D> gpuVertices(mesh.vertices.size());
        for (size_t i = 0; i < mesh.vertices.size(); ++i) {
            const Vertex3D& src = mesh.vertices[i];
            gpuVertices[i] = GPUVertex3D{
                src.position,
                glm::length(src.normal) > 0.0001f ? glm::normalize(src.normal) : glm::vec3(0.0f, 1.0f, 0.0f),
                // Pack RGBA into a single uint32_t
                (static_cast<uint32_t>(src.colour.r)) | (static_cast<uint32_t>(src.colour.g) << 8) |
                    (static_cast<uint32_t>(src.colour.b) << 16) | (static_cast<uint32_t>(src.colour.a) << 24),
                src.uv, src.tangent, src.tangentSign};
        }

        SDL_GPUBufferCreateInfo vertexBufferInfo{};
        vertexBufferInfo.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
        vertexBufferInfo.size = static_cast<Uint32>(sizeof(GPUVertex3D) * gpuVertices.size());
        meshData->vertexBuffer = SDL_CreateGPUBuffer(mDevice, &vertexBufferInfo);

        SDL_GPUBufferCreateInfo indexBufferInfo{};
        indexBufferInfo.usage = SDL_GPU_BUFFERUSAGE_INDEX;
        indexBufferInfo.size = static_cast<Uint32>(sizeof(uint32_t) * mesh.indices.size());
        meshData->indexBuffer = SDL_CreateGPUBuffer(mDevice, &indexBufferInfo);

        if (!meshData->vertexBuffer || !meshData->indexBuffer) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] Failed to create mesh buffers");
            if (meshData->vertexBuffer)
                SDL_ReleaseGPUBuffer(mDevice, meshData->vertexBuffer);
            if (meshData->indexBuffer)
                SDL_ReleaseGPUBuffer(mDevice, meshData->indexBuffer);
            delete meshData;
            return nullptr;
        }

        SDL_GPUTransferBufferCreateInfo vertexTransferInfo{};
        vertexTransferInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
        vertexTransferInfo.size = static_cast<Uint32>(sizeof(GPUVertex3D) * gpuVertices.size());
        SDL_GPUTransferBuffer* vertexTransfer = SDL_CreateGPUTransferBuffer(mDevice, &vertexTransferInfo);

        SDL_GPUTransferBufferCreateInfo indexTransferInfo{};
        indexTransferInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
        indexTransferInfo.size = static_cast<Uint32>(sizeof(uint32_t) * mesh.indices.size());
        SDL_GPUTransferBuffer* indexTransfer = SDL_CreateGPUTransferBuffer(mDevice, &indexTransferInfo);

        if (!vertexTransfer || !indexTransfer) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] Failed to create mesh transfer buffers");
            if (vertexTransfer)
                SDL_ReleaseGPUTransferBuffer(mDevice, vertexTransfer);
            if (indexTransfer)
                SDL_ReleaseGPUTransferBuffer(mDevice, indexTransfer);
            SDL_ReleaseGPUBuffer(mDevice, meshData->vertexBuffer);
            SDL_ReleaseGPUBuffer(mDevice, meshData->indexBuffer);
            delete meshData;
            return nullptr;
        }

        void* mappedVertices = SDL_MapGPUTransferBuffer(mDevice, vertexTransfer, false);
        SDL_memcpy(mappedVertices, gpuVertices.data(), sizeof(GPUVertex3D) * gpuVertices.size());
        SDL_UnmapGPUTransferBuffer(mDevice, vertexTransfer);

        void* mappedIndices = SDL_MapGPUTransferBuffer(mDevice, indexTransfer, false);
        SDL_memcpy(mappedIndices, mesh.indices.data(), sizeof(uint32_t) * mesh.indices.size());
        SDL_UnmapGPUTransferBuffer(mDevice, indexTransfer);

        SDL_GPUCommandBuffer* commandBuffer = SDL_AcquireGPUCommandBuffer(mDevice);
        SDL_GPUCopyPass* copyPass = SDL_BeginGPUCopyPass(commandBuffer);

        SDL_GPUTransferBufferLocation vertexLocation{vertexTransfer, 0};
        SDL_GPUBufferRegion vertexRegion{meshData->vertexBuffer, 0, vertexTransferInfo.size};
        SDL_UploadToGPUBuffer(copyPass, &vertexLocation, &vertexRegion, true);

        SDL_GPUTransferBufferLocation indexLocation{indexTransfer, 0};
        SDL_GPUBufferRegion indexRegion{meshData->indexBuffer, 0, indexTransferInfo.size};
        SDL_UploadToGPUBuffer(copyPass, &indexLocation, &indexRegion, true);

        SDL_EndGPUCopyPass(copyPass);
        SDL_SubmitGPUCommandBuffer(commandBuffer);
        SDL_WaitForGPUIdle(mDevice);

        SDL_ReleaseGPUTransferBuffer(mDevice, vertexTransfer);
        SDL_ReleaseGPUTransferBuffer(mDevice, indexTransfer);

        auto* gpuMesh = new GPUMesh();
        gpuMesh->handle = meshData;
        gpuMesh->vertex_buffer = meshData->vertexBuffer;
        gpuMesh->index_buffer = meshData->indexBuffer;
        gpuMesh->vertex_count = meshData->vertexCount;
        gpuMesh->indice_count = meshData->indexCount;
        return gpuMesh;
    }

    MeshData SDL_GPU_Renderer::ReadbackMeshData(GPUMesh* mesh) {
        MeshData result;

        if (!mDevice || !mesh || !mesh->handle) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] Invalid mesh readback request");
            return result;
        }

        auto* mesh_data = static_cast<SDLGPUMeshData*>(mesh->handle);

        const Uint32 vertex_size = mesh_data->vertexCount * sizeof(GPUVertex3D);
        const Uint32 index_size = mesh_data->indexCount * sizeof(uint32_t);

        // Create download transfer buffers.
        SDL_GPUTransferBufferCreateInfo vertex_info{};
        vertex_info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD;
        vertex_info.size = vertex_size;

        SDL_GPUTransferBufferCreateInfo index_info{};
        index_info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD;
        index_info.size = index_size;

        SDL_GPUTransferBuffer* vertex_transfer = SDL_CreateGPUTransferBuffer(mDevice, &vertex_info);
        SDL_GPUTransferBuffer* index_transfer = SDL_CreateGPUTransferBuffer(mDevice, &index_info);

        if (!vertex_transfer || !index_transfer) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] Failed to create readback transfer buffers");

            if (vertex_transfer) SDL_ReleaseGPUTransferBuffer(mDevice, vertex_transfer);
            if (index_transfer) SDL_ReleaseGPUTransferBuffer(mDevice, index_transfer);

            return result;
        }

        // Acquire command buffer.
        SDL_GPUCommandBuffer* command_buffer = SDL_AcquireGPUCommandBuffer(mDevice);

        if (!command_buffer) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] Failed to acquire command buffer");

            SDL_ReleaseGPUTransferBuffer(mDevice, vertex_transfer);
            SDL_ReleaseGPUTransferBuffer(mDevice, index_transfer);

            return result;
        }

        // Copy GPU buffers into download transfer buffers.
        SDL_GPUCopyPass* copy_pass = SDL_BeginGPUCopyPass(command_buffer);

        SDL_GPUBufferRegion vertex_region{
            mesh_data->vertexBuffer,
            0,
            vertex_size,
        };

        SDL_GPUBufferRegion index_region{
            mesh_data->indexBuffer,
            0,
            index_size,
        };

        SDL_GPUTransferBufferLocation vertex_location{vertex_transfer, 0};
        SDL_GPUTransferBufferLocation index_location{index_transfer, 0};

        SDL_DownloadFromGPUBuffer(copy_pass, &vertex_region, &vertex_location);
        SDL_DownloadFromGPUBuffer(copy_pass, &index_region, &index_location);

        SDL_EndGPUCopyPass(copy_pass);

        // Submit and wait for completion.
        SDL_GPUFence* fence = SDL_SubmitGPUCommandBufferAndAcquireFence(command_buffer);

        if (!fence || !SDL_WaitForGPUFences(mDevice, true, &fence, 1)) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] GPU readback synchronization failed");

            if (fence) SDL_ReleaseGPUFence(mDevice, fence);

            SDL_ReleaseGPUTransferBuffer(mDevice, vertex_transfer);
            SDL_ReleaseGPUTransferBuffer(mDevice, index_transfer);

            return result;
        }

        SDL_ReleaseGPUFence(mDevice, fence);

        // Map download buffers.
        auto* vertices = static_cast<GPUVertex3D*>(
            SDL_MapGPUTransferBuffer(mDevice, vertex_transfer, false)
        );

        auto* indices = static_cast<uint32_t*>(
            SDL_MapGPUTransferBuffer(mDevice, index_transfer, false)
        );

        if (!vertices || !indices) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] Failed to map readback transfer buffers");

            if (vertices) SDL_UnmapGPUTransferBuffer(mDevice, vertex_transfer);
            if (indices) SDL_UnmapGPUTransferBuffer(mDevice, index_transfer);

            SDL_ReleaseGPUTransferBuffer(mDevice, vertex_transfer);
            SDL_ReleaseGPUTransferBuffer(mDevice, index_transfer);

            return result;
        }

        // Reconstruct vertices.
        result.vertices.resize(mesh_data->vertexCount);

        for (uint32_t i = 0; i < mesh_data->vertexCount; ++i) {
            const GPUVertex3D& src = vertices[i];
            Vertex3D& dst = result.vertices[i];

            dst.position = src.position;
            dst.normal = src.normal;

            dst.colour.r = static_cast<float>((src.color >> 0) & 0xFF) / 255.0f;
            dst.colour.g = static_cast<float>((src.color >> 8) & 0xFF) / 255.0f;
            dst.colour.b = static_cast<float>((src.color >> 16) & 0xFF) / 255.0f;
            dst.colour.a = static_cast<float>((src.color >> 24) & 0xFF) / 255.0f;

            dst.uv = src.uv;
            dst.tangent = src.tangent;
            dst.tangentSign = src.tangentSign;
        }

        // Reconstruct indices.
        result.indices.resize(mesh_data->indexCount);

        SDL_memcpy(
            result.indices.data(),
            indices,
            index_size
        );

        // Unmap and release transfer buffers.
        SDL_UnmapGPUTransferBuffer(mDevice, vertex_transfer);
        SDL_UnmapGPUTransferBuffer(mDevice, index_transfer);

        SDL_ReleaseGPUTransferBuffer(mDevice, vertex_transfer);
        SDL_ReleaseGPUTransferBuffer(mDevice, index_transfer);

        return result;
    }

    void SDL_GPU_Renderer::DestroyGPUMesh(GPUMesh* mesh) {
        if (!mesh) {
            return;
        }

        auto* meshData = static_cast<SDLGPUMeshData*>(mesh->handle);
        if (meshData && mDevice) {
            if (meshData->vertexBuffer) {
                SDL_ReleaseGPUBuffer(mDevice, meshData->vertexBuffer);
            }
            if (meshData->indexBuffer) {
                SDL_ReleaseGPUBuffer(mDevice, meshData->indexBuffer);
            }
            delete meshData;
        }

        delete mesh;
    }

    void SDL_GPU_Renderer::DrawMesh(GPUMesh* mesh, Material& material, const Transform3D& transform,
                                    [[maybe_unused]] bool error_tex) {
        if (!mFrameActive) {
            if (!mWarnedOutsideFrame) {
                CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] Can't draw mesh outside of BeginFrame/EndFrame");
                mWarnedOutsideFrame = true;
            }
            return;
        }

        auto* meshData = mesh ? static_cast<SDLGPUMeshData*>(mesh->handle) : nullptr;
        if (!meshData || !meshData->vertexBuffer || !meshData->indexBuffer || meshData->indexCount == 0) {
            return;
        }

        auto* albedoData =
            material.albedo && material.albedo->handle ? static_cast<SDLGPUTexData*>(material.albedo->handle) : nullptr;

        auto* normalData =
            material.normal && material.normal->handle ? static_cast<SDLGPUTexData*>(material.normal->handle) : nullptr;

        auto* mrData = material.metallicRoughnessTex && material.metallicRoughnessTex->handle
                           ? static_cast<SDLGPUTexData*>(material.metallicRoughnessTex->handle)
                           : nullptr;

        auto* emissionData = material.emissionTex && material.emissionTex->handle
            ? static_cast<SDLGPUTexData*>(material.emissionTex->handle)
            : nullptr;

        const glm::mat4 modelMatrix = BuildTransformMatrix(transform);
        const glm::mat4 normalMatrix = glm::inverseTranspose(modelMatrix);

        MeshDrawCommand command{};
        command.mesh = meshData;
        command.texture = albedoData;   // Slot 0: Albedo
        command.normaltex = normalData; // Slot 1: Normal
        command.mrtex = mrData;         // Slot 2: Metallic-Roughness
        command.sampler = albedoData ? albedoData->sampler : mWhiteSampler;
        SDL_GPU_Renderer_Shader* shader = mCurrentShader;
        command.emissiontex = emissionData;
        command.emissionColour = ToColourVec4(material.emissionColour);
        command.emissionStrength = material.emissionStrength;

        if (material.shader && material.shader->handle) {
            shader = static_cast<SDL_GPU_Renderer_Shader*>(material.shader->handle);
        }

        command.shader = shader;
        command.model = modelMatrix;
        command.normalMatrix = normalMatrix;
        command.tint = ToColourVec4(material.tint);
        command.materialProps = glm::vec4(material.roughness, material.metallic, 0.0f, 0.0f);
        command.isTransparent = material.isTransparent;
        command.isDoubleSided = material.isDoubleSided;
        command.distanceToCamera = glm::distance(mCamera3DState.position, transform.position);

        if (command.shader && command.shader->Mode != SDL_GPU_Renderer_Shader::PipelineMode::Mode3D) {
            command.shader->Mode = SDL_GPU_Renderer_Shader::PipelineMode::Mode3D;
            command.shader->Dirty = true;
        }

        m3DUsedInPass = true;
        mMeshCommands.push_back(command);
    }

    void SDL_GPU_Renderer::DrawMeshMat4(GPUMesh* mesh, Material& material, const glm::mat4& transform,
                                        [[maybe_unused]] bool error_tex) {
        if (!mFrameActive) {
            if (!mWarnedOutsideFrame) {
                CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] Can't draw mesh outside of BeginFrame/EndFrame");
                mWarnedOutsideFrame = true;
            }
            return;
        }

        auto* meshData = mesh ? static_cast<SDLGPUMeshData*>(mesh->handle) : nullptr;
        if (!meshData || !meshData->vertexBuffer || !meshData->indexBuffer || meshData->indexCount == 0) {
            return;
        }

        auto* albedoData =
            material.albedo && material.albedo->handle ? static_cast<SDLGPUTexData*>(material.albedo->handle) : nullptr;

        auto* normalData =
            material.normal && material.normal->handle ? static_cast<SDLGPUTexData*>(material.normal->handle) : nullptr;

        auto* mrData =
            material.metallicRoughnessTex && material.metallicRoughnessTex->handle
                ? static_cast<SDLGPUTexData*>(material.metallicRoughnessTex->handle)
                : nullptr;

        auto* emissionData =
            material.emissionTex && material.emissionTex->handle
                ? static_cast<SDLGPUTexData*>(material.emissionTex->handle)
                : nullptr;

        const glm::mat4 modelMatrix = transform;
        const glm::mat4 normalMatrix = glm::inverseTranspose(modelMatrix);

        MeshDrawCommand command{};
        command.mesh = meshData;
        command.texture = albedoData;
        command.normaltex = normalData;
        command.mrtex = mrData;
        command.emissiontex = emissionData;
        command.sampler = albedoData ? albedoData->sampler : mWhiteSampler;

        SDL_GPU_Renderer_Shader* shader = mCurrentShader;
        if (material.shader && material.shader->handle) {
            shader = static_cast<SDL_GPU_Renderer_Shader*>(material.shader->handle);
        }
        command.shader = shader;

        command.model = modelMatrix;
        command.normalMatrix = normalMatrix;
        command.tint = ToColourVec4(material.tint);
        command.materialProps = glm::vec4(material.roughness, material.metallic, 0.0f, 0.0f);
        command.emissionColour = ToColourVec4(material.emissionColour);
        command.emissionStrength = material.emissionStrength;
        command.isTransparent = material.isTransparent;
        command.isDoubleSided = material.isDoubleSided;
        command.distanceToCamera = glm::distance(mCamera3DState.position, glm::vec3(transform[3]));

        if (command.shader && command.shader->Mode != SDL_GPU_Renderer_Shader::PipelineMode::Mode3D) {
            command.shader->Mode = SDL_GPU_Renderer_Shader::PipelineMode::Mode3D;
            command.shader->Dirty = true;
        }

        m3DUsedInPass = true;
        mMeshCommands.push_back(command);
    }

    void SDL_GPU_Renderer::DrawSkybox(SDL_GPURenderPass* renderPass, const Camera3D& camera, float aspectRatio,
                                      int width, int height) {
        if (!renderPass || !mSkyboxPipeline || !mSkyboxMesh || !HasSkyboxTextures(GetSkyBoxState())) {
            return;
        }

        const CubeMap& skybox = GetSkyBoxState();

        const glm::mat4 viewProjection = BuildViewProjectionMatrix(camera, aspectRatio);
        Camera3DUniformData cameraUniform{};
        cameraUniform.viewProjection = viewProjection;
        cameraUniform.cameraPosition = glm::vec4(camera.position, 1.0f);
        SDL_PushGPUVertexUniformData(mCommandBuffer, 0, &cameraUniform, sizeof(cameraUniform));

        SDL_BindGPUGraphicsPipeline(renderPass, mSkyboxPipeline);

        const std::array<SkyboxFace, 6> faces = {{
            {skybox.front, {0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, 0.0f},
            {skybox.back, {0.0f, 0.0f, -1.0f}, {0.0f, glm::radians(180.0f), 0.0f}, 0.0f},
            {skybox.left, {-1.0f, 0.0f, 0.0f}, {0.0f, glm::radians(-90.0f), 0.0f}, 0.0f},
            {skybox.right, {1.0f, 0.0f, 0.0f}, {0.0f, glm::radians(90.0f), 0.0f}, 0.0f},
            {skybox.top,
            {0.0f, 1.0f, 0.0f},
            {glm::radians(-90.0f), glm::radians(90.0f), 0.0f},
            0.0f},
            {skybox.bottom,
            {0.0f, -1.0f, 0.0f},
            {glm::radians(90.0f), glm::radians(90.0f), 0.0f},
            0.0f},
        }};

        SDL_GPUBufferBinding vertexBinding{mSkyboxMesh->vertexBuffer, 0};
        SDL_GPUBufferBinding indexBinding{mSkyboxMesh->indexBuffer, 0};
        SDL_BindGPUVertexBuffers(renderPass, 0, &vertexBinding, 1);
        SDL_BindGPUIndexBuffer(renderPass, &indexBinding, SDL_GPU_INDEXELEMENTSIZE_32BIT);

        for (const auto& face : faces) {
            const Texture* faceTexture = face.texture;

            if (!faceTexture || !faceTexture->handle) {
                continue;
            }

            auto* faceData = static_cast<SDLGPUTexData*>(faceTexture->handle);
            if (!faceData || !faceData->gpuTex) {
                continue;
            }

            Transform3D faceTransform{};
            faceTransform.position = camera.position + face.offset;
            faceTransform.rotation = face.rotation;
            faceTransform.scale = glm::vec3(kSkyboxHalfExtent);

            Model3DUniformData modelUniform{};
            modelUniform.model = BuildTransformMatrix(faceTransform);
            modelUniform.normalMatrix = glm::inverseTranspose(modelUniform.model);
            SDL_PushGPUVertexUniformData(mCommandBuffer, 1, &modelUniform, sizeof(modelUniform));

            FragmentShaderUserData fragmentUniform{};
            fragmentUniform.sunDirectionEnabled = glm::vec4(0.0f, 0.0f, 0.0f, 0.0f);
            fragmentUniform.sunColourIntensity = glm::vec4(0.0f);
            fragmentUniform.ambientColourIntensity = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);
            fragmentUniform.materialTint = glm::vec4(1.0f);
            fragmentUniform.materialProps = glm::vec4(1.0f, 0.0f, 0.0f, 0.0f);
            fragmentUniform.cameraPositionShininess = glm::vec4(camera.position, 0.0f);
            fragmentUniform.normalExists = glm::vec4(0.0f);
            fragmentUniform.resolution =
                glm::vec4(static_cast<float>(width), static_cast<float>(height), aspectRatio, 0.0f);
            SDL_PushGPUFragmentUniformData(mCommandBuffer, 0, &fragmentUniform, sizeof(fragmentUniform));

            SDL_GPUTextureSamplerBinding binding{};
            binding.texture = faceData->gpuTex;
            binding.sampler = faceData->sampler ? faceData->sampler : mWhiteSampler;
            SDL_BindGPUFragmentSamplers(renderPass, 0, &binding, 1);
            SDL_DrawGPUIndexedPrimitives(renderPass, mSkyboxMesh->indexCount, 1, 0, 0, 0);
        }
    }

    void SDL_GPU_Renderer::ChangeCameraPos3D(const Transform3D& transform) {
        mCamera3DTransform = transform;
        mCamera3DState.position = transform.position;
        mCamera3DState.rotation = transform.rotation;
        mCamera3DState.useTarget = false;
    }

    void SDL_GPU_Renderer::SetCamera3D(const Camera3D& camera) {
        mCamera3DState = camera;
        mCamera3DTransform.position = camera.position;
        mCamera3DTransform.rotation = camera.rotation;
        mCamera3DTransform.scale = glm::vec3(1.0f);
    }

    void SDL_GPU_Renderer::BeginMode3D() {
        m3DModeActive = true;
        m2DModeActive = false;
        m3DUsedInPass = true;
    }

    void SDL_GPU_Renderer::EndMode3D() {
        m3DModeActive = false;
    }

    void SDL_GPU_Renderer::BeginMode2D() {
        m2DModeActive = true;
        m3DModeActive = false;
    }

    void SDL_GPU_Renderer::EndMode2D() {
        m2DModeActive = false;
    }

    void SDL_GPU_Renderer::DrawQueuedMeshes() {
        if (!mCommandBuffer || !m3DPipeline) {
            return;
        }

        SDL_GPUTexture* targetTexture = nullptr;
        SDL_GPUTexture* depthTexture = nullptr;
        int width = 1;
        int height = 1;
        bool alreadyCleared = false;

        if (mActiveRenderTarget != nullptr) {
            auto* rtData = static_cast<SDLGPURenderTargetData*>(mActiveRenderTarget->handle);
            if (!rtData || !rtData->texData || !rtData->texData->gpuTex) {
                return;
            }
            depthTexture = EnsureRenderTargetDepthTexture(*rtData);
            if (!depthTexture) {
                return;
            }
            targetTexture = rtData->texData->gpuTex;
            width = std::max(rtData->width, 1);
            height = std::max(rtData->height, 1);
            alreadyCleared = (rtData->lastClearedFrame == mFrameCounter);
            rtData->lastClearedFrame = mFrameCounter;
        } else {
            SDL_Window* window = SDL_GetWindowFromID(mWindowID);
            if (!window || !mRenderTexture.IsValid() || !EnsureDepthTexture(window) || !mDepthTexture) {
                return;
            }
            targetTexture = mRenderTexture.Get();
            depthTexture = mDepthTexture;
            width = std::max(static_cast<int>(pRenderSize.x), 1);
            height = std::max(static_cast<int>(pRenderSize.y), 1);
            alreadyCleared = mDefaultTargetClearedThisFrame;
            mDefaultTargetClearedThisFrame = true;
        }

        const LightingState lighting = GetLightingState();

        FragmentShaderLightingData lightUniform{};
        bool exceededLightLimit = false;
        const DirectionalLight* shadowLight = nullptr;

        for (const DirectionalLight& light : lighting.directionalLights) {
            if (!light.enabled) {
                continue;
            }
            if (!shadowLight) {
                shadowLight = &light;
            }
            if (lightUniform.lightCounts.x >= static_cast<int>(kMaxDirectionalLights)) {
                exceededLightLimit = true;
                continue;
            }
            const size_t index = static_cast<size_t>(lightUniform.lightCounts.x++);
            lightUniform.directionalLightDirection[index] = glm::vec4(light.direction, 1.0f);
            lightUniform.directionalLightColourIntensity[index] = glm::vec4(light.colour, light.intensity);
        }

        for (const PointLight& light : lighting.pointLights) {
            if (!light.enabled) {
                continue;
            }
            if (lightUniform.lightCounts.y >= static_cast<int>(kMaxPointLights)) {
                exceededLightLimit = true;
                continue;
            }
            const size_t index = static_cast<size_t>(lightUniform.lightCounts.y++);
            lightUniform.pointLightPositionRange[index] = glm::vec4(light.position, light.range);
            lightUniform.pointLightColourIntensity[index] = glm::vec4(light.colour, light.intensity);
        }

        for (const SpotLight& light : lighting.spotLights) {
            if (!light.enabled) {
                continue;
            }
            if (lightUniform.lightCounts.z >= static_cast<int>(kMaxSpotLights)) {
                exceededLightLimit = true;
                continue;
            }
            const size_t index = static_cast<size_t>(lightUniform.lightCounts.z++);
            lightUniform.spotLightPositionRange[index] = glm::vec4(light.position, light.range);
            lightUniform.spotLightDirectionInnerCutoff[index] = glm::vec4(light.direction, light.inner_cutoff);
            lightUniform.spotLightColourIntensity[index] = glm::vec4(light.colour, light.intensity);
            lightUniform.spotLightCutoffs[index] = glm::vec4(light.outer_cutoff, 0.0f, 0.0f, 0.0f);
        }
        if (exceededLightLimit && !mWarnedLightLimit) {
            CE_LOG(LogLevel::Warn,
                   "[SDL_GPU Renderer] The standard 3D shader supports at most 32 lights of each type; extra lights are ignored");
            mWarnedLightLimit = true;
        }

        ShadowShaderData shadowUniform{};
        if (shadowLight && mShadowPipeline && mShadowTexture &&
            glm::length(shadowLight->direction) > 0.0001f) {
            const glm::vec3 lightDirection = glm::normalize(shadowLight->direction);
            glm::vec3 cameraForward = mCamera3DState.useTarget
                                          ? mCamera3DState.target - mCamera3DState.position
                                          : ToQuaternion(mCamera3DState.rotation) * glm::vec3(0.0f, 0.0f, -1.0f);
            if (glm::length(cameraForward) <= 0.0001f) {
                cameraForward = glm::vec3(0.0f, 0.0f, -1.0f);
            }
            cameraForward = glm::normalize(cameraForward);

            const glm::vec3 shadowCenter = mCamera3DState.position + cameraForward * (kShadowExtent * 0.5f);
            const glm::vec3 up = std::abs(glm::dot(lightDirection, glm::vec3(0.0f, 1.0f, 0.0f))) > 0.99f
                                     ? glm::vec3(0.0f, 0.0f, 1.0f)
                                     : glm::vec3(0.0f, 1.0f, 0.0f);
            const glm::mat4 lightView =
                glm::lookAt(shadowCenter - lightDirection * (kShadowExtent * 2.0f), shadowCenter, up);
            const glm::mat4 lightProjection =
                glm::orthoRH_ZO(-kShadowExtent, kShadowExtent, -kShadowExtent, kShadowExtent,
                                0.1f, kShadowExtent * 4.0f);
            shadowUniform.lightViewProjection = lightProjection * lightView;
            shadowUniform.shadowParams.x = 1.0f;

            SDL_GPUDepthStencilTargetInfo shadowDepthTarget{};
            shadowDepthTarget.texture = mShadowTexture;
            shadowDepthTarget.clear_depth = 1.0f;
            shadowDepthTarget.load_op = SDL_GPU_LOADOP_CLEAR;
            shadowDepthTarget.store_op = SDL_GPU_STOREOP_STORE;
            shadowDepthTarget.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
            shadowDepthTarget.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;
            SDL_GPURenderPass* shadowPass = SDL_BeginGPURenderPass(mCommandBuffer, nullptr, 0, &shadowDepthTarget);
            if (!shadowPass) {
                CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] Failed to begin shadow render pass: {}", SDL_GetError());
                shadowUniform.shadowParams.x = 0.0f;
            } else {
                SDL_GPUViewport shadowViewport{};
                shadowViewport.w = static_cast<float>(kShadowMapResolution);
                shadowViewport.h = static_cast<float>(kShadowMapResolution);
                shadowViewport.max_depth = 1.0f;
                SDL_SetGPUViewport(shadowPass, &shadowViewport);
                SDL_BindGPUGraphicsPipeline(shadowPass, mShadowPipeline);
                Camera3DUniformData shadowCameraUniform{};
                shadowCameraUniform.viewProjection = shadowUniform.lightViewProjection;
                for (const MeshDrawCommand& command : mMeshCommands) {
                    if (!command.mesh || command.isTransparent) {
                        continue;
                    }
                    SDL_PushGPUVertexUniformData(mCommandBuffer, 0, &shadowCameraUniform,
                                                 sizeof(shadowCameraUniform));
                    Model3DUniformData shadowModelUniform{};
                    shadowModelUniform.model = command.model;
                    SDL_PushGPUVertexUniformData(mCommandBuffer, 1, &shadowModelUniform, sizeof(shadowModelUniform));
                    SDL_GPUBufferBinding vertexBinding{command.mesh->vertexBuffer, 0};
                    SDL_GPUBufferBinding indexBinding{command.mesh->indexBuffer, 0};
                    SDL_BindGPUVertexBuffers(shadowPass, 0, &vertexBinding, 1);
                    SDL_BindGPUIndexBuffer(shadowPass, &indexBinding, SDL_GPU_INDEXELEMENTSIZE_32BIT);
                    SDL_DrawGPUIndexedPrimitives(shadowPass, command.mesh->indexCount, 1, 0, 0, 0);
                }
                SDL_EndGPURenderPass(shadowPass);
            }
        }

        const float aspectRatio = static_cast<float>(width) / static_cast<float>(height);
        Camera3DUniformData cameraUniform{};
        cameraUniform.viewProjection = BuildViewProjectionMatrix(mCamera3DState, aspectRatio);
        cameraUniform.cameraPosition = glm::vec4(mCamera3DState.position, 1.0f);

        SDL_GPUColorTargetInfo colorTargetInfo{};
        colorTargetInfo.texture = targetTexture;
        colorTargetInfo.clear_color = mClearColor;
        colorTargetInfo.load_op = alreadyCleared ? SDL_GPU_LOADOP_LOAD : SDL_GPU_LOADOP_CLEAR;
        colorTargetInfo.store_op = SDL_GPU_STOREOP_STORE;

        SDL_GPUDepthStencilTargetInfo depthTargetInfo{};
        depthTargetInfo.texture = depthTexture;
        depthTargetInfo.clear_depth = 1.0f;
        depthTargetInfo.load_op = SDL_GPU_LOADOP_CLEAR;
        depthTargetInfo.store_op = SDL_GPU_STOREOP_DONT_CARE;
        depthTargetInfo.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
        depthTargetInfo.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;

        SDL_GPURenderPass* renderPass = SDL_BeginGPURenderPass(mCommandBuffer, &colorTargetInfo, 1, &depthTargetInfo);
        if (!renderPass) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] Failed to begin 3D render pass: {}", SDL_GetError());
            return;
        }

        SDL_GPUViewport sceneViewport{};
        sceneViewport.w = static_cast<float>(width);
        sceneViewport.h = static_cast<float>(height);
        sceneViewport.max_depth = 1.0f;
        SDL_SetGPUViewport(renderPass, &sceneViewport);

        if (HasSkyboxTextures(GetSkyBoxState()) && !alreadyCleared &&
            (mActiveRenderTarget == nullptr || m3DUsedInPass)) {
            DrawSkybox(renderPass, mCamera3DState, aspectRatio, width, height);
        }

        // Split opaque and transparent
        std::vector<const MeshDrawCommand*> opaqueCommands;
        std::vector<const MeshDrawCommand*> transparentCommands;
        opaqueCommands.reserve(mMeshCommands.size());
        transparentCommands.reserve(mMeshCommands.size());

        for (const auto& cmd : mMeshCommands) {
            if (cmd.isTransparent) {
                transparentCommands.push_back(&cmd);
            } else {
                opaqueCommands.push_back(&cmd);
            }
        }

        // Sort transparent: Back-to-Front
        std::sort(transparentCommands.begin(), transparentCommands.end(),
                  [](const MeshDrawCommand* a, const MeshDrawCommand* b) {
                      return a->distanceToCamera > b->distanceToCamera;
                  });

        bool lightUniformPushed = false;
        bool shadowUniformPushed = false;
        auto DrawCommand = [&](const MeshDrawCommand& command, bool isTransparentMode) {
            if (!command.mesh)
                return;

            SDL_GPUGraphicsPipeline* activePipeline = command.isDoubleSided
                                                        ? (isTransparentMode ? mTransparentDoubleSided3DPipeline
                                                                             : mDoubleSided3DPipeline)
                                                        : (isTransparentMode ? mTransparent3DPipeline : m3DPipeline);
            SDL_GPU_Renderer_Shader* activeShader = command.shader;

            if (activeShader) {
                if (activeShader->Mode != SDL_GPU_Renderer_Shader::PipelineMode::Mode3D) {
                    activeShader->Mode = SDL_GPU_Renderer_Shader::PipelineMode::Mode3D;
                    activeShader->Dirty = true;
                }

                if (activeShader->Dirty || !activeShader->Pipeline) {
                    auto shaderWrapper = Shader{activeShader, mBackend};
                    if (!CompileShaderProgram(&shaderWrapper)) {
                        CE_LOG(LogLevel::Warn, "[SDL_GPU Renderer] Falling back to default 3D shader");
                        activeShader = nullptr;
                    }
                }

                if (activeShader && activeShader->Pipeline) {
                    activePipeline = activeShader->Pipeline;
                }
            }

            SDL_BindGPUGraphicsPipeline(renderPass, activePipeline);
            if ((!activeShader || activeShader->UsesDefaultFragment) && !lightUniformPushed) {
                SDL_PushGPUFragmentUniformData(mCommandBuffer, 1, &lightUniform, sizeof(lightUniform));
                lightUniformPushed = true;
            }
            if ((!activeShader || activeShader->UsesDefaultFragment) && !shadowUniformPushed) {
                SDL_PushGPUFragmentUniformData(mCommandBuffer, 2, &shadowUniform, sizeof(shadowUniform));
                shadowUniformPushed = true;
            }

            Model3DUniformData modelUniform{};
            modelUniform.model = command.model;
            modelUniform.normalMatrix = command.normalMatrix;
            if (activeShader) {
                modelUniform.customMat4 = activeShader->CustomMat4;
                for (size_t i = 0; i < activeShader->CustomVec4.size(); ++i) {
                    modelUniform.customVec4[i] = activeShader->CustomVec4[i];
                }
                for (size_t i = 0; i < activeShader->CustomInt4.size(); ++i) {
                    modelUniform.customInt4[i] = activeShader->CustomInt4[i];
                }
            }
            SDL_PushGPUVertexUniformData(mCommandBuffer, 1, &modelUniform, sizeof(modelUniform));

            FragmentShaderUserData fragmentUniform{};
            fragmentUniform.ambientColourIntensity =
                glm::vec4(lighting.ambient.colour, lighting.ambient.intensity);
            fragmentUniform.materialTint = activeShader ? activeShader->Tint * command.tint : command.tint;
            fragmentUniform.materialProps = glm::vec4(std::clamp(command.materialProps.x, 0.0f, 1.0f),
                                                      std::clamp(command.materialProps.y, 0.0f, 1.0f), 0.0f, 0.0f);
            fragmentUniform.emissionColourStrength = glm::vec4(
                command.emissionColour.r,
                command.emissionColour.g,
                command.emissionColour.b,
                command.emissionStrength
            );
            
            fragmentUniform.cameraPositionShininess = glm::vec4(mCamera3DState.position, 0.0f);
            fragmentUniform.normalExists = glm::vec4((command.normaltex && command.normaltex->gpuTex) ? 1.0f : 0.0f);
            fragmentUniform.resolution =
                glm::vec4(static_cast<float>(width), static_cast<float>(height), aspectRatio, 0.0f);
            if (activeShader) {
                fragmentUniform.misc = activeShader->Misc;
                for (size_t i = 0; i < activeShader->CustomVec4.size(); ++i) {
                    fragmentUniform.customVec4[i] = activeShader->CustomVec4[i];
                }
                for (size_t i = 0; i < activeShader->CustomInt4.size(); ++i) {
                    fragmentUniform.customInt4[i] = activeShader->CustomInt4[i];
                }
            }
            SDL_PushGPUFragmentUniformData(mCommandBuffer, 0, &fragmentUniform, sizeof(fragmentUniform));

            const size_t baseSamplerCount =
                (!activeShader || activeShader->UsesDefaultFragment) ? 5 : 4;
            const size_t samplerCount = activeShader
                                            ? std::max<size_t>(baseSamplerCount, activeShader->FragmentSamplerCount)
                                            : baseSamplerCount;
            std::vector<SDL_GPUTextureSamplerBinding> bindings(samplerCount);

            for (size_t slot = 0; slot < samplerCount; ++slot) {
                bindings[slot].texture = mWhiteTex;
                bindings[slot].sampler = mWhiteSampler;
            }

            bindings[0].texture = (command.texture && command.texture->gpuTex) ? command.texture->gpuTex : mWhiteTex;
            bindings[0].sampler = command.sampler ? command.sampler : mWhiteSampler;
            bindings[1].texture =
                (command.normaltex && command.normaltex->gpuTex) ? command.normaltex->gpuTex : mDefaultNormalTex;
            bindings[1].sampler = command.sampler ? command.sampler : mWhiteSampler;
            bindings[2].texture = (command.mrtex && command.mrtex->gpuTex) ? command.mrtex->gpuTex : mWhiteTex;
            bindings[2].sampler = command.sampler ? command.sampler : mWhiteSampler;
            bindings[3].texture = (command.emissiontex && command.emissiontex->gpuTex)
                          ? command.emissiontex->gpuTex
                          : mWhiteTex;
            bindings[3].sampler = (command.emissiontex && command.emissiontex->sampler)
                                    ? command.emissiontex->sampler
                                    : mWhiteSampler;
            if (!activeShader || activeShader->UsesDefaultFragment) {
                bindings[4].texture = shadowUniform.shadowParams.x > 0.5f ? mShadowTexture : mWhiteTex;
                bindings[4].sampler = mWhiteSampler;
            }

            if (activeShader) {
                for (size_t slot = 0; slot < samplerCount && slot < activeShader->BoundTextures.size(); ++slot) {
                    if (slot == 4 && activeShader->UsesDefaultFragment) {
                        continue;
                    }
                    Texture* texture = activeShader->BoundTextures[slot];
                    if (texture && texture->handle) {
                        auto* texData = static_cast<SDLGPUTexData*>(texture->handle);
                        if (texData && texData->gpuTex) {
                            bindings[slot].texture = texData->gpuTex;
                            bindings[slot].sampler = texData->sampler ? texData->sampler : mWhiteSampler;
                        }
                    }
                }
            }

            SDL_BindGPUFragmentSamplers(renderPass, 0, bindings.data(), static_cast<Uint32>(samplerCount));
            SDL_GPUBufferBinding vertexBinding{command.mesh->vertexBuffer, 0};
            SDL_GPUBufferBinding indexBinding{command.mesh->indexBuffer, 0};
            SDL_BindGPUVertexBuffers(renderPass, 0, &vertexBinding, 1);
            SDL_BindGPUIndexBuffer(renderPass, &indexBinding, SDL_GPU_INDEXELEMENTSIZE_32BIT);
            SDL_DrawGPUIndexedPrimitives(renderPass, command.mesh->indexCount, 1, 0, 0, 0);
        };

        SDL_PushGPUVertexUniformData(mCommandBuffer, 0, &cameraUniform, sizeof(cameraUniform));

        // 1. Draw Opaque
        for (const auto* cmd : opaqueCommands) {
            DrawCommand(*cmd, false);
        }

        // 2. Draw Transparent
        for (const auto* cmd : transparentCommands) {
            DrawCommand(*cmd, true);
        }

        SDL_EndGPURenderPass(renderPass);
    }
} // namespace CE::Renderer::SDL_GPU_Renderer
