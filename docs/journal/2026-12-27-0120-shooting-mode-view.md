# 2026-12-27: shooting mode keeps the player's view

**Done:** turning shooting mode on or off no longer turns the camera to the car's heading (`Core/Camera.cpp`,
`Process_AimWeapon`, `Process_FollowCar_SA` and `StartTransition`; [linux-port.md](../linux-port.md#modern-pad-layout)).

**Learned:**

- `Process_AimWeapon` starts a drive-by with its idle count at 60 s, past its 5 s limit, so the aim turned back to the car
  at once, about 55 degrees in the first half second. Without the mouse's camera it also starts at the car's heading.
- `CCam::Init` sets `gLastCamMode` to -1, so the car camera can't tell from it which camera came before: `StartTransition`
  notes it.

**Checked:** Linux x86-64 with a virtual pad and scratch user folders, in Mouse + Keys and Joypad configuration, in a car
and on a bike. Before, a view 137 degrees off the car went to 82 within half a second, and to 0 on turning the mode off.
Now it stays within half a degree going on and 3 degrees while the camera moves back going off. Parked, the aim stays put
for 6 s; driving, it comes back behind the car in about 5 s. With the stick held through the switch the turn goes on
smoothly. The earlier scenarios on foot, in a car, on a bike, in a helicopter and with the PlayStation 2's layout pass, as
does `ctest`. Not built on Windows or macOS.
