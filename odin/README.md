# Lichii Odin (ARM64, experimental)

Base: official `zortos293/Lichii` tag `build-817` at commit
`c5b7649b02f62e48fe69edc5955a9fc3ebcc54d1`.

This branch ports the **unmerged** PR #1903 host-visible mapped GPU readback
technique to the build-817 architecture. It is **off by default** and activates
only when `EDEN_NX2_ODIN_PR1903=1` on an integrated non-MoltenVK Vulkan GPU.
Do not conflate a successful compile with better frame rates or correctness.

The native uniform-bank hashing technique from PR #1902 is already present in
build 817: do **not** duplicate it. Old HMMA customizations and the Odin SDL
bridge are not yet migrated. Keep `EDEN_NX2_IMAGE_POOL=0` for initial tests to
avoid previously observed artifacting on Adreno 830.

On the Odin 3 Ultra, use the system's Fedora `lichii-debug` toolbox to build.
Do not overwrite official releases or working older custom binaries. Inspect
CPU/GPU thermal sensors: previous builds exceeded 100C under game workloads.

Other-fork review: Guarana mapped reads have similar intent on Intel Arc;
Eglantine's ScarletNX backend is an experimental, major future port;
Fritchii is OoT-focused but older; CheezyEmu focuses on AMD desktop GPUs.
No other-fork code has yet been imported into this branch.
