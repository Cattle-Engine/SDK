#include <SDL3/SDL_gpu.h>
#include <SDL3_image/SDL_image.h>

#include "ce_runtime/rendering/renderer.hpp"
#include "ce_runtime/rendering/renderers/sdl_gpu_renderer.hpp"
#include "ce_runtime/common/tracelog.hpp"

namespace CE::Renderer::SDL_GPU_Renderer {
    namespace {
        SDL_GPUSampler* CreateSampler(
            SDL_GPUDevice* device, 
            SDL_GPUFilter filter,
            SDL_GPUSamplerAddressMode addressMode
        ) {
            SDL_GPUSamplerCreateInfo samp_info{};
            samp_info.min_filter = filter;
            samp_info.mag_filter = filter;
            samp_info.address_mode_u = addressMode;
            samp_info.address_mode_v = addressMode;
            samp_info.address_mode_w = addressMode;
            samp_info.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
            samp_info.min_lod = 0.0f;
            samp_info.max_lod = 0.0f;
            return SDL_CreateGPUSampler(device, &samp_info);
        }

        SDL_GPUFilter ToSDLFilter(TextureFilter filter) {
            switch (filter) {
                case TextureFilter::Nearest:
                    return SDL_GPU_FILTER_NEAREST;
                case TextureFilter::Linear:
                default:
                    return SDL_GPU_FILTER_LINEAR;
            }
        }

        SDL_GPUSamplerAddressMode ToSDLWrap(TextureWrap wrap) {
            switch (wrap) {
                case TextureWrap::Repeat:
                    return SDL_GPU_SAMPLERADDRESSMODE_REPEAT;
                case TextureWrap::MirroredRepeat:
                    return SDL_GPU_SAMPLERADDRESSMODE_MIRRORED_REPEAT;
                case TextureWrap::Clamp:
                default:
                    return SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
            }
        }
    }

    Texture* SDL_GPU_Renderer::LoadTex(
        const char* path, 
        TextureFilter filter,
        TextureWrap wrap
    ) {
        CE::Common::FS::VFS::VFS& vfs = *mVFS;

        uint64_t sz = 0;
        if (!vfs.GetFileSize(path, sz) || sz == 0) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] VFS could not stat '{}' (missing or empty)", path);
            return nullptr;
        }

        auto vf = vfs.OpenFile(path);
        if (!vf) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] VFS could not open '{}'", path);
            return nullptr;
        }

        std::vector<uint8_t> file_bytes((size_t)sz);
        if (!vf->Read(file_bytes.data(), file_bytes.size())) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] VFS could not read '{}'", path);
            return nullptr;
        }

        SDL_IOStream* mem = SDL_IOFromConstMem(file_bytes.data(), file_bytes.size());
        if (!mem) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] SDL_IOFromConstMem failed: {}", SDL_GetError());
            return nullptr;
        }

        SDL_Surface* surface = IMG_Load_IO(mem, true);
        if (!surface) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] IMG_Load_IO failed for '{}': {}", path, SDL_GetError());
            return nullptr;
        }

        SDL_Surface* converted = SDL_ConvertSurface(surface, SDL_PIXELFORMAT_RGBA32);
        SDL_DestroySurface(surface);
        if (!converted) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] SDL_ConvertSurface failed: {}", SDL_GetError());
            return nullptr;
        }

        int w = converted->w;
        int h = converted->h;
        auto data_size = static_cast<size_t>(w * h * 4);

        SDL_GPUTextureCreateInfo tex_info{};
        tex_info.type = SDL_GPU_TEXTURETYPE_2D;
        tex_info.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
        tex_info.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
        tex_info.width = (Uint32)w;
        tex_info.height = (Uint32)h;
        tex_info.layer_count_or_depth = 1;
        tex_info.num_levels = 1;

        SDL_GPUTexture* gpu_tex = SDL_CreateGPUTexture(mDevice, &tex_info);
        if (!gpu_tex) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] SDL_CreateGPUTexture failed: {}", SDL_GetError());
            SDL_DestroySurface(converted);
            return nullptr;
        }

        SDL_GPUTransferBufferCreateInfo tb_info{};
        tb_info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
        tb_info.size = (Uint32)data_size;

        SDL_GPUTransferBuffer* tb = SDL_CreateGPUTransferBuffer(mDevice, &tb_info);
        void* mapped = SDL_MapGPUTransferBuffer(mDevice, tb, false);
        SDL_memcpy(mapped, converted->pixels, data_size);
        SDL_UnmapGPUTransferBuffer(mDevice, tb);
        SDL_DestroySurface(converted);

        SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(mDevice);
        SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(cmd);

        SDL_GPUTextureTransferInfo src{};
        src.transfer_buffer = tb;
        src.offset = 0;
        src.pixels_per_row = (Uint32)w;
        src.rows_per_layer = (Uint32)h;

        SDL_GPUTextureRegion dst{};
        dst.texture = gpu_tex;
        dst.w = (Uint32)w;
        dst.h = (Uint32)h;
        dst.d = 1;

        SDL_UploadToGPUTexture(copy, &src, &dst, false);
        SDL_EndGPUCopyPass(copy);
        SDL_SubmitGPUCommandBuffer(cmd);
        SDL_ReleaseGPUTransferBuffer(mDevice, tb);

        SDLGPUTexData* data = new SDLGPUTexData();
        data->gpuTex = gpu_tex;
        data->sampler = CreateSampler(
            mDevice,
            ToSDLFilter(filter),
            ToSDLWrap(wrap)
        );

        data->repeatSampler = CreateSampler(
            mDevice,
            ToSDLFilter(filter),
            SDL_GPU_SAMPLERADDRESSMODE_REPEAT
        );

        if (!data->sampler || !data->repeatSampler) {
            if (data->sampler) {
                SDL_ReleaseGPUSampler(mDevice, data->sampler);
            }
            if (data->repeatSampler) {
                SDL_ReleaseGPUSampler(mDevice, data->repeatSampler);
            }

            SDL_ReleaseGPUTexture(mDevice, gpu_tex);
            delete data;

            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] Failed to create texture samplers: {}", SDL_GetError());
            return nullptr;
        }

        auto* tex = new Texture();
        tex->handle = data;
        tex->width = w;
        tex->height = h;
        tex->format = TextureFormat::RGBA8;
        tex->backend = mBackend;
        return tex;
    }

    Texture* SDL_GPU_Renderer::CreateTextureFromData(
        int width, int height, 
        const void* pixels, 
        TextureFormat format,
        int pitch, 
        TextureFilter filter, TextureWrap wrap,
        TextureUploadBatch* batch
    ) {
        if (!mDevice) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] CreateTextureFromData called before Init()");
            return nullptr;
        }

        if (width <= 0 || height <= 0) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] CreateTextureFromData invalid size {}x{}", width, height);
            return nullptr;
        }

        if (!pixels) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] CreateTextureFromData pixels was null");
            return nullptr;
        }

        auto bytes_per_pixel_for = [](TextureFormat fmt) -> int {
            switch (fmt) {
            case TextureFormat::RGBA8:
                return 4;
            case TextureFormat::RGB8:
                return 3;
            case TextureFormat::R8:
                return 1;
            default:
                return 0;
            }
        };

        const int src_bpp = bytes_per_pixel_for(format);
        if (src_bpp == 0) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] CreateTextureFromData unsupported format {}", (int)format);
            return nullptr;
        }

        const int src_pitch_bytes = (pitch > 0) ? pitch : (width * src_bpp);
        if (src_pitch_bytes < width * src_bpp) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] CreateTextureFromData pitch {} too small for {}x{}x{}",
                   src_pitch_bytes, width, height, src_bpp);
            return nullptr;
        }
        if ((src_pitch_bytes % src_bpp) != 0) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] CreateTextureFromData pitch {} not divisible by bpp {}",
                   src_pitch_bytes, src_bpp);
            return nullptr;
        }

        const Uint32 src_pixels_per_row = (Uint32)(src_pitch_bytes / src_bpp);

        std::vector<uint8_t> converted;
        const uint8_t* upload_ptr = static_cast<const uint8_t*>(pixels);
        Uint32 upload_pixels_per_row = src_pixels_per_row;
        Uint32 upload_width = (Uint32)width;
        Uint32 upload_height = (Uint32)height;

        SDL_GPUTextureFormat gpu_format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;

        if (format != TextureFormat::RGBA8) {
            converted.resize((size_t)width * (size_t)height * 4);
            const uint8_t* src = static_cast<const uint8_t*>(pixels);

            for (int row = 0; row < height; ++row) {
                const uint8_t* src_row = src + ((size_t)row * (size_t)src_pitch_bytes);
                uint8_t* dst_row = converted.data() + ((size_t)row * (size_t)width * 4);

                if (format == TextureFormat::RGB8) {
                    for (int col = 0; col < width; ++col) {
                        const uint8_t* s = src_row + ((size_t)col * 3);
                        uint8_t* d = dst_row + ((size_t)col * 4);
                        d[0] = s[0];
                        d[1] = s[1];
                        d[2] = s[2];
                        d[3] = 255;
                    }
                } else {
                    for (int col = 0; col < width; ++col) {
                        const uint8_t v = src_row[col];
                        uint8_t* d = dst_row + ((size_t)col * 4);
                        d[0] = v;
                        d[1] = v;
                        d[2] = v;
                        d[3] = 255;
                    }
                }
            }

            upload_ptr = converted.data();
            upload_pixels_per_row = (Uint32)width;
        }

        SDL_GPUTextureCreateInfo tex_info{};
        tex_info.type = SDL_GPU_TEXTURETYPE_2D;
        tex_info.format = gpu_format;
        tex_info.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
        tex_info.width = upload_width;
        tex_info.height = upload_height;
        tex_info.layer_count_or_depth = 1;
        tex_info.num_levels = 1;

        SDL_GPUTexture* gpu_tex = SDL_CreateGPUTexture(mDevice, &tex_info);
        if (!gpu_tex) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] SDL_CreateGPUTexture failed: {}", SDL_GetError());
            return nullptr;
        }

        const size_t upload_bytes_per_row = (size_t)upload_pixels_per_row * 4;
        const size_t upload_size = upload_bytes_per_row * (size_t)height;

        SDL_GPUTransferBufferCreateInfo tb_info{};
        tb_info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
        tb_info.size = (Uint32)upload_size;

        SDL_GPUTransferBuffer* tb = SDL_CreateGPUTransferBuffer(mDevice, &tb_info);
        if (!tb) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] SDL_CreateGPUTransferBuffer failed: {}", SDL_GetError());
            SDL_ReleaseGPUTexture(mDevice, gpu_tex);
            return nullptr;
        }

        void* mapped = SDL_MapGPUTransferBuffer(mDevice, tb, false);
        if (!mapped) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] SDL_MapGPUTransferBuffer failed: {}", SDL_GetError());
            SDL_ReleaseGPUTransferBuffer(mDevice, tb);
            SDL_ReleaseGPUTexture(mDevice, gpu_tex);
            return nullptr;
        }

        SDL_memcpy(mapped, upload_ptr, upload_size);
        SDL_UnmapGPUTransferBuffer(mDevice, tb);

        SDLTextureUploadBatchData* batch_data = batch ? static_cast<SDLTextureUploadBatchData*>(batch->handle) : nullptr;

        SDL_GPUCommandBuffer* cmd = batch_data ? batch_data->cmd : SDL_AcquireGPUCommandBuffer(mDevice);

        SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(cmd);

        SDL_GPUTextureTransferInfo src{};
        src.transfer_buffer = tb;
        src.offset = 0;
        src.pixels_per_row = upload_pixels_per_row;
        src.rows_per_layer = (Uint32)height;

        SDL_GPUTextureRegion dst{};
        dst.texture = gpu_tex;
        dst.w = upload_width;
        dst.h = upload_height;
        dst.d = 1;

        SDL_UploadToGPUTexture(copy, &src, &dst, false);
        SDL_EndGPUCopyPass(copy);

        if (batch_data) {
            batch_data->pendingTBs.push_back(tb);
        } else {
            SDL_GPUFence* fence = SDL_SubmitGPUCommandBufferAndAcquireFence(cmd);

            if (!fence) {
                CE_LOG(LogLevel::Error,
                    "[SDL_GPU Renderer] Failed to acquire GPU fence: {}",
                    SDL_GetError());

                SDL_ReleaseGPUTransferBuffer(mDevice, tb);
                return nullptr;
            }

            if (!SDL_WaitForGPUFences(mDevice, true, &fence, 1)) {
                CE_LOG(LogLevel::Error,
                    "[SDL_GPU Renderer] Failed waiting for GPU fence: {}",
                    SDL_GetError());
            }

            SDL_ReleaseGPUFence(mDevice, fence);
            SDL_ReleaseGPUTransferBuffer(mDevice, tb);
        }

        SDLGPUTexData* data = new SDLGPUTexData();
        data->gpuTex = gpu_tex;
        
        data->sampler = CreateSampler(
            mDevice,
            ToSDLFilter(filter),
            SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE
        );

        data->repeatSampler = CreateSampler(
            mDevice,
            ToSDLFilter(filter),
            SDL_GPU_SAMPLERADDRESSMODE_REPEAT
        );

        if (!data->sampler || !data->repeatSampler) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] SDL_CreateGPUSampler failed: {}", SDL_GetError());
            if (data->sampler)
                SDL_ReleaseGPUSampler(mDevice, data->sampler);
            if (data->repeatSampler)
                SDL_ReleaseGPUSampler(mDevice, data->repeatSampler);
            SDL_ReleaseGPUTexture(mDevice, gpu_tex);
            delete data;
            return nullptr;
        }

        Texture* tex = new Texture();
        tex->handle = data;
        tex->width = width;
        tex->height = height;
        tex->format = TextureFormat::RGBA8;
        tex->backend = mBackend;
        return tex;
    }


    TextureUploadBatch* SDL_GPU_Renderer::BeginBatchTextureUpload() {
        auto* batch_data = new SDLTextureUploadBatchData();
        batch_data->cmd = SDL_AcquireGPUCommandBuffer(mDevice);

        auto* batch = new TextureUploadBatch();
        batch->handle = batch_data;
        return batch;
    }

    void SDL_GPU_Renderer::EndBatchTextureUpload(TextureUploadBatch* batch) {
        if (!batch || !batch->handle) return;
        auto* data = static_cast<SDLTextureUploadBatchData*>(batch->handle);

        SDL_SubmitGPUCommandBuffer(data->cmd);
        for (auto* tb : data->pendingTBs)
            SDL_ReleaseGPUTransferBuffer(mDevice, tb);

        delete data;
        delete batch;
    }


    void SDL_GPU_Renderer::UnloadTex(Texture* texture) {
        if (!texture)
            return;
        if (texture->handle) {
            auto* data = static_cast<SDLGPUTexData*>(texture->handle);
            if (mInited || !mDevice) {
                mDeferredDeletes.push_back({data, nullptr, 3});
            } else {
                if (data->sampler) {
                    SDL_ReleaseGPUSampler(mDevice, data->sampler);
                }
                if (data->repeatSampler && data->repeatSampler != data->sampler) {
                    SDL_ReleaseGPUSampler(mDevice, data->repeatSampler);
                }
                if (data->gpuTex) {
                    SDL_ReleaseGPUTexture(mDevice, data->gpuTex);
                }
                delete data;
            }
        }
        delete texture;
    }

    RenderTexture* SDL_GPU_Renderer::CreateRenderTexture(
        int width,
        int height,
        TextureFilter filter,
        TextureWrap wrap
    ) {
        if (!mDevice || !mInited) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] CreateRenderTexture called before Init()");
            return nullptr;
        }

        if (width <= 0 || height <= 0) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] CreateRenderTexture invalid size {}x{}", width, height);
            return nullptr;
        }

        SDL_GPUTextureCreateInfo tex_info{};
        tex_info.type = SDL_GPU_TEXTURETYPE_2D;
        tex_info.format = mRenderTextureFormat;
        tex_info.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
        tex_info.width = static_cast<Uint32>(width);
        tex_info.height = static_cast<Uint32>(height);
        tex_info.layer_count_or_depth = 1;
        tex_info.num_levels = 1;
        tex_info.sample_count = SDL_GPU_SAMPLECOUNT_1;

        SDL_GPUTexture* gpu_tex = SDL_CreateGPUTexture(mDevice, &tex_info);
        if (!gpu_tex) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] Failed to create render texture: {}", SDL_GetError());
            return nullptr;
        }

        SDLGPURenderTargetData* rt_data = nullptr;
        SDLGPUTexData* tex_data = new SDLGPUTexData();
        tex_data->gpuTex = gpu_tex;
        tex_data->sampler = CreateSampler(mDevice, ToSDLFilter(filter), ToSDLWrap(wrap));
        tex_data->repeatSampler = CreateSampler(mDevice, ToSDLFilter(filter), SDL_GPU_SAMPLERADDRESSMODE_REPEAT);

        if (!tex_data->sampler || !tex_data->repeatSampler) {
            if (tex_data->sampler) {
                SDL_ReleaseGPUSampler(mDevice, tex_data->sampler);
            }
            if (tex_data->repeatSampler) {
                SDL_ReleaseGPUSampler(mDevice, tex_data->repeatSampler);
            }
            SDL_ReleaseGPUTexture(mDevice, gpu_tex);
            delete tex_data;
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] Failed to create render texture samplers: {}", SDL_GetError());
            return nullptr;
        }

        // Clear the newly created offscreen texture so sampling it before drawing produces defined contents.
        SDL_GPUCommandBuffer* clear_cmd = (mFrameActive && mCommandBuffer && !mRenderPass)
                                             ? mCommandBuffer
                                             : SDL_AcquireGPUCommandBuffer(mDevice);
        if (clear_cmd) {
            SDL_GPUColorTargetInfo clear_target{};
            clear_target.texture = gpu_tex;
            clear_target.clear_color = SDL_FColor{0.0f, 0.0f, 0.0f, 0.0f};
            clear_target.load_op = SDL_GPU_LOADOP_CLEAR;
            clear_target.store_op = SDL_GPU_STOREOP_STORE;

            SDL_GPURenderPass* clear_pass = SDL_BeginGPURenderPass(clear_cmd, &clear_target, 1, nullptr);
            if (clear_pass) {
                SDL_EndGPURenderPass(clear_pass);
            }
            if (clear_cmd != mCommandBuffer) {
                SDL_SubmitGPUCommandBuffer(clear_cmd);
            }
        }

        auto* texture = new Texture();
        texture->handle = tex_data;
        texture->width = width;
        texture->height = height;
        texture->format = TextureFormat::RGBA8;
        texture->backend = mBackend;

        rt_data = new SDLGPURenderTargetData();
        rt_data->texData = tex_data;
        rt_data->depthTex = nullptr;
        rt_data->width = width;
        rt_data->height = height;
        rt_data->lastClearedFrame = 0;

        auto* render_texture = new RenderTexture();
        render_texture->handle = rt_data;
        render_texture->texture = texture;
        render_texture->width = width;
        render_texture->height = height;
        render_texture->filter = filter;
        render_texture->wrap = wrap;
        render_texture->backend = mBackend;

        mOwnedRenderTextures.insert(render_texture);
        return render_texture;
    }

    bool SDL_GPU_Renderer::ResizeRenderTexture(RenderTexture* renderTexture, int width, int height) {
        if (!mDevice || !mInited) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] ResizeRenderTexture called before Init()");
            return false;
        }

        if (!renderTexture || !mOwnedRenderTextures.contains(renderTexture) ||
            renderTexture->backend != mBackend || !renderTexture->IsValid()) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] ResizeRenderTexture called with invalid RenderTexture");
            return false;
        }

        auto* rt_data = static_cast<SDLGPURenderTargetData*>(renderTexture->handle);
        if (!rt_data || !rt_data->texData || !rt_data->texData->gpuTex) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] ResizeRenderTexture called with invalid GPU texture data");
            return false;
        }

        if (width <= 0 || height <= 0) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] ResizeRenderTexture invalid size {}x{}", width, height);
            return false;
        }

        if (renderTexture->width == width && renderTexture->height == height) {
            return true;
        }

        SDL_GPUTextureCreateInfo tex_info{};
        tex_info.type = SDL_GPU_TEXTURETYPE_2D;
        tex_info.format = mRenderTextureFormat;
        tex_info.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
        tex_info.width = static_cast<Uint32>(width);
        tex_info.height = static_cast<Uint32>(height);
        tex_info.layer_count_or_depth = 1;
        tex_info.num_levels = 1;
        tex_info.sample_count = SDL_GPU_SAMPLECOUNT_1;

        SDL_GPUTexture* gpu_tex = SDL_CreateGPUTexture(mDevice, &tex_info);
        if (!gpu_tex) {
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] Failed to resize render texture: {}", SDL_GetError());
            return false;
        }

        auto* new_tex_data = new SDLGPUTexData();
        new_tex_data->gpuTex = gpu_tex;
        new_tex_data->sampler = CreateSampler(mDevice, ToSDLFilter(renderTexture->filter),
                                               ToSDLWrap(renderTexture->wrap));
        new_tex_data->repeatSampler = CreateSampler(mDevice, ToSDLFilter(renderTexture->filter),
                                                     SDL_GPU_SAMPLERADDRESSMODE_REPEAT);
        if (!new_tex_data->sampler || !new_tex_data->repeatSampler) {
            if (new_tex_data->sampler) {
                SDL_ReleaseGPUSampler(mDevice, new_tex_data->sampler);
            }
            if (new_tex_data->repeatSampler) {
                SDL_ReleaseGPUSampler(mDevice, new_tex_data->repeatSampler);
            }
            SDL_ReleaseGPUTexture(mDevice, gpu_tex);
            delete new_tex_data;
            CE_LOG(LogLevel::Error, "[SDL_GPU Renderer] Failed to create resized render texture samplers: {}",
                   SDL_GetError());
            return false;
        }

        SDL_GPUCommandBuffer* clear_cmd = (mFrameActive && mCommandBuffer && !mRenderPass)
                                             ? mCommandBuffer
                                             : SDL_AcquireGPUCommandBuffer(mDevice);
        if (clear_cmd) {
            SDL_GPUColorTargetInfo clear_target{};
            clear_target.texture = gpu_tex;
            clear_target.clear_color = SDL_FColor{0.0f, 0.0f, 0.0f, 0.0f};
            clear_target.load_op = SDL_GPU_LOADOP_CLEAR;
            clear_target.store_op = SDL_GPU_STOREOP_STORE;

            SDL_GPURenderPass* clear_pass = SDL_BeginGPURenderPass(clear_cmd, &clear_target, 1, nullptr);
            if (clear_pass) {
                SDL_EndGPURenderPass(clear_pass);
            }
            if (clear_cmd != mCommandBuffer) {
                SDL_SubmitGPUCommandBuffer(clear_cmd);
            }
        }

        SDLGPUTexData* old_tex_data = rt_data->texData;
        SDL_GPUTexture* old_depth_tex = rt_data->depthTex;
        rt_data->texData = new_tex_data;
        rt_data->depthTex = nullptr;
        rt_data->width = width;
        rt_data->height = height;
        rt_data->lastClearedFrame = 0;
        renderTexture->texture->handle = new_tex_data;
        renderTexture->texture->width = width;
        renderTexture->texture->height = height;
        renderTexture->width = width;
        renderTexture->height = height;
        if (mActiveRenderTarget == renderTexture) {
            Update2DCameraMatrix();
        }

        if (old_tex_data || old_depth_tex) {
            mDeferredDeletes.push_back({old_tex_data, old_depth_tex, 3});
        }
        return true;
    }

    void SDL_GPU_Renderer::DestroyRenderTexture(RenderTexture* renderTexture) {
        if (!renderTexture) {
            return;
        }

        mOwnedRenderTextures.erase(renderTexture);

        if (mActiveRenderTarget == renderTexture) {
            CE_LOG(LogLevel::Warn, "[SDL_GPU Renderer] Destroying active render target; restoring previous target");
            mMeshCommands.clear();
            mPrimitiveBatches.clear();
            mTexBatches.clear();
            mVertCount = 0;
            mIndexCount = 0;
            mTexVertCount = 0;
            mTexIndexCount = 0;
            m3DUsedInPass = false;

            if (!mRenderTargetStack.empty()) {
                const RenderTargetStackEntry prev = mRenderTargetStack.back();
                mRenderTargetStack.pop_back();
                mActiveRenderTarget = (prev.target == renderTexture) ? nullptr : prev.target;
                m2DModeActive = prev.was2DModeActive;
                m3DModeActive = prev.was3DModeActive;
            } else {
                mActiveRenderTarget = nullptr;
            }
            Update2DCameraMatrix();
        }

        mRenderTargetStack.erase(
            std::remove_if(mRenderTargetStack.begin(), mRenderTargetStack.end(),
                           [renderTexture](const RenderTargetStackEntry& entry) {
                               return entry.target == renderTexture;
                           }),
            mRenderTargetStack.end());

        auto* rt_data = static_cast<SDLGPURenderTargetData*>(renderTexture->handle);
        if (rt_data) {
            if (rt_data->texData || rt_data->depthTex) {
                if (mInited && mDevice) {
                    mDeferredDeletes.push_back({rt_data->texData, rt_data->depthTex, 3});
                } else if (mDevice) {
                    if (rt_data->texData) {
                        if (rt_data->texData->sampler) {
                            SDL_ReleaseGPUSampler(mDevice, rt_data->texData->sampler);
                        }
                        if (rt_data->texData->repeatSampler && rt_data->texData->repeatSampler != rt_data->texData->sampler) {
                            SDL_ReleaseGPUSampler(mDevice, rt_data->texData->repeatSampler);
                        }
                        if (rt_data->texData->gpuTex) {
                            SDL_ReleaseGPUTexture(mDevice, rt_data->texData->gpuTex);
                        }
                        delete rt_data->texData;
                    }
                    if (rt_data->depthTex) {
                        SDL_ReleaseGPUTexture(mDevice, rt_data->depthTex);
                    }
                }
            }
            delete rt_data;
        }

        delete renderTexture->texture;
        delete renderTexture;
    }

    void SDL_GPU_Renderer::CleanupOwnedRenderTextures() {
        for (RenderTexture* render_texture : mOwnedRenderTextures) {
            if (!render_texture) {
                continue;
            }
            auto* rt_data = static_cast<SDLGPURenderTargetData*>(render_texture->handle);
            if (rt_data && mDevice) {
                if (rt_data->texData) {
                    if (rt_data->texData->sampler) {
                        SDL_ReleaseGPUSampler(mDevice, rt_data->texData->sampler);
                    }
                    if (rt_data->texData->repeatSampler && rt_data->texData->repeatSampler != rt_data->texData->sampler) {
                        SDL_ReleaseGPUSampler(mDevice, rt_data->texData->repeatSampler);
                    }
                    if (rt_data->texData->gpuTex) {
                        SDL_ReleaseGPUTexture(mDevice, rt_data->texData->gpuTex);
                    }
                    delete rt_data->texData;
                    rt_data->texData = nullptr;
                }
                if (rt_data->depthTex) {
                    SDL_ReleaseGPUTexture(mDevice, rt_data->depthTex);
                    rt_data->depthTex = nullptr;
                }
            }
            if (render_texture->texture) {
                render_texture->texture->handle = nullptr;
            }
        }
    }

    Texture* SDL_GPU_Renderer::GetErrorTexture() {
        static Texture error_texture;

        static SDLGPUTexData data;
        data.gpuTex = mErrorTex;
        data.sampler = mErrorSampler;
        data.repeatSampler = mErrorSampler;

        error_texture.handle = &data;
        error_texture.width = 8;
        error_texture.height = 8;
        error_texture.format = TextureFormat::RGBA8;
        error_texture.backend = RendererBackend::Vulkan;

        return &error_texture;
    }

    Texture* SDL_GPU_Renderer::GetWhiteTexture() {
        static Texture white_texture;
        static SDLGPUTexData data;
        data.gpuTex = mWhiteTex;
        data.sampler = mWhiteSampler;
        data.repeatSampler = mWhiteSampler;

        white_texture.handle = &data;
        white_texture.width = 1;
        white_texture.height = 1;
        white_texture.format = TextureFormat::RGBA8;
        white_texture.backend = mBackend;

        return &white_texture;
    }

    void* SDL_GPU_Renderer::GetNativeTextureHandle(Texture* texture) {
        if (!texture || !texture->handle) {
            return nullptr;
        }

        auto* data = static_cast<SDLGPUTexData*>(texture->handle);
        return data ? data->gpuTex : nullptr;
    }


    void SDL_GPU_Renderer::ProcessDeferredDeletions(bool force) {
        if (mDeferredDeletes.empty())
            return;
        std::vector<DeferredDeleteEntry> entries_to_delete;

        for (auto& entry : mDeferredDeletes) {
            if (force) {
                entry.framesUntilDelete = 0;
            } else {
                entry.framesUntilDelete--;
            }

            if (entry.framesUntilDelete <= 0) {
                if (entry.data) {
                    if (entry.data->sampler)
                        SDL_ReleaseGPUSampler(mDevice, entry.data->sampler);
                    if (entry.data->repeatSampler && entry.data->repeatSampler != entry.data->sampler) {
                        SDL_ReleaseGPUSampler(mDevice, entry.data->repeatSampler);
                    }
                    if (entry.data->gpuTex)
                        SDL_ReleaseGPUTexture(mDevice, entry.data->gpuTex);
                    delete entry.data;
                }
                if (entry.extraTexture) {
                    SDL_ReleaseGPUTexture(mDevice, entry.extraTexture);
                }
                entries_to_delete.push_back(entry);
            }
        }

        for (const auto& entry : entries_to_delete) {
            mDeferredDeletes.erase(std::remove(mDeferredDeletes.begin(), mDeferredDeletes.end(), entry),
                                   mDeferredDeletes.end());
        }
    }
}