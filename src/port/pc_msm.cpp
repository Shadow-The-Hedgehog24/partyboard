#include <SDL3/SDL_audio.h>
#include <SDL3/SDL_timer.h>
#include <port/settings.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <vector>

extern "C" {
#include "dolphin.h"
#include "game/msm.h"
#include "msm/msmsys.h"
}

namespace {

constexpr int kOutRate = 32000;
constexpr int kMaxStreams = 6;
constexpr int kMaxVoices = 48;
constexpr int kMaxMusSlots = 4;

inline uint16_t U16BE(const uint8_t* p) {
    return static_cast<uint16_t>((static_cast<uint16_t>(p[0]) << 8) | p[1]);
}
inline int16_t S16BE(const uint8_t* p) {
    return static_cast<int16_t>(U16BE(p));
}
inline uint32_t U32BE(const uint8_t* p) {
    return (static_cast<uint32_t>(p[0]) << 24) |
           (static_cast<uint32_t>(p[1]) << 16) |
           (static_cast<uint32_t>(p[2]) << 8) |
           static_cast<uint32_t>(p[3]);
}
inline int32_t S32BE(const uint8_t* p) {
    return static_cast<int32_t>(U32BE(p));
}

inline int16_t Clamp16(int32_t v) {
    if (v < -32768) return -32768;
    if (v > 32767) return 32767;
    return static_cast<int16_t>(v);
}

struct DecodedSample {
    std::vector<int16_t> pcm;
    uint32_t sampleRate = 32000;
    uint8_t rootKey = 60;
    int8_t cents = 0;
    uint32_t loopStart = 0;
    uint32_t loopLen = 0;
};

struct ResolvedFx {
    uint16_t smpId = 0xFFFF;
    uint8_t volume = 127;
    uint8_t panning = 64;
    uint8_t key = 60;
    int8_t transpose = 0;
};

struct ParsedGroup {
    uint16_t gid = 0;
    uint16_t type = 0;
    int32_t dataOfs = -1;
    int32_t sampOfs = -1;
    std::unordered_map<uint16_t, ResolvedFx> fxMap;
    std::unordered_map<uint16_t, std::shared_ptr<DecodedSample>> samples;
};

struct PdtStreamDef {
    bool valid = false;
    uint8_t flag = 0;
    uint8_t vol = 127;
    uint8_t pan = 64;
    uint16_t frq = 32000;
    uint32_t loopOfsEnd = 0;
    uint32_t loopOfsStart = 0;
    struct Chan {
        int32_t sampleOfs = 0;
        int16_t coef[16]{};
    } ch[2];
};

struct ActiveStream {
    bool active = false;
    bool paused = false;
    int streamId = -1;
    PdtStreamDef def;
    uint8_t vol = 127;
    uint8_t pan = 64;
    float fadeGain = 1.0f;
    float fadeStepPerSample = 0.0f;

    // Buffered DVD read window per channel (64 KB chunks)
    struct ChanState {
        uint32_t bytePos = 0; // relative to channel sampleOfs (frame-aligned 8-byte frames)
        int32_t yn1 = 0;
        int32_t yn2 = 0;
        int32_t loopYn1 = 0;
        int32_t loopYn2 = 0;
        bool loopHistCaptured = false;
        int16_t framePcm[14]{};
        int frameIdx = 14;
        std::vector<uint8_t> cache;
        uint32_t cacheBase = 0;
        uint32_t cacheLen = 0;
    } cs[2];
    double resamplePos = 0.0;
    int16_t curL = 0, curR = 0;
    int16_t nxtL = 0, nxtR = 0;
    bool primed = false;
};

struct ActiveVoice {
    bool active = false;
    bool paused = false;
    int handle = 0;
    int seId = -1;
    uint16_t gid = 0;
    std::shared_ptr<DecodedSample> sample;
    double pos = 0.0;
    double step = 1.0;
    float vol = 1.0f;
    float pan = 0.5f; // 0.0 left .. 1.0 right
    float fadeGain = 1.0f;
    float fadeStepPerSample = 0.0f;
};

struct ActiveMus {
    bool active = false;
    bool paused = false;
    int musId = -1;
    uint8_t vol = 127;
    uint64_t endTickMs = 0; // 0 = looping
};

class PcMsmEngine {
public:
    std::mutex mtx;
    bool initialized = false;
    s32 msmEntryNum = -1;
    s32 pdtEntryNum = -1;

    MSM_HEADER hdr{};
    MSM_INFO info{};
    std::vector<MSM_GRP_INFO> grpInfos;
    std::vector<MSM_SE> seTable;
    std::vector<MSM_MUS> musTable;
    std::vector<uint8_t> grpSetRaw;

    // Active loaded groups (indexed by grpInfo slot index 0..grpInfos.size()-1)
    std::unordered_map<int, std::shared_ptr<ParsedGroup>> loadedGroups;
    std::vector<int> loadOrder;

    std::vector<PdtStreamDef> pdtStreams;

    std::array<ActiveStream, kMaxStreams> streams{};
    std::array<ActiveVoice, kMaxVoices> voices{};
    std::array<ActiveMus, kMaxMusSlots> musSlots{};
    int nextSeHandle = 1;
    int seMasterVol = 127;
    int streamMasterVol = 127;
    int musMasterVol = 127;
    int outputMode = 1;

    Vec listenerPos{0.0f, 0.0f, 0.0f};
    float listenerDist = 2000.0f;
    bool hasListener = false;

    SDL_AudioStream* audioStream = nullptr;
    uint64_t lastWallAdvanceMs = 0;

    bool ReadDvdAt(s32 entryNum, void* dst, s32 len, s32 ofs) {
        if (entryNum < 0 || len <= 0) {
            return false;
        }
        DVDFileInfo fi{};
        if (!DVDFastOpen(entryNum, &fi)) {
            return false;
        }
        const s32 alignedOfs = ofs & ~31;
        const s32 delta = ofs - alignedOfs;
        const s32 alignedLen = (delta + len + 31) & ~31;
        std::vector<uint8_t> tmp(static_cast<size_t>(alignedLen));
        const s32 rd = DVDReadPrio(&fi, tmp.data(), alignedLen, alignedOfs, 2);
        DVDClose(&fi);
        if (rd < delta + len) {
            return false;
        }
        std::memcpy(dst, tmp.data() + delta, static_cast<size_t>(len));
        return true;
    }

    static std::shared_ptr<DecodedSample> DecodeMsmSample(
        const uint8_t* sdirBase, const uint8_t* sdirEntry,
        const uint8_t* sampBuf, size_t sampBufSize) {
        const uint32_t byteOfs = U32BE(sdirEntry + 4);
        const uint32_t infoWord = U32BE(sdirEntry + 12);
        const uint32_t lenWord = U32BE(sdirEntry + 16);
        const uint32_t loopStart = U32BE(sdirEntry + 20);
        const uint32_t loopLen = U32BE(sdirEntry + 24);
        const uint32_t extraOfs = U32BE(sdirEntry + 28);

        const uint32_t numSamples = lenWord & 0xFFFFFFu;
        const uint8_t compType = static_cast<uint8_t>(lenWord >> 24);
        if (numSamples == 0 || byteOfs >= sampBufSize) {
            return nullptr;
        }

        auto out = std::make_shared<DecodedSample>();
        out->rootKey = static_cast<uint8_t>((infoWord >> 24) & 0xFF);
        out->cents = static_cast<int8_t>((infoWord >> 16) & 0xFF);
        out->sampleRate = infoWord & 0xFFFFu;
        if (out->sampleRate < 2000 || out->sampleRate > 96000) {
            out->sampleRate = 32000;
        }
        out->loopStart = loopStart;
        out->loopLen = (loopStart + loopLen <= numSamples) ? loopLen : 0;
        out->pcm.resize(numSamples, 0);

        if (compType == 0 || compType == 1 || compType == 4 || compType == 5) {
            if (extraOfs == 0) {
                return nullptr;
            }
            const uint8_t* adpcm = sdirBase + extraOfs;
            int16_t coef[16];
            for (int i = 0; i < 16; ++i) {
                coef[i] = S16BE(adpcm + i * 2);
            }
            int32_t yn1 = S16BE(adpcm + 36);
            int32_t yn2 = S16BE(adpcm + 38);
            const uint32_t numFrames = (numSamples + 13) / 14;
            uint32_t outIdx = 0;
            for (uint32_t f = 0; f < numFrames; ++f) {
                const size_t fOfs = byteOfs + static_cast<size_t>(f) * 8;
                if (fOfs + 8 > sampBufSize) {
                    break;
                }
                const uint8_t hdrByte = sampBuf[fOfs];
                const int pred = (hdrByte >> 4) & 7;
                const int scale = hdrByte & 0xF;
                const int32_t c1 = coef[pred * 2];
                const int32_t c2 = coef[pred * 2 + 1];
                for (int s = 0; s < 14 && outIdx < numSamples; ++s) {
                    const uint8_t b = sampBuf[fOfs + 1 + (s >> 1)];
                    int32_t nib = (s & 1) ? (b & 0xF) : ((b >> 4) & 0xF);
                    if (nib >= 8) nib -= 16;
                    const int32_t p = (c1 * yn1 + c2 * yn2 + 1024) >> 11;
                    const int16_t yn = Clamp16(p + (nib << scale));
                    yn2 = yn1;
                    yn1 = yn;
                    out->pcm[outIdx++] = yn;
                }
            }
        } else if (compType == 2 || compType == 6) {
            for (uint32_t i = 0; i < numSamples && byteOfs + i * 2 + 2 <= sampBufSize; ++i) {
                out->pcm[i] = S16BE(sampBuf + byteOfs + i * 2);
            }
        } else {
            for (uint32_t i = 0; i < numSamples && byteOfs + i < sampBufSize; ++i) {
                out->pcm[i] = static_cast<int16_t>(static_cast<int8_t>(sampBuf[byteOfs + i]) * 256);
            }
        }
        return out;
    }

    std::shared_ptr<ParsedGroup> LoadGroupSlot(int grpIdx) {
        if (grpIdx < 0 || grpIdx >= static_cast<int>(grpInfos.size())) {
            return nullptr;
        }
        const MSM_GRP_INFO& gi = grpInfos[grpIdx];
        if (gi.dataSize <= 0) {
            return nullptr;
        }
        auto it = loadedGroups.find(grpIdx);
        if (it != loadedGroups.end() && it->second &&
            it->second->dataOfs == gi.dataOfs && it->second->sampOfs == gi.sampOfs &&
            it->second->gid == gi.gid) {
            return it->second;
        }

        std::vector<uint8_t> g(static_cast<size_t>(gi.dataSize));
        if (!ReadDvdAt(msmEntryNum, g.data(), gi.dataSize, hdr.grpDataOfs + gi.dataOfs)) {
            return nullptr;
        }
        const int32_t sampBytes = std::abs(gi.sampSize);
        std::vector<uint8_t> samp(static_cast<size_t>(std::max(0, sampBytes)));
        if (sampBytes > 0) {
            if (!ReadDvdAt(msmEntryNum, samp.data(), sampBytes, hdr.sampOfs + gi.sampOfs)) {
                return nullptr;
            }
        }

        if (g.size() < 16) {
            return nullptr;
        }
        const int32_t poolOfs = S32BE(g.data() + 0);
        const int32_t projOfs = S32BE(g.data() + 4);
        const int32_t sdirOfs = S32BE(g.data() + 8);
        const int32_t totOfs  = S32BE(g.data() + 12);
        if (poolOfs <= 0 || poolOfs > projOfs || projOfs > sdirOfs ||
            sdirOfs > totOfs || static_cast<size_t>(totOfs) > g.size()) {
            return nullptr;
        }

        auto pg = std::make_shared<ParsedGroup>();
        pg->gid = gi.gid ? gi.gid : U16BE(g.data() + projOfs + 4);
        pg->type = U16BE(g.data() + projOfs + 6);
        pg->dataOfs = gi.dataOfs;
        pg->sampOfs = gi.sampOfs;

        // Parse pool objects: mac (0), tab (1), key (2), lay (3)
        std::unordered_map<uint16_t, std::pair<size_t, size_t>> macPool, keyPool, layPool;
        for (int k = 0; k < 4; ++k) {
            uint32_t rel = U32BE(g.data() + poolOfs + k * 4);
            if (!rel) continue;
            size_t o = static_cast<size_t>(poolOfs) + rel;
            while (o + 8 <= static_cast<size_t>(projOfs)) {
                const uint32_t sz = U32BE(g.data() + o);
                if (sz == 0 || sz == 0xFFFFFFFFu || o + sz > static_cast<size_t>(projOfs)) {
                    break;
                }
                const uint16_t id = U16BE(g.data() + o + 4);
                if (k == 0) macPool.emplace(id, std::make_pair(o, static_cast<size_t>(sz)));
                else if (k == 2) keyPool.emplace(id, std::make_pair(o, static_cast<size_t>(sz)));
                else if (k == 3) layPool.emplace(id, std::make_pair(o, static_cast<size_t>(sz)));
                o += sz;
            }
        }

        // Parse sample directory
        size_t so = static_cast<size_t>(sdirOfs);
        while (so + 4 <= g.size() && U32BE(g.data() + so) != 0xFFFFFFFFu) {
            if (so + 32 > g.size()) break;
            const uint16_t sid = U16BE(g.data() + so);
            if (pg->samples.find(sid) == pg->samples.end()) {
                auto dec = DecodeMsmSample(g.data() + sdirOfs, g.data() + so, samp.data(), samp.size());
                if (dec) {
                    pg->samples.emplace(sid, std::move(dec));
                }
            }
            so += 32;
        }

        // Helper to resolve macro/keymap/layer -> sample ID + transpose
        auto resolveObj = [&](uint16_t rootId, uint8_t trigKey, int8_t& outTranspose) -> uint16_t {
            struct Item { uint16_t id; uint8_t key; int8_t tr; int depth; };
            std::vector<Item> stack = {{rootId, trigKey, 0, 0}};
            while (!stack.empty()) {
                Item cur = stack.back();
                stack.pop_back();
                if (cur.depth > 16) continue;

                if (cur.id & 0x8000) {
                    auto lit = layPool.find(cur.id);
                    if (lit == layPool.end()) continue;
                    const size_t lo = lit->second.first;
                    const size_t lsz = lit->second.second;
                    if (lo + 12 > g.size()) continue;
                    const uint32_t num = U32BE(g.data() + lo + 8);
                    for (uint32_t e = 0; e < num && 12 + 12 * (e + 1) <= lsz; ++e) {
                        const uint8_t* ent = g.data() + lo + 12 + 12 * e;
                        const uint16_t cid = U16BE(ent);
                        const uint8_t kLo = ent[2];
                        const uint8_t kHi = ent[3];
                        const int8_t tr = static_cast<int8_t>(ent[4]);
                        if (cur.key >= kLo && cur.key <= kHi) {
                            stack.push_back({cid, cur.key, static_cast<int8_t>(cur.tr + tr), cur.depth + 1});
                            break;
                        }
                    }
                } else if (cur.id & 0x4000) {
                    auto kit = keyPool.find(cur.id);
                    if (kit == keyPool.end()) continue;
                    const size_t ko = kit->second.first;
                    const size_t ksz = kit->second.second;
                    const uint8_t k = cur.key & 0x7F;
                    if (8 + 8 * (k + 1) <= ksz) {
                        const uint8_t* ent = g.data() + ko + 8 + 8 * k;
                        const uint16_t cid = U16BE(ent);
                        const int8_t tr = static_cast<int8_t>(ent[2]);
                        if (cid != 0xFFFF) {
                            stack.push_back({cid, cur.key, static_cast<int8_t>(cur.tr + tr), cur.depth + 1});
                        }
                    }
                } else {
                    auto mit = macPool.find(cur.id);
                    if (mit == macPool.end()) continue;
                    const size_t mo = mit->second.first;
                    const size_t msz = mit->second.second;
                    for (size_t c = 8; c + 8 <= msz; c += 8) {
                        const uint8_t* step = g.data() + mo + c;
                        const uint8_t op = step[3] & 0x7F;
                        if (op == 0x10) { // StartSample
                            outTranspose = cur.tr;
                            return U16BE(step + 1);
                        } else if (op == 0x06 || op == 0x08 || op == 0x25 ||
                                   op == 0x02 || op == 0x03 || op == 0x13) {
                            const uint16_t nextMac = U16BE(step);
                            stack.push_back({nextMac, cur.key, cur.tr, cur.depth + 1});
                        }
                    }
                }
            }
            return 0xFFFF;
        };

        if (pg->type == 1 && static_cast<size_t>(projOfs) + 32 <= g.size()) {
            const uint32_t xo = U32BE(g.data() + projOfs + 28);
            const size_t fxBase = static_cast<size_t>(projOfs) + xo;
            if (fxBase + 4 <= g.size()) {
                const uint16_t numFx = U16BE(g.data() + fxBase);
                for (uint16_t k = 0; k < numFx && fxBase + 4 + 10 * (k + 1) <= g.size(); ++k) {
                    const uint8_t* f = g.data() + fxBase + 4 + 10 * k;
                    ResolvedFx rfx{};
                    const uint16_t fxId = U16BE(f + 0);
                    const uint16_t macId = U16BE(f + 2);
                    rfx.volume = f[6];
                    rfx.panning = f[7];
                    rfx.key = f[8];
                    rfx.smpId = resolveObj(macId, rfx.key, rfx.transpose);
                    if (rfx.smpId != 0xFFFF) {
                        pg->fxMap.emplace(fxId, rfx);
                    }
                }
            }
        }

        loadedGroups[grpIdx] = pg;
        loadOrder.erase(std::remove(loadOrder.begin(), loadOrder.end(), grpIdx), loadOrder.end());
        loadOrder.push_back(grpIdx);
        return pg;
    }

    bool Init(const char* msmPath, const char* pdtPath) {
        std::lock_guard<std::mutex> lk(mtx);
        if (initialized) {
            return true;
        }
        msmEntryNum = DVDConvertPathToEntrynum(const_cast<char*>(msmPath));
        pdtEntryNum = DVDConvertPathToEntrynum(const_cast<char*>(pdtPath));
        if (msmEntryNum < 0) {
            return false;
        }

        uint8_t rawHdr[0x60];
        if (!ReadDvdAt(msmEntryNum, rawHdr, sizeof(rawHdr), 0)) {
            return false;
        }
        hdr.magic = S32BE(rawHdr + 0x00);
        hdr.version = S32BE(rawHdr + 0x04);
        hdr.endOfs = S32BE(rawHdr + 0x08);
        hdr.endSize = S32BE(rawHdr + 0x0C);
        hdr.infoOfs = S32BE(rawHdr + 0x10);
        hdr.infoSize = U32BE(rawHdr + 0x14);
        hdr.auxParamOfs = S32BE(rawHdr + 0x18);
        hdr.auxParamSize = U32BE(rawHdr + 0x1C);
        hdr.grpInfoOfs = S32BE(rawHdr + 0x20);
        hdr.grpInfoSize = S32BE(rawHdr + 0x24);
        hdr.musOfs = S32BE(rawHdr + 0x28);
        hdr.musSize = S32BE(rawHdr + 0x2C);
        hdr.seOfs = S32BE(rawHdr + 0x30);
        hdr.seSize = S32BE(rawHdr + 0x34);
        hdr.grpDataOfs = S32BE(rawHdr + 0x38);
        hdr.grpDataSize = S32BE(rawHdr + 0x3C);
        hdr.sampOfs = S32BE(rawHdr + 0x40);
        hdr.sampSize = S32BE(rawHdr + 0x44);
        hdr.dummyMusOfs = S32BE(rawHdr + 0x48);
        hdr.dummyMusSize = S32BE(rawHdr + 0x4C);
        hdr.grpSetOfs = S32BE(rawHdr + 0x50);
        hdr.grpSetSize = S32BE(rawHdr + 0x54);

        if (hdr.infoSize >= 48) {
            std::vector<uint8_t> ib(hdr.infoSize);
            if (ReadDvdAt(msmEntryNum, ib.data(), static_cast<s32>(hdr.infoSize), hdr.infoOfs)) {
                info.grpMax = static_cast<s8>(ib[3]);
                info.musMax = S16BE(ib.data() + 4);
                info.seMax = S16BE(ib.data() + 6);
                info.baseGrpNum = static_cast<s8>(ib[40]);
                for (int i = 0; i < 23 && 41 + i < static_cast<int>(ib.size()); ++i) {
                    info.baseGrp[i] = static_cast<s8>(ib[41 + i]);
                }
            }
        }

        if (hdr.grpInfoSize > 0) {
            const int nGrp = hdr.grpInfoSize / 32;
            std::vector<uint8_t> gb(static_cast<size_t>(hdr.grpInfoSize));
            if (ReadDvdAt(msmEntryNum, gb.data(), hdr.grpInfoSize, hdr.grpInfoOfs)) {
                grpInfos.resize(nGrp);
                for (int i = 0; i < nGrp; ++i) {
                    const uint8_t* p = gb.data() + i * 32;
                    grpInfos[i].gid = U16BE(p + 0);
                    grpInfos[i].stackNo = static_cast<s8>(p[2]);
                    grpInfos[i].subGrpId = static_cast<s8>(p[3]);
                    grpInfos[i].dataOfs = S32BE(p + 4);
                    grpInfos[i].dataSize = S32BE(p + 8);
                    grpInfos[i].sampOfs = S32BE(p + 12);
                    grpInfos[i].sampSize = S32BE(p + 16);
                    std::memcpy(grpInfos[i].pad, p + 20, 12);
                }
            }
        }

        if (hdr.seSize > 0) {
            const int nSe = hdr.seSize / 16;
            std::vector<uint8_t> sb(static_cast<size_t>(hdr.seSize));
            if (ReadDvdAt(msmEntryNum, sb.data(), hdr.seSize, hdr.seOfs)) {
                seTable.resize(std::max(nSe, 2500));
                for (int i = 0; i < nSe; ++i) {
                    const uint8_t* p = sb.data() + i * 16;
                    seTable[i].gid = U16BE(p + 0);
                    seTable[i].fxId = U16BE(p + 2);
                    seTable[i].vol = static_cast<s8>(p[4]);
                    seTable[i].pan = static_cast<s8>(p[5]);
                    seTable[i].pitchBend = S16BE(p + 6);
                    seTable[i].span = p[8];
                    seTable[i].reverb = p[9];
                    seTable[i].chorus = p[10];
                    seTable[i].emitterF = static_cast<s8>(p[11]);
                    seTable[i].emiComp = static_cast<s8>(p[12]);
                }
            }
        }

        if (hdr.grpSetSize > 0) {
            grpSetRaw.resize(static_cast<size_t>(hdr.grpSetSize));
            ReadDvdAt(msmEntryNum, grpSetRaw.data(), hdr.grpSetSize, hdr.grpSetOfs);
        }

        // Preload base groups
        for (int i = 0; i < info.baseGrpNum && i < 23; ++i) {
            const int gid = static_cast<uint8_t>(info.baseGrp[i]);
            LoadGroupSlot(gid);
        }

        // Parse PDT stream table header & pack metadata (small metadata only; audio bytes stream on demand)
        if (pdtEntryNum >= 0) {
            uint8_t ph[0x20];
            if (ReadDvdAt(pdtEntryNum, ph, sizeof(ph), 0)) {
                const int16_t ver = S16BE(ph + 0);
                const int16_t smax = S16BE(ph + 2);
                const uint32_t plo = U32BE(ph + 16);
                const uint32_t apo = U32BE(ph + 20);
                const uint32_t sao = U32BE(ph + 28);
                if (ver == 1 && plo == 0x20 && smax > 0 && smax < 16384 && sao > plo) {
                    const uint32_t metaBytes = std::min<uint32_t>(sao, 4 * 1024 * 1024);
                    std::vector<uint8_t> meta(metaBytes);
                    if (ReadDvdAt(pdtEntryNum, meta.data(), static_cast<s32>(metaBytes), 0)) {
                        pdtStreams.resize(smax);
                        for (int i = 0; i < smax; ++i) {
                            if (plo + 4u * (i + 1) > meta.size()) break;
                            const uint32_t o = U32BE(meta.data() + plo + 4u * i);
                            if (o == 0 || o + 24 > meta.size()) continue;
                            PdtStreamDef d{};
                            d.flag = meta[o + 0];
                            d.vol = meta[o + 1];
                            d.pan = meta[o + 2];
                            d.frq = U16BE(meta.data() + o + 6);
                            if (d.frq < 4000 || d.frq > 96000) d.frq = 32000;
                            d.loopOfsEnd = U32BE(meta.data() + o + 8);
                            d.loopOfsStart = U32BE(meta.data() + o + 12);
                            const int nCh = (d.flag & MSM_STREAM_FLAG_STEREO) ? 2 : 1;
                            if (o + 16u + 8u * nCh > meta.size()) continue;
                            bool ok = true;
                            for (int c = 0; c < nCh; ++c) {
                                const uint8_t* cp = meta.data() + o + 16 + 8 * c;
                                d.ch[c].sampleOfs = S32BE(cp);
                                const int16_t aIdx = S16BE(cp + 4);
                                if (aIdx < 0 || apo + 32u * (aIdx + 1) > meta.size()) {
                                    ok = false;
                                    break;
                                }
                                for (int k = 0; k < 16; ++k) {
                                    d.ch[c].coef[k] = S16BE(meta.data() + apo + 32u * aIdx + 2u * k);
                                }
                            }
                            if (ok && d.loopOfsEnd >= 8) {
                                d.valid = true;
                                pdtStreams[i] = d;
                            }
                        }
                    }
                }
            }
        }

        // Start SDL3 audio playback stream
        SDL_AudioSpec spec{};
        spec.format = SDL_AUDIO_S16;
        spec.channels = 2;
        spec.freq = kOutRate;
        audioStream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, &PcMsmEngine::SdlCallback, this);
        if (audioStream) {
            SDL_ResumeAudioStreamDevice(audioStream);
        }
        lastWallAdvanceMs = SDL_GetTicks();
        initialized = true;
        return true;
    }

    bool DecodeNextStreamSample(ActiveStream& st, int chIdx, int16_t& outSample) {
        auto& cs = st.cs[chIdx];
        const auto& cdef = st.def.ch[chIdx];
        const uint32_t endAligned = st.def.loopOfsEnd & ~7u;
        if (endAligned == 0) {
            outSample = 0;
            return false;
        }

        if (cs.frameIdx >= 14) {
            if (cs.bytePos >= endAligned) {
                if (st.def.flag & MSM_STREAM_FLAG_LOOP) {
                    cs.bytePos = st.def.loopOfsStart & ~7u;
                    if (cs.bytePos >= endAligned) cs.bytePos = 0;
                    if (cs.loopHistCaptured) {
                        cs.yn1 = cs.loopYn1;
                        cs.yn2 = cs.loopYn2;
                    }
                } else {
                    outSample = 0;
                    return false;
                }
            }

            const uint32_t loopAligned = st.def.loopOfsStart & ~7u;
            if (!cs.loopHistCaptured && cs.bytePos == loopAligned) {
                cs.loopYn1 = cs.yn1;
                cs.loopYn2 = cs.yn2;
                cs.loopHistCaptured = true;
            }

            if (cs.bytePos < cs.cacheBase || cs.bytePos + 8 > cs.cacheBase + cs.cacheLen) {
                constexpr uint32_t kChunk = 32768;
                cs.cache.resize(kChunk);
                const uint32_t remain = endAligned - cs.bytePos;
                const uint32_t toRead = std::min<uint32_t>(kChunk, (remain + 31u) & ~31u);
                if (!ReadDvdAt(pdtEntryNum, cs.cache.data(), static_cast<s32>(toRead),
                               cdef.sampleOfs + static_cast<s32>(cs.bytePos))) {
                    outSample = 0;
                    return false;
                }
                cs.cacheBase = cs.bytePos;
                cs.cacheLen = toRead;
            }

            const uint8_t* f = cs.cache.data() + (cs.bytePos - cs.cacheBase);
            cs.bytePos += 8;
            const int pred = (f[0] >> 4) & 7;
            const int scale = f[0] & 0xF;
            const int32_t c1 = cdef.coef[pred * 2];
            const int32_t c2 = cdef.coef[pred * 2 + 1];
            for (int i = 0; i < 14; ++i) {
                const uint8_t b = f[1 + (i >> 1)];
                int32_t nib = (i & 1) ? (b & 0xF) : ((b >> 4) & 0xF);
                if (nib >= 8) nib -= 16;
                const int32_t p = (c1 * cs.yn1 + c2 * cs.yn2 + 1024) >> 11;
                const int16_t yn = Clamp16(p + (nib << scale));
                cs.yn2 = cs.yn1;
                cs.yn1 = yn;
                cs.framePcm[i] = yn;
            }
            cs.frameIdx = 0;
        }

        outSample = cs.framePcm[cs.frameIdx++];
        return true;
    }

    void MixFrames(int16_t* outStereo, int frames) {
        std::memset(outStereo, 0, static_cast<size_t>(frames) * 2 * sizeof(int16_t));
        std::lock_guard<std::mutex> lk(mtx);
        lastWallAdvanceMs = SDL_GetTicks();

        float masterCfg = 0.8f;
        float musicCfg = 1.0f;
        float sfxCfg = 1.0f;
        {
            auto& s = partyboard::getSettings().audio;
            masterCfg = std::clamp(s.masterVolume.getValue(), 0, 100) / 100.0f;
            musicCfg = std::clamp(s.mainMusicVolume.getValue(), 0, 100) / 100.0f;
            sfxCfg = std::clamp(s.soundEffectsVolume.getValue(), 0, 100) / 100.0f;
        }

        const float streamScale = masterCfg * musicCfg * (streamMasterVol / 127.0f);
        const float sfxScale = masterCfg * sfxCfg * (seMasterVol / 127.0f);

        std::vector<int32_t> accum(static_cast<size_t>(frames) * 2, 0);

        // 1. Mix PDT streams
        for (auto& st : streams) {
            if (!st.active || st.paused) continue;
            const bool stereo = (st.def.flag & MSM_STREAM_FLAG_STEREO) != 0;
            const double ratio = static_cast<double>(st.def.frq) / static_cast<double>(kOutRate);
            const float baseVol = (st.vol / 127.0f) * (st.def.vol / 127.0f) * streamScale;
            const float pan = std::clamp(st.pan / 127.0f, 0.0f, 1.0f);
            const float panL = stereo ? 1.0f : std::sqrt(1.0f - pan);
            const float panR = stereo ? 1.0f : std::sqrt(pan);

            if (!st.primed) {
                if (!DecodeNextStreamSample(st, 0, st.curL)) { st.active = false; continue; }
                st.curR = stereo ? (DecodeNextStreamSample(st, 1, st.curR) ? st.curR : st.curL) : st.curL;
                if (!DecodeNextStreamSample(st, 0, st.nxtL)) { st.nxtL = st.curL; }
                st.nxtR = stereo ? (DecodeNextStreamSample(st, 1, st.nxtR) ? st.nxtR : st.nxtL) : st.nxtL;
                st.primed = true;
            }

            for (int i = 0; i < frames; ++i) {
                if (st.fadeStepPerSample != 0.0f) {
                    st.fadeGain += st.fadeStepPerSample;
                    if (st.fadeGain <= 0.0f) {
                        st.fadeGain = 0.0f;
                        st.active = false;
                        break;
                    }
                }
                const float frac = static_cast<float>(st.resamplePos);
                const float sL = st.curL + (st.nxtL - st.curL) * frac;
                const float sR = st.curR + (st.nxtR - st.curR) * frac;
                const float g = baseVol * st.fadeGain;
                accum[i * 2 + 0] += static_cast<int32_t>(sL * g * panL);
                accum[i * 2 + 1] += static_cast<int32_t>(sR * g * panR);

                st.resamplePos += ratio;
                while (st.resamplePos >= 1.0) {
                    st.resamplePos -= 1.0;
                    st.curL = st.nxtL;
                    st.curR = st.nxtR;
                    if (!DecodeNextStreamSample(st, 0, st.nxtL)) {
                        st.active = false;
                        break;
                    }
                    if (stereo) {
                        if (!DecodeNextStreamSample(st, 1, st.nxtR)) {
                            st.active = false;
                            break;
                        }
                    } else {
                        st.nxtR = st.nxtL;
                    }
                }
                if (!st.active) break;
            }
        }

        // 2. Mix SFX & Character Voice samples
        for (auto& v : voices) {
            if (!v.active || v.paused || !v.sample || v.sample->pcm.empty()) continue;
            const auto& pcm = v.sample->pcm;
            const uint32_t n = static_cast<uint32_t>(pcm.size());
            const uint32_t loopEnd = v.sample->loopStart + v.sample->loopLen;
            const bool hasLoop = (v.sample->loopLen > 0 && loopEnd <= n);
            const float panL = std::sqrt(1.0f - v.pan);
            const float panR = std::sqrt(v.pan);

            for (int i = 0; i < frames; ++i) {
                if (v.fadeStepPerSample != 0.0f) {
                    v.fadeGain += v.fadeStepPerSample;
                    if (v.fadeGain <= 0.0f) {
                        v.active = false;
                        break;
                    }
                }
                uint32_t idx = static_cast<uint32_t>(v.pos);
                if (idx >= n) {
                    if (hasLoop) {
                        v.pos = v.sample->loopStart + std::fmod(v.pos - v.sample->loopStart, static_cast<double>(v.sample->loopLen));
                        idx = static_cast<uint32_t>(v.pos);
                    } else {
                        v.active = false;
                        break;
                    }
                }
                const uint32_t idx2 = (idx + 1 < n) ? (idx + 1) : (hasLoop ? v.sample->loopStart : idx);
                const float frac = static_cast<float>(v.pos - idx);
                const float s = pcm[idx] + (pcm[idx2] - pcm[idx]) * frac;
                const float g = v.vol * v.fadeGain * sfxScale;
                accum[i * 2 + 0] += static_cast<int32_t>(s * g * panL);
                accum[i * 2 + 1] += static_cast<int32_t>(s * g * panR);

                v.pos += v.step;
                if (hasLoop && v.pos >= loopEnd) {
                    v.pos = v.sample->loopStart + std::fmod(v.pos - v.sample->loopStart, static_cast<double>(v.sample->loopLen));
                }
            }
        }

        for (int i = 0; i < frames * 2; ++i) {
            outStereo[i] = Clamp16(accum[i]);
        }
    }

    // Fallback progress advance when running headless without an audio device
    void AdvanceHeadlessIfStalledLocked() {
        const uint64_t now = SDL_GetTicks();
        if (now <= lastWallAdvanceMs + 60) {
            return;
        }
        const uint64_t dtMs = std::min<uint64_t>(now - lastWallAdvanceMs, 500);
        lastWallAdvanceMs = now;
        const int frames = static_cast<int>((dtMs * kOutRate) / 1000);
        if (frames <= 0) return;

        for (auto& v : voices) {
            if (!v.active || v.paused || !v.sample) continue;
            if (v.fadeStepPerSample != 0.0f) {
                v.fadeGain += v.fadeStepPerSample * frames;
                if (v.fadeGain <= 0.0f) { v.active = false; continue; }
            }
            if (v.sample->loopLen == 0) {
                v.pos += v.step * frames;
                if (v.pos >= v.sample->pcm.size()) {
                    v.active = false;
                }
            }
        }
        for (auto& st : streams) {
            if (!st.active || st.paused) continue;
            if (st.fadeStepPerSample != 0.0f) {
                st.fadeGain += st.fadeStepPerSample * frames;
                if (st.fadeGain <= 0.0f) { st.active = false; continue; }
            }
            if (!(st.def.flag & MSM_STREAM_FLAG_LOOP)) {
                const uint32_t advBytes = static_cast<uint32_t>((static_cast<uint64_t>(frames) * st.def.frq / kOutRate) / 14 * 8);
                st.cs[0].bytePos += advBytes;
                if (st.cs[0].bytePos >= st.def.loopOfsEnd) {
                    st.active = false;
                }
            }
        }
    }

    static void SDLCALL SdlCallback(void* userdata, SDL_AudioStream* stream, int additionalAmount, int /*totalAmount*/) {
        if (additionalAmount <= 0) {
            return;
        }
        auto* self = static_cast<PcMsmEngine*>(userdata);
        const int frames = (additionalAmount + 3) / 4;
        std::vector<int16_t> buf(static_cast<size_t>(frames) * 2);
        self->MixFrames(buf.data(), frames);
        SDL_PutAudioStreamData(stream, buf.data(), frames * 4);
    }
};

PcMsmEngine& Eng() {
    static PcMsmEngine e;
    return e;
}

} // namespace

extern "C" {

s32 msmSysInit(MSM_INIT* init, MSM_ARAM* /*aram*/) {
    const char* msmPath = (init && init->msmPath) ? init->msmPath : "/sound/mpgcsnd.msm";
    const char* pdtPath = (init && init->pdtPath) ? init->pdtPath : "/sound/mpgcstr.pdt";
    Eng().Init(msmPath, pdtPath);
    return 0;
}

BOOL msmSysSetOutputMode(SND_OUTPUTMODE mode) {
    std::lock_guard<std::mutex> lk(Eng().mtx);
    Eng().outputMode = static_cast<int>(mode);
    return TRUE;
}

s32 msmSysGetOutputMode(void) {
    std::lock_guard<std::mutex> lk(Eng().mtx);
    return Eng().outputMode;
}

MSM_GRP_INFO* msmSysGetGrpInfoPtr(s32 grpId) {
    auto& e = Eng();
    std::lock_guard<std::mutex> lk(e.mtx);
    if (grpId < 0 || grpId >= static_cast<s32>(e.grpInfos.size())) {
        return nullptr;
    }
    return &e.grpInfos[grpId];
}

s32 msmSysLoadGroup(s32 grpId, void* /*buf*/, BOOL /*flag*/) {
    auto& e = Eng();
    std::lock_guard<std::mutex> lk(e.mtx);
    e.LoadGroupSlot(grpId);
    return 0;
}

s32 msmSysLoadGroupBase(s32 grpId, void* /*buf*/) {
    auto& e = Eng();
    std::lock_guard<std::mutex> lk(e.mtx);
    e.LoadGroupSlot(grpId);
    return 0;
}

s32 msmSysLoadGroupFree(s32 grpId, void* /*buf*/) {
    auto& e = Eng();
    std::lock_guard<std::mutex> lk(e.mtx);
    e.LoadGroupSlot(grpId);
    return 0;
}

s32 msmSysLoadGroupSet(s32 grpSet, void* /*buf*/) {
    auto& e = Eng();
    std::lock_guard<std::mutex> lk(e.mtx);
    if (e.grpSetRaw.size() >= 2 && grpSet >= 0) {
        const int numSet = e.grpSetRaw[0];
        const int width = e.grpSetRaw[1];
        if (grpSet < numSet && width > 0) {
            const size_t base = 2 + static_cast<size_t>(grpSet) * width;
            for (int i = 0; i < width && base + i < e.grpSetRaw.size(); ++i) {
                const int8_t gid = static_cast<int8_t>(e.grpSetRaw[base + i]);
                if (gid >= 0) {
                    e.LoadGroupSlot(gid);
                }
            }
        }
    }
    return 0;
}

s32 msmSysDelGroupAll(void) {
    // Keep base groups loaded; no 8 MB ARAM constraint on PC!
    return 0;
}

s32 msmSysDelGroupBase(s32 /*grpNum*/) {
    return 0;
}

s32 msmSysDelGroupLast(s32 /*grpId*/) {
    return 0;
}

s32 msmSysGetSampSize(BOOL /*baseGrp*/) {
    return 0x1000;
}

s32 msmSysSetAux(s32 /*auxA*/, s32 /*auxB*/) {
    return 0;
}

void msmSysRegularProc(void) {}

BOOL msmSysCheckLoadGroupID(s32 grpId) {
    auto& e = Eng();
    std::lock_guard<std::mutex> lk(e.mtx);
    return e.loadedGroups.find(grpId) != e.loadedGroups.end() ? TRUE : FALSE;
}

MSM_SE* msmSeGetIndexPtr(s32 seId) {
    auto& e = Eng();
    std::lock_guard<std::mutex> lk(e.mtx);
    if (seId < 0) return nullptr;
    if (seId >= static_cast<s32>(e.seTable.size())) {
        if (seId >= 4096) return nullptr;
        e.seTable.resize(static_cast<size_t>(seId) + 64);
    }
    return &e.seTable[seId];
}

int msmSePlay(int seId, MSM_SEPARAM* param) {
    auto& e = Eng();
    std::lock_guard<std::mutex> lk(e.mtx);
    e.AdvanceHeadlessIfStalledLocked();
    if (seId < 0 || seId >= static_cast<int>(e.seTable.size())) {
        return MSM_ERR_INVALIDSE;
    }
    const MSM_SE se = e.seTable[seId];

    // Search loaded groups in reverse load order so borrowed MP7X slots override cleanly
    std::shared_ptr<ParsedGroup> foundGrp;
    const ResolvedFx* foundFx = nullptr;
    for (int i = static_cast<int>(e.loadOrder.size()) - 1; i >= 0; --i) {
        auto git = e.loadedGroups.find(e.loadOrder[i]);
        if (git != e.loadedGroups.end() && git->second && git->second->gid == se.gid) {
            auto fit = git->second->fxMap.find(se.fxId);
            if (fit != git->second->fxMap.end()) {
                foundGrp = git->second;
                foundFx = &fit->second;
                break;
            }
        }
    }

    // Lazy-load matching group from grpInfos if not yet loaded
    if (!foundFx) {
        for (int idx = 0; idx < static_cast<int>(e.grpInfos.size()); ++idx) {
            if (e.grpInfos[idx].gid == se.gid && e.grpInfos[idx].dataSize > 0) {
                auto pg = e.LoadGroupSlot(idx);
                if (pg) {
                    auto fit = pg->fxMap.find(se.fxId);
                    if (fit != pg->fxMap.end()) {
                        foundGrp = pg;
                        foundFx = &fit->second;
                        break;
                    }
                }
            }
        }
    }

    if (!foundGrp || !foundFx) {
        return 0;
    }
    auto sit = foundGrp->samples.find(foundFx->smpId);
    if (sit == foundGrp->samples.end() || !sit->second) {
        return 0;
    }

    // Pick free voice (or oldest non-looping voice)
    int slot = -1;
    for (int i = 0; i < kMaxVoices; ++i) {
        if (!e.voices[i].active) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        slot = e.nextSeHandle % kMaxVoices;
    }

    auto& v = e.voices[slot];
    v.active = true;
    v.paused = false;
    v.handle = e.nextSeHandle++;
    if (e.nextSeHandle > 0x3FFFFFFF) e.nextSeHandle = 1;
    v.seId = seId;
    v.gid = se.gid;
    v.sample = sit->second;
    v.pos = 0.0;
    v.fadeGain = 1.0f;
    v.fadeStepPerSample = 0.0f;

    int vol = (se.vol > 0 ? se.vol : 127);
    int pan = (se.pan >= 0 ? se.pan : foundFx->panning);
    int pitchBend = se.pitchBend;

    if (param) {
        if (param->flag & MSM_SEPARAM_VOL) vol = std::clamp<int>(param->vol, 0, 127);
        if (param->flag & MSM_SEPARAM_PAN) pan = std::clamp<int>(param->pan, 0, 127);
        if (param->flag & MSM_SEPARAM_PITCH) pitchBend += param->pitch;
        if ((param->flag & MSM_SEPARAM_POS) && e.hasListener && e.listenerDist > 1.0f) {
            const float dx = param->pos.x - e.listenerPos.x;
            const float dy = param->pos.y - e.listenerPos.y;
            const float dz = param->pos.z - e.listenerPos.z;
            const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
            const float atten = std::clamp(1.0f - dist / (e.listenerDist * 2.5f), 0.15f, 1.0f);
            vol = static_cast<int>(vol * atten);
            pan = std::clamp<int>(64 + static_cast<int>((dx / e.listenerDist) * 40.0f), 8, 120);
        }
    }

    v.vol = (vol / 127.0f) * (foundFx->volume / 127.0f);
    v.pan = std::clamp(pan / 127.0f, 0.0f, 1.0f);

    const double semis = (static_cast<int>(foundFx->key) + foundFx->transpose - static_cast<int>(v.sample->rootKey)) +
                         (v.sample->cents / 100.0) + (pitchBend / 4096.0);
    const double effRate = v.sample->sampleRate * std::pow(2.0, semis / 12.0);
    v.step = std::clamp(effRate / static_cast<double>(kOutRate), 0.05, 8.0);

    return v.handle;
}

s32 msmSeSetParam(int seNo, MSM_SEPARAM* param) {
    if (!param) return 0;
    auto& e = Eng();
    std::lock_guard<std::mutex> lk(e.mtx);
    for (auto& v : e.voices) {
        if (v.active && v.handle == seNo) {
            if (param->flag & MSM_SEPARAM_VOL) {
                v.vol = std::clamp<int>(param->vol, 0, 127) / 127.0f;
            }
            if (param->flag & MSM_SEPARAM_PAN) {
                v.pan = std::clamp<int>(param->pan, 0, 127) / 127.0f;
            }
            if ((param->flag & MSM_SEPARAM_PITCH) && v.sample) {
                const double effRate = v.sample->sampleRate * std::pow(2.0, (param->pitch / 4096.0) / 12.0);
                v.step = std::clamp(effRate / static_cast<double>(kOutRate), 0.05, 8.0);
            }
            break;
        }
    }
    return 0;
}

s32 msmSeStop(int seNo, s32 speed) {
    auto& e = Eng();
    std::lock_guard<std::mutex> lk(e.mtx);
    for (auto& v : e.voices) {
        if (v.active && v.handle == seNo) {
            if (speed <= 0) {
                v.active = false;
            } else {
                const float sec = std::max(0.02f, speed / 1000.0f);
                v.fadeStepPerSample = -1.0f / (sec * kOutRate);
            }
        }
    }
    return 0;
}

void msmSeStopAll(BOOL /*checkGrp*/, s32 speed) {
    auto& e = Eng();
    std::lock_guard<std::mutex> lk(e.mtx);
    for (auto& v : e.voices) {
        if (!v.active) continue;
        if (speed <= 0) {
            v.active = false;
        } else {
            const float sec = std::max(0.02f, speed / 1000.0f);
            v.fadeStepPerSample = -1.0f / (sec * kOutRate);
        }
    }
}

void msmSePauseAll(BOOL pause, s32 /*speed*/) {
    auto& e = Eng();
    std::lock_guard<std::mutex> lk(e.mtx);
    for (auto& v : e.voices) {
        if (v.active) v.paused = (pause != FALSE);
    }
}

s32 msmSePause(int seNo, BOOL pause, s32 /*speed*/) {
    auto& e = Eng();
    std::lock_guard<std::mutex> lk(e.mtx);
    for (auto& v : e.voices) {
        if (v.active && v.handle == seNo) {
            v.paused = (pause != FALSE);
        }
    }
    return 0;
}

s32 msmSeSetListener(Vec* pos, Vec* /*heading*/, float sndDist, float /*sndSpeed*/, MSM_SELISTENER* /*listener*/) {
    auto& e = Eng();
    std::lock_guard<std::mutex> lk(e.mtx);
    if (pos) {
        e.listenerPos = *pos;
        e.listenerDist = (sndDist > 1.0f) ? sndDist : 2000.0f;
        e.hasListener = true;
    }
    return 0;
}

s32 msmSeUpdataListener(Vec* pos, Vec* /*heading*/) {
    auto& e = Eng();
    std::lock_guard<std::mutex> lk(e.mtx);
    if (pos) e.listenerPos = *pos;
    return 0;
}

void msmSeDelListener(void) {
    auto& e = Eng();
    std::lock_guard<std::mutex> lk(e.mtx);
    e.hasListener = false;
}

s32 msmSeGetStatus(int seNo) {
    auto& e = Eng();
    std::lock_guard<std::mutex> lk(e.mtx);
    e.AdvanceHeadlessIfStalledLocked();
    for (const auto& v : e.voices) {
        if (v.active && v.handle == seNo) {
            return v.paused ? MSM_SE_PAUSEIN : MSM_SE_PLAY;
        }
    }
    return MSM_SE_DONE;
}

s32 msmSeGetNumPlay(BOOL /*baseGrp*/) {
    return 0;
}

s32 msmSeGetEntryID(s32 seId, int* seNo) {
    auto& e = Eng();
    std::lock_guard<std::mutex> lk(e.mtx);
    s32 count = 0;
    for (const auto& v : e.voices) {
        if (v.active && v.seId == seId && count < MSM_ENTRY_SENO_MAX) {
            if (seNo) seNo[count] = v.handle;
            ++count;
        }
    }
    return count;
}

void msmSeSetMasterVolume(s32 vol) {
    std::lock_guard<std::mutex> lk(Eng().mtx);
    Eng().seMasterVol = std::clamp<int>(vol, 0, 127);
}

// --- Stream (.pdt) API ---

int msmStreamPlay(int streamId, MSM_STREAMPARAM* streamParam) {
    auto& e = Eng();
    std::lock_guard<std::mutex> lk(e.mtx);
    e.AdvanceHeadlessIfStalledLocked();
    if (streamId < 0 || streamId >= static_cast<int>(e.pdtStreams.size()) || !e.pdtStreams[streamId].valid) {
        return -1;
    }

    int chan = 0;
    if (streamParam && (streamParam->flag & MSM_STREAMPARAM_CHAN)) {
        chan = std::clamp<int>(streamParam->chan, 0, kMaxStreams - 1);
    } else {
        for (int i = 0; i < kMaxStreams; ++i) {
            if (!e.streams[i].active) {
                chan = i;
                break;
            }
        }
    }

    auto& st = e.streams[chan];
    st = ActiveStream{};
    st.active = true;
    st.paused = streamParam && (streamParam->flag & MSM_STREAMPARAM_PAUSE);
    st.streamId = streamId;
    st.def = e.pdtStreams[streamId];
    st.vol = (streamParam && (streamParam->flag & MSM_STREAMPARAM_VOL))
                 ? static_cast<uint8_t>(std::clamp<int>(streamParam->vol, 0, 127))
                 : 127;
    st.pan = (streamParam && (streamParam->flag & MSM_STREAMPARAM_PAN))
                 ? static_cast<uint8_t>(std::clamp<int>(streamParam->pan, 0, 127))
                 : st.def.pan;
    return chan;
}

s32 msmStreamStop(int streamNo, s32 speed) {
    auto& e = Eng();
    std::lock_guard<std::mutex> lk(e.mtx);
    if (streamNo < 0 || streamNo >= kMaxStreams) return 0;
    auto& st = e.streams[streamNo];
    if (!st.active) return 0;
    if (speed <= 0) {
        st.active = false;
    } else {
        const float sec = std::max(0.02f, speed / 1000.0f);
        st.fadeStepPerSample = -1.0f / (sec * kOutRate);
    }
    return 0;
}

void msmStreamStopAll(s32 speed) {
    for (int i = 0; i < kMaxStreams; ++i) {
        msmStreamStop(i, speed);
    }
}

s32 msmStreamPause(int streamNo, BOOL pause, s32 /*speed*/) {
    auto& e = Eng();
    std::lock_guard<std::mutex> lk(e.mtx);
    if (streamNo >= 0 && streamNo < kMaxStreams && e.streams[streamNo].active) {
        e.streams[streamNo].paused = (pause != FALSE);
    }
    return 0;
}

s32 msmStreamPauseAll(BOOL pause, s32 /*speed*/) {
    auto& e = Eng();
    std::lock_guard<std::mutex> lk(e.mtx);
    for (auto& st : e.streams) {
        if (st.active) st.paused = (pause != FALSE);
    }
    return 0;
}

s32 msmStreamSetVolume(int streamNo, s32 vol) {
    auto& e = Eng();
    std::lock_guard<std::mutex> lk(e.mtx);
    if (streamNo >= 0 && streamNo < kMaxStreams) {
        e.streams[streamNo].vol = static_cast<uint8_t>(std::clamp<int>(vol, 0, 127));
    }
    return 0;
}

s32 msmStreamGetStatus(int streamNo) {
    auto& e = Eng();
    std::lock_guard<std::mutex> lk(e.mtx);
    e.AdvanceHeadlessIfStalledLocked();
    if (streamNo < 0 || streamNo >= kMaxStreams || !e.streams[streamNo].active) {
        return MSM_STREAM_DONE;
    }
    return e.streams[streamNo].paused ? MSM_STREAM_PAUSEIN : MSM_STREAM_PLAY;
}

void msmStreamSetMasterVolume(s32 vol) {
    std::lock_guard<std::mutex> lk(Eng().mtx);
    Eng().streamMasterVol = std::clamp<int>(vol, 0, 127);
}

void msmStreamSetOutputMode(s32 mode) {
    std::lock_guard<std::mutex> lk(Eng().mtx);
    Eng().outputMode = mode;
}

// --- Sequence (.sng) API ---

int msmMusPlay(int musId, MSM_MUSPARAM* musParam) {
    auto& e = Eng();
    std::lock_guard<std::mutex> lk(e.mtx);
    int chan = 0;
    if (musParam && (musParam->flag & MSM_MUSPARAM_CHAN)) {
        chan = std::clamp<int>(musParam->chan, 0, kMaxMusSlots - 1);
    }
    auto& m = e.musSlots[chan];
    m.active = true;
    m.paused = musParam && (musParam->flag & MSM_MUSPARAM_PAUSE);
    m.musId = musId;
    m.vol = (musParam && (musParam->flag & MSM_MUSPARAM_VOL))
                ? static_cast<uint8_t>(std::clamp<int>(musParam->vol, 0, 127))
                : 127;
    // Short fanfare/jingle sequences finish cleanly after ~2.5s so wait loops never stall
    m.endTickMs = SDL_GetTicks() + 2500;
    return chan;
}

s32 msmMusStop(int musNo, s32 /*speed*/) {
    auto& e = Eng();
    std::lock_guard<std::mutex> lk(e.mtx);
    if (musNo >= 0 && musNo < kMaxMusSlots) {
        e.musSlots[musNo].active = false;
    }
    return 0;
}

void msmMusStopAll(BOOL /*checkGrp*/, s32 /*speed*/) {
    auto& e = Eng();
    std::lock_guard<std::mutex> lk(e.mtx);
    for (auto& m : e.musSlots) m.active = false;
}

void msmMusPauseAll(BOOL pause, s32 /*speed*/) {
    auto& e = Eng();
    std::lock_guard<std::mutex> lk(e.mtx);
    for (auto& m : e.musSlots) {
        if (m.active) m.paused = (pause != FALSE);
    }
}

s32 msmMusPause(int musNo, BOOL pause, s32 /*speed*/) {
    auto& e = Eng();
    std::lock_guard<std::mutex> lk(e.mtx);
    if (musNo >= 0 && musNo < kMaxMusSlots && e.musSlots[musNo].active) {
        e.musSlots[musNo].paused = (pause != FALSE);
    }
    return 0;
}

void msmMusFdoutEnd(void) {}

s32 msmMusGetMidiCtrl(int /*musNo*/, s32 /*channel*/, s32 /*ctrl*/) {
    return 0;
}

s32 msmMusGetStatus(int musNo) {
    auto& e = Eng();
    std::lock_guard<std::mutex> lk(e.mtx);
    if (musNo < 0 || musNo >= kMaxMusSlots || !e.musSlots[musNo].active) {
        return MSM_MUS_DONE;
    }
    if (!e.musSlots[musNo].paused && e.musSlots[musNo].endTickMs > 0 &&
        SDL_GetTicks() >= e.musSlots[musNo].endTickMs) {
        e.musSlots[musNo].active = false;
        return MSM_MUS_DONE;
    }
    return e.musSlots[musNo].paused ? MSM_MUS_PAUSE : MSM_MUS_PLAY;
}

s32 msmMusGetNumPlay(BOOL /*baseGrp*/) {
    return 0;
}

s32 msmMusSetParam(s32 musNo, MSM_MUSPARAM* param) {
    auto& e = Eng();
    std::lock_guard<std::mutex> lk(e.mtx);
    if (param && musNo >= 0 && musNo < kMaxMusSlots && (param->flag & MSM_MUSPARAM_VOL)) {
        e.musSlots[musNo].vol = static_cast<uint8_t>(std::clamp<int>(param->vol, 0, 127));
    }
    return 0;
}

void msmMusSetMasterVolume(s32 vol) {
    std::lock_guard<std::mutex> lk(Eng().mtx);
    Eng().musMasterVol = std::clamp<int>(vol, 0, 127);
}

} // extern "C"
