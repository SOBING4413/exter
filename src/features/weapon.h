#pragma once

void Weapon_Option_toggle_Loop();

// weapon

extern bool Infinify_Ammo;

extern std::vector<Hash> AllWeaponsList;

// Custom damage
extern bool CustomDamage;
extern int DamageIndex;
extern const float kDamageSteps[];
extern const int kDamageStepCount;

// Beri semua senjata (mengembalikan jumlah senjata yang diberikan)
int GiveAllWeaponsNow();