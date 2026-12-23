#include "ce_runtime/assets/animated_textures.hpp"

#include <algorithm>
#include <exception>
#include <cmath>
#include <memory>

#include "ce_common/tdf.hpp"
#include "ce_common/tracelog.hpp"

#include "ce_runtime/common/fs/ifile_stream.hpp"
#include "ce_runtime/common/tracelog.hpp"

namespace CE::Assets::Animations {
    AnimatedTextureManager::AnimatedTextureManager(Common::FS::VFS::VFS& vfs, Renderer::IRenderer& renderer, int instance_id)
        : mVFS(vfs), mRenderer(renderer) {
        mInstanceID = instance_id;
    }

    AnimatedTextureManager::AnimationInstance* AnimatedTextureManager::GetAnimationInfo(AnimationInstanceHandle handle) {
        auto it = mAnimationInstances.Get(handle);
        if (it == nullptr) {
            CE_LOG(LogLevel::Error,
                   "[Animation Manager {}] Use after free or invalid handle: ({}, {})",
                   mInstanceID, handle.index, handle.generation);
            return nullptr;
        } else {
            return it;
        }
    }

    bool AnimatedTextureManager::Load(const std::string& name, const std::string& path) {
        CE_LOG(LogLevel::Debug, "[Animation Manager {}] Loading '{}' from '{}'", mInstanceID, name, path);
        if (!mVFS.FileExists(path.c_str())) {
            CE_LOG(LogLevel::Error, "[Animation Manager {}] Missing animation info file: {}", mInstanceID, path);
            return false;
        }

        auto file = mVFS.OpenFile(path);
        if (!file) {
            CE_CF_LOG(LogLevel::Error, "Failed to load file {}", path);
            return false;
        }

        try {
            Common::FS::VFS::IStream stream(std::move(file));
            TDF info = TDF::Read(stream);

            if (!info.HasPath("SourceImagePath")) {
                CE_LOG(LogLevel::Error, "[Animation Manager {}] Missing source image path key in: {}", mInstanceID, path);
                return false;
            }

            const std::string source_image_path = info.At("SourceImagePath").Get<std::string>();
            if (!mVFS.FileExists(source_image_path.c_str())) {
                CE_LOG(LogLevel::Error, "[Animation Manager {}] Missing source image file: {}", mInstanceID,
                       source_image_path);
                return false;
            }

            if (!info.Contains("FrameCount")) {
                CE_LOG(LogLevel::Error, "[Animation Manager {}] Missing FrameCount key in: {}", mInstanceID, path);
                return false;
            }
            if (!info.Contains("Frames")) {
                CE_LOG(LogLevel::Error, "[Animation Manager {}] Missing Frames array in: {}", mInstanceID, path);
                return false;
            }

            const uint32_t frame_count = info.At("FrameCount").Get<uint32_t>();
            const TDF& frames = info.At("Frames");
            if (!frames.IsArray()) {
                CE_LOG(LogLevel::Error, "[Animation Manager {}] Frames must be an array in: {}", mInstanceID, path);
                return false;
            }
            if (frames.Size() != frame_count) {
                CE_LOG(LogLevel::Error,
                       "[Animation Manager {}] FrameCount ({}) does not match Frames array size ({}) in: {}",
                       mInstanceID, frame_count, frames.Size(), path);
                return false;
            }
            if (frame_count == 0) {
                CE_LOG(LogLevel::Error, "[Animation Manager {}] Animation has no frames: {}", mInstanceID, path);
                return false;
            }

            auto anim = std::make_shared<AnimationInfo>();
            anim->source_file_name = source_image_path;
            anim->frame_count = frame_count;
            anim->texture = nullptr;
            anim->frames_info.reserve(frame_count);

            for (size_t i = 0; i < frames.Size(); ++i) {
                const TDF& f = frames.At(i);
                if (!f.IsObject()) {
                    CE_LOG(LogLevel::Error,
                           "[Animation Manager {}] Frame at index {} is not an object in: {}",
                           mInstanceID, i, path);
                    return false;
                }

                FrameInfo frame{
                    f.At("Width").Get<uint32_t>(),
                    f.At("Height").Get<uint32_t>(),
                    f.At("X").Get<uint32_t>(),
                    f.At("Y").Get<uint32_t>(),
                    f.At("Duration").Get<uint32_t>()
                };
                if (frame.width == 0 || frame.height == 0) {
                    CE_LOG(LogLevel::Error,
                           "[Animation Manager {}] Frame at index {} has zero dimensions in: {}",
                           mInstanceID, i, path);
                    return false;
                }
                anim->frames_info.push_back(frame);
            }

            anim->texture = mRenderer.LoadTex(source_image_path.c_str());
            if (anim->texture == nullptr) {
                CE_LOG(LogLevel::Error, "[Animation Manager {}] Texture came back as nullptr! Name: {}", mInstanceID, name);
                return false;
            }
            for (size_t i = 0; i < anim->frames_info.size(); ++i) {
                const FrameInfo& frame = anim->frames_info[i];
                if (static_cast<uint64_t>(frame.x) + frame.width > static_cast<uint64_t>(anim->texture->width) ||
                    static_cast<uint64_t>(frame.y) + frame.height > static_cast<uint64_t>(anim->texture->height)) {
                    CE_LOG(LogLevel::Error,
                           "[Animation Manager {}] Frame at index {} exceeds texture bounds in: {}",
                           mInstanceID, i, path);
                    mRenderer.UnloadTex(anim->texture);
                    return false;
                }
            }

            auto existing = mAnimations.find(name);
            if (existing != mAnimations.end()) {
                AnimationInfo* old_info = existing->second.get();
                mAnimationInstances.ForEach([&](AnimationInstanceHandle handle, AnimationInstance& instance) {
                    if (instance.anim_info == old_info)
                        mAnimationInstances.Erase(handle);
                });
                mRenderer.UnloadTex(existing->second->texture);
                existing->second = std::move(anim);
            } else {
                mAnimations.emplace(name, std::move(anim));
            }
            return true;
        } catch (const std::exception& e) {
            CE_LOG(LogLevel::Error, "[Animation Manager {}] Failed to read animation '{}': {}",
                   mInstanceID, path, e.what());
            return false;
        }
    }

    AnimationInstanceHandle AnimatedTextureManager::CreateInstance(const std::string& name) {
        CE_CF_LOG(LogLevel::Debug, "Creating animation instance for {}", name);

        auto it = mAnimations.find(name);

        if (it == mAnimations.end()) {
            CE_CF_LOG(LogLevel::Error, "Tried using an unloaded or missing animation: '{}'", name);
            return AnimationInstanceHandle();
        }

        return mAnimationInstances.Emplace(it->second.get());
    }

    void AnimatedTextureManager::Play(AnimationInstanceHandle handle) {
        auto info = GetAnimationInfo(handle);
        if (info == nullptr)
            return;

        info->is_playing = true;
        info->frame_timer = 0.0f;
    }

    bool AnimatedTextureManager::IsLoaded(const std::string& name) const {
        return mAnimations.contains(name);
    }

    bool AnimatedTextureManager::IsValid(AnimationInstanceHandle handle) const {
        return mAnimationInstances.Contains(handle);
    }

    void AnimatedTextureManager::Restart(AnimationInstanceHandle handle) {
        auto info = GetAnimationInfo(handle);
        if (info == nullptr)
            return;

        info->current_frame = 0;
        info->frame_timer = 0.0f;
        info->is_playing = true;
    }

    void AnimatedTextureManager::SetPlaybackSpeed(AnimationInstanceHandle handle, float speed) {
        auto info = GetAnimationInfo(handle);
        if (info == nullptr)
            return;
        if (!std::isfinite(speed) || speed <= 0.0f) {
            CE_LOG(LogLevel::Error, "[Animation Manager {}] Playback speed must be finite and positive: {}",
                   mInstanceID, speed);
            return;
        }
        info->playback_speed = speed;
    }

    void AnimatedTextureManager::SetPosition(AnimationInstanceHandle handle, float x, float y) {
        auto info = GetAnimationInfo(handle);
        if (info == nullptr)
            return;

        info->x = x;
        info->y = y;
    }

    void AnimatedTextureManager::SetRotation(AnimationInstanceHandle handle, float rotation) {
        auto info = GetAnimationInfo(handle);
        if (info == nullptr)
            return;
        info->rotation = rotation;
    }

    void AnimatedTextureManager::SetTransform(AnimationInstanceHandle handle, float x, float y, float rotation) {
        auto info = GetAnimationInfo(handle);
        if (info == nullptr)
            return;
        info->x = x;
        info->y = y;
        info->rotation = rotation;
    }

    void AnimatedTextureManager::Seek(AnimationInstanceHandle handle, uint32_t frame) {
        auto info = GetAnimationInfo(handle);
        if (info == nullptr)
            return;

        if (info->anim_info == nullptr)
            return;

        if (frame >= info->anim_info->frame_count) {
            CE_LOG(LogLevel::Error, "[Animation Manager {}] Frame is out of range: {} (max: {})", mInstanceID, frame,
                   info->anim_info->frame_count);
            return;
        }
        info->current_frame = frame;
        info->frame_timer = 0.0f;
    }

    void AnimatedTextureManager::SetLooping(AnimationInstanceHandle handle, bool loop) {
        auto info = GetAnimationInfo(handle);
        if (info == nullptr)
            return;

        info->loop = loop;
    }

    void AnimatedTextureManager::Pause(AnimationInstanceHandle handle) {
        auto info = GetAnimationInfo(handle);
        if (info == nullptr)
            return;

        info->is_playing = false;
    }

    void AnimatedTextureManager::SetTint(AnimationInstanceHandle handle, Renderer::Colour colour) {
        auto info = GetAnimationInfo(handle);
        if (info == nullptr)
            return;

        info->tint = colour;
    }

    void AnimatedTextureManager::Stop(AnimationInstanceHandle handle) {
        auto info = GetAnimationInfo(handle);
        if (info == nullptr)
            return;

        info->current_frame = 0;
        info->is_playing = false;
    }

    void AnimatedTextureManager::SetAutoRender(AnimationInstanceHandle handle, bool enabled) {
        auto info = GetAnimationInfo(handle);
        if (info == nullptr)
            return;

        info->auto_render = enabled;
    }

    void AnimatedTextureManager::Update(float dt) {
        if (!std::isfinite(dt))
            return;
        dt = std::clamp(dt, 0.0f, 0.1f);
        mAnimationInstances.ForEach([&](AnimationInstanceHandle, AnimationInstance& anim) {
            if (!anim.is_playing || !anim.anim_info)
                return;

            const auto& frames = anim.anim_info->frames_info;
            if (frames.empty())
                return;

            if (anim.current_frame >= frames.size()) {
                anim.current_frame = anim.loop ? 0 : frames.size() - 1;
            }

            anim.frame_timer += dt * anim.playback_speed;

            float frameDuration = static_cast<float>(frames[anim.current_frame].duration) / 1000.0f;
            if (frameDuration <= 0.0f) {
                frameDuration = 0.001f;
            }

            while (anim.frame_timer >= frameDuration && anim.is_playing) {
                anim.frame_timer -= frameDuration;

                if (anim.current_frame + 1 >= frames.size()) {
                    if (anim.loop) {
                        anim.current_frame = 0;
                    } else {
                        anim.current_frame = frames.size() - 1;
                        anim.is_playing = false;
                        anim.frame_timer = 0.0f;
                        break;
                    }
                } else {
                    anim.current_frame++;
                }
                if (anim.is_playing) {
                    frameDuration = static_cast<float>(frames[anim.current_frame].duration) / 1000.0f;
                    if (frameDuration <= 0.0f) {
                        frameDuration = 0.001f;
                    }
                }
            }
        });
    }

    void AnimatedTextureManager::Render() {
        mAnimationInstances.ForEach([&](AnimationInstanceHandle, AnimationInstance& anim) {
            if (anim.anim_info == nullptr)
                return;

            if (!anim.auto_render)
                return;

            const auto& frames = anim.anim_info->frames_info;
            if (frames.empty())
                return;

            if (anim.current_frame >= frames.size())
                return;

            const FrameInfo& frame = frames[anim.current_frame];

            CE::Renderer::Texture* tex = anim.anim_info->texture;

            if (tex == nullptr || tex->width <= 0 || tex->height <= 0)
                return;

            float texWidth = static_cast<float>(tex->width);
            float texHeight = static_cast<float>(tex->height);

            float u0 = static_cast<float>(frame.x) / texWidth;
            float v0 = static_cast<float>(frame.y) / texHeight;

            float u1 = static_cast<float>(frame.x + frame.width) / texWidth;
            float v1 = static_cast<float>(frame.y + frame.height) / texHeight;

            mRenderer.DrawSpriteUV(tex, anim.x, anim.y,
                                   static_cast<float>(frame.width), static_cast<float>(frame.height), u0, v0, u1, v1,
                                   anim.tint, anim.rotation);
        });
    }

    bool AnimatedTextureManager::DeleteInstance(AnimationInstanceHandle handle) {
        if (!mAnimationInstances.Erase(handle)) {
            CE_LOG(LogLevel::Error,
                   "[Animation Manager {}] Tried to delete invalid handle: ({}, {})",
                   mInstanceID, handle.index, handle.generation);
            return false;
        }
        return true;
    }

    bool AnimatedTextureManager::Unload(const std::string& name) {
        auto it = mAnimations.find(name);

        if (it == mAnimations.end())
            return false;
        AnimationInfo* info = it->second.get();
        mAnimationInstances.ForEach([&](AnimationInstanceHandle handle, AnimationInstance& instance) {
            if (instance.anim_info == info)
                mAnimationInstances.Erase(handle);
        });
        mRenderer.UnloadTex(it->second->texture);
        mAnimations.erase(it);
        return true;
    }

    void AnimatedTextureManager::DrawFrame(AnimationInstanceHandle handle) {
        const AnimationInstance* instance = mAnimationInstances.Get(handle);
        if (instance == nullptr)
            return;

        if (instance->anim_info == nullptr)
            return;

        const auto& frames = instance->anim_info->frames_info;
        if (frames.empty())
            return;

        if (instance->current_frame >= frames.size())
            return;

        const FrameInfo& frame = frames[instance->current_frame];

        CE::Renderer::Texture* tex = instance->anim_info->texture;

        if (tex == nullptr || tex->width <= 0 || tex->height <= 0)
            return;

        float texWidth = static_cast<float>(tex->width);
        float texHeight = static_cast<float>(tex->height);

        float u0 = static_cast<float>(frame.x) / texWidth;
        float v0 = static_cast<float>(frame.y) / texHeight;

        float u1 = static_cast<float>(frame.x + frame.width) / texWidth;
        float v1 = static_cast<float>(frame.y + frame.height) / texHeight;

        mRenderer.DrawSpriteUV(tex, instance->x, instance->y,
                               static_cast<float>(frame.width), static_cast<float>(frame.height), u0, v0, u1, v1,
                               instance->tint, instance->rotation);
    }
} // namespace CE::Assets::Animations