#!/usr/bin/env python3
"""Wire the WebSwing module into an OpenLeonida checkout. Idempotent.

Usage: python3 integration/apply.py /path/to/OpenLeonida
"""
import shutil
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent


def sub(path, old, new, marker, count=1):
    s = path.read_text()
    if marker in s:
        return
    if s.count(old) != count:
        raise SystemExit(f"{path}: expected anchor not found ({old[:50]!r}, {s.count(old)}x)")
    path.write_text(s.replace(old, new))


def main():
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    repo = Path(sys.argv[1]).resolve()
    menu = repo / "LeonidaMenu"
    src, tests = menu / "src", menu / "tests"
    if not src.is_dir() or not tests.is_dir():
        raise SystemExit(f"{menu}: LeonidaMenu/src or tests missing")
    for f in ("webswing.c", "webswing.h"):
        shutil.copy(ROOT / "src" / f, src / f)
    shutil.copy(ROOT / "tests" / "test_webswing.py", tests / "test_webswing.py")

    h = src / "self_menu.h"
    sub(h, "extern const SelfPageRow kSelfPages[8];", "extern const SelfPageRow kSelfPages[9];", "kSelfPages[9]")
    sub(h, "#define OL_SELF_MOVE_PAGE 86",
        "#define OL_SELF_WEBSWING_PAGE 240 /* app page: Web swing (not a v0.6 page) */\n#define OL_SELF_MOVE_PAGE 86",
        "OL_SELF_WEBSWING_PAGE")
    sub(h, "extern int32_t g_selfSuperman;",
        "extern int32_t g_selfSuperman;\nextern int32_t g_selfWebSwing;\nextern const MenuItem kWebSwing[1];",
        "g_selfWebSwing")
    sub(src / "self_menu.c", "int32_t g_selfSuperman;", "int32_t g_selfSuperman;\nint32_t g_selfWebSwing;", "g_selfWebSwing")
    t = src / "tables" / "menu_self.c"
    sub(t, "const SelfPageRow kSelfPages[8]",
        'const MenuItem kWebSwing[1] __attribute__((section(".table.kWebSwing"), used)) = {\n'
        '    {.type = 2, .label = "Web swing (hold R2, d-pad steer, tap = pull up)", .value = &g_selfWebSwing}, /* app row: webswing.c */\n'
        '};\n\nconst SelfPageRow kSelfPages[9]', "kWebSwing")
    sub(t, '    {OL_SELF_FLIGHT_PAGE, 7, "Walk on water / air, flight", kSelfFlight},',
        '    {OL_SELF_FLIGHT_PAGE, 7, "Walk on water / air, flight", kSelfFlight},\n'
        '    {OL_SELF_WEBSWING_PAGE, 1, "Web swing", kWebSwing},', "OL_SELF_WEBSWING_PAGE, 1")
    pd = src / "pad.c"
    sub(pd, "\tcase OL_SELF_FLIGHT_PAGE: return self_menu_count(page);",
        "\tcase OL_SELF_FLIGHT_PAGE:\n\tcase OL_SELF_WEBSWING_PAGE: return self_menu_count(page);", "OL_SELF_WEBSWING_PAGE")
    sub(pd, "if (page == 0) return (int32_t)kPages[0].count + 6;",
        "if (page == 0) return (int32_t)kPages[0].count + 7;", "kPages[0].count + 7")
    it = src / "items.c"
    sub(it, '\t\tcase 5: *item = (MenuItem){.type = 1, .page = WANTED_MENU_PAGE, .label = "Wanted Level Menu"}; return 1;',
        '\t\tcase 5: *item = (MenuItem){.type = 1, .page = WANTED_MENU_PAGE, .label = "Wanted Level Menu"}; return 1;\n'
        '\t\tcase 6: *item = (MenuItem){.type = 1, .page = OL_SELF_WEBSWING_PAGE, .label = "Web swing"}; return 1;', "case 6: *item")
    gx = src / "gfx_tick.c"
    sub(gx, "\tcase OL_SELF_FLIGHT_PAGE: return self_menu_title(page);",
        "\tcase OL_SELF_FLIGHT_PAGE:\n\tcase OL_SELF_WEBSWING_PAGE: return self_menu_title(page);", "OL_SELF_WEBSWING_PAGE")
    hk = src / "hooks.c"
    sub(hk, '#include "self_air.h"', '#include "self_air.h"\n#include "webswing.h"', "webswing.h")
    sub(hk, "\tself_stealth_tick();", "\tself_stealth_tick();\n\twebswing_tick();", "webswing_tick")
    print("WebSwing wired into", menu)


if __name__ == "__main__":
    main()
