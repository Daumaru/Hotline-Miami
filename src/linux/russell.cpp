#include <stdint.h>

bool PatchBytes(uintptr_t addr, const uint8_t* expected, const uint8_t* patch, uint32_t len);
#ifdef ENABLE_LOG
void LogMsg(const char* msg);
#endif

typedef int (*FnGetInt)(void* self);
typedef uint8_t (*FnGetBool)(void* self);
typedef void (*FnRefreshTiles)(void* rm);
typedef void (*FnResetBlendMode)();

extern "C" __attribute__((visibility("hidden"), used)) void UpdateCowView(uint8_t* app, uint8_t isMenuRoom) {
    uint8_t newCow = 0;
    uint8_t* globals = *(uint8_t**)0x09022e58U;
    if (!isMenuRoom && app && globals) {
        void* maskIdx = *(void**)(globals + 0x1D4);
        void* maskOn = *(void**)(globals + 0x244);
        if (maskIdx && maskOn) {
            FnGetInt getInt = (FnGetInt)((*(uint32_t**)maskIdx)[3]);
            FnGetBool getBool = (FnGetBool)((*(uint32_t**)maskOn)[6]);
            if (getInt(maskIdx) == 0x1A && getBool(maskOn) != 0) {
                newCow = 1;
            }
        }
    }

    if (app[0x3DD] != newCow) {
        app[0x3DD] = newCow;
        void* rm = *(void**)(app + 0x37C);
        if (rm) {
            FnRefreshTiles refreshTiles = (FnRefreshTiles)0x0807430aU;
            refreshTiles(rm);
        }
    }

    if (app[0x3DD] == 1) {
        FnResetBlendMode resetBlend = (FnResetBlendMode)0x08079462U;
        resetBlend();
    }
}

static void __attribute__((naked)) HookRenderCowView() {
    __asm__ volatile(
        "pushal\n\t"
        "movzbl %al, %eax\n\t"
        "subl $8, %esp\n\t"
        "pushl %eax\n\t"
        "pushl %ebx\n\t"
        "call UpdateCowView\n\t"
        "addl $16, %esp\n\t"
        "popal\n\t"
        "leal 0x70(%ebx), %eax\n\t"
        "movl %eax, -0x4c(%ebp)\n\t"
        "pushl $0x0805a11e\n\t"
        "ret\n\t"
    );
}

static void __attribute__((naked)) HookPickUpSave() {
    __asm__ volatile(
        "pushal\n\t"
        "subl $8, %esp\n\t"
        "pushl 12(%ebp)\n\t"
        "pushl 8(%ebp)\n\t"
        "movl $0x086a2f1f, %eax\n\t"
        "call *%eax\n\t"
        "addl $16, %esp\n\t"
        "popal\n\t"
        "leal -0x31c(%ebp), %eax\n\t"
        "pushl $0x087ef71b\n\t"
        "ret\n\t"
    );
}

static void BuildJmpNop(uint8_t* out, uintptr_t from, uintptr_t to) {
    uint32_t rel = (uint32_t)(to - (from + 5));
    out[0] = 0xE9;
    out[1] = (uint8_t)(rel & 0xFF);
    out[2] = (uint8_t)((rel >> 8) & 0xFF);
    out[3] = (uint8_t)((rel >> 16) & 0xFF);
    out[4] = (uint8_t)((rel >> 24) & 0xFF);
    out[5] = 0x90;
}

void InitRussellMask() {
    const uint8_t expSpawn[6] = { 0x0F, 0x84, 0x9F, 0x00, 0x00, 0x00 };
    const uint8_t patSpawn[6] = { 0xE9, 0xA0, 0x00, 0x00, 0x00, 0x90 };
    const uint8_t expMenu[2]  = { 0x74, 0x29 };
    const uint8_t patMenu[2]  = { 0xEB, 0x29 };
    const uint8_t expSave[8]  = { 0xC7, 0x44, 0x24, 0x04, 0x1A, 0x00, 0x00, 0x00 };
    const uint8_t patSave[8]  = { 0xC7, 0x44, 0x24, 0x04, 0x1B, 0x00, 0x00, 0x00 };
    const uint8_t expClear[3] = { 0x83, 0xFE, 0x19 };
    const uint8_t patClear[3] = { 0x83, 0xFE, 0x1A };

    const uint8_t expRender[6] = { 0x8D, 0x43, 0x70, 0x89, 0x45, 0xB4 };
    uint8_t patRender[6];
    BuildJmpNop(patRender, 0x0805a118U, (uintptr_t)&HookRenderCowView);

    const uint8_t expPickUp[6] = { 0x8D, 0x85, 0xE4, 0xFC, 0xFF, 0xFF };
    uint8_t patPickUp[6];
    BuildJmpNop(patPickUp, 0x087ef715U, (uintptr_t)&HookPickUpSave);

    bool ok = true;
    ok &= PatchBytes(0x080b7b14U, expSpawn, patSpawn, 6);
    ok &= PatchBytes(0x0842a915U, expMenu, patMenu, 2);
    ok &= PatchBytes(0x086a3f10U, expSave, patSave, 8);
    ok &= PatchBytes(0x086a7665U, expClear, patClear, 3);
    ok &= PatchBytes(0x0805a118U, expRender, patRender, 6);
    ok &= PatchBytes(0x087ef715U, expPickUp, patPickUp, 6);

    if (ok) {
#ifdef ENABLE_LOG
        LogMsg("russell_mask applied (Hotline)");
#endif
    }
}
