#pragma once
// Fitur tambahan v2: katalog kendaraan, weapon tint/attachment, teleport lokasi + slot,
// ganti skin, slow motion, kecepatan noclip, jam cepat, overlay info.
// Semuanya untuk pemain sendiri / dunia lokal.

namespace More {
	void Loop();					// dipanggil tiap frame

	// gambar submenu
	void DrawVehicleCategories();
	void DrawVehicleCatalog();
	void DrawWeaponMods();
	void DrawTeleportLocations();
	void DrawTeleportSlots();
	void DrawSkins();
	void DrawTimeSpeed();
	void DrawOverlay();
	void DrawProfiles();

	void RegisterConfig();			// daftarkan pengaturan ke Config
	void Shutdown();				// kembalikan time scale dll saat unload

	bool SpawnVehicleByModel(const char* model);	// dipakai skrip Lua; false bila model tidak valid
	extern float NoClipSpeed;
	extern bool AutoArmor;			// armor otomatis terisi saat < 50
	extern bool AutoTPWaypoint;		// teleport otomatis ke waypoint saat dipasang
	void TeleportToObjective();		// teleport ke blip objective misi (jika ada)
	void RefillCurrentAmmo();		// isi penuh amunisi senjata yang dipegang
}
