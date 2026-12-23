#include "stdafx.h"
#include "Extras.h"

namespace Extras {

	bool HealthRegen = false;
	bool BulletProof = false, FireProof = false, ExplosionProof = false, MeleeProof = false;
	bool PoliceIgnore = false, EveryoneIgnore = false;
	bool FastSwim = false, FastWalk = false;
	bool GhostAlpha = false;
	bool MeleeDamageBoost = false;

	bool EnginePower = false;
	bool AutoRepair = false;
	bool RainbowVehicle = false;
	bool StrongVehicle = false;
	bool SeatBelt = false;
	bool SpeedBoostKey = false;

	bool FreezeTime = false;
	bool NoTraffic = false, NoPeds = false;
	bool HideHud = false, HideRadar = false;

	bool ShowCoords = false;

	static int clockHour = 12;
	static int wantedLevel = 0;

	static Vehicle CurrentVehicle()
	{
		Ped me = PLAYER::PLAYER_PED_ID();
		return PED::IS_PED_IN_ANY_VEHICLE(me, 0) ? PED::GET_VEHICLE_PED_IS_USING(me) : 0;
	}

	// ------------------------------------------------------------
	// Aksi sekali tekan
	// ------------------------------------------------------------
	void MaxUpgradeVehicle()
	{
		Vehicle v = CurrentVehicle();
		if (!v) { notifyleft("Not in vehicle"); return; }
		VEHICLE::SET_VEHICLE_MOD_KIT(v, 0);
		for (int type = 0; type <= 16; type++)		// mod biasa (spoiler..armor)
		{
			int n = VEHICLE::GET_NUM_VEHICLE_MODS(v, type);
			if (n > 0) VEHICLE::SET_VEHICLE_MOD(v, type, n - 1, false);
		}
		for (int type = 23; type <= 24; type++)		// roda depan/belakang (motor)
		{
			int n = VEHICLE::GET_NUM_VEHICLE_MODS(v, type);
			if (n > 0) VEHICLE::SET_VEHICLE_MOD(v, type, n - 1, false);
		}
		VEHICLE::TOGGLE_VEHICLE_MOD(v, 17, true);	// turbo-ish (nitrous slot)
		VEHICLE::TOGGLE_VEHICLE_MOD(v, 18, true);	// turbo
		VEHICLE::TOGGLE_VEHICLE_MOD(v, 19, true);	// 
		VEHICLE::TOGGLE_VEHICLE_MOD(v, 22, true);	// xenon
		notifyleft("Vehicle upgraded");
	}

	void SetPlateFromKeyboard()
	{
		Vehicle v = CurrentVehicle();
		if (!v) { notifyleft("Not in vehicle"); return; }
		std::string t = show_keyboard("FMMC_KEY_TIP", "EXTERCOR");
		if (t.empty()) return;
		if (t.size() > 8) t.resize(8);					// plat maksimal 8 karakter
		VEHICLE::SET_VEHICLE_NUMBER_PLATE_TEXT(v, &t[0]);
	}

	void SpawnVehicleByName()
	{
		std::string name = show_keyboard("FMMC_KEY_TIP", "adder");
		if (name.empty()) return;
		Hash model = GAMEPLAY::GET_HASH_KEY(&name[0]);
		if (!STREAMING::IS_MODEL_VALID(model) || !STREAMING::IS_MODEL_A_VEHICLE(model))
		{
			notifyleft("Invalid vehicle model");
			return;
		}
		spawnVehicle(model);	// dari Online.cpp (sudah ada timeout load model)
	}

	void SetWeather(const char* name)
	{
		std::string w = name;
		GAMEPLAY::CLEAR_WEATHER_TYPE_PERSIST();
		GAMEPLAY::SET_WEATHER_TYPE_NOW_PERSIST(&w[0]);
	}

	void ClearAreaAroundPlayer(float radius)
	{
		Vector3 p = ENTITY::GET_ENTITY_COORDS(PLAYER::PLAYER_PED_ID(), true);
		GAMEPLAY::CLEAR_AREA_OF_VEHICLES(p.x, p.y, p.z, radius, false, false, false, false, false);
		GAMEPLAY::CLEAR_AREA_OF_PEDS(p.x, p.y, p.z, radius, 1);
		GAMEPLAY::CLEAR_AREA_OF_COPS(p.x, p.y, p.z, radius, 0);
		GAMEPLAY::CLEAR_AREA_OF_OBJECTS(p.x, p.y, p.z, radius, 0);
		notifyleft("Area cleared");
	}

	void RandomizeVehicleColor()
	{
		Vehicle v = CurrentVehicle();
		if (!v) { notifyleft("Not in vehicle"); return; }
		VEHICLE::SET_VEHICLE_CUSTOM_PRIMARY_COLOUR(v, rand() % 256, rand() % 256, rand() % 256);
		VEHICLE::SET_VEHICLE_CUSTOM_SECONDARY_COLOUR(v, rand() % 256, rand() % 256, rand() % 256);
	}

	// ------------------------------------------------------------
	// Loop: hanya mengubah state saat toggle berubah, kecuali yang memang harus per-frame
	// ------------------------------------------------------------
	void Loop()
	{
		Ped me = PLAYER::PLAYER_PED_ID();
		Player pl = PLAYER::PLAYER_ID();

		// Health regen: +1 HP per frame sampai penuh
		if (HealthRegen && ENTITY::GET_ENTITY_HEALTH(me) < ENTITY::GET_ENTITY_MAX_HEALTH(me) && !ENTITY::IS_ENTITY_DEAD(me))
			ENTITY::SET_ENTITY_HEALTH(me, ENTITY::GET_ENTITY_HEALTH(me) + 1);

		// Proofs: hanya ditulis saat salah satu flag berubah (hindari menimpa fitur lain tiap frame)
		static bool lb = false, lf = false, le = false, lm = false;
		if (BulletProof != lb || FireProof != lf || ExplosionProof != le || MeleeProof != lm)
		{
			ENTITY::SET_ENTITY_PROOFS(me, BulletProof, FireProof, ExplosionProof, false, MeleeProof, false, false, false);
			lb = BulletProof; lf = FireProof; le = ExplosionProof; lm = MeleeProof;
		}

		static bool lastPolice = false, lastEveryone = false;
		if (PoliceIgnore != lastPolice) { PLAYER::SET_POLICE_IGNORE_PLAYER(pl, PoliceIgnore); lastPolice = PoliceIgnore; }
		if (EveryoneIgnore != lastEveryone) { PLAYER::SET_EVERYONE_IGNORE_PLAYER(pl, EveryoneIgnore); lastEveryone = EveryoneIgnore; }

		static bool lastSwim = false, lastWalk = false;
		if (FastSwim != lastSwim) { PLAYER::SET_SWIM_MULTIPLIER_FOR_PLAYER(pl, FastSwim ? 1.49f : 1.0f); lastSwim = FastSwim; }
		if (FastWalk != lastWalk) { PED::SET_PED_MOVE_RATE_OVERRIDE(me, FastWalk ? 1.5f : 1.0f); lastWalk = FastWalk; }

		static bool lastGhost = false;
		if (GhostAlpha != lastGhost)
		{
			if (GhostAlpha) ENTITY::SET_ENTITY_ALPHA(me, 100, false);
			else ENTITY::RESET_ENTITY_ALPHA(me);
			lastGhost = GhostAlpha;
		}

		static bool lastMelee = false;
		if (MeleeDamageBoost != lastMelee) { PLAYER::SET_PLAYER_MELEE_WEAPON_DAMAGE_MODIFIER(pl, MeleeDamageBoost ? 10.0f : 1.0f); lastMelee = MeleeDamageBoost; }

		// --- Vehicle ---
		Vehicle v = CurrentVehicle();
		static Vehicle powerVeh = 0;
		if (v && EnginePower)
		{
			VEHICLE::_SET_VEHICLE_ENGINE_POWER_MULTIPLIER(v, 40.0f);
			VEHICLE::_SET_VEHICLE_ENGINE_TORQUE_MULTIPLIER(v, 5.0f);
			powerVeh = v;
		}
		else if (powerVeh)
		{
			if (ENTITY::DOES_ENTITY_EXIST(powerVeh))
			{
				VEHICLE::_SET_VEHICLE_ENGINE_POWER_MULTIPLIER(powerVeh, 1.0f);
				VEHICLE::_SET_VEHICLE_ENGINE_TORQUE_MULTIPLIER(powerVeh, 1.0f);
			}
			powerVeh = 0;
		}

		if (v && AutoRepair && VEHICLE::GET_VEHICLE_ENGINE_HEALTH(v) < 999.0f)
		{
			VEHICLE::SET_VEHICLE_FIXED(v);
			VEHICLE::SET_VEHICLE_DEFORMATION_FIXED(v);
		}

		if (v && RainbowVehicle)
		{
			static int hue = 0;
			hue = (hue + 3) % 768;
			int seg = hue / 256, k = hue % 256, r = 0, g = 0, b = 0;
			if (seg == 0) { r = 255 - k; g = k; }
			else if (seg == 1) { g = 255 - k; b = k; }
			else { b = 255 - k; r = k; }
			VEHICLE::SET_VEHICLE_CUSTOM_PRIMARY_COLOUR(v, r, g, b);
			VEHICLE::SET_VEHICLE_CUSTOM_SECONDARY_COLOUR(v, r, g, b);
		}

		static bool lastStrong = false;
		if (v && StrongVehicle != lastStrong) { VEHICLE::SET_VEHICLE_STRONG(v, StrongVehicle); lastStrong = StrongVehicle; }

		static bool lastBelt = false;
		if (SeatBelt != lastBelt) { PED::SET_PED_CAN_BE_KNOCKED_OFF_VEHICLE(me, SeatBelt ? 1 : 0); lastBelt = SeatBelt; }

		// Speed boost: tahan Shift saat menyetir
		if (v && SpeedBoostKey && IsKeyPressed(VK_LSHIFT))
		{
			float spd = ENTITY::GET_ENTITY_SPEED(v);
			if (spd < 120.0f) VEHICLE::SET_VEHICLE_FORWARD_SPEED(v, spd + 1.0f);
		}

		// --- World ---
		static bool lastFreeze = false;
		if (FreezeTime != lastFreeze) { TIME::PAUSE_CLOCK(FreezeTime); lastFreeze = FreezeTime; }

		static bool lastHud = false, lastRadar = false;
		if (HideHud) UI::DISPLAY_HUD(false);
		else if (lastHud) UI::DISPLAY_HUD(true);
		lastHud = HideHud;
		if (HideRadar) UI::DISPLAY_RADAR(false);
		else if (lastRadar) UI::DISPLAY_RADAR(true);
		lastRadar = HideRadar;

		if (NoTraffic)
		{
			VEHICLE::SET_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(0.0f);
			VEHICLE::SET_RANDOM_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(0.0f);
			VEHICLE::SET_PARKED_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(0.0f);
		}
		if (NoPeds)
		{
			PED::SET_PED_DENSITY_MULTIPLIER_THIS_FRAME(0.0f);
			PED::SET_SCENARIO_PED_DENSITY_MULTIPLIER_THIS_FRAME(0.0f, 0.0f);
		}

		// --- Misc: koordinat di layar ---
		if (ShowCoords)
		{
			Vector3 p = ENTITY::GET_ENTITY_COORDS(me, true);
			char buf[96];
			sprintf_s(buf, "X: %.1f  Y: %.1f  Z: %.1f  H: %.0f", p.x, p.y, p.z, ENTITY::GET_ENTITY_HEADING(me));
			Menu::Drawing::Text(buf, { 255, 255, 255, 255, 0 }, { 0.5f, 0.01f }, { 0.4f, 0.4f }, true);
		}
	}

	// ------------------------------------------------------------
	// Submenu
	// ------------------------------------------------------------
	void DrawSelf()
	{
		Menu::Title("Self Extras");
		Menu::Toggle("Health Regen", HealthRegen);
		Menu::Toggle("Bullet Proof", BulletProof);
		Menu::Toggle("Fire Proof", FireProof);
		Menu::Toggle("Explosion Proof", ExplosionProof);
		Menu::Toggle("Melee Proof", MeleeProof);
		Menu::Toggle("Police Ignore Me", PoliceIgnore);
		Menu::Toggle("Everyone Ignore Me", EveryoneIgnore);
		Menu::Toggle("Fast Swim", FastSwim);
		Menu::Toggle("Fast Walk", FastWalk);
		Menu::Toggle("Semi Transparent", GhostAlpha);
		Menu::Toggle("Melee Damage x10", MeleeDamageBoost);
		if (Menu::Int("Wanted Level", wantedLevel, 0, 5))
		{
			if (IsKeyPressed(VK_NUMPAD5))
			{
				PLAYER::SET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID(), wantedLevel, false);
				PLAYER::SET_PLAYER_WANTED_LEVEL_NOW(PLAYER::PLAYER_ID(), false);
			}
		}
		if (Menu::Option("Clear Wanted Level")) { PLAYER::CLEAR_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID()); wantedLevel = 0; }
		if (Menu::Option("Clear Tasks")) { AI::CLEAR_PED_TASKS_IMMEDIATELY(PLAYER::PLAYER_PED_ID()); }
	}

	void DrawVehicle()
	{
		Menu::Title("Vehicle Extras");
		Menu::Toggle("Engine Power Boost", EnginePower);
		Menu::Toggle("Auto Repair", AutoRepair);
		Menu::Toggle("Rainbow Color", RainbowVehicle);
		Menu::Toggle("Strong Vehicle", StrongVehicle);
		Menu::Toggle("Seat Belt", SeatBelt);
		Menu::Toggle("Speed Boost (hold Shift)", SpeedBoostKey);
		if (Menu::Option("Max Upgrade")) { MaxUpgradeVehicle(); }
		if (Menu::Option("Random Color")) { RandomizeVehicleColor(); }
		if (Menu::Option("Set License Plate")) { SetPlateFromKeyboard(); }
		if (Menu::Option("Spawn Vehicle By Name")) { SpawnVehicleByName(); }
		if (Menu::Option("Start Engine"))
		{
			Vehicle v = CurrentVehicle();
			if (v) VEHICLE::SET_VEHICLE_ENGINE_ON(v, true, true, false);
		}
	}

	void DrawWorld()
	{
		Menu::Title("World");
		if (Menu::Int("Hour", clockHour, 0, 23))
		{
			if (IsKeyPressed(VK_NUMPAD5)) TIME::SET_CLOCK_TIME(clockHour, 0, 0);
		}
		Menu::Toggle("Freeze Time", FreezeTime);
		Menu::Toggle("No Traffic", NoTraffic);
		Menu::Toggle("No Peds", NoPeds);
		if (Menu::Option("Weather: Clear")) { SetWeather("CLEAR"); }
		if (Menu::Option("Weather: Extra Sunny")) { SetWeather("EXTRASUNNY"); }
		if (Menu::Option("Weather: Clouds")) { SetWeather("CLOUDS"); }
		if (Menu::Option("Weather: Overcast")) { SetWeather("OVERCAST"); }
		if (Menu::Option("Weather: Rain")) { SetWeather("RAIN"); }
		if (Menu::Option("Weather: Thunder")) { SetWeather("THUNDER"); }
		if (Menu::Option("Weather: Fog")) { SetWeather("FOGGY"); }
		if (Menu::Option("Weather: Snow")) { SetWeather("SNOW"); }
		if (Menu::Option("Weather: Xmas")) { SetWeather("XMAS"); }
		if (Menu::Option("Clear Area (100m)")) { ClearAreaAroundPlayer(100.0f); }
	}

	void DrawMisc()
	{
		Menu::Title("Misc");
		Menu::Toggle("Show Coordinates", ShowCoords);
		Menu::Toggle("Hide HUD", HideHud);
		Menu::Toggle("Hide Radar", HideRadar);
		if (Menu::Option("Copy Coords To Log"))
		{
			Vector3 p = ENTITY::GET_ENTITY_COORDS(PLAYER::PLAYER_PED_ID(), true);
			Log::Msg("Coords: %.2f, %.2f, %.2f", p.x, p.y, p.z);
			notifyleft("Coords written to console log");
		}
	}
}
