# TODO - encoder_stepper_ir Project

## High Priority

- [x] Implement JSON persistence for limits (`limits.json` generation after `--limits`)
- [x] Add continuous motor mode (`--continuous` flag with instant direction reversal)
- [x] Fix motor step timing (remove `usleep(50000)` pause between reversals)
- [ ] Add `--fill` argument support in `main.cpp` (already implemented in code, verify)
- [ ] Verify OLED display functionality on real Raspberry Pi hardware

## Medium Priority

- [ ] Implement left/right limit detection with separate JSON fields (`limite_izq`, `limite_der`)
- [ ] Add microstepping support (MS1/MS2 control, A4988 modes 1/2/1/4/1/8/1/16/1/32)
- [ ] Add OLED contrast and inversion controls via command line arguments
- [ ] Implement `runnosudo` Makefile target for `--version` without sudo
- [ ] Add build configuration for ARM64/cross-compilation verification

## Low Priority

- [ ] Add Doxygen documentation for all source files
- [ ] Create unit tests for motor control functions
- [ ] Add LED indicator support for motor status
- [ ] Implement EEPROM persistence for configuration across runs
- [ ] Add web interface for remote control (Bluetooth/WiFi)
- [ ] Create tutorial videos for setup and operation

## Documentation

- [ ] Update `LEARNINGS.md` with new versioning rules if version scheme changes
- [ ] Add hardware revision history to `HARDWARE.md`
- [ ] Update `WORKFLOW.md` with new commit message conventions
- [ ] Transcribe `SKILLS.md` updates for new features

## Testing

- [ ] Test `./bin.App --limits` on real Raspberry Pi with IR sensor
- [ ] Test `./bin.App --continuous` on real hardware (no OLED permission issues)
- [ ] Verify `limits.json` format compatibility across runs
- [ ] Stress test continuous mode for 10+ minutes without errors