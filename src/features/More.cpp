#include "stdafx.h"
#include "More.h"
#include "Online.h"

namespace More {

	float NoClipSpeed = 1.5f;

	namespace {
		// ---------- util ----------
		bool LoadModel(Hash model, DWORD timeoutMs = 3000)
		{
			if (!STREAMING::IS_MODEL_IN_CDIMAGE(model) || !STREAMING::IS_MODEL_VALID(model)) return false;
			STREAMING::REQUEST_MODEL(model);
			for (DWORD t = GetTickCount(); !STREAMING::HAS_MODEL_LOADED(model);)
			{
				if (GetTickCount() - t > timeoutMs) return false;
				WAIT(0);
			}
			return true;
		}
		void Note(const std::string& s) { notifyleft(Menu::Tools::StringToChar(s)); }

		// ---------- katalog kendaraan ----------
		struct VItem { const char* label; const char* model; };
		struct VCat { const char* name; const VItem* items; int count; };

		const VItem vSuper[] = { {"Adder","adder"},{"Zentorno","zentorno"},{"T20","t20"},{"Osiris","osiris"},{"Turismo R","turismor"},{"Entity XF","entityxf"},{"Vacca","vacca"},{"Infernus","infernus"},{"Cheetah","cheetah"},{"Banshee","banshee"},{"Bullet","bullet"},{"FMJ","fmj"},{"Reaper","reaper"},{"Nero","nero"},{"Tempesta","tempesta"},{"Pfister 811","pfister811"},{"Vagner","vagner"},{"XA-21","xa21"},{"Cyclone","cyclone"},{"Italia GTB","italigtb"},{"Voltic","voltic"} };
		const VItem vSport[] = { {"Elegy RH8","elegy2"},{"Jester","jester"},{"Massacro","massacro"},{"Carbonizzare","carbonizzare"},{"Comet","comet2"},{"Feltzer","feltzer2"},{"Kuruma","kuruma"},{"Sultan","sultan"},{"Buffalo S","buffalo2"},{"9F","ninef"},{"Rapid GT","rapidgt"},{"Futo","futo"},{"Schwartzer","schwarzer"},{"Lynx","lynx"} };
		const VItem vMuscle[] = { {"Dominator","dominator"},{"Gauntlet","gauntlet"},{"Sabre Turbo","sabregt"},{"Vigero","vigero"},{"Ruiner","ruiner"},{"Buccaneer","buccaneer"},{"Stallion","stalion"},{"Dukes","dukes"},{"Phoenix","phoenix"},{"Hotknife","hotknife"},{"Blade","blade"},{"Tampa","tampa"} };
		const VItem vBike[] = { {"Bati 801","bati"},{"Bati 801RR","bati2"},{"Akuma","akuma"},{"Hexer","hexer"},{"Daemon","daemon"},{"Sanchez","sanchez"},{"Double-T","double"},{"Ruffian","ruffian"},{"PCJ 600","pcj"},{"Nemesis","nemesis"},{"Vader","vader"},{"Faggio","faggio2"},{"BMX","bmx"},{"Scorcher","scorcher"} };
		const VItem vOff[] = { {"Sandking","sandking"},{"Rebel","rebel"},{"Bifta","bifta"},{"Dune Buggy","dune"},{"Blazer","blazer"},{"Patriot","patriot"},{"Mesa","mesa"},{"Rancher XL","rancherxl"},{"Monster","monster"},{"Marshall","marshall"},{"Bodhi","bodhi2"},{"Kamacho","kamacho"} };
		const VItem vEmerg[] = { {"Police Cruiser","police"},{"Police Buffalo","police2"},{"Police Interceptor","police3"},{"Police Bike","policeb"},{"Sheriff","sheriff"},{"FIB","fbi"},{"FIB SUV","fbi2"},{"Riot Van","riot"},{"Ambulance","ambulance"},{"Fire Truck","firetruk"},{"Police Transport","policet"} };
		const VItem vAir[] = { {"Buzzard","buzzard2"},{"Savage","savage"},{"Annihilator","annihilator"},{"Maverick","maverick"},{"Frogger","frogger"},{"SuperVolito","supervolito"},{"Luxor","luxor"},{"Shamal","shamal"},{"Jet","jet"},{"Lazer","lazer"},{"Hydra","hydra"},{"Cuban 800","cuban800"},{"Duster","duster"},{"Velum","velum"},{"Besra","besra"},{"Miljet","miljet"} };
		const VItem vSea[] = { {"Seashark","seashark"},{"Jetmax","jetmax"},{"Speeder","speeder"},{"Squalo","squalo"},{"Dinghy","dinghy"},{"Marquis","marquis"},{"Suntrap","suntrap"},{"Toro","toro"} };
		const VItem vFun[] = { {"Rhino Tank","rhino"},{"Insurgent","insurgent"},{"Technical","technical"},{"APC","apc"},{"Limo (Stretch)","stretch"},{"Bus","bus"},{"Taxi","taxi"},{"Go Kart","veto"},{"Caddy","caddy"},{"Lawn Mower","mower"},{"Ice Cream Van","mule"},{"Dump Truck","dump"},{"Tractor","tractor"},{"Trash Truck","trash"} };

#define VC(n, arr) { n, arr, (int)(sizeof(arr) / sizeof(arr[0])) }
		const VCat vCats[] = {
			VC("Super", vSuper), VC("Sports", vSport), VC("Muscle", vMuscle), VC("Motorcycles & Bikes", vBike),
			VC("Off-road / SUV", vOff), VC("Emergency", vEmerg), VC("Air", vAir), VC("Sea", vSea), VC("Fun / Heavy", vFun)
		};
#undef VC
		const int kVCatCount = (int)(sizeof(vCats) / sizeof(vCats[0]));
		int selCat = 0;
		bool SpawnWarp = true, SpawnUpgrade = false;

		void SpawnModel(const char* name)
		{
			Hash m = GAMEPLAY::GET_HASH_KEY((char*)name);
			if (!STREAMING::IS_MODEL_IN_CDIMAGE(m) || !STREAMING::IS_MODEL_A_VEHICLE(m)) { Note(std::string("~r~Model tidak tersedia: ") + name); return; }
			if (!LoadModel(m)) { Note("~r~Gagal memuat model"); return; }
			Ped me = PLAYER::PLAYER_PED_ID();
			Vector3 p = ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(me, 0.0f, 6.0f, 0.5f);
			Vehicle v = VEHICLE::CREATE_VEHICLE(m, p.x, p.y, p.z, ENTITY::GET_ENTITY_HEADING(me), NETWORK::NETWORK_IS_SESSION_STARTED() ? true : false, false);
			if (v)
			{
				VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(v);
				VEHICLE::SET_VEHICLE_ENGINE_ON(v, true, true, false);
				if (SpawnWarp) PED::SET_PED_INTO_VEHICLE(me, v, -1);
				if (SpawnWarp && SpawnUpgrade) Extras::MaxUpgradeVehicle();
				Note(std::string("~g~Spawn: ~w~") + name);
			}
			STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(m);
		}

		// ---------- weapon mods ----------
		int tintIndex = 0;
		Hash CurWeapon()
		{
			Hash w = 0;
			WEAPON::GET_CURRENT_PED_WEAPON(PLAYER::PLAYER_PED_ID(), &w, true);
			return w;
		}
		// beri komponen pertama di daftar yang cocok dengan senjata aktif
		bool GiveFirst(Hash weapon, const char* const* names, int n)
		{
			Ped me = PLAYER::PLAYER_PED_ID();
			for (int i = 0; i < n; i++)
			{
				Hash c = GAMEPLAY::GET_HASH_KEY((char*)names[i]);
				if (WEAPON::DOES_WEAPON_TAKE_WEAPON_COMPONENT(weapon, c))
				{
					WEAPON::GIVE_WEAPON_COMPONENT_TO_PED(me, weapon, c);
					return true;
				}
			}
			return false;
		}
		const char* const kSupp[] = { "COMPONENT_AT_PI_SUPP_02","COMPONENT_AT_PI_SUPP","COMPONENT_AT_AR_SUPP_02","COMPONENT_AT_AR_SUPP","COMPONENT_AT_SR_SUPP_03","COMPONENT_AT_SR_SUPP" };
		const char* const kScope[] = { "COMPONENT_AT_SCOPE_LARGE_MK2","COMPONENT_AT_SCOPE_MEDIUM_MK2","COMPONENT_AT_SCOPE_SMALL_MK2","COMPONENT_AT_SCOPE_MACRO_MK2","COMPONENT_AT_SCOPE_MAX","COMPONENT_AT_SCOPE_LARGE","COMPONENT_AT_SCOPE_MEDIUM","COMPONENT_AT_SCOPE_SMALL","COMPONENT_AT_SCOPE_MACRO" };
		const char* const kFlash[] = { "COMPONENT_AT_PI_FLSH_03","COMPONENT_AT_PI_FLSH_02","COMPONENT_AT_PI_FLSH","COMPONENT_AT_AR_FLSH" };
		const char* const kGrip[] = { "COMPONENT_AT_AR_AFGRIP_02","COMPONENT_AT_AR_AFGRIP" };
		const char* const kMag[] = {
			"COMPONENT_PISTOL_MK2_CLIP_02","COMPONENT_PISTOL_CLIP_02","COMPONENT_COMBATPISTOL_CLIP_02","COMPONENT_APPISTOL_CLIP_02","COMPONENT_PISTOL50_CLIP_02","COMPONENT_SNSPISTOL_MK2_CLIP_02","COMPONENT_SNSPISTOL_CLIP_02","COMPONENT_HEAVYPISTOL_CLIP_02","COMPONENT_VINTAGEPISTOL_CLIP_02",
			"COMPONENT_MICROSMG_CLIP_02","COMPONENT_SMG_MK2_CLIP_02","COMPONENT_SMG_CLIP_03","COMPONENT_SMG_CLIP_02","COMPONENT_ASSAULTSMG_CLIP_02","COMPONENT_COMBATPDW_CLIP_03","COMPONENT_COMBATPDW_CLIP_02","COMPONENT_MACHINEPISTOL_CLIP_03","COMPONENT_MACHINEPISTOL_CLIP_02",
			"COMPONENT_ASSAULTRIFLE_MK2_CLIP_02","COMPONENT_ASSAULTRIFLE_CLIP_03","COMPONENT_ASSAULTRIFLE_CLIP_02","COMPONENT_CARBINERIFLE_MK2_CLIP_02","COMPONENT_CARBINERIFLE_CLIP_03","COMPONENT_CARBINERIFLE_CLIP_02","COMPONENT_ADVANCEDRIFLE_CLIP_02",
			"COMPONENT_SPECIALCARBINE_MK2_CLIP_02","COMPONENT_SPECIALCARBINE_CLIP_03","COMPONENT_SPECIALCARBINE_CLIP_02","COMPONENT_BULLPUPRIFLE_MK2_CLIP_02","COMPONENT_BULLPUPRIFLE_CLIP_02","COMPONENT_COMPACTRIFLE_CLIP_03","COMPONENT_COMPACTRIFLE_CLIP_02",
			"COMPONENT_MG_CLIP_02","COMPONENT_COMBATMG_MK2_CLIP_02","COMPONENT_COMBATMG_CLIP_02","COMPONENT_GUSENBERG_CLIP_02","COMPONENT_HEAVYSHOTGUN_CLIP_03","COMPONENT_HEAVYSHOTGUN_CLIP_02","COMPONENT_ASSAULTSHOTGUN_CLIP_02",
			"COMPONENT_MARKSMANRIFLE_MK2_CLIP_02","COMPONENT_MARKSMANRIFLE_CLIP_02","COMPONENT_SNIPERRIFLE_CLIP_02","COMPONENT_HEAVYSNIPER_MK2_CLIP_02"
		};
#define N(a) ((int)(sizeof(a) / sizeof(a[0])))
		bool NeedWeapon(Hash& w)
		{
			w = CurWeapon();
			if (!w || w == 0xA2719263 /*unarmed*/) { Note("~r~Pegang senjata dulu"); return false; }
			return true;
		}
		void AddAll(Hash w)
		{
			int n = 0;
			n += GiveFirst(w, kSupp, N(kSupp)); n += GiveFirst(w, kScope, N(kScope));
			n += GiveFirst(w, kFlash, N(kFlash)); n += GiveFirst(w, kGrip, N(kGrip)); n += GiveFirst(w, kMag, N(kMag));
			Note("~g~" + std::to_string(n) + " attachment dipasang");
		}

		// ---------- teleport ----------
		struct Loc { const char* name; float x, y, z; };
		const Loc kLocs[] = {
			{"Maze Bank Tower (atap)", -74.9f, -818.6f, 326.2f}, {"Los Santos Airport (LSIA)", -1336.0f, -3044.0f, 13.9f},
			{"Vinewood Sign", 711.4f, 1198.1f, 348.5f}, {"Mount Chiliad (puncak)", 501.8f, 5604.0f, 797.9f},
			{"Fort Zancudo", -2358.1f, 3249.8f, 101.5f}, {"Sandy Shores Airfield", 1747.0f, 3273.7f, 41.1f},
			{"Los Santos Customs", -365.4f, -131.8f, 38.7f}, {"Griffith Observatory", -438.8f, 1076.8f, 352.4f},
			{"Bolingbroke Prison", 1700.0f, 2605.0f, 45.6f}, {"Paleto Bay", -275.5f, 6635.0f, 7.5f},
			{"Michael's House", -813.6f, 178.5f, 72.2f}, {"Trevor's Trailer", 1973.0f, 3816.0f, 33.4f},
			{"Aircraft Carrier", 3069.0f, -4632.0f, 15.3f}, {"Del Perro Pier", -1850.0f, -1230.0f, 13.0f},
			{"Pelabuhan Los Santos", 1200.0f, -3100.0f, 6.0f}, {"Grove Street", 126.2f, -1930.0f, 21.4f},
			{"Diamond Casino (depan)", 925.3f, 46.8f, 81.1f}, {"Ammu-Nation (kota)", 21.0f, -1106.0f, 29.8f}
		};
		void TeleportTo(float x, float y, float z, const char* label)
		{
			Entity e = PED::IS_PED_IN_ANY_VEHICLE(PLAYER::PLAYER_PED_ID(), false) ? PED::GET_VEHICLE_PED_IS_USING(PLAYER::PLAYER_PED_ID()) : PLAYER::PLAYER_PED_ID();
			STREAMING::REQUEST_COLLISION_AT_COORD(x, y, z);
			ENTITY::SET_ENTITY_COORDS(e, x, y, z, true, false, false, true);
			Note(std::string("~g~Teleport: ~w~") + label);
		}

		const int kSlots = 5;
		float slotX[kSlots] = {}, slotY[kSlots] = {}, slotZ[kSlots] = {};
		bool slotSet[kSlots] = {};

		// ---------- skin ----------
		struct Skin { const char* label; const char* model; };
		const Skin kSkins[] = {
			{"Michael","player_zero"},{"Franklin","player_one"},{"Trevor","player_two"},{"Polisi","s_m_y_cop_01"},{"SWAT","s_m_y_swat_01"},{"Marinir","s_m_y_marine_01"},
			{"Pengusaha","a_m_y_business_01"},{"Pantai","a_m_y_beach_01"},{"Hipster","a_m_y_hipster_01"},{"Skater","a_m_y_skater_01"},{"Ballas","g_m_y_ballaeast_01"},
			{"Families","g_m_y_famca_01"},{"Lost MC","g_m_y_lost_01"},{"Koki","s_m_y_chef_01"},{"Badut","s_m_y_clown_01"},{"Astronot","s_m_m_movspace_01"},
			{"Juggernaut","u_m_y_juggernaut_01"},{"Zombie","u_m_y_zombie_01"},{"Pogo","u_m_y_pogo_01"},{"Impotent Rage","u_m_y_imporage"}
		};

		// ---------- time & speed ----------
		const float kScale[] = { 1.0f, 0.5f, 0.25f, 0.1f };
		const char* const kScaleName[] = { "Normal", "x0.5", "x0.25", "x0.1" };
		int scaleIdx = 0;
		bool FastClock = false;
		int clockIdx = 1;
		const int kClockStep[] = { 5, 20, 60, 180 };		// detik waktu-game per frame
		const char* const kClockName[] = { "Pelan", "Sedang", "Cepat", "Sangat Cepat" };
		const float kNoClip[] = { 0.5f, 1.0f, 1.5f, 3.0f, 6.0f };

		// ---------- overlay ----------
		bool OvFps = false, OvSpeed = false;
		float fpsSmooth = 60.0f;
	}

	bool AutoArmor = false;
	bool AutoTPWaypoint = false;

	void TeleportToObjective()
	{
		// blip objective misi: sprite 1 (warna kuning/hijau misi) atau bendera finis (38)
		static const int kSprites[] = { 1, 38 };
		for (int sp : kSprites)
		{
			for (Blip b = UI::GET_FIRST_BLIP_INFO_ID(sp); UI::DOES_BLIP_EXIST(b); b = UI::GET_NEXT_BLIP_INFO_ID(sp))
			{
				int col = UI::GET_BLIP_COLOUR(b);
				if (sp == 1 && col != 5 && col != 66 && col != 60) continue;
				Vector3 p = UI::GET_BLIP_INFO_ID_COORD(b);
				if (p.x == 0.0f && p.y == 0.0f) continue;
				float gz = 0.0f;
				if (GAMEPLAY::GET_GROUND_Z_FOR_3D_COORD(p.x, p.y, 1000.0f, &gz, 0)) p.z = gz + 1.0f; else p.z += 5.0f;
				TeleportTo(p.x, p.y, p.z, "Objective");
				return;
			}
		}
		Note("~y~Objective tidak ditemukan");
	}

	void RefillCurrentAmmo()
	{
		Ped me = PLAYER::PLAYER_PED_ID();
		Hash w = CurWeapon();
		if (!w || w == 0xA2719263) { Note("~r~Pegang senjata dulu"); return; }
		int mx = 0;
		if (WEAPON::GET_MAX_AMMO(me, w, &mx) && mx > 0) WEAPON::SET_PED_AMMO(me, w, mx);
		else WEAPON::SET_PED_AMMO(me, w, 9999);
		Note("~g~Amunisi penuh");
	}

	bool SpawnVehicleByModel(const char* model)
	{
		Hash m = GAMEPLAY::GET_HASH_KEY((char*)model);
		if (!STREAMING::IS_MODEL_IN_CDIMAGE(m) || !STREAMING::IS_MODEL_A_VEHICLE(m)) return false;
		SpawnModel(model);
		return true;
	}

	void RegisterConfig()
	{
		Config::Bind("More", "AutoArmor", &AutoArmor);
		Config::Bind("More", "AutoTPWaypoint", &AutoTPWaypoint);
		Config::Bind("More", "NoClipSpeed", &NoClipSpeed);
		Config::Bind("More", "SpawnWarp", &SpawnWarp);
		Config::Bind("More", "SpawnUpgrade", &SpawnUpgrade);
		Config::Bind("More", "OverlayFPS", &OvFps);
		Config::Bind("More", "OverlaySpeed", &OvSpeed);
		Config::Bind("More", "FastClock", &FastClock);
		Config::Bind("More", "ClockSpeed", &clockIdx);
		static const char* sx[] = { "Slot1X","Slot2X","Slot3X","Slot4X","Slot5X" };
		static const char* sy[] = { "Slot1Y","Slot2Y","Slot3Y","Slot4Y","Slot5Y" };
		static const char* sz[] = { "Slot1Z","Slot2Z","Slot3Z","Slot4Z","Slot5Z" };
		static const char* ss[] = { "Slot1Set","Slot2Set","Slot3Set","Slot4Set","Slot5Set" };
		for (int i = 0; i < kSlots; i++)
		{
			Config::Bind("Teleport", sx[i], &slotX[i]); Config::Bind("Teleport", sy[i], &slotY[i]);
			Config::Bind("Teleport", sz[i], &slotZ[i]); Config::Bind("Teleport", ss[i], &slotSet[i]);
		}
	}

	void Shutdown()
	{
		if (scaleIdx != 0) { GAMEPLAY::SET_TIME_SCALE(1.0f); scaleIdx = 0; }
	}

	void Loop()
	{
		if (!Mod_running) { Shutdown(); return; }

		if (AutoArmor)
		{
			Ped me = PLAYER::PLAYER_PED_ID();
			if (PED::GET_PED_ARMOUR(me) < 50 && !ENTITY::IS_ENTITY_DEAD(me)) PED::SET_PED_ARMOUR(me, 100);
		}
		if (AutoTPWaypoint && UI::IS_WAYPOINT_ACTIVE())
		{
			static DWORD lastTp = 0;
			DWORD now = GetTickCount();
			if (now - lastTp > 3000)
			{
				Vector3 w = get_blip_marker();
				Vector3 me = ENTITY::GET_ENTITY_COORDS(PLAYER::PLAYER_PED_ID(), true);
				float dx = w.x - me.x, dy = w.y - me.y;
				if ((w.x != 0.0f || w.y != 0.0f) && dx * dx + dy * dy > 2500.0f) { teleport_to_marker(); lastTp = now; }
			}
		}

		if (clockIdx < 0 || clockIdx > 3) clockIdx = 1;
		if (FastClock) TIME::ADD_TO_CLOCK_TIME(0, 0, kClockStep[clockIdx]);

		if (OvFps || OvSpeed)
		{
			float ft = GAMEPLAY::GET_FRAME_TIME();
			if (ft > 0.0001f) fpsSmooth += ((1.0f / ft) - fpsSmooth) * 0.05f;
			RGBAF col{ 255, 255, 255, 255, 4 };
			float y = 0.012f;
			char buf[64];
			if (OvFps)
			{
				sprintf_s(buf, "~g~FPS ~w~%d", (int)(fpsSmooth + 0.5f));
				Menu::Drawing::Text(buf, col, { 0.010f, y }, { 0.38f, 0.38f }, false);
				y += 0.026f;
			}
			if (OvSpeed)
			{
				Ped me = PLAYER::PLAYER_PED_ID();
				Entity e = PED::IS_PED_IN_ANY_VEHICLE(me, false) ? PED::GET_VEHICLE_PED_IS_USING(me) : me;
				sprintf_s(buf, "~g~SPEED ~w~%d km/h", (int)(ENTITY::GET_ENTITY_SPEED(e) * 3.6f));
				Menu::Drawing::Text(buf, col, { 0.010f, y }, { 0.38f, 0.38f }, false);
			}
		}
	}

	// ======================= MENU =======================
	void DrawVehicleCategories()
	{
		Menu::Title("Spawn Vehicle");
		Menu::Toggle("Masuk Ke Kendaraan", SpawnWarp);
		Menu::Toggle("Max Upgrade Otomatis", SpawnUpgrade);
		for (int i = 0; i < kVCatCount; i++)
		{
			char lbl[64]; sprintf_s(lbl, "%s  ~c~(%d)", vCats[i].name, vCats[i].count);
			if (Menu::Option(lbl)) { selCat = i; Menu::MenuLevelHandler::MoveMenu(VehicleCatalogMenu); }
		}
		if (Menu::Option("Ketik Nama Model...")) Extras::SpawnVehicleByName();
	}

	void DrawVehicleCatalog()
	{
		if (selCat < 0 || selCat >= kVCatCount) selCat = 0;
		const VCat& c = vCats[selCat];
		Menu::Title(c.name);
		for (int i = 0; i < c.count; i++)
			if (Menu::Option(c.items[i].label)) SpawnModel(c.items[i].model);
	}

	void DrawWeaponMods()
	{
		Menu::Title("Tint & Attachment");
		Hash w = CurWeapon();
		int maxTint = (w && w != 0xA2719263) ? WEAPON::GET_WEAPON_TINT_COUNT(w) : 0;
		char lbl[64];
		sprintf_s(lbl, "Tint: ~y~%d ~c~(0-%d)", tintIndex, maxTint > 0 ? maxTint - 1 : 0);
		bool sel = Menu::Option(lbl);
		if (Menu::Settings::currentOption == Menu::Settings::optionCount && maxTint > 0)
		{
			if (sel || Menu::Settings::rightPressed) tintIndex = (tintIndex + 1) % maxTint;
			else if (Menu::Settings::leftPressed) tintIndex = (tintIndex + maxTint - 1) % maxTint;
			if (sel || Menu::Settings::rightPressed || Menu::Settings::leftPressed)
				WEAPON::SET_PED_WEAPON_TINT_INDEX(PLAYER::PLAYER_PED_ID(), w, tintIndex);
		}
		Hash cw;
		if (Menu::Option("Suppressor")) { if (NeedWeapon(cw)) Note(GiveFirst(cw, kSupp, N(kSupp)) ? "~g~Suppressor dipasang" : "~r~Tidak tersedia untuk senjata ini"); }
		if (Menu::Option("Scope")) { if (NeedWeapon(cw)) Note(GiveFirst(cw, kScope, N(kScope)) ? "~g~Scope dipasang" : "~r~Tidak tersedia untuk senjata ini"); }
		if (Menu::Option("Flashlight")) { if (NeedWeapon(cw)) Note(GiveFirst(cw, kFlash, N(kFlash)) ? "~g~Flashlight dipasang" : "~r~Tidak tersedia untuk senjata ini"); }
		if (Menu::Option("Grip")) { if (NeedWeapon(cw)) Note(GiveFirst(cw, kGrip, N(kGrip)) ? "~g~Grip dipasang" : "~r~Tidak tersedia untuk senjata ini"); }
		if (Menu::Option("Extended Magazine")) { if (NeedWeapon(cw)) Note(GiveFirst(cw, kMag, N(kMag)) ? "~g~Magazine dipasang" : "~r~Tidak tersedia untuk senjata ini"); }
		if (Menu::Option("~g~Pasang SEMUA Attachment")) { if (NeedWeapon(cw)) AddAll(cw); }
	}

	void DrawTeleportLocations()
	{
		Menu::Title("Lokasi Teleport");
		for (const Loc& l : kLocs)
			if (Menu::Option(l.name)) TeleportTo(l.x, l.y, l.z, l.name);
	}

	void DrawTeleportSlots()
	{
		Menu::Title("Slot Posisi");
		for (int i = 0; i < kSlots; i++)
		{
			char lbl[96];
			if (slotSet[i]) sprintf_s(lbl, "Slot %d: ~g~Pergi ~c~(%.0f, %.0f, %.0f)", i + 1, slotX[i], slotY[i], slotZ[i]);
			else sprintf_s(lbl, "Slot %d: ~c~kosong", i + 1);
			if (Menu::Option(lbl))
			{
				if (slotSet[i]) TeleportTo(slotX[i], slotY[i], slotZ[i], ("Slot " + std::to_string(i + 1)).c_str());
				else Note("~y~Slot kosong, simpan dulu");
			}
		}
		for (int i = 0; i < kSlots; i++)
		{
			char lbl[48]; sprintf_s(lbl, "~y~Simpan posisi ke Slot %d", i + 1);
			if (Menu::Option(lbl))
			{
				Vector3 p = ENTITY::GET_ENTITY_COORDS(PLAYER::PLAYER_PED_ID(), true);
				slotX[i] = p.x; slotY[i] = p.y; slotZ[i] = p.z; slotSet[i] = true;
				Config::Save();
				Note("~g~Posisi disimpan ke Slot " + std::to_string(i + 1));
			}
		}
	}

	void DrawSkins()
	{
		Menu::Title("Skin Changer");
		for (const Skin& s : kSkins)
			if (Menu::Option(s.label))
			{
				if (applyChosenSkin(std::string(s.model))) Note(std::string("~g~Skin: ~w~") + s.label);
				else Note("~r~Skin tidak tersedia");
			}
		Menu::Break("~c~Senjata mungkin hilang saat ganti skin");
	}

	void DrawTimeSpeed()
	{
		Menu::Title("Waktu & Kecepatan");
		{
			char lbl[64]; sprintf_s(lbl, "Slow Motion: ~y~%s", kScaleName[scaleIdx]);
			bool sel = Menu::Option(lbl);
			if (Menu::Settings::currentOption == Menu::Settings::optionCount)
			{
				int old = scaleIdx;
				if (sel || Menu::Settings::rightPressed) scaleIdx = (scaleIdx + 1) % 4;
				else if (Menu::Settings::leftPressed) scaleIdx = (scaleIdx + 3) % 4;
				if (old != scaleIdx) GAMEPLAY::SET_TIME_SCALE(kScale[scaleIdx]);
			}
		}
		Menu::Toggle("Jam Berjalan Cepat", FastClock);
		{
			char lbl[64]; sprintf_s(lbl, "Kecepatan Jam: ~y~%s", kClockName[clockIdx < 0 || clockIdx > 3 ? 1 : clockIdx]);
			bool sel = Menu::Option(lbl);
			if (Menu::Settings::currentOption == Menu::Settings::optionCount)
			{
				if (sel || Menu::Settings::rightPressed) clockIdx = (clockIdx + 1) % 4;
				else if (Menu::Settings::leftPressed) clockIdx = (clockIdx + 3) % 4;
			}
		}
		{
			int cur = 2;
			for (int i = 0; i < 5; i++) if (fabsf(NoClipSpeed - kNoClip[i]) < 0.05f) cur = i;
			char lbl[64]; sprintf_s(lbl, "Kecepatan NoClip: ~y~x%g", kNoClip[cur]);
			bool sel = Menu::Option(lbl);
			if (Menu::Settings::currentOption == Menu::Settings::optionCount)
			{
				if (sel || Menu::Settings::rightPressed) NoClipSpeed = kNoClip[(cur + 1) % 5];
				else if (Menu::Settings::leftPressed) NoClipSpeed = kNoClip[(cur + 4) % 5];
			}
		}
	}

	void DrawOverlay()
	{
		Menu::Title("Overlay Info");
		Menu::Toggle("FPS", OvFps);
		Menu::Toggle("Kecepatan (km/h)", OvSpeed);
		Menu::Toggle("Koordinat", Extras::ShowCoords);
	}

	void DrawProfiles()
	{
		Menu::Title("Profil Pengaturan");
		for (int i = 1; i <= 3; i++)
		{
			char a[48], b[48];
			sprintf_s(a, "~g~Simpan ke Profil %d", i);
			sprintf_s(b, "~y~Muat Profil %d", i);
			if (Menu::Option(a)) { Config::SaveProfile(i); Note("~g~Profil " + std::to_string(i) + " disimpan"); }
			if (Menu::Option(b)) { Note(Config::LoadProfile(i) ? "~y~Profil " + std::to_string(i) + " dimuat" : "~r~Profil " + std::to_string(i) + " belum ada"); }
		}
	}
#undef N
}
