/* Undersea Dream (Mario Party 5 board 4), MP5 boards thread 12-21: MP5's own board code, w04Dll world04 of the MP5
   disc (dll/w04Dll.rel; asm only in the MP5 decomp github.com/mariopartyrd/marioparty5 @721f6ce, names from its
   dtk split), turned into C with m2c and checked by hand against the asm. mp5board/mb5.h maps its MP5 board engine
   calls onto the MP4 engine (mp5engine.c, mp5eng_undersea.c). Changes from MP5 are marked "MP5 port". */
#include "mp5board/mb5.h"
#include "mp5board/datanum/board.h"
#include "mp5board/datanum/capsule.h"
#include "mp5board/datanum/charmot.h"
#include "mp5board/messdir_enum.h"
#include "game/board/mp5board.h"
#include "mp5board/board/pad.h"
#include "mp5board/board/pause.h"
#include "game/hsfex.h"
#include "game/minigame_seq.h"

/* MP5 port: the decomp has no w04 / board_w04 number headers */
#define W04_DATA(n) DATANUM(DATA_w04, (n))
#define W04_MESS(n) MESSNUM(MESS_BOARD_W04, (n))
#define MB4_GUIDE_DIR DATA_guide

/* sound ids of this board (MP5 msm_se.h has no names for BD4) */
#define MSM_SE_BD4_01 1513 /* coin ride start */
#define MSM_SE_BD4_02 1514 /* dolphin ride */
#define MSM_SE_BD4_03 1515 /* whirlpool quake */
#define MSM_SE_BD4_04 1516 /* whirlpool */
#define MSM_SE_BD4_05 1517 /* whirlpool lift */
#define MSM_SE_BD4_06 1518 /* clam opens */
#define MSM_SE_BD4_07 1519 /* Cheep Cheep starts blowing */
#define MSM_SE_BD4_08 1520 /* Cheep Cheep bubbles */
#define MSM_SE_BD4_09 1521 /* dolphin jumps */

/* space flags (MP5 w04.bin space table) */
#define MB4EV_MASU_KIHON (1 << 0)      /* '?': coin ride */
#define MB4EV_MASU_KIHON_IN (1 << 1)   /* coin ride: step on */
#define MB4EV_MASU_KIHON_L (1 << 2)    /* coin ride: left end */
#define MB4EV_MASU_KIHON_R (1 << 3)    /* coin ride: right end */
#define MB4EV_MASU_IRUKA (1 << 4)      /* '?': dolphin */
#define MB4EV_MASU_IRUKA_END (1 << 5)  /* dolphin: landing space */
#define MB4EV_MASU_BLOW (1 << 6)       /* '?': whirlpool */
#define MB4EV_MASU_BLOW_IN (1 << 7)    /* whirlpool: step in */
#define MB4EV_MASU_KAISOO (1 << 8)     /* '?': clams */
#define MB4EV_MASU_PUKU2 (1 << 9)      /* passing: Cheep Cheep bubbles */

#define MB4_RANDF() (0.007874016f * (frand() & 0x7F))

typedef struct MB4_Bubble_s {
    int time; /* 0x00 */
    int num;  /* 0x04 */
    int frame; /* 0x08 */
} MB4_BUBBLE;

typedef struct MB4_CapsuleBubble_s {
    int time;      /* 0x00 */
    int num;       /* 0x04 */
    int frame;     /* 0x08 */
    int capsuleNo; /* 0x0C */
    int mdlId;     /* 0x10 */
    BOOL loopF;    /* 0x14 */
} MB4_CAPSULE_BUBBLE;

typedef struct MB4_Sakana_s {
    int mdlId;       /* 0x00: model, -1 = a particle of the fish effect */
    int effNo;       /* 0x04: particle number */
    int frame;       /* 0x08 */
    int swimAngle;   /* 0x0C */
    int targetTime;  /* 0x10 */
    int wiggleAngle; /* 0x14 */
    int wiggleTime;  /* 0x18 */
    int bubbleNum;   /* 0x1C */
    int bubbleTime;  /* 0x20 */
    int moveTime;    /* 0x24 */
    int mode;        /* 0x28 */
    BOOL dispF;      /* 0x2C */
    HuVecF center;   /* 0x30 */
    HuVecF range;    /* 0x3C */
    HuVecF target;   /* 0x48 */
    HuVecF pos;      /* 0x54 */
    HuVecF dir;      /* 0x60 */
    HuVecF rot;      /* 0x6C */
    HuVecF rotTarget; /* 0x78 */
    float speed;     /* 0x84 */
    float scale;     /* 0x88 */
    float unk8C;     /* 0x8C */
} MB4_SAKANA;

typedef struct MB4_SakanaGrp_s {
    HuVecF center; /* 0x00 */
    HuVecF range;  /* 0x0C */
    int num;       /* 0x18 */
    BOOL effF;     /* 0x1C */
    int mode;      /* 0x20 */
} MB4_SAKANA_GRP;

#define MB4_SAKANA_GRP_MAX 14
#define MB4_SAKANA_MAX 16

typedef struct MB4_Work_s {
    int mdlId[23];                /* 0x00 */
    MB4_BUBBLE playerBubble[4];   /* 0x5C */
    MB4_CAPSULE_BUBBLE capsuleBubble; /* 0x8C */
    BOOL capsuleBubbleFlag;       /* 0xA4 */
    MB4_CAPSULE_BUBBLE capsuleBubble2; /* 0xA8 */
    MB4_BUBBLE emitBubble[13];    /* 0xC0 */
    MB4_BUBBLE puku2Bubble;       /* 0x15C */
    MB4_BUBBLE irukaBubble;       /* 0x168 */
    MB4_SAKANA sakana[MB4_SAKANA_GRP_MAX][MB4_SAKANA_MAX]; /* 0x174 */
    int sakanaEffMdlId;           /* 0x7F74: the fish particles */
    int sakanaHookMdlId;          /* 0x7F78: their update hook */
} MB4_WORK;

typedef struct MB4_Coin_s {
    int mdlId;               /* 0x00 */
    int shadowMdlId;         /* 0x04 */
    BOOL activeF;            /* 0x08 */
    int mode;                /* 0x0C */
    float height;            /* 0x10 */
    int maxTime;             /* 0x14 */
    int time;                /* 0x18 */
    HuVecF pos;              /* 0x1C */
    HuVecF rot;              /* 0x28 */
    HuVecF scale;            /* 0x34 */
    HuVecF start;            /* 0x40 */
    HuVecF end;              /* 0x4C */
    HuVecF playerPos[4];     /* 0x58 */
} MB4_COIN;

#define MB4_COIN_MAX 32

typedef struct MB4_CoinEff_s {
    int mdlId;      /* 0x00 */
    int num;        /* 0x04 */
    ANIMDATA *anim; /* 0x08 */
} MB4_COINEFF;

static void MB4_MainObjUpdate(OMOBJ *obj);
static void MB4_LightSet(void);
static void MB4_LightReset(void);
static int MB4Ev_MasuHatena(int playerNo);
static int MB4Ev_MasuWalkPre(int playerNo);
static int MB4Ev_MasuWalkPost(int playerNo);
static void MB4Ev_Kihon(int playerNo);
static void MB4Ev_Iruka(int playerNo);
static void MB4Ev_Blow(int playerNo);
static void MB4Ev_Kaisoo(int playerNo);
static int MB4_MasuPathCheck(s16 id, u32 flag, s16 *linkTbl, BOOL endF);
static void MB4_CoinDispUpdate(int playerNo, int coinNum, int coinMax);
static void MB4Ev_IrukaBubbleCreate(int playerNo, HuVecF *ofs);
static void MB4Ev_PlayerBubbleCreate(int playerNo);
static void MB4_CapsuleEffHook(int capsuleNo, int type, int mdlId, BOOL flag1, BOOL flag2, BOOL flag3);
static void MB4_CapsuleBubbleUpdate(void);
static void MB4_MapViewHook(BOOL enterF);
static float MB4_AngleDiff(float a, float b);
static float MB4_AngleLerp(float target, float cur, float rate);
static float MB4_AngleLerpT(float t, float start, float end);
static void MB4_PlayerMtxSet(s16 playerNo, Mtx mtx);
static void MB4_ModelStub(HU3DMODEL *modelP);
static s16 MB4_PathLenGet(s16 masuId, s16 len);
static void MB4_BezierCalcV(HuVecF *a, HuVecF *b, HuVecF *c, HuVecF *out, float t);
static void MB4_HermiteCalcV(HuVecF *p0, HuVecF *p1, HuVecF *p2, HuVecF *p3, HuVecF *out, float t);
static float MB4_PathNextTimeGet(HuVecF *p0, HuVecF *p1, HuVecF *p2, HuVecF *p3);
static float MB4_PathTimeGet(HuVecF *p0, HuVecF *p1, HuVecF *p2, float t);
static void MB4_CoinInit(void);
static void MB4_CoinUpdate(OMOBJ *obj);
static void MB4_CoinClose(void);
static int MB4_CoinCreate(HuVecF *start, HuVecF *end, int maxTime, float height);
static int MB4_CoinNearGet(HuVecF *pos, HuVecF *coinPos, float maxDist);
static void MB4_CoinEffInit(void);
static void MB4_CoinEffUpdate(OMOBJ *obj);
static void MB4_CoinEffClose(void);
static int MB4_CoinEffCreate(HuVecF *pos, HuVecF *vel, GXColor *color, float scale, float decay, float gravity);
static void MB4_BubbleEffInit(void);
static void MB4_BubbleEffUpdate(OMOBJ *obj);
static void MB4_BubbleEffClose(void);
static int MB4_BubbleEffCreate(HuVecF *pos, int life, float scale);
static void MB4_SakanaInit(void);
static void MB4_SakanaDraw(HU3DMODEL *modelP, Mtx mtx);
static void MB4_SakanaClose(void);
static void MB4_SakanaOffsetInit(void);
static void MB4_SakanaPosInit(void);
static int MB4_SakanaCreate(s16 animBank);
static void MB4_SakanaPosSet(int effNo, float x, float y, float z);
static void MB4_SakanaOffsetSet(int effNo, float x, float y, float z);
static void MB4_SakanaLenSet(int effNo, float len);

static HuVecF mb4ev_IrukaPath[150] = {
    { -3260.0f, 1270.0f, -1300.0f },
    { -3314.356f, 1271.492f, -1062.65f },
    { -3361.814f, 1273.071f, -823.85f },
    { -3388.625f, 1274.898f, -581.99f },
    { -3371.477f, 1277.198f, -340.12f },
    { -3256.059f, 1280.269f, -130.79f },
    { -3033.134f, 1283.817f, -40.72f },
    { -2790.326f, 1290.23f, -31.25f },
    { -2548.234f, 1301.832f, -53.07f },
    { -2308.458f, 1320.273f, -90.99f },
    { -2070.666f, 1346.434f, -136.22f },
    { -1834.738f, 1382.24f, -184.49f },
    { -1600.934f, 1430.722f, -231.97f },
    { -1370.96f, 1498.833f, -273.18f },
    { -1147.314f, 1589.2f, -304.78f },
    { -934.89f, 1705.718f, -325.48f },
    { -741.696f, 1853.108f, -334.65f },
    { -581.809f, 2035.764f, -332.87f },
    { -480.824f, 2255.409f, -322.57f },
    { -486.804f, 2495.498f, -311.0f },
    { -598.449f, 2709.599f, -304.23f },
    { -775.073f, 2875.732f, -301.08f },
    { -992.903f, 2982.424f, -300.1f },
    { -1232.546f, 3014.454f, -300.0f },
    { -1465.683f, 2951.704f, -300.0f },
    { -1656.033f, 2802.635f, -300.0f },
    { -1778.269f, 2594.038f, -300.0f },
    { -1815.438f, 2354.926f, -299.86f },
    { -1782.32f, 2114.521f, -294.42f },
    { -1709.822f, 1883.671f, -270.84f },
    { -1618.333f, 1665.055f, -216.88f },
    { -1523.15f, 1464.393f, -118.87f },
    { -1441.909f, 1295.122f, 34.65f },
    { -1388.584f, 1172.842f, 237.66f },
    { -1349.713f, 1087.342f, 461.95f },
    { -1312.542f, 1025.772f, 694.48f },
    { -1265.66f, 982.637f, 929.4f },
    { -1201.722f, 950.476f, 1162.0f },
    { -1105.723f, 927.183f, 1384.12f },
    { -972.711f, 908.887f, 1586.6f },
    { -796.223f, 896.968f, 1753.2f },
    { -590.112f, 893.179f, 1881.23f },
    { -360.732f, 900.923f, 1960.69f },
    { -120.085f, 924.624f, 1978.21f },
    { 113.211f, 965.832f, 1929.49f },
    { 319.148f, 1023.986f, 1815.44f },
    { 484.826f, 1093.805f, 1652.25f },
    { 616.838f, 1169.116f, 1462.55f },
    { 711.024f, 1247.893f, 1252.81f },
    { 766.756f, 1328.137f, 1030.28f },
    { 769.365f, 1407.251f, 801.17f },
    { 701.752f, 1479.537f, 580.68f },
    { 544.818f, 1532.557f, 404.41f },
    { 332.466f, 1562.619f, 292.21f },
    { 96.365f, 1574.154f, 238.68f },
    { -146.315f, 1569.212f, 243.78f },
    { -378.574f, 1549.254f, 309.72f },
    { -584.056f, 1516.481f, 434.1f },
    { -736.108f, 1473.498f, 618.22f },
    { -844.663f, 1430.159f, 831.18f },
    { -908.087f, 1394.138f, 1063.15f },
    { -939.29f, 1369.422f, 1303.01f },
    { -935.546f, 1363.927f, 1545.9f },
    { -895.226f, 1386.526f, 1784.3f },
    { -813.158f, 1451.029f, 2002.51f },
    { -690.757f, 1561.891f, 2180.0f },
    { -538.993f, 1703.302f, 2306.2f },
    { -371.262f, 1855.287f, 2395.01f },
    { -189.231f, 2007.481f, 2448.86f },
    { 4.733f, 2151.217f, 2478.55f },
    { 214.811f, 2273.612f, 2483.52f },
    { 443.549f, 2351.796f, 2462.75f },
    { 680.212f, 2366.325f, 2412.15f },
    { 903.84f, 2314.089f, 2333.46f },
    { 1104.036f, 2215.993f, 2236.62f },
    { 1282.182f, 2090.711f, 2128.18f },
    { 1442.264f, 1950.79f, 2009.74f },
    { 1586.667f, 1804.876f, 1878.97f },
    { 1717.743f, 1659.518f, 1734.23f },
    { 1836.777f, 1520.328f, 1573.87f },
    { 1946.517f, 1390.419f, 1399.75f },
    { 2047.897f, 1271.842f, 1212.9f },
    { 2138.134f, 1164.87f, 1013.8f },
    { 2210.653f, 1069.689f, 801.96f },
    { 2259.025f, 987.097f, 578.4f },
    { 2265.702f, 924.285f, 343.84f },
    { 2226.329f, 883.431f, 107.87f },
    { 2123.892f, 874.979f, -111.65f },
    { 1976.253f, 892.501f, -303.21f },
    { 1799.48f, 928.96f, -465.93f },
    { 1606.772f, 977.256f, -606.39f },
    { 1405.264f, 1032.899f, -731.05f },
    { 1198.579f, 1093.289f, -844.6f },
    { 988.631f, 1156.891f, -950.17f },
    { 776.504f, 1222.762f, -1049.89f },
    { 562.849f, 1290.297f, -1145.19f },
    { 347.854f, 1359.367f, -1236.29f },
    { 132.24f, 1429.172f, -1325.34f },
    { -83.754f, 1499.433f, -1413.1f },
    { -300.0f, 1570.0f, -1500.0f },
    { -3100.0f, 0.0f, 3100.0f },
    { -2979.593f, 0.0f, 3150.94f },
    { -2857.969f, 0.0f, 3198.87f },
    { -2734.079f, 0.0f, 3240.51f },
    { -2607.099f, 0.0f, 3271.3f },
    { -2477.208f, 0.0f, 3284.82f },
    { -2347.127f, 0.0f, 3273.99f },
    { -2220.47f, 0.0f, 3241.87f },
    { -2096.553f, 0.0f, 3200.2f },
    { -1972.032f, 0.0f, 3160.45f },
    { -1843.824f, 0.0f, 3136.07f },
    { -1713.658f, 0.0f, 3141.51f },
    { -1586.711f, 0.0f, 3172.19f },
    { -1462.312f, 0.0f, 3212.39f },
    { -1336.747f, 0.0f, 3248.63f },
    { -1207.468f, 0.0f, 3266.2f },
    { -1077.776f, 0.0f, 3252.24f },
    { -951.905f, 0.0f, 3217.07f },
    { -827.614f, 0.0f, 3176.52f },
    { -701.099f, 0.0f, 3144.0f },
    { -571.112f, 0.0f, 3135.13f },
    { -442.428f, 0.0f, 3156.55f },
    { -317.302f, 0.0f, 3194.31f },
    { -192.745f, 0.0f, 3234.01f },
    { -65.181f, 0.0f, 3262.05f },
    { 65.181f, 0.0f, 3262.05f },
    { 192.745f, 0.0f, 3234.01f },
    { 317.301f, 0.0f, 3194.31f },
    { 442.427f, 0.0f, 3156.55f },
    { 571.112f, 0.0f, 3135.13f },
    { 701.099f, 0.0f, 3144.0f },
    { 827.614f, 0.0f, 3176.52f },
    { 951.904f, 0.0f, 3217.07f },
    { 1077.776f, 0.0f, 3252.24f },
    { 1207.468f, 0.0f, 3266.2f },
    { 1336.746f, 0.0f, 3248.63f },
    { 1462.312f, 0.0f, 3212.39f },
    { 1586.711f, 0.0f, 3172.19f },
    { 1713.657f, 0.0f, 3141.51f },
    { 1843.823f, 0.0f, 3136.07f },
    { 1972.032f, 0.0f, 3160.45f },
    { 2096.553f, 0.0f, 3200.2f },
    { 2220.47f, 0.0f, 3241.87f },
    { 2347.126f, 0.0f, 3273.99f },
    { 2477.207f, 0.0f, 3284.82f },
    { 2607.099f, 0.0f, 3271.3f },
    { 2734.079f, 0.0f, 3240.51f },
    { 2857.969f, 0.0f, 3198.87f },
    { 2979.593f, 0.0f, 3150.94f },
    { 3100.0f, 0.0f, 3100.0f },
};
static HuVecF mb4ev_KaiPosTbl[3] = {
    { 1784.0f, 190.0f, 1017.0f },
    { 1883.0f, 190.0f, 1116.0f },
    { 1983.0f, 190.0f, 1215.0f },
};
static HuVecF mb4ev_AkariPosTbl[2] = {
    { 2537.0f, 600.0f, -423.0f },
    { 1983.0f, 600.0f, -652.0f },
};
static float mb4ev_AkariRotYTbl[2] = { -92.5f, 47.5f };
static HuVecF mb4ev_SKaiPosTbl[2] = {
    { 3427.0f, 1450.0f, -1786.0f },
    { 2318.0f, 1450.0f, -2245.0f },
};
static float mb4ev_SKaiRotYTbl[2] = { -22.5f, 157.5f };
static HuVecF mb4ev_RBokPosTbl[2] = {
    { 3100.0f, -150.0f, 2450.0f },
    { -3100.0f, -150.0f, 2450.0f },
};
static float mb4ev_RBokRotYTbl[2] = { 0.0f, 0.0f };
static HuVecF mb4ev_SangoOPosTbl[3] = {
    { 835.0f, -20.0f, -490.0f },
    { 3980.0f, -50.0f, 280.0f },
    { 1112.0f, 715.0f, -2113.0f },
};
static HuVecF mb4ev_SangoORotTbl[3] = {
    { 0.0f, 36.0f, 0.0f },
    { -17.0f, -160.0f, 15.0f },
    { -91.0f, -115.0f, 87.0f },
};
static HuVecF mb4ev_YaziPosTbl[7] = {
    { -735.0f, 455.0f, -1111.0f },
    { -2240.0f, 1167.0f, -972.0f },
    { -3724.0f, 1010.0f, -1010.0f },
    { -2511.0f, 515.0f, -78.0f },
    { 2810.0f, 505.0f, -75.0f },
    { 1567.0f, 555.0f, -668.0f },
    { 1340.0f, 855.0f, -1855.0f },
};
static float mb4ev_YaziRotTbl[7] = { 0.0f, 8.0f, -12.0f, 18.0f, -22.5f, -18.0f, -35.0f };
static HuVecF mb4ev_YaziExtPosTbl[3] = {
    { -1303.0f, 7.0f, 545.0f },
    { -3212.0f, 387.0f, 406.0f },
    { 2900.0f, 105.0f, 1153.0f },
};
static float mb4ev_YaziExtRotYTbl[3] = { 35.0f, -30.0f, 0.0f };
static HuVecF mb4ev_UeYaziPosTbl[1] = {
    { 1120.0f, 455.0f, -1100.0f },
};
static float mb4ev_UeYaziUpRotYTbl[1] = { 10.0f };
static HuVecF mb4ev_HasigoPosTbl[4] = {
    { -3856.0f, 480.0f, -32.0f },
    { -2610.0f, 0.0f, 560.0f },
    { 2990.0f, 660.0f, -650.0f },
    { 3300.0f, 60.0f, 700.0f },
};
static HuVecF mb4ev_HasigoRotTbl[4] = {
    { -10.0f, -5.0f, 0.0f },
    { -5.0f, 30.0f, 0.0f },
    { -5.0f, 10.0f, 0.0f },
    { -5.0f, 15.0f, 0.0f },
};
static HuVecF mb4ev_Sango1PosTbl[3] = {
    { -3900.0f, 85.0f, 1190.0f },
    { -2580.0f, 953.0f, -2095.0f },
    { -904.0f, 367.0f, -1707.0f },
};
static HuVecF mb4ev_Sango1RotTbl[3] = {
    { 0.0f, 0.0f, 0.0f },
    { -60.0f, -135.0f, 54.0f },
    { -75.0f, -150.0f, 78.0f },
};
static float mb4ev_Sango1ScaleTbl[3] = { 1.0f, 1.0f, 0.95f };
static HuVecF mb4ev_Sango2PosTbl[2] = {
    { -609.0f, -84.0f, 174.0f },
    { -3963.0f, 397.0f, -123.0f },
};
static HuVecF mb4ev_Sango2RotTbl[2] = {
    { -16.0f, 180.0f, 0.0f },
    { 34.0f, 9.0f, -14.0f },
};
static float mb4ev_Sango2ScaleTbl[2] = { 1.0f, 0.7f };
static HuVecF mb4ev_Sango3PosTbl[6] = {
    { -2614.0f, -71.0f, 1954.0f },
    { -3877.0f, -56.0f, 1192.0f },
    { -2702.0f, 1002.0f, -1719.0f },
    { -1320.0f, 692.0f, -1024.0f },
    { 1570.0f, 450.0f, -1000.0f },
    { 3650.0f, 100.0f, 700.0f },
};
static HuVecF mb4ev_Sango3RotTbl[6] = {
    { 56.0f, -7.0f, -14.0f },
    { 59.0f, -47.0f, 12.0f },
    { 0.0f, 0.0f, 0.0f },
    { 87.0f, 0.0f, -158.0f },
    { 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f },
};
static HuVecF mb4ev_Sango3ScaleTbl[6] = {
    { 1.2f, 1.2f, 1.2f },
    { 1.22f, 1.34f, 1.22f },
    { 1.3f, 1.3f, 1.3f },
    { 1.15f, 1.15f, 1.15f },
    { 1.0f, 1.0f, 1.0f },
    { 1.0f, 1.0f, 1.0f },
};
static HuVecF mb4ev_Sango4PosTbl[4] = {
    { -2660.0f, 83.0f, 1906.0f },
    { -2600.0f, 985.0f, -1485.0f },
    { 1800.0f, 440.0f, -980.0f },
    { 3770.0f, 90.0f, 880.0f },
};
static HuVecF mb4ev_Sango4RotTbl[4] = {
    { 31.0f, -12.0f, -8.0f },
    { 9.0f, 23.0f, 0.0f },
    { 0.0f, 25.0f, 0.0f },
    { 0.0f, 36.0f, 0.0f },
};
static float mb4ev_Sango4ScaleTbl[4] = { 1.0f, 1.35f, 1.3f, 1.3f };
static HuVecF mb4ev_Sango5PosTbl[2] = {
    { -1407.0f, 828.0f, -1003.0f },
    { -2140.0f, 1146.0f, -1255.0f },
};
static HuVecF mb4ev_Sango5RotTbl[2] = {
    { 50.0f, -7.0f, 0.0f },
    { -76.0f, 246.0f, 67.0f },
};
static float mb4ev_Sango5ScaleTbl[2] = { 1.23f, 1.37f };
static HuVecF mb4ev_LeftSango5PosTbl[5] = {
    { -3900.0f, 985.0f, -1068.0f },
    { -2380.0f, -109.0f, 2013.0f },
    { 3215.0f, 80.0f, 1195.0f },
    { 3095.0f, 480.0f, 0.0f },
    { 3433.0f, 1140.0f, -1015.0f },
};
static HuVecF mb4ev_LeftSango5RotTbl[5] = {
    { 16.0f, -6.0f, 0.0f },
    { 42.0f, 9.0f, -2.0f },
    { 0.0f, 0.0f, 0.0f },
    { 0.0f, 28.0f, 0.0f },
    { 0.0f, 30.0f, 0.0f },
};
static float mb4ev_LeftSango5ScaleTbl[5] = { 1.17f, 1.51f, 1.5f, 1.2f, 1.3f };
static HuVecF mb4ev_Hitode1PosTbl[4] = {
    { -1452.0f, -201.0f, 2038.0f },
    { -2525.0f, 287.0f, 356.0f },
    { -2327.0f, 298.0f, 252.0f },
    { 1540.0f, -48.0f, 1900.0f },
};
static HuVecF mb4ev_Hitode1RotTbl[4] = {
    { 0.0f, 0.0f, 0.0f },
    { 90.0f, 24.0f, 0.0f },
    { 90.0f, 31.0f, 0.0f },
    { 22.5f, -42.0f, 0.0f },
};
static float mb4ev_Hitode1ScaleTbl[4] = { 1.0f, 0.57f, 0.34f, 0.6f };
static HuVecF mb4ev_Hitode2PosTbl[4] = {
    { -3313.0f, 1497.0f, -929.0f },
    { -3429.0f, 1445.0f, -950.0f },
    { -3188.0f, 1445.0f, -906.0f },
    { 1760.0f, -85.0f, 2080.0f },
};
static HuVecF mb4ev_Hitode2RotTbl[4] = {
    { 90.0f, -10.0f, 0.0f },
    { 85.0f, -9.0f, 29.0f },
    { 85.0f, 9.0f, 151.0f },
    { 27.0f, 11.0f, 6.0f },
};
static float mb4ev_Hitode2ScaleTbl[4] = { 1.0f, 0.65f, 0.65f, 1.0f };
static HuVecF mb4ev_KaisooPosTbl[3] = {
    { -1570.0f, 455.0f, 57.0f },
    { -3071.0f, 550.0f, 44.0f },
    { -1075.0f, 1089.0f, -1404.0f },
};
static HuVecF mb4ev_KaisooRotTbl[3] = {
    { 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f },
};
static float mb4ev_KaisooScaleTbl[3] = { 1.0f, 1.0f, 1.0f };
static HuVecF mb4ev_BubbleEmitPosTbl[13] = {
    { 3710.0f, 240.0f, 790.0f },
    { 2870.0f, 740.0f, -160.0f },
    { 1620.0f, 700.0f, -930.0f },
    { 2500.0f, 160.0f, 900.0f },
    { 3170.0f, 300.0f, 1170.0f },
    { 1940.0f, 120.0f, 550.0f },
    { 2860.0f, 330.0f, 760.0f },
    { 1120.0f, 320.0f, 60.0f },
    { -1470.0f, 680.0f, -900.0f },
    { -2700.0f, 100.0f, 2000.0f },
    { -2780.0f, 660.0f, 1200.0f },
    { -3950.0f, 190.0f, 780.0f },
    { -2000.0f, 370.0f, 260.0f },
};
static HuVecF mb4ev_IrukaBubbleOfsTbl[13] = {
    { 0.0f, -10.0f, 40.0f },
    { 0.0f, -15.000001f, 35.0f },
    { 0.0f, 20.0f, 10.0f },
    { 0.0f, 50.0f, 30.000002f },
    { 0.0f, 45.0f, 20.0f },
    { 0.0f, 15.000001f, 10.0f },
    { 0.0f, 30.000002f, 30.000002f },
    { 0.0f, -10.0f, 25.0f },
    { 0.0f, 0.0f, 50.0f },
    { 0.0f, -20.0f, 65.0f },
    { 0.0f, -20.0f, 65.0f },
    { 0.0f, -20.0f, 65.0f },
    { 0.0f, -20.0f, 65.0f },
};
static float mb4ev_IrukaTPLvlScaleTbl[13] = { 1.1f, 1.0f, 0.8f, 1.1f, 1.2f, 0.7f, 0.9f, 0.8f, 0.7f, 1.2f, 1.1f, 1.1f, 1.3f };
static MB4_SAKANA_GRP mb4ev_SakanaTbl[MB4_SAKANA_GRP_MAX] = {
    { { 31.0f, 321.0f, -171.0f }, { 1100.0f, 100.0f, 700.0f }, 3, 1, 1 },
    { { -1655.0f, 721.0f, 2080.0f }, { 2600.0f, 500.0f, 1000.0f }, 3, 0, 0 },
    { { 1125.0f, 621.0f, 2080.0f }, { 2300.0f, 500.0f, 1000.0f }, 2, 0, 0 },
    { { -4540.0f, 221.0f, 591.0f }, { 1000.0f, 300.0f, 800.0f }, 2, 1, 1 },
    { { -4540.0f, 221.0f, -1091.0f }, { 1000.0f, 300.0f, 1000.0f }, 3, 1, 1 },
    { { -1523.0f, 996.0f, -1799.0f }, { 1500.0f, 250.0f, 600.0f }, 4, 1, 1 },
    { { 0.0f, 496.0f, -2027.0f }, { 1700.0f, 500.0f, 900.0f }, 6, 1, 1 },
    { { 1300.0f, 896.0f, -3027.0f }, { 1500.0f, 500.0f, 900.0f }, 3, 1, 1 },
    { { 4386.0f, 271.0f, -1000.0f }, { 1000.0f, 300.0f, 800.0f }, 3, 1, 1 },
    { { 4386.0f, 271.0f, 0.0f }, { 1000.0f, 300.0f, 800.0f }, 2, 1, 1 },
    { { -2502.0f, 996.0f, 654.0f }, { 2000.0f, 200.0f, 700.0f }, 2, 0, 0 },
    { { 2516.0f, 1200.0f, 465.0f }, { 1900.0f, 200.0f, 700.0f }, 2, 0, 0 },
    { { 202.0f, 1296.0f, -354.0f }, { 2000.0f, 200.0f, 700.0f }, 2, 0, 0 },
    { { 2502.0f, 696.0f, 1254.0f }, { 1000.0f, 200.0f, 700.0f }, 1, 0, 0 },
};
static HuVecF openingRot = { -33.0f, 0.0f, 0.0f };
static HuVecF openingOfs = { 0.0f, 500.0f, 0.0f };
static float openingZoom = 16000.0f;
static HuVecF mapViewRot = { -78.0f, 0.0f, 0.0f };
static HuVecF mapViewPos = { -181.0f, -123.0f, 80.0f };
static float mapViewZoom = 16171.0f;
static HuVecF mb4ev_Puku2Pos = { 2041.0f, 230.0f, 958.0f };
static HuVecF mb4ev_Puku2BubblePos = { -2800.0f, 300.0f, 1340.0f };
static HuVecF mb4ev_IrukaStartBubblePos = { -3320.0f, 1250.0f, -840.0f };
static HuVecF mb4ev_Puku2EmiterPos = { -2800.0f, 300.0f, 1340.0f };
static HuVecF mb4ev_MasuKihonPosTbl[2] = { { 3100.0f, -100.0f, 3100.0f }, { -3100.0f, -100.0f, 3100.0f } };
static int mb4ev_Puku2CapsuleTbl[9] = {
    CAPSULE_SKINOKO, CAPSULE_COINBLOCK, CAPSULE_TOGEZO, CAPSULE_PATAPATA, CAPSULE_KURIBO, CAPSULE_BANK,
    CAPSULE_HANACHAN, CAPSULE_JUGEM, CAPSULE_MIRACLE
};
static HuVecF mb4_PlayerBubbleBasePos = { 0.0f, 0.0f, 0.0f };
static HuVecF mb4_CapsuleBubbleOfsJango = { 0.0f, 350.0f, 350.0f };
static HuVecF mb4_CapsuleBubbleOfsHanachan = { 0.0f, 10.0f, 30.000002f };
static HuVecF mb4_CapsuleBubbleOfsHammerbro = { 0.0f, 0.0f, 30.000002f };
static HuVecF mb4_CapsuleBubbleOfsPatapata = { 0.0f, 20.0f, 40.0f };
static HuVecF mb4_CapsuleBubbleOfsKuribo = { 0.0f, 20.0f, 40.0f };
static HuVecF mb4_CapsuleBubbleOfsBank = { 0.0f, 20.0f, 40.0f };
static HuVecF mb4_CapsuleBubbleOfsKamekku = { 0.0f, 20.0f, 50.0f };
static HuVecF mb4_CapsuleBubbleOfsKokamekku = { 0.0f, 10.0f, 60.000004f };
static HuVecF mb4_CapsuleBubbleOfsUkki = { 0.0f, 20.0f, 50.0f };
static HuVecF mb4_CapsuleBubbleOfsJugem = { 0.0f, 20.0f, 50.0f };
static HuVecF mb4_CapsuleBubbleOfsDuel = { 0.0f, 10.0f, 50.0f };
static HuVecF mb4_CapsuleBubbleOfsDonkey = { 70.0f, 40.0f, 0.0f };
static HuVecF mb4_CapsuleBubbleOfsKoopa[2][2] = {
    { { -9.0f, 30.000002f, 65.0f }, { 9.0f, 30.000002f, 65.0f } },
    { { -9.0f, 30.000002f, 65.0f }, { 9.0f, 30.000002f, 65.0f } }
};
static const HuVecF mb4_CapsuleBubbleOfsInvalid = { 65.0f, -20.0f, 0.0f };

static OMOBJ *mb4_MainObj;
static OMOBJ *mb4_CoinObj;
static OMOBJ *mb4_CoinEffObj;
static OMOBJ *mb4_BubbleEffObj;
static HuVecF mb4_CoinMaxDist;
static s16 mb4_PathValidF;
static s16 mb4_PathLen;
static s16 mb4_PathMasuNo;
static MB4_WORK mb4_Work;

static void MB4_Create(void)
{
    int i;
    MBMODELID modelId;
    int motTbl[4];

    HuAudSndGrpSetSet(MSM_GRP_BD4);
    MBMasuCreate(W04_DATA(0));
    modelId = mb4_Work.mdlId[0] = MBModelCreate(W04_DATA(1), NULL, FALSE);
    MBModelAttrSet(modelId, HU3D_MOTATTR_LOOP);
    MB4_ModelStub(&Hu3DData[MBModelIdGet(modelId)]);
    modelId = mb4_Work.mdlId[1] = MBModelCreate(W04_DATA(19), NULL, FALSE);
    MBModelAttrSet(modelId, HU3D_MOTATTR_LOOP);
    MB4_ModelStub(&Hu3DData[MBModelIdGet(modelId)]);
    modelId = mb4_Work.mdlId[2] = MBModelCreate(W04_DATA(2), NULL, FALSE);
    MB4_ModelStub(&Hu3DData[MBModelIdGet(modelId)]);
    modelId = mb4_Work.mdlId[4] = MBModelCreate(W04_DATA(16), NULL, FALSE);
    MBModelDispSet(modelId, FALSE);
    modelId = mb4_Work.mdlId[5] = MBModelCreate(W04_DATA(20), NULL, FALSE);
    MBModelAttrSet(modelId, HU3D_MOTATTR_LOOP);
    MB4_ModelStub(&Hu3DData[MBModelIdGet(modelId)]);
    modelId = mb4_Work.mdlId[6] = MBModelCreate(W04_DATA(21), NULL, FALSE);
    MBMotionTimeSet(modelId, 0);
    MBMotionSpeedSet(modelId, 0);
    MBModelAttrSet(modelId, HU3D_MOTATTR_PAUSE);
    MB4_ModelStub(&Hu3DData[MBModelIdGet(modelId)]);
    modelId = mb4_Work.mdlId[7] = MBModelCreate(W04_DATA(22), NULL, FALSE);
    MBMotionTimeSet(modelId, 0);
    MBMotionSpeedSet(modelId, 0);
    MBModelAttrSet(modelId, HU3D_MOTATTR_PAUSE);
    MB4_ModelStub(&Hu3DData[MBModelIdGet(modelId)]);
    MBModelDispSet(modelId, FALSE);
    modelId = mb4_Work.mdlId[8] = MBModelCreate(W04_DATA(23), NULL, FALSE);
    MBMotionTimeSet(modelId, 0);
    MBMotionSpeedSet(modelId, 0);
    MBModelAttrSet(modelId, HU3D_MOTATTR_PAUSE);
    MB4_ModelStub(&Hu3DData[MBModelIdGet(modelId)]);
    for(i=0; i<2; i++) {
        modelId = MBModelCreate(W04_DATA(3), NULL, TRUE);
        MBModelPosSetV(modelId, &mb4ev_AkariPosTbl[i]);
        MBModelRotSet(modelId, 0, mb4ev_AkariRotYTbl[i], 0);
        MBModelAttrSet(modelId, HU3D_MOTATTR_LOOP);
        MBModelLayerSet(modelId, 1);
    }
    for(i=0; i<2; i++) {
        modelId = MBModelCreate(W04_DATA(6), NULL, TRUE);
        MBModelPosSetV(modelId, &mb4ev_SKaiPosTbl[i]);
        MBModelRotSet(modelId, 0, mb4ev_SKaiRotYTbl[i], 0);
        MBModelLayerSet(modelId, 1);
    }
    for(i=0; i<2; i++) {
        modelId = MBModelCreate(W04_DATA(7), NULL, TRUE);
        MBModelPosSetV(modelId, &mb4ev_RBokPosTbl[i]);
        MBModelRotSet(modelId, 0, mb4ev_RBokRotYTbl[i], 0);
    }
    for(i=0; i<3; i++) {
        modelId = MBModelCreate(W04_DATA(8), NULL, TRUE);
        MBModelPosSetV(modelId, &mb4ev_SangoOPosTbl[i]);
        MBModelRotSetV(modelId, &mb4ev_SangoORotTbl[i]);
        MBModelLayerSet(modelId, 1);
    }
    for(i=0; i<7; i++) {
        modelId = MBModelCreate(W04_DATA(24), NULL, TRUE);
        MBModelPosSetV(modelId, &mb4ev_YaziPosTbl[i]);
        MBModelRotSet(modelId, 0, mb4ev_YaziRotTbl[i], 0);
    }
    for(i=0; i<3; i++) {
        modelId = MBModelCreate(W04_DATA(24), NULL, TRUE);
        MBModelPosSetV(modelId, &mb4ev_YaziExtPosTbl[i]);
        MBModelRotSet(modelId, 0, 180+mb4ev_YaziExtRotYTbl[i], 0);
    }
    for(i=0; i<1; i++) {
        modelId = MBModelCreate(W04_DATA(25), NULL, TRUE);
        MBModelPosSetV(modelId, &mb4ev_UeYaziPosTbl[i]);
        MBModelRotSet(modelId, 0, mb4ev_UeYaziUpRotYTbl[i], 0);
    }
    for(i=0; i<4; i++) {
        modelId = MBModelCreate(W04_DATA(4), NULL, TRUE);
        MBModelPosSetV(modelId, &mb4ev_HasigoPosTbl[i]);
        MBModelRotSetV(modelId, &mb4ev_HasigoRotTbl[i]);
    }
    for(i=0; i<3; i++) {
        modelId = MBModelCreate(W04_DATA(30), NULL, TRUE);
        MBModelPosSetV(modelId, &mb4ev_Sango1PosTbl[i]);
        MBModelRotSetV(modelId, &mb4ev_Sango1RotTbl[i]);
        MBModelScaleSet(modelId, mb4ev_Sango1ScaleTbl[i], mb4ev_Sango1ScaleTbl[i], mb4ev_Sango1ScaleTbl[i]);
        MBModelLayerSet(modelId, 1);
    }
    for(i=0; i<2; i++) {
        modelId = MBModelCreate(W04_DATA(31), NULL, TRUE);
        MBModelPosSetV(modelId, &mb4ev_Sango2PosTbl[i]);
        MBModelRotSetV(modelId, &mb4ev_Sango2RotTbl[i]);
        MBModelScaleSet(modelId, mb4ev_Sango2ScaleTbl[i], mb4ev_Sango2ScaleTbl[i], mb4ev_Sango2ScaleTbl[i]);
        if(i != 0) {
            MBModelLayerSet(modelId, 1);
        }
        if(i == 0) {
            MBModelDispSet(modelId, FALSE);
        }
    }
    for(i=0; i<6; i++) {
        modelId = MBModelCreate(W04_DATA(32), NULL, TRUE);
        MBModelPosSetV(modelId, &mb4ev_Sango3PosTbl[i]);
        MBModelRotSetV(modelId, &mb4ev_Sango3RotTbl[i]);
        MBModelScaleSetV(modelId, &mb4ev_Sango3ScaleTbl[i]);
        MBModelLayerSet(modelId, 1);
    }
    for(i=0; i<4; i++) {
        modelId = MBModelCreate(W04_DATA(33), NULL, TRUE);
        MBModelPosSetV(modelId, &mb4ev_Sango4PosTbl[i]);
        MBModelRotSetV(modelId, &mb4ev_Sango4RotTbl[i]);
        MBModelScaleSet(modelId, mb4ev_Sango4ScaleTbl[i], mb4ev_Sango4ScaleTbl[i], mb4ev_Sango4ScaleTbl[i]);
        MBModelLayerSet(modelId, 1);
    }
    for(i=0; i<2; i++) {
        modelId = MBModelCreate(W04_DATA(34), NULL, TRUE);
        MBModelPosSetV(modelId, &mb4ev_Sango5PosTbl[i]);
        MBModelRotSetV(modelId, &mb4ev_Sango5RotTbl[i]);
        MBModelScaleSet(modelId, mb4ev_Sango5ScaleTbl[i], mb4ev_Sango5ScaleTbl[i], mb4ev_Sango5ScaleTbl[i]);
        MBModelLayerSet(modelId, 1);
    }
    for(i=0; i<5; i++) {
        modelId = MBModelCreate(W04_DATA(34), NULL, TRUE);
        MBModelPosSetV(modelId, &mb4ev_LeftSango5PosTbl[i]);
        MBModelRotSetV(modelId, &mb4ev_LeftSango5RotTbl[i]);
        MBModelScaleSet(modelId, mb4ev_LeftSango5ScaleTbl[i], mb4ev_LeftSango5ScaleTbl[i], mb4ev_LeftSango5ScaleTbl[i]);
        MBModelLayerSet(modelId, 1);
    }
    for(i=0; i<4; i++) {
        modelId = MBModelCreate(W04_DATA(35), NULL, TRUE);
        MBModelPosSetV(modelId, &mb4ev_Hitode1PosTbl[i]);
        MBModelRotSetV(modelId, &mb4ev_Hitode1RotTbl[i]);
        MBModelScaleSet(modelId, mb4ev_Hitode1ScaleTbl[i], mb4ev_Hitode1ScaleTbl[i], mb4ev_Hitode1ScaleTbl[i]);
        MBModelLayerSet(modelId, 1);
    }
    for(i=0; i<4; i++) {
        modelId = MBModelCreate(W04_DATA(36), NULL, TRUE);
        MBModelPosSetV(modelId, &mb4ev_Hitode2PosTbl[i]);
        MBModelRotSetV(modelId, &mb4ev_Hitode2RotTbl[i]);
        MBModelScaleSet(modelId, mb4ev_Hitode2ScaleTbl[i], mb4ev_Hitode2ScaleTbl[i], mb4ev_Hitode2ScaleTbl[i]);
        MBModelLayerSet(modelId, 1);
    }
    for(i=0; i<3; i++) {
        modelId = MBModelCreate(W04_DATA(37), NULL, TRUE);
        MBModelPosSetV(modelId, &mb4ev_KaisooPosTbl[i]);
        MBModelRotSetV(modelId, &mb4ev_KaisooRotTbl[i]);
        MBModelScaleSet(modelId, mb4ev_KaisooScaleTbl[i], mb4ev_KaisooScaleTbl[i], mb4ev_KaisooScaleTbl[i]);
        MBModelAttrSet(modelId, HU3D_MOTATTR_LOOP);
        MBModelLayerSet(modelId, 1);
    }
    for(i=0; i<3; i++) {
        /* MP5 port: MP5 wrote these three out one by one */
        modelId = mb4_Work.mdlId[9+i] = MBModelCreate(W04_DATA(9+i), NULL, FALSE);
        MBModelPosSetV(modelId, &mb4ev_KaiPosTbl[i]);
        MBModelRotSet(modelId, 0, -45, 0);
        MBMotionSpeedSet(modelId, 0);
        MBMotionTimeSet(modelId, 0);
    }
    modelId = mb4_Work.mdlId[12] = MBModelCreate(W04_DATA(12), NULL, FALSE);
    MBModelDispSet(modelId, FALSE);
    modelId = mb4_Work.mdlId[13] = MBModelCreate(W04_DATA(13), NULL, FALSE);
    MBModelDispSet(modelId, FALSE);
    modelId = mb4_Work.mdlId[14] = MBModelCreate(W04_DATA(14), NULL, FALSE);
    MBModelDispSet(modelId, FALSE);
    modelId = mb4_Work.mdlId[15] = MBModelCreate(W04_DATA(18), NULL, FALSE);
    MBModelLayerSet(modelId, 1);
    motTbl[0] = W04_DATA(41);
    motTbl[1] = W04_DATA(42);
    motTbl[2] = HU_DATANUM_NONE;
    modelId = mb4_Work.mdlId[16] = MBModelCreate(W04_DATA(40), motTbl, FALSE);
    MBModelPosSetV(modelId, &mb4ev_Puku2Pos);
    MBModelRotSet(modelId, 0, -45, 0);
    MBModelScaleSet(modelId, 2, 2, 2);
    MBMotionNoSet(modelId, 1, HU3D_MOTATTR_LOOP);
    motTbl[0] = W04_DATA(44);
    motTbl[1] = W04_DATA(45);
    motTbl[2] = W04_DATA(46);
    motTbl[3] = HU_DATANUM_NONE;
    modelId = mb4_Work.mdlId[17] = MBModelCreate(W04_DATA(43), motTbl, FALSE);
    MBMotionNoSet(modelId, 1, HU3D_MOTATTR_LOOP);
    Hu3DModelClusterAttrSet(MBModelIdGet(modelId), 0, HU3D_MOTATTR_LOOP|HU3D_MOTATTR_PAUSE|0x80000000); /* MP5: 0xC0000001 */
    MBModelAttrSet(modelId, HU3D_MOTATTR_PAUSE);
    MBModelDispSet(modelId, FALSE);
    motTbl[0] = W04_DATA(48);
    motTbl[1] = HU_DATANUM_NONE;
    modelId = mb4_Work.mdlId[18] = MBModelCreate(W04_DATA(47), motTbl, FALSE);
    MBModelAttrSet(modelId, HU3D_MOTATTR_PAUSE);
    MBModelDispSet(modelId, FALSE);
    modelId = mb4_Work.mdlId[19] = MBModelCreate(W04_DATA(15), NULL, FALSE);
    MBModelDispSet(modelId, FALSE);
    MBModelLayerSet(modelId, 2);
    modelId = mb4_Work.mdlId[20] = MBModelCreate(W04_DATA(38), NULL, FALSE);
    MBModelDispSet(modelId, FALSE);
    MBModelLayerSet(modelId, 1);
    MB4_ModelStub(&Hu3DData[MBModelIdGet(modelId)]);
    modelId = mb4_Work.mdlId[21] = MBModelCreate(W04_DATA(17), NULL, FALSE);
    MBModelDispSet(modelId, FALSE);
    MBModelLayerSet(modelId, 1);
    modelId = mb4_Work.mdlId[22] = MBModelCreate(W04_DATA(39), NULL, FALSE);
    MBModelAttrSet(modelId, HU3D_MOTATTR_LOOP);
    MBModelLayerSet(modelId, 1);
    MB4_BubbleEffInit();
    for(i=0; i<4; i++) {
        mb4_Work.playerBubble[i].time = 10.0f*(60.0f*MB4_RANDF());
        mb4_Work.playerBubble[i].num = 5.0f+(10.0f*MB4_RANDF());
        mb4_Work.playerBubble[i].frame = frand();
    }
    mb4_Work.capsuleBubble.num = 0;
    mb4_Work.capsuleBubble.frame = frand();
    mb4_Work.capsuleBubble.capsuleNo = CAPSULE_NULL;
    mb4_Work.capsuleBubble.mdlId = MB_MODEL_NONE;
    mb4_Work.capsuleBubble.loopF = FALSE;
    mb4_Work.capsuleBubbleFlag = FALSE;
    mb4_Work.capsuleBubble2.num = 0;
    mb4_Work.capsuleBubble2.frame = frand();
    mb4_Work.capsuleBubble2.capsuleNo = CAPSULE_NULL;
    mb4_Work.capsuleBubble2.mdlId = MB_MODEL_NONE;
    mb4_Work.capsuleBubble2.loopF = FALSE;
    for(i=0; i<13; i++) {
        mb4_Work.emitBubble[i].time = 12.0f*(60.0f*MB4_RANDF());
        mb4_Work.emitBubble[i].num = 5.0f+(10.0f*MB4_RANDF());
        mb4_Work.emitBubble[i].frame = frand();
    }
    mb4_Work.puku2Bubble.time = 12.0f*(60.0f*MB4_RANDF());
    mb4_Work.puku2Bubble.num = 0;
    mb4_Work.puku2Bubble.frame = 0;
    mb4_Work.irukaBubble.time = 12.0f*(60.0f*MB4_RANDF());
    mb4_Work.irukaBubble.num = 0;
    mb4_Work.irukaBubble.frame = 0;
    MB4_SakanaInit();
    MBCapsuleEffHookSet(MB4_CapsuleEffHook);
    MBScrollInit(W04_DATA(49), 20000, 0);
    MBLightHookSet(MB4_LightSet, MB4_LightReset);
    MBCapsuleColCreate(W04_DATA(50));
    MBBranchFlagSet(MB4EV_MASU_KIHON_IN|MB4EV_MASU_IRUKA_END|MB4EV_MASU_BLOW_IN);
    MBMasuPathCheckHookSet(MB4_MasuPathCheck);
    HuDataDirClose(W04_DATA(0));
    MBMasuWalkPreHookSet(MB4Ev_MasuWalkPre);
    MBMasuWalkPostHookSet(MB4Ev_MasuWalkPost);
    MBMasuHatenaHookSet(MB4Ev_MasuHatena);
    mb4_MainObj = omAddObj(mbObjMan, 0x8000, 0, 0, MB4_MainObjUpdate);
    MBOpeningViewSet(&openingRot, &openingOfs, openingZoom);
    MBMapViewCameraSet(&mapViewRot, &mapViewPos, mapViewZoom);
    MBMapViewHookSet(MB4_MapViewHook);
}

static void MB4_Kill(void)
{
    if(mb4_MainObj != NULL) {
        mb4_MainObj = NULL;
    }
    MB4_CoinClose();
    MB4_CoinEffClose();
    MB4_BubbleEffClose();
    MB4_SakanaClose();
}

static void MB4_MainObjUpdate(OMOBJ *obj)
{
    int i;
    int life;
    HuVecF pos;
    HuVecF scale;
    MB4_BUBBLE *bubbleP;

    if(MBKillCheck() || mb4_MainObj == NULL) {
        omDelObj(mbObjMan, obj);
        mb4_MainObj = NULL;
        return;
    }
    for(bubbleP=&mb4_Work.playerBubble[0], i=0; i<4; i++, bubbleP++) {
        /* MP5 port: MP5 tested pos here before reading it (the last player's position, or stack garbage at first:
           never all zero); read this player's position first */
        MBPlayerPosGet(i, &pos);
        if((pos.x != 0.0f || pos.y != 0.0f || pos.y != 0.0f) && MBPlayerMotionNoGet(i) != MB_PLAYER_MOT_FLATTEN && MBPlayerMotionNoGet(i) != MB_PLAYER_MOT_DIZZY && MBModelDispGet(MBPlayerModelGet(i))) {
            bubbleP->frame++;
            if(--bubbleP->time <= 0 && MBPlayerAliveCheck(i)) {
                MBPlayerPosGet(i, &pos);
                MBPlayerScaleGet(i, &scale);
                if((bubbleP->frame & 3) == 0) {
                    if(--bubbleP->num > 0) {
                        MB4Ev_PlayerBubbleCreate(i);
                    } else {
                        bubbleP->time = 300.0f+(5.0f*(60.0f*MB4_RANDF()));
                        bubbleP->num = 5.0f+(10.0f*MB4_RANDF());
                    }
                }
            }
        }
    }
    MB4_CapsuleBubbleUpdate();
    for(bubbleP=&mb4_Work.emitBubble[0], i=0; i<13; i++, bubbleP++) {
        bubbleP->frame++;
        if(--bubbleP->time <= 0 && (bubbleP->frame & 7) == 0) {
            if(--bubbleP->num > 0) {
                life = 120.0f*(1.0f+(0.2f*MB4_RANDF()));
                MB4_BubbleEffCreate(&mb4ev_BubbleEmitPosTbl[i], life, 1.5f*(0.5f+MB4_RANDF()));
            } else {
                bubbleP->time = 300.0f+(5.0f*(60.0f*MB4_RANDF()));
                bubbleP->num = 5.0f+(10.0f*MB4_RANDF());
            }
        }
    }
    if(mb4_Work.puku2Bubble.num > 0) {
        mb4_Work.puku2Bubble.frame++;
        if(--mb4_Work.puku2Bubble.time <= 0 && (mb4_Work.puku2Bubble.frame & 1) == 0) {
            if(--mb4_Work.puku2Bubble.num > 0) {
                pos = mb4ev_Puku2BubblePos;
                pos.x -= 0.5f*(100.0f*MB4_RANDF());
                pos.y += 0.5f*(100.0f*MB4_RANDF());
                pos.z -= 0.25f*(100.0f*(MB4_RANDF()-0.5f));
                life = 120.0f*(1.0f+(0.5f*MB4_RANDF()));
                MB4_BubbleEffCreate(&pos, life, 1.5f*(0.5f+MB4_RANDF()));
            }
        }
    }
    if(mb4_Work.irukaBubble.num > 0) {
        mb4_Work.irukaBubble.frame++;
        if(--mb4_Work.irukaBubble.time <= 0 && (mb4_Work.irukaBubble.frame & 1) == 0) {
            if(--mb4_Work.irukaBubble.num > 0) {
                pos = mb4ev_IrukaStartBubblePos;
                pos.x -= 100.0f*(MB4_RANDF()-0.5f);
                pos.y += 100.0f*(MB4_RANDF()-0.5f);
                pos.z -= 0.2f*(100.0f*(MB4_RANDF()-0.5f));
                life = 120.0f*(1.0f+(0.5f*MB4_RANDF()));
                MB4_BubbleEffCreate(&pos, life, 1.5f*(0.5f+MB4_RANDF()));
            }
        }
    }
    if(MBModelDispGet(mb4_Work.mdlId[7]) && MBMotionEndCheck(mb4_Work.mdlId[7])) {
        HuAudFXEmiterPlay(MSM_SE_BD4_08, &mb4ev_Puku2BubblePos);
        MBModelAttrSet(mb4_Work.mdlId[6], HU3D_MOTATTR_PAUSE);
        MBModelAttrSet(mb4_Work.mdlId[7], HU3D_MOTATTR_PAUSE);
        MBModelDispSet(mb4_Work.mdlId[7], FALSE);
    }
}

static void MB4_LightSet(void)
{
    HuVecF pos;
    HuVecF dir;
    GXColor color;

    Hu3DShadowCreate(45, 1000, 250000);
    Hu3DShadowTPLvlSet(0.3f);
    Hu3DBGColorSet(255, 255, 255);
    pos.x = -3700;
    pos.y = 12000;
    pos.z = 22000;
    dir.x = 3700;
    dir.y = -12000;
    dir.z = -22000;
    color.r = 255;
    color.g = 255;
    color.b = 255;
    Hu3DGLightInfinitytSet(Hu3DGLightCreate(pos.x, pos.y, pos.z, dir.x, dir.y, dir.z, color.r, color.g, color.b));
}

static void MB4_LightReset(void)
{

}

static int MB4Ev_MasuHatena(int playerNo)
{
    MASU *masuP = MBMasuGet(MASU_LAYER_DEFAULT, GWPlayer[playerNo].space_curr);
    if(masuP->flag & MB4EV_MASU_KIHON) {
        MB4Ev_Kihon(playerNo);
    } else if(masuP->flag & MB4EV_MASU_IRUKA) {
        MB4Ev_Iruka(playerNo);
    } else if(masuP->flag & MB4EV_MASU_BLOW) {
        MB4Ev_Blow(playerNo);
    } else if(masuP->flag & MB4EV_MASU_KAISOO) {
        MB4Ev_Kaisoo(playerNo);
    }
    return 0; /* MP5 port: MP5 is void here; the hook's result is not used */
}

static int MB4Ev_MasuWalkPre(int playerNo)
{
    return 0;
}

static int MB4Ev_MasuWalkPost(int playerNo)
{
    if(MBMasuGet(MASU_LAYER_DEFAULT, GWPlayer[playerNo].space_curr)->flag & MB4EV_MASU_PUKU2) {
        MBModelAttrReset(mb4_Work.mdlId[6], HU3D_MOTATTR_PAUSE);
        MBMotionTimeSet(mb4_Work.mdlId[6], 0);
        MBMotionSpeedSet(mb4_Work.mdlId[6], 1);
        MBModelAttrReset(mb4_Work.mdlId[7], HU3D_MOTATTR_PAUSE);
        MBMotionTimeSet(mb4_Work.mdlId[7], 0);
        MBMotionSpeedSet(mb4_Work.mdlId[7], 1);
        MBModelDispSet(mb4_Work.mdlId[7], TRUE);
        HuAudFXEmiterPlay(MSM_SE_BD4_07, &mb4ev_Puku2EmiterPos);
        mb4_Work.puku2Bubble.time = 3;
        mb4_Work.puku2Bubble.num = 18;
        mb4_Work.puku2Bubble.frame = -1;
    }
    return 0;
}


/* ---- '?' coin ride (Kihon): ride the rail of coins from one end of the board to the other ---------------- */

static void MB4Ev_Kihon(int playerNo)
{
    int i;
    int masuIdStart;
    int masuId;
    int masuIdNext;
    int dir;
    int choice;
    int motId;
    int coinStart;
    int seNo;
    int maxTime;
    int wave;
    int linkNum;
    int len1;
    int len2;
    int masuIdOther;
    int masuIdTemp;
    int maxLen;
    MBMODELID guideMdlId;
    float t;
    float vel;
    float steer;
    s8 stkX;
    float stkY;
    MASU *masuP;
    HuVecF playerPos;
    HuVecF endPos;
    HuVecF pos;
    HuVecF guidePos;
    HuVecF rideStart;
    HuVecF rideEnd;
    HuVecF ridePos;
    HuVecF rot;
    HuVecF baseRot;
    HuVecF ofsRot;
    HuVecF ofs;
    s16 linkTbl[MASU_LINK_MAX];

    dir = 0; /* MP5 port: MP5 left it unset when neither end space links here */
    masuIdStart = GWPlayer[playerNo].space_curr;
    masuP = MBMasuGet(MASU_LAYER_DEFAULT, masuIdStart);
    MBPlayerPosGet(playerNo, &playerPos);
    coinStart = MBPlayerCoinGet(playerNo);
    MB4_CoinInit();
    MB4_CoinEffInit();
    ofs.x = 0;
    ofs.y = 200;
    ofs.z = 0;
    MBCameraModelViewSet(MBPlayerModelGet(playerNo), NULL, &ofs, 2000, -1, 42);
    MBCameraMotionWait();
    motId = MBPlayerMotionCreate(playerNo, CHARMOT_HSF_c000m1_435);
    MBPlayerRotateStart(playerNo, 0, 15);
    while(!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    for(i=0; i<masuP->linkNum; i++) {
        if(MBMasuFlagGet(MASU_LAYER_DEFAULT, masuP->linkTbl[i]) & MB4EV_MASU_KIHON_IN) {
            break;
        }
    }
    if(i < masuP->linkNum) {
        masuId = masuP->linkTbl[i];
        MBMasuPosGet(MASU_LAYER_DEFAULT, masuId, &endPos);
    } else {
        masuId = masuIdStart;
        endPos = playerPos;
        endPos.z = playerPos.z+200;
    }
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_JUMP, 0, 8, HU3D_MOTATTR_NONE);
    for(i=0; i<=30.0f; i++) {
        t = i/30.0f;
        pos.x = playerPos.x+(t*(endPos.x-playerPos.x));
        pos.y = playerPos.y+(t*(endPos.y-playerPos.y));
        pos.z = playerPos.z+(t*(endPos.z-playerPos.z));
        pos.y += 200.0*sin(M_PI*(180.0f*t)/180.0);
        MBPlayerPosSetV(playerNo, &pos);
        HuPrcVSleep();
    }
    GWPlayer[playerNo].space_curr = masuId;
    MBPlayerPosGet(playerNo, &playerPos);
    masuP = MBMasuGet(MASU_LAYER_DEFAULT, masuId);
    for(i=0; i<masuP->linkNum; i++) {
        if(MBMasuFlagGet(MASU_LAYER_DEFAULT, masuP->linkTbl[i]) & MB4EV_MASU_KIHON_L) {
            dir = 0;
            break;
        } else if(MBMasuFlagGet(MASU_LAYER_DEFAULT, masuP->linkTbl[i]) & MB4EV_MASU_KIHON_R) {
            dir = 1;
            break;
        }
    }
    if(i < masuP->linkNum) {
        masuIdNext = masuP->linkTbl[i];
        MBMasuPosGet(MASU_LAYER_DEFAULT, masuIdNext, &endPos);
    } else {
        masuIdNext = masuIdStart;
        endPos = playerPos;
        endPos.z = playerPos.z+200;
    }
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_RUN, 0, 8, HU3D_MOTATTR_NONE);
    for(i=0; i<=30.0f; i++) {
        t = i/30.0f;
        pos.x = playerPos.x+(t*(endPos.x-playerPos.x));
        pos.y = playerPos.y+(t*(endPos.y-playerPos.y));
        pos.z = playerPos.z+(t*(endPos.z-playerPos.z));
        MBPlayerPosSetV(playerNo, &pos);
        HuPrcVSleep();
    }
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_IDLE, 0, 8, HU3D_MOTATTR_LOOP);
    GWPlayer[playerNo].space_curr = masuIdNext;
    MBPlayerPosGet(playerNo, &playerPos);
    MBDataAsyncWait(MBDataDirReadAsync(MB4_GUIDE_DIR));
    guidePos = playerPos;
    if(dir == 0) {
        guidePos.x -= 200;
    } else {
        guidePos.x += 200;
    }
    guidePos.y += 100;
    guideMdlId = MBGuideCreateFlag(MB_GUIDE_TERL, &guidePos, FALSE, TRUE, TRUE, FALSE);
    MBModelLayerSet(guideMdlId, 2);
    HuDataDirClose(MB4_GUIDE_DIR);
    MBAudFXPlay(MSM_SE_GUIDE_56);
    do {
        MBWinCreateChoice(MBWIN_TYPE_TALKCHOICE, W04_MESS(0), HUWIN_SPEAKER_TERL, 0);
        MBTopWinAttrSet(HUWIN_ATTR_NOCANCEL);
        if(GWPlayer[playerNo].com) {
            for(i=1; i<=MBMasuNumGet(MASU_LAYER_DEFAULT); i++) {
                if(i != masuIdStart && (MBMasuFlagGet(MASU_LAYER_DEFAULT, i) & MB4EV_MASU_KIHON)) {
                    break;
                }
            }
            if(i <= MBMasuNumGet(MASU_LAYER_DEFAULT)) {
                masuIdOther = i;
            } else {
                masuIdOther = masuIdStart;
            }
            maxLen = (GWPlayer[playerNo].diff+1)*10;
            len1 = MB4_PathLenGet(masuIdStart, maxLen);
            len2 = MB4_PathLenGet(masuIdOther, maxLen);
            if(len1 == -1 && len2 == -1) {
                if(frand() & 3) {
                    MBComChoiceSetUp();
                } else {
                    MBComChoiceSetDown();
                }
            } else if(len1 != -1 && len2 != -1) {
                if(len2 < len1) {
                    MBComChoiceSetUp();
                } else {
                    MBComChoiceSetDown();
                }
            } else if(len2 != -1) {
                MBComChoiceSetUp();
            } else {
                MBComChoiceSetDown();
            }
        }
        MBTopWinWait();
        choice = MBWinLastChoiceGet();
        MBTopWinKill();
        if(choice == 2) {
            masuIdTemp = GWPlayer[playerNo].space_curr;
            GWPlayer[playerNo].space_curr = masuIdStart;
            MBScrollExec(playerNo);
            MBStatusDispSetAll(TRUE);
            GWPlayer[playerNo].space_curr = masuIdTemp;
        }
    } while(choice >= 2);
    if(choice == 0) {
        MB4_SakanaOffsetInit();
        MBModelDispSet(mb4_Work.mdlId[20], TRUE);
        MBModelDispSet(mb4_Work.mdlId[4], TRUE);
        VECSubtract(&mb4ev_MasuKihonPosTbl[1], &mb4ev_MasuKihonPosTbl[0], &rideStart);
        for(i=0; i<20; i++) {
            VECScale(&rideStart, &pos, 0.1f+(0.8f*(i/20.0f)));
            VECAdd(&mb4ev_MasuKihonPosTbl[0], &pos, &pos);
            pos.y += 100;
            pos.z += 400.0f*(MB4_RANDF()-0.5f);
            MB4_CoinCreate(&pos, &pos, -1, 400);
        }
        MBWinCreate(MBWIN_TYPE_TALKEVENT, W04_MESS(1), HUWIN_SPEAKER_TERL);
        MBTopWinWait();
        MBTopWinKill();
        if(guideMdlId != MB_MODEL_NONE) {
            MBGuideEnd(guideMdlId);
            guideMdlId = MB_MODEL_NONE;
        }
        if(dir == 0) {
            rideStart = mb4ev_MasuKihonPosTbl[1];
            rideEnd = mb4ev_MasuKihonPosTbl[0];
        } else {
            rideStart = mb4ev_MasuKihonPosTbl[0];
            rideEnd = mb4ev_MasuKihonPosTbl[1];
        }
        MBModelPosSetV(mb4_Work.mdlId[17], &rideStart);
        VECSubtract(&rideEnd, &rideStart, &pos);
        rot.z = 0;
        rot.x = 0;
        rot.y = 180.0*(atan2(pos.x, pos.z)/M_PI);
        MBModelAttrReset(mb4_Work.mdlId[17], HU3D_MOTATTR_PAUSE);
        MBModelRotSetV(mb4_Work.mdlId[17], &rot);
        MBModelDispSet(mb4_Work.mdlId[17], TRUE);
        MBModelPosSet(mb4_Work.mdlId[21], rideStart.x, -200, rideStart.z);
        MBModelRotSetV(mb4_Work.mdlId[21], &rot);
        MBModelScaleSet(mb4_Work.mdlId[21], 2, 2, 2);
        MBModelDispSet(mb4_Work.mdlId[21], TRUE);
        MBModelLayerSet(mb4_Work.mdlId[21], 1);
        VECSubtract(&rideStart, &playerPos, &pos);
        MBPlayerRotSet(playerNo, 0, 180.0*(atan2(pos.x, pos.z)/M_PI), 0);
        pos.x = 0;
        pos.y = 200;
        pos.z = 200;
        rot.x = -45;
        rot.y = 0;
        rot.z = 0;
        MBCameraModelViewSet(MBPlayerModelGet(playerNo), &rot, &pos, 2500, -1, 21);
        MBCameraMotionWait();
        MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_JUMP, 0, 8, HU3D_MOTATTR_NONE);
        rideStart.y += 30.000002f;
        for(i=0; i<=30.0f; i++) {
            t = i/30.0f;
            pos.x = playerPos.x+(t*(rideStart.x-playerPos.x));
            pos.y = playerPos.y+(t*(rideStart.y-playerPos.y));
            pos.z = playerPos.z+(t*(rideStart.z-playerPos.z));
            pos.y += 200.0*sin(M_PI*(180.0f*t)/180.0);
            MBPlayerPosSetV(playerNo, &pos);
            HuPrcVSleep();
        }
        if(motId != MB_PLAYER_MOT_NONE) {
            MBPlayerMotionNoShiftSet(playerNo, motId, 0, 8, HU3D_MOTATTR_LOOP);
        }
        for(i=0; i<=8; i++) {
            t = i*0.125f;
            if(dir == 0) {
                MBPlayerRotSet(playerNo, 0, 90.0f*t, 0);
            } else {
                MBPlayerRotSet(playerNo, 0, 90.0f*-t, 0);
            }
            HuPrcVSleep();
        }
        steer = 0;
        vel = 0;
        MBWinCreateHelp(W04_MESS(2));
        seNo = HuAudFXPlay(MSM_SE_BD4_01);
        VECSubtract(&rideEnd, &rideStart, &pos);
        rot.z = 0;
        rot.x = 0;
        rot.y = 180.0*(atan2(pos.x, pos.z)/M_PI);
        baseRot = rot;
        ofsRot.z = 0;
        ofsRot.y = 0;
        ofsRot.x = 0;
        maxTime = VECMag(&pos)/5.0f;
        wave = 0;
        ridePos = rideStart; /* MP5 port: MP5's CPU looked for coins near this before it was first set */
        for(i=0; i<=maxTime; i++) {
            t = (float)i/maxTime;
            stkX = MBPadStkXGet(GWPlayer[playerNo].port);
            (void)stkX;
            stkY = MBPadStkYGet(GWPlayer[playerNo].port);
            vel *= 0.98f;
            if(t <= 0.9f) {
                if(!GWPlayer[playerNo].com) {
                    if(stkY > 8.0f) {
                        vel += 0.00015f*stkY;
                    } else if(stkY < 8.0f) {
                        vel += 0.00015f*stkY;
                    }
                } else if(MB4_CoinNearGet(&ridePos, &pos, 200.0f*(GWPlayer[playerNo].diff+2)) && fabs(pos.z-ridePos.z) > 20.0f*(5-GWPlayer[playerNo].diff)) {
                    if(pos.z < ridePos.z) {
                        vel += 0.0018000001f;
                    } else if(pos.z > ridePos.z) {
                        vel -= 0.0018000001f;
                    }
                }
                if(vel > 0.02f) {
                    vel = 0.02f;
                } else if(vel < -0.02f) {
                    vel = -0.02f;
                }
                steer += 0.75f*vel;
                if(steer > 1.0f) {
                    steer = 1.0f;
                } else if(steer < -1.0f) {
                    steer = -1.0f;
                }
            } else {
                steer *= 0.98f;
                vel *= 0.98f;
            }
            VECSubtract(&rideEnd, &rideStart, &pos);
            VECScale(&pos, &pos, t);
            VECAdd(&rideStart, &pos, &ridePos);
            ridePos.z -= 200.0f*steer;
            ridePos.y += 0.15000000596046448*(100.0*sin(M_PI*wave/180.0));
            wave += 3;
            if(t < 0.9f) {
                if(dir == 0) {
                    ofsRot.y = MB4_AngleLerp(1000.0f*vel, ofsRot.y, 0.5f);
                } else {
                    ofsRot.y = MB4_AngleLerp(-(1000.0f*vel), ofsRot.y, 0.5f);
                }
            } else {
                ofsRot.y = MB4_AngleLerp(0, ofsRot.y, 0.5f);
            }
            rot.x = baseRot.x+ofsRot.x;
            rot.y = baseRot.y+ofsRot.y;
            rot.z = baseRot.z+ofsRot.z;
            MBModelPosSetV(mb4_Work.mdlId[17], &ridePos);
            MBModelRotSetV(mb4_Work.mdlId[17], &rot);
            MBModelPosSet(mb4_Work.mdlId[21], ridePos.x, -200, ridePos.z);
            MBModelRotSetV(mb4_Work.mdlId[21], &rot);
            pos = ridePos;
            pos.y += 30.000002f;
            MBPlayerPosSetV(playerNo, &pos);
            MBPlayerRotSetV(playerNo, &rot);
            HuPrcVSleep();
        }
        MBTopWinKill();
        if(seNo != MSM_SENO_NONE) {
            HuAudFXStop(seNo);
        }
        seNo = MSM_SENO_NONE;
        MB4_SakanaPosInit();
        rot.x = -33;
        rot.y = 0;
        rot.z = 0;
        pos.x = 0;
        pos.y = 200;
        pos.z = 0;
        MBCameraModelViewSet(MBPlayerModelGet(playerNo), &rot, &pos, 2000, -1, 21);
        if(dir == 0) {
            for(masuIdNext=1; masuIdNext<=MBMasuNumGet(MASU_LAYER_DEFAULT); masuIdNext++) {
                if(MBMasuFlagGet(MASU_LAYER_DEFAULT, masuIdNext) & MB4EV_MASU_KIHON_R) {
                    break;
                }
            }
        } else {
            for(masuIdNext=1; masuIdNext<=MBMasuNumGet(MASU_LAYER_DEFAULT); masuIdNext++) {
                if(MBMasuFlagGet(MASU_LAYER_DEFAULT, masuIdNext) & MB4EV_MASU_KIHON_L) {
                    break;
                }
            }
        }
        if(masuIdNext > MBMasuNumGet(MASU_LAYER_DEFAULT)) {
            masuIdNext = masuIdStart;
        }
        MBMasuPosGet(MASU_LAYER_DEFAULT, masuIdNext, &endPos);
        MBPlayerPosGet(playerNo, &playerPos);
        VECSubtract(&endPos, &playerPos, &pos);
        MBPlayerRotSet(playerNo, 0, 180.0*(atan2(pos.x, pos.z)/M_PI), 0);
        MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_JUMP, 0, 8, HU3D_MOTATTR_NONE);
        for(i=0; i<=8; i++) {
            t = i*0.125f;
            if(dir == 0) {
                MBPlayerRotSet(playerNo, 0, 90.0f+(90.0f*t), 0);
            } else {
                MBPlayerRotSet(playerNo, 0, -90.0f-(90.0f*t), 0);
            }
            HuPrcVSleep();
        }
        for(i=0; i<=30.0f; i++) {
            t = i/30.0f;
            pos.x = playerPos.x+(t*(endPos.x-playerPos.x));
            pos.y = playerPos.y+(t*(endPos.y-playerPos.y));
            pos.z = playerPos.z+(t*(endPos.z-playerPos.z));
            pos.y += 200.0*sin(M_PI*(180.0f*t)/180.0);
            MBPlayerPosSetV(playerNo, &pos);
            HuPrcVSleep();
        }
        MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_IDLE, 0, 8, HU3D_MOTATTR_LOOP);
        GWPlayer[playerNo].space_curr = masuIdNext;
        MBPlayerPosGet(playerNo, &playerPos);
        MBCameraMotionWait();
        HuPrcSleep(30);
        MBModelDispSet(mb4_Work.mdlId[17], FALSE);
        MBModelDispSet(mb4_Work.mdlId[21], FALSE);
        MBModelAttrSet(mb4_Work.mdlId[17], HU3D_MOTATTR_PAUSE);
    }
    if(guideMdlId != MB_MODEL_NONE) {
        MBGuideEnd(guideMdlId);
    }
    MBModelDispSet(mb4_Work.mdlId[20], FALSE);
    MBModelDispSet(mb4_Work.mdlId[4], FALSE);
    masuIdStart = GWPlayer[playerNo].space_curr;
    MBMasuGet(MASU_LAYER_DEFAULT, masuIdStart);
    MBPlayerPosGet(playerNo, &playerPos);
    MBPlayerRotateStart(playerNo, 180, 15);
    while(!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    linkNum = MBMasuLinkTblGet(MASU_LAYER_DEFAULT, masuIdStart, linkTbl);
    for(i=0; i<linkNum; i++) {
        if(MBMasuFlagGet(MASU_LAYER_DEFAULT, linkTbl[i]) & MB4EV_MASU_KIHON_IN) {
            break;
        }
    }
    if(i < linkNum) {
        masuId = linkTbl[i];
        MBMasuPosGet(MASU_LAYER_DEFAULT, masuId, &endPos);
    } else {
        masuId = masuIdStart;
        endPos = playerPos;
        endPos.z = playerPos.z-200;
    }
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_RUN, 0, 8, HU3D_MOTATTR_NONE);
    for(i=0; i<=30.0f; i++) {
        t = i/30.0f;
        pos.x = playerPos.x+(t*(endPos.x-playerPos.x));
        pos.y = playerPos.y+(t*(endPos.y-playerPos.y));
        pos.z = playerPos.z+(t*(endPos.z-playerPos.z));
        MBPlayerPosSetV(playerNo, &pos);
        HuPrcVSleep();
    }
    GWPlayer[playerNo].space_curr = masuId;
    MBPlayerPosGet(playerNo, &playerPos);
    linkNum = MBMasuLinkTblGet(MASU_LAYER_DEFAULT, masuId, linkTbl);
    for(i=0; i<linkNum; i++) {
        if(MBMasuFlagGet(MASU_LAYER_DEFAULT, linkTbl[i]) & MB4EV_MASU_KIHON) {
            break;
        }
    }
    if(i < linkNum) {
        masuIdNext = linkTbl[i];
        MBMasuPosGet(MASU_LAYER_DEFAULT, masuIdNext, &endPos);
    } else {
        masuIdNext = masuIdStart;
        endPos = playerPos;
        endPos.z = playerPos.z-200;
    }
    MBPlayerPosFixEvent(playerNo, masuIdNext, FALSE);
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_JUMP, 0, 8, HU3D_MOTATTR_NONE);
    for(i=0; i<=30.0f; i++) {
        t = i/30.0f;
        pos.x = playerPos.x+(t*(endPos.x-playerPos.x));
        pos.y = playerPos.y+(t*(endPos.y-playerPos.y));
        pos.z = playerPos.z+(t*(endPos.z-playerPos.z));
        pos.y += 200.0*sin(M_PI*(180.0f*t)/180.0);
        MBPlayerPosSetV(playerNo, &pos);
        HuPrcVSleep();
    }
    GWPlayer[playerNo].space_curr = masuIdNext;
    MBPlayerPosGet(playerNo, &playerPos);
    if(choice == 0) {
        MB4_CoinDispUpdate(playerNo, MBPlayerCoinGet(playerNo)-coinStart, 20);
    }
    if(motId != MB_PLAYER_MOT_NONE) {
        MBPlayerMotionKill(playerNo, motId);
    }
    MB4_CoinClose();
    MB4_CoinEffClose();
}

/* ---- '?' dolphin (Iruka): the dolphin carries the player along its path to the landing space ------------- */

static void MB4Ev_Iruka(int playerNo)
{
    int i;
    int j;
    int masuIdStart;
    int masuIdEnd;
    int mode;
    int time;
    int seNo;
    int stepNum;
    int i0, i1, i2, i3;
    BOOL flipF;
    int motFly;
    int motRide;
    int motJump;
    float t;
    float angle;
    MASU *masuP;
    HuVecF playerPos;
    HuVecF startPos;
    HuVecF endPos;
    HuVecF dir;
    HuVecF rot;
    HuVecF rotTarget;
    HuVecF rotFrom;
    HuVecF rotTo;
    HuVecF rotToPrev;
    HuVecF pathPos;
    HuVecF ridePos;
    HuVecF pointA;
    HuVecF pointB;
    Mtx matrix;

    seNo = MSM_SENO_NONE; /* MP5 port: MP5 left it unset until the dolphin is reached */
    time = 0;
    masuIdStart = GWPlayer[playerNo].space_curr;
    MBMasuGet(MASU_LAYER_DEFAULT, masuIdStart);
    MBPlayerPosGet(playerNo, &playerPos);
    startPos = playerPos;
    motFly = MBPlayerMotionCreate(playerNo, CHARMOT_HSF_c000m1_376);
    motRide = MBPlayerMotionCreate(playerNo, CHARMOT_HSF_c000m1_435);
    motJump = MBPlayerMotionCreate(playerNo, CHARMOT_HSF_c000m1_354);
    for(i=1; i<=MBMasuNumGet(MASU_LAYER_DEFAULT); i++) {
        if(MBMasuFlagGet(MASU_LAYER_DEFAULT, i) & MB4EV_MASU_IRUKA_END) {
            break;
        }
    }
    if(i > MBMasuNumGet(MASU_LAYER_DEFAULT)) {
        i = masuIdStart;
    }
    masuIdEnd = i;
    MBMasuPosGet(MASU_LAYER_DEFAULT, masuIdEnd, &endPos);
    MBModelAttrReset(mb4_Work.mdlId[18], HU3D_MOTATTR_PAUSE);
    MBModelPosSetV(mb4_Work.mdlId[18], &mb4ev_IrukaPath[0]);
    MBMotionNoSet(mb4_Work.mdlId[18], 1, HU3D_MOTATTR_LOOP);
    MBModelDispSet(mb4_Work.mdlId[18], TRUE);
    MBCameraModelViewSet(mb4_Work.mdlId[18], NULL, NULL, 2000, -1, 63);
    HuPrcSleep(48);
    MBModelAttrReset(mb4_Work.mdlId[8], HU3D_MOTATTR_PAUSE);
    MBMotionTimeSet(mb4_Work.mdlId[8], 0);
    MBMotionSpeedSet(mb4_Work.mdlId[8], 1);
    mb4_Work.irukaBubble.time = 0;
    mb4_Work.irukaBubble.num = 30;
    mb4_Work.irukaBubble.frame = -1;
    MBCameraMotionWait();
    VECSubtract(&mb4ev_IrukaPath[1], &mb4ev_IrukaPath[0], &dir);
    rot.x = (180.0*(atan2(sqrtf((dir.x*dir.x)+(dir.z*dir.z)), dir.y)/M_PI))-90.0;
    rot.y = 180.0*(atan2(dir.x, dir.z)/M_PI);
    rot.z = 0;
    rotTarget = rot;
    rotToPrev = rotTarget;
    flipF = FALSE;
    mode = 0;
    for(i=0; i<99; i++) {
        pointA = mb4ev_IrukaPath[i];
        pointB = mb4ev_IrukaPath[i+1];
        i0 = i-1;
        i1 = i;
        i2 = i+1;
        i3 = i+2;
        if(i0 < 0) {
            i0 = i;
        }
        if(i2 > 99) {
            i2 = 99;
        }
        if(i3 > 99) {
            i3 = 99;
        }
        if(i != 0) {
            rotFrom = rotTo;
        } else {
            rotFrom = rot;
        }
        VECSubtract(&pointB, &pointA, &dir);
        rotTo.y = 180.0*(atan2(dir.x, dir.z)/M_PI);
        rotTo.x = (180.0*(atan2(sqrtf((dir.x*dir.x)+(dir.z*dir.z)), dir.y)/M_PI))-90.0;
        rotTo.z = 0;
        if(flipF) {
            rotTo.y += 180.0f;
            if(rotTo.y > 180.0f) {
                rotTo.y -= 360.0f;
            }
            if(rotTo.x == 0.0f) {
                rotTo.x = 180.0f;
            } else if(rotTo.x > 0.0f) {
                rotTo.x = 180.0f-rotTo.x;
            } else {
                rotTo.x = -180.0f-rotTo.x;
            }
        }
        angle = fabs(MB4_AngleDiff(rotToPrev.y, rotTo.y));
        if(angle > 90.0) {
            flipF ^= TRUE;
            if(flipF) {
                rotTo.y += 180.0f;
                if(rotTo.y > 180.0f) {
                    rotTo.y -= 360.0f;
                }
                if(rotTo.x == 0.0f) {
                    rotTo.x = 180.0f;
                } else if(rotTo.x > 0.0f) {
                    rotTo.x = 180.0f-rotTo.x;
                } else {
                    rotTo.x = -180.0f-rotTo.x;
                }
            } else {
                VECSubtract(&pointB, &pointA, &dir);
                rotTo.y = 180.0*(atan2(dir.x, dir.z)/M_PI);
                rotTo.x = (180.0*(atan2(sqrtf((dir.x*dir.x)+(dir.z*dir.z)), dir.y)/M_PI))-90.0;
                rotTo.z = 0;
            }
        }
        VECSubtract(&pointB, &pointA, &dir);
        stepNum = MB4_PathNextTimeGet(&mb4ev_IrukaPath[i0], &mb4ev_IrukaPath[i1], &mb4ev_IrukaPath[i2], &mb4ev_IrukaPath[i3])/30.000002f;
        for(j=1; j<=stepNum; j++) {
            t = (float)j/stepNum;
            MB4_HermiteCalcV(&mb4ev_IrukaPath[i0], &mb4ev_IrukaPath[i1], &mb4ev_IrukaPath[i2], &mb4ev_IrukaPath[i3], &pathPos, t);
            rotTarget.x = MB4_AngleLerpT(t, rotFrom.x, rotTo.x);
            rotTarget.y = MB4_AngleLerpT(t, rotFrom.y, rotTo.y);
            rotTarget.z = 0;
            rot.x = MB4_AngleLerp(rotTarget.x, rot.x, 2.5f);
            rot.y = MB4_AngleLerp(rotTarget.y, rot.y, 2.5f);
            rot.z = MB4_AngleLerp(rotTarget.z, rot.z, 2.5f);
            MBModelPosSetV(mb4_Work.mdlId[18], &pathPos);
            MBModelRotSetV(mb4_Work.mdlId[18], &rot);
            MTXIdentity(matrix);
            mtxRotCat(matrix, rot.x, rot.y, rot.z);
            ridePos.x = 0;
            ridePos.y = 30.000002f;
            ridePos.z = 10;
            MTXMultVec(matrix, &ridePos, &ridePos);
            VECAdd(&ridePos, &pathPos, &ridePos);
            switch(mode) {
                case 0:
                    if(i >= 1) {
                        HuAudFXPlay(MSM_SE_BD4_09);
                        MBPlayerMotionNoShiftSet(playerNo, motFly, 0, 8, HU3D_MOTATTR_NONE);
                        MBPlayerPosGet(playerNo, &playerPos);
                        startPos = playerPos;
                        mode++;
                        time = 0;
                    }
                    break;

                case 1:
                    time++;
                    t = time/24.0f;
                    VECSubtract(&ridePos, &startPos, &dir);
                    VECScale(&dir, &dir, t);
                    dir.y += 200.0*sin(M_PI*(180.0f*t)/180.0);
                    VECAdd(&startPos, &dir, &dir);
                    MBPlayerPosSetV(playerNo, &dir);
                    MBPlayerRotSet(playerNo, 0, 360.0f*-t, 0);
                    if(t >= 1.0f) {
                        seNo = HuAudFXPlay(MSM_SE_BD4_02);
                        MBPlayerPosFixEvent(playerNo, masuIdEnd, FALSE);
                        MBPlayerMotionNoShiftSet(playerNo, motRide, 0, 8, HU3D_MOTATTR_LOOP);
                        MBPlayerPosSetV(playerNo, &ridePos);
                        mode++;
                        time = 0;
                    }
                    break;

                case 2:
                    MBPlayerPosSetV(playerNo, &ridePos);
                    MBPlayerRotSetV(playerNo, &rot);
                    if(i >= 84) {
                        MBCameraModelViewSet(MBPlayerModelGet(playerNo), NULL, NULL, 2000, -1, 21);
                        MBPlayerMotionNoShiftSet(playerNo, motJump, 0, 8, HU3D_MOTATTR_NONE);
                        MBPlayerPosGet(playerNo, &playerPos);
                        startPos = playerPos;
                        mode++;
                        time = 0;
                    }
                    break;

                case 3:
                    time++;
                    t = time/30.0f;
                    VECSubtract(&endPos, &startPos, &dir);
                    VECScale(&dir, &dir, t);
                    dir.y += 200.0*sin(M_PI*(180.0f*t)/180.0);
                    VECAdd(&startPos, &dir, &dir);
                    MBPlayerPosSetV(playerNo, &dir);
                    MBPlayerRotSet(playerNo, 360.0f*t, 0, 0);
                    if(t >= 1.0f) {
                        if(seNo != MSM_SENO_NONE) {
                            HuAudFXStop(seNo);
                        }
                        seNo = MSM_SENO_NONE;
                        MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_DIZZY, 0, 8, HU3D_MOTATTR_LOOP);
                        MBPlayerPosSetV(playerNo, &endPos);
                        mode++;
                        time = 0;
                    }
                    break;

                case 4:
                    break;
            }
            if(mode >= 1 && mode <= 3) {
                int k;
                for(k=0; k<3; k++) {
                    dir.x = 50.0f*(MB4_RANDF()-0.5f);
                    dir.y = 50.0f*(MB4_RANDF()-0.5f);
                    dir.z = 50.0f*(MB4_RANDF()-0.5f);
                    MB4Ev_IrukaBubbleCreate(playerNo, &dir);
                }
            }
            HuPrcVSleep();
        }
        rotToPrev = rotTo;
    }
    MBPlayerPosSetV(playerNo, &endPos);
    MBPlayerRotSet(playerNo, 0, 0, 0);
    GWPlayer[playerNo].space_curr = masuIdEnd;
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_IDLE, 0, 8, HU3D_MOTATTR_LOOP);
    MBModelAttrSet(mb4_Work.mdlId[18], HU3D_MOTATTR_PAUSE);
    MBModelDispSet(mb4_Work.mdlId[18], FALSE);
    HuPrcSleep(60);
    masuP = MBMasuGet(MASU_LAYER_DEFAULT, masuIdEnd);
    for(i=0; i<masuP->linkNum; i++) {
        if((MBMasuFlagGet(MASU_LAYER_DEFAULT, masuP->linkTbl[i]) & MBBranchFlagGet()) == 0) {
            break;
        }
    }
    if(i < masuP->linkNum) {
        masuIdEnd = masuP->linkTbl[i];
        MBMasuPosGet(MASU_LAYER_DEFAULT, masuIdEnd, &endPos);
        MBPlayerPosGet(playerNo, &startPos);
    } else {
        MBPlayerPosGet(playerNo, &startPos);
        endPos = startPos;
    }
    VECSubtract(&endPos, &startPos, &dir);
    MBPlayerRotateStart(playerNo, 180.0*(atan2(dir.x, dir.z)/M_PI), 15);
    while(!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    MBPlayerPosFixPlayer(playerNo, masuIdEnd, FALSE);
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_RUN, 0, 8, HU3D_MOTATTR_NONE);
    for(i=0; i<=30.0f; i++) {
        t = i/30.0f;
        dir.x = startPos.x+(t*(endPos.x-startPos.x));
        dir.y = startPos.y+(t*(endPos.y-startPos.y));
        dir.z = startPos.z+(t*(endPos.z-startPos.z));
        MBPlayerPosSetV(playerNo, &dir);
        HuPrcVSleep();
    }
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_IDLE, 0, 8, HU3D_MOTATTR_LOOP);
    GWPlayer[playerNo].space_curr = masuIdEnd;
    MBModelAttrSet(mb4_Work.mdlId[8], HU3D_MOTATTR_PAUSE);
    MBMotionTimeSet(mb4_Work.mdlId[8], 0);
    MBMotionSpeedSet(mb4_Work.mdlId[8], 0);
    if(motFly != MB_PLAYER_MOT_NONE) {
        MBPlayerMotionKill(playerNo, motFly);
    }
    if(motRide != MB_PLAYER_MOT_NONE) {
        MBPlayerMotionKill(playerNo, motRide);
    }
    if(motJump != MB_PLAYER_MOT_NONE) {
        MBPlayerMotionKill(playerNo, motJump);
    }
}

/* ---- '?' whirlpool (Blow): the whirlpool throws the player up and drops them next to a star spot ----------- */

static void MB4Ev_Blow(int playerNo)
{
    int i;
    int masuIdStart;
    int masuIdIn;
    int masuId;
    int masuIdNext;
    int choice;
    int seNo;
    int linkNum;
    BOOL backF;
    int motBlow;
    int motFly;
    float t;
    float scaleY;
    float velY;
    MASU *masuP;
    HuVecF playerPos;
    HuVecF startPos;
    HuVecF inPos;
    HuVecF pos;
    HuVecF prevPos;
    HuVecF targetPos;
    HuVecF midPos;
    HuVecF rot;
    Mtx matrix;
    s16 linkTbl[MASU_LINK_MAX];

    masuIdStart = GWPlayer[playerNo].space_curr;
    masuP = MBMasuGet(MASU_LAYER_DEFAULT, masuIdStart);
    MBPlayerPosGet(playerNo, &playerPos);
    startPos = playerPos;
    motBlow = MBPlayerMotionCreate(playerNo, CHARMOT_HSF_c000m1_374);
    motFly = MBPlayerMotionCreate(playerNo, CHARMOT_HSF_c000m1_354);
    pos.x = 0;
    pos.y = 200;
    pos.z = 0;
    MBCameraModelViewSet(MBPlayerModelGet(playerNo), NULL, &pos, 2000, -1, 42);
    MBCameraMotionWait();
    for(i=0; i<masuP->linkNum; i++) {
        if(MBMasuFlagGet(MASU_LAYER_DEFAULT, masuP->linkTbl[i]) & MB4EV_MASU_BLOW_IN) {
            break;
        }
    }
    if(i < masuP->linkNum) {
        masuIdIn = masuP->linkTbl[i];
        MBMasuPosGet(MASU_LAYER_DEFAULT, masuIdIn, &inPos);
    } else {
        masuIdIn = masuIdStart;
        inPos.x = playerPos.x-200;
        inPos.y = playerPos.y;
        inPos.z = playerPos.z+200;
    }
    VECSubtract(&inPos, &playerPos, &pos);
    MBPlayerRotateStart(playerNo, 180.0*(atan2(pos.x, pos.z)/M_PI), 15);
    while(!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    MBAudFXPlay(MSM_SE_GUIDE_56);
    MBWinCreateChoice(MBWIN_TYPE_TALKEVENT, W04_MESS(3), HUWIN_SPEAKER_TERL, 0);
    MBTopWinAttrReset(HUWIN_ATTR_NOCANCEL);
    if(GWPlayer[playerNo].com) {
        if(MBMasuPathTypeLenGet(masuIdStart, MASU_TYPE_STAR) > 10) {
            MBComChoiceSetLeft();
        } else {
            MBComChoiceSetRight();
        }
    }
    MBTopWinWait();
    choice = MBWinLastChoiceGet();
    MBTopWinKill();
    if(choice == 0) {
        MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_JUMP, 0, 8, HU3D_MOTATTR_NONE);
        for(i=0; i<=30.0f; i++) {
            t = i/30.0f;
            pos.x = playerPos.x+(t*(inPos.x-playerPos.x));
            pos.y = playerPos.y+(t*(inPos.y-playerPos.y));
            pos.z = playerPos.z+(t*(inPos.z-playerPos.z));
            pos.y += 200.0*sin(M_PI*(180.0f*t)/180.0);
            MBPlayerPosSetV(playerNo, &pos);
            HuPrcVSleep();
        }
        MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_IDLE, 0, 8, HU3D_MOTATTR_LOOP);
        MBPlayerPosGet(playerNo, &playerPos);
        startPos = playerPos;
        pos.x = 0;
        pos.y = 200;
        pos.z = 0;
        MBCameraMasuViewSet(masuIdIn, NULL, &pos, 3000, -1, 21);
        HuPrcSleep(60);
        MBPlayerMotionNoShiftSet(playerNo, motBlow, 0, 8, HU3D_MOTATTR_NONE);
        do {
            HuPrcVSleep();
        } while(!MBPlayerMotionEndCheck(playerNo) || MBMotionShiftIDGet(MBPlayerModelGet(playerNo)) != -1); /* MP5 port: MP5 asked Hu3DMotionShiftIDGet with the board model number */
        MBCameraQuakeSet(60, 50);
        seNo = HuAudFXPlay(MSM_SE_BD4_03);
        HuPrcSleep(60);
        if(seNo != MSM_SENO_NONE) {
            HuAudFXStop(seNo);
        }
        seNo = HuAudFXPlay(MSM_SE_BD4_04);
        MBPlayerMotionNoShiftSet(playerNo, motFly, 0, 8, HU3D_MOTATTR_LOOP);
        for(i=1; i<=MBMasuNumGet(MASU_LAYER_DEFAULT); i++) {
            if(MBMasuTypeGet(MASU_LAYER_DEFAULT, i) == MASU_TYPE_STAR) {
                break;
            }
        }
        if(i > MBMasuNumGet(MASU_LAYER_DEFAULT)) {
            i = masuIdStart;
        }
        masuId = i;
        if(MB4_RANDF() < 0.65f) {
            backF = TRUE;
        } else {
            backF = FALSE;
        }
        while(1) {
            if(backF) {
                linkNum = MBMasuLinkTblGet(MASU_LAYER_DEFAULT, masuId, linkTbl);
            } else {
                masuP = MBMasuGet(MASU_LAYER_DEFAULT, masuId);
                linkNum = masuP->linkNum;
                for(i=0; i<linkNum; i++) {
                    linkTbl[i] = masuP->linkTbl[i];
                }
            }
            if(linkNum > 0) {
                for(i=0; i<linkNum; i++) {
                    if((MBMasuFlagGet(MASU_LAYER_DEFAULT, linkTbl[i]) & MBBranchFlagGet()) == 0) {
                        break;
                    }
                }
                if(i < linkNum) {
                    masuIdNext = linkTbl[i];
                } else {
                    masuIdNext = masuId;
                }
            } else {
                masuIdNext = masuId;
            }
            if(masuId != masuIdNext && MBMasuTypeGet(MASU_LAYER_DEFAULT, masuIdNext) == MASU_TYPE_NONE) {
                masuId = masuIdNext;
                continue;
            }
            break;
        }
        MBPlayerPosFixEvent(playerNo, masuIdNext, FALSE);
        MBMasuPosGet(MASU_LAYER_DEFAULT, masuIdNext, &targetPos);
        VECSubtract(&targetPos, &playerPos, &pos);
        VECScale(&pos, &pos, 0.5f);
        VECAdd(&playerPos, &pos, &midPos);
        if(playerPos.y > targetPos.y) {
            midPos.y = 5000.0f+playerPos.y+VECMag(&pos);
        } else {
            midPos.y = 5000.0f+targetPos.y+VECMag(&pos);
        }
        MBPlayerPosGet(playerNo, &pos);
        MBModelPosSetV(mb4_Work.mdlId[19], &pos);
        MBModelDispSet(mb4_Work.mdlId[19], TRUE);
        MBMotionTimeSet(mb4_Work.mdlId[19], 0);
        MBModelAttrSet(mb4_Work.mdlId[19], HU3D_MOTATTR_LOOP);
        MBModelAlphaSet(mb4_Work.mdlId[19], 0);
        MBModelScaleSet(mb4_Work.mdlId[19], 0, 0, 0);
        HuPrcVSleep();
        MBPlayerPosGet(playerNo, &playerPos);
        playerPos = pos;
        MBPlayerRotGet(playerNo, &rot);
        for(i=0; i<=30.0f; i++) {
            t = i/30.0f;
            MBModelAlphaSet(mb4_Work.mdlId[19], 255.0f*t);
            MBModelScaleSet(mb4_Work.mdlId[19], t, 0.5f*t, t);
            Hu3DModelObjMtxGet(MBModelIdGet(mb4_Work.mdlId[19]), "i_hook", matrix);
            playerPos.x = matrix[0][3];
            playerPos.y = matrix[1][3];
            playerPos.z = matrix[2][3];
            rot.y += 10.0f;
            MBPlayerPosSetV(playerNo, &playerPos);
            MBPlayerRotSet(playerNo, 0, rot.y, 0);
            HuPrcVSleep();
        }
        for(i=0; i<=60.0f; i++) {
            scaleY = 0.5+(0.05000000074505806*sin(M_PI*(720.0f*(i/60.0f))/180.0));
            MBModelAlphaSet(mb4_Work.mdlId[19], 255);
            MBModelScaleSet(mb4_Work.mdlId[19], 1, scaleY, 1);
            Hu3DModelObjMtxGet(MBModelIdGet(mb4_Work.mdlId[19]), "i_hook", matrix);
            playerPos.x = matrix[0][3];
            playerPos.y = matrix[1][3];
            playerPos.z = matrix[2][3];
            rot.y += 10.0f;
            MBPlayerPosSetV(playerNo, &playerPos);
            MBPlayerRotSet(playerNo, 0, rot.y, 0);
            HuPrcVSleep();
        }
        omVibrate(playerNo, 12, 4, 2);
        if(seNo != MSM_SENO_NONE) {
            HuAudFXFadeOut(seNo, 1000);
        }
        seNo = HuAudFXPlay(MSM_SE_BD4_05);
        pos = playerPos;
        for(i=0; i<=21.0f; i++) {
            MBModelScaleSet(mb4_Work.mdlId[19], 1, 0.5f+(i/21.0f), 1);
            Hu3DModelObjMtxGet(MBModelIdGet(mb4_Work.mdlId[19]), "i_hook", matrix);
            playerPos.x = matrix[0][3];
            playerPos.y = matrix[1][3];
            playerPos.z = matrix[2][3];
            rot.y += 10.0f;
            MBPlayerPosSetV(playerNo, &playerPos);
            MBPlayerRotSet(playerNo, 0, rot.y, 0);
            pos = playerPos;
            HuPrcVSleep();
        }
        if(seNo != MSM_SENO_NONE) {
            HuAudFXFadeOut(seNo, 1000);
        }
        WipeColorSet(255, 255, 255);
        WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_CROSSCOPY, 1);
        while(WipeCheckEnd()) {
            HuPrcVSleep();
        }
        MBModelDispSet(mb4_Work.mdlId[19], FALSE);
        GWPlayer[playerNo].space_curr = masuIdNext;
        MBPlayerPosFixEvent(playerNo, masuIdNext, TRUE);
        MBPlayerMotionSpeedSet(playerNo, 0);
        MBCameraSkipSet(FALSE);
        pos.x = 0;
        pos.y = 200;
        pos.z = 0;
        MBCameraMasuViewSet(masuIdNext, NULL, &pos, -1, -1, 1);
        MBCameraMotionWait();
        MBCameraSkipSet(TRUE);
        WipeCreate(WIPE_MODE_IN, WIPE_TYPE_CROSSCOPY, 30);
        startPos = targetPos;
        startPos.y += 3000.0f;
        midPos = targetPos;
        midPos.y += 1500.0f;
        for(i=0; i<=30.0f; i++) {
            t = i/30.0f;
            MB4_BezierCalcV(&startPos, &midPos, &targetPos, &playerPos, 0.5f+(0.5f*t));
            MB4_BezierCalcV(&startPos, &midPos, &targetPos, &pos, (0.5f+(0.5f*t))-0.01f);
            VECSubtract(&pos, &playerPos, &pos);
            rot.z = 0;
            rot.y = 0;
            rot.x = 0;
            MBPlayerPosSetV(playerNo, &playerPos);
            MBPlayerRotSetV(playerNo, &rot);
            HuPrcVSleep();
        }
        MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_DIZZY, 0, 8, HU3D_MOTATTR_LOOP);
        MTXIdentity(matrix);
        MB4_PlayerMtxSet(playerNo, matrix);
        playerPos = targetPos;
        rot.z = 0;
        rot.y = 0;
        rot.x = 0;
        velY = 35.0f;
        do {
            HuPrcVSleep();
            playerPos.y += velY;
            velY -= 1.6333334f;
            MBPlayerPosSetV(playerNo, &playerPos);
            MBPlayerRotSetV(playerNo, &rot);
        } while(playerPos.y > targetPos.y || velY >= 0.0f);
        MBPlayerPosSetV(playerNo, &targetPos);
        MBPlayerRotSet(playerNo, 0, 0, 0);
        HuPrcSleep(60);
        MBPlayerMotionSpeedSet(playerNo, 1);
        MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_IDLE, 0, 8, HU3D_MOTATTR_LOOP);
        pos.x = 0;
        pos.y = 200;
        pos.z = 0;
        MBCameraMasuViewSet(masuIdNext, NULL, &pos, 1500, -1, 42);
        MBCameraMotionWait();
    }
    if(motBlow != MB_PLAYER_MOT_NONE) {
        MBPlayerMotionKill(playerNo, motBlow);
    }
    if(motFly != MB_PLAYER_MOT_NONE) {
        MBPlayerMotionKill(playerNo, motFly);
    }
}

/* ---- '?' clams (Kaisoo): pick one of three clams in 5 seconds, a capsule (or nothing) is inside ------------ */

static void MB4Ev_Kaisoo(int playerNo)
{
    int i;
    int masuIdStart;
    int sel;
    int moveWait;
    int timer;
    int capsuleNo;
    int comPhase;
    int maxCapsule;
    u16 btn;
    s8 stkX;
    s8 stkY;
    BOOL fullF;
    MBMODELID focusMdlId;
    MBMODELID capsuleMdlId;
    MBMODELID itemMdlId;
    s16 sprId;
    s16 timerId;
    float t;
    float scale;
    float time;
    float dist;
    float angle;
    HuVecF playerPos;
    HuVecF startPos;
    HuVecF pos;
    HuVecF itemPos;
    HuVecF camRot;
    HuVecF rot;
    HuVecF sprPos;

    capsuleNo = CAPSULE_NULL; /* MP5 port: MP5 left it unset when no capsule is in the clam */
    masuIdStart = GWPlayer[playerNo].space_curr;
    MBMasuGet(MASU_LAYER_DEFAULT, masuIdStart);
    MBPlayerPosGet(playerNo, &playerPos);
    startPos = playerPos;
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_IDLE, 0, 8, HU3D_MOTATTR_NONE);
    MBCameraRotGet(&camRot); /* MP5 port: MP5 read MBCameraGet()->rot (and ->zoom, unused); the layer's MBCAMERA is a stand-in */
    focusMdlId = MBModelCreate(BOARD_HSF_coin, NULL, FALSE);
    MBModelDispSet(focusMdlId, FALSE);
    MBPlayerPosGet(playerNo, &pos);
    pos.x += 500;
    pos.z -= 500;
    MBModelPosSetV(focusMdlId, &pos);
    rot.x = camRot.x;
    rot.y = camRot.y-45;
    rot.z = camRot.z;
    MBCameraModelViewSet(focusMdlId, &rot, NULL, 2000, -1, 42);
    MBCameraMotionWait();
    MBPlayerRotateStart(playerNo, 135, 15);
    while(!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    for(i=0; i<4; i++) {
        if(i != playerNo && masuIdStart == GWPlayer[i].space_curr) {
            break;
        }
    }
    if(i >= 4) {
        MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_RUN, 0, 8, HU3D_MOTATTR_LOOP);
        for(i=0; i<=30.0f; i++) {
            t = i/30.0f;
            playerPos.x = startPos.x+(200.0*sin(M_PI*(90.0f*t)/180.0));
            playerPos.z = startPos.z-(200.0*sin(M_PI*(90.0f*t)/180.0));
            MBPlayerPosSetV(playerNo, &playerPos);
            MBPlayerRotSet(playerNo, 0, 135, 0);
            HuPrcVSleep();
        }
    } else {
        MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_JUMP, 0, 8, HU3D_MOTATTR_NONE);
        for(i=0; i<=27.0f; i++) {
            t = i/27.0f;
            playerPos.x = startPos.x+(200.0f*t);
            playerPos.z = startPos.z-(200.0f*t);
            playerPos.y = startPos.y+(250.0*sin(M_PI*(180.0f*t)/180.0));
            MBPlayerPosSetV(playerNo, &playerPos);
            MBPlayerRotSet(playerNo, 0, 135, 0);
            HuPrcVSleep();
        }
    }
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_IDLE, 0, 8, HU3D_MOTATTR_LOOP);
    MBWinCreate(MBWIN_TYPE_TALKEVENT, W04_MESS(4), HUWIN_SPEAKER_PUKU2);
    MBTopWinWait();
    MBTopWinKill();
    sprId = espEntry(Mb5DataNum(BOARD_ANM_cursor), 2000, 0); /* MP5 port: MP5 data number mapped */
    espDispOn(sprId);
    espDrawNoSet(sprId, 0);
    espAttrSet(sprId, HUSPR_ATTR_NOANIM);
    espBankSet(sprId, 0);
    Hu3D3Dto2D(&mb4ev_KaiPosTbl[1], HU3D_CAM0, &sprPos);
    espPosSet(sprId, sprPos.x, sprPos.y);
    sel = 1;
    moveWait = 0;
    capsuleMdlId = MB_MODEL_NONE;
    fullF = FALSE;
    MBWinCreateHelp(W04_MESS(5));
    timerId = MGSeqCreate(MG_SEQ_TYPE_TIMER, 5, -1, -1); /* MP5 port: MP5 GameMesCreate(GAMEMES_MES_TIMER, 5, -1, -1) */
    if(!GWPlayer[playerNo].com) {
        for(timer=300; timer>=0; timer--) {
            HuPrcVSleep();
            MGSeqParamSet(timerId, 1, (timer+58)/60); /* MP5 port: GameMesDispSet(timer, GAMEMES_DISP_UPDATE, ...) */
            if(moveWait <= 0) {
                stkX = MBPadStkXGet(GWPlayer[playerNo].port);
                stkY = MBPadStkYGet(GWPlayer[playerNo].port);
                btn = HuPadBtnDown[GWPlayer[playerNo].port];
            } else {
                btn = 0;
                stkY = 0;
                stkX = 0;
                moveWait--;
            }
            (void)stkY;
            if(stkX < -8) {
                sel--;
                moveWait = 19;
            } else if(stkX > 8) {
                sel++;
                moveWait = 19;
            }
            if(sel < 0) {
                sel = 0;
            } else if(sel > 2) {
                sel = 2;
            }
            Hu3D3Dto2D(&mb4ev_KaiPosTbl[sel], HU3D_CAM0, &pos);
            sprPos.x += 0.1f*(pos.x-sprPos.x);
            sprPos.y += 0.1f*(pos.y-sprPos.y);
            espPosSet(sprId, sprPos.x, sprPos.y);
            if(btn & PAD_BUTTON_A) {
                break;
            }
        }
    } else {
        comPhase = 0;
        moveWait = 30.0f+(0.5f*(60.0f*MB4_RANDF()));
        for(timer=300; timer>=0; timer--) {
            HuPrcVSleep();
            MGSeqParamSet(timerId, 1, (timer+58)/60);
            btn = 0;
            stkY = 0;
            stkX = 0;
            if(comPhase) {
                if(--moveWait <= 0) {
                    btn = PAD_BUTTON_A;
                }
            } else {
                if(--moveWait <= 0) {
                    if(MB4_RANDF() < 0.33f) {
                        stkX = 0;
                    } else if(MB4_RANDF() < 0.5f) {
                        stkX = -16;
                    } else {
                        stkX = 16;
                    }
                    comPhase++;
                    moveWait = 60.0f+(0.5f*(60.0f*MB4_RANDF()));
                }
            }
            if(stkX < -8) {
                sel--;
                moveWait = 19;
            } else if(stkX > 8) {
                sel++;
                moveWait = 19;
            }
            if(sel < 0) {
                sel = 0;
            } else if(sel > 2) {
                sel = 2;
            }
            Hu3D3Dto2D(&mb4ev_KaiPosTbl[sel], HU3D_CAM0, &pos);
            sprPos.x += 0.1f*(pos.x-sprPos.x);
            sprPos.y += 0.1f*(pos.y-sprPos.y);
            espPosSet(sprId, sprPos.x, sprPos.y);
            if(btn & PAD_BUTTON_A) {
                break;
            }
        }
    }
    MGSeqParamSet(timerId, 2, -1);
    espKill(sprId);
    MBTopWinKill();
    i = (frand() & 0x7FFF)%5;
    if(i < 3 && i >= 0) {
        capsuleNo = mb4ev_Puku2CapsuleTbl[(frand() & 0x7FFF)%9];
        if(GWTeamFGet() && capsuleNo == CAPSULE_MIRACLE) {
            capsuleNo = CAPSULE_SKINOKO;
        }
        capsuleMdlId = MBModelCreate(MBCapsuleMdlGet(capsuleNo), NULL, FALSE);
        MBModelAttrSet(capsuleMdlId, HU3D_MOTATTR_LOOP);
        itemMdlId = capsuleMdlId;
    } else {
        if(frand() & 1) {
            itemMdlId = mb4_Work.mdlId[13];
        } else {
            itemMdlId = mb4_Work.mdlId[14];
        }
    }
    MBModelPosSetV(itemMdlId, &mb4ev_KaiPosTbl[sel]);
    MBModelRotSet(itemMdlId, 0, -45, 0);
    MBModelScaleSet(itemMdlId, 0.5f, 0.5f, 0.5f);
    MBModelDispSet(itemMdlId, TRUE);
    MBModelLayerSet(itemMdlId, 2);
    MBMotionSpeedSet(mb4_Work.mdlId[9+sel], 1);
    MBMotionTimeSet(mb4_Work.mdlId[9+sel], 0);
    HuAudFXPlay(MSM_SE_BD4_06);
    i = 0;
    do {
        if(i++ < 30) {
            angle = -45.0f+(60.0f*(MB4_RANDF()-0.5f));
            pos.x = mb4ev_KaiPosTbl[sel].x+(75.0*sin(M_PI*angle/180.0));
            pos.y = mb4ev_KaiPosTbl[sel].y;
            pos.z = mb4ev_KaiPosTbl[sel].z+(75.0*cos(M_PI*angle/180.0));
            MB4_BubbleEffCreate(&pos, 180, 0.5f+(0.5f*MB4_RANDF()));
        }
        HuPrcVSleep();
    } while(!MBMotionEndCheck(mb4_Work.mdlId[9+sel]));
    HuAudFXPlay(MSM_SE_BOARD_110);
    for(i=0; i<=60.0f; i++) {
        t = i/60.0f;
        itemPos = mb4ev_KaiPosTbl[sel];
        itemPos.y += 150.0*sin(M_PI*(90.0f*t)/180.0);
        scale = 0.5f+(0.5f*t);
        MBModelPosSetV(itemMdlId, &itemPos);
        MBModelRotSet(itemMdlId, 0, -45, 0);
        MBModelScaleSet(itemMdlId, scale, scale, scale);
        HuPrcVSleep();
    }
    maxCapsule = MBPlayerCapsuleMaxGet();
    if(MBPlayerCapsuleNumGet(playerNo) >= maxCapsule && itemMdlId == capsuleMdlId) {
        MBWinCreate(MBWIN_TYPE_TALKEVENT, W04_MESS(6), HUWIN_SPEAKER_PUKU2);
        time = 0;
        do {
            if(time >= 1.0f) {
                time -= 1.0f;
            }
            time += 0.011111111f;
            if(time > 1.0f) {
                time = 1.0f;
            }
            itemPos = mb4ev_KaiPosTbl[sel];
            itemPos.y += 150.0+(0.20000000298023224*(100.0*sin(M_PI*(360.0f*time)/180.0)));
            MBModelPosSetV(itemMdlId, &itemPos);
            HuPrcVSleep();
        } while(!MBTopWinDoneCheck() || time < 1.0f);
        MBTopWinKill();
        for(i=0; i<=60.0f; i++) {
            t = i/60.0f;
            itemPos = mb4ev_KaiPosTbl[sel];
            itemPos.y += 150.0*cos(M_PI*(90.0f*t)/180.0);
            scale = 1.0f-(0.5f*t);
            MBModelPosSetV(itemMdlId, &itemPos);
            MBModelRotSet(itemMdlId, 0, -45, 0);
            MBModelScaleSet(itemMdlId, scale, scale, scale);
            HuPrcVSleep();
        }
        MBMotionSpeedSet(mb4_Work.mdlId[9+sel], -1);
        do {
            HuPrcVSleep();
        } while(MBMotionTimeGet(mb4_Work.mdlId[9+sel]) > 0.0f);
        fullF = TRUE;
    } else {
        for(i=0; i<=90.0f; i++) {
            itemPos = mb4ev_KaiPosTbl[sel];
            itemPos.y += 150.0+(0.20000000298023224*(100.0*sin(M_PI*(360.0f*(i/90.0f))/180.0)));
            MBModelPosSetV(itemMdlId, &itemPos);
            HuPrcVSleep();
        }
        VECSubtract(&itemPos, &playerPos, &pos);
        pos.y = 0;
        dist = VECMag(&pos);
        angle = 180.0*(atan2(pos.x, pos.z)/M_PI);
        HuAudFXPlay(MSM_SE_BOARD_38);
        for(i=0; i<=120.0f; i++) {
            t = i/120.0f;
            itemPos.x = playerPos.x+((dist*(1.0f-t))*sin(M_PI*((720.0f*t)+angle)/180.0));
            itemPos.z = playerPos.z+((dist*(1.0f-t))*cos(M_PI*((720.0f*t)+angle)/180.0));
            itemPos.y = ((150.0f*(1.0f-t))+mb4ev_KaiPosTbl[sel].y)-(50.0f*t);
            scale = 1.0f-t;
            MBModelPosSetV(itemMdlId, &itemPos);
            MBModelScaleSet(itemMdlId, scale, scale, scale);
            HuPrcVSleep();
        }
        MBModelDispSet(itemMdlId, FALSE);
    }
    MBPlayerRotateStart(playerNo, 0, 15);
    while(!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    rot = camRot;
    pos.x = 0;
    pos.z = 0;
    pos.y = 200;
    MBCameraModelViewSet(MBPlayerModelGet(playerNo), &rot, &pos, 2000, -1, 42);
    MBCameraMotionWait();
    if(itemMdlId == mb4_Work.mdlId[12]) {
        MBCoinAddExec(playerNo, 10);
        MBPlayerPosGet(playerNo, &pos);
        pos.y += 250;
        MBCoinDispCreateSe(&pos, 10);
        MBAudFXPlay(MSM_SE_CMN_16);
        MBPlayerWinLoseVoicePlay(playerNo, MB_PLAYER_MOT_COINWIN, CHARVOICEID(2));
        MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_COINWIN, 0, 8, HU3D_MOTATTR_NONE);
    } else if(itemMdlId == capsuleMdlId && !fullF) {
        MBPlayerCapsuleAdd(playerNo, capsuleNo);
        MBPlayerWinLoseVoicePlay(playerNo, MB_PLAYER_MOT_COINWIN, CHARVOICEID(2));
        MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_COINWIN, 0, 8, HU3D_MOTATTR_NONE);
    } else {
        MBPlayerWinLoseVoicePlay(playerNo, MB_PLAYER_MOT_COINLOSE, CHARVOICEID(10));
        MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_COINLOSE, 0, 8, HU3D_MOTATTR_NONE);
    }
    do {
        HuPrcVSleep();
    } while(!MBPlayerMotionEndCheck(playerNo) || MBMotionShiftIDGet(MBPlayerModelGet(playerNo)) != -1);
    if(itemMdlId == mb4_Work.mdlId[12]) {
        MBWinCreate(MBWIN_TYPE_TALKEVENT, W04_MESS(7), HUWIN_SPEAKER_NONE);
    } else if(itemMdlId == capsuleMdlId) {
        if(!fullF) {
            MBWinCreate(MBWIN_TYPE_TALKEVENT, W04_MESS(8), HUWIN_SPEAKER_NONE);
            MBTopWinInsertMesSet(MBCapsuleMesGet(capsuleNo), 0);
        }
    } else {
        MBWinCreate(MBWIN_TYPE_TALKEVENT, W04_MESS(9), HUWIN_SPEAKER_NONE);
    }
    MBTopWinWait();
    MBTopWinKill();
    if(itemMdlId == capsuleMdlId && capsuleNo == CAPSULE_MIRACLE) {
        MB3MiracleGetExec(playerNo);
    }
    MBMotionSpeedSet(mb4_Work.mdlId[9+sel], -3);
    MBPlayerRotateStart(playerNo, -45, 15);
    while(!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    for(i=0; i<4; i++) {
        if(i != playerNo && masuIdStart == GWPlayer[i].space_curr) {
            break;
        }
    }
    if(i >= 4) {
        MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_RUN, 0, 8, HU3D_MOTATTR_LOOP);
        for(i=0; i<=30.0f; i++) {
            t = i/30.0f;
            playerPos.x = startPos.x+(200.0*cos(M_PI*(90.0f*t)/180.0));
            playerPos.z = startPos.z-(200.0*cos(M_PI*(90.0f*t)/180.0));
            MBPlayerPosSetV(playerNo, &playerPos);
            MBPlayerRotSet(playerNo, 0, -45, 0);
            HuPrcVSleep();
        }
    } else {
        MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_JUMP, 0, 8, HU3D_MOTATTR_NONE);
        for(i=0; i<=27.0f; i++) {
            t = i/27.0f;
            playerPos.x = startPos.x+(200.0f*(1.0f-t));
            playerPos.z = startPos.z-(200.0f*(1.0f-t));
            playerPos.y = startPos.y+(250.0*sin(M_PI*(180.0f*t)/180.0));
            MBPlayerPosSetV(playerNo, &playerPos);
            MBPlayerRotSet(playerNo, 0, -45, 0);
            HuPrcVSleep();
        }
    }
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_IDLE, 0, 8, HU3D_MOTATTR_LOOP);
    MBPlayerRotateStart(playerNo, 0, 15);
    while(!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    do {
        HuPrcVSleep();
    } while(MBMotionTimeGet(mb4_Work.mdlId[9+sel]) > 0.0f);
    MBMotionSpeedSet(mb4_Work.mdlId[9+sel], 0);
    MBMotionTimeSet(mb4_Work.mdlId[9+sel], 0);
    if(focusMdlId != MB_MODEL_NONE) {
        MBModelKill(focusMdlId);
    }
    if(capsuleMdlId != MB_MODEL_NONE) {
        MBModelKill(capsuleMdlId);
    }
}

static int MB4_MasuPathCheck(s16 id, u32 flag, s16 *linkTbl, BOOL endF)
{
    return -1;
}

static void MB4_CoinDispUpdate(int playerNo, int coinNum, int coinMax)
{
    int motId;
    s16 dispNo;
    HuVecF pos;

    motId = MB_PLAYER_MOT_NONE;
    MBPlayerRotateStart(playerNo, 0, 15);
    while(!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    if(coinNum > 0) {
        MBPlayerPosGet(playerNo, &pos);
        pos.y += 250;
        dispNo = MBCoinDispCreateSe(&pos, coinNum);
    } else {
        dispNo = -1;
    }
    if(coinNum <= 0) {
        MBPlayerWinLoseVoicePlay(playerNo, MB_PLAYER_MOT_COINLOSE, CHARVOICEID(10));
        MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_COINLOSE, 0, 8, HU3D_MOTATTR_NONE);
    } else if(coinNum < coinMax) {
        MBPlayerWinLoseVoicePlay(playerNo, MB_PLAYER_MOT_COINWIN, CHARVOICEID(5));
        MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_COINWIN, 0, 8, HU3D_MOTATTR_NONE);
    } else {
        MBPlayerWinLoseVoicePlay(playerNo, MB_PLAYER_MOT_COINWIN, CHARVOICEID(5));
        motId = MBPlayerMotionCreate(playerNo, CHARMOT_HSF_c000m1_356);
        MBPlayerMotionNoShiftSet(playerNo, motId, 0, 8, HU3D_MOTATTR_NONE);
    }
    do {
        HuPrcVSleep();
    } while(!MBPlayerMotionEndCheck(playerNo) || MBMotionShiftIDGet(MBPlayerModelGet(playerNo)) != -1);
    MBPlayerMotionNoShiftSet(playerNo, MB_PLAYER_MOT_IDLE, 0, 8, HU3D_MOTATTR_NONE);
    do {
        HuPrcVSleep();
    } while(MBMotionShiftIDGet(MBPlayerModelGet(playerNo)) != -1);
    if(dispNo != -1) {
        while(!MBCoinDispKillCheck(dispNo)) {
            HuPrcVSleep();
        }
    }
    if(motId != MB_PLAYER_MOT_NONE) {
        MBPlayerMotionKill(playerNo, motId);
    }
}

/* ---- bubbles from the players, the capsule characters and the board -------------------------------------- */

static void MB4Ev_IrukaBubbleCreate(int playerNo, HuVecF *ofs)
{
    int charNo = Mb5CharNo(playerNo);
    int life;
    HuVecF pos;
    Mtx matrix;

    Hu3DModelObjMtxGet(MBModelIdGet(MBPlayerModelGet(playerNo)), "ske_head", matrix);
    pos.x = mb4ev_IrukaBubbleOfsTbl[charNo].z; /* MP5 reads the table z, y, x */
    pos.y = mb4ev_IrukaBubbleOfsTbl[charNo].y;
    pos.z = mb4ev_IrukaBubbleOfsTbl[charNo].x;
    MTXMultVec(matrix, &pos, &pos);
    VECAdd(&pos, ofs, &pos);
    life = 120.0f*(1.0f+(0.2f*MB4_RANDF()));
    MB4_BubbleEffCreate(&pos, life, mb4ev_IrukaTPLvlScaleTbl[charNo]*(0.3f+(0.7f*MB4_RANDF())));
}

static void MB4Ev_PlayerBubbleCreate(int playerNo)
{
    int charNo = Mb5CharNo(playerNo);
    int life;
    HuVecF pos;
    Mtx matrix;

    Hu3DModelObjMtxGet(MBModelIdGet(MBPlayerModelGet(playerNo)), "ske_head", matrix);
    pos.x = mb4ev_IrukaBubbleOfsTbl[charNo].z;
    pos.y = mb4ev_IrukaBubbleOfsTbl[charNo].y;
    pos.z = mb4ev_IrukaBubbleOfsTbl[charNo].x;
    MTXMultVec(matrix, &pos, &pos);
    VECAdd(&pos, &mb4_PlayerBubbleBasePos, &pos);
    life = 120.0f*(1.0f+(0.2f*MB4_RANDF()));
    MB4_BubbleEffCreate(&pos, life, mb4ev_IrukaTPLvlScaleTbl[charNo]*(0.3f+(0.7f*MB4_RANDF())));
}

/* capsule scenes on this board: the capsule characters blow bubbles (MP5 capmain MBCapsuleEffHookSet) */
static void MB4_CapsuleEffHook(int capsuleNo, int type, int mdlId, BOOL flag1, BOOL flag2, BOOL flag3)
{
    int i;
    HuVecF pos;
    HuVecF rot;
    HuVecF ofs;
    Mtx mtx;
    float angle;
    MB4_CAPSULE_BUBBLE *bubbleP;

    switch(capsuleNo) {
        case CAPSULE_VS:
        case CAPSULE_KOOPA:
            bubbleP = &mb4_Work.capsuleBubble;
            bubbleP->loopF = FALSE;
            if(type >= 1 && type < 3) {
                bubbleP->capsuleNo = -1;
                bubbleP->mdlId = -1;
            } else if(type >= 3 && type < 5) {
                bubbleP->num = 8.0f+(5.0f*MB4_RANDF());
                bubbleP->frame = frand();
                bubbleP->time = 0;
                bubbleP->capsuleNo = CAPSULE_KOOPA;
                bubbleP->mdlId = mdlId;
                mb4_Work.capsuleBubbleFlag = flag1;
            }
            if(type == 4) {
                bubbleP->loopF = TRUE;
            }
            return;

        case CAPSULE_INVALID:
            bubbleP = &mb4_Work.capsuleBubble2;
            bubbleP->loopF = FALSE;
            if(type >= 1 && type < 3) {
                bubbleP->capsuleNo = -1;
                bubbleP->mdlId = -1;
            } else if(type >= 3 && type < 5) {
                bubbleP->num = 8.0f+(5.0f*MB4_RANDF());
                bubbleP->frame = frand();
                bubbleP->time = 0;
                bubbleP->capsuleNo = CAPSULE_INVALID;
                bubbleP->mdlId = mdlId;
            }
            if(type == 4) {
                bubbleP->loopF = TRUE;
            }
            break;

        case CAPSULE_KILLER:
            switch(type) {
                case 5:
                    for(i=0; i<2; i++) {
                        MBModelPosGet(mdlId, &pos);
                        MBModelRotGet(mdlId, &rot);
                        mtxRot(mtx, -rot.x, rot.y, rot.z);
                        ofs.x = 0;
                        ofs.y = 0;
                        ofs.z = -100;
                        PSMTXMultVec(mtx, &ofs, &ofs);
                        PSVECAdd(&pos, &ofs, &pos);
                        pos.x += 100*(MB4_RANDF()-0.5f);
                        pos.y += 100*(MB4_RANDF()-0.5f);
                        pos.z += 100*(MB4_RANDF()-0.5f);
                        MB4_BubbleEffCreate(&pos, 120*(1.0f+(0.2f*MB4_RANDF())), 0.75f*(0.8f+MB4_RANDF()));
                    }
                    return;

                case 6:
                    for(i=0; i<32; i++) {
                        MBModelPosGet(mdlId, &pos);
                        pos.x += 1.5f*(100*(MB4_RANDF()-0.5f));
                        pos.y += 1.5f*(100*(MB4_RANDF()-0.5f));
                        pos.z += 0.5f*(100*(MB4_RANDF()-0.5f));
                        MB4_BubbleEffCreate(&pos, 120*(1.0f+(0.2f*MB4_RANDF())), 0.75f*(0.8f+MB4_RANDF()));
                    }
                    return;
            }
            break;

        case CAPSULE_PAKKUN:
            switch(type) {
                case 7:
                    for(i=0; i<16; i++) {
                        MBModelPosGet(mdlId, &pos);
                        pos.x += 100*(MB4_RANDF()-0.5f);
                        pos.z += 100*(MB4_RANDF()-0.5f);
                        MB4_BubbleEffCreate(&pos, 120*(1.0f+(0.2f*MB4_RANDF())), 0.75f*(0.8f+MB4_RANDF()));
                    }
                    return;

                case 6:
                    Hu3DModelObjMtxGet(MBModelIdGet(mdlId), "itemhook_C", mtx);
                    ofs.x = mtx[0][3];
                    ofs.y = mtx[1][3];
                    ofs.z = mtx[2][3];
                    for(i=0; i<32; i++) {
                        MBModelPosGet(mdlId, &pos);
                        pos.x = ofs.x+(100*(MB4_RANDF()-0.5f));
                        pos.y = ofs.y+(100*(MB4_RANDF()-0.5f));
                        pos.z = ofs.z+(100*(MB4_RANDF()-0.5f));
                        MB4_BubbleEffCreate(&pos, 120*(1.0f+(0.2f*MB4_RANDF())), 0.75f*(0.8f+MB4_RANDF()));
                    }
                    return;
            }
            break;

        case CAPSULE_BOMHEI:
            switch(type) {
                case 8:
                    for(i=0; i<2; i++) {
                        MBModelPosGet(mdlId, &pos);
                        pos.x += 100*(MB4_RANDF()-0.5f);
                        pos.z += 100*(MB4_RANDF()-0.5f);
                        MB4_BubbleEffCreate(&pos, 120*(1.0f+(0.2f*MB4_RANDF())), 0.75f*(0.8f+MB4_RANDF()));
                    }
                    return;

                case 6:
                    for(i=0; i<64; i++) {
                        MBModelPosGet(mdlId, &pos);
                        pos.x += 2.0f*(100*(MB4_RANDF()-0.5f));
                        pos.y += 2.0f*(100*(MB4_RANDF()-0.5f));
                        pos.z += 0.5f*(100*(MB4_RANDF()-0.5f));
                        MB4_BubbleEffCreate(&pos, 120*(1.0f+(0.2f*MB4_RANDF())), 0.75f*(0.8f+MB4_RANDF()));
                    }
                    return;
            }
            break;

        default:
            bubbleP = &mb4_Work.capsuleBubble;
            switch(type) {
                case 3:
                    bubbleP->num = 12.0f+(4.0f*MB4_RANDF());
                    bubbleP->frame = frand();
                    bubbleP->capsuleNo = capsuleNo;
                    bubbleP->mdlId = mdlId;
                    mb4_Work.capsuleBubbleFlag = flag1;
                    return;

                case 8:
                    MBModelPosGet(mdlId, &pos);
                    angle = 360*MB4_RANDF();
                    if(capsuleNo == CAPSULE_JUGEM) {
                        pos.x += 0.4000000059604645*(100.0*sin(M_PI*angle/180.0));
                        pos.z += 0.4000000059604645*(100.0*cos(M_PI*angle/180.0));
                        pos.y += 0.2f*(100*(MB4_RANDF()-0.5f));
                    } else {
                        pos.x += 0.6000000238418579*(100.0*sin(M_PI*angle/180.0));
                        pos.z += 0.6000000238418579*(100.0*cos(M_PI*angle/180.0));
                        pos.y -= 0.2f*(100*MB4_RANDF());
                    }
                    MB4_BubbleEffCreate(&pos, 120*(1.0f+(0.2f*MB4_RANDF())), 0.75f*(0.8f+MB4_RANDF()));
                    return;

                default:
                    bubbleP->capsuleNo = -1;
                    bubbleP->mdlId = -1;
                    break;
            }
            break;
    }
}

/* one bubble from a joint of the capsule character every 4 frames */
static BOOL MB4_CapsuleBubbleJoint(MB4_CAPSULE_BUBBLE *bubbleP, char *objName, HuVecF *ofs)
{
    Mtx mtx;
    HuVecF pos;

    if(bubbleP->num > 0) {
        bubbleP->frame++;
        if((bubbleP->frame & 3) == 0) {
            Hu3DModelObjMtxGet(MBModelIdGet(bubbleP->mdlId), objName, mtx);
            PSMTXMultVec(mtx, ofs, &pos);
            MB4_BubbleEffCreate(&pos, 120*(1.0f+(0.2f*MB4_RANDF())), 0.75f*(0.5f+MB4_RANDF()));
            if(--bubbleP->num <= 0) {
                bubbleP->mdlId = -1;
                return TRUE;
            }
        }
    }
    return FALSE;
}

static void MB4_CapsuleBubbleUpdate(void)
{
    int i;
    int tblNo;
    MB4_CAPSULE_BUBBLE *bubbleP;
    Mtx mtx;
    HuVecF pos;
    HuVecF ofs;

    bubbleP = &mb4_Work.capsuleBubble2;
    if(bubbleP->capsuleNo != -1 && bubbleP->mdlId != -1) {
        if(!MBModelDispGet(bubbleP->mdlId)) {
            bubbleP->capsuleNo = -1;
            bubbleP->mdlId = -1;
            bubbleP->num = 0;
        }
        if(--bubbleP->time <= 0 && bubbleP->num > 0) {
            bubbleP->frame++;
            if((bubbleP->frame & 3) == 0) {
                ofs = mb4_CapsuleBubbleOfsInvalid;
                Hu3DModelObjMtxGet(MBModelIdGet(bubbleP->mdlId), "ske_head", mtx);
                PSMTXMultVec(mtx, &ofs, &pos);
                MB4_BubbleEffCreate(&pos, 120*(1.0f+(0.2f*MB4_RANDF())), 1.2f*(0.3f+(0.7f*MB4_RANDF())));
                if(--bubbleP->num <= 0) {
                    if(bubbleP->loopF) {
                        bubbleP->num = 8.0f+(5.0f*MB4_RANDF());
                        bubbleP->frame = frand();
                        bubbleP->time = 180.0f+(3.0f*(60.0f*MB4_RANDF()));
                    } else {
                        bubbleP->mdlId = -1;
                    }
                }
            }
        }
    }
    bubbleP = &mb4_Work.capsuleBubble;
    if(bubbleP->capsuleNo == -1 || bubbleP->mdlId == -1) {
        return;
    }
    switch(bubbleP->capsuleNo) {
        case CAPSULE_JANGO:
            MB4_CapsuleBubbleJoint(bubbleP, "jyan", &mb4_CapsuleBubbleOfsJango);
            return;
        case CAPSULE_HANACHAN:
            MB4_CapsuleBubbleJoint(bubbleP, "nose", &mb4_CapsuleBubbleOfsHanachan);
            break;
        case CAPSULE_HAMMERBRO:
            MB4_CapsuleBubbleJoint(bubbleP, "head", &mb4_CapsuleBubbleOfsHammerbro);
            break;
        case CAPSULE_PATAPATA:
            MB4_CapsuleBubbleJoint(bubbleP, "noko_head", &mb4_CapsuleBubbleOfsPatapata);
            break;
        case CAPSULE_KURIBO:
            MB4_CapsuleBubbleJoint(bubbleP, "body", &mb4_CapsuleBubbleOfsKuribo);
            break;
        case CAPSULE_BANK:
            MB4_CapsuleBubbleJoint(bubbleP, "noko_head", &mb4_CapsuleBubbleOfsBank);
            break;
        case CAPSULE_KAMEKKU:
            MB4_CapsuleBubbleJoint(bubbleP, "neck", &mb4_CapsuleBubbleOfsKamekku);
            break;
        case CAPSULE_KOKAMEKKU:
            MB4_CapsuleBubbleJoint(bubbleP, "neck", &mb4_CapsuleBubbleOfsKokamekku);
            break;
        case CAPSULE_UKKI:
            MB4_CapsuleBubbleJoint(bubbleP, "neck", &mb4_CapsuleBubbleOfsUkki);
            break;
        case CAPSULE_JUGEM:
            MB4_CapsuleBubbleJoint(bubbleP, "j_uekuti", &mb4_CapsuleBubbleOfsJugem);
            break;
        case CAPSULE_DUEL:
            MB4_CapsuleBubbleJoint(bubbleP, "head", &mb4_CapsuleBubbleOfsDuel);
            break;
        case CAPSULE_DONKEY:
            MB4_CapsuleBubbleJoint(bubbleP, "ske_head", &mb4_CapsuleBubbleOfsDonkey);
            break;
        case CAPSULE_KOOPA:
            if(bubbleP->num > 0 && (bubbleP->frame++, --bubbleP->time <= 0) && (bubbleP->frame & 3) == 0) {
                Hu3DModelObjMtxGet(MBModelIdGet(bubbleP->mdlId), "ns_hed", mtx);
                tblNo = (mb4_Work.capsuleBubbleFlag) ? 1 : 0;
                for(i=0; i<2; i++) {
                    /* MP5 reads this table back to front (x <- z, z <- x) */
                    pos.x = mb4_CapsuleBubbleOfsKoopa[tblNo][i].z;
                    pos.y = mb4_CapsuleBubbleOfsKoopa[tblNo][i].y;
                    pos.z = mb4_CapsuleBubbleOfsKoopa[tblNo][i].x;
                    PSMTXMultVec(mtx, &pos, &pos);
                    MB4_BubbleEffCreate(&pos, 120*(1.0f+(0.2f*MB4_RANDF())), 0.75f*(0.5f+MB4_RANDF()));
                }
                if(--bubbleP->num <= 0) {
                    if(bubbleP->loopF) {
                        bubbleP->num = 8.0f+(5.0f*MB4_RANDF());
                        bubbleP->frame = frand();
                        bubbleP->time = 180.0f+(3.0f*(60.0f*MB4_RANDF()));
                        return;
                    }
                    bubbleP->mdlId = -1;
                }
            }
            break;
    }
}

/* R map view: hide the sea surface (model 22) */
static void MB4_MapViewHook(BOOL enterF)
{
    if(enterF) {
        MBModelDispSet(mb4_Work.mdlId[22], FALSE);
    } else {
        MBModelDispSet(mb4_Work.mdlId[22], TRUE);
    }
}

static float MB4_AngleDiff(float a, float b)
{
    float diff;
    if(a >= 360.0f) {
        a -= 360.0f;
    } else if(a < 0.0f) {
        a += 360.0f;
    }
    if(b >= 360.0f) {
        b -= 360.0f;
    } else if(b < 0.0f) {
        b += 360.0f;
    }
    diff = a-b;
    if(diff <= -180.0f) {
        diff += 360.0f;
    } else if(diff >= 180.0f) {
        diff -= 360.0f;
    }
    return diff;
}

static float MB4_AngleLerp(float target, float cur, float rate)
{
    double diff;
    double step;
    double res;
    if(target >= 360.0) {
        target -= 360.0;
    } else if(target < 0.0) {
        target += 360.0;
    }
    if(cur >= 360.0) {
        cur -= 360.0;
    } else if(cur < 0.0) {
        cur += 360.0;
    }
    diff = 360.0+(target-cur);
    if(fabs(diff) >= 360.0) {
        diff = fmod(diff, 360.0);
    }
    if(diff < 180.0) {
        if(diff <= rate) {
            step = diff;
        } else {
            step = rate;
        }
    } else {
        if((360.0-diff) <= rate) {
            step = -(360.0-diff);
        } else {
            step = -rate;
        }
    }
    res = step+cur;
    if(res >= 360.0) {
        res -= 360.0;
    } else if(res < 0.0) {
        res += 360.0;
    }
    return res;
}

static float MB4_AngleLerpT(float t, float start, float end)
{
    return MB4_AngleLerp(end, start, fabs(MB4_AngleDiff(end, start)*t));
}

static void MB4_PlayerMtxSet(s16 playerNo, Mtx mtx)
{
    PSMTXCopy(mtx, Hu3DData[MBModelIdGet(MBPlayerModelGet(playerNo))].mtx);
}

static void MB4_ModelStub(HU3DMODEL *modelP)
{
}

static BOOL MB4_PathCheck(s16 masuId, s16 len)
{
    MASU *masuP;
    int i;

    masuP = MBMasuGet(MASU_LAYER_DEFAULT, masuId);
    if(masuP->type == MASU_TYPE_STAR) {
        if(mb4_PathMasuNo-len < mb4_PathLen) {
            mb4_PathLen = mb4_PathMasuNo-len;
        }
        mb4_PathValidF = TRUE;
        return TRUE;
    }
    if(masuP->type != MASU_TYPE_NONE && masuP->type != MASU_TYPE_STAR) {
        len--;
    }
    if(len >= 0) {
        for(i=0; i<masuP->linkNum; i++) {
            MASU *linkP = MBMasuGet(MASU_LAYER_DEFAULT, masuP->linkTbl[i]);
            if(!(linkP->flag & (MBBranchFlagGet()|0x06000000))) {
                MB4_PathCheck(masuP->linkTbl[i], len);
            }
        }
    }
    return FALSE;
}

static s16 MB4_PathLenGet(s16 masuId, s16 len)
{
    mb4_PathMasuNo = len;
    mb4_PathLen = len;
    mb4_PathValidF = FALSE;
    MB4_PathCheck(masuId, len);
    if(mb4_PathValidF) {
        return mb4_PathLen;
    } else {
        return -1;
    }
}

static float MB4_BezierCalc(float t, float a, float b, float c)
{
    double u = 1.0-t;
    return (c*(t*t))+((a*(u*u))+(2.0*(b*(u*t))));
}

static void MB4_BezierCalcV(HuVecF *a, HuVecF *b, HuVecF *c, HuVecF *out, float t)
{
    out->x = MB4_BezierCalc(t, a->x, b->x, c->x);
    out->y = MB4_BezierCalc(t, a->y, b->y, c->y);
    out->z = MB4_BezierCalc(t, a->z, b->z, c->z);
}

static float MB4_HermiteCalc(float p0, float p1, float p2, float p3, float t)
{
    float d = p2-p1;
    float m1;
    float m2;
    float t2, t3;
    float h00, h01, h10, h11;
    if(p1 == p2) {
        m1 = d;
    } else {
        m1 = 0.5f*(d+(p1-p0));
    }
    if(p1 == p3) {
        m2 = d;
    } else {
        m2 = 0.5f*(d+(p3-p2));
    }
    t2 = t*t;
    t3 = t*t2;
    h01 = ((3.0*t2)-t3)-t3;
    h00 = 1.0f-h01;
    h10 = t+((t3-t2)-t2);
    h11 = t3-t2;
    return (h11*m2)+((h10*m1)+((h00*p1)+(h01*p2)));
}

static void MB4_HermiteCalcV(HuVecF *p0, HuVecF *p1, HuVecF *p2, HuVecF *p3, HuVecF *out, float t)
{
    out->x = MB4_HermiteCalc(p0->x, p1->x, p2->x, p3->x, t);
    out->y = MB4_HermiteCalc(p0->y, p1->y, p2->y, p3->y, t);
    out->z = MB4_HermiteCalc(p0->z, p1->z, p2->z, p3->z, t);
}

static float MB4_PathNextTimeGet(HuVecF *p0, HuVecF *p1, HuVecF *p2, HuVecF *p3)
{
    return MB4_PathTimeGet(p0, p1, p2, 1.0f);
}

/* speed along the curve at t (one axis set) */
static float MB4_PathSpeedGet(float *c1, float *c2, float *c3, float t)
{
    HuVecF d;
    d.x = c1[0]+((t*(3.0f*c3[0]*t))+(2.0f*c2[0]*t));
    d.y = c1[1]+((t*(3.0f*c3[1]*t))+(2.0f*c2[1]*t));
    d.z = c1[2]+((t*(3.0f*c3[2]*t))+(2.0f*c2[2]*t));
    return sqrtf((d.x*d.x)+(d.y*d.y)+(d.z*d.z));
}

/* curve length from 0 to t, Simpson's rule with 16 steps */
static float MB4_PathTimeGet(HuVecF *p0, HuVecF *p1, HuVecF *p2, float t)
{
    float c1[3], c2[3], c3[3];
    float a0[3], a1[3], a2[3];
    float h, sum;
    int i;

    a0[0] = p0->x; a0[1] = p0->y; a0[2] = p0->z;
    a1[0] = p1->x; a1[1] = p1->y; a1[2] = p1->z;
    a2[0] = p2->x; a2[1] = p2->y; a2[2] = p2->z;
    for(i=0; i<3; i++) {
        float m = 0.5f*((a2[i]+(a1[i]-a0[i]))-a1[i]);
        c1[i] = m;
        c3[i] = m+(m+((2.0f*a1[i])-(2.0f*a2[i])));
        c2[i] = (((-3.0f*a1[i])+(3.0f*a2[i]))-(2.0f*m))-m;
    }
    h = t/16.0f;
    sum = MB4_PathSpeedGet(c1, c2, c3, 0.0f)+MB4_PathSpeedGet(c1, c2, c3, t);
    for(i=1; i<16; i+=2) {
        sum += 4.0f*MB4_PathSpeedGet(c1, c2, c3, i*h);
    }
    for(i=2; i<16; i+=2) {
        sum += 2.0f*MB4_PathSpeedGet(c1, c2, c3, i*h);
    }
    return (h/3.0f)*sum;
}

/* ---- coins of the coin ride ---- */

static void MB4_CoinInit(void)
{
    MB4_COIN *coinP;
    MB4_COIN *coinTop;
    int i, j;

    mb4_CoinObj = omAddObj(mbObjMan, 0x8000, 0, 0, MB4_CoinUpdate);
    coinTop = coinP = HuMemDirectMallocNum(HEAP_HEAP, sizeof(MB4_COIN)*MB4_COIN_MAX, HU_MEMNUM_OVL);
    mb4_CoinObj->data = coinP;
    memset(coinP, 0, sizeof(MB4_COIN)*MB4_COIN_MAX);
    mb4_CoinMaxDist.x = 100.0f;
    mb4_CoinMaxDist.y = 170.0f;
    mb4_CoinMaxDist.z = 0.0f;
    for(i=0; i<MB4_COIN_MAX; i++, coinP++) {
        if(i == 0) {
            coinP->mdlId = Hu3DModelCreate(HuDataSelHeapReadNum(BOARD_HSF_coin, HU_MEMNUM_OVL, HEAP_MODEL));
        } else {
            coinP->mdlId = Hu3DModelLink(coinTop->mdlId);
        }
        Hu3DModelCameraSet(coinP->mdlId, 1);
        Hu3DModelAttrSet(coinP->mdlId, HU3D_ATTR_DISPOFF);
        coinP->shadowMdlId = Hu3DModelLink(MBModelIdGet(mb4_Work.mdlId[21]));
        Hu3DModelAttrSet(coinP->shadowMdlId, HU3D_ATTR_DISPOFF);
        coinP->activeF = FALSE;
        coinP->mode = 0;
        coinP->height = 0;
        coinP->time = 0;
        coinP->maxTime = 0;
        for(j=0; j<4; j++) {
            MBPlayerPosGet(j, &coinP->playerPos[j]);
        }
    }
}

static void MB4_CoinUpdate(OMOBJ *obj)
{
    MB4_COIN *coinP = obj->data;
    int i, j;
    BOOL getF;
    float t;
    float dist;
    HuVecF start, end, pos, playerPos, dir;
    float angle, elev, speed, colorF;
    GXColor color;
    HuVecF vel;
    HuVecF effPos;

    if(MBKillCheck() || mb4_CoinObj == NULL) {
        for(i=0; i<MB4_COIN_MAX; i++, coinP++) {
            Hu3DModelKill(coinP->mdlId);
            coinP->mdlId = -1;
            Hu3DModelKill(coinP->shadowMdlId);
            coinP->shadowMdlId = -1;
        }
        omDelObjEx(mbObjMan, obj);
        mb4_CoinObj = NULL;
        return;
    }
    for(i=0; i<MB4_COIN_MAX; i++, coinP++) {
        if(!coinP->activeF) {
            continue;
        }
        getF = FALSE;
        switch(coinP->mode) {
            case 0:
                t = (float)(++coinP->time)/coinP->maxTime;
                start = coinP->start;
                end = coinP->end;
                PSVECSubtract(&end, &start, &pos);
                PSVECScale(&pos, &pos, t);
                PSVECAdd(&pos, &start, &pos);
                pos.y += coinP->height*sin(M_PI*(180.0f*t)/180.0);
                coinP->pos = pos;
                coinP->rot.y += 10.0f;
                if(t >= 1.0f) {
                    coinP->mode++;
                    coinP->time = 0;
                }
                break;

            case 1:
                coinP->pos = coinP->end;
                coinP->rot.y += 10.0f;
                break;
        }
        if(coinP->mode <= 2) {
            for(j=0; j<4; j++) {
                MBPlayerPosGet(j, &playerPos);
                PSVECSubtract(&coinP->pos, &playerPos, &dir);
                dist = sqrtf((dir.x*dir.x)+(dir.z*dir.z));
                if(dist < mb4_CoinMaxDist.x) {
                    MBPlayerCoinAdd(j, 1);
                    MBAudFXPlay(MSM_SE_CMN_08);
                    getF = TRUE;
                }
                coinP->playerPos[j] = playerPos;
            }
        }
        Hu3DModelPosSet(coinP->mdlId, coinP->pos.x, coinP->pos.y, coinP->pos.z);
        Hu3DModelRotSet(coinP->mdlId, coinP->rot.x, coinP->rot.y, coinP->rot.z);
        Hu3DModelScaleSet(coinP->mdlId, coinP->scale.x, coinP->scale.y, coinP->scale.z);
        Hu3DModelPosSet(coinP->shadowMdlId, coinP->pos.x, -200.0f, coinP->pos.z);
        Hu3DModelRotSet(coinP->shadowMdlId, coinP->rot.x, coinP->rot.y, coinP->rot.z);
        Hu3DModelScaleSet(coinP->shadowMdlId, coinP->scale.x, coinP->scale.y, coinP->scale.z);
        if(getF) {
            coinP->activeF = FALSE;
            Hu3DModelAttrSet(coinP->mdlId, HU3D_ATTR_DISPOFF);
            Hu3DModelAttrSet(coinP->shadowMdlId, HU3D_ATTR_DISPOFF);
            angle = 0.0f;
            for(j=0; j<32; j++) {
                angle += 22.5f*(1.0f+MB4_RANDF());
                effPos = coinP->pos;
                speed = 2.5f*(1.0f+MB4_RANDF());
                elev = 45.0f-(90.0f*MB4_RANDF());
                vel.x = speed*(sin(M_PI*angle/180.0)*cos(M_PI*elev/180.0));
                vel.y = speed*(cos(M_PI*angle/180.0)*cos(M_PI*elev/180.0));
                vel.z = speed*sin(M_PI*elev/180.0);
                colorF = MB4_RANDF();
                color.r = 192.0f+(63.0f*colorF);
                color.g = 192.0f+(63.0f*colorF);
                color.b = 64.0f+(63.0f*colorF);
                color.a = 192.0f+(63.0f*MB4_RANDF());
                MB4_CoinEffCreate(&effPos, &vel, &color, 100.0f*(0.3f+(0.1f*MB4_RANDF())), 0.016666668f*(1.0f+(0.5f*MB4_RANDF())), 0.0f);
            }
            /* MP5 stops the whole update after the first coin that was picked up */
            return;
        }
    }
}

static void MB4_CoinClose(void)
{
    mb4_CoinObj = NULL;
}

static int MB4_CoinCreate(HuVecF *start, HuVecF *end, int maxTime, float height)
{
    MB4_COIN *coinP;
    int i;

    if(mb4_CoinObj == NULL) {
        return -1;
    }
    coinP = mb4_CoinObj->data;
    for(i=0; i<MB4_COIN_MAX; i++, coinP++) {
        if(!coinP->activeF) {
            break;
        }
    }
    if(i >= MB4_COIN_MAX) {
        return -1;
    }
    coinP->activeF = TRUE;
    coinP->mode = 0;
    coinP->height = height;
    coinP->maxTime = maxTime;
    coinP->time = 0;
    if(start != NULL) {
        coinP->start = *start;
    }
    if(end != NULL) {
        coinP->end = *end;
    }
    coinP->pos = coinP->start;
    coinP->rot.x = coinP->rot.y = coinP->rot.z = 0.0f;
    coinP->scale.x = coinP->scale.y = coinP->scale.z = 1.0f;
    coinP->rot.y = 360.0f*MB4_RANDF();
    Hu3DModelPosSet(coinP->mdlId, coinP->pos.x, coinP->pos.y, coinP->pos.z);
    Hu3DModelRotSet(coinP->mdlId, coinP->rot.x, coinP->rot.y, coinP->rot.z);
    Hu3DModelScaleSet(coinP->mdlId, coinP->scale.x, coinP->scale.y, coinP->scale.z);
    Hu3DModelTPLvlSet(coinP->mdlId, 1.0f);
    Hu3DModelAttrReset(coinP->mdlId, HU3D_ATTR_DISPOFF);
    Hu3DModelPosSet(coinP->shadowMdlId, coinP->pos.x, -200.0f, coinP->pos.z);
    Hu3DModelRotSet(coinP->shadowMdlId, coinP->rot.x, coinP->rot.y, coinP->rot.z);
    Hu3DModelScaleSet(coinP->shadowMdlId, coinP->scale.x, coinP->scale.y, coinP->scale.z);
    Hu3DModelTPLvlSet(coinP->shadowMdlId, 1.0f);
    Hu3DModelAttrReset(coinP->shadowMdlId, HU3D_ATTR_DISPOFF);
    return i;
}

static int MB4_CoinNearGet(HuVecF *pos, HuVecF *coinPos, float maxDist)
{
    MB4_COIN *coinP;
    int i;
    int nearNo;
    float nearDist;
    float dist;
    HuVecF dir;

    if(mb4_CoinObj == NULL) {
        return -1;
    }
    coinP = mb4_CoinObj->data;
    nearNo = -1;
    nearDist = 10000.0f;
    for(i=0; i<MB4_COIN_MAX; i++, coinP++) {
        if(coinP->activeF) {
            PSVECSubtract(&coinP->pos, pos, &dir);
            dist = PSVECMag(&dir);
            if(!(dist > maxDist) && dist < nearDist) {
                nearNo = i;
                nearDist = dist;
            }
        }
    }
    if(nearNo >= 0) {
        *coinPos = ((MB4_COIN *)mb4_CoinObj->data)[nearNo].pos;
    }
    return nearNo;
}

/* ---- coin sparkles ---- */

static void MB4_CoinEffInit(void)
{
    MB4_COINEFF *effWorkP;
    MBEFFECT *effP;

    mb4_CoinEffObj = omAddObj(mbObjMan, 0x8000, 0, 0, MB4_CoinEffUpdate);
    effWorkP = HuMemDirectMallocNum(HEAP_HEAP, sizeof(MB4_COINEFF), HU_MEMNUM_OVL);
    mb4_CoinEffObj->data = effWorkP;
    memset(effWorkP, 0, sizeof(MB4_COINEFF));
    effWorkP->anim = HuSprAnimRead(HuDataReadNum(CAPSULE_ANM_effCoin, HU_MEMNUM_OVL));
    effWorkP->mdlId = MBEffCreate(effWorkP->anim, 256);
    Hu3DModelLayerSet(effWorkP->mdlId, 3);
    MBEffAttrReset(effWorkP->mdlId, MB_EFFECT_ATTR_UPAUSE);
    effWorkP->num = 0;
    effP = Hu3DData[effWorkP->mdlId].hookData;
    effP->blendMode = MB_EFFECT_BLEND_ADDCOL;
}

static void MB4_CoinEffUpdate(OMOBJ *obj)
{
    MB4_COINEFF *effWorkP = obj->data;
    MBEFFECT *effP;
    MBEFFECTDATA *effDataP;
    int i;

    if(MBKillCheck() || mb4_CoinEffObj == NULL) {
        MBEffKill(effWorkP->mdlId);
        effWorkP->mdlId = -1;
        effWorkP->anim = NULL;
        omDelObjEx(mbObjMan, obj);
        mb4_CoinEffObj = NULL;
        return;
    }
    if(effWorkP->num <= 0) {
        Hu3DModelAttrSet(effWorkP->mdlId, HU3D_ATTR_DISPOFF);
        return;
    }
    Hu3DModelAttrReset(effWorkP->mdlId, HU3D_ATTR_DISPOFF);
    effP = Hu3DData[effWorkP->mdlId].hookData;
    for(effDataP = effP->data, i=0; i<effP->num; i++, effDataP++) {
        if(effDataP->scale <= 0.0f) {
            continue;
        }
        effDataP->pos.x += effDataP->vel.x;
        effDataP->pos.y += effDataP->vel.y;
        effDataP->pos.z += effDataP->vel.z;
        if(effDataP->colorIdx != 0.0f) {
            effDataP->vel.y -= effDataP->colorIdx;
        }
        effDataP->scale = effDataP->accel.x*effDataP->accel.y;
        effDataP->accel.y -= effDataP->accel.z;
        if(effDataP->accel.y <= 0.0f) {
            effDataP->time = 0;
            effDataP->scale = 0.0f;
            effWorkP->num--;
        }
    }
}

static void MB4_CoinEffClose(void)
{
    mb4_CoinEffObj = NULL;
}

static int MB4_CoinEffCreate(HuVecF *pos, HuVecF *vel, GXColor *color, float scale, float decay, float gravity)
{
    MB4_COINEFF *effWorkP;
    MBEFFECT *effP;
    MBEFFECTDATA *effDataP;
    int i;

    if(mb4_CoinEffObj == NULL) {
        return -1;
    }
    effWorkP = mb4_CoinEffObj->data;
    effP = Hu3DData[effWorkP->mdlId].hookData;
    for(effDataP = effP->data, i=0; i<effP->num; i++, effDataP++) {
        if(effDataP->scale <= 0.0f) {
            break;
        }
    }
    if(i >= effP->num) {
        return -1;
    }
    effDataP->parManId = 0;
    effDataP->time = 0;
    effDataP->pos = *pos;
    effDataP->vel = *vel;
    effDataP->accel.x = scale;
    effDataP->accel.y = 1.0f;
    effDataP->accel.z = decay;
    effDataP->colorIdx = gravity;
    effDataP->scale = scale;
    effDataP->color = *color;
    effDataP->rot.z = 360.0f*MB4_RANDF();
    effDataP->time = 0;
    effWorkP->num++;
    return i;
}

/* ---- bubbles ---- */

static void MB4_BubbleEffInit(void)
{
    OMOBJ *obj;
    ANIMDATA *anim;
    MBEFFECT *effP;
    MBEFFECTDATA *effDataP;
    int i;

    obj = mb4_BubbleEffObj = omAddObjEx(mbObjMan, 0x8000, 1, 0, -1, MB4_BubbleEffUpdate);
    anim = HuSprAnimRead(HuDataReadNum(W04_DATA(51), HU_MEMNUM_OVL));
    obj->data = anim;
    obj->mdlId[0] = MBEffCreate(anim, 1024);
    Hu3DModelLayerSet(obj->mdlId[0], 3);
    effP = Hu3DData[obj->mdlId[0]].hookData;
    effDataP = effP->data;
    effP->blendMode = MB_EFFECT_BLEND_ADDCOL;
    for(i=0; i<effP->num; i++, effDataP++) {
        effDataP->scale = 0.0f;
    }
}

static void MB4_BubbleEffUpdate(OMOBJ *obj)
{
    MBEFFECT *effP = Hu3DData[obj->mdlId[0]].hookData;
    MBEFFECTDATA *effDataP = effP->data;
    int i;

    if(MBKillCheck() || mb4_BubbleEffObj == NULL) {
        MBEffKill(obj->mdlId[0]);
        obj->mdlId[0] = -1;
        obj->data = NULL;
        omDelObjEx(mbObjMan, obj);
        mb4_BubbleEffObj = NULL;
        return;
    }
    for(i=0; i<effP->num; i++, effDataP++) {
        if(effDataP->scale <= 0.0f) {
            continue;
        }
        if(++effDataP->time > 360) {
            effDataP->time -= 360;
        }
        effDataP->pos.x += effDataP->vel.x*sin(M_PI*(2.0f*effDataP->time)/180.0);
        effDataP->pos.y += effDataP->vel.y;
        effDataP->accel.x -= effDataP->accel.y;
        effDataP->color.a = 255.0f*effDataP->accel.x;
        if(effDataP->accel.x < 0.0f) {
            effDataP->scale = 0.0f;
        }
    }
}

static void MB4_BubbleEffClose(void)
{
    mb4_BubbleEffObj = NULL;
}

static int MB4_BubbleEffCreate(HuVecF *pos, int life, float scale)
{
    MBEFFECT *effP;
    MBEFFECTDATA *effDataP;
    int i;

    if(mb4_BubbleEffObj == NULL) {
        return -1;
    }
    effP = Hu3DData[mb4_BubbleEffObj->mdlId[0]].hookData;
    for(effDataP = effP->data, i=0; i<effP->num; i++, effDataP++) {
        if(effDataP->scale <= 0.0f) {
            break;
        }
    }
    if(i >= effP->num) {
        return -1;
    }
    if(scale <= 0.0f) {
        scale = 1.0f;
    }
    effDataP->pos = *pos;
    effDataP->vel.x = 0.5f*(1.5f+(0.2f*MB4_RANDF()));
    effDataP->vel.z = 1.5f+(0.2f*MB4_RANDF());
    effDataP->vel.y = 2.0f*(1.5f+(0.2f*MB4_RANDF()));
    effDataP->accel.x = 1.0f;
    effDataP->accel.y = 1.0f/life;
    effDataP->time = frand()%360;
    effDataP->scale = 20.0f*scale;
    effDataP->color.r = effDataP->color.g = effDataP->color.b = effDataP->color.a = 255;
    return i;
}

/* ---- fish schools ---- */

static void MB4_SakanaTargetSet(MB4_SAKANA *sakanaP)
{
    sakanaP->target.x = sakanaP->center.x+(sakanaP->range.x*(MB4_RANDF()-0.5f));
    sakanaP->target.y = sakanaP->center.y+(sakanaP->range.y*(MB4_RANDF()-0.5f));
    sakanaP->target.z = sakanaP->center.z+(sakanaP->range.z*(MB4_RANDF()-0.5f));
}

static void MB4_SakanaInit(void)
{
    MBEFFECT *effP;
    MBEFFECTDATA *effDataP;
    MB4_SAKANA *sakanaP;
    MB4_SAKANA_GRP *grpP;
    int i, j;
    float lenXZ;

    mb4_Work.sakanaEffMdlId = MBEffCreate(HuSprAnimRead(HuDataReadNum(W04_DATA(53), HU_MEMNUM_OVL)), 128);
    Hu3DModelLayerSet(mb4_Work.sakanaEffMdlId, 1);
    effP = Hu3DData[mb4_Work.sakanaEffMdlId].hookData;
    for(effDataP = effP->data, j=0; j<effP->num; j++, effDataP++) {
        effDataP->dispF = FALSE;
    }
    MBEffAttrSet(mb4_Work.sakanaEffMdlId, MB_EFFECT_ATTR_3D);
    memset(mb4_Work.sakana, 0, sizeof(mb4_Work.sakana));
    for(i=0; i<MB4_SAKANA_GRP_MAX; i++) {
        for(j=0; j<MB4_SAKANA_MAX; j++) {
            mb4_Work.sakana[i][j].mdlId = -1;
        }
    }
    for(i=0; i<MB4_SAKANA_GRP_MAX; i++) {
        grpP = &mb4ev_SakanaTbl[i];
        for(sakanaP=&mb4_Work.sakana[i][0], j=0; j<grpP->num; j++, sakanaP++) {
            if(grpP->effF) {
                sakanaP->effNo = MB4_SakanaCreate(frand() & 0x7FFF & 3);
                sakanaP->mdlId = -1;
            } else {
                switch(frand() & 0x7FFF & 3) {
                    case 0:
                        sakanaP->mdlId = MBModelCreate(W04_DATA(26), NULL, TRUE);
                        break;
                    case 1:
                        sakanaP->mdlId = MBModelCreate(W04_DATA(27), NULL, TRUE);
                        break;
                    case 2:
                        sakanaP->mdlId = MBModelCreate(W04_DATA(28), NULL, TRUE);
                        break;
                    default:
                        sakanaP->mdlId = MBModelCreate(W04_DATA(29), NULL, TRUE);
                        break;
                }
                MBModelLayerSet(sakanaP->mdlId, 2);
                sakanaP->effNo = -1;
            }
            sakanaP->frame = frand();
            sakanaP->swimAngle = frand();
            sakanaP->targetTime = 0;
            sakanaP->wiggleAngle = 0;
            sakanaP->wiggleTime = 60.0f+(2.0f*(60.0f*MB4_RANDF()));
            sakanaP->bubbleNum = 10.0f+(10.0f*MB4_RANDF());
            sakanaP->bubbleTime = 10.0f*(60.0f*MB4_RANDF());
            sakanaP->moveTime = 120.0f+(2.0f*(60.0f*MB4_RANDF()));
            switch(grpP->mode) {
                case 0:
                    sakanaP->mode = 0;
                    break;
                case 1:
                    sakanaP->mode = j & 1;
                    break;
                default:
                    sakanaP->mode = 1;
                    break;
            }
            sakanaP->dispF = TRUE;
            sakanaP->center = mb4ev_SakanaTbl[i].center;
            sakanaP->range = mb4ev_SakanaTbl[i].range;
            MB4_SakanaTargetSet(sakanaP);
            sakanaP->pos.x = sakanaP->center.x+(sakanaP->range.x*(MB4_RANDF()-0.5f));
            sakanaP->pos.y = sakanaP->center.y+(sakanaP->range.y*(MB4_RANDF()-0.5f));
            sakanaP->pos.z = sakanaP->center.z+(sakanaP->range.z*(MB4_RANDF()-0.5f));
            sakanaP->dir.x = MB4_RANDF()-0.5f;
            sakanaP->dir.y = MB4_RANDF()-0.5f;
            sakanaP->dir.z = MB4_RANDF()-0.5f;
            PSVECNormalize(&sakanaP->dir, &sakanaP->dir);
            lenXZ = sqrtf((sakanaP->dir.x*sakanaP->dir.x)+(sakanaP->dir.z*sakanaP->dir.z));
            sakanaP->rot.x = 180.0*(atan2(lenXZ, sakanaP->dir.y)/M_PI);
            sakanaP->rot.y = 180.0*(atan2(sakanaP->dir.x, sakanaP->dir.z)/M_PI);
            sakanaP->rot.z = 0.0f;
            sakanaP->rotTarget = sakanaP->rot;
            sakanaP->speed = 2.5f*(1.0f+MB4_RANDF());
            sakanaP->scale = 0.25f+(0.5f*MB4_RANDF());
            sakanaP->unk8C = 0.25f+(0.25f*MB4_RANDF());
            if(sakanaP->mdlId != -1) {
                MBModelPosSetV(sakanaP->mdlId, &sakanaP->pos);
                MBModelRotSetV(sakanaP->mdlId, &sakanaP->rot);
                MBModelScaleSet(sakanaP->mdlId, sakanaP->scale, sakanaP->scale, sakanaP->scale);
                MBModelLayerSet(sakanaP->mdlId, 2);
            } else {
                MB4_SakanaPosSet(sakanaP->effNo, sakanaP->pos.x, sakanaP->pos.y, sakanaP->pos.z);
                MB4_SakanaOffsetSet(sakanaP->effNo, sakanaP->rot.x, sakanaP->rot.y, sakanaP->rot.z);
                MB4_SakanaLenSet(sakanaP->effNo, sakanaP->scale);
            }
        }
    }
    mb4_Work.sakanaHookMdlId = Hu3DHookFuncCreate(MB4_SakanaDraw);
    Hu3DModelCameraSet(mb4_Work.sakanaHookMdlId, 1);
    Hu3DModelLayerSet(mb4_Work.sakanaHookMdlId, 7);
}

static void MB4_SakanaDraw(HU3DMODEL *modelP, Mtx mtx)
{
    int i, j;
    MB4_SAKANA *sakanaP;
    MBEFFECTDATA *effDataP;
    float dist;
    float speed;
    float lenXZ;
    float wobble = 0.0f; /* MP5 keeps the last fish's value for fish that do not wiggle (mode 1) */
    HuVecF dir;
    HuVecF scr;
    HuVecF ofs;

    if(MBPauseProcCheck()) {
        return;
    }
    for(i=0; i<MB4_SAKANA_GRP_MAX; i++) {
        for(sakanaP=&mb4_Work.sakana[i][0], j=0; j<mb4ev_SakanaTbl[i].num; j++, sakanaP++) {
            sakanaP->frame++;
            dist = 0.0f;
            speed = sakanaP->speed;
            if((sakanaP->frame & 3) == 0) {
                Hu3D3Dto2D(&sakanaP->pos, 1, &scr);
                if((scr.x < 0.0f || scr.x > 640.0f) && (scr.y < 0.0f || scr.y > 480.0f)) {
                    sakanaP->dispF = FALSE;
                } else {
                    sakanaP->dispF = TRUE;
                }
            }
            if(!sakanaP->dispF && sakanaP->mdlId == -1) {
                effDataP = &((MBEFFECT *)Hu3DData[mb4_Work.sakanaEffMdlId].hookData)->data[sakanaP->effNo];
                effDataP->dispF = FALSE;
                continue;
            }
            if(sakanaP->mode == 0) {
                PSVECSubtract(&sakanaP->target, &sakanaP->pos, &dir);
                if(--sakanaP->targetTime <= 0 && ((dist = PSVECMag(&dir), PSVECSubtract(&sakanaP->center, &sakanaP->pos, &ofs), dist <= sakanaP->speed)
                    || --sakanaP->moveTime <= 0
                    || fabs(ofs.x) > sakanaP->range.x
                    || fabs(ofs.y) > sakanaP->range.y
                    || fabs(ofs.z) > sakanaP->range.z)) {
                    MB4_SakanaTargetSet(sakanaP);
                    sakanaP->targetTime = 60;
                    sakanaP->moveTime = 120.0f+(2.0f*(60.0f*MB4_RANDF()));
                }
                if(--sakanaP->wiggleTime <= 0) {
                    wobble = 15.0*sin(M_PI*sakanaP->wiggleAngle/180.0);
                    sakanaP->wiggleAngle += 5;
                    if(sakanaP->wiggleAngle >= 720) {
                        sakanaP->wiggleAngle = 0;
                        sakanaP->wiggleTime = 60.0f+(2.0f*(60.0f*MB4_RANDF()));
                    }
                } else {
                    wobble = 0.0f;
                }
                if(--sakanaP->bubbleTime <= 0) {
                    if((sakanaP->bubbleNum & 3) == 0) {
                        PSVECScale(&sakanaP->dir, &ofs, 50.0f*sakanaP->scale);
                        PSVECAdd(&sakanaP->pos, &ofs, &ofs);
                        MB4_BubbleEffCreate(&ofs, 120.0f*(1.0f+(0.2f*MB4_RANDF())), sakanaP->scale*(0.5f+MB4_RANDF()));
                    }
                    if(--sakanaP->bubbleNum <= 0) {
                        sakanaP->bubbleNum = 10.0f+(10.0f*MB4_RANDF());
                        sakanaP->bubbleTime = 300.0f+(5.0f*(60.0f*MB4_RANDF()));
                    }
                }
                lenXZ = sqrtf((dir.x*dir.x)+(dir.z*dir.z));
                sakanaP->rotTarget.x = 180.0*(atan2(dir.y, lenXZ)/M_PI);
                sakanaP->rotTarget.y = 180.0*(atan2(dir.x, dir.z)/M_PI);
            } else {
                PSVECSubtract(&sakanaP->target, &sakanaP->pos, &dir);
                if((sakanaP->frame & 1) == 0) {
                    if(--sakanaP->targetTime <= 0 && ((dist = PSVECMag(&dir), dist <= sakanaP->speed) || --sakanaP->moveTime <= 0)) {
                        MB4_SakanaTargetSet(sakanaP);
                        sakanaP->targetTime = 60;
                        sakanaP->moveTime = 120.0f+(2.0f*(60.0f*MB4_RANDF()));
                    }
                }
                if((sakanaP->frame & 3) == 0) {
                    lenXZ = sqrtf((dir.x*dir.x)+(dir.z*dir.z));
                    sakanaP->rotTarget.x = 180.0*(atan2(dir.y, lenXZ)/M_PI);
                    sakanaP->rotTarget.y = 180.0*(atan2(dir.x, dir.z)/M_PI);
                }
            }
            sakanaP->rot.x = MB4_AngleLerp(sakanaP->rotTarget.x, sakanaP->rot.x, 2.5f);
            sakanaP->rot.y = MB4_AngleLerp(sakanaP->rotTarget.y, sakanaP->rot.y, 2.5f);
            sakanaP->rot.z = 0.0f;
            sakanaP->dir.y = sin(M_PI*sakanaP->rot.x/180.0);
            sakanaP->dir.x = cos(M_PI*sakanaP->rot.x/180.0)*sin(M_PI*sakanaP->rot.y/180.0);
            sakanaP->dir.z = cos(M_PI*sakanaP->rot.x/180.0)*cos(M_PI*sakanaP->rot.y/180.0);
            if(dist > 1000.0f) {
                speed *= 2.0f;
            }
            sakanaP->swimAngle += 1.0f+(3.0f*MB4_RANDF());
            if(sakanaP->swimAngle > 360) {
                sakanaP->swimAngle -= 360;
            }
            PSVECScale(&sakanaP->dir, &ofs, speed*(0.5+fabs(0.5*sin(M_PI*sakanaP->swimAngle/180.0))));
            PSVECAdd(&sakanaP->pos, &ofs, &sakanaP->pos);
            if(sakanaP->mdlId != -1) {
                if(!sakanaP->dispF) {
                    MBModelDispSet(sakanaP->mdlId, FALSE);
                } else {
                    MBModelDispSet(sakanaP->mdlId, TRUE);
                    MBModelPosSetV(sakanaP->mdlId, &sakanaP->pos);
                    MBModelRotSet(sakanaP->mdlId, -sakanaP->rot.x, sakanaP->rot.y+wobble, sakanaP->rot.z);
                }
            } else {
                effDataP = &((MBEFFECT *)Hu3DData[mb4_Work.sakanaEffMdlId].hookData)->data[sakanaP->effNo];
                if(!sakanaP->dispF) {
                    effDataP->dispF = FALSE;
                } else {
                    effDataP->dispF = TRUE;
                    effDataP->pos = sakanaP->pos;
                    effDataP->rot = sakanaP->rot;
                    effDataP->rot.y -= 90.0f;
                }
            }
        }
    }
}

static void MB4_SakanaClose(void)
{
    if(mb4_Work.sakanaEffMdlId != -1) {
        MBEffKill(mb4_Work.sakanaEffMdlId);
    }
    mb4_Work.sakanaEffMdlId = -1;
    if(mb4_Work.sakanaHookMdlId != -1) {
        Hu3DModelKill(mb4_Work.sakanaHookMdlId);
    }
    mb4_Work.sakanaHookMdlId = -1;
}

/* fish models (not the particle fish) move away during the whirlpool */
static void MB4_SakanaOffsetInit(void)
{
    int i, j;
    MB4_SAKANA *sakanaP;
    for(i=0; i<MB4_SAKANA_GRP_MAX; i++) {
        sakanaP = &mb4_Work.sakana[i][0];
        if(!mb4ev_SakanaTbl[i].effF) {
            for(j=0; j<mb4ev_SakanaTbl[i].num; j++, sakanaP++) {
                sakanaP->center.y = 500.0f;
                sakanaP->center.z = 3600.0f;
            }
        }
    }
}

static void MB4_SakanaPosInit(void)
{
    int i, j;
    MB4_SAKANA *sakanaP;
    for(i=0; i<MB4_SAKANA_GRP_MAX; i++) {
        sakanaP = &mb4_Work.sakana[i][0];
        if(!mb4ev_SakanaTbl[i].effF) {
            for(j=0; j<mb4ev_SakanaTbl[i].num; j++, sakanaP++) {
                sakanaP->center = mb4ev_SakanaTbl[i].center;
            }
        }
    }
}

static int MB4_SakanaCreate(s16 animBank)
{
    MBEFFECT *effP;
    MBEFFECTDATA *effDataP;
    int i;

    if(mb4_Work.sakanaEffMdlId == -1) {
        return -1;
    }
    effP = Hu3DData[mb4_Work.sakanaEffMdlId].hookData;
    for(effDataP = effP->data, i=0; i<effP->num; i++, effDataP++) {
        if(!effDataP->dispF) {
            break;
        }
    }
    if(i >= effP->num) {
        return -1;
    }
    effDataP->dispF = TRUE;
    effDataP->pos.x = effDataP->pos.y = effDataP->pos.z = 0.0f;
    effDataP->rot.x = effDataP->rot.y = effDataP->rot.z = 0.0f;
    effDataP->scale = 100.0f;
    effDataP->animBank = animBank;
    effDataP->color.r = effDataP->color.g = effDataP->color.b = effDataP->color.a = 255;
    return i;
}

static void MB4_SakanaPosSet(int effNo, float x, float y, float z)
{
    MBEFFECTDATA *effDataP = &((MBEFFECT *)Hu3DData[mb4_Work.sakanaEffMdlId].hookData)->data[effNo];
    effDataP->pos.x = x;
    effDataP->pos.y = y;
    effDataP->pos.z = z;
}

static void MB4_SakanaOffsetSet(int effNo, float x, float y, float z)
{
    MBEFFECTDATA *effDataP = &((MBEFFECT *)Hu3DData[mb4_Work.sakanaEffMdlId].hookData)->data[effNo];
    effDataP->rot.x = x;
    effDataP->rot.y = y-90.0f;
    effDataP->rot.z = z;
}

static void MB4_SakanaLenSet(int effNo, float len)
{
    ((MBEFFECT *)Hu3DData[mb4_Work.sakanaEffMdlId].hookData)->data[effNo].scale = 100.0f*len;
}

/* ---- MP4 entry points (mp5boards.c) ---- */

void Mp5UnderseaCreate(void)
{
    Mb5BoardCreate(MBNO_WORLD_4, MB4_Create);
}

void Mp5UnderseaDestroy(void)
{
    Mb5BoardDestroy(MB4_Kill);
    MBMapViewHookSet(NULL); /* MP5 port: MP4 keeps boardMapHook across boards */
}
