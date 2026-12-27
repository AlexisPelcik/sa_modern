# 2026-12-27: modern pad bindings by default

**Done:** the pad's defaults are modern, on foot and in vehicles (`src/Game/Modern/ModernControls.cpp`, the table in
[linux-port.md](../linux-port.md#modern-pad-layout)): L2 aims and R2 fires on foot; in a car R2 / L2 are the pedals, Cross
the handbrake, L1 turns shooting on and off, R1 shoots. `PadLayout=0` keeps the PlayStation 2's. A `sa.ini` with exactly
the old defaults is moved over once; a player's own bindings aren't touched.

The controller menu has a **Pad Layout** row (Modern, Classic, Custom), which changes the pad's bindings only: without it
a player with bindings of their own saw no change and nothing to change it with.

**Learned:**

- PC's drive-by in a car needs a look left or right first, and those looks are L2 / R2 on the virtual pad. The drive-by
  cheat's task (`CTaskSimpleGangDriveBy`) aims with the camera while the car drives, so shooting mode is that task.
- That task sets `bCanDoDriveBy` back to true when it ends, over a script's ban that came meanwhile. Shooting mode
  remembers the ban.
- Aircraft turn with the look left / right buttons, so L1 and R1 must stay those there, and Circle fires.
- A bike's rider shoots ahead without looking, so R1 fired with shooting mode off: the pad's R1 is left out there.

**Checked:** Linux x86-64, on a GPU through SDL's offscreen driver, a virtual pad and scratch user folders, with a
scratch-only test hook: on foot (8 checks), in a car (23), on a bike and a BMX (7), in a helicopter (6), and three
`sa.ini` files: the old defaults, custom bindings, `PadLayout=0` (7). All passed, and `ctest`'s 9. The menu row was cycled in
both menu styles: a player's own bindings came back exactly, the keyboard's and mouse's never changed. Not built or run on
Windows or macOS, not tried in a mission, a plane or a boat, nor with a real pad.

**Next:** the row's text in the five languages (the texts' repository), the weapon wheel on L1, and free aim without the lock-on.
