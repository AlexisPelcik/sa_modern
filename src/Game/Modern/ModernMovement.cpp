#include "ModernMovement.h"
#include "ModernDriving.h"

#include "../Core/Camera.h"
#include "../Core/Pad.h"
#include "../Core/Timer.h"
#include "../Core/UserSettings.h"
#include "../Core/World.h"
#include "../Core/player.h"
#include "../Maths/Maths.h"

#include <math.h>
#include <string.h>

namespace ModernMovement {

namespace {

const float PC_DEAD_ZONE = 0.3f; // of each axis by itself (CapturePad)
const float LEFT_DEAD_ZONE = 0.2f;
const float RIGHT_DEAD_ZONE = 0.15f;
const float OUTER_DEAD_ZONE = 0.05f; // worn sticks don't reach the edge

const float MOVE_BLEND_ACCEL_MULT = 2.0f;
const float TURN_RATE_MULT = 1.5f;
const float START_WALK_SPEED = 1.8f; // at a full push
const float STOP_BLEND_DELTA = 6.0f;
const float HELD_SPRINT_COUNTER = 7.8f;

// CCam::Process_FollowPed_SA's turn at a full push in the Joypad configuration,
// in radians a time step at an 80 degree view
const float STICK_TURN_BETA = 0.0574f;
const float STICK_TURN_ALPHA = 0.0344f;

CPlayerPed *pMovingPed = nullptr;
UInt32 MovingFrame = 0;

void ShapeStick(float &X, float &Y, float DeadZone) {
  const float Size = sqrtf(X * X + Y * Y);
  if (Size <= DeadZone) {
    X = Y = 0.0f;
    return;
  }
  const float Pushed = CMaths::Min(
      1.0f, (Size - DeadZone) / (1.0f - DeadZone - OUTER_DEAD_ZONE));
  X *= Pushed / Size;
  Y *= Pushed / Size;
}

} // namespace

bool IsOn() {
  static int On = -1;
  if (On < 0) {
    char Value[8];
    On = !UserSettingsGetNamed("ModernMovement", Value, sizeof(Value)) ||
         strcmp(Value, "0") != 0;
  }
  return On == 1;
}

float ShapeSticks(int PadNumber, float &LeftX, float &LeftY, float &RightX,
                  float &RightY) {
  if (PadNumber != 0)
    return PC_DEAD_ZONE;
  if (ModernDriving::ShapeSticks(LeftX, LeftY, RightX, RightY))
    return 0.0f;
  if (!IsOn())
    return PC_DEAD_ZONE;
  CPlayerPed *pPed = FindPlayerPed(0);
  if (!pPed || pPed->m_nPedFlags.bInVehicle ||
      CWorld::Players[0].pRemoteVehicle)
    return PC_DEAD_ZONE;
  ShapeStick(LeftX, LeftY, LEFT_DEAD_ZONE);
  ShapeStick(RightX, RightY, RIGHT_DEAD_ZONE);
  return 0.0f;
}

void AddStickTurn(CPad *pPad, float Fov, float &Alpha, float &Beta) {
  if (!IsOn())
    return;
  const float X = -pPad->AimWeaponLeftRight(nullptr) / (float)PAD_STICK_RANGE;
  const float Y = pPad->AimWeaponUpDown(nullptr) / (float)PAD_STICK_RANGE;
  const float Scale = Fov / 80.0f * CTimer::GetTimeStep();
  Beta += CMaths::Abs(X) * X * STICK_TURN_BETA * Scale;
  Alpha += CMaths::Abs(Y) * Y * STICK_TURN_ALPHA * Scale;
}

void StickMoves(CPlayerPed *pPed) {
  pMovingPed = pPed;
  MovingFrame = CTimer::m_FrameCounter;
}

bool IsStickMoving(CPlayerPed *pPed) {
  return IsOn() && pPed == pMovingPed &&
         CTimer::m_FrameCounter - MovingFrame <= 1;
}

float MoveBlendAccel(float PCAccel) {
  return IsOn() ? PCAccel * MOVE_BLEND_ACCEL_MULT : PCAccel;
}

float TurnRate(CPlayerPed *pPed, float PCRate) {
  return IsStickMoving(pPed) ? PCRate * TURN_RATE_MULT : PCRate;
}

float StartWalkSpeed(CPlayerPed *pPed) {
  if (!IsStickMoving(pPed))
    return 1.0f;
  // the stick's own push: the move blend is still catching up with it
  CPad *pPad = pPed->GetPadFromPlayer();
  const float X = pPad->GetPedWalkLeftRight() / (float)PAD_STICK_RANGE;
  const float Y = pPad->GetPedWalkUpDown() / (float)PAD_STICK_RANGE;
  const float Pushed = CMaths::Min(1.0f, sqrtf(X * X + Y * Y));
  return 1.0f + (START_WALK_SPEED - 1.0f) * Pushed;
}

float StopBlendDelta(CPlayerPed *pPed, float PCDelta) {
  return IsStickMoving(pPed) ? STOP_BLEND_DELTA : PCDelta;
}

float HeldSprintCounter(CPlayerPed *pPed, eSprintType SprintType) {
  return IsOn() && pPed == FindPlayerPed(0) && SprintType != SPRINT_ON_BMX
             ? HELD_SPRINT_COUNTER
             : 0.0f;
}

} // namespace ModernMovement
