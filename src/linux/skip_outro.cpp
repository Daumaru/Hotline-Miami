#include <stdint.h>

bool PatchBytes(uintptr_t addr, const uint8_t* expected, const uint8_t* patch, uint32_t len);
#ifdef ENABLE_LOG
void LogMsg(const char* msg);
#endif

void InitSkipOutro() {
    const uint8_t expected[8] = { 0xC7, 0x44, 0x24, 0x04, 0x00, 0x00, 0x00, 0x00 };
    const uint8_t patch[8]    = { 0xC7, 0x44, 0x24, 0x04, 0x01, 0x00, 0x00, 0x00 };
    if (PatchBytes(0x08275b36U, expected, patch, 8)) {
#ifdef ENABLE_LOG
        LogMsg("skip_outro applied (Hotline)");
#endif
    }
}
