//Log.cpp
#include "stdafx.h"
#include <time.h>
#include <cstdio>

char g_logFile[MAX_PATH];
char g_debugLogFile[MAX_PATH];

#define CHARS_FOR_BUFF 4096
#define CHARS_FOR_PARAMS 3500

static bool useFileOutput = true;


// ================== Tampilan console ==================
namespace {
	enum { CC_GRAY = 8, CC_SILVER = 7, CC_WHITE = 15, CC_GREEN = 10, CC_DGREEN = 2, CC_YELLOW = 14, CC_RED = 12 };
	void CSet(WORD c) { SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), c); }
	void CPut(WORD c, const char* s) { CSet(c); fputs(s, stdout); }

	bool Has(const char* s, const char* needle) {
		std::string a(s), b(needle);
		for (auto& ch : a) ch = (char)tolower((unsigned char)ch);
		for (auto& ch : b) ch = (char)tolower((unsigned char)ch);
		return a.find(b) != std::string::npos;
	}

	// satu baris log yang rapi: WAKTU  LEVEL  pesan
	void ConsoleLine(const char* time, const char* raw)
	{
		std::string t(raw);
		// buang pembungkus "[ ... ]" bawaan pesan lama dan ganti "<!>" dengan panah
		while (!t.empty() && (t.back() == ' ' || t.back() == '\n')) t.pop_back();
		if (t.size() >= 2 && t.front() == '[' && t.back() == ']') t = t.substr(1, t.size() - 2);
		size_t p;
		while ((p = t.find("<!>")) != std::string::npos) t.replace(p, 3, "\342\200\272");	// ›
		size_t b = t.find_first_not_of(' ');
		if (b != std::string::npos) t = t.substr(b);
		while (!t.empty() && (t.back() == ' ' || t.back() == '.')) t.pop_back();

		const char* tag = "INFO"; WORD col = CC_GRAY;
		if (Has(t.c_str(), "fail") || Has(t.c_str(), "error") || Has(t.c_str(), "not found") || Has(t.c_str(), "tidak ditemukan")) { tag = "ERR "; col = CC_RED; }
		else if (Has(t.c_str(), "loaded") || Has(t.c_str(), "success") || Has(t.c_str(), "dimuat") || Has(t.c_str(), "disimpan")) { tag = " OK "; col = CC_GREEN; }
		else if (Has(t.c_str(), "warn")) { tag = "WARN"; col = CC_YELLOW; }

		CPut(CC_GRAY, "  "); CPut(CC_GRAY, time); CPut(CC_GRAY, "  ");
		CPut(CC_DGREEN, "\342\224\202 ");			// │
		CPut(col, tag);
		CPut(CC_DGREEN, " \342\224\202 ");
		CPut(col == CC_RED ? CC_RED : (col == CC_GREEN ? CC_WHITE : CC_SILVER), t.c_str());
		CPut(CC_SILVER, "\n");
		fflush(stdout);
	}
}

void Log::Banner()
{
	static const char* logo[] = {
		"  \342\226\210\342\226\210\342\226\210\342\226\210\342\226\210\342\226\210\342\226\210\342\225\227\342\226\210\342\226\210\342\225\227  \342\226\210\342\226\210\342\225\227\342\226\210\342\226\210\342\226\210\342\226\210\342\226\210\342\226\210\342\226\210\342\226\210\342\225\227\342\226\210\342\226\210\342\226\210\342\226\210\342\226\210\342\226\210\342\226\210\342\225\227\342\226\210\342\226\210\342\226\210\342\226\210\342\226\210\342\226\210\342\225\227  ",
		"  \342\226\210\342\226\210\342\225\224\342\225\220\342\225\220\342\225\220\342\225\220\342\225\235\342\225\232\342\226\210\342\226\210\342\225\227\342\226\210\342\226\210\342\225\224\342\225\235\342\225\232\342\225\220\342\225\220\342\226\210\342\226\210\342\225\224\342\225\220\342\225\220\342\225\235\342\226\210\342\226\210\342\225\224\342\225\220\342\225\220\342\225\220\342\225\220\342\225\235\342\226\210\342\226\210\342\225\224\342\225\220\342\225\220\342\226\210\342\226\210\342\225\227 ",
		"  \342\226\210\342\226\210\342\226\210\342\226\210\342\226\210\342\225\227   \342\225\232\342\226\210\342\226\210\342\226\210\342\225\224\342\225\235    \342\226\210\342\226\210\342\225\221   \342\226\210\342\226\210\342\226\210\342\226\210\342\226\210\342\225\227  \342\226\210\342\226\210\342\226\210\342\226\210\342\226\210\342\226\210\342\225\224\342\225\235 ",
		"  \342\226\210\342\226\210\342\225\224\342\225\220\342\225\220\342\225\235   \342\226\210\342\226\210\342\225\224\342\226\210\342\226\210\342\225\227    \342\226\210\342\226\210\342\225\221   \342\226\210\342\226\210\342\225\224\342\225\220\342\225\220\342\225\235  \342\226\210\342\226\210\342\225\224\342\225\220\342\225\220\342\226\210\342\226\210\342\225\227 ",
		"  \342\226\210\342\226\210\342\226\210\342\226\210\342\226\210\342\226\210\342\226\210\342\225\227\342\226\210\342\226\210\342\225\224\342\225\235 \342\226\210\342\226\210\342\225\227   \342\226\210\342\226\210\342\225\221   \342\226\210\342\226\210\342\226\210\342\226\210\342\226\210\342\226\210\342\226\210\342\225\227\342\226\210\342\226\210\342\225\221  \342\226\210\342\226\210\342\225\221 ",
		"  \342\225\232\342\225\220\342\225\220\342\225\220\342\225\220\342\225\220\342\225\220\342\225\235\342\225\232\342\225\220\342\225\235  \342\225\232\342\225\220\342\225\235   \342\225\232\342\225\220\342\225\235   \342\225\232\342\225\220\342\225\220\342\225\220\342\225\220\342\225\220\342\225\220\342\225\235\342\225\232\342\225\220\342\225\235  \342\225\232\342\225\220\342\225\235 "
	};
	static const WORD grad[] = { CC_GREEN, CC_GREEN, CC_GREEN, CC_DGREEN, CC_DGREEN, CC_DGREEN };
	CSet(CC_SILVER); fputs("\n", stdout);
	for (int i = 0; i < 6; i++) { CPut(grad[i], logo[i]); fputs("\n", stdout); }
	CPut(CC_GRAY, "  \342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\n");
	CPut(CC_WHITE, "   C O R E   "); CPut(CC_GRAY, "v"); CPut(CC_GREEN, Mod_Menu_Version);
	CPut(CC_GRAY, "                    by "); CPut(CC_YELLOW, "Exter Interactive"); fputs("\n", stdout);
	CPut(CC_GRAY, "  \342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\342\224\200\n\n");
	fflush(stdout);
}

void Log::Init(HMODULE hModule) {
	memset(g_logFile, 0, sizeof(g_logFile));

	if (GetModuleFileNameA(hModule, g_logFile, MAX_PATH) != 0) {
		size_t slash = -1;

		for (size_t i = 0; i < strlen(g_logFile); i++) {
			if (g_logFile[i] == '/' || g_logFile[i] == '\\') {
				slash = i;
			}
		}
		char chLogBuff[CHARS_FOR_BUFF];
		char szTimestamp[30];
		struct tm current_tm;
		time_t current_time = time(NULL);

		localtime_s(&current_tm, &current_time);
		sprintf_s(szTimestamp, "[%02d:%02d:%02d] %%s\n", current_tm.tm_hour, current_tm.tm_min, current_tm.tm_sec);
		sprintf_s(chLogBuff, szTimestamp, "INIT: " Mod_Menu_Name);
		if (slash != -1) {
			g_logFile[slash + 1] = '\0';
			strcpy_s(g_debugLogFile, g_logFile);
			strcat_s(g_debugLogFile, Mod_Menu_Name ".log");
			
			FILE* file;
			if ((fopen_s(&file, g_debugLogFile, "w")) == 0)
			{
				fprintf_s(file, "%s", chLogBuff);
				fclose(file);
			}
			OutputDebugStringA("INIT: " Mod_Menu_Name);
		}
		else {
			useFileOutput = false;
		}
	}
	else {
		useFileOutput = false;
	}
}

#ifdef _DEBUG
void Log::Debug(const char* fmt, ...)
{

	va_list va_alist;
	char chLogBuff[CHARS_FOR_BUFF];
	char chParameters[CHARS_FOR_PARAMS];
	char szTimestamp[30];
	struct tm current_tm;
	time_t current_time = time(NULL);

	localtime_s(&current_tm, &current_time);
	sprintf_s(szTimestamp, "[%02d:%02d:%02d] DEBUG: %%s\n", current_tm.tm_hour, current_tm.tm_min, current_tm.tm_sec);

	va_start(va_alist, fmt);
	_vsnprintf_s(chParameters, sizeof(chParameters), _TRUNCATE, fmt, va_alist);
	va_end(va_alist);
	sprintf_s(chLogBuff, szTimestamp, chParameters);

	if (useFileOutput) {
		FILE* file;
		if ((fopen_s(&file, g_debugLogFile, "a")) == 0)
		{
			fprintf_s(file, "%s", chLogBuff);
			fclose(file);
		}
	}
	sprintf_s(chLogBuff, "%s\n", chParameters);
	OutputDebugStringA(chLogBuff);

}
#endif

void Log::Msg(const char* fmt, ...) {
	va_list va_alist;
	char chLogBuff[CHARS_FOR_BUFF];
	char chParameters[CHARS_FOR_PARAMS];
	char szTimestamp[30];
	struct tm current_tm;
	time_t current_time = time(NULL);

	localtime_s(&current_tm, &current_time);
	sprintf_s(szTimestamp, "[%02d:%02d:%02d] %%s\n", current_tm.tm_hour, current_tm.tm_min, current_tm.tm_sec);

	va_start(va_alist, fmt);
	_vsnprintf_s(chParameters, sizeof(chParameters), _TRUNCATE, fmt, va_alist);
	va_end(va_alist);
	sprintf_s(chLogBuff, szTimestamp, chParameters);

	// tulis ke file log (kalau ada)
	if (useFileOutput) {
		FILE* file;
		if ((fopen_s(&file, g_debugLogFile, "a")) == 0)
		{
			fprintf_s(file, "%s", chLogBuff);
			fclose(file);
		}
	}
	// selalu tampil di console (format rapi), walaupun file log gagal dibuka
	{
		char szClock[16];
		sprintf_s(szClock, "%02d:%02d:%02d", current_tm.tm_hour, current_tm.tm_min, current_tm.tm_sec);
		ConsoleLine(szClock, chParameters);
	}

	sprintf_s(chLogBuff, "%s\n", chParameters);
	OutputDebugStringA(chLogBuff);
}


void Log::Error(const char* fmt, ...) {
	va_list va_alist;
	char chLogBuff[CHARS_FOR_BUFF];
	char chParameters[CHARS_FOR_PARAMS];
	char szTimestamp[30];
	struct tm current_tm;
	time_t current_time = time(NULL);
	FILE* file;

	localtime_s(&current_tm, &current_time);
	sprintf_s(szTimestamp, "[%02d:%02d:%02d] ERROR: %%s\n", current_tm.tm_hour, current_tm.tm_min, current_tm.tm_sec);

	va_start(va_alist, fmt);
	_vsnprintf_s(chParameters, sizeof(chParameters), _TRUNCATE, fmt, va_alist);
	va_end(va_alist);
	sprintf_s(chLogBuff, szTimestamp, chParameters);
	if (useFileOutput && (fopen_s(&file, g_debugLogFile, "a")) == 0)
	{
		fprintf_s(file, "%s", chLogBuff);
		fclose(file);
	}

	MessageBoxA(NULL, chLogBuff, "ERROR", MB_ICONERROR);
}

void Log::Fatal(const char* fmt, ...) {
	va_list va_alist;
	char chLogBuff[CHARS_FOR_BUFF];
	char chParameters[CHARS_FOR_PARAMS];
	char szTimestamp[30];
	struct tm current_tm;
	time_t current_time = time(NULL);
	FILE* file;

	localtime_s(&current_tm, &current_time);
	sprintf_s(szTimestamp, "[%02d:%02d:%02d] FATAL: %%s\n", current_tm.tm_hour, current_tm.tm_min, current_tm.tm_sec);

	va_start(va_alist, fmt);
	_vsnprintf_s(chParameters, sizeof(chParameters), _TRUNCATE, fmt, va_alist);
	va_end(va_alist);
	sprintf_s(chLogBuff, szTimestamp, chParameters);
	if (useFileOutput && (fopen_s(&file, g_debugLogFile, "a")) == 0)
	{
		fprintf_s(file, "%s", chLogBuff);
		fclose(file);
	}

	MessageBoxA(NULL, chLogBuff, "FATAL ERROR", MB_ICONERROR);

	ExitProcess(0);
}