// The player's driving controls: the accelerator and the brake follow how far
// their trigger is pulled, as the PlayStation 2's pressure-sensitive buttons
// did, the stick steers finely round the middle, and the keys ease the steering
// in.
//
// Only the controls: the handling and handling.cfg are PC's, and so is turning
// the wheels less at speed (CAutomobile::ProcessControl). Aircraft steer as PC's. sa.ini's ModernDriving ([Controls])
// at 0 turns it all off: PC's controls exactly.
#ifndef MODERN_DRIVING_H
#define MODERN_DRIVING_H

class CControllerState;
class CPad;
class CVehicle;

namespace ModernDriving {

bool IsOn();

// Once a frame after the pad's buttons: the accelerator and the brake as far as
// their trigger is pulled, 0 to 255. A pedal on a button without pressure stays
// all or nothing
void PedalPressure(CControllerState &State);

// The pad's sticks in a vehicle that steers (CapturePad), each axis from -1 to
// 1: a small dead zone for the steering, stretched over the rest of its way,
// and PC's for the others. False, and nothing changed, when they're PC's
bool ShapeSticks(float &LeftX, float &LeftY, float &RightX, float &RightY);

// This frame's steering, -1 to 1 (CVehicle::fSteer, left is positive), from the
// last frame's and the one PC made of it: PC's unless the keys steer
float Steer(CVehicle *pVehicle, CPad *pPad, float OldSteer, float PCSteer);

} // namespace ModernDriving

#endif
