# GTA6-Spideymod: web swing for GTA VI on PS5

Web-swinging for GTA VI (PPSA38500) as a module for the [OpenLeonida](https://github.com/meneerkrabs/OpenLeonida) menu.
One switch on a new `Self Menu` page 240, "Web swing", adds a rope you can swing on, release and re-throw.

**Status, honestly:**
- Module source and host tests are complete: 9/9 pass (`tests/test_webswing.py`).
- The module builds freestanding for the PS5 target and links into a clean OpenLeonida HEAD via `integration/apply.py`.
- **Not yet confirmed on a console.** The last console runs crashed the game when installing a rebuilt menu; that is being debugged separately in the loader/watch session. Nothing here claims a console run until a measurement says so.
- Tuning follows the PC mod WebShooters ([docs/pc-analyse.md](docs/pc-analyse.md)) wherever it can be expressed without a raycast, camera read or real ground height.

## Controls

| Input | Action |
|---|---|
| `Self Menu > Web swing` toggle (page 240) | Turn the mod on/off. Off puts collision back on and clears state. |
| Hold R2 | Throw a web to an anchor ahead and above; stay attached and swing |
| Release R2 | Let go and fly on with your momentum |
| Quick tap R2 (under 0.3 s) | Pull upward: vz at least 13 m/s; 1.5 s between webs |
| D-pad left/right | Steer the swing (8 m/s2, scaled by speed) |
| D-pad up / down on hold | Reel in / let the rope out |

While the menu is open, input is ignored so menu navigation is not disturbed. Works from the ground or in mid-air.

## How it works and tuning

`src/webswing.c` keeps its own state at the menu tick (20 Hz, `WS_DT = 0.05`). It reads the player through the menu's existing effect layer (`fx.h`) and uses only natives already proven on the console in `self_noclip.c` / `ship_deck.c`:

- `0x6f753e0`: set ped position `{slot0, slot1, x|y, z|heading}`
- `0x6f76c60`: `SET_ENTITY_COMPLETELY_DISABLE_COLLISION {Entity, toggle, keepPhysics}`
- `0x6f5eaf0`: `GET_ENTITY_HEADING` (low 32 bits, float)

No new native address is guessed. The anchor is a virtual point in the sky 7 m ahead and 22 m up from the player's heading (or horizontal velocity, when flying).

PC-derived values in the module:

| Item | Value |
|---|---|
| Gravity in free fall / on the line | 18.0 / 18.5 m/s2 |
| Swing accel | 9 m/s2, fading to zero at 26 m/s forward speed |
| Without steering input | extra 0.35 x accel along current horizontal velocity |
| Steering | 8 m/s2, scaled `0.1 + 0.9 * min(v_h / 12, 1)` |
| Catch speed | horizontal speed topped up to 5 m/s |
| Speed caps | 21 m/s horizontal, 34 m/s vertical |
| Rope length | 5 to 80 m; beyond 80 m the web lets go |
| Tap pull-up | under 0.3 s (6 ticks), `vz = max(vz, 13)` |
| Cooldowns | 30 ticks (1.5 s) from the throw; at least 4 ticks (0.2 s) after releasing |
| Calm damping after first swing | `exp(-1.5 * dt)` free, `exp(-0.5 * dt)` steering, x2.5 when the rope is nearly horizontal |
| Reel and climb | reel 0 to 12 m/s toward `max(5, anchor height - 3.2 m)`; climb 2.4 m/s extra (d-pad up 12 m/s, down lets out at 2 m/s) |
| Ground friction | `exp(-2.0 * dt)` per tick when landed and not attached |
| Let go on the ground | height above the floor under 0.3 m and speed under 4 m/s for two ticks in a row |

The player's height is clamped to the starting floor height while collision is off, so the physics cannot push the ped through the ground.

## Install into the OpenLeonida menu

From the OpenLeonida repository root (`LeonidaMenu/` must exist):

```
python3 integration/apply.py /path/to/OpenLeonida
cd LeonidaMenu && make -j8
```

`integration/apply.py` copies `src/webswing.c`, `src/webswing.h` and `tests/test_webswing.py` into place and wires the page row, the page id (`OL_SELF_WEBSWING_PAGE 240`), the pad/tick/items/title switches and the tick call in `hooks.c`. It only adds what is missing and refuses to double-apply. It also adds a "Web swing" entry to the root menu page that opens page 240. Build and deploy the OpenLeonida menu/loader the normal way; the module needs no extra build flags because the Makefile globs `src/*.c`.

Run the host test inside the menu tree:

```
cd LeonidaMenu && python3 -m unittest tests.test_webswing -v
```

## Files

| Path | Purpose |
|---|---|
| `src/webswing.c`, `src/webswing.h` | The module: pure physics and the three proven native calls |
| `tests/test_webswing.py` | Host test (ctypes): 9 tests covering enable/disable, collision off/on, swing lift and forward motion, tap boost, tap threshold, cooldown, horizontal speed cap, menu-open ignoring input |
| `integration/apply.py` | Applies the menu wiring to an OpenLeonida checkout |
| `docs/pc-analyse.md` | Full read analysis of the PC WebShooters mod and the comparison and tuning against this module |

## Licence

MIT, see `LICENSE`. No game files, no code or assets from other mods. The PC mod (GPL-3.0) was read only as a reference for numbers and behaviour.
