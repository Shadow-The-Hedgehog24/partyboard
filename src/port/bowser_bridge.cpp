#include "port/bowser_bridge.h"

#include <atomic>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <thread>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
using SocketType = SOCKET;
constexpr SocketType kInvalidSocket = INVALID_SOCKET;
static void CloseSock(SocketType s) { closesocket(s); }
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <unistd.h>
using SocketType = int;
constexpr SocketType kInvalidSocket = -1;
static void CloseSock(SocketType s) { close(s); }
#endif

extern "C" {
#include "game/bowser_mode.h"
#include "game/bowser_telemetry.h"
#include "game/board/space.h"
}

namespace {

constexpr uint32_t kWorkVaddr   = 0x80300000u;
constexpr uint32_t kBtlVaddr    = 0x80301000u;
constexpr uint32_t kSpacesVaddr = 0x80310000u;
constexpr uint16_t kBasePort    = 28765;

std::atomic<bool> g_running{false};
SocketType g_listenSock = kInvalidSocket;
std::thread g_acceptThread;

std::mutex g_spaceMutex;
const BoardSpace* g_spacePtr = nullptr;
int g_spaceCount = 0;

inline void PutU16BE(uint8_t* p, uint16_t v) {
    p[0] = static_cast<uint8_t>(v >> 8);
    p[1] = static_cast<uint8_t>(v);
}

inline void PutS16BE(uint8_t* p, int16_t v) {
    PutU16BE(p, static_cast<uint16_t>(v));
}

inline void PutU32BE(uint8_t* p, uint32_t v) {
    p[0] = static_cast<uint8_t>(v >> 24);
    p[1] = static_cast<uint8_t>(v >> 16);
    p[2] = static_cast<uint8_t>(v >> 8);
    p[3] = static_cast<uint8_t>(v);
}

inline void PutF32BE(uint8_t* p, float f) {
    uint32_t u = 0;
    std::memcpy(&u, &f, sizeof(u));
    PutU32BE(p, u);
}

inline uint16_t GetU16BE(const uint8_t* p) {
    return static_cast<uint16_t>((static_cast<uint16_t>(p[0]) << 8) | p[1]);
}

inline int16_t GetS16BE(const uint8_t* p) {
    return static_cast<int16_t>(GetU16BE(p));
}

inline uint32_t GetU32BE(const uint8_t* p) {
    return (static_cast<uint32_t>(p[0]) << 24) |
           (static_cast<uint32_t>(p[1]) << 16) |
           (static_cast<uint32_t>(p[2]) << 8) |
           static_cast<uint32_t>(p[3]);
}

void SerializeWorkBE(uint8_t out[0xDC]) {
    std::memset(out, 0, 0xDC);
    const BowserModeWork w = bowserModeWork;

    std::memcpy(out + 0x00, w.magic, 8);
    PutU16BE(out + 0x08, w.version);
    out[0x0A] = w.active;
    out[0x0B] = w.phase;
    PutS16BE(out + 0x0C, w.space);
    PutS16BE(out + 0x0E, w.bp);
    out[0x10] = w.trap_charges;
    out[0x11] = w.vault_stars;
    out[0x12] = w.team_stars;
    out[0x13] = w.star_goal;
    for (int i = 0; i < BOWSER_TRAP_MAX; ++i) {
        PutS16BE(out + 0x14 + i * 2, w.trap_space[i]);
        out[0x1A + i] = w.trap_type[i];
    }
    out[0x1D] = w.dice_count;
    std::memcpy(out + 0x1E, w.dice, 3);
    out[0x21] = w.roll_left;
    out[0x22] = w.choice_count;
    out[0x23] = w.winner;
    for (int i = 0; i < BOWSER_CHOICE_MAX; ++i) {
        PutS16BE(out + 0x24 + i * 2, w.choice_space[i]);
    }
    PutU32BE(out + 0x2C, w.cmd_seq);
    PutU32BE(out + 0x30, w.cmd_ack);
    out[0x34] = w.cmd_type;
    out[0x35] = w.cmd_arg0;
    PutS16BE(out + 0x36, w.cmd_arg1);
    PutU32BE(out + 0x38, w.frame);
    for (int i = 0; i < BOWSER_HERO_MAX; ++i) {
        PutS16BE(out + 0x3C + i * 2, w.hero_space[i]);
        PutS16BE(out + 0x44 + i * 2, w.hero_coins[i]);
        out[0x4C + i] = static_cast<uint8_t>(w.hero_stars[i]);
        out[0x50 + i] = w.hero_char[i];
    }
    PutS16BE(out + 0x54, w.last_event);
    PutS16BE(out + 0x56, w.last_event_arg);
    PutU32BE(out + 0x58, w.event_seq);
    out[0x5C] = w.turn;
    out[0x5D] = w.max_turn;
    PutS16BE(out + 0x5E, w.star_space);

    int spCount = w.space_count;
    {
        std::lock_guard<std::mutex> lk(g_spaceMutex);
        if (g_spacePtr != nullptr && g_spaceCount > 0) {
            spCount = g_spaceCount;
        }
    }
    PutU32BE(out + 0x60, (spCount > 0) ? kSpacesVaddr : 0u);
    PutS16BE(out + 0x64, static_cast<int16_t>(spCount));
    PutU16BE(out + 0x66, (spCount > 0) ? 0x38u : 0u);

    out[0x68] = w.mg_cannon;
    out[0x69] = w.mg_pending;
    out[0x6A] = w.board;
    out[0x6B] = w.star_price;
    for (int i = 0; i < 8; ++i) {
        PutS16BE(out + 0x6C + i * 2, w.star_cand[i]);
    }
    out[0x7C] = w.cd_shuffle;
    out[0x7D] = w.cd_mg_pick;
    out[0x7E] = w.mg_next;
    out[0x7F] = w.peek;
    PutS16BE(out + 0x80, w.thwomp_space);
    out[0x82] = w.gift_hero;
    out[0x83] = w.rerolled;
    std::memcpy(out + 0x84, w.hero_items, 12);
    PutS16BE(out + 0x90, w.block_space);
    out[0x92] = w.round;
    out[0x93] = w.app_link;
    PutU32BE(out + 0x94, w.pad_seq);
    PutU16BE(out + 0x98, w.pad_btn);
    out[0x9A] = static_cast<uint8_t>(w.pad_stk_x);
    out[0x9B] = static_cast<uint8_t>(w.pad_stk_y);
    out[0x9C] = w.pad_trig_l;
    out[0x9D] = w.pad_trig_r;
    out[0x9E] = w.pad_live;
    out[0x9F] = w.wanted;
    PutU32BE(out + 0xA0, 0);
    out[0xA4] = w.pad_port;
    out[0xA5] = w.pad_inject;
    out[0xA6] = w.human_ports;
    out[0xA7] = w.inject_port;
    PutU16BE(out + 0xA8, w.mg_no);
    out[0xAA] = w.mg_style;
    std::memcpy(out + 0xAB, w.mg_info, 4);
    out[0xAF] = w.mg_plan_step;
    std::memcpy(out + 0xB0, w.mg_plan, 8);
    PutU16BE(out + 0xB8, w.mg_last[0]);
    PutU16BE(out + 0xBA, w.mg_last[1]);
    PutU32BE(out + 0xBC, w.app_beat);
    PutU32BE(out + 0xC0, w.dbg_heap_free);
    PutU32BE(out + 0xC4, w.dbg_heap_low);
    out[0xC8] = w.dbg_hero_shown;
    out[0xC9] = w.dbg_hero_drawn;
    out[0xCA] = w.dbg_pause;
    out[0xCB] = w.mg_penalty;
    out[0xCC] = w.dice4;
    out[0xCD] = w.pause_req;
    out[0xCE] = w.taunt_req;
    out[0xCF] = w.pad_synced;
    out[0xD0] = w.board_custom;
    out[0xD1] = w.sunk_island;
    out[0xD2] = w.sink_pending;
    out[0xD3] = w.ext;
    out[0xD4] = static_cast<uint8_t>(w.pad_sub_x);
    out[0xD5] = static_cast<uint8_t>(w.pad_sub_y);
    PutU16BE(out + 0xD6, w.mg_next_no);
    out[0xD8] = w.mg_pages;
    out[0xD9] = w.mg_filter;
    PutU16BE(out + 0xDA, w.mp7_ok);
}

void ApplyWorkWriteBE(uint32_t off, const uint8_t* data, uint32_t len) {
    if (off >= 0xDC || len == 0) {
        return;
    }
    if (off + len > 0xDC) {
        len = 0xDC - off;
    }

    uint8_t buf[0xDC];
    SerializeWorkBE(buf);
    std::memcpy(buf + off, data, len);

    auto touches = [off, len](uint32_t fOff, uint32_t fLen) {
        return (off < fOff + fLen) && (fOff < off + len);
    };

    // Write payload fields BEFORE sequence counters so main thread sees complete payloads
    if (touches(0x34, 1)) bowserModeWork.cmd_type = buf[0x34];
    if (touches(0x35, 1)) bowserModeWork.cmd_arg0 = buf[0x35];
    if (touches(0x36, 2)) bowserModeWork.cmd_arg1 = GetS16BE(buf + 0x36);
    if (touches(0x93, 1)) bowserModeWork.app_link = buf[0x93];
    if (touches(0x98, 2)) bowserModeWork.pad_btn = GetU16BE(buf + 0x98);
    if (touches(0x9A, 1)) bowserModeWork.pad_stk_x = static_cast<int8_t>(buf[0x9A]);
    if (touches(0x9B, 1)) bowserModeWork.pad_stk_y = static_cast<int8_t>(buf[0x9B]);
    if (touches(0x9C, 1)) bowserModeWork.pad_trig_l = buf[0x9C];
    if (touches(0x9D, 1)) bowserModeWork.pad_trig_r = buf[0x9D];
    if (touches(0xA4, 1)) bowserModeWork.pad_port = buf[0xA4];
    if (touches(0xA5, 1)) bowserModeWork.pad_inject = buf[0xA5];
    if (touches(0xBC, 4)) bowserModeWork.app_beat = GetU32BE(buf + 0xBC);
    if (touches(0xCD, 1)) bowserModeWork.pause_req = buf[0xCD];
    if (touches(0xCE, 1)) bowserModeWork.taunt_req = buf[0xCE];
    if (touches(0xCF, 1)) bowserModeWork.pad_synced = buf[0xCF];
    if (touches(0xD4, 1)) bowserModeWork.pad_sub_x = static_cast<int8_t>(buf[0xD4]);
    if (touches(0xD5, 1)) bowserModeWork.pad_sub_y = static_cast<int8_t>(buf[0xD5]);

    std::atomic_thread_fence(std::memory_order_release);
    if (touches(0x2C, 4)) bowserModeWork.cmd_seq = GetU32BE(buf + 0x2C);
    if (touches(0x94, 4)) bowserModeWork.pad_seq = GetU32BE(buf + 0x94);
}

void SerializeTelemetryBE(uint8_t out[BTL_SIZE]) {
    std::memset(out, 0, BTL_SIZE);
    const BowserLiveTelemetry t = bowserLiveTelemetry;

    std::memcpy(out + 0x000, t.magic, 4);
    PutU16BE(out + 0x004, t.version);
    PutU16BE(out + 0x006, t.size);
    PutU32BE(out + 0x008, t.frame);
    PutU16BE(out + 0x00C, t.overlay_id);
    out[0x00E] = t.game_mode;
    out[0x00F] = t.active_player;
    out[0x010] = t.board_id;
    out[0x011] = t.board_custom;
    PutU16BE(out + 0x012, t.mg_no);
    for (int i = 0; i < 3; ++i) {
        PutF32BE(out + 0x014 + i * 4, t.cam_pos[i]);
        PutF32BE(out + 0x020 + i * 4, t.cam_target[i]);
    }
    PutF32BE(out + 0x02C, t.cam_fov);

    for (int i = 0; i < 3; ++i) {
        PutF32BE(out + 0x030 + i * 4, t.star_pos[i]);
    }
    PutS16BE(out + 0x03C, t.star_space);
    out[0x03E] = t.star_visible;

    for (int i = 0; i < 3; ++i) {
        PutF32BE(out + 0x040 + i * 4, t.bowser_pos[i]);
        PutF32BE(out + 0x050 + i * 4, t.bowser_target[i]);
        PutF32BE(out + 0x060 + i * 4, t.bowser_aim[i]);
    }
    PutF32BE(out + 0x04C, t.bowser_yaw);
    out[0x05C] = t.bowser_action;
    out[0x05D] = t.bowser_dice_val;
    out[0x05E] = t.bowser_steps_left;
    out[0x05F] = t.bowser_flags;
    PutU32BE(out + 0x06C, t.bowser_anim_frame);

    for (int p = 0; p < 4; ++p) {
        uint8_t* dst = out + 0x070 + p * 0x30;
        const BtlPlayer& pl = t.players[p];
        for (int i = 0; i < 3; ++i) {
            PutF32BE(dst + i * 4, pl.pos[i]);
        }
        PutF32BE(dst + 0x0C, pl.yaw);
        PutF32BE(dst + 0x10, pl.vel_y);
        PutF32BE(dst + 0x14, pl.ground_y);
        dst[0x18] = pl.char_id;
        dst[0x19] = pl.action;
        dst[0x1A] = pl.dice_val;
        dst[0x1B] = pl.spaces_left;
        PutS16BE(dst + 0x1C, pl.space_curr);
        PutS16BE(dst + 0x1E, pl.space_next);
        dst[0x20] = pl.flags;
        dst[0x21] = pl.dice_count;
        PutU16BE(dst + 0x22, pl.anim_frame);
        PutF32BE(dst + 0x24, pl.scale);
    }

    for (int i = 0; i < 3; ++i) {
        PutF32BE(out + 0x130 + i * 4, t.mg_arena_center[i]);
    }
    PutF32BE(out + 0x13C, t.mg_arena_radius);

    for (int h = 0; h < BTL_HOTSPOT_MAX; ++h) {
        uint8_t* dst = out + 0x140 + h * 0x10;
        const BtlHotspot& hs = t.hotspots[h];
        PutS16BE(dst + 0x00, hs.id);
        dst[0x02] = hs.kind;
        dst[0x03] = hs.flags;
        for (int i = 0; i < 3; ++i) {
            PutF32BE(dst + 0x04 + i * 4, hs.pos[i]);
        }
    }
}

void SerializeSpaceBE(uint8_t out[0x38], const BoardSpace& s) {
    std::memset(out, 0, 0x38);
    PutF32BE(out + 0x00, s.pos.x);
    PutF32BE(out + 0x04, s.pos.y);
    PutF32BE(out + 0x08, s.pos.z);
    PutU32BE(out + 0x0C, s.flag);
    PutF32BE(out + 0x10, s.scale.x);
    PutF32BE(out + 0x14, s.scale.y);
    PutF32BE(out + 0x18, s.scale.z);
    PutF32BE(out + 0x1C, s.rot.x);
    PutF32BE(out + 0x20, s.rot.y);
    PutF32BE(out + 0x24, s.rot.z);
    PutU16BE(out + 0x28, s.type);
    PutU16BE(out + 0x2A, s.link_cnt);
    for (int i = 0; i < 5; ++i) {
        PutU16BE(out + 0x2C + i * 2, s.link[i]);
    }
}

void FillVirtualRead(uint32_t addr, uint8_t* dst, uint32_t len) {
    std::memset(dst, 0, len);

    auto copyRange = [&](uint32_t regAddr, const uint8_t* regData, uint32_t regLen) {
        const uint64_t a0 = addr;
        const uint64_t a1 = static_cast<uint64_t>(addr) + len;
        const uint64_t r0 = regAddr;
        const uint64_t r1 = static_cast<uint64_t>(regAddr) + regLen;
        const uint64_t lo = (a0 > r0) ? a0 : r0;
        const uint64_t hi = (a1 < r1) ? a1 : r1;
        if (lo < hi) {
            std::memcpy(dst + (lo - a0), regData + (lo - r0), static_cast<size_t>(hi - lo));
        }
    };

    {
        extern "C" uint8_t* g_ppcArenaBase;
        if (g_ppcArenaBase != nullptr) {
            copyRange(0x80000000u, g_ppcArenaBase, 0x14000000u);
        }
    }

    if (addr < kWorkVaddr + 0xDC && static_cast<uint64_t>(addr) + len > kWorkVaddr) {
        uint8_t workBuf[0xDC];
        SerializeWorkBE(workBuf);
        copyRange(kWorkVaddr, workBuf, 0xDC);
    }

    if (addr < kBtlVaddr + BTL_SIZE && static_cast<uint64_t>(addr) + len > kBtlVaddr) {
        uint8_t btlBuf[BTL_SIZE];
        SerializeTelemetryBE(btlBuf);
        copyRange(kBtlVaddr, btlBuf, BTL_SIZE);
    }

    {
        std::lock_guard<std::mutex> lk(g_spaceMutex);
        if (g_spacePtr != nullptr && g_spaceCount > 0) {
            const uint32_t totalBytes = static_cast<uint32_t>(g_spaceCount) * 0x38u;
            if (addr < kSpacesVaddr + totalBytes && static_cast<uint64_t>(addr) + len > kSpacesVaddr) {
                std::vector<uint8_t> spBuf(totalBytes);
                for (int i = 0; i < g_spaceCount; ++i) {
                    SerializeSpaceBE(spBuf.data() + i * 0x38, g_spacePtr[i]);
                }
                copyRange(kSpacesVaddr, spBuf.data(), totalBytes);
            }
        }
    }
}

bool RecvAll(SocketType s, uint8_t* buf, size_t n) {
    size_t got = 0;
    while (got < n) {
        const int r = recv(s, reinterpret_cast<char*>(buf + got), static_cast<int>(n - got), 0);
        if (r <= 0) {
            return false;
        }
        got += static_cast<size_t>(r);
    }
    return true;
}

bool SendAll(SocketType s, const uint8_t* buf, size_t n) {
    size_t sent = 0;
    while (sent < n) {
        int flags = 0;
#ifdef MSG_NOSIGNAL
        flags = MSG_NOSIGNAL;
#endif
        const int r = send(s, reinterpret_cast<const char*>(buf + sent), static_cast<int>(n - sent), flags);
        if (r <= 0) {
            return false;
        }
        sent += static_cast<size_t>(r);
    }
    return true;
}

void HandleClient(SocketType client) {
    int one = 1;
    setsockopt(client, IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<const char*>(&one), sizeof(one));

    std::vector<uint8_t> scratch;
    while (g_running.load(std::memory_order_relaxed)) {
        uint8_t hdr[12];
        if (!RecvAll(client, hdr, 4)) {
            break;
        }
        if (std::memcmp(hdr, "PBMB", 4) != 0) {
            break;
        }
        uint8_t op = 0;
        if (!RecvAll(client, &op, 1)) {
            break;
        }
        if (op == 'P') {
            uint8_t resp[20];
            std::memcpy(resp, "PBMB", 4);
            PutU32BE(resp + 4, 1);
            PutU32BE(resp + 8, kWorkVaddr);
            PutU32BE(resp + 12, kBtlVaddr);
            PutU32BE(resp + 16, kSpacesVaddr);
            if (!SendAll(client, resp, sizeof(resp))) {
                break;
            }
        } else if (op == 'R') {
            uint8_t args[8];
            if (!RecvAll(client, args, 8)) {
                break;
            }
            const uint32_t addr = GetU32BE(args);
            const uint32_t len = GetU32BE(args + 4);
            if (len > 4 * 1024 * 1024) {
                break;
            }
            scratch.resize(4 + len);
            PutU32BE(scratch.data(), len);
            if (len > 0) {
                FillVirtualRead(addr, scratch.data() + 4, len);
            }
            if (!SendAll(client, scratch.data(), scratch.size())) {
                break;
            }
        } else if (op == 'W') {
            uint8_t args[8];
            if (!RecvAll(client, args, 8)) {
                break;
            }
            const uint32_t addr = GetU32BE(args);
            const uint32_t len = GetU32BE(args + 4);
            if (len > 65536) {
                break;
            }
            scratch.resize(len);
            if (len > 0 && !RecvAll(client, scratch.data(), len)) {
                break;
            }
            if (addr >= kWorkVaddr && addr < kWorkVaddr + 0xDC) {
                ApplyWorkWriteBE(addr - kWorkVaddr, scratch.data(), len);
            }
            const uint8_t ok = 1;
            if (!SendAll(client, &ok, 1)) {
                break;
            }
        } else {
            break;
        }
    }
    CloseSock(client);
}

void AcceptLoop() {
    while (g_running.load(std::memory_order_relaxed)) {
        sockaddr_in cliAddr{};
#ifdef _WIN32
        int cliLen = sizeof(cliAddr);
#else
        socklen_t cliLen = sizeof(cliAddr);
#endif
        SocketType client = accept(g_listenSock, reinterpret_cast<sockaddr*>(&cliAddr), &cliLen);
        if (client == kInvalidSocket) {
            if (!g_running.load()) {
                break;
            }
            continue;
        }
        std::thread(&HandleClient, client).detach();
    }
}

} // namespace

extern "C" void BowserBridgeSetSpaceTable(const void* spaces, int count, int stride) {
    (void)stride;
    std::lock_guard<std::mutex> lk(g_spaceMutex);
    g_spacePtr = static_cast<const BoardSpace*>(spaces);
    g_spaceCount = (spaces != nullptr && count > 0) ? count : 0;
}

extern "C" void BowserBridgeStart(void) {
    if (g_running.exchange(true)) {
        return;
    }
#ifdef _WIN32
    WSADATA wsa{};
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        g_running.store(false);
        return;
    }
#endif
    SocketType s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == kInvalidSocket) {
        g_running.store(false);
        return;
    }
    int one = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&one), sizeof(one));

    bool bound = false;
    for (uint16_t port = kBasePort; port < kBasePort + 10; ++port) {
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        addr.sin_port = htons(port);
        if (bind(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == 0 && listen(s, 8) == 0) {
            bound = true;
            break;
        }
    }
    if (!bound) {
        CloseSock(s);
        g_running.store(false);
        return;
    }
    g_listenSock = s;
    g_acceptThread = std::thread(&AcceptLoop);
}

extern "C" void BowserBridgeStop(void) {
    if (!g_running.exchange(false)) {
        return;
    }
    if (g_listenSock != kInvalidSocket) {
        CloseSock(g_listenSock);
        g_listenSock = kInvalidSocket;
    }
    if (g_acceptThread.joinable()) {
        g_acceptThread.join();
    }
#ifdef _WIN32
    WSACleanup();
#endif
}
