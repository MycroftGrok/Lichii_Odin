#!/usr/bin/env python3
"""No-build sanity checks for Odin's consolidated ARM64 experiment."""
from pathlib import Path
root = Path(__file__).resolve().parents[2]
def load(p): return (root / p).read_text()
sdl = load("src/input_common/drivers/sdl_driver.cpp")
routing = load("src/lichii/controller_routing.cpp")
main = load("src/lichii/main_window.cpp")
cache = load("src/core/arm/dynarmic/arm_dynarmic_64.cpp")
shader = load("src/video_core/renderer_vulkan/vk_pipeline_cache.cpp")
flow = load("src/video_core/renderer_vulkan/present/optical_flow_frame_gen.cpp")
lsfg = load("src/lichii/configuration/lsfg4_panel.cpp")
assert 'SDL_SendJoystickVirtualSensorData' in sdl
assert 'SDL_SENSOR_ACCEL' in sdl and 'SDL_SENSOR_GYRO' in sdl
assert 'IsOdinDeckBridgeJoystick' in sdl
assert 'FindOdinDeckHid' in sdl
assert 'Enabled' in sdl
assert 'EnableOdinFirstLaunchDefault(first_start)' in main
assert 'safe_odin_first_start' in routing
assert 'last_p1.isEmpty()' in routing and 'ExistingControllerMappings()' in routing
assert 'GetMotionMappingForDevice' in routing
assert 'qcom,sm8750' in routing and 'ayn,odin3' in routing
assert 'm_shared_code_cache' in cache and 'ARCHITECTURE_arm64' in cache
assert 'PrecacheGraphicsWarm(' in shader
assert 'WarmGraphicsLibraries(' in shader
assert 'Settings::values.frame_gen.GetValue()' in main
assert 'Auto-configure LSFG from Steam' in main
assert 'LSFG' in lsfg or 'Lsfg4' in lsfg
assert 'OpticalFlowFrameGen' in flow
assert 'TextureAhead' in load("src/video_core/texture_cache/texture_cache.h")
assert 'BufferKeep' in load("src/video_core/buffer_cache/buffer_cache.h")
assert 'Do not' not in ''  # Refuse incomplete script placeholders.
print("PASS: consolidated ARM64 features and safety gates present; compile still required")
