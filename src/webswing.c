/* Self > Web swing. Own physics state, driven at the menu tick (20 Hz, as self_noclip).
 * Game calls use only the measured handlers of self_noclip.c:
 *   0x6f753e0  position {slot0, slot1, x|y, z|heading}   (measured 2026-12-12)
 *   0x6f76c60  SET_ENTITY_COMPLETELY_DISABLE_COLLISION {Entity, toggle, keepPhysics} (measured)
 *   0x6f5eaf0  GET_ENTITY_HEADING (slot0 low32 float)
 * Hold R2 to throw a web at an anchor ahead and above, release to fly on. A tap (<0.15 s)
 * pulls up (boost, 0.7 s cooldown). D-pad left/right steers; up reels in, down lets out.
 * The anchor is a virtual point in the sky ahead (no game raycast is used: no verified
 * ray handler exists in this tree). */
#include "webswing.h"
#include "fx.h"
#include "natives.h"

#define WS_HANDLER_POS  ((uintptr_t)0x6f753e0u)
#define WS_HANDLER_COLL ((uintptr_t)0x6f76c60u)
#define WS_HANDLER_HEAD ((uintptr_t)0x6f5eaf0u)
#define WS_R2 0x0200u
#define WS_DPAD_UP 0x0010u
#define WS_DPAD_RIGHT 0x0020u
#define WS_DPAD_DOWN 0x0040u
#define WS_DPAD_LEFT 0x0080u
#define WS_DT 0.05f

extern int32_t g_open;
extern int32_t g_ui_active;
extern uint32_t g_padButtons;

typedef struct {
    int applied, attached;
    int ageTicks, coolTicks;
    float px, py, pz, vx, vy, vz;
    float ax, ay, az, len, floorZ;
} WsState;
static WsState s;
static int s_prevHeld, s_prevUp, s_prevDown;

static float ws_sin(float a)
{
    while (a > 3.14159265f) a -= 6.28318531f;
    while (a < -3.14159265f) a += 6.28318531f;
    float a2 = a * a;
    return a * (1.0f - a2 * (1.0f / 6.0f - a2 * (1.0f / 120.0f - a2 / 5040.0f)));
}
static float ws_cos(float a)
{
    while (a > 3.14159265f) a -= 6.28318531f;
    while (a < -3.14159265f) a += 6.28318531f;
    float a2 = a * a;
    return 1.0f - a2 * (0.5f - a2 * (1.0f / 24.0f - a2 / 720.0f));
}
static float ws_heading(FxEntity ped)
{
#ifdef WEB_SWING_TEST
    (void)ped;
    return 0.0f;
#else
    uint64_t a[2] = {ped.slot[0], ped.slot[1]};
    NativeResult r = nat_result(WS_HANDLER_HEAD, a, 2);
    return *(float *)&r.slot[0];
#endif
}
static void ws_collision(FxEntity ped, int on)
{
    uint64_t a[8] = {ped.slot[0], ped.slot[1], on ? 1u : 0u, 0, 0, 0, 0, 0};
    fx_native(WS_HANDLER_COLL, a, 8, 0);
}
static void ws_set_pos(FxEntity ped, float x, float y, float z, float heading)
{
    uint64_t a[8] = {ped.slot[0], ped.slot[1], fx_xy(x, y), fx_xy(z, heading), 0, 0, 0, 0};
    fx_native(WS_HANDLER_POS, a, 8, 0);
}

void webswing_tick(void)
{
    FxEntity ped;
    FxVec3 pos;
    float heading;
    int held, left, right, up, down;

    if (!g_selfWebSwing) {
        if (s.applied) {
            if (fx_player(&ped)) ws_collision(ped, 1);
            s.applied = 0;
            s.attached = 0;
        }
        s_prevHeld = s_prevUp = s_prevDown = 0;
        return;
    }
    if (!fx_player(&ped) || !fx_coords(ped, &pos)) return;
    if (!s.applied) {
        ws_collision(ped, 0);
        s = (WsState){0};
        s.px = pos.x; s.py = pos.y; s.pz = pos.z;
        s.floorZ = pos.z;
        s.applied = 1;
        s_prevHeld = s_prevUp = s_prevDown = 0;
    }
    heading = ws_heading(ped);
    if (!g_open && !g_ui_active) {
        uint32_t b = g_padButtons;
        held = (b & WS_R2) != 0;
        left = (b & WS_DPAD_LEFT) != 0;
        right = (b & WS_DPAD_RIGHT) != 0;
        up = (b & WS_DPAD_UP) != 0;
        down = (b & WS_DPAD_DOWN) != 0;
    } else {
        held = s_prevHeld; left = right = up = down = 0;
    }
    if (s.coolTicks > 0) --s.coolTicks;

    /* press R2: throw a web ahead and above from rest or from flight */
    if (held && !s_prevHeld && !s.attached && s.coolTicks <= 0) {
        float dx = s.vx, dy = s.vy, sp = dx * dx + dy * dy;
        if (sp > 9.0f) { float inv = 1.0f / __builtin_sqrtf(sp); dx *= inv; dy *= inv; }
        else { dx = ws_sin(heading); dy = ws_cos(heading); }
        s.ax = s.px + dx * 7.0f; s.ay = s.py + dy * 7.0f; s.az = s.pz + 22.0f;
        float ux = s.px - s.ax, uy = s.py - s.ay, uz = s.pz - s.az;
        s.len = __builtin_sqrtf(ux * ux + uy * uy + uz * uz);
        s.vx += dx * 6.0f; s.vy += dy * 6.0f;
        s.attached = 1; s.ageTicks = 0;
    }
    /* release: a short tap is a pull upwards */
    if (s.attached && !held) {
        if (s.ageTicks < 3) { s.vz += 9.0f; if (s.vz > 18.0f) s.vz = 18.0f; }
        s.attached = 0; s.coolTicks = 14;
    }
    if (s.attached) {
        float rx, ry, rl;
        ++s.ageTicks;
        s.vz -= 16.0f * WS_DT;
        rx = s.ax - s.px; ry = s.ay - s.py; rl = rx * rx + ry * ry;
        if (rl > 0.01f) {
            float rinv = 1.0f / __builtin_sqrtf(rl); rx *= rinv; ry *= rinv;
            if (s.ageTicks < 36) { s.vx += rx * 9.0f * WS_DT; s.vy += ry * 9.0f * WS_DT; }
            float steer = (float)((right ? 1 : 0) - (left ? 1 : 0));
            s.vx += ry * steer * 12.0f * WS_DT;
            s.vy += -rx * steer * 12.0f * WS_DT;
        }
        float reel = 1.3f;
        if (up && !s_prevUp) reel = 2.4f;
        if (down) reel = -1.2f;
        s.len -= reel * WS_DT;
        if (s.len < 5.0f) s.len = 5.0f;
        if (s.len > 60.0f) s.len = 60.0f;
    } else {
        s.vz -= 18.0f * WS_DT;
    }
    s.px += s.vx * WS_DT; s.py += s.vy * WS_DT; s.pz += s.vz * WS_DT;
    if (s.attached) {
        float dx = s.px - s.ax, dy = s.py - s.ay, dz = s.pz - s.az, ix, iy, iz, dist, inv;
        dist = __builtin_sqrtf(dx * dx + dy * dy + dz * dz);
        if (dist > s.len && dist > 0.0001f) {
            inv = s.len / dist;
            s.px = s.ax + dx * inv; s.py = s.ay + dy * inv; s.pz = s.az + dz * inv;
            ix = dx / dist; iy = dy / dist; iz = dz / dist;
            float outward = ix * s.vx + iy * s.vy + iz * s.vz;
            if (outward > 0.0f) { s.vx -= ix * outward; s.vy -= iy * outward; s.vz -= iz * outward; }
        }
    }
    if (s.pz < s.floorZ) {
        s.pz = s.floorZ;
        if (s.vz < 0.0f) s.vz = 0.0f;
        if (!s.attached) { s.vx *= 0.93f; s.vy *= 0.93f; }
    }
    {
        float speed = __builtin_sqrtf(s.vx * s.vx + s.vy * s.vy + s.vz * s.vz);
        if (speed > 34.0f) { float f = 34.0f / speed; s.vx *= f; s.vy *= f; s.vz *= f; }
    }
    ws_set_pos(ped, s.px, s.py, s.pz, heading);
    s_prevHeld = held; s_prevUp = up; s_prevDown = down;
}
#ifdef WEB_SWING_TEST
int web_test_attached(void) { return s.attached; }
float web_test_z(void) { return s.pz; }
#endif
