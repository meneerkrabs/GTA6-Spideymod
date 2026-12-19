/* Self > Web swing. Own physics state, driven at the menu tick (20 Hz, as self_noclip).
 * Game calls use only the measured handlers of self_noclip.c:
 *   0x6f753e0  position {slot0, slot1, x|y, z|heading}   (measured 2026-12-12)
 *   0x6f76c60  SET_ENTITY_COMPLETELY_DISABLE_COLLISION {Entity, toggle, keepPhysics} (measured)
 *   0x6f5eaf0  GET_ENTITY_HEADING (slot0 low32 float)
 * Hold R2 to throw a web at an anchor ahead and above, release to fly on. A tap (<0.3 s)
 * pulls up (vz at least 13 m/s, 1.5 s between webs). D-pad left/right steers; up reels in,
 * down lets out. The anchor is a virtual point in the sky ahead (no game raycast is used:
 * no verified ray handler exists in this tree). Tuning follows the PC WebShooters values
 * where they can be expressed without a raycast, camera or real ground height. */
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

/* PC-derived tuning (see docs/pc-analyse.md). */
#define WS_GRAV 18.0f          /* free fall, m/s2 */
#define WS_LINE_GRAV 18.5f     /* gravity + downExtra on the line */
#define WS_SWING_ACCEL 9.0f    /* swing accel at rest, m/s2 */
#define WS_SWING_TOP 26.0f     /* accel fades to zero at this forward speed */
#define WS_STEER_ACCEL 8.0f    /* steering accel, m/s2 */
#define WS_HMAX 21.0f          /* horizontal speed cap */
#define WS_VMAX 34.0f          /* vertical speed cap */
#define WS_SHORT 5.0f          /* shortest rope, m */
#define WS_MAXLEN 80.0f        /* longest rope; beyond this the web lets go */
#define WS_TAP_TICKS 6         /* release within 0.3 s is a pull-up */
#define WS_TAP_VZ 13.0f        /* pull-up sets vz to at least this */
#define WS_WAIT_TICKS 30       /* 1.5 s between webs, counted from the throw */
#define WS_AGAIN_TICKS 4       /* 0.2 s after letting go before the next web */
#define WS_ATTACH_MIN 5.0f     /* minimum horizontal speed when the web catches */
#define WS_CLIMB 2.4f          /* constant shortening while the web is active */
#define WS_GROUND_FRICTION 0.904837f /* exp(-2.0 * 0.05) on the ground */
#define WS_CALM_FREE 0.927743f    /* exp(-1.5 * 0.05) without steering */
#define WS_CALM_STICK 0.975310f   /* exp(-0.5 * 0.05) while steering */
#define WS_CALM_FREE_TILT 0.829029f /* the same at 2.5x when hanging low (<15 deg) */
#define WS_CALM_STICK_TILT 0.939413f
#define WS_AUTO_FACTOR 0.35f   /* self-swing without steering */

extern int32_t g_open;
extern int32_t g_ui_active;
extern uint32_t g_padButtons;

typedef struct {
    int applied, attached;
    int ageTicks, coolTicks, slowCount;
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
static float ws_clamp(float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; }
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
        float hs = __builtin_sqrtf(s.vx * s.vx + s.vy * s.vy), dx, dy;
        if (hs > 3.0f) { dx = s.vx / hs; dy = s.vy / hs; }
        else { dx = ws_sin(heading); dy = ws_cos(heading); }
        s.ax = s.px + dx * 7.0f; s.ay = s.py + dy * 7.0f; s.az = s.pz + 22.0f;
        float ux = s.px - s.ax, uy = s.py - s.ay, uz = s.pz - s.az;
        s.len = __builtin_sqrtf(ux * ux + uy * uy + uz * uz);
        if (hs < WS_ATTACH_MIN) { s.vx = dx * WS_ATTACH_MIN; s.vy = dy * WS_ATTACH_MIN; }
        s.attached = 1; s.ageTicks = 0; s.slowCount = 0;
        s.coolTicks = WS_WAIT_TICKS;
    }
    /* release: a short tap is a pull upwards */
    if (s.attached && !held) {
        if (s.ageTicks < WS_TAP_TICKS && s.vz < WS_TAP_VZ) s.vz = WS_TAP_VZ;
        s.attached = 0;
        if (s.coolTicks < WS_AGAIN_TICKS) s.coolTicks = WS_AGAIN_TICKS;
    }
    if (s.attached) {
        float rx, ry, rl, hs, steer, vf, factor;
        ++s.ageTicks;
        s.vz -= WS_LINE_GRAV * WS_DT;
        hs = __builtin_sqrtf(s.vx * s.vx + s.vy * s.vy);
        steer = (float)((right ? 1 : 0) - (left ? 1 : 0));
        rx = s.ax - s.px; ry = s.ay - s.py; rl = rx * rx + ry * ry;
        if (rl > 0.01f) {
            float rinv = 1.0f / __builtin_sqrtf(rl);
            rx *= rinv; ry *= rinv;
            /* swing accel fades to zero as the forward speed reaches swingTop */
            vf = s.vx * rx + s.vy * ry;
            factor = ws_clamp(1.0f - vf / WS_SWING_TOP, 0.0f, 1.0f);
            s.vx += rx * WS_SWING_ACCEL * factor * WS_DT;
            s.vy += ry * WS_SWING_ACCEL * factor * WS_DT;
            /* without steering input the swing keeps drifting along the velocity */
            if (steer == 0.0f && hs > 0.5f) {
                s.vx += (s.vx / hs) * WS_SWING_ACCEL * WS_AUTO_FACTOR * factor * WS_DT;
                s.vy += (s.vy / hs) * WS_SWING_ACCEL * WS_AUTO_FACTOR * factor * WS_DT;
            }
            /* steering: scaled by horizontal speed, 0.1 at rest to 1.0 at 12 m/s */
            if (steer != 0.0f) {
                float sc = 0.1f + 0.9f * (hs < 12.0f ? hs / 12.0f : 1.0f);
                s.vx += ry * steer * WS_STEER_ACCEL * sc * WS_DT;
                s.vy += -rx * steer * WS_STEER_ACCEL * sc * WS_DT;
            }
        } else { vf = hs; }
        /* calm damping after the first swing */
        if (s.ageTicks > 70 || (s.ageTicks > 14 && vf < 2.0f)) {
            float k;
            int tilt = (s.len > 0.01f) && ((s.az - s.pz) / s.len < 0.258819f);
            if (steer != 0.0f) k = tilt ? WS_CALM_STICK_TILT : WS_CALM_STICK;
            else k = tilt ? WS_CALM_FREE_TILT : WS_CALM_FREE;
            s.vx *= k; s.vy *= k; s.vz *= k;
        }
        /* reel in toward the desired length; climb a little while no d-pad is used */
        {
            float desired = s.az - s.floorZ - 3.2f, reel = 0.0f;
            if (desired < WS_SHORT) desired = WS_SHORT;
            if (down) {
                s.len += 2.0f * WS_DT;
            } else {
                if (up) reel = 12.0f;
                else if (s.len > desired) {
                    reel = (s.len - desired) * 3.0f;
                    if (reel > 12.0f) reel = 12.0f;
                }
                if (s.len > WS_SHORT) reel += WS_CLIMB;
                s.len -= reel * WS_DT;
            }
            if (s.len < WS_SHORT) s.len = WS_SHORT;
            if (s.len > WS_MAXLEN) { s.attached = 0; s.slowCount = 0;
                if (s.coolTicks < WS_AGAIN_TICKS) s.coolTicks = WS_AGAIN_TICKS; }
        }
    } else {
        float hs = __builtin_sqrtf(s.vx * s.vx + s.vy * s.vy);
        float steer = (float)((right ? 1 : 0) - (left ? 1 : 0));
        s.vz -= WS_GRAV * WS_DT;
        /* air steering without a web: 8 m/s2 scaled by speed, relative to heading */
        if (steer != 0.0f) {
            float sc = 0.1f + 0.9f * (hs < 12.0f ? hs / 12.0f : 1.0f);
            s.vx += ws_cos(heading) * steer * WS_STEER_ACCEL * sc * WS_DT;
            s.vy += -ws_sin(heading) * steer * WS_STEER_ACCEL * sc * WS_DT;
        }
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
        if (!s.attached) { s.vx *= WS_GROUND_FRICTION; s.vy *= WS_GROUND_FRICTION; }
    }
    /* let go when we are on the ground and nearly still for two ticks in a row */
    if (s.attached) {
        float sp = __builtin_sqrtf(s.vx * s.vx + s.vy * s.vy + s.vz * s.vz);
        if (s.pz - s.floorZ < 0.3f && sp < 4.0f) ++s.slowCount; else s.slowCount = 0;
        if (s.slowCount >= 2) { s.attached = 0; s.slowCount = 0;
            if (s.coolTicks < WS_AGAIN_TICKS) s.coolTicks = WS_AGAIN_TICKS; }
    }
    {
        float hs = __builtin_sqrtf(s.vx * s.vx + s.vy * s.vy);
        if (hs > WS_HMAX) { float f = WS_HMAX / hs; s.vx *= f; s.vy *= f; }
        if (s.vz > WS_VMAX) s.vz = WS_VMAX; else if (s.vz < -WS_VMAX) s.vz = -WS_VMAX;
    }
    ws_set_pos(ped, s.px, s.py, s.pz, heading);
    s_prevHeld = held; s_prevUp = up; s_prevDown = down;
}
#ifdef WEB_SWING_TEST
int web_test_attached(void) { return s.attached; }
float web_test_z(void) { return s.pz; }
float web_test_speed(void) { return __builtin_sqrtf(s.vx * s.vx + s.vy * s.vy); }
float web_test_vz(void) { return s.vz; }
#endif
