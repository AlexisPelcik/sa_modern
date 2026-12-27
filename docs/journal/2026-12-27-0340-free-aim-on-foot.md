# 2026-12-27: free aim on foot with the pad

**Done:** in the Joypad configuration a gun on foot no longer locks on, and the aim starts where the player looks
(`src/Game/Modern/FreeAim.cpp`; `FreeAim=0` in `[Controls]` for PC's lock-on). The pad goes the way PC's mouse does. Fists,
melee weapons, the spray can and the two player game keep the lock-on.

**Learned:**

- Without a target, L1 and R1 (PC's L2 and R2) lock on again while aiming, so leaving out the first search isn't enough.
- The lock-on also made peds react to the gun, chose who to recruit, and answered the scripts' `IS_PLAYER_TARGETTING_*`.
  The ped under the crosshair does that now. `_ANYTHING` and `_OBJECT` never counted the mouse's aim on PC; they do now.
- `CCam::Init` resets `Front` but keeps `Alpha` and `Beta`: to keep the view, the aim camera only has to leave them alone.
- The country rifle, the minigun and the flamethrower never locked on, but their view jumped to CJ's heading as well.
- PC's mouse finds a ped behind a wall. The pad's crosshair doesn't.

**Decided:** no marker over the ped aimed at, with the mouse as well. A head shot always kills in free aim, as PC has it.

**Checked:** Linux x86-64, a virtual pad and scratch user folders: the view when aiming starts (before, up to 171 degrees
off; now 0.6) and ends, L2, L1 and R1 beside a ped, hits and reactions with nine guns, a targetable object, recruiting, a
ped behind a wall, the setting off, the mouse, and the earlier scenarios on foot. `ctest` passes. Not built on Windows or
macOS, not tried in a mission, with a real pad, or moving and crouching while aiming.

**Next:** a light aim assist, hit and kill marks, a weaker melee lock-on, and the before and after video.
