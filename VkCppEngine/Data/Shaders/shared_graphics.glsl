#ifndef SHARED_GRAPHICS_INCLUDED
#define SHARED_GRAPHICS_INCLUDED

#include "shared.glsl"

// ===

struct GlobalData {
    mat4 pvMat;
    mat4 inv_view_projection;
    vec4 inv_resolution;
    
    vec4 ambientLight;
    vec4 lightDir;
    vec4 lightColor;
};

// ===

struct ReadGFragment_in
{
    float GBufferDepth;
    vec3 GBufferNormal;
    vec3 GBufferAlbedo;

    vec2 fragCoord;
    vec2 inv_resolution;
    mat4 inv_view_projection;
};

struct ReadGFragment_out
{
    float depth;
    vec3 normal;
    vec3 albedo;
    vec3 world;
};

ReadGFragment_out readGFragment(ReadGFragment_in args)
{
    ReadGFragment_out result;

    result.depth = args.GBufferDepth;
    result.normal = 2.0 * args.GBufferNormal - 1.0;
    result.albedo = args.GBufferAlbedo;
    
    vec4 clip = vec4(2.0 * args.fragCoord * args.inv_resolution - 1.0, result.depth, 1.0);
    vec4 world4 = args.inv_view_projection * clip;
    result.world = world4.xyz / world4.w;

    return result;
}

struct WriteGBuffer_in
{
    vec3 normal;
    vec3 albedo;
};

struct WriteGBuffer_out
{
    vec4 normal;
    vec4 albedo;
};

WriteGBuffer_out writeGBuffer(WriteGBuffer_in args)
{
    WriteGBuffer_out result;

    result.albedo = vec4(args.albedo, 0.0);
    result.normal = vec4(args.normal / 2.0 + 0.5, 0.0);
    
    return result;
}

#endif