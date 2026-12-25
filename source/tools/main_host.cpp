// Headless x86-64 harness for the 007 40WINKS recomp: null renderer that
// completes every display list at once, silent audio, no input. It logs
// what the game does so a boot hang can be found off the console.
#include <cstdio>
#include <cstring>
#include <cinttypes>
#include <atomic>
#include <thread>
#include <chrono>
#include <cstdlib>
#include <mutex>
#include "librecomp/rsp.hpp"
#include "librecomp/game.hpp"
#include "librecomp/overlays.hpp"
#include "ultramodern/ultra64.h"
#include "ultramodern/ultramodern.hpp"
#include "ultramodern/renderer_context.hpp"
#include "ultramodern/events.hpp"
#include "ultramodern/input.hpp"
#include "ultramodern/error_handling.hpp"
#include "ultramodern/threads.hpp"

extern "C" void recomp_entrypoint(uint8_t* rdram, recomp_context* ctx);
extern RspUcodeFunc aspMain;
void winks_register_overlays();

std::atomic<int> g_dls{0}, g_aud{0}, g_vis{0}, g_under{0};
static std::atomic<size_t> g_audio_frames{0};

class NullCtx : public ultramodern::renderer::RendererContext {
public:
    NullCtx() { setup_result = ultramodern::renderer::SetupResult::Success; }
    bool valid() override { return true; }
    bool update_config(const ultramodern::renderer::GraphicsConfig&, const ultramodern::renderer::GraphicsConfig&) override { return true; }
    void enable_instant_present() override {}
    void send_dl(const OSTask*) override { g_dls++; }
    void send_dummy_workload(uint32_t) override {}
    void update_screen() override {}
    void shutdown() override {}
    uint32_t get_display_framerate() const override { return 60; }
    float get_resolution_scale() const override { return 1.0f; }
};
static uint8_t* g_rdram;
static uint32_t rd32(uint32_t a){ return *(uint32_t*)(g_rdram + (a - 0x80000000u)); }
std::unique_ptr<ultramodern::renderer::RendererContext> make_ctx(uint8_t* rd, ultramodern::renderer::WindowHandle, bool) {
    g_rdram = rd;
    return std::make_unique<NullCtx>();
}
RspUcodeFunc* get_ucode(const OSTask* task) {
    if (task->t.type == M_AUDTASK) { g_aud++; return aspMain; }
    fprintf(stderr, "Unknown task: %" PRIu32 "\n", task->t.type);
    return nullptr;
}
static std::atomic<double> g_q{0};
static std::atomic<double> g_rate{22050};
static std::chrono::steady_clock::time_point g_t0 = std::chrono::steady_clock::now();
static double drained() {
    static double q = 0; static auto last = std::chrono::steady_clock::now();
    auto now = std::chrono::steady_clock::now();
    q -= std::chrono::duration<double>(now - last).count() * g_rate; last = now;
    if (q < 0) q = 0;
    return q;
}
static std::mutex g_qm; static double g_queued = 0; static auto g_last = std::chrono::steady_clock::now();
static void drain() { auto now = std::chrono::steady_clock::now(); g_queued -= std::chrono::duration<double>(now - g_last).count() * g_rate; g_last = now; if (g_queued < 0) { g_queued = 0; g_under++; } }
// PCM=file keeps what the recompiled aspMain makes (s16 stereo, L/R as queued).
void q_samples(int16_t* d, size_t n) { static FILE* pcm = getenv("PCM") ? fopen(getenv("PCM"), "wb") : nullptr; if (pcm) fwrite(d, 2, n, pcm);
    std::lock_guard l(g_qm); drain(); g_queued += n / 2; g_audio_frames += n / 2; }
size_t frames_rem() { std::lock_guard l(g_qm); drain(); return (size_t)g_queued; }
void set_freq(uint32_t f) { g_rate = f; fprintf(stderr, "audio freq %u\n", f); }
void poll() {}
std::string winks_warp_file() { const char* f = getenv("WARP"); return f ? f : ""; }
// SCRIPT="frame:frames:buttons-hex[:x:y],..." in retraces since the start.
bool get_in(int port, uint16_t* b, float* x, float* y) {
    *b = 0; *x = 0; *y = 0;
    static const char* script = getenv("SCRIPT");
    if (!script || port != 0) return true;
    const int now = (int)(std::chrono::duration<double>(std::chrono::steady_clock::now() - g_t0).count() * 60);
    for (const char* p = script; *p;) {
        int at = 0, len = 0; unsigned btn = 0; float sx = 0, sy = 0;
        sscanf(p, "%d:%d:%x:%f:%f", &at, &len, &btn, &sx, &sy);
        if (now >= at && now < at + len) { *b |= btn; *x += sx; *y += sy; }
        p = strchr(p, ','); if (!p) break; p++;
    }
    // RANDOM_INPUT=seed: from 25 s on, a new stick direction and buttons (not
    // START) every half second.
    static const char* seed = getenv("RANDOM_INPUT");
    if (seed && now > 25 * 60) {
        uint32_t h = (uint32_t)(now / 30) * 2654435761u + (uint32_t)atoi(seed) * 40503u;
        h ^= h >> 15; h *= 2246822519u; h ^= h >> 13;
        static const uint16_t kButtons[] = { 0x8000, 0x4000, 0x2000, 0x0010, 0x8000, 0, 0xC000, 0x0002 };
        *b |= kButtons[h & 7];
        *x = ((int)((h >> 4) & 15) - 7) / 7.0f; *y = ((int)((h >> 8) & 15) - 4) / 7.0f;
    }
    return true;
}
void rumble(int, bool) {}
ultramodern::input::connected_device_info_t devinfo(int n) {
    ultramodern::input::connected_device_info_t i{};
    i.connected_device = n == 0 ? ultramodern::input::Device::Controller : ultramodern::input::Device::None;
    i.connected_pak = n == 0 ? ultramodern::input::Pak::ControllerPak : ultramodern::input::Pak::None;
    return i;
}
void* create_gfx() { return nullptr; }
ultramodern::renderer::WindowHandle create_window(void*) { return {}; }
void vi_cb();
void update_gfx(void*) {
    vi_cb();
    static auto last = std::chrono::steady_clock::now();
    auto now = std::chrono::steady_clock::now();
    if (now - last > std::chrono::seconds(1)) {
        last = now;
        fprintf(stderr, "STAT dl=%d aud=%d audio_frames=%zu underruns=%d\n", g_dls.load(), g_aud.load(), g_audio_frames.load(), g_under.load());
        if (g_rdram) {
            if (const char* e = getenv("DUMP")) {
                char buf[512]; strncpy(buf, e, sizeof buf - 1); buf[sizeof buf - 1] = 0;
                for (char* t = strtok(buf, ","); t; t = strtok(nullptr, ",")) {
                    uint32_t a = strtoul(t, nullptr, 16);
                    fprintf(stderr, "  %08X: %08X\n", a, rd32(a));
                }
            }
        }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
}
void vi_cb() {
    g_vis++;
    if (g_rdram) {
        // The game's mode (800A14A0), its init flag (800A14B4) and its level (8009AE5C).
        static uint32_t last = ~0u;
        const uint32_t st = (g_rdram[0xA14A0 ^ 3] << 16) | (g_rdram[0xA14B4 ^ 3] << 24) | (rd32(0x8009AE5C) & 0xFFFF);
        if (st != last) {
            last = st;
            fprintf(stderr, "MODE %.2f s: mode %02x init %d level %d\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - g_t0).count(), (st >> 16) & 0xFF, st >> 24, (int)(int16_t)st);
        }
    }
    // The VI registers the game set, each time they change.
    const auto* r = ultramodern::renderer::get_vi_regs();
    static uint32_t last[8];
    const uint32_t now[8] = { r->VI_STATUS_REG, r->VI_WIDTH_REG, r->VI_H_START_REG, r->VI_V_START_REG, r->VI_X_SCALE_REG, r->VI_Y_SCALE_REG, r->VI_V_SYNC_REG, 0 };
    if (memcmp(last, now, sizeof(now)) != 0) {
        memcpy(last, now, sizeof(now));
        fprintf(stderr, "VI at %.1f s: status %x width %u h %x v %x xs %x ys %x vsync %x origin %x\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - g_t0).count(), now[0], now[1], now[2], now[3], now[4], now[5], now[6], r->VI_ORIGIN_REG);
    }
}
void msgbox(const char* m) { fprintf(stderr, "MSGBOX: %s\n", m); }
std::string tname(const OSThread* t) { return "[Game] " + std::to_string(t->id); }

int main(int argc, char** argv) {
    recomp::register_config_path(std::filesystem::path(argc > 1 ? argv[1] : "."));
    recomp::GameEntry e{
        .rom_hash = 0x95bb26266a59a014ULL,
        .internal_name = "40WINKS",
        .display_name = "40 Winks",
        .game_id = u8"40winks.n64.piko",
        .mod_game_id = "40winks",
        .save_type = recomp::SaveType::AllowAll,
        .thumbnail_bytes = {},
        .is_enabled = false,
        .decompression_routine = nullptr,
        .has_compressed_code = false,
        .entrypoint_address = (gpr)(int32_t)0x80000400,
        .entrypoint = recomp_entrypoint,
    };
    recomp::register_game(e);
    winks_register_overlays();
    recomp::check_all_stored_roms();
    if (!recomp::is_rom_valid(u8"40winks.n64.piko")) { fprintf(stderr, "ROM not valid\n"); return 1; }

    recomp::Configuration cfg{};
    recomp::Version::from_string("1.0.0", cfg.project_version);
    cfg.rsp_callbacks.get_rsp_microcode = get_ucode;
    cfg.renderer_callbacks.create_render_context = make_ctx;
    cfg.audio_callbacks = {q_samples, frames_rem, set_freq};
    cfg.input_callbacks.poll_input = poll;
    cfg.input_callbacks.get_input = get_in;
    cfg.input_callbacks.set_rumble = rumble;
    cfg.input_callbacks.get_connected_device_info = devinfo;
    cfg.gfx_callbacks = {create_gfx, create_window, update_gfx};
        cfg.error_handling_callbacks.message_box = msgbox;
    cfg.threads_callbacks.get_game_thread_name = tname;
    cfg.message_queue_control.requeue_timer = false;
    recomp::start_game(u8"40winks.n64.piko", "");
    recomp::start(cfg);
    return 0;
}
