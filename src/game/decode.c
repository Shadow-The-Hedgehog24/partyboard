#include "game/data.h"
#include "dolphin/os.h"
#include <string.h>

typedef struct Decode_s
{
    u8 *src;
    u8 *dst;
    u32 size;
} DECODE;

static u8 textBuffer[1024];

static void HuDecodeNone(DECODE *decode)
{
    u32 size = decode->size;
    if(size) {
        memcpy(decode->dst, decode->src, size);
        decode->src += size;
        decode->dst += size;
        decode->size = 0;
    }
}

static void HuDecodeLz(DECODE *decode)
{
    u8 *src = decode->src;
    u8 *dst = decode->dst;
    u32 size = decode->size;
    u8 *tb = textBuffer;
    u32 flag = 0;
    u32 pos = 958;
    s32 i, j, copyLen;

    memset(tb, 0, 1024);
    while(size) {
        flag >>= 1;
        if(!(flag & 0x100)) {
            flag = (*src++) | 0xFF00;
        }
        if(flag & 0x1) {
            u8 b = *src++;
            *dst++ = b;
            tb[pos] = b;
            pos = (pos + 1) & 0x3FF;
            size--;
        } else {
            i = *src++;
            copyLen = *src++;
            i |= ((copyLen & ~0x3F) << 2);
            copyLen = (copyLen & 0x3F) + 3;
            if((u32)copyLen > size) {
                copyLen = (s32)size;
            }
            size -= (u32)copyLen;
            for(j = 0; j < copyLen; j++) {
                u8 b = tb[(i + j) & 0x3FF];
                *dst++ = b;
                tb[pos] = b;
                pos = (pos + 1) & 0x3FF;
            }
        }
    }
    decode->src = src;
    decode->dst = dst;
    decode->size = size;
}

static inline void SlideReadHeader(DECODE *decode)
{
    s32 size;
    size = (*decode->src++) << 24;
    size += (*decode->src++) << 16;
    size += (*decode->src++) << 8;
    size += *decode->src++;
}

static void HuDecodeSlide(DECODE *decode)
{
    u8 *src;
    u8 *dst;
    u8 *dstPOrig;
    u32 size;
    u32 flagLen, flag;

    SlideReadHeader(decode);
    src = decode->src;
    dst = decode->dst;
    size = decode->size;
    flagLen = 0;
    flag = 0;
    dstPOrig = dst;
    while(size) {
        if(flagLen == 0) {
#if defined(__MWERKS__) || defined(BYTESWAPPING)
            flag = ((u32)src[0] << 24) | ((u32)src[1] << 16) | ((u32)src[2] << 8) | (u32)src[3];
#else
            flag = (u32)src[0] | ((u32)src[1] << 8) | ((u32)src[2] << 16) | ((u32)src[3] << 24);
#endif
            src += 4;
            flagLen = 32;
        }
        if(flag >> 31) {
            *dst++ = *src++;
            size--;
        } else {
            u8 *matchSrc;
            u32 dist, len;
            dist = ((u32)src[0] << 8) | (u32)src[1];
            src += 2;
            len = (dist >> 12) & 0xF;
            dist &= 0xFFF;
            matchSrc = dst - dist - 1;
            if(len == 0) {
                len = (*src++) + 18;
            } else {
                len += 2;
            }
            if(len > size) {
                len = size;
            }
            size -= len;
            if(matchSrc >= dstPOrig) {
                while(len--) {
                    *dst++ = *matchSrc++;
                }
            } else {
                while(len--) {
                    if(matchSrc < dstPOrig) {
                        *dst++ = 0;
                    } else {
                        *dst++ = *matchSrc;
                    }
                    matchSrc++;
                }
            }
        }

        flag <<= 1;
        flagLen--;
    }
    decode->src = src;
    decode->dst = dst;
    decode->size = size;
}

static void HuDecodeFslide(DECODE *decode)
{
    u8 *src;
    u8 *dst;
    u32 size;
    u32 flagLen, flag;

    SlideReadHeader(decode);
    src = decode->src;
    dst = decode->dst;
    size = decode->size;
    flagLen = 0;
    flag = 0;
    while(size) {
        if(flagLen == 0) {
#if defined(__MWERKS__) || defined(BYTESWAPPING)
            flag = ((u32)src[0] << 24) | ((u32)src[1] << 16) | ((u32)src[2] << 8) | (u32)src[3];
#else
            flag = (u32)src[0] | ((u32)src[1] << 8) | ((u32)src[2] << 16) | ((u32)src[3] << 24);
#endif
            src += 4;
            flagLen = 32;
        }
        if(flag >> 31) {
            *dst++ = *src++;
            size--;
        } else {
            u8 *matchSrc;
            u32 dist, len;
            dist = ((u32)src[0] << 8) | (u32)src[1];
            src += 2;
            len = (dist >> 12) & 0xF;
            dist &= 0xFFF;
            matchSrc = dst - dist - 1;
            if(len == 0) {
                len = (*src++) + 18;
            } else {
                len += 2;
            }
            if(len > size) {
                len = size;
            }
            size -= len;
            while(len--) {
                *dst++ = *matchSrc++;
            }
        }

        flag <<= 1;
        flagLen--;
    }
    decode->src = src;
    decode->dst = dst;
    decode->size = size;
}

static void HuDecodeRle(DECODE *decode)
{
    u8 *src = decode->src;
    u8 *dst = decode->dst;
    u32 rem = decode->size;

    while(rem) {
        s32 run = *src++;
        if(run < 128) {
            u8 fill = *src++;
            if((u32)run > rem) {
                run = (s32)rem;
            }
            if(run > 8) {
                memset(dst, fill, (u32)run);
                dst += run;
            } else {
                s32 i;
                for(i = 0; i < run; i++) {
                    *dst++ = fill;
                }
            }
        } else {
            run -= 128;
            if((u32)run > rem) {
                run = (s32)rem;
            }
            if(run > 8) {
                memcpy(dst, src, (u32)run);
                src += run;
                dst += run;
            } else {
                s32 i;
                for(i = 0; i < run; i++) {
                    *dst++ = *src++;
                }
            }
        }
        rem -= (u32)run;
    }
    decode->src = src;
    decode->dst = dst;
    decode->size = rem;
}

void HuDecodeData(void *src, void *dst, u32 size, s32 decodeType)
{
    struct Decode_s decode;
    struct Decode_s *decodeP = &decode;
    if(src == NULL || dst == NULL || size == 0) {
        return;
    }
    decodeP->src = src;
    decodeP->dst = dst;
    decodeP->size = size;
    switch(decodeType) {
        case DATA_DECODE_NONE:
            HuDecodeNone(decodeP);
            break;

        case DATA_DECODE_LZ:
            HuDecodeLz(decodeP);
            break;

        case DATA_DECODE_SLIDE:
            HuDecodeSlide(decodeP);
            break;

        case DATA_DECODE_FSLIDE_ALT:
            HuDecodeFslide(decodeP);
            break;

        case DATA_DECODE_FSLIDE:
            HuDecodeFslide(decodeP);
            break;

        case DATA_DECODE_RLE:
            HuDecodeRle(decodeP);
            break;
            
        default:
            OSReport("decode tyep unknown.(%x)\n", decodeType);
            break;
    }
    DCFlushRange(dst, size);
}
