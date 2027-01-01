#!/usr/bin/env python3
"""Source regression for the exact 2027-01-01 Odin 3 controller capture."""
from pathlib import Path
import re
root = Path(__file__).resolve().parents[2]
routing = (root / "src/lichii/controller_routing.cpp").read_text()
main = (root / "src/lichii/main_window.cpp").read_text()
folders = (root / "src/qt_common/util/path.cpp").read_text()

def items(name):
    m = re.search(
        r'static const std::array<const char\*, Settings::Native(?:Button|Analog|Motion)::Num\w+> '
        + name + r' = \{\{(.*?)\}\};',
        routing, re.S)
    assert m, "Missing " + name
    return re.findall(r'"([^"]*)"', m.group(1))

# Updated 17:32 EST capture after the earlier incorrect first mapping.
# Exact captured SDL bindings; the GUID and port are deliberately dynamic.
buttons = [
 "engine:sdl,pad:0,button:1", "engine:sdl,pad:0,button:0",
 "engine:sdl,pad:0,button:3", "engine:sdl,pad:0,button:2",
 "engine:sdl,button:7", "engine:sdl,button:8",
 "engine:sdl,pad:0,button:9", "engine:sdl,pad:0,button:10",
 "engine:sdl,threshold:0.500000,pad:0,axis:4",
 "engine:sdl,threshold:0.500000,pad:0,axis:5",
 "engine:sdl,pad:0,button:6", "engine:sdl,pad:0,button:4",
 "engine:sdl,pad:0,button:13", "engine:sdl,pad:0,button:11",
 "engine:sdl,pad:0,button:14", "engine:sdl,pad:0,button:12",
 "engine:sdl,button:9", "engine:sdl,button:10",
 "engine:sdl,pad:0,button:16", "engine:sdl,button:15",
 "engine:sdl,button:9", "engine:sdl,button:10",
]
assert len(buttons) == 22 and items("buttons") == buttons
a=items("analogs")
assert len(a)==4
assert [a[0]+a[1],a[2]+a[3]]==[
 "engine:sdl,axis_x:1,threshold:0.500000,range:0.950000,deadzone:0.150000,axis_y:0,invert_x:-",
 "engine:sdl,axis_x:3,threshold:0.500000,range:0.950000,deadzone:0.150000,invert_y:-,axis_y:2",
]
assert items("motions")==["engine:sdl,motion:0"]*2
for key in [
 'binding.Set("guid", candidate.device.Get("guid", ""))',
 'binding.Set("port", candidate.device.Get("port", 0))',
 'guid.starts_with("ff000000de280000f012")',
 'compatible.contains(QStringLiteral("ayn,odin3"))',
 'compatible.contains(QStringLiteral("qcom,sm8750"))',
 'ApplyVerifiedOdin3Bindings(index, *candidate);',
]: assert key in routing,key
manual=routing.split('if (!takeover && !last_p1.isEmpty() &&',1)[1].split(') {',1)[0]
assert "topology_unchanged" not in manual
assert "last_p1 != current_p1 || last_p2 != current_p2" in manual
# The actual SDL display label is suffixed with the pad port ("... bridge 0").
# Exact-name equality used to reject a verified bridge before any binding applied.
assert '!candidate.name.startsWith(QStringLiteral("AYN Odin3 Gamepad deck-uhid bridge"))' in routing
assert 'candidate.name != QStringLiteral("AYN Odin3 Gamepad deck-uhid bridge")' not in routing
# GetGUID() intentionally strips SDL's two-byte name CRC, unlike raw SDL logs.
assert 'guid.starts_with("ff000000de280000f012")' in routing
assert "QtCommon::Path::OpenDirectory(path, this);" in main
assert "return OpenDirectory(shader_cache_folder_path, parent);" in folders
assert "org.freedesktop.portal.OpenURI.OpenURI" in folders
assert "QDesktopServices::openUrl(url)" in folders
assert "No desktop file manager could be launched" in folders
print("PASS: corrected Odin3 bindings, manual remap protection and 3 folder openers")
