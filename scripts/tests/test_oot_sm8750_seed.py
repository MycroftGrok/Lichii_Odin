#!/usr/bin/env python3
"""Static safety check for hardware-scoped Ocarina first-run recommendation."""
import pathlib
import re

root = pathlib.Path(__file__).resolve().parents[2]
cpp = (root / "src/lichii/handheld_profiles.cpp").read_text()
header = (root / "src/lichii/handheld_profiles.h").read_text()
main = (root / "src/lichii/main_window.cpp").read_text()
assert "MaybeSeedOcarinaSm8750" in header and "MaybeSeedOcarinaSm8750" in main
assert '"/proc/device-tree/compatible"' in cpp
assert '"qcom,sm8750"' in cpp
assert '"0400486024DEC000.ini"' in cpp
assert "QIODevice::WriteOnly | QIODevice::NewOnly" in cpp
assert "if (file_info.exists() || file_info.isSymLink())" in cpp
assert 'RamGigabytes() >= 14.0' in cpp
required = {
    "cpu_backend": "0",
    "memory_layout_mode": "4",
    "sync_core_speed": "true",
    "backend": "1",
    "resolution_setup": "2",
    "scaling_filter": "13",
    "oot_anti_aliasing": "1",
    "frame_gen": "true",
    "gpu_accuracy": "0",
    "native_async_draws": "0",
}
for key,value in required.items():
    assert re.search(r'\{"(?:Cpu|Core|System|Renderer)", "'+re.escape(key)+'", "'+value+'"', cpp), key
print("PASS: hardware matching, first-run isolation and captured Ocarina choices")
