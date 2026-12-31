#version 450

layout(location = 0) in vec3 fragWorldPos;
layout(location = 1) in vec3 fragNormal;
layout(location = 2) in vec4 fragColor;
layout(location = 3) in vec2 fragUV;
layout(location = 4) in vec3 fragTangent;
layout(location = 5) in float fragTangentSign;

layout(set = 2, binding = 0) uniform sampler2D albedoSampler;
layout(set = 2, binding = 1) uniform sampler2D normalSampler;
layout(set = 2, binding = 2) uniform sampler2D metallicRoughnessSampler;
layout(set = 2, binding = 3) uniform sampler2D emissionSampler;
layout(set = 2, binding = 4) uniform sampler2D shadowSampler;

layout(set = 3, binding = 0, std140) uniform FragmentShaderUserData {
    vec4 tint;
    vec4 resolution;
    vec4 misc;
    vec4 customVec4[8];
    ivec4 customInt4[4];

    vec4 sunDirectionEnabled;
    vec4 sunColourIntensity;
    vec4 ambientColourIntensity;
    vec4 materialTint;
    vec4 materialProps;
    vec4 emissionColourStrength;
    vec4 cameraPositionShininess;
    vec4 normalExists;
};

layout(set = 3, binding = 1, std140) uniform FragmentShaderLightingData {
    ivec4 lightCounts;
    vec4 directionalLightDirection[32];
    vec4 directionalLightColourIntensity[32];
    vec4 pointLightPositionRange[32];
    vec4 pointLightColourIntensity[32];
    vec4 spotLightPositionRange[32];
    vec4 spotLightDirectionInnerCutoff[32];
    vec4 spotLightColourIntensity[32];
    vec4 spotLightCutoffs[32];
};
layout(set = 3, binding = 2, std140) uniform FragmentShaderShadowData {
    mat4 lightViewProjection;
    vec4 shadowParams;
};
layout(location = 0) out vec4 outColor;

const float PI = 3.14159265359;

float DistributionGGX(vec3 N, vec3 H, float roughness) {
    float a = roughness * roughness;
    float a2 = a * a;
    float NdotH = max(dot(N, H), 0.0);
    float NdotH2 = NdotH * NdotH;
    float num = a2;
    float denom = (NdotH2 * (a2 - 1.0) + 1.0);
    denom = PI * denom * denom;
    return num / max(denom, 0.000001);
}

float GeometrySchlickGGX(float NdotV, float roughness) {
    float r = roughness + 1.0;
    float k = (r * r) / 8.0;
    float num = NdotV;
    float denom = NdotV * (1.0 - k) + k;
    return num / max(denom, 0.000001);
}

float GeometrySmith(vec3 N, vec3 V, vec3 L, float roughness) {
    float NdotV = max(dot(N, V), 0.0);
    float NdotL = max(dot(N, L), 0.0);
    float ggx2 = GeometrySchlickGGX(NdotV, roughness);
    float ggx1 = GeometrySchlickGGX(NdotL, roughness);
    return ggx1 * ggx2;
}

vec3 FresnelSchlick(float cosTheta, vec3 F0) {
    return F0 + (1.0 - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

vec3 EvaluateLight(vec3 lightDir, vec3 radiance, vec3 normal, vec3 viewDir,
                   vec3 albedo, vec3 F0, float metallic, float roughness) {
    vec3 halfwayDir = normalize(lightDir + viewDir);
    float NDF = DistributionGGX(normal, halfwayDir, roughness);
    float G = GeometrySmith(normal, viewDir, lightDir, roughness);
    vec3 F = FresnelSchlick(max(dot(halfwayDir, viewDir), 0.0), F0);
    vec3 numerator = NDF * G * F;
    float denominator = 4.0 * max(dot(normal, viewDir), 0.0) *
                        max(dot(normal, lightDir), 0.0) + 0.0001;
    vec3 specular = numerator / denominator;
    vec3 kS = F;
    vec3 kD = (vec3(1.0) - kS) * (1.0 - metallic);
    float NdotL = max(dot(normal, lightDir), 0.0);
    return (kD * albedo / PI + specular) * radiance * NdotL;
}

void main() {
    vec4 albedoSample = texture(albedoSampler, fragUV) * fragColor * materialTint;
    vec3 albedo = albedoSample.rgb;
    float alpha = albedoSample.a;

    vec3 N = normalize(fragNormal);
    vec3 normal = N;
    // If a normal map is provided, reconstruct normal from tangent-space normal
    if (normalExists.x > 0.5) {
        vec3 T = normalize(fragTangent);
        vec3 B = cross(N, T) * fragTangentSign;
        mat3 TBN = mat3(T, B, N);
        vec3 tangentNormal = texture(normalSampler, fragUV).rgb * 2.0 - 1.0;
        normal = normalize(TBN * tangentNormal);
    }
    
    vec2 metallicRoughness = texture(metallicRoughnessSampler, fragUV).bg;
    float roughness = metallicRoughness.g * materialProps.x;
    float metallic = metallicRoughness.r * materialProps.y;
    roughness = clamp(roughness, 0.05, 1.0);
    metallic = clamp(metallic, 0.0, 1.0);
    
    vec3 viewDir = normalize(cameraPositionShininess.xyz - fragWorldPos);
    vec3 F0 = mix(vec3(0.04), albedo, metallic);
    
    vec3 ambient = ambientColourIntensity.rgb * ambientColourIntensity.a * albedo;
    vec3 lighting = ambient;

    for (int i = 0; i < lightCounts.x; ++i) {
        vec3 lightDir = normalize(-directionalLightDirection[i].xyz);
        vec3 radiance = directionalLightColourIntensity[i].rgb *
                        directionalLightColourIntensity[i].a;
        float shadow = 1.0;
        if (i == 0 && shadowParams.x > 0.5) {
            vec4 shadowPosition = lightViewProjection * vec4(fragWorldPos, 1.0);
            vec3 shadowCoord = shadowPosition.xyz / shadowPosition.w;
            shadowCoord.xy = shadowCoord.xy * 0.5 + 0.5;
            if (all(greaterThanEqual(shadowCoord, vec3(0.0))) &&
                all(lessThanEqual(shadowCoord, vec3(1.0)))) {
                float closestDepth = texture(shadowSampler, shadowCoord.xy).r;
                float bias = max(0.0015 * (1.0 - dot(normal, lightDir)), 0.0005);
                shadow = shadowCoord.z - bias > closestDepth ? 0.0 : 1.0;
            }
        }
        lighting += shadow * EvaluateLight(lightDir, radiance, normal, viewDir, albedo, F0, metallic, roughness);
    }

    for (int i = 0; i < lightCounts.y; ++i) {
        vec3 toLight = pointLightPositionRange[i].xyz - fragWorldPos;
        float distanceToLight = length(toLight);
        float range = pointLightPositionRange[i].w;
        if (distanceToLight >= range || range <= 0.0) {
            continue;
        }
        vec3 lightDir = toLight / max(distanceToLight, 0.0001);
        float attenuation = (1.0 - smoothstep(range * 0.8, range, distanceToLight)) /
                            max(distanceToLight * distanceToLight, 0.01);
        vec3 radiance = pointLightColourIntensity[i].rgb *
                        pointLightColourIntensity[i].a * attenuation;
        lighting += EvaluateLight(lightDir, radiance, normal, viewDir, albedo, F0, metallic, roughness);
    }

    for (int i = 0; i < lightCounts.z; ++i) {
        vec3 toLight = spotLightPositionRange[i].xyz - fragWorldPos;
        float distanceToLight = length(toLight);
        float range = spotLightPositionRange[i].w;
        if (distanceToLight >= range || range <= 0.0) {
            continue;
        }
        vec3 lightDir = toLight / max(distanceToLight, 0.0001);
        float cone = dot(normalize(-lightDir), normalize(spotLightDirectionInnerCutoff[i].xyz));
        float coneAttenuation = smoothstep(spotLightCutoffs[i].x,
                                           spotLightDirectionInnerCutoff[i].w, cone);
        float attenuation = (1.0 - smoothstep(range * 0.8, range, distanceToLight)) /
                            max(distanceToLight * distanceToLight, 0.01);
        vec3 radiance = spotLightColourIntensity[i].rgb *
                        spotLightColourIntensity[i].a * attenuation * coneAttenuation;
        lighting += EvaluateLight(lightDir, radiance, normal, viewDir, albedo, F0, metallic, roughness);
    }
    
    vec3 emissionSample = texture(emissionSampler, fragUV).rgb;
    vec3 emission = emissionSample * emissionColourStrength.rgb * emissionColourStrength.a;

    lighting += emission;

    outColor = vec4(lighting, alpha);

    outColor = vec4(lighting, alpha);
}
