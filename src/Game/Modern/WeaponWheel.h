// The weapon wheel: hold the previous-weapon control on foot (L1 on the modern
// pad layout, Q on the keyboard) and every weapon the player has is shown in a
// ring. The right stick, the mouse, the number keys or the next-weapon control
// pick one, and letting go takes it. A tap still changes to the previous
// weapon, but as the button comes up: until then it may be a hold.
//
// sa.ini's WeaponWheel ([Controls]) at 0 turns it off, and the control does
// what PC has it do, as it does with two players.
#ifndef WEAPON_WHEEL_H
#define WEAPON_WHEEL_H

class CPad;
class CPlayerPed;

namespace WeaponWheel {

// Once a frame, after the pads are read (CPad::UpdatePads). While the wheel is
// open it takes what picks a weapon (the right stick, the mouse) and the fire
// and weapon buttons away from the rest of the game
void Update();

bool IsOpen();

// CPlayerPed::ProcessWeaponSwitch's previous weapon, in place of
// CPad::CycleWeaponLeftJustDown
bool PreviousWeaponTapped(CPad *pPad);
// The weapon slot picked this frame, once; -1 for none
int TakeChoice(CPlayerPed *pPed);

// CHud::Draw's
void Draw();

} // namespace WeaponWheel

#endif
