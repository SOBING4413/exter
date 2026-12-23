// dllmain.cpp : Defines the entry point for the DLL application.
#include "stdafx.h"
#include "Online.h"

std::atomic_bool Mod_running(true);

void Logger(const char* fmt, ...)
{
	char buf[2048];
	va_list va;
	va_start(va, fmt);
	_vsnprintf_s(buf, sizeof(buf), _TRUNCATE, fmt, va);
	va_end(va);
	fputs(buf, stdout);
}

DWORD WINAPI ControlThread(LPVOID lpParam)
{
	if (AllocConsole()) {
		freopen_s(reinterpret_cast<FILE**>(stdout), "CONOUT$", "w", stdout);
		SetConsoleTitleW(L"" Mod_Menu_Name L" v" L"" Mod_Menu_Version L"  |  Exter Interactive");
		{
			// ukuran jendela rapi + sembunyikan kursor
			HANDLE hc = GetStdHandle(STD_OUTPUT_HANDLE);
			SMALL_RECT tiny{ 0, 0, 1, 1 };
			SetConsoleWindowInfo(hc, TRUE, &tiny);
			SetConsoleScreenBufferSize(hc, COORD{ 84, 500 });
			SMALL_RECT win{ 0, 0, 83, 30 };
			SetConsoleWindowInfo(hc, TRUE, &win);
			CONSOLE_CURSOR_INFO ci{ 100, FALSE };
			SetConsoleCursorInfo(hc, &ci);
		}
		SetConsoleCP(CP_UTF8);
		SetConsoleOutputCP(CP_UTF8);
	}
	Hooking::Start((HMODULE)lpParam); // this always loadng first

	// Tombol DELETE = unload. Sleep supaya thread ini tidak memakan 100% CPU.
	while (Mod_running)
	{
		if (!Config::IsCapturing() && (GetAsyncKeyState(Config::UnloadKey) & 0x8000)) { Mod_running = false; }
		Sleep(50);
	}

	Hooking::Cleanup(); // noreturn: FreeLibraryAndExitThread
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD  ul_reason_for_call, LPVOID lpReserved)
{
	switch (ul_reason_for_call)
	{
	case DLL_PROCESS_ATTACH:
		DisableThreadLibraryCalls(hModule);
		{
			HANDLE hThread = CreateThread(NULL, 0, ControlThread, hModule, 0, NULL);
			if (hThread) CloseHandle(hThread);
		}
		break;
	case DLL_THREAD_ATTACH:
		break;
	case DLL_THREAD_DETACH:
		break;
	case DLL_PROCESS_DETACH:
		break;
	}
	return TRUE;
}
