#version 450

#include "shared_graphics.glsl"

// in

layout(location = 0) in vec3 vertexColor;
layout(location = 1) in vec2 inTexCoord;
layout(location = 2) in vec3 inNormal;

layout(set = 0, binding = 0) uniform _BR_PUT_STRUCT_INTO_UNIFORM(GlobalData) globalData;

// out

layout(location = 0) out vec4 outColor;

//

void main() {
    vec3 normal = normalize(inNormal);
    float NdotL = dot(normal, globalData.data.lightDir.xyz);
    vec3 light = clamp(NdotL, 0.0, 1.0) * globalData.data.lightColor.rgb + globalData.data.ambientLight.rgb;
    outColor = vec4(vertexColor.rgb * light, 1.0);
}