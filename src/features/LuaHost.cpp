#include "stdafx.h"
#include <deque>
#include <vector>
#include <string>
#include <memory>
#include <algorithm>

// Windows.h mendefinisikan makro min/max yang merusak std::min/std::max
#ifdef min
#undef min
#endif
#ifdef max
#undef max
#endif

#if defined(__has_include)
#  if __has_include("lua.h") && __has_include("lauxlib.h") && __has_include("lualib.h")
#    define EXTER_HAS_LUA 1
#  endif
#endif

#ifndef EXTER_HAS_LUA
// ---------------------------------------------------------------- tanpa Lua
namespace LuaHost {
	void Loop() {}
	void Reload() {}
	void Shutdown() {}
	int  Count() { return 0; }
	bool Available() { return false; }
	void DrawScriptList()
	{
		Menu::Title("Lua Scripts");
		Menu::Break("~y~Lua belum terpasang");
		Menu::Break("Jalankan Build.bat (unduh otomatis)");
		Menu::Break("atau taruh source Lua 5.4 di vendor\\lua\\src");
	}
	void DrawScript() { Menu::Title("Lua Script"); }
}
#else
// ---------------------------------------------------------------- dengan Lua
extern "C" {
#include "lua.h"
#include "lauxlib.h"
#include "lualib.h"
}

namespace LuaHost {
	namespace {
		const size_t kMemCap = 64u * 1024u * 1024u;		// batas memori per skrip
		const int kHookEvery = 10000;					// cek tiap 10k instruksi
		const int kHookLimit = 300;						// 3 juta instruksi per panggilan
		const int kMaxErrors = 5;

		enum EType { LE_BUTTON, LE_TOGGLE, LE_INT, LE_BREAK };
		struct Entry
		{
			EType type = LE_BUTTON;
			std::string label;
			int ref = LUA_NOREF;
			bool on = false;
			int val = 0, mn = 0, mx = 10;
		};
		struct Script
		{
			std::string file, name, author;
			lua_State* L = nullptr;
			size_t memUsed = 0;
			int hookCount = 0;
			int tickRef = LUA_NOREF;
			int errors = 0;
			bool disabled = false;
			std::string loadError;
			std::deque<Entry> entries;
		};

		std::string ScriptsDir() { return Config::Dir() + "scripts\\"; }
		std::deque<Script> g_scripts;
		bool g_loaded = false;
		int g_selected = -1;
		bool g_keyPrev[256] = {};
		bool g_keyNow[256] = {};


		void Note(const std::string& s)
		{
			std::string t = s;
			notifyleft(&t[0]);
		}

		// hilangkan path folder dari pesan error supaya ringkas: "contoh.lua:12: ..."
		std::string Short(std::string m)
		{
			std::string d = ScriptsDir();
			for (size_t p; (p = m.find(d)) != std::string::npos; ) m.erase(p, d.size());
			return m;
		}

		// ---------- penyimpanan pengaturan skrip (scripts\settings.ini) ----------
		std::string SettingsPath() { return ScriptsDir() + "settings.ini"; }
		std::string SKey(const std::string& label)
		{
			std::string k = label;
			for (char& c : k) if (c == '=' || c == '[' || c == ']' || c == ';') c = '_';
			return k;
		}
		const int kNoSaved = -2147483647;
		int LoadSaved(const Script& s, const Entry& e)
		{
			return (int)GetPrivateProfileIntA(s.file.c_str(), SKey(e.label).c_str(), kNoSaved, SettingsPath().c_str());
		}
		void SaveValue(const Script& s, const Entry& e, int v)
		{
			WritePrivateProfileStringA(s.file.c_str(), SKey(e.label).c_str(), std::to_string(v).c_str(), SettingsPath().c_str());
		}

		// ---------- allocator dengan batas ----------
		void* Alloc(void* ud, void* ptr, size_t osize, size_t nsize)
		{
			size_t* used = (size_t*)ud;
			if (nsize == 0)
			{
				if (ptr) { *used -= osize; free(ptr); }
				return nullptr;
			}
			size_t old = ptr ? osize : 0;
			if (*used - old + nsize > kMemCap) return nullptr;
			void* p = realloc(ptr, nsize);
			if (p) *used = *used - old + nsize;
			return p;
		}

		Script* Self(lua_State* L)
		{
			lua_getfield(L, LUA_REGISTRYINDEX, "exter_script");
			Script* s = (Script*)lua_touserdata(L, -1);
			lua_pop(L, 1);
			return s;
		}

		void Hook(lua_State* L, lua_Debug*)
		{
			Script* s = Self(L);
			if (s && ++s->hookCount > kHookLimit)
				luaL_error(L, "skrip terlalu lama (batas instruksi terlampaui)");
		}

		int Traceback(lua_State* L)
		{
			const char* m = lua_tostring(L, 1);
			lua_pushstring(L, m ? m : "(error tanpa pesan)");
			return 1;
		}

		// panggil fungsi (registry ref) dengan 0/1 argumen; kembalikan true bila sukses
		bool CallRef(Script& s, int ref, int argKind, bool b, int i)
		{
			if (s.disabled || ref == LUA_NOREF) return false;
			lua_State* L = s.L;
			lua_pushcfunction(L, Traceback);
			int h = lua_gettop(L);
			lua_rawgeti(L, LUA_REGISTRYINDEX, ref);
			int nargs = 0;
			if (argKind == 1) { lua_pushboolean(L, b); nargs = 1; }
			else if (argKind == 2) { lua_pushinteger(L, i); nargs = 1; }
			s.hookCount = 0;
			int rc = lua_pcall(L, nargs, 0, h);
			bool ok = (rc == LUA_OK);
			if (!ok)
			{
				std::string msg = Short(lua_tostring(L, -1) ? lua_tostring(L, -1) : "error");
				lua_pop(L, 1);
				Log::Error("[Lua] %s: %s", s.name.c_str(), msg.c_str());
				if (msg.size() > 70) msg = msg.substr(0, 70) + "...";
				Note("~r~[Lua] " + s.name + ": " + msg);
				if (++s.errors >= kMaxErrors)
				{
					s.disabled = true;
					Note("~r~[Lua] " + s.name + " dinonaktifkan (terlalu banyak error)");
				}
			}
			lua_settop(L, h - 1);
			return ok;
		}

		// ======================= API: menu =======================
		int l_menu_button(lua_State* L)
		{
			Script* s = Self(L);
			luaL_checktype(L, 2, LUA_TFUNCTION);
			Entry e; e.type = LE_BUTTON; e.label = luaL_checkstring(L, 1);
			lua_pushvalue(L, 2); e.ref = luaL_ref(L, LUA_REGISTRYINDEX);
			if (s->entries.size() < 200) s->entries.push_back(e);
			return 0;
		}
		int l_menu_toggle(lua_State* L)
		{
			Script* s = Self(L);
			Entry e; e.type = LE_TOGGLE; e.label = luaL_checkstring(L, 1);
			if (lua_isfunction(L, 2)) { lua_pushvalue(L, 2); e.ref = luaL_ref(L, LUA_REGISTRYINDEX); }
			e.on = lua_toboolean(L, 3) != 0;
			if (s->entries.size() < 200) s->entries.push_back(e);
			return 0;
		}
		int l_menu_int(lua_State* L)
		{
			Script* s = Self(L);
			Entry e; e.type = LE_INT; e.label = luaL_checkstring(L, 1);
			e.mn = (int)luaL_checkinteger(L, 2); e.mx = (int)luaL_checkinteger(L, 3);
			if (e.mx < e.mn) std::swap(e.mn, e.mx);
			e.val = (int)luaL_optinteger(L, 4, e.mn);
			e.val = std::max(e.mn, std::min(e.mx, e.val));
			if (lua_isfunction(L, 5)) { lua_pushvalue(L, 5); e.ref = luaL_ref(L, LUA_REGISTRYINDEX); }
			if (s->entries.size() < 200) s->entries.push_back(e);
			return 0;
		}
		int l_menu_separator(lua_State* L)
		{
			Script* s = Self(L);
			Entry e; e.type = LE_BREAK; e.label = luaL_optstring(L, 1, "");
			if (s->entries.size() < 200) s->entries.push_back(e);
			return 0;
		}
		int l_script_info(lua_State* L)
		{
			Script* s = Self(L);
			s->name = luaL_checkstring(L, 1);
			if (s->name.size() > 40) s->name.resize(40);
			s->author = luaL_optstring(L, 2, "");
			return 0;
		}
		int l_script_on_tick(lua_State* L)
		{
			Script* s = Self(L);
			luaL_checktype(L, 1, LUA_TFUNCTION);
			if (s->tickRef != LUA_NOREF) luaL_unref(L, LUA_REGISTRYINDEX, s->tickRef);
			lua_pushvalue(L, 1); s->tickRef = luaL_ref(L, LUA_REGISTRYINDEX);
			return 0;
		}

		// ======================= API: game =======================
		Entity MyMover()
		{
			Ped me = PLAYER::PLAYER_PED_ID();
			return PED::IS_PED_IN_ANY_VEHICLE(me, false) ? PED::GET_VEHICLE_PED_IS_USING(me) : me;
		}
		int g_notify(lua_State* L) { Note(std::string("~g~[Lua] ~w~") + luaL_checkstring(L, 1)); return 0; }
		int g_coords(lua_State* L)
		{
			Vector3 p = ENTITY::GET_ENTITY_COORDS(PLAYER::PLAYER_PED_ID(), true);
			lua_pushnumber(L, p.x); lua_pushnumber(L, p.y); lua_pushnumber(L, p.z);
			return 3;
		}
		int g_teleport(lua_State* L)
		{
			float x = (float)luaL_checknumber(L, 1), y = (float)luaL_checknumber(L, 2), z = (float)luaL_checknumber(L, 3);
			STREAMING::REQUEST_COLLISION_AT_COORD(x, y, z);
			ENTITY::SET_ENTITY_COORDS(MyMover(), x, y, z, true, false, false, true);
			return 0;
		}
		int g_ground_z(lua_State* L)
		{
			float x = (float)luaL_checknumber(L, 1), y = (float)luaL_checknumber(L, 2), gz = 0.0f;
			if (GAMEPLAY::GET_GROUND_Z_FOR_3D_COORD(x, y, 1000.0f, &gz, 0)) lua_pushnumber(L, gz); else lua_pushnil(L);
			return 1;
		}
		int g_health(lua_State* L) { lua_pushinteger(L, ENTITY::GET_ENTITY_HEALTH(PLAYER::PLAYER_PED_ID())); return 1; }
		int g_max_health(lua_State* L) { lua_pushinteger(L, ENTITY::GET_ENTITY_MAX_HEALTH(PLAYER::PLAYER_PED_ID())); return 1; }
		int g_set_health(lua_State* L)
		{
			Ped me = PLAYER::PLAYER_PED_ID();
			int v = (int)luaL_checkinteger(L, 1);
			v = std::max(0, std::min(v, ENTITY::GET_ENTITY_MAX_HEALTH(me)));
			ENTITY::SET_ENTITY_HEALTH(me, v);
			return 0;
		}
		int g_armor(lua_State* L) { lua_pushinteger(L, PED::GET_PED_ARMOUR(PLAYER::PLAYER_PED_ID())); return 1; }
		int g_set_armor(lua_State* L)
		{
			int v = (int)luaL_checkinteger(L, 1);
			PED::SET_PED_ARMOUR(PLAYER::PLAYER_PED_ID(), std::max(0, std::min(100, v)));
			return 0;
		}
		int g_in_vehicle(lua_State* L) { lua_pushboolean(L, PED::IS_PED_IN_ANY_VEHICLE(PLAYER::PLAYER_PED_ID(), false)); return 1; }
		int g_repair_vehicle(lua_State* L)
		{
			Ped me = PLAYER::PLAYER_PED_ID();
			if (PED::IS_PED_IN_ANY_VEHICLE(me, false)) VEHICLE::SET_VEHICLE_FIXED(PED::GET_VEHICLE_PED_IS_USING(me));
			return 0;
		}
		int g_wanted(lua_State* L) { lua_pushinteger(L, PLAYER::GET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID())); return 1; }
		int g_set_wanted(lua_State* L)
		{
			int v = std::max(0, std::min(5, (int)luaL_checkinteger(L, 1)));
			PLAYER::SET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID(), v, false);
			PLAYER::SET_PLAYER_WANTED_LEVEL_NOW(PLAYER::PLAYER_ID(), false);
			return 0;
		}
		int g_speed(lua_State* L) { lua_pushnumber(L, ENTITY::GET_ENTITY_SPEED(MyMover())); return 1; }
		int g_velocity(lua_State* L)
		{
			Vector3 v = ENTITY::GET_ENTITY_VELOCITY(PLAYER::PLAYER_PED_ID());
			lua_pushnumber(L, v.x); lua_pushnumber(L, v.y); lua_pushnumber(L, v.z);
			return 3;
		}
		int g_set_velocity(lua_State* L)
		{
			ENTITY::SET_ENTITY_VELOCITY(PLAYER::PLAYER_PED_ID(), (float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3));
			return 0;
		}
		int g_is_running(lua_State* L) { lua_pushboolean(L, AI::IS_PED_RUNNING(PLAYER::PLAYER_PED_ID())); return 1; }
		int g_is_sprinting(lua_State* L) { lua_pushboolean(L, AI::IS_PED_SPRINTING(PLAYER::PLAYER_PED_ID())); return 1; }
		int g_is_jumping(lua_State* L) { lua_pushboolean(L, PED::IS_PED_JUMPING(PLAYER::PLAYER_PED_ID())); return 1; }
		int g_is_swimming(lua_State* L) { lua_pushboolean(L, PED::IS_PED_SWIMMING(PLAYER::PLAYER_PED_ID())); return 1; }
		int g_give_weapon(lua_State* L)
		{
			std::string n = luaL_checkstring(L, 1);
			int ammo = (int)luaL_optinteger(L, 2, 250);
			Hash h = GAMEPLAY::GET_HASH_KEY(&n[0]);
			if (!WEAPON::IS_WEAPON_VALID(h)) { lua_pushboolean(L, 0); return 1; }
			WEAPON::GIVE_WEAPON_TO_PED(PLAYER::PLAYER_PED_ID(), h, std::max(0, std::min(9999, ammo)), false, false);
			lua_pushboolean(L, 1);
			return 1;
		}
		int g_refill_ammo(lua_State* L)
		{
			Ped me = PLAYER::PLAYER_PED_ID();
			Hash w = 0;
			if (WEAPON::GET_CURRENT_PED_WEAPON(me, &w, true) && w && w != 0xA2719263)
			{
				int mx = 0;
				if (WEAPON::GET_MAX_AMMO(me, w, &mx) && mx > 0) WEAPON::SET_PED_AMMO(me, w, mx);
			}
			return 0;
		}
		int g_spawn_vehicle(lua_State* L)
		{
			lua_pushboolean(L, More::SpawnVehicleByModel(luaL_checkstring(L, 1)));
			return 1;
		}
		int g_set_weather(lua_State* L)
		{
			std::string n = luaL_checkstring(L, 1);
			GAMEPLAY::SET_WEATHER_TYPE_NOW_PERSIST(&n[0]);
			return 0;
		}
		int g_set_time(lua_State* L)
		{
			TIME::SET_CLOCK_TIME(std::max(0, std::min(23, (int)luaL_checkinteger(L, 1))), std::max(0, std::min(59, (int)luaL_optinteger(L, 2, 0))), 0);
			return 0;
		}
		int g_key_down(lua_State* L)
		{
			int k = (int)luaL_checkinteger(L, 1);
			lua_pushboolean(L, k > 0 && k < 256 && (GetAsyncKeyState(k) & 0x8000));
			return 1;
		}
		int g_key_pressed(lua_State* L)
		{
			int k = (int)luaL_checkinteger(L, 1);
			lua_pushboolean(L, k > 0 && k < 256 && g_keyNow[k] && !g_keyPrev[k]);
			return 1;
		}
		int u_log(lua_State* L) { Log::Msg("[Lua] %s", luaL_checkstring(L, 1)); return 0; }
		int u_now(lua_State* L) { lua_pushinteger(L, (lua_Integer)GetTickCount64()); return 1; }

		void Reg(lua_State* L, const char* tbl, const luaL_Reg* fns)
		{
			lua_newtable(L);
			luaL_setfuncs(L, fns, 0);
			lua_setglobal(L, tbl);
		}

		void OpenApi(lua_State* L)
		{
			static const luaL_Reg menuFns[] = {
				{"button", l_menu_button}, {"toggle", l_menu_toggle}, {"int", l_menu_int}, {"separator", l_menu_separator}, {nullptr, nullptr} };
			static const luaL_Reg scriptFns[] = { {"info", l_script_info}, {"on_tick", l_script_on_tick}, {nullptr, nullptr} };
			static const luaL_Reg gameFns[] = {
				{"notify", g_notify}, {"coords", g_coords}, {"teleport", g_teleport}, {"ground_z", g_ground_z},
				{"health", g_health}, {"max_health", g_max_health}, {"set_health", g_set_health},
				{"armor", g_armor}, {"set_armor", g_set_armor}, {"in_vehicle", g_in_vehicle}, {"repair_vehicle", g_repair_vehicle},
				{"wanted", g_wanted}, {"set_wanted", g_set_wanted}, {"speed", g_speed},
				{"velocity", g_velocity}, {"set_velocity", g_set_velocity},
				{"is_running", g_is_running}, {"is_sprinting", g_is_sprinting}, {"is_jumping", g_is_jumping}, {"is_swimming", g_is_swimming},
				{"give_weapon", g_give_weapon}, {"refill_ammo", g_refill_ammo},
				{"spawn_vehicle", g_spawn_vehicle}, {"set_weather", g_set_weather}, {"set_time", g_set_time},
				{"key_down", g_key_down}, {"key_pressed", g_key_pressed}, {nullptr, nullptr} };
			static const luaL_Reg utilFns[] = { {"log", u_log}, {"now_ms", u_now}, {nullptr, nullptr} };
			Reg(L, "menu", menuFns); Reg(L, "script", scriptFns); Reg(L, "game", gameFns); Reg(L, "util", utilFns);
		}

		// ======================= muat / tutup =======================
		void CloseScript(Script& s)
		{
			if (s.L) { lua_close(s.L); s.L = nullptr; }
			s.entries.clear();
			s.tickRef = LUA_NOREF;
		}

		void LoadOne(const std::string& path, const std::string& fname)
		{
			g_scripts.emplace_back();
			Script& s = g_scripts.back();
			s.file = fname;
			s.name = fname.size() > 4 ? fname.substr(0, fname.size() - 4) : fname;

			s.L = lua_newstate(Alloc, &s.memUsed);
			if (!s.L) { s.loadError = "gagal membuat state Lua"; s.disabled = true; return; }
			lua_State* L = s.L;

			// pustaka aman saja
			luaL_requiref(L, "_G", luaopen_base, 1); lua_pop(L, 1);
			luaL_requiref(L, LUA_TABLIBNAME, luaopen_table, 1); lua_pop(L, 1);
			luaL_requiref(L, LUA_STRLIBNAME, luaopen_string, 1); lua_pop(L, 1);
			luaL_requiref(L, LUA_MATHLIBNAME, luaopen_math, 1); lua_pop(L, 1);
			luaL_requiref(L, LUA_UTF8LIBNAME, luaopen_utf8, 1); lua_pop(L, 1);
			static const char* kBlocked[] = { "dofile", "loadfile", "load", "loadstring", "collectgarbage", nullptr };
			for (int i = 0; kBlocked[i]; i++) { lua_pushnil(L); lua_setglobal(L, kBlocked[i]); }
			lua_getglobal(L, "string"); lua_pushnil(L); lua_setfield(L, -2, "dump"); lua_pop(L, 1);

			lua_pushlightuserdata(L, &s); lua_setfield(L, LUA_REGISTRYINDEX, "exter_script");
			OpenApi(L);
			lua_sethook(L, Hook, LUA_MASKCOUNT, kHookEvery);

			lua_pushcfunction(L, Traceback);
			int h = lua_gettop(L);
			s.hookCount = 0;
			int rc = luaL_loadfilex(L, path.c_str(), "t");	// hanya teks, bukan bytecode
			if (rc == LUA_OK) rc = lua_pcall(L, 0, 0, h);
			if (rc != LUA_OK)
			{
				s.loadError = Short(lua_tostring(L, -1) ? lua_tostring(L, -1) : "error");
				lua_pop(L, 1);
				s.disabled = true;
				Log::Error("[Lua] gagal memuat %s: %s", fname.c_str(), s.loadError.c_str());
			}
			else
			{
				Log::Msg("[Lua] dimuat: %s (%d menu)", s.name.c_str(), (int)s.entries.size());
				// pulihkan pengaturan tersimpan (toggle / angka) dan beri tahu skrip
				for (Entry& e : s.entries)
				{
					if (e.type != LE_TOGGLE && e.type != LE_INT) continue;
					int sv = LoadSaved(s, e);
					if (sv == kNoSaved) continue;
					if (e.type == LE_TOGGLE)
					{
						bool on = sv != 0;
						if (on != e.on) { e.on = on; CallRef(s, e.ref, 1, e.on, 0); }
					}
					else
					{
						sv = std::max(e.mn, std::min(e.mx, sv));
						if (sv != e.val) { e.val = sv; CallRef(s, e.ref, 2, false, e.val); }
					}
				}
			}
			lua_settop(L, 0);
		}

		const char* kExample =
			"-- Contoh skrip ExterCore. Taruh file .lua di folder ini; muncul otomatis di Menu Utama > Lua Scripts.\n"
			"script.info(\"Contoh Skrip\", \"Exter Interactive\")\n\n"
			"menu.separator(\"Contoh\")\n"
			"menu.button(\"Sembuhkan + Armor\", function()\n"
			"  game.set_health(game.max_health())\n"
			"  game.set_armor(100)\n"
			"  game.notify(\"Health dan armor penuh\")\n"
			"end)\n\n"
			"local auto_armor = false\n"
			"menu.toggle(\"Auto Armor\", function(on) auto_armor = on end)\n\n"
			"script.on_tick(function()\n"
			"  if auto_armor and game.armor() < 50 then game.set_armor(100) end\n"
			"end)\n";

		void EnsureDir()
		{
			std::string dir = ScriptsDir();
			if (GetFileAttributesA(dir.c_str()) == INVALID_FILE_ATTRIBUTES)
			{
				CreateDirectoryA(dir.c_str(), nullptr);
				FILE* f = nullptr;
				if (fopen_s(&f, (dir + "contoh.lua").c_str(), "wb") == 0 && f) { fputs(kExample, f); fclose(f); }
			}
		}

		void LoadAll()
		{
			EnsureDir();
			std::vector<std::string> files;
			WIN32_FIND_DATAA fd;
			HANDLE hf = FindFirstFileA((ScriptsDir() + "*.lua").c_str(), &fd);
			if (hf != INVALID_HANDLE_VALUE)
			{
				do { if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) files.push_back(fd.cFileName); } while (FindNextFileA(hf, &fd));
				FindClose(hf);
			}
			std::sort(files.begin(), files.end());
			for (size_t i = 0; i < files.size() && i < 64; i++) LoadOne(ScriptsDir() + files[i], files[i]);
			g_loaded = true;
		}
	}

	bool Available() { return true; }
	int Count() { return (int)g_scripts.size(); }

	void Shutdown()
	{
		for (Script& s : g_scripts) CloseScript(s);
		g_scripts.clear();
		g_loaded = false;
		g_selected = -1;
	}

	void Reload()
	{
		Shutdown();
		LoadAll();
		Note("~g~[Lua] " + std::to_string(g_scripts.size()) + " skrip dimuat ulang");
	}

	void Loop()
	{
		if (!Mod_running) { if (g_loaded) Shutdown(); return; }
		if (!g_loaded) LoadAll();

		for (int k = 1; k < 256; k++) { g_keyPrev[k] = g_keyNow[k]; g_keyNow[k] = (GetAsyncKeyState(k) & 0x8000) != 0; }

		for (Script& s : g_scripts)
			if (!s.disabled && s.L && s.tickRef != LUA_NOREF) CallRef(s, s.tickRef, 0, false, 0);
	}

	// ======================= menu =======================
	void DrawScriptList()
	{
		Menu::Title("Lua Scripts");
		if (g_scripts.empty()) Menu::Break("~c~Belum ada skrip di folder scripts");
		for (size_t i = 0; i < g_scripts.size(); i++)
		{
			Script& s = g_scripts[i];
			std::string lbl = s.name;
			if (!s.loadError.empty()) lbl = "~r~" + s.name + " ~c~(error)";
			else if (s.disabled) lbl = "~y~" + s.name + " ~c~(nonaktif)";
			else lbl += "  ~c~(" + std::to_string(s.entries.size()) + ")";
			if (Menu::Option(lbl.c_str()))
			{
				if (!s.loadError.empty()) { std::string m = s.loadError; if (m.size() > 90) m.resize(90); Note("~r~" + m); }
				else { g_selected = (int)i; Menu::MenuLevelHandler::MoveMenu(LuaScriptMenu); }
			}
		}
		if (Menu::Option("~g~Muat Ulang Semua Skrip")) Reload();
		Menu::Break("~c~Folder: scripts (di samping ExterCore.dll)");
	}

	void DrawScript()
	{
		if (g_selected < 0 || g_selected >= (int)g_scripts.size()) { Menu::Title("Lua Script"); return; }
		Script& s = g_scripts[g_selected];
		Menu::Title(s.name.c_str());
		if (!s.author.empty()) { std::string a = "~c~by " + s.author; Menu::Break(a.c_str()); }
		for (Entry& e : s.entries)
		{
			switch (e.type)
			{
			case LE_BREAK: Menu::Break(e.label.c_str()); break;
			case LE_BUTTON: if (Menu::Option(e.label.c_str())) CallRef(s, e.ref, 0, false, 0); break;
			case LE_TOGGLE:
			{
				bool prev = e.on;
				Menu::Toggle(e.label.c_str(), e.on);
				if (e.on != prev) { SaveValue(s, e, e.on ? 1 : 0); CallRef(s, e.ref, 1, e.on, 0); }
				break;
			}
			case LE_INT:
			{
				int prev = e.val;
				Menu::Int(e.label.c_str(), e.val, e.mn, e.mx);
				if (e.val != prev) { SaveValue(s, e, e.val); CallRef(s, e.ref, 2, false, e.val); }
				break;
			}
			}
		}
	}
}
#endif
