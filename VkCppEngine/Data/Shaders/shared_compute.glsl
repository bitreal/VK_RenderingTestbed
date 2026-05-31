#ifndef SHARED_COMPUTE_INCLUDED
#define SHARED_COMPUTE_INCLUDED

#include "shared.glsl"

// ===

struct Config {
    vec4 cameraPlanes[6];
    uint drawCalls;
    uint objects;
    uint replaceWithMeshIdx;    // TODO: for copy_draw_args only
    uint a;
};

struct MeshData {
    uint firstIndex;
    uint indexes;
    float maxSizeLS;
    uint a;
};

struct DrawCall {
    uint meshIdx;
    uint firstInstance;
    uint maxInstances;
    uint a;
};

struct ObjectData {
    vec4 positionAndMaxScale;  // w - max scale
    uint drawCallIdx;
    uint a, b, c;
};

struct VkDrawIndexedIndirectCommand {
    uint indexCount;
    uint instanceCount;
    uint firstIndex;
    int vertexOffset;
    uint firstInstance;
};

#endif