#version 450

#include "shared_graphics.glsl"

// in

layout(location = 0) in vec3 vertexColor;
layout(location = 1) in vec2 inTexCoord;
layout(location = 2) in vec3 inNormal;

// out

layout(location = 0) out vec4 outAlbedo;
layout(location = 1) out vec4 outNormal;

//

void main() {
    WriteGBuffer_in writeGBufferIn;
    writeGBufferIn.albedo = vertexColor;
    writeGBufferIn.normal = normalize(inNormal);
    WriteGBuffer_out writeGBufferOut = writeGBuffer(writeGBufferIn);

    outAlbedo = writeGBufferOut.albedo;
    outNormal = writeGBufferOut.normal;
}