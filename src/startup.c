// Standalone SKSEVR lifecycle probe. No reference to the gameplay implementation.
#include "skse.h"
#ifdef HOST_TEST
static void logStage(const char *line);
#define EXPORT
#else
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#define EXPORT __declspec(dllexport)
static void logStage(const char *line) {
    WCHAR path[MAX_PATH];
    static const WCHAR name[]=L"SVRPhysics-alpha3.log";
    DWORD len=GetTempPathW(MAX_PATH,path);
    if (!len || len+sizeof name/sizeof *name>MAX_PATH) return;
    lstrcatW(path,name);
    HANDLE f=CreateFileW(path,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,
                         NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    if (f==INVALID_HANDLE_VALUE) return;
    DWORD n;
    WriteFile(f,line,lstrlenA(line),&n,NULL);
    WriteFile(f,"\r\n",2,&n,NULL);
    FlushFileBuffers(f);
    CloseHandle(f);
}
#endif

static void lifecycle(Message *msg) {
    if (!msg) return;
    // Never read message payloads (these may include a private save path).
    switch (msg->type) {
    case 0: logStage("PostLoad"); break;
    case 1: logStage("PostPostLoad"); break;
    case 6: logStage("InputLoaded"); break;
    case 8: logStage("DataLoaded"); break;
    case 2: logStage("PreLoadGame - save load started"); break;
    case 3: logStage(msg->data ? "PostLoadGame - success reported" :
                                "PostLoadGame - no success flag"); break;
    case 7: logStage("NewGame"); break;
    case 4: logStage("SaveGame"); break;
    }
}
static bool supported(const Skse *skse) {
    return skse && !skse->editor && skse->runtime==VR_1415;
}
EXPORT bool SKSEPlugin_Query(const Skse *skse,Info *info) {
    logStage("=== SVRPhysics v0.1.0-alpha.3 diagnostic - Query ===");
    if (!info) return false;
    *info=(Info){1,"SVRPhysics",3};
    if (!supported(skse)) {
        logStage("Unsupported runtime or editor");
        return false;
    }
    return true;
}
EXPORT bool SKSEPlugin_Load(const Skse *skse) {
    logStage("Load entered");
    if (!supported(skse) || !skse->query || !skse->handle) return false;
    Messaging *bus=skse->query(SKSE_MESSAGING);
    if (!bus || !bus->listen) {
        logStage("Messaging unavailable");
        return false;
    }
    U32 handle=skse->handle();
    if (handle==UINT32_MAX) return false;
    logStage("Registering SKSE listener");
    bool ok=bus->listen(handle,"SKSE",lifecycle);
    logStage(ok ? "Listener registered" : "Listener registration failed");
    return ok;
}
