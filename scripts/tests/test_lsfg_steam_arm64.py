#!/usr/bin/env python3
"""Static safety audit of one-click Steam LSFG integration."""
from pathlib import Path
root=Path(__file__).resolve().parents[2]
steam=(root/"src/lichii/configuration/lsfg4_steam.cpp").read_text()
panel=(root/"src/lichii/configuration/lsfg4_panel.cpp").read_text()
main=(root/"src/lichii/main_window.cpp").read_text()
wf=(root/".github/workflows/odin-arm64-build.yml").read_text()
assert '"lsfg-vk.dll"' in steam and '"Lossless.dll"' in steam
assert "ReadLosslessModels(" in panel
assert "source_bytes" in panel and "installed_bytes != source_bytes" in panel
assert "QLockFile lock(" in panel and "QSaveFile output(" in panel
assert "if (current.exists() && installed_status != LosslessStatus::Ok)" in panel
assert "qEnvironmentVariableIsSet(\"ENABLE_LSFG\")" in panel
assert "Auto-configure LSFG from Steam" in main
assert "if (emulation_running || boot_in_progress" in main
assert "if (!Lsfg4Panel::ConfigureFromSteam(this, &selected))" in main
assert "Settings::values.frame_gen_type.SetValue(selected)" in main
assert "-DENABLE_LSFG4=ON" in wf
assert "Lichii's built-in LSFG" in panel
print("PASS: steam model formats and guarded, explicit LSFG configuration")
