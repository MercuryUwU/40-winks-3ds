// Force-included into the recompiled functions: the host functions that
// config/winks.toml's hooks call.
#ifndef WINKS_HOST_PROTOS_H
#define WINKS_HOST_PROTOS_H
#include <stdint.h>
#ifdef WINKS_TEST_WARP
#include "recomp.h"
#endif
#ifdef __cplusplus
extern "C"
#endif
void winks_spin_wait(uint8_t* rdram);
#ifdef WINKS_TEST_WARP
void winks_test_warp(uint8_t* rdram, recomp_context* ctx);
#define WINKS_TEST_WARP_HOOK(rdram, ctx) winks_test_warp(rdram, ctx)
#else
#define WINKS_TEST_WARP_HOOK(rdram, ctx) ((void)0)
#endif
#ifndef __3DS__
// platform/3ds/preempt_checks.sh's checks do nothing on the PC build.
#define RT64_3DS_PREEMPT_CHECK(rdram)
#endif
#endif
