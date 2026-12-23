#include "stdafx.h"
#include "Config.h"
#include <dbghelp.h>
#pragma comment(lib, "dbghelp.lib")
#pragma comment(lib, "version.lib")
#pragma comment(lib, "psapi.lib")

namespace {
	PVOID g_handler = nullptr;
	HMODULE g_self = nullptr;
	volatile LONG g_inCrash = 0;

	bool InsideSelf(void* addr)
	{
		MODULEINFO mi{};
		if (!g_self || !GetModuleInformation(GetCurrentProcess(), g_self, &mi, sizeof(mi))) return false;
		uintptr_t a = (uintptr_t)addr, b = (uintptr_t)mi.lpBaseOfDll;
		return a >= b && a < b + mi.SizeOfImage;
	}

	void WriteDump(EXCEPTION_POINTERS* ep)
	{
		std::string path = Config::Path(Mod_Menu_Name "_crash.dmp");
		HANDLE f = CreateFileA(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (f == INVALID_HANDLE_VALUE) return;
		MINIDUMP_EXCEPTION_INFORMATION mei{ GetCurrentThreadId(), ep, FALSE };
		MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), f, MiniDumpNormal, &mei, nullptr, nullptr);
		CloseHandle(f);
	}

	LONG CALLBACK Handler(EXCEPTION_POINTERS* ep)
	{
		DWORD code = ep->ExceptionRecord->ExceptionCode;
		// hanya fatal, dan hanya yang terjadi di dalam ExterCore.dll (jangan ganggu penanganan crash milik game)
		bool fatal = code == EXCEPTION_ACCESS_VIOLATION || code == EXCEPTION_ILLEGAL_INSTRUCTION || code == EXCEPTION_STACK_OVERFLOW
			|| code == EXCEPTION_INT_DIVIDE_BY_ZERO || code == EXCEPTION_PRIV_INSTRUCTION || code == EXCEPTION_IN_PAGE_ERROR;
		if (!fatal || !InsideSelf(ep->ExceptionRecord->ExceptionAddress)) return EXCEPTION_CONTINUE_SEARCH;
		if (InterlockedExchange(&g_inCrash, 1)) return EXCEPTION_CONTINUE_SEARCH;

		uintptr_t addr = (uintptr_t)ep->ExceptionRecord->ExceptionAddress;
		uintptr_t rva = addr - (uintptr_t)g_self;
		std::string path = Config::Path(Mod_Menu_Name "_crash.log");
		FILE* fp = nullptr;
		if (fopen_s(&fp, path.c_str(), "a") == 0 && fp) {
			SYSTEMTIME st; GetLocalTime(&st);
			fprintf(fp, "==== CRASH %04d-%02d-%02d %02d:%02d:%02d ====\n", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
			fprintf(fp, "Versi menu : %s\nVersi game : %s\n", Mod_Menu_Version, Crash::GameVersion().c_str());
			fprintf(fp, "Exception  : 0x%08lX\nAlamat     : %p  (%s+0x%llX)\n", code, (void*)addr, Mod_Menu_Name ".dll", (unsigned long long)rva);
			if (code == EXCEPTION_ACCESS_VIOLATION && ep->ExceptionRecord->NumberParameters >= 2)
				fprintf(fp, "Akses      : %s alamat %p\n", ep->ExceptionRecord->ExceptionInformation[0] ? "TULIS ke" : "BACA dari", (void*)ep->ExceptionRecord->ExceptionInformation[1]);
			CONTEXT* c = ep->ContextRecord;
			fprintf(fp, "RAX=%016llX RBX=%016llX RCX=%016llX RDX=%016llX\nRSP=%016llX RBP=%016llX RSI=%016llX RDI=%016llX\n\n",
				c->Rax, c->Rbx, c->Rcx, c->Rdx, c->Rsp, c->Rbp, c->Rsi, c->Rdi);
			fclose(fp);
		}
		WriteDump(ep);
		InterlockedExchange(&g_inCrash, 0);
		return EXCEPTION_CONTINUE_SEARCH;
	}
}

void Crash::Install(HMODULE hModule)
{
	g_self = hModule;
	if (!g_handler) g_handler = AddVectoredExceptionHandler(1, Handler);
}

void Crash::Remove()
{
	if (g_handler) { RemoveVectoredExceptionHandler(g_handler); g_handler = nullptr; }
}

std::string Crash::GameVersion()
{
	char path[MAX_PATH] = {};
	if (!GetModuleFileNameA(nullptr, path, MAX_PATH)) return "?";
	DWORD dummy = 0, size = GetFileVersionInfoSizeA(path, &dummy);
	if (!size) return "?";
	std::vector<char> data(size);
	if (!GetFileVersionInfoA(path, 0, size, data.data())) return "?";
	VS_FIXEDFILEINFO* ffi = nullptr; UINT len = 0;
	if (!VerQueryValueA(data.data(), "\\", (LPVOID*)&ffi, &len) || !ffi) return "?";
	char out[64];
	sprintf_s(out, "%u.%u.%u.%u", HIWORD(ffi->dwFileVersionMS), LOWORD(ffi->dwFileVersionMS), HIWORD(ffi->dwFileVersionLS), LOWORD(ffi->dwFileVersionLS));
	return out;
}
