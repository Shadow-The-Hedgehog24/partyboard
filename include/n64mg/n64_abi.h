/* N64 Main-Segment Engine ABI & Runtime Shim Layer for Mario Party 1/2/3.
 *
 * Bridges statically recompiled MIPS R4300i minigame overlays (N64RecompCtx /
 * N64CpuCtx in n64recomp.h) onto Mario Party 4's engine + shared n64lib +
 * universal 24-character CharHook rig system.
 *
 * Pure 7-bit ASCII C89, MWCC 1.3.2 compatible.
 */
#ifndef N64_ABI_H
#define N64_ABI_H

#include "n64mg/n64recomp.h"
#include "game/board/mp1mg.h"

/* ---- Limits & virtual pool addresses ---- */
#define N64_ABI_OBJ_MAX        160
#define N64_ABI_HMF_MAX        128
#define N64_ABI_MOT_MAX        128
#define N64_ABI_ESPR_ANM_MAX   128
#define N64_ABI_ESPR_MAX       192
#define N64_ABI_SPR_GRP_MAX    128
#define N64_ABI_SPR_MEM_MAX    32
#define N64_ABI_GFX_CB_MAX     8
#define N64_ABI_GBI_MAX_CMDS   2048
#define N64_ABI_GBI_VADDR      0x803A0000U
#define N64_ABI_GBI_BYTES      (N64_ABI_GBI_MAX_CMDS * 8U)

/* ---- Minigame kind constants (matches mp1/mp2/mp3) ---- */
#define N64_ABI_KIND_4P        0
#define N64_ABI_KIND_1V3       1
#define N64_ABI_KIND_2V2       2
#define N64_ABI_KIND_BATTLE    3
#define N64_ABI_KIND_DUEL      4
#define N64_ABI_KIND_ITEM      5
#define N64_ABI_KIND_1P        6
#define N64_ABI_KIND_BOWSER    7

/* ---- HMF model stride (identical 0xC0 across MP1/MP2/MP3) ---- */
#define N64_HMF_STRIDE         0xC0U

/* ---- Per-game N64 VRAM layout & struct offsets ---- */
typedef struct n64_abi_layout {
    s32 game;
    s32 ucode;

    /* Main-segment mapped data/BSS region */
    u32 sys_vaddr;
    u32 sys_size;

    /* Optional shared minigame library overlay (MP3 ovl_82) */
    u32 shared_vaddr;
    u32 shared_size;

    /* omObjData layout (MP1/MP2: 0x54, MP3: 0x60) */
    u32 om_obj_stride;
    u32 om_work_off;
    u32 om_data_off;
    u32 om_obj_list_ptr;
    u32 om_exit_req;
    u32 om_pause_flag;

    /* HmfModelData layout (MP1 vs MP2/MP3 field offsets) */
    u32 hmf_data_ptr;
    u32 hmf_cam_off;
    u32 hmf_attr_off;
    u32 hmf_pos_off;
    u32 hmf_rot_off;
    u32 hmf_scale_off;
    u32 hmf_mottime_off;
    u32 hmf_motspeed_off;
    u32 hmf_ptr_off;

    /* GwPlayer[4] and GwSystem */
    u32 gw_player_addr;
    u32 gw_player_stride;
    u32 gw_group_off;
    u32 gw_diff_off;
    u32 gw_pad_off;
    u32 gw_chr_off;
    u32 gw_stat_off;
    u32 gw_stat_size;
    u32 gw_coin_off;
    u32 gw_bonus_off;
    u32 gw_system_addr;

    /* Pads */
    u32 pad_btn;
    u32 pad_btn_down;
    u32 pad_btn_up;
    u32 pad_btn_old;
    u32 pad_btn_repeat;
    u32 pad_btn_dstk;
    u32 pad_stk_x;
    u32 pad_stk_y;
    u32 pad_connected;

    /* Cameras */
    u32 cam_center;
    u32 cam_rot;
    u32 cam_zoom;
    u32 cam_center_m;
    u32 cam_rot_m;
    u32 cam_zoom_m;
    u32 cam_tbl_ptr_addr;
    u32 cam_stride;
    u32 cam_eye_off;
    u32 cam_tgt_off;
    u32 cam_up_off;
    u32 cam_fov_off;
    u32 cam_mtx_off;

    /* Graphics & esprites */
    u32 gfx_pos_addr;
    u32 gfx_active_addr;
    u32 espr_slots_ptr;

    /* Shared player-library globals */
    u32 player_objs_addr;
    u32 player_cnt_addr;
    u32 player_flags_addr;
    u32 player_pause_addr;

    /* MainFS character model folder range (upper 16 bits of dataNum) */
    s32 char_dir_min;
    s32 char_dir_max;
} N64AbiLayout;

/* ---- Tracked simulated N64 omObjData slot ---- */
typedef struct n64_abi_obj {
    u8 used;
    s8 player_idx;      /* 0..3 if bound to N64Player, else -1 */
    s16 idx;
    s16 prio;
    s16 prev;
    s16 next;
    u16 mdlcnt;
    u16 mtncnt;
    u32 obj_vaddr;      /* virtual address of N64 omObjData in heap */
    u32 func_vaddr;     /* cached N64 function pointer */
    u32 model_vaddr;    /* virtual address of s16 model[mdlcnt] */
    u32 motion_vaddr;   /* virtual address of s16 motion[mtncnt] */
    N64Obj host_obj;    /* shadow host N64Obj for N64Player* bridge */
    s16 custom_mot[N64_PLAYER_MOT_MAX];
    u8 custom_mot_loop[N64_PLAYER_MOT_MAX];
    s16 custom_mot_state;
} N64AbiObj;

/* ---- Tracked N64 HMF model slot (0..127) ---- */
typedef struct n64_abi_hmf {
    u8 used;
    u8 is_char;
    u8 is_dl;
    u8 dl_type;         /* ModelCreateDL type (2=direct 2D/3D DL, 4=Gfx** table) */
    s8 player_idx;      /* 0..3 or -1 */
    s8 char_no;         /* MP4 character ID (0..23 / custom / guest) */
    s8 hook_char;       /* CharHook parent char_no or -1 */
    s8 hook_slot;       /* CharHook slot or -1 */
    s16 mp4_mdl;        /* real MP4 HU3DMODELID */
    s16 cur_mot;        /* current MP4 motion ID */
    s16 embed_mot;      /* original embedded Hu3DMotion ID or -1 */
    u8 last_ram_mot_id;
    u8 last_ram_mot_flag;
    u8 last_ram_shift_id;
    f32 last_ram_mot_time;
    f32 last_ram_mot_spd;
    u32 last_attr;      /* last synced attr bitfield */
    u32 dl_hdr_vaddr;   /* 0x80B HmfData header for ModelCreateDL */
    u32 dl_mtx_vaddr;   /* 0x40B staged fixed Mtx for ModelCreateDL */
    u32 col_vtx_vaddr;  /* N64 heap s16[3] vertex array for SpatialGrid */
    u32 col_poly_vaddr; /* N64 heap 8B/tri polygon array (u16 hdr, s16 i0,i1,i2) */
    u16 col_poly_cnt;   /* triangle count in col_poly_vaddr */
    s32 n64_num;        /* original N64 dataNum */
} N64AbiHmf;

/* ---- Tracked N64 Gfx hook callback ---- */
typedef struct n64_abi_gfx_cb {
    u8 used;
    u8 flags;
    s16 hmf_id;
    u32 func_vaddr;
} N64AbiGfxCb;

/* ---- Tracked standard HuSpr group ---- */
typedef struct n64_abi_spr_grp {
    u8 used;
    u8 draw_no;
    s16 mp4_grp;
    s16 count;
    s16 member_spr[N64_ABI_SPR_MEM_MAX];
    s16 member_anm[N64_ABI_SPR_MEM_MAX];
    s16 member_parent[N64_ABI_SPR_MEM_MAX];
    f32 member_x[N64_ABI_SPR_MEM_MAX];
    f32 member_y[N64_ABI_SPR_MEM_MAX];
    f32 member_sx[N64_ABI_SPR_MEM_MAX];
    f32 member_sy[N64_ABI_SPR_MEM_MAX];
    u8 member_anim_mode[N64_ABI_SPR_MEM_MAX];
    u8 member_anim_stat[N64_ABI_SPR_MEM_MAX];
    u16 member_anim_tick[N64_ABI_SPR_MEM_MAX];
    u32 spr_vaddr[N64_ABI_SPR_MEM_MAX];
} N64AbiSprGrp;

/* ---- Tracked raw ImgPack esprite ---- */
typedef struct n64_abi_espr_anm {
    u8 used;
    u32 file_vaddr;
    u32 anm_vaddr;
    u32 pic_vaddr;
    u32 pal_vaddr;
    u16 frame_cnt;
    u16 bpp;
} N64AbiEsprAnm;

typedef struct n64_abi_espr {
    u8 used;
    s16 anm_id;
    s16 prio;
    u16 attr;
    s16 mp4_spr_grp;
    u32 hu_spr_vaddr;
} N64AbiEspr;

/* ---- MP3/MP2 shared minigame flow bridge state ---- */
typedef struct n64_abi_flow {
    u8 active;
    u8 timer_shown;
    u16 state_time;
    u16 start_time;
    u16 play_time;
    u16 finish_time;
    u16 result_time;
    u16 result_delay;
    s16 start_seq;
    s16 start_seq_time;
    u32 flow_vaddr;
} N64AbiFlow;

/* ---- Master ABI runtime state ---- */
typedef struct n64_abi_state {
    N64RecompCtx *mem;
    N64CpuCtx *cpu;
    const N64AbiLayout *layout;

    s32 game;
    s32 ovl_id;
    s32 kind;
    s32 initialized;
    s32 ended;
    s32 cam_multi_used;

    /* Mapped host segments */
    u8 *sys_host;
    u8 *shared_host;
    u8 *gbi_host;

    /* Virtual addresses of engine tables inside N64 heap */
    u32 obj_pool_vaddr;
    u32 hmf_pool_vaddr;
    u32 hmf_dummy_pool_vaddr;
    u32 hmf_sub_dummy_vaddr;
    u32 espr_slots_vaddr;
    u32 cam_pool_vaddr;

    /* Object manager */
    N64AbiObj objs[N64_ABI_OBJ_MAX];
    s16 obj_first;
    s16 obj_last;
    s16 obj_max;

    /* HMF models & motions */
    N64AbiHmf hmfs[N64_ABI_HMF_MAX];
    s16 mot_ids[N64_ABI_MOT_MAX];
    s32 mot_count;

    /* Sprites & esprites */
    N64AbiEsprAnm espr_anms[N64_ABI_ESPR_ANM_MAX];
    s32 espr_anm_cnt;
    N64AbiEspr esprs[N64_ABI_ESPR_MAX];
    s32 espr_cnt;
    N64AbiSprGrp spr_grps[N64_ABI_SPR_GRP_MAX];
    ANIMDATA *spr_anms[N64_ABI_SPR_GRP_MAX];
    s32 spr_anm_cnt;

    /* Gfx callbacks */
    N64AbiGfxCb gfx_cbs[N64_ABI_GFX_CB_MAX];

    /* Shared flow state (MP3 ovl_82 / MP2) */
    N64AbiFlow flow;

    /* Diagnostic counter for unmapped syscalls */
    u32 unknown_call_cnt;
    u32 unknown_last_addr;
} N64AbiState;

/* ---- Public Lifecycle & Dispatch API (n64_abi_common.c) ---- */
void N64AbiRun(s32 game, s32 ovl_id, u32 entry_addr);
void N64AbiRunEx(s32 game, s32 ovl_id, s32 kind, u32 entry_addr);
s32 N64AbiInit(N64RecompCtx *mem, N64CpuCtx *cpu, s32 game, s32 ovl_id, s32 kind);
void N64AbiShutdown(void);
void N64AbiSyncIn(void);
void N64AbiSyncOut(void);
void N64AbiTick(void);
void N64AbiCallSys(N64CpuCtx *ctx, u32 addr);
N64AbiState *N64AbiStateGet(void);

/* ---- Per-game layouts & dispatchers (mp1_abi.c / mp2_abi.c / mp3_abi.c) ---- */
const N64AbiLayout *Mp1AbiLayoutGet(void);
const N64AbiLayout *Mp2AbiLayoutGet(void);
const N64AbiLayout *Mp3AbiLayoutGet(void);
void Mp1AbiInit(N64AbiState *st);
void Mp2AbiInit(N64AbiState *st);
void Mp3AbiInit(N64AbiState *st);
s32 Mp1AbiCall(N64CpuCtx *ctx, u32 addr);
s32 Mp2AbiCall(N64CpuCtx *ctx, u32 addr);
s32 Mp3AbiCall(N64CpuCtx *ctx, u32 addr);

/* ---- Shared ABI primitive implementations (n64_abi_common.c) ---- */
/* Register helpers: $a0..$a3 = r[4..7], $v0 = r[2], $f12/$f14/$f0 */
u32 N64AbiArgStack32(N64CpuCtx *ctx, s32 stack_index);
f32 N64AbiArgF32(N64CpuCtx *ctx, s32 fpr_reg, s32 gpr_reg);

/* Object manager */
void N64Abi_omInitObjMan(N64CpuCtx *ctx);
void N64Abi_omAddObj(N64CpuCtx *ctx);
void N64Abi_omDelObj(N64CpuCtx *ctx);
void N64Abi_omSetStat(N64CpuCtx *ctx);
void N64Abi_omSetStatBit(N64CpuCtx *ctx);
void N64Abi_omResetStatBit(N64CpuCtx *ctx);
void N64Abi_omSetTra(N64CpuCtx *ctx);
void N64Abi_omSetRot(N64CpuCtx *ctx);
void N64Abi_omSetSca(N64CpuCtx *ctx);
void N64Abi_omPrcCreate(N64CpuCtx *ctx);
void N64Abi_omPrcKill(N64CpuCtx *ctx);
void N64Abi_HuPrcChildWatch(N64CpuCtx *ctx);
void N64Abi_omOvlReturnEx(N64CpuCtx *ctx);
void N64Abi_omOutView(N64CpuCtx *ctx);
void N64Abi_omOutViewMulti(N64CpuCtx *ctx);
void N64Abi_omPauseStatGet(N64CpuCtx *ctx);
void N64Abi_omGameSysInit(N64CpuCtx *ctx);
void N64Abi_omVibrate(N64CpuCtx *ctx);

/* Models, motions, characters & CharHook */
void N64Abi_ModelCreateFile(N64CpuCtx *ctx);
void N64Abi_ModelLink(N64CpuCtx *ctx);
void N64Abi_ModelKill(N64CpuCtx *ctx);
void N64Abi_ModelPosSet(N64CpuCtx *ctx);
void N64Abi_ModelRotSet(N64CpuCtx *ctx);
void N64Abi_ModelScaleSet(N64CpuCtx *ctx);
void N64Abi_ModelAttrSet(N64CpuCtx *ctx);
void N64Abi_ModelCamSet(N64CpuCtx *ctx);
void N64Abi_ModelAlphaSet(N64CpuCtx *ctx);
void N64Abi_ModelColorSet(N64CpuCtx *ctx);
void N64Abi_ModelUVScroll(N64CpuCtx *ctx);
void N64Abi_ModelObjUVScroll(N64CpuCtx *ctx);
void N64Abi_TexAnimCreateFile(N64CpuCtx *ctx);
void N64Abi_TexAnimCreateFromPtr(N64CpuCtx *ctx);
void N64Abi_TexAnimAttach(N64CpuCtx *ctx);
void N64Abi_TexAnimFrameSet(N64CpuCtx *ctx);
void N64Abi_TexAnimAttrSet(N64CpuCtx *ctx);
void N64Abi_TexAnimKill(N64CpuCtx *ctx);
void N64Abi_CamGfxEmit(N64CpuCtx *ctx);
void N64Abi_Hu3DAnimCreate(N64CpuCtx *ctx);
void N64Abi_Hu3DAnimCreateFile(N64CpuCtx *ctx);
void N64Abi_Hu3DAnimDup(N64CpuCtx *ctx);
void N64Abi_PlayerMotionSwap(u32 obj_vaddr, s32 idxA, s32 idxB);
void Mp3WinShutdown(void);
void N64Abi_ObjMotionLoad(N64CpuCtx *ctx);
void N64Abi_CharMotNumGet(N64CpuCtx *ctx);
void N64Abi_MotionSet(N64CpuCtx *ctx);
void N64Abi_MotionShiftSet(N64CpuCtx *ctx);
void N64Abi_MotionTimeSet(N64CpuCtx *ctx);
void N64Abi_MotionTimeGet(N64CpuCtx *ctx);
void N64Abi_MotionLenGet(N64CpuCtx *ctx);
void N64Abi_MotionIdGet(N64CpuCtx *ctx);
void N64Abi_MotionEndCheck(N64CpuCtx *ctx);
void N64Abi_MotionAttrSet(N64CpuCtx *ctx);
void N64Abi_MotionSpeedSet(N64CpuCtx *ctx);
void N64Abi_MotCacheCreate(N64CpuCtx *ctx);
void N64Abi_MotCachePose(N64CpuCtx *ctx);

/* Universal 24-character Player Library + CharHook */
void N64Abi_PlayerLibInit(N64CpuCtx *ctx);
void N64Abi_PlayerCreate(N64CpuCtx *ctx);
void N64Abi_PlayerMotionRegister(N64CpuCtx *ctx);
void N64Abi_PlayerMotionSet(N64CpuCtx *ctx);
void N64Abi_PlayerUpdate(N64CpuCtx *ctx);
void N64Abi_PlayerMotionTimeGet(N64CpuCtx *ctx);
void N64Abi_PlayerMotionLenGet(N64CpuCtx *ctx);
void N64Abi_PlayerFlagSet(N64CpuCtx *ctx);
void N64Abi_PlayerFlagGet(N64CpuCtx *ctx);
s32 N64Abi_PlayerPropAttach(s32 player_idx, s32 hook_slot, s16 prop_hmf_id,
                            const Vec *pos_ofs, const Vec *rot_ofs);
s32 N64Abi_PlayerBonePosGet(s32 player_idx, s32 hook_slot, Vec *out_pos);
s32 N64Abi_PlayerBoneMtxGet(s32 player_idx, s32 hook_slot, Mtx out_mtx);

/* Esprites, Standard Sprites & Gfx hooks */
void N64Abi_EsprReadFile(N64CpuCtx *ctx);
void N64Abi_InitEspriteSlot(N64CpuCtx *ctx);
void N64Abi_EsprDispOn(N64CpuCtx *ctx);
void N64Abi_EsprDispOff(N64CpuCtx *ctx);
void N64Abi_EsprPosSet(N64CpuCtx *ctx);
void N64Abi_EsprScaleSet(N64CpuCtx *ctx);
void N64Abi_EsprAttrSet(N64CpuCtx *ctx);
void N64Abi_EsprAttrReset(N64CpuCtx *ctx);
void N64Abi_EsprPrioSet(N64CpuCtx *ctx);
void N64Abi_EsprSpeedSet(N64CpuCtx *ctx);
void N64Abi_EsprBankSet(N64CpuCtx *ctx);
void N64Abi_HuSprGrpCreate(N64CpuCtx *ctx);
void N64Abi_HuSprAnimRead(N64CpuCtx *ctx);
void N64Abi_HuSprMemberSet(N64CpuCtx *ctx);
void N64Abi_HuSprPosSet(N64CpuCtx *ctx);
void N64Abi_HuSprZRotSet(N64CpuCtx *ctx);
void N64Abi_HuSprScaleSet(N64CpuCtx *ctx);
void N64Abi_HuSpr3DPosScaleSet(N64CpuCtx *ctx);
void N64Abi_HuSprBankSet(N64CpuCtx *ctx);
void N64Abi_HuSprPriSet(N64CpuCtx *ctx);
void N64Abi_HuSprAttrSet(N64CpuCtx *ctx);
void N64Abi_HuSprAttrReset(N64CpuCtx *ctx);
void N64Abi_HuSprTPLvlSet(N64CpuCtx *ctx);
void N64Abi_HuSprColorSet(N64CpuCtx *ctx);
void N64Abi_HuSprColorAlphaSet(N64CpuCtx *ctx);
void N64Abi_HuSprSpeedSet(N64CpuCtx *ctx);
void N64Abi_HuSprReset(N64CpuCtx *ctx);
void N64Abi_HuSprAnimStep(N64CpuCtx *ctx);
void N64Abi_HuSprAnimGet(N64CpuCtx *ctx);
void N64Abi_HuSprGrpGet(N64CpuCtx *ctx);
void N64Abi_HuSprGet(N64CpuCtx *ctx);
void N64Abi_GfxHookCreate(N64CpuCtx *ctx);

/* Cameras, Lighting, HUD, Flow & Wipes */
void N64Abi_CamCreate(N64CpuCtx *ctx);
void N64Abi_CamPerspectiveSet(N64CpuCtx *ctx);
void N64Abi_ScissorSet(N64CpuCtx *ctx);
void N64Abi_ViewportSet(N64CpuCtx *ctx);
void N64Abi_LightDirSet(N64CpuCtx *ctx);
void N64Abi_GMesCreate(N64CpuCtx *ctx);
void N64Abi_GMesStatGet(N64CpuCtx *ctx);
void N64Abi_GMesTimerSet(N64CpuCtx *ctx);
void N64Abi_GMesTimerKill(N64CpuCtx *ctx);
void N64Abi_WipeCreateIn(N64CpuCtx *ctx);
void N64Abi_WipeCreateOut(N64CpuCtx *ctx);
void N64Abi_WipeStatGet(N64CpuCtx *ctx);
void N64Abi_WipeColorSet(N64CpuCtx *ctx);
void N64Abi_MgFlowInit(N64CpuCtx *ctx);
void N64Abi_MgFlowStateGet(N64CpuCtx *ctx);
void N64Abi_MgFlowTimerGet(N64CpuCtx *ctx);
void N64Abi_MgFlowStateSet(N64CpuCtx *ctx);
void N64Abi_MgFlowNext(N64CpuCtx *ctx);
void N64Abi_MgFlowResultDelaySet(N64CpuCtx *ctx);
void N64Abi_MgFlowMain(N64CpuCtx *ctx);

/* Audio */
void N64Abi_FXPlay(N64CpuCtx *ctx);
void N64Abi_FXStop(N64CpuCtx *ctx);
void N64Abi_FXVolSet(N64CpuCtx *ctx);
void N64Abi_FXPitchSet(N64CpuCtx *ctx);
void N64Abi_FXFadeOut(N64CpuCtx *ctx);
void N64Abi_FXAllFadeOut(N64CpuCtx *ctx);
void N64Abi_FXPlayerPlay(N64CpuCtx *ctx);
void N64Abi_CharFXPlay(N64CpuCtx *ctx);
void N64Abi_CharFXPlayerPlay(N64CpuCtx *ctx);
void N64Abi_VoicePlay(N64CpuCtx *ctx);
void N64Abi_PlayerCheer(N64CpuCtx *ctx);
void N64Abi_SeqPlay(N64CpuCtx *ctx);
void N64Abi_SeqStop(N64CpuCtx *ctx);
void N64Abi_SeqFadeOut(N64CpuCtx *ctx);
void N64Abi_SeqPause(N64CpuCtx *ctx);
void N64Abi_SeqResume(N64CpuCtx *ctx);

/* Memory, Data, Math, Libc & OS */
void N64Abi_MemAlloc(N64CpuCtx *ctx);
void N64Abi_MemAllocTag(N64CpuCtx *ctx);
void N64Abi_MemFree(N64CpuCtx *ctx);
void N64Abi_DataRead(N64CpuCtx *ctx);
void N64Abi_DataFree(N64CpuCtx *ctx);
void N64Abi_GwFlagCheck(N64CpuCtx *ctx);
void N64Abi_sindf(N64CpuCtx *ctx);
void N64Abi_sind(N64CpuCtx *ctx);
void N64Abi_cosdf(N64CpuCtx *ctx);
void N64Abi_sinf(N64CpuCtx *ctx);
void N64Abi_cosf(N64CpuCtx *ctx);
void N64Abi_tanf(N64CpuCtx *ctx);
void N64Abi_atan2df(N64CpuCtx *ctx);
void N64Abi_atan2f(N64CpuCtx *ctx);
void N64Abi_sqrtf(N64CpuCtx *ctx);
void N64Abi_fmodf(N64CpuCtx *ctx);
void N64Abi_AngleWrap360(N64CpuCtx *ctx);
void N64Abi_rand8(N64CpuCtx *ctx);
void N64Abi_rand16(N64CpuCtx *ctx);
void N64Abi_VecSet(N64CpuCtx *ctx);
void N64Abi_VecCopy(N64CpuCtx *ctx);
void N64Abi_VecAdd(N64CpuCtx *ctx);
void N64Abi_VecSub(N64CpuCtx *ctx);
void N64Abi_guTranslateF(N64CpuCtx *ctx);
void N64Abi_guTranslate(N64CpuCtx *ctx);
void N64Abi_guRotateRPYF(N64CpuCtx *ctx);
void N64Abi_guMtxCatF(N64CpuCtx *ctx);
void N64Abi_guMtxCatL(N64CpuCtx *ctx);
void N64Abi_guMtxL2F(N64CpuCtx *ctx);
void N64Abi_guMtxF2L(N64CpuCtx *ctx);
void N64Abi_guLookAtF(N64CpuCtx *ctx);
void N64Abi_MtxCopyF(N64CpuCtx *ctx);
void N64Abi_memset(N64CpuCtx *ctx);
void N64Abi_bzero(N64CpuCtx *ctx);
void N64Abi_memcpy(N64CpuCtx *ctx);
void N64Abi_bcopy(N64CpuCtx *ctx);
void N64Abi_strlen(N64CpuCtx *ctx);
void N64Abi_strcpy(N64CpuCtx *ctx);
void N64Abi_sprintf(N64CpuCtx *ctx);
void N64Abi_osVirtualToPhysical(N64CpuCtx *ctx);
void N64Abi_osGetTime(N64CpuCtx *ctx);
void N64Abi_osGetCount(N64CpuCtx *ctx);
void N64Abi_osSyncPrintf(N64CpuCtx *ctx);
void N64Abi_SpatialGridAlloc(N64CpuCtx *ctx);
void N64Abi_SpatialGridQueryInit(N64CpuCtx *ctx);
void N64Abi_SpatialGridQueryNext(N64CpuCtx *ctx);
u8 N64Abi_Mp2StageColGet(u32 obj_vaddr, u32 stage_id);
void N64Abi_Mp2StageRpyBasis(f32 rx_deg, f32 ry_deg, f32 rz_deg, Vec *r0, Vec *r1, Vec *r2);
s32 N64Abi_Mp2StagePolyGroundQuery(N64CpuCtx *ctx, u32 sobj, f32 qx, f32 qy, f32 qz, f32 *out_y, Vec *out_nrm);
s32 N64Abi_Mp2StagePolyWallPush(N64CpuCtx *ctx, u32 sobj, f32 sx, f32 sy, f32 sz, f32 srad, f32 *out_wx, f32 *out_wz);
void N64Abi_Mp2PlayerMotTick(N64CpuCtx *ctx);
void N64Abi_DynVtxAttach(N64CpuCtx *ctx, s16 hmf_id);
void N64Abi_DynVtxColorAttach(N64CpuCtx *ctx, s16 hmf_id);
void N64Abi_M249AttachFlag(N64CpuCtx *ctx);
void N64Abi_ModelFlipWinding(N64CpuCtx *ctx);
void N64Abi_ModelSubObjVtxColorSet(N64CpuCtx *ctx);
void N64Abi_ModelTexSwap(N64CpuCtx *ctx);
void N64Abi_PlayerAnimAttach(N64CpuCtx *ctx);
void N64Abi_PlayerAnimAttachSlot(N64CpuCtx *ctx);

#endif
