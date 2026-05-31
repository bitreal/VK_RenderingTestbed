#version 450

#include "shared_graphics.glsl"

// input

layout(set = 0, binding = 0) uniform _BR_PUT_STRUCT_INTO_UNIFORM(GlobalData) globalData;

layout(input_attachment_index = 0, set = 2, binding = 0) uniform subpassInput GBufferAlbedo;
layout(input_attachment_index = 1, set = 2, binding = 1) uniform subpassInput GBufferNormal;
layout(input_attachment_index = 2, set = 2, binding = 2) uniform subpassInput GBufferDepth;

layout(location = 0) in vec2 inTexCoord;

// output

layout(location = 0) out vec4 outColor;

//

void main() {
    ReadGFragment_in readGFragmentIn;
    readGFragmentIn.GBufferAlbedo = subpassLoad(GBufferAlbedo).rgb;
    readGFragmentIn.GBufferNormal = subpassLoad(GBufferNormal).xyz;
    readGFragmentIn.GBufferDepth = subpassLoad(GBufferDepth).x;
    readGFragmentIn.fragCoord = gl_FragCoord.xy;
    readGFragmentIn.inv_resolution = globalData.data.inv_resolution.xy;
    readGFragmentIn.inv_view_projection = globalData.data.inv_view_projection;
    ReadGFragment_out fragInfo = readGFragment(readGFragmentIn);

    float NdotL = dot(fragInfo.normal, globalData.data.lightDir.xyz);
    vec3 light = clamp(NdotL, 0.0, 1.0) * globalData.data.lightColor.rgb + globalData.data.ambientLight.rgb;

    outColor = vec4(fragInfo.albedo * light, 1.0);
}