# Ocarina of Time — SM8750 / Adreno 830 preset

Evidence captured **2026-12-31 01:35 America/New_York** on **AYN Odin 3 Ultra**, using the
**Lichii_Odin integrated build 861** executable with SHA-256
`0306cc2c89ecbc7cc6fdef94abc5aa298ffae7a605e3b96fa5f8aa70e8b630a5`.

The tester **reported 29 FPS in-game**; this is not telemetry from a benchmark.
**Frame generation was enabled**, so do not describe 29 as independently
measured *native* / non-interpolated FPS. The tester subsequently confirmed **build 861 Full Integration** was used for the reported
29 FPS gameplay. The live process and executable checksum independently establish that
Lichii_Odin 861 was running at capture time. FPS remains a user observation.

## Automatic application

Linux ARM64 only. The immutable device-tree `/proc/device-tree/compatible`
must identify **Qualcomm SM8750** (`qcom,sm8750` or board variant), which
identifies Snapdragon 8 Elite / Adreno 830-class devices including Odin 3.

**Only** the per-game file `custom/0400486024DEC000.ini` is created.
Only when missing. The new file is opened with `NewOnly` and existing user
game profiles are always preserved, including symlinks. It does not change
global graphics settings or any unrelated games, saves, controller mappings,
Steam integrations, firmware, driver, fan curve, or CPU/GPU power controls.

RAM layout 4 (12 GiB guest memory) is seeded only with >=14 GiB of visible host
RAM. Below that threshold, the engine's own memory-layout default remains
in effect; smaller devices are **not performance-validated**.

The preset explicitly preserves the effective choices observed in the capture:
Dynarmic CPU backend, low GPU accuracy, handheld mode, Vulkan, 0.75x
resolution, SGSR scaling, *No sharpening* Ocarina anti-aliasing bypass, frame
generation enabled, native asynchronous draws off, shader cache behavior
not altered globally, and additional recorded per-game performance switches.

## Important limitations

The process launch environment had Wayland and `freedreno_icd.aarch64.json`
loaded. This preset does **not** alter display/compositor or driver selection.
On another SM8750 device, a different driver or Mesa version may produce
different performance. The preset is a starting recommendation, not a verified
29 FPS guarantee, and never applies retroactively to existing game configs.

Some useful settings are global-only in Lichii (e.g. Vulkan driver pipeline
cache, asynchronous GPU emulation, asynchronous presentation). Per-game
settings cannot safely override them; this feature intentionally leaves them
unchanged.

The original user-provided capture deliberately excludes private information
and is not a backup of game saves, firmware, keys, caches or the full INI.
