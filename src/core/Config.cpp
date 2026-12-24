#include "stdafx.h"
#include "Config.h"
#include "Online.h"
#include <vector>

namespace {
	enum class T { Bool, Int, Float };
	struct Entry { const char* sec; const char* key; T type; void* ptr; union { bool b; int i; float f; } def; };
	std::vector<Entry> g_entries;
	std::string g_dir;
	bool g_registered = false;

	int* g_captureTarget = nullptr;
	std::string g_captureLabel;
	DWORD g_captureStart = 0;
}

int Config::UnloadKey = VK_DELETE;

const std::string& Config::Dir() { return g_dir; }
std::string Config::Path(const char* fileName) { return g_dir + fileName; }

void Config::Bind(const char* s, const char* k, bool* p) { Entry e{ s, k, T::Bool, p }; e.def.b = *p; g_entries.push_back(e); }
void Config::Bind(const char* s, const char* k, int* p) { Entry e{ s, k, T::Int, p }; e.def.i = *p; g_entries.push_back(e); }
void Config::Bind(const char* s, const char* k, float* p) { Entry e{ s, k, T::Float, p }; e.def.f = *p; g_entries.push_back(e); }

void Config::Init(HMODULE hModule)
{
	char buf[MAX_PATH] = {};
	if (GetModuleFileNameA(hModule, buf, MAX_PATH)) {
		g_dir = buf;
		size_t slash = g_dir.find_last_of("\\/");
		g_dir = slash == std::string::npos ? std::string() : g_dir.substr(0, slash + 1);
	}
	if (g_registered) return;
	g_registered = true;

	// ---- Menu ----
	Bind("Menu", "Scrollbar", &Menu::Settings::scrollbar);
	Bind("Menu", "PosX", &Menu::Settings::menuX);
	Bind("Menu", "ToggleStyle", &ToggleSwitch);
	Bind("Menu", "RainbowMenu", &Features::rainbowmenu);
	Bind("Menu", "AnimSpeed", &Menu::Settings::animSpeed);
	Bind("Menu", "ToggleNotify", &Menu::Settings::toggleNotify);
	Bind("Menu", "ControllerInput", &Menu::Settings::controllerinput);
	Bind("Theme", "TitleR", &Menu::Settings::titleRect.r);
	Bind("Theme", "TitleG", &Menu::Settings::titleRect.g);
	Bind("Theme", "TitleB", &Menu::Settings::titleRect.b);
	Bind("Theme", "ScrollR", &Menu::Settings::scroller.r);
	Bind("Theme", "ScrollG", &Menu::Settings::scroller.g);
	Bind("Theme", "ScrollB", &Menu::Settings::scroller.b);
	Bind("Theme", "ScrollA", &Menu::Settings::scroller.a);

	// ---- Hotkey ----
	Bind("Hotkeys", "OpenMenu", &Menu::Settings::m_OpenKey);
	Bind("Hotkeys", "Unload", &Config::UnloadKey);

	// ---- Fitur untuk diri sendiri / kendaraan / dunia (aman dipulihkan) ----
	Bind("Self", "GodMode", &GodMode);
	Bind("Self", "InfiniteAmmo", &InfiniteAmmo);
	Bind("Self", "SuperRun", &SuperRun);
	Bind("Self", "SuperRunSpeed", &SuperRunSpeed);
	Bind("Self", "NoRagdoll", &NoRagdoll);
	Bind("Self", "InfiniteStamina", &InfiniteStamina);
	Bind("Self", "NoRecoil", &NoRecoil);
	Bind("Self", "InfiniteRoll", &InfiniteRoll);
	Bind("Vehicle", "VehicleGodMode", &VehicleGodMode);
	Bind("Weapon", "CustomDamage", &CustomDamage);
	Bind("Weapon", "DamageIndex", &DamageIndex);

	Bind("Extras", "HealthRegen", &Extras::HealthRegen);
	Bind("Extras", "BulletProof", &Extras::BulletProof);
	Bind("Extras", "FireProof", &Extras::FireProof);
	Bind("Extras", "ExplosionProof", &Extras::ExplosionProof);
	Bind("Extras", "MeleeProof", &Extras::MeleeProof);
	Bind("Extras", "PoliceIgnore", &Extras::PoliceIgnore);
	Bind("Extras", "EveryoneIgnore", &Extras::EveryoneIgnore);
	Bind("Extras", "FastSwim", &Extras::FastSwim);
	Bind("Extras", "FastWalk", &Extras::FastWalk);
	Bind("Extras", "GhostAlpha", &Extras::GhostAlpha);
	Bind("Extras", "MeleeDamageBoost", &Extras::MeleeDamageBoost);
	Bind("Extras", "EnginePower", &Extras::EnginePower);
	Bind("Extras", "AutoRepair", &Extras::AutoRepair);
	Bind("Extras", "RainbowVehicle", &Extras::RainbowVehicle);
	Bind("Extras", "StrongVehicle", &Extras::StrongVehicle);
	Bind("Extras", "SeatBelt", &Extras::SeatBelt);
	Bind("Extras", "SpeedBoostKey", &Extras::SpeedBoostKey);
	Bind("Extras", "FreezeTime", &Extras::FreezeTime);
	Bind("Extras", "NoTraffic", &Extras::NoTraffic);
	Bind("Extras", "NoPeds", &Extras::NoPeds);
	Bind("Extras", "HideHud", &Extras::HideHud);
	Bind("Extras", "HideRadar", &Extras::HideRadar);
	Bind("Extras", "ShowCoords", &Extras::ShowCoords);
	More::RegisterConfig();
	Plus::RegisterConfig();
	Quick::RegisterConfig();
}

static bool LoadFrom(const std::string& file);
static void SaveTo(const std::string& file);

void Config::Load()
{
	std::string file = Path(Mod_Menu_Name ".ini");
	if (!LoadFrom(file))
		Log::Msg("Config belum ada, memakai pengaturan awal (dibuat saat Save).");
}

static bool LoadFrom(const std::string& file)
{
	if (GetFileAttributesA(file.c_str()) == INVALID_FILE_ATTRIBUTES) return false;
	char buf[64];
	for (auto& e : g_entries) {
		GetPrivateProfileStringA(e.sec, e.key, "", buf, sizeof(buf), file.c_str());
		if (!buf[0]) continue;		// kunci tidak ada -> pertahankan nilai awal
		switch (e.type) {
		case T::Bool:  *(bool*)e.ptr = (buf[0] == '1' || buf[0] == 't' || buf[0] == 'T'); break;
		case T::Int:   *(int*)e.ptr = atoi(buf); break;
		case T::Float: *(float*)e.ptr = (float)atof(buf); break;
		}
	}
	// validasi nilai agar config rusak tidak membuat menu tak bisa dipakai
	if (Menu::Settings::animSpeed < 0.25f || Menu::Settings::animSpeed > 4.0f) Menu::Settings::animSpeed = 1.0f;
	if (Menu::Settings::menuX < 0.12f || Menu::Settings::menuX > 0.88f) Menu::Settings::menuX = 0.75f;
	if (ToggleSwitch < 1 || ToggleSwitch > 3) ToggleSwitch = 1;
	if (Menu::Settings::m_OpenKey <= 6 || Menu::Settings::m_OpenKey > 254) Menu::Settings::m_OpenKey = VK_MULTIPLY;
	if (Config::UnloadKey <= 6 || Config::UnloadKey > 254) Config::UnloadKey = VK_DELETE;
	Log::Msg("Config dimuat: %s", file.c_str());
	return true;
}

void Config::Save() { SaveTo(Path(Mod_Menu_Name ".ini")); }

static void SaveTo(const std::string& file)
{
	char buf[64];
	for (auto& e : g_entries) {
		switch (e.type) {
		case T::Bool:  strcpy_s(buf, *(bool*)e.ptr ? "1" : "0"); break;
		case T::Int:   sprintf_s(buf, "%d", *(int*)e.ptr); break;
		case T::Float: sprintf_s(buf, "%.3f", *(float*)e.ptr); break;
		}
		WritePrivateProfileStringA(e.sec, e.key, buf, file.c_str());
	}
	Log::Msg("Config disimpan: %s", file.c_str());
}

void Config::SaveProfile(int slot) { SaveTo(Path(("ExterCore_profile" + std::to_string(slot) + ".ini").c_str())); }
bool Config::LoadProfile(int slot) { return LoadFrom(Path(("ExterCore_profile" + std::to_string(slot) + ".ini").c_str())); }

void Config::ResetDefaults()
{
	for (auto& e : g_entries) {
		switch (e.type) {
		case T::Bool:  *(bool*)e.ptr = e.def.b; break;
		case T::Int:   *(int*)e.ptr = e.def.i; break;
		case T::Float: *(float*)e.ptr = e.def.f; break;
		}
	}
}

// ---------------- Hotkey ----------------
std::string Config::KeyName(int vk)
{
	char name[64] = {};
	UINT sc = MapVirtualKeyA(vk, MAPVK_VK_TO_VSC);
	LONG lp = (LONG)(sc << 16);
	if (vk >= VK_PRIOR && vk <= VK_DELETE) lp |= (1 << 24);	// extended key
	if (GetKeyNameTextA(lp, name, sizeof(name)) > 0) return name;
	sprintf_s(name, "VK 0x%02X", vk);
	return name;
}

void Config::BeginKeyCapture(int* target, const char* label)
{
	g_captureTarget = target;
	g_captureLabel = label;
	g_captureStart = GetTickCount();
	notifyleft(Menu::Tools::StringToChar(std::string("~y~Tekan tombol baru untuk ~w~") + label + " ~y~(ESC = batal)"));
}

bool Config::IsCapturing() { return g_captureTarget != nullptr; }

void Config::PollKeyCapture()
{
	if (!g_captureTarget) return;
	if (GetTickCount() - g_captureStart < 400) return;		// abaikan tombol "Pilih" yang masih tertahan
	if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) {
		g_captureTarget = nullptr;
		notifyleft((char*)"~r~Dibatalkan");
		return;
	}
	for (int vk = 7; vk < 255; vk++) {
		if (vk == VK_ESCAPE || vk == VK_SHIFT || vk == VK_CONTROL || vk == VK_MENU) continue;
		if (GetAsyncKeyState(vk) & 0x8000) {
			*g_captureTarget = vk;
			notifyleft(Menu::Tools::StringToChar(std::string("~g~") + g_captureLabel + " = ~w~" + KeyName(vk)));
			g_captureTarget = nullptr;
			return;
		}
	}
}
