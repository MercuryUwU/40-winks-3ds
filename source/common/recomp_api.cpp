// Host functions 40 Winks' build provides beyond the runtime's. There are no
// game patches, so no desktop API stands behind these.
#include <cstdint>
#include "recomp.h"

extern "C" void recomp_syscall_handler(uint8_t*, recomp_context*, int32_t) {}

// libultra internals on the recompiler's ignored list that the rest of the
// linked-in libultra still names. Nothing the game calls reaches them: the
// runtime's own timers, VI and controller_pak.cpp's osPfs* replaced their
// callers. The pak ones answer PFS_ERR_NOPACK (1), like an empty port.
extern "C" void __osViSwapContext_recomp(uint8_t*, recomp_context*) {}
extern "C" void __osTimerInterrupt_recomp(uint8_t*, recomp_context*) {}
extern "C" void __osContRamRead_recomp(uint8_t*, recomp_context* ctx) { ctx->r2 = 1; }
extern "C" void __osContRamWrite_recomp(uint8_t*, recomp_context* ctx) { ctx->r2 = 1; }
extern "C" void __osPfsSelectBank_recomp(uint8_t*, recomp_context* ctx) { ctx->r2 = 1; }
