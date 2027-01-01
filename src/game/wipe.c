#include "game/bowser_mode.h"
#include "dolphin.h"
#include "game/wipe.h"
#include "game/memory.h"
#include "game/flag.h"
#include "game/printfunc.h"
#include "game/board/tutorial.h"
#include "ext_math.h"
#include "version.h"

extern BOOL omMp7OvlNow(void); /* v17z204, objmain.c */

s16 HuSysVWaitGet(s16 old);

typedef s32 (*fadeFunc)(void);

SHARED_SYM WipeState wipeData;
BOOL wipeFadeInF;

static void WipeColorFill(GXColor color);
static void WipeFrameStill(GXColor color);
static void WipeLoadingDraw(void);

static s32 wipeLoadingActive;
static u32 wipeLoadingFrame;
static char wipeLoadingLabel[32];


static s32 WipeNormalFade(void);
static s32 WipeCrossFade(void);
static s32 WipeDummyFade(void);

static fadeFunc fadeInFunc[3] = { WipeNormalFade, WipeCrossFade, WipeDummyFade };
static fadeFunc fadeOutFunc[3] = { WipeNormalFade, WipeCrossFade, WipeDummyFade };

void WipeInit(GXRenderModeObj *rmode)
{
	WipeState *wipe;
	s32 i;
	wipe = &wipeData;
	wipe->unk00 = 0;
	wipe->unk04 = 0;
	wipe->copy_data = NULL;
	wipe->stat = WIPE_TYPE_NORMAL;
	wipe->mode = WIPE_MODE_BLANK;
	wipe->type = 0;
	wipe->keep_copy = 0;
	for(i=0; i<8; i++) {
		wipe->unk10[i] = NULL;
	}
	wipe->color.r = wipe->color.g = wipe->color.b = wipe->color.a = 0;
	wipe->w = rmode->fbWidth;
	wipe->h = rmode->efbHeight;
	wipe->x = 0;
	wipe->y = 0;
	wipeLoadingActive = 0;
	wipeLoadingFrame = 0;
	wipeLoadingLabel[0] = '\0';
}

void WipeLoadingSet(s32 active, const char *label)
{
	const char *src;
	s32 i;

	wipeLoadingActive = active ? 1 : 0;
	if (!wipeLoadingActive) {
		wipeLoadingFrame = 0;
		wipeLoadingLabel[0] = '\0';
		return;
	}
	src = (label != NULL && label[0] != '\0') ? label : "NOW LOADING...";
	for (i = 0; i < (s32)sizeof(wipeLoadingLabel) - 1 && src[i] != '\0'; i++) {
		wipeLoadingLabel[i] = src[i];
	}
	wipeLoadingLabel[i] = '\0';
}

void WipeExecAlways(void)
{
	s32 i;
	WipeState *wipe;
	wipe = &wipeData;
	switch(wipe->mode) {
		case WIPE_MODE_BLANK:
			wipe->type;
			wipe->color.a = 255;
			if(wipe->copy_data) {
				WipeFrameStill(wipe->color);
			} else {
				WipeColorFill(wipe->color);
			}
			if(wipeLoadingActive) {
				WipeLoadingDraw();
			}
			break;
			
		case WIPE_MODE_IN:
			if(wipe->type < WIPE_TYPE_DUMMY) {
				wipe->stat = fadeInFunc[wipe->type]();
			} else {
				wipe->stat = 0;
			}
			wipe->time += HuSysVWaitGet(0);
			if(wipe->stat) {
				return;
			}
			if(wipe->copy_data) {
				if(!wipe->keep_copy) {
					HuMemDirectFree(wipe->copy_data);
				}
				wipe->copy_data = NULL;
			}
			
			for(i=0; i<8; i++) {
				if(wipe->unk10[i] != NULL) {
					HuMemDirectFree(wipe->unk10[i]);
					wipe->unk10[i] = NULL;
				}
			}
			wipe->unk0C = 0;
			wipe->time = 0;
			wipe->mode = 0;
			break;
			
		case WIPE_MODE_OUT:
			if(wipe->type < WIPE_TYPE_DUMMY) {
				wipe->stat = fadeOutFunc[wipe->type]();
			} else {
				wipe->stat = 0;
			}
			wipe->time += HuSysVWaitGet(0);
			if(wipe->stat) {
				return;
			}
			wipe->time = 0;
			wipe->mode = WIPE_MODE_BLANK;
			break;
			
		case 0:
			break;
	}
}

void WipeCreate(s16 mode, s16 type, s16 duration)
{
	WipeState *wipe;
	if(_CheckFlag(FLAG_ID_MAKE(1, 11)) && boardTutorialF) {
		return;
	}
	wipe = &wipeData;
	if(wipe->stat) {
		/* v17z219: MP7 games fade out for 60 frames and ask for the fade in on their own frame 60.
		   MP4 runs objects before WipeExecAlways, so the fade out still counts as running on that
		   frame and MP4 dropped the fade in: the winner screen stayed white (Kart Wheeled, Easy
		   Pickings, Buzzstormer, Battery Ram, Hop-O-Matic 4000). In an MP7 overlay a fade in may
		   replace a fade out that is still running, like on MP7. */
		if(!(mode == WIPE_MODE_IN && wipe->mode == WIPE_MODE_OUT && omMp7OvlNow())) {
			return;
		}
	}
	if(omMp7OvlNow() && type > WIPE_TYPE_DUMMY) {
		/* MP7 wipe types above 2 (type 5 on the winner screens) do not exist in MP4 */
		type = WIPE_TYPE_NORMAL;
	}
	if(mode == WIPE_MODE_IN || mode == WIPE_MODE_OUT) {
		if(mode == WIPE_MODE_IN) {
			wipeFadeInF = TRUE;
			wipeLoadingActive = 0;
		}
		wipe->mode = mode;
		wipe->stat = 1;
		if(type >= 0) {
			wipe->type = type;
		}
		if(duration > 0) {
			wipe->duration = duration;
		} else {
			if(mode == WIPE_MODE_IN) {
				wipe->duration = 30.0f;
			} else {
				wipe->duration = 30.0f;
			}
		}
		wipe->time = 0;
	}
}

void WipeColorSet(u8 r, u8 g, u8 b)
{
	#if VERSION_PAL
	if(r > 160 && g > 160 && b > 160) {
		r = g = b = 160;
	}
	#endif
	wipeData.color.r = r;
	wipeData.color.g = g;
	wipeData.color.b = b;
}

u8 WipeStatGet(void)
{
	return wipeData.stat;
}

static s32 WipeDummyFade(void)
{
	return 0;
}

static s32 WipeNormalFade(void)
{
	u8 alpha;
	WipeState *wipe = &wipeData;
	if(wipe->duration == 0) {
		return 0;
	}
	alpha = (wipe->time/wipe->duration)*255.0f;
	switch(wipe->mode) {
		case WIPE_MODE_IN:
			wipe->color.a = 255-alpha;
			break;
			
		case WIPE_MODE_OUT:
			wipe->color.a = alpha;
			break;
			
		default:
			return 0;
	}
	WipeColorFill(wipe->color);
	if(wipe->time >= wipe->duration) {
		return 0;
	} else {
		return 1;
	}
}

static void WipeColorFill(GXColor color)
{
	static GXColor colorN = { 0xFF, 0xFF, 0xFF, 0xFF };
	Mtx44 proj;
	Mtx modelview;
	WipeState *wipe;
	u16 ulx, lrx, uly, lry;
	wipe = &wipeData;
	ulx = (s32)wipe->x;
	lrx = wipe->x+wipe->w;
	uly = (s32)wipe->y;
	lry = wipe->x+wipe->h+1;
	MTXOrtho(proj, uly, lry, ulx, lrx, 0, 10);
	GXSetProjection(proj, GX_ORTHOGRAPHIC);
	MTXIdentity(modelview);
	GXLoadPosMtxImm(modelview, GX_PNMTX0);
	GXSetCurrentMtx(GX_PNMTX0);
	GXSetViewport(0, 0, wipe->w, wipe->h+1, 0, 1);
	GXSetScissor(0, 0, wipe->w, wipe->h+1);
	GXClearVtxDesc();
	GXSetChanMatColor(GX_COLOR0A0, color);
	GXSetNumChans(1);
	GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_NONE, GX_AF_NONE);
	GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
	GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
	GXSetNumTexGens(0);
	GXSetNumTevStages(1);
	GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
	GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_U16, 0);
	GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
	GXSetAlphaUpdate(GX_FALSE);
	GXSetColorUpdate(GX_TRUE);
	GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
	GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
	GXBegin(GX_QUADS, GX_VTXFMT0, 4);
	GXPosition2u16(ulx, uly);
	GXPosition2u16(lrx, uly);
	GXPosition2u16(lrx, lry);
	GXPosition2u16(ulx, lry);
	GXEnd();
	GXSetChanMatColor(GX_COLOR0A0, colorN);
}

static s32 WipeCrossFade(void)
{
	u32 size;
	u8 alpha;
	WipeState *wipe = &wipeData;
	if(wipe->duration == 0) {
		return 0;
	}
	if(wipe->copy_data == NULL) {
		size = GXGetTexBufferSize(wipe->w, wipe->h, GX_TF_RGB565, GX_FALSE, 0);
		#ifdef TARGET_PC
		wipe->copy_data = BowserHook_WipeCopyAlloc(HEAP_MODEL, size, 0x20000000);
#else
		wipe->copy_data = HuMemDirectMallocNum(HEAP_MODEL, size, 0x20000000);
#endif
		if(wipe->copy_data == NULL) {
			return WipeNormalFade();
		}
		GXSetTexCopySrc(wipe->x, wipe->y, wipe->w, wipe->h);
		GXSetTexCopyDst(wipe->w, wipe->h, GX_TF_RGB565, GX_FALSE);
		#ifdef TARGET_PC
		BowserHook_WipeCopyTex(wipe->copy_data, GX_FALSE);
#else
		GXCopyTex(wipe->copy_data, GX_FALSE);
#endif
		DCStoreRangeNoSync(wipe->copy_data, size);
	}
	alpha = (wipe->time/wipe->duration)*255.0f;
	switch(wipe->mode) {
		case WIPE_MODE_IN:
			wipe->color.a = 255-alpha;
			break;
			
		case WIPE_MODE_OUT:
			wipe->color.a = alpha;
			break;
			
		default:
			return 0;
	}
	WipeFrameStill(wipe->color);
	if(wipe->time >= wipe->duration) {
		return 0;
	} else {
		return 1;
	}
}

static void WipeFrameStill(GXColor color)
{
	GXTexObj tex;
	static GXColor colorN = { 0xFF, 0xFF, 0xFF, 0xFF };
	Mtx44 proj;
	Mtx modelview, temp;
	WipeState *wipe;
	u16 ulx, lrx, uly, lry;
	wipe = &wipeData;
	ulx = (s32)wipe->x;
	lrx = wipe->x+wipe->w;
	uly = (s32)wipe->y;
	lry = wipe->x+wipe->h+1;
	MTXOrtho(proj, uly, lry, ulx, lrx, 0, 10);
	GXSetProjection(proj, GX_ORTHOGRAPHIC);
	MTXIdentity(modelview);
	GXLoadPosMtxImm(modelview, GX_PNMTX0);
	GXSetCurrentMtx(GX_PNMTX0);
	GXSetViewport(0, 0, wipe->w, wipe->h+1, 0, 1);
	GXSetScissor(0, 0, wipe->w, wipe->h+1);
	GXClearVtxDesc();
	GXSetNumChans(1);
	GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 1, GX_DF_CLAMP, GX_AF_SPOT);
	GXSetNumTexGens(1);
	GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
	GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
	
	GXSetNumTevStages(2);
	GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_C0, GX_CC_CPREV, GX_CC_ZERO);
	GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
	GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_APREV, GX_CA_A0, GX_CA_ZERO);
	GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
	GXSetTevColor(GX_TEVSTAGE1, color);
	GXSetChanAmbColor(GX_COLOR0A0, colorN);
	GXSetChanMatColor(GX_COLOR0A0, colorN);
	GXInitTexObj(&tex, wipe->copy_data, wipe->w, wipe->h, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, GX_FALSE);
	GXLoadTexObj(&tex, GX_TEXMAP0);
	GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
	GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
	GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_U16, 0);
	GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
	GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
	MTXIdentity(temp);
	GXLoadPosMtxImm(temp, GX_PNMTX0);
	GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
	GXSetAlphaUpdate(GX_FALSE);
	GXSetColorUpdate(GX_TRUE);
	GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
	GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
	GXBegin(GX_QUADS, GX_VTXFMT0, 4);
	GXPosition2u16(ulx, uly);
	GXTexCoord2f32(0, 0);
	GXPosition2u16(lrx, uly);
	GXTexCoord2f32(1, 0);
	GXPosition2u16(lrx, lry);
	GXTexCoord2f32(1, 1);
	GXPosition2u16(ulx, lry);
	GXTexCoord2f32(0, 1);
	GXEnd();
	GXSetChanMatColor(GX_COLOR0A0, colorN);
#ifdef TARGET_PC
  	GXDestroyTexObj(&tex);
#endif
}

static void WipeLoadingDraw(void)
{
	static GXColor colorN = { 0xFF, 0xFF, 0xFF, 0xFF };
	Mtx44 proj;
	Mtx modelview;
	WipeState *wipe;
	float ulx, lrx, uly, lry;
	float px, py, pw, ph;
	float cx, cy, rOut, rIn;
	float baseDeg, pulse, rad, r;
	float bx, by, bw, bh, segW, phase, segX;
	s32 i, savedColor, len;
	float txtScale;

	wipe = &wipeData;
	ulx = (float)wipe->x;
	lrx = (float)(wipe->x + wipe->w);
	uly = (float)wipe->y;
	lry = (float)(wipe->y + wipe->h + 1);

	MTXOrtho(proj, uly, lry, ulx, lrx, 0.0f, 10.0f);
	GXSetProjection(proj, GX_ORTHOGRAPHIC);
	MTXIdentity(modelview);
	GXLoadPosMtxImm(modelview, GX_PNMTX0);
	GXSetCurrentMtx(GX_PNMTX0);
	GXSetViewport(0.0f, 0.0f, (float)wipe->w, (float)(wipe->h + 1), 0.0f, 1.0f);
	GXSetScissor(0, 0, wipe->w, wipe->h + 1);

	GXClearVtxDesc();
	GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
	GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
	GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_F32, 0);
	GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
	GXSetNumChans(1);
	GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);
	GXSetNumTexGens(0);
	GXSetNumTevStages(1);
	GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
	GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
	GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
	GXSetAlphaUpdate(GX_FALSE);
	GXSetColorUpdate(GX_TRUE);
	GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
	GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
	GXSetCullMode(GX_CULL_NONE);

	/* Bottom-right panel safely inside overscan margin */
	pw = 196.0f;
	ph = 56.0f;
	px = (float)wipe->w - pw - 32.0f;
	py = (float)wipe->h - ph - 28.0f;

	/* Subtle golden outer border + dark translucent backdrop */
	GXBegin(GX_QUADS, GX_VTXFMT0, 8);
	GXPosition2f32(px - 1.5f, py - 1.5f);
	GXColor4u8(240, 195, 60, 210);
	GXPosition2f32(px + pw + 1.5f, py - 1.5f);
	GXColor4u8(240, 195, 60, 210);
	GXPosition2f32(px + pw + 1.5f, py + ph + 1.5f);
	GXColor4u8(180, 125, 20, 210);
	GXPosition2f32(px - 1.5f, py + ph + 1.5f);
	GXColor4u8(180, 125, 20, 210);

	GXPosition2f32(px, py);
	GXColor4u8(16, 20, 36, 224);
	GXPosition2f32(px + pw, py);
	GXColor4u8(16, 20, 36, 224);
	GXPosition2f32(px + pw, py + ph);
	GXColor4u8(8, 10, 20, 236);
	GXPosition2f32(px, py + ph);
	GXColor4u8(8, 10, 20, 236);
	GXEnd();

	/* Rotating 5-pointed Mario Party Star (rim + bright gold faceted core) */
	cx = px + 30.0f;
	cy = py + 28.0f;
	baseDeg = (float)(wipeLoadingFrame % 120) * 3.0f - 90.0f;
	pulse = 1.0f + 0.06f * (float)sind((float)(wipeLoadingFrame % 60) * 6.0f);
	rOut = 18.0f * pulse;
	rIn = 8.0f * pulse;

	/* Dark gold rim behind star */
	GXBegin(GX_TRIANGLEFAN, GX_VTXFMT0, 12);
	GXPosition2f32(cx, cy);
	GXColor4u8(150, 85, 0, 255);
	for (i = 0; i <= 10; i++) {
		rad = baseDeg + (float)i * 36.0f;
		r = ((i & 1) == 0) ? (rOut + 2.5f) : (rIn + 1.5f);
		GXPosition2f32(cx + r * (float)cosd(rad), cy + r * (float)sind(rad));
		GXColor4u8(150, 85, 0, 255);
	}
	GXEnd();

	/* Bright golden star */
	GXBegin(GX_TRIANGLEFAN, GX_VTXFMT0, 12);
	GXPosition2f32(cx, cy);
	GXColor4u8(255, 252, 190, 255);
	for (i = 0; i <= 10; i++) {
		rad = baseDeg + (float)i * 36.0f;
		if ((i & 1) == 0) {
			GXPosition2f32(cx + rOut * (float)cosd(rad), cy + rOut * (float)sind(rad));
			GXColor4u8(255, 210, 35, 255);
		} else {
			GXPosition2f32(cx + rIn * (float)cosd(rad), cy + rIn * (float)sind(rad));
			GXColor4u8(255, 165, 0, 255);
		}
	}
	GXEnd();

	/* Sleek animated pulsing progress bar underneath label */
	bx = px + 58.0f;
	by = py + 35.0f;
	bw = 124.0f;
	bh = 8.0f;
	segW = 42.0f;
	i = (s32)(wipeLoadingFrame % 90);
	phase = (i < 45) ? ((float)i / 45.0f) : ((float)(90 - i) / 45.0f);
	segX = bx + 2.0f + phase * (bw - 4.0f - segW);

	GXBegin(GX_QUADS, GX_VTXFMT0, 8);
	/* Bar track */
	GXPosition2f32(bx, by);
	GXColor4u8(42, 50, 76, 255);
	GXPosition2f32(bx + bw, by);
	GXColor4u8(42, 50, 76, 255);
	GXPosition2f32(bx + bw, by + bh);
	GXColor4u8(26, 30, 48, 255);
	GXPosition2f32(bx, by + bh);
	GXColor4u8(26, 30, 48, 255);

	/* Sliding golden pulse bar */
	GXPosition2f32(segX, by + 1.5f);
	GXColor4u8(255, 200, 30, 255);
	GXPosition2f32(segX + segW, by + 1.5f);
	GXColor4u8(255, 248, 150, 255);
	GXPosition2f32(segX + segW, by + bh - 1.5f);
	GXColor4u8(255, 185, 15, 255);
	GXPosition2f32(segX, by + bh - 1.5f);
	GXColor4u8(245, 150, 0, 255);
	GXEnd();

	GXSetCullMode(GX_CULL_BACK);
	GXSetChanMatColor(GX_COLOR0A0, colorN);

	/* Label drawn right after WipeExecAlways via pfDrawFonts */
	len = 0;
	while (wipeLoadingLabel[len] != '\0') {
		len++;
	}
	txtScale = (len > 14) ? 1.0f : 1.15f;
	savedColor = fontcolor;
	fontcolor = FONT_COLOR_WHITE;
	print8((s16)(px + 58.0f), (s16)(py + 13.0f), txtScale, "\xFD\x01%s", wipeLoadingLabel);
	fontcolor = savedColor;

	wipeLoadingFrame++;
}
