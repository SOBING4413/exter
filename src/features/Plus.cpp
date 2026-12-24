#include "stdafx.h"
#include <cmath>
#include <string>
#include <algorithm>

#ifdef min
#undef min
#endif
#ifdef max
#undef max
#endif

namespace Plus {
	bool DriftMode = false;
	bool Freecam = false;

	namespace {
		void Note(const std::string& s) { notifyleft(Menu::Tools::StringToChar(s)); }
		int Clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
		Vehicle CurVeh()
		{
			Ped me = PLAYER::PLAYER_PED_ID();
			return PED::IS_PED_IN_ANY_VEHICLE(me, false) ? PED::GET_VEHICLE_PED_IS_USING(me) : 0;
		}

		// ---------- drift ----------
		Vehicle driftVeh = 0;

		// ---------- neon ----------
		bool neonSide[4] = { false, false, false, false };		// kiri, kanan, depan, belakang
		bool neonRainbow = false;
		int neonColor = 0;
		struct NC { const char* name; int r, g, b; };
		const NC kNeon[] = {
			{"Exter Hijau", 21, 174, 112}, {"Merah", 255, 0, 0}, {"Biru", 0, 60, 255}, {"Pink", 255, 0, 150},
			{"Cyan", 0, 230, 255}, {"Putih", 255, 255, 255}, {"Kuning", 255, 220, 0}, {"Ungu", 150, 0, 255}, {"Oranye", 255, 100, 0}
		};
		const int kNeonCount = (int)(sizeof(kNeon) / sizeof(kNeon[0]));
		float hue = 0.0f;

		void Hsv(float h, int& r, int& g, int& b)
		{
			float x = h * 6.0f; int i = (int)x; float f = x - i, q = 1.0f - f;
			float R = 0, G = 0, B = 0;
			switch (i % 6) { case 0: R = 1; G = f; break; case 1: R = q; G = 1; break; case 2: G = 1; B = f; break;
			case 3: G = q; B = 1; break; case 4: R = f; B = 1; break; default: R = 1; B = q; break; }
			r = (int)(R * 255); g = (int)(G * 255); b = (int)(B * 255);
		}
		void ApplyNeon(Vehicle v, int r, int g, int b)
		{
			for (int i = 0; i < 4; i++) VEHICLE::_SET_VEHICLE_NEON_LIGHT_ENABLED(v, i, neonSide[i]);
			VEHICLE::_SET_VEHICLE_NEON_LIGHTS_COLOUR(v, r, g, b);
		}

		// ---------- animasi ----------
		struct Scn { const char* label; const char* name; };
		const Scn kScn[] = {
			{"Merokok", "WORLD_HUMAN_SMOKING"}, {"Pamer Otot", "WORLD_HUMAN_MUSCLE_FLEX"}, {"Yoga", "WORLD_HUMAN_YOGA"},
			{"Push Up", "WORLD_HUMAN_PUSH_UPS"}, {"Sit Up", "WORLD_HUMAN_SIT_UPS"}, {"Berpesta", "WORLD_HUMAN_PARTYING"},
			{"Bersorak", "WORLD_HUMAN_CHEERING"}, {"Minum", "WORLD_HUMAN_DRINKING"}, {"Berjemur", "WORLD_HUMAN_SUNBATHE_BACK"},
			{"Turis (Peta)", "WORLD_HUMAN_TOURIST_MAP"}, {"Berjaga", "WORLD_HUMAN_GUARD_STAND"}, {"Menunggu Gelisah", "WORLD_HUMAN_STAND_IMPATIENT"},
			{"Nongkrong", "WORLD_HUMAN_HANG_OUT_STREET"}, {"Jogging di Tempat", "WORLD_HUMAN_JOG_STANDING"}
		};
		struct Walk { const char* label; const char* clip; };
		const Walk kWalk[] = {
			{"Berani", "move_m@brave"}, {"Percaya Diri", "move_m@confident"}, {"Agak Mabuk", "move_m@drunk@slightlydrunk"},
			{"Sangat Mabuk", "move_m@drunk@verydrunk"}, {"Mencurigakan", "move_m@shadyped@a"}, {"Jagoan", "move_m@tough_guy@"}
		};
		std::string pendingClip;
		DWORD pendingSince = 0;

		// ---------- freecam ----------
		Cam fcam = 0;
		bool fcamActive = false;
		float fx = 0, fy = 0, fz = 0, fpitch = 0, fyaw = 0;
		const float kDeg = 0.0174533f;

		void FreecamStart()
		{
			Vector3 c = CAM::GET_GAMEPLAY_CAM_COORD();
			Vector3 r = CAM::GET_GAMEPLAY_CAM_ROT(2);
			fx = c.x; fy = c.y; fz = c.z; fpitch = r.x; fyaw = r.z;
			std::string nm = "DEFAULT_SCRIPTED_CAMERA";
			fcam = CAM::CREATE_CAM(&nm[0], 1);
			if (!fcam) { Freecam = false; Note("~r~Gagal membuat kamera"); return; }
			CAM::SET_CAM_COORD(fcam, fx, fy, fz);
			CAM::SET_CAM_ROT(fcam, fpitch, 0.0f, fyaw, 2);
			CAM::SET_CAM_ACTIVE(fcam, true);
			CAM::RENDER_SCRIPT_CAMS(true, false, 0, true, false);
			fcamActive = true;
		}
		void FreecamStop()
		{
			if (fcamActive)
			{
				CAM::RENDER_SCRIPT_CAMS(false, false, 0, true, false);
				CAM::SET_CAM_ACTIVE(fcam, false);
				CAM::DESTROY_CAM(fcam, false);
				ENTITY::FREEZE_ENTITY_POSITION(PLAYER::PLAYER_PED_ID(), false);
			}
			fcam = 0; fcamActive = false;
		}
		void FreecamTick()
		{
			Ped me = PLAYER::PLAYER_PED_ID();
			ENTITY::FREEZE_ENTITY_POSITION(me, true);
			float lr = CONTROLS::GET_DISABLED_CONTROL_NORMAL(0, 1), ud = CONTROLS::GET_DISABLED_CONTROL_NORMAL(0, 2);
			fyaw -= lr * 6.0f; fpitch -= ud * 6.0f;
			fpitch = fpitch > 89.0f ? 89.0f : (fpitch < -89.0f ? -89.0f : fpitch);
			float sp = 0.6f * ((GetAsyncKeyState(VK_SHIFT) & 0x8000) ? 4.0f : 1.0f);
			float yaw = fyaw * kDeg, pit = fpitch * kDeg;
			float fwdx = -sinf(yaw) * cosf(pit), fwdy = cosf(yaw) * cosf(pit), fwdz = sinf(pit);
			float rx = cosf(yaw), ry = sinf(yaw);
			if (GetAsyncKeyState('W') & 0x8000) { fx += fwdx * sp; fy += fwdy * sp; fz += fwdz * sp; }
			if (GetAsyncKeyState('S') & 0x8000) { fx -= fwdx * sp; fy -= fwdy * sp; fz -= fwdz * sp; }
			if (GetAsyncKeyState('D') & 0x8000) { fx += rx * sp; fy += ry * sp; }
			if (GetAsyncKeyState('A') & 0x8000) { fx -= rx * sp; fy -= ry * sp; }
			if (GetAsyncKeyState('E') & 0x8000) fz += sp;
			if (GetAsyncKeyState('Q') & 0x8000) fz -= sp;
			CAM::SET_CAM_COORD(fcam, fx, fy, fz);
			CAM::SET_CAM_ROT(fcam, fpitch, 0.0f, fyaw, 2);
		}

		// ---------- kepadatan & cuaca ----------
		bool DensityOn = false;
		int trafficPct = 100, pedPct = 100;
		bool WxOn = false;
		int rainLvl = 0, windLvl = 0;
		bool lastWx = false;

		// ---------- HUD ----------
		bool OvHeading = false, OvClock = false, OvWaypoint = false;
		bool CrossOn = false;
		int CrossStyle = 1, CrossSize = 3, CrossColor = 0;
		struct CC { const char* name; int r, g, b; };
		const CC kCross[] = { {"Hijau", 21, 220, 130}, {"Merah", 255, 40, 40}, {"Putih", 255, 255, 255}, {"Kuning", 255, 220, 0}, {"Cyan", 0, 230, 255} };
		const char* const kCrossStyle[] = { "Titik", "Plus", "Plus + Titik" };

		void Text(const char* s, float x, float y)
		{
			RGBAF col{ 255, 255, 255, 255, 4 };
			Menu::Drawing::Text(s, col, { x, y }, { 0.38f, 0.38f }, false);
		}

		void DrawCrosshair()
		{
			int sz = Clampi(CrossSize, 1, 10), st = Clampi(CrossStyle, 0, 2), ci = Clampi(CrossColor, 0, 4);
			RGBA c{ kCross[ci].r, kCross[ci].g, kCross[ci].b, 235 };
			float u = 0.0008f * sz, v = u * 1.7778f;
			if (st == 0 || st == 2) Menu::Drawing::Rect(c, { 0.5f, 0.5f }, { u * 1.4f, v * 1.4f });
			if (st == 1 || st == 2)
			{
				float len = 5.0f, gap = (st == 2) ? 3.0f : 1.5f, th = 0.55f;
				float off = (gap + len * 0.5f);
				Menu::Drawing::Rect(c, { 0.5f + off * u, 0.5f }, { len * u, v * th });
				Menu::Drawing::Rect(c, { 0.5f - off * u, 0.5f }, { len * u, v * th });
				Menu::Drawing::Rect(c, { 0.5f, 0.5f + off * v }, { u * th, len * v });
				Menu::Drawing::Rect(c, { 0.5f, 0.5f - off * v }, { u * th, len * v });
			}
		}
	}

	void RegisterConfig()
	{
		Config::Bind("Plus", "NeonColor", &neonColor);
		Config::Bind("Plus", "DensityOn", &DensityOn);
		Config::Bind("Plus", "TrafficPct", &trafficPct);
		Config::Bind("Plus", "PedPct", &pedPct);
		Config::Bind("Plus", "OvHeading", &OvHeading);
		Config::Bind("Plus", "OvClock", &OvClock);
		Config::Bind("Plus", "OvWaypoint", &OvWaypoint);
		Config::Bind("Plus", "CrossOn", &CrossOn);
		Config::Bind("Plus", "CrossStyle", &CrossStyle);
		Config::Bind("Plus", "CrossSize", &CrossSize);
		Config::Bind("Plus", "CrossColor", &CrossColor);
		Config::Bind("Theme", "PanelAlpha", &Menu::Settings::optionRect.a);
		Config::Bind("Theme", "PanelAlphaEnd", &Menu::Settings::endoptionRect.a);
	}

	void Shutdown()
	{
		if (fcamActive) FreecamStop();
		Freecam = false;
		if (driftVeh) { VEHICLE::SET_VEHICLE_REDUCE_GRIP(driftVeh, false); driftVeh = 0; }
		if (lastWx) { GAMEPLAY::_SET_RAIN_FX_INTENSITY(-1.0f); GAMEPLAY::SET_WIND_SPEED(0.0f); lastWx = false; }
	}

	void Loop()
	{
		if (!Mod_running) { Shutdown(); return; }
		Ped me = PLAYER::PLAYER_PED_ID();
		Vehicle v = CurVeh();

		// drift
		if (DriftMode && v)
		{
			if (driftVeh && driftVeh != v) VEHICLE::SET_VEHICLE_REDUCE_GRIP(driftVeh, false);
			driftVeh = v;
			VEHICLE::SET_VEHICLE_REDUCE_GRIP(v, true);
		}
		else if (driftVeh)
		{
			VEHICLE::SET_VEHICLE_REDUCE_GRIP(driftVeh, false);
			driftVeh = 0;
		}

		// neon pelangi
		if (neonRainbow && v)
		{
			hue += 0.004f; if (hue >= 1.0f) hue -= 1.0f;
			int r, g, b; Hsv(hue, r, g, b);
			ApplyNeon(v, r, g, b);
		}

		// gaya jalan (tunggu anim set termuat)
		if (!pendingClip.empty())
		{
			STREAMING::REQUEST_ANIM_SET(&pendingClip[0]);
			if (STREAMING::HAS_ANIM_SET_LOADED(&pendingClip[0]))
			{
				invoke<Void>(0xAF8A94EDE7712BEF, me, &pendingClip[0], 0.25f);		// PED::SET_PED_MOVEMENT_CLIPSET
				pendingClip.clear();
			}
			else if (GetTickCount() - pendingSince > 4000) { Note("~r~Gaya jalan gagal dimuat"); pendingClip.clear(); }
		}

		// freecam
		if (Freecam && !fcamActive) FreecamStart();
		else if (!Freecam && fcamActive) FreecamStop();
		if (fcamActive) FreecamTick();

		// kepadatan
		if (DensityOn)
		{
			float t = Clampi(trafficPct, 0, 100) / 100.0f, p = Clampi(pedPct, 0, 100) / 100.0f;
			VEHICLE::SET_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(t);
			VEHICLE::SET_RANDOM_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(t);
			VEHICLE::SET_PARKED_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(t);
			PED::SET_PED_DENSITY_MULTIPLIER_THIS_FRAME(p);
			PED::SET_SCENARIO_PED_DENSITY_MULTIPLIER_THIS_FRAME(p, p);
		}

		// hujan & angin
		if (WxOn)
		{
			GAMEPLAY::_SET_RAIN_FX_INTENSITY(Clampi(rainLvl, 0, 10) / 10.0f);
			GAMEPLAY::SET_WIND_SPEED((float)Clampi(windLvl, 0, 12));
			lastWx = true;
		}
		else if (lastWx)
		{
			GAMEPLAY::_SET_RAIN_FX_INTENSITY(-1.0f);
			GAMEPLAY::SET_WIND_SPEED(0.0f);
			lastWx = false;
		}

		// overlay HUD (kanan atas)
		if (OvHeading || OvClock || OvWaypoint)
		{
			float y = 0.012f; char buf[96];
			if (OvHeading)
			{
				float bearing = 360.0f - ENTITY::GET_ENTITY_HEADING(me);
				while (bearing >= 360.0f) bearing -= 360.0f; while (bearing < 0.0f) bearing += 360.0f;
				static const char* dirs[] = { "U", "TL", "T", "TG", "S", "BD", "B", "BL" };
				sprintf_s(buf, "~g~ARAH ~w~%s %d", dirs[((int)((bearing + 22.5f) / 45.0f)) % 8], (int)bearing);
				Text(buf, 0.86f, y); y += 0.026f;
			}
			if (OvClock)
			{
				sprintf_s(buf, "~g~WAKTU ~w~%02d:%02d", TIME::GET_CLOCK_HOURS(), TIME::GET_CLOCK_MINUTES());
				Text(buf, 0.86f, y); y += 0.026f;
			}
			if (OvWaypoint)
			{
				if (UI::IS_WAYPOINT_ACTIVE())
				{
					Vector3 w = get_blip_marker(), p = ENTITY::GET_ENTITY_COORDS(me, true);
					float dx = w.x - p.x, dy = w.y - p.y, d = sqrtf(dx * dx + dy * dy);
					if (d >= 1000.0f) sprintf_s(buf, "~g~WAYPOINT ~w~%.1f km", d / 1000.0f); else sprintf_s(buf, "~g~WAYPOINT ~w~%d m", (int)d);
				}
				else sprintf_s(buf, "~g~WAYPOINT ~c~tidak ada");
				Text(buf, 0.86f, y); y += 0.026f;
			}
		}

		if (CrossOn && !fcamActive) DrawCrosshair();
	}

	// ======================= MENU =======================
	void DrawVehicle()
	{
		Menu::Title("Drift & Neon");
		Menu::Toggle("Drift Mode (grip dikurangi)", DriftMode);
		Menu::Break("~c~Neon (perlu masuk kendaraan)");
		Menu::Toggle("Neon Kiri", neonSide[0]);
		Menu::Toggle("Neon Kanan", neonSide[1]);
		Menu::Toggle("Neon Depan", neonSide[2]);
		Menu::Toggle("Neon Belakang", neonSide[3]);
		if (Menu::Option("Nyalakan Semua Neon")) { for (bool& b : neonSide) b = true; }
		if (Menu::Option("Matikan Semua Neon")) { for (bool& b : neonSide) b = false; neonRainbow = false; }
		Menu::Toggle("Neon Pelangi", neonRainbow);
		if (neonColor < 0 || neonColor >= kNeonCount) neonColor = 0;
		std::string lbl = std::string("Warna Neon: ~y~") + kNeon[neonColor].name;
		if (Menu::Option(lbl.c_str())) neonColor = (neonColor + 1) % kNeonCount;

		Vehicle v = CurVeh();
		if (v && !neonRainbow) ApplyNeon(v, kNeon[neonColor].r, kNeon[neonColor].g, kNeon[neonColor].b);
		else if (!v) Menu::Break("~y~Masuk kendaraan dulu");
	}

	void DrawAnim()
	{
		Menu::Title("Animasi & Gaya Jalan");
		Menu::Break("~c~Animasi");
		for (const Scn& s : kScn)
			if (Menu::Option(s.label)) AI::TASK_START_SCENARIO_IN_PLACE(PLAYER::PLAYER_PED_ID(), (char*)s.name, 0, true);
		if (Menu::Option("~r~Berhenti Animasi")) AI::CLEAR_PED_TASKS_IMMEDIATELY(PLAYER::PLAYER_PED_ID());
		Menu::Break("~c~Gaya Jalan");
		for (const Walk& w : kWalk)
			if (Menu::Option(w.label)) { pendingClip = w.clip; pendingSince = GetTickCount(); }
		if (Menu::Option("~y~Reset Gaya Jalan")) PED::RESET_PED_MOVEMENT_CLIPSET(PLAYER::PLAYER_PED_ID(), 0.25f);
	}

	void DrawWorld()
	{
		Menu::Title("Kamera & Cuaca Lanjutan");
		Menu::Toggle("Freecam (WASD, Q/E, Shift cepat)", Freecam);
		Menu::Toggle("Atur Kepadatan Lalu Lintas/Pejalan", DensityOn);
		Menu::Int("Kepadatan Kendaraan (persen)", trafficPct, 0, 100, 10);
		Menu::Int("Kepadatan Pejalan (persen)", pedPct, 0, 100, 10);
		Menu::Toggle("Atur Hujan & Angin", WxOn);
		Menu::Int("Intensitas Hujan (0-10)", rainLvl, 0, 10);
		Menu::Int("Kecepatan Angin (0-12)", windLvl, 0, 12);
		Menu::Break("~c~Freecam: pemain dibekukan selama aktif");
	}

	void DrawHud()
	{
		Menu::Title("HUD & Crosshair");
		Menu::Toggle("Arah Mata Angin", OvHeading);
		Menu::Toggle("Jam Game", OvClock);
		Menu::Toggle("Jarak ke Waypoint", OvWaypoint);
		Menu::Toggle("Crosshair Kustom", CrossOn);
		CrossStyle = Clampi(CrossStyle, 0, 2); CrossColor = Clampi(CrossColor, 0, 4); CrossSize = Clampi(CrossSize, 1, 10);
		std::string a = std::string("Gaya Crosshair: ~y~") + kCrossStyle[CrossStyle];
		if (Menu::Option(a.c_str())) CrossStyle = (CrossStyle + 1) % 3;
		std::string b = std::string("Warna Crosshair: ~y~") + kCross[CrossColor].name;
		if (Menu::Option(b.c_str())) CrossColor = (CrossColor + 1) % 5;
		Menu::Int("Ukuran Crosshair", CrossSize, 1, 10);
	}

	void DrawThemeEditor()
	{
		Menu::Title("Editor Warna");
		RGBA before = Menu::Settings::titleRect;
		Menu::Int("Merah", Menu::Settings::titleRect.r, 0, 255, 5);
		Menu::Int("Hijau", Menu::Settings::titleRect.g, 0, 255, 5);
		Menu::Int("Biru", Menu::Settings::titleRect.b, 0, 255, 5);
		RGBA& t = Menu::Settings::titleRect;
		t.r = Clampi(t.r, 0, 255); t.g = Clampi(t.g, 0, 255); t.b = Clampi(t.b, 0, 255);
		if (t.r != before.r || t.g != before.g || t.b != before.b)
		{
			Features::rainbowmenu = false;
			Menu::Settings::scroller = { t.r, t.g, t.b, Menu::Settings::scroller.a };
		}
		Menu::Int("Transparansi Panel", Menu::Settings::optionRect.a, 40, 255, 5);
		Menu::Settings::optionRect.a = Clampi(Menu::Settings::optionRect.a, 40, 255);
		Menu::Settings::endoptionRect.a = Clampi(Menu::Settings::optionRect.a + 60, 40, 255);
		if (Menu::Option("Reset ke Exter Hijau"))
		{
			Features::rainbowmenu = false;
			Menu::Settings::titleRect = { 21, 174, 112, 255 };
			Menu::Settings::scroller = { 21, 174, 112, 150 };
			Menu::Settings::optionRect.a = 175; Menu::Settings::endoptionRect.a = 235;
		}
		Menu::Break("~c~Warna tersimpan otomatis");
	}
}
