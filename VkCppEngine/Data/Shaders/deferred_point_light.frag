#version 450

#include "shared_graphics.glsl"

// input

layout(set = 0, binding = 0) uniform _BR_PUT_STRUCT_INTO_UNIFORM(GlobalData) globalData;

layout(std140, set = 1, binding = 0) readonly buffer InstanceDataBuffer {
    InstanceData instances[];
} instanceDataBuffer;

layout(set = 1, binding = 1) readonly buffer InstanceIndexBuffer {
    uint indexes[];
} instanceIndexBuffer;

layout(input_attachment_index = 0, set = 2, binding = 0) uniform subpassInput GBufferAlbedo;
layout(input_attachment_index = 1, set = 2, binding = 1) uniform subpassInput GBufferNormal;
layout(input_attachment_index = 2, set = 2, binding = 2) uniform subpassInput GBufferDepth;

layout(location = 0) flat in uint outInstanceIdx;

// output

layout(location = 0) out vec4 outColor;

//

void main() {
    InstanceData instanceData = instanceDataBuffer.instances[outInstanceIdx];

    ReadGFragment_in readGFragmentIn;
    readGFragmentIn.GBufferDepth = subpassLoad(GBufferDepth).x;
    readGFragmentIn.GBufferNormal = subpassLoad(GBufferNormal).xyz;
    readGFragmentIn.GBufferAlbedo = subpassLoad(GBufferAlbedo).rgb;
    readGFragmentIn.fragCoord = gl_FragCoord.xy;
    readGFragmentIn.inv_resolution = globalData.data.inv_resolution.xy;
    readGFragmentIn.inv_view_projection = globalData.data.inv_view_projection;
    ReadGFragment_out fragInfo = readGFragment(readGFragmentIn);

    vec3 lightPosWS = getObjectPosWS(instanceData.mMat);
    vec3 dirToLightWS = lightPosWS - fragInfo.world;
    vec3 dirToLightNormWS = normalize(dirToLightWS);

    float NdotL = dot(fragInfo.normal, dirToLightNormWS);
    vec3 lightColor = vec3(1.0, 0.0, 0.0);
    vec3 light = clamp(NdotL, 0.0, 1.0) * lightColor;
    
    float lightRadius = instanceData.mMat[0].x;   // TODO:
    float distanceToLight = length(dirToLightWS);
    light *= clamp(1.0 - distanceToLight / lightRadius, 0.0, 1.0);

    outColor = vec4(fragInfo.albedo * light, 1.0);
}