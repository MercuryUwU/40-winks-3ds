// The game's busy-wait loops (config/winks.toml's hooks): sleep until a host
// thread queues the next event (retrace, SP/DP/AI/SI), deliver it, and let any
// higher-priority game thread it woke run. The loop then looks at its flag
// again.
#include <cstdint>
#include "ultramodern/ultra64.h"
#include "ultramodern/ultramodern.hpp"

extern "C" void winks_spin_wait(uint8_t* rdram) {
    ultramodern::wait_for_external_message(rdram);
    ultramodern::check_running_queue(rdram);
}
