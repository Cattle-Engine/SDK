#include "imgui_impl_sdlgpu3.h"

#include "ce_runtime/rendering/renderers/sdl_gpu_renderer.hpp"
#include "ce_runtime/common/tracelog.hpp"

namespace CE::Renderer::SDL_GPU_Renderer {
    glm::vec2 SDL_GPU_Renderer::GetActiveRenderTargetSize() const {
        if (mActiveRenderTarget != nullptr) {
            return glm::vec2(
                static_cast<float>(std::max(mActiveRenderTarget->width, 1)),
                static_cast<float>(std::max(mActiveRenderTarget->height, 1))
            );
        }

        return glm::vec2(
            std::max(pRenderSize.x, 1.0f),
            std::max(pRenderSize.y, 1.0f)
        );
    }

    void SDL_GPU_Renderer::Update2DCameraMatrix() {
        const glm::vec2 target_size = GetActiveRenderTargetSize();
        mMVP = Utils::GetCameraMatrix(mCamera2D, target_size.x, target_size.y);
    }

    void SDL_GPU_Renderer::MapFrameTransferBuffers() {
        if (mTransferBuffersMapped || !mDevice) {
            return;
        }

        mMappedVerts = static_cast<Vertex*>(SDL_MapGPUTransferBuffer(mDevice, mTransferVerts, true));
        mMappedIndices = static_cast<uint16_t*>(SDL_MapGPUTransferBuffer(mDevice, mTransferIdx, true));
        mMappedTexVerts = static_cast<Vertex*>(SDL_MapGPUTransferBuffer(mDevice, mTransferTexVerts, true));
        mMappedTexIndices = static_cast<uint16_t*>(SDL_MapGPUTransferBuffer(mDevice, mTransferTexIdx, true));
        mTransferBuffersMapped = true;
    }

    void SDL_GPU_Renderer::UnmapFrameTransferBuffers() {
        if (!mTransferBuffersMapped || !mDevice) {
            return;
        }

        SDL_UnmapGPUTransferBuffer(mDevice, mTransferVerts);
        SDL_UnmapGPUTransferBuffer(mDevice, mTransferIdx);
        SDL_UnmapGPUTransferBuffer(mDevice, mTransferTexVerts);
        SDL_UnmapGPUTransferBuffer(mDevice, mTransferTexIdx);
        mMappedVerts = nullptr;
        mMappedIndices = nullptr;
        mMappedTexVerts = nullptr;
        mMappedTexIndices = nullptr;
        mTransferBuffersMapped = false;
    }

    RenderTexture* SDL_GPU_Renderer::GetActiveRenderTarget() const {
        return mActiveRenderTarget;
    }

    void SDL_GPU_Renderer::BeginRenderTarget(RenderTexture* renderTexture) {
        if (!mFrameActive || !mCommandBuffer) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] Can't call BeginRenderTarget outside BeginFrame/EndFrame!");
            return;
        }

        if (renderTexture != nullptr) {
            if (renderTexture->backend != mBackend || !renderTexture->IsValid()) {
                CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] BeginRenderTarget called with invalid RenderTexture");
                return;
            }
            auto* rtData = static_cast<SDLGPURenderTargetData*>(renderTexture->handle);
            if (!rtData || !rtData->texData || !rtData->texData->gpuTex) {
                CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] BeginRenderTarget RenderTexture has null GPU handle");
                return;
            }
        }

        FlushActiveRenderTargetPass(true, false);

        mRenderTargetStack.push_back({mActiveRenderTarget, m2DModeActive, m3DModeActive});
        mActiveRenderTarget = renderTexture;
        Update2DCameraMatrix();
    }

    void SDL_GPU_Renderer::EndRenderTarget() {
        if (!mFrameActive || !mCommandBuffer) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] Can't call EndRenderTarget outside BeginFrame/EndFrame!");
            return;
        }

        if (mRenderTargetStack.empty()) {
            CE_LOG(LogLevel::Warn, "[SDL_GPU Renderer] EndRenderTarget called without a matching BeginRenderTarget");
            return;
        }

        FlushActiveRenderTargetPass(true, true);

        const RenderTargetStackEntry prev = mRenderTargetStack.back();
        mRenderTargetStack.pop_back();
        mActiveRenderTarget = prev.target;
        m2DModeActive = prev.was2DModeActive;
        m3DModeActive = prev.was3DModeActive;
        Update2DCameraMatrix();
    }

    void SDL_GPU_Renderer::FlushActiveRenderTargetPass(bool remapTransferBuffers, bool ensureTargetCleared) {
        if (!mFrameActive || !mCommandBuffer) {
            return;
        }

        SDL_GPUTexture* targetTexture = nullptr;
        SDLGPURenderTargetData* rtData = nullptr;
        bool alreadyCleared = false;

        if (mActiveRenderTarget != nullptr) {
            rtData = static_cast<SDLGPURenderTargetData*>(mActiveRenderTarget->handle);
            if (!rtData || !rtData->texData || !rtData->texData->gpuTex) {
                mPrimitiveBatches.clear();
                mTexBatches.clear();
                mMeshCommands.clear();
                mVertCount = 0;
                mIndexCount = 0;
                mTexVertCount = 0;
                mTexIndexCount = 0;
                m3DUsedInPass = false;
                if (!remapTransferBuffers) {
                    UnmapFrameTransferBuffers();
                }
                return;
            }
            targetTexture = rtData->texData->gpuTex;
            alreadyCleared = (rtData->lastClearedFrame == mFrameCounter);
        } else {
            if (!mRenderTexture.IsValid()) {
                if (!remapTransferBuffers) {
                    UnmapFrameTransferBuffers();
                }
                return;
            }
            targetTexture = mRenderTexture.Get();
            alreadyCleared = mDefaultTargetClearedThisFrame;
        }

        const CubeMap& skyboxState = GetSkyBoxState();
        const bool hasSkybox =
            skyboxState.front ||
            skyboxState.back ||
            skyboxState.left ||
            skyboxState.right ||
            skyboxState.top ||
            skyboxState.bottom;

        const bool has2D = (mIndexCount > 0 || mTexIndexCount > 0);
        const bool shouldRun3D =
            !mMeshCommands.empty() ||
            (hasSkybox && !alreadyCleared && (mActiveRenderTarget == nullptr || m3DUsedInPass));
        const bool needsClear = ensureTargetCleared && !alreadyCleared;

        if (!has2D && !shouldRun3D && !needsClear) {
            if (!remapTransferBuffers) {
                UnmapFrameTransferBuffers();
            }
            m3DUsedInPass = false;
            return;
        }

        if (has2D) {
            UnmapFrameTransferBuffers();

            SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(mCommandBuffer);
            if (copy) {
                if (mIndexCount > 0) {
                    const size_t vSize = sizeof(Vertex) * mVertCount;
                    const size_t iSize = sizeof(uint16_t) * mIndexCount;

                    SDL_GPUTransferBufferLocation vLoc{mTransferVerts, 0};
                    SDL_GPUBufferRegion vReg{mVertexBuffer, 0, static_cast<Uint32>(vSize)};
                    SDL_UploadToGPUBuffer(copy, &vLoc, &vReg, true);

                    SDL_GPUTransferBufferLocation iLoc{mTransferIdx, 0};
                    SDL_GPUBufferRegion iReg{mIndexBuffer, 0, static_cast<Uint32>(iSize)};
                    SDL_UploadToGPUBuffer(copy, &iLoc, &iReg, true);
                }

                if (mTexIndexCount > 0) {
                    const size_t vSize = sizeof(Vertex) * mTexVertCount;
                    const size_t iSize = sizeof(uint16_t) * mTexIndexCount;

                    SDL_GPUTransferBufferLocation vLoc{mTransferTexVerts, 0};
                    SDL_GPUBufferRegion vReg{mTexVertexBuffer, 0, static_cast<Uint32>(vSize)};
                    SDL_UploadToGPUBuffer(copy, &vLoc, &vReg, true);

                    SDL_GPUTransferBufferLocation iLoc{mTransferTexIdx, 0};
                    SDL_GPUBufferRegion iReg{mTexIndexBuffer, 0, static_cast<Uint32>(iSize)};
                    SDL_UploadToGPUBuffer(copy, &iLoc, &iReg, true);
                }

                SDL_EndGPUCopyPass(copy);
            }
        } else if (!remapTransferBuffers) {
            UnmapFrameTransferBuffers();
        }

        if (shouldRun3D) {
            DrawQueuedMeshes();
            mMeshCommands.clear();
            alreadyCleared = (rtData != nullptr)
                                 ? (rtData->lastClearedFrame == mFrameCounter)
                                 : mDefaultTargetClearedThisFrame;
        }

        if (has2D || !alreadyCleared) {
            SDL_GPUColorTargetInfo colorTargetInfo{};
            colorTargetInfo.texture = targetTexture;
            colorTargetInfo.clear_color = mClearColor;
            colorTargetInfo.load_op = alreadyCleared ? SDL_GPU_LOADOP_LOAD : SDL_GPU_LOADOP_CLEAR;
            colorTargetInfo.store_op = SDL_GPU_STOREOP_STORE;

            if (rtData != nullptr) {
                rtData->lastClearedFrame = mFrameCounter;
            } else {
                mDefaultTargetClearedThisFrame = true;
            }

            SDL_GPU_Renderer_Shader* savedShader = mCurrentShader;

            mRenderPass = SDL_BeginGPURenderPass(
                mCommandBuffer,
                &colorTargetInfo,
                1,
                nullptr
            );

            if (mRenderPass) {
                BindActivePipeline();
                PushActiveShaderUniforms();
                BindShaderSamplers(mWhiteTex, mWhiteSampler);

                if (mIndexCount > 0) {
                    SDL_GPUBufferBinding vBind{mVertexBuffer, 0};
                    SDL_GPUBufferBinding iBind{mIndexBuffer, 0};

                    SDL_BindGPUVertexBuffers(
                        mRenderPass,
                        0,
                        &vBind,
                        1
                    );

                    SDL_BindGPUIndexBuffer(
                        mRenderPass,
                        &iBind,
                        SDL_GPU_INDEXELEMENTSIZE_16BIT
                    );

                    for (const auto& batch : mPrimitiveBatches) {
                        if (batch.idxCount == 0) {
                            continue;
                        }

                        mCurrentShader = batch.shader;

                        BindActivePipeline();
                        PushActiveShaderUniforms();
                        BindShaderSamplers(mWhiteTex, mWhiteSampler);

                        SDL_DrawGPUIndexedPrimitives(
                            mRenderPass,
                            batch.idxCount,
                            1,
                            batch.idxOffset,
                            0,
                            0
                        );
                    }
                }

                for (const auto& batch : mTexBatches) {
                    if (batch.idxCount == 0) {
                        continue;
                    }

                    if (!batch.texture || !batch.texture->gpuTex) {
                        continue;
                    }

                    mCurrentShader = batch.shader;

                    BindActivePipeline();
                    PushActiveShaderUniforms();
                    BindShaderSamplers(
                        batch.texture->gpuTex,
                        batch.sampler
                    );

                    SDL_GPUBufferBinding vBind{mTexVertexBuffer, 0};
                    SDL_GPUBufferBinding iBind{mTexIndexBuffer, 0};

                    SDL_BindGPUVertexBuffers(
                        mRenderPass,
                        0,
                        &vBind,
                        1
                    );

                    SDL_BindGPUIndexBuffer(
                        mRenderPass,
                        &iBind,
                        SDL_GPU_INDEXELEMENTSIZE_16BIT
                    );

                    SDL_DrawGPUIndexedPrimitives(
                        mRenderPass,
                        batch.idxCount,
                        1,
                        batch.idxOffset,
                        0,
                        0
                    );
                }

                SDL_EndGPURenderPass(mRenderPass);
                mRenderPass = nullptr;
            }

            mCurrentShader = savedShader;
        }

        mVertCount = 0;
        mIndexCount = 0;
        mTexVertCount = 0;
        mTexIndexCount = 0;
        mPrimitiveBatches.clear();
        mTexBatches.clear();
        mMeshCommands.clear();
        mCurrentPrimitiveShader = nullptr;
        mCurrentTex = nullptr;
        mCurrentTexSampler = nullptr;
        m3DUsedInPass = false;

        if (remapTransferBuffers) {
            MapFrameTransferBuffers();
        }
    }

    int SDL_GPU_Renderer::BeginFrame(SDL_Window* window) {
        mWarnedOutsideFrame = false;
        mCommandBuffer = SDL_AcquireGPUCommandBuffer(mDevice);
        if (mCommandBuffer == nullptr) {
            CE_LOG(LogLevel::Fatal, "[SDL_GPU Renderer] Failed to acquire command buffer");
            return 1;
        }

        mFrameCounter++;
        mActiveRenderTarget = nullptr;
        mRenderTargetStack.clear();
        mDefaultTargetClearedThisFrame = false;
        m3DUsedInPass = false;
        Update2DCameraMatrix();

        mSwapchainTexture = nullptr;
        if (!SDL_WaitAndAcquireGPUSwapchainTexture(mCommandBuffer, window, &mSwapchainTexture, NULL, NULL)) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] Failed to acquire swapchain texture: {}", SDL_GetError());
            return 2;
        }

        if (mSwapchainTexture == nullptr) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] Swapchain texture was nullptr!");
            return 3;
        }
        mVertCount = 0;
        mIndexCount = 0;

        mTexVertCount = 0;
        mTexIndexCount = 0;

        mPrimitiveBatches.clear();
        mTexBatches.clear();
        mMeshCommands.clear();
        mCurrentPrimitiveShader = nullptr;
        mCurrentTex = nullptr;
        mCurrentTexSampler = nullptr;
        m3DModeActive = false;
        m2DModeActive = false;
        mTransferBuffersMapped = false;

        MapFrameTransferBuffers();
        mFrameActive = true;
        return 0;
    }

    int SDL_GPU_Renderer::EndFrame([[maybe_unused]] SDL_Window* window) {
        if (!mFrameActive || !mCommandBuffer) {
            return 1;
        }

        if (!mRenderTargetStack.empty()) {
            CE_LOG(LogLevel::Warn, "[SDL_GPU Renderer] Unclosed render target(s) at EndFrame; restoring default target");
            while (!mRenderTargetStack.empty()) {
                EndRenderTarget();
            }
        }

        FlushActiveRenderTargetPass(false, true);
        mCurrentShader = nullptr;

        SDL_GPUColorTargetInfo upscaleTarget{};
        upscaleTarget.texture = mSwapchainTexture;
        upscaleTarget.clear_color = mClearColor;
        upscaleTarget.load_op = SDL_GPU_LOADOP_CLEAR;
        upscaleTarget.store_op = SDL_GPU_STOREOP_STORE;

        SDL_GPURenderPass* upscalePass = SDL_BeginGPURenderPass(
            mCommandBuffer,
            &upscaleTarget,
            1,
            nullptr
        );

        SDL_BindGPUGraphicsPipeline(upscalePass, mUpscalePipeline);
        const SDL_GPUTextureSamplerBinding renderTextureBinding{
            .texture = mRenderTexture.Get(),
            .sampler = mWhiteSampler,
        };
        SDL_BindGPUFragmentSamplers(upscalePass, 0, &renderTextureBinding, 1);
        SDL_DrawGPUPrimitives(upscalePass, 3, 1, 0, 0);

        SDL_EndGPURenderPass(upscalePass);

        if (mPendingImGuiDrawData && mSwapchainTexture) {
            ImGui::SetCurrentContext(mImguicontext);

            ImGui_ImplSDLGPU3_PrepareDrawData(
                mPendingImGuiDrawData,
                mCommandBuffer
            );

            SDL_GPUColorTargetInfo uiTarget{};
            uiTarget.texture = mSwapchainTexture;
            uiTarget.load_op = SDL_GPU_LOADOP_LOAD;
            uiTarget.store_op = SDL_GPU_STOREOP_STORE;

            SDL_GPURenderPass* uiPass = SDL_BeginGPURenderPass(
                mCommandBuffer,
                &uiTarget,
                1,
                nullptr
            );

            ImGui_ImplSDLGPU3_RenderDrawData(
                mPendingImGuiDrawData,
                mCommandBuffer,
                uiPass
            );

            SDL_EndGPURenderPass(uiPass);
        }

        SDL_SubmitGPUCommandBuffer(mCommandBuffer);

        mCommandBuffer = nullptr;
        mPendingImGuiDrawData = nullptr;
        mSwapchainTexture = nullptr;

        mMappedVerts = nullptr;
        mMappedIndices = nullptr;
        mMappedTexVerts = nullptr;
        mMappedTexIndices = nullptr;
        mTransferBuffersMapped = false;
        mActiveRenderTarget = nullptr;
        mRenderTargetStack.clear();

        mFrameActive = false;

        ProcessDeferredDeletions();

        return 0;
    }
}
