#include "FreeAim.h"

#include "../Collision/ColPoint.h"
#include "../Control/gamelogic.h"
#include "../Core/Camera.h"
#include "../Core/Pad.h"
#include "../Core/UserSettings.h"
#include "../Core/World.h"
#include "../Core/player.h"
#include "../Objects/Object.h"
#include "../Peds/PlayerPed.h"
#include "../Weapons/WeaponInfo.h"

#include <string.h>

namespace FreeAim {

bool IsOn() {
  static int On = -1;
  if (On < 0) {
    char Value[8];
    On = !UserSettingsGetNamed("FreeAim", Value, sizeof(Value)) ||
         strcmp(Value, "0") != 0;
  }
  return On == 1;
}

bool NeverLocks(CPlayerPed *pPed) {
  if (!IsOn() || !pPed || pPed != FindPlayerPed(0) ||
      CGameLogic::IsCoopGameGoingOn())
    return false;
  const eWeaponType Type = pPed->GetWeapon()->GetWeaponType();
  CWeaponInfo *pInfo = CWeaponInfo::GetWeaponInfo(Type, pPed->GetWeaponSkill());
  // the country rifle, the minigun and the flamethrower are PC's own free aim
  return (pInfo->IsWeaponFlagSet(WEAPONINFO_CANAIM) ||
          pInfo->IsWeaponFlagSet(WEAPONINFO_ONLYFREEAIM)) &&
         !pInfo->IsWeaponFlagSet(WEAPONINFO_FIRSTPERSON) &&
         pInfo->GetWeaponFireType() != FIRETYPE_MELEE &&
         Type != WEAPONTYPE_SPRAYCAN;
}

bool HasCrosshairTarget(CPlayerPed *pPed) {
  return CCamera::m_bUseMouse3rdPerson || NeverLocks(pPed);
}

bool IsBehindWall(const CVector &vecFrom, const CVector &vecTo) {
  return !CWorld::GetIsLineOfSightClear(vecFrom, vecTo, true, false, false,
                                        false, false, true, false);
}

CEntity *GetAimedEntity(CPlayerPed *pPed) {
  if (!NeverLocks(pPed) || !pPed->GetPlayerData()->m_bFreeAiming ||
      !pPed->GetPadFromPlayer()->GetTarget() ||
      TheCamera.Cams[TheCamera.ActiveCam].Mode != CCam::MODE_AIMWEAPON)
    return nullptr;
  const float Range =
      CWeaponInfo::GetWeaponInfo(pPed->GetWeapon()->GetWeaponType(),
                                 pPed->GetWeaponSkill())
          ->GetTargetRange();
  CVector vecSource, vecTarget;
  TheCamera.Find3rdPersonCamTargetVector(Range, pPed->GetPosition(), vecSource,
                                         vecTarget);
  CColPoint ColPoint;
  CEntity *pHit = nullptr;
  CWorld::pIgnoreEntity = pPed;
  CWorld::bIncludeBikers = true;
  const bool bHit =
      CWorld::ProcessLineOfSight(vecSource, vecTarget, ColPoint, pHit, true,
                                 true, true, true, false, false, false, true);
  CWorld::ResetLineTestOptions();
  if (!bHit || !pHit)
    return nullptr;
  if (pHit->GetIsTypePed())
    return ((CPed *)pHit)->IsAlive() ? pHit : nullptr;
  if (pHit->GetIsTypeObject() && ((CObject *)pHit)->CanBeTargetted())
    return pHit;
  return nullptr;
}

} // namespace FreeAim
