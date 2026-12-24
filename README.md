# UYA Mod Loader

A standalone module loader for Ratchet & Clank 3 / Up Your Arsenal, supporting
campaign and Local Play. Based on the SM module loader, without heap-size edits.
Modules load from PCSX2 HostFS or PS2 USB storage and receive addresses automatically.

## Install in PCSX2

1. Extract the release ZIP for your region, or use the `all` ZIP.
2. Copy the PNACH files into PCSX2's cheats folder and enable the cheats.
   **NTSC-U and PAL need both campaign and multiplayer PNACHs** because they use
   different CRCs. See the [CRC table](release/README.md#regions-and-documentation).
3. Enable host filesystem access and set its root to the folder containing `uya/`.
4. Edit `uya/config/modules.txt`, then fully restart emulation without a savestate.

Preserve `uya/config/*.ini` when upgrading. Version 2 requires matching loader
and rebuilt version-4 module binaries; older binary formats are rejected.

For source builds, use `build/dist/mod-loader.<region>.pnach` with your game's
CRC and set the host root to `build/dist/hostfs`. Rebuilding replaces the packaged
module list with the source copy from `hostfs/uya/config/modules.txt`.

## PS2 test build

Run `make ps2` with the UYA dependencies and sibling checkouts of
`dl-mod-loader` and `librac4`. Override `DL_DIR` and `LIBRAC4_DIR` if needed.
Copy `rac-mod-loader.elf` and the `uya/` and `dl/` folders from
`build/dist/ps2/` to the USB root. Preserve existing configs when updating.
No memory-card file is required. These paths still need hardware testing.

- **Retail disc** - Insert the disc and launch `rac-mod-loader.elf` in
  wLaunchELF. It selects UYA (NTSC-U, PAL or NTSC-J) or Deadlocked (NTSC-U,
  PAL/Gladiator, NTSC-J or NTSC-K). The ELF contains both loaders and their
  USB drivers. Each game reads its own `config/modules.txt` from its folder.
- **Deadlocked** - The USB kit includes Mod Menu and Loader Settings for
  all four regions. Press L3 + R3 at the main menu. This disc path installs
  the campaign hook. Keep using the Deadlocked card installer for Multiplayer
  if switching executables removes the hook.
- **UYA** - The USB kit also includes Forge and Map Loader where supported.
  The disc launcher reconnects the loader when switching between the main
  menu and Multiplayer on NTSC-U and PAL. NTSC-J supports campaign only.
- **OPL for UYA** - Enable cheats for UYA and copy the supplied `CHT/` files
  to OPL's cheat folder. OPL picks the file by disc ID. All three read
  `uya/loader.bin` from HostFS or USB. Keep the cheats and binary from the
  same build. If OPL drops `mass:` before the first read, the cheat cannot
  bootstrap the driver.

Use the PS2 build offline. Returning to OPL or the Browser does not install
the loader for another game launch.

The loader checks `host0:uya` first and then `mass:/uya`. It uses the device
with the first readable module list for files, settings and reloads. The PS2
build reserves space starting at `0x000c8000`. The PNACH uses `0x000a0000`.
Settings checks expanded RAM and OPL's signature. Without either signal, it
infers a 32 MB emulator from HostFS or a console from USB.

## Loader Settings and reload

- Press **Select + Start** offline to open Settings, even without Mod Menu.
- Use **X** to toggle a listed module and **Left/Right** to change where it runs.
  Settings stays enabled. **Circle** saves and **Triangle** goes back.
  The editor backs up the list as `modules.txt.bak` before saving.
- From the campaign main menu or an offline multiplayer menu, press
  **L1 + R1 + D-pad Left + Circle** to reload modules.
  Wait for the gray progress bar to finish. Stop custom audio and wait for
  map scanning to finish first. Active modules must support safe reload.
- Restart for changes to the loader, cheat files or IOP driver.

## Enable modules

```text
uya/
  config/
    modules.txt
    <mod-name>.<region>.ini
  mods/
    modmenu.ntscu.bin
    maploader.ntscu.bin
    utils/mapscan.irx
    debug/exceptionhandler.bin   # optional
```

Edit `uya/config/modules.txt` (or `hostfs/uya/config/modules.txt` when building):

```text
modmenu       campaign,local,online
mod-loader-settings campaign,local
bios-warning  campaign,local
maploader     local
forge         campaign,local
# Optional training bots; see modules/bots/README.md for online requirements.
# bots        local,online
```

| Context | Where the module runs |
| --- | --- |
| `campaign` | Campaign and its boot menu |
| `local` | Multiplayer menus, Local Play staging, and offline games |
| `online` | From post-DNAS profile selection, before login |
| `all` | All supported contexts |
| `disabled` | Not loaded |

Join contexts with commas. Legacy values `0` (disabled), `1` (campaign),
`2` (local and online multiplayer), and `3` (all) also work. `#` and `//` start
comments. Configuration cannot expand a module's compiled library/region support.

The loader adds the current region and `.bin` automatically. Explicit names
such as `maploader.pal` or `maploader.pal.bin` restrict an entry to that region.
Use lowercase names and either automatic or regional entries for a module;
if entries resolve to the same binary, the first successful load wins.

`uya/modules.txt` is a fallback when `uya/config/modules.txt` cannot be opened.
Lists are not merged. The limit is **eight module images** and 2047 bytes of list
text. Disabled entries consume no module slots. Reload from an offline menu or restart after changing the list
or replacing module binaries.

## Included modules

- **Mod Menu:** extensible tabs, toggles, values, and actions. Use **L3 + R3** in
  offline front-end menus; during gameplay, choose **MOD MENU** from pause.
  Online, it is a separate row below Continue/Patch Menu, preserving Horizon.
  L1/R1 change tabs, the D-pad navigates, Cross selects, and Triangle closes.
- **Map Loader:** Horizon-format custom maps plus retail maps in one alphabetical
  list. Scans on the first Local Play staging visit and retains the catalog in
  memory. Use **Refresh Custom Maps** after adding/removing maps; no `.idx` cache
  is required. Keep map packs in `uya/` and the helper in `uya/mods/utils/`.
  Campaign map replacement is not implemented.
- **Forge:** reload the current map or hop to another retail/custom map without
  creating a new game. Enables the in-game Custom Maps list and offers PINE
  commands for refresh, selection, reload, and **Start Game** from staging.
  It can boot directly to Local Play staging, select Siege/CTF/Deathmatch, and
  save Chargeboots, Infinite Ammo, and custom-map Quick Load options. PINE
  selection/start/reload requests accept an optional mode byte (default Siege).
  Campaign area travel and boot-to-campaign support NTSC-U/PAL/NTSC-J.
  Local Play supports NTSC-U/PAL bases 40–49; split-screen and NTSC-J multiplayer
  hopping are disabled. Editor-side Forge v2 integration remains separate.
- **[Bots](modules/bots/README.md):** 0-7 training bots in Local Play or hosted online games, with Idle as the default
  behavior. Remembers selections between games/reloads without saving a file.
  Online support preserves the original local training behavior.
- **BIOS Warning:** optional Mod Menu popup for incompatible expanded-RAM BIOS
  configurations. Cross or Triangle dismisses it.
- **[Music Player](modules/musicplayer/README.md):** play/pause and skip through
  level music, the disc soundtrack, or custom MP3/WAV/VAG songs in `uya/music/`.
  Supports saved per-screen defaults, Game + Custom playlists, shuffle, and
  automatic advancement. Bundled but disabled by default; expanded RAM is required.
  NTSC-U/PAL and NTSC-J campaign (Japanese live testing is pending).
- **Examples/tests:** `hello`, `menu-example`, `campaign-test`, and
  `multiplayer-test` are available in source, excluded from release packages.

Release defaults are controlled by [release/modules.txt](release/modules.txt).
Forge supports NTSC-U/PAL campaign and Local Play, plus NTSC-J campaign.
Boot to Local Play defaults to OFF, so normal
startup is preserved; its PINE command can still enter staging. Quick Load
defaults to OFF and only speeds up custom maps.

See the [Mod Menu API](modules/modmenu/README.md),
[Map Loader guide](modules/maploader/README.md),
[Forge guide](modules/forge/README.md), and [PINE protocol](modules/forge/PINE.md).

## Build with Docker

From the repository directory in PowerShell:

```powershell
docker run -it --rm -v "${PWD}:/src" ps2dev/ps2dev:v1.2.0
```

Inside the container:

```sh
cd /src
sh ./docker-init.sh
make clean && make
```

Initialization installs build tools and downloads pinned librac3 (campaign) and
libuya (multiplayer) sources. Make compiles regional copies as needed. Outputs
remain on your computer in `build/` and `hostfs/uya/mods/`. Run initialization
again for each new container because `--rm` removes its installed dependencies.

### Individual modules

```sh
cd /src/modules/forge
make clean && make           # all supported regions
make REGION=pal             # PAL only
```

Modules build independently. Build from `/src` to produce the loader PNACH too.
Regions are `ntscu`, `pal`, and `ntscj`, where supported.

### Root commands

```sh
make                         # loader and all modules
make REGION=ntscu            # NTSC-U only
make module NAME=forge       # only Forge
make release                 # release ZIPs and checksums
```

Root `make clean` removes generated build files and regional hostfs module
binaries, preserving sources, configuration, and the optional exception handler.
Inside a module folder it cleans only that module.

The Dockerfile also provides a reusable initialized image for builds and CI.
For an existing toolchain, shared Make rules accept `LIBRAC3_DIR`, `LIBUYA_DIR`,
and `EE_PREFIX` overrides. No Python is required.

### Compact variable addresses

Bots and Forge use fixed-base compact multiplayer address tables: each stores
28 bytes instead of 44. Keep Lobby as a plain address and tag Bakisi with
`VA_COMPACT_BASE(...)`; no `.Base` field is used in these modules. The resolver
also accepts full tables and `variableAddressCompactBase_t` tables tagged with
`VA_COMPACT_CUSTOM_BASE(...)` in `.Base`. Both compact layouts occupy 28 bytes.
Pinned library compatibility patches include both encodings. Old unpublished
Lobby-tagged compact libraries must be updated and rebuilt with their consumers.

The pinned upstream libraries predate compact support. Make applies the focused
`tools/libuya-compact.patch` and `tools/librac3-compact.patch` to isolated build
copies before copying their headers. Already-updated local libraries are used
directly. Source dependency checkouts are never patched. If changing dependency
paths, remove the generated regional `build/<region>/libraries/` copies first
so Make cannot reuse an archive from a different source tree.

Campaign tables use a separate Veldin-based layout, 72 bytes instead of 136,
with `RAC3_VA_COMPACT_BASE` and `RAC3_VA_COMPACT_OFFSET`. No existing campaign
tables were present to convert. Campaign resolution uses IDs 0..33 and requires
the caller to ensure the overlay is ready; it no longer uses multiplayer state
addresses. Full tables remain supported in both libraries.

With the same updated local libuya on both sides of the comparison, the Bots
module shrank from 34844 to 34748 bytes and Forge from 24544 to 24512 bytes in
both NTSC-U and PAL. Other module sizes were unchanged. All supported regional
builds, relocation comparisons, and existing host tests pass. These checks do
not replace PCSX2 gameplay testing of the loader changes.

## Create a module

Run from the repository root inside the initialized container:

```sh
make new-module NAME=my-mod
make new-module NAME=campaign-mod LIBRARY=librac3
make new-module NAME=multiplayer-mod LIBRARY=libuya
make new-module NAME=shared-mod LIBRARY=both
```

This creates a folder under `modules/` with starter C code, a Makefile, and
`Makefile.defs`, then adds disabled entries to the module list. Enable them
before testing. Existing folders are not overwritten.

| Library | Output |
| --- | --- |
| `none` (default) | One image using the loader API in either mode |
| `librac3` | Campaign image |
| `libuya` | Multiplayer image, NTSC-U/PAL |
| `both` | Separate campaign and multiplayer images from one folder |

`both` creates `<name>-campaign.<region>.bin` and
`<name>-multiplayer.<region>.bin`; each uses its own library. Do not link both
libraries into one image.

Configure normal Make variables in `Makefile.defs`:

```make
LIBRARY = none
MODE = both
REGIONS = ntscu pal ntscj
EE_OBJS = main.o settings.o
```

Optional requirements are declared in the same file:

```make
REQUIRES = modmenu extra-ram
```

List either or both. The loader starts the module only when its requirements
are available. A BIOS-warning-style popup lists only missing items and can be
dismissed with X (Okay) to continue without starting the blocked module.
Each module's warning appears at most once per game boot, including across
level and menu changes. It also works with Mod Menu disabled. Expanded
RAM means the loader selected its compatible 128 MiB pool; a checked emulator
setting with an incompatible BIOS is insufficient. Music Player declares both
requirements. Install the updated loader with requirement-aware modules; older
loaders safely reject their header flags.

Use `CAMPAIGN_OBJS` and `MULTIPLAYER_OBJS` for `LIBRARY=both`. Shared rules in
`Makefile.eeglobal` compile, link, and package relocation data. The loader picks
addresses at runtime; creators do not need fixed memory locations. Older
`module.json`/`module.conf` modules should migrate to `Makefile.defs` and rebuild.
Only the loader uses `src/template/` and `bin2code` to generate PNACH files.

## Module APIs

Mods need [module.h](include/module.h); Mod Menu is optional.

Keep shared module headers in `modules/<name>/include/` and private headers beside
the module sources. Include another module API by its repository-relative path,
such as `modules/modmenu/include/modmenu.h`. Find its service at runtime and handle
the module being disabled or missing.

- `moduleInit(api)` runs once when the module first becomes eligible. A negative
  result disables it. BSS starts zeroed and persists across context changes.
- `moduleUpdate()` runs on matching sync callbacks, potentially more than once
  per video frame. Check game/player readiness before calling game functions.
- The API pointer remains valid and reflects the current mode/context. Use
  `api->print/open/read/close/flushCache` for resident SDK services.
- `setLifecycle(activate, deactivate)` handles re-entry and cleanup.
  `restrictContexts()` may narrow, but never expand, the configured contexts.
  Restore only owned hooks and release input/UI when deactivating. Memory stays
  reserved; stopping updates does not undo arbitrary patches.
- `publishService` / `findService` expose versioned APIs between active modules.
  Retry lookup if the provider is not ready. Loaded does not mean active.
- `loadConfig` / `saveConfig` store settings in
  `uya/config/<mod-name>.<region>.ini`, independently of Mod Menu.
  See [CONFIG.md](docs/CONFIG.md) for examples and return codes.

### Module discovery and exports

The fixed loader header at `0xa0000` points to a linker-placed module table.
Use `UYA_LOADER_DISCOVERY` and `UYA_MODULE_TABLE` from `module.h`; validate their
magic, version, sizes, and count before following pointers. Entries describe
filenames, addresses, allocated sizes, and modes. Do not modify the table.

Every module begins with a 16-byte discovery header containing an optional
exports pointer. Define `moduleExports` with `UYA_MODULE_EXPORTS` to expose
module-owned data; omit it when unnecessary. Include a magic, version, and size
in your exports structure, and keep exported storage valid for the module's
lifetime. Use services for context-aware function calls.

External clients must validate pointer bounds and readiness, and rediscover
addresses after restart or savestate load. The [Forge PINE guide](modules/forge/PINE.md)
documents the complete loader → module table → Forge → mailbox lookup.

## Memory and compatibility

The loader does not resize the game's heap. Module allocations are 64-byte
aligned, follow `modules.txt` order, and last until restart.

| Range (end exclusive) | Use |
| --- | --- |
| `0x98000–0x9e000` | Optional exception handler and workspace |
| `0xa0000–0xa0030` | Fixed loader discovery header |
| `0xa0030–_loader_end` | Loader code, data, module table, and state |
| Aligned `_loader_end` to `0x100000` | Normal module pool |
| `0x02000000–0x08000000` | Expanded-RAM module pool |

When PCSX2 exposes 128 MiB and the BIOS provides `_InitTLB`, modules use expanded
RAM. The loader and exception handler stay fixed. Otherwise modules use normal
RAM. The eight-module limit is unchanged; module binaries work in either pool.

**An older BIOS can still crash during campaign/multiplayer ELF transitions
with expanded RAM enabled**, even when modules fall back to normal memory.
BIOS 1.20 failed this test; BIOS 2.30 passed the tested PAL scenarios. Disable
expanded RAM or use a compatible BIOS, then restart. The optional `bios-warning`
module requires Mod Menu and displays a warning; it cannot fix the BIOS.

### Optional exception handler

Place the supplied payload at `uya/mods/debug/exceptionhandler.bin` and restart.
Release ZIPs carry it in `uya/mods/utils/` for optional copying into `debug/`.
It is independent of `modules.txt` and consumes no module slot. Remove or rename
it to disable it; for source builds, also remove/rename the source copy to keep
it disabled after rebuilding. The loader checks the payload and reserved memory
before installing it.

### Regions and online support

Campaign builds support NTSC-U, PAL, and NTSC-J. Multiplayer modules support
NTSC-U/PAL; NTSC-J multiplayer callbacks remain disabled until addresses and a
regional library are available. Build success alone does not verify gameplay.
Live NTSC-U/PAL coverage and remaining limitations are recorded in
[ADDRESSES.md](docs/ADDRESSES.md) and the module guides.

Forge, Map Loader and the test modules deactivate at the post-DNAS profile
screen and reactivate on return to Local Play. Mod Menu and Bots can remain
active online. The loader uses a separate hook from Horizon. The user
confirmed online patch loading without a crash on the current NTSC-U setup.
Older Horizon builds that use `0xa0000` as their network callback slot conflict
with the loader; this was observed in an earlier PAL test. This result does not
qualify every online game mode or module combination. Avoid other cheats that
occupy the same memory or hook locations.

## Releases

`make release` builds all regions and creates region-specific and combined ZIPs
plus SHA-256 checksums under `release/zips/`. Packages contain `uya/`, matching
PNACH files, installation instructions, and Horizon's map downloader scripts.
Run those scripts from the host root alongside `uya/`; map packs are separate.

[release/modules.txt](release/modules.txt) selects production modules. Tests,
examples, local INIs, and downloaded maps are excluded. Supporting module files
belong in `uya/mods/utils/`. `make clean-release` removes generated release
outputs while preserving release policy and documentation.

The [GitHub workflow](.github/workflows/release.yml) builds and validates the
archives. Run it manually for artifacts, or push a `v*` tag to create a draft
release with ZIP attachments. Review and publish the draft when ready.
