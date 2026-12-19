"""Web swing: physics, state transitions and the exact game calls of webswing.c (host only)."""
import ctypes as C
import pathlib, struct, subprocess, tempfile, unittest
HERE = pathlib.Path(__file__).resolve().parent
SRC = HERE.parent / 'src'
STUB = r"""
#include <stdint.h>
#include <string.h>
#include "fx.h"
#include "webswing.h"
int32_t g_selfWebSwing;
int32_t g_open, g_ui_active;
uint32_t g_padButtons;
static FxEntity s_ped = {11, 22};
static FxVec3 s_pos = {100.0f, 200.0f, 30.0f};
int calls;
uint64_t call_handler[4096];
uint64_t call_args[4096][8];
int call_slots[4096];
void fx_native(uintptr_t handler, const uint64_t* args, int slots, uint64_t out[4])
{
    (void)out;
    if (calls < 4096) {
        call_handler[calls] = handler;
        memset(call_args[calls], 0, sizeof call_args[calls]);
        for (int i = 0; i < slots && i < 8; ++i) call_args[calls][i] = args[i];
        call_slots[calls] = slots;
        ++calls;
    }
}
uint64_t fx_float(float v) { uint32_t u; memcpy(&u, &v, 4); return u; }
uint64_t fx_xy(float x, float y) { return (uint64_t)fx_float(x) | (fx_float(y) << 32); }
int fx_valid(FxEntity e) { return (e.slot[0] | e.slot[1]) != 0; }
int fx_player(FxEntity* out) { *out = s_ped; return 1; }
int fx_coords(FxEntity e, FxVec3* out) { (void)e; *out = s_pos; return 1; }
"""
def build(tmp):
    (pathlib.Path(tmp) / 'stub.c').write_text(STUB)
    lib = pathlib.Path(tmp) / 'ws.so'
    subprocess.run(['cc', '-std=gnu17', '-Wall', '-Wextra', '-Werror', '-I' + str(SRC), '-shared', '-fPIC',
                    '-DWEB_SWING_TEST', str(SRC / 'webswing.c'), str(pathlib.Path(tmp) / 'stub.c'), '-o', str(lib)], check=True)
    return C.CDLL(str(lib))
def fl(v): return struct.unpack('<f', struct.pack('<I', v & 0xffffffff))[0]
class Swing(unittest.TestCase):
    def setUp(self):
        self.t = tempfile.TemporaryDirectory(); self.addCleanup(self.t.cleanup)
        self.l = build(self.t.name)
        self.l.webswing_tick.restype = None
        self.l.web_test_attached.restype = C.c_int
        self.l.web_test_z.restype = C.c_float
        self.l.web_test_speed.restype = C.c_float
        self.l.web_test_vz.restype = C.c_float
        self.ws = C.c_int32.in_dll(self.l, 'g_selfWebSwing'); self.op = C.c_int32.in_dll(self.l, 'g_open')
        self.ui = C.c_int32.in_dll(self.l, 'g_ui_active'); self.pad = C.c_uint32.in_dll(self.l, 'g_padButtons')
        self.cl = C.c_int.in_dll(self.l, 'calls')
        self.handlers = (C.c_uint64 * 4096).in_dll(self.l, 'call_handler')
        self.args = ((C.c_uint64 * 8) * 4096).in_dll(self.l, 'call_args')
        self.ws.value = 0; self.op.value = 0; self.ui.value = 0; self.pad.value = 0; self.cl.value = 0
    def tick(self, buttons=0, n=1):
        self.pad.value = buttons
        for _ in range(n): self.l.webswing_tick()
    def last_pos(self):
        for i in range(self.cl.value - 1, -1, -1):
            if self.handlers[i] == 0x6f753e0:
                a = [self.args[i][k] for k in range(4)]
                return fl(a[2] & 0xffffffff), fl(a[2] >> 32), fl(a[3] & 0xffffffff), fl(a[3] >> 32)
        raise AssertionError('no position call')
    def test_disable_does_nothing(self):
        self.tick(0, 5); self.assertEqual(self.cl.value, 0)
    def test_enable_puts_collision_off_then_position(self):
        self.ws.value = 1; self.tick(0)
        self.assertEqual(self.handlers[0], 0x6f76c60)
        self.assertEqual(self.args[0][2], 0)
        self.assertEqual(self.last_pos()[:3], (100.0, 200.0, 30.0))
    def test_swing_goes_up_and_forward(self):
        self.ws.value = 1; self.tick(0)
        self.tick(0x0200); self.assertTrue(self.l.web_test_attached())
        self.tick(0x0200, 40)
        x, y, z, h = self.last_pos()
        self.assertGreater(y, 201.0); self.assertGreater(z, 31.0)
        self.assertGreaterEqual(z, 30.0)
    def test_release_and_boost(self):
        self.ws.value = 1; self.tick(0)
        self.tick(0x0200); self.tick(0)                    # short tap
        self.assertFalse(self.l.web_test_attached())
        z_after = self.last_pos()[2]
        self.tick(0); self.assertGreater(self.last_pos()[2], z_after)  # boost lifts
    def test_cooldown_blocks_immediate_reattach(self):
        self.ws.value = 1; self.tick(0); self.tick(0x0200); self.tick(0)
        self.tick(0x0200); self.assertFalse(self.l.web_test_attached())   # cooldown 30 ticks
        self.tick(0, 15); self.tick(0x0200, 3); self.assertFalse(self.l.web_test_attached())
        self.tick(0, 22); self.tick(0x0200, 3); self.assertTrue(self.l.web_test_attached())
    def test_tap_threshold(self):
        self.ws.value = 1; self.tick(0); self.tick(0x0200); self.tick(0x0200, 8)
        self.tick(0)                                                      # held > 0.3 s: no boost
        self.assertFalse(self.l.web_test_attached()); self.assertLess(self.l.web_test_vz(), 10.0)
    def test_horizontal_speed_cap(self):
        self.ws.value = 1; self.tick(0); self.tick(0x0200); self.tick(0x0200 | 0x0020, 150)
        self.assertLessEqual(self.l.web_test_speed(), 21.01)
    def test_menu_open_ignores_input(self):
        self.ws.value = 1; self.op.value = 1; self.tick(0x0200, 3)
        self.assertFalse(self.l.web_test_attached())
    def test_disable_restores_collision(self):
        self.ws.value = 1; self.tick(0); n = self.cl.value
        self.ws.value = 0; self.tick(0)
        self.assertEqual(self.handlers[n], 0x6f76c60); self.assertEqual(self.args[n][2], 1)
if __name__ == '__main__': unittest.main()
