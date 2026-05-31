#version 450

#include "shared_graphics.glsl"

// in

layout(location = 0) in vec3 vertexColor;
layout(location = 1) in vec2 texCoord;
layout(location = 2) in vec3 normal;

// out

layout(location = 0) out vec4 outColor;

//

void main() {
    outColor = vec4(vertexColor.rgb, 1.0);
}