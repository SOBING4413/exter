#pragma once
// Fitur tambahan: Self / Vehicle / World / Misc.
// Semua fitur bersifat untuk pemain sendiri atau dunia lokal (tidak menyerang pemain lain).

namespace Extras {

	// dipanggil tiap frame dari main loop (jalankan toggle yang aktif)
	void Loop();

	// gambar submenu (dipanggil dari switch di Menu.cpp)
	void DrawSelf();
	void DrawVehicle();
	void DrawWorld();
	void DrawMisc();

	// --- Self ---
	extern bool HealthRegen;
	extern bool BulletProof, FireProof, ExplosionProof, MeleeProof;
	extern bool PoliceIgnore, EveryoneIgnore;
	extern bool FastSwim, FastWalk;
	extern bool GhostAlpha;
	extern bool MeleeDamageBoost;

	// --- Vehicle ---
	extern bool EnginePower;
	extern bool AutoRepair;
	extern bool RainbowVehicle;
	extern bool StrongVehicle;
	extern bool SeatBelt;
	extern bool SpeedBoostKey;

	// --- World ---
	extern bool FreezeTime;
	extern bool NoTraffic, NoPeds;
	extern bool HideHud, HideRadar;

	// --- Misc ---
	extern bool ShowCoords;

	// aksi sekali tekan
	void MaxUpgradeVehicle();
	void SetPlateFromKeyboard();
	void SpawnVehicleByName();
	void SetWeather(const char* name);
	void ClearAreaAroundPlayer(float radius);
	void RandomizeVehicleColor();
}
