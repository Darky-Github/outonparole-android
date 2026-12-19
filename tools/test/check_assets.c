// loads build/assets.c through the game's own pack.c and sanity-checks every mesh and clip
#include <stdio.h>
#include <string.h>
#include "game.h"

static int bad;
#define CHECK(c, ...) do { if (!(c)) { bad++; printf("FAIL: " __VA_ARGS__); printf("\n"); } } while (0)

static void mesh_ok(const char *what, Mesh m, bool skinned)
{
    CHECK(m.vertexCount > 3 && m.triangleCount > 0, "%s empty (%d v, %d t)", what, m.vertexCount, m.triangleCount);
    float lo[3] = { 1e9, 1e9, 1e9 }, hi[3] = { -1e9, -1e9, -1e9 };
    for (int i = 0; i < m.vertexCount; i++) {
        for (int a = 0; a < 3; a++) { float v = m.vertices[i * 3 + a]; if (v < lo[a]) lo[a] = v; if (v > hi[a]) hi[a] = v; }
        float nl = 0;
        for (int a = 0; a < 3; a++) nl += m.normals[i * 3 + a] * m.normals[i * 3 + a];
        CHECK(nl > 0.8f && nl < 1.2f, "%s normal %d length^2 %.2f", what, i, nl);
        if (skinned) {
            float ws = 0;
            for (int c = 0; c < 4; c++) ws += m.boneWeights[i * 4 + c];
            CHECK(fabsf(ws - 1) < 0.01f, "%s weights sum %.3f", what, ws);
            CHECK(m.boneIndices[i * 4] < skel.count, "%s bone id %d", what, m.boneIndices[i * 4]);
        }
    }
    for (int i = 0; i < m.triangleCount * 3; i++) CHECK(m.indices[i] < m.vertexCount, "%s index %d out of range", what, m.indices[i]);
    printf("%-14s %5d verts %5d tris  bbox x %.2f..%.2f y %.2f..%.2f z %.2f..%.2f\n", what, m.vertexCount, m.triangleCount, lo[0], hi[0], lo[1], hi[1], lo[2], hi[2]);
}

int main(void)
{
    assets_load();
    static const char *cn[] = { "sedan", "compact", "hatch", "minivan", "pickup", "suv", "wagon", "offroad", "cop", "taxi" };
    for (int i = 0; i < CAR_MODELS; i++) {
        char n[32];
        CarModel *c = &car_models[i];
        snprintf(n, sizeof n, "%s body", cn[i]); mesh_ok(n, c->body, false);
        snprintf(n, sizeof n, "%s wheel", cn[i]); mesh_ok(n, c->wheel, false);
        CHECK(c->wheel_r > 0.2f && c->wheel_r < 0.5f, "%s wheel radius %.2f", cn[i], c->wheel_r);
        CHECK(c->size.z > 3 && c->size.z < 6 && c->size.x > 1.4f && c->size.x < 2.2f, "%s size %.2f %.2f %.2f", cn[i], c->size.x, c->size.y, c->size.z);
        CHECK(c->mass_kg > 1000 && c->mass_kg < 2500, "%s mass %.0f", cn[i], c->mass_kg);
        CHECK(c->wheel_pos[0].z > 0 && c->wheel_pos[2].z < 0 && c->wheel_pos[0].x > 0 && c->wheel_pos[1].x < 0, "%s wheel layout", cn[i]);
    }
    CHECK(skel.count == 15, "skeleton count %d", skel.count);
    CHECK(skel.parent[0] == -1 && skel.hips == 0, "root bone");
    CHECK(skel.head == 2 && skel.hand_r == 8 && skel.hand_l == 5 && skel.spine == 1, "special bones");
    for (int i = 0; i < BODY_COUNT; i++) mesh_ok(i ? "body female" : "body male", body_mesh[i], true);
    for (int i = 0; i < HAIR_COUNT; i++) { char n[16]; snprintf(n, sizeof n, "hair %d", i); mesh_ok(n, hair_mesh[i], true); }
    for (int i = W_PISTOL; i < W_COUNT; i++) { char n[16]; snprintf(n, sizeof n, "gun %d", i); mesh_ok(n, gun_mesh[i], false); }
    mesh_ok("heli body", heli_mesh[0], false);
    mesh_ok("heli rotor", heli_mesh[1], false);
    for (int i = 0; i < A_COUNT; i++) {
        Clip *c = &clips[i];
        CHECK(c->frames > 4 && c->frames < 200, "clip %d frames %d", i, c->frames);
        float hmin = 1e9, hmax = -1e9;
        for (int f = 0; f < c->frames; f++) {
            hmin = fminf(hmin, c->hips[f].y); hmax = fmaxf(hmax, c->hips[f].y);
            for (int b = 0; b < skel.count; b++) {
                Quaternion q = c->rot[f * skel.count + b];
                float l = q.x*q.x + q.y*q.y + q.z*q.z + q.w*q.w;
                CHECK(fabsf(l - 1) < 0.01f, "clip %d frame %d bone %d |q|^2=%.3f", i, f, b, l);
            }
        }
        CHECK(hmin > -0.2f && hmax < 1.3f, "clip %d hips y %.2f..%.2f", i, hmin, hmax);
        printf("clip %2d: %3d frames loop=%d hips y %.2f..%.2f\n", i, c->frames, c->loop, hmin, hmax);
    }
    printf(bad ? "\n%d problem(s)\n" : "\nall asset checks passed\n", bad);
    return bad != 0;
}
