#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "ce_common/utils/slot_pool.hpp"

#include "ce_runtime/common/fs/vfs.hpp"
#include "ce_runtime/rendering/renderer.hpp"

namespace CE::Assets::Animations {
    struct FrameInfo {
        uint32_t width;
        uint32_t height;
        uint32_t x;
        uint32_t y;
        uint32_t duration;
    };

    CE_DECLARE_SLTPL_HANDLE(AnimationInstanceHandle);

    class AnimatedTextureManager {
      public:
        AnimatedTextureManager(
            Common::FS::VFS::VFS& vfs,
            Renderer::IRenderer& renderer,
            int instance_id
        );

        // Resource management
        bool Load(const std::string& name, const std::string& path);
        bool Unload(const std::string& name);
        bool IsLoaded(const std::string& name) const;

        // Instance management
        AnimationInstanceHandle CreateInstance(const std::string& name);
        bool DeleteInstance(AnimationInstanceHandle handle);
        bool IsValid(AnimationInstanceHandle handle) const;

        // Playback control
        void Play(AnimationInstanceHandle handle);
        void Pause(AnimationInstanceHandle handle);
        void Stop(AnimationInstanceHandle handle);
        void Restart(AnimationInstanceHandle handle);

        void Seek(AnimationInstanceHandle handle, uint32_t frame);
        void SetLooping(AnimationInstanceHandle handle, bool loop);
        void SetPlaybackSpeed(AnimationInstanceHandle handle, float speed);

        // Transform
        void SetPosition(AnimationInstanceHandle handle, float x, float y);
        void SetRotation(AnimationInstanceHandle handle, float rotation);
        void SetTransform(AnimationInstanceHandle handle, float x, float y, float rotation);

        // Appearance
        void SetTint(AnimationInstanceHandle handle, Renderer::Colour colour);

        // Rendering
        void SetAutoRender(AnimationInstanceHandle handle, bool enabled);
        void DrawFrame(AnimationInstanceHandle handle);

        // Update and rendering
        void Update(float dt);
        void Render();

      private:
        struct AnimationInfo {
            std::string source_file_name;
            uint32_t frame_count;
            Renderer::Texture* texture;
            std::vector<FrameInfo> frames_info;
        };

        struct AnimationInstance {
            uint32_t current_frame;
            AnimationInfo* anim_info = nullptr;
            bool is_playing;
            bool loop;
            bool auto_render;
            float x, y;
            float frame_timer;
            float playback_speed = 1.0f;
            float rotation;
            Renderer::Colour tint = {255, 255, 255, 255};

            AnimationInstance(AnimationInfo* info)
                : current_frame(0),
                anim_info(info),
                is_playing(false),
                loop(true),
                auto_render(true),
                x(0),
                y(0),
                frame_timer(0.0f),
                rotation(0.0f) {}
        };

        AnimationInstance* GetAnimationInfo(AnimationInstanceHandle handle);
        std::unordered_map<std::string, std::shared_ptr<AnimationInfo>> mAnimations;
        Utils::SlotPool<AnimationInstance, AnimationInstanceHandleTag> mAnimationInstances;
        Common::FS::VFS::VFS& mVFS;
        Renderer::IRenderer& mRenderer;
        int mInstanceID;
    };
} // namespace CE::Assets::Animations
