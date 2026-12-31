#define WIN32_LEAN_AND_MEAN
#include <windows.h>

BOOL PatchBytes(BYTE* base, DWORD imgSize, DWORD rva, const BYTE* expected, const BYTE* patch, DWORD len);
#ifdef ENABLE_LOG
void LogMsg(const char* msg);
#endif

typedef void (__attribute__((regparm(1))) *FnSetFullscreen)(BYTE fullscreen);
typedef void (__attribute__((regparm(1))) *FnFormClose)(void* form);
typedef void (__attribute__((regparm(3), stdcall)) *FnSetBounds)(void* form, int left, int top, int height, int width);
typedef void (*FnSaveBounds)(void);
typedef int (*FnGetScreenDim)(void);

static FnSetFullscreen g_origSetFullscreen = NULL;
static FnFormClose g_origFormClose = NULL;
static BYTE* g_base = NULL;
static void** g_gameFormPtr = NULL;
static int** g_roomTransPtr = NULL;
static BOOL g_inF4 = FALSE;
static char g_iniPath[MAX_PATH];

static void __attribute__((regparm(1))) HookF4SetFullscreen(BYTE fullscreen) {
    g_inF4 = TRUE;
    if (g_base && g_gameFormPtr && *g_gameFormPtr) {
        void* form = *g_gameFormPtr;
        FnSetBounds setBounds = (FnSetBounds)((*(void***)form)[0x84 / 4]);
        if (!fullscreen) {
            int x = *(int*)(g_base + 0x1879EC);
            int y = *(int*)(g_base + 0x1879F0);
            int w = *(int*)(g_base + 0x1879F4);
            int h = *(int*)(g_base + 0x1879F8);
            if (w > 0 && h > 0) {
                *(BYTE*)(g_base + 0x187A0C) = 1;
                setBounds(form, x, y, h, w);
            }
        } else {
            ((FnSaveBounds)(g_base + 0x09CCAC))();
            int sw = ((FnGetScreenDim)(g_base + 0x09C9F8))();
            int sh = ((FnGetScreenDim)(g_base + 0x09CA08))();
            if (sw > 0 && sh > 0) {
                *(BYTE*)(g_base + 0x187A0C) = 1;
                setBounds(form, 0, 0, sh, sw);
            }
        }
    }
    g_origSetFullscreen(fullscreen);
    if (g_base) {
        *(BYTE*)(g_base + 0x187A0C) = 0;
    }
    g_inF4 = FALSE;
    if (g_iniPath[0] != '\0') {
        WritePrivateProfileStringA("Settings", "windowed", fullscreen ? "0" : "1", g_iniPath);
    }
#ifdef ENABLE_LOG
    LogMsg(fullscreen ? "F4 -> fullscreen (windowed=0)" : "F4 -> windowed (windowed=1)");
#endif
}

static void __attribute__((regparm(1))) HookFormWMClose(void* form) {
    if (g_gameFormPtr && form == *g_gameFormPtr) {
        if (g_inF4 || (g_base && *(BYTE*)(g_base + 0x187A0C))) {
#ifdef ENABLE_LOG
            LogMsg("Ignored WM_CLOSE during window transition");
#endif
            return;
        }
        if (g_roomTransPtr && *g_roomTransPtr) {
            **g_roomTransPtr = -100;
        }
#ifdef ENABLE_LOG
        LogMsg("Window close button -> game_end");
#endif
        return;
    }
    g_origFormClose(form);
}

static void BuildRelCall(BYTE* patch, DWORD rel) {
    patch[0] = 0xE8;
    patch[1] = (BYTE)(rel & 0xFF);
    patch[2] = (BYTE)((rel >> 8) & 0xFF);
    patch[3] = (BYTE)((rel >> 16) & 0xFF);
    patch[4] = (BYTE)((rel >> 24) & 0xFF);
}

void InitWindowed(BYTE* base, DWORD imgSize, int target, const char* iniPath, BOOL startWindowed) {
    if (target != 2) return;
    g_base = base;

    g_iniPath[0] = '\0';
    if (iniPath) {
        DWORD i = 0;
        while (iniPath[i] && i + 1 < MAX_PATH) {
            g_iniPath[i] = iniPath[i];
            ++i;
        }
        g_iniPath[i] = '\0';
    }

    const BYTE expXorAl1[2] = { 0x34, 0x01 };
    const BYTE patMovAl1[2] = { 0xB0, 0x01 };
    const BYTE expMovAl[2]  = { 0x8A, 0x00 };
    const BYTE patXorAl[2]  = { 0x30, 0xC0 };
    const BYTE expF4Jz[2]   = { 0x74, 0x22 };
    const BYTE patNop2[2]   = { 0x90, 0x90 };

    const BYTE expF4Call[5] = { 0xE8, 0xD7, 0xD0, 0xF5, 0xFF };
    g_origSetFullscreen = (FnSetFullscreen)(base + 0x09CF60);
    BYTE patF4Call[5];
    BuildRelCall(patF4Call, (DWORD)((BYTE*)&HookF4SetFullscreen - (base + 0x13FE84 + 5)));

    const BYTE expCloseCall[5] = { 0xE8, 0x23, 0x0D, 0x00, 0x00 };
    g_origFormClose = (FnFormClose)(base + 0x078314);
    g_gameFormPtr = (void**)(base + 0x1879D8);
    g_roomTransPtr = (int**)(base + 0x18A1C4);
    BYTE patCloseCall[5];
    BuildRelCall(patCloseCall, (DWORD)((BYTE*)&HookFormWMClose - (base + 0x0775EC + 5)));

    BOOL ok = TRUE;
    ok &= PatchBytes(base, imgSize, 0x147B1E, expMovAl, patMovAl1, 2);
    ok &= PatchBytes(base, imgSize, 0x147B44, expXorAl1, patMovAl1, 2);
    ok &= PatchBytes(base, imgSize, 0x147B52, expXorAl1, patMovAl1, 2);
    ok &= PatchBytes(base, imgSize, 0x13FE6A, expF4Jz, patNop2, 2);
    ok &= PatchBytes(base, imgSize, 0x13FE84, expF4Call, patF4Call, 5);
    ok &= PatchBytes(base, imgSize, 0x0775EC, expCloseCall, patCloseCall, 5);
    if (startWindowed) {
        ok &= PatchBytes(base, imgSize, 0x147B5E, expMovAl, patXorAl, 2);
    }

#ifdef ENABLE_LOG
    if (ok) LogMsg("windowed hooks applied (HotlineMiami_Original.exe)");
#endif
}
