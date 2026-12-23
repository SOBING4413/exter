#pragma once

#ifdef __DEBUG
#define DEBUGOUT( X, ... ) Log::Debug( X, __VA_ARGS__ )
#else
#define DEBUGOUT( X, ... ) ((void)0)
#endif

#ifdef _DEBUG
#define DEBUGMSG Log::Debug
#else
#define DEBUGMSG(...) ((void)0)
#endif

class Log
{
public:
	static void Init(HMODULE hModule);
	static void Banner();		// banner Exter Interactive di console
#ifdef _DEBUG
	static void Debug(const char* fmt, ...);
#endif
	static void Msg(const char* fmt, ...);
	static void Error(const char* fmt, ...);
	static void Fatal(const char* fmt, ...);
};