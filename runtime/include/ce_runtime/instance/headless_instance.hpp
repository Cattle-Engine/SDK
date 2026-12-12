#pragma once

#include "ce_runtime/common/misc/arguments.hpp"
#include "ce_runtime/common/misc/gameinfo.hpp"
#include "ce_runtime/instance/base_instance.hpp"

namespace CE {
    class HeadlessInstance : public BaseInstance {
        public:
            using BaseInstance::mVFS;
            using BaseInstance::mRenderer;
            using BaseInstance::mKeyboardManger;
            using BaseInstance::mMouseManger;
            using BaseInstance::mTextInputManager;
            using BaseInstance::mInputBindingManager;
            using BaseInstance::mAudioSystem;
            using BaseInstance::mAudioManager;
            using BaseInstance::mGPUMeshManager;
            using BaseInstance::mMaterialManager;
            using BaseInstance::mTextureManager;
            using BaseInstance::mModelRenderer;
            using BaseInstance::mShaderManager;
            using BaseInstance::mAnimatedTextureManager;
            using BaseInstance::m3DModelImporter;
            using BaseInstance::mFontManager;
            using BaseInstance::mACCS;
            using BaseInstance::mWindow;
            using BaseInstance::mLogsWindow;
            
            using BaseInstance::mDebug;
            using BaseInstance::mShouldExit;
            using BaseInstance::mWindowFocus;
            using BaseInstance::mShouldRender;
            using BaseInstance::mDeltaTime;
            using BaseInstance::mFrameTime;
            
            using BaseInstance::mEventBus;
            using BaseInstance::mGameStateManager;
            using BaseInstance::mProgramArguments;
            using BaseInstance::mInstanceID;
            using BaseInstance::mInstanceWindowID;
            
            HeadlessInstance(EngineArguements& args);
            
        protected:
            InstanceRuntimeConf PrepareRuntimeData() override;
            GameInfo& GetGameInfo() override {
                static GameInfo g;
                return g;
            }
            
            int MountData(const std::string& path) override {
                return 1;
            }
    };
}