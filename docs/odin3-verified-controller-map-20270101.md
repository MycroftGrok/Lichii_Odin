# Odin 3 corrected controller map (captured 2027-01-01)

The corrected controls were exported from the installed official ARM64 release,
input configuration SHA256 `cb381babab17292f51fcbe734bc6ec3f18d8aa9359802fa299ed890a4afdac6d`.
Only the verified AYN Odin3 SM8750 virtual deck-UHID controller (28DE:12F0)
receives this initial auto-assigned mapping; other controllers and user-created
profiles remain untouched.

| Input | Verified mapping |
| --- | --- |
| A/B/X/Y | SDL buttons 0/1/2/3 |
| L-stick/R-stick click | buttons 7/8 |
| L/R | axes 4/5, threshold 0.5 |
| ZL/ZR | buttons 9/10 |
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
