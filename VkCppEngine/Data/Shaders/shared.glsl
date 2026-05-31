#ifndef SHARED_INCLUDED
#define SHARED_INCLUDED

// ===

#define _BR_PUT_STRUCT_INTO_UNIFORM(X) X_UniformBlock { X data; }

// ===

struct InstanceData {
    mat4 mMat;
};

// ===

vec3 getObjectPosWS(mat4 l2w)
{
    return l2w[3].xyz;
}

#endif