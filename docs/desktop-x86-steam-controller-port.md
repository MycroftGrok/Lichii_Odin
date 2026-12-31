# Windows + Linux x86-64 Steam, controls and LSFG parity

## Protected ARM64 baseline

The Odin 3 Ultra build was published as [odin3-861-verified-20261231](https://github.com/MycroftGrok/Lichii_Odin/releases/tag/odin3-861-verified-20261231).
Source SHA `2b2e5b1eeec4aaebde186020a5639d031d3ea97a`, validated
tree `105dbb6077ca71ce8f306689a36c600aa0bc5d00`, merged to Full Integration
in `f3b082fe869ad5832bfecf5eea345ec521176a59`.

Confirmed on Odin 3 Ultra: Ocarina **25 native FPS + 25 generated FPS**,
very stable, with onboard controller auto-selection, onboard gyro,
Steam Controller gyro, Steam integration and LSFG all reported passing.

Never modify that tested ARM64 build or users' game configurations when
making the desktop ports.

## Confirmed implementation gaps

1. The Steam menu in `src/lichii/main_window.cpp` is wrapped in
   `#if defined(__linux__)`. Windows has no such menu today.
2. Actions call `python3` from the PATH. Windows portable packages do
   not guarantee that executable exists.
3. The SteamGridDB API-key file currently uses POSIX
   `open(O_NOFOLLOW)`, `fchmod` and `write`; the secure storage needs
   a Windows implementation.
4. `scripts/steam-integration.py` imports Unix-only `pwd`,
   searches Linux Steam roots and relies on
   `~/.local/bin/lichii-steam-game` as a shell launcher.
5. Steam process detection/close logic is Unix-specific; preserve the
   rule that Steam files are never touched while Steam is open.
6. `ControllerRouting` has Linux-only USB HID/deck-uhid discovery
   but SDL3 paths can be reused on Windows; no Odin-specific default
   should be applied on an unidentified desktop.
7. `.github/workflows/release-binaries.yml` has both Windows x86-64
   and Linux x86-64 build runners, but it does not establish Steam
   integration or controller runtime parity.

## Implementation checklist

- [ ] Extract platform-neutral Steam menu actions and configurable script runner.
- [ ] Port helper discovery and secure user configuration to Windows.
- [ ] Implement Windows Steam library/account discovery and safe close confirmation.
- [ ] Port Windows executable and ROM-path quoting; maintain atomic
      `shortcuts.vdf`, collections, ownership checks and undo.
- [ ] Bundle all needed Steam helper scripts with Windows and Linux x86-64 packages.
- [ ] Confirm controller auto-selection/manual precedence, SDL3 Steam virtual
      controller and gyro behavior on both desktops.
- [ ] Configure internal Steam LSFG without distributing proprietary models;
      avoid stacked frame-generation injection.
- [ ] Add platform-neutral and platform-specific tests with isolated fake Steam
      libraries and malformed-file negative cases; no writes to real Steam.
- [ ] Run one combined GitHub CI matrix for Windows x86-64 and Linux x86-64
      after source integration and offline validation.
- [ ] Conduct real desktop GUI, Steam library, controller, gyro and LSFG tests
      before tagging the respective release artifacts.

## Build economy

Do not compile each isolated source patch. Aggregate, review, and validate
source/tests first, then run one CI matrix per candidate, with only corrective
rebuilds when genuine compiler failures occur. All desktop changes stay on
this isolated branch until verification is complete.
