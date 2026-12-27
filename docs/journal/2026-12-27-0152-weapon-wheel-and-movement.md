# 2026-12-27: weapon wheel and modern movement on foot

**Done:** the previous-weapon control held on foot opens a weapon wheel (`src/Game/Modern/WeaponWheel.cpp`), and movement on
foot answers quicker, with the sprint held instead of tapped (`src/Game/Modern/ModernMovement.cpp`). What they do, the
settings and the measured times are in [linux-port.md](../linux-port.md#weapon-wheel).

**Learned:**

- In the Mouse + Keys configuration PC's camera on foot ignores the right stick altogether; the pad only turned it in the
  Joypad configuration.
- CapturePad puts Joypad Settings' inversions in the pad's state, so anything on the screen that reads the stick has to
  undo them. The first wheel didn't: with the right stick's Y inverted, up picked the bottom weapon. The player found it;
  the tests had only run without inversions.
- The slide after a sprint is `ANIM_STD_RUNSTOP1` and `2`, played with the turn rate at 0.
- A lock-on and the goggles both ban a weapon change with `m_bDontAllowWeaponChange`; only the goggles have a primary task.
- The test pad's `mouse` command moves the menu's pointer, not the mouse in play.

**Decided:** both on by default, as the bindings are, and so is the wheel's slow motion (the user's choice), outside missions. The camera's
up and down stay as PC has them, since the menu can invert them.

**Checked:** Linux x86-64, a virtual pad, keyboard and mouse, scratch user folders: the wheel (every slot, taps, bans,
aiming, a lock-on, a fight, a car, slow motion, four sets of inversions), movement before and after, swimming, and the
earlier scenarios on foot, in a car, on a bike and in a helicopter. With both settings at 0 the movement measured the same
as before. `ctest` passes, and the changed units build with the port's warnings as errors. Not built on Windows or macOS,
not run through clang-tidy, not tried in a mission, the gym or the dance, nor on a widescreen display.

**Next:** missions and minigames, playing it with a real pad, then free aim on foot.
