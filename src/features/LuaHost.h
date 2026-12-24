#pragma once
// Dukungan skrip Lua (seperti YimMenu): taruh file .lua di folder "scripts" di samping ExterCore.dll.
// Setiap skrip otomatis jadi submenu di paling bawah Menu Utama ("Lua Scripts").
// Sandbox: tanpa io/os/package/debug, batas instruksi + memori per skrip, API terkurasi (diri sendiri / kendaraan / dunia).

namespace LuaHost {
	void Loop();					// tiap frame: muat skrip (sekali) dan jalankan on_tick
	void Reload();					// muat ulang semua skrip
	void Shutdown();				// tutup semua state Lua
	int  Count();					// jumlah skrip termuat
	bool Available();				// false bila Lua belum terpasang saat build

	void DrawScriptList();			// submenu "Lua Scripts"
	void DrawScript();				// submenu satu skrip
}
