#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include <SDL3/SDL.h>

#include "ce_common/utils/slot_pool.hpp"
#include "ce_runtime/common/fs/vfs.hpp"

#include <glm/glm.hpp>

namespace CE {
    enum class RendererBackend { Software, OpenGL, DX12, DX11, Metal, Vulkan, None };
}

namespace CE::Renderer {
    class IRenderer;

    struct GPUDevice {
        void* device = nullptr;
        RendererBackend backend = RendererBackend::None;
    };

    struct Texture;

    struct CubeMap {
        Texture* right = nullptr;
        Texture* left= nullptr;

        Texture* top = nullptr;
        Texture* bottom = nullptr;

        Texture* front = nullptr;
        Texture* back = nullptr;
    };

    using GPUDeviceHandle = std::shared_ptr<GPUDevice>;

    IRenderer* CreateRenderer(RendererBackend backend, Common::FS::VFS::VFS* vfs);
    GPUDeviceHandle CreateGPUDevice(RendererBackend backend, bool debugvideo);
    void DestroyGPUDevice(GPUDeviceHandle device);

    struct Camera2D {
        float x = 0.0f;
        float y = 0.0f;
        float zoom = 1.0f;
    };

    struct Camera3D {
        enum class ProjectionMode { Perspective, Orthographic };

        glm::vec3 position{0.0f, 0.0f, 3.0f};
        glm::vec3 rotation{0.0f};
        glm::vec3 target{0.0f, 0.0f, 0.0f};
        glm::vec3 up{0.0f, 1.0f, 0.0f};
        float fov = glm::radians(60.0f);
        float nearClip = 0.05f;
        float farClip = 2048.0f;
        float orthoSize = 10.0f;
        float aspectOverride = 0.0f;
        bool useTarget = false;
        ProjectionMode projection = ProjectionMode::Perspective;
    };

    enum class TextureFormat {
        RGBA8,
        RGB8,
        R8,
    };

    struct Colour { // BRITISH SPELLING HEEEEEEEEEHHEHEHE
        float r = 1.0f;
        float g = 1.0f;
        float b = 1.0f;
        float a = 1.0f;

        static const Colour White;
        static const Colour Black;
        static const Colour Red;
        static const Colour Green;
        static const Colour Blue;
    };

    inline const Colour Colour::White{1.0f, 1.0f, 1.0f, 1.0f};
    inline const Colour Colour::Black{0, 0, 0, 1.0f};
    inline const Colour Colour::Red{1.0f, 0, 0, 1.0f};
    inline const Colour Colour::Green{0, 1.0f, 0, 1.0f};
    inline const Colour Colour::Blue{0, 0, 1.0f, 1.0f};

    struct Vector2 {
        int x, y;
    };

    struct Vertex3D {
        glm::vec3 position{0.0f};
        glm::vec3 normal{0.0f, 1.0f, 0.0f};
        Colour colour{1.0f, 1.0f, 1.0f, 1.0f};
        glm::vec2 uv{0.0f};
        glm::vec3 tangent{1.0f, 0.0f, 0.0f};
        float tangentSign{1.0f}; 
    };

    struct Transform3D {
        glm::vec3 position{0.0f, 0.0f, 0.0f};
        glm::vec3 rotation{0.0f, 0.0f, 0.0f};
        glm::vec3 scale{1.0f, 1.0f, 1.0f};
    };

    struct Transform2D {
        glm::vec2 position{0.0f, 0.0f};
        // rotation is in radians
        float rotation = 0.0f;
        glm::vec2 scale{1.0f, 1.0f};
    };

    struct MeshData {
        std::vector<Vertex3D> vertices;
        std::vector<uint32_t> indices;
        [[deprecated("Please vertices.size()")]] uint32_t vertex_count;
        [[deprecated("Please use indices.size()")]] uint32_t indice_count;
    };

    struct GPUMesh {
        void* handle = nullptr;
        void* vertex_buffer = nullptr;
        void* index_buffer = nullptr;
        uint32_t vertex_count = 0;
        uint32_t indice_count = 0;
    };

    struct TextureUploadBatch {
        void* handle = nullptr;
    };

    struct Vertex {
        float x, y, z;
        float r, g, b, a;
        float u, v;
    };

    struct Texture {
        void* handle;
        int width;
        int height;
        TextureFormat format;
        RendererBackend backend;
    };

    enum class ShaderStage { Vertex, Fragment };

    enum class TextureFilter { Nearest, Linear };

    enum class TextureWrap {
        Clamp,         // stretch edge pixels
        Repeat,        // tile the texture
        MirroredRepeat, // tile but mirrored each time
    };

    enum class TextureFlip : uint8_t { None = 0, Horizontal = 1 << 0, Vertical = 1 << 1 };

    struct RenderTexture {
        void* handle = nullptr;
        Texture* texture = nullptr;
        int width = 0;
        int height = 0;
        TextureFilter filter = TextureFilter::Linear;
        TextureWrap wrap = TextureWrap::Clamp;
        RendererBackend backend = RendererBackend::None;

        [[nodiscard]] Texture* GetTexture() const {
            return texture;
        }

        [[nodiscard]] int GetWidth() const {
            return width;
        }

        [[nodiscard]] int GetHeight() const {
            return height;
        }

        [[nodiscard]] TextureFilter GetFilter() const {
            return filter;
        }

        [[nodiscard]] TextureWrap GetWrap() const {
            return wrap;
        }

        [[nodiscard]] bool IsValid() const {
            return texture != nullptr && handle != nullptr;
        }
    };

    struct Shader {
        void* handle;
        RendererBackend backend;
    };

    struct Material {
        Texture* albedo = nullptr;
        Texture* normal = nullptr;
        Texture* metallicRoughnessTex = nullptr;
        Texture* emissionTex = nullptr;
        Shader* shader = nullptr;

        Colour tint = Colour(0,0,0,1.0f);
        Colour emissionColour = Colour(0, 0, 0, 1.0f);

        float roughness = 1.0f;
        float metallic = 0.0f;
        float emissionStrength = 1.0f;

        bool isTransparent = false;
        bool isDoubleSided = false;
    };

    struct DirectionalLight {
        bool enabled = true;
        glm::vec3 direction = glm::normalize(glm::vec3(-0.3f, -1.0f, -0.4f));
        glm::vec3 colour = glm::vec3(1.0f);
        float intensity = 1.0f;
    };

    struct PointLight {
        bool enabled = true;
        glm::vec3 position{0.0f};
        glm::vec3 colour{1.0f};
        float intensity = 1.0f;
        float range = 10.0f;
    };

    struct SpotLight {
        bool enabled = true;
        glm::vec3 position{0.0f};
        glm::vec3 direction{0.0f, -1.0f, 0.0f};
        glm::vec3 colour{1.0f};
        float intensity = 1.0f;
        float range = 10.0f;
        float inner_cutoff = glm::cos(glm::radians(15.0f));
        float outer_cutoff = glm::cos(glm::radians(25.0f));
    };

    CE_DECLARE_SLTPL_HANDLE(DirectionalLightHandle);
    CE_DECLARE_SLTPL_HANDLE(PointLightHandle);
    CE_DECLARE_SLTPL_HANDLE(SpotLightHandle);

    inline constexpr std::size_t kMaxDirectionalLights = 500;
    inline constexpr std::size_t kMaxPointLights = 500;
    inline constexpr std::size_t kMaxSpotLights = 500;

    struct AmbientLight {
        glm::vec3 colour = glm::vec3(1.0f);
        float intensity = 0.2f;
    };

    struct LightingState {
        std::vector<DirectionalLight> directionalLights;
        std::vector<PointLight> pointLights;
        std::vector<SpotLight> spotLights;

        AmbientLight ambient{};
    };

    enum class CameraMode { Mode2D, Mode3D };

    constexpr TextureFlip operator|(TextureFlip lhs, TextureFlip rhs) {
        return static_cast<TextureFlip>(static_cast<uint8_t>(lhs) | static_cast<uint8_t>(rhs));
    }

    constexpr TextureFlip operator&(TextureFlip lhs, TextureFlip rhs) {
        return static_cast<TextureFlip>(static_cast<uint8_t>(lhs) & static_cast<uint8_t>(rhs));
    }

    constexpr bool HasTextureFlip(TextureFlip flips, TextureFlip flag) {
        return (flips & flag) != TextureFlip::None;
    }

    class IRenderer {
      public:
        IRenderer() {
            (void)mDirectionalLights.Emplace();
        }

        virtual void PreWinInit() = 0;

        virtual int Init(SDL_Window* window, bool debug, GPUDeviceHandle gdevice) = 0;
        virtual int Shutdown(SDL_Window* window) = 0;

        virtual void ChangeCameraPos2D(float X, float Y, float zoom) = 0;

        virtual void ChangeCameraPos3D(const Transform3D& transform) = 0;

        virtual void SetCamera3D(const Camera3D& camera) {
            mCamera3DState = camera;
            ChangeCameraPos3D({camera.position, camera.rotation, glm::vec3(1.0f)});
        }

        virtual void SetSkyBox(const CubeMap& cubemap) {
            mSkyBoxState = cubemap;
        }

        virtual void BeginMode2D() = 0;
        virtual void EndMode2D() = 0;
        virtual void BeginMode3D() = 0;
        virtual void EndMode3D() = 0;

        virtual RenderTexture* CreateRenderTexture(
            int width,
            int height,
            TextureFilter filter = TextureFilter::Linear,
            TextureWrap wrap = TextureWrap::Clamp
        ) = 0;
        virtual bool ResizeRenderTexture(RenderTexture* renderTexture, int width, int height) = 0;
        virtual void DestroyRenderTexture(RenderTexture* renderTexture) = 0;
        // When renderTexture is nullptr this means the window
        virtual void BeginRenderTarget(RenderTexture* renderTexture) = 0;
        virtual void EndRenderTarget() = 0;
        [[nodiscard]] virtual RenderTexture* GetActiveRenderTarget() const {
            return nullptr;
        }

        virtual void SetClearColour(float r, float g, float b, float a) = 0;
        
        virtual Texture* LoadTex(
            const char* path,
            TextureFilter filter = TextureFilter::Linear,
            TextureWrap wrap = TextureWrap::Clamp
        ) = 0;
        virtual Texture* CreateTextureFromData(
            int width, int height, 
            const void* pixels, 
            TextureFormat format,
            int pitch = 0, 
            TextureFilter filter = TextureFilter::Linear,
            TextureWrap wrap = TextureWrap::Clamp,
            TextureUploadBatch* batch = nullptr
        ) = 0;
        virtual void DrawSprite(
            Texture* texture, 
            float x, float y, 
            float w, float h, 
            Colour colour = Colour::White, 
            float rotation = 0.0f,
            TextureFlip flip = TextureFlip::None,
            glm::vec2 scale = glm::vec2{1.0f, 1.0f}
        ) = 0;
        virtual void DrawSpriteUV(
            Texture* tex, 
            float x, float y, 
            float w, float h, 
            float u0, float v0, float u1, float v1,
            Colour colour, 
            float rotation, 
            TextureFlip flip = TextureFlip::None
        ) = 0;
        virtual void UnloadTex(Texture* texture) = 0;

        virtual void DrawTriangle(
            float x0, float y0, 
            float x1, float y1,
            float x2, float y2, 
            Colour colour,
            float rotation
        ) = 0;
        // TODO: add suport for rotating this
        virtual void DrawRectLines(
            float x, float y, 
            float w, float h, 
            float thickness, 
            Colour colour
        ) = 0;
        virtual void DrawCircleLines(
            float cx, float cy, 
            float radius, 
            int segments, 
            float thickness, 
            Colour colour
        ) = 0;
        virtual void DrawRect(
            float x, float y, 
            float w, float h, 
            Colour colour,
            float rotation
        ) = 0;
        virtual void DrawCircle(
            float cx, float cy, 
            float radius, int segments, 
            Colour colour
        ) = 0;
        virtual void DrawLine(
            float x1, float y1, 
            float x2, float y2, 
            float thickness, Colour colour
        ) = 0;

        virtual int BeginFrame(SDL_Window* window) = 0;
        virtual int EndFrame(SDL_Window* window) = 0;

        virtual Texture* GetErrorTexture() = 0;
        virtual Texture* GetWhiteTexture() = 0;
        virtual void* GetNativeTextureHandle(Texture* texture) = 0;

        virtual int Debug_GetVertCount() = 0;
        virtual int Debug_GetIndexCount() = 0;
        virtual int Debug_GetTexIndexCount() = 0;
        virtual int Debug_GetTexVertCount() = 0;
        virtual Camera2D* GetCamera() = 0;
        virtual Camera3D* GetCamera3D() {
            return &mCamera3DState;
        }

        virtual void SetVSync(bool setting) = 0;

        virtual Shader* CreateShaderProgram() = 0;
        virtual Shader* LoadShader(const char* path, int fragmentSamplerCount = 4) = 0;
        virtual bool LoadShaderStage(Shader* shaderProgram, const char* path, ShaderStage stage,
                                     int samplerCount = 1) = 0;
        virtual bool UseDefaultShaderStage(Shader* shaderProgram, ShaderStage stage) = 0;
        virtual bool CompileShaderProgram(Shader* shaderProgram) = 0;
        virtual void UnloadShader(Shader* shader) = 0;
        virtual void BindShader(Shader* shader) = 0;
        virtual void UnbindShader() = 0;
        virtual void SetShaderFloat(const char* name, float value) = 0;
        virtual void SetShaderVec2(const char* name, float x, float y) = 0;
        virtual void SetShaderVec3(const char* name, float x, float y, float z) = 0;
        virtual void SetShaderVec4(const char* name, float x, float y, float z, float w) = 0;
        virtual void SetShaderMat4(const char* name, const float* mat4) = 0;
        virtual void SetShaderInt(const char* name, int value) = 0;
        virtual void SetShaderTexture(const char* name, Texture* texture, int slot) = 0;

        virtual GPUMesh* CreateGPUMesh(MeshData& mesh) = 0;
        virtual MeshData ReadbackMeshData(GPUMesh* mesh) = 0;
        virtual void DestroyGPUMesh(GPUMesh* mesh) = 0;
        virtual void DrawMesh(GPUMesh* mesh, Material& material, const Transform3D& transform, bool error_tex) = 0;
        virtual void DrawMeshMat4(GPUMesh* mesh, Material& material, const glm::mat4& transform, bool error_tex) = 0;
        virtual TextureUploadBatch* BeginBatchTextureUpload() {
            return nullptr;
        }
        virtual void EndBatchTextureUpload(TextureUploadBatch* batch) {
            (void)batch;
        }

        [[nodiscard]] DirectionalLightHandle CreateDirectionalLight(const DirectionalLight& light = {}) {
            return mDirectionalLights.Emplace(light);
        }

        [[nodiscard]] bool DestroyDirectionalLight(DirectionalLightHandle handle) {
            return mDirectionalLights.Erase(handle);
        }

        [[nodiscard]] DirectionalLight* GetDirectionalLight(DirectionalLightHandle handle) {
            return mDirectionalLights.Get(handle);
        }

        [[nodiscard]] const DirectionalLight* GetDirectionalLight(DirectionalLightHandle handle) const {
            return mDirectionalLights.Get(handle);
        }

        [[nodiscard]] PointLightHandle CreatePointLight(const PointLight& light = {}) {
            return mPointLights.Emplace(light);
        }

        [[nodiscard]] bool DestroyPointLight(PointLightHandle handle) {
            return mPointLights.Erase(handle);
        }

        [[nodiscard]] PointLight* GetPointLight(PointLightHandle handle) {
            return mPointLights.Get(handle);
        }

        [[nodiscard]] const PointLight* GetPointLight(PointLightHandle handle) const {
            return mPointLights.Get(handle);
        }

        [[nodiscard]] SpotLightHandle CreateSpotLight(const SpotLight& light = {}) {
            return mSpotLights.Emplace(light);
        }

        [[nodiscard]] bool DestroySpotLight(SpotLightHandle handle) {
            return mSpotLights.Erase(handle);
        }

        [[nodiscard]] SpotLight* GetSpotLight(SpotLightHandle handle) {
            return mSpotLights.Get(handle);
        }

        [[nodiscard]] const SpotLight* GetSpotLight(SpotLightHandle handle) const {
            return mSpotLights.Get(handle);
        }

        void SetLightingState(const LightingState& lighting) {
            mLightingState.ambient = lighting.ambient;
            mDirectionalLights.Clear();
            mPointLights.Clear();
            mSpotLights.Clear();
            for (const DirectionalLight& light : lighting.directionalLights) {
                (void)mDirectionalLights.Emplace(light);
            }
            for (const PointLight& light : lighting.pointLights) {
                (void)mPointLights.Emplace(light);
            }
            for (const SpotLight& light : lighting.spotLights) {
                (void)mSpotLights.Emplace(light);
            }
        }

        [[nodiscard]] LightingState GetLightingState() const {
            LightingState lighting;
            lighting.ambient = mLightingState.ambient;
            mDirectionalLights.ForEach([&](DirectionalLightHandle, const DirectionalLight& light) {
                lighting.directionalLights.push_back(light);
            });
            mPointLights.ForEach([&](PointLightHandle, const PointLight& light) {
                lighting.pointLights.push_back(light);
            });
            mSpotLights.ForEach([&](SpotLightHandle, const SpotLight& light) {
                lighting.spotLights.push_back(light);
            });
            return lighting;
        }

        void SetSunEnabled(bool enabled) {
            GetOrCreateSunLight().enabled = enabled;
        }

        void SetSunDirection(const glm::vec3& direction) {
            if (glm::length(direction) > 0.0001f) {
                GetOrCreateSunLight().direction = glm::normalize(direction);
            }
        }

        void SetSunPosition(const glm::vec3& position) {
            if (glm::length(position) > 0.0001f) {
                GetOrCreateSunLight().direction = glm::normalize(-position);
            }
        }

        void SetSunTint(const glm::vec3& colour) {
            GetOrCreateSunLight().colour = colour;
        }

        void SetSunIntensity(float intensity) {
            GetOrCreateSunLight().intensity = intensity;
        }

        void SetAmbientLight(const glm::vec3& colour, float intensity) {
            mLightingState.ambient.colour = colour;
            mLightingState.ambient.intensity = intensity;
        }

        [[nodiscard]] const Camera3D& GetCamera3DState() const {
            return mCamera3DState;
        }

        [[nodiscard]] const CubeMap& GetSkyBoxState() const {
            return mSkyBoxState;
        }

        void SetCamera3DFov(float fovRadians) {
            mCamera3DState.fov = fovRadians;
            SetCamera3D(mCamera3DState);
        }

        void SetCamera3DClipPlanes(float nearClip, float farClip) {
            mCamera3DState.nearClip = nearClip;
            mCamera3DState.farClip = farClip;
            SetCamera3D(mCamera3DState);
        }

        void SetCamera3DTarget(const glm::vec3& target, const glm::vec3& up = glm::vec3(0.0f, 1.0f, 0.0f)) {
            mCamera3DState.target = target;
            mCamera3DState.up = up;
            mCamera3DState.useTarget = true;
            SetCamera3D(mCamera3DState);
        }

        void SetCamera3DProjection(Camera3D::ProjectionMode projection) {
            mCamera3DState.projection = projection;
            SetCamera3D(mCamera3DState);
        }

        virtual void ImGuiStartFrame() = 0;
        virtual void ImGuiEndFrame(SDL_Window* window) = 0;

        // If the window is eg 1920x1080 you can make the internal renderer resolution to 640x420
        // Use TextureFilter::Nearest for pixel art to look nice
        virtual void SetRenderSize(glm::vec2 size, TextureFilter filter) {
            pRenderSize = size;
            if (pRenderSize.x <= 0.0f) {
                pRenderSize.x = 1.0f;
            }
            if (pRenderSize.y <= 0.0f) {
                pRenderSize.y = 1.0f;
            }
            pRenderTextureFilter = filter;
        }

        virtual ~IRenderer() = default;

      protected:
        DirectionalLight& GetOrCreateSunLight() {
            DirectionalLight* firstLight = nullptr;
            mDirectionalLights.ForEach([&](DirectionalLightHandle, DirectionalLight& light) {
                if (!firstLight) {
                    firstLight = &light;
                }
            });
            if (firstLight) {
                return *firstLight;
            }
            return *mDirectionalLights.Get(mDirectionalLights.Emplace());
        }

        LightingState mLightingState{};
        Utils::SlotPool<DirectionalLight, DirectionalLightHandleTag> mDirectionalLights;
        Utils::SlotPool<PointLight, PointLightHandleTag> mPointLights;
        Utils::SlotPool<SpotLight, SpotLightHandleTag> mSpotLights;
        Camera3D mCamera3DState{};
        CubeMap mSkyBoxState{};

        glm::vec2 pRenderSize{};        
        TextureFilter pRenderTextureFilter = TextureFilter::Linear;
    };
} // namespace CE::Renderer
