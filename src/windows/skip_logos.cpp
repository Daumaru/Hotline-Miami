#define WIN32_LEAN_AND_MEAN
#include <windows.h>

BOOL PatchBytes(BYTE* base, DWORD imgSize, DWORD rva, const BYTE* expected, const BYTE* patch, DWORD len);
#ifdef ENABLE_LOG
void LogMsg(const char* msg);
#endif

typedef BYTE (__attribute__((regparm(1))) *FnDelphiFileExists)(const char* path);
static FnDelphiFileExists g_origFileExists = NULL;
static DWORD g_retDevolverEpilogue = 0;

static char ToLowerChar(char c) {
    return (c >= 'A' && c <= 'Z') ? (char)(c + 32) : c;
}

static BOOL EndsWithSkip(const char* s) {
    if (!s) return FALSE;
    DWORD n = 0;
    while (s[n]) ++n;
    if (n < 5) return FALSE;

    char sep = s[n - 5];
    if (sep != '\\' && sep != '/') return FALSE;
    return ToLowerChar(s[n - 4]) == 's' &&
           ToLowerChar(s[n - 3]) == 'k' &&
           ToLowerChar(s[n - 2]) == 'i' &&
           ToLowerChar(s[n - 1]) == 'p';
}

static BYTE __attribute__((regparm(1))) HookFileExists(const char* path) {
    if (EndsWithSkip(path)) return 1;
    return g_origFileExists(path);
}

static void __attribute__((naked)) HookDevolverEpilogue() {
    __asm__ volatile(
        "movl -12(%%ebp), %%ecx\n\t"
        "movl %%ecx, %%fs:0\n\t"
        "jmpl *%0\n\t"
        :
        : "m"(g_retDevolverEpilogue)
    );
}

void InitSkipLogos(BYTE* base, DWORD imgSize, int target) {
    if (target == 1) {
        g_retDevolverEpilogue = (DWORD)(base + 0x253DC2);

        const BYTE expBranchEnd[5] = { 0xE9, 0x0D, 0x04, 0x00, 0x00 };
        DWORD rel = (DWORD)((BYTE*)&HookDevolverEpilogue - (base + 0x2539A6 + 5));
        BYTE patBranchEnd[5];
        patBranchEnd[0] = 0xE9;
        patBranchEnd[1] = (BYTE)(rel & 0xFF);
        patBranchEnd[2] = (BYTE)((rel >> 8) & 0xFF);
        patBranchEnd[3] = (BYTE)((rel >> 16) & 0xFF);
        patBranchEnd[4] = (BYTE)((rel >> 24) & 0xFF);

        const BYTE expEpilogue[10] = { 0x8B, 0x4D, 0xF4, 0x64, 0x89, 0x0D, 0x00, 0x00, 0x00, 0x00 };
        const BYTE patEpilogue[10] = { 0xE9, 0x53, 0xFB, 0xFF, 0xFF, 0x90, 0x90, 0x90, 0x90, 0x90 };

        BOOL ok = TRUE;
        ok &= PatchBytes(base, imgSize, 0x2539A6, expBranchEnd, patBranchEnd, 5);
        ok &= PatchBytes(base, imgSize, 0x253DB8, expEpilogue, patEpilogue, 10);
        if (ok) {
#ifdef ENABLE_LOG
            LogMsg("skip_logos applied (HotlineGL.exe)");
#endif
        }
    } else if (target == 2) {
        const BYTE expected[5] = { 0xE8, 0xA1, 0x8D, 0xEA, 0xFF };
        g_origFileExists = (FnDelphiFileExists)(base + 0x00A094);
        DWORD rel = (DWORD)((BYTE*)&HookFileExists - (base + 0x1612EE + 5));
        BYTE patch[5];
        patch[0] = 0xE8;
        patch[1] = (BYTE)(rel & 0xFF);
        patch[2] = (BYTE)((rel >> 8) & 0xFF);
        patch[3] = (BYTE)((rel >> 16) & 0xFF);
        patch[4] = (BYTE)((rel >> 24) & 0xFF);
        if (PatchBytes(base, imgSize, 0x1612EE, expected, patch, 5)) {
#ifdef ENABLE_LOG
            LogMsg("skip_logos applied (HotlineMiami_Original.exe)");
#endif
        }
    }
}
