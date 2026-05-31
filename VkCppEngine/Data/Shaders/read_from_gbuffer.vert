#version 450

#include "shared_graphics.glsl"

// in

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec3 inColor;
layout(location = 3) in vec2 inTexCoord;

// out

layout(location = 0) out vec2 texCoord;

void main() {
    // CS:
    // -1;-1    -1;1
    // -1;1     1;1

    // UV:
    // 0;0      1;0
    // 1;0      1;1

    if (gl_VertexIndex == 0)
    {
        gl_Position = vec4(-1, -1, 0, 1);
        texCoord = vec2(0.0, 0.0);
    }
    else if (gl_VertexIndex == 1)
    {
        gl_Position = vec4(-1, 3, 0, 1);
        texCoord = vec2(0.0, 2.0);
    }
    else
    {
        gl_Position = vec4(3, -1, 0, 1);
        texCoord = vec2(2.0, 0.0);
    }
}