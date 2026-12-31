#define WIN32_LEAN_AND_MEAN
#include <windows.h>

void InitSkipLogos(BYTE* base, DWORD imgSize, int target);
void InitSkipOutro(BYTE* base, DWORD imgSize, int target);
void InitRussellMask(BYTE* base, DWORD imgSize, int target);
void InitWindowed(BYTE* base, DWORD imgSize, int target, const char* iniPath, BOOL startWindowed);

static DWORD StrLen(const char* s) {
    DWORD n = 0;
    while (s[n]) ++n;
    return n;
}

static BOOL StrICmp(const char* a, const char* b) {
    for (DWORD i = 0; ; ++i) {
        char ca = a[i];
        char cb = b[i];
        if (ca >= 'A' && ca <= 'Z') ca += 32;
        if (cb >= 'A' && cb <= 'Z') cb += 32;
        if (ca != cb) return FALSE;
        if (ca == '\0') return TRUE;
    }
}

static BOOL BuildSiblingPath(HMODULE mod, const char* ext, char* out, DWORD cap) {
    DWORD len = GetModuleFileNameA(mod, out, cap);
    if (len == 0 || len >= cap) return FALSE;

    int dot = -1;
    int slash = -1;
    for (DWORD i = 0; i < len; ++i) {
        if (out[i] == '\\' || out[i] == '/') slash = (int)i;
        else if (out[i] == '.') dot = (int)i;
    }

    DWORD pos = (dot > slash) ? (DWORD)dot : len;
    DWORD extLen = StrLen(ext);
    if (pos + extLen + 1 > cap) return FALSE;

    for (DWORD i = 0; i <= extLen; ++i) {
        out[pos + i] = ext[i];
    }
    return TRUE;
}

#ifdef ENABLE_LOG
static char g_logPath[MAX_PATH];
static BOOL g_logReady = FALSE;

static void InitLog(HMODULE mod) {
    if (!BuildSiblingPath(mod, ".log", g_logPath, MAX_PATH)) return;
    HANDLE f = CreateFileA(g_logPath, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f != INVALID_HANDLE_VALUE) {
        CloseHandle(f);
        g_logReady = TRUE;
    }
}

void LogMsg(const char* msg) {
    if (!g_logReady || !msg) return;
    HANDLE f = CreateFileA(g_logPath, FILE_APPEND_DATA, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return;
    DWORD written = 0;
    WriteFile(f, msg, StrLen(msg), &written, NULL);
    WriteFile(f, "\r\n", 2, &written, NULL);
    CloseHandle(f);
}

void LogHex(const char* prefix, DWORD val) {
    char buf[128];
    DWORD p = 0;
    while (prefix && prefix[p] && p < 110) {
        buf[p] = prefix[p];
        ++p;
    }
    buf[p++] = '0';
    buf[p++] = 'x';
    for (int i = 28; i >= 0; i -= 4) {
        BYTE nib = (BYTE)((val >> i) & 0xF);
        buf[p++] = (nib < 10) ? (char)('0' + nib) : (char)('A' + nib - 10);
    }
    buf[p] = '\0';
    LogMsg(buf);
}
#endif

static int GetTargetKind() {
    char path[MAX_PATH];
    DWORD len = GetModuleFileNameA(NULL, path, MAX_PATH);
    if (len == 0 || len >= MAX_PATH) return 0;

    const char* name = path;
    for (DWORD i = 0; i < len; ++i) {
        if (path[i] == '\\' || path[i] == '/') name = path + i + 1;
    }
    if (StrICmp(name, "HotlineGL.exe")) return 1;
    if (StrICmp(name, "HotlineMiami_Original.exe")) return 2;
    return 0;
}

static DWORD GetModuleImageSize(BYTE* base) {
    if (!base) return 0;
    IMAGE_DOS_HEADER* dos = (IMAGE_DOS_HEADER*)base;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return 0;
    IMAGE_NT_HEADERS* nt = (IMAGE_NT_HEADERS*)(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return 0;
    return nt->OptionalHeader.SizeOfImage;
}

BOOL PatchBytes(BYTE* base, DWORD imgSize, DWORD rva, const BYTE* expected, const BYTE* patch, DWORD len) {
    if (!base || !patch || len == 0) return FALSE;
    if (rva > imgSize || len > imgSize - rva) {
#ifdef ENABLE_LOG
        LogHex("Patch out of bounds RVA: ", rva);
#endif
        return FALSE;
    }

    BYTE* dst = base + rva;
    if (expected) {
        for (DWORD i = 0; i < len; ++i) {
            if (dst[i] != expected[i]) {
#ifdef ENABLE_LOG
                LogHex("Patch mismatch RVA: ", rva);
#endif
                return FALSE;
            }
        }
    }

    DWORD oldProt = 0;
    if (!VirtualProtect(dst, len, PAGE_EXECUTE_READWRITE, &oldProt)) {
#ifdef ENABLE_LOG
        LogHex("VirtualProtect failed RVA: ", rva);
#endif
        return FALSE;
    }

    for (DWORD i = 0; i < len; ++i) {
        dst[i] = patch[i];
    }
    FlushInstructionCache(GetCurrentProcess(), dst, len);
    VirtualProtect(dst, len, oldProt, &oldProt);

#ifdef ENABLE_LOG
    LogHex("Patched RVA: ", rva);
#endif
    return TRUE;
}

static void EnsureDefaultIni(const char* iniPath) {
    if (GetFileAttributesA(iniPath) != INVALID_FILE_ATTRIBUTES) return;

    static const char kDefaultIni[] =
        "[Settings]\r\n"
        "; 0 = Play intro logos normally\r\n"
        "; 1 = Skip intro logos and go straight to the main menu\r\n"
        "skip_logos=1\r\n"
        "\r\n"
        "; 0 = Play the exit music credits outro before closing\r\n"
        "; 1 = Skip the exit outro and close immediately\r\n"
        "skip_outro=1\r\n"
        "\r\n"
        "; 0 = Original PC behavior (Russell mask disabled)\r\n"
        "; 1 = Restore the console-exclusive Russell mask (Prelude alley)\r\n"
        "russell_mask=1\r\n"
        "\r\n"
        "; Press F4 in-game to switch between fullscreen and windowed (saved automatically)\r\n"
        "; 0 = Start the Original version in fullscreen\r\n"
        "; 1 = Start the Original version in windowed mode\r\n"
        "windowed=0\r\n";

    HANDLE f = CreateFileA(iniPath, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f != INVALID_HANDLE_VALUE) {
        DWORD written = 0;
        WriteFile(f, kDefaultIni, sizeof(kDefaultIni) - 1, &written, NULL);
        CloseHandle(f);
    }
}

extern "C" BOOL WINAPI DllMain(HMODULE hModule, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        int target = GetTargetKind();
        if (target == 0) return FALSE;
        DisableThreadLibraryCalls(hModule);

#ifdef ENABLE_LOG
        InitLog(hModule);
        if (target == 1) LogMsg("Miami attached: HotlineGL.exe");
        else LogMsg("Miami attached: HotlineMiami_Original.exe");
#endif

        char iniPath[MAX_PATH];
        iniPath[0] = '\0';
        BOOL skipLogos = TRUE;
        BOOL skipOutro = TRUE;
        BOOL russellMask = TRUE;
        BOOL windowed = FALSE;
        if (BuildSiblingPath(hModule, ".ini", iniPath, MAX_PATH)) {
            EnsureDefaultIni(iniPath);
            skipLogos = GetPrivateProfileIntA("Settings", "skip_logos", 1, iniPath) != 0;
            skipOutro = GetPrivateProfileIntA("Settings", "skip_outro", 1, iniPath) != 0;
            russellMask = GetPrivateProfileIntA("Settings", "russell_mask", 1, iniPath) != 0;
            windowed = GetPrivateProfileIntA("Settings", "windowed", 0, iniPath) != 0;
        }

        BYTE* base = (BYTE*)GetModuleHandleA(NULL);
        DWORD imgSize = GetModuleImageSize(base);
        if (!base || imgSize == 0) {
#ifdef ENABLE_LOG
            LogMsg("Invalid module image");
#endif
            return TRUE;
        }

        if (skipLogos) {
            InitSkipLogos(base, imgSize, target);
        }
        if (skipOutro) {
            InitSkipOutro(base, imgSize, target);
        }
        if (russellMask) {
            InitRussellMask(base, imgSize, target);
        }
        InitWindowed(base, imgSize, target, iniPath, windowed);
    }
    return TRUE;
}
