#include "stdafx.h"
#include <deque>
#include <string>
#include <vector>
#include <algorithm>
#include <cctype>

namespace Quick {
	namespace {
		enum Kind { K_MENU, K_TOGGLE, K_ACTION };
		struct Item
		{
			std::string label, keys, cfgKey;
			Kind kind = K_ACTION;
			SubMenus menu = mainmenu;
			bool* flag = nullptr;
			void (*fn)() = nullptr;
			bool fav = false;
		};
		std::deque<Item> g_items;
		std::string g_query;

		void AddMenu(const char* label, const char* keys, SubMenus m)
		{ g_items.emplace_back(); Item& i = g_items.back(); i.label = label; i.keys = keys; i.kind = K_MENU; i.menu = m; }
		void AddToggle(const char* label, const char* keys, bool* f)
		{ g_items.emplace_back(); Item& i = g_items.back(); i.label = label; i.keys = keys; i.kind = K_TOGGLE; i.flag = f; }
		void AddAction(const char* label, const char* keys, void (*fn)())
		{ g_items.emplace_back(); Item& i = g_items.back(); i.label = label; i.keys = keys; i.kind = K_ACTION; i.fn = fn; }

		std::string Lower(std::string s) { for (char& c : s) c = (char)tolower((unsigned char)c); return s; }

		void Build()
		{
			if (!g_items.empty()) return;
			// ---- menu ----
			AddMenu("Local", "player lokal godmode", Local);
			AddMenu("Self Options", "diri sendiri player", OnlineSelfMenu);
			AddMenu("Extras: Self", "player proof tambahan", ExtrasSelfMenu);
			AddMenu("Skin Changer", "skin ganti karakter model", SkinMenu);
			AddMenu("Weapons", "senjata weapon", weapon);
			AddMenu("Tint & Attachment", "senjata tint attachment suppressor scope", WeaponModsMenu);
			AddMenu("Spawn Vehicle", "kendaraan mobil spawn katalog", VehicleSpawnMenu);
			AddMenu("Vehicle Options", "kendaraan mobil opsi", OnlineVehicleMenu);
			AddMenu("Extras: Vehicle", "kendaraan mobil tambahan", ExtrasVehicleMenu);
			AddMenu("Drift & Neon", "drift neon lampu kendaraan", PlusVehicleMenu);
			AddMenu("Animasi & Gaya Jalan", "animasi scenario walk gaya jalan", PlusAnimMenu);
			AddMenu("Teleport", "teleport pindah", teleport);
			AddMenu("Lokasi Populer", "teleport lokasi tempat", TeleportListMenu);
			AddMenu("Slot Posisi", "teleport simpan posisi slot", TeleportSlotMenu);
			AddMenu("Time & Speed", "waktu jam slow motion kecepatan noclip", TimeSpeedMenu);
			AddMenu("Extras: World", "dunia cuaca lalu lintas", ExtrasWorldMenu);
			AddMenu("Extras: Misc", "hud radar koordinat", ExtrasMiscMenu);
			AddMenu("Kamera & Cuaca Lanjutan", "freecam kamera kepadatan hujan angin", PlusWorldMenu);
			AddMenu("Story Mode", "cerita story offline", StoryModeMenu);
			AddMenu("Story Extra", "cerita story tambahan", StoryExtraMenu);
			AddMenu("Recovery", "recovery rp", Recovery);
			AddMenu("Protections", "proteksi anti kick", ProtectionMenu);
			AddMenu("Settings", "pengaturan", Settings);
			AddMenu("Tema Warna", "tema warna theme", ThemeMenu);
			AddMenu("Editor Warna", "warna editor tema rgb transparansi", ThemeEditorMenu);
			AddMenu("Hotkey", "tombol key bind", HotkeyMenu);
			AddMenu("Overlay Info", "fps speed overlay", OverlayMenu);
			AddMenu("HUD & Crosshair", "hud crosshair jam arah waypoint", PlusHudMenu);
			AddMenu("Profil Pengaturan", "profil simpan muat", ProfileMenu);
			AddMenu("Lua Scripts", "lua skrip script", LuaScriptsMenu);
			// ---- toggle ----
			AddToggle("Godmode", "kebal god mode", &::Godmode);
			AddToggle("Super Jump", "lompat tinggi", &::SuperJump);
			AddToggle("Invisible", "tak terlihat transparan", &::Invisible);
			AddToggle("Never Wanted", "polisi wanted bintang", &::NeverWanted);
			AddToggle("No Ragdoll", "jatuh ragdoll", &::NoRagdoll);
			AddToggle("Infinite Stamina", "stamina lari", &::InfiniteStamina);
			AddToggle("Health Regen", "darah regen sembuh", &Extras::HealthRegen);
			AddToggle("Bullet Proof", "kebal peluru", &Extras::BulletProof);
			AddToggle("Fire Proof", "kebal api", &Extras::FireProof);
			AddToggle("Explosion Proof", "kebal ledakan", &Extras::ExplosionProof);
			AddToggle("Melee Proof", "kebal pukulan", &Extras::MeleeProof);
			AddToggle("Police Ignore Me", "polisi abaikan", &Extras::PoliceIgnore);
			AddToggle("Fast Swim", "renang cepat", &Extras::FastSwim);
			AddToggle("Fast Walk", "jalan cepat lari", &Extras::FastWalk);
			AddToggle("Auto Armor", "armor otomatis rompi", &More::AutoArmor);
			AddToggle("Auto TP ke Waypoint", "teleport otomatis waypoint", &More::AutoTPWaypoint);
			AddToggle("Infinite Ammo", "peluru tak habis amunisi", &::InfiniteAmmo);
			AddToggle("Infinite Clip", "magazen tanpa reload", &::Infinify_Ammo);
			AddToggle("Explosive Ammo", "peluru ledak", &::ExplosiveAmmo);
			AddToggle("No Recoil", "recoil tanpa hentakan", &::NoRecoil);
			AddToggle("Rapid Fire", "tembak cepat", &::RapidFireFlag);
			AddToggle("Custom Damage", "damage senjata", &::CustomDamage);
			AddToggle("Vehicle Godmode", "kendaraan kebal", &::VehicleGodMode);
			AddToggle("Engine Power Boost", "mesin tenaga", &Extras::EnginePower);
			AddToggle("Auto Repair", "perbaiki otomatis kendaraan", &Extras::AutoRepair);
			AddToggle("Rainbow Color", "warna pelangi kendaraan", &Extras::RainbowVehicle);
			AddToggle("Strong Vehicle", "kendaraan kuat", &Extras::StrongVehicle);
			AddToggle("Seat Belt", "sabuk pengaman", &Extras::SeatBelt);
			AddToggle("Speed Boost (hold Shift)", "nitro boost kecepatan", &Extras::SpeedBoostKey);
			AddToggle("Drift Mode", "drift grip", &Plus::DriftMode);
			AddToggle("Freecam", "kamera bebas", &Plus::Freecam);
			AddToggle("Freeze Time", "waktu berhenti", &Extras::FreezeTime);
			AddToggle("No Traffic", "tanpa lalu lintas mobil", &Extras::NoTraffic);
			AddToggle("No Peds", "tanpa pejalan", &Extras::NoPeds);
			AddToggle("Hide HUD", "sembunyikan hud", &Extras::HideHud);
			AddToggle("Hide Radar", "sembunyikan radar minimap", &Extras::HideRadar);
			AddToggle("Show Coordinates", "koordinat posisi", &Extras::ShowCoords);
			// ---- aksi ----
			AddAction("Give All Weapons", "semua senjata", +[]() { GiveAllWeaponsNow(); });
			AddAction("Isi Amunisi Penuh", "amunisi isi peluru", +[]() { More::RefillCurrentAmmo(); });
			AddAction("Teleport ke Waypoint", "teleport waypoint peta", +[]() { TeleportToWaypoint(); });
			AddAction("Teleport ke Objective", "teleport objective misi", +[]() { More::TeleportToObjective(); });
			AddAction("Sembuhkan (Health + Armor)", "heal darah armor", +[]() {
				Ped me = PLAYER::PLAYER_PED_ID();
				ENTITY::SET_ENTITY_HEALTH(me, ENTITY::GET_ENTITY_MAX_HEALTH(me));
				PED::SET_PED_ARMOUR(me, 100);
			});
			AddAction("Clear Wanted Level", "hapus wanted polisi", +[]() { PLAYER::CLEAR_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID()); });
			AddAction("Perbaiki Kendaraan", "repair fix mobil", +[]() {
				Ped me = PLAYER::PLAYER_PED_ID();
				if (PED::IS_PED_IN_ANY_VEHICLE(me, false)) VEHICLE::SET_VEHICLE_FIXED(PED::GET_VEHICLE_PED_IS_USING(me));
			});
			AddAction("Max Upgrade Kendaraan", "upgrade tuning mod", +[]() { Extras::MaxUpgradeVehicle(); });
			AddAction("Warna Acak Kendaraan", "warna acak random", +[]() { Extras::RandomizeVehicleColor(); });
			AddAction("Bersihkan Area (100m)", "clear area bersih", +[]() { Extras::ClearAreaAroundPlayer(100.0f); });
			AddAction("Cuaca: Cerah", "weather cuaca clear", +[]() { Extras::SetWeather("CLEAR"); });
			AddAction("Cuaca: Hujan", "weather cuaca rain", +[]() { Extras::SetWeather("RAIN"); });
			AddAction("Lua: Muat Ulang Skrip", "lua reload skrip", +[]() { LuaHost::Reload(); });

			// kunci config stabil berdasarkan label (tidak tergantung urutan)
			for (Item& it : g_items)
			{
				unsigned h = 2166136261u;
				for (char c : it.label) { h ^= (unsigned char)c; h *= 16777619u; }
				char b[16]; sprintf_s(b, "F%08X", h);
				it.cfgKey = b;
			}
		}

		void DrawItem(Item& it, bool mark)
		{
			std::string l = (mark && it.fav) ? ("~y~[F] ~w~" + it.label) : it.label;
			switch (it.kind)
			{
			case K_MENU:
				if (Menu::Option((l + " ~c~>>").c_str())) Menu::MenuLevelHandler::MoveMenu(it.menu);
				break;
			case K_TOGGLE:
				Menu::Toggle(l.c_str(), *it.flag);
				break;
			default:
				if (Menu::Option(l.c_str()) && it.fn) it.fn();
				break;
			}
		}

		bool Matches(const Item& it, const std::vector<std::string>& words)
		{
			std::string hay = Lower(it.label + " " + it.keys);
			for (const std::string& w : words) if (hay.find(w) == std::string::npos) return false;
			return true;
		}
	}

	void RegisterConfig()
	{
		Build();
		for (Item& it : g_items) Config::Bind("Favorit", it.cfgKey.c_str(), &it.fav);
	}

	int FavCount()
	{
		Build();
		int n = 0;
		for (const Item& it : g_items) if (it.fav) n++;
		return n;
	}

	void DrawSearch()
	{
		Build();
		Menu::Title("Cari Fitur");
		std::string lbl = g_query.empty() ? std::string("~y~Ketik kata kunci...") : ("~y~Cari: ~w~" + g_query);
		if (Menu::Option(lbl.c_str()))
		{
			std::string init = g_query;
			g_query = show_keyboard((char*)"FMMC_KEY_TIP", &init[0]);
		}
		if (g_query.empty()) { Menu::Break("~c~Contoh: godmode, neon, teleport, cuaca"); return; }
		if (Menu::Option("~r~Hapus Pencarian")) { g_query.clear(); return; }

		std::vector<std::string> words;
		std::string cur;
		for (char c : Lower(g_query)) { if (c == ' ') { if (!cur.empty()) words.push_back(cur); cur.clear(); } else cur += c; }
		if (!cur.empty()) words.push_back(cur);

		int shown = 0;
		for (Item& it : g_items)
		{
			if (shown >= 14) break;
			if (!Matches(it, words)) continue;
			DrawItem(it, true);
			shown++;
		}
		if (shown == 0) Menu::Break("~c~Tidak ada hasil");
	}

	void DrawFavorites()
	{
		Build();
		Menu::Title("Favorit");
		int n = 0;
		for (Item& it : g_items) if (it.fav) { DrawItem(it, false); n++; }
		if (!n) Menu::Break("~c~Belum ada favorit");
		Menu::MenuOption("~g~Kelola Favorit", QuickCatalogMenu);
	}

	void DrawCatalog()
	{
		Build();
		Menu::Title("Kelola Favorit");
		Menu::Break("~c~ON = tampil di menu Favorit");
		for (Item& it : g_items) Menu::Toggle(it.label.c_str(), it.fav);
	}
}
