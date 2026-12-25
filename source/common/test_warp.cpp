// Test builds only (WINKS_TEST_WARP): visits levels without playing up to
// them. warp.txt lists "<level> <seconds>" lines; once the game is in play
// the main loop's hook (config/winks.toml) sends it to each in turn, the way
// the game itself changes level: the level number at 8009AE5C, mode 0x0E
// (load) at 800A14A0 with its first-frame flag at 800A14B4.
#ifdef WINKS_TEST_WARP
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <string>
#include "recomp.h"

std::string winks_warp_file();

// "100 <seconds>" opens the save screen, as the chair in the house does.
extern "C" void func_8005C870(uint8_t* rdram, recomp_context* ctx);

extern "C" void winks_test_warp(uint8_t* rdram, recomp_context* ctx) {
    {
        static uint32_t prev = ~0u;
        const uint32_t st = MEM_BU(0, (gpr)(int32_t)0x8009134F) << 8 | MEM_BU(0, (gpr)(int32_t)0x8009133F);
        if (st != prev) fprintf(stderr, "PAKSTATE %u/%u err %d d6a0 %d ch %d/%d plug %d\n", st >> 8, st & 255, (int)MEM_W(0, (gpr)(int32_t)0x8011FCC8), (int)MEM_W(0, (gpr)(int32_t)0x8011D6A0),
            MEM_B(0, (gpr)(int32_t)0x8011D2DD), MEM_B(0, (gpr)(int32_t)0x8011D2DE), MEM_B(0, (gpr)(int32_t)0x8011D6D9));
        prev = st;
    }
    struct Stop { int level, seconds; };
    static std::vector<Stop> stops;
    static bool read = false;
    static size_t next = 0;
    static int32_t due = -1;
    if (!read) {
        read = true;
        if (FILE* f = fopen(winks_warp_file().c_str(), "r")) {
            Stop s;
            while (fscanf(f, "%d %d", &s.level, &s.seconds) == 2) stops.push_back(s);
            fclose(f);
        }
    }
    if (next > stops.size() || stops.empty()) return;
    // Retraces; the game's counter starts over at each level load.
    static int32_t now = 0, last = 0;
    const int32_t counter = MEM_W(0, (gpr)(int32_t)0x801C22A0);
    if (counter > last) now += counter - last;
    last = counter;
    const uint8_t mode = MEM_BU(0, (gpr)(int32_t)0x800A14A0);
    if (due < 0) {
        if (mode != 0x0B) return;
        due = now + 60;
    }
    if (now < due) return;
    if (next == stops.size()) { fprintf(stderr, "WARP done\n"); next++; return; }
    fprintf(stderr, "WARP level %d (from %d, mode %02x)\n", stops[next].level, (int)MEM_W(0, (gpr)(int32_t)0x8009AE5C), mode);
    due = now + stops[next].seconds * 60;
    if (stops[next].level == 100) {
        next++;
        recomp_context saved = *ctx;
        func_8005C870(rdram, ctx);
        *ctx = saved;
        return;
    }
    MEM_W(0, (gpr)(int32_t)0x8009AE5C) = stops[next].level;
    MEM_B(0, (gpr)(int32_t)0x800A14A0) = 0x0E;
    MEM_B(0, (gpr)(int32_t)0x800A14B4) = 1;
    next++;
}
#endif
