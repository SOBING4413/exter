#include "stdafx.h"
#include "StoryExtra.h"

namespace {
	bool moneyRain, freezeClock, ghostAlpha, specialFull;
	bool wasFreezeClock, wasGhostAlpha;
	DWORD nextDrop = 0;
	int color = 0;

	Hash Key(const char* text) { return GAMEPLAY::GET_HASH_KEY(const_cast<char*>(text)); }

	Vehicle CurrentVehicle() {
		Ped ped = PLAYER::PLAYER_PED_ID();
		return PED::IS_PED_IN_ANY_VEHICLE(ped, false) ? PED::GET_VEHICLE_PED_IS_IN(ped, false) : 0;
	}

	bool Load(Hash model) {
		STREAMING::REQUEST_MODEL(model);
		for (DWORD start = GetTickCount(); !STREAMING::HAS_MODEL_LOADED(model); WAIT(0))
			if (GetTickCount() - start > 3000) return false;
		return true;
	}

	void Bodyguard() {
		Hash model = Key("s_m_y_blackops_01");
		if (!Load(model)) return;
		Ped me = PLAYER::PLAYER_PED_ID();
		Vector3 pos = ENTITY::GET_ENTITY_COORDS(me, true);
		Ped guard = PED::CREATE_PED(26, model, pos.x + 1.5f, pos.y, pos.z, ENTITY::GET_ENTITY_HEADING(me), false, false);
		if (guard) {
			PED::SET_PED_AS_GROUP_MEMBER(guard, PED::GET_PED_GROUP_INDEX(me));
			WEAPON::GIVE_WEAPON_TO_PED(guard, Key("WEAPON_CARBINERIFLE"), 9999, false, true);
			PED::SET_PED_ARMOUR(guard, 100);
		}
		STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(model);
	}

	// Uang karakter Story Mode: SP0 = Michael, SP1 = Franklin, SP2 = Trevor
	void AddCash(int amount) {
		Hash model = ENTITY::GET_ENTITY_MODEL(PLAYER::PLAYER_PED_ID());
		const char* stat =
			model == Key("player_zero") ? "SP0_TOTAL_CASH" :
			model == Key("player_one") ? "SP1_TOTAL_CASH" :
			model == Key("player_two") ? "SP2_TOTAL_CASH" : nullptr;
		if (!stat) return;

		int cash = 0;
		if (!STATS::STAT_GET_INT(Key(stat), &cash, -1)) return;
		long long total = (long long)cash + amount;
		if (total > 2000000000) total = 2000000000;	// cegah overflow
		STATS::STAT_SET_INT(Key(stat), (int)total, true);
	}

	void MaxUpgrade(Vehicle veh) {
		VEHICLE::SET_VEHICLE_MOD_KIT(veh, 0);
		for (int type = 0; type < 17; type++) {
			int count = VEHICLE::GET_NUM_VEHICLE_MODS(veh, type);
			if (count > 0) VEHICLE::SET_VEHICLE_MOD(veh, type, count - 1, false);
		}
	}
}

void StoryExtra::Loop()
{
	if (NETWORK::NETWORK_IS_SESSION_STARTED())
		moneyRain = freezeClock = ghostAlpha = specialFull = false;

	Ped ped = PLAYER::PLAYER_PED_ID();

	if (moneyRain && GetTickCount() >= nextDrop) {
		nextDrop = GetTickCount() + 250;
		Hash model = Key("prop_money_bag_01");
		if (Load(model)) {
			Vector3 pos = ENTITY::GET_ENTITY_COORDS(ped, true);
			float x = pos.x + GAMEPLAY::GET_RANDOM_INT_IN_RANGE(-3, 4);
			float y = pos.y + GAMEPLAY::GET_RANDOM_INT_IN_RANGE(-3, 4);
			OBJECT::CREATE_AMBIENT_PICKUP(0xCE6FDD6B, x, y, pos.z + 4.0f, 0, 1000, model, false, true);
		}
	}
	if (freezeClock != wasFreezeClock)
		TIME::PAUSE_CLOCK(freezeClock);
	if (ghostAlpha != wasGhostAlpha) {
		if (ghostAlpha) ENTITY::SET_ENTITY_ALPHA(ped, 120, false);
		else ENTITY::RESET_ENTITY_ALPHA(ped);
	}
	if (specialFull)
		PLAYER::SPECIAL_ABILITY_FILL_METER(PLAYER::PLAYER_ID(), true);

	wasFreezeClock = freezeClock;
	wasGhostAlpha = ghostAlpha;
}

void StoryExtra::Draw()
{
	Menu::Title("Story Extra");

	if (NETWORK::NETWORK_IS_SESSION_STARTED()) {
		Menu::Option("~r~Tidak tersedia di Online");
		return;
	}

	Menu::Toggle("Hujan Uang", moneyRain);
	Menu::Toggle("Bekukan Waktu", freezeClock);
	Menu::Toggle("Badan Transparan", ghostAlpha);
	Menu::Toggle("Special Ability Penuh", specialFull);

	if (Menu::Option("Panggil Bodyguard")) Bodyguard();
	if (Menu::Option("Uang +1 Juta")) AddCash(1000000);
	if (Menu::Option("Uang +10 Juta")) AddCash(10000000);
	if (Menu::Option("Upgrade Kendaraan Maksimal")) {
		if (Vehicle veh = CurrentVehicle()) MaxUpgrade(veh);
	}
	if (Menu::Option("Ganti Warna Kendaraan")) {
		if (Vehicle veh = CurrentVehicle()) {
			color = (color + 7) % 160;
			VEHICLE::SET_VEHICLE_COLOURS(veh, color, color);
		}
	}
}
