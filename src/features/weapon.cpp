#include "stdafx.h"

// weaponss 

bool Infinify_Ammo = false;
void infinify_Ammo(bool toggle)
{
	if (Infinify_Ammo)
	{
		WEAPON::SET_PED_INFINITE_AMMO_CLIP(PLAYER::PLAYER_PED_ID(), true);
	}
	else
	{
		WEAPON::SET_PED_INFINITE_AMMO_CLIP(PLAYER::PLAYER_PED_ID(), false);
	}
}



//Everything in here will be contiuously looped, when it is true here is an example
//You want to do the bool by the void, easy enough right: test_bool ? test(true) : NULL; or testVoid(testBool);
//If this is true we continuously loop the void, if its false then just do nothing
// this Option can reduce crashes
// ---- Custom Damage ----
bool CustomDamage = false;
int  DamageIndex = 3;	// indeks ke kDamageSteps (default x10)
const float kDamageSteps[] = { 1.0f, 2.0f, 5.0f, 10.0f, 25.0f, 50.0f, 100.0f, 500.0f };
const int kDamageStepCount = (int)(sizeof(kDamageSteps) / sizeof(kDamageSteps[0]));

static void ApplyDamageModifier(float mult)
{
	// SET_PLAYER_WEAPON_DAMAGE_MODIFIER (float) - dipanggil langsung karena deklarasi di natives.h bertipe salah
	invoke<Void>(0xCE07B9F7817AADA3, PLAYER::PLAYER_ID(), mult);
	PLAYER::SET_PLAYER_MELEE_WEAPON_DAMAGE_MODIFIER(PLAYER::PLAYER_ID(), mult);
}

void Weapon_Option_toggle_Loop()
{
	static bool wasInfinite;
	if (Infinify_Ammo || wasInfinite) infinify_Ammo(Infinify_Ammo);
	wasInfinite = Infinify_Ammo;

	static bool wasDamage;
	if (DamageIndex < 0 || DamageIndex >= kDamageStepCount) DamageIndex = 0;
	if (CustomDamage) ApplyDamageModifier(kDamageSteps[DamageIndex]);
	else if (wasDamage) ApplyDamageModifier(1.0f);	// kembalikan normal sekali saat dimatikan
	wasDamage = CustomDamage;
}

// ---- Give All Weapons (langsung, pakai nama senjata -> hash saat dipanggil) ----
static const char* kWeaponNames[] = {
	// Melee
	"WEAPON_DAGGER","WEAPON_BAT","WEAPON_BOTTLE","WEAPON_CROWBAR","WEAPON_UNARMED","WEAPON_FLASHLIGHT","WEAPON_GOLFCLUB","WEAPON_HAMMER","WEAPON_HATCHET",
	"WEAPON_KNUCKLE","WEAPON_KNIFE","WEAPON_MACHETE","WEAPON_SWITCHBLADE","WEAPON_NIGHTSTICK","WEAPON_WRENCH","WEAPON_BATTLEAXE","WEAPON_POOLCUE","WEAPON_STONE_HATCHET",
	// Handguns
	"WEAPON_PISTOL","WEAPON_PISTOL_MK2","WEAPON_COMBATPISTOL","WEAPON_APPISTOL","WEAPON_STUNGUN","WEAPON_PISTOL50","WEAPON_SNSPISTOL","WEAPON_SNSPISTOL_MK2",
	"WEAPON_HEAVYPISTOL","WEAPON_VINTAGEPISTOL","WEAPON_FLAREGUN","WEAPON_MARKSMANPISTOL","WEAPON_REVOLVER","WEAPON_REVOLVER_MK2","WEAPON_DOUBLEACTION","WEAPON_RAYPISTOL","WEAPON_CERAMICPISTOL","WEAPON_NAVYREVOLVER",
	// SMG
	"WEAPON_MICROSMG","WEAPON_SMG","WEAPON_SMG_MK2","WEAPON_ASSAULTSMG","WEAPON_COMBATPDW","WEAPON_MACHINEPISTOL","WEAPON_MINISMG","WEAPON_RAYCARBINE",
	// Shotguns
	"WEAPON_PUMPSHOTGUN","WEAPON_PUMPSHOTGUN_MK2","WEAPON_SAWNOFFSHOTGUN","WEAPON_ASSAULTSHOTGUN","WEAPON_BULLPUPSHOTGUN","WEAPON_MUSKET","WEAPON_HEAVYSHOTGUN","WEAPON_DBSHOTGUN","WEAPON_AUTOSHOTGUN","WEAPON_COMBATSHOTGUN",
	// Assault rifles
	"WEAPON_ASSAULTRIFLE","WEAPON_ASSAULTRIFLE_MK2","WEAPON_CARBINERIFLE","WEAPON_CARBINERIFLE_MK2","WEAPON_ADVANCEDRIFLE","WEAPON_SPECIALCARBINE","WEAPON_SPECIALCARBINE_MK2","WEAPON_BULLPUPRIFLE","WEAPON_BULLPUPRIFLE_MK2","WEAPON_COMPACTRIFLE","WEAPON_MILITARYRIFLE",
	// LMG
	"WEAPON_MG","WEAPON_COMBATMG","WEAPON_COMBATMG_MK2","WEAPON_GUSENBERG",
	// Sniper
	"WEAPON_SNIPERRIFLE","WEAPON_HEAVYSNIPER","WEAPON_HEAVYSNIPER_MK2","WEAPON_MARKSMANRIFLE","WEAPON_MARKSMANRIFLE_MK2",
	// Heavy
	"WEAPON_RPG","WEAPON_GRENADELAUNCHER","WEAPON_GRENADELAUNCHER_SMOKE","WEAPON_MINIGUN","WEAPON_FIREWORK","WEAPON_RAILGUN","WEAPON_HOMINGLAUNCHER","WEAPON_COMPACTLAUNCHER","WEAPON_WIDOWMAKER",
	// Throwables
	"WEAPON_GRENADE","WEAPON_BZGAS","WEAPON_SMOKEGRENADE","WEAPON_FLARE","WEAPON_MOLOTOV","WEAPON_STICKYBOMB","WEAPON_PROXMINE","WEAPON_SNOWBALL","WEAPON_PIPEBOMB","WEAPON_BALL",
	// Misc
	"WEAPON_PETROLCAN","WEAPON_FIREEXTINGUISHER","WEAPON_PARACHUTE","WEAPON_HAZARDCAN"
};

int GiveAllWeaponsNow()
{
	Ped ped = PLAYER::PLAYER_PED_ID();
	if (!ENTITY::DOES_ENTITY_EXIST(ped)) return 0;
	int given = 0;
	for (const char* name : kWeaponNames)
	{
		Hash h = GAMEPLAY::GET_HASH_KEY((char*)name);
		if (!WEAPON::IS_WEAPON_VALID(h)) continue;		// senjata tidak ada di versi game ini -> lewati
		WEAPON::GIVE_WEAPON_TO_PED(ped, h, 9999, false, false);
		WEAPON::SET_PED_AMMO(ped, h, 9999);
		given++;
	}
	// juga senjata dari daftar lama (tidak dihapus), yang belum ada
	for (Hash h : AllWeaponsList)
	{
		if (!WEAPON::IS_WEAPON_VALID(h) || WEAPON::HAS_PED_GOT_WEAPON(ped, h, false)) continue;
		WEAPON::GIVE_WEAPON_TO_PED(ped, h, 9999, false, false);
		given++;
	}
	return given;
}


// Weapon List
static const Hash kAllWeapons[] = {
	//Melee
	0x92A27487, 0x958A4A8F, 0xF9E6AA4B, 0x84BD7BFD, 0xA2719263, 0x8BB05FD7, 0x440E4788, 0x4E875F73, 0xF9DCBF2D,
	0xD8DF3C3C, 0x99B507EA, 0xDD5DF8D9, 0xDFE37640, 0x678B81B1, 0x19044EE0, 0xCD274149, 0x94117305, 0x3813FC08,

	//Handguns
	0x1B06D571, 0x5EF9FEC4, 0x22D8FE39, 0x3656C8C1, 0x99AEEB3B, 0xBFD21232, 0xD205520E, 0x83839C4,
	0x47757124, 0xDC4DB296, 0xC1B3C3D1, 0x97EA20B8, 0xAF3696A1, 0xAF3696A1, 0x917F6C8C,
	//Submachine Guns
	0x13532244, 0x2BE6766B, 0xEFE7E2DF, 0x0A3D4D34, 0xDB1AA450, 0xBD248B55, 0x476BF155,
	//Shotguns
	0x1D073A89 /*pump*/, 0x7846A318 /*sawed-off*/, 0xE284C527 /*assault sg*/, 0x9D61E50F /*bullpup sg*/, 0xA89CB99E /*musket*/, 0x3AABBBAA /*heavy sg*/, 0xEF951FBB /*double barrel*/, 0x12E82D3D /*auto sg*/,
	//Assault Rifles
	0xBFEFFF6D, 0x83BF0278, 0xAF113F99 /*advanced rifle*/, 0xC0A3098D, 0x7F229F94, 0x624FE830,
	//Light Machine Guns
	0x9D07F764, 0x7FD62962, 0x61012683,
	//Sniper Rifles
	0x05FC3C11, 0x0C472FE2, 0xC734385A,
	//Heavy Weapons
	0xB1CA77B1, 0xA284510B, 0x4DD2DC56, 0x42BF8A85, 0x7F7497E5, 0x6D544C99, 0x63AB0442, 0x0781FE4A, 0xB62D1F67,
	//Throwables
	0x93E220BD, 0xA0973D5E, 0x24B17070, 0x2C3731D9, 0x2C3731D9, 0x787F0BB, 0xBA45E8B8, 0x23C9F95C, 0xFDBC8A50, 0x497FACC3,
	//Miscellaneous
	0x34A67B97, 0xFBAB5776, 0x060EC506, 0xBA536372
};

// Hapus duplikat (urutan tetap) supaya "get all weapons" tidak memberi senjata yang sama berulang kali
static std::vector<Hash> BuildWeaponList()
{
	std::vector<Hash> out;
	std::set<Hash> seen;
	for (Hash h : kAllWeapons)
		if (seen.insert(h).second) out.push_back(h);
	return out;
}
std::vector<Hash> AllWeaponsList = BuildWeaponList();
