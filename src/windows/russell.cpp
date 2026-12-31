#define WIN32_LEAN_AND_MEAN
#include <windows.h>

BOOL PatchBytes(BYTE* base, DWORD imgSize, DWORD rva, const BYTE* expected, const BYTE* patch, DWORD len);
#ifdef ENABLE_LOG
void LogMsg(const char* msg);
#endif

typedef int (__thiscall *FnGetInt)(void* self);
typedef BYTE (__thiscall *FnGetBool)(void* self);
typedef void (__thiscall *FnLoadTiles)(void* ts, void* rd, DWORD a, DWORD b);
typedef void (__cdecl *FnResetBlendMode)();

static BYTE* g_glBase = NULL;
static DWORD g_retRender = 0;
static DWORD g_retPickUp = 0;
static DWORD g_fnUpdateCowView = 0;
static DWORD g_fnSaveUnlocked = 0;

static void __stdcall __attribute__((used)) UpdateCowView(BYTE* app, BYTE paused) {
    BYTE newCow = 0;
    if (!paused && app && g_glBase) {
        BYTE* globals = *(BYTE**)(g_glBase + 0xBFFCD8);
        if (globals) {
            void* maskIdx = *(void**)(globals + 0x1D4);
            void* maskOn = *(void**)(globals + 0x244);
            if (maskIdx && maskOn) {
                FnGetInt getInt = (FnGetInt)((*(DWORD**)maskIdx)[3]);
                FnGetBool getBool = (FnGetBool)((*(DWORD**)maskOn)[5]);
                if (getInt(maskIdx) == 0x1A && getBool(maskOn) != 0) {
                    newCow = 1;
                }
            }
        }
    }

    if (app[0x41D] != newCow) {
        app[0x41D] = newCow;
        void** rm = *(void***)(app + 0x3BC);
        if (rm && *rm) {
            BYTE* ts = (BYTE*)(*rm);
            DWORD* rd = *(DWORD**)(ts + 0x5C);
            if (rd) {
                FnLoadTiles loadTiles = (FnLoadTiles)(g_glBase + 0x011F90);
                loadTiles(ts, rd, rd[1], rd[2]);
            }
        }
    }

    if (app[0x41D] == 1) {
        FnResetBlendMode resetBlend = (FnResetBlendMode)(g_glBase + 0x025FC0);
        resetBlend();
    }
}

static void __attribute__((naked)) HookRenderCowView() {
    __asm__ volatile(
        "pushal\n\t"
        "movzbl %%al, %%eax\n\t"
        "pushl %%eax\n\t"
        "pushl %%esi\n\t"
        "calll *%0\n\t"
        "popal\n\t"
        "movl -8(%%ebp), %%ecx\n\t"
        "xorl %%ebx, %%ebx\n\t"
        "jmpl *%1\n\t"
        :
        : "m"(g_fnUpdateCowView), "m"(g_retRender)
    );
}

static void __attribute__((naked)) HookPickUpSave() {
    __asm__ volatile(
        "pushal\n\t"
        "pushl 12(%%ebp)\n\t"
        "pushl 8(%%ebp)\n\t"
        "calll *%0\n\t"
        "addl $8, %%esp\n\t"
        "popal\n\t"
        "leal -0x1E8(%%ebp), %%edx\n\t"
        "jmpl *%1\n\t"
        :
        : "m"(g_fnSaveUnlocked), "m"(g_retPickUp)
    );
}

static void WriteRelJmp(BYTE* dst, DWORD rel, BYTE* patch, BOOL addNop) {
    patch[0] = 0xE9;
    patch[1] = (BYTE)(rel & 0xFF);
    patch[2] = (BYTE)((rel >> 8) & 0xFF);
    patch[3] = (BYTE)((rel >> 16) & 0xFF);
    patch[4] = (BYTE)((rel >> 24) & 0xFF);
    if (addNop) patch[5] = 0x90;
    (void)dst;
}

void InitRussellMask(BYTE* base, DWORD imgSize, int target) {
    if (target != 1) return;

    g_glBase = base;
    g_retRender = (DWORD)(base + 0x00B612);
    g_retPickUp = (DWORD)(base + 0x34053D);
    g_fnUpdateCowView = (DWORD)&UpdateCowView;
    g_fnSaveUnlocked = (DWORD)(base + 0x41C0A0);

    const BYTE expSpawn[2] = { 0x75, 0x4E };
    const BYTE patSpawn[2] = { 0xEB, 0x4E };
    const BYTE expMenu[2]  = { 0x74, 0x16 };
    const BYTE patMenu[2]  = { 0xEB, 0x16 };
    const BYTE expSave[2]  = { 0x74, 0x0D };
    const BYTE patSave[2]  = { 0x90, 0x90 };
    const BYTE expLoad[2]  = { 0x74, 0x5D };
    const BYTE patLoad[2]  = { 0x90, 0x90 };
    const BYTE expClear[7] = { 0x83, 0xBD, 0x70, 0xFE, 0xFF, 0xFF, 0x19 };
    const BYTE patClear[7] = { 0x83, 0xBD, 0x70, 0xFE, 0xFF, 0xFF, 0x1A };

    const BYTE expRender[5] = { 0x8B, 0x4D, 0xF8, 0x33, 0xDB };
    BYTE patRender[5];
    WriteRelJmp(base + 0x00B60D, (DWORD)((BYTE*)&HookRenderCowView - (base + 0x00B60D + 5)), patRender, FALSE);

    const BYTE expPickUp[6] = { 0x8D, 0x95, 0x18, 0xFE, 0xFF, 0xFF };
    BYTE patPickUp[6];
    WriteRelJmp(base + 0x340537, (DWORD)((BYTE*)&HookPickUpSave - (base + 0x340537 + 5)), patPickUp, TRUE);

    BOOL ok = TRUE;
    ok &= PatchBytes(base, imgSize, 0x1845FB, expSpawn, patSpawn, 2);
    ok &= PatchBytes(base, imgSize, 0x1EE55B, expMenu, patMenu, 2);
    ok &= PatchBytes(base, imgSize, 0x41C6DF, expSave, patSave, 2);
    ok &= PatchBytes(base, imgSize, 0x41B784, expLoad, patLoad, 2);
    ok &= PatchBytes(base, imgSize, 0x41B898, expLoad, patLoad, 2);
    ok &= PatchBytes(base, imgSize, 0x419E9A, expClear, patClear, 7);
    ok &= PatchBytes(base, imgSize, 0x00B60D, expRender, patRender, 5);
    ok &= PatchBytes(base, imgSize, 0x340537, expPickUp, patPickUp, 6);

#ifdef ENABLE_LOG
    if (ok) LogMsg("russell_mask applied (HotlineGL.exe)");
#endif
}
