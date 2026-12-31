#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <dlfcn.h>
#include <fcntl.h>
#include <stdint.h>
#include <sys/mman.h>
#include <unistd.h>

__asm__(".symver dladdr,dladdr@GLIBC_2.0");

void InitSkipLogos();
void InitSkipOutro();
void InitRussellMask();

static uint32_t StrLen(const char* s) {
    uint32_t n = 0;
    while (s[n]) ++n;
    return n;
}

static bool StrEq(const char* a, const char* b) {
    for (uint32_t i = 0; ; ++i) {
        if (a[i] != b[i]) return false;
        if (a[i] == '\0') return true;
    }
}

__attribute__((constructor)) static void InitMod();

static bool BuildSiblingPath(const char* ext, char* out, uint32_t cap) {
    Dl_info info;
    if (!dladdr((const void*)&InitMod, &info) || !info.dli_fname) return false;

    const char* src = info.dli_fname;
    uint32_t len = StrLen(src);
    if (len == 0 || len >= cap) return false;

    int dot = -1;
    int slash = -1;
    for (uint32_t i = 0; i < len; ++i) {
        out[i] = src[i];
        if (src[i] == '/') slash = (int)i;
        else if (src[i] == '.') dot = (int)i;
    }

    uint32_t pos = (dot > slash) ? (uint32_t)dot : len;
    uint32_t extLen = StrLen(ext);
    if (pos + extLen + 1 > cap) return false;

    for (uint32_t i = 0; i <= extLen; ++i) {
        out[pos + i] = ext[i];
    }
    return true;
}

#ifdef ENABLE_LOG
static char g_logPath[512];
static bool g_logReady = false;

static void InitLog() {
    if (!BuildSiblingPath(".log", g_logPath, sizeof(g_logPath))) return;
    int fd = open(g_logPath, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd >= 0) {
        close(fd);
        g_logReady = true;
    }
}

void LogMsg(const char* msg) {
    if (!g_logReady || !msg) return;
    int fd = open(g_logPath, O_WRONLY | O_APPEND);
    if (fd < 0) return;
    write(fd, msg, StrLen(msg));
    write(fd, "\n", 1);
    close(fd);
}

void LogHex(const char* prefix, uint32_t val) {
    char buf[128];
    uint32_t p = 0;
    while (prefix && prefix[p] && p < 110) {
        buf[p] = prefix[p];
        ++p;
    }
    buf[p++] = '0';
    buf[p++] = 'x';
    for (int i = 28; i >= 0; i -= 4) {
        uint8_t nib = (uint8_t)((val >> i) & 0xF);
        buf[p++] = (nib < 10) ? (char)('0' + nib) : (char)('A' + nib - 10);
    }
    buf[p] = '\0';
    LogMsg(buf);
}
#endif

static bool IsTargetHotline() {
    char path[512];
    ssize_t len = readlink("/proc/self/exe", path, sizeof(path) - 1);
    if (len <= 0) return false;
    path[len] = '\0';

    const char* name = path;
    for (ssize_t i = 0; i < len; ++i) {
        if (path[i] == '/') name = path + i + 1;
    }
    return StrEq(name, "Hotline");
}

bool PatchBytes(uintptr_t addr, const uint8_t* expected, const uint8_t* patch, uint32_t len) {
    const uintptr_t segStart = 0x08048000U;
    const uintptr_t segEnd = 0x08bcc250U;
    if (!patch || len == 0) return false;
    if (addr < segStart || addr > segEnd || len > segEnd - addr) {
#ifdef ENABLE_LOG
        LogHex("Patch out of bounds: ", (uint32_t)addr);
#endif
        return false;
    }

    uint8_t* dst = (uint8_t*)addr;
    if (expected) {
        for (uint32_t i = 0; i < len; ++i) {
            if (dst[i] != expected[i]) {
#ifdef ENABLE_LOG
                LogHex("Patch mismatch: ", (uint32_t)addr);
#endif
                return false;
            }
        }
    }

    uintptr_t pageStart = addr & ~(uintptr_t)0xFFFU;
    uintptr_t pageEnd = (addr + len + 0xFFFU) & ~(uintptr_t)0xFFFU;
    size_t pageLen = (size_t)(pageEnd - pageStart);
    if (mprotect((void*)pageStart, pageLen, PROT_READ | PROT_WRITE | PROT_EXEC) != 0) {
#ifdef ENABLE_LOG
        LogHex("mprotect RWX failed: ", (uint32_t)addr);
#endif
        return false;
    }

    for (uint32_t i = 0; i < len; ++i) {
        dst[i] = patch[i];
    }
    mprotect((void*)pageStart, pageLen, PROT_READ | PROT_EXEC);

#ifdef ENABLE_LOG
    LogHex("Patched: ", (uint32_t)addr);
#endif
    return true;
}

static void EnsureDefaultIni(const char* iniPath) {
    if (access(iniPath, F_OK) == 0) return;

    static const char kDefaultIni[] =
        "[Settings]\n"
        "; 0 = Play intro logos normally\n"
        "; 1 = Skip intro logos and go straight to the main menu\n"
        "skip_logos=1\n"
        "\n"
        "; 0 = Play the exit music credits outro before closing\n"
        "; 1 = Skip the exit outro and close immediately\n"
        "skip_outro=1\n"
        "\n"
        "; 0 = Original PC behavior (Russell mask disabled)\n"
        "; 1 = Restore the console-exclusive Russell mask (Prelude alley)\n"
        "russell_mask=1\n";

    int fd = open(iniPath, O_WRONLY | O_CREAT | O_EXCL, 0644);
    if (fd >= 0) {
        write(fd, kDefaultIni, sizeof(kDefaultIni) - 1);
        close(fd);
    }
}

static bool ReadIniBool(const char* iniPath, const char* key, bool defaultVal) {
    int fd = open(iniPath, O_RDONLY);
    if (fd < 0) return defaultVal;

    char buf[2048];
    ssize_t n = read(fd, buf, sizeof(buf) - 1);
    close(fd);
    if (n <= 0) return defaultVal;
    buf[n] = '\0';

    bool inSettings = false;
    uint32_t keyLen = StrLen(key);
    ssize_t i = 0;
    while (i < n) {
        ssize_t lineStart = i;
        while (i < n && buf[i] != '\n' && buf[i] != '\r') ++i;
        ssize_t lineEnd = i;
        while (i < n && (buf[i] == '\n' || buf[i] == '\r')) ++i;

        while (lineStart < lineEnd && (buf[lineStart] == ' ' || buf[lineStart] == '\t')) ++lineStart;
        if (lineStart >= lineEnd || buf[lineStart] == ';' || buf[lineStart] == '#') continue;

        if (buf[lineStart] == '[') {
            inSettings = false;
            ssize_t r = lineStart + 1;
            while (r < lineEnd && buf[r] != ']') ++r;
            if (r - (lineStart + 1) == 8) {
                const char* sec = "Settings";
                bool match = true;
                for (int k = 0; k < 8; ++k) {
                    if (buf[lineStart + 1 + k] != sec[k]) {
                        match = false;
                        break;
                    }
                }
                inSettings = match;
            }
            continue;
        }

        if (!inSettings) continue;
        if ((uint32_t)(lineEnd - lineStart) <= keyLen) continue;

        bool keyMatch = true;
        for (uint32_t k = 0; k < keyLen; ++k) {
            if (buf[lineStart + k] != key[k]) {
                keyMatch = false;
                break;
            }
        }
        if (!keyMatch) continue;

        ssize_t p = lineStart + keyLen;
        while (p < lineEnd && (buf[p] == ' ' || buf[p] == '\t')) ++p;
        if (p >= lineEnd || buf[p] != '=') continue;
        ++p;
        while (p < lineEnd && (buf[p] == ' ' || buf[p] == '\t')) ++p;
        if (p < lineEnd) {
            return buf[p] != '0';
        }
    }
    return defaultVal;
}

__attribute__((constructor)) static void InitMod() {
    if (!IsTargetHotline()) return;

#ifdef ENABLE_LOG
    InitLog();
    LogMsg("Miami attached: Hotline");
#endif

    char iniPath[512];
    bool skipLogos = true;
    bool skipOutro = true;
    bool russellMask = true;
    if (BuildSiblingPath(".ini", iniPath, sizeof(iniPath))) {
        EnsureDefaultIni(iniPath);
        skipLogos = ReadIniBool(iniPath, "skip_logos", true);
        skipOutro = ReadIniBool(iniPath, "skip_outro", true);
        russellMask = ReadIniBool(iniPath, "russell_mask", true);
    }

    if (skipLogos) {
        InitSkipLogos();
    }
    if (skipOutro) {
        InitSkipOutro();
    }
    if (russellMask) {
        InitRussellMask();
    }
}
