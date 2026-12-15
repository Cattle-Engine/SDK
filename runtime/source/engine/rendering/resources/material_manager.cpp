#include <yaml-cpp/exceptions.h>
#include <yaml-cpp/yaml.h>

#include "ce_runtime/rendering/resources/material_manager.hpp"
#include <format>

#include "ce_runtime/common/fs/file_provider.hpp"
#include "ce_runtime/common/tracelog.hpp"
#include "ce_runtime/rendering/renderer.hpp"
#include "ce_runtime/rendering/resources/shader_manager.hpp"

namespace CE::Renderer::Resources {
    MaterialManager::MaterialManager(
        TextureManager& texture_manager, 
        IRenderer& renderer, 
        ShaderManager& shader_manager,
        Common::FS::VFS::VFS& vfs
    ) : mTextureManager(texture_manager), mShaderManager(shader_manager), mRenderer(renderer), mVFS(vfs) {}

    MaterialManager::MaterialEntry* MaterialManager::GetMaterialEntry(MaterialHandle handle) {
        auto list = mMaterials.find(handle);
        if (list != mMaterials.end()) {
            return &list->second;
        }
        return nullptr;
    }

    MaterialHandle MaterialManager::CreateMaterial(TextureHandle tex_handle) {
        MaterialEntry entry;
        entry.AlbedoTex = mTextureManager.Acquire(tex_handle);

        if (!entry.AlbedoTex.IsValid()) {
            entry.IsError = true;
            CE_LOG(LogLevel::Error, "[Material Manager] Invalid texture handle!");
            entry.Resource.albedo = mRenderer.GetErrorTexture();
        } else {
            entry.IsError = false;
            entry.Resource.albedo = entry.AlbedoTex.Get();
        }
        MaterialHandle handle;
        handle.id = mNextHandleID++;
        mMaterials.emplace(handle, std::move(entry));
        return handle;
    }

    MaterialHandle MaterialManager::CreateMaterial() {
        MaterialEntry entry;
        entry.IsError = false;
        MaterialHandle handle;
        handle.id = mNextHandleID++;
        mMaterials.emplace(handle, std::move(entry));
        return handle;     
    }

    void MaterialManager::SetMaterialColour(MaterialHandle matt_handle, Colour colour) {
        auto *entry = GetMaterialEntry(matt_handle);
        if (entry) {
            entry->Resource.tint = colour;
        }
    }

    void MaterialManager::SetMaterialRoughness(MaterialHandle matt_handle, float roughness) {
        auto* entry = GetMaterialEntry(matt_handle);
        if (entry) {
            entry->Resource.roughness = roughness;
        }
    }

    void MaterialManager::SetTransparent(MaterialHandle handle, bool transparent) {
        auto* entry = GetMaterialEntry(handle);
        if (entry) {
            entry->Resource.isTransparent = transparent;
        }
    }

    void MaterialManager::SetDoubleSided(MaterialHandle handle, bool doubleSided) {
        auto* entry = GetMaterialEntry(handle);
        if (entry) {
            entry->Resource.isDoubleSided = doubleSided;
        }
    }

    void MaterialManager::SetMaterialMetallic(MaterialHandle matt_handle, float metallic) {
        auto* entry = GetMaterialEntry(matt_handle);
        if (entry) {
            entry->Resource.metallic = metallic;
        }
    }

    void MaterialManager::SetMaterialAlbedo(MaterialHandle matt_handle, TextureHandle tex_handle) {
        auto* entry = GetMaterialEntry(matt_handle);
        if (entry) {
            entry->AlbedoTex = mTextureManager.Acquire(tex_handle);

            if (entry->AlbedoTex.IsValid()) {
                entry->Resource.albedo = entry->AlbedoTex.Get();
            } else {
                entry->Resource.albedo = mRenderer.GetErrorTexture();
            }
        }
    }

    void MaterialManager::SetMetallicRoughnessTexture(MaterialHandle matt_handle, TextureHandle tex_handle) {
        auto* entry = GetMaterialEntry(matt_handle);
        if (entry) {
            entry->MetallicRoughnessTex = mTextureManager.Acquire(tex_handle);

            if (entry->MetallicRoughnessTex.IsValid()) {
                entry->Resource.metallicRoughnessTex = entry->MetallicRoughnessTex.Get();
            } else {
                entry->Resource.metallicRoughnessTex = nullptr;
            }
        }
    }

    void MaterialManager::SetNormalTexture(MaterialHandle matt_handle, TextureHandle tex_handle) {
        auto* entry = GetMaterialEntry(matt_handle);
        if (entry) {
            entry->NormalTex = mTextureManager.Acquire(tex_handle);

            if (entry->NormalTex.IsValid()) {
                entry->Resource.normal = entry->NormalTex.Get();
            } else {
                entry->Resource.normal = nullptr;
            }
        }
    }

    void MaterialManager::DestroyMaterial(MaterialHandle handle) {
        auto it = mMaterials.find(handle);
        if (it == mMaterials.end())
            return;

        mMaterials.erase(it);
    }

    Material* MaterialManager::GetMaterial(MaterialHandle handle) {
        auto* material = GetMaterialEntry(handle);

        if (material) {
            return &material->Resource;
        }

        return nullptr;
    }

    void MaterialManager::DestroyAllMaterials() {
        mMaterials.clear();
    }

    size_t MaterialManager::Debug_LoadedMaterialsCount() const {
        return mMaterials.size();
    }

    void MaterialManager::SetShader(MaterialHandle handle,ShaderHandle shader) {
        auto* material = GetMaterialEntry(handle);

        if (material) {
            material->Shader = mShaderManager.AcquireRef(shader);
            if (!material->Shader.IsValid()) {
                material->Resource.shader = nullptr;
            } else {
                material->Resource.shader = material->Shader.Get();
            }
        }
    }

    bool MaterialManager::SetEmissionColour(MaterialHandle handle, Colour colour) {
        auto* material = GetMaterial(handle);

        if (material) {
            material->emissionColour = colour;
            return true;
        }

        CE_LOG(LogLevel::Error, "[Material Manager] [SetEmissionColour] Material {} not found.", handle.id);
        return false;
    }

    bool MaterialManager::SetEmissionStrength(MaterialHandle handle, float strength) {
        auto* material = GetMaterial(handle);

        if (material) {
            material->emissionStrength = strength;
            return true;
        }
        CE_LOG(LogLevel::Error, "[Material Manager] [SetEmissionStrength] Material {} not found.", handle.id);
        return false;
    }

    bool MaterialManager::SetEmissionTexture(MaterialHandle handle, TextureHandle tex_handle) {
        auto* material = GetMaterialEntry(handle);

        if (material) {
            material->EmissionTex = mTextureManager.Acquire(tex_handle);
            if (!material->EmissionTex.IsValid()) {
                CE_LOG(LogLevel::Error, "[Material Manager] [SetEmissionTexture] Could not find texture handle");
                material->EmissionTex.Reset();
                material->Resource.emissionTex = nullptr;
                return false;
            }
            material->Resource.emissionTex = material->EmissionTex.Get();
            return true;
        }
        return false;
    }

    bool MaterialManager::GetMaterialColour(MaterialHandle handle, Colour& outColour) const {
        auto it = mMaterials.find(handle);
        if (it == mMaterials.end()) return false;

        outColour = it->second.Resource.tint;
        return true;
    }

    bool MaterialManager::GetMaterialRoughness(MaterialHandle handle, float& outRoughness) const {
        auto it = mMaterials.find(handle);
        if (it == mMaterials.end()) return false;

        outRoughness = it->second.Resource.roughness;
        return true;
    }

    bool MaterialManager::GetMaterialMetallic(MaterialHandle handle, float& outMetallic) const {
        auto it = mMaterials.find(handle);
        if (it == mMaterials.end()) return false;

        outMetallic = it->second.Resource.metallic;
        return true;
    }

    uint64_t MaterialManager::GetAlbedoTextureID(MaterialHandle handle) const {
        auto it = mMaterials.find(handle);
        return it != mMaterials.end() ? it->second.AlbedoTex.GetHandleID() : 0;
    }

    uint64_t MaterialManager::GetMetallicRoughnessTextureID(MaterialHandle handle) const {
        auto it = mMaterials.find(handle);
        return it != mMaterials.end() ? it->second.MetallicRoughnessTex.GetHandleID() : 0;
    }

    uint64_t MaterialManager::GetNormalTextureID(MaterialHandle handle) const {
        auto it = mMaterials.find(handle);
        return it != mMaterials.end() ? it->second.NormalTex.GetHandleID() : 0;
    }

    uint64_t MaterialManager::GetEmissionTextureID(MaterialHandle handle) const {
        auto it = mMaterials.find(handle);
        return it != mMaterials.end() ? it->second.EmissionTex.GetHandleID() : 0;
    }
    
    bool MaterialManager::GetEmissionColour(MaterialHandle handle, Colour& outColour) const {
        auto it = mMaterials.find(handle);
        if (it == mMaterials.end()) return false;

        outColour = it->second.Resource.emissionColour;
        return true;
    }

    bool MaterialManager::GetEmissionStrength(MaterialHandle handle, float& outStrength) const {
        auto it = mMaterials.find(handle);
        if (it == mMaterials.end()) return false;

        outStrength = it->second.Resource.emissionStrength;
        return true;
    }

    bool MaterialManager::GetTransparent(MaterialHandle handle, bool& outTransparent) const {
        auto it = mMaterials.find(handle);
        if (it == mMaterials.end()) return false;

        outTransparent = it->second.Resource.isTransparent;
        return true;
    }

    bool MaterialManager::GetDoubleSided(MaterialHandle handle, bool& outDoubleSided) const {
        auto it = mMaterials.find(handle);
        if (it == mMaterials.end()) return false;

        outDoubleSided = it->second.Resource.isDoubleSided;
        return true;
    }

    bool MaterialManager::GetShader(MaterialHandle handle, Shader*& outShader) const {
        auto it = mMaterials.find(handle);
        if (it == mMaterials.end()) return false;

        outShader = it->second.Resource.shader;
        return true;
    }

    Result<MaterialHandle> MaterialManager::LoadMaterial(const std::string& path) {
        CE_LOG(LogLevel::Debug, "[MaterialManager] Attempting to load material file '{}'", path);

        if (!mVFS.FileExists(path)) {
            return Error {
                .message = std::format("Material file '{}' does not exist", path),
                .context = "MaterialManager::LoadMaterial",
            };
        }

        auto file = mVFS.OpenFile(path, Common::FS::VFS::OpenFlags::Read);
        if (!file) {
            return Error {
                .message = std::format("Failed to open material file '{}'", path),
                .context = "MaterialManager::LoadMaterial",
            };
        }

        auto file_contents = file->ReadToString();
        if (!file_contents) {
            return Error {
                .message = std::format("Failed to read material file '{}'", path),
                .context = "MaterialManager::LoadMaterial",
            };
        }

        try {
            YAML::Node data = YAML::Load(*file_contents);
            YAML::Node material = data["ce_material"];

            if (!material || !material.IsMap()) {
                return Error {
                    .message = std::format(
                        "Material file '{}' has an invalid structure: expected a 'ce_material' mapping at the root",
                        path
                    ),
                    .context = "MaterialManager::LoadMaterial",
                };
            }

            // Validate version
            if (!material["version"] || !material["version"].IsScalar()) {
                return Error {
                    .message = std::format("Material file '{}' has no valid version", path),
                    .context = "MaterialManager::LoadMaterial",
                };
            }

            const int32_t version = material["version"].as<int32_t>();

            if (version < kOldestSupportedMaterialFileVersion) {
                return Error {
                    .message = std::format(
                        "Material file '{}' version is too old. Minimum supported version is {}, got {}",
                        path, kOldestSupportedMaterialFileVersion, version
                    ),
                    .context = "MaterialManager::LoadMaterial",
                };
            }

            if (version > kCurrentMaterialFileVersion) {
                return Error {
                    .message = std::format(
                        "Material file '{}' version is too new. Maximum supported version is {}, got {}",
                        path, kCurrentMaterialFileVersion, version
                    ),
                    .context = "MaterialManager::LoadMaterial",
                };
            }

            // Default properties
            Colour albedo_colour(1.0f, 1.0f, 1.0f, 1.0f);
            Colour emission_colour(0.0f, 0.0f, 0.0f, 1.0f);

            float metallic = 0.0f;
            float roughness = 1.0f;
            float emission_strength = 0.0f;

            bool transparent = false;
            bool double_sided = false;

            // Resource paths
            std::string albedo_texture;
            std::string metallic_roughness_texture;
            std::string normal_texture;
            std::string emission_texture;
            std::string shader_path;

            // Parse surface
            YAML::Node surface = material["surface"];

            if (surface) {
                if (!surface.IsMap()) {
                    return Error {
                        .message = std::format("Material file '{}': 'surface' must be a mapping", path),
                        .context = "MaterialManager::LoadMaterial",
                    };
                }

                metallic = surface["metallic"].as<float>(0.0f);
                roughness = surface["roughness"].as<float>(1.0f);

                if (metallic < 0.0f || metallic > 1.0f) {
                    return Error {
                        .message = std::format("Material file '{}': metallic must be between 0.0 and 1.0", path),
                        .context = "MaterialManager::LoadMaterial",
                    };
                }

                if (roughness < 0.0f || roughness > 1.0f) {
                    return Error {
                        .message = std::format("Material file '{}': roughness must be between 0.0 and 1.0", path),
                        .context = "MaterialManager::LoadMaterial",
                    };
                }

                YAML::Node albedo = surface["albedo"];

                if (albedo) {
                    if (!albedo.IsMap()) {
                        return Error {
                            .message = std::format("Material file '{}': 'surface.albedo' must be a mapping", path),
                            .context = "MaterialManager::LoadMaterial",
                        };
                    }

                    if (albedo["colour"]) {
                        auto values = albedo["colour"].as<std::vector<float>>();

                        if (values.size() != 4) {
                            return Error {
                                .message = std::format("Material file '{}': albedo colour requires 4 components", path),
                                .context = "MaterialManager::LoadMaterial",
                            };
                        }

                        albedo_colour = Colour(
                            values[0], values[1], values[2], values[3]
                        );
                    }

                    if (albedo["texture"] && !albedo["texture"].IsNull()) {
                        albedo_texture = albedo["texture"].as<std::string>();
                    }
                }

                if (surface["metallic_roughness_texture"] &&
                    !surface["metallic_roughness_texture"].IsNull()) {
                    metallic_roughness_texture =
                        surface["metallic_roughness_texture"].as<std::string>();
                }

                if (surface["normal_texture"] &&
                    !surface["normal_texture"].IsNull()) {
                    normal_texture = surface["normal_texture"].as<std::string>();
                }
            }

            // Parse emission
            YAML::Node emission = material["emission"];

            if (emission) {
                if (!emission.IsMap()) {
                    return Error {
                        .message = std::format("Material file '{}': 'emission' must be a mapping", path),
                        .context = "MaterialManager::LoadMaterial",
                    };
                }

                emission_strength = emission["strength"].as<float>(0.0f);

                if (emission_strength < 0.0f) {
                    return Error {
                        .message = std::format("Material file '{}': emission strength cannot be negative", path),
                        .context = "MaterialManager::LoadMaterial",
                    };
                }

                if (emission["colour"]) {
                    auto values = emission["colour"].as<std::vector<float>>();

                    if (values.size() != 4) {
                        return Error {
                            .message = std::format("Material file '{}': emission colour requires 4 components", path),
                            .context = "MaterialManager::LoadMaterial",
                        };
                    }

                    emission_colour = Colour(
                        values[0], values[1], values[2], values[3]
                    );
                }

                if (emission["texture"] && !emission["texture"].IsNull()) {
                    emission_texture = emission["texture"].as<std::string>();
                }
            }

            // Parse rendering
            YAML::Node rendering = material["rendering"];

            if (rendering) {
                if (!rendering.IsMap()) {
                    return Error {
                        .message = std::format("Material file '{}': 'rendering' must be a mapping", path),
                        .context = "MaterialManager::LoadMaterial",
                    };
                }

                transparent = rendering["transparent"].as<bool>(false);
                double_sided = rendering["double_sided"].as<bool>(false);
            }

            // Parse shader
            if (material["shader"] && !material["shader"].IsNull()) {
                shader_path = material["shader"].as<std::string>();
            }

            // Construct material entry
            MaterialEntry entry;
            entry.IsError = false;

            entry.Resource.tint = albedo_colour;
            entry.Resource.metallic = metallic;
            entry.Resource.roughness = roughness;

            entry.Resource.emissionColour = emission_colour;
            entry.Resource.emissionStrength = emission_strength;

            entry.Resource.isTransparent = transparent;
            entry.Resource.isDoubleSided = double_sided;

            // Load albedo texture
            auto load_texture = [&](const std::string& texture_path, TextureRef& reference, Texture*& resource) -> bool {
                if (texture_path.empty()) {
                    resource = nullptr;
                    return true;
                }

                TextureHandle texture_handle = mTextureManager.Load(texture_path);

                if (!texture_handle) {
                    return false;
                }

                reference = mTextureManager.Acquire(texture_handle);

                if (!reference.IsValid()) {
                    return false;
                }

                resource = reference.Get();
                return true;
            };

            if (!load_texture(albedo_texture, entry.AlbedoTex, entry.Resource.albedo)) {
                return Error {
                    .message = std::format("Failed to load albedo texture '{}' for material '{}'", albedo_texture, path),
                    .context = "MaterialManager::LoadMaterial",
                };
            }

            if (!load_texture(metallic_roughness_texture, entry.MetallicRoughnessTex, entry.Resource.metallicRoughnessTex)) {
                return Error {
                    .message = std::format("Failed to load metallic-roughness texture '{}' for material '{}'", metallic_roughness_texture, path),
                    .context = "MaterialManager::LoadMaterial",
                };
            }

            if (!load_texture(normal_texture, entry.NormalTex, entry.Resource.normal)) {
                return Error {
                    .message = std::format("Failed to load normal texture '{}' for material '{}'", normal_texture, path),
                    .context = "MaterialManager::LoadMaterial",
                };
            }

            if (!load_texture(emission_texture, entry.EmissionTex, entry.Resource.emissionTex)) {
                return Error {
                    .message = std::format("Failed to load emission texture '{}' for material '{}'", emission_texture, path),
                    .context = "MaterialManager::LoadMaterial",
                };
            }

            // Load shader
            if (!shader_path.empty()) {
                ShaderHandle shader_handle = mShaderManager.Load(shader_path);

                if (!shader_handle || !mShaderManager.ShaderExists(shader_handle)) {
                    return Error {
                        .message = std::format("Failed to load shader '{}' for material '{}'", shader_path, path),
                        .context = "MaterialManager::LoadMaterial",
                    };
                }

                entry.Shader = mShaderManager.AcquireRef(shader_handle);

                if (!entry.Shader.IsValid()) {
                    return Error {
                        .message = std::format("Failed to acquire shader '{}' for material '{}'", shader_path, path),
                        .context = "MaterialManager::LoadMaterial",
                    };
                }

                entry.Resource.shader = entry.Shader.Get();
            }

            MaterialHandle handle;
            handle.id = mNextHandleID++;

            mMaterials.emplace(handle, std::move(entry));

            CE_LOG(LogLevel::Debug, "[MaterialManager] Successfully loaded material '{}' (ID: {})", path, handle.id);

            return handle;

        } catch (const YAML::Exception& e) {
            return Error {
                .message = std::format("Failed to parse material file '{}': {}", path, e.what()),
                .context = "Yaml-Cpp",
            };
        }
    }
} // namespace CE::Renderer::Resources
