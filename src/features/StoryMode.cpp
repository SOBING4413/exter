#include "stdafx.h"
#include "StoryMode.h"

namespace {
	// Catatan: variabel diberi prefix "sm" karena nama polos (explosiveAmmo, fireAmmo, noRagdoll)
	// bentrok dengan fungsi global di Online.h -> error "ambiguous".
	bool fastRun, vehicleGod, autoRepair, engineBoost, slowMotion, infiniteClip;
	bool wasFastRun, wasVehicleGod, wasEngineBoost, wasSlowMotion, wasInfiniteClip;
	Vehicle boosted = 0, protectedVeh = 0;
	bool smExplosiveAmmo, smFireAmmo, explosiveMelee, moonGravity, smNoRagdoll, fastSwim, nightVision, thermalVision;
	bool wasMoonGravity, wasNoRagdoll, wasFastSwim, wasNightVision, wasThermalVision;

	Vehicle CurrentVehicle() {
		Ped ped = PLAYER::PLAYER_PED_ID();
		return PED::IS_PED_IN_ANY_VEHICLE(ped, false) ? PED::GET_VEHICLE_PED_IS_IN(ped, false) : 0;
	}

	void Repair(Vehicle veh) {
		VEHICLE::SET_VEHICLE_FIXED(veh);
		VEHICLE::SET_VEHICLE_DIRT_LEVEL(veh, 0.0f);
	}

	void Spawn(const char* name) {
		Hash model = GAMEPLAY::GET_HASH_KEY(const_cast<char*>(name));
		STREAMING::REQUEST_MODEL(model);
		for (DWORD start = GetTickCount(); !STREAMING::HAS_MODEL_LOADED(model); WAIT(0)) {
			if (GetTickCount() - start > 3000) return;	// model gagal dimuat
		}
		Ped ped = PLAYER::PLAYER_PED_ID();
		Vector3 pos = ENTITY::GET_ENTITY_COORDS(ped, true);
		Vehicle veh = VEHICLE::CREATE_VEHICLE(model, pos.x, pos.y, pos.z + 1.0f, ENTITY::GET_ENTITY_HEADING(ped), false, false);
		if (veh) {
			PED::SET_PED_INTO_VEHICLE(ped, veh, -1);
			ENTITY::SET_VEHICLE_AS_NO_LONGER_NEEDED(&veh);
		}
		STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(model);
	}

	void GoTo(float x, float y, float z) {
		Vehicle veh = CurrentVehicle();
		Entity target = veh ? veh : PLAYER::PLAYER_PED_ID();
		ENTITY::SET_ENTITY_COORDS(target, x, y, z, false, false, false, true);
	}

	void Weather(const char* type) {
		GAMEPLAY::SET_WEATHER_TYPE_NOW_PERSIST(const_cast<char*>(type));
	}
}

void StoryMode::Loop()
{
	if (NETWORK::NETWORK_IS_SESSION_STARTED())
		fastRun = vehicleGod = autoRepair = engineBoost = slowMotion = infiniteClip =
			smExplosiveAmmo = smFireAmmo = explosiveMelee = moonGravity = smNoRagdoll = fastSwim = nightVision = thermalVision = false;

	Vehicle veh = CurrentVehicle();

	if (fastRun || wasFastRun)
		PLAYER::SET_RUN_SPRINT_MULTIPLIER_FOR_PLAYER(PLAYER::PLAYER_ID(), fastRun ? 1.49f : 1.0f);

	// Kembalikan kendaraan lama ke normal saat pindah kendaraan atau toggle dimatikan
	if (wasVehicleGod && protectedVeh && (!vehicleGod || veh != protectedVeh)) {
		if (ENTITY::DOES_ENTITY_EXIST(protectedVeh))
			ENTITY::SET_ENTITY_INVINCIBLE(protectedVeh, false);
		protectedVeh = 0;
	}
	if (vehicleGod && veh) {
		ENTITY::SET_ENTITY_INVINCIBLE(veh, true);
		protectedVeh = veh;
	}

	if (autoRepair && veh)
		Repair(veh);

	if (wasEngineBoost && boosted && (!engineBoost || veh != boosted)) {
		if (ENTITY::DOES_ENTITY_EXIST(boosted))
			VEHICLE::_SET_VEHICLE_ENGINE_POWER_MULTIPLIER(boosted, 0.0f);
		boosted = 0;
	}
	if (engineBoost && veh) {
		VEHICLE::_SET_VEHICLE_ENGINE_POWER_MULTIPLIER(veh, 50.0f);
		boosted = veh;
	}

	if (slowMotion != wasSlowMotion)
		GAMEPLAY::SET_TIME_SCALE(slowMotion ? 0.4f : 1.0f);

	if (infiniteClip || wasInfiniteClip)
		WEAPON::SET_PED_INFINITE_AMMO_CLIP(PLAYER::PLAYER_PED_ID(), infiniteClip);

	// Efek "this frame" harus dipanggil terus
	if (smExplosiveAmmo) GAMEPLAY::SET_EXPLOSIVE_AMMO_THIS_FRAME(PLAYER::PLAYER_ID());
	if (smFireAmmo) GAMEPLAY::SET_FIRE_AMMO_THIS_FRAME(PLAYER::PLAYER_ID());
	if (explosiveMelee) GAMEPLAY::SET_EXPLOSIVE_MELEE_THIS_FRAME(PLAYER::PLAYER_ID());

	if (moonGravity != wasMoonGravity)
		GAMEPLAY::SET_GRAVITY_LEVEL(moonGravity ? 2 : 0);
	if (smNoRagdoll || wasNoRagdoll)
		PED::SET_PED_CAN_RAGDOLL(PLAYER::PLAYER_PED_ID(), !smNoRagdoll);
	if (fastSwim || wasFastSwim)
		PLAYER::SET_SWIM_MULTIPLIER_FOR_PLAYER(PLAYER::PLAYER_ID(), fastSwim ? 1.49f : 1.0f);
	if (nightVision != wasNightVision)
		GRAPHICS::SET_NIGHTVISION(nightVision);
	if (thermalVision != wasThermalVision)
		GRAPHICS::SET_SEETHROUGH(thermalVision);

	wasMoonGravity = moonGravity;
	wasNoRagdoll = smNoRagdoll;
	wasFastSwim = fastSwim;
	wasNightVision = nightVision;
	wasThermalVision = thermalVision;
	wasFastRun = fastRun;
	wasVehicleGod = vehicleGod;
	wasEngineBoost = engineBoost;
	wasSlowMotion = slowMotion;
	wasInfiniteClip = infiniteClip;
}

void StoryMode::Draw()
{
	Menu::Title("Story Mode");

	if (NETWORK::NETWORK_IS_SESSION_STARTED()) {
		Menu::Option("~r~Tidak tersedia di Online");
		return;
	}

	Menu::Toggle("Lari Cepat", fastRun);
	Menu::Toggle("Peluru Tanpa Reload", infiniteClip);
	Menu::Toggle("Slow Motion", slowMotion);
	Menu::Toggle("Kendaraan Kebal", vehicleGod);
	Menu::Toggle("Auto Repair", autoRepair);
	Menu::Toggle("Boost Mesin", engineBoost);

	Menu::Toggle("Renang Cepat", fastSwim);
	Menu::Toggle("Anti Jatuh (No Ragdoll)", smNoRagdoll);
	Menu::Toggle("Gravitasi Bulan", moonGravity);
	Menu::Toggle("Peluru Ledak", smExplosiveAmmo);
	Menu::Toggle("Peluru Api", smFireAmmo);
	Menu::Toggle("Pukulan Ledak", explosiveMelee);
	Menu::Toggle("Night Vision", nightVision);
	Menu::Toggle("Thermal Vision", thermalVision);

	if (Menu::Option("Spawn: Adder")) Spawn("adder");
	if (Menu::Option("Spawn: Zentorno")) Spawn("zentorno");
	if (Menu::Option("Spawn: Sanchez")) Spawn("sanchez");
	if (Menu::Option("Spawn: Buzzard")) Spawn("buzzard2");
	if (Menu::Option("Spawn: Tank Rhino")) Spawn("rhino");
	if (Menu::Option("Spawn: Lazer Jet")) Spawn("lazer");
	if (Menu::Option("Dorong Kendaraan")) {
		if (Vehicle veh = CurrentVehicle()) VEHICLE::SET_VEHICLE_FORWARD_SPEED(veh, 60.0f);
	}
	if (Menu::Option("Ambil Parasut"))
		WEAPON::GIVE_WEAPON_TO_PED(PLAYER::PLAYER_PED_ID(), GAMEPLAY::GET_HASH_KEY(const_cast<char*>("GADGET_PARACHUTE")), 1, false, false);

	if (Menu::Option("TP: Bandara LS")) GoTo(-1037.0f, -2737.0f, 20.2f);
	if (Menu::Option("TP: Puncak Mount Chiliad")) GoTo(501.8f, 5604.0f, 797.9f);
	if (Menu::Option("TP: Puncak Maze Bank")) GoTo(-75.0f, -818.0f, 326.2f);
	if (Menu::Option("TP: Sandy Shores")) GoTo(1747.0f, 3273.0f, 41.1f);

	if (Menu::Option("Perbaiki + Cuci Kendaraan")) {
		if (Vehicle veh = CurrentVehicle()) Repair(veh);
	}
	if (Menu::Option("Balikkan Kendaraan")) {
		if (Vehicle veh = CurrentVehicle()) VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(veh);
	}
	if (Menu::Option("Waktu: Pagi")) TIME::SET_CLOCK_TIME(7, 0, 0);
	if (Menu::Option("Waktu: Siang")) TIME::SET_CLOCK_TIME(12, 0, 0);
	if (Menu::Option("Waktu: Malam")) TIME::SET_CLOCK_TIME(23, 0, 0);
	if (Menu::Option("Cuaca: Cerah")) Weather("EXTRASUNNY");
	if (Menu::Option("Cuaca: Hujan")) Weather("RAIN");
	if (Menu::Option("Cuaca: Badai")) Weather("THUNDER");
	if (Menu::Option("Cuaca: Salju")) Weather("XMAS");
}
