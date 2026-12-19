#include "touch.h"
#include <math.h>
#include <string.h>

enum { K_NONE, K_STICK, K_LOOK, K_BTN };
enum { B_FIRE, B_AIM, B_RELOAD, B_JUMP, B_NEXT, B_PREV, B_ENTER, B_CROUCH, B_HORN, B_CAM, B_MAP, B_PAUSE, B_COUNT };

typedef struct { bool on, seen; int id, kind, btn; Vector2 origin, pos, last; } Finger;
typedef struct { float x, y, r; bool vis; } Spot;

#define MAXF 10
#define LOOK_RAD_PER_PX 0.0042f   // at 1080 px screen height, scaled for other heights

static Finger fing[MAXF];
static Spot spot[B_COUNT];
static bool latched[B_COUNT];       // CROUCH and MAP toggle
static float stick_x, stick_y;      // -1..1, y up
static Vector2 stick_origin, stick_pos;
static bool stick_on;
static float lw, lh;                // size used by the last layout

static const struct { const char *foot, *car; uint16_t bit; bool toggle; } info[B_COUNT] = {
    [B_FIRE]   = { "FIRE",   NULL,     BTN_FIRE,   false },
    [B_AIM]    = { "AIM",    "HORN",   0,          false },   // bit chosen by state, see btn_bit()
    [B_RELOAD] = { "RELOAD", "CAM",    0,          false },
    [B_JUMP]   = { "JUMP",   "BRAKE",  BTN_JUMP,   false },
    [B_NEXT]   = { ">",      NULL,     BTN_NEXT,   false },
    [B_PREV]   = { "<",      NULL,     BTN_PREV,   false },
    [B_ENTER]  = { "CAR",    "EXIT",   BTN_ENTER,  false },
    [B_CROUCH] = { "DUCK",   NULL,     BTN_CROUCH, true  },
    [B_HORN]   = { NULL,     NULL,     BTN_HORN,   false },
    [B_CAM]    = { NULL,     NULL,     BTN_CAM,    false },
    [B_MAP]    = { "MAP",    "MAP",    BTN_MAP,    true  },
    [B_PAUSE]  = { "II",     "II",     BTN_PAUSE,  false },
};

static bool in_car(void) { return peds[PLAYER].car >= 0 && peds[PLAYER].used; }

// AIM/RELOAD slots turn into HORN/CAM in a car
static uint16_t btn_bit(int b, bool car)
{
    if (b == B_AIM) return car ? BTN_HORN : BTN_AIM;
    if (b == B_RELOAD) return car ? BTN_CAM : BTN_RELOAD;
    return info[b].bit;
}

static void layout(int w, int h)
{
    lw = (float)w; lh = (float)h;
    float s = h / 1080.0f, m = fmaxf(48 * s, w * 0.035f);
    bool car = in_car();
    float fx = w - m - 140 * s, fy = h - m - 190 * s;
    memset(spot, 0, sizeof spot);
#define SPOT(id, dx, dy, rad, v) spot[id] = (Spot){ fx + (dx) * s, fy + (dy) * s, (rad) * s, (v) }
    SPOT(B_FIRE,   0,    0,   100, !car);
    SPOT(B_AIM,    -205, 10,  64,  true);
    SPOT(B_RELOAD, -185, -170, 56, true);
    SPOT(B_JUMP,   -20,  -215, 62, true);
    SPOT(B_NEXT,   125,  -175, 44, !car);
    SPOT(B_PREV,   125,  -265, 44, !car);
    SPOT(B_ENTER,  -340, -60,  60, true);
    SPOT(B_CROUCH, -345, -200, 46, !car);
    spot[B_MAP]   = (Spot){ m + 150 * s, 142 * s, 40 * s, true };
    spot[B_PAUSE] = (Spot){ m + 40 * s, 142 * s, 40 * s, true };
#undef SPOT
}

static int hit_button(Vector2 p)
{
    for (int b = 0; b < B_COUNT; b++) {
        if (!spot[b].vis) continue;
        float dx = p.x - spot[b].x, dy = p.y - spot[b].y, r = spot[b].r * 1.15f;   // a little forgiving
        if (dx * dx + dy * dy <= r * r) return b;
    }
    return -1;
}

uint16_t touch_read(int w, int h, Input *in)
{
    layout(w, h);
    bool car = in_car();
    float s = h / 1080.0f;
    float stick_r = 110 * s;
    float sens = LOOK_RAD_PER_PX * 1080.0f / (float)h;

    // match this frame's touch points to the fingers we are already tracking
    for (int i = 0; i < MAXF; i++) fing[i].seen = false;
    int n = GetTouchPointCount();
    for (int t = 0; t < n && t < MAXF; t++) {
        int id = GetTouchPointId(t);
        Vector2 p = GetTouchPosition(t);
        Finger *f = NULL;
        for (int i = 0; i < MAXF; i++) if (fing[i].on && fing[i].id == id) { f = &fing[i]; break; }
        if (!f) {
            for (int i = 0; i < MAXF; i++) if (!fing[i].on) { f = &fing[i]; break; }
            if (!f) continue;
            *f = (Finger){ .on = true, .id = id, .origin = p, .pos = p, .last = p, .kind = K_LOOK, .btn = -1 };
            int b = hit_button(p);
            if (b >= 0) {
                f->kind = K_BTN; f->btn = b;
                if (info[b].toggle) latched[b] = !latched[b];
            } else if (p.x < w * 0.45f && p.y > h * 0.18f && !stick_on) {
                f->kind = K_STICK;
                stick_on = true;
                stick_origin = p;
            }
        }
        f->seen = true;
        f->pos = p;
    }

    uint16_t held = 0;
    float lx = 0, ly = 0;
    for (int i = 0; i < MAXF; i++) {
        Finger *f = &fing[i];
        if (!f->on) continue;
        if (!f->seen) {                       // finger lifted
            if (f->kind == K_STICK) { stick_on = false; stick_x = stick_y = 0; }
            f->on = false;
            continue;
        }
        if (f->kind == K_STICK) {
            Vector2 d = { f->pos.x - stick_origin.x, f->pos.y - stick_origin.y };
            float len = hypotf(d.x, d.y);
            if (len > stick_r) {              // the base follows the thumb, so it never runs out of room
                stick_origin.x += d.x / len * (len - stick_r);
                stick_origin.y += d.y / len * (len - stick_r);
                d = (Vector2){ f->pos.x - stick_origin.x, f->pos.y - stick_origin.y };
                len = stick_r;
            }
            stick_pos = f->pos;
            float k = len / stick_r;
            if (k < 0.12f) { stick_x = stick_y = 0; }   // dead zone
            else {
                k = (k - 0.12f) / 0.88f;
                stick_x = d.x / (len > 0 ? len : 1) * k;
                stick_y = -d.y / (len > 0 ? len : 1) * k;
            }
        } else if (f->kind == K_LOOK || (f->kind == K_BTN && f->btn == B_FIRE)) {
            lx += (f->pos.x - f->last.x) * sens;
            ly += (f->pos.y - f->last.y) * sens;
        }
        f->last = f->pos;
        if (f->kind == K_BTN && !info[f->btn].toggle) held |= btn_bit(f->btn, car);
    }

    if (mode != MODE_PLAY) latched[B_MAP] = false;
    if (car) latched[B_CROUCH] = false;
    for (int b = 0; b < B_COUNT; b++) if (latched[b] && spot[b].vis) held |= btn_bit(b, car);

    // on foot the stick's outer edge is the sprint button
    if (!car && hypotf(stick_x, stick_y) > 0.94f) held |= BTN_SPRINT;

    if (IsKeyPressed(KEY_BACK)) held |= BTN_PAUSE;

    in->mx = stick_x;
    in->my = stick_y;
    in->lx = lx;
    in->ly = ly;
    return held;
}

// ---- drawing

static Color alpha_of(Color c, int a) { c.a = (unsigned char)a; return c; }

static bool is_down(int b)
{
    if (info[b].toggle) return latched[b];
    for (int i = 0; i < MAXF; i++) if (fing[i].on && fing[i].kind == K_BTN && fing[i].btn == b) return true;
    return false;
}

void touch_draw(int w, int h)
{
    if ((int)lw != w || (int)lh != h) layout(w, h);
    bool car = in_car();
    float s = h / 1080.0f;
    const Color white = { 240, 242, 246, 255 }, accent = { 255, 153, 51, 255 };

    // stick: a faint ghost where thumbs usually land, the real base where the touch is
    float R = 110 * s;
    Vector2 base = stick_on ? stick_origin : (Vector2){ fmaxf(48 * s, w * 0.035f) + 200 * s, h - fmaxf(48 * s, w * 0.035f) - 190 * s };
    Vector2 knob = base;
    if (stick_on) {
        Vector2 d = { stick_pos.x - stick_origin.x, stick_pos.y - stick_origin.y };
        float len = hypotf(d.x, d.y);
        if (len > R) { d.x *= R / len; d.y *= R / len; }
        knob = (Vector2){ base.x + d.x, base.y + d.y };
    }
    int ga = stick_on ? 1 : 0;
    DrawCircleV(base, R, (Color){ 0, 0, 0, (unsigned char)(ga ? 70 : 38) });
    DrawRing(base, R - 3 * s, R, 0, 360, 48, alpha_of(white, ga ? 110 : 60));
    DrawRing(base, R * 0.94f - 2 * s, R * 0.94f, 0, 360, 48, alpha_of(accent, ga ? 70 : 0));   // sprint ring
    DrawCircleV(knob, 48 * s, alpha_of(stick_on ? accent : white, stick_on ? 170 : 55));

    for (int b = 0; b < B_COUNT; b++) {
        if (!spot[b].vis) continue;
        const char *label = car && info[b].car ? info[b].car : info[b].foot;
        if (b == B_AIM && car) label = "HORN";
        if (b == B_RELOAD && car) label = "CAM";
        if (!label) continue;
        bool down = is_down(b);
        Vector2 c = { spot[b].x, spot[b].y };
        float r = spot[b].r * (down ? 0.94f : 1.0f);
        DrawCircleV(c, r, down ? alpha_of(accent, 150) : (Color){ 0, 0, 0, 80 });
        DrawRing(c, r - 3 * s, r, 0, 360, 40, alpha_of(down ? accent : white, down ? 255 : 120));
        float size = (b == B_FIRE ? 30 : (strlen(label) > 4 ? 15 : 19)) * s * 1.0f;
        if (b == B_NEXT || b == B_PREV || b == B_PAUSE) size = 26 * s;
        hud_text(label, c.x, c.y - size / 2, size, alpha_of(white, down ? 255 : 215), 1);
    }
}
