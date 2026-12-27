#include "ModernDriving.h"

#include "../Core/Pad.h"
#include "../Core/Timer.h"
#include "../Core/UserSettings.h"
#include "../Core/World.h"
#include "../Core/controllerconfig.h"
#include "../Core/player.h"
#include "../FrontEnd/Frontend.h"
#include "../Maths/Maths.h"
#include "../ModelInfo/VehicleModelInfo.h"
#include "../Peds/PlayerPed.h"
#include "../Vehicles/Vehicle.h"

#include <initializer_list>
#include <string.h>

namespace ModernDriving {

namespace {

const float PC_DEAD_ZONE = 0.3f; // of each axis by itself (CapturePad)
const float STEER_DEAD_ZONE = 0.1f;
const float OUTER_DEAD_ZONE = 0.05f; // worn sticks don't reach the edge

// How far the keys move the steering in a time step (a 50th of a second)
const float KEY_TURN_IN = 0.07f;  // held: all the way in 0.3 s
const float KEY_TURN_BACK = 0.1f; // let go, or the other way

bool Steers(CVehicle *pVehicle) {
  switch (pVehicle->GetVehicleType()) {
  case VEHICLE_TYPE_CAR:
  case VEHICLE_TYPE_MONSTERTRUCK:
  case VEHICLE_TYPE_QUADBIKE:
  case VEHICLE_TYPE_BIKE:
  case VEHICLE_TYPE_BMX:
  case VEHICLE_TYPE_BOAT:
    return true;
  default:
    return false;
  }
}

bool IsKeyDown(e_ControllerAction Action) {
  return ControlsManager.GetIsKeyboardKeyDown(
             (RsKeyCodes)ControlsManager.GetControllerKeyAssociatedWithAction(
                 Action, KEYBOARD)) ||
         ControlsManager.GetIsKeyboardKeyDown(
             (RsKeyCodes)ControlsManager.GetControllerKeyAssociatedWithAction(
                 Action, OPTIONAL_EXTRA_KEY));
}

void SetPedal(e_ControllerAction Action, int16 &Pedal) {
  const RwInt32 Button =
      ControlsManager.GetControllerKeyAssociatedWithAction(Action, JOY_STICK);
  if (Button < JOYBUTTON_ONE || Button > JOYBUTTON_SIXTEEN)
    return;
  // the low bits are the pads' own (PortPadState): DirectInput only has the
  // button's 0x80
  const int Pressure =
      ControlsManager.m_NewJoyState.rgbButtons[Button - 1] & 0x7f;
  if (Pressure != 0)
    Pedal = (int16)(Pressure * PAD_BUTTON_DOWN / 0x7f);
}

float ShapeAxis(float Value, float DeadZone) {
  const float Size = CMaths::Abs(Value);
  if (Size <= DeadZone)
    return 0.0f;
  const float Pushed =
      CMaths::Min(1.0f, (Size - DeadZone) / (1.0f - DeadZone - OUTER_DEAD_ZONE));
  return Value < 0.0f ? -Pushed : Pushed;
}

} // namespace

bool IsOn() {
  static int On = -1;
  if (On < 0) {
    char Value[8];
    On = !UserSettingsGetNamed("ModernDriving", Value, sizeof(Value)) ||
         strcmp(Value, "0") != 0;
  }
  return On == 1;
}

void PedalPressure(CControllerState &State) {
  if (!IsOn())
    return;
  // PC's test for the driving controls (AffectControllerStateOn_ButtonDown)
  CPlayerPed *pPed = FindPlayerPed();
  if (!FindPlayerVehicle() || !pPed || pPed->GetPedState() != PED_DRIVING ||
      CPad::GetPad(0)->DisablePlayerControls != 0)
    return;
  SetPedal(VEHICLE_ACCELERATE, State.ButtonCross);
  SetPedal(VEHICLE_BRAKE, State.ButtonSquare);
}

bool ShapeSticks(float &LeftX, float &LeftY, float &RightX, float &RightY) {
  if (!IsOn() || FrontEndMenuManager.m_bMenuActive)
    return false;
  CVehicle *pVehicle = FindPlayerVehicle(-1, true);
  if (!pVehicle || !Steers(pVehicle))
    return false;
  // Joypad Settings can swap the left stick's axes
  const bool bSwapped = FrontEndMenuManager.m_PrefsJoyLeftAxisInvert;
  float &Steering = bSwapped ? LeftY : LeftX;
  float &Lean = bSwapped ? LeftX : LeftY;
  Steering = ShapeAxis(Steering, STEER_DEAD_ZONE);
  for (float *pAxis : {&Lean, &RightX, &RightY}) {
    if (CMaths::Abs(*pAxis) <= PC_DEAD_ZONE)
      *pAxis = 0.0f;
  }
  return true;
}

float Steer(CVehicle *pVehicle, CPad *pPad, float OldSteer, float PCSteer) {
  // 2: the mouse steers
  if (!IsOn() || !Steers(pVehicle) || CVehicle::m_nLastControlInput == 2)
    return PCSteer;

  // a key let go comes back as the keys do too, unless the stick takes over
  static bool bKeys = false;
  const float Target = -pPad->GetSteeringLeftRight() / PAD_STICK_RANGE;
  if (IsKeyDown(VEHICLE_STEER_LEFT) || IsKeyDown(VEHICLE_STEER_RIGHT))
    bKeys = true;
  else if (Target != 0.0f || OldSteer == 0.0f)
    bKeys = false;
  if (!bKeys)
    return PCSteer;

  const bool bTurnsIn =
      OldSteer * Target >= 0.0f && CMaths::Abs(Target) > CMaths::Abs(OldSteer);
  const float Most =
      (bTurnsIn ? KEY_TURN_IN : KEY_TURN_BACK) * CTimer::GetTimeStep();
  return OldSteer + CMaths::Max(-Most, CMaths::Min(Most, Target - OldSteer));
}

} // namespace ModernDriving
