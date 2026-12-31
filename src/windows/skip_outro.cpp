#define WIN32_LEAN_AND_MEAN
#include <windows.h>

BOOL PatchBytes(BYTE* base, DWORD imgSize, DWORD rva, const BYTE* expected, const BYTE* patch, DWORD len);
#ifdef ENABLE_LOG
void LogMsg(const char* msg);
#endif

typedef int (__attribute__((regparm(3), stdcall)) *FnExecuteAction)(void* self, void* other, void* actionList, int actionIdx);
typedef BYTE (__attribute__((regparm(3), stdcall)) *FnExecuteScript)(int scriptId, void* self, void* other, void* retVal, int argvHigh, void* argv, int argc);

static FnExecuteAction g_origExecuteAction = NULL;
static FnExecuteScript g_executeScript = NULL;
static int** g_eventObjPtr = NULL;
static int** g_eventTypePtr = NULL;

static int __attribute__((regparm(3), stdcall)) HookExecuteAction(void* self, void* other, void* actionList, int actionIdx) {
    int nextIdx = g_origExecuteAction(self, other, actionList, actionIdx);
    if (g_eventObjPtr && g_eventTypePtr && *g_eventObjPtr && *g_eventTypePtr) {
        if (**g_eventObjPtr == 0x21F && **g_eventTypePtr == 0) {
            BYTE retVal[24];
            for (DWORD i = 0; i < sizeof(retVal); ++i) retVal[i] = 0;
            g_executeScript(0x2D3, self, other, retVal, 0, NULL, 0);
        }
    }
    return nextIdx;
}

void InitSkipOutro(BYTE* base, DWORD imgSize, int target) {
    if (target == 1) {
        const BYTE expected[4] = { 0x6A, 0x00, 0x6A, 0x43 };
        const BYTE patch[4]    = { 0x6A, 0x01, 0x6A, 0x43 };
        if (PatchBytes(base, imgSize, 0x2A2C07, expected, patch, 4)) {
#ifdef ENABLE_LOG
            LogMsg("skip_outro applied (HotlineGL.exe)");
#endif
        }
    } else if (target == 2) {
        const BYTE expected[5] = { 0xE8, 0x19, 0xFD, 0xFF, 0xFF };
        g_origExecuteAction = (FnExecuteAction)(base + 0x0B3498);
        g_executeScript = (FnExecuteScript)(base + 0x12CF9C);
        g_eventObjPtr = (int**)(base + 0x189AC8);
        g_eventTypePtr = (int**)(base + 0x189AD4);

        DWORD rel = (DWORD)((BYTE*)&HookExecuteAction - (base + 0x0B377A + 5));
        BYTE patch[5];
        patch[0] = 0xE8;
        patch[1] = (BYTE)(rel & 0xFF);
        patch[2] = (BYTE)((rel >> 8) & 0xFF);
        patch[3] = (BYTE)((rel >> 16) & 0xFF);
        patch[4] = (BYTE)((rel >> 24) & 0xFF);
        if (PatchBytes(base, imgSize, 0x0B377A, expected, patch, 5)) {
#ifdef ENABLE_LOG
            LogMsg("skip_outro applied (HotlineMiami_Original.exe)");
#endif
        }
    }
}
