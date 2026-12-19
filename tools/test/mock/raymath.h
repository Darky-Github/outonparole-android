#ifndef MOCK_RAYMATH_H
#define MOCK_RAYMATH_H
#include <math.h>
#include "raylib.h"
static inline float Clamp(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline Vector3 Vector3Lerp(Vector3 a, Vector3 b, float t) { return (Vector3){ a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t }; }
static inline Quaternion QuaternionNormalize(Quaternion q) { float l = sqrtf(q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w); if (l == 0) l = 1; return (Quaternion){ q.x/l, q.y/l, q.z/l, q.w/l }; }
static inline Quaternion QuaternionLerp(Quaternion a, Quaternion b, float t) { return (Quaternion){ a.x+(b.x-a.x)*t, a.y+(b.y-a.y)*t, a.z+(b.z-a.z)*t, a.w+(b.w-a.w)*t }; }
static inline Matrix MatrixIdentity(void) { return (Matrix){ 1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1 }; }
static inline Matrix MatrixTranslate(float x, float y, float z) { return (Matrix){ 1,0,0,x, 0,1,0,y, 0,0,1,z, 0,0,0,1 }; }
static inline Matrix MatrixMultiply(Matrix l, Matrix r) {
    Matrix m;
    m.m0 = l.m0*r.m0 + l.m1*r.m4 + l.m2*r.m8 + l.m3*r.m12;   m.m1 = l.m0*r.m1 + l.m1*r.m5 + l.m2*r.m9 + l.m3*r.m13;
    m.m2 = l.m0*r.m2 + l.m1*r.m6 + l.m2*r.m10 + l.m3*r.m14;  m.m3 = l.m0*r.m3 + l.m1*r.m7 + l.m2*r.m11 + l.m3*r.m15;
    m.m4 = l.m4*r.m0 + l.m5*r.m4 + l.m6*r.m8 + l.m7*r.m12;   m.m5 = l.m4*r.m1 + l.m5*r.m5 + l.m6*r.m9 + l.m7*r.m13;
    m.m6 = l.m4*r.m2 + l.m5*r.m6 + l.m6*r.m10 + l.m7*r.m14;  m.m7 = l.m4*r.m3 + l.m5*r.m7 + l.m6*r.m11 + l.m7*r.m15;
    m.m8 = l.m8*r.m0 + l.m9*r.m4 + l.m10*r.m8 + l.m11*r.m12; m.m9 = l.m8*r.m1 + l.m9*r.m5 + l.m10*r.m9 + l.m11*r.m13;
    m.m10 = l.m8*r.m2 + l.m9*r.m6 + l.m10*r.m10 + l.m11*r.m14; m.m11 = l.m8*r.m3 + l.m9*r.m7 + l.m10*r.m11 + l.m11*r.m15;
    m.m12 = l.m12*r.m0 + l.m13*r.m4 + l.m14*r.m8 + l.m15*r.m12; m.m13 = l.m12*r.m1 + l.m13*r.m5 + l.m14*r.m9 + l.m15*r.m13;
    m.m14 = l.m12*r.m2 + l.m13*r.m6 + l.m14*r.m10 + l.m15*r.m14; m.m15 = l.m12*r.m3 + l.m13*r.m7 + l.m14*r.m11 + l.m15*r.m15;
    return m;
}
static inline Matrix QuaternionToMatrix(Quaternion q) {
    Matrix r = MatrixIdentity();
    float a2 = q.x*q.x, b2 = q.y*q.y, c2 = q.z*q.z, ac = q.x*q.z, ab = q.x*q.y, bc = q.y*q.z, ad = q.w*q.x, bd = q.w*q.y, cd = q.w*q.z;
    r.m0 = 1 - 2*(b2 + c2); r.m1 = 2*(ab + cd); r.m2 = 2*(ac - bd);
    r.m4 = 2*(ab - cd); r.m5 = 1 - 2*(a2 + c2); r.m6 = 2*(bc + ad);
    r.m8 = 2*(ac + bd); r.m9 = 2*(bc - ad); r.m10 = 1 - 2*(a2 + b2);
    return r;
}
static inline Matrix MatrixInvert(Matrix m) { return m; }   // not exercised by the format check
#endif
