#version 450

#include "shared_graphics.glsl"

// in

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec3 inColor;
layout(location = 3) in vec2 inTexCoord;

layout(set = 0, binding = 0) uniform _BR_PUT_STRUCT_INTO_UNIFORM(GlobalData) globalData;

layout(std140, set = 1, binding = 0) readonly buffer InstanceDataBuffer {
    InstanceData instances[];
} instanceDataBuffer;

layout(set = 1, binding = 1) readonly buffer InstanceIndexBuffer {
    uint indexes[];
} instanceIndexBuffer;

// out

layout(location = 0) out vec3 vertexColor;
layout(location = 1) out vec2 texCoord;
layout(location = 2) out vec3 normal;

//

void main() {
    uint instanceIdx = instanceIndexBuffer.indexes[gl_InstanceIndex];
    InstanceData instanceData = instanceDataBuffer.instances[instanceIdx];

    vec4 posWS = instanceData.mMat * vec4(inPosition, 1.0);
    vec3 normWS = normalize((instanceData.mMat * vec4(inNormal, 0.0)).xyz);

    gl_Position = globalData.data.pvMat * posWS;
    vertexColor = inColor;
    texCoord = inTexCoord;
    normal = normWS;
}