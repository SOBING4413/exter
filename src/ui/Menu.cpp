// Menu.cpp : loop utama script + semua tampilan submenu
#include "stdafx.h"
#include "StoryMode.h"
#include "StoryExtra.h"


bool MainFirstopen = true;

bool load()
{
	//Set YTD value names
	StreamTexture = "MH_BAse_";// Streaming Texture = Texture File - .ytd so write same name but without .ytd
	StreamTextureFile = StreamTexture + ".ytd";// Texture File (StreamTexture.ytd) //Do not tuch this line
	TextureName = "MH_Base_TxName";// Texture name, The name of the picture inside texture file(StreamTextureFile)/StreamTexture

	if (!PathFileExistsA(Documents_Patha().c_str()))
		CreateDirectoryA(Documents_Patha().c_str(), NULL);
	std::string DownloadP = Documents_Patha() + std::string("\\") + StreamTextureFile/*This What the file going to be named when downloaded*/;

	// Added downloading ytd file bc no one know how to do anything manually nowdays
	// Unduh hanya kalau belum ada, supaya file yang sudah benar tidak tertimpa
	if (!PathFileExistsA(DownloadP.c_str()))
		URLDownloadToFileA(0, "https://cdn.discordapp.com/attachments/970146645662638080/970146689778343986/MH_BAse_.ytd"/*Download Link*/, DownloadP.c_str(), 0, 0);

	//Load YTD File to GAME

	// here you selecte the path folder you are going to use fot you YTD file
	//                ↓↓↓↓↓↓↓↓↓↓
	std::string Path = Documents_Patha();

	// StreamTextureFile file name here
	std::string name = StreamTextureFile;
	const std::string FilePath = Path + "\\" + name;

	int textureID = 0;
	if (FileExist(FilePath))
		Hooking::m_fileregister(&textureID, FilePath.c_str(), true, name.c_str(), false);
	else
		return false;
	Log::Msg("Texture Loaded: %s : %d", FilePath.c_str(), textureID);

	//example if you want tolad a secondary ytd file or more
	/*std::string name2 = "file2.ytd";
	const std::string FilePath2 = Path + "\\" + name2;
	int textureID2;
	if (FileExist(FilePath2))
		Hooking::m_fileregister(&textureID2, FilePath2.c_str(), true, name2.c_str(), false);
	else
		return false;
	Log::Msg("Texture Loaded: %s : %d", FilePath2.c_str(), textureID2);*/


	notify_Custom("Loaded!!", "~g~Press * to open Menu Controls: Numpad 8, 2, 6, 4, 5, 0");
	return true;
}

// Entity yang dipindahkan saat teleport: kendaraan kalau sedang di dalam kendaraan, kalau tidak ped
static Entity TeleportEntity()
{
	Ped me = PLAYER::PLAYER_PED_ID();
	return PED::IS_PED_IN_ANY_VEHICLE(me, 0) ? PED::GET_VEHICLE_PED_IS_USING(me) : me;
}

// Ped yang dipakai untuk "Clone Player": pemain terpilih kalau ada, kalau tidak ped sendiri
static Ped CloneSourcePed()
{
	if (selectedPlayer >= 0 && selectedPlayer < 32)
	{
		Ped p = PLAYER::GET_PLAYER_PED(selectedPlayer);
		if (ENTITY::DOES_ENTITY_EXIST(p)) return p;
	}
	return PLAYER::PLAYER_PED_ID();
}

// Opsi Custom Damage: toggle + pengali (kiri/kanan = ubah, pilih = naik satu langkah)
static void DrawCustomDamage()
{
	Menu::Toggle("Custom Damage", CustomDamage);
	if (DamageIndex < 0 || DamageIndex >= kDamageStepCount) DamageIndex = 0;
	char lbl[64];
	sprintf_s(lbl, "Damage Multiplier: ~y~x%g", kDamageSteps[DamageIndex]);
	bool sel = Menu::Option(lbl);
	if (Menu::Settings::currentOption == Menu::Settings::optionCount) {
		if (sel || Menu::Settings::rightPressed) DamageIndex = (DamageIndex + 1) % kDamageStepCount;
		else if (Menu::Settings::leftPressed) DamageIndex = (DamageIndex + kDamageStepCount - 1) % kDamageStepCount;
	}
}

void main() 
{
	while (true) 
	{
		Menu::Checks::Controlls();
		Config::PollKeyCapture();

		// Local Options
		Local_Option_toggle_Loop();

		
		// Weapons
		Weapon_Option_toggle_Loop();


		// Story Mode
		StoryMode::Loop();
		StoryExtra::Loop();

		// online
		Online_Update_Loop();

		// Extras (self / vehicle / world / misc)
		Extras::Loop();
		More::Loop();
		LuaHost::Loop();
		Plus::Loop();

		// Features:: (rainbow menu dll)
		Features::UpdateLoop();

		// teks status tengah layar (notifyCenter)
		update_status_text();


		// Settings

		if (MainFirstopen) {
			MainFirstopen = false; // set dulu supaya tidak diulang kalau load() gagal / lama
			load();
		}

		if (Menu::Anim::Begin())
		{
		switch (Menu::Settings::currentMenu) 
		{

		case mainmenu:
		{
			Menu::Title("Menu Utama");
			Menu::MenuOption("Player", HubPlayer);
			Menu::MenuOption("Weapons", weapon);
			Menu::MenuOption("Vehicle", HubVehicle);
			Menu::MenuOption("World & Teleport", HubWorld);
			Menu::MenuOption("Story Mode", HubStory);
			Menu::MenuOption("Online", HubOnline);
			Menu::MenuOption("Protections", ProtectionMenu);
			Menu::MenuOption("Settings", Settings);
			Menu::MenuOption(Menu::Tools::StringToChar(std::string("~y~Favorit ~c~(") + std::to_string(Quick::FavCount()) + ")"), QuickFavMenu);
			Menu::MenuOption("~y~Cari Fitur", QuickSearchMenu);
			Menu::MenuOption(Menu::Tools::StringToChar(std::string("~g~Lua Scripts ~c~(") + std::to_string(LuaHost::Count()) + ")"), LuaScriptsMenu);
		}
		break;

		// ===== Kategori =====
		case HubPlayer:
		{
			Menu::Title("Player");
			Menu::MenuOption("Local", Local);
			Menu::MenuOption("Self Options", OnlineSelfMenu);
			Menu::MenuOption("Extras: Self", ExtrasSelfMenu);
			Menu::MenuOption("Skin Changer", SkinMenu);
			Menu::MenuOption("Animasi & Gaya Jalan", PlusAnimMenu);
		}
		break;
		case HubVehicle:
		{
			Menu::Title("Vehicle");
			Menu::MenuOption("Spawn Vehicle", VehicleSpawnMenu);
			Menu::MenuOption("Vehicle Options", OnlineVehicleMenu);
			Menu::MenuOption("Extras: Vehicle", ExtrasVehicleMenu);
			Menu::MenuOption("Drift & Neon", PlusVehicleMenu);
		}
		break;
		case HubWorld:
		{
			Menu::Title("World & Teleport");
			Menu::MenuOption("Teleport", teleport);
			Menu::MenuOption("Time & Speed", TimeSpeedMenu);
			Menu::MenuOption("Extras: World", ExtrasWorldMenu);
			Menu::MenuOption("Extras: Misc", ExtrasMiscMenu);
			Menu::MenuOption("Kamera & Cuaca Lanjutan", PlusWorldMenu);
		}
		break;
		case HubStory:
		{
			Menu::Title("Story Mode");
			Menu::MenuOption("Story Mode", StoryModeMenu);
			Menu::MenuOption("Story Extra", StoryExtraMenu);
		}
		break;
		case HubOnline:
		{
			Menu::Title("Online");
			Menu::MenuOption("Players", Online);
			Menu::MenuOption("Misc Troll", MiscTrollMenu);
			Menu::MenuOption("Recovery", Recovery);
		}
		break;

#pragma region Local Menu
		case Local:
		{
			Menu::Title("Local");
			Menu::Toggle("Godmode", Godmode);
			Menu::Toggle("Super Jump", SuperJump);
			Menu::Toggle("Invisible", Invisible);
			Menu::Toggle("Never Wanted", NeverWanted);
			Menu::Toggle("Explosive Melee", ExplosiveMelee);
			Menu::Toggle("Melee Godmode", MeleeGodMode);
			Menu::Toggle("Aimbot", AimbotFlag);
			if (Menu::Option("Clean Vehicle")) { cleanVehicle(); }
			if (Menu::Option("Vehicle Instant Stop")) { instantStopVehicle(); }
			if (Menu::Option("Max health + Armour"))
			{
				ENTITY::SET_ENTITY_HEALTH(PLAYER::PLAYER_PED_ID(), 400);
				PED::ADD_ARMOUR_TO_PED(PLAYER::PLAYER_PED_ID(), 200);
			}
			if (Menu::Option("Fix player"))
			{
				PED::CLEAR_PED_BLOOD_DAMAGE(PLAYER::PLAYER_PED_ID());
			}
			if (Menu::Option("Suicide"))
			{
				ENTITY::SET_ENTITY_HEALTH(PLAYER::PLAYER_PED_ID(), 0);
			}
			if (Menu::Option("Clone Player"))
			{
				// Kode lama: "NETWORK_REQUEST_CONTROL_OF_ENTITY; (...)" dan "if (NATIVE, (args))" memakai operator koma,
				// sehingga native tidak pernah dipanggil dan kondisi if selalu true. CLONE_PED tidak butuh control.
				ClonePlayer(CloneSourcePed());
				notifyleft("Cloned Player");
			}
		}
		break;
#pragma endregion Local Menu End

#pragma region Story Mode Menu
		case StoryExtraMenu:
			StoryExtra::Draw();
			break;
		case StoryModeMenu:
			StoryMode::Draw();
			break;
#pragma endregion Story Mode Menu

#pragma region Extras Menus
		case ExtrasSelfMenu: Extras::DrawSelf(); break;
		case ExtrasVehicleMenu: Extras::DrawVehicle(); break;
		case ExtrasWorldMenu: Extras::DrawWorld(); break;
		case ExtrasMiscMenu: Extras::DrawMisc(); break;
#pragma endregion Extras Menus

#pragma region Misc Troll Menu
		case MiscTrollMenu:
		{
			Menu::Title("Misc Troll");
			if (Menu::Option("Invert Player Controls")) { invertControls(); }
			if (Menu::Option("Shake Player Cam")) { shakeCam(); }
			if (Menu::Option("Send To Sky")) { sendToSky(); }
			if (Menu::Option("Pull From Sky")) { pullFromSky(); }
			if (Menu::Option("Teleport All To Me")) { teleportAllToMe(); }
			if (Menu::Option("Water All")) { drownAll(); }
			if (Menu::Option("Kick From Vehicle")) { kickFromVehicle(); }
			if (Menu::Option("Blow Their Tires")) { popTires(); }
			Menu::Toggle("Freeze Selected", FreezeSelected);
			Menu::Toggle("Fire Rain", FireRain);
			Menu::Toggle("Black Hole (player)", BlackHoleFlag);
			Menu::Toggle("Attract Peds", AttractPedsFlag);
			Menu::Toggle("Orbit Peds", OrbitPedsFlag);
			if (Menu::Option("EMP Burst")) { empBurst(); }
			if (Menu::Option("Fireworks On Players")) { fireworksPlayers(); }
			Menu::Toggle("Ped Rain", PedRain);
			Menu::Toggle("Vehicle Rain", VehicleRain);
			Menu::Toggle("Explosion Spam", ExplosionSpam);
			// (baris lama "Misc Troll -> MiscTrollMenu" di dalam menu ini sendiri dipindah ke menu utama)
		}
		break;
#pragma endregion Misc Troll Menu

#pragma region Online Self Menu
		case OnlineSelfMenu:
		{
			Menu::Title("Online Self");
			Menu::Toggle("Super Run", SuperRun);
			Menu::Float("Super Run Speed", SuperRunSpeed, 1, 5);
			Menu::Toggle("No Ragdoll", NoRagdoll);
			Menu::Toggle("Infinite Stamina", InfiniteStamina);
			Menu::Toggle("No Clip", Sv_NoClip);
			Menu::Toggle("Spin Player", SpinPlayer);
			Menu::Toggle("Ragdoll", Ragdoll);
			if (Menu::Option("Teleport Forward")) { TeleportForward(10.0f); }
		}
		break;
#pragma endregion Online Self Menu

#pragma region Online Vehicle Menu
		case OnlineVehicleMenu:
		{
			Menu::Title("Online Vehicle");
			Menu::Toggle("Vehicle Godmode", VehicleGodMode);
			if (Menu::Option("Fix Vehicle")) { fixVehicle(); }
			if (Menu::Option("Boost Vehicle")) { boostVehicle(); }
			if (Menu::Option("Flip Vehicle")) { flipVehicle(); }
			if (Menu::Option("Launch Vehicle")) { carBoostLaunch(); }
			if (Menu::Option("Break Windshield")) { breakWindshield(); }
			if (Menu::Option("Delete Vehicle")) { deleteVehicle(); }
		}
		break;
#pragma endregion Online Vehicle Menu


#pragma region weapon Menu
		case weapon:
		{
			Menu::Title("Weapons");
			if (Menu::Option("Give All Weapons"))
			{
				int n = GiveAllWeaponsNow();
				notifyleft(Menu::Tools::StringToChar("~g~" + std::to_string(n) + " senjata diberikan"));
			}
			if (Menu::Option("Remove All Weapons"))
			{
				WEAPON::REMOVE_ALL_PED_WEAPONS(PLAYER::PLAYER_PED_ID(), true);
			}
			Menu::MenuOption("Tint & Attachment", WeaponModsMenu);
			Menu::Toggle("Infinite Ammo", InfiniteAmmo);
			Menu::Toggle("Infinite Clip (tanpa reload)", Infinify_Ammo);
			Menu::Toggle("Explosive Ammo", ExplosiveAmmo);
			Menu::Toggle("Fire Ammo", FireAmmo);
			Menu::Toggle("No Recoil", NoRecoil);
			Menu::Toggle("Rapid Fire", RapidFireFlag);
			Menu::Toggle("Infinite Combat Roll", InfiniteRoll);
			Menu::Toggle("Silent Aim", SilentAimFlag);
			if (Menu::Option("Isi Amunisi Penuh")) More::RefillCurrentAmmo();
			DrawCustomDamage();
		}
		break;
#pragma endregion weapon Menu

#pragma region teleport Menu
		case teleport:
		{
			Menu::Title("Teleport");
			Menu::MenuOption("Lokasi Populer", TeleportListMenu);
			Menu::MenuOption("Slot Posisi (5)", TeleportSlotMenu);
			if (Menu::Option("Teleport ke Objective")) More::TeleportToObjective();
			Menu::Toggle("Auto TP ke Waypoint", More::AutoTPWaypoint);
			if (Menu::Option("Teleport to waypoint"))
			{
				teleport_to_marker();
			}
			if (Menu::Option("Teleport to custom coords"))
			{
				// Kode lama: teleport_to_coords(ped, { 1, 1, 1 }) -> Vector3 punya field padding, jadi
				// brace-init itu mengisi x,_paddingx,y (z tetap 0) dan memindahkan pemain ke bawah peta.
				// Sekarang koordinat diminta lewat keyboard di game.
				std::string sx = show_keyboard("FMMC_KEY_TIP", "0");
				std::string sy = sx.empty() ? "" : show_keyboard("FMMC_KEY_TIP", "0");
				std::string sz = sy.empty() ? "" : show_keyboard("FMMC_KEY_TIP", "100");
				if (!sx.empty() && !sy.empty() && !sz.empty())
				{
					Vector3 c = {};
					c.x = (float)atof(sx.c_str());
					c.y = (float)atof(sy.c_str());
					c.z = (float)atof(sz.c_str());
					teleport_to_coords(TeleportEntity(), c);
				}
			}
			if (Menu::Option("Save Position")) { savePosition(); }
			if (Menu::Option("Load Position")) { loadPosition(); }
		}
		break;
#pragma endregion teleport Menu

#pragma region Online Menu
		case Online:
		{
			Menu::Title("Online");
			for (int i = 0; i < 32; i++)
			{
				if (ENTITY::DOES_ENTITY_EXIST(PLAYER::GET_PLAYER_PED_SCRIPT_INDEX(i)))
				{
					if (Menu::MenuOption(PLAYER::GET_PLAYER_NAME(i), PlayerMenu))
						selectedPlayer = i;
				}
			}
		}
		break;
#pragma endregion Online Menu

#pragma region Player Menu
		case PlayerMenu:
		{
			Menu::Title(PLAYER::GET_PLAYER_NAME(selectedPlayer));
			if (Menu::Option("Teleport to Player"))
			{
				TeleportToClient(PLAYER::GET_PLAYER_PED(selectedPlayer));
				STREAMING::REQUEST_NAMED_PTFX_ASSET("scr_rcberry2");
				GRAPHICS::_SET_PTFX_ASSET_NEXT_CALL("scr_rcberry2");
				GRAPHICS::START_PARTICLE_FX_LOOPED_ON_ENTITY("src_clown_appers", PLAYER::PLAYER_PED_ID(), 0.0, 0.0, -0.5, 0.0, 0.0, 0.0, 1.0, false, false, false);
			}
			if (Menu::Option("Teleport in player Vehicle"))
			{
				// Kode lama: GET_VEHICLE_PED_IS_USING(selectedPlayer) memakai index pemain sebagai ped, dan
				// hasil IS_VEHICLE_SEAT_FREE (bool) dipakai sebagai nomor kursi. Sekarang cari kursi kosong sungguhan.
				Ped targetPed = PLAYER::GET_PLAYER_PED(selectedPlayer);
				if (PED::IS_PED_IN_ANY_VEHICLE(targetPed, true))
				{
					Vehicle tv = PED::GET_VEHICLE_PED_IS_USING(targetPed);
					int seats = VEHICLE::GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS(tv);
					bool seated = false;
					for (int seat = -1; seat < seats && !seated; seat++)
					{
						if (VEHICLE::IS_VEHICLE_SEAT_FREE(tv, seat))
						{
							PED::SET_PED_INTO_VEHICLE(PLAYER::PLAYER_PED_ID(), tv, seat);
							seated = true;
						}
					}
					if (!seated) notifyleft("No free seat");
				}
			}
			if (Menu::Option("Ceo ~y~Kick"))
			{
				DWORD64 event[4] = { CEO_KICK/*Event code*/, (DWORD64)selectedPlayer, 0, 5 };
				hooks.trigger_script_event(1, event, 4, 1 << selectedPlayer);
			}
			if (Menu::Option("Ceo ~r~Ban"))
			{
				DWORD64 event[3] = { CEO_BAN/*Event code*/, (DWORD64)selectedPlayer, 1 };
				hooks.trigger_script_event(1, event, 3, 1 << selectedPlayer);
			}
			Menu::Toggle("Money Dropp", MoneyDrop);
		}
		break;
#pragma endregion Player Menu

#pragma region Protection Menu
		case ProtectionMenu:
		{
			Menu::Title("Protections");
			Menu::Toggle("Ceo Kick", Protections::Anti_CEO_Kick);
			Menu::Toggle("Ceo Ban", Protections::Anti_CEO_Ban);
			Menu::Toggle("Karma", Protections::g_Karma);
			Menu::Toggle("Log Script Events", Protections::g_LogScriptEvents);
		}
		break;
#pragma endregion Protection Menu

#pragma region Recovery Menu
		case Recovery:
		{
			Menu::Title("Recovery");
			Menu::Toggle("To Bank", To_Bank);
			if (Menu::Option("Add ~g~$100000 Money ~r~(DETECTED)"))
			{
				int Max = 0;
				
				if (To_Bank)
				{
					int bank = 1;
					UNK3::_NETWORK_SHOP_BEGIN_SERVICE(&Max, 1474183246, 312105838, 1445302971, 100000, bank);
					UNK3::_NETWORK_SHOP_CHECKOUT_START(Max);
				}
				else
				{
					int No_bank = 4;
					UNK3::_NETWORK_SHOP_BEGIN_SERVICE(&Max, 1474183246, 312105838, 1445302971, 100000, No_bank);
					UNK3::_NETWORK_SHOP_CHECKOUT_START(Max);
				}
				
			}
			if (Menu::Int("Choose RP", RP_Value, 1, 8000))
			{
				if (IsKeyPressed(VK_NUMPAD5) || CONTROLS::IS_DISABLED_CONTROL_PRESSED(0, ControlFrontendAccept))
				{
					RP_Value = NumberKeyboard();
				}
			}
			if (Menu::Option("Set RP"))
			{
				Set_RP(RP_Value);
			}
		}
		break;
#pragma endregion Recovery Menu End

#pragma region Settings Menu
		case Settings:
		{
			Menu::Title("Settings");
			Menu::MenuOption("~g~Toggle ~y~Options", ToggleOptions);
			Menu::Toggle("Scrollbar", Menu::Settings::scrollbar);
			Menu::MenuOption("Tema Warna", ThemeMenu);
			Menu::MenuOption("Overlay Info", OverlayMenu);
			Menu::MenuOption("HUD & Crosshair", PlusHudMenu);
			Menu::MenuOption("Profil Pengaturan", ProfileMenu);
			Menu::MenuOption("Hotkey", HotkeyMenu);
			{
				static const char* speedName[] = { "Lambat", "Normal", "Cepat", "Sangat Cepat" };
				static const float speedVal[] = { 0.6f, 1.0f, 1.6f, 2.5f };
				int cur = 1;
				for (int i = 0; i < 4; i++) if (fabsf(Menu::Settings::animSpeed - speedVal[i]) < 0.05f) cur = i;
				if (Menu::Option(Menu::Tools::StringToChar(std::string("Kecepatan Animasi: ~y~") + speedName[cur]))) {
					Menu::Settings::animSpeed = speedVal[(cur + 1) % 4];
				}
			}
			Menu::Toggle("Notifikasi Toggle", Menu::Settings::toggleNotify);
			if (Menu::Option("~g~Simpan Pengaturan")) { Config::Save(); notifyleft((char*)"~g~Pengaturan disimpan ke " Mod_Menu_Name ".ini"); }
			if (Menu::Option("~y~Muat Pengaturan")) { Config::Load(); notifyleft((char*)"~y~Pengaturan dimuat"); }
			if (Menu::Option("~o~Reset ke Awal")) { Config::ResetDefaults(); notifyleft((char*)"~o~Pengaturan dikembalikan ke awal"); }
			Menu::Break(Menu::Tools::StringToChar(std::string("~c~" Mod_Menu_Name " v" Mod_Menu_Version "  |  GTA V ") + Crash::GameVersion()));
			if (Menu::Option("~r~Quit GTA??")) exit(0);
			if (Menu::Option("~b~Unload Menu?")) { notify_Custom("Unloaded!", "Unloading " Mod_Menu_Name); Mod_running = false; }
		}
		break;
#pragma endregion Settings Menu

#pragma region Fitur Tambahan v2
		case VehicleSpawnMenu:   More::DrawVehicleCategories(); break;
		case VehicleCatalogMenu: More::DrawVehicleCatalog(); break;
		case WeaponModsMenu:     More::DrawWeaponMods(); break;
		case TeleportListMenu:   More::DrawTeleportLocations(); break;
		case TeleportSlotMenu:   More::DrawTeleportSlots(); break;
		case SkinMenu:           More::DrawSkins(); break;
		case TimeSpeedMenu:      More::DrawTimeSpeed(); break;
		case OverlayMenu:        More::DrawOverlay(); break;
		case ProfileMenu:        More::DrawProfiles(); break;
		case LuaScriptsMenu:     LuaHost::DrawScriptList(); break;
		case QuickSearchMenu:    Quick::DrawSearch(); break;
		case QuickFavMenu:       Quick::DrawFavorites(); break;
		case QuickCatalogMenu:   Quick::DrawCatalog(); break;
		case PlusVehicleMenu:    Plus::DrawVehicle(); break;
		case PlusAnimMenu:       Plus::DrawAnim(); break;
		case PlusWorldMenu:      Plus::DrawWorld(); break;
		case PlusHudMenu:        Plus::DrawHud(); break;
		case ThemeEditorMenu:    Plus::DrawThemeEditor(); break;
		case LuaScriptMenu:      LuaHost::DrawScript(); break;
#pragma endregion Fitur Tambahan v2

#pragma region Theme Menu
		case ThemeMenu:
		{
			Menu::Title("Tema Warna");
			struct Theme { const char* name; int r, g, b; };
			static const Theme themes[] = {
				{ "~g~Exter Hijau (Default)", 21, 174, 112 }, { "~r~Merah", 100, 0, 0 }, { "~b~Biru Laut", 0, 70, 170 }, { "~p~Ungu", 90, 20, 150 },
				{ "~g~Hijau Zamrud", 0, 120, 60 }, { "~o~Oranye", 190, 90, 0 }, { "~y~Emas", 170, 140, 20 },
				{ "~c~Abu Gelap", 60, 60, 70 }, { "Pink", 200, 40, 120 }, { "Cyan", 0, 150, 160 },
				{ "~p~Cyberpunk", 230, 20, 130 }, { "~o~Sunset", 255, 94, 58 }, { "~b~Ice", 90, 190, 240 }, { "~g~Lime Neon", 120, 235, 40 }, { "~c~Monokrom", 165, 165, 170 }
			};
			for (const Theme& t : themes) {
				if (Menu::Option(t.name)) {
					Features::rainbowmenu = false;
					Menu::Settings::titleRect = { t.r, t.g, t.b, 255 };
					Menu::Settings::scroller = { t.r, t.g, t.b, 150 };
				}
			}
			Menu::MenuOption("~y~Editor Warna (RGB & Transparansi)", ThemeEditorMenu);
			Menu::Toggle("Rainbow Menu", Features::rainbowmenu);
		}
		break;
#pragma endregion Theme Menu

#pragma region Hotkey Menu
		case HotkeyMenu:
		{
			Menu::Title("Hotkey");
			if (Menu::Option(Menu::Tools::StringToChar("Tombol Buka Menu: ~y~" + Config::KeyName(Menu::Settings::m_OpenKey))))
				Config::BeginKeyCapture(&Menu::Settings::m_OpenKey, "Buka Menu");
			if (Menu::Option(Menu::Tools::StringToChar("Tombol Unload: ~y~" + Config::KeyName(Config::UnloadKey))))
				Config::BeginKeyCapture(&Config::UnloadKey, "Unload");
			if (Menu::Option("Reset Hotkey")) { Menu::Settings::m_OpenKey = VK_MULTIPLY; Config::UnloadKey = VK_DELETE; }
			Menu::Break("~c~Navigasi tetap memakai Numpad 8/2/4/6/5/0");
		}
		break;
#pragma endregion Hotkey Menu

#pragma region Settings Toogle Menu
		case ToggleOptions:
		{
			Menu::Title("On/Off Toggle");
			if (Menu::Option("~g~ON ~w~/ ~r~OFF")) { ToggleSwitch = 1; notifyleft("~g~ON ~w~/ ~r~OFF ~gold~Switches ~w~: ~g~Activated"); }
			if (Menu::Option("~g~YES ~w~/ ~r~NO")) { ToggleSwitch = 2; notifyleft("~g~YES ~w~/ ~r~NO ~gold~Switches ~w~: ~g~Activated"); }
			if (Menu::Option("~b~Icon ~g~ON ~w~/ ~r~OFF")) { ToggleSwitch = 3; notifyleft("~b~ICON ~g~ON ~w~/ ~r~OFF ~gold~Switches ~w~: ~g~Activated"); }
		}
		break;
#pragma endregion Settings Toogle Menu

		default:
			break;
		}
		Menu::Scrollbar();
		Menu::End();
		Menu::Anim::Finish();
		}
		WAIT(0);
	}
}

void ScriptMain() {
	srand(GetTickCount());

	main();
}
