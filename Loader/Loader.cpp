// ExterCore Loader
// Menunggu GTA V benar-benar siap, memeriksa DLL (64-bit), lalu memuat ExterCore.dll ke proses game.
// Taruh Loader.exe dan ExterCore.dll di folder yang sama. Dijalankan sebagai Administrator (otomatis).
//
// Opsi (opsional):  Loader.exe --delay 10   tambahan detik tunggu setelah jendela game muncul (default 8)
//                   Loader.exe --eject      lepas ExterCore.dll dari game (alternatif tombol Delete)
#include <windows.h>
#include <tlhelp32.h>
#include <string>
#include <cstdio>
#include <cwchar>
#include <ctime>
#include <cstdint>
#include <cstdarg>
#pragma comment(lib, "version.lib")

#define LOADER_VERSION L"3.0"
#define BRAND L"Exter Interactive"

// ====================== UI konsol ======================
static HANDLE g_con = GetStdHandle(STD_OUTPUT_HANDLE);
enum { C_BLACK = 0, C_BLUE = 9, C_GREEN = 10, C_CYAN = 11, C_RED = 12, C_MAG = 13, C_YELLOW = 14, C_WHITE = 15, C_GRAY = 8, C_SILVER = 7 };

static void Color(WORD c) { SetConsoleTextAttribute(g_con, c); }
static void Out(const wchar_t* s) { DWORD w; WriteConsoleW(g_con, s, (DWORD)wcslen(s), &w, nullptr); }
static void OutC(WORD c, const wchar_t* s) { Color(c); Out(s); }
static void Fmt(WORD c, const wchar_t* fmt, ...)
{
	wchar_t buf[1024];
	va_list va; va_start(va, fmt);
	_vsnwprintf_s(buf, _countof(buf), _TRUNCATE, fmt, va);
	va_end(va);
	OutC(c, buf);
}

static void SetupConsole()
{
	SetConsoleTitleW(L"ExterCore Loader v" LOADER_VERSION L"  |  " BRAND);
	// ukuran jendela & buffer yang rapi
	SMALL_RECT tiny{ 0, 0, 1, 1 };
	SetConsoleWindowInfo(g_con, TRUE, &tiny);
	COORD sz{ 78, 300 };
	SetConsoleScreenBufferSize(g_con, sz);
	SMALL_RECT r{ 0, 0, 77, 28 };
	SetConsoleWindowInfo(g_con, TRUE, &r);
	CONSOLE_CURSOR_INFO ci{ 100, FALSE };	// sembunyikan kursor
	SetConsoleCursorInfo(g_con, &ci);
}

static void Clear()
{
	CONSOLE_SCREEN_BUFFER_INFO i; GetConsoleScreenBufferInfo(g_con, &i);
	DWORD n; COORD o{ 0, 0 };
	FillConsoleOutputCharacterW(g_con, L' ', i.dwSize.X * i.dwSize.Y, o, &n);
	FillConsoleOutputAttribute(g_con, C_SILVER, i.dwSize.X * i.dwSize.Y, o, &n);
	SetConsoleCursorPosition(g_con, o);
}

static void Sleepy(int ms) { Sleep(ms); }

static void Banner()
{
	Clear();
	static const wchar_t* logo[] = {
		L"  ███████╗██╗  ██╗████████╗███████╗██████╗  ",
		L"  ██╔════╝╚██╗██╔╝╚══██╔══╝██╔════╝██╔══██╗ ",
		L"  █████╗   ╚███╔╝    ██║   █████╗  ██████╔╝ ",
		L"  ██╔══╝   ██╔██╗    ██║   ██╔══╝  ██╔══██╗ ",
		L"  ███████╗██╔╝ ██╗   ██║   ███████╗██║  ██║ ",
		L"  ╚══════╝╚═╝  ╚═╝   ╚═╝   ╚══════╝╚═╝  ╚═╝ ",
	};
	static const WORD grad[] = { C_GREEN, C_GREEN, C_GREEN, 2, 2, 2 };
	Out(L"\r\n");
	for (int i = 0; i < 6; i++) { OutC(grad[i], logo[i]); Out(L"\r\n"); Sleepy(35); }
	OutC(C_GRAY, L"  ──────────────────────────────────────────────────────────────────────\r\n");
	OutC(C_WHITE, L"   C O R E   L O A D E R"); OutC(C_GRAY, L"      v"); Fmt(C_GREEN, L"%s", LOADER_VERSION);
	OutC(C_GRAY, L"      by "); OutC(C_YELLOW, BRAND); Out(L"\r\n");
	OutC(C_GRAY, L"  ──────────────────────────────────────────────────────────────────────\r\n\r\n");
}

static void Say(WORD color, const wchar_t* tag, const wchar_t* fmt, ...)
{
	wchar_t buf[1024];
	va_list va; va_start(va, fmt);
	_vsnwprintf_s(buf, _countof(buf), _TRUNCATE, fmt, va);
	va_end(va);
	OutC(C_GRAY, L"  ▌");
	wchar_t t[16]; _snwprintf_s(t, _countof(t), _TRUNCATE, L" %-6s", tag);
	OutC(color, t);
	OutC(C_GRAY, L"│ ");
	OutC(C_SILVER, buf);
	Out(L"\r\n");
}

// baris animasi (spinner) di tempat; dihentikan dengan EndSpin
static int g_spin = 0;
static void Spin(const wchar_t* text, int pct = -1)
{
	static const wchar_t* frames[] = { L"|", L"/", L"-", L"\\" };
	CONSOLE_SCREEN_BUFFER_INFO i; GetConsoleScreenBufferInfo(g_con, &i);
	COORD p{ 0, i.dwCursorPosition.Y };
	DWORD n; FillConsoleOutputCharacterW(g_con, L' ', i.dwSize.X, p, &n);
	SetConsoleCursorPosition(g_con, p);
	OutC(C_GRAY, L"  ▌"); OutC(C_GREEN, L" "); OutC(C_GREEN, frames[(g_spin++ / 2) % 4]); OutC(C_GRAY, L"    │ ");
	OutC(C_SILVER, text);
	if (pct >= 0) {
		OutC(C_GRAY, L"  [");
		int fill = pct * 20 / 100;
		for (int k = 0; k < 20; k++) OutC(k < fill ? C_GREEN : C_GRAY, k < fill ? L"█" : L"░");
		Fmt(C_GRAY, L"] "); Fmt(C_WHITE, L"%3d%%", pct);
	}
}
static void EndSpin()
{
	CONSOLE_SCREEN_BUFFER_INFO i; GetConsoleScreenBufferInfo(g_con, &i);
	COORD p{ 0, i.dwCursorPosition.Y };
	DWORD n; FillConsoleOutputCharacterW(g_con, L' ', i.dwSize.X, p, &n);
	SetConsoleCursorPosition(g_con, p);
}

static void Box(WORD c, const wchar_t* l1, const wchar_t* l2 = nullptr, const wchar_t* l3 = nullptr)
{
	const wchar_t* ls[3] = { l1, l2, l3 };
	OutC(c, L"\r\n  ╭────────────────────────────────────────────────────────────────╮\r\n");
	for (auto l : ls) {
		if (!l) continue;
		wchar_t b[128]; _snwprintf_s(b, _countof(b), _TRUNCATE, L"  │  %-61s│\r\n", l);
		OutC(c, b);
	}
	OutC(c, L"  ╰────────────────────────────────────────────────────────────────╯\r\n");
}

static DWORD FindProcess(const wchar_t* name)
{
	DWORD pid = 0;
	HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
	if (snap == INVALID_HANDLE_VALUE) return 0;
	PROCESSENTRY32W pe{ sizeof(pe) };
	if (Process32FirstW(snap, &pe))
		do { if (_wcsicmp(pe.szExeFile, name) == 0) { pid = pe.th32ProcessID; break; } } while (Process32NextW(snap, &pe));
	CloseHandle(snap);
	return pid;
}

static HMODULE FindModule(DWORD pid, const wchar_t* dllName)
{
	HMODULE found = nullptr;
	HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
	if (snap == INVALID_HANDLE_VALUE) return nullptr;
	MODULEENTRY32W me{ sizeof(me) };
	if (Module32FirstW(snap, &me))
		do { if (_wcsicmp(me.szModule, dllName) == 0) { found = (HMODULE)me.modBaseAddr; break; } } while (Module32NextW(snap, &me));
	CloseHandle(snap);
	return found;
}

struct WinSearch { DWORD pid; bool found; };
static BOOL CALLBACK EnumWin(HWND h, LPARAM lp)
{
	WinSearch* ws = (WinSearch*)lp;
	DWORD pid = 0; GetWindowThreadProcessId(h, &pid);
	if (pid == ws->pid && IsWindowVisible(h)) {
		wchar_t cls[64] = {}; GetClassNameW(h, cls, 64);
		if (_wcsicmp(cls, L"grcWindow") == 0) { ws->found = true; return FALSE; }
	}
	return TRUE;
}
static bool GameWindowReady(DWORD pid) { WinSearch ws{ pid, false }; EnumWindows(EnumWin, (LPARAM)&ws); return ws.found; }

// pastikan DLL adalah PE 64-bit (x64)
static bool IsX64Dll(const std::wstring& path)
{
	HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
	if (f == INVALID_HANDLE_VALUE) return false;
	IMAGE_DOS_HEADER dos{}; IMAGE_NT_HEADERS64 nt{}; DWORD rd = 0; bool ok = false;
	if (ReadFile(f, &dos, sizeof(dos), &rd, nullptr) && dos.e_magic == IMAGE_DOS_SIGNATURE) {
		SetFilePointer(f, dos.e_lfanew, nullptr, FILE_BEGIN);
		if (ReadFile(f, &nt, sizeof(nt), &rd, nullptr) && nt.Signature == IMAGE_NT_SIGNATURE)
			ok = nt.FileHeader.Machine == IMAGE_FILE_MACHINE_AMD64;
	}
	CloseHandle(f);
	return ok;
}

static bool RemoteCall(HANDLE proc, const wchar_t* fn, const wchar_t* dllArg, bool freeLib, DWORD* exitCode)
{
	LPTHREAD_START_ROUTINE start = nullptr;
	void* remote = nullptr;
	if (!freeLib) {
		SIZE_T bytes = (wcslen(dllArg) + 1) * sizeof(wchar_t);
		remote = VirtualAllocEx(proc, nullptr, bytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
		if (!remote || !WriteProcessMemory(proc, remote, dllArg, bytes, nullptr)) { if (remote) VirtualFreeEx(proc, remote, 0, MEM_RELEASE); return false; }
		start = (LPTHREAD_START_ROUTINE)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "LoadLibraryW");
	}
	else {
		start = (LPTHREAD_START_ROUTINE)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "FreeLibrary");
		remote = (void*)dllArg;	// handle modul
	}
	HANDLE th = CreateRemoteThread(proc, nullptr, 0, start, remote, 0, nullptr);
	bool ok = false;
	if (th) {
		WaitForSingleObject(th, 15000);
		GetExitCodeThread(th, exitCode);
		CloseHandle(th);
		ok = true;
	}
	if (!freeLib && remote) VirtualFreeEx(proc, remote, 0, MEM_RELEASE);
	return ok;
}

static bool Is64BitProcess(HANDLE proc)
{
	BOOL wow = FALSE;
	IsWow64Process(proc, &wow);
	return !wow;
}


// ====================== Discord Rich Presence (IPC langsung, tanpa library) ======================
namespace Discord {
	static HANDLE pipe = INVALID_HANDLE_VALUE;

	static std::string Utf8(const std::wstring& w)
	{
		if (w.empty()) return "";
		int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr);
		std::string s(n, 0);
		WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), &s[0], n, nullptr, nullptr);
		return s;
	}
	static std::string Esc(const std::wstring& w)
	{
		std::string in = Utf8(w), out;
		for (unsigned char c : in) {
			if (c == '"' || c == '\\') { out += '\\'; out += (char)c; }
			else if (c < 0x20) { out += ' '; }
			else out += (char)c;
		}
		return out;
	}
	static bool Send(int opcode, const std::string& json)
	{
		if (pipe == INVALID_HANDLE_VALUE) return false;
		std::string buf(8, 0);
		int32_t op = opcode, len = (int32_t)json.size();
		memcpy(&buf[0], &op, 4); memcpy(&buf[4], &len, 4);
		buf += json;
		DWORD w = 0;
		return WriteFile(pipe, buf.data(), (DWORD)buf.size(), &w, nullptr) && w == buf.size();
	}
	static bool Recv()		// baca & buang satu balasan
	{
		if (pipe == INVALID_HANDLE_VALUE) return false;
		char head[8]; DWORD r = 0;
		if (!ReadFile(pipe, head, 8, &r, nullptr) || r != 8) return false;
		int32_t len = 0; memcpy(&len, head + 4, 4);
		if (len < 0 || len > 65536) return false;
		std::string body(len, 0);
		DWORD got = 0;
		while ((int)got < len) { DWORD x = 0; if (!ReadFile(pipe, &body[got], len - got, &x, nullptr) || !x) return false; got += x; }
		return true;
	}
	static bool Connect(const std::wstring& clientId)
	{
		for (int i = 0; i < 10 && pipe == INVALID_HANDLE_VALUE; i++) {
			wchar_t name[64]; swprintf_s(name, L"\\\\.\\pipe\\discord-ipc-%d", i);
			pipe = CreateFileW(name, GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
		}
		if (pipe == INVALID_HANDLE_VALUE) return false;
		if (!Send(0, "{\"v\":1,\"client_id\":\"" + Esc(clientId) + "\"}") || !Recv()) { CloseHandle(pipe); pipe = INVALID_HANDLE_VALUE; return false; }
		return true;
	}
	static bool SetActivity(const std::wstring& details, const std::wstring& state, const std::wstring& image, const std::wstring& imageText, long long startTs)
	{
		static int nonce = 0;
		char head[160];
		sprintf_s(head, "{\"cmd\":\"SET_ACTIVITY\",\"nonce\":\"%d\",\"args\":{\"pid\":%lu,\"activity\":{", ++nonce, GetCurrentProcessId());
		std::string j = head;
		j += "\"details\":\"" + Esc(details) + "\",\"state\":\"" + Esc(state) + "\"";
		char ts[64]; sprintf_s(ts, ",\"timestamps\":{\"start\":%lld}", startTs);
		j += ts;
		if (!image.empty()) j += ",\"assets\":{\"large_image\":\"" + Esc(image) + "\",\"large_text\":\"" + Esc(imageText) + "\"}";
		j += "}}}";
		return Send(1, j) && Recv();
	}
	static void Clear()
	{
		if (pipe == INVALID_HANDLE_VALUE) return;
		char j[128]; sprintf_s(j, "{\"cmd\":\"SET_ACTIVITY\",\"nonce\":\"x\",\"args\":{\"pid\":%lu}}", GetCurrentProcessId());
		Send(1, j); Recv();
		CloseHandle(pipe); pipe = INVALID_HANDLE_VALUE;
	}

	struct Cfg { bool enabled = true; std::wstring clientId, details, state, image, imageText; };

	// baca ExterCoreLoader.ini (dibuat otomatis kalau belum ada)
	static Cfg LoadCfg(const std::wstring& dir)
	{
		std::wstring ini = dir + L"ExterCoreLoader.ini";
		if (GetFileAttributesW(ini.c_str()) == INVALID_FILE_ATTRIBUTES) {
			WritePrivateProfileStringW(L"Discord", L"Enabled", L"1", ini.c_str());
			WritePrivateProfileStringW(L"Discord", L"ClientId", L"1363126829833130004", ini.c_str());
			WritePrivateProfileStringW(L"Discord", L"Details", L"ExterCore - GTA V", ini.c_str());
			WritePrivateProfileStringW(L"Discord", L"State", L"by Exter Interactive", ini.c_str());
			WritePrivateProfileStringW(L"Discord", L"LargeImage", L"exter_logo", ini.c_str());
			WritePrivateProfileStringW(L"Discord", L"LargeText", L"ExterCore", ini.c_str());
		}
		auto rd = [&](const wchar_t* k, const wchar_t* d) { wchar_t b[256]; GetPrivateProfileStringW(L"Discord", k, d, b, 256, ini.c_str()); return std::wstring(b); };
		Cfg c;
		c.enabled = GetPrivateProfileIntW(L"Discord", L"Enabled", 1, ini.c_str()) != 0;
		c.clientId = rd(L"ClientId", L"1363126829833130004");
		c.details = rd(L"Details", L"ExterCore - GTA V");
		c.state = rd(L"State", L"by Exter Interactive");
		c.image = rd(L"LargeImage", L"exter_logo");
		c.imageText = rd(L"LargeText", L"ExterCore");
		return c;
	}
}

// Versi GTA5.exe yang sedang berjalan (info saja; tidak mengubah apa pun)
static std::wstring GameVersion(HANDLE proc)
{
	wchar_t path[MAX_PATH] = {}; DWORD n = MAX_PATH;
	if (!QueryFullProcessImageNameW(proc, 0, path, &n)) return L"";
	DWORD dummy = 0, size = GetFileVersionInfoSizeW(path, &dummy);
	if (!size) return L"";
	std::string data(size, '\0');
	if (!GetFileVersionInfoW(path, 0, size, &data[0])) return L"";
	VS_FIXEDFILEINFO* ffi = nullptr; UINT len = 0;
	if (!VerQueryValueW(&data[0], L"\\", (LPVOID*)&ffi, &len) || !ffi) return L"";
	wchar_t out[64];
	swprintf(out, 64, L"%u.%u.%u.%u", HIWORD(ffi->dwFileVersionMS), LOWORD(ffi->dwFileVersionMS), HIWORD(ffi->dwFileVersionLS), LOWORD(ffi->dwFileVersionLS));
	return out;
}

static int Pause(int code)
{
	OutC(C_GRAY, L"\r\n  Tekan tombol apa saja untuk menutup...\r\n");
	system("pause >nul");
	return code;
}

// tunggu sambil menampilkan spinner; mengembalikan false bila game tertutup
static bool WaitSpin(HANDLE proc, const wchar_t* text, int seconds, bool showPct)
{
	int total = seconds * 10;
	for (int i = 0; i <= total; i++) {
		if (proc && WaitForSingleObject(proc, 0) == WAIT_OBJECT_0) { EndSpin(); return false; }
		Spin(text, showPct ? i * 100 / (total ? total : 1) : -1);
		Sleep(100);
	}
	EndSpin();
	return true;
}

int wmain(int argc, wchar_t** argv)
{
	SetupConsole();
	Banner();

	int extraDelay = 8; bool eject = false; bool noDiscord = false;
	for (int i = 1; i < argc; i++) {
		if (!_wcsicmp(argv[i], L"--delay") && i + 1 < argc) extraDelay = _wtoi(argv[++i]);
		else if (!_wcsicmp(argv[i], L"--eject")) eject = true;
		else if (!_wcsicmp(argv[i], L"--no-discord")) noDiscord = true;
	}
	if (extraDelay < 0) extraDelay = 0;
	if (extraDelay > 120) extraDelay = 120;

	wchar_t self[MAX_PATH];
	GetModuleFileNameW(nullptr, self, MAX_PATH);
	std::wstring dir(self);
	dir = dir.substr(0, dir.find_last_of(L"\\/") + 1);
	std::wstring dll = dir + L"ExterCore.dll";
	Discord::LoadCfg(dir);		// buat ExterCoreLoader.ini (pengaturan Discord) kalau belum ada

	if (GetFileAttributesW(dll.c_str()) == INVALID_FILE_ATTRIBUTES) {
		Box(C_RED, L"ExterCore.dll tidak ditemukan", L"Taruh Loader.exe satu folder dengan ExterCore.dll");
		return Pause(1);
	}
	if (!IsX64Dll(dll)) {
		Box(C_RED, L"ExterCore.dll bukan DLL 64-bit", L"Build ulang dengan konfigurasi Release | x64");
		return Pause(1);
	}
	Say(C_GREEN, L"OK", L"ExterCore.dll ditemukan  (x64)");

	DWORD pid = FindProcess(L"GTA5.exe");
	if (!pid) {
		Say(C_YELLOW, L"WAIT", L"Buka GTA V, loader akan menunggu otomatis");
		while (!(pid = FindProcess(L"GTA5.exe"))) { Spin(L"Menunggu GTA5.exe"); Sleep(100); }
		EndSpin();
	}
	Say(C_GREEN, L"OK", L"GTA5.exe terdeteksi  (PID %lu)", pid);

	HANDLE proc = OpenProcess(PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION | PROCESS_VM_OPERATION | PROCESS_VM_WRITE | PROCESS_VM_READ | SYNCHRONIZE, FALSE, pid);
	if (!proc) {
		Box(C_RED, L"Tidak bisa membuka proses game", L"Jalankan Loader sebagai Administrator");
		return Pause(1);
	}
	if (!Is64BitProcess(proc)) { CloseHandle(proc); Box(C_RED, L"Proses game bukan 64-bit"); return Pause(1); }

	{
		// Versi yang sudah diuji. Versi lain tetap dicoba, tetapi pattern bisa tidak cocok.
		static const wchar_t* kTested = L"1.0.3889.0";
		std::wstring gv = GameVersion(proc);
		if (!gv.empty())
		{
			if (gv == kTested) Say(C_GREEN, L"OK", L"Versi game %s  (sudah diuji)", gv.c_str());
			else Say(C_YELLOW, L"WARN", L"Versi game %s  (diuji di %s) - menu mungkin tidak kompatibel", gv.c_str(), kTested);
		}
	}

	if (eject) {
		HMODULE m = FindModule(pid, L"ExterCore.dll");
		if (!m) { Say(C_YELLOW, L"INFO", L"ExterCore tidak sedang dimuat"); CloseHandle(proc); return Pause(0); }
		DWORD code = 0;
		RemoteCall(proc, L"FreeLibrary", (const wchar_t*)m, true, &code);
		Say(C_GREEN, L"OK", L"Perintah lepas dikirim");
		CloseHandle(proc); return Pause(0);
	}

	if (FindModule(pid, L"ExterCore.dll")) {
		Box(C_YELLOW, L"ExterCore sudah dimuat di game ini");
		CloseHandle(proc); Sleep(2000); return 0;
	}

	{
		DWORD waited = 0;
		while (!GameWindowReady(pid)) {
			if (WaitForSingleObject(proc, 0) == WAIT_OBJECT_0) { EndSpin(); CloseHandle(proc); Box(C_RED, L"Game tertutup sebelum siap"); return Pause(1); }
			Spin(L"Menunggu jendela game");
			Sleep(100); waited += 100;
			if (waited > 300000) { EndSpin(); CloseHandle(proc); Box(C_RED, L"Timeout menunggu jendela game (5 menit)"); return Pause(1); }
		}
		EndSpin();
	}
	Say(C_GREEN, L"OK", L"Jendela game siap");

	wchar_t msg[96]; _snwprintf_s(msg, _countof(msg), _TRUNCATE, L"Menunggu game selesai memuat (%d dtk)", extraDelay);
	if (!WaitSpin(proc, msg, extraDelay, true)) { CloseHandle(proc); Box(C_RED, L"Game tertutup"); return Pause(1); }
	Say(C_GREEN, L"OK", L"Game siap menerima ExterCore");

	bool ok = false;
	for (int attempt = 1; attempt <= 3 && !ok; attempt++) {
		wchar_t t[96]; _snwprintf_s(t, _countof(t), _TRUNCATE, L"Memuat ExterCore.dll  (percobaan %d/3)", attempt);
		for (int k = 0; k < 8; k++) { Spin(t, k * 100 / 8); Sleep(40); }
		DWORD code = 0;
		if (RemoteCall(proc, L"LoadLibraryW", dll.c_str(), false, &code) && FindModule(pid, L"ExterCore.dll")) ok = true;
		else Sleep(1500);
		EndSpin();
	}
	CloseHandle(proc);

	if (ok) {
		Say(C_GREEN, L"LOADED", L"ExterCore berhasil dimuat");
		Box(C_GREEN,
			L"Buka menu   :  tombol  *  (Numpad)",
			L"Unload      :  tombol  Delete",
			L"File        :  ExterCore.ini  /  ExterCore.log");
		OutC(C_GRAY, L"\r\n   ExterCore © "); OutC(C_YELLOW, BRAND); OutC(C_GRAY, L"  -  gunakan dengan bijak\r\n");

		// ---- Discord Rich Presence: aktif selama loader terbuka dan game berjalan ----
		Discord::Cfg dc = Discord::LoadCfg(dir);
		if (noDiscord || !dc.enabled) { Sleep(5000); return 0; }
		if (dc.clientId.empty()) {
			Say(C_YELLOW, L"DISCORD", L"Rich Presence nonaktif: isi ClientId di ExterCoreLoader.ini");
			Sleep(6000); return 0;
		}
		if (!Discord::Connect(dc.clientId)) {
			Say(C_YELLOW, L"DISCORD", L"Discord tidak terdeteksi (buka aplikasi Discord desktop dulu). Lanjut tanpa presence.");
			Sleep(6000); return 0;
		}
		long long startTs = (long long)time(nullptr);
		Discord::SetActivity(dc.details, dc.state, dc.image, dc.imageText, startTs);
		Say(C_GREEN, L"DISCORD", L"Rich Presence aktif. Biarkan jendela ini terbuka selama bermain.");
		HANDLE hp = OpenProcess(SYNCHRONIZE, FALSE, pid);
		DWORD tick = 0;
		while (hp && WaitForSingleObject(hp, 1000) == WAIT_TIMEOUT) {
			if (++tick % 20 == 0) {		// perbarui tiap 20 detik; sambung ulang kalau Discord ditutup
				if (!Discord::SetActivity(dc.details, dc.state, dc.image, dc.imageText, startTs)) {
					Discord::Clear();
					if (Discord::Connect(dc.clientId)) Discord::SetActivity(dc.details, dc.state, dc.image, dc.imageText, startTs);
				}
			}
		}
		if (hp) CloseHandle(hp);
		Discord::Clear();
		Say(C_GRAY, L"INFO", L"Game ditutup. Presence dihapus.");
		Sleep(1500);
		return 0;
	}
	Box(C_RED, L"DLL gagal dimuat", L"Cek ExterCore.log di folder ini", L"Coba:  Loader.exe --delay 20");
	return Pause(1);
}
