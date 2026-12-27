// The player's movement on foot, made quicker to answer: the walk and the run
// follow the stick sooner, turns are faster, a sprint stops without the slide,
// and the sprint button is held, not tapped. The sticks get round dead zones,
// and the right stick turns the camera on foot in the Mouse + Keys
// configuration too.
//
// sa.ini's ModernMovement ([Controls]) at 0 turns it all off: PC's movement and
// sticks exactly. The animations, and so the top speeds, are PC's either way.
#ifndef MODERN_MOVEMENT_H
#define MODERN_MOVEMENT_H

#include "../Peds/PlayerPed.h"

class CPad;

namespace ModernMovement {

bool IsOn();

// ---- the sticks (CapturePad), each from -1 to 1 ----

// On foot, takes each stick's round dead zone off and stretches the rest over
// its whole way. Returns the dead zone an axis still has: none then, else PC's.
// In a vehicle the sticks are ModernDriving's
float ShapeSticks(int PadNumber, float &LeftX, float &LeftY, float &RightX,
                  float &RightY);

// The camera's turn for this frame by the right stick, in radians, for the
// Mouse + Keys configuration's camera on foot, which only takes the mouse
void AddStickTurn(CPad *pPad, float Fov, float &Alpha, float &Beta);

// ---- walking, running and sprinting ----

// The player walks by the stick this frame (PlayerControlZelda)
void StickMoves(CPlayerPed *pPed);
// Whether that's what moves the player: a script's walk stays PC's
bool IsStickMoving(CPlayerPed *pPed);

// How fast the walk follows the stick, by PC's PLAYER_MOVE_BLEND_ACCEL
float MoveBlendAccel(float PCAccel);
// The turn rate, by PC's
float TurnRate(CPlayerPed *pPed, float PCRate);
// The first step's animation speed: a full push starts off sooner
float StartWalkSpeed(CPlayerPed *pPed);
// The idle's blend as the player stops
float StopBlendDelta(CPlayerPed *pPed, float PCDelta);

// The sprint counter with the button held (CPlayerPed::ControlButtonSprint):
// where tapping it five times a second keeps it. 0 for PC's, which has to be
// tapped. The stamina goes as it does for those taps
float HeldSprintCounter(CPlayerPed *pPed, eSprintType SprintType);

} // namespace ModernMovement

#endif
