// minimal stand-in for raylib.h, just enough to compile and run src/pack.c on a desktop without raylib
#ifndef MOCK_RAYLIB_H
#define MOCK_RAYLIB_H
#include <stdbool.h>
#include <stdlib.h>
#include <stdint.h>
typedef struct { float x, y; } Vector2;
typedef struct { float x, y, z; } Vector3;
typedef struct { float x, y, z, w; } Vector4;
typedef Vector4 Quaternion;
typedef struct { float m0, m4, m8, m12, m1, m5, m9, m13, m2, m6, m10, m14, m3, m7, m11, m15; } Matrix;
typedef struct { unsigned char r, g, b, a; } Color;
typedef struct { Vector3 min, max; } BoundingBox;
typedef struct { Vector3 position, target, up; float fovy; int projection; } Camera3D;
typedef Camera3D Camera;
typedef struct Mesh {
    int vertexCount, triangleCount;
    float *vertices, *texcoords, *texcoords2, *normals, *tangents;
    unsigned char *colors;
    unsigned short *indices;
    float *animVertices, *animNormals;
    unsigned char *boneIndices;
    float *boneWeights;
    Matrix *boneMatrices;
    int boneCount;
    unsigned int vaoId;
    unsigned int *vboId;
} Mesh;
static inline void *MemAlloc(unsigned s) { return calloc(1, s); }
static inline void MemFree(void *p) { free(p); }
static inline void UploadMesh(Mesh *m, bool d) { m->vaoId = 1; }
#endif
