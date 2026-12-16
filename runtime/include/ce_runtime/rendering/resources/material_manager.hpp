#pragma once

#include <cstdint>
#include <unordered_map>

#include "ce_common/result.hpp"

#include "ce_runtime/rendering/renderer.hpp"
#include "ce_runtime/rendering/resources/texture_manager.hpp"
#include "ce_runtime/rendering/resources/shader_manager.hpp"
#include "ce_runtime/common/fs/vfs.hpp"

namespace CE::Renderer::Resources {
    struct MaterialHandle {
        MaterialHandle() : id(0) {}
        MaterialHandle(const MaterialHandle& other) : id(other.id) {}

        uint64_t id = 0;

        MaterialHandle& operator=(const MaterialHandle& other) {
            id = other.id;
            return *this;
        }

        explicit operator bool() const {
            return id != 0;
        }

        bool operator==(const MaterialHandle& other) const {
            return id == other.id;
        }
    };

    struct MaterialHandleHash {
        size_t operator()(const MaterialHandle& handle) const {
            return std::hash<uint64_t>{}(handle.id);
        }
    };

    class MaterialManager {
      public:
        MaterialManager(
            TextureManager& texture_manager,
            IRenderer& renderer, 
            ShaderManager& shader_manager,
            Common::FS::VFS::VFS& vfs
        );

        MaterialHandle CreateMaterial(TextureHandle tex_handle);
        MaterialHandle CreateMaterial();

        // Internally used
        Material* GetMaterial(MaterialHandle matt_handle);

        void DestroyMaterial(MaterialHandle matt_handle);
        void DestroyAllMaterials();
        // Debug helpers
        size_t Debug_LoadedMaterialsCount() const;

        void SetMaterialAlbedo(MaterialHandle matt_handle, TextureHandle tex_handle);
        void SetMaterialColour(MaterialHandle matt_handle, Colour colour);
        void SetMaterialRoughness(MaterialHandle matt_handle, float roughness);
        void SetMaterialMetallic(MaterialHandle matt_handle, float metallic);

        void SetMetallicRoughnessTexture(MaterialHandle handle, TextureHandle tex_handle);
        void SetNormalTexture(MaterialHandle handle, TextureHandle tex_handle);
        void SetTransparent(MaterialHandle handle, bool transparent);
        void SetDoubleSided(MaterialHandle handle, bool doubleSided);

        // returns false when the material handle could not be found
        bool SetEmissionColour(MaterialHandle handle, Colour colour);
        bool SetEmissionStrength(MaterialHandle handle, float strength);
        // if the texture handle is 0, it sets the emission texture to 0
        bool SetEmissionTexture(MaterialHandle handle, TextureHandle tex_handle);

        // if a shader handle id is zero, this will set the shader to none
        void SetShader(MaterialHandle handle,ShaderHandle shader);

        // material property getters
        bool GetMaterialColour(MaterialHandle handle, Colour& outColour) const;
        bool GetMaterialRoughness(MaterialHandle handle, float& outRoughness) const;
        bool GetMaterialMetallic(MaterialHandle handle, float& outMetallic) const;
        
        uint64_t GetAlbedoTextureID(MaterialHandle handle) const;
        uint64_t GetMetallicRoughnessTextureID(MaterialHandle handle) const;
        uint64_t GetNormalTextureID(MaterialHandle handle) const;
        uint64_t GetEmissionTextureID(MaterialHandle handle) const;

        bool GetEmissionColour(MaterialHandle handle, Colour& outColour) const;
        bool GetEmissionStrength(MaterialHandle handle, float& outStrength) const;

        bool GetTransparent(MaterialHandle handle, bool& outTransparent) const;
        bool GetDoubleSided(MaterialHandle handle, bool& outDoubleSided) const;

        bool GetShader(MaterialHandle handle, Shader*& outShader) const;

        // Loads a material from the VFS (.cemat)
        Result<MaterialHandle> LoadMaterial(const std::string& path);
      private:
        // oldest material file version supported
        static constexpr int32_t kOldestSupportedMaterialFileVersion = 1;
        // current material file version. Allows us to reject too new files which may have invalid formatting
        static constexpr int32_t kCurrentMaterialFileVersion = 1;

        struct MaterialEntry {
            Material Resource;
            ShaderRef Shader;
            TextureRef AlbedoTex;
            TextureRef MetallicRoughnessTex;
            TextureRef NormalTex;
            TextureRef EmissionTex;
            bool IsError;
        };

        MaterialEntry* GetMaterialEntry(MaterialHandle handle);
        uint64_t mNextHandleID = 1;
        TextureManager& mTextureManager;
        ShaderManager& mShaderManager;
        IRenderer& mRenderer;
        Common::FS::VFS::VFS& mVFS;
        std::unordered_map<MaterialHandle, MaterialEntry, MaterialHandleHash> mMaterials;
    };
} // namespace CE::Renderer::Resources
