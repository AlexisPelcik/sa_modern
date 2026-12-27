// Aiming a gun on foot with the pad is free, as it is with the mouse: no
// lock-on, no marker over the enemy, and the aim starts where the player looks.
//
// Who's under the crosshair is worked out as PC does for the mouse
// (CPlayerPed::Compute3rdPersonMouseTarget), so peds still react to a gun aimed
// at them, gang members can be recruited and the scripts'
// IS_PLAYER_TARGETTING_* still answer.
//
// Fists and melee weapons, the spray can (it finds the tags), and the two
// player game keep PC's lock-on. sa.ini's FreeAim ([Controls]) at 0 gives it
// back to every weapon.
#ifndef FREE_AIM_H
#define FREE_AIM_H

class CEntity;
class CPlayerPed;
class CVector;

namespace FreeAim {

bool IsOn();

// Whether the ped is the player with a weapon that never locks on
bool NeverLocks(CPlayerPed *pPed);

// Whether the ped under the crosshair counts as the player's target: with the
// mouse's camera, as on PC, or with a gun that never locks on
bool HasCrosshairTarget(CPlayerPed *pPed);

// Whether a building is between the two points: the pad's crosshair doesn't
// find a ped behind a wall
bool IsBehindWall(const CVector &vecFrom, const CVector &vecTo);

// What a script's IS_PLAYER_TARGETTING_ANYTHING and _OBJECT ask for: the ped or
// the targetable object the gun is aimed at, no farther than it would have
// locked on. Null without one, or when the weapon locks on
CEntity *GetAimedEntity(CPlayerPed *pPed);

} // namespace FreeAim

#endif
