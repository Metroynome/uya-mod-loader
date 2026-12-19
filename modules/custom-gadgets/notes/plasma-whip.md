# Plasma Whip native-port notes

## Scope and current result

Add campaign-only weapons without replacing the eight existing multiplayer
weapon variants. Start with Plasma Whip and reuse wrench attacks/animations.
Each weapon owns its C code and assets. The Local Play prototype registers the three models with material -1.
The multiplayer wrench supplies the grip, native melee animations and damage.

## Source material

- Ghidra campaign: `/Ratchet 3/PS2/NTSC-U/Single Player/ntscu.03.Starship1.bin.taoshi`.
- Ghidra multiplayer: `/Ratchet 3/PS2/UYA_mp_bakisi_eeMemory.bin`.
- Clean local dumps under `D:/PS2/ISOs/RAC Levels/rac3/eemem/`.
- Local native assets under `D:/Repos/Horizon/wrench/games/uya_scus_973_53/`.
- Extraction tool: `D:/Repos/Horizon/wrench/wrenchbuild.exe`.

Plasma Whip campaign ItemID is 127, upgrades 128-134. These are not multiplayer
gadget IDs. The campaign GadgetDef is 0xf0 bytes; multiplayer GadgetDef is 0x80
bytes. Do not copy the campaign record directly or call campaign update code
inside the multiplayer overlay.

## Assets

| Role | Decimal class | Hex class | Evidence |
| --- | --- | --- | --- |
| Held weapon/controller | 6211 | 0x1843 | Campaign GadgetDef[127], UpdatePlasmaWhipMoby |
| Repeated chain segment | 6202 | 0x183a | CreatePlasmaWhipSegmentMobies |
| Chain tip | 6204 | 0x183c | Same routine, final segment |
| Spark projectile | 3754 | 0x0eaa | UpdatePlasmaWhipSparkProjectileMoby |
| Ground trail | 6288 | 0x1890 | SpawnPlasmaWhipGroundExplosionTrail |

The chain creator allocates eight repeated segments and one tip, all with
0x80 bytes of pvars. The held class has one joint and one animation sequence.
Hero's swing, throw and jump-attack transitions are separate dependencies;
loading that one class sequence does not provide the player attack behavior.

The held model is streamed, so it is absent from Wrench's static level moby
class folders. Its source is `globals/gadget/gadget.wad`:

- Directory starts at byte 8, with 20-byte records; header size 0x000003c8.
- Class 0x1843 directory record at 0x00000184.
- Model resource: sector 1004, eight 2048-byte sectors.
- Sound resource at sector 1012, 24 sectors, extracted to
  `gadgets/gadget6211/assets/sounds/bank.bin`. NTSC-U, PAL and NTSC-J match.
  The module queues this bank through the resident multiplayer 989snd client.
  Keep the SBlk header and effect programs intact for playback.
  The 20 tone records at 0x184 reference 11 distinct PS2 ADPCM streams.
  Files 00.adpcm through 10.adpcm in offset order reconstruct the sample
  payload at 0x364 (0xbba0 bytes), including loop flags and padding.
  Sample numbers are not effect IDs.
- Phoenix UpdatePlasmaWhipMoby checks the held channel before playing
  effect 0 or 3 with flags 4. It stops the channel on state changes.
  Effect 4 uses flags 0. Empty-fire uses effect 0 on the tip (6204),
  a separate class lookup. Do not substitute the handle's effect 0.
- Resource header has model offset/size and texture offset/size.
- Compressed model at archive 0x001f6010, length 0x000009e7.
- Compressed texture at archive 0x001f6a00, length 0x00003501.
- Wrench decompress produces a 4816-byte native class and 17456-byte texture
  resource. Texture is one 128x128 indexed PIF2 resource, not a PNG.
- `extract_moby ... -g uya` produces the companion held-model GLB.

Segment and tip model/PNG/GLB assets came from Wrench's static class folders
6202 and 6204. Do not substitute their textures for the handle's texture.

## Native functions inspected

| Function | Phoenix NTSC-U | Bakisi NTSC-U |
| --- | --- | --- |
| RegisterMobyClassResources | 0x004119e0 | 0x0046af78 |
| RelocateMobyClassModelResources | 0x004116c0 | 0x0046ac58 |
| BindMobyClassCallbacks | 0x00448508 | 0x004917c0 |
| sceGsSetDefLoadImage | Not needed for matching | 0x00139ea0 |
| sceGsExecLoadImage | Not needed for matching | 0x0013a1c8 |

The three engine routines were located by comparing instruction patterns in
the clean dumps, then independently decompiled in the multiplayer program.
Their signatures match in purpose; global addresses differ. These addresses
are evidence, not installed runtime hooks. Any integration tables must use the
standard compact regional variable-address layout.

Relevant campaign weapon routines:

- UpdatePlasmaWhipMoby: 0x0034b2a8.
- CreatePlasmaWhipSegmentMobies: 0x0034c448.
- UpdatePlasmaWhipSegmentTips: 0x0034c668.
- UpdatePlasmaWhipSegmentTransformAndState: 0x0034c910.
- RaycastPlasmaWhipSegmentDamage: 0x0034cf58.
- UpdatePlasmaWhipSegmentCombatEffects: 0x0034d0a8.
- LaunchHeroPlasmaWhipThrow: 0x004df2e0.

The update routine directly uses the campaign singleton Hero, campaign gadget
definitions, campaign input, help messages, render influences, sound channels,
and upgrade-specific effects. Recompile a multiplayer implementation using
Player instances; a raw code copy would target unrelated data/functions.

## Animation assets

The files under `gadgets/gadget6211/assets/anim/` are native sequence data.
Phoenix uses a 111-joint skeleton and compressed keyframes. The multiplayer
model uses 86 joints and expanded frames. Use its native melee states and
drive the chain from the decoded action, attack ID and state timer. The
three combo clips have matching frame counts (21, 22, 35). The multiplayer
jump attack has 13 frames at index 39 instead of campaign index 40.
Do not install raw campaign pointers into the multiplayer player.

- `hero/` contains Phoenix ratchet_seqs 23?25 (combo), 26 (throw), and
  40 (jump attack), in decimal. TrySetPlayerActionState selects these via
  SetPlayerAnimationWithBlend. The NTSC-U and PAL files match. Adding the
  Phoenix sequence base to each tagged frame offset reproduced all five
  sequences byte-for-byte in the NTSC-U campaign dump.
- `gadget/` contains sequence 0 for the handle (6211), link (6202), and
  tip (6204). Each is a single pose. The chain motion comes from the segment
  update code. These poses are also embedded in the installed models.
- `projectile/` contains the default sequence of class 71 (0x47), the child
  created by LaunchHeroPlasmaWhipThrow. The launch sets state 10, which
  does not establish that animation 10 plays. Sequence 0 is a candidate
  pending verification. The spark and ground trail have no standalone
  model clips in the extracted class folders.

Gadget and projectile clips retain the sequence header and frame data.
Frame offsets starting at 0x1c are relative to the extracted sequence
instead of the original model. Hero files preserve the original high tags.

## Quick-select and inventory

Bakisi `hud_QuickSelect_setIcons` is at 0x00545d30. It clears/rebuilds eight
entries at 0x003c3c90 + canvas * 0xe0; each entry is 0x1c bytes. It has a weapon
page and utility page. The two empty utility positions are indices 3 and 7.
It writes icon IDs and action/gadget values; it is not a contiguous list of
16 weapon slots. Hook the rebuild, rather than patching one live entry once.

`HandGadgetID` (0x004f0a98) returns gadget[0].id only when its state is 2.
`SetupGadgets` (0x004f8a08) publishes inventory through Guber data. A campaign
ItemID must not be injected into those native multiplayer fields. Determine a
separate selection/equip route before assigning any unused gadget ID.

## Integration status

The Local Play prototype registers the three models, uploads the handle
texture and attaches the whip to the wrench grip through a separate L2
quick-select page. The sound bank is owned by the gadget for the active
map. Switching weapons stops the loop. Unloading releases the bank.

Remaining work includes campaign-specific damage, throw-child behavior,
and native spatial sound mixing. Do not rely on the visible link length
as the multiplayer hit range.

## Additional renderer evidence

Bakisi's clean dump has 119 model slots and 167 texture records in use.
The model lookup is at 0x0026e950, model pointers at 0x0026df00, class IDs at
0x0026e770, and model count at 0x002485c0. The three whip classes are absent
from that clean lookup. These values must be checked in the actual running
map; they are not reservations or a promise of free capacity on other maps.

The native texture source table starts at 0x00270bf0. Each packed u32 carries
the CPU source pointer and a size exponent. DmaMobyTextures calls 0x0047cd30,
which collects class material usage and schedules primary/secondary texture
uploads. Appending only a model pointer would miss this machinery. In the
clean dump, the palette base is 0x002c1c00 in GS memory and the dynamic texture
pool starts at 0x0033af00. These are observed renderer-owned GS addresses, not
CPU addresses and not memory the module may claim without checking ownership.

SetUpVisGif (0x0046a480) consumes 16-byte texture definitions, a class texture
remap, and GS palette/mipmap addresses. ParseMobyGifs/SetUpVisGifViewer can also
use prebuilt runtime descriptors. This is the next integration point to finish
before spawning a model. Do not reuse campaign GPU pointers or assume an unused
byte-sized texture ID implies unused VRAM.

## Preparation validation

- Standard NTSC-U Make build and module relocation comparison passed.
- Host checks loaded the actual four extracted native files using short reads;
  truncated, oversized and corrupted model inputs were rejected with files
  closed correctly.
- NTSC-U Aquadome loaded the bank and played whip audio. PAL is build-only.
