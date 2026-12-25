// A Controller Pak in port 1: 40 Winks saves nowhere else. The runtime's own
// osPfs* functions answer "no pak"; these replace them (they are linked before
// librecomp's pak.cpp, which then is not pulled in).
//
// The pak lives in one file beside the game's other saves, <game id>.pak:
// a header, 16 note entries, then 123 pages of 256 bytes, as many as a real
// pak has free. Notes own whole pages through a list of page numbers. The
// file is not a real pak's image (.mpk).
//
// Only the game's controller thread calls these, one call at a time.
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>

#include "recomp.h"
#include "ultramodern/ultra64.h"
#include "ultramodern/ultramodern.hpp"

namespace {

enum : int { kOk = 0, kNoPack = 1, kInvalid = 5, kBadData = 6, kDataFull = 7, kDirFull = 8, kExist = 9 };
constexpr int kNotes = 16, kPages = 123, kPageSize = 256;

struct Note {
    uint32_t game_code;
    uint16_t company_code;
    uint8_t used;
    uint8_t written;            // PFS_WRITTEN: reading a note never written fails
    uint8_t name[16];
    uint8_t ext[4];
    uint32_t pages;
    uint8_t page[kPages + 1];   // which pages hold it, in order
};
struct Pak {
    char magic[8];
    Note notes[kNotes];
    uint8_t data[kPages][kPageSize];
};
constexpr char kMagic[8] = { '4', '0', 'W', 'P', 'A', 'K', '0', '1' };

Pak g_pak;
bool g_loaded = false;

std::string pak_path() {
    std::filesystem::path p = ultramodern::get_save_file_path();
    p.replace_extension(".pak");
    return p.string();
}

// Writes [offset, offset + size) of the image, or all of it when there is no
// good file yet.
void flush(size_t offset, size_t size) {
    const std::string path = pak_path();
    FILE* f = fopen(path.c_str(), "r+b");
    if (!f) {
        std::error_code ec;
        std::filesystem::create_directories(std::filesystem::path(path).parent_path(), ec);
        f = fopen(path.c_str(), "wb");
        offset = 0;
        size = sizeof(g_pak);
    }
    if (!f) {
        fprintf(stderr, "controller pak: cannot write %s\n", path.c_str());
        return;
    }
    fseek(f, (long)offset, SEEK_SET);
    const bool ok = fwrite(reinterpret_cast<const uint8_t*>(&g_pak) + offset, 1, size, f) == size;
    if (fclose(f) != 0 || !ok) fprintf(stderr, "controller pak: write failed (%s)\n", path.c_str());
}
void flush_note(int n) {
    flush(offsetof(Pak, notes) + sizeof(Note) * n, sizeof(Note));
}

void load() {
    if (g_loaded) return;
    g_loaded = true;
    FILE* f = fopen(pak_path().c_str(), "rb");
    bool ok = false;
    if (f) {
        ok = fread(&g_pak, 1, sizeof(g_pak), f) == sizeof(g_pak) && memcmp(g_pak.magic, kMagic, sizeof(kMagic)) == 0;
        for (const Note& n : g_pak.notes) {
            ok = ok && n.pages <= kPages;
            for (uint32_t i = 0; ok && n.used && i < n.pages; i++) ok = n.page[i] < kPages;
        }
        fclose(f);
        if (!ok) {
            // Kept for the player under another name instead of overwritten.
            const std::string path = pak_path();
            rename(path.c_str(), (path + ".bad").c_str());
            fprintf(stderr, "controller pak: %s is damaged, starting an empty one\n", path.c_str());
        }
    }
    if (!ok) {
        memset(&g_pak, 0, sizeof(g_pak));
        memcpy(g_pak.magic, kMagic, sizeof(kMagic));
    }
}

int free_pages() {
    int used = 0;
    for (const Note& n : g_pak.notes) if (n.used) used += n.pages;
    return kPages - used;
}

void read_bytes(uint8_t* rdram, gpr src, uint8_t* out, size_t size) {
    for (size_t i = 0; i < size; i++) out[i] = src ? MEM_BU(i, src) : 0;
}

int find(uint16_t company, uint32_t game, const uint8_t* name, const uint8_t* ext) {
    for (int i = 0; i < kNotes; i++) {
        const Note& n = g_pak.notes[i];
        if (n.used && n.game_code == game && n.company_code == company
            && memcmp(n.name, name, sizeof(n.name)) == 0 && memcmp(n.ext, ext, sizeof(n.ext)) == 0) return i;
    }
    return -1;
}

gpr stack_arg(uint8_t* rdram, recomp_context* ctx, int n) { return (gpr)(int32_t)MEM_W(n * 4, ctx->r29); }

// OSPfs: status 0x00, queue 0x04, channel 0x08.
bool pak_ready(uint8_t* rdram, gpr pfs) {
    load();
    return MEM_W(0x08, pfs) == 0 && (MEM_W(0x00, pfs) & 1) != 0;
}

void ret(recomp_context* ctx, int err, const char* what = __builtin_FUNCTION()) {
    #ifdef WINKS_TEST_WARP
    fprintf(stderr, "PAK %s -> %d\n", what, err);
#endif
    ctx->r2 = (gpr)(int32_t)err;
}

}   // namespace

extern "C" void osPfsInitPak_recomp(uint8_t* rdram, recomp_context* ctx) {
    const gpr queue = ctx->r4, pfs = ctx->r5;
    const int32_t channel = (int32_t)ctx->r6;
    load();
    MEM_W(0x00, pfs) = 0;
    MEM_W(0x04, pfs) = (int32_t)queue;
    MEM_W(0x08, pfs) = channel;
    if (channel != 0) return ret(ctx, kNoPack);
    MEM_W(0x00, pfs) = 1;   // PFS_INITIALIZED
    ret(ctx, kOk);
}

extern "C" void osPfsChecker_recomp(uint8_t* rdram, recomp_context* ctx) { ret(ctx, pak_ready(rdram, ctx->r4) ? kOk : kNoPack); }
extern "C" void osPfsRepairId_recomp(uint8_t* rdram, recomp_context* ctx) { ret(ctx, pak_ready(rdram, ctx->r4) ? kOk : kNoPack); }

extern "C" void osPfsFreeBlocks_recomp(uint8_t* rdram, recomp_context* ctx) {
    if (!pak_ready(rdram, ctx->r4)) return ret(ctx, kNoPack);
    MEM_W(0, ctx->r5) = free_pages() * kPageSize;
    ret(ctx, kOk);
}

extern "C" void osPfsNumFiles_recomp(uint8_t* rdram, recomp_context* ctx) {
    if (!pak_ready(rdram, ctx->r4)) return ret(ctx, kNoPack);
    MEM_W(0, ctx->r5) = kNotes;
    MEM_W(0, ctx->r6) = (int32_t)std::count_if(std::begin(g_pak.notes), std::end(g_pak.notes), [](const Note& n) { return n.used != 0; });
    ret(ctx, kOk);
}

// (pfs, company, game, name, ext, size, file_no)
extern "C" void osPfsAllocateFile_recomp(uint8_t* rdram, recomp_context* ctx) {
    if (!pak_ready(rdram, ctx->r4)) return ret(ctx, kNoPack);
    const uint16_t company = (uint16_t)ctx->r5;
    const uint32_t game = (uint32_t)ctx->r6;
    const int32_t size = (int32_t)stack_arg(rdram, ctx, 5);
    if (company == 0 || game == 0 || size <= 0) return ret(ctx, kInvalid);
    uint8_t name[16], ext[4];
    read_bytes(rdram, ctx->r7, name, sizeof(name));
    read_bytes(rdram, stack_arg(rdram, ctx, 4), ext, sizeof(ext));
    if (find(company, game, name, ext) >= 0) return ret(ctx, kExist);
    const int pages = (size + kPageSize - 1) / kPageSize;
    if (pages > free_pages()) return ret(ctx, kDataFull);
    int slot = 0;
    while (slot < kNotes && g_pak.notes[slot].used) slot++;
    if (slot == kNotes) return ret(ctx, kDirFull);
    bool taken[kPages] = {};
    for (const Note& n : g_pak.notes) if (n.used) for (uint32_t i = 0; i < n.pages; i++) taken[n.page[i]] = true;
    Note& n = g_pak.notes[slot];
    memset(&n, 0, sizeof(n));
    n.game_code = game;
    n.company_code = company;
    memcpy(n.name, name, sizeof(name));
    memcpy(n.ext, ext, sizeof(ext));
    for (int p = 0; p < kPages && (int)n.pages < pages; p++) if (!taken[p]) n.page[n.pages++] = (uint8_t)p;
    n.used = 1;
    flush_note(slot);
    MEM_W(0, stack_arg(rdram, ctx, 6)) = slot;
    ret(ctx, kOk);
}

// (pfs, company, game, name, ext, file_no)
extern "C" void osPfsFindFile_recomp(uint8_t* rdram, recomp_context* ctx) {
    if (!pak_ready(rdram, ctx->r4)) return ret(ctx, kNoPack);
    uint8_t name[16], ext[4];
    read_bytes(rdram, ctx->r7, name, sizeof(name));
    read_bytes(rdram, stack_arg(rdram, ctx, 4), ext, sizeof(ext));
    const int slot = find((uint16_t)ctx->r5, (uint32_t)ctx->r6, name, ext);
    MEM_W(0, stack_arg(rdram, ctx, 5)) = slot;
    ret(ctx, slot >= 0 ? kOk : kInvalid);
}

// (pfs, company, game, name, ext)
extern "C" void osPfsDeleteFile_recomp(uint8_t* rdram, recomp_context* ctx) {
    if (!pak_ready(rdram, ctx->r4)) return ret(ctx, kNoPack);
    uint8_t name[16], ext[4];
    read_bytes(rdram, ctx->r7, name, sizeof(name));
    read_bytes(rdram, stack_arg(rdram, ctx, 4), ext, sizeof(ext));
    const int slot = find((uint16_t)ctx->r5, (uint32_t)ctx->r6, name, ext);
    if (slot < 0) return ret(ctx, kInvalid);
    memset(&g_pak.notes[slot], 0, sizeof(Note));
    flush_note(slot);
    ret(ctx, kOk);
}

// (pfs, file_no, flag, offset, size, data)
extern "C" void osPfsReadWriteFile_recomp(uint8_t* rdram, recomp_context* ctx) {
    if (!pak_ready(rdram, ctx->r4)) return ret(ctx, kNoPack);
    const int32_t slot = (int32_t)ctx->r5, offset = (int32_t)ctx->r7, size = (int32_t)stack_arg(rdram, ctx, 4);
    const bool write = (ctx->r6 & 0xFF) == 1;
    const gpr data = stack_arg(rdram, ctx, 5);
    if (slot < 0 || slot >= kNotes || !g_pak.notes[slot].used || size <= 0 || (size & 31) != 0 || offset < 0 || (offset & 31) != 0)
        return ret(ctx, kInvalid);
    Note& n = g_pak.notes[slot];
    if ((uint32_t)offset + (uint32_t)size > n.pages * kPageSize) return ret(ctx, kInvalid);
    if (!write && !n.written) return ret(ctx, kBadData);
    for (int32_t done = 0; done < size;) {
        const uint32_t pos = offset + done, in_page = pos % kPageSize;
        const uint32_t count = std::min<uint32_t>(kPageSize - in_page, size - done);
        uint8_t* host = g_pak.data[n.page[pos / kPageSize]] + in_page;
        for (uint32_t i = 0; i < count; i++) {
            if (write) host[i] = MEM_BU(done + i, data);
            else MEM_B(done + i, data) = (int8_t)host[i];
        }
        if (write) flush(host - reinterpret_cast<uint8_t*>(&g_pak), count);
        done += count;
    }
    if (write && !n.written) {
        n.written = 1;
        flush_note(slot);
    }
    ret(ctx, kOk);
}

// OSPfsState: size 0x00, game code 0x04, company 0x08, ext 0x0A, name 0x0E.
extern "C" void osPfsFileState_recomp(uint8_t* rdram, recomp_context* ctx) {
    if (!pak_ready(rdram, ctx->r4)) return ret(ctx, kNoPack);
    const int32_t slot = (int32_t)ctx->r5;
    const gpr state = ctx->r6;
    if (slot < 0 || slot >= kNotes || !g_pak.notes[slot].used) return ret(ctx, kInvalid);
    const Note& n = g_pak.notes[slot];
    MEM_W(0x00, state) = (int32_t)(n.pages * kPageSize);
    MEM_W(0x04, state) = (int32_t)n.game_code;
    MEM_H(0x08, state) = (int16_t)n.company_code;
    for (int i = 0; i < 4; i++) MEM_B(0x0A + i, state) = (int8_t)n.ext[i];
    for (int i = 0; i < 16; i++) MEM_B(0x0E + i, state) = (int8_t)n.name[i];
    ret(ctx, kOk);
}
