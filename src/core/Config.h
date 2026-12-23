#pragma once
// Config: simpan / muat pengaturan (ExterCore.ini), hotkey, dan lokasi file.
// Semua file (ini, log, crash log) berada di folder yang sama dengan ExterCore.dll.

namespace Config {
	void Init(HMODULE hModule);			// tentukan folder & daftarkan semua pengaturan
	const std::string& Dir();			// folder DLL (diakhiri backslash)
	std::string Path(const char* fileName);

	void Load();						// baca ExterCore.ini
	void Save();						// tulis ExterCore.ini
	void ResetDefaults();
	void SaveProfile(int slot);			// ExterCore_profile<slot>.ini
	bool LoadProfile(int slot);			// false bila belum ada				// kembalikan semua pengaturan ke nilai awal

	void Bind(const char* section, const char* key, bool* p);
	void Bind(const char* section, const char* key, int* p);
	void Bind(const char* section, const char* key, float* p);

	// Hotkey
	extern int UnloadKey;				// default VK_DELETE
	void BeginKeyCapture(int* target, const char* label);
	bool IsCapturing();
	void PollKeyCapture();				// panggil tiap frame dari loop menu
	std::string KeyName(int vk);
}

// Crash handler & info versi game
namespace Crash {
	void Install(HMODULE hModule);
	void Remove();
	std::string GameVersion();			// versi GTA5.exe, mis. "1.0.3095.0"
}
