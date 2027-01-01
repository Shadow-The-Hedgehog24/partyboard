/* Shared N64 overlay startup, asset directory mapping, lighting, music, and SFX. */
#include "n64mg/n64lib.h"
#include "game/hsfman.h"
#include "game/audio.h"
#include "game/msm.h"

void msmSeStopAll(BOOL checkGrp, s32 speed);

static s32 n64GameEra = N64_GAME_MP3;
static s32 n64DataDir = -1;
static const s32 *n64DataNums;
static s32 n64DataCount;

static const N64SndMap *n64FxMap;
static const N64SndMap *n64SysFxMap;
static const N64SndMap *n64VoiceMap;
static const N64MusMap *n64MusMap;

static s32 n64SeqHandle = -1;
static s32 n64JingleHandle = -1;
static s32 n64PendingSeqStream = -1;
static s32 n64PendingJingleStream = -1;
static s16 n64PendingTries = 0;
static s32 n64SeqPaused = 0;

/* Authentic N64 music stream tables generated from the MP1/MP2/MP3 ROMs */
static const N64MusMap n64Mp1MusMap[] = {
#include "mp1mus.inc"
    { -1, -1 }
};

static const N64MusMap n64Mp2MusMap[] = {
#include "mp2mus.inc"
    { -1, -1 }
};

static const N64MusMap n64Mp3MusMap[] = {
#include "mp3mus.inc"
    { -1, -1 }
};

/* Default voice map (MP1/MP2/MP3 win cheer & knocked scream -> MP4 native CharFXPlay) */
static const N64SndMap n64DefaultVoiceMap[] = {
    { 0x290, 0x124 }, /* MP3 win */
    { 0x287, 0x123 }, /* MP3 hit / knocked */
    { 0x44A, 0x123 }, /* MP1 lose / hit */
    { 0x44B, 0x124 }, /* MP1 win cheer */
    { -1, -1 }
};

void N64GameStart(s32 game)
{
    if (game < N64_GAME_MP1 || game > N64_GAME_MP3) {
        game = N64_GAME_MP3;
    }
    n64GameEra = game;
    N64GfxUcodeSet((game == N64_GAME_MP1) ? N64_UCODE_F3DEX1 : N64_UCODE_F3DEX2);
    N64TickDivSet(2);
    N64PlayerLibReset();
    n64SeqHandle = -1;
    n64JingleHandle = -1;
    n64PendingSeqStream = -1;
    n64PendingJingleStream = -1;
    n64PendingTries = 0;
    n64SeqPaused = 0;
    n64FxMap = NULL;
    n64SysFxMap = NULL;
    n64VoiceMap = NULL;
    n64MusMap = NULL;
    n64DataDir = -1;
    n64DataNums = NULL;
    n64DataCount = 0;
    N64GMesStyleSet(game);
    N64GMesInit();
}

s32 N64GameGet(void)
{
    return n64GameEra;
}

/* ---- data directory & models ---- */
void N64DataSetup(s32 dataDir, const s32 *n64Nums, s32 count)
{
    n64DataDir = dataDir;
    n64DataNums = n64Nums;
    n64DataCount = count;
}

s32 N64ModelDataNumQuiet(s32 n64Num)
{
    s32 i;

    if (n64DataDir < 0) {
        return -1;
    }
    if (n64DataNums != NULL) {
        for (i = 0; i < n64DataCount; i++) {
            if (n64DataNums[i] == n64Num) {
                return DATA_MAKE_NUM(n64DataDir, i);
            }
        }
        return -1;
    }
    if (n64Num >= 0 && n64Num < 0x10000) {
        return DATA_MAKE_NUM(n64DataDir, n64Num);
    }
    return -1;
}

s32 N64ModelDataNum(s32 n64Num)
{
    s32 res;

    res = N64ModelDataNumQuiet(n64Num);
    if (res >= 0) {
        return res;
    }
    OSReport("n64lib: no MP4 file for N64 data %x\n", n64Num);
    return -1;
}

static void n64_model_mark_xlu(s16 mdlId)
{
    HSFDATA *hsf;
    s32 i;

    if (mdlId < 0 || mdlId >= HU3D_MODEL_MAX) {
        return;
    }
    hsf = Hu3DData[mdlId].hsf;
    if (hsf == NULL) {
        return;
    }
    if (hsf->material != NULL) {
        for (i = 0; i < hsf->materialNum; i++) {
            hsf->material[i].pass |= 1;
        }
    }
    if (hsf->object != NULL) {
        for (i = 0; i < hsf->objectNum; i++) {
            if (hsf->object[i].constData != NULL) {
                ((HSFCONSTDATA *)hsf->object[i].constData)->attr |= HU3D_CONST_XLU;
            }
        }
    }
}

/* Repair HSF_BMPFMT_IA8 textures that hmf_to_hsf.py decoded with an opaque
 * alpha=0xFF / half-height raw IA8 nibble layout (top half holds raw N64 IA8
 * bytes in intensity with alpha=0xFF, bottom half is solid opaque black 0xFF00).
 * Reconstructs full-height smooth IA8 (A, I) in-place and marks the model XLU. */
static void n64_sanitize_broken_ia8(s16 mdlId)
{
    HSFDATA *hsf;
    s32 bi;
    s32 fixed_any = 0;

    if (mdlId < 0 || mdlId >= HU3D_MODEL_MAX) {
        return;
    }
    hsf = Hu3DData[mdlId].hsf;
    if (hsf == NULL || hsf->bitmap == NULL || hsf->bitmapNum <= 0) {
        return;
    }
    for (bi = 0; bi < hsf->bitmapNum; bi++) {
        HSFBITMAP *bmp = &hsf->bitmap[bi];
        u8 *raw;
        s32 w, h, half_h, tx, ty, rx, ry, x, y;
        s32 all_opaque = 1;
        s32 bot_zero = 1;
        s32 top_nonzero = 0;
        u8 *top_buf;
        s32 shift_x = 0;

        if (bmp->dataFmt != HSF_BMPFMT_IA8 || bmp->data == NULL) {
            continue;
        }
        w = bmp->sizeX;
        h = bmp->sizeY;
        if (w < 8 || h < 8 || (w & 3) != 0 || (h & 7) != 0) {
            continue;
        }
        half_h = h >> 1;
        raw = (u8 *)bmp->data;

        for (ty = 0; ty < h && all_opaque && bot_zero; ty += 4) {
            for (tx = 0; tx < w && all_opaque && bot_zero; tx += 4) {
                u32 tile_off = (u32)(((ty >> 2) * (w >> 2) + (tx >> 2)) << 5);
                for (ry = 0; ry < 4; ry++) {
                    for (rx = 0; rx < 4; rx++) {
                        u32 po = tile_off + (u32)((ry * 4 + rx) * 2);
                        u8 av = raw[po + 0];
                        u8 iv = raw[po + 1];
                        if (av != 0xFF) {
                            all_opaque = 0;
                            break;
                        }
                        if ((ty + ry) >= half_h) {
                            if (iv != 0) {
                                bot_zero = 0;
                                break;
                            }
                        } else if (iv != 0) {
                            top_nonzero = 1;
                        }
                    }
                    if (!all_opaque || !bot_zero) {
                        break;
                    }
                }
            }
        }
        if (!all_opaque || !bot_zero || !top_nonzero) {
            continue;
        }

        top_buf = (u8 *)HuMemDirectMalloc(HEAP_MODEL, (u32)(w * half_h));
        if (top_buf == NULL) {
            continue;
        }
        for (ty = 0; ty < half_h; ty += 4) {
            for (tx = 0; tx < w; tx += 4) {
                u32 tile_off = (u32)(((ty >> 2) * (w >> 2) + (tx >> 2)) << 5);
                for (ry = 0; ry < 4; ry++) {
                    for (rx = 0; rx < 4; rx++) {
                        u32 po = tile_off + (u32)((ry * 4 + rx) * 2);
                        top_buf[(ty + ry) * w + (tx + rx)] = raw[po + 1];
                    }
                }
            }
        }

        /* Unwrap the 4-byte HBIN BMP1 horizontal offset when pixels wrap the edge */
        if (w >= 16) {
            s32 edge_raw = 0;
            s32 edge_rot = 0;
            for (y = 0; y < half_h; y++) {
                edge_raw += (s32)(top_buf[y * w + (w - 1)] & 0xF);
                edge_rot += (s32)(top_buf[y * w + (w - 5)] & 0xF);
            }
            if (edge_raw > edge_rot) {
                shift_x = 4;
            }
        }

        for (ty = 0; ty < h; ty += 4) {
            for (tx = 0; tx < w; tx += 4) {
                u32 tile_off = (u32)(((ty >> 2) * (w >> 2) + (tx >> 2)) << 5);
                for (ry = 0; ry < 4; ry++) {
                    s32 sy0;
                    s32 sy1;
                    y = ty + ry;
                    sy0 = y >> 1;
                    sy1 = (sy0 + 1 < half_h) ? (sy0 + 1) : sy0;
                    for (rx = 0; rx < 4; rx++) {
                        s32 sx;
                        u8 b0, b1;
                        u32 i0, a0, i1, a1, ni, na;
                        u32 po = tile_off + (u32)((ry * 4 + rx) * 2);

                        x = tx + rx;
                        sx = (x - shift_x + w) % w;
                        b0 = top_buf[sy0 * w + sx];
                        b1 = top_buf[sy1 * w + sx];
                        i0 = (u32)((b0 >> 4) & 0xF) * 17U;
                        a0 = (u32)(b0 & 0xF) * 17U;
                        i1 = (u32)((b1 >> 4) & 0xF) * 17U;
                        a1 = (u32)(b1 & 0xF) * 17U;
                        if (y & 1) {
                            ni = (i0 + i1) >> 1;
                            na = (a0 + a1) >> 1;
                        } else {
                            ni = i0;
                            na = a0;
                        }
                        raw[po + 0] = (u8)na;
                        raw[po + 1] = (u8)ni;
                    }
                }
            }
        }
        DCFlushRange(bmp->data, (u32)w * (u32)h * 2U);
        HuMemDirectFree(top_buf);
        fixed_any = 1;
    }
    if (fixed_any) {
        GXInvalidateTexAll();
        n64_model_mark_xlu(mdlId);
    }
}

s16 N64ModelCreateRaw(void *raw)
{
    const u8 *hdr;
    s16 mdlId;

    if (raw == NULL) {
        return -1;
    }
    hdr = (const u8 *)raw;
    if (hdr[0] != 'H' || hdr[1] != 'S' || hdr[2] != 'F' || hdr[3] != 'V') {
        OSReport("n64lib: N64ModelCreateRaw skipped non-HSF data (magic=%02X%02X%02X%02X)\n",
            hdr[0], hdr[1], hdr[2], hdr[3]);
        return -1;
    }
    mdlId = Hu3DModelCreate(raw);
    n64_sanitize_broken_ia8(mdlId);
    N64ModelLightSet(mdlId);
    return mdlId;
}

s16 N64ModelCreate(s32 dataNum)
{
    void *raw;

    if (dataNum < 0) {
        return -1;
    }
    raw = HuDataSelHeapReadNum(dataNum, HU_MEMNUM_OVL, HEAP_MODEL);
    return N64ModelCreateRaw(raw);
}

s16 N64ModelLoad(s32 n64Num)
{
    s32 dataNum;

    dataNum = N64ModelDataNum(n64Num);
    if (dataNum < 0) {
        return -1;
    }
    return N64ModelCreate(dataNum);
}

s16 N64ModelLink(s16 mdlId)
{
    s16 link;

    if (mdlId < 0) {
        return -1;
    }
    link = Hu3DModelLink(mdlId);
    N64ModelLightSet(link);
    return link;
}

void N64ModelLightSet(s16 mdlId)
{
    if (mdlId >= 0) {
        Hu3DModelAmbSet(mdlId, 1.0f, 1.0f, 1.0f);
    }
}

void N64ModelDispSet(s16 mdlId, s32 on)
{
    if (mdlId < 0) {
        return;
    }
    if (on) {
        Hu3DModelAttrReset(mdlId, HU3D_ATTR_DISPOFF);
    } else {
        Hu3DModelAttrSet(mdlId, HU3D_ATTR_DISPOFF);
    }
}

void N64ModelAttrSet(s16 mdlId, s32 mask, s32 val)
{
    if (mdlId < 0 || !(mask & 4)) {
        return;
    }
    N64ModelDispSet(mdlId, !(val & 4));
}

/* ---- light ---- */
void N64LightSet(float dirX, float dirY, float dirZ)
{
    HuVecF pos, dir;
    GXColor col = { 255, 255, 255, 255 };
    s16 light;
    float len = sqrtf(dirX * dirX + dirY * dirY + dirZ * dirZ);

    if (len <= 0.0f) {
        len = 1.0f;
    }
    dir.x = dirX / len;
    dir.y = dirY / len;
    dir.z = dirZ / len;
    pos.x = -dir.x * 10000.0f;
    pos.y = -dir.y * 10000.0f;
    pos.z = -dir.z * 10000.0f;
    light = Hu3DGLightCreateV(&pos, &dir, &col);
    Hu3DGLightInfinitytSet(light);
}

/* ---- sound & music ---- */
void N64SndMapSet(const N64SndMap *fx)
{
    n64FxMap = fx;
}

void N64SysSndMapSet(const N64SndMap *sysFx)
{
    n64SysFxMap = sysFx;
}

void N64VoiceMapSet(const N64SndMap *voice)
{
    n64VoiceMap = voice;
}

void N64MusMapSet(const N64MusMap *mus)
{
    n64MusMap = mus;
}

s32 N64FXFind(s32 n64Se)
{
    const N64SndMap *m;

    for (m = n64FxMap; m != NULL && m->n64 >= 0; m++) {
        if (m->n64 == n64Se) {
            return m->mp4;
        }
    }
    for (m = n64SysFxMap; m != NULL && m->n64 >= 0; m++) {
        if (m->n64 == n64Se) {
            return m->mp4;
        }
    }
    return Mp7SndSeGet(n64Se);
}

s32 N64FXPlay(s32 n64Se)
{
    s32 id = N64FXFind(n64Se);

    if (id < 0) {
        return -1;
    }
    return HuAudFXPlay(id);
}

void N64FXStop(s32 handle)
{
    if (handle >= 0) {
        HuAudFXStop(handle);
    }
}

void N64FXFadeOut(s32 handle, s32 frames)
{
    s32 rate = (N64TickDivGet() == 1) ? 60 : 30;

    if (handle >= 0) {
        HuAudFXFadeOut(handle, (frames * 1000) / rate);
    }
}

void N64FXAllFadeOut(s32 frames)
{
    s32 rate = (N64TickDivGet() == 1) ? 60 : 30;

    msmSeStopAll(FALSE, (frames * 1000) / rate);
}

s32 N64FXPlayerPlay(s32 n64Se, s32 player)
{
    (void)player;
    return N64FXPlay(n64Se);
}

void N64FXVolSet(s32 handle, s32 vol)
{
    if (handle >= 0) {
        HuAudFXVolSet(handle, (s16)(vol > 127 ? 127 : vol));
    }
}

void N64FXPitchSet(s32 handle, s32 pitch)
{
    if (handle >= 0) {
        HuAudFXPitchSet(handle, (s16)((pitch * 8191) / 1200));
    }
}

static s32 N64MusStreamFind(s32 seq)
{
    const N64MusMap *m;
    const N64MusMap *eraMap;

    for (m = n64MusMap; m != NULL && m->seq >= 0; m++) {
        if (m->seq == seq) {
            return m->stream;
        }
    }
    if (n64GameEra == N64_GAME_MP1) {
        eraMap = n64Mp1MusMap;
    } else if (n64GameEra == N64_GAME_MP2) {
        eraMap = n64Mp2MusMap;
    } else {
        eraMap = n64Mp3MusMap;
    }
    for (m = eraMap; m->seq >= 0; m++) {
        if (m->seq == seq) {
            return m->stream;
        }
    }
    return -1;
}

/* MP4's stream pool has chanMax == 2 (one stereo stream at a time) and msmStreamStop closes
 * slots asynchronously on the next DSP callback. If HuAudSStreamPlay returns < 0 (MSM_ERR_CHANLIMIT)
 * right after stopping a previous track, queue the stream and start it in N64SeqUpdate on the next tick. */
void N64SeqUpdate(void)
{
    s32 h;

    if (n64PendingJingleStream >= 0) {
        h = HuAudSStreamPlay((s16)n64PendingJingleStream);
        if (h >= 0) {
            n64JingleHandle = h;
            n64PendingJingleStream = -1;
            n64PendingTries = 0;
        } else if (h == MSM_ERR_CHANLIMIT && n64PendingTries < 120) {
            n64PendingTries++;
            if (n64PendingTries == 30 || n64PendingTries == 60) {
                HuAudSStreamAllStop();
            }
        } else {
            n64PendingJingleStream = -1;
            n64PendingTries = 0;
        }
        return;
    }
    if (n64PendingSeqStream >= 0 && !n64SeqPaused) {
        h = HuAudSStreamPlay((s16)n64PendingSeqStream);
        if (h >= 0) {
            n64SeqHandle = h;
            n64PendingSeqStream = -1;
            n64PendingTries = 0;
        } else if (h == MSM_ERR_CHANLIMIT && n64PendingTries < 120) {
            n64PendingTries++;
            if (n64PendingTries == 30 || n64PendingTries == 60) {
                HuAudSStreamAllStop();
            }
        } else {
            n64PendingSeqStream = -1;
            n64PendingTries = 0;
        }
    }
}

void N64SeqStopAll(void)
{
    n64PendingSeqStream = -1;
    n64PendingJingleStream = -1;
    n64PendingTries = 0;
    n64SeqHandle = -1;
    n64JingleHandle = -1;
    n64SeqPaused = 0;
    HuAudSStreamAllStop();
}

void N64SeqPlay(s32 n64Seq)
{
    s32 stream = N64MusStreamFind(n64Seq);
    s32 h;

    if (stream < 0) {
        return;
    }
    n64PendingJingleStream = -1;
    n64PendingSeqStream = -1;
    n64PendingTries = 0;
    n64SeqPaused = 0;
    HuAudSStreamAllStop();
    n64SeqHandle = -1;
    n64JingleHandle = -1;
    h = HuAudSStreamPlay((s16)stream);
    if (h >= 0) {
        n64SeqHandle = h;
    } else if (h == MSM_ERR_CHANLIMIT) {
        n64PendingSeqStream = stream;
    }
}

void N64SeqFadeOut(s32 frames)
{
    s32 ms = (frames * 1000) / 60;

    n64PendingSeqStream = -1;
    n64PendingJingleStream = -1;
    n64PendingTries = 0;
    n64SeqPaused = 0;
    if (n64SeqHandle >= 0) {
        HuAudSStreamFadeOut(n64SeqHandle, ms);
        n64SeqHandle = -1;
    }
    if (n64JingleHandle >= 0) {
        HuAudSStreamFadeOut(n64JingleHandle, ms);
        n64JingleHandle = -1;
    }
}

void N64SeqPause(s32 frames)
{
    s32 ms = (frames > 0) ? ((frames * 1000) / 30) : 0;

    n64SeqPaused = 1;
    if (n64SeqHandle >= 0) {
        msmStreamPause(n64SeqHandle, TRUE, ms);
    }
}

void N64SeqResume(s32 frames)
{
    s32 ms = (frames > 0) ? ((frames * 1000) / 30) : 0;

    n64SeqPaused = 0;
    if (n64SeqHandle >= 0) {
        msmStreamPause(n64SeqHandle, FALSE, ms);
    }
}

void N64JinglePlay(s32 n64Seq)
{
    s32 stream = N64MusStreamFind(n64Seq);
    s32 h;

    if (stream < 0) {
        return;
    }
    n64PendingSeqStream = -1;
    n64PendingJingleStream = -1;
    n64PendingTries = 0;
    n64SeqPaused = 0;
    HuAudSStreamAllStop();
    n64SeqHandle = -1;
    n64JingleHandle = -1;
    h = HuAudSStreamPlay((s16)stream);
    if (h >= 0) {
        n64JingleHandle = h;
    } else if (h == MSM_ERR_CHANLIMIT) {
        n64PendingJingleStream = stream;
    }
}

/* Helper used by n64player.c to resolve character voice IDs (must be < 0x180 for CharFXPlay) */
s32 N64VoiceFindInternal(s32 voiceId)
{
    const N64SndMap *m;

    for (m = n64FxMap; m != NULL && m->n64 >= 0; m++) {
        if (m->n64 == voiceId && m->mp4 >= 0 && m->mp4 < 0x180) {
            return m->mp4;
        }
    }
    for (m = n64VoiceMap; m != NULL && m->n64 >= 0; m++) {
        if (m->n64 == voiceId) {
            return m->mp4;
        }
    }
    for (m = n64DefaultVoiceMap; m->n64 >= 0; m++) {
        if (m->n64 == voiceId) {
            return m->mp4;
        }
    }
    return -1;
}
