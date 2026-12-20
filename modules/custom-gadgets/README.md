# Custom gadgets in multiplayer

The Local Play prototype supports NTSC-U and PAL multiplayer overlays.
Custom maps use their retail base map's registration function. The Whip uses class slots 6211, 6202 and 6204. The Coil uses 3146. The Scorpion Flail needs two more class slots. Each gadget
requires its own free slots. The module relocates models per level and uploads
held textures while equipped.
Hold Triangle to open quick select, then hold L2 to see the campaign page.
Aim at a gadget and release Triangle while holding L2. Press L3 while
holding L2 to cycle pages when more than eight gadgets are registered.
R2 takes priority for the original utility page.

Each update.c owns a GadgetDef and prepares it for the current level.
Add its descriptor to catalog in main.c and its object to Makefile.defs.
IDs 0-24 resolve to the native table. Each catalog entry owns a separate
definition starting at ID 25. Unavailable entries retain their IDs and
are omitted from the wheel. Each player selects independently. The native wheel receives the hand slot for a registered ranged weapon
or the animation grip for an overlay weapon. Catalog IDs never index native tables.

Plasma Whip inherits the wrench grip and melee settings. Its model class
is 6211. The wheel uses the module name and the idle glow uses multiplayer particles.
Eight segments and a tip follow the grip. The links still use an untextured material.
The configured fire button requests native melee attacks while the whip is held.
The chain uses the current attack stage and timer. The original campaign sound
bank supplies the idle loop and attack effect. Damage and throw physics still
come from the multiplayer wrench.
The module is disabled by default.

## Plasma Coil

Copy `gadgets/gadget3146/assets` to `host0:uya/custom-gadgets/gadgets/gadget3146/assets`.
Select the second L2 wheel entry and hold the configured fire button.
Square returns to the wrench. The Coil uses native hand slot 8 only if its class is unused.
The Whip retains the wrench grip. Both can appear together in the HUD cycle.
The shared equip path checks the hand slot and actual moby class on each switch,
including Triangle cycling. No camera settings or strafe checks are patched.

Phoenix campaign item 16 uses class 3146 and icon 0xea71. The model contains
its own sequences. The Coil starts sequence 1 through the shared native animation helper. Its aim indicator uses the multiplayer reticle queue and effect texture 0x21. The projectile uses local particle effects and line checks
instead of importing the campaign projectile overlay. Speed is 15 units per
second at 60 Hz, with a 160-tick lifespan, four active shots and a 22-tick
cooldown. The multiplayer prototype has unlimited ammo. The four-unit arc
radius and 20 damage are provisional. Only opposing players are targeted.
The full campaign windup, hero firing pose, ribbon rendering and upgrades
are still outstanding.

## Scorpion Flail (experimental)

Select the third gadget on the L2 page while standing or walking.
Tap Fire to slam, or hold to spin and release to slam. Forward stick input
accelerates the attack up to 20% without walking. This is provisional tuning.
The Whip and Flail share the wrench grip, so the HUD cycle remembers the last
melee gadget selected. Square returns to the wrench.

The source folder uses the original handle ID 8454. The module IDs are
`0x6106` and `0x610b` (RAC4 ID plus `0x4000`). The native lookup only has
`0x2000` entries. Registration requires free slots `0x1d06` and `0x1d0b`
and room for both classes. Otherwise the Flail is omitted from the wheel.

The models share a texture. The handle and chain attachment use the Sarathos 1.75 scale. The head includes the spiked base variant
(bangle mask 0x07) in both detail levels and uses the native 2.75 scale. Their static joint tracks are expanded for UYA.
The hero loop was converted with `rac-anim-convert dl-flail` from Deadlocked
MP skin 9500 sequence 50 to UYA MP skin 5916. The Flail uses Sarathos sprite 0x753c in the unused multiplayer Rift Inducer slot.
The local attack phases use skin sequences 49 (windup), 50 (spin) and 51 (slam).
The head orbit, particle chain and hit radius are provisional. No DL sound bank, ammo spending,
or upgrade logic are implemented.

### NTSC-U Sarathos source values

`GadgetBox::GetGadgetDef` at `0x00627f48` resolves index 15 to
`0x00399920 + 15 * 0xb0 = 0x0039a370`. UYA uses its own 0x80-byte layout.
Keep UYA's grip and text references. Never call the DL target pointer in UYA.

| DL field | Value |
| --- | --- |
| Weapon ID / weapon slot | 15 / 7 |
| Classes / pvar sizes | 0x2106, -1 / 0x600, 0 |
| isWeapon / type / joint / handGadgetType / knockback | 1 / 0 / 0 / 0 / 3 |
| Full, arm and crouch fire sequences | 0 / 0 / 0 |
| Icon / pad button | 0x753c / 0x0020 |
| Ammo class / ammo amount / maximum / MP maximum | 0x2106 / 0 / 20 / 20 |
| Cycle fire / root ID | 0 / 15 |
| Meters per second / shots per second | 1 / 2 |
| Target function | 0x00432ab8 |

The separate level table at `0x00399758` gives base damage values
40, 40, 20, 30. libdl's multiplayer weaponGetDamage uses index 2 (20).
The head is its own moby (0x210b), not the second class in the definition.

## Shared code

- `main.c` registers each gadget and dispatches its level and frame callbacks.
  For native ranged weapons it copies the animation template, binds the gadget's
  own definition and restores the original slot on exit. The Coil uses the Blitz
  arm template and its own model animation. The shot travels from the hand toward
  the center camera ray's collision point, or full range on a miss.
- `quickselect.c` owns wheel input, names, HUD rotation, Square, model attachment,
  grip visibility and cleanup. The native animation ID selects the grip.
  There is no campaign hero animation importer.
- `shared.c` owns file validation, model registration, the texture upload hook,
  embedded model animation playback, particle 61 lookup and asynchronous 989snd bank loading, playback and cleanup.
  Each gadget owns its own bank storage and chooses its effect numbers.
- `gadgets/gadget6211/update.c` owns melee animation requests, chain motion,
  particles, camera clipping and the idle loop.
- `gadgets/gadget3146/update.c` owns firing, projectile simulation, target
  checks and the shot sound. The bank comes from gadget.wad sectors 40?56.
- Keep the two update.o entries adjacent in Makefile.defs. The relocation
  script groups input sections by object basename.

## Layout

Each weapon owns its data and implementation under its decimal controller
moby class ID. Plasma Whip uses `gadgets/gadget6211/` (`0x1843`):

```
gadgets/gadget6211/
  assets/sounds/bank.bin          original 989snd sound bank
  assets/anim/hero/               campaign reference clips
  assets/anim/gadget/             single poses also embedded in the models
  assets/anim/projectile/         throw-child reference clip
  assets/model.bin                 original relative-pointer PS2 class
  assets/model.glb                 editable/viewable model exported by Wrench
  assets/texture.bin               original indexed PS2 texture resource
  update.c
  update.h
  assets/segments/gadget6202/model.bin    repeated chain segment, 0x183a
  assets/segments/gadget6202/model.glb
  assets/segments/gadget6202/texture.png
  assets/segments/gadget6204/model.bin    chain tip, 0x183c
  assets/segments/gadget6204/model.glb
  assets/segments/gadget6204/texture.png
```

The module loads native binary assets. GLB and PNG files are editing references.
The Whip uses the multiplayer wrench grip and the Plasma Whip sprite (`0xeaad`).

## Build the module

Use the normal initialized Docker/Make environment:

```
make module NAME=custom-gadgets REGION=ntscu LIBUYA_DIR=/libuya
```

Mount a current Horizon libuya checkout at `/libuya` in the build container.
The older Docker dependency lacks `quickSelectSwapPending` and `gadgetBox`.

Copy the asset folders, preserving their subfolders:

- `gadgets/gadget8454/assets` to `host0:uya/custom-gadgets/gadgets/gadget8454/assets`

- `gadgets/gadget6211/assets` to `host0:uya/custom-gadgets/gadgets/gadget6211/assets`
- `gadgets/gadget3146/assets` to `host0:uya/custom-gadgets/gadgets/gadget3146/assets`

Enable `custom-gadgets` in `modules.txt` for Local Play. Mod Menu is optional.

See [the native-port notes](notes/plasma-whip.md) for the evidence and remaining
integration work. PAL has only been checked against memory dumps. Online play is unsupported.
