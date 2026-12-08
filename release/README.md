# UYA Mod Loader

Extract the ZIP for your region, or use the `all` ZIP for every supported region.
No build tools or libraries are needed to play.

## Install

1. Copy your region's `.pnach` files into PCSX2's cheats folder. NTSC-U and PAL
   need **both** campaign and multiplayer files because they use different CRCs.
   Enable **UYA Mod Loader** for both game entries.
2. Enable host filesystem access. Set the host root to the extracted folder
   containing `uya/`, or copy `uya/` into your existing host root.
3. Edit `uya/config/modules.txt` to enable modules, then fully restart the game
   without a savestate. `uya/modules.txt` is a fallback location.
4. Preserve your `uya/config/*.ini` settings when upgrading. Replace the loader
   and module binaries together with files from the same release.

Release defaults include Mod Menu, BIOS Warning, Map Loader, and Forge where supported,
without tests/examples. NTSC-J supports campaign only. Forge is bundled for
NTSC-U/PAL with `campaign,local`, and NTSC-J with `campaign`. When upgrading to v2, replace older modules with
compatible version-4 binaries.

## Optional Music Player

Music Player is bundled but disabled. Before enabling it, turn on PCSX2's
128 MiB expanded RAM and use a compatible BIOS (tested with BIOS 2.30).
Remove the leading `#` from your region's `musicplayer` line in
`uya/config/modules.txt`, then fully restart the game.

Open the Music Player tab in MOD MENU for play/pause, previous/next, and playlists.
Default uses the normal campaign intro/loop or multiplayer random music.
Game plays the disc soundtrack. For Custom, create `uya/music/` and add
MP3, PCM WAV or VAG files. Save separate defaults for Campaign, Online Lobby, Staging, and
In Game; these also offer Game + Custom and its shuffle variant. No songs
are included. Preserve your own music files and settings when upgrading.

If Music Player is enabled without Mod Menu or usable expanded RAM, a popup
lists only the missing requirements. Press X (Okay) to continue without Music
Player. Each module's warning appears once per game boot. Missing RAM prevents
its audio buffers from being allocated.

NTSC-U Local Play, campaign and Horizon online playback were exercised.
PAL campaign playback was exercised, but the latest Default-return fix and
combined playlists still need a live check. NTSC-J is built and its campaign
addresses verified against extracted code; it has not been tested in-game.
To use Music Player online on NTSC-U/PAL, add `online` to its contexts and
Mod Menu's contexts. Keep expanded RAM enabled.

## Forge map testing

Campaign Forge can travel between campaign areas or load a selected area from
boot on NTSC-U, PAL and NTSC-J. Japanese Forge includes no multiplayer backend.

Forge can boot straight to Local Play staging, reload/hop retail or custom maps,
and choose Siege, CTF, or Deathmatch. In-game mode changes wait for the next
reload/hop; staging changes apply immediately. Chargeboots and Infinite Ammo
default to ON. Quick Load defaults to OFF and only speeds up custom maps.
Boot to Local Play defaults to OFF, preserving normal startup; the PINE command
can still enter staging on demand. Save/Load Settings
stores these choices in `uya/config/forge.<region>.ini`.

Free Cam defaults to ON in NTSC-U/PAL Local Play. Press L1 + D-pad Up in game
to enter/exit; Square toggles Render All, L1/R1 select fast/slow movement, and
L2/R2 move vertically. HUD and reticle hide while active and return on exit.
Free Cam, Airwalk and lock preferences can be saved; camera bookmarks are
in-memory only. L1 + D-pad Up + Circle reloads the current map once per press.
Camera input/hooks are released before reloads and hops recreate the player.
Forge's Game Settings and Free Cam Settings headings organize its options;
scrolling keeps the viewport fixed until selection reaches either edge.

Forge also accepts PINE commands without Mod Menu. Selection, Start Game, and
reload requests use the optional mode byte at mailbox +`0x23`: 0 Siege (default),
1 CTF, 2 Deathmatch. See the [Forge PINE guide](https://github.com/Metroynome/uya-mod-loader/blob/master/modules/forge/PINE.md)
for command numbers, discovery, and complete examples.

Online patch loading passed a user test on the current NTSC-U setup with default
modules disabled online. Older Horizon builds using `0xa0000` for their network
callback pointer conflict with this loader. Other online game modes and module
combinations have not all been verified.

Use L3 + R3 in front-end menus; during gameplay choose MOD MENU from the pause menu.

## Download custom maps

The two included download scripts are copies of Horizon's updater scripts.
Run them **from this folder, alongside `uya/`**, or copy them to your existing
host root and run them there. They create/update the `uya/` map directory.

- Windows: `powershell -File .\horizon_windows_update_cmaps.ps1`
- Bash: `bash ./horizon_unix_update_cmaps.sh` (requires wget, hexdump and realpath).

Choose the menu option for UYA NTSC or R&C3 PAL. Menu numbers differ between
scripts. Follow any script-update prompt and rerun if requested. Map packs are
separate downloads, not included in the ZIP.

`uya/mods/utils/mapscan.irx` is the required directory helper for Map Loader.
Enter Local Play staging for the first scan. A progress popup captures input
until it finishes. The catalog stays in memory across staging visits and games;
no `.idx` files are used and new files are not detected automatically. Use
Forge → Refresh Custom Maps or a PINE refresh command after changing maps.
Without Forge, press Square while the Custom Maps tab is focused in Local Play
staging to rescan. Do not change assets while scanning
or loading a game. Map packs requiring Horizon custom code/game modes are unsupported.

`uya/mods/utils/` is also available for other mods' supporting files. Keep
module binaries directly in `uya/mods/` and settings in `uya/config/`.

## Optional exception handler

To enable it, copy `uya/mods/utils/exceptionhandler.bin` into
`uya/mods/debug/exceptionhandler.bin`, creating the debug folder if needed.
Remove the copy from `debug/` to disable it, then restart the game.

## Expanded RAM

The loader can place modules in PCSX2's 128 MiB RAM when the BIOS supports it.
Older BIOS versions may crash when entering multiplayer even if modules fall
back to normal memory. If BIOS Warning appears, disable expanded RAM or use a
compatible BIOS, then restart. Cross or Triangle dismisses the warning; it does
not fix the setting.

## Regions and documentation

| Region | Campaign CRC | Multiplayer CRC |
| --- | --- | --- |
| NTSC-U (SCUS-97353) | 45FE0CC4 | 49536F3F |
| PAL (SCES-52456) | 17125698 | EDE8B391 |
| NTSC-J (SCPS-15084) | 64DC6000 | Unsupported |

Older PCSX2 builds may need each file renamed to `<CRC>.pnach`.
Full [configuration documentation](https://github.com/Metroynome/uya-mod-loader/blob/master/docs/CONFIG.md),
[map limitations](https://github.com/Metroynome/uya-mod-loader/blob/master/modules/maploader/README.md),
and build instructions are in the repository.
