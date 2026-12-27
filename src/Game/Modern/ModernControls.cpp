#include "ModernControls.h"

#include "../Core/Pad.h"
#include "../Core/Timer.h"
#include "../Core/UserSettings.h"
#include "../Core/World.h"
#include "../Core/player.h"
#include "../ModelInfo/VehicleModelInfo.h"
#include "../Peds/PlayerPed.h"
#include "../Vehicles/Vehicle.h"
#include "../Weapons/Weapon.h"
#include "../win/win.h"

#include "../../../port/linux/platform/portlog.h"

#include <string.h>

namespace ModernControls {

namespace {

struct Binding {
  e_ControllerAction Action;
  eJOY_BUTTONS Button;
};

// the buttons as InitDefaultControlConfigJoyPad numbers them: 1 circle, 2
// cross, 3 square, 4 triangle, 5 L2, 6 R2, 7 L1, 8 R1, 9 select, 10 L3, 11 R3,
// 12 start, 13-16 the d-pad's up, right, down and left
const Binding ModernBindings[] = {
    // on foot. PED_ANSWER_PHONE also shows the stats and swaps a weapon on the
    // ground: it can't be L1, as it's PC's L1, which fires while aiming
    {PED_LOCK_TARGET, JOYBUTTON_FIVE},
    {PED_FIREWEAPON, JOYBUTTON_SIX},
    {PED_CYCLE_WEAPON_LEFT, JOYBUTTON_SEVEN},
    {PED_CYCLE_WEAPON_RIGHT, JOYBUTTON_EIGHT},
    {PED_ANSWER_PHONE, JOYBUTTON_ONE},
    {PED_SPRINT, JOYBUTTON_TWO},
    {PED_JUMPING, JOYBUTTON_THREE},
    {PED_SNIPER_ZOOM_IN, JOYBUTTON_THREE},
    {PED_SNIPER_ZOOM_OUT, JOYBUTTON_TWO},
    {PED_DUCK, JOYBUTTON_TEN},
    {PED_LOOKBEHIND, JOYBUTTON_ELEVEN},
    {GROUP_CONTROL_FWD, JOYBUTTON_THIRTEEN},
    {GROUP_CONTROL_BWD, JOYBUTTON_FIFTHTEEN},
    // in a vehicle
    {VEHICLE_ACCELERATE, JOYBUTTON_SIX},
    {VEHICLE_BRAKE, JOYBUTTON_FIVE},
    {VEHICLE_HANDBRAKE, JOYBUTTON_TWO},
    {VEHICLE_FIREWEAPON, JOYBUTTON_EIGHT},
    {VEHICLE_FIREWEAPON_ALT, JOYBUTTON_THREE},
    {VEHICLE_LOOKLEFT, JOYBUTTON_SEVEN},
    {VEHICLE_LOOKRIGHT, JOYBUTTON_EIGHT},
    {VEHICLE_LOOKBEHIND, JOYBUTTON_ONE},
    {VEHICLE_HORN, JOYBUTTON_TEN},
    {TOGGLE_SUBMISSIONS, JOYBUTTON_ELEVEN},
    {VEHICLE_RADIO_STATION_UP, JOYBUTTON_THIRTEEN},
    {VEHICLE_RADIO_STATION_DOWN, JOYBUTTON_FIFTHTEEN},
    // both
    {VEHICLE_ENTER_EXIT, JOYBUTTON_FOUR},
    {CAMERA_CHANGE_VIEW_ALL_SITUATIONS, JOYBUTTON_NINE},
    {CONVERSATION_YES, JOYBUTTON_FOURTEEN},
    {CONVERSATION_NO, JOYBUTTON_SIXTEEN},
};

// InitDefaultControlConfigJoyPad's own, which UpgradeSavedPadBindings looks for
const Binding PS2Bindings[] = {
    {PED_LOCK_TARGET, JOYBUTTON_EIGHT},
    {PED_FIREWEAPON, JOYBUTTON_ONE},
    {PED_FIREWEAPON_ALT, JOYBUTTON_SEVEN},
    {PED_CYCLE_WEAPON_LEFT, JOYBUTTON_FIVE},
    {PED_CYCLE_WEAPON_RIGHT, JOYBUTTON_SIX},
    {PED_ANSWER_PHONE, JOYBUTTON_SEVEN},
    {PED_SPRINT, JOYBUTTON_TWO},
    {PED_JUMPING, JOYBUTTON_THREE},
    {PED_SNIPER_ZOOM_IN, JOYBUTTON_THREE},
    {PED_SNIPER_ZOOM_OUT, JOYBUTTON_TWO},
    {PED_DUCK, JOYBUTTON_TEN},
    {PED_LOOKBEHIND, JOYBUTTON_ELEVEN},
    {GROUP_CONTROL_FWD, JOYBUTTON_THIRTEEN},
    {GROUP_CONTROL_BWD, JOYBUTTON_FIFTHTEEN},
    {VEHICLE_ACCELERATE, JOYBUTTON_TWO},
    {VEHICLE_BRAKE, JOYBUTTON_THREE},
    {VEHICLE_HANDBRAKE, JOYBUTTON_EIGHT},
    {VEHICLE_FIREWEAPON, JOYBUTTON_ONE},
    {VEHICLE_FIREWEAPON_ALT, JOYBUTTON_SEVEN},
    {VEHICLE_LOOKLEFT, JOYBUTTON_FIVE},
    {VEHICLE_LOOKRIGHT, JOYBUTTON_SIX},
    {VEHICLE_HORN, JOYBUTTON_TEN},
    {TOGGLE_SUBMISSIONS, JOYBUTTON_ELEVEN},
    {VEHICLE_RADIO_STATION_UP, JOYBUTTON_THIRTEEN},
    {VEHICLE_RADIO_STATION_DOWN, JOYBUTTON_FIFTHTEEN},
    {VEHICLE_ENTER_EXIT, JOYBUTTON_FOUR},
    {CAMERA_CHANGE_VIEW_ALL_SITUATIONS, JOYBUTTON_NINE},
    {CONVERSATION_YES, JOYBUTTON_FOURTEEN},
    {CONVERSATION_NO, JOYBUTTON_SIXTEEN},
};

// the face buttons of the pad numbered another way: 1 triangle, 2 circle, 3
// cross, 4 square
eJOY_BUTTONS OtherFaceButton(eJOY_BUTTONS Button) {
  switch (Button) {
  case JOYBUTTON_ONE:
    return JOYBUTTON_TWO;
  case JOYBUTTON_TWO:
    return JOYBUTTON_THREE;
  case JOYBUTTON_THREE:
    return JOYBUTTON_FOUR;
  case JOYBUTTON_FOUR:
    return JOYBUTTON_ONE;
  default:
    return Button;
  }
}

RwInt32 PadButton(e_ControllerAction Action) {
  return ControlsManager.GetControllerKeyAssociatedWithAction(Action,
                                                              JOY_STICK);
}

// whether the pad plugged in is the one numbered another way
bool HasOtherFaceButtons() {
  return AllValidWinJoys.JoyStickNum[0].wVendorID ==
             CONTROLLER_SPECIAL_JOY_VENDOR_ID &&
         AllValidWinJoys.JoyStickNum[0].wProductID ==
             CONTROLLER_SPECIAL_JOY_PRODUCT_ID;
}

template <int Count>
bool HasBindings(const Binding (&Bindings)[Count], bool bOtherFaceButtons) {
  for (int Action = 0; Action < NUM_OF_CONTROLLER_ACTIONS; Action++) {
    RwInt32 Expected = NO_JOYBUTTONS;
    for (const Binding &Bound : Bindings) {
      if (Bound.Action == Action)
        Expected =
            bOtherFaceButtons ? OtherFaceButton(Bound.Button) : Bound.Button;
    }
    if (PadButton((e_ControllerAction)Action) != Expected)
      return false;
  }
  return true;
}

template <int Count>
void SetBindings(CControllerConfigManager &Config,
                 const Binding (&Bindings)[Count], bool bOtherFaceButtons) {
  for (int Action = 0; Action < NUM_OF_CONTROLLER_ACTIONS; Action++)
    Config.ClearSettingsAssociatedWithAction((e_ControllerAction)Action,
                                             JOY_STICK);
  for (const Binding &Bound : Bindings)
    Config.SetControllerKeyAssociatedWithAction(
        Bound.Action,
        bOtherFaceButtons ? OtherFaceButton(Bound.Button) : Bound.Button,
        JOY_STICK);
}

enum eLayout { LAYOUT_MODERN, LAYOUT_CLASSIC, LAYOUT_CUSTOM, NUM_LAYOUTS };

eLayout CurrentLayout() {
  if (HasBindings(ModernBindings, HasOtherFaceButtons()))
    return LAYOUT_MODERN;
  if (HasBindings(PS2Bindings, HasOtherFaceButtons()))
    return LAYOUT_CLASSIC;
  return LAYOUT_CUSTOM;
}

// the player's own bindings, for the Pad Layout row to go back to
CControllerConfig CustomBindings[NUM_OF_CONTROLLER_ACTIONS];
bool bHasCustomBindings = false;

// the player's vehicle, or the one they fly by remote control
bool InAircraft() {
  CVehicle *pVehicle = FindPlayerVehicle(-1, true);
  return pVehicle && (pVehicle->GetVehicleType() == VEHICLE_TYPE_HELI ||
                      pVehicle->GetVehicleType() == VEHICLE_TYPE_PLANE);
}

bool HasSmgAmmo(CPed *pPed) {
  const CWeapon &Smg = pPed->m_WeaponSlots[WEAPONSLOT_TYPE_SMG];
  return Smg.m_eWeaponType != WEAPONTYPE_UNARMED && Smg.m_nAmmoTotal > 0;
}

// PC's test for the driving controls (AffectControllerStateOn_ButtonDown)
bool IsDriving() {
  CPlayerPed *pPed = FindPlayerPed();
  return FindPlayerVehicle() && pPed && pPed->GetPedState() == PED_DRIVING &&
         CPad::GetPad(0)->DisablePlayerControls == 0;
}

void SetPedal(e_ControllerAction Action, int16 &Pedal) {
  const RwInt32 Button = PadButton(Action);
  if (Button < JOYBUTTON_ONE || Button > JOYBUTTON_SIXTEEN)
    return;
  // the low bits are the pads' own (PortPadState): DirectInput only has the
  // button's 0x80
  const int Pressure =
      ControlsManager.m_NewJoyState.rgbButtons[Button - 1] & 0x7f;
  if (Pressure != 0)
    Pedal = (int16)(Pressure * PAD_BUTTON_DOWN / 0x7f);
}

bool bShooting = false;      // L1 turned shooting mode on
bool bTaskIsOurs = false;    // and started the drive-by task that's running
bool bScriptForbids = false; // SET_PLAYER_CAN_DO_DRIVE_BY 0 came meanwhile
UInt32 LastToggleFrame = 0;  // the last frame the toggle was held
UInt32 LastFireFrame = 0;    // and the pad's fire button

} // namespace

bool IsModernLayout() {
  char Value[8];
  return !UserSettingsGetNamed("PadLayout", Value, sizeof(Value)) ||
         strcmp(Value, "0") != 0;
}

void SetPadDefaults(CControllerConfigManager &Config, bool bOtherFaceButtons) {
  SetBindings(Config, ModernBindings, bOtherFaceButtons);
}

void UpgradeSavedPadBindings() {
  if (UserSettings().Has("Controls", "PadLayout"))
    return;
  UserSettingsSetNamed("PadLayout", "1");
  if (HasBindings(PS2Bindings, false)) {
    SetPadDefaults(ControlsManager, false);
    WriteBindingsToUserSettings();
    UserSettingsSave();
    PortLogInfo("pads: sa.ini's PlayStation 2 layout is now the modern one\n");
  }
}

const char *LayoutName() {
  switch (CurrentLayout()) {
  case LAYOUT_MODERN:
    return "Modern";
  case LAYOUT_CLASSIC:
    return "Classic";
  default:
    return "Custom";
  }
}

void ChangeLayout(int Direction) {
  const eLayout Old = CurrentLayout();
  if (Old == LAYOUT_CUSTOM) {
    for (int Action = 0; Action < NUM_OF_CONTROLLER_ACTIONS; Action++)
      CustomBindings[Action] =
          ControlsManager.ConfigurationForAction[Action][JOY_STICK];
    bHasCustomBindings = true;
  }
  const int Count = bHasCustomBindings ? NUM_LAYOUTS : LAYOUT_CUSTOM;
  const int New = (Old + (Direction < 0 ? Count - 1 : 1)) % Count;
  if (New == LAYOUT_MODERN)
    SetBindings(ControlsManager, ModernBindings, HasOtherFaceButtons());
  else if (New == LAYOUT_CLASSIC)
    SetBindings(ControlsManager, PS2Bindings, HasOtherFaceButtons());
  else {
    for (int Action = 0; Action < NUM_OF_CONTROLLER_ACTIONS; Action++)
      ControlsManager.ConfigurationForAction[Action][JOY_STICK] =
          CustomBindings[Action];
  }
  bShooting = false;
  // what Restore Defaults gives; one's own bindings leave it as it was
  if (New != LAYOUT_CUSTOM)
    UserSettingsSetNamed("PadLayout", New == LAYOUT_MODERN ? "1" : "0");
  WriteBindingsToUserSettings();
  UserSettingsSave();
}

bool ButtonsShared() {
  return PadButton(VEHICLE_LOOKRIGHT) != NO_JOYBUTTONS &&
         PadButton(VEHICLE_LOOKRIGHT) == PadButton(VEHICLE_FIREWEAPON);
}

bool IsDrivingActionOff(e_ControllerAction Action) {
  if (InAircraft())
    return Action == VEHICLE_FIREWEAPON || Action == VEHICLE_LOOKBEHIND;
  return Action == VEHICLE_LOOKLEFT || Action == VEHICLE_LOOKRIGHT;
}

void DrivingButtonDown(RwInt32 Button, CControllerState &State) {
  if (InAircraft()) {
    if (Button == PadButton(VEHICLE_LOOKBEHIND))
      State.ButtonCircle = PAD_BUTTON_DOWN;
    return;
  }
  if (Button == PadButton(VEHICLE_FIREWEAPON))
    LastFireFrame = CTimer::m_FrameCounter;
  if (Button != PadButton(VEHICLE_LOOKLEFT))
    return;
  // held since the last frame: not a new press
  if (CTimer::m_FrameCounter - LastToggleFrame > 1)
    bShooting = !bShooting;
  LastToggleFrame = CTimer::m_FrameCounter;
}

void PedalPressure(CControllerState &State) {
  if (!IsDriving())
    return;
  SetPedal(VEHICLE_ACCELERATE, State.ButtonCross);
  SetPedal(VEHICLE_BRAKE, State.ButtonSquare);
}

bool WantsToShootFromCar(CPed *pPed, CVehicle *pVehicle) {
  if (!bShooting)
    return false;
  // nothing to shoot with, or not from here: L1 has to be pressed again
  if (!((CPlayerPed *)pPed)->GetPlayerInfoForThisPlayerPed()->bCanDoDriveBy ||
      !HasSmgAmmo(pPed) || !pVehicle->CanPedLeanOut(pPed)) {
    bShooting = false;
    return false;
  }
  return true;
}

bool IsPadFireOff() {
  return !bShooting && LastFireFrame != 0 &&
         CTimer::m_FrameCounter - LastFireFrame <= 1;
}

void ShootingStarted() {
  bTaskIsOurs = true;
  bScriptForbids = false;
}

bool IsShooting() { return bTaskIsOurs; }

bool ShootingShouldEnd(CPed *pPed) {
  if (!bTaskIsOurs)
    return false;
  return !bShooting || bScriptForbids || !HasSmgAmmo(pPed) ||
         ((CPlayerPed *)pPed)->GetPadFromPlayer()->DisablePlayerControls != 0;
}

bool ShootingEnded() {
  bool bAllowed = !(bTaskIsOurs && bScriptForbids);
  bShooting = false;
  bTaskIsOurs = false;
  bScriptForbids = false;
  return bAllowed;
}

void StopShooting() { bShooting = false; }

void ScriptAllowsDriveBy(bool bAllowed) { bScriptForbids = !bAllowed; }

} // namespace ModernControls
