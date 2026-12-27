#include "WeaponWheel.h"

#include "../Audio/AudioEngine.h"
#include "../Audio/PC/GameAudioEvents.h"
#include "../Control/darkel.h"
#include "../Control/gamelogic.h"
#include "../Control/replay.h"
#include "../Control/script.h"
#include "../Core/Camera.h"
#include "../Core/KeyGen.h"
#include "../Core/Pad.h"
#include "../Core/Timer.h"
#include "../Core/UserSettings.h"
#include "../Core/World.h"
#include "../Core/player.h"
#include "../FrontEnd/Frontend.h"
#include "../FrontEnd/hud.h"
#include "../Maths/Maths.h"
#include "../Maths/Rect.h"
#include "../ModelInfo/ModelInfo.h"
#include "../Peds/PedIntelligence.h"
#include "../Peds/PlayerPed.h"
#include "../Renderer/Sprite.h"
#include "../Renderer/font.h"
#include "../Renderer/sprite2d.h"
#include "../RwStuff/TxdStore.h"
#include "../RwStuff/handy.h"
#include "../Weapons/Weapon.h"
#include "../Weapons/WeaponInfo.h"
#include "../skeleton/skeleton.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

namespace WeaponWheel {

namespace {

const float HOLD_TIME = 200.0f;       // ms: a shorter press is a tap
const float STICK_PICKS = 64.0f;      // half the right stick's way
const float STICK_AT_REST = 32.0f;    // and where it's let go of
const float MOUSE_REACH = 60.0f;      // how far the mouse's pointer goes
const float MOUSE_PICKS = 25.0f;      // and how far out it picks
const float SLOW_MOTION_SCALE = 0.3f; // of the game's speed

// on the HUD's 640 x 448 screen
const float RING_OUTER = 140.0f;
const float RING_INNER = 78.0f;
const float ICON_SIZE = 40.0f;
const float SEGMENT_GAP = 0.015f;     // radians, each side
const float ARC_STEP = PI / 36.0f;    // a polygon's part of the ring

// No GXT has a name for every weapon, so they're English in every language
const char *const WeaponNames[] = {
    "Fists",
    "Brass Knuckles",
    "Golf Club",
    "Nightstick",
    "Knife",
    "Baseball Bat",
    "Shovel",
    "Pool Cue",
    "Katana",
    "Chainsaw",
    "Dildo",
    "Dildo",
    "Vibrator",
    "Vibrator",
    "Flowers",
    "Cane",
    "Grenades",
    "Tear Gas",
    "Molotov Cocktails",
    "Rocket",
    "Heat Seeking Rocket",
    "Bomb",
    "Pistol",
    "Silenced Pistol",
    "Desert Eagle",
    "Shotgun",
    "Sawn-off Shotgun",
    "Combat Shotgun",
    "Micro SMG",
    "SMG",
    "AK47",
    "M4",
    "Tec9",
    "Country Rifle",
    "Sniper Rifle",
    "Rocket Launcher",
    "Heat Seeking Launcher",
    "Flamethrower",
    "Minigun",
    "Satchel Charges",
    "Detonator",
    "Spray Can",
    "Fire Extinguisher",
    "Camera",
    "Night Vision Goggles",
    "Thermal Goggles",
    "Parachute",
};
static_assert(sizeof(WeaponNames) / sizeof(WeaponNames[0]) ==
                  WEAPONTYPE_LAST_WEAPONTYPE,
              "a name for each weapon");

const int NUM_SLOTS = WEAPONSLOP_TYPE_DETONATOR + 1;

enum eState { STATE_IDLE, STATE_PRESSED, STATE_OPEN };

eState State = STATE_IDLE;
bool bWasHeld = false; // the previous-weapon control, last frame
bool bWasNext = false; // the next-weapon control, last frame
bool bTapped = false;
float HeldFor = 0.0f; // ms of the game's clock
int Choice = -1;
int Picked = WEAPONSLOT_TYPE_UNARMED; // the slot lit up
int Slots[NUM_SLOTS];                 // the slots shown, clockwise from the top
int NumSlots = 0;
CVector2D Pointer(0.0f, 0.0f); // the mouse's, from the wheel's middle, y down
bool bSlowed = false;

// what was held as the wheel closed stays taken until it's let go of
bool bTookFire = false;
bool bTookAltFire = false;
bool bTookNext = false;
bool bTookStick = false;

bool Setting(const char *pName, bool bDefault) {
  char Value[8];
  if (!UserSettingsGetNamed(pName, Value, sizeof(Value)))
    return bDefault;
  return strcmp(Value, "0") != 0;
}

bool IsOn() {
  static const bool bOn = Setting("WeaponWheel", true);
  return bOn;
}

bool HasSlowMotion() {
  static const bool bOn = Setting("WeaponWheelSlowMotion", true);
  return bOn;
}

// ProcessWeaponSwitch's conditions, but that a gun may be aimed: the goggles
// keep the weapon as they're put on, and so does a lock-on, with the same flag
bool CanChangeWeapon() {
  CPlayerPed *pPed = FindPlayerPed(0);
  CPad *pPad = CPad::GetPad(0);
  if (!pPed || !pPed->GetPlayerData() || FrontEndMenuManager.m_bMenuActive ||
      TIMER_PAUSED || CReplay::IsPlayingBack() || TheCamera.m_WideScreenOn ||
      CGameLogic::IsCoopGameGoingOn())
    return false;
  if (pPad->DisablePlayerControls || pPad->bDisablePlayerCycleWeapon)
    return false;
  if (CDarkel::FrenzyOnGoing() || pPed->m_pAttachToEntity ||
      pPed->m_nPedFlags.bInVehicle || CWorld::Players[0].pRemoteVehicle ||
      !pPed->IsPedShootable() || pPed->GetPedState() == PED_ANSWER_MOBILE ||
      pPed->GetPedIntelligence()->GetTaskJetPack())
    return false;
  if (pPed->GetPlayerData()->m_bInVehicleDontAllowWeaponChange ||
      (pPed->GetPlayerData()->m_bDontAllowWeaponChange &&
       pPed->GetPedIntelligence()->GetTaskPrimary()))
    return false;
  return !TheCamera.Using1stPersonWeaponMode();
}

void ListSlots(CPlayerPed *pPed) {
  NumSlots = 0;
  bool bHasPicked = false;
  for (int Slot = 0; Slot < NUM_SLOTS; Slot++) {
    CWeapon &Weapon = pPed->m_WeaponSlots[Slot];
    if (Slot != WEAPONSLOT_TYPE_UNARMED &&
        (Weapon.m_eWeaponType == WEAPONTYPE_UNARMED ||
         !Weapon.HasWeaponAmmoToBeUsed()))
      continue;
    Slots[NumSlots++] = Slot;
    bHasPicked = bHasPicked || Slot == Picked;
  }
  if (!bHasPicked)
    Picked = WEAPONSLOT_TYPE_UNARMED;
}

int PickedIndex() {
  for (int i = 0; i < NumSlots; i++) {
    if (Slots[i] == Picked)
      return i;
  }
  return 0;
}

void Pick(int Index) {
  if (Index < 0 || Index >= NumSlots || Slots[Index] == Picked)
    return;
  Picked = Slots[Index];
  AudioEngine.ReportFrontendAudioEvent(AUDIO_EVENT_FRONTEND_HIGHLIGHT, 0.0f,
                                       1.0f);
}

// X to the right, Y down; the first weapon's part is centred on the top
void PickTowards(float X, float Y) {
  float Turn = atan2f(X, -Y) / TWOPI; // clockwise from the top
  if (Turn < 0.0f)
    Turn += 1.0f;
  Pick((int)(Turn * NumSlots + 0.5f) % NumSlots);
}

void Open(CPlayerPed *pPed) {
  State = STATE_OPEN;
  Picked = pPed->m_nCurrentWeapon;
  Pointer = CVector2D(0.0f, 0.0f);
  // a script may have set the speed, so never on a mission, nor over a speed
  // that's something else's (the adrenaline pill's, a cheat's)
  if (HasSlowMotion() && !CTheScripts::IsPlayerOnAMission() &&
      CTimer::GetTimeScale() == 1.0f) {
    CTimer::SetTimeScale(SLOW_MOTION_SCALE);
    bSlowed = true;
  }
}

void Close() {
  State = STATE_IDLE;
  if (bSlowed && CTimer::GetTimeScale() == SLOW_MOTION_SCALE)
    CTimer::SetTimeScale(1.0f);
  bSlowed = false;
}

// The right stick as it's pushed: the wheel is on the screen, so the camera's
// inversions (Joypad Settings', put in the pad's state by CapturePad) don't
// turn it over
CVector2D PushedStick(const CPad *pPad) {
  CVector2D Stick(pPad->NewState.RightStickX, pPad->NewState.RightStickY);
  if (FrontEndMenuManager.m_PrefsJoyRightAxisInvert)
    Stick = CVector2D(Stick.y, Stick.x);
  if (FrontEndMenuManager.m_PrefsJoyRightXInvert)
    Stick.x = -Stick.x;
  if (FrontEndMenuManager.m_PrefsJoyRightYInvert)
    Stick.y = -Stick.y;
  return Stick;
}

void PickWithInput(CPad *pPad, bool bNext) {
  const CVector2D Stick = PushedStick(pPad);
  if (Stick.Magnitude() >= STICK_PICKS)
    PickTowards(Stick.x, Stick.y);

  RwV2d Moved = pPad->GetAmountMouseMoved();
  if (Moved.x != 0.0f || Moved.y != 0.0f) {
    // nor does Invert Mouse
    if (MousePointerStateHelper.GetUpAndDownInverted())
      Moved.y = -Moved.y;
    if (MousePointerStateHelper.GetLeftAndRightInverted())
      Moved.x = -Moved.x;
    Pointer.x += Moved.x;
    Pointer.y += Moved.y;
    const float Reach = Pointer.Magnitude();
    if (Reach > MOUSE_REACH) {
      Pointer.x *= MOUSE_REACH / Reach;
      Pointer.y *= MOUSE_REACH / Reach;
    }
    if (Reach >= MOUSE_PICKS)
      PickTowards(Pointer.x, Pointer.y);
  }

  // 1 to 9, then 0 for the tenth
  for (int Digit = 0; Digit < 10; Digit++) {
    const int Key = '0' + (Digit + 1) % 10;
    if (CPad::NewKeyState.kAscii[Key] && !CPad::OldKeyState.kAscii[Key])
      Pick(Digit);
  }

  if (bNext && !bWasNext)
    Pick((PickedIndex() + 1) % NumSlots);
}

void TakeButton(int16 &Button, bool &bTook) {
  bTook = Button && (State == STATE_OPEN || bTook);
  if (bTook)
    Button = 0;
}

void TakeInput(CPad *pPad) {
  CControllerState &Pressed = pPad->NewState;
  TakeButton(Pressed.ButtonCircle, bTookFire);
  TakeButton(Pressed.LeftShoulder1, bTookAltFire);
  TakeButton(Pressed.RightShoulder2, bTookNext);

  const float StickX = Pressed.RightStickX;
  const float StickY = Pressed.RightStickY;
  const bool bStickOut =
      StickX * StickX + StickY * StickY > STICK_AT_REST * STICK_AT_REST;
  bTookStick = State == STATE_OPEN || (bTookStick && bStickOut);
  if (bTookStick)
    Pressed.RightStickX = Pressed.RightStickY = 0;

  if (State == STATE_OPEN) {
    Pressed.LeftShoulder2 = 0;
    CPad::NewMouseControllerState.m_AmountMoved.x = 0.0f;
    CPad::NewMouseControllerState.m_AmountMoved.y = 0.0f;
  }
}

} // namespace

void Update() {
  bTapped = false;
  Choice = -1;
  if (!IsOn())
    return;

  CPad *pPad = CPad::GetPad(0);
  const bool bHeld = pPad->NewState.LeftShoulder2 != 0;
  const bool bNext = pPad->NewState.RightShoulder2 != 0;

  if (!CanChangeWeapon())
    Close();
  else {
    CPlayerPed *pPed = FindPlayerPed(0);
    switch (State) {
    case STATE_IDLE:
      if (bHeld && !bWasHeld) {
        State = STATE_PRESSED;
        HeldFor = 0.0f;
      }
      break;
    case STATE_PRESSED:
      HeldFor += CTimer::GetTimeElapsedInMilliseconds();
      if (!bHeld) {
        bTapped = true;
        State = STATE_IDLE;
      } else if (HeldFor >= HOLD_TIME)
        Open(pPed);
      break;
    case STATE_OPEN:
      if (!bHeld) {
        Choice = Picked;
        Close();
      }
      break;
    }
    if (State == STATE_OPEN) {
      if (bSlowed && CTheScripts::IsPlayerOnAMission()) {
        if (CTimer::GetTimeScale() == SLOW_MOTION_SCALE)
          CTimer::SetTimeScale(1.0f);
        bSlowed = false;
      }
      ListSlots(pPed);
      PickWithInput(pPad, bNext);
    }
  }

  bWasHeld = bHeld;
  bWasNext = bNext;
  TakeInput(pPad);
}

bool IsOpen() { return State == STATE_OPEN; }

bool PreviousWeaponTapped(CPad *pPad) {
  if (!IsOn() || pPad != CPad::GetPad(0) || CGameLogic::IsCoopGameGoingOn())
    return pPad->CycleWeaponLeftJustDown();
  return bTapped;
}

int TakeChoice(CPlayerPed *pPed) {
  if (pPed != FindPlayerPed(0))
    return -1;
  const int Slot = Choice;
  Choice = -1;
  return Slot;
}

namespace {

// a point of the ring, Angle clockwise from the top
CVector2D RingPoint(float Angle, float Radius) {
  const float Width = SCALE_HUD_X(Radius);
  return CVector2D(SCREEN_WIDTH * 0.5f + sinf(Angle) * Width,
                   SCREEN_HEIGHT * 0.5f -
                       cosf(Angle) * CSprite2d::SquareHeight(Width));
}

void DrawSegment(float From, float To, const CRGBA &Colour) {
  const int Steps = CMaths::Max(1, (int)ceilf((To - From) / ARC_STEP));
  for (int Step = 0; Step < Steps; Step++) {
    const float A = From + (To - From) * Step / Steps;
    const float B = From + (To - From) * (Step + 1) / Steps;
    const CVector2D OuterA = RingPoint(A, RING_OUTER);
    const CVector2D OuterB = RingPoint(B, RING_OUTER);
    const CVector2D InnerA = RingPoint(A, RING_INNER);
    const CVector2D InnerB = RingPoint(B, RING_INNER);
    CSprite2d::Draw2DPolygon(OuterA.x, OuterA.y, OuterB.x, OuterB.y, InnerA.x,
                             InnerA.y, InnerB.x, InnerB.y, Colour);
  }
}

// CHud::DrawWeaponIcon's, for any weapon and place
void DrawIcon(eWeaponType Type, const CVector2D &Centre) {
  const float HalfWidth = SCALE_HUD_X(ICON_SIZE) * 0.5f;
  const float HalfHeight = CSprite2d::SquareHeight(HalfWidth);
  const int32 Model =
      CWeaponInfo::GetWeaponInfo(Type, WEAPONSKILL_STD)->m_modelId;
  if (Model <= 0) {
    CHud::Sprites[HUD_FIST].Draw(
        CRect(Centre.x - HalfWidth, Centre.y - HalfHeight, Centre.x + HalfWidth,
              Centre.y + HalfHeight),
        CRGBA(255, 255, 255, 255));
    return;
  }
  CBaseModelInfo *pModelInfo = CModelInfo::GetModelInfo(Model);
  RwTexDictionary *pTxd = CTxdStore::GetTxd(pModelInfo->GetTexDictionary());
  RwTexture *pTexture =
      pTxd ? RwTexDictionaryFindHashNamedTexture(
                 pTxd,
                 CKeyGen::AppendStringToKey(pModelInfo->GetHashKey(), "ICON"))
           : nullptr;
  if (!pTexture)
    return;
  RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)FALSE);
  RwRenderStateSet(rwRENDERSTATETEXTURERASTER,
                   (void *)RwTextureGetRaster(pTexture));
  CSprite::RenderOneXLUSprite(Centre.x, Centre.y, 1.0f, HalfWidth, HalfHeight,
                              255, 255, 255, 255, 1.0f, 255, 0, 0);
  RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
}

// the count CHud::DrawWeaponAmmo shows, or none for a weapon without one
bool AmmoText(CPlayerPed *pPed, int Slot, char *pText, size_t Size) {
  const CWeapon &Weapon = pPed->m_WeaponSlots[Slot];
  if (Slot <= WEAPONSLOT_TYPE_MELEE || Slot >= WEAPONSLOT_TYPE_GIFT ||
      CWeaponInfo::GetWeaponInfo(Weapon.m_eWeaponType, WEAPONSKILL_STD)
              ->GetWeaponFireType() == FIRETYPE_USE)
    return false;
  int Ammo = Weapon.m_nAmmoTotal;
  if (Ammo >= 9999) // no end to it
    return false;
  if (Weapon.m_eWeaponType == WEAPONTYPE_FLAMETHROWER)
    Ammo /= 10; // kept in tenths
  snprintf(pText, Size, "%d", Ammo);
  return true;
}

void Print(const char *pText, float X, float Y, float Scale) {
  char Text[64];
  AsciiToGxtChar(pText, Text);
  CFont::SetScale(SCALE_HUD_X(Scale), SCALE_HUD_Y(Scale * 2.0f));
  CFont::PrintString(X, Y, Text);
}

} // namespace

void Draw() {
  CPlayerPed *pPed = FindPlayerPed(0);
  if (State != STATE_OPEN || !pPed || NumSlots == 0)
    return;

  CSprite2d::SetHudAnchor(CSprite2d::HUD_ANCHOR_CENTRE,
                          CSprite2d::HUD_ANCHOR_MIDDLE);

  const float Part = TWOPI / NumSlots;
  const float Gap = NumSlots > 1 ? SEGMENT_GAP : 0.0f;
  for (int i = 0; i < NumSlots; i++)
    DrawSegment((i - 0.5f) * Part + Gap, (i + 0.5f) * Part - Gap,
                Slots[i] == Picked ? CRGBA(70, 120, 170, 220)
                                   : CRGBA(0, 0, 0, 160));

  RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
  RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)rwFILTERLINEAR);
  for (int i = 0; i < NumSlots; i++)
    DrawIcon(pPed->m_WeaponSlots[Slots[i]].m_eWeaponType,
             RingPoint(i * Part, (RING_INNER + RING_OUTER) * 0.5f));

  CFont::SetBackground(false, false);
  CFont::SetJustify(false);
  CFont::SetOrientation(FO_CENTRE);
  CFont::SetCentreSize(SCALE_HUD_X(RING_INNER * 1.8f));
  CFont::SetProportional(true);
  CFont::SetFontStyle(FO_FONT_STYLE_STANDARD);
  CFont::SetEdge(1);
  CFont::SetDropColor(CRGBA(0, 0, 0, 255));
  CFont::SetColor(CRGBA(255, 255, 255, 255));

  char Ammo[16];
  for (int i = 0; i < NumSlots; i++) {
    if (!AmmoText(pPed, Slots[i], Ammo, sizeof(Ammo)))
      continue;
    const CVector2D Centre =
        RingPoint(i * Part, (RING_INNER + RING_OUTER) * 0.5f);
    Print(Ammo, Centre.x, Centre.y + SCALE_HUD_Y(ICON_SIZE * 0.4f), 0.3f);
  }

  const int Type = pPed->m_WeaponSlots[Picked].m_eWeaponType;
  if (Type >= 0 && Type < WEAPONTYPE_LAST_WEAPONTYPE)
    Print(WeaponNames[Type], SCREEN_WIDTH * 0.5f,
          SCREEN_HEIGHT * 0.5f - SCALE_HUD_Y(14.0f), 0.5f);

  CFont::SetEdge(0);
  CSprite2d::ClearHudAnchor();
}

} // namespace WeaponWheel
