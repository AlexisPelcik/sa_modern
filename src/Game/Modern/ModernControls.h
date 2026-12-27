// The modern pad layout: this fork's default joypad bindings, and what they
// need that the PlayStation 2's layout didn't.
//
// On foot L2 aims, R2 fires, L1 and R1 change weapon. In a vehicle R2
// accelerates, L2 brakes, Cross is the handbrake, L1 turns shooting on and off
// and R1 shoots. In an aircraft L1 and R1 turn and Circle fires.
//
// R1 is bound to two actions in a vehicle, shooting and looking right, and
// that shared button is what the code here goes by (ButtonsShared), not the
// setting: with the PlayStation 2's bindings, or a player's own, every button
// does what PC has it do.
#ifndef MODERN_CONTROLS_H
#define MODERN_CONTROLS_H

#include "../Core/controllerconfig.h"

class CPed;
class CVehicle;

namespace ModernControls {

// sa.ini's PadLayout ([Controls]): 1 (the default) the modern layout, 0 the
// PlayStation 2's. It picks the defaults only
bool IsModernLayout();

// The modern layout in place of every joypad binding.
// bOtherFaceButtons: the one pad whose face buttons are numbered another way
// (CONTROLLER_SPECIAL_JOY_VENDOR_ID)
void SetPadDefaults(CControllerConfigManager &Config, bool bOtherFaceButtons);

// Once, for a sa.ini from before PadLayout: the PlayStation 2's default
// bindings become the modern ones. Any other bindings are the player's own and
// stay
void UpgradeSavedPadBindings();

// ---- Controller Setup's Pad Layout row ----

// "Modern", "Classic" (the PlayStation 2's) or "Custom", by the pad's bindings
const char *LayoutName();
// The next one, applied and saved at once: the pad's bindings only. Custom is
// the player's own bindings, there if they had any since the game started
void ChangeLayout(int Direction);

// Whether one pad button both shoots and looks right in a vehicle
bool ButtonsShared();

// For a vehicle's actions with ButtonsShared: whether Action is left out
// (looking left and right on the ground, shooting and looking behind in an
// aircraft)
bool IsDrivingActionOff(e_ControllerAction Action);

// A pad button held in a vehicle, with ButtonsShared, for each frame it's held
void DrivingButtonDown(RwInt32 Button, CControllerState &State);

// Once a frame after the buttons: the accelerator and the brake as far as their
// trigger is pulled, 0 to 255, as the PlayStation 2's pressure-sensitive
// buttons gave them. A pedal on a button without pressure stays all or nothing
void PedalPressure(CControllerState &State);

// ---- shooting mode, L1's ----

// Whether the player at the wheel should start aiming (CTaskSimpleCarDrive)
bool WantsToShootFromCar(CPed *pPed, CVehicle *pVehicle);
// Whether the fire held is the pad's R1 with shooting mode off: a bike's rider
// doesn't shoot ahead then (CVehicle::DoDriveByShootings). The keyboard and
// mouse still do
bool IsPadFireOff();
// The drive-by task was started for shooting mode
void ShootingStarted();
// Whether shooting mode's drive-by task is running: its camera starts where
// the player looks, and stays there while the vehicle stands
// (CCam::Process_AimWeapon)
bool IsShooting();
// Whether the drive-by task shooting mode started should end now
bool ShootingShouldEnd(CPed *pPed);
// The player's drive-by task ended, whatever ended it. Whether the script
// allows drive-bys now (CPlayerInfo::bCanDoDriveBy)
bool ShootingEnded();
// The player isn't driving, or has no control
void StopShooting();
// SET_PLAYER_CAN_DO_DRIVE_BY
void ScriptAllowsDriveBy(bool bAllowed);

} // namespace ModernControls

#endif
