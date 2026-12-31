# Steam Lossless Scaling integration — Odin ARM64 staging

The integrated Odin build enables the optional upstream LSFG 4.0 renderer on ARM64
and adds **Steam → Config → Auto-configure LSFG from Steam…**.

Selecting the menu action (not launching a game) triggers automatic discovery:
- Native and Flatpak Steam roots, additional libraries in libraryfolders.vdf.
- Either `lsfg-vk.dll` (Steam Linux lsfg-vk branch) or `Lossless.dll`.
- Validate model resources using the exact in-tree `ReadLosslessModels` parser.
- Prefer LSFG 4.0 where supported and HDR is off; fall back to LSFG 3.1 when compatible.
- Import a verified model into Lichii's own user data directory under a lock.
- Never replace existing user models, launch scripts, game profiles, firmware,
  ROMs, Steam data, native FPS settings, CPU/GPU clocks or fan controls.
- Only **after** success, persist the chosen generator and enable frame generation.
- Refuse to enable Lichii's generator when an external Vulkan lsfg-vk layer has
  been explicitly requested, avoiding stacked frame generation.
- If the Steam model is absent or incompatible, display the actual blocker.
- Keep user's native **29 FPS on build 861** baseline separate from LSFG
  generated frames; no 58 FPS promise until confirmed on Adreno 830.

**License:** No proprietary Steam model is included in this repository.
The model must come from the user's own Steam installation, app 993090.
No system-wide Vulkan layer installation or patching is performed.

**Status:** GitHub ARM64 experimental build compiled successfully; on Odin 3 Ultra,
user confirmed Steam import working and **29 native FPS + 29 generated FPS**
during Ocarina gameplay. Long-term thermal and motion artifact testing remains.
This integration is built into subsequent Full Integration artifacts, not the
original known-good 861 binary already installed.
