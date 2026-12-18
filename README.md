# GTA6-Spideymod: web swing for GTA VI on PS5

Web-swinging for GTA VI (PPSA38500) as a module for the [OpenLeonida](https://github.com/meneerkrabs/OpenLeonida) menu.
One switch on a new `Self Menu` page 240, "Web swing", adds a rope you can swing on, release and re-throw.

**Status, honestly:**
- Module source and host tests are complete: 7/7 pass (`tests/test_webswing.py`).
- The module compiles freestanding for the PS5 target and links into the OpenLeonida menu.
- **Not yet confirmed on a console.** The last console runs crashed the game when installing a rebuilt menu; that is being debugged separately in the loader/watch session. Nothing here claims a console run until a measurement says so.

## Controls

| Input | Action |
|---|---|
| `Self Menu > Web swing` toggle (page 240) | Turn the mod on/off. Off puts collision back on and clears state. |
| Hold R2 | Throw a web to an anchor ahead and above; stay attached and swing |
| Release R2 | Let go and fly on with your momentum |
| Quick tap R2 (under 0.15 s) | Pull upward (boost); 0.7 s cooldown before the next web |
| D-pad left/right | Steer the swing sideways |
| D-pad up / down on hold | Reel in faster / let the rope out |

While the menu is open, input is ignored so menu navigation is not disturbed. Works from the ground or in mid-air.

## How it works

`src/webswing.c` keeps its own state at the menu tick (20 Hz, `WS_DT = 0.05`). It reads the player through the menu's existing effect layer (`fx.h`) and uses only natives already proven on the console in `self_noclip.c` / `ship_deck.c`:

- `0x6f753e0`: set ped position `{slot0, slot1, x|y, z|heading}`
- `0x6f76c60`: `SET_ENTITY_COMPLETELY_DISABLE_COLLISION {Entity, toggle, keepPhysics}`
- `0x6f5eaf0`: `GET_ENTITY_HEADING` (low 32 bits, float)

No new native address is guessed. The anchor is a virtual point in the sky 7 m ahead and 22 m up from the player's heading (or horizontal velocity, when flying); the rope is a one-sided length constraint with gravity, an initial forward pull, slow reel-in, d-pad steering, a tap boost and a 0.7 s re-throw cooldown. The player's height is clamped to the starting floor height while collision is off, so the physics cannot push the ped through the ground.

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
| `src/webswing.c`, `src/webswing.h` | The module: pure physics + the three proven native calls |
| `tests/test_webswing.py` | Host test (ctypes): swing lifts and moves forward, release/boost, cooldown, menu-open ignores input, collision off on enable and back on disable. 7 tests |
| `integration/apply.py` | Applies the menu wiring to an OpenLeonida checkout |

## Licence

MIT, see `LICENSE`. No game files, no code or assets from other mods.
