# 2026-12-27: progressive triggers and finer steering

**Done:** R2 and L2 drive the pedals as far as they're pulled, the stick steers from 0.1 of its way, and the steering keys
ease in (`src/Game/Modern/ModernDriving.cpp`, `ModernDriving=0` for PC's). What they do and the measured speeds are in
[linux-port.md](../linux-port.md#modern-driving).

**Learned:**

- The vehicles' code takes a pedal from 0 to 255 everywhere. Three places made it all or nothing: `pads_sdl2.cpp` (a button
  past 0.3), `ControllerConfig.cpp` and `CPad::ReconcileTwoControllersInput` (255 whatever the state had).
- PC already turns a car's wheels less at speed, by the tyres' grip, except in a slide or with the handbrake: at 45 m/s a
  Sultan's full lock is 4 degrees of 30.

**Decided:** no speed limit of our own on the steering. One was tried: it doubled PC's, and a Linerunner at 42 m/s turned 16%
slower. The stick's smoothing stays PC's too.

**Checked:** Linux x86-64, a virtual pad and keyboard, scratch user folders, with the setting on and off: speed at eight
trigger positions, braking at three, reversing, a burnout, key and trigger together, a car, truck, bike, BMX, quad, monster
truck, boat, helicopter and plane, the Classic layout, aiming and firing on foot. `ctest` passes. Not built on Windows or
macOS, not tried with a real pad, in a mission, with mouse steering or at other frame rates than 30.

**Next:** a real pad, the races and the schools, then a better handbrake.
