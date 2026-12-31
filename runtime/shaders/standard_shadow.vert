#version 450

layout(location = 0) in vec3 inPos;

layout(set = 1, binding = 0) uniform CameraUBO {
    mat4 viewProjection;
    vec4 cameraPosition;
};

layout(set = 1, binding = 1) uniform ModelUBO {
    mat4 model;
};

void main() {
    gl_Position = viewProjection * model * vec4(inPos, 1.0);
}
