#include <stdint.h>

bool PatchBytes(uintptr_t addr, const uint8_t* expected, const uint8_t* patch, uint32_t len);
#ifdef ENABLE_LOG
void LogMsg(const char* msg);
#endif

static void __attribute__((naked)) HookDevolverEpilogue() {
    __asm__ volatile(
        "movl $0x08bd3a98, %esi\n\t"
        "movl $0x08bd3aa0, %edi\n\t"
        "pushl $0x0836ee0c\n\t"
        "ret\n\t"
    );
}

static void __attribute__((naked)) HookDevolverReturn() {
    __asm__ volatile(
        "leal -12(%ebp), %esp\n\t"
        "popl %ebx\n\t"
        "popl %esi\n\t"
        "popl %edi\n\t"
        "popl %ebp\n\t"
        "ret\n\t"
    );
}

static void BuildJmp(uint8_t* out, uintptr_t from, uintptr_t to) {
    uint32_t rel = (uint32_t)(to - (from + 5));
    out[0] = 0xE9;
    out[1] = (uint8_t)(rel & 0xFF);
    out[2] = (uint8_t)((rel >> 8) & 0xFF);
    out[3] = (uint8_t)((rel >> 16) & 0xFF);
    out[4] = (uint8_t)((rel >> 24) & 0xFF);
}

void InitSkipLogos() {
    const uint8_t expBranchEnd[5] = { 0xE9, 0x7A, 0x0A, 0x00, 0x00 };
    uint8_t patBranchEnd[5];
    BuildJmp(patBranchEnd, 0x0836efafU, (uintptr_t)&HookDevolverReturn);

    const uint8_t expEpilogue[5] = { 0x8D, 0x65, 0xF4, 0x5B, 0x5E };
    uint8_t patEpilogue[5];
    BuildJmp(patEpilogue, 0x0836fa2eU, (uintptr_t)&HookDevolverEpilogue);

    bool ok = true;
    ok &= PatchBytes(0x0836efafU, expBranchEnd, patBranchEnd, 5);
    ok &= PatchBytes(0x0836fa2eU, expEpilogue, patEpilogue, 5);
    if (ok) {
#ifdef ENABLE_LOG
        LogMsg("skip_logos applied (Hotline)");
#endif
    }
}
