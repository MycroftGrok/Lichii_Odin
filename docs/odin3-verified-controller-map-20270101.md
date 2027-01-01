# Odin 3 corrected controller map (captured 2027-01-01)

The corrected controls were exported from the installed official ARM64 release,
new input configuration SHA256 `763c19d0a903231c0f0b85460ca00dedec42bfe97bd291be1a68c00af814de36`.
This is the **17:32:27 EST** recapture, superseding the earlier incorrect
14:42 mapping. The older capture MUST NOT be used as a default.
Only the verified AYN Odin3 SM8750 virtual deck-UHID controller (28DE:12F0)
receives this initial auto-assigned mapping; other controllers and user-created
profiles remain untouched.

| Input | Verified mapping |
| --- | --- |
| A/B/X/Y | SDL buttons **1/0/3/2** |
| L-stick/R-stick click | buttons 7/8 |
| L/R | SDL **buttons 9/10** |
| ZL/ZR | SDL **axes 4/5**, threshold 0.5 |
| Plus/Minus | buttons 6/4 |
| D-left/up/right/down | 13/11/14/12 |
| Home/Screenshot | 16/15 |
| SL/SR (both sides) | buttons 9/10 |
| Left stick | X=1, Y=0, invert X, deadzone .15, range .95 |
| Right stick | X=3, Y=2, invert Y, deadzone .15, range .95 |
| Gyro (both slots) | SDL motion=0 |

The runtime GUID and port are substituted from the detected verified device.
Existing manual changes are protected even during hotplug.

All three **Open Folder** actions now use a shared Qt/host-XDG-portal opener.
No saves, ROMs, game data or system configuration are modified.

**Not yet verified:** new ARM64 build and host KDE file-manager opening.
Those must pass before updating the published stable release.

## Runtime verification status

The previous PR #9 temporary build was reported to ignore controls in Mario Kart 8,
then crash when the game closed. That test predates this corrected controller
capture. The new source/defaults have not yet passed real-world startup,
manual-mapping preservation, or game-close tests. Do not merge or replace the
published stable release until both the input regression and crash are resolved.

## 2027-01-01 crash-diagnostic correction

The official 861 runtime log shows the deck-uhid bridge's *raw SDL* GUID
`ff00f4c7de280000f012000000007601`, but the driver's `GetGUID()`
normalizes away the two-byte name checksum. The normalized input GUID
`ff000000de280000f012000000007601` agrees with the saved mapping.
This is not a saved GUID mismatch.

The SDL device's display label includes its port suffix:
`AYN Odin3 Gamepad deck-uhid bridge 0`. The prior exact-name test in
`IsVerifiedOdin3DeckBridge` would have failed; accept the verified bridge
name plus its per-device suffix. Still require verified device-tree identity,
built-in SDL provenance and normalized VID/PID GUID.

The uploaded crash diagnostic contains a successful frontend shutdown,
no systemd coredump, repeated emulation ForceStop after waiting during game
stops, NVMap unpin imbalance and abandoned buffer-queue warnings. These
warnings and the Friend empty-notification queue log storm are **not**
confirmed fatal crashes. PR #9 remains blocked pending actual crash backtrace
and verified controller and folder tests on the handheld.
