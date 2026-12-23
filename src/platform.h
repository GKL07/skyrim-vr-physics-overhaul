#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#define EXPORT __declspec(dllexport)
static WCHAR ini[MAX_PATH], logFile[MAX_PATH];
static void paths(void) {
    DWORD n=GetTempPathW(MAX_PATH,logFile);
    if (n && n<MAX_PATH-30) lstrcatW(logFile,L"SVRPhysics-alpha2.log");
    else logFile[0]=0;
    n=GetModuleFileNameW(NULL,ini,MAX_PATH);
    if (!n || n>=MAX_PATH-48) { ini[0]=0; return; }
    while (n && ini[n-1]!=L'\\') n--;
    ini[n]=0;
    lstrcatW(ini,L"Data\\SKSE\\Plugins\\SVRPhysics.ini");
}
static void note(const char *line) {
    HANDLE h=CreateFileW(logFile,FILE_APPEND_DATA,FILE_SHARE_READ,NULL,OPEN_ALWAYS,0,NULL);
    if (h==INVALID_HANDLE_VALUE) return;
    DWORD written;
    WriteFile(h,line,lstrlenA(line),&written,NULL);
    WriteFile(h,"\r\n",2,&written,NULL);
    CloseHandle(h);
}
static U32 option(const WCHAR *key,U32 fallback) {
    return ini[0] ? GetPrivateProfileIntW(L"SVRPhysics",key,fallback,ini) : fallback;
}
static bool present(const char *dll) { return GetModuleHandleA(dll)!=NULL; }
