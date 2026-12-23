#include "stdafx.h"
#include <math.h>

// ===== Animasi UI =====
namespace {
	float uiOpen = 0.0f;	// 0 = tertutup, 1 = terbuka penuh
	float uiPage = 1.0f;	// transisi antar submenu
	float uiAlpha = 1.0f, uiSlide = 0.0f;
	float hlY = 0.0f;		// posisi highlight
	float frameMs = 16.0f;
	bool hlSnap = true;
	DWORD lastTick = 0;
	SubMenus shownMenu = NOMENU;
	int shownOption = 1;
	SubMenus realMenu;
	int realOption;

	float baseAlpha = 1.0f, baseSlide = 0.0f;	// nilai dasar frame ini (sebelum stagger baris)
	float thumbY = 0.0f, thumbH = 0.0f;		// scrollbar halus
	bool thumbSnap = true;

	int Fade(int a) { return (int)(a * uiAlpha); }
	float Clamp01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }
	float Pulse() { return 0.5f + 0.5f * sinf((float)(GetTickCount() % 100000) * 0.0045f); }

	// Animasi masuk per baris (stagger): tiap baris muncul bergantian
	void BeginRow(int row) {
		float t = Clamp01(uiPage * 1.7f - (row > 14 ? 14 : row) * 0.07f);
		float inv = 1.0f - t;
		float e = 1.0f - inv * inv * inv;
		float side = Menu::Settings::menuX < 0.5f ? -1.0f : 1.0f;
		uiAlpha = baseAlpha * e;
		uiSlide = baseSlide + side * inv * 0.018f;
	}
	void EndRow() { uiAlpha = baseAlpha; uiSlide = baseSlide; }

	// Logo Exter: huruf "E" blok 3D hijau (digambar dari kotak, tanpa texture)
	void DrawLogo(float ox, float oy, float H, float pulse)
	{
		const float W = H * 0.62f;			// lebar logo (koordinat layar 16:9 dikompensasi)
		const float t = H * 0.20f;			// tebal lengan
		const float left = ox - W * 0.5f, top = oy - H * 0.5f;
		const RGBA c  = Menu::Settings::titleRect;
		const RGBA dk{ c.r * 7 / 10, c.g * 7 / 10, c.b * 7 / 10, 255 };		// sisi gelap (3D)
		const RGBA lt{ c.r + (255 - c.r) / 4, c.g + (255 - c.g) / 4, c.b + (255 - c.b) / 4, 255 };
		float side = W * 0.16f;				// sisi kiri (kedalaman)
		float stemW = W * 0.24f;
		// sisi gelap kiri
		Menu::Drawing::Rect(dk, { left + side * 0.5f, oy }, { side, H });
		// batang utama
		Menu::Drawing::Rect(c, { left + side + stemW * 0.5f, oy }, { stemW, H });
		// tiga lengan (atas, tengah lebih pendek, bawah)
		float ax = left + side + stemW;
		float armW = W - side - stemW;
		Menu::Drawing::Rect(c, { ax + armW * 0.5f, top + t * 0.5f }, { armW, t });
		Menu::Drawing::Rect(c, { ax + armW * 0.36f, oy }, { armW * 0.72f, t * 0.85f });
		Menu::Drawing::Rect(c, { ax + armW * 0.5f, top + H - t * 0.5f }, { armW, t });
		// ujung lengan lebih gelap (kesan volume)
		Menu::Drawing::Rect(dk, { ax + armW - W * 0.03f, top + t * 0.5f }, { W * 0.06f, t });
		Menu::Drawing::Rect(dk, { ax + armW - W * 0.03f, top + H - t * 0.5f }, { W * 0.06f, t });
		// garis highlight tipis seperti di logo asli
		RGBA wl{ 255, 255, 255, (int)(170 + 60 * pulse) };
		Menu::Drawing::Rect(wl, { left + side, oy }, { 0.0007f, H });
		Menu::Drawing::Rect(wl, { ax + armW * 0.5f, top + 0.0004f }, { armW, 0.0007f });
		Menu::Drawing::Rect(lt, { left + side + stemW * 0.5f, top + 0.0004f }, { stemW, 0.0007f });
	}

	float Highlight(float target) {
		if (hlSnap) { hlY = target; hlSnap = false; }
		else hlY += (target - hlY) * (1.0f - expf(-frameMs / 45.0f));
		return hlY;
	}

	// Teks opsi terpilih bergeser halus ke kanan saat highlight mendekat
	float HoverShift(bool onThis, float rowY) {
		if (!onThis) return 0.0f;
		float d = fabsf(hlY - rowY) / 0.040f;
		return 0.006f * Clamp01(1.0f - d);
	}

	// Bar highlight + aksen kiri bercahaya + kilau berdenyut
	void DrawHighlight(float y) {
		float pl = Pulse();
		RGBA sc = Menu::Settings::scroller;
		sc.a = (int)(sc.a * (0.82f + 0.18f * pl));
		Menu::Drawing::Rect(sc, { Menu::Settings::menuX, y }, { 0.21f, 0.040f });
		Menu::Drawing::Rect({ 255, 255, 255, (int)(18 + 14 * pl) }, { Menu::Settings::menuX, y - 0.0095f }, { 0.21f, 0.0185f });
		RGBA ac = Menu::Settings::titleRect;
		float side = Menu::Settings::menuX < 0.5f ? 1.0f : -1.0f;
		Menu::Drawing::Rect({ ac.r, ac.g, ac.b, 255 }, { Menu::Settings::menuX - 0.1045f, y }, { 0.0030f, 0.040f });
		Menu::Drawing::Rect({ ac.r, ac.g, ac.b, (int)(60 + 60 * pl) }, { Menu::Settings::menuX - 0.1015f, y }, { 0.0040f, 0.040f });
		(void)side;
	}
}

bool Menu::Anim::Begin()
{
	DWORD now = GetTickCount();
	frameMs = lastTick ? (float)(now - lastTick) : 16.0f;
	if (frameMs > 50.0f) frameMs = 50.0f;
	lastTick = now;

	bool visible = Settings::m_Open && Settings::currentMenu != NOMENU;
	uiOpen += (visible ? frameMs : -frameMs) * Settings::animSpeed / 220.0f;	// durasi buka/tutup 220 ms
	if (uiOpen > 1.0f) uiOpen = 1.0f;
	if (uiOpen <= 0.0f) { uiOpen = 0.0f; hlSnap = true; return false; }

	realMenu = Settings::currentMenu;
	realOption = Settings::currentOption;

	if (visible) {
		if (realMenu != shownMenu) { uiPage = 0.0f; hlSnap = true; thumbSnap = true; }
		shownMenu = realMenu;
		shownOption = realOption;
	}
	else {
		// saat menutup, tetap gambar halaman terakhir tanpa menerima input
		Settings::currentMenu = shownMenu;
		Settings::currentOption = shownOption;
		Settings::selectPressed = Settings::leftPressed = Settings::rightPressed = false;
	}

	uiPage += frameMs * Settings::animSpeed / 160.0f;
	if (uiPage > 1.0f) uiPage = 1.0f;

	float inv = 1.0f - uiOpen;
	float ease = 1.0f - inv * inv * inv;
	float side = Settings::menuX < 0.5f ? -1.0f : 1.0f;
	uiSlide = side * ((1.0f - ease) * 0.08f + (1.0f - uiPage) * (1.0f - uiPage) * 0.012f);
	uiAlpha = ease * (0.55f + 0.45f * uiPage);
	baseAlpha = uiAlpha; baseSlide = uiSlide;
	return true;
}

void Menu::Anim::Finish()
{
	if (!(Settings::m_Open && realMenu != NOMENU)) {
		Settings::currentMenu = realMenu;
		Settings::currentOption = realOption;
	}
	uiAlpha = 1.0f;
	uiSlide = 0.0f;
	baseAlpha = 1.0f; baseSlide = 0.0f;
}

void Menu::Drawing::Text(const char * text, RGBAF rgbaf, VECTOR2 position, VECTOR2_2 size, bool center)
{
	UI::SET_TEXT_CENTRE(center);
	UI::SET_TEXT_COLOUR(rgbaf.r, rgbaf.g, rgbaf.b, Fade(rgbaf.a));
	UI::SET_TEXT_FONT(rgbaf.f);
	UI::SET_TEXT_SCALE(size.w, size.h);
	UI::SET_TEXT_DROPSHADOW(1, 0, 0, 0, 0);
	UI::SET_TEXT_EDGE(1, 0, 0, 0, 0);
	UI::SET_TEXT_OUTLINE();
	UI::BEGIN_TEXT_COMMAND_DISPLAY_TEXT("STRING");
	UI::ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME((char*)text);
	UI::END_TEXT_COMMAND_DISPLAY_TEXT(position.x + uiSlide, position.y);
}

void Menu::Drawing::Spriter(std::string Streamedtexture, std::string textureName, float x, float y, float width, float height, float rotation, int r, int g, int b, int a)
{
	if (!GRAPHICS::HAS_STREAMED_TEXTURE_DICT_LOADED((char*)Streamedtexture.c_str()))
	{
		GRAPHICS::REQUEST_STREAMED_TEXTURE_DICT((char*)Streamedtexture.c_str(), false);
	}
	else
	{
		GRAPHICS::DRAW_SPRITE((char*)Streamedtexture.c_str(), (char*)textureName.c_str(), x + uiSlide, y, width, height, rotation, r, g, b, Fade(a));
	}
}

void Menu::Drawing::Rect(RGBA rgba, VECTOR2 position, VECTOR2_2 size)
{
	GRAPHICS::DRAW_RECT(position.x + uiSlide, position.y, size.w, size.h, rgba.r, rgba.g, rgba.b, Fade(rgba.a));
}

float gGlareDir;
float conv360(float base, float min, float max)
{
	float fVar0;
	if (min == max) return min;
	fVar0 = max - min;
	base -= SYSTEM::ROUND((base - min) / fVar0) * fVar0;
	if (base < min) base += fVar0;
	return base;
}

bool Menu::Settings::m_Open = false;
bool Menu::Settings::scrollbar = true;
float Menu::Settings::menuX = 0.75f;
float Menu::Settings::menuY = 0.09f;
bool Menu::Settings::selectPressed = false;
bool Menu::Settings::leftPressed = false;
bool Menu::Settings::rightPressed = false;
bool firstopen = true;
int Menu::Settings::maxVisOptions = 14;
int Menu::Settings::currentOption = 0;
int Menu::Settings::optionCount = 0;
SubMenus Menu::Settings::currentMenu;
int Menu::Settings::menuLevel = 0;
int Menu::Settings::optionsArray[1000];
SubMenus Menu::Settings::menusArray[1000];

RGBAF Menu::Settings::count{ 255, 255, 255, 255, 6 };
RGBAF Menu::Settings::titleText{ 255, 255, 255, 255, 7 };
RGBA Menu::Settings::titleRect{ 21, 174, 112, 255 };		// hijau Exter
RGBAF Menu::Settings::optionText{ 255, 255, 255, 255, 6 };
RGBAF Menu::Settings::breakText{ 255, 255, 255, 255, 1 };
RGBAF Menu::Settings::arrow{ 255, 255, 255, 255, 3 };                          // Mod Menu Colors 
RGBA Menu::Settings::optionRect{ 9, 11, 16, 175 };
RGBA Menu::Settings::endoptionRect{ 9, 11, 16, 235 };
RGBA Menu::Settings::scroller{ 21, 174, 112, 150 };
RGBAF Menu::Settings::integre{ 255, 255, 255, 255, 2 };
RGBA Menu::Settings::line{ 255, 255, 255, 255 };
RGBA Menu::Settings::primary{ 255, 0, 0 };
RGBA Menu::Settings::secondary{ 0, 255, 0 };;

std::string StreamTextureFile, StreamTexture, TextureName;
void Menu::Title(const char * title)
{
	// dont use .YTD here
	Drawing::Spriter(StreamTexture/*Streaming texture*/, TextureName/*your texture name in your ytd file*/, Settings::menuX, 0.084f, 0.21f, 0.090f, 0, 255, 255, 255, 255);

	Drawing::Text("", Settings::titleText, { Settings::menuX, 0.08f }, { 0.85f, 0.85f }, true);

	// ===== Banner Exter Interactive =====
	{
		EndRow();
		float pl = Pulse();
		RGBA ac = Settings::titleRect;
		float cx = Settings::menuX;
		Drawing::Rect({ 7, 7, 13, 245 }, { cx, 0.084f }, { 0.21f, 0.090f });						// latar gelap
		Drawing::Rect({ ac.r, ac.g, ac.b, 60 }, { cx, 0.1135f }, { 0.21f, 0.031f });				// glow bawah
		Drawing::Rect({ ac.r, ac.g, ac.b, 28 }, { cx, 0.0555f }, { 0.21f, 0.026f });				// glow atas
		Drawing::Rect({ ac.r, ac.g, ac.b, 255 }, { cx - 0.1035f, 0.084f }, { 0.0030f, 0.090f });	// strip kiri
		Drawing::Rect({ ac.r, ac.g, ac.b, 255 }, { cx + 0.1035f, 0.084f }, { 0.0030f, 0.090f });	// strip kanan
		float ph = (float)(GetTickCount() % 3200) / 3200.0f;										// kilau melintas
		Drawing::Rect({ 255, 255, 255, (int)(26 * sinf(ph * 3.14159f)) }, { cx - 0.105f + ph * 0.21f, 0.084f }, { 0.040f, 0.090f });
		RGBAF big{ 255, 255, 255, 255, 7 };
		RGBAF subTxt{ ac.r + (255 - ac.r) / 2, ac.g + (255 - ac.g) / 2, ac.b + (255 - ac.b) / 2, (int)(200 + 55 * pl), 4 };
		RGBAF ver{ 150, 150, 160, 255, 4 };
		// (logo dimatikan atas permintaan; fungsi DrawLogo tetap ada, panggil lagi kalau ingin dipakai)
		Drawing::Text("EXTER", big, { cx, 0.0425f }, { 1.05f, 1.05f }, true);
		Drawing::Text("I N T E R A C T I V E", subTxt, { cx, 0.0985f }, { 0.30f, 0.30f }, true);
		Drawing::Text("v" Mod_Menu_Version, ver, { cx + 0.090f, 0.1085f }, { 0.22f, 0.22f }, true);
	}
	//Drawing::Spriter("arcadeui_kitty_claw", "arcadeui_kitty_claw", Settings::menuX, 0.084f, 0.21f, 0.090f, 0, 255, 255, 255, 255);
	//Drawing::Spriter("commonmenu", "gradient_nav", Settings::menuX, 0.084f, 0.21f, 0.090f, 0, 255, 255, 255, 255);

	Drawing::Spriter("CommonMenu", "interaction_bgd", Settings::menuX, 0.145f, 0.21f, 0.035f, 180, 0, 0, 0, 215);
	Drawing::Rect({ 12, 14, 20, 235 }, { Settings::menuX, 0.145f }, { 0.21f, 0.035f });
	Drawing::Rect({ Settings::titleRect.r, Settings::titleRect.g, Settings::titleRect.b, 255 }, { Settings::menuX - 0.1035f, 0.145f }, { 0.0030f, 0.035f });
	Drawing::Text(title, Settings::optionText, { Settings::menuX - /*x = side>*/0.1f, /*y = upp>*/0.1285f }, { 0.42f, 0.42f }, false);

	// Garis aksen berdenyut + kilau bergerak di bawah judul
	EndRow();
	{
		float pl = Pulse();
		RGBA acc{ Settings::titleRect.r, Settings::titleRect.g, Settings::titleRect.b, (int)(170 + 85 * pl) };
		Drawing::Rect(acc, { Settings::menuX, 0.1625f }, { 0.21f, 0.0030f });
		float ph = (float)(GetTickCount() % 2200) / 2200.0f;
		float sx = Settings::menuX - 0.105f + ph * 0.21f;
		Drawing::Rect({ 255, 255, 255, (int)(150 * sinf(ph * 3.14159f)) }, { sx, 0.1625f }, { 0.030f, 0.0030f });
	}


	// Disable Controls
	UI::HIDE_HELP_TEXT_THIS_FRAME();
	CAM::SET_CINEMATIC_BUTTON_ACTIVE(0);
	UI::HIDE_HUD_COMPONENT_THIS_FRAME(10);
	UI::HIDE_HUD_COMPONENT_THIS_FRAME(6);
	UI::HIDE_HUD_COMPONENT_THIS_FRAME(7);
	UI::HIDE_HUD_COMPONENT_THIS_FRAME(9);
	UI::HIDE_HUD_COMPONENT_THIS_FRAME(8);
	CONTROLS::DISABLE_CONTROL_ACTION(2, INPUT_NEXT_CAMERA, true);
	CONTROLS::DISABLE_CONTROL_ACTION(2, INPUT_CHARACTER_WHEEL, true);
	CONTROLS::DISABLE_CONTROL_ACTION(2, INPUT_MELEE_ATTACK_LIGHT, true);
	CONTROLS::DISABLE_CONTROL_ACTION(2, INPUT_MELEE_ATTACK_HEAVY, true);
	CONTROLS::DISABLE_CONTROL_ACTION(2, INPUT_MULTIPLAYER_INFO, true);
	CONTROLS::DISABLE_CONTROL_ACTION(2, INPUT_PHONE, true);
	CONTROLS::DISABLE_CONTROL_ACTION(2, INPUT_MELEE_ATTACK_ALTERNATE, true);
	CONTROLS::DISABLE_CONTROL_ACTION(2, INPUT_VEH_CIN_CAM, true);
	CONTROLS::DISABLE_CONTROL_ACTION(2, INPUT_MAP_POI, true);
	CONTROLS::DISABLE_CONTROL_ACTION(2, INPUT_PHONE, true);
	CONTROLS::DISABLE_CONTROL_ACTION(2, INPUT_VEH_RADIO_WHEEL, true);
	CONTROLS::DISABLE_CONTROL_ACTION(2, INPUT_VEH_HEADLIGHT, true);
}

bool Menu::Option(const char * option)
{
	Settings::optionCount++;
	BeginRow(Settings::optionCount);
	bool onThis = Settings::currentOption == Settings::optionCount ? true : false;
	if (Settings::currentOption <= 14 && Settings::optionCount <= 14)
	{
		float ry = (Settings::optionCount) * 0.040f + 0.1415f;
		Drawing::Text(option, Settings::optionText, { Settings::menuX - 0.100f + HoverShift(onThis, ry), ry - 0.0165f }, { 0.45f, 0.45f }, false);
		Drawing::Rect(Settings::optionRect, { Settings::menuX, ry }, { 0.21f, 0.040f });
		Drawing::Rect({ 255, 255, 255, 9 }, { Settings::menuX, ry + 0.0196f }, { 0.204f, 0.0006f });
		if (onThis) DrawHighlight(Highlight(ry));
	}
	else if (Settings::optionCount > (Settings::currentOption - 14) && Settings::optionCount <= Settings::currentOption)
	{
		float ry = (Settings::optionCount - (Settings::currentOption - 14)) * 0.040f + 0.1415f;
		Drawing::Text(option, Settings::optionText, { Settings::menuX - 0.100f + HoverShift(onThis, ry), ry - 0.0165f }, { 0.45f, 0.45f }, false);
		Drawing::Rect(Settings::optionRect, { Settings::menuX, ry }, { 0.21f, 0.040f });
		Drawing::Rect({ 255, 255, 255, 9 }, { Settings::menuX, ry + 0.0196f }, { 0.204f, 0.0006f });
		if (onThis) DrawHighlight(Highlight(ry));
	}
	if (Settings::currentOption == Settings::optionCount)
	{
		if (Settings::selectPressed)
		{
			return true;
		}
	}
	return false;
}
bool Menu::Break(const char * option)
{
	Settings::optionCount++;
	bool onThis = Settings::currentOption == Settings::optionCount ? true : false;
	if (Settings::currentOption <= 16 && Settings::optionCount <= 16)
	{
		Drawing::Text(option, Settings::breakText, { Settings::menuX, (Settings::optionCount) * 0.04f + 0.125f }, { 0.45f, 0.45f }, true);
		Drawing::Rect(Settings::optionRect, { Settings::menuX, (Settings::optionCount) * 0.04f + 0.1415f }, { 0.21f, 0.035f });
	}
	else if (Settings::optionCount > (Settings::currentOption - 16) && Settings::optionCount <= Settings::currentOption)
	{
		Drawing::Text(option, Settings::breakText, { Settings::menuX, (Settings::optionCount - (Settings::currentOption - 16)) * 0.04f + 0.125f }, { 0.45f, 0.45f }, true);
		Drawing::Rect(Settings::optionRect, { Settings::menuX,  (Settings::optionCount - (Settings::currentOption - 16)) * 0.04f + 0.1415f }, { 0.21f, 0.035f });
	}
	return false;
}
bool Menu::MenuOption(const char * option, SubMenus newSub)
{
	Option(option);

	if (Settings::currentOption <= Settings::maxVisOptions && Settings::optionCount <= Settings::maxVisOptions)
		Drawing::Text("", Settings::titleText, { Settings::menuX + 0.099f, Settings::optionCount * 0.040f + 0.125f }, { 0.35f, 0.35f }, true);
	else if (Settings::optionCount > Settings::currentOption - Settings::maxVisOptions && Settings::optionCount <= Settings::currentOption)
		Drawing::Text("", Settings::titleText, { Settings::menuX + 0.099f, (Settings::optionCount - (Settings::currentOption - 14)) * 0.040f + 0.12f }, { 0.35f, 0.35f }, true);

	if (Settings::optionCount == Settings::currentOption && Settings::selectPressed) {
		MenuLevelHandler::MoveMenu(newSub);
		return true;
	}
	return false;
}

void Menu::Scrollbar()
{
	if (Settings::optionCount <= 1 || Settings::optionCount >= 150 || !Settings::scrollbar)
		return;

	const float row = 0.040f, top = 0.1215f, cap = 0.019f;
	bool scrolling = Settings::optionCount > Settings::maxVisOptions;
	int rows = scrolling ? Settings::maxVisOptions : Settings::optionCount;
	float height = rows * row;
	float x = Settings::menuX + (Settings::menuX < 0.5f ? 0.1165f : -0.1165f);
	float thumb = scrolling ? height / Settings::optionCount : row;
	float target = top + (Settings::currentOption - 0.5f) * thumb;

	EndRow();
	Drawing::Rect(Settings::optionRect, { x, top + height / 2.0f }, { 0.009f, height });
	Drawing::Rect(Settings::optionRect, { x, top - cap / 2.0f }, { 0.009f, cap });
	Drawing::Rect(Settings::optionRect, { x, top + height + cap / 2.0f }, { 0.009f, cap });
	Drawing::Spriter("commonmenu", "arrowright", x, top - cap / 2.0f, 0.012f, 0.020f, 270, Settings::line.r, Settings::line.g, Settings::line.b, Settings::line.a);
	Drawing::Spriter("commonmenu", "arrowright", x, top + height + cap / 2.0f, 0.012f, 0.020f, 90, Settings::line.r, Settings::line.g, Settings::line.b, Settings::line.a);
	EndRow();
	if (thumbSnap) { thumbY = target; thumbH = thumb; thumbSnap = false; }
	float k = 1.0f - expf(-frameMs / 70.0f);
	thumbY += (target - thumbY) * k;
	thumbH += (thumb - thumbH) * k;
	Drawing::Rect({ Settings::scroller.r, Settings::scroller.g, Settings::scroller.b, 255 }, { x, thumbY }, { 0.006f, thumbH });
}

int ToggleSwitch = 1;

bool Menu::Toggle(const char * option, bool & b00l)
{
	Option(option);
	if (ToggleSwitch == 1)
	{
		if (b00l)
		{
			if (Settings::currentOption <= Settings::maxVisOptions && Settings::optionCount <= Settings::maxVisOptions)
				Drawing::Text(b00l ? "~g~ON" : "~r~OFF", Settings::optionText, { Settings::menuX + 0.068f, Settings::optionCount * 0.04f + 0.128f }, { 0.40f, 0.40f }, true); // 0.35 // 0.125 // 0.45
			else if (Settings::optionCount > Settings::currentOption - Settings::maxVisOptions && Settings::optionCount <= Settings::currentOption)
				Drawing::Text(b00l ? "~g~ON" : "~r~OFF", Settings::optionText, { Settings::menuX + 0.068f, (Settings::optionCount - (Settings::currentOption - 14)) * 0.04f + 0.128f }, { 0.40f, 0.40f }, true);
		}
		else
		{
			if (Settings::currentOption <= Settings::maxVisOptions && Settings::optionCount <= Settings::maxVisOptions)
				Drawing::Text(b00l ? "~g~ON" : "~r~OFF", Settings::optionText, { Settings::menuX + 0.068f, Settings::optionCount * 0.04f + 0.128f }, { 0.40f, 0.40f }, true);
			else if (Settings::optionCount > Settings::currentOption - Settings::maxVisOptions && Settings::optionCount <= Settings::currentOption)
				Drawing::Text(b00l ? "~g~ON" : "~r~OFF", Settings::optionText, { Settings::menuX + 0.068f, (Settings::optionCount - (Settings::currentOption - 14)) * 0.04f + 0.128f }, { 0.40f, 0.40f }, true);
		}
	}

	if (ToggleSwitch == 2)
	{
		if (b00l)
		{
			if (Settings::currentOption <= Settings::maxVisOptions && Settings::optionCount <= Settings::maxVisOptions)
				Drawing::Text(b00l ? "~g~YES" : "~r~NO", Settings::optionText, { Settings::menuX + 0.068f, Settings::optionCount * 0.04f + 0.128f }, { 0.40f, 0.40f }, true); // 0.35 // 0.125 // 0.45
			else if (Settings::optionCount > Settings::currentOption - Settings::maxVisOptions && Settings::optionCount <= Settings::currentOption)
				Drawing::Text(b00l ? "~g~YES" : "~r~NO", Settings::optionText, { Settings::menuX + 0.068f, (Settings::optionCount - (Settings::currentOption - 14)) * 0.04f + 0.128f }, { 0.40f, 0.40f }, true);
		}
		else
		{
			if (Settings::currentOption <= Settings::maxVisOptions && Settings::optionCount <= Settings::maxVisOptions)
				Drawing::Text(b00l ? "~g~YES" : "~r~NO", Settings::optionText, { Settings::menuX + 0.068f, Settings::optionCount * 0.04f + 0.128f }, { 0.40f, 0.40f }, true);
			else if (Settings::optionCount > Settings::currentOption - Settings::maxVisOptions && Settings::optionCount <= Settings::currentOption)
				Drawing::Text(b00l ? "~g~YES" : "~r~NO", Settings::optionText, { Settings::menuX + 0.068f, (Settings::optionCount - (Settings::currentOption - 14)) * 0.04f + 0.128f }, { 0.40f, 0.40f }, true);
		}
	}

	if (ToggleSwitch == 3)
	{
		if (b00l)
		{
			if (Settings::currentOption <= Settings::maxVisOptions && Settings::optionCount <= Settings::maxVisOptions)
				Drawing::Spriter("commonmenu", "shop_tick_icon", Settings::menuX + 0.077f, (Settings::optionCount * 0.04f + 0.138f), 0.023f, 0.047f, 0, 0, 128, 0, 255);
			else if (Settings::optionCount > Settings::currentOption - Settings::maxVisOptions && Settings::optionCount <= Settings::currentOption)
				Drawing::Spriter("commonmenu", "shop_tick_icon", Settings::menuX + 0.077f, ((Settings::optionCount - (Settings::currentOption - 14)) * 0.04f + 0.138f), 0.03f, 0.054f, 0, 0, 128, 0, 255); //4, 101, 247

			if (Settings::currentOption <= Settings::maxVisOptions && Settings::optionCount <= Settings::maxVisOptions)
				Drawing::Spriter("commonmenu", "shop_box_blankb", Settings::menuX + 0.077f, (Settings::optionCount * 0.04f + /*+2*/0.14f), 0.03f, 0.054f, 0, 57, 25, 23, 255);
			else if (Settings::optionCount > Settings::currentOption - Settings::maxVisOptions && Settings::optionCount <= Settings::currentOption)
				Drawing::Spriter("commonmenu", "shop_box_blankb", Settings::menuX + 0.077f, ((Settings::optionCount - (Settings::currentOption - 14)) * 0.04f + 0.14f), 0.03f, 0.054f, 0, 57, 25, 23, 255); //4, 101, 247
		}
		else
		{
			if (Settings::currentOption <= Settings::maxVisOptions && Settings::optionCount <= Settings::maxVisOptions)
				Drawing::Spriter("commonmenu", "shop_box_crossb", Settings::menuX + 0.077f, (Settings::optionCount * 0.04f + 0.14f), 0.032f, 0.054f, 0, 255, 0, 0, 255);
			else if (Settings::optionCount > Settings::currentOption - Settings::maxVisOptions && Settings::optionCount <= Settings::currentOption)
				Drawing::Spriter("commonmenu", "shop_box_crossb", Settings::menuX + 0.077f, ((Settings::optionCount - (Settings::currentOption - 14)) * 0.04f + 0.14f), 0.032f, 0.054f, 0, 255, 0, 0, 255);

		}
	}
	if (Settings::optionCount == Settings::currentOption && Settings::selectPressed) {
		b00l ^= 1;
		if (Settings::toggleNotify)
			notifyleft(Tools::StringToChar(std::string("~w~") + option + (b00l ? "  ~g~ON" : "  ~r~OFF")));
		return true;
	}
	return false;
}
bool Menu::Toggle(const char* option, bool& b00l, std::function<void()> function)
{
	Toggle(option, b00l);

	if (Settings::optionCount == Settings::currentOption && Settings::selectPressed) {
		function();
		return true;
	}
	return false;
}


bool Menu::Int(const char * option, int & _int, int min, int max)
{
	Option(option);

	if (Settings::optionCount == Settings::currentOption) {
		if (Settings::leftPressed) {
			_int > min ? _int-- : _int = max;
		}
		if (Settings::rightPressed) {
			_int < max ? _int++ : _int = min;
		}
	}
	///*secont*/0.04f + /*first*/0.128f
	if (Settings::currentOption <= Settings::maxVisOptions && Settings::optionCount <= Settings::maxVisOptions)
		Drawing::Text(Tools::StringToChar("< " + std::to_string(_int) + " >"), Settings::integre, { Settings::menuX + 0.068f, Settings::optionCount * 0.04f + 0.128f }, { 0.32f, 0.32f }, true);
	else if (Settings::optionCount > Settings::currentOption - Settings::maxVisOptions && Settings::optionCount <= Settings::currentOption)
		Drawing::Text(Tools::StringToChar("< " + std::to_string(_int) + " >"), Settings::integre, { Settings::menuX + 0.068f, (Settings::optionCount - (Settings::currentOption - 14)) * 0.04f + 0.128f }, { 0.32f, 0.32f }, true);

	if (Settings::optionCount == Settings::currentOption && Settings::selectPressed) return true;
	else if (Settings::optionCount == Settings::currentOption && Settings::leftPressed) return true;
	else if (Settings::optionCount == Settings::currentOption && Settings::rightPressed) return true;
	return false;
}
bool Menu::Int(const char * option, int & _int, int min, int max, int step)
{
	Option(option);

	if (Settings::optionCount == Settings::currentOption) {
		if (Settings::leftPressed) {
			_int - step >= min ? _int -= step : _int = max;
		}
		if (Settings::rightPressed) {
			_int + step <= max ? _int += step : _int = min;
		}
	}

	if (Settings::currentOption <= Settings::maxVisOptions && Settings::optionCount <= Settings::maxVisOptions)
		Drawing::Text(Tools::StringToChar("< " + std::to_string(_int) + " >"), Settings::integre, { Settings::menuX + 0.068f, Settings::optionCount * 0.04f + 0.125f }, { 0.32f, 0.32f }, true);
	else if (Settings::optionCount > Settings::currentOption - Settings::maxVisOptions && Settings::optionCount <= Settings::currentOption)
		Drawing::Text(Tools::StringToChar("< " + std::to_string(_int) + " >"), Settings::integre, { Settings::menuX + 0.068f, (Settings::optionCount - (Settings::currentOption - 14)) * 0.04f + 0.125f }, { 0.32f, 0.32f }, true);

	if (Settings::optionCount == Settings::currentOption && Settings::selectPressed) return true;
	else if (Settings::optionCount == Settings::currentOption && Settings::leftPressed) return true;
	else if (Settings::optionCount == Settings::currentOption && Settings::rightPressed) return true;
	return false;
}
#pragma warning(disable: 4244)
bool Menu::Float(const char * option, float & _float, int min, int max)
{
	Option(option);

	if (Settings::optionCount == Settings::currentOption) {
		if (Settings::leftPressed) {
			_float <= min ? _float = max : _float -= 0.1f;
		}
		if (Settings::rightPressed) {
			_float >= max ? _float = min : _float += 0.1f;
		}
		_float < min ? _float = max : _float > max ? _float = min : NULL;
	}

	if (Settings::currentOption <= Settings::maxVisOptions && Settings::optionCount <= Settings::maxVisOptions)
		Drawing::Text(Tools::StringToChar(std::to_string(_float)), Settings::optionText, { Settings::menuX + 0.068f, Settings::optionCount * 0.04f + 0.128f }, { 0.32f, 0.32f }, true);
	else if (Settings::optionCount > Settings::currentOption - Settings::maxVisOptions && Settings::optionCount <= Settings::currentOption)
		Drawing::Text(Tools::StringToChar(std::to_string(_float)), Settings::optionText, { Settings::menuX + 0.068f, (Settings::optionCount - (Settings::currentOption - 14)) * 0.04f + 0.128f }, { 0.32f, 0.32f }, true);

	if (Settings::optionCount == Settings::currentOption && Settings::selectPressed) return true;
	else if (Settings::optionCount == Settings::currentOption && Settings::leftPressed) return true;
	else if (Settings::optionCount == Settings::currentOption && Settings::rightPressed) return true;
	return false;
}
bool Menu::Float(const char * option, float & _float, int min, int max, int step)
{
	Option(option);

	if (Settings::optionCount == Settings::currentOption) {
		if (Settings::leftPressed) {
			_float <= min ? _float = max : _float -= 0.1f;
		}
		if (Settings::rightPressed) {
			_float >= max ? _float = min : _float += 0.1f;
		}
		_float < min ? _float = max : _float > max ? _float = min : NULL;
	}

	if (Settings::currentOption <= Settings::maxVisOptions && Settings::optionCount <= Settings::maxVisOptions)
		Drawing::Text(Tools::StringToChar(std::to_string(_float)), Settings::optionText, { Settings::menuX + 0.068f, Settings::optionCount * 0.04f + 0.128f }, { 0.32f, 0.32f }, true);
	else if (Settings::optionCount > Settings::currentOption - Settings::maxVisOptions && Settings::optionCount <= Settings::currentOption)
		Drawing::Text(Tools::StringToChar(std::to_string(_float)), Settings::optionText, { Settings::menuX + 0.068f, (Settings::optionCount - (Settings::currentOption - 14)) * 0.04f + 0.128f }, { 0.32f, 0.32f }, true);

	if (Settings::optionCount == Settings::currentOption && Settings::selectPressed) return true;
	else if (Settings::optionCount == Settings::currentOption && Settings::leftPressed) return true;
	else if (Settings::optionCount == Settings::currentOption && Settings::rightPressed) return true;
	return false;
}
#pragma warning(default: 4244)
#pragma warning(disable: 4267)
bool Menu::IntVector(const char * option, std::vector<int> Vector, int & position)
{
	Option(option);

	if (Settings::optionCount == Settings::currentOption) {
		int max = Vector.size() - 1;
		int min = 0;
		if (Settings::leftPressed) {
			position >= 1 ? position-- : position = max;
		}
		if (Settings::rightPressed) {
			position < max ? position++ : position = min;
		}
	}

	if (Settings::currentOption <= Settings::maxVisOptions && Settings::optionCount <= Settings::maxVisOptions)
		Drawing::Text(Tools::StringToChar(std::to_string(Vector[position])), Settings::optionText, { Settings::menuX + 0.068f, Settings::optionCount * 0.04f + 0.125f }, { 0.5f, 0.5f }, true);
	else if (Settings::optionCount > Settings::currentOption - Settings::maxVisOptions && Settings::optionCount <= Settings::currentOption)
		Drawing::Text(Tools::StringToChar(std::to_string(Vector[position])), Settings::optionText, { Settings::menuX + 0.068f, (Settings::optionCount - (Settings::currentOption - 14)) * 0.04f + 0.125f }, { 0.5f, 0.5f }, true);

	if (Settings::optionCount == Settings::currentOption && Settings::selectPressed) return true;
	else if (Settings::optionCount == Settings::currentOption && Settings::leftPressed) return true;
	else if (Settings::optionCount == Settings::currentOption && Settings::rightPressed) return true;
	return false;
}
bool Menu::FloatVector(const char * option, std::vector<float> Vector, int & position)
{
	Option(option);

	if (Settings::optionCount == Settings::currentOption) {
		size_t max = Vector.size() - 1;
		int min = 0;
		if (Settings::leftPressed) {
			position >= 1 ? position-- : position = max;
		}
		if (Settings::rightPressed) {
			position < max ? position++ : position = min;
		}
	}

	if (Settings::currentOption <= Settings::maxVisOptions && Settings::optionCount <= Settings::maxVisOptions)
		Drawing::Text(Tools::StringToChar(std::to_string(Vector[position])), Settings::optionText, { Settings::menuX + 0.068f, Settings::optionCount * 0.04f + 0.125f }, { 0.5f, 0.5f }, true);
	else if (Settings::optionCount > Settings::currentOption - Settings::maxVisOptions && Settings::optionCount <= Settings::currentOption)
		Drawing::Text(Tools::StringToChar(std::to_string(Vector[position])), Settings::optionText, { Settings::menuX + 0.068f, (Settings::optionCount - (Settings::currentOption - 14)) * 0.04f + 0.125f }, { 0.5f, 0.5f }, true);

	if (Settings::optionCount == Settings::currentOption && Settings::selectPressed) return true;
	else if (Settings::optionCount == Settings::currentOption && Settings::leftPressed) return true;
	else if (Settings::optionCount == Settings::currentOption && Settings::rightPressed) return true;
	return false;
}
bool Menu::StringVector(const char * option, std::vector<std::string> Vector, int & position)
{
	Option(option);

	if (Settings::optionCount == Settings::currentOption) {
		size_t max = Vector.size() - 1;
		int min = 0;
		if (Settings::leftPressed) {
			position >= 1 ? position-- : position = max;
		}
		if (Settings::rightPressed) {
			position < max ? position++ : position = min;
		}
	}

	if (Settings::currentOption <= Settings::maxVisOptions && Settings::optionCount <= Settings::maxVisOptions)
		Drawing::Text(Tools::StringToChar((Vector[position])), Settings::optionText, { Settings::menuX + 0.068f, Settings::optionCount * 0.04f + 0.125f }, { 0.5f, 0.5f }, true);
	else if (Settings::optionCount > Settings::currentOption - Settings::maxVisOptions && Settings::optionCount <= Settings::currentOption)
		Drawing::Text(Tools::StringToChar((Vector[position])), Settings::optionText, { Settings::menuX + 0.068f, (Settings::optionCount - (Settings::currentOption - 14)) * 0.04f + 0.125f }, { 0.5f, 0.5f }, true);

	if (Settings::optionCount == Settings::currentOption && Settings::selectPressed) return true;
	else if (Settings::optionCount == Settings::currentOption && Settings::leftPressed) return true;
	else if (Settings::optionCount == Settings::currentOption && Settings::rightPressed) return true;
	return false;
}
bool Menu::StringVector(const char * option, std::vector<char*> Vector, int & position)
{
	Option(option);

	if (Settings::optionCount == Settings::currentOption) {
		size_t max = Vector.size() - 1;
		int min = 0;
		if (Settings::leftPressed) {
			position >= 1 ? position-- : position = max;
		}
		if (Settings::rightPressed) {
			position < max ? position++ : position = min;
		}
	}

	if (Settings::currentOption <= Settings::maxVisOptions && Settings::optionCount <= Settings::maxVisOptions)
		Drawing::Text(((Vector[position])), Settings::optionText, { Settings::menuX + 0.068f, Settings::optionCount * 0.04f + 0.125f }, { 0.5f, 0.5f }, true);
	else if (Settings::optionCount > Settings::currentOption - Settings::maxVisOptions && Settings::optionCount <= Settings::currentOption)
		Drawing::Text(((Vector[position])), Settings::optionText, { Settings::menuX + 0.068f, (Settings::optionCount - (Settings::currentOption - 14)) * 0.04f + 0.125f }, { 0.5f, 0.5f }, true);

	if (Settings::optionCount == Settings::currentOption && Settings::selectPressed) return true;
	else if (Settings::optionCount == Settings::currentOption && Settings::leftPressed) return true;
	else if (Settings::optionCount == Settings::currentOption && Settings::rightPressed) return true;
	return false;
}
#pragma warning(default: 4267)
bool Menu::Teleport(const char * option, Vector3 coords)
{
	Option(option);

	if (Settings::optionCount == Settings::currentOption && Settings::selectPressed) {
		Entity handle;
		PED::IS_PED_IN_ANY_VEHICLE(PLAYER::PLAYER_PED_ID(), false) ? handle = PED::GET_VEHICLE_PED_IS_USING(PLAYER::PLAYER_PED_ID()) : handle = PLAYER::PLAYER_PED_ID();
		ENTITY::SET_ENTITY_COORDS(handle, coords.x, coords.y, coords.z, false, false, false, false);
		return true;
	}
	return false;
}
bool Menu::Teleport(const char * option, Vector3 coords, std::function<void()> function)
{
	Teleport(option, coords);

	if (Settings::optionCount == Settings::currentOption && Settings::selectPressed) {
		function();
		return true;
	}
	return false;
}
void Menu::info(const char * info)
{
	if (Settings::currentOption <= 14 && Settings::optionCount <= 14)
	{
		if (bool onThis = true) { Drawing::Text(info, Settings::optionText, { Settings::menuX - 0.100f, 17 * 0.04f + 0.1400f }, { 0.25f, 0.25f }, false); }
	}
	else if (Settings::optionCount > (Settings::currentOption - 14) && Settings::optionCount <= Settings::currentOption)
	{
		if (bool onThis = true) { Drawing::Text(info, Settings::optionText, { Settings::menuX - 0.100f, (Settings::optionCount - (Settings::currentOption - 14)) * 0.04f + 0.1300f }, { 0.25f, 0.25f }, false); }
	}
}
void Menu::End()
{
	// jumlah opsi bisa berkurang; jaga kursor tetap di dalam daftar
	if (Settings::optionCount > 0 && Settings::currentOption > Settings::optionCount)
		Settings::currentOption = Settings::optionCount;
	EndRow();
	int opcount = Settings::optionCount;
	int currop = Settings::currentOption;
	if (opcount > 0) {
		int vis = opcount < 14 ? opcount : 14;
		Drawing::Text("EXTER INTERACTIVE", { 120, 130, 140, 255, 4 }, { Settings::menuX - 0.100f, vis * 0.040f + 0.1645f }, { 0.22f, 0.22f }, false);
		RGBA ac = Settings::titleRect;
		Drawing::Rect({ ac.r, ac.g, ac.b, (int)(120 + 100 * Pulse()) }, { Settings::menuX, vis * 0.040f + 0.1615f }, { 0.21f, 0.0020f });
	}
	if (opcount >= 14) {
		Drawing::Text(Tools::StringToChar(std::to_string(currop) + " / " + std::to_string(opcount)), Settings::count, { Settings::menuX + 0.078f, 17 * 0.0077f }, { 0.35f, 0.35f }, true);
		Drawing::Rect(Settings::endoptionRect, { Settings::menuX, 17 * 0.035f + 0.139f }, { 0.21f, 0.025f });
		//Drawing::Rect(Settings::line, { Settings::menuX, 17 * 0.035f + 0.1235f }, { 0.21f, 0.002f });
		Drawing::Spriter("commonmenu", "shop_arrows_upanddown", Settings::menuX, ((14 + 1) * 0.04f + 0.135f), 0.020f, 0.035f, 180, Settings::line.r, Settings::line.g, Settings::line.b, Settings::line.a);
	}
	else if (opcount > 0) {
		Drawing::Text(Tools::StringToChar(std::to_string(currop) + " / " + std::to_string(opcount)), Settings::count, { Settings::menuX + 0.078f, 17 * 0.0077f }, { 0.35f, 0.35f }, true);
		// original/Drawing::Text(Tools::StringToChar(std::to_string(currop) + " / " + std::to_string(opcount)), Settings::count, { Settings::menuX + 0.078f, (Settings::optionCount + 1) * 0.02f + 0.125f }, { 0.35f, 0.35f }, true);
		Drawing::Rect(Settings::endoptionRect, { Settings::menuX, (Settings::optionCount + 1) * 0.040f + 0.134f }, { 0.21f, 0.025f });
		//Drawing::Rect(Settings::line, { Settings::menuX, (Settings::optionCount + 1) * 0.035f + 0.1235f }, { 0.21f, 0.002f });
		Drawing::Spriter("commonmenu", "shop_arrows_upanddown", Settings::menuX, ((Settings::optionCount + 1) * 0.040f + 0.135f), 0.020f, 0.035f, 180, Settings::line.r, Settings::line.g, Settings::line.b, Settings::line.a);
	}
}

int IconNotification(char *text, char *text2, char *Subject)
{
	UI::_SET_NOTIFICATION_TEXT_ENTRY("STRING");
	UI::ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME(text);
	UI::_SET_NOTIFICATION_MESSAGE_CLAN_TAG("CHAR_GANGAPP", "CHAR_GANGAPP", false, 7, text2, Subject, 1.0, "___Menu");
	return UI::_DRAW_NOTIFICATION(1, 1);
}
void PlaySoundFrontend_default(char* sound_name)
{
	AUDIO::PLAY_SOUND_FRONTEND(-1, sound_name, "HUD_FRONTEND_DEFAULT_SOUNDSET", 0);
}
void PlaySoundFrontend_default2(char* sound_name)
{
	AUDIO::PLAY_SOUND_FRONTEND(-1, sound_name, "DLC_HEIST_BIOLAB_PREP_HACKING_SOUNDS", 0);
}

int Menu::Settings::keyPressDelay = 200;
int Menu::Settings::keyPressPreviousTick = GetTickCount();
int Menu::Settings::keyPressDelay2 = 100;
int Menu::Settings::keyPressPreviousTick2 = GetTickCount();
int Menu::Settings::keyPressDelay3 = 140;
int Menu::Settings::keyPressPreviousTick3 = GetTickCount();
int Menu::Settings::openKey = VK_MULTIPLY;
int Menu::Settings::backKey = VK_NUMPAD0;
int Menu::Settings::upKey = VK_NUMPAD8;
int Menu::Settings::downKey = VK_NUMPAD2;
int Menu::Settings::leftKey = VK_NUMPAD4;
int Menu::Settings::rightKey = VK_NUMPAD6;
int Menu::Settings::selectKey = VK_NUMPAD5;
int Menu::Settings::arrowupKey = VK_UP;
int Menu::Settings::arrowdownKey = VK_DOWN;
int Menu::Settings::arrowleftKey = VK_LEFT;
int Menu::Settings::arrowrightKey = VK_RIGHT;
int Menu::Settings::enterKey = VK_RETURN;
int Menu::Settings::deleteKey = VK_BACK;

#pragma endregion

int Menu::Settings::m_OpenKey = VK_MULTIPLY;
float Menu::Settings::animSpeed = 1.0f;
bool Menu::Settings::toggleNotify = true;
bool Menu::Settings::controllerinput = true;
namespace {
	// Pengatur input menu: tekan sekali = satu aksi; ditahan = mengulang setelah jeda awal (tidak terlalu ringan)
	const DWORD kFirstDelay = 360;	// jeda sebelum mulai mengulang (ms)
	const DWORD kRepeatMove = 130;	// interval ulang naik/turun (ms)
	const DWORD kRepeatAdj  = 120;	// interval ulang kiri/kanan (ms)
	bool  heldKey[8] = {};
	DWORD nextFire[8] = {};

	// aksi sekali per tekanan
	bool Edge(int id, bool down)
	{
		if (!down) { heldKey[id] = false; return false; }
		if (heldKey[id]) return false;
		heldKey[id] = true;
		return true;
	}
	// aksi berulang saat ditahan
	bool Repeat(int id, bool down, DWORD interval)
	{
		DWORD now = GetTickCount();
		if (!down) { heldKey[id] = false; return false; }
		if (!heldKey[id]) { heldKey[id] = true; nextFire[id] = now + kFirstDelay; return true; }
		if (now >= nextFire[id]) { nextFire[id] = now + interval; return true; }
		return false;
	}
}

void Menu::Checks::Controlls()
{
	Settings::selectPressed = false;
	Settings::leftPressed = false;
	Settings::rightPressed = false;

	if (!Config::IsCapturing())		// saat menangkap hotkey baru, jangan proses navigasi
	{
		const bool ctl = Settings::controllerinput;
		const bool open = Settings::m_Open;
		const bool ctlToggle = ctl && CONTROLS::IS_DISABLED_CONTROL_PRESSED(0, ControlScriptRB) && CONTROLS::IS_DISABLED_CONTROL_PRESSED(0, ControlPhoneRight);

		// --- buka / tutup menu ---
		if (Edge(0, IsKeyPressed(Settings::m_OpenKey) || ctlToggle))
		{
			if (!open) {
				Menu::Settings::m_Open = true;
				Settings::menuLevel == 0 ? MenuLevelHandler::MoveMenu(SubMenus::mainmenu) : Settings::menuLevel == 1 ? MenuLevelHandler::BackMenu() : NULL;
			}
			else {
				Settings::menuLevel == 0 ? Menu::Settings::m_Open = true : Menu::Settings::m_Open = false;
				Settings::menuLevel == 0 ? MenuLevelHandler::MoveMenu(SubMenus::mainmenu) : Settings::menuLevel == 1 ? MenuLevelHandler::BackMenu() : NULL;
			}
		}
		else if (open)
		{
			// Numpad ATAU tombol panah (Enter = pilih, Backspace = kembali)
			const bool bUp    = IsKeyPressed(VK_NUMPAD8) || IsKeyPressed(VK_UP)    || (ctl && CONTROLS::IS_DISABLED_CONTROL_PRESSED(0, ControlFrontendUp));
			const bool bDown  = IsKeyPressed(VK_NUMPAD2) || IsKeyPressed(VK_DOWN)  || (ctl && CONTROLS::IS_DISABLED_CONTROL_PRESSED(0, ControlFrontendDown));
			const bool bLeft  = IsKeyPressed(VK_NUMPAD4) || IsKeyPressed(VK_LEFT)  || (ctl && CONTROLS::IS_DISABLED_CONTROL_PRESSED(0, ControlPhoneLeft));
			const bool bRight = IsKeyPressed(VK_NUMPAD6) || IsKeyPressed(VK_RIGHT) || (ctl && CONTROLS::IS_DISABLED_CONTROL_PRESSED(0, ControlPhoneRight));
			const bool bSel   = IsKeyPressed(VK_NUMPAD5) || IsKeyPressed(VK_RETURN) || (ctl && CONTROLS::IS_DISABLED_CONTROL_PRESSED(0, ControlFrontendAccept));
			const bool bBack  = IsKeyPressed(VK_NUMPAD0) || IsKeyPressed(VK_BACK)  || (ctl && CONTROLS::IS_DISABLED_CONTROL_PRESSED(0, ControlFrontendCancel));

			// evaluasi semua tombol tiap frame supaya status "ditahan" selalu terbarui
			const bool fBack = Edge(1, bBack), fUp = Repeat(2, bUp, kRepeatMove), fDown = Repeat(3, bDown, kRepeatMove);
			const bool fRight = Repeat(4, bRight, kRepeatAdj), fLeft = Repeat(5, bLeft, kRepeatAdj), fSel = Edge(6, bSel);

			if (fBack) {
				if (Settings::menuLevel > 0) { MenuLevelHandler::BackMenu(); PlaySoundFrontend_default("BACK"); }
			}
			else if (fUp) {
				Settings::currentOption > 1 ? Settings::currentOption-- : Settings::currentOption = Settings::optionCount;
				if (Settings::menuLevel > 0) PlaySoundFrontend_default("NAV_UP_DOWN");
			}
			else if (fDown) {
				Settings::currentOption < Settings::optionCount ? Settings::currentOption++ : Settings::currentOption = 1;
				if (Settings::menuLevel > 0) PlaySoundFrontend_default("NAV_UP_DOWN");
			}
			else if (fRight) {
				Settings::rightPressed = true;
				if (Settings::menuLevel > 0) PlaySoundFrontend_default("NAV_UP_DOWN");
			}
			else if (fLeft) {
				Settings::leftPressed = true;
				if (Settings::menuLevel > 0) PlaySoundFrontend_default("NAV_UP_DOWN");
			}
			else if (fSel) {
				Settings::selectPressed = true;
				if (Settings::menuLevel > 0) PlaySoundFrontend_default("SELECT");
			}
		}
	}
	Settings::optionCount = 0;
}
#pragma warning(default : 4018)
void Menu::MenuLevelHandler::MoveMenu(SubMenus menu)
{
	Settings::menusArray[Settings::menuLevel] = Settings::currentMenu;
	Settings::optionsArray[Settings::menuLevel] = Settings::currentOption;
	Settings::menuLevel++;
	Settings::currentMenu = menu;
	Settings::currentOption = 1;
}

void Menu::MenuLevelHandler::BackMenu()
{
	Settings::menuLevel--;
	Settings::currentMenu = Settings::menusArray[Settings::menuLevel];
	Settings::currentOption = Settings::optionsArray[Settings::menuLevel];
}

char * Menu::Tools::StringToChar(std::string string)
{
	// Buffer dipakai ulang: _strdup sebelumnya bocor memori setiap frame
	static std::string buffer;
	buffer = string;
	return &buffer[0];
}

void Menu::Files::WriteStringToIni(std::string string, std::string file, std::string app, std::string key)
{
	WritePrivateProfileStringA(app.c_str(), key.c_str(), string.c_str(), file.c_str());
}

std::string Menu::Files::ReadStringFromIni(std::string file, std::string app, std::string key)
{
	char buf[100];
	GetPrivateProfileStringA(app.c_str(), key.c_str(), "NULL", buf, 100, file.c_str());
	return (std::string)buf;
}

void Menu::Files::WriteIntToIni(int intValue, std::string file, std::string app, std::string key)
{
	WriteStringToIni(std::to_string(intValue), file, app, key);
}

int Menu::Files::ReadIntFromIni(std::string file, std::string app, std::string key)
{
	return std::stoi(ReadStringFromIni(file, app, key));
}

void Menu::Files::WriteFloatToIni(float floatValue, std::string file, std::string app, std::string key)
{
	WriteStringToIni((std::to_string(floatValue)), file, app, key);
}

float Menu::Files::ReadFloatFromIni(std::string file, std::string app, std::string key)
{
	return std::stof(ReadStringFromIni(file, app, key));
}

void Menu::Files::WriteBoolToIni(bool b00l, std::string file, std::string app, std::string key)
{
	WriteStringToIni(b00l ? "true" : "false", file, app, key);
}

bool Menu::Files::ReadBoolFromIni(std::string file, std::string app, std::string key)
{
	return ReadStringFromIni(file, app, key) == "true" ? true : false;
}

void Menu::Vehicle(std::string texture1, std::string texture2)
{
	if (Menu::Settings::menuX < 0.78f)
	{
		if (Menu::Settings::optionCount == Menu::Settings::currentOption) { Menu::Drawing::Spriter(texture1, texture2, Menu::Settings::menuX + 0.24f, 0.2f, 0.11f, 0.11f, 0, 255, 255, 255, 255); }
	}
	else { if (Menu::Settings::optionCount == Menu::Settings::currentOption) { Menu::Drawing::Spriter(texture1, texture2, Menu::Settings::menuX - 0.24f, 0.2f, 0.11f, 0.11f, 0, 255, 255, 255, 255); } }
}
void Menu::Speedometer(char* text)
{
	Drawing::Text(text, Settings::titleText, { 0.84f, 0.8800f }, { 0.70f, 0.70f }, false);
}
void Menu::fps(char* text)
{
	Drawing::Text(text, Settings::optionText, { 0.84f, 0.050f }, { 0.70f, 0.70f }, false);
}
void Menu::AddSmallTitle(char* text)
{
	if (Menu::Settings::menuX < 0.78f)
	{
		Drawing::Text(text, Settings::titleText, { Settings::menuX + 0.175f, 0.090f }, { 0.425f, 0.425f }, true);
		Drawing::Spriter("CommonMenu", "", Settings::menuX + 0.175f, 0.1175f - 0.019f, 0.115f, 0.045f, 180, Settings::titleRect.r, Settings::titleRect.g, Settings::titleRect.b, Settings::titleRect.a);
	}
	else
	{
		Drawing::Text(text, Settings::titleText, { Settings::menuX - 0.175f, 0.090f }, { 0.425f, 0.425f }, true);
		Drawing::Spriter("CommonMenu", "", Settings::menuX - 0.175f, 0.1175f - 0.019f, 0.115f, 0.045f, 180, Settings::titleRect.r, Settings::titleRect.g, Settings::titleRect.b, Settings::titleRect.a);
	}
}
void Menu::AddSmallInfo(char* text, short line)
{
	if (Menu::Settings::menuX < 0.78f)
	{
		if (line == 1) {
			Drawing::Rect(Settings::optionRect, { Settings::menuX + 0.175f, ((16 * 0.035f) / 2.0f) + 0.159f - 0.135f }, { 0.115f, 16 * 0.035f + -0.193f });
		}
		Drawing::Text(text, Settings::count, { Settings::menuX + 0.120f, (line * 0.020f) + 0.123f }, { 0.375f, 0.375f }, false);
	}
	else
	{
		if (line == 1) {
			Drawing::Rect(Settings::optionRect, { Settings::menuX - 0.175f, ((16 * 0.035f) / 2.0f) + 0.159f - 0.135f }, { 0.115f, 16 * 0.035f + -0.193f });
		}
		Drawing::Text(text, Settings::count, { Settings::menuX - 0.228f, (line * 0.020f) + 0.123f }, { 0.375f, 0.375f }, false);
	}
}
void Menu::AddSmallTitle2(char* text)
{
	if (Menu::Settings::menuX < 0.78f)
	{
		Drawing::Text(text, Settings::titleText, { Settings::menuX + 0.175f, 0.090f }, { 0.425f, 0.425f }, true);
		Drawing::Spriter("CommonMenu", "", Settings::menuX + 0.175f, 0.1175f - 0.019f, 0.115f, 0.045f, 180, Settings::titleRect.r, Settings::titleRect.g, Settings::titleRect.b, Settings::titleRect.a);
	}
	else
	{
		Drawing::Text(text, Settings::titleText, { Settings::menuX - 0.175f, 0.090f }, { 0.425f, 0.425f }, true);
		Drawing::Spriter("CommonMenu", "", Settings::menuX - 0.175f, 0.1175f - 0.019f, 0.115f, 0.045f, 180, Settings::titleRect.r, Settings::titleRect.g, Settings::titleRect.b, Settings::titleRect.a);
	}
}

void Menu::AddSmallInfo2(char* text, short line)
{
	if (Menu::Settings::menuX < 0.78f)
	{
		if (line == 1) {
			Drawing::Rect(Settings::optionRect, { Settings::menuX + 0.175f, ((13 * 0.035f) / 2.0f) + 0.159f - 0.135f }, { 0.115f, 13 * 0.035f + -0.193f });
		}
		Drawing::Text(text, Settings::count, { Settings::menuX + 0.120f, (line * 0.020f) + 0.123f }, { 0.375f, 0.375f }, false);
	}
	else
	{
		if (line == 1) {
			Drawing::Rect(Settings::optionRect, { Settings::menuX - 0.175f, ((13 * 0.035f) / 2.0f) + 0.159f - 0.135f }, { 0.115f, 13 * 0.035f + -0.193f });
		}
		Drawing::Text(text, Settings::count, { Settings::menuX - 0.228f, (line * 0.020f) + 0.123f }, { 0.375f, 0.375f }, false);
	}
}

void Menu::AddSmallTitle3(char* text)
{
	if (Menu::Settings::menuX < 0.78f)
	{
		Drawing::Text(text, Settings::titleText, { Settings::menuX + 0.175f, 0.090f }, { 0.425f, 0.425f }, true);
		Drawing::Spriter("CommonMenu", "", Settings::menuX + 0.175f, 0.1175f - 0.019f, 0.115f, 0.045f, 180, Settings::titleRect.r, Settings::titleRect.g, Settings::titleRect.b, Settings::titleRect.a);
	}
	else
	{
		Drawing::Text(text, Settings::titleText, { Settings::menuX - 0.175f, 0.090f }, { 0.425f, 0.425f }, true);
		Drawing::Spriter("CommonMenu", "", Settings::menuX - 0.175f, 0.1175f - 0.019f, 0.115f, 0.045f, 180, Settings::titleRect.r, Settings::titleRect.g, Settings::titleRect.b, Settings::titleRect.a);
	}
}

void Menu::AddSmallInfo3(char* text, short line)
{
	if (Menu::Settings::menuX < 0.78f)
	{
		if (line == 1) {
			Drawing::Rect(Settings::optionRect, { Settings::menuX + 0.175f, ((11 * 0.035f) / 2.0f) + 0.159f - 0.135f }, { 0.115f, 11 * 0.035f + -0.193f });
		}
		Drawing::Text(text, Settings::count, { Settings::menuX + 0.120f, (line * 0.020f) + 0.123f }, { 0.375f, 0.375f }, false);
	}
	else
	{
		if (line == 1) {
			Drawing::Rect(Settings::optionRect, { Settings::menuX - 0.175f, ((11 * 0.035f) / 2.0f) + 0.159f - 0.135f }, { 0.115f, 11 * 0.035f + -0.193f });
		}
		Drawing::Text(text, Settings::count, { Settings::menuX - 0.228f, (line * 0.020f) + 0.123f }, { 0.375f, 0.375f }, false);
	}
}