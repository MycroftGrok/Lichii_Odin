# Odin 3 onboard gyro and first-run controller defaults

- Linux ARM64 InputPlumber `deck-uhid` only. The verified virtual
  28DE:12F0 node is read without device-level modifications.
- In addition to buttons and sticks, the process-local SDL3 virtual pad now
  exposes accelerometer and gyroscope sensors, using Steam Deck's public 0x09
  input-report offsets (24–35), units and axes.
- Sensor forwarding is off until SDL asks for motion. Empty/zero IMU reports
  are skipped and the first nonzero sensor frame is logged once.
- The first startup of a verified `ayn,odin3` + `qcom,sm8750` device may
  replace stock-generated stale controller bindings with the physical built-in
  controller, as Player 1. Existing manual choices on established profiles
  remain protected. External-first remains the preferred default when a
  separately identified external pad exists.
- Upstream Steam Input virtual-pad gyro support (#4308) handles the separate
  Steam Controller and other supported external controllers; it does not
  replace the Odin onboard sensor path.
- Motion capability changes affect routing signature, enabling an idle-time
  remap when SDL begins exposing motion.
- No firmware, fan/CPU/GPU power settings, InputPlumber config or host
  permissions are altered.

Hardware runtime testing of gyro axes and physical rotations is still needed;
only offsets, units, and SDL registration have source-level verification.
