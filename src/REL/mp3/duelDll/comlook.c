/* The computer's look-ahead at the duel maps' forks and tolls: Mario Party 3's own functions (the type-5 nodes of the
 * CPU decision trees, duel01-05), translated from its machine code by mp3-port/duel/tools/mktree.py and checked
 * against the original code in the MIPS interpreter (tools/treetest.py). Each looks at where the other duelist
 * stands and walks, the moves left, both duelists' partners, hearts and salaries, and answers 1 or 0.
 * Generated: change mktree.py, not this file. */
#include "duel.h"
#include "comlook.h"

s32 gg_80113CAC(void)
{
    static const s8 look[16] = { -1, 0, 1, 2, 4, 5 };
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s16 temp_s3;
    s32 temp_s0_2;
    s32 var_s1;
    s32 var_s1_2;
    s32 var_s1_3;
    s32 var_s1_4;
    s32 var_v0;
    s32 var_v0_3;
    s32 var_v1;
    s32 var_v1_2;
    s8 temp_a0;
    s8 temp_a0_2;
    s8 temp_a0_3;
    s8 temp_a0_4;
    s8 temp_v1;
    s8 temp_v1_2;
    s8 temp_v1_3;
    s8 var_a1;
    s8 var_a1_2;
    s8 var_v0_2;
    s8 var_v0_4;
    s8 var_v0_5;
    s8 var_v0_6;

    temp_s3 = DCUR();
    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_v1 = opp->clink;
    if (temp_v1 != 1) {
        if (temp_v1 >= 2) {
            if (temp_v1 != 2) {
                return 0;
            }
            if ((opp->rev & 1) || (opp->nlink == 0)) {
                var_v0 = 0;
                if ((s32) look[duelWalkNum] >= opp->cidx) {
                    if (me->p.id[0] == 8) {
                        var_v0 = 1;
                        if (opp->star >= 2) {
                            goto block_123;
                        }
                        return var_v0;
                    }
block_123:
                    if ((me->p.id[0] != 3) || (var_v0 = 1, ((me->p.up[0] < opp->star) != 0))) {
                        if (me->p.id[0] == 0xA) {
                            if (me->p.power[0] >= (opp->p.hp[0] + opp->star)) {
                                goto block_127;
                            }
                            goto block_129;
                        }
                        var_v0 = 1;
                        if (me->p.power[0] < (opp->star + opp->p.hp[1])) {
block_129:
                            if (opp->p.id[0] == 4) {
                                temp_a0_2 = me->p.power[0];
                                if (temp_a0_2 < (me->star + me->p.hp[0])) {
                                    return 1;
                                }
                                return temp_a0_2 >= (opp->p.hp[0] + opp->star);
                            }
                            var_v0 = 1;
                            if (me->p.power[0] == 0) {
                                var_v0 = 1;
                                if (opp->p.power[0] == 0) {
                                    var_v0 = 1;
                                    if (me->p.id[0] != 3) {
                                        return 0;
                                    }
                                }
                            }
                            return var_v0;
                        }
                        return var_v0;
                    }
                    return var_v0;
                }
                return var_v0;
            }
            if ((s32) look[duelWalkNum] < opp->cidx) {
                if ((duelWalkNum == 2) && (me->p.up[0] != duelWalkNum)) {
                    var_s1_2 = 0x64;
                    if (DuelSalary(temp_s3) != 0) {
                        goto block_144;
                    }
                } else {
                    var_s1_2 = 0x64;
                    if (DuelSalary(temp_s3) != 0) {
block_144:
                        var_s1_3 = DP(temp_s3)->coin - 5;
                        var_v0_3 = DuelSalary(temp_s3) * 2;
                        goto block_145;
                    }
                }
                goto block_146;
            }
            if (me->p.id[0] == 8) {
                var_v0 = 1;
                if (opp->star >= 2) {
                    goto block_151;
                }
                return var_v0;
            }
block_151:
            if ((me->p.id[0] != 3) || (var_v0 = 1, ((me->p.up[0] < opp->star) != 0))) {
                if (me->p.id[0] == 0xA) {
                    if (me->p.power[0] >= (opp->p.hp[0] + opp->star)) {
                        return 1;
                    }
                    goto block_157;
                }
                var_v0 = 1;
                if (me->p.power[0] < (opp->star + opp->p.hp[1])) {
block_157:
                    if (opp->p.id[1] != 4) {
                        if (duelWalkNum != 6) {
                            if (opp->cidx != look[duelWalkNum]) {
                                if (opp->p.id[0] == 8) {
                                    var_v0 = 0;
                                    if (me->star >= 2) {
                                        goto block_166;
                                    }
                                    return var_v0;
                                }
block_166:
                                if ((opp->p.id[0] != 3) || (var_v0 = 0, ((opp->p.up[0] < me->star) != 0))) {
                                    if (opp->p.id[0] == 0xA) {
                                        return 0;
                                    }
                                    goto block_171;
                                }
                                return var_v0;
                            }
                            return ((me->p.power[0] == 0) & (duelWalkNum == 1)) == 0;
                        }
                        goto block_127;
                    }
                    goto block_171;
                }
                return var_v0;
            }
            return var_v0;
        }
        if (temp_v1 != 0) {
            return 0;
        }
        if (opp->cidx == (duelWalkNum - 6)) {
            if (me->p.id[0] == 8) {
                var_v0 = 1;
                if (opp->star >= 2) {
                    goto block_12;
                }
                return var_v0;
            }
block_12:
            if ((me->p.id[0] != 3) || (var_v0 = 1, ((me->p.up[0] < opp->star) != 0))) {
                if (me->p.id[0] == 0xA) {
                    var_v0_4 = opp->p.hp[0];
                } else {
                    var_v0_4 = opp->p.hp[1];
                }
                if (me->p.power[0] < (var_v0_4 + opp->star)) {
                    if ((opp->p.id[1] != 4) || (var_v0 = 0, ((me->p.power[0] < (me->star + me->p.hp[0])) != 0))) {
                        if (DuelSalary(temp_s3) == 0) {
                            var_s1_2 = 0x64;
                        } else {
                            var_v0_3 = DuelSalary(temp_s3);
                            var_s1_3 = DP(temp_s3)->coin - 5;
block_145:
                            var_s1_2 = var_s1_3 / var_v0_3;
                        }
block_146:
                        var_v0 = 0;
                        if (var_s1_2 >= 4) {
                            return me->p.power[0] != 0;
                        }
                        return var_v0;
                    }
                    return var_v0;
                }
                goto block_127;
            }
            return var_v0;
        }
        if (opp->cidx < (duelWalkNum - 6)) {
            var_a1 = me->star;
            if (me->p.id[0] == 8) {
                var_v0 = 1;
                if (opp->star >= 2) {
                    goto block_28;
                }
                return var_v0;
            }
block_28:
            if ((me->p.id[0] != 3) || (var_v0 = 1, ((me->p.up[0] < opp->star) != 0))) {
                if (me->p.id[0] == 0xA) {
                    var_v0_5 = opp->p.hp[0];
                } else {
                    var_v0_5 = opp->p.hp[1];
                }
                if (me->p.power[0] < (var_v0_5 + opp->star)) {
                    if (opp->p.id[1] == 4) {
                        var_v0 = 0;
                        if (me->p.power[0] < (me->star + me->p.hp[0])) {
                            temp_a0_3 = me->p.power[0];
                            temp_v1_2 = me->p.hp[0];
                            if (temp_v1_2 < temp_a0_3) {
                                var_a1 -= temp_a0_3 - temp_v1_2;
                            }
                            goto block_39;
                        }
                        return var_v0;
                    }
block_39:
                    if (duelWalkNum == 0xA) {
                        if (me->p.power[1] < (opp->p.hp[0] + opp->star)) {
                            var_v0 = 1;
                            if (opp->p.id[0] == 4) {
                                return me->p.power[1] < (var_a1 + me->p.hp[1]);
                            }
                            return var_v0;
                        }
                        goto block_127;
                    }
                    if ((((s8) DW->turn != DW->maxTurn) | (temp_s3 == 0)) != 0) {
                        if (opp->p.id[0] == 8) {
                            var_v0 = 0;
                            if (me->star >= 2) {
                                goto block_47;
                            }
                            return var_v0;
                        }
block_47:
                        if ((opp->p.id[0] != 3) || (var_v0 = 0, ((opp->p.up[0] < me->star) != 0))) {
                            if (opp->p.id[0] == 0xA) {
                                return opp->p.power[0] < (me->p.hp[0] + me->star);
                            }
                            goto block_171;
                        }
                        return var_v0;
                    }
                    goto block_171;
                }
block_127:
                return 1;
            }
            return var_v0;
        }
        if (duelWalkNum == 6) {
            var_s1_4 = 0x64;
            if (DuelSalary(temp_s3) == 0) {
                var_v1_2 = 0x64;
            } else {
                temp_s0_2 = temp_s3 * 0x38;
                var_s1_4 = (s16) DP(temp_s0_2 / 0x38)->coin / DuelSalary(temp_s3);
                var_v1_2 = (s32) (DP(temp_s0_2 / 0x38)->coin - 5) / DuelSalary(temp_s3);
            }
            var_v0 = 0;
            if (var_s1_4 != 0) {
                var_v0 = 1;
                if (var_v1_2 <= 0) {
                    var_v0 = 1;
                    if (DuelRand(100) >= 0x32) {
                        return 0;
                    }
                }
            }
            return var_v0;
        }
        var_v0 = 0;
        if (duelWalkNum == 1) {
            if (opp->cidx >= 6) {
                if (me->p.id[1] == 8) {
                    var_v0 = 0;
                    if (opp->star >= 2) {
                        goto block_64;
                    }
                    return var_v0;
                }
block_64:
                if ((me->p.id[1] != 3) || (var_v0 = 0, ((me->p.up[0] < opp->star) != 0))) {
                    if (me->p.id[1] == 0xA) {
                        if (me->p.power[1] >= (opp->p.hp[1] + opp->star)) {
                            return 0;
                        }
                        goto block_70;
                    }
                    if ((opp->p.hp[0] + opp->star) >= me->p.power[1]) {
block_70:
                        var_v0 = 0;
                        if (opp->p.id[0] == 4) {
                            var_v0_2 = me->p.power[1];
                            var_v1 = me->star + me->p.hp[1];
                            goto block_108;
                        }
                        return var_v0;
                    }
                    goto block_171;
                }
                return var_v0;
            }
            var_v0 = 0;
            if (opp->p.power[0] != 0) {
                var_s1 = 0x64;
                if (DuelSalary(temp_s3) != 0) {
                    var_s1 = (s32) (DP(temp_s3)->coin - 5) / DuelSalary(temp_s3);
                }
                return var_s1 >= 4;
            }
            return var_v0;
        }
        return var_v0;
    }
    if (opp->cidx == (duelWalkNum - 1)) {
        if (me->p.id[0] != 3) {
            var_v0 = 0;
            if (opp->p.id[1] == 4) {
                temp_a0 = me->p.power[0];
                if (temp_a0 >= (me->star + me->p.hp[0])) {
                    return temp_a0 < (opp->p.hp[1] + opp->star);
                }
                goto block_171;
            }
            return var_v0;
        }
        goto block_171;
    }
    if (opp->cidx < (duelWalkNum - 1)) {
        var_a1_2 = me->star;
        if (me->p.id[0] == 8) {
            var_v0 = 0;
            if (opp->star >= 2) {
                goto block_85;
            }
            return var_v0;
        }
block_85:
        if ((me->p.id[0] != 3) || (var_v0 = 0, ((me->p.up[0] < opp->star) != 0))) {
            if (me->p.id[0] == 0xA) {
                var_v0_6 = opp->p.hp[0];
            } else {
                var_v0_6 = opp->p.hp[1];
            }
            if (me->p.power[0] < (var_v0_6 + opp->star)) {
                if (opp->p.id[1] == 4) {
                    var_v0 = 1;
                    if (me->p.power[0] < (me->star + me->p.hp[0])) {
                        temp_a0_4 = me->p.power[0];
                        temp_v1_3 = me->p.hp[0];
                        if (temp_v1_3 < temp_a0_4) {
                            var_a1_2 -= temp_a0_4 - temp_v1_3;
                        }
                        goto block_96;
                    }
                    return var_v0;
                }
block_96:
                if (duelWalkNum == 7) {
                    var_v0 = 0;
                    if ((me->p.power[1] < (opp->p.hp[0] + opp->star)) && (opp->p.id[0] == 4)) {
                        var_v0_2 = me->p.power[1];
                        var_v1 = var_a1_2 + me->p.hp[1];
                        goto block_108;
                    }
                    return var_v0;
                }
                if ((((s8) DW->turn != DW->maxTurn) | (temp_s3 == 0)) != 0) {
                    if (opp->p.id[0] == 8) {
                        var_v0 = 1;
                        if (me->star >= 2) {
                            goto block_104;
                        }
                        return var_v0;
                    }
block_104:
                    if ((opp->p.id[0] != 3) || (var_v0 = 1, ((opp->p.up[0] < me->star) != 0))) {
                        if (opp->p.id[0] == 0xA) {
                            var_v1 = me->p.hp[0] + me->star;
                            var_v0_2 = opp->p.power[0];
block_108:
                            return var_v0_2 >= var_v1;
                        }
                        var_v0 = 1;
                        if ((me->p.hp[1] + me->star) >= opp->p.power[0]) {
                            return 0;
                        }
                        return var_v0;
                    }
                    return var_v0;
                }
                goto block_171;
            }
            goto block_171;
        }
        return var_v0;
    }
    var_v0 = 0;
    if (duelWalkNum != 1) {
        var_v0 = 0;
        if (opp->cidx >= 8) {
            if ((opp->p.power[0] != 0) && (duelWalkNum == 6)) {
                var_v0 = 1;
                if (opp->p.id[0] == 4) {
                    return me->p.power[1] < (me->p.hp[1] + me->star);
                }
                return var_v0;
            }
block_171:
            var_v0 = 0;
            return var_v0;
        }
    }
    return var_v0;
}

s32 gg_801147FC(void)
{
    static const s8 look[16] = { -1, 0, 1, 2, 4, 5 };
    DSPACE *temp_a0_3;
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s16 temp_s3;
    s32 temp_s0_2;
    s32 temp_s0_3;
    s32 temp_s0_4;
    s32 temp_s1;
    s32 temp_s4;
    s32 var_s1;
    s32 var_s1_2;
    s32 var_s1_3;
    s32 var_s1_4;
    s32 var_s1_5;
    s32 var_s1_6;
    s32 var_s1_7;
    s32 var_v0;
    s32 var_v0_10;
    s32 var_v0_11;
    s32 var_v0_2;
    s32 var_v0_4;
    s32 var_v0_5;
    s32 var_v0_6;
    s32 var_v0_7;
    s32 var_v1_2;
    s32 var_v1_3;
    s32 var_v1_4;
    s8 temp_a0;
    s8 temp_a0_2;
    s8 temp_a0_4;
    s8 temp_a0_5;
    s8 temp_v0_2;
    s8 temp_v1;
    s8 temp_v1_2;
    s8 temp_v1_3;
    s8 temp_v1_4;
    s8 temp_v1_5;
    s8 var_a1;
    s8 var_a1_2;
    s8 var_v0_3;
    s8 var_v0_8;
    s8 var_v0_9;
    s8 var_v1;

    temp_s3 = DCUR();
    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_s4 = duelWalkNum;
    temp_v1 = opp->clink;
    if (temp_v1 != 1) {
        if (temp_v1 >= 2) {
            if (temp_v1 != 2) {
                return 1;
            }
            if ((opp->rev & 1) || (opp->nlink == 0)) {
                if ((s32) look[temp_s4] >= opp->cidx) {
                    var_v0 = 1;
                    if (opp->p.id[0] == 4) {
                        temp_a0_2 = me->p.power[0];
                        if (temp_a0_2 >= (me->star + me->p.hp[0])) {
                            return temp_a0_2 >= (opp->p.hp[0] + opp->star);
                        }
                        goto block_236;
                    }
                    return var_v0;
                }
                if (opp->p.id[0] == 8) {
                    var_v0 = 0;
                    if (me->star >= 2) {
                        goto block_172;
                    }
                    return var_v0;
                }
block_172:
                if (((opp->p.id[0] != 3) || (var_v0 = 0, ((opp->p.up[0] < me->star) != 0))) && ((opp->p.id[0] != 0xA) || (var_v0 = 0, ((opp->p.power[0] < (me->p.hp[1] + me->star)) != 0))) && ((temp_v1_2 = me->p.hp[0], ((temp_v1_2 < opp->p.power[0]) == 0)) || (var_v0 = 0, ((me->p.hp[1] < temp_v1_2) != 0)))) {
                    var_v0 = 1;
                    if (DuelRand(100) >= 0x32) {
                        return 0;
                    }
                }
                return var_v0;
            }
            if ((s32) look[temp_s4] < opp->cidx) {
                if ((temp_s4 == 2) && (me->p.up[0] != temp_s4)) {
                    var_s1_2 = 0x64;
                    if (DuelSalary(temp_s3) != 0) {
                        var_s1_3 = DP(temp_s3)->coin - 5;
                        var_v0_6 = DuelSalary(temp_s3) * 2;
                        goto block_198;
                    }
                    goto block_199;
                }
                if (temp_s4 == 3) {
                    goto block_186;
                }
                temp_a0_3 = &duelSpace[0x13];
                if (temp_s4 == 1) {
                    if ((temp_a0_3->type - 0xB) == DP(temp_s3)->mp3chr) {
                        var_s1_2 = 0x64;
                        if (DuelSalary(temp_s3) != 0) {
                            temp_s0_2 = DuelBasicCoins();
                            var_s1_3 = DP(temp_s3)->coin + (temp_s0_2 - 5);
                            var_v0_6 = DuelSalary(temp_s3) * 2;
                            goto block_198;
                        }
                    } else if (temp_a0_3->type == 6) {
                        var_s1_2 = 0x64;
                        if (DuelSalary(temp_s3) != 0) {
                            goto block_197;
                        }
                    } else {
                        var_s1_2 = 0x64;
                        if (DuelSalary(temp_s3) != 0) {
                            temp_s0_3 = DuelBasicCoins();
                            var_s1_3 = DP(temp_s3)->coin - (temp_s0_3 + 5);
                            var_v0_6 = DuelSalary(temp_s3) * 2;
                            goto block_198;
                        }
                    }
                } else {
                    var_s1_2 = 0x64;
                    if (DuelSalary(temp_s3) != 0) {
block_197:
                        var_v0_6 = DuelSalary(temp_s3);
                        var_s1_3 = DP(temp_s3)->coin - 5;
                        goto block_198;
                    }
                }
                goto block_199;
            }
            if (me->p.id[0] == 8) {
                var_v0 = 1;
                if (opp->star >= 2) {
                    goto block_203;
                }
                return var_v0;
            }
block_203:
            if ((me->p.id[0] != 3) || (var_v0 = 1, ((me->p.up[0] < opp->star) != 0))) {
                if (me->p.id[0] == 0xA) {
                    if (me->p.power[0] >= (opp->p.hp[0] + opp->star)) {
                        return 1;
                    }
                    goto block_209;
                }
                var_v0 = 1;
                if (me->p.power[0] < (opp->star + opp->p.hp[1])) {
block_209:
                    if (opp->p.id[1] == 4) {
                        if (me->p.power[0] >= (me->p.hp[0] + me->star)) {
                            return 0;
                        }
                        temp_s1 = me->p.hp[0] - me->p.power[0];
                        var_v0_5 = (me->star + me->p.hp[1]) - (-(temp_s1 < 1) & temp_s1);
                        goto block_214;
                    }
                    var_s1_4 = 0x64;
                    if (DuelSalary(temp_s3) != 0) {
                        var_s1_4 = (s32) (DP(temp_s3)->coin - 5) / DuelSalary(temp_s3);
                    }
                    var_v0 = 1;
                    if (!((temp_s4 == 6) & (var_s1_4 >= 2))) {
                        if (opp->cidx != look[temp_s4]) {
                            if (opp->p.id[0] == 8) {
                                var_v0 = 0;
                                if (me->star >= 2) {
                                    goto block_226;
                                }
                                return var_v0;
                            }
block_226:
                            if ((opp->p.id[0] != 3) || (var_v0 = 0, ((opp->p.up[0] < me->star) != 0))) {
                                if (opp->p.id[0] == 0xA) {
                                    var_v0_7 = me->p.hp[0] + me->star;
                                } else {
                                    var_v0_7 = me->star + me->p.hp[1];
                                }
                                if (opp->p.power[0] >= var_v0_7) {
                                    return 0;
                                }
                                var_v0 = 1;
                                if (me->p.power[0] == 0) {
                                    return opp->p.power[0] == 0;
                                }
                                return var_v0;
                            }
                            return var_v0;
                        }
                        var_v0_4 = me->p.power[0] == 0;
                        var_v1_3 = temp_s4 == 1;
                        goto block_222;
                    }
                    return var_v0;
                }
                return var_v0;
            }
            return var_v0;
        }
        if (temp_v1 != 0) {
            return 1;
        }
        if (opp->cidx == (temp_s4 - 6)) {
            var_v0 = 1;
            if (opp->p.id[1] == 4) {
                var_v1 = me->p.power[0];
                var_v0_2 = me->star + me->p.hp[0];
                goto block_148;
            }
            return var_v0;
        }
        if (opp->cidx < (temp_s4 - 6)) {
            var_a1 = me->star;
            if (me->p.id[0] == 8) {
                var_v0 = 1;
                if (opp->star >= 2) {
                    goto block_15;
                }
                return var_v0;
            }
block_15:
            if ((me->p.id[0] != 3) || (var_v0 = 1, ((me->p.up[0] < opp->star) != 0))) {
                if (me->p.id[0] == 0xA) {
                    var_v0_8 = opp->p.hp[0];
                } else {
                    var_v0_8 = opp->p.hp[1];
                }
                if (me->p.power[0] < (var_v0_8 + opp->star)) {
                    if (opp->p.id[1] == 4) {
                        var_v0 = 0;
                        if (me->p.power[0] < (me->star + me->p.hp[0])) {
                            temp_a0_4 = me->p.power[0];
                            temp_v1_3 = me->p.hp[0];
                            if (temp_v1_3 < temp_a0_4) {
                                var_a1 -= temp_a0_4 - temp_v1_3;
                            }
                            goto block_26;
                        }
                        return var_v0;
                    }
block_26:
                    if (temp_s4 == 0xA) {
                        if (me->p.power[1] < (opp->p.hp[0] + opp->star)) {
                            var_v0 = 1;
                            if (opp->p.id[0] == 4) {
                                return me->p.power[1] < (var_a1 + me->p.hp[1]);
                            }
                            return var_v0;
                        }
                        goto block_236;
                    }
                    if ((((s8) DW->turn != DW->maxTurn) | (temp_s3 == 0)) != 0) {
                        if (opp->p.id[0] == 8) {
                            var_v0 = 0;
                            if (me->star >= 2) {
                                goto block_34;
                            }
                            return var_v0;
                        }
block_34:
                        if ((opp->p.id[0] != 3) || (var_v0 = 0, ((opp->p.up[0] < me->star) != 0))) {
                            if (opp->p.id[0] == 0xA) {
                                var_v0_5 = me->p.hp[0] + me->star;
block_214:
                                return opp->p.power[0] < var_v0_5;
                            }
                            var_v0 = 0;
                            if ((me->p.hp[1] + me->star) >= opp->p.power[0]) {
                                goto block_39;
                            }
                            return var_v0;
                        }
                        return var_v0;
                    }
block_39:
                    var_v0 = 1;
                    if (me->p.power[0] == 0) {
                        var_v0 = 1;
                        if (me->p.id[1] != 4) {
                            return 0;
                        }
                    }
                    return var_v0;
                }
                goto block_236;
            }
            return var_v0;
        }
        if (temp_s4 == 1) {
            if (opp->cidx >= 6) {
                if (me->p.id[1] == 8) {
                    var_v0 = 0;
                    if (opp->star >= 2) {
                        goto block_47;
                    }
                    return var_v0;
                }
block_47:
                if ((me->p.id[1] != 3) || (var_v0 = 0, ((me->p.up[0] < opp->star) != 0))) {
                    if (me->p.id[1] == 0xA) {
                        if (me->p.power[1] >= (opp->p.hp[1] + opp->star)) {
                            goto block_51;
                        }
                        goto block_55;
                    }
                    if ((opp->p.hp[0] + opp->star) < me->p.power[1]) {
                        return 0;
                    }
block_55:
                    var_v0 = 0;
                    if (opp->p.id[0] == 4) {
                        var_v0_3 = me->p.power[1];
                        var_v1_2 = me->star + me->p.hp[1];
                        goto block_126;
                    }
                    return var_v0;
                }
                return var_v0;
            }
            if (opp->p.power[0] != 0) {
                if (opp->p.id[0] == 8) {
                    var_v0 = 1;
                    if (me->star >= 2) {
                        goto block_61;
                    }
                    return var_v0;
                }
block_61:
                if ((opp->p.id[0] != 3) || (var_v0 = 1, ((opp->p.up[0] < me->star) != 0))) {
                    if (opp->p.id[0] == 0xA) {
                        if (opp->p.power[0] >= (me->p.hp[0] + me->star)) {
                            return 1;
                        }
                        goto block_68;
                    }
                    var_v0 = 0;
                    if (me->p.hp[1] < opp->p.power[0]) {
                        if (opp->p.power[0] < (me->p.hp[1] + me->star)) {
block_68:
                            return (duelSpace[0x13].type - 0xB) == DP(temp_s3)->mp3chr;
                        }
block_236:
                        var_v0 = 1;
                        return var_v0;
                    }
                    return var_v0;
                }
                return var_v0;
            }
            goto block_51;
        }
        var_v0 = 1;
        if ((u32) (temp_s4 - 6) >= 2U) {
            if (temp_s4 != 3) {
                if ((temp_s4 == 2) && (me->p.up[0] != temp_s4)) {
                    var_s1_2 = 0x64;
                    if (DuelSalary(temp_s3) != 0) {
                        var_s1_3 = DP(temp_s3)->coin - 5;
                        var_v0_6 = DuelSalary(temp_s3) * 2;
block_198:
                        var_s1_2 = var_s1_3 / var_v0_6;
                    }
block_199:
                    return var_s1_2 >= 2;
                }
                if (temp_s4 == 7) {
                    var_s1_5 = 0x64;
                    if (DuelSalary(temp_s3) != 0) {
                        var_s1_5 = (s16) DP(temp_s3)->coin / DuelSalary(temp_s3);
                    }
                    if ((me->p.power[0] == 0) || (var_v0 = 0, (((me->p.hp[1] != 0) & (var_s1_5 >= 4)) == 0))) {
                        if (opp->p.id[0] == 8) {
                            var_v0 = 1;
                            if (me->star >= 2) {
                                goto block_83;
                            }
                            return var_v0;
                        }
block_83:
                        if ((opp->p.id[0] != 3) || (var_v0 = 1, ((opp->p.up[0] < me->star) != 0))) {
                            if (opp->p.id[0] == 0xA) {
                                if (opp->p.power[0] >= (me->p.hp[0] + me->star)) {
                                    return 1;
                                }
                                goto block_89;
                            }
                            var_v0 = 1;
                            if (opp->p.power[0] < (me->p.hp[1] + me->star)) {
                                goto block_89;
                            }
                            return var_v0;
                        }
                        return var_v0;
                    }
                    return var_v0;
                }
block_89:
                var_s1_6 = 0x64;
                if (DuelSalary(temp_s3) == 0) {
                    var_v1_4 = 0x64;
                } else {
                    temp_s0_4 = temp_s3 * 0x38;
                    var_s1_6 = (s32) (DP(temp_s0_4 / 0x38)->coin - 5) / DuelSalary(temp_s3);
                    var_v1_4 = (s16) DP(temp_s0_4 / 0x38)->coin / DuelSalary(temp_s3);
                }
                var_v0_4 = var_s1_6 < 2;
                var_v1_3 = var_v1_4 >= 2;
block_222:
                return (var_v0_4 & var_v1_3) == 0;
            }
            goto block_186;
        }
        return var_v0;
    }
    if (opp->cidx == (temp_s4 - 1)) {
        if (me->p.id[0] != 3) {
            if (opp->p.id[1] == 4) {
                temp_a0 = me->p.power[0];
                if (temp_a0 >= (me->star + me->p.hp[0])) {
                    return temp_a0 < (opp->p.hp[1] + opp->star);
                }
            }
            return (me->p.power[0] == 0) & (temp_s4 != 6);
        }
        goto block_51;
    }
    if (opp->cidx < (temp_s4 - 1)) {
        var_a1_2 = me->star;
        if (me->p.id[0] == 8) {
            var_v0 = 0;
            if (opp->star >= 2) {
                goto block_103;
            }
            return var_v0;
        }
block_103:
        if ((me->p.id[0] != 3) || (var_v0 = 0, ((me->p.up[0] < opp->star) != 0))) {
            if (me->p.id[0] == 0xA) {
                var_v0_9 = opp->p.hp[0];
            } else {
                var_v0_9 = opp->p.hp[1];
            }
            if (me->p.power[0] < (var_v0_9 + opp->star)) {
                if (opp->p.id[1] == 4) {
                    var_v0 = 1;
                    if (me->p.power[0] < (me->star + me->p.hp[0])) {
                        temp_a0_5 = me->p.power[0];
                        temp_v1_4 = me->p.hp[0];
                        if (temp_v1_4 < temp_a0_5) {
                            var_a1_2 -= temp_a0_5 - temp_v1_4;
                        }
                        goto block_114;
                    }
                    return var_v0;
                }
block_114:
                if (temp_s4 == 7) {
                    if (me->p.power[1] < (opp->p.hp[0] + opp->star)) {
                        var_v0 = 0;
                        if (opp->p.id[0] == 4) {
                            var_v0_3 = me->p.power[1];
                            var_v1_2 = var_a1_2 + me->p.hp[1];
                            goto block_126;
                        }
                        return var_v0;
                    }
                    goto block_51;
                }
                if ((((s8) DW->turn != DW->maxTurn) | (temp_s3 == 0)) != 0) {
                    if (opp->p.id[0] == 8) {
                        var_v0 = 1;
                        if (me->star >= 2) {
                            goto block_122;
                        }
                        return var_v0;
                    }
block_122:
                    if ((opp->p.id[0] != 3) || (var_v0 = 1, ((opp->p.up[0] < me->star) != 0))) {
                        if (opp->p.id[0] == 0xA) {
                            var_v1_2 = me->p.hp[0] + me->star;
                            var_v0_3 = opp->p.power[0];
block_126:
                            return var_v0_3 >= var_v1_2;
                        }
                        var_v0 = 1;
                        if ((me->p.hp[1] + me->star) >= opp->p.power[0]) {
                            goto block_128;
                        }
                        return var_v0;
                    }
                    return var_v0;
                }
block_128:
                temp_v0_2 = me->p.id[0];
                var_v0 = 0;
                if (((temp_v0_2 == 3) | (temp_v0_2 == 8)) == 0) {
                    if (me->p.id[0] == 0xA) {
                        if (me->p.power[0] < opp->p.hp[0]) {
                            var_v0_10 = opp->p.power[0] < opp->p.hp[1];
                            goto block_132;
                        }
                        goto block_136;
                    }
                    temp_v1_5 = opp->p.hp[1];
                    if (me->p.power[0] < temp_v1_5) {
                        var_v0_10 = opp->p.power[0] < temp_v1_5;
block_132:
                        if (var_v0_10 == 0) {
                            return 1;
                        }
                        goto block_136;
                    }
block_136:
                    var_v0 = 0;
                    if (me->p.power[0] == 0) {
                        var_v0 = 0;
                        if (me->p.id[1] != 4) {
                            return 1;
                        }
                    }
                    return var_v0;
                }
                return var_v0;
            }
block_51:
            return 0;
        }
        return var_v0;
    }
    var_v0 = 0;
    if (temp_s4 != 1) {
        if (opp->cidx >= 8) {
            if ((opp->p.id[0] == 3) || (opp->p.power[0] != 0)) {
                if (temp_s4 != 6) {
                    return 0;
                }
                var_v0 = 1;
                if (opp->p.id[0] == 4) {
                    var_v1 = me->p.power[1];
                    var_v0_2 = me->p.hp[1] + me->star;
block_148:
                    return var_v1 < var_v0_2;
                }
                return var_v0;
            }
            if (temp_s4 != 3) {
                if ((temp_s4 == 2) && (me->p.up[0] != temp_s4)) {
                    var_s1 = 0x64;
                    if (DuelSalary(temp_s3) != 0) {
                        var_s1_7 = DP(temp_s3)->coin - 5;
                        var_v0_11 = DuelSalary(temp_s3) * 2;
                        goto block_156;
                    }
                } else {
                    var_s1 = 0x64;
                    if (DuelSalary(temp_s3) != 0) {
                        var_v0_11 = DuelSalary(temp_s3);
                        var_s1_7 = DP(temp_s3)->coin - 5;
block_156:
                        var_s1 = var_s1_7 / var_v0_11;
                    }
                }
                return var_s1 > 0;
            }
block_186:
            return DuelRand(100) < 0x32;
        }
        if (opp->cidx < 5) {
            return 0;
        }
        return (u32) (temp_s4 - 9) < 2U;
    }
    return var_v0;
}

s32 gg_80115850(void)
{
    static const s8 look[16] = { -1, 0, 1, 2, 4, 5 };
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s32 var_v0;
    s32 var_v0_2;
    u8 temp_v1;

    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    if ((opp->rev & 1) || (opp->nlink == 0)) {
        if (opp->cidx != look[duelWalkNum]) {
            return (s32) look[duelWalkNum] >= opp->cidx;
        }
        goto block_14;
    }
    var_v0 = 1;
    if (opp->cidx < (s32) look[duelWalkNum]) {
        var_v0 = 0;
        if (opp->p.power[0] < (me->star + me->p.hp[1])) {
            var_v0 = 1;
            if (opp->p.power[0] >= me->p.power[0]) {
                var_v0 = 0;
                if (me->p.power[0] != 0) {
                    temp_v1 = DP(DCUR())->mp3chr;
                    switch (temp_v1) {
                    case 4:
                    case 5:
                    case 6:
                        var_v0_2 = DuelRand(100) < 0x50;
                        break;
                    case 0:
                    case 3:
                    case 7:
                        var_v0_2 = DuelRand(100) < 0x32;
                        break;
                    default:
                        var_v0_2 = DuelRand(100) < 0x14;
                        break;
                    }
                    var_v0 = 0;
                    if (var_v0_2 != 0) {
block_14:
                        var_v0 = 1;
                    }
                }
            }
        }
    }
    return var_v0;
}

s32 gg_801159F8(void)
{
    static const s8 look[16] = { -1, 5, 4, 2, 1, 0 };
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s16 temp_s2;
    s32 var_s0;
    s32 var_s0_2;
    s32 var_s0_3;
    s32 var_s0_4;
    s32 var_v0;
    s32 var_v0_3;
    s32 var_v1;
    s8 temp_a0;
    s8 temp_a0_2;
    s8 temp_a0_3;
    s8 temp_v1;
    s8 temp_v1_2;
    s8 var_a1;
    s8 var_v0_2;
    s8 var_v0_4;
    s8 var_v0_5;
    s8 var_v0_6;

    temp_s2 = DCUR();
    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_v1 = opp->clink;
    if (temp_v1 != 1) {
        if (temp_v1 >= 2) {
            if (temp_v1 != 2) {
                return 0;
            }
            if (!(opp->rev & 1) && (opp->nlink != 0)) {
                var_v0 = 0;
                if (opp->cidx >= (s32) look[duelWalkNum]) {
                    if (me->p.id[0] == 8) {
                        var_v0 = 1;
                        if (opp->star >= 2) {
                            goto block_114;
                        }
                        return var_v0;
                    }
block_114:
                    if ((me->p.id[0] != 3) || (var_v0 = 1, ((me->p.up[0] < opp->star) != 0))) {
                        if (me->p.id[0] == 0xA) {
                            if (me->p.power[0] >= (opp->p.hp[0] + opp->star)) {
                                goto block_118;
                            }
                            goto block_120;
                        }
                        var_v0 = 1;
                        if (me->p.power[0] < (opp->star + opp->p.hp[1])) {
block_120:
                            if (opp->p.id[0] == 4) {
                                temp_a0_2 = me->p.power[0];
                                if (temp_a0_2 < (me->star + me->p.hp[0])) {
                                    return 1;
                                }
                                return temp_a0_2 >= (opp->p.hp[0] + opp->star);
                            }
                            var_v0 = 1;
                            if (me->p.power[0] == 0) {
                                var_v0 = 1;
                                if (opp->p.power[0] == 0) {
                                    var_v0 = 1;
                                    if (me->p.id[0] != 3) {
                                        return 0;
                                    }
                                }
                            }
                            return var_v0;
                        }
                        return var_v0;
                    }
                    return var_v0;
                }
                return var_v0;
            }
            if (opp->cidx < (s32) look[duelWalkNum]) {
                if ((duelWalkNum == 4) && (me->p.up[0] != 2)) {
                    var_s0_3 = 0x64;
                    if (DuelSalary(temp_s2) != 0) {
                        goto block_135;
                    }
                } else {
                    var_s0_3 = 0x64;
                    if (DuelSalary(temp_s2) != 0) {
block_135:
                        var_s0_4 = DP(temp_s2)->coin - 5;
                        var_v0_3 = DuelSalary(temp_s2) * 2;
                        goto block_136;
                    }
                }
                goto block_137;
            }
            if (me->p.id[0] == 8) {
                var_v0 = 1;
                if (opp->star >= 2) {
                    goto block_142;
                }
                return var_v0;
            }
block_142:
            if ((me->p.id[0] != 3) || (var_v0 = 1, ((me->p.up[0] < opp->star) != 0))) {
                if (me->p.id[0] == 0xA) {
                    if (me->p.power[0] >= (opp->p.hp[0] + opp->star)) {
                        return 1;
                    }
                    goto block_148;
                }
                var_v0 = 1;
                if (me->p.power[0] < (opp->star + opp->p.hp[1])) {
block_148:
                    if (opp->p.id[1] != 4) {
                        if (duelWalkNum != 6) {
                            if (opp->cidx != look[duelWalkNum]) {
                                if (opp->p.id[0] == 8) {
                                    var_v0 = 0;
                                    if (me->star >= 2) {
                                        goto block_157;
                                    }
                                    return var_v0;
                                }
block_157:
                                if ((opp->p.id[0] != 3) || (var_v0 = 0, ((opp->p.up[0] < me->star) != 0))) {
                                    if (opp->p.id[0] == 0xA) {
                                        return 0;
                                    }
                                    goto block_162;
                                }
                                return var_v0;
                            }
                            return ((me->p.power[0] == 0) & (duelWalkNum == 1)) == 0;
                        }
                        goto block_118;
                    }
                    goto block_162;
                }
                return var_v0;
            }
            return var_v0;
        }
        if (temp_v1 != 0) {
            return 0;
        }
        if (opp->cidx == (duelWalkNum - 1)) {
            if (me->p.id[0] != 3) {
                var_v0 = 0;
                if (opp->p.id[1] == 4) {
                    temp_a0 = me->p.power[0];
                    if (temp_a0 >= (me->star + me->p.hp[0])) {
                        return temp_a0 < (opp->p.hp[1] + opp->star);
                    }
                    goto block_162;
                }
                return var_v0;
            }
            goto block_162;
        }
        if (opp->cidx < (duelWalkNum - 1)) {
            var_a1 = me->star;
            if (me->p.id[0] == 8) {
                var_v0 = 0;
                if (opp->star >= 2) {
                    goto block_75;
                }
                return var_v0;
            }
block_75:
            if ((me->p.id[0] != 3) || (var_v0 = 0, ((me->p.up[0] < opp->star) != 0))) {
                if (me->p.id[0] == 0xA) {
                    var_v0_4 = opp->p.hp[0];
                } else {
                    var_v0_4 = opp->p.hp[1];
                }
                if (me->p.power[0] < (var_v0_4 + opp->star)) {
                    if (opp->p.id[1] == 4) {
                        var_v0 = 1;
                        if (me->p.power[0] < (me->star + me->p.hp[0])) {
                            temp_a0_3 = me->p.power[0];
                            temp_v1_2 = me->p.hp[0];
                            if (temp_v1_2 < temp_a0_3) {
                                var_a1 -= temp_a0_3 - temp_v1_2;
                            }
                            goto block_86;
                        }
                        return var_v0;
                    }
block_86:
                    if (duelWalkNum == 5) {
                        var_v0 = 0;
                        if ((me->p.power[1] < (opp->p.hp[0] + opp->star)) && (opp->p.id[0] == 4)) {
                            var_v0_2 = me->p.power[1];
                            var_v1 = var_a1 + me->p.hp[1];
                            goto block_98;
                        }
                        return var_v0;
                    }
                    if ((((s8) DW->turn != DW->maxTurn) | (temp_s2 == 0)) != 0) {
                        if (opp->p.id[0] == 8) {
                            var_v0 = 1;
                            if (me->star >= 2) {
                                goto block_94;
                            }
                            return var_v0;
                        }
block_94:
                        if ((opp->p.id[0] != 3) || (var_v0 = 1, ((opp->p.up[0] < me->star) != 0))) {
                            if (opp->p.id[0] == 0xA) {
                                var_v1 = me->p.hp[0] + me->star;
                                var_v0_2 = opp->p.power[0];
                                goto block_98;
                            }
                            var_v0 = 1;
                            if ((me->p.hp[1] + me->star) >= opp->p.power[0]) {
                                return 0;
                            }
                            return var_v0;
                        }
                        return var_v0;
                    }
                    goto block_162;
                }
                goto block_162;
            }
            return var_v0;
        }
        var_v0 = 0;
        if (duelWalkNum != 1) {
            var_v0 = 0;
            if (opp->cidx >= 8) {
                if (((opp->p.id[0] == 3) || (opp->p.power[0] != 0)) && (duelWalkNum == 6)) {
                    var_v0 = 1;
                    if (opp->p.id[0] == 4) {
                        return me->p.power[1] < (me->p.hp[1] + me->star);
                    }
                    return var_v0;
                }
                goto block_162;
            }
        }
        return var_v0;
    }
    if (opp->cidx == (duelWalkNum - 6)) {
        if (me->p.id[0] == 8) {
            var_v0 = 1;
            if (opp->star >= 2) {
                goto block_12;
            }
            return var_v0;
        }
block_12:
        if ((me->p.id[0] != 3) || (var_v0 = 1, ((me->p.up[0] < opp->star) != 0))) {
            if (me->p.id[0] == 0xA) {
                var_v0_5 = opp->p.hp[0];
            } else {
                var_v0_5 = opp->p.hp[1];
            }
            if (me->p.power[0] < (var_v0_5 + opp->star)) {
                if ((opp->p.id[1] != 4) || (var_v0 = 0, ((me->p.power[0] < (me->star + me->p.hp[0])) != 0))) {
                    if (DuelSalary(temp_s2) == 0) {
                        var_s0_3 = 0x64;
                    } else {
                        var_v0_3 = DuelSalary(temp_s2);
                        var_s0_4 = DP(temp_s2)->coin - 5;
block_136:
                        var_s0_3 = var_s0_4 / var_v0_3;
                    }
block_137:
                    var_v0 = 0;
                    if (var_s0_3 >= 4) {
                        return me->p.power[0] != 0;
                    }
                    return var_v0;
                }
                return var_v0;
            }
            goto block_118;
        }
        return var_v0;
    }
    if (opp->cidx < (duelWalkNum - 6)) {
        if (me->p.id[0] == 8) {
            var_v0 = 1;
            if (opp->star >= 2) {
                goto block_28;
            }
            return var_v0;
        }
block_28:
        if ((me->p.id[0] != 3) || (var_v0 = 1, ((me->p.up[0] < opp->star) != 0))) {
            if (me->p.id[0] == 0xA) {
                var_v0_6 = opp->p.hp[0];
            } else {
                var_v0_6 = opp->p.hp[1];
            }
            if (me->p.power[0] < (var_v0_6 + opp->star)) {
                if ((opp->p.id[1] != 4) || (var_v0 = 0, ((me->p.power[0] < (me->star + me->p.hp[0])) != 0))) {
                    if ((((s8) DW->turn != DW->maxTurn) | (temp_s2 == 0)) != 0) {
                        if (opp->p.id[0] == 8) {
                            var_v0 = 0;
                            if (me->star >= 2) {
                                goto block_40;
                            }
                            return var_v0;
                        }
block_40:
                        if ((opp->p.id[0] != 3) || (var_v0 = 0, ((opp->p.up[0] < me->star) != 0))) {
                            if (opp->p.id[0] == 0xA) {
                                return opp->p.power[0] < (me->p.hp[0] + me->star);
                            }
                            goto block_162;
                        }
                        return var_v0;
                    }
                    goto block_162;
                }
                return var_v0;
            }
block_118:
            return 1;
        }
        return var_v0;
    }
    if (duelWalkNum == 6) {
        var_s0_2 = 0x64;
        if (DuelSalary(temp_s2) != 0) {
            var_s0_2 = (s32) (DP(temp_s2)->coin - 5) / DuelSalary(temp_s2);
        }
        var_v0 = 0;
        if (DuelRand(100) < 0x1E) {
            return var_s0_2 > 0;
        }
        return var_v0;
    }
    var_v0 = 0;
    if (duelWalkNum == 1) {
        if (opp->cidx >= 6) {
            if (me->p.id[1] == 8) {
                var_v0 = 0;
                if (opp->star >= 2) {
                    goto block_54;
                }
                return var_v0;
            }
block_54:
            if ((me->p.id[1] != 3) || (var_v0 = 0, ((me->p.up[0] < opp->star) != 0))) {
                if (me->p.id[1] == 0xA) {
                    if (me->p.power[1] >= (opp->p.hp[1] + opp->star)) {
                        return 0;
                    }
                    goto block_60;
                }
                if ((opp->p.hp[0] + opp->star) >= me->p.power[1]) {
block_60:
                    var_v0 = 0;
                    if (opp->p.id[0] == 4) {
                        var_v0_2 = me->p.power[1];
                        var_v1 = me->star + me->p.hp[1];
block_98:
                        return var_v0_2 >= var_v1;
                    }
                    return var_v0;
                }
block_162:
                var_v0 = 0;
                return var_v0;
            }
            return var_v0;
        }
        var_v0 = 0;
        if (opp->p.power[0] != 0) {
            var_s0 = 0x64;
            if (DuelSalary(temp_s2) != 0) {
                var_s0 = (s32) (DP(temp_s2)->coin - 5) / DuelSalary(temp_s2);
            }
            return var_s0 >= 4;
        }
        return var_v0;
    }
    return var_v0;
}

s32 gg_80116484(void)
{
    static const s8 look[16] = { -1, 5, 4, 2, 1, 0 };
    DSPACE *temp_a0_3;
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s16 temp_s3;
    s32 temp_s0_2;
    s32 temp_s0_3;
    s32 temp_s0_4;
    s32 temp_s1;
    s32 temp_s4;
    s32 var_s1;
    s32 var_s1_2;
    s32 var_s1_3;
    s32 var_s1_4;
    s32 var_s1_5;
    s32 var_s1_6;
    s32 var_s1_7;
    s32 var_v0;
    s32 var_v0_2;
    s32 var_v0_4;
    s32 var_v0_5;
    s32 var_v0_6;
    s32 var_v0_8;
    s32 var_v0_9;
    s32 var_v1;
    s32 var_v1_2;
    s32 var_v1_3;
    s8 temp_a0;
    s8 temp_a0_2;
    s8 temp_a0_4;
    s8 temp_v0_2;
    s8 temp_v1;
    s8 temp_v1_2;
    s8 temp_v1_3;
    s8 temp_v1_4;
    s8 var_a1;
    s8 var_v0_10;
    s8 var_v0_3;
    s8 var_v0_7;

    temp_s3 = DCUR();
    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_s4 = duelWalkNum;
    temp_v1 = opp->clink;
    if (temp_v1 != 1) {
        if (temp_v1 >= 2) {
            if (temp_v1 != 2) {
                return 1;
            }
            if (!(opp->rev & 1) && (opp->nlink != 0)) {
                if (opp->cidx >= (s32) look[temp_s4]) {
                    var_v0_2 = 1;
                    if (opp->p.id[0] == 4) {
                        temp_a0_2 = me->p.power[0];
                        if (temp_a0_2 < (me->star + me->p.hp[0])) {
                            return 1;
                        }
                        return temp_a0_2 >= (opp->p.hp[0] + opp->star);
                    }
                    return var_v0_2;
                }
                if (opp->p.id[0] == 8) {
                    var_v0_2 = 0;
                    if (me->star >= 2) {
                        goto block_169;
                    }
                    return var_v0_2;
                }
block_169:
                if (((opp->p.id[0] != 3) || (var_v0_2 = 0, ((opp->p.up[0] < me->star) != 0))) && ((opp->p.id[0] != 0xA) || (var_v0_2 = 0, ((opp->p.power[0] < (me->p.hp[1] + me->star)) != 0))) && ((temp_v1_2 = me->p.hp[0], ((temp_v1_2 < opp->p.power[0]) == 0)) || (var_v0_2 = 0, ((me->p.hp[1] < temp_v1_2) != 0)))) {
                    var_v0_2 = 1;
                    if (DuelRand(100) >= 0x32) {
                        return 0;
                    }
                }
                return var_v0_2;
            }
            if (opp->cidx < (s32) look[temp_s4]) {
                if ((temp_s4 == 4) && (me->p.up[0] != 2)) {
                    var_s1 = 0x64;
                    if (DuelSalary(temp_s3) != 0) {
                        var_s1_3 = DP(temp_s3)->coin - 5;
                        var_v0_5 = DuelSalary(temp_s3) * 2;
                        goto block_195;
                    }
                    goto block_196;
                }
                if (temp_s4 == 3) {
                    goto block_183;
                }
                temp_a0_3 = &duelSpace[0xF];
                if (temp_s4 == 1) {
                    if ((temp_a0_3->type - 0xB) == DP(temp_s3)->mp3chr) {
                        var_s1 = 0x64;
                        if (DuelSalary(temp_s3) != 0) {
                            temp_s0_2 = DuelBasicCoins();
                            var_s1_3 = DP(temp_s3)->coin + (temp_s0_2 - 5);
                            var_v0_5 = DuelSalary(temp_s3) * 2;
                            goto block_195;
                        }
                    } else if (temp_a0_3->type == 6) {
                        var_s1 = 0x64;
                        if (DuelSalary(temp_s3) != 0) {
                            goto block_194;
                        }
                    } else {
                        var_s1 = 0x64;
                        if (DuelSalary(temp_s3) != 0) {
                            temp_s0_3 = DuelBasicCoins();
                            var_s1_3 = DP(temp_s3)->coin - (temp_s0_3 + 5);
                            var_v0_5 = DuelSalary(temp_s3) * 2;
                            goto block_195;
                        }
                    }
                } else {
                    var_s1 = 0x64;
                    if (DuelSalary(temp_s3) != 0) {
block_194:
                        var_v0_5 = DuelSalary(temp_s3);
                        var_s1_3 = DP(temp_s3)->coin - 5;
                        goto block_195;
                    }
                }
                goto block_196;
            }
            if (me->p.id[0] == 8) {
                var_v0_2 = 1;
                if (opp->star >= 2) {
                    goto block_200;
                }
                return var_v0_2;
            }
block_200:
            if ((me->p.id[0] != 3) || (var_v0_2 = 1, ((me->p.up[0] < opp->star) != 0))) {
                if (me->p.id[0] == 0xA) {
                    if (me->p.power[0] >= (opp->p.hp[0] + opp->star)) {
                        return 1;
                    }
                    goto block_206;
                }
                var_v0_2 = 1;
                if (me->p.power[0] < (opp->star + opp->p.hp[1])) {
block_206:
                    if (opp->p.id[1] == 4) {
                        if (me->p.power[0] >= (me->p.hp[0] + me->star)) {
                            return 0;
                        }
                        temp_s1 = me->p.hp[0] - me->p.power[0];
                        var_v0_4 = (me->star + me->p.hp[1]) - (-(temp_s1 < 1) & temp_s1);
                        goto block_211;
                    }
                    var_s1_4 = 0x64;
                    if (DuelSalary(temp_s3) != 0) {
                        var_s1_4 = (s32) (DP(temp_s3)->coin - 5) / DuelSalary(temp_s3);
                    }
                    var_v0_2 = 1;
                    if (!((temp_s4 == 6) & (var_s1_4 >= 2))) {
                        if (opp->cidx != look[temp_s4]) {
                            if (opp->p.id[0] == 8) {
                                var_v0_2 = 0;
                                if (me->star >= 2) {
                                    goto block_223;
                                }
                                return var_v0_2;
                            }
block_223:
                            if ((opp->p.id[0] != 3) || (var_v0_2 = 0, ((opp->p.up[0] < me->star) != 0))) {
                                if (opp->p.id[0] == 0xA) {
                                    var_v0_6 = me->p.hp[0] + me->star;
                                } else {
                                    var_v0_6 = me->star + me->p.hp[1];
                                }
                                if (opp->p.power[0] >= var_v0_6) {
                                    return 0;
                                }
                                var_v0_2 = 1;
                                if (me->p.power[0] == 0) {
                                    var_v0_2 = opp->p.power[0] == 0;
                                }
                                return var_v0_2;
                            }
                            return var_v0_2;
                        }
                        var_v0 = me->p.power[0] == 0;
                        var_v1 = temp_s4 == 1;
                        goto block_219;
                    }
                    return var_v0_2;
                }
                return var_v0_2;
            }
            return var_v0_2;
        }
        if (temp_v1 != 0) {
            return 1;
        }
        if (opp->cidx == (temp_s4 - 1)) {
            if (me->p.id[0] != 3) {
                if (opp->p.id[1] == 4) {
                    temp_a0 = me->p.power[0];
                    if (temp_a0 >= (me->star + me->p.hp[0])) {
                        return temp_a0 < (opp->p.hp[1] + opp->star);
                    }
                }
                return (me->p.power[0] == 0) & (temp_s4 != 6);
            }
            goto block_45;
        }
        if (opp->cidx < (temp_s4 - 1)) {
            var_a1 = me->star;
            if (me->p.id[0] == 8) {
                var_v0_2 = 0;
                if (opp->star >= 2) {
                    goto block_99;
                }
                return var_v0_2;
            }
block_99:
            if ((me->p.id[0] != 3) || (var_v0_2 = 0, ((me->p.up[0] < opp->star) != 0))) {
                if (me->p.id[0] == 0xA) {
                    var_v0_7 = opp->p.hp[0];
                } else {
                    var_v0_7 = opp->p.hp[1];
                }
                if (me->p.power[0] < (var_v0_7 + opp->star)) {
                    if (opp->p.id[1] == 4) {
                        var_v0_2 = 1;
                        if (me->p.power[0] < (me->star + me->p.hp[0])) {
                            temp_a0_4 = me->p.power[0];
                            temp_v1_3 = me->p.hp[0];
                            if (temp_v1_3 < temp_a0_4) {
                                var_a1 -= temp_a0_4 - temp_v1_3;
                            }
                            goto block_110;
                        }
                        return var_v0_2;
                    }
block_110:
                    if (temp_s4 == 5) {
                        if (me->p.power[1] < (opp->p.hp[0] + opp->star)) {
                            var_v0_2 = 0;
                            if (opp->p.id[0] == 4) {
                                var_v0_3 = me->p.power[1];
                                var_v1_2 = var_a1 + me->p.hp[1];
                                goto block_122;
                            }
                            return var_v0_2;
                        }
                        goto block_45;
                    }
                    if ((((s8) DW->turn != DW->maxTurn) | (temp_s3 == 0)) != 0) {
                        if (opp->p.id[0] == 8) {
                            var_v0_2 = 1;
                            if (me->star >= 2) {
                                goto block_118;
                            }
                            return var_v0_2;
                        }
block_118:
                        if ((opp->p.id[0] != 3) || (var_v0_2 = 1, ((opp->p.up[0] < me->star) != 0))) {
                            if (opp->p.id[0] == 0xA) {
                                var_v1_2 = me->p.hp[0] + me->star;
                                var_v0_3 = opp->p.power[0];
                                goto block_122;
                            }
                            var_v0_2 = 1;
                            if ((me->p.hp[1] + me->star) >= opp->p.power[0]) {
                                goto block_124;
                            }
                            return var_v0_2;
                        }
                        return var_v0_2;
                    }
block_124:
                    temp_v0_2 = me->p.id[0];
                    var_v0_2 = 0;
                    if (((temp_v0_2 == 3) | (temp_v0_2 == 8)) == 0) {
                        if (me->p.id[0] == 0xA) {
                            if (me->p.power[0] < opp->p.hp[0]) {
                                var_v0_8 = opp->p.power[0] < opp->p.hp[1];
                                goto block_128;
                            }
                            goto block_132;
                        }
                        temp_v1_4 = opp->p.hp[1];
                        if (me->p.power[0] < temp_v1_4) {
                            var_v0_8 = opp->p.power[0] < temp_v1_4;
block_128:
                            if (var_v0_8 == 0) {
                                return 1;
                            }
                            goto block_132;
                        }
block_132:
                        var_v0_2 = 0;
                        if (me->p.power[0] == 0) {
                            var_v0_2 = 0;
                            if (me->p.id[1] != 4) {
                                return 1;
                            }
                        }
                        return var_v0_2;
                    }
                    return var_v0_2;
                }
                goto block_45;
            }
            return var_v0_2;
        }
        var_v0_2 = 0;
        if (temp_s4 != 1) {
            if (opp->cidx >= 8) {
                if (opp->p.power[0] != 0) {
                    var_v0_2 = 0;
                    if (temp_s4 == 6) {
                        if (opp->p.id[0] == 4) {
                            if (me->p.power[1] >= (me->p.hp[1] + me->star)) {
                                return 0;
                            }
                            goto block_143;
                        }
block_143:
                        return me->p.power[1] != 0;
                    }
                    return var_v0_2;
                }
                if (temp_s4 != 3) {
                    if ((temp_s4 == 2) && (me->p.up[0] != temp_s4)) {
                        var_s1_2 = 0x64;
                        if (DuelSalary(temp_s3) != 0) {
                            var_s1_5 = DP(temp_s3)->coin - 5;
                            var_v0_9 = DuelSalary(temp_s3) * 2;
                            goto block_151;
                        }
                    } else {
                        var_s1_2 = 0x64;
                        if (DuelSalary(temp_s3) != 0) {
                            var_v0_9 = DuelSalary(temp_s3);
                            var_s1_5 = DP(temp_s3)->coin - 5;
block_151:
                            var_s1_2 = var_s1_5 / var_v0_9;
                        }
                    }
                    return var_s1_2 > 0;
                }
                goto block_183;
            }
            if (opp->cidx < 5) {
                return 0;
            }
            return (u32) (temp_s4 - 9) < 2U;
        }
        return var_v0_2;
    }
    if (opp->cidx == (temp_s4 - 6)) {
        var_v0_2 = 1;
        if (opp->p.id[1] == 4) {
            return me->p.power[0] < (me->star + me->p.hp[0]);
        }
        return var_v0_2;
    }
    if (opp->cidx < (temp_s4 - 6)) {
        if (me->p.id[0] == 8) {
            var_v0_2 = 1;
            if (opp->star >= 2) {
                goto block_15;
            }
            return var_v0_2;
        }
block_15:
        if ((me->p.id[0] != 3) || (var_v0_2 = 1, ((me->p.up[0] < opp->star) != 0))) {
            if (me->p.id[0] == 0xA) {
                var_v0_10 = opp->p.hp[0];
            } else {
                var_v0_10 = opp->p.hp[1];
            }
            if (me->p.power[0] >= (var_v0_10 + opp->star)) {
                return 1;
            }
            if ((opp->p.id[1] != 4) || (var_v0_2 = 0, ((me->p.power[0] < (me->star + me->p.hp[0])) != 0))) {
                if ((((s8) DW->turn != DW->maxTurn) | (temp_s3 == 0)) != 0) {
                    if (opp->p.id[0] == 8) {
                        var_v0_2 = 0;
                        if (me->star >= 2) {
                            goto block_28;
                        }
                        return var_v0_2;
                    }
block_28:
                    if ((opp->p.id[0] != 3) || (var_v0_2 = 0, ((opp->p.up[0] < me->star) != 0))) {
                        if (opp->p.id[0] == 0xA) {
                            var_v0_4 = me->p.hp[0] + me->star;
block_211:
                            return opp->p.power[0] < var_v0_4;
                        }
                        var_v0_2 = 0;
                        if ((me->p.hp[1] + me->star) >= opp->p.power[0]) {
                            goto block_33;
                        }
                        return var_v0_2;
                    }
                    return var_v0_2;
                }
block_33:
                var_v0_2 = 1;
                if (me->p.power[0] == 0) {
                    var_v0_2 = 1;
                    if (me->p.id[1] != 4) {
                        return 0;
                    }
                }
                return var_v0_2;
            }
            return var_v0_2;
        }
        return var_v0_2;
    }
    if (temp_s4 == 1) {
        if (opp->cidx >= 6) {
            if (me->p.id[1] == 8) {
                var_v0_2 = 0;
                if (opp->star >= 2) {
                    goto block_41;
                }
                return var_v0_2;
            }
block_41:
            if ((me->p.id[1] != 3) || (var_v0_2 = 0, ((me->p.up[0] < opp->star) != 0))) {
                if (me->p.id[1] == 0xA) {
                    if (me->p.power[1] >= (opp->p.hp[1] + opp->star)) {
                        goto block_45;
                    }
                    goto block_49;
                }
                if ((opp->p.hp[0] + opp->star) < me->p.power[1]) {
                    return 0;
                }
block_49:
                var_v0_2 = 0;
                if (opp->p.id[0] == 4) {
                    var_v0_3 = me->p.power[1];
                    var_v1_2 = me->star + me->p.hp[1];
block_122:
                    return var_v0_3 >= var_v1_2;
                }
                return var_v0_2;
            }
            return var_v0_2;
        }
        if (opp->p.power[0] != 0) {
            if (opp->p.id[0] == 8) {
                var_v0_2 = 1;
                if (me->star >= 2) {
                    goto block_55;
                }
                return var_v0_2;
            }
block_55:
            if ((opp->p.id[0] != 3) || (var_v0_2 = 1, ((opp->p.up[0] < me->star) != 0))) {
                if (opp->p.id[0] == 0xA) {
                    if (opp->p.power[0] >= (me->p.hp[0] + me->star)) {
                        return 1;
                    }
                    goto block_64;
                }
                var_v0_2 = 0;
                if (me->p.hp[1] < opp->p.power[0]) {
                    if (opp->p.power[0] >= (me->p.hp[1] + me->star)) {
                        return 1;
                    }
block_64:
                    return (duelSpace[0xF].type - 0xB) == DP(temp_s3)->mp3chr;
                }
                return var_v0_2;
            }
            return var_v0_2;
        }
        goto block_45;
    }
    if (temp_s4 != 3) {
        if (temp_s4 != 6) {
            if ((temp_s4 == 4) && (me->p.up[0] != 2)) {
                var_s1 = 0x64;
                if (DuelSalary(temp_s3) != 0) {
                    var_s1_3 = DP(temp_s3)->coin - 5;
                    var_v0_5 = DuelSalary(temp_s3) * 2;
block_195:
                    var_s1 = var_s1_3 / var_v0_5;
                }
block_196:
                return var_s1 >= 2;
            }
            if (temp_s4 == 5) {
                var_s1_6 = 0x64;
                if (DuelSalary(temp_s3) != 0) {
                    var_s1_6 = (s16) DP(temp_s3)->coin / DuelSalary(temp_s3);
                }
                if ((me->p.power[0] == 0) || (var_v0_2 = 0, (((me->p.hp[1] != 0) & (var_s1_6 >= 4)) == 0))) {
                    if (opp->p.id[0] == 8) {
                        var_v0_2 = 1;
                        if (me->star >= 2) {
                            goto block_79;
                        }
                        return var_v0_2;
                    }
block_79:
                    if ((opp->p.id[0] != 3) || (var_v0_2 = 1, ((opp->p.up[0] < me->star) != 0))) {
                        if (opp->p.id[0] == 0xA) {
                            if (opp->p.power[0] >= (me->p.hp[0] + me->star)) {
                                return 1;
                            }
                            goto block_85;
                        }
                        var_v0_2 = 1;
                        if (opp->p.power[0] < (me->p.hp[1] + me->star)) {
                            goto block_85;
                        }
                        return var_v0_2;
                    }
                    return var_v0_2;
                }
                return var_v0_2;
            }
block_85:
            var_s1_7 = 0x64;
            if (DuelSalary(temp_s3) == 0) {
                var_v1_3 = 0x64;
            } else {
                temp_s0_4 = temp_s3 * 0x38;
                var_s1_7 = (s32) (DP(temp_s0_4 / 0x38)->coin - 5) / DuelSalary(temp_s3);
                var_v1_3 = (s16) DP(temp_s0_4 / 0x38)->coin / DuelSalary(temp_s3);
            }
            var_v0 = var_s1_7 < 2;
            var_v1 = var_v1_3 >= 2;
block_219:
            return (var_v0 & var_v1) == 0;
        }
block_45:
        return 0;
    }
block_183:
    return DuelRand(100) < 0x32;
}

s32 gg_80117480(void)
{
    static const s8 look[16] = { -1, 5, 4, 2, 1, 0 };
    MP3DUELPLAYER *opp;
    MP3DUELPLAYER *me;
    s16 temp_s0;
    s32 var_v0;
    s32 var_v0_2;
    s8 temp_v0;
    u8 temp_v1;

    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    if (!(opp->rev & 1) && (opp->nlink != 0)) {
        temp_v0 = opp->cidx;
        if (temp_v0 != look[duelWalkNum]) {
            return temp_v0 >= (s32) look[duelWalkNum];
        }
        goto block_14;
    }
    var_v0 = 1;
    if ((s32) look[duelWalkNum] < opp->cidx) {
        var_v0 = 0;
        if (opp->p.power[0] < (me->star + me->p.hp[1])) {
            var_v0 = 1;
            if (opp->p.power[0] >= me->p.power[0]) {
                var_v0 = 0;
                if (me->p.power[0] != 0) {
                    temp_v1 = DP(DCUR())->mp3chr;
                    switch (temp_v1) {
                    case 4:
                    case 5:
                    case 6:
                        var_v0_2 = DuelRand(100) < 0x50;
                        break;
                    case 0:
                    case 3:
                    case 7:
                        var_v0_2 = DuelRand(100) < 0x32;
                        break;
                    default:
                        var_v0_2 = DuelRand(100) < 0x14;
                        break;
                    }
                    var_v0 = 0;
                    if (var_v0_2 != 0) {
block_14:
                        var_v0 = 1;
                    }
                }
            }
        }
    }
    return var_v0;
}

/* 0x801167DC.. : chain positions the walk reaches, by moves left */
static const s8 ahLook[48] = {
    0, 0, 0, 0, -1, 0, 1, 2, 3, 4, 5, 7, 8, 9, 10, 0,
    -1, 0, 1, 2, 3, 4, 5, 7, 8, 9, 10, 0, -1, 0, 1, 2,
    4, 0, 0, 0, -1, 0, 1, 2, 3, 4, 0, 0, 5, 0, 0, 0
};
#define AH_LOOK(tab, i) ahLook[(tab) - 0x801167DC + (i)]

s32 ah_80113CEC(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s16 temp_s2;
    s32 temp_s0_2;
    s32 var_v0;
    s32 var_v1;
    s32 var_v1_2;
    s32 var_v1_3;
    s8 temp_a0;
    s8 temp_v1;
    s8 temp_v1_2;
    s8 var_a2;
    s8 var_v0_2;
    s8 var_v0_3;
    s8 var_v0_4;
    s8 var_v0_5;

    temp_s2 = DCUR();
    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_s0_2 = duelWalkNum;
    temp_v1 = opp->clink;
    if (temp_v1 != 1) {
        if (temp_v1 >= 2) {
            if (temp_v1 != 2) {
                if (temp_v1 != 3) {
                    return 1;
                }
                var_v0 = 1;
                if (temp_s0_2 >= 5) {
                    if (me->p.power[0] != 0) {
                        if (temp_s0_2 < 0xA) {
                            if (opp->cidx != AH_LOOK(0x801167FC, temp_s0_2)) {
                                if ((temp_s0_2 >= 0xA) || (var_v0 = 1, ((opp->cidx < (s32) AH_LOOK(0x801167FC, temp_s0_2)) != 0))) {
                                    goto block_118;
                                }
                                return var_v0;
                            }
                            var_v0 = 0;
                            if (opp->p.id[1] == 4) {
                                var_v0_2 = me->p.power[0];
                                var_v1 = me->star + me->p.hp[0];
                                goto block_138;
                            }
                            return var_v0;
                        }
block_118:
                        if (me->p.id[0] == 8) {
                            var_v0 = 0;
                            if (opp->star >= 2) {
                                goto block_121;
                            }
                            return var_v0;
                        }
block_121:
                        if ((me->p.id[0] != 3) || (var_v0 = 0, ((me->p.up[0] < opp->star) != 0))) {
                            if (me->p.id[0] == 0xA) {
                                var_v0 = 0;
                                if (me->p.power[0] < (opp->p.hp[0] + opp->star)) {
                                    goto block_128;
                                }
                                return var_v0;
                            }
                            if (me->p.power[0] >= (opp->p.hp[1] + opp->star)) {
                                goto block_127;
                            }
block_128:
                            if ((opp->p.id[1] != 4) || (var_v0 = 1, ((me->p.power[0] < (me->star + me->p.hp[0])) != 0))) {
                                if ((((s8) DW->turn != DW->maxTurn) | (temp_s2 == 0)) != 0) {
                                    if (opp->p.id[0] == 8) {
                                        var_v0 = 1;
                                        if (me->star >= 2) {
                                            goto block_134;
                                        }
                                        return var_v0;
                                    }
block_134:
                                    if ((opp->p.id[0] != 3) || (var_v0 = 1, ((opp->p.up[0] < me->star) != 0))) {
                                        if (opp->p.id[0] == 0xA) {
                                            goto block_137;
                                        }
                                        goto block_139;
                                    }
                                    return var_v0;
                                }
                                goto block_140;
                            }
                            return var_v0;
                        }
                        return var_v0;
                    }
                    goto block_141;
                }
                return var_v0;
            }
            if (temp_s0_2 < 5) {
                if (opp->cidx != AH_LOOK(0x801167F8, temp_s0_2)) {
                    if ((temp_s0_2 >= 5) || (opp->cidx < (s32) AH_LOOK(0x801167F8, temp_s0_2))) {
                        goto block_81;
                    }
                    var_v0 = 1;
                    if (opp->p.power[0] == 0) {
                        var_v0 = 1;
                        if (me->p.power[0] != 0) {
                            var_v1_2 = 0;
                            if (DuelSalary(temp_s2) != 0) {
                                var_v1_2 = (s16) DP(temp_s2)->coin / DuelSalary(temp_s2);
                            }
                            return var_v1_2 < 3;
                        }
                    }
                    return var_v0;
                }
                var_v0 = 0;
                if (opp->p.id[1] == 4) {
                    var_v0_2 = me->p.power[0];
                    var_v1 = me->star + me->p.hp[0];
                    goto block_138;
                }
                return var_v0;
            }
block_81:
            if (me->p.id[0] == 8) {
                var_v0 = 0;
                if (opp->star >= 2) {
                    goto block_84;
                }
                return var_v0;
            }
block_84:
            if ((me->p.id[0] != 3) || (var_v0 = 0, ((me->p.up[0] < opp->star) != 0))) {
                if (me->p.id[0] == 0xA) {
                    var_v0_3 = opp->p.hp[0];
                } else {
                    var_v0_3 = opp->p.hp[1];
                }
                if (me->p.power[0] < (var_v0_3 + opp->star)) {
                    if ((opp->p.id[1] != 4) || (var_v0 = 1, ((me->p.power[0] < (me->star + me->p.hp[0])) != 0))) {
                        if ((((s8) DW->turn != DW->maxTurn) | (temp_s2 == 0)) != 0) {
                            if (opp->p.id[0] == 8) {
                                var_v0 = 1;
                                if (me->star >= 2) {
                                    goto block_96;
                                }
                                return var_v0;
                            }
block_96:
                            if ((opp->p.id[0] != 3) || (var_v0 = 1, ((opp->p.up[0] < me->star) != 0))) {
                                if (opp->p.id[0] != 0xA) {
                                    var_v0 = 1;
                                    if ((me->p.hp[1] + me->star) >= opp->p.power[0]) {
                                        goto block_100;
                                    }
                                    return var_v0;
                                }
                                goto block_137;
                            }
                            return var_v0;
                        }
block_100:
                        var_v0 = 0;
                        if (me->p.power[0] == 0) {
                            var_v0 = 0;
                            if (me->p.id[1] != 4) {
                                return 1;
                            }
                        }
                        return var_v0;
                    }
                    return var_v0;
                }
                goto block_127;
            }
            return var_v0;
        }
        if (temp_v1 != 0) {
            return 1;
        }
        var_v0 = 1;
        if (temp_s0_2 >= 5) {
            var_v0 = 1;
            if (me->p.power[0] != 0) {
                if (opp->cidx == AH_LOOK(0x801167DC, temp_s0_2)) {
                    var_v0 = 0;
                    if (opp->p.id[1] == 4) {
                        var_v0_2 = me->p.power[0];
                        var_v1 = me->star + me->p.hp[0];
                        goto block_138;
                    }
                    return var_v0;
                }
                if (opp->cidx < (s32) AH_LOOK(0x801167DC, temp_s0_2)) {
                    if (me->p.id[0] == 8) {
                        var_v0 = 0;
                        if (opp->star >= 2) {
                            goto block_18;
                        }
                        return var_v0;
                    }
block_18:
                    if ((me->p.id[0] != 3) || (var_v0 = 0, ((me->p.up[0] < opp->star) != 0))) {
                        if (me->p.id[0] == 0xA) {
                            var_v0_4 = opp->p.hp[0];
                        } else {
                            var_v0_4 = opp->p.hp[1];
                        }
                        if (me->p.power[0] < (var_v0_4 + opp->star)) {
                            if ((opp->p.id[1] != 4) || (var_v0 = 1, ((me->p.power[0] < (me->star + me->p.hp[0])) != 0))) {
                                if ((((s8) DW->turn != DW->maxTurn) | (temp_s2 == 0)) != 0) {
                                    if (opp->p.id[0] == 8) {
                                        var_v0 = 1;
                                        if (me->star >= 2) {
                                            goto block_30;
                                        }
                                        return var_v0;
                                    }
block_30:
                                    if ((opp->p.id[0] != 3) || (var_v0 = 1, ((opp->p.up[0] < me->star) != 0))) {
                                        if (opp->p.id[0] != 0xA) {
block_139:
                                            if ((me->p.hp[1] + me->star) >= opp->p.power[0]) {
                                                goto block_140;
                                            }
                                            goto block_141;
                                        }
block_137:
                                        var_v1 = me->p.hp[0] + me->star;
                                        var_v0_2 = opp->p.power[0];
block_138:
                                        return var_v0_2 >= var_v1;
                                    }
                                    return var_v0;
                                }
block_140:
                                return me->p.id[1] != 4;
                            }
                            return var_v0;
                        }
block_127:
                        return 0;
                    }
                    return var_v0;
                }
                goto block_141;
            }
        }
        return var_v0;
    }
    if (opp->cidx == AH_LOOK(0x801167EC, temp_s0_2)) {
        var_v0 = 1;
        if (opp->p.id[1] == 4) {
            return me->p.power[0] < (me->star + me->p.hp[0]);
        }
        return var_v0;
    }
    if (opp->cidx < (s32) AH_LOOK(0x801167EC, temp_s0_2)) {
        var_a2 = me->star;
        if (me->p.id[0] == 8) {
            var_v0 = 1;
            if (opp->star >= 2) {
                goto block_41;
            }
            return var_v0;
        }
block_41:
        if ((me->p.id[0] != 3) || (var_v0 = 1, ((me->p.up[0] < opp->star) != 0))) {
            if (me->p.id[0] == 0xA) {
                var_v0_5 = opp->p.hp[0];
            } else {
                var_v0_5 = opp->p.hp[1];
            }
            if (me->p.power[0] < (var_v0_5 + opp->star)) {
                if (opp->p.id[1] == 4) {
                    var_v0 = 0;
                    if (me->p.power[0] < (me->star + me->p.hp[0])) {
                        temp_a0 = me->p.power[0];
                        temp_v1_2 = me->p.hp[0];
                        if (temp_v1_2 < temp_a0) {
                            var_a2 -= temp_a0 - temp_v1_2;
                        }
                        goto block_52;
                    }
                    return var_v0;
                }
block_52:
                if (temp_s0_2 == 9) {
                    if (me->p.power[1] < (opp->p.hp[0] + opp->star)) {
                        var_v0 = 1;
                        if (opp->p.id[0] == 4) {
                            return me->p.power[1] < (var_a2 + me->p.hp[1]);
                        }
                        return var_v0;
                    }
                    goto block_141;
                }
                if ((((s8) DW->turn != DW->maxTurn) | (temp_s2 == 0)) != 0) {
                    if (opp->p.id[0] == 8) {
                        var_v0 = 0;
                        if (me->star >= 2) {
                            goto block_60;
                        }
                        return var_v0;
                    }
block_60:
                    if ((opp->p.id[0] != 3) || (var_v0 = 0, ((opp->p.up[0] < me->star) != 0))) {
                        if (opp->p.id[0] == 0xA) {
                            return opp->p.power[0] < (me->p.hp[0] + me->star);
                        }
                        var_v0 = 0;
                        if ((me->p.hp[1] + me->star) >= opp->p.power[0]) {
                            return 1;
                        }
                        return var_v0;
                    }
                    return var_v0;
                }
                goto block_141;
            }
block_141:
            var_v0 = 1;
            return var_v0;
        }
        return var_v0;
    }
    var_v0 = 1;
    if (me->p.power[0] != 0) {
        var_v0 = 1;
        if (opp->cidx >= 6) {
            var_v1_3 = 0;
            if (DuelSalary(temp_s2) != 0) {
                var_v1_3 = (s16) DP(temp_s2)->coin / DuelSalary(temp_s2);
            }
            var_v0 = 1;
            if ((var_v1_3 >= 3) & (temp_s0_2 < 6)) {
                var_v0 = 0;
                if (DuelRand(100) >= 0x32) {
                    return 1;
                }
            }
            return var_v0;
        }
    }
    return var_v0;
}

s32 ah_80114630(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s16 temp_s2;
    s32 var_v0;
    s32 var_v1;
    s32 var_v1_2;
    s8 temp_a0;
    s8 temp_v1;
    s8 temp_v1_2;
    s8 var_a3;
    s8 var_v0_2;
    s8 var_v0_3;
    s8 var_v0_4;

    temp_s2 = DCUR();
    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_v1 = opp->clink;
    if (temp_v1 != 1) {
        var_v0 = 0;
        if (temp_v1 >= 2) {
            if (temp_v1 != 2) {
                return 0;
            }
            if (duelWalkNum < 5) {
                if (opp->cidx != AH_LOOK(0x801167F8, duelWalkNum)) {
                    if ((duelWalkNum >= 5) || (opp->cidx < (s32) AH_LOOK(0x801167F8, duelWalkNum))) {
                        goto block_51;
                    }
                    if (opp->p.power[0] != 0) {
                        var_v0 = 0;
                        if (duelWalkNum == 2) {
                            var_v0 = 0;
                            if (me->p.up[0] != duelWalkNum) {
                                var_v1_2 = 0;
                                if (DuelSalary(temp_s2) != 0) {
                                    var_v1_2 = (s16) DP(temp_s2)->coin / (s32) (DuelSalary(temp_s2) * 2);
                                }
                                var_v0 = 0;
                                if (var_v1_2 >= 3) {
                                    return me->p.power[0] != 0;
                                }
                                return var_v0;
                            }
                        }
                        return var_v0;
                    }
                    goto block_82;
                }
                var_v0 = 0;
                if (opp->p.id[1] == 4) {
                    var_v0_2 = me->p.power[0];
                    var_v1 = me->star + me->p.hp[0];
                    goto block_70;
                }
                return var_v0;
            }
block_51:
            if (me->p.id[0] == 8) {
                var_v0 = 0;
                if (opp->star >= 2) {
                    goto block_54;
                }
                return var_v0;
            }
block_54:
            if ((me->p.id[0] != 3) || (var_v0 = 0, ((me->p.up[0] < opp->star) != 0))) {
                if (me->p.id[0] == 0xA) {
                    var_v0_3 = opp->p.hp[0];
                } else {
                    var_v0_3 = opp->p.hp[1];
                }
                if (me->p.power[0] < (var_v0_3 + opp->star)) {
                    if ((opp->p.id[1] != 4) || (var_v0 = 1, ((me->p.power[0] < (me->star + me->p.hp[0])) != 0))) {
                        if ((((s8) DW->turn != DW->maxTurn) | (temp_s2 == 0)) != 0) {
                            if (opp->p.id[0] == 8) {
                                var_v0 = 1;
                                if (me->star >= 2) {
                                    goto block_66;
                                }
                                return var_v0;
                            }
block_66:
                            if ((opp->p.id[0] != 3) || (var_v0 = 1, ((opp->p.up[0] < me->star) != 0))) {
                                if (opp->p.id[0] == 0xA) {
                                    var_v1 = me->p.hp[0] + me->star;
                                    var_v0_2 = opp->p.power[0];
block_70:
                                    return var_v0_2 >= var_v1;
                                }
                                var_v0 = 1;
                                if ((me->p.hp[1] + me->star) >= opp->p.power[0]) {
                                    goto block_72;
                                }
                                return var_v0;
                            }
                            return var_v0;
                        }
block_72:
                        var_v0 = 0;
                        if (me->p.power[0] == 0) {
                            var_v0 = 0;
                            if (me->p.id[1] != 4) {
                                goto block_74;
                            }
                        }
                        return var_v0;
                    }
                    return var_v0;
                }
block_82:
                var_v0 = 0;
                return var_v0;
            }
            return var_v0;
        }
        return var_v0;
    }
    if (opp->cidx == AH_LOOK(0x801167EC, duelWalkNum)) {
        var_v0 = 1;
        if (opp->p.id[1] == 4) {
            return me->p.power[0] < (me->star + me->p.hp[0]);
        }
        return var_v0;
    }
    if (opp->cidx < (s32) AH_LOOK(0x801167EC, duelWalkNum)) {
        var_a3 = me->star;
        if (me->p.id[0] == 8) {
            var_v0 = 1;
            if (opp->star >= 2) {
                goto block_11;
            }
            return var_v0;
        }
block_11:
        if ((me->p.id[0] != 3) || (var_v0 = 1, ((me->p.up[0] < opp->star) != 0))) {
            if (me->p.id[0] == 0xA) {
                var_v0_4 = opp->p.hp[0];
            } else {
                var_v0_4 = opp->p.hp[1];
            }
            if (me->p.power[0] < (var_v0_4 + opp->star)) {
                if (opp->p.id[1] == 4) {
                    var_v0 = 0;
                    if (me->p.power[0] < (me->star + me->p.hp[0])) {
                        temp_a0 = me->p.power[0];
                        temp_v1_2 = me->p.hp[0];
                        if (temp_v1_2 < temp_a0) {
                            var_a3 -= temp_a0 - temp_v1_2;
                        }
                        goto block_22;
                    }
                    return var_v0;
                }
block_22:
                if (duelWalkNum == 9) {
                    if (me->p.power[1] < (opp->p.hp[0] + opp->star)) {
                        var_v0 = 1;
                        if (opp->p.id[0] == 4) {
                            return me->p.power[1] < (var_a3 + me->p.hp[1]);
                        }
                        return var_v0;
                    }
                    goto block_74;
                }
                if ((((s8) DW->turn != DW->maxTurn) | (temp_s2 == 0)) != 0) {
                    if (opp->p.id[0] == 8) {
                        var_v0 = 0;
                        if (me->star >= 2) {
                            goto block_30;
                        }
                        return var_v0;
                    }
block_30:
                    if ((opp->p.id[0] != 3) || (var_v0 = 0, ((opp->p.up[0] < me->star) != 0))) {
                        if (opp->p.id[0] == 0xA) {
                            return opp->p.power[0] < (me->p.hp[0] + me->star);
                        }
                        var_v0 = 0;
                        if ((me->p.hp[1] + me->star) >= opp->p.power[0]) {
                            goto block_35;
                        }
                        return var_v0;
                    }
                    return var_v0;
                }
block_35:
                var_v0 = 1;
                if (me->p.power[0] == 0) {
                    var_v0 = 1;
                    if (me->p.id[1] != 4) {
                        return 0;
                    }
                }
                return var_v0;
            }
block_74:
            return 1;
        }
        return var_v0;
    }
    if (duelWalkNum != 4) {
        return duelWalkNum >= 6;
    }
    return DuelRand(100) < 0x32;
}

s32 ah_80114B94(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s16 temp_s2;
    s32 temp_s0_2;
    s32 var_v0;
    s32 var_v1;
    s32 var_v1_2;
    s32 var_v1_3;
    s8 temp_a0;
    s8 temp_v1;
    s8 temp_v1_2;
    s8 var_a2;
    s8 var_v0_2;
    s8 var_v0_3;
    s8 var_v0_4;
    s8 var_v0_5;

    temp_s2 = DCUR();
    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_s0_2 = duelWalkNum;
    temp_v1 = opp->clink;
    if (temp_v1 != 1) {
        if (temp_v1 >= 2) {
            if (temp_v1 != 2) {
                if (temp_v1 != 3) {
                    return 1;
                }
                if (temp_s0_2 < 6) {
                    if (opp->cidx != AH_LOOK(0x80116800, temp_s0_2)) {
                        if ((temp_s0_2 >= 6) || (opp->cidx < (s32) AH_LOOK(0x80116800, temp_s0_2))) {
                            goto block_81;
                        }
                        var_v0 = 1;
                        if (opp->p.power[0] == 0) {
                            var_v0 = 1;
                            if (me->p.power[0] != 0) {
                                var_v1_2 = 0;
                                if (DuelSalary(temp_s2) != 0) {
                                    var_v1_2 = (s16) DP(temp_s2)->coin / DuelSalary(temp_s2);
                                }
                                return var_v1_2 < 3;
                            }
                        }
                        return var_v0;
                    }
                    var_v0 = 0;
                    if (opp->p.id[1] == 4) {
                        var_v0_2 = me->p.power[0];
                        var_v1 = me->star + me->p.hp[0];
                        goto block_138;
                    }
                    return var_v0;
                }
block_81:
                if (me->p.id[0] == 8) {
                    var_v0 = 0;
                    if (opp->star >= 2) {
                        goto block_84;
                    }
                    return var_v0;
                }
block_84:
                if ((me->p.id[0] != 3) || (var_v0 = 0, ((me->p.up[0] < opp->star) != 0))) {
                    if (me->p.id[0] == 0xA) {
                        var_v0_3 = opp->p.hp[0];
                    } else {
                        var_v0_3 = opp->p.hp[1];
                    }
                    if (me->p.power[0] < (var_v0_3 + opp->star)) {
                        if ((opp->p.id[1] != 4) || (var_v0 = 1, ((me->p.power[0] < (me->star + me->p.hp[0])) != 0))) {
                            if ((((s8) DW->turn != DW->maxTurn) | (temp_s2 == 0)) != 0) {
                                if (opp->p.id[0] == 8) {
                                    var_v0 = 1;
                                    if (me->star >= 2) {
                                        goto block_96;
                                    }
                                    return var_v0;
                                }
block_96:
                                if ((opp->p.id[0] != 3) || (var_v0 = 1, ((opp->p.up[0] < me->star) != 0))) {
                                    if (opp->p.id[0] != 0xA) {
                                        var_v0 = 1;
                                        if ((me->p.hp[1] + me->star) >= opp->p.power[0]) {
                                            goto block_100;
                                        }
                                        return var_v0;
                                    }
                                    goto block_137;
                                }
                                return var_v0;
                            }
block_100:
                            var_v0 = 0;
                            if (me->p.power[0] == 0) {
                                var_v0 = 0;
                                if (me->p.id[1] != 4) {
                                    return 1;
                                }
                            }
                            return var_v0;
                        }
                        return var_v0;
                    }
                    goto block_127;
                }
                return var_v0;
            }
            var_v0 = 1;
            if (temp_s0_2 >= 6) {
                if (me->p.power[0] != 0) {
                    if (temp_s0_2 < 0xA) {
                        if (opp->cidx != AH_LOOK(0x801167F3, temp_s0_2)) {
                            if ((temp_s0_2 >= 0xA) || (var_v0 = 1, ((opp->cidx < (s32) AH_LOOK(0x801167F3, temp_s0_2)) != 0))) {
                                goto block_118;
                            }
                            return var_v0;
                        }
                        var_v0 = 0;
                        if (opp->p.id[1] == 4) {
                            var_v0_2 = me->p.power[0];
                            var_v1 = me->star + me->p.hp[0];
                            goto block_138;
                        }
                        return var_v0;
                    }
block_118:
                    if (me->p.id[0] == 8) {
                        var_v0 = 0;
                        if (opp->star >= 2) {
                            goto block_121;
                        }
                        return var_v0;
                    }
block_121:
                    if ((me->p.id[0] != 3) || (var_v0 = 0, ((me->p.up[0] < opp->star) != 0))) {
                        if (me->p.id[0] == 0xA) {
                            var_v0 = 0;
                            if (me->p.power[0] < (opp->p.hp[0] + opp->star)) {
                                goto block_128;
                            }
                            return var_v0;
                        }
                        if (me->p.power[0] >= (opp->p.hp[1] + opp->star)) {
                            goto block_127;
                        }
block_128:
                        if ((opp->p.id[1] != 4) || (var_v0 = 1, ((me->p.power[0] < (me->star + me->p.hp[0])) != 0))) {
                            if ((((s8) DW->turn != DW->maxTurn) | (temp_s2 == 0)) != 0) {
                                if (opp->p.id[0] == 8) {
                                    var_v0 = 1;
                                    if (me->star >= 2) {
                                        goto block_134;
                                    }
                                    return var_v0;
                                }
block_134:
                                if ((opp->p.id[0] != 3) || (var_v0 = 1, ((opp->p.up[0] < me->star) != 0))) {
                                    if (opp->p.id[0] == 0xA) {
                                        goto block_137;
                                    }
                                    goto block_139;
                                }
                                return var_v0;
                            }
                            goto block_140;
                        }
                        return var_v0;
                    }
                    return var_v0;
                }
                goto block_141;
            }
            return var_v0;
        }
        if (temp_v1 != 0) {
            return 1;
        }
        if (opp->cidx == AH_LOOK(0x801167E0, temp_s0_2)) {
            var_v0 = 1;
            if (opp->p.id[1] == 4) {
                return me->p.power[0] < (me->star + me->p.hp[0]);
            }
            return var_v0;
        }
        if (opp->cidx < (s32) AH_LOOK(0x801167E0, temp_s0_2)) {
            var_a2 = me->star;
            if (me->p.id[0] == 8) {
                var_v0 = 1;
                if (opp->star >= 2) {
                    goto block_41;
                }
                return var_v0;
            }
block_41:
            if ((me->p.id[0] != 3) || (var_v0 = 1, ((me->p.up[0] < opp->star) != 0))) {
                if (me->p.id[0] == 0xA) {
                    var_v0_4 = opp->p.hp[0];
                } else {
                    var_v0_4 = opp->p.hp[1];
                }
                if (me->p.power[0] < (var_v0_4 + opp->star)) {
                    if (opp->p.id[1] == 4) {
                        var_v0 = 0;
                        if (me->p.power[0] < (me->star + me->p.hp[0])) {
                            temp_a0 = me->p.power[0];
                            temp_v1_2 = me->p.hp[0];
                            if (temp_v1_2 < temp_a0) {
                                var_a2 -= temp_a0 - temp_v1_2;
                            }
                            goto block_52;
                        }
                        return var_v0;
                    }
block_52:
                    if (temp_s0_2 == 9) {
                        if (me->p.power[1] < (opp->p.hp[0] + opp->star)) {
                            var_v0 = 1;
                            if (opp->p.id[0] == 4) {
                                return me->p.power[1] < (var_a2 + me->p.hp[1]);
                            }
                            return var_v0;
                        }
                        goto block_141;
                    }
                    if ((((s8) DW->turn != DW->maxTurn) | (temp_s2 == 0)) != 0) {
                        if (opp->p.id[0] == 8) {
                            var_v0 = 0;
                            if (me->star >= 2) {
                                goto block_60;
                            }
                            return var_v0;
                        }
block_60:
                        if ((opp->p.id[0] != 3) || (var_v0 = 0, ((opp->p.up[0] < me->star) != 0))) {
                            if (opp->p.id[0] == 0xA) {
                                return opp->p.power[0] < (me->p.hp[0] + me->star);
                            }
                            var_v0 = 0;
                            if ((me->p.hp[1] + me->star) >= opp->p.power[0]) {
                                return 1;
                            }
                            return var_v0;
                        }
                        return var_v0;
                    }
                    goto block_141;
                }
                goto block_141;
            }
            return var_v0;
        }
        var_v0 = 1;
        if (me->p.power[0] != 0) {
            var_v0 = 1;
            if (opp->cidx >= 6) {
                var_v1_3 = 0;
                if (DuelSalary(temp_s2) != 0) {
                    var_v1_3 = (s16) DP(temp_s2)->coin / DuelSalary(temp_s2);
                }
                var_v0 = 1;
                if ((var_v1_3 >= 3) & (temp_s0_2 < 6)) {
                    var_v0 = 0;
                    if (DuelRand(100) >= 0x32) {
                        return 1;
                    }
                }
                return var_v0;
            }
        }
        return var_v0;
    }
    var_v0 = 1;
    if (temp_s0_2 >= 6) {
        var_v0 = 1;
        if (me->p.power[0] != 0) {
            if (opp->cidx == AH_LOOK(0x801167E7, temp_s0_2)) {
                var_v0 = 0;
                if (opp->p.id[1] == 4) {
                    var_v0_2 = me->p.power[0];
                    var_v1 = me->star + me->p.hp[0];
                    goto block_138;
                }
                return var_v0;
            }
            if (opp->cidx < (s32) AH_LOOK(0x801167E7, temp_s0_2)) {
                if (me->p.id[0] == 8) {
                    var_v0 = 0;
                    if (opp->star >= 2) {
                        goto block_18;
                    }
                    return var_v0;
                }
block_18:
                if ((me->p.id[0] != 3) || (var_v0 = 0, ((me->p.up[0] < opp->star) != 0))) {
                    if (me->p.id[0] == 0xA) {
                        var_v0_5 = opp->p.hp[0];
                    } else {
                        var_v0_5 = opp->p.hp[1];
                    }
                    if (me->p.power[0] < (var_v0_5 + opp->star)) {
                        if ((opp->p.id[1] != 4) || (var_v0 = 1, ((me->p.power[0] < (me->star + me->p.hp[0])) != 0))) {
                            if ((((s8) DW->turn != DW->maxTurn) | (temp_s2 == 0)) != 0) {
                                if (opp->p.id[0] == 8) {
                                    var_v0 = 1;
                                    if (me->star >= 2) {
                                        goto block_30;
                                    }
                                    return var_v0;
                                }
block_30:
                                if ((opp->p.id[0] != 3) || (var_v0 = 1, ((opp->p.up[0] < me->star) != 0))) {
                                    if (opp->p.id[0] != 0xA) {
block_139:
                                        if ((me->p.hp[1] + me->star) >= opp->p.power[0]) {
                                            goto block_140;
                                        }
                                        goto block_141;
                                    }
block_137:
                                    var_v1 = me->p.hp[0] + me->star;
                                    var_v0_2 = opp->p.power[0];
block_138:
                                    return var_v0_2 >= var_v1;
                                }
                                return var_v0;
                            }
block_140:
                            return me->p.id[1] != 4;
                        }
                        return var_v0;
                    }
block_127:
                    return 0;
                }
                return var_v0;
            }
block_141:
            var_v0 = 1;
            return var_v0;
        }
    }
    return var_v0;
}

s32 ah_801154DC(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s16 temp_s2;
    s32 var_v0;
    s32 var_v1;
    s32 var_v1_2;
    s8 temp_a0;
    s8 temp_v1;
    s8 temp_v1_2;
    s8 var_a3;
    s8 var_v0_2;
    s8 var_v0_3;
    s8 var_v0_4;

    temp_s2 = DCUR();
    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_v1 = opp->clink;
    if (temp_v1 != 1) {
        if (temp_v1 >= 2) {
            if (temp_v1 != 2) {
                if (temp_v1 != 3) {
                    return 0;
                }
                if (duelWalkNum < 6) {
                    if (opp->cidx != AH_LOOK(0x80116800, duelWalkNum)) {
                        if ((duelWalkNum >= 6) || (opp->cidx < (s32) AH_LOOK(0x80116800, duelWalkNum))) {
                            goto block_56;
                        }
                        if (opp->p.power[0] != 0) {
                            var_v0 = 0;
                            if (duelWalkNum == 2) {
                                var_v0 = 0;
                                if (me->p.up[0] != duelWalkNum) {
                                    var_v1_2 = 0;
                                    if (DuelSalary(temp_s2) != 0) {
                                        var_v1_2 = (s16) DP(temp_s2)->coin / (s32) (DuelSalary(temp_s2) * 2);
                                    }
                                    var_v0 = 0;
                                    if (var_v1_2 >= 3) {
                                        return me->p.power[0] != 0;
                                    }
                                    return var_v0;
                                }
                            }
                            return var_v0;
                        }
                        goto block_87;
                    }
                    var_v0 = 0;
                    if (opp->p.id[1] == 4) {
                        var_v0_2 = me->p.power[0];
                        var_v1 = me->star + me->p.hp[0];
                        goto block_75;
                    }
                    return var_v0;
                }
block_56:
                if (me->p.id[0] == 8) {
                    var_v0 = 0;
                    if (opp->star >= 2) {
                        goto block_59;
                    }
                    return var_v0;
                }
block_59:
                if ((me->p.id[0] != 3) || (var_v0 = 0, ((me->p.up[0] < opp->star) != 0))) {
                    if (me->p.id[0] == 0xA) {
                        var_v0_3 = opp->p.hp[0];
                    } else {
                        var_v0_3 = opp->p.hp[1];
                    }
                    if (me->p.power[0] < (var_v0_3 + opp->star)) {
                        if ((opp->p.id[1] != 4) || (var_v0 = 1, ((me->p.power[0] < (me->star + me->p.hp[0])) != 0))) {
                            if ((((s8) DW->turn != DW->maxTurn) | (temp_s2 == 0)) != 0) {
                                if (opp->p.id[0] == 8) {
                                    var_v0 = 1;
                                    if (me->star >= 2) {
                                        goto block_71;
                                    }
                                    return var_v0;
                                }
block_71:
                                if ((opp->p.id[0] != 3) || (var_v0 = 1, ((opp->p.up[0] < me->star) != 0))) {
                                    if (opp->p.id[0] == 0xA) {
                                        var_v1 = me->p.hp[0] + me->star;
                                        var_v0_2 = opp->p.power[0];
block_75:
                                        return var_v0_2 >= var_v1;
                                    }
                                    var_v0 = 1;
                                    if ((me->p.hp[1] + me->star) >= opp->p.power[0]) {
                                        goto block_77;
                                    }
                                    return var_v0;
                                }
                                return var_v0;
                            }
block_77:
                            var_v0 = 0;
                            if (me->p.power[0] == 0) {
                                var_v0 = 0;
                                if (me->p.id[1] != 4) {
                                    goto block_79;
                                }
                            }
                            return var_v0;
                        }
                        return var_v0;
                    }
                    goto block_87;
                }
                return var_v0;
            }
            goto block_87;
        }
        if (temp_v1 != 0) {
            return 0;
        }
        if (opp->cidx == AH_LOOK(0x801167E0, duelWalkNum)) {
            var_v0 = 1;
            if (opp->p.id[1] == 4) {
                return me->p.power[0] < (me->star + me->p.hp[0]);
            }
            return var_v0;
        }
        if (opp->cidx < (s32) AH_LOOK(0x801167E0, duelWalkNum)) {
            var_a3 = me->star;
            if (me->p.id[0] == 8) {
                var_v0 = 1;
                if (opp->star >= 2) {
                    goto block_16;
                }
                return var_v0;
            }
block_16:
            if ((me->p.id[0] != 3) || (var_v0 = 1, ((me->p.up[0] < opp->star) != 0))) {
                if (me->p.id[0] == 0xA) {
                    var_v0_4 = opp->p.hp[0];
                } else {
                    var_v0_4 = opp->p.hp[1];
                }
                if (me->p.power[0] < (var_v0_4 + opp->star)) {
                    if (opp->p.id[1] == 4) {
                        var_v0 = 0;
                        if (me->p.power[0] < (me->star + me->p.hp[0])) {
                            temp_a0 = me->p.power[0];
                            temp_v1_2 = me->p.hp[0];
                            if (temp_v1_2 < temp_a0) {
                                var_a3 -= temp_a0 - temp_v1_2;
                            }
                            goto block_27;
                        }
                        return var_v0;
                    }
block_27:
                    if (duelWalkNum == 9) {
                        if (me->p.power[1] < (opp->p.hp[0] + opp->star)) {
                            var_v0 = 1;
                            if (opp->p.id[0] == 4) {
                                return me->p.power[1] < (var_a3 + me->p.hp[1]);
                            }
                            return var_v0;
                        }
                        goto block_79;
                    }
                    if ((((s8) DW->turn != DW->maxTurn) | (temp_s2 == 0)) != 0) {
                        if (opp->p.id[0] == 8) {
                            var_v0 = 0;
                            if (me->star >= 2) {
                                goto block_35;
                            }
                            return var_v0;
                        }
block_35:
                        if ((opp->p.id[0] != 3) || (var_v0 = 0, ((opp->p.up[0] < me->star) != 0))) {
                            if (opp->p.id[0] == 0xA) {
                                return opp->p.power[0] < (me->p.hp[0] + me->star);
                            }
                            var_v0 = 0;
                            if ((me->p.hp[1] + me->star) >= opp->p.power[0]) {
                                goto block_40;
                            }
                            return var_v0;
                        }
                        return var_v0;
                    }
block_40:
                    var_v0 = 1;
                    if (me->p.power[0] == 0) {
                        var_v0 = 1;
                        if (me->p.id[1] != 4) {
                            return 0;
                        }
                    }
                    return var_v0;
                }
block_79:
                return 1;
            }
            return var_v0;
        }
        if (duelWalkNum != 4) {
            return duelWalkNum >= 6;
        }
        return DuelRand(100) < 0x32;
    }
block_87:
    var_v0 = 0;
    return var_v0;
}

/* 0x8011764E.. : chain positions the walk reaches, by moves left */
static const s8 psLook[42] = {
    0, 0, 0, 0, 0, 0, -1, 0, 1, 2, 4, 5, 0, 0, -1, 7,
    8, 9, 10, 11, 12, 13, -1, 15, 16, 17, 19, 20, 0, 0, -1, 22,
    23, 24, 26, 27, 28, 0, 5, 0, 0, 0
};
#define PS_LOOK(tab, i) psLook[(tab) - 0x8011764E + (i)]

s32 ps_80113AE0(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s16 temp_s2;
    s32 var_v0;
    s32 var_v1;
    s8 temp_a0;
    s8 temp_v1_3;
    s8 var_a3;
    s8 var_v0_2;
    s8 var_v0_3;
    u8 temp_v1;
    u8 temp_v1_2;

    temp_s2 = DCUR();
    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    if ((u8) opp->cidx < 6U) {
        var_v0 = 1;
        if (opp->p.power[0] != 0) {
            return ((me->star == 1) & (duelWalkNum < 3)) == 0;
        }
        return var_v0;
    }
    temp_v1 = (u8) opp->cidx;
    if ((u32) (temp_v1 - 7) < 7U) {
        if (duelWalkNum < 8) {
            temp_v1_2 = PS_LOOK(0x8011765C, duelWalkNum);
            if ((s8) temp_v1 != temp_v1_2) {
                if ((duelWalkNum >= 8) || (opp->cidx < (s32) temp_v1_2)) {
                    goto block_8;
                }
                if (opp->p.power[0] != 0) {
                    if (duelWalkNum != 1) {
                        return 1;
                    }
                    goto block_74;
                }
                goto block_72;
            }
            goto block_34;
        }
block_8:
        if (me->p.id[0] == 8) {
            var_v0 = 1;
            if (opp->star >= 2) {
                goto block_11;
            }
            return var_v0;
        }
block_11:
        if ((me->p.id[0] != 3) || (var_v0 = 1, ((me->p.up[0] < opp->star) != 0))) {
            if (me->p.id[0] == 0xA) {
                var_v0_2 = opp->p.hp[0];
            } else {
                var_v0_2 = opp->p.hp[1];
            }
            if (me->p.power[0] < (var_v0_2 + opp->star)) {
                if ((opp->p.id[1] != 4) || (var_v0 = 0, ((me->p.power[0] < (me->star + me->p.hp[0])) != 0))) {
                    if ((((s8) DW->turn != DW->maxTurn) | (temp_s2 == 0)) != 0) {
                        if (opp->p.id[0] == 8) {
                            var_v0 = 0;
                            if (me->star >= 2) {
                                goto block_23;
                            }
                            return var_v0;
                        }
block_23:
                        if ((opp->p.id[0] != 3) || (var_v0 = 0, ((opp->p.up[0] < me->star) != 0))) {
                            if (opp->p.id[0] != 0xA) {
                                var_v0 = 0;
                                if ((me->p.hp[1] + me->star) >= opp->p.power[0]) {
                                    goto block_64;
                                }
                                return var_v0;
                            }
                            goto block_62;
                        }
                        return var_v0;
                    }
                    goto block_64;
                }
                return var_v0;
            }
            goto block_72;
        }
        return var_v0;
    }
    if ((u32) ((u8) opp->cidx - 0xF) < 6U) {
        var_v0 = 1;
        if (duelWalkNum >= 8) {
            if (opp->cidx == PS_LOOK(0x8011765D, duelWalkNum)) {
block_34:
                var_v0 = 1;
                if (opp->p.id[1] == 4) {
                    return me->p.power[0] < (me->star + me->p.hp[0]);
                }
                return var_v0;
            }
            if (opp->cidx < (s32) PS_LOOK(0x8011765D, duelWalkNum)) {
                var_a3 = me->star;
                if (me->p.id[0] == 8) {
                    var_v0 = 1;
                    if (opp->star >= 2) {
                        goto block_40;
                    }
                    return var_v0;
                }
block_40:
                if ((me->p.id[0] != 3) || (var_v0 = 1, ((me->p.up[0] < opp->star) != 0))) {
                    if (me->p.id[0] == 0xA) {
                        var_v0_3 = opp->p.hp[0];
                    } else {
                        var_v0_3 = opp->p.hp[1];
                    }
                    if (me->p.power[0] < (var_v0_3 + opp->star)) {
                        if (opp->p.id[1] == 4) {
                            var_v0 = 0;
                            if (me->p.power[0] < (me->star + me->p.hp[0])) {
                                temp_a0 = me->p.power[0];
                                temp_v1_3 = me->p.hp[0];
                                if (temp_v1_3 < temp_a0) {
                                    var_a3 -= temp_a0 - temp_v1_3;
                                }
                                goto block_51;
                            }
                            return var_v0;
                        }
block_51:
                        if (duelWalkNum == 0xA) {
                            if (me->p.power[1] < (opp->p.hp[0] + opp->star)) {
                                var_v0 = 1;
                                if (opp->p.id[0] == 4) {
                                    return me->p.power[1] < (var_a3 + me->p.hp[1]);
                                }
                                return var_v0;
                            }
                            goto block_72;
                        }
                        if ((((s8) DW->turn != DW->maxTurn) | (temp_s2 == 0)) != 0) {
                            if (opp->p.id[0] == 8) {
                                var_v0 = 0;
                                if (me->star >= 2) {
                                    goto block_59;
                                }
                                return var_v0;
                            }
block_59:
                            if ((opp->p.id[0] != 3) || (var_v0 = 0, ((opp->p.up[0] < me->star) != 0))) {
                                if (opp->p.id[0] == 0xA) {
block_62:
                                    return opp->p.power[0] < (me->p.hp[0] + me->star);
                                }
                                var_v0 = 0;
                                if ((me->p.hp[1] + me->star) >= opp->p.power[0]) {
                                    goto block_64;
                                }
                                return var_v0;
                            }
                            return var_v0;
                        }
block_64:
                        var_v0 = 1;
                        if (me->p.power[0] == 0) {
                            var_v0 = 1;
                            if ((me->p.id[1] != 4) && (me->p.power[0] == 0)) {
                                return opp->p.power[0] == 0;
                            }
                        }
                        return var_v0;
                    }
                    goto block_72;
                }
                return var_v0;
            }
            if (opp->p.power[0] != 0) {
                if (duelWalkNum != 1) {
                    return 1;
                }
                goto block_74;
            }
            goto block_72;
        }
        return var_v0;
    }
    if (me->p.power[0] == 0) {
block_72:
        return 1;
    }
    if (duelWalkNum == 1) {
block_74:
        return DuelRand(100) < 0x32;
    }
    var_v1 = 0;
    if (DuelSalary(temp_s2) != 0) {
        var_v1 = (s16) DP(temp_s2)->coin / DuelSalary(temp_s2);
    }
    var_v0 = var_v1 < 2;
    return var_v0;
}

s32 ps_80114030(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s16 temp_s2;
    s32 var_v0;
    s32 var_v1;
    s8 temp_a0;
    s8 temp_v1_3;
    s8 var_a3;
    s8 var_v0_2;
    s8 var_v0_3;
    u8 temp_v1;
    u8 temp_v1_2;

    temp_s2 = DCUR();
    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    var_v0 = 0;
    if ((u8) opp->cidx >= 6U) {
        temp_v1 = (u8) opp->cidx;
        if ((u32) (temp_v1 - 7) < 7U) {
            if (duelWalkNum < 8) {
                temp_v1_2 = PS_LOOK(0x8011765C, duelWalkNum);
                if ((s8) temp_v1 != temp_v1_2) {
                    if ((duelWalkNum >= 8) || (opp->cidx < (s32) temp_v1_2)) {
                        goto block_6;
                    }
                    goto block_64;
                }
                goto block_31;
            }
block_6:
            if (me->p.id[0] == 8) {
                var_v0 = 1;
                if (opp->star >= 2) {
                    goto block_9;
                }
                return var_v0;
            }
block_9:
            if ((me->p.id[0] != 3) || (var_v0 = 1, ((me->p.up[0] < opp->star) != 0))) {
                if (me->p.id[0] == 0xA) {
                    var_v0_2 = opp->p.hp[0];
                } else {
                    var_v0_2 = opp->p.hp[1];
                }
                if (me->p.power[0] < (var_v0_2 + opp->star)) {
                    if ((opp->p.id[1] != 4) || (var_v0 = 0, ((me->p.power[0] < (me->star + me->p.hp[0])) != 0))) {
                        if ((((s8) DW->turn != DW->maxTurn) | (temp_s2 == 0)) != 0) {
                            if (opp->p.id[0] == 8) {
                                var_v0 = 0;
                                if (me->star >= 2) {
                                    goto block_21;
                                }
                                return var_v0;
                            }
block_21:
                            if ((opp->p.id[0] != 3) || (var_v0 = 0, ((opp->p.up[0] < me->star) != 0))) {
                                if (opp->p.id[0] != 0xA) {
                                    var_v0 = 0;
                                    if ((me->p.hp[1] + me->star) >= opp->p.power[0]) {
                                        goto block_25;
                                    }
                                    return var_v0;
                                }
                                goto block_59;
                            }
                            return var_v0;
                        }
block_25:
                        var_v0 = 1;
                        if (me->p.power[0] == 0) {
                            var_v0 = 1;
                            if (me->p.id[1] != 4) {
                                return 0;
                            }
                        }
                        return var_v0;
                    }
                    return var_v0;
                }
                goto block_66;
            }
            return var_v0;
        }
        if ((u32) ((u8) opp->cidx - 0xF) < 6U) {
            var_v0 = 1;
            if (duelWalkNum >= 8) {
                if (opp->cidx == PS_LOOK(0x8011765D, duelWalkNum)) {
block_31:
                    var_v0 = 1;
                    if (opp->p.id[1] == 4) {
                        return me->p.power[0] < (me->star + me->p.hp[0]);
                    }
                    return var_v0;
                }
                if (opp->cidx < (s32) PS_LOOK(0x8011765D, duelWalkNum)) {
                    var_a3 = me->star;
                    if (me->p.id[0] == 8) {
                        var_v0 = 1;
                        if (opp->star >= 2) {
                            goto block_37;
                        }
                        return var_v0;
                    }
block_37:
                    if ((me->p.id[0] != 3) || (var_v0 = 1, ((me->p.up[0] < opp->star) != 0))) {
                        if (me->p.id[0] == 0xA) {
                            var_v0_3 = opp->p.hp[0];
                        } else {
                            var_v0_3 = opp->p.hp[1];
                        }
                        if (me->p.power[0] < (var_v0_3 + opp->star)) {
                            if (opp->p.id[1] == 4) {
                                var_v0 = 0;
                                if (me->p.power[0] < (me->star + me->p.hp[0])) {
                                    temp_a0 = me->p.power[0];
                                    temp_v1_3 = me->p.hp[0];
                                    if (temp_v1_3 < temp_a0) {
                                        var_a3 -= temp_a0 - temp_v1_3;
                                    }
                                    goto block_48;
                                }
                                return var_v0;
                            }
block_48:
                            if (duelWalkNum == 0xA) {
                                if (me->p.power[1] < (opp->p.hp[0] + opp->star)) {
                                    var_v0 = 1;
                                    if (opp->p.id[0] == 4) {
                                        return me->p.power[1] < (var_a3 + me->p.hp[1]);
                                    }
                                    return var_v0;
                                }
                                goto block_66;
                            }
                            if ((((s8) DW->turn != DW->maxTurn) | (temp_s2 == 0)) != 0) {
                                if (opp->p.id[0] == 8) {
                                    var_v0 = 0;
                                    if (me->star >= 2) {
                                        goto block_56;
                                    }
                                    return var_v0;
                                }
block_56:
                                if ((opp->p.id[0] != 3) || (var_v0 = 0, ((opp->p.up[0] < me->star) != 0))) {
                                    if (opp->p.id[0] == 0xA) {
block_59:
                                        return opp->p.power[0] < (me->p.hp[0] + me->star);
                                    }
                                    var_v0 = 0;
                                    if ((me->p.hp[1] + me->star) >= opp->p.power[0]) {
                                        goto block_61;
                                    }
                                    return var_v0;
                                }
                                return var_v0;
                            }
block_61:
                            var_v0 = 1;
                            if (me->p.power[0] == 0) {
                                var_v0 = 1;
                                if (me->p.id[1] != 4) {
                                    return 0;
                                }
                            }
                            return var_v0;
                        }
                        goto block_66;
                    }
                    return var_v0;
                }
block_64:
                if (opp->p.power[0] != 0) {
                    if (duelWalkNum != 1) {
block_66:
                        return 1;
                    }
                    goto block_70;
                }
                goto block_68;
            }
            return var_v0;
        }
        if (me->p.power[0] == 0) {
block_68:
            return 0;
        }
        if (duelWalkNum == 1) {
block_70:
            return DuelRand(100) < 0x32;
        }
        var_v1 = 0;
        if (DuelSalary(temp_s2) != 0) {
            var_v1 = (s16) DP(temp_s2)->coin / DuelSalary(temp_s2);
        }
        var_v0 = var_v1 >= 2;
        return var_v0;
    }
    return var_v0;
}

s32 ps_8011454C(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s16 temp_s2;
    s32 var_v0;
    s8 temp_a0;
    s8 temp_v1_2;
    s8 var_a3;
    s8 var_v0_2;
    u8 temp_v1;

    temp_s2 = DCUR();
    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    if ((u32) (opp->cidx - 7) < 7U) {
        var_v0 = 1;
        if (opp->p.power[0] != 0) {
            return ((me->star == 1) & (duelWalkNum < 3)) == 0;
        }
        return var_v0;
    }
    temp_v1 = (u8) opp->cidx;
    if ((u32) (temp_v1 - 0xF) < 6U) {
        if (duelWalkNum < 6) {
            if ((s8) temp_v1 != PS_LOOK(0x80117664, duelWalkNum)) {
                if ((duelWalkNum >= 6) || (var_v0 = 1, ((opp->cidx < (s32) PS_LOOK(0x80117664, duelWalkNum)) != 0))) {
                    goto block_12;
                }
                return var_v0;
            }
            var_v0 = 1;
            if (opp->p.id[1] == 4) {
                return me->p.power[0] < (me->star + me->p.hp[0]);
            }
            return var_v0;
        }
block_12:
        var_a3 = me->star;
        if (me->p.id[0] == 8) {
            var_v0 = 1;
            if (opp->star >= 2) {
                goto block_15;
            }
            return var_v0;
        }
block_15:
        if ((me->p.id[0] != 3) || (var_v0 = 1, ((me->p.up[0] < opp->star) != 0))) {
            if (me->p.id[0] == 0xA) {
                var_v0_2 = opp->p.hp[0];
            } else {
                var_v0_2 = opp->p.hp[1];
            }
            if (me->p.power[0] < (var_v0_2 + opp->star)) {
                if (opp->p.id[1] == 4) {
                    var_v0 = 0;
                    if (me->p.power[0] < (me->star + me->p.hp[0])) {
                        temp_a0 = me->p.power[0];
                        temp_v1_2 = me->p.hp[0];
                        if (temp_v1_2 < temp_a0) {
                            var_a3 -= temp_a0 - temp_v1_2;
                        }
                        goto block_26;
                    }
                    return var_v0;
                }
block_26:
                if (duelWalkNum == 3) {
                    var_v0 = 1;
                    if ((me->p.power[1] < (opp->p.hp[0] + opp->star)) && (opp->p.id[0] == 4)) {
                        return me->p.power[1] < (var_a3 + me->p.hp[1]);
                    }
                    return var_v0;
                }
                if ((((s8) DW->turn != DW->maxTurn) | (temp_s2 == 0)) != 0) {
                    if (opp->p.id[0] == 8) {
                        var_v0 = 0;
                        if (me->star >= 2) {
                            goto block_34;
                        }
                        return var_v0;
                    }
block_34:
                    if ((opp->p.id[0] != 3) || (var_v0 = 0, ((opp->p.up[0] < me->star) != 0))) {
                        if (opp->p.id[0] == 0xA) {
                            return opp->p.power[0] < (me->p.hp[0] + me->star);
                        }
                        var_v0 = 0;
                        if ((me->p.hp[1] + me->star) >= opp->p.power[0]) {
                            goto block_39;
                        }
                        return var_v0;
                    }
                    return var_v0;
                }
block_39:
                var_v0 = 1;
                if (me->p.power[0] == 0) {
                    var_v0 = 1;
                    if ((me->p.id[1] != 4) && (me->p.power[0] == 0)) {
                        return opp->p.power[0] == 0;
                    }
                }
                return var_v0;
            }
            goto block_43;
        }
        return var_v0;
    }
block_43:
    var_v0 = 1;
    return var_v0;
}

s32 ps_8011485C(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s16 temp_s2;
    s32 var_v0;
    s32 var_v1;
    s32 var_v1_2;
    s8 temp_a0;
    s8 temp_a0_2;
    s8 temp_v1_3;
    s8 temp_v1_4;
    s8 var_a3;
    s8 var_v0_2;
    s8 var_v0_3;
    u8 temp_v1;
    u8 temp_v1_2;

    temp_s2 = DCUR();
    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    var_v0 = 0;
    if ((u32) (opp->cidx - 7) >= 7U) {
        temp_v1 = (u8) opp->cidx;
        if ((u32) (temp_v1 - 0xF) < 6U) {
            if (duelWalkNum < 6) {
                temp_v1_2 = PS_LOOK(0x80117664, duelWalkNum);
                if ((s8) temp_v1 != temp_v1_2) {
                    if ((duelWalkNum >= 6) || (opp->cidx < (s32) temp_v1_2)) {
                        goto block_6;
                    }
                    goto block_68;
                }
                goto block_35;
            }
block_6:
            var_a3 = me->star;
            if (me->p.id[0] == 8) {
                var_v0 = 1;
                if (opp->star >= 2) {
                    goto block_9;
                }
                return var_v0;
            }
block_9:
            if ((me->p.id[0] != 3) || (var_v0 = 1, ((me->p.up[0] < opp->star) != 0))) {
                if (me->p.id[0] == 0xA) {
                    var_v0_2 = opp->p.hp[0];
                } else {
                    var_v0_2 = opp->p.hp[1];
                }
                if (me->p.power[0] < (var_v0_2 + opp->star)) {
                    if (opp->p.id[1] == 4) {
                        var_v0 = 0;
                        if (me->p.power[0] < (me->star + me->p.hp[0])) {
                            temp_a0 = me->p.power[0];
                            temp_v1_3 = me->p.hp[0];
                            if (temp_v1_3 < temp_a0) {
                                var_a3 -= temp_a0 - temp_v1_3;
                            }
                            goto block_20;
                        }
                        return var_v0;
                    }
block_20:
                    if (duelWalkNum != 3) {
                        if ((((s8) DW->turn != DW->maxTurn) | (temp_s2 == 0)) != 0) {
                            if (opp->p.id[0] == 8) {
                                var_v0 = 0;
                                if (me->star >= 2) {
                                    goto block_25;
                                }
                                return var_v0;
                            }
block_25:
                            if ((opp->p.id[0] != 3) || (var_v0 = 0, ((opp->p.up[0] < me->star) != 0))) {
                                if (opp->p.id[0] != 0xA) {
                                    var_v0 = 0;
                                    if ((me->p.hp[1] + me->star) >= opp->p.power[0]) {
                                        goto block_29;
                                    }
                                    return var_v0;
                                }
                                goto block_63;
                            }
                            return var_v0;
                        }
block_29:
                        var_v0 = 1;
                        if (me->p.power[0] == 0) {
                            var_v0 = 1;
                            if (me->p.id[1] != 4) {
                                return 0;
                            }
                        }
                        return var_v0;
                    }
                    goto block_53;
                }
                goto block_67;
            }
            return var_v0;
        }
        if ((u32) ((u8) opp->cidx - 0x16) < 7U) {
            var_v0 = 1;
            if (duelWalkNum >= 6) {
                if (opp->cidx == PS_LOOK(0x80117667, duelWalkNum)) {
block_35:
                    var_v0 = 1;
                    if (opp->p.id[1] == 4) {
                        return me->p.power[0] < (me->star + me->p.hp[0]);
                    }
                    return var_v0;
                }
                if (opp->cidx < (s32) PS_LOOK(0x80117667, duelWalkNum)) {
                    var_a3 = me->star;
                    if (me->p.id[0] == 8) {
                        var_v0 = 1;
                        if (opp->star >= 2) {
                            goto block_41;
                        }
                        return var_v0;
                    }
block_41:
                    if ((me->p.id[0] != 3) || (var_v0 = 1, ((me->p.up[0] < opp->star) != 0))) {
                        if (me->p.id[0] == 0xA) {
                            var_v0_3 = opp->p.hp[0];
                        } else {
                            var_v0_3 = opp->p.hp[1];
                        }
                        if (me->p.power[0] < (var_v0_3 + opp->star)) {
                            var_v1 = duelWalkNum ^ 7;
                            if (opp->p.id[1] == 4) {
                                var_v0 = 0;
                                if (me->p.power[0] < (me->star + me->p.hp[0])) {
                                    temp_a0_2 = me->p.power[0];
                                    temp_v1_4 = me->p.hp[0];
                                    if (temp_v1_4 < temp_a0_2) {
                                        var_a3 -= temp_a0_2 - temp_v1_4;
                                    }
                                    var_v1 = duelWalkNum ^ 7;
                                    goto block_52;
                                }
                                return var_v0;
                            }
block_52:
                            if (((var_v1 == 0) | (duelWalkNum == 9)) != 0) {
block_53:
                                if (me->p.power[1] < (opp->p.hp[0] + opp->star)) {
                                    var_v0 = 1;
                                    if (opp->p.id[0] == 4) {
                                        return me->p.power[1] < (var_a3 + me->p.hp[1]);
                                    }
                                    return var_v0;
                                }
                                goto block_67;
                            }
                            if ((((s8) DW->turn != DW->maxTurn) | (temp_s2 == 0)) != 0) {
                                if (opp->p.id[0] == 8) {
                                    var_v0 = 0;
                                    if (me->star >= 2) {
                                        goto block_60;
                                    }
                                    return var_v0;
                                }
block_60:
                                if ((opp->p.id[0] != 3) || (var_v0 = 0, ((opp->p.up[0] < me->star) != 0))) {
                                    if (opp->p.id[0] == 0xA) {
block_63:
                                        return opp->p.power[0] < (me->p.hp[0] + me->star);
                                    }
                                    var_v0 = 0;
                                    if ((me->p.hp[1] + me->star) >= opp->p.power[0]) {
                                        goto block_65;
                                    }
                                    return var_v0;
                                }
                                return var_v0;
                            }
block_65:
                            var_v0 = 1;
                            if (me->p.power[0] == 0) {
                                var_v0 = 0;
                                if (me->p.id[1] == 4) {
                                    goto block_67;
                                }
                            }
                            return var_v0;
                        }
block_67:
                        return 1;
                    }
                    return var_v0;
                }
block_68:
                return opp->p.power[0] != 0;
            }
            return var_v0;
        }
        var_v0 = 0;
        if (me->p.power[0] != 0) {
            var_v1_2 = 0;
            if (DuelSalary(temp_s2) != 0) {
                var_v1_2 = (s16) DP(temp_s2)->coin / DuelSalary(temp_s2);
            }
            var_v0 = var_v1_2 >= 2;
        }
        return var_v0;
    }
    return var_v0;
}

s32 ps_80114D80(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s16 temp_s2;
    s32 var_v0;
    s32 var_v1;
    s32 var_v1_2;
    s8 temp_a0;
    s8 temp_v1_3;
    s8 var_a3;
    s8 var_v0_2;
    s8 var_v0_3;
    u8 temp_v1;
    u8 temp_v1_2;

    temp_s2 = DCUR();
    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    if ((u32) (opp->cidx - 0xF) < 6U) {
        var_v0 = 1;
        if (opp->p.power[0] != 0) {
            return ((me->star == 1) & (duelWalkNum < 3)) == 0;
        }
        return var_v0;
    }
    temp_v1 = (u8) opp->cidx;
    if ((u32) (temp_v1 - 0x16) < 7U) {
        if (duelWalkNum < 7) {
            temp_v1_2 = PS_LOOK(0x8011766C, duelWalkNum);
            if ((s8) temp_v1 != temp_v1_2) {
                if ((duelWalkNum >= 7) || (opp->cidx < (s32) temp_v1_2)) {
                    goto block_8;
                }
                if (opp->p.power[0] != 0) {
                    if (duelWalkNum != 1) {
                        return 1;
                    }
                    goto block_74;
                }
                goto block_72;
            }
            goto block_41;
        }
block_8:
        var_a3 = me->star;
        if (me->p.id[0] == 8) {
            var_v0 = 1;
            if (opp->star >= 2) {
                goto block_11;
            }
            return var_v0;
        }
block_11:
        if ((me->p.id[0] != 3) || (var_v0 = 1, ((me->p.up[0] < opp->star) != 0))) {
            if (me->p.id[0] == 0xA) {
                var_v0_2 = opp->p.hp[0];
            } else {
                var_v0_2 = opp->p.hp[1];
            }
            if (me->p.power[0] < (var_v0_2 + opp->star)) {
                var_v1 = duelWalkNum ^ 2;
                if (opp->p.id[1] == 4) {
                    var_v0 = 0;
                    if (me->p.power[0] < (me->star + me->p.hp[0])) {
                        temp_a0 = me->p.power[0];
                        temp_v1_3 = me->p.hp[0];
                        if (temp_v1_3 < temp_a0) {
                            var_a3 -= temp_a0 - temp_v1_3;
                        }
                        var_v1 = duelWalkNum ^ 2;
                        goto block_22;
                    }
                    return var_v0;
                }
block_22:
                if (((var_v1 == 0) | (duelWalkNum == 4)) != 0) {
                    if (me->p.power[1] < (opp->p.hp[0] + opp->star)) {
                        var_v0 = 1;
                        if (opp->p.id[0] == 4) {
                            return me->p.power[1] < (var_a3 + me->p.hp[1]);
                        }
                        return var_v0;
                    }
                    goto block_72;
                }
                if ((((s8) DW->turn != DW->maxTurn) | (temp_s2 == 0)) != 0) {
                    if (opp->p.id[0] == 8) {
                        var_v0 = 0;
                        if (me->star >= 2) {
                            goto block_30;
                        }
                        return var_v0;
                    }
block_30:
                    if ((opp->p.id[0] != 3) || (var_v0 = 0, ((opp->p.up[0] < me->star) != 0))) {
                        if (opp->p.id[0] != 0xA) {
                            var_v0 = 0;
                            if ((me->p.hp[1] + me->star) >= opp->p.power[0]) {
                                goto block_64;
                            }
                            return var_v0;
                        }
                        goto block_62;
                    }
                    return var_v0;
                }
                goto block_64;
            }
            goto block_72;
        }
        return var_v0;
    }
    if ((u8) opp->cidx < 6U) {
        var_v0 = 1;
        if (duelWalkNum >= 7) {
            if (opp->cidx == PS_LOOK(0x8011764E, duelWalkNum)) {
block_41:
                var_v0 = 1;
                if (opp->p.id[1] == 4) {
                    return me->p.power[0] < (me->star + me->p.hp[0]);
                }
                return var_v0;
            }
            if (opp->cidx < (s32) PS_LOOK(0x8011764E, duelWalkNum)) {
                if (me->p.id[0] == 8) {
                    var_v0 = 1;
                    if (opp->star >= 2) {
                        goto block_47;
                    }
                    return var_v0;
                }
block_47:
                if ((me->p.id[0] != 3) || (var_v0 = 1, ((me->p.up[0] < opp->star) != 0))) {
                    if (me->p.id[0] == 0xA) {
                        var_v0_3 = opp->p.hp[0];
                    } else {
                        var_v0_3 = opp->p.hp[1];
                    }
                    if (me->p.power[0] < (var_v0_3 + opp->star)) {
                        if ((opp->p.id[1] != 4) || (var_v0 = 0, ((me->p.power[0] < (me->star + me->p.hp[0])) != 0))) {
                            if ((((s8) DW->turn != DW->maxTurn) | (temp_s2 == 0)) != 0) {
                                if (opp->p.id[0] == 8) {
                                    var_v0 = 0;
                                    if (me->star >= 2) {
                                        goto block_59;
                                    }
                                    return var_v0;
                                }
block_59:
                                if ((opp->p.id[0] != 3) || (var_v0 = 0, ((opp->p.up[0] < me->star) != 0))) {
                                    if (opp->p.id[0] == 0xA) {
block_62:
                                        return opp->p.power[0] < (me->p.hp[0] + me->star);
                                    }
                                    var_v0 = 0;
                                    if ((me->p.hp[1] + me->star) >= opp->p.power[0]) {
                                        goto block_64;
                                    }
                                    return var_v0;
                                }
                                return var_v0;
                            }
block_64:
                            var_v0 = 1;
                            if (me->p.power[0] == 0) {
                                var_v0 = 1;
                                if ((me->p.id[1] != 4) && (me->p.power[0] == 0)) {
                                    return opp->p.power[0] == 0;
                                }
                            }
                            return var_v0;
                        }
                        return var_v0;
                    }
                    goto block_72;
                }
                return var_v0;
            }
            if (opp->p.power[0] != 0) {
                if (duelWalkNum != 1) {
                    return 1;
                }
                goto block_74;
            }
            goto block_72;
        }
        return var_v0;
    }
    if (me->p.power[0] == 0) {
block_72:
        return 1;
    }
    if (duelWalkNum == 1) {
block_74:
        return DuelRand(100) < 0x32;
    }
    var_v1_2 = 0;
    if (DuelSalary(temp_s2) != 0) {
        var_v1_2 = (s16) DP(temp_s2)->coin / DuelSalary(temp_s2);
    }
    var_v0 = var_v1_2 < 2;
    return var_v0;
}

s32 ps_801152E0(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s16 temp_s2;
    s32 var_v0;
    s32 var_v1;
    s32 var_v1_2;
    s8 temp_a0;
    s8 temp_v1_3;
    s8 var_a3;
    s8 var_v0_2;
    s8 var_v0_3;
    u8 temp_v1;
    u8 temp_v1_2;

    temp_s2 = DCUR();
    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    var_v0 = 0;
    if ((u32) (opp->cidx - 0xF) >= 6U) {
        temp_v1 = (u8) opp->cidx;
        if ((u32) (temp_v1 - 0x16) < 7U) {
            if (duelWalkNum < 7) {
                temp_v1_2 = PS_LOOK(0x8011766C, duelWalkNum);
                if ((s8) temp_v1 != temp_v1_2) {
                    if ((duelWalkNum >= 7) || (opp->cidx < (s32) temp_v1_2)) {
                        goto block_6;
                    }
                    goto block_64;
                }
                goto block_38;
            }
block_6:
            var_a3 = me->star;
            if (me->p.id[0] == 8) {
                var_v0 = 1;
                if (opp->star >= 2) {
                    goto block_9;
                }
                return var_v0;
            }
block_9:
            if ((me->p.id[0] != 3) || (var_v0 = 1, ((me->p.up[0] < opp->star) != 0))) {
                if (me->p.id[0] == 0xA) {
                    var_v0_2 = opp->p.hp[0];
                } else {
                    var_v0_2 = opp->p.hp[1];
                }
                if (me->p.power[0] < (var_v0_2 + opp->star)) {
                    var_v1 = duelWalkNum ^ 2;
                    if (opp->p.id[1] == 4) {
                        var_v0 = 0;
                        if (me->p.power[0] < (me->star + me->p.hp[0])) {
                            temp_a0 = me->p.power[0];
                            temp_v1_3 = me->p.hp[0];
                            if (temp_v1_3 < temp_a0) {
                                var_a3 -= temp_a0 - temp_v1_3;
                            }
                            var_v1 = duelWalkNum ^ 2;
                            goto block_20;
                        }
                        return var_v0;
                    }
block_20:
                    if (((var_v1 == 0) | (duelWalkNum == 4)) != 0) {
                        if (me->p.power[1] < (opp->p.hp[0] + opp->star)) {
                            var_v0 = 1;
                            if (opp->p.id[0] == 4) {
                                return me->p.power[1] < (var_a3 + me->p.hp[1]);
                            }
                            return var_v0;
                        }
                        goto block_66;
                    }
                    if ((((s8) DW->turn != DW->maxTurn) | (temp_s2 == 0)) != 0) {
                        if (opp->p.id[0] == 8) {
                            var_v0 = 0;
                            if (me->star >= 2) {
                                goto block_28;
                            }
                            return var_v0;
                        }
block_28:
                        if ((opp->p.id[0] != 3) || (var_v0 = 0, ((opp->p.up[0] < me->star) != 0))) {
                            if (opp->p.id[0] != 0xA) {
                                var_v0 = 0;
                                if ((me->p.hp[1] + me->star) >= opp->p.power[0]) {
                                    goto block_32;
                                }
                                return var_v0;
                            }
                            goto block_59;
                        }
                        return var_v0;
                    }
block_32:
                    var_v0 = 1;
                    if (me->p.power[0] == 0) {
                        var_v0 = 1;
                        if (me->p.id[1] != 4) {
                            return 0;
                        }
                    }
                    return var_v0;
                }
                goto block_66;
            }
            return var_v0;
        }
        if ((u8) opp->cidx < 6U) {
            var_v0 = 1;
            if (duelWalkNum >= 7) {
                if (opp->cidx == PS_LOOK(0x8011764E, duelWalkNum)) {
block_38:
                    var_v0 = 1;
                    if (opp->p.id[1] == 4) {
                        return me->p.power[0] < (me->star + me->p.hp[0]);
                    }
                    return var_v0;
                }
                if (opp->cidx < (s32) PS_LOOK(0x8011764E, duelWalkNum)) {
                    if (me->p.id[0] == 8) {
                        var_v0 = 1;
                        if (opp->star >= 2) {
                            goto block_44;
                        }
                        return var_v0;
                    }
block_44:
                    if ((me->p.id[0] != 3) || (var_v0 = 1, ((me->p.up[0] < opp->star) != 0))) {
                        if (me->p.id[0] == 0xA) {
                            var_v0_3 = opp->p.hp[0];
                        } else {
                            var_v0_3 = opp->p.hp[1];
                        }
                        if (me->p.power[0] < (var_v0_3 + opp->star)) {
                            if ((opp->p.id[1] != 4) || (var_v0 = 0, ((me->p.power[0] < (me->star + me->p.hp[0])) != 0))) {
                                if ((((s8) DW->turn != DW->maxTurn) | (temp_s2 == 0)) != 0) {
                                    if (opp->p.id[0] == 8) {
                                        var_v0 = 0;
                                        if (me->star >= 2) {
                                            goto block_56;
                                        }
                                        return var_v0;
                                    }
block_56:
                                    if ((opp->p.id[0] != 3) || (var_v0 = 0, ((opp->p.up[0] < me->star) != 0))) {
                                        if (opp->p.id[0] == 0xA) {
block_59:
                                            return opp->p.power[0] < (me->p.hp[0] + me->star);
                                        }
                                        var_v0 = 0;
                                        if ((me->p.hp[1] + me->star) >= opp->p.power[0]) {
                                            goto block_61;
                                        }
                                        return var_v0;
                                    }
                                    return var_v0;
                                }
block_61:
                                var_v0 = 1;
                                if (me->p.power[0] == 0) {
                                    var_v0 = 1;
                                    if (me->p.id[1] != 4) {
                                        return 0;
                                    }
                                }
                                return var_v0;
                            }
                            return var_v0;
                        }
                        goto block_66;
                    }
                    return var_v0;
                }
block_64:
                if (opp->p.power[0] != 0) {
                    if (duelWalkNum != 1) {
block_66:
                        return 1;
                    }
                    goto block_70;
                }
                goto block_68;
            }
            return var_v0;
        }
        if (me->p.power[0] == 0) {
block_68:
            return 0;
        }
        if (duelWalkNum == 1) {
block_70:
            return DuelRand(100) < 0x32;
        }
        var_v1_2 = 0;
        if (DuelSalary(temp_s2) != 0) {
            var_v1_2 = (s16) DP(temp_s2)->coin / DuelSalary(temp_s2);
        }
        var_v0 = var_v1_2 >= 2;
        return var_v0;
    }
    return var_v0;
}

s32 ps_8011580C(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s16 temp_s2;
    s32 var_v0;
    s8 temp_a0;
    s8 temp_v1_2;
    s8 var_a3;
    s8 var_v0_2;
    u8 temp_v1;

    temp_s2 = DCUR();
    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    if ((u32) (opp->cidx - 0x16) < 7U) {
        var_v0 = 1;
        if (opp->p.power[0] != 0) {
            return ((me->star == 1) & (duelWalkNum < 3)) == 0;
        }
        return var_v0;
    }
    temp_v1 = (u8) opp->cidx;
    if (temp_v1 < 6U) {
        if (duelWalkNum < 6) {
            if ((s8) temp_v1 != PS_LOOK(0x80117654, duelWalkNum)) {
                if ((duelWalkNum >= 6) || (var_v0 = 1, ((opp->cidx < (s32) PS_LOOK(0x80117654, duelWalkNum)) != 0))) {
                    goto block_12;
                }
                return var_v0;
            }
            var_v0 = 1;
            if (opp->p.id[1] == 4) {
                return me->p.power[0] < (me->star + me->p.hp[0]);
            }
            return var_v0;
        }
block_12:
        var_a3 = me->star;
        if (me->p.id[0] == 8) {
            var_v0 = 1;
            if (opp->star >= 2) {
                goto block_15;
            }
            return var_v0;
        }
block_15:
        if ((me->p.id[0] != 3) || (var_v0 = 1, ((me->p.up[0] < opp->star) != 0))) {
            if (me->p.id[0] == 0xA) {
                var_v0_2 = opp->p.hp[0];
            } else {
                var_v0_2 = opp->p.hp[1];
            }
            if (me->p.power[0] < (var_v0_2 + opp->star)) {
                if (opp->p.id[1] == 4) {
                    var_v0 = 0;
                    if (me->p.power[0] < (me->star + me->p.hp[0])) {
                        temp_a0 = me->p.power[0];
                        temp_v1_2 = me->p.hp[0];
                        if (temp_v1_2 < temp_a0) {
                            var_a3 -= temp_a0 - temp_v1_2;
                        }
                        goto block_26;
                    }
                    return var_v0;
                }
block_26:
                if (duelWalkNum == 5) {
                    var_v0 = 1;
                    if ((me->p.power[1] < (opp->p.hp[0] + opp->star)) && (opp->p.id[0] == 4)) {
                        return me->p.power[1] < (var_a3 + me->p.hp[1]);
                    }
                    return var_v0;
                }
                if ((((s8) DW->turn != DW->maxTurn) | (temp_s2 == 0)) != 0) {
                    if (opp->p.id[0] == 8) {
                        var_v0 = 0;
                        if (me->star >= 2) {
                            goto block_34;
                        }
                        return var_v0;
                    }
block_34:
                    if ((opp->p.id[0] != 3) || (var_v0 = 0, ((opp->p.up[0] < me->star) != 0))) {
                        if (opp->p.id[0] == 0xA) {
                            return opp->p.power[0] < (me->p.hp[0] + me->star);
                        }
                        var_v0 = 0;
                        if ((me->p.hp[1] + me->star) >= opp->p.power[0]) {
                            goto block_39;
                        }
                        return var_v0;
                    }
                    return var_v0;
                }
block_39:
                var_v0 = 1;
                if (me->p.power[0] == 0) {
                    var_v0 = 1;
                    if ((me->p.id[1] != 4) && (me->p.power[0] == 0)) {
                        return opp->p.power[0] == 0;
                    }
                }
                return var_v0;
            }
            goto block_43;
        }
        return var_v0;
    }
block_43:
    var_v0 = 1;
    return var_v0;
}

s32 ps_80115B18(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s16 temp_s2;
    s32 var_v0;
    s32 var_v1;
    s8 temp_a0;
    s8 temp_v1_3;
    s8 var_a3;
    s8 var_v0_2;
    s8 var_v0_3;
    u8 temp_v1;
    u8 temp_v1_2;

    temp_s2 = DCUR();
    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    var_v0 = 0;
    if ((u32) (opp->cidx - 0x16) >= 7U) {
        temp_v1 = (u8) opp->cidx;
        if (temp_v1 < 6U) {
            if (duelWalkNum < 6) {
                temp_v1_2 = PS_LOOK(0x80117654, duelWalkNum);
                if ((s8) temp_v1 != temp_v1_2) {
                    if ((duelWalkNum >= 6) || (opp->cidx < (s32) temp_v1_2)) {
                        goto block_6;
                    }
                    goto block_64;
                }
                goto block_38;
            }
block_6:
            var_a3 = me->star;
            if (me->p.id[0] == 8) {
                var_v0 = 1;
                if (opp->star >= 2) {
                    goto block_9;
                }
                return var_v0;
            }
block_9:
            if ((me->p.id[0] != 3) || (var_v0 = 1, ((me->p.up[0] < opp->star) != 0))) {
                if (me->p.id[0] == 0xA) {
                    var_v0_2 = opp->p.hp[0];
                } else {
                    var_v0_2 = opp->p.hp[1];
                }
                if (me->p.power[0] < (var_v0_2 + opp->star)) {
                    if (opp->p.id[1] == 4) {
                        var_v0 = 0;
                        if (me->p.power[0] < (me->star + me->p.hp[0])) {
                            temp_a0 = me->p.power[0];
                            temp_v1_3 = me->p.hp[0];
                            if (temp_v1_3 < temp_a0) {
                                var_a3 -= temp_a0 - temp_v1_3;
                            }
                            goto block_20;
                        }
                        return var_v0;
                    }
block_20:
                    if (duelWalkNum == 5) {
                        if (me->p.power[1] < (opp->p.hp[0] + opp->star)) {
                            var_v0 = 1;
                            if (opp->p.id[0] == 4) {
                                return me->p.power[1] < (var_a3 + me->p.hp[1]);
                            }
                            return var_v0;
                        }
                        goto block_63;
                    }
                    if ((((s8) DW->turn != DW->maxTurn) | (temp_s2 == 0)) != 0) {
                        if (opp->p.id[0] == 8) {
                            var_v0 = 0;
                            if (me->star >= 2) {
                                goto block_28;
                            }
                            return var_v0;
                        }
block_28:
                        if ((opp->p.id[0] != 3) || (var_v0 = 0, ((opp->p.up[0] < me->star) != 0))) {
                            if (opp->p.id[0] != 0xA) {
                                var_v0 = 0;
                                if ((me->p.hp[1] + me->star) >= opp->p.power[0]) {
                                    goto block_32;
                                }
                                return var_v0;
                            }
                            goto block_59;
                        }
                        return var_v0;
                    }
block_32:
                    var_v0 = 1;
                    if (me->p.power[0] == 0) {
                        var_v0 = 1;
                        if (me->p.id[1] != 4) {
                            return 0;
                        }
                    }
                    return var_v0;
                }
                goto block_63;
            }
            return var_v0;
        }
        if ((u32) ((u8) opp->cidx - 7) < 7U) {
            var_v0 = 1;
            if (duelWalkNum >= 6) {
                if (opp->cidx == PS_LOOK(0x80117657, duelWalkNum)) {
block_38:
                    var_v0 = 1;
                    if (opp->p.id[1] == 4) {
                        return me->p.power[0] < (me->star + me->p.hp[0]);
                    }
                    return var_v0;
                }
                if (opp->cidx < (s32) PS_LOOK(0x80117657, duelWalkNum)) {
                    if (me->p.id[0] == 8) {
                        var_v0 = 1;
                        if (opp->star >= 2) {
                            goto block_44;
                        }
                        return var_v0;
                    }
block_44:
                    if ((me->p.id[0] != 3) || (var_v0 = 1, ((me->p.up[0] < opp->star) != 0))) {
                        if (me->p.id[0] == 0xA) {
                            var_v0_3 = opp->p.hp[0];
                        } else {
                            var_v0_3 = opp->p.hp[1];
                        }
                        if (me->p.power[0] < (var_v0_3 + opp->star)) {
                            if ((opp->p.id[1] != 4) || (var_v0 = 0, ((me->p.power[0] < (me->star + me->p.hp[0])) != 0))) {
                                if ((((s8) DW->turn != DW->maxTurn) | (temp_s2 == 0)) != 0) {
                                    if (opp->p.id[0] == 8) {
                                        var_v0 = 0;
                                        if (me->star >= 2) {
                                            goto block_56;
                                        }
                                        return var_v0;
                                    }
block_56:
                                    if ((opp->p.id[0] != 3) || (var_v0 = 0, ((opp->p.up[0] < me->star) != 0))) {
                                        if (opp->p.id[0] == 0xA) {
block_59:
                                            return opp->p.power[0] < (me->p.hp[0] + me->star);
                                        }
                                        var_v0 = 0;
                                        if ((me->p.hp[1] + me->star) >= opp->p.power[0]) {
                                            goto block_61;
                                        }
                                        return var_v0;
                                    }
                                    return var_v0;
                                }
block_61:
                                var_v0 = 1;
                                if (me->p.power[0] == 0) {
                                    var_v0 = 0;
                                    if (me->p.id[1] == 4) {
                                        goto block_63;
                                    }
                                }
                                return var_v0;
                            }
                            return var_v0;
                        }
block_63:
                        return 1;
                    }
                    return var_v0;
                }
block_64:
                return opp->p.power[0] != 0;
            }
            return var_v0;
        }
        var_v0 = 0;
        if (me->p.power[0] != 0) {
            var_v1 = 0;
            if (DuelSalary(temp_s2) != 0) {
                var_v1 = (s16) DP(temp_s2)->coin / DuelSalary(temp_s2);
            }
            var_v0 = var_v1 >= 2;
        }
        return var_v0;
    }
    return var_v0;
}

/* 0x80119EC2.. : chain positions the walk reaches, by moves left */
static const s8 bhLook[106] = {
    0, 0, -1, 0, 1, 3, 4, 0, 0, 0, -1, 4, 3, 1, 0, 0,
    0, 0, -1, 0, 1, 2, 3, 4, 0, 0, -1, 4, 3, 2, 1, 0,
    0, 0, -1, 0, 1, 3, 4, 0, 0, 0, -1, 4, 3, 1, 0, 0,
    0, 0, -1, 0, 1, 3, 4, 0, 0, 0, -1, 4, 3, 1, 0, 0,
    0, 0, -1, 0, 1, 0, -1, 1, 0, 0, -1, 0, 1, 0, -1, 1,
    0, 0, -1, 0, 1, 0, -1, 1, 0, 0, -1, 0, 1, 0, -1, 1,
    0, 0, 5, 0, 0, 0, -128, 17, 61, 116
};
#define BH_LOOK(tab, i) bhLook[(tab) - 0x80119EC2 + (i)]

s32 bh_80113D74(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s8 temp_v1;

    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_v1 = opp->clink;
    if (temp_v1 != 1) {
        if (temp_v1 >= 2) {
            if (temp_v1 != 4) {
                goto block_28;
            }
            if (duelWalkNum < 3) {
                if (opp->cidx == BH_LOOK(0x80119F04, duelWalkNum)) {
                    return 0;
                }
                if ((duelWalkNum >= 3) || (opp->cidx < (s32) BH_LOOK(0x80119F04, duelWalkNum))) {
                    goto block_23;
                }
                goto block_27;
            }
block_23:
            if (opp->rev & 1) {
                return 0;
            }
            return me->p.power[0] == 0;
        }
        if (temp_v1 != 0) {
block_28:
            return DuelRand(2) != 0;
        }
block_27:
        return opp->rev & 1;
    }
    if (duelWalkNum < 6) {
        if (opp->cidx == BH_LOOK(0x80119ED4, duelWalkNum)) {
            return 1;
        }
        if ((duelWalkNum >= 6) || (opp->cidx < (s32) BH_LOOK(0x80119ED4, duelWalkNum))) {
            goto block_13;
        }
        return (opp->rev & 1) == 0;
    }
block_13:
    if (opp->rev & 1) {
        return 1;
    }
    return me->p.power[0] != 0;
}

s32 bh_80113F04(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s8 temp_v1;

    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_v1 = opp->clink;
    if (temp_v1 != 1) {
        if (temp_v1 >= 2) {
            if (temp_v1 != 4) {
                return 0;
            }
            if (duelWalkNum < 3) {
                if (opp->cidx != BH_LOOK(0x80119F04, duelWalkNum)) {
                    if ((duelWalkNum >= 3) || (opp->cidx < (s32) BH_LOOK(0x80119F04, duelWalkNum))) {
                        goto block_22;
                    }
                    goto block_24;
                }
                goto block_25;
            }
block_22:
            if (!(opp->rev & 1)) {
                return me->p.power[0] == 0;
            }
block_25:
            return 0;
        }
        if (temp_v1 != 0) {
            return 0;
        }
block_24:
        return opp->rev & 1;
    }
    if (duelWalkNum < 6) {
        if (opp->cidx == BH_LOOK(0x80119ED4, duelWalkNum)) {
            return 1;
        }
        if ((duelWalkNum >= 6) || (opp->cidx < (s32) BH_LOOK(0x80119ED4, duelWalkNum))) {
            goto block_13;
        }
        return (opp->rev & 1) == 0;
    }
block_13:
    if (opp->rev & 1) {
        return 1;
    }
    return me->p.power[0] != 0;
}

s32 bh_8011407C(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s8 temp_v1;

    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_v1 = opp->clink;
    if (temp_v1 != 1) {
        if ((temp_v1 < 2) && (temp_v1 == 0)) {
            if (duelWalkNum < 5) {
                if (opp->cidx == BH_LOOK(0x80119ECC, duelWalkNum)) {
                    return 1;
                }
                if ((duelWalkNum >= 5) || ((s32) BH_LOOK(0x80119ECC, duelWalkNum) < opp->cidx)) {
                    goto block_8;
                }
                return 0;
            }
block_8:
            if (!(opp->rev & 1)) {
                return 1;
            }
            return me->p.power[0] != 0;
        }
        return 0;
    }
    if (duelWalkNum < 6) {
        if (opp->cidx != BH_LOOK(0x80119ED4, duelWalkNum)) {
            if ((duelWalkNum >= 6) || (opp->cidx < (s32) BH_LOOK(0x80119ED4, duelWalkNum))) {
                goto block_16;
            }
            if (opp->rev & 1) {
                goto block_19;
            }
            goto block_20;
        }
block_20:
        return 0;
    }
block_16:
    if (opp->rev & 1) {
        return 0;
    }
block_19:
    return opp->p.power[0] != 0;
}

s32 bh_801141DC(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s32 var_v0;

    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    var_v0 = 1;
    if (opp->clink == 1) {
        if ((duelWalkNum < 6) && (opp->cidx != BH_LOOK(0x80119ED4, duelWalkNum)) && (duelWalkNum < 6)) {
            if (opp->cidx >= (s32) BH_LOOK(0x80119ED4, duelWalkNum)) {
                return 1;
            }
            goto block_7;
        }
block_7:
        var_v0 = me->p.power[0] == 0;
        return var_v0;
    }
    return var_v0;
}

s32 bh_80114294(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s8 temp_v1;

    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_v1 = opp->clink;
    if (temp_v1 != 1) {
        if (temp_v1 >= 2) {
            if (temp_v1 != 4) {
                return 0;
            }
            if (duelWalkNum < 3) {
                if (opp->cidx != BH_LOOK(0x80119F04, duelWalkNum)) {
                    if ((duelWalkNum >= 3) || (opp->cidx < (s32) BH_LOOK(0x80119F04, duelWalkNum))) {
                        goto block_21;
                    }
                    return opp->rev & 1;
                }
                goto block_24;
            }
block_21:
            if (!(opp->rev & 1)) {
                return me->p.power[0] == 0;
            }
            goto block_24;
        }
        if (temp_v1 != 0) {
            return 0;
        }
        if (duelWalkNum < 5) {
            if (opp->cidx == BH_LOOK(0x80119ECC, duelWalkNum)) {
                return 1;
            }
            if ((duelWalkNum >= 5) || ((s32) BH_LOOK(0x80119ECC, duelWalkNum) < opp->cidx)) {
                goto block_13;
            }
            return 0;
        }
block_13:
        if (!(opp->rev & 1)) {
            return 1;
        }
        return me->p.power[0] != 0;
    }
block_24:
    return 0;
}

s32 bh_801143F8(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s8 temp_v1;

    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_v1 = opp->clink;
    if (temp_v1 != 1) {
        if ((temp_v1 >= 2) && (temp_v1 == 4)) {
            if (duelWalkNum < 3) {
                if (opp->cidx == BH_LOOK(0x80119F04, duelWalkNum)) {
                    return 0;
                }
                if ((duelWalkNum >= 3) || (opp->cidx < (s32) BH_LOOK(0x80119F04, duelWalkNum))) {
                    goto block_8;
                }
                return 1;
            }
block_8:
            if (!(opp->rev & 1)) {
                return me->p.power[0] == 0;
            }
            goto block_10;
        }
        return 1;
    }
block_10:
    return 1;
}

s32 bh_801144E0(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s8 temp_v1;

    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_v1 = opp->clink;
    if (temp_v1 != 2) {
        if (temp_v1 >= 3) {
            if (temp_v1 != 5) {
                return 0;
            }
            if (duelWalkNum < 3) {
                if (opp->cidx != BH_LOOK(0x80119F0C, duelWalkNum)) {
                    if ((duelWalkNum >= 3) || (opp->cidx < (s32) BH_LOOK(0x80119F0C, duelWalkNum))) {
                        goto block_17;
                    }
                    return opp->rev & 1;
                }
                goto block_20;
            }
block_17:
            if (!(opp->rev & 1)) {
                return me->p.power[0] == 0;
            }
block_20:
            return 0;
        }
        return 0;
    }
    if (duelWalkNum < 5) {
        if (opp->cidx == BH_LOOK(0x80119EE4, duelWalkNum)) {
            return 1;
        }
        if ((duelWalkNum >= 5) || (opp->cidx < (s32) BH_LOOK(0x80119EE4, duelWalkNum))) {
            goto block_9;
        }
        return 0;
    }
block_9:
    if (opp->rev & 1) {
        return 1;
    }
    return me->p.power[0] != 0;
}

s32 bh_8011463C(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s8 temp_v1;

    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_v1 = opp->clink;
    if (temp_v1 != 2) {
        if ((temp_v1 >= 3) && (temp_v1 == 5)) {
            if (duelWalkNum < 3) {
                if (opp->cidx == BH_LOOK(0x80119F0C, duelWalkNum)) {
                    return 0;
                }
                if ((duelWalkNum >= 3) || (opp->cidx < (s32) BH_LOOK(0x80119F0C, duelWalkNum))) {
                    goto block_8;
                }
                return 1;
            }
block_8:
            if (!(opp->rev & 1)) {
                return me->p.power[0] == 0;
            }
            goto block_10;
        }
        return 1;
    }
block_10:
    return 1;
}

s32 bh_80114724(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s8 temp_v1;
    s8 temp_v1_2;

    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_v1 = opp->clink;
    if (temp_v1 != 2) {
        if (temp_v1 < 3) {
            if (temp_v1 != 1) {
                return 1;
            }
            if (duelWalkNum < 6) {
                temp_v1_2 = opp->cidx;
                if (temp_v1_2 != BH_LOOK(0x80119EDC, duelWalkNum)) {
                    if ((duelWalkNum >= 6) || ((s32) BH_LOOK(0x80119EDC, duelWalkNum) < temp_v1_2)) {
                        goto block_17;
                    }
                    if (!(opp->rev & 1)) {
                        goto block_20;
                    }
                    goto block_21;
                }
                goto block_21;
            }
block_17:
            if (!(opp->rev & 1)) {
                return 1;
            }
block_20:
            return opp->p.power[0] == 0;
        }
block_21:
        return 1;
    }
    if (duelWalkNum < 5) {
        if (opp->cidx == BH_LOOK(0x80119EE4, duelWalkNum)) {
            return 0;
        }
        if ((duelWalkNum >= 5) || (opp->cidx < (s32) BH_LOOK(0x80119EE4, duelWalkNum))) {
            goto block_9;
        }
        return 1;
    }
block_9:
    if (opp->rev & 1) {
        return 0;
    }
    return me->p.power[0] == 0;
}

s32 bh_80114884(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s8 temp_v1;
    s8 temp_v1_2;

    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_v1 = opp->clink;
    if ((temp_v1 != 2) && (temp_v1 < 3)) {
        if (temp_v1 == 1) {
            if ((duelWalkNum >= 6) || (temp_v1_2 = opp->cidx, (temp_v1_2 == BH_LOOK(0x80119EDC, duelWalkNum))) || (duelWalkNum >= 6) || ((s32) BH_LOOK(0x80119EDC, duelWalkNum) < temp_v1_2)) {
                return me->p.power[0] != 0;
            }
            goto block_8;
        }
        return 0;
    }
block_8:
    return 0;
}

s32 bh_80114950(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s8 temp_v1;

    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_v1 = opp->clink;
    if (temp_v1 != 2) {
        if (temp_v1 < 3) {
            if (temp_v1 != 1) {
                goto block_26;
            }
            if (duelWalkNum < 6) {
                if (opp->cidx == BH_LOOK(0x80119EDC, duelWalkNum)) {
                    return 1;
                }
                if ((duelWalkNum >= 6) || ((s32) BH_LOOK(0x80119EDC, duelWalkNum) < opp->cidx)) {
                    goto block_12;
                }
                goto block_25;
            }
block_12:
            if (!(opp->rev & 1)) {
                return 1;
            }
            return me->p.power[0] != 0;
        }
        if (temp_v1 != 5) {
block_26:
            return DuelRand(2) != 0;
        }
        if (duelWalkNum < 3) {
            if (opp->cidx == BH_LOOK(0x80119F0C, duelWalkNum)) {
                return 0;
            }
            if ((duelWalkNum >= 3) || (opp->cidx < (s32) BH_LOOK(0x80119F0C, duelWalkNum))) {
                goto block_21;
            }
block_25:
            return opp->rev & 1;
        }
block_21:
        if (opp->rev & 1) {
            return 0;
        }
        return me->p.power[0] == 0;
    }
    return (opp->rev & 1) == 0;
}

s32 bh_80114AE4(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s8 temp_v1;

    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_v1 = opp->clink;
    if (temp_v1 != 2) {
        if (temp_v1 < 3) {
            if (temp_v1 != 1) {
                return 0;
            }
            if (duelWalkNum < 6) {
                if (opp->cidx == BH_LOOK(0x80119EDC, duelWalkNum)) {
                    return 1;
                }
                if ((duelWalkNum >= 6) || ((s32) BH_LOOK(0x80119EDC, duelWalkNum) < opp->cidx)) {
                    goto block_12;
                }
                goto block_22;
            }
block_12:
            if (!(opp->rev & 1)) {
                return 1;
            }
            return me->p.power[0] != 0;
        }
        if (temp_v1 != 5) {
            return 0;
        }
        if (duelWalkNum < 3) {
            if (opp->cidx != BH_LOOK(0x80119F0C, duelWalkNum)) {
                if ((duelWalkNum >= 3) || (opp->cidx < (s32) BH_LOOK(0x80119F0C, duelWalkNum))) {
                    goto block_20;
                }
block_22:
                return opp->rev & 1;
            }
            goto block_23;
        }
block_20:
        if (!(opp->rev & 1)) {
            return me->p.power[0] == 0;
        }
block_23:
        return 0;
    }
    return (opp->rev & 1) == 0;
}

s32 bh_80114C60(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s8 temp_v1;

    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_v1 = opp->clink;
    if (temp_v1 != 3) {
        if (temp_v1 < 4) {
            if (temp_v1 != 2) {
                goto block_26;
            }
            goto block_25;
        }
        if (temp_v1 != 6) {
block_26:
            return DuelRand(2) != 0;
        }
        if (duelWalkNum < 3) {
            if (opp->cidx == BH_LOOK(0x80119F14, duelWalkNum)) {
                return 0;
            }
            if ((duelWalkNum >= 3) || (opp->cidx < (s32) BH_LOOK(0x80119F14, duelWalkNum))) {
                goto block_21;
            }
block_25:
            return opp->rev & 1;
        }
block_21:
        if (opp->rev & 1) {
            return 0;
        }
        return me->p.power[0] == 0;
    }
    if (duelWalkNum < 6) {
        if (opp->cidx == BH_LOOK(0x80119EF4, duelWalkNum)) {
            return 1;
        }
        if ((duelWalkNum >= 6) || (opp->cidx < (s32) BH_LOOK(0x80119EF4, duelWalkNum))) {
            goto block_11;
        }
        return (opp->rev & 1) == 0;
    }
block_11:
    if (opp->rev & 1) {
        return 1;
    }
    return me->p.power[0] != 0;
}

s32 bh_80114DF4(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s8 temp_v1;

    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_v1 = opp->clink;
    if (temp_v1 != 3) {
        if (temp_v1 < 4) {
            if (temp_v1 != 2) {
                return 0;
            }
            goto block_22;
        }
        if (temp_v1 != 6) {
            return 0;
        }
        if (duelWalkNum < 3) {
            if (opp->cidx != BH_LOOK(0x80119F14, duelWalkNum)) {
                if ((duelWalkNum >= 3) || (opp->cidx < (s32) BH_LOOK(0x80119F14, duelWalkNum))) {
                    goto block_20;
                }
block_22:
                return opp->rev & 1;
            }
            goto block_23;
        }
block_20:
        if (!(opp->rev & 1)) {
            return me->p.power[0] == 0;
        }
block_23:
        return 0;
    }
    if (duelWalkNum < 6) {
        if (opp->cidx == BH_LOOK(0x80119EF4, duelWalkNum)) {
            return 1;
        }
        if ((duelWalkNum >= 6) || (opp->cidx < (s32) BH_LOOK(0x80119EF4, duelWalkNum))) {
            goto block_11;
        }
        return (opp->rev & 1) == 0;
    }
block_11:
    if (opp->rev & 1) {
        return 1;
    }
    return me->p.power[0] != 0;
}

s32 bh_80114F70(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s8 temp_v1;

    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_v1 = opp->clink;
    if (temp_v1 != 3) {
        if (temp_v1 < 4) {
            if (temp_v1 == 2) {
                if (duelWalkNum < 5) {
                    if (opp->cidx == BH_LOOK(0x80119EEC, duelWalkNum)) {
                        return 1;
                    }
                    if ((duelWalkNum >= 5) || ((s32) BH_LOOK(0x80119EEC, duelWalkNum) < opp->cidx)) {
                        goto block_8;
                    }
                    return 0;
                }
block_8:
                if (!(opp->rev & 1)) {
                    return 1;
                }
                return me->p.power[0] != 0;
            }
            return 0;
        }
        goto block_20;
    }
    if (duelWalkNum < 6) {
        if (opp->cidx != BH_LOOK(0x80119EF4, duelWalkNum)) {
            if ((duelWalkNum >= 6) || (opp->cidx < (s32) BH_LOOK(0x80119EF4, duelWalkNum))) {
                goto block_16;
            }
            if (opp->rev & 1) {
                goto block_19;
            }
            goto block_20;
        }
block_20:
        return 0;
    }
block_16:
    if (opp->rev & 1) {
        return 0;
    }
block_19:
    return opp->p.power[0] != 0;
}

s32 bh_801150D0(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s32 var_v0;

    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    var_v0 = 1;
    if (opp->clink == 3) {
        if ((duelWalkNum < 6) && (opp->cidx != BH_LOOK(0x80119EF4, duelWalkNum)) && (duelWalkNum < 6)) {
            if (opp->cidx >= (s32) BH_LOOK(0x80119EF4, duelWalkNum)) {
                return 1;
            }
            goto block_7;
        }
block_7:
        var_v0 = me->p.power[0] == 0;
        return var_v0;
    }
    return var_v0;
}

s32 bh_80115188(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s8 temp_v1;

    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_v1 = opp->clink;
    if (temp_v1 != 3) {
        if (temp_v1 < 4) {
            if (temp_v1 != 2) {
                return 0;
            }
            if (duelWalkNum < 5) {
                if (opp->cidx == BH_LOOK(0x80119EEC, duelWalkNum)) {
                    return 1;
                }
                if ((duelWalkNum >= 5) || ((s32) BH_LOOK(0x80119EEC, duelWalkNum) < opp->cidx)) {
                    goto block_11;
                }
                return 0;
            }
block_11:
            if (!(opp->rev & 1)) {
                return 1;
            }
            return me->p.power[0] != 0;
        }
        if (temp_v1 != 6) {
            return 0;
        }
        if (duelWalkNum < 3) {
            if (opp->cidx != BH_LOOK(0x80119F14, duelWalkNum)) {
                if ((duelWalkNum >= 3) || (opp->cidx < (s32) BH_LOOK(0x80119F14, duelWalkNum))) {
                    goto block_19;
                }
                return opp->rev & 1;
            }
            goto block_22;
        }
block_19:
        if (!(opp->rev & 1)) {
            return me->p.power[0] == 0;
        }
        goto block_22;
    }
block_22:
    return 0;
}

s32 bh_801152F0(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s8 temp_v1;

    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_v1 = opp->clink;
    if (temp_v1 != 3) {
        if ((temp_v1 >= 4) && (temp_v1 == 6)) {
            if (duelWalkNum < 3) {
                if (opp->cidx == BH_LOOK(0x80119F14, duelWalkNum)) {
                    return 0;
                }
                if ((duelWalkNum >= 3) || (opp->cidx < (s32) BH_LOOK(0x80119F14, duelWalkNum))) {
                    goto block_8;
                }
                return 1;
            }
block_8:
            if (!(opp->rev & 1)) {
                return me->p.power[0] == 0;
            }
            goto block_10;
        }
        return 1;
    }
block_10:
    return 1;
}

s32 bh_801153D8(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s8 temp_v1;

    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_v1 = opp->clink;
    if (temp_v1 != 3) {
        if (temp_v1 >= 4) {
            if (temp_v1 != 7) {
                return 0;
            }
            if (duelWalkNum < 3) {
                if (opp->cidx != BH_LOOK(0x80119F1C, duelWalkNum)) {
                    if ((duelWalkNum >= 3) || (opp->cidx < (s32) BH_LOOK(0x80119F1C, duelWalkNum))) {
                        goto block_21;
                    }
                    return opp->rev & 1;
                }
                goto block_24;
            }
block_21:
            if (!(opp->rev & 1)) {
                return me->p.power[0] == 0;
            }
            goto block_24;
        }
        if (temp_v1 != 0) {
            return 0;
        }
        if (duelWalkNum < 5) {
            if (opp->cidx == BH_LOOK(0x80119EC4, duelWalkNum)) {
                return 1;
            }
            if ((duelWalkNum >= 5) || (opp->cidx < (s32) BH_LOOK(0x80119EC4, duelWalkNum))) {
                goto block_13;
            }
            return 0;
        }
block_13:
        if (opp->rev & 1) {
            return 1;
        }
        return me->p.power[0] != 0;
    }
block_24:
    return 0;
}

s32 bh_8011553C(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s8 temp_v1;

    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_v1 = opp->clink;
    if (temp_v1 != 3) {
        if ((temp_v1 >= 4) && (temp_v1 == 7)) {
            if (duelWalkNum < 3) {
                if (opp->cidx == BH_LOOK(0x80119F1C, duelWalkNum)) {
                    return 0;
                }
                if ((duelWalkNum >= 3) || (opp->cidx < (s32) BH_LOOK(0x80119F1C, duelWalkNum))) {
                    goto block_8;
                }
                return 1;
            }
block_8:
            if (!(opp->rev & 1)) {
                return me->p.power[0] == 0;
            }
            goto block_10;
        }
        return 1;
    }
block_10:
    return 1;
}

s32 bh_80115624(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s8 temp_v1;
    s8 temp_v1_2;

    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_v1 = opp->clink;
    if (temp_v1 != 3) {
        if ((temp_v1 < 4) && (temp_v1 == 0)) {
            if (duelWalkNum < 5) {
                if (opp->cidx == BH_LOOK(0x80119EC4, duelWalkNum)) {
                    return 0;
                }
                if ((duelWalkNum >= 5) || (opp->cidx < (s32) BH_LOOK(0x80119EC4, duelWalkNum))) {
                    goto block_8;
                }
                return 1;
            }
block_8:
            if (opp->rev & 1) {
                return 0;
            }
            return me->p.power[0] == 0;
        }
        return 1;
    }
    if (duelWalkNum < 6) {
        temp_v1_2 = opp->cidx;
        if (temp_v1_2 != BH_LOOK(0x80119EFC, duelWalkNum)) {
            if ((duelWalkNum >= 6) || ((s32) BH_LOOK(0x80119EFC, duelWalkNum) < temp_v1_2)) {
                goto block_16;
            }
            if (!(opp->rev & 1)) {
                goto block_19;
            }
            goto block_20;
        }
block_20:
        return 1;
    }
block_16:
    if (!(opp->rev & 1)) {
        return 1;
    }
block_19:
    return opp->p.power[0] == 0;
}

s32 bh_80115780(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s32 var_v0;
    s8 temp_v1;

    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    var_v0 = 0;
    if (opp->clink == 3) {
        if (duelWalkNum < 6) {
            temp_v1 = opp->cidx;
            if ((temp_v1 != BH_LOOK(0x80119EFC, duelWalkNum)) && (duelWalkNum < 6)) {
                if ((s32) BH_LOOK(0x80119EFC, duelWalkNum) >= temp_v1) {
                    return 0;
                }
                goto block_7;
            }
        }
block_7:
        var_v0 = me->p.power[0] != 0;
        return var_v0;
    }
    return var_v0;
}

s32 bh_80115834(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s8 temp_v1;

    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_v1 = opp->clink;
    if (temp_v1 != 3) {
        if (temp_v1 >= 4) {
            if (temp_v1 != 7) {
                goto block_28;
            }
            if (duelWalkNum < 3) {
                if (opp->cidx == BH_LOOK(0x80119F1C, duelWalkNum)) {
                    return 0;
                }
                if ((duelWalkNum >= 3) || (opp->cidx < (s32) BH_LOOK(0x80119F1C, duelWalkNum))) {
                    goto block_23;
                }
                goto block_27;
            }
block_23:
            if (opp->rev & 1) {
                return 0;
            }
            return me->p.power[0] == 0;
        }
        if (temp_v1 != 0) {
block_28:
            return DuelRand(2) != 0;
        }
        return (opp->rev & 1) == 0;
    }
    if (duelWalkNum < 6) {
        if (opp->cidx == BH_LOOK(0x80119EFC, duelWalkNum)) {
            return 1;
        }
        if ((duelWalkNum >= 6) || ((s32) BH_LOOK(0x80119EFC, duelWalkNum) < opp->cidx)) {
            goto block_14;
        }
block_27:
        return opp->rev & 1;
    }
block_14:
    if (!(opp->rev & 1)) {
        return 1;
    }
    return me->p.power[0] != 0;
}

s32 bh_801159C4(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s8 temp_v1;

    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_v1 = opp->clink;
    if (temp_v1 != 3) {
        if (temp_v1 >= 4) {
            if (temp_v1 != 7) {
                return 0;
            }
            if (duelWalkNum < 3) {
                if (opp->cidx != BH_LOOK(0x80119F1C, duelWalkNum)) {
                    if ((duelWalkNum >= 3) || (opp->cidx < (s32) BH_LOOK(0x80119F1C, duelWalkNum))) {
                        goto block_22;
                    }
                    goto block_24;
                }
                goto block_25;
            }
block_22:
            if (!(opp->rev & 1)) {
                return me->p.power[0] == 0;
            }
block_25:
            return 0;
        }
        if (temp_v1 != 0) {
            return 0;
        }
        return (opp->rev & 1) == 0;
    }
    if (duelWalkNum < 6) {
        if (opp->cidx == BH_LOOK(0x80119EFC, duelWalkNum)) {
            return 1;
        }
        if ((duelWalkNum >= 6) || ((s32) BH_LOOK(0x80119EFC, duelWalkNum) < opp->cidx)) {
            goto block_14;
        }
block_24:
        return opp->rev & 1;
    }
block_14:
    if (!(opp->rev & 1)) {
        return 1;
    }
    return me->p.power[0] != 0;
}

s32 bh_80115B3C(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s16 temp_s1;
    s32 var_v0;
    s32 var_v0_2;
    s32 var_v0_3;
    s8 temp_v0_2;
    s8 temp_v1;

    temp_s1 = DCUR();
    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_v0_2 = opp->clink - 2;
    switch (temp_v0_2) {
    case 2:
        if (opp->rev & 1) {
            var_v0 = 0;
            if (duelWalkNum < 8) {
                var_v0 = 0;
                if (opp->p.power[0] != 0) {
                    return 1;
                }
            }
            return var_v0;
        }
        var_v0 = 0;
        if (temp_s1 != 0) {
block_44:
            var_v0 = DuelRand(100) < 0x32;
        }
        return var_v0;
    case 4:
        if (duelWalkNum < 3) {
            temp_v1 = opp->cidx;
            if (temp_v1 != BH_LOOK(0x80119F18, duelWalkNum)) {
                if ((duelWalkNum >= 3) || ((s32) BH_LOOK(0x80119F18, duelWalkNum) < temp_v1)) {
                    goto block_14;
                }
            default:
                if (temp_s1 == 0) {
                case 3:
                case 5:
                    return 0;
                }
                goto block_44;
            }
block_32:
            return 1;
        }
block_14:
        if (!(opp->rev & 1)) {
            return 1;
        }
block_36:
        return me->p.power[0] != 0;
    case 0:
        var_v0_2 = duelWalkNum < 7;
        if ((u32) (duelWalkNum - 3) < 4U) {
            if (opp->cidx != BH_LOOK(0x80119EEA, duelWalkNum)) {
                var_v0_2 = duelWalkNum < 7;
                goto block_22;
            }
            if (temp_s1 != 0) {
                return 1;
            }
            goto block_36;
        }
block_22:
        if ((var_v0_2 != 0) && ((duelWalkNum < 3) || ((s32) BH_LOOK(0x80119EEA, duelWalkNum) >= opp->cidx))) {
            if (temp_s1 == 0) {
                return 0;
            }
            var_v0 = 1;
            if (!(opp->rev & 1)) {
block_41:
                return opp->p.power[0] == 0;
            }
            return var_v0;
        }
        goto block_36;
    case 1:
        var_v0_3 = duelWalkNum < 8;
        if ((u32) (duelWalkNum - 3) < 5U) {
            var_v0_3 = duelWalkNum < 8;
            if (opp->cidx == BH_LOOK(0x80119EF2, duelWalkNum)) {
                goto block_32;
            }
        }
        if ((var_v0_3 == 0) || ((duelWalkNum >= 3) && ((s32) BH_LOOK(0x80119EF2, duelWalkNum) < opp->cidx))) {
            goto block_36;
        }
        if (temp_s1 == 0) {
            return 0;
        }
        var_v0 = 1;
        if (opp->rev & 1) {
            goto block_41;
        }
        return var_v0;
    }
}

s32 bh_80115DA8(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s16 temp_s1;
    s32 var_v0;
    s32 var_v0_2;
    s32 var_v0_3;
    s32 var_v0_4;
    s32 var_v0_5;
    s8 temp_v1;
    s8 temp_v1_2;
    s8 temp_v1_3;

    temp_s1 = DCUR();
    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_v1 = opp->clink;
    if (temp_v1 != 3) {
        if (temp_v1 >= 4) {
            if (temp_v1 != 4) {
                if (temp_v1 != 7) {
                    goto block_44;
                }
                if (duelWalkNum < 3) {
                    temp_v1_2 = opp->cidx;
                    if (temp_v1_2 != BH_LOOK(0x80119F20, duelWalkNum)) {
                        if ((duelWalkNum >= 3) || ((s32) BH_LOOK(0x80119F20, duelWalkNum) < temp_v1_2)) {
                            goto block_17;
                        }
block_44:
                        goto block_45;
                    }
                    goto block_34;
                }
block_17:
                if (!(opp->rev & 1)) {
                    return 1;
                }
                goto block_38;
            }
            if (opp->rev & 1) {
                var_v0 = temp_s1 == 0;
                if (duelWalkNum < 8) {
                    var_v0 = temp_s1 == 0;
                    if (opp->p.power[0] != 0) {
                        return 0;
                    }
                }
                return var_v0;
            }
            var_v0 = temp_s1 == 0;
            return var_v0;
        }
        if (temp_v1 != 0) {
block_45:
            if (opp->clink != 2) {
                if (opp->clink < 3) {
                    if (opp->clink != 1) {
                        return temp_s1 == 0;
                    }
                    var_v0_2 = duelWalkNum < 8;
                    if (((u32) (duelWalkNum - 3) >= 5U) || (var_v0_2 = duelWalkNum < 8, (opp->cidx != BH_LOOK(0x80119EDA, duelWalkNum)))) {
                        if ((var_v0_2 != 0) && ((duelWalkNum < 3) || ((s32) BH_LOOK(0x80119EDA, duelWalkNum) >= opp->cidx))) {
                            if (temp_s1 == 0) {
                                return 1;
                            }
                            goto block_75;
                        }
                        goto block_72;
                    }
                    goto block_68;
                }
                var_v0 = temp_s1 == 0;
                if (opp->clink == 5) {
                    if (duelWalkNum < 3) {
                        temp_v1_3 = opp->cidx;
                        if (temp_v1_3 != BH_LOOK(0x80119F10, duelWalkNum)) {
                            if ((duelWalkNum >= 3) || (var_v0 = temp_s1 == 0, (((s32) BH_LOOK(0x80119F10, duelWalkNum) < temp_v1_3) != 0))) {
                                goto block_54;
                            }
                            return var_v0;
                        }
                        goto block_68;
                    }
block_54:
                    if (!(opp->rev & 1)) {
                        return 0;
                    }
                    goto block_72;
                }
                return var_v0;
            }
            var_v0_3 = duelWalkNum < 7;
            if ((u32) (duelWalkNum - 3) < 4U) {
                if (opp->cidx != BH_LOOK(0x80119EE2, duelWalkNum)) {
                    var_v0_3 = duelWalkNum < 7;
                    goto block_69;
                }
                if (temp_s1 != 0) {
block_68:
                    return 0;
                }
                goto block_72;
            }
block_69:
            if ((var_v0_3 == 0) || ((duelWalkNum >= 3) && ((s32) BH_LOOK(0x80119EE2, duelWalkNum) < opp->cidx))) {
block_72:
                return me->p.power[0] == 0;
            }
            if (temp_s1 == 0) {
                return 1;
            }
block_75:
            return opp->p.power[0] != 0;
        }
        var_v0_4 = duelWalkNum < 7;
        if ((u32) (duelWalkNum - 3) < 4U) {
            if (opp->cidx != BH_LOOK(0x80119EC2, duelWalkNum)) {
                var_v0_4 = duelWalkNum < 7;
                goto block_35;
            }
            if (temp_s1 == 0) {
                goto block_34;
            }
            goto block_38;
        }
block_35:
        if ((var_v0_4 == 0) || ((duelWalkNum >= 3) && ((s32) BH_LOOK(0x80119EC2, duelWalkNum) < opp->cidx))) {
            goto block_38;
        }
        if (temp_s1 != 0) {
            return 0;
        }
        var_v0 = 1;
        if (opp->rev & 1) {
            goto block_43;
        }
        return var_v0;
    }
    var_v0_5 = duelWalkNum < 8;
    if (((u32) (duelWalkNum - 3) >= 5U) || (var_v0_5 = duelWalkNum < 8, (opp->cidx != BH_LOOK(0x80119EFA, duelWalkNum)))) {
        if ((var_v0_5 != 0) && ((duelWalkNum < 3) || ((s32) BH_LOOK(0x80119EFA, duelWalkNum) >= opp->cidx))) {
            if (temp_s1 != 0) {
                return 0;
            }
            var_v0 = 1;
            if (!(opp->rev & 1)) {
block_43:
                return opp->p.power[0] == 0;
            }
            return var_v0;
        }
block_38:
        return me->p.power[0] != 0;
    }
block_34:
    return 1;
}

s32 bh_80116168(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s16 temp_s1;
    s32 var_v0;
    s32 var_v0_2;
    s32 var_v0_3;
    s8 temp_v1;
    s8 temp_v1_2;

    temp_s1 = DCUR();
    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_v1 = opp->clink;
    switch (temp_v1) {
    case 5:
        if (opp->rev & 1) {
            var_v0 = 0;
            if (duelWalkNum < 8) {
                var_v0 = 0;
                if (opp->p.power[0] != 0) {
                    return 1;
                }
            }
            return var_v0;
        }
        if (temp_s1 != 0) {
            return 0;
        }
block_38:
        return DuelRand(100) < 0x32;
    case 7:
        if (duelWalkNum < 3) {
            temp_v1_2 = opp->cidx;
            if (temp_v1_2 != BH_LOOK(0x80119F20, duelWalkNum)) {
                if ((duelWalkNum >= 3) || ((s32) BH_LOOK(0x80119F20, duelWalkNum) < temp_v1_2)) {
                    goto block_14;
                }
            default:
                if (temp_s1 == 0) {
                    goto block_38;
                }
            case 4:
            case 6:
block_39:
                var_v0 = 0;
                return var_v0;
            }
block_29:
            return 1;
        }
block_14:
        if (!(opp->rev & 1)) {
            return 1;
        }
block_33:
        return me->p.power[0] != 0;
    case 3:
        var_v0_2 = duelWalkNum < 8;
        if (((u32) (duelWalkNum - 3) >= 5U) || (var_v0_2 = duelWalkNum < 8, (opp->cidx != BH_LOOK(0x80119EFA, duelWalkNum)))) {
            if ((var_v0_2 != 0) && ((duelWalkNum < 3) || ((s32) BH_LOOK(0x80119EFA, duelWalkNum) >= opp->cidx))) {
                if (temp_s1 == 0) {
                    var_v0 = 1;
                    if (!(opp->rev & 1)) {
block_36:
                        return opp->p.power[0] == 0;
                    }
                    return var_v0;
                }
                goto block_39;
            }
            goto block_33;
        }
        goto block_29;
    case 0:
        var_v0_3 = duelWalkNum < 7;
        if ((u32) (duelWalkNum - 3) < 4U) {
            if (opp->cidx != BH_LOOK(0x80119EC2, duelWalkNum)) {
                var_v0_3 = duelWalkNum < 7;
                goto block_30;
            }
            if (temp_s1 == 0) {
                goto block_29;
            }
            goto block_33;
        }
block_30:
        if ((var_v0_3 == 0) || ((duelWalkNum >= 3) && ((s32) BH_LOOK(0x80119EC2, duelWalkNum) < opp->cidx))) {
            goto block_33;
        }
        if (temp_s1 == 0) {
            var_v0 = 1;
            if (opp->rev & 1) {
                goto block_36;
            }
            return var_v0;
        }
        goto block_39;
    }
}

s32 bh_801163C0(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s16 temp_s1;
    s32 var_v0;
    s32 var_v0_2;
    s32 var_v0_3;
    s32 var_v0_4;
    s32 var_v0_5;
    s8 temp_v1;
    s8 temp_v1_2;
    s8 temp_v1_3;

    temp_s1 = DCUR();
    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_v1 = opp->clink;
    if (temp_v1 != 1) {
        if (temp_v1 >= 2) {
            if (temp_v1 != 4) {
                if (temp_v1 == 5) {
                    if (opp->rev & 1) {
                        var_v0 = temp_s1 == 0;
                        if (duelWalkNum < 8) {
                            var_v0 = temp_s1 == 0;
                            if (opp->p.power[0] != 0) {
                                return 0;
                            }
                        }
                        return var_v0;
                    }
                    var_v0 = temp_s1 == 0;
                    return var_v0;
                }
                goto block_46;
            }
            if (duelWalkNum < 3) {
                temp_v1_2 = opp->cidx;
                if (temp_v1_2 != BH_LOOK(0x80119F08, duelWalkNum)) {
                    if ((duelWalkNum >= 3) || ((s32) BH_LOOK(0x80119F08, duelWalkNum) < temp_v1_2)) {
                        goto block_16;
                    }
block_46:
                    goto block_47;
                }
                goto block_36;
            }
block_16:
            if (!(opp->rev & 1)) {
                return 1;
            }
            goto block_40;
        }
        if (temp_v1 != 0) {
block_47:
            if (opp->clink != 3) {
                if (opp->clink < 4) {
                    if (opp->clink != 2) {
                        return temp_s1 == 0;
                    }
                    var_v0_2 = duelWalkNum < 7;
                    if ((u32) (duelWalkNum - 3) < 4U) {
                        if (opp->cidx != BH_LOOK(0x80119EEA, duelWalkNum)) {
                            var_v0_2 = duelWalkNum < 7;
                            goto block_64;
                        }
                        if (temp_s1 != 0) {
                            return 0;
                        }
                        goto block_75;
                    }
block_64:
                    if ((var_v0_2 != 0) && ((duelWalkNum < 3) || ((s32) BH_LOOK(0x80119EEA, duelWalkNum) >= opp->cidx))) {
                        if (temp_s1 == 0) {
                            return 1;
                        }
                        goto block_78;
                    }
                    goto block_75;
                }
                var_v0 = temp_s1 == 0;
                if (opp->clink == 6) {
                    if (duelWalkNum < 3) {
                        temp_v1_3 = opp->cidx;
                        if (temp_v1_3 != BH_LOOK(0x80119F18, duelWalkNum)) {
                            if ((duelWalkNum >= 3) || (var_v0 = temp_s1 == 0, (((s32) BH_LOOK(0x80119F18, duelWalkNum) < temp_v1_3) != 0))) {
                                goto block_56;
                            }
                            return var_v0;
                        }
                        goto block_71;
                    }
block_56:
                    if (!(opp->rev & 1)) {
                        return 0;
                    }
                    goto block_75;
                }
                return var_v0;
            }
            var_v0_3 = duelWalkNum < 8;
            if ((u32) (duelWalkNum - 3) < 5U) {
                var_v0_3 = duelWalkNum < 8;
                if (opp->cidx == BH_LOOK(0x80119EF2, duelWalkNum)) {
block_71:
                    return 0;
                }
            }
            if ((var_v0_3 == 0) || ((duelWalkNum >= 3) && ((s32) BH_LOOK(0x80119EF2, duelWalkNum) < opp->cidx))) {
block_75:
                return me->p.power[0] == 0;
            }
            if (temp_s1 == 0) {
                return 1;
            }
block_78:
            return opp->p.power[0] != 0;
        }
        var_v0_4 = duelWalkNum < 7;
        if ((u32) (duelWalkNum - 3) < 4U) {
            if (opp->cidx != BH_LOOK(0x80119ECA, duelWalkNum)) {
                var_v0_4 = duelWalkNum < 7;
                goto block_26;
            }
            if (temp_s1 == 0) {
                return 1;
            }
            goto block_40;
        }
block_26:
        if ((var_v0_4 != 0) && ((duelWalkNum < 3) || ((s32) BH_LOOK(0x80119ECA, duelWalkNum) >= opp->cidx))) {
            if (temp_s1 != 0) {
                return 0;
            }
            var_v0 = 1;
            if (!(opp->rev & 1)) {
                goto block_45;
            }
            return var_v0;
        }
        goto block_40;
    }
    var_v0_5 = duelWalkNum < 8;
    if ((u32) (duelWalkNum - 3) < 5U) {
        var_v0_5 = duelWalkNum < 8;
        if (opp->cidx == BH_LOOK(0x80119ED2, duelWalkNum)) {
block_36:
            return 1;
        }
    }
    if ((var_v0_5 == 0) || ((duelWalkNum >= 3) && ((s32) BH_LOOK(0x80119ED2, duelWalkNum) < opp->cidx))) {
block_40:
        return me->p.power[0] != 0;
    }
    if (temp_s1 != 0) {
        return 0;
    }
    var_v0 = 1;
    if (opp->rev & 1) {
block_45:
        return opp->p.power[0] == 0;
    }
    return var_v0;
}

s32 bh_8011678C(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s16 temp_s1;
    s32 var_v0;
    s32 var_v0_2;
    s32 var_v0_3;
    s8 temp_v1;
    s8 temp_v1_2;

    temp_s1 = DCUR();
    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_v1 = opp->clink;
    switch (temp_v1) {
    case 6:
        if (opp->rev & 1) {
            var_v0 = 0;
            if (duelWalkNum < 8) {
                var_v0 = 0;
                if (opp->p.power[0] != 0) {
                    return 1;
                }
            }
            return var_v0;
        }
        if (temp_s1 != 0) {
            return 0;
        }
block_41:
        return DuelRand(100) < 0x32;
    case 4:
        if (duelWalkNum < 3) {
            temp_v1_2 = opp->cidx;
            if (temp_v1_2 != BH_LOOK(0x80119F08, duelWalkNum)) {
                if ((duelWalkNum >= 3) || ((s32) BH_LOOK(0x80119F08, duelWalkNum) < temp_v1_2)) {
                    goto block_14;
                }
            default:
                if (temp_s1 == 0) {
                    goto block_41;
                }
            case 5:
            case 7:
block_42:
                var_v0 = 0;
                return var_v0;
            }
block_32:
            return 1;
        }
block_14:
        if (!(opp->rev & 1)) {
            return 1;
        }
block_36:
        return me->p.power[0] != 0;
    case 0:
        var_v0_2 = duelWalkNum < 7;
        if ((u32) (duelWalkNum - 3) < 4U) {
            if (opp->cidx != BH_LOOK(0x80119ECA, duelWalkNum)) {
                var_v0_2 = duelWalkNum < 7;
                goto block_24;
            }
            if (temp_s1 == 0) {
                return 1;
            }
            goto block_36;
        }
block_24:
        if ((var_v0_2 != 0) && ((duelWalkNum < 3) || ((s32) BH_LOOK(0x80119ECA, duelWalkNum) >= opp->cidx))) {
            if (temp_s1 == 0) {
                var_v0 = 1;
                if (!(opp->rev & 1)) {
block_39:
                    return opp->p.power[0] == 0;
                }
                return var_v0;
            }
            goto block_42;
        }
        goto block_36;
    case 1:
        var_v0_3 = duelWalkNum < 8;
        if ((u32) (duelWalkNum - 3) < 5U) {
            var_v0_3 = duelWalkNum < 8;
            if (opp->cidx == BH_LOOK(0x80119ED2, duelWalkNum)) {
                goto block_32;
            }
        }
        if ((var_v0_3 == 0) || ((duelWalkNum >= 3) && ((s32) BH_LOOK(0x80119ED2, duelWalkNum) < opp->cidx))) {
            goto block_36;
        }
        if (temp_s1 == 0) {
            var_v0 = 1;
            if (opp->rev & 1) {
                goto block_39;
            }
            return var_v0;
        }
        goto block_42;
    }
}

s32 bh_801169EC(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s16 temp_s1;
    s32 var_v0;
    s32 var_v0_2;
    s32 var_v0_3;
    s32 var_v0_4;
    s32 var_v0_5;
    s8 temp_v1;
    s8 temp_v1_2;
    s8 temp_v1_3;

    temp_s1 = DCUR();
    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_v1 = opp->clink;
    if (temp_v1 != 2) {
        if (temp_v1 < 3) {
            if (temp_v1 != 1) {
                goto block_42;
            }
            var_v0_2 = duelWalkNum < 8;
            if (((u32) (duelWalkNum - 3) >= 5U) || (var_v0_2 = duelWalkNum < 8, (opp->cidx != BH_LOOK(0x80119EDA, duelWalkNum)))) {
                if ((var_v0_2 != 0) && ((duelWalkNum < 3) || ((s32) BH_LOOK(0x80119EDA, duelWalkNum) >= opp->cidx))) {
                    if (temp_s1 == 0) {
                        return 0;
                    }
                    var_v0 = 1;
                    if (!(opp->rev & 1)) {
                        goto block_40;
                    }
                    return var_v0;
                }
                goto block_35;
            }
            goto block_31;
        }
        if (temp_v1 != 5) {
            if (temp_v1 == 6) {
                if (opp->rev & 1) {
                    var_v0 = temp_s1 != 0;
                    if (duelWalkNum < 8) {
                        var_v0 = temp_s1 != 0;
                        if (opp->p.power[0] != 0) {
                            return 0;
                        }
                    }
                    return var_v0;
                }
                var_v0 = temp_s1 != 0;
                return var_v0;
            }
            goto block_41;
        }
        if (duelWalkNum < 3) {
            temp_v1_2 = opp->cidx;
            if (temp_v1_2 != BH_LOOK(0x80119F10, duelWalkNum)) {
                if ((duelWalkNum >= 3) || ((s32) BH_LOOK(0x80119F10, duelWalkNum) < temp_v1_2)) {
                    goto block_14;
                }
block_41:
block_42:
                if (opp->clink != 3) {
                    if (opp->clink >= 4) {
                        var_v0 = temp_s1 != 0;
                        if (opp->clink == 7) {
                            if (duelWalkNum < 3) {
                                temp_v1_3 = opp->cidx;
                                if (temp_v1_3 != BH_LOOK(0x80119F20, duelWalkNum)) {
                                    if ((duelWalkNum >= 3) || (var_v0 = temp_s1 != 0, (((s32) BH_LOOK(0x80119F20, duelWalkNum) < temp_v1_3) != 0))) {
                                        goto block_53;
                                    }
                                    return var_v0;
                                }
                                goto block_67;
                            }
block_53:
                            if (!(opp->rev & 1)) {
                                return 0;
                            }
                            goto block_71;
                        }
                        return var_v0;
                    }
                    if (opp->clink != 0) {
                        return temp_s1 != 0;
                    }
                    var_v0_3 = duelWalkNum < 7;
                    if ((u32) (duelWalkNum - 3) < 4U) {
                        if (opp->cidx != BH_LOOK(0x80119EC2, duelWalkNum)) {
                            var_v0_3 = duelWalkNum < 7;
                            goto block_68;
                        }
                        if (temp_s1 == 0) {
                            goto block_67;
                        }
                        goto block_71;
                    }
block_68:
                    if ((var_v0_3 == 0) || ((duelWalkNum >= 3) && ((s32) BH_LOOK(0x80119EC2, duelWalkNum) < opp->cidx))) {
                        goto block_71;
                    }
                    if (temp_s1 != 0) {
                        return 1;
                    }
                    goto block_75;
                }
                var_v0_4 = duelWalkNum < 8;
                if (((u32) (duelWalkNum - 3) >= 5U) || (var_v0_4 = duelWalkNum < 8, (opp->cidx != BH_LOOK(0x80119EFA, duelWalkNum)))) {
                    if ((var_v0_4 != 0) && ((duelWalkNum < 3) || ((s32) BH_LOOK(0x80119EFA, duelWalkNum) >= opp->cidx))) {
                        if (temp_s1 != 0) {
                            return 1;
                        }
block_75:
                        return opp->p.power[0] != 0;
                    }
block_71:
                    return me->p.power[0] == 0;
                }
block_67:
                return 0;
            }
            goto block_31;
        }
block_14:
        if (!(opp->rev & 1)) {
            return 1;
        }
        goto block_35;
    }
    var_v0_5 = duelWalkNum < 7;
    if ((u32) (duelWalkNum - 3) < 4U) {
        if (opp->cidx != BH_LOOK(0x80119EE2, duelWalkNum)) {
            var_v0_5 = duelWalkNum < 7;
            goto block_32;
        }
        if (temp_s1 != 0) {
block_31:
            return 1;
        }
        goto block_35;
    }
block_32:
    if ((var_v0_5 == 0) || ((duelWalkNum >= 3) && ((s32) BH_LOOK(0x80119EE2, duelWalkNum) < opp->cidx))) {
block_35:
        return me->p.power[0] != 0;
    }
    if (temp_s1 == 0) {
        return 0;
    }
    var_v0 = 1;
    if (opp->rev & 1) {
block_40:
        return opp->p.power[0] == 0;
    }
    return var_v0;
}

s32 bh_80116DA0(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s16 temp_s1;
    s32 var_v0;
    s32 var_v0_2;
    s32 var_v0_3;
    s8 temp_v0_2;
    s8 temp_v1;

    temp_s1 = DCUR();
    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_v0_2 = opp->clink - 1;
    switch (temp_v0_2) {
    case 6:
        if (opp->rev & 1) {
            var_v0 = 0;
            if (duelWalkNum < 8) {
                var_v0 = 0;
                if (opp->p.power[0] != 0) {
                    return 1;
                }
            }
            return var_v0;
        }
        var_v0 = 0;
        if (temp_s1 != 0) {
block_43:
            var_v0 = DuelRand(100) < 0x32;
        }
        return var_v0;
    case 4:
        if (duelWalkNum < 3) {
            temp_v1 = opp->cidx;
            if (temp_v1 != BH_LOOK(0x80119F10, duelWalkNum)) {
                if ((duelWalkNum >= 3) || ((s32) BH_LOOK(0x80119F10, duelWalkNum) < temp_v1)) {
                    goto block_14;
                }
            default:
                if (temp_s1 == 0) {
                case 3:
                case 5:
                    return 0;
                }
                goto block_43;
            }
block_31:
            return 1;
        }
block_14:
        if (!(opp->rev & 1)) {
            return 1;
        }
block_35:
        return me->p.power[0] != 0;
    case 0:
        var_v0_2 = duelWalkNum < 8;
        if (((u32) (duelWalkNum - 3) >= 5U) || (var_v0_2 = duelWalkNum < 8, (opp->cidx != BH_LOOK(0x80119EDA, duelWalkNum)))) {
            if ((var_v0_2 != 0) && ((duelWalkNum < 3) || ((s32) BH_LOOK(0x80119EDA, duelWalkNum) >= opp->cidx))) {
                if (temp_s1 == 0) {
                    return 0;
                }
                var_v0 = 1;
                if (!(opp->rev & 1)) {
block_40:
                    return opp->p.power[0] == 0;
                }
                return var_v0;
            }
            goto block_35;
        }
        goto block_31;
    case 1:
        var_v0_3 = duelWalkNum < 7;
        if ((u32) (duelWalkNum - 3) < 4U) {
            if (opp->cidx != BH_LOOK(0x80119EE2, duelWalkNum)) {
                var_v0_3 = duelWalkNum < 7;
                goto block_32;
            }
            if (temp_s1 != 0) {
                goto block_31;
            }
            goto block_35;
        }
block_32:
        if ((var_v0_3 == 0) || ((duelWalkNum >= 3) && ((s32) BH_LOOK(0x80119EE2, duelWalkNum) < opp->cidx))) {
            goto block_35;
        }
        if (temp_s1 == 0) {
            return 0;
        }
        var_v0 = 1;
        if (opp->rev & 1) {
            goto block_40;
        }
        return var_v0;
    }
}

s32 bh_80117004(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s16 temp_s1;
    s32 var_v0;
    s32 var_v0_2;
    s32 var_v0_3;
    s32 var_v0_4;
    s32 var_v0_5;
    s8 temp_v1;
    s8 temp_v1_2;
    s8 temp_v1_3;

    temp_s1 = DCUR();
    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_v1 = opp->clink;
    if (temp_v1 != 3) {
        if (temp_v1 < 4) {
            if (temp_v1 != 2) {
                goto block_43;
            }
            var_v0_2 = duelWalkNum < 7;
            if ((u32) (duelWalkNum - 3) < 4U) {
                if (opp->cidx != BH_LOOK(0x80119EEA, duelWalkNum)) {
                    var_v0_2 = duelWalkNum < 7;
                    goto block_22;
                }
                if (temp_s1 != 0) {
                    return 1;
                }
                goto block_36;
            }
block_22:
            if ((var_v0_2 != 0) && ((duelWalkNum < 3) || ((s32) BH_LOOK(0x80119EEA, duelWalkNum) >= opp->cidx))) {
                if (temp_s1 == 0) {
                    return 0;
                }
                var_v0 = 1;
                if (!(opp->rev & 1)) {
                    goto block_41;
                }
                return var_v0;
            }
            goto block_36;
        }
        if (temp_v1 != 6) {
            if (temp_v1 == 7) {
                if (opp->rev & 1) {
                    var_v0 = temp_s1 != 0;
                    if (duelWalkNum < 8) {
                        var_v0 = temp_s1 != 0;
                        if (opp->p.power[0] != 0) {
                            return 0;
                        }
                    }
                    return var_v0;
                }
                var_v0 = temp_s1 != 0;
                return var_v0;
            }
            goto block_42;
        }
        if (duelWalkNum < 3) {
            temp_v1_2 = opp->cidx;
            if (temp_v1_2 != BH_LOOK(0x80119F18, duelWalkNum)) {
                if ((duelWalkNum >= 3) || ((s32) BH_LOOK(0x80119F18, duelWalkNum) < temp_v1_2)) {
                    goto block_14;
                }
block_42:
block_43:
                if (opp->clink != 1) {
                    if (opp->clink >= 2) {
                        var_v0 = temp_s1 != 0;
                        if (opp->clink == 4) {
                            if (duelWalkNum < 3) {
                                temp_v1_3 = opp->cidx;
                                if (temp_v1_3 != BH_LOOK(0x80119F08, duelWalkNum)) {
                                    if ((duelWalkNum >= 3) || (var_v0 = temp_s1 != 0, (((s32) BH_LOOK(0x80119F08, duelWalkNum) < temp_v1_3) != 0))) {
                                        goto block_54;
                                    }
                                    return var_v0;
                                }
                                goto block_71;
                            }
block_54:
                            if (!(opp->rev & 1)) {
                                return 0;
                            }
                            goto block_75;
                        }
                        return var_v0;
                    }
                    if (opp->clink != 0) {
                        return temp_s1 != 0;
                    }
                    var_v0_3 = duelWalkNum < 7;
                    if ((u32) (duelWalkNum - 3) < 4U) {
                        if (opp->cidx != BH_LOOK(0x80119ECA, duelWalkNum)) {
                            var_v0_3 = duelWalkNum < 7;
                            goto block_64;
                        }
                        if (temp_s1 == 0) {
                            return 0;
                        }
                        goto block_75;
                    }
block_64:
                    if ((var_v0_3 != 0) && ((duelWalkNum < 3) || ((s32) BH_LOOK(0x80119ECA, duelWalkNum) >= opp->cidx))) {
                        if (temp_s1 != 0) {
                            return 1;
                        }
                        goto block_79;
                    }
                    goto block_75;
                }
                var_v0_4 = duelWalkNum < 8;
                if ((u32) (duelWalkNum - 3) < 5U) {
                    var_v0_4 = duelWalkNum < 8;
                    if (opp->cidx == BH_LOOK(0x80119ED2, duelWalkNum)) {
block_71:
                        return 0;
                    }
                }
                if ((var_v0_4 == 0) || ((duelWalkNum >= 3) && ((s32) BH_LOOK(0x80119ED2, duelWalkNum) < opp->cidx))) {
block_75:
                    return me->p.power[0] == 0;
                }
                if (temp_s1 != 0) {
                    return 1;
                }
block_79:
                return opp->p.power[0] != 0;
            }
            goto block_32;
        }
block_14:
        if (!(opp->rev & 1)) {
            return 1;
        }
        goto block_36;
    }
    var_v0_5 = duelWalkNum < 8;
    if ((u32) (duelWalkNum - 3) < 5U) {
        var_v0_5 = duelWalkNum < 8;
        if (opp->cidx == BH_LOOK(0x80119EF2, duelWalkNum)) {
block_32:
            return 1;
        }
    }
    if ((var_v0_5 == 0) || ((duelWalkNum >= 3) && ((s32) BH_LOOK(0x80119EF2, duelWalkNum) < opp->cidx))) {
block_36:
        return me->p.power[0] != 0;
    }
    if (temp_s1 == 0) {
        return 0;
    }
    var_v0 = 1;
    if (opp->rev & 1) {
block_41:
        return opp->p.power[0] == 0;
    }
    return var_v0;
}

/* 0x801158D5.. : chain positions the walk reaches, by moves left */
static const s8 mmLook[59] = {
    0, 0, 0, -1, 1, 2, 3, 4, 0, 0, 0, -1, 0, 1, 2, 3,
    0, 0, 0, -1, 0, 1, 2, 3, 0, 0, 0, -1, 1, 2, 3, 4,
    0, 0, 0, -1, 0, 1, 2, 3, 0, 0, 0, -1, 0, 1, 2, 3,
    0, 0, 0, -1, 0, 1, 3, 4, 5, 0, 0
};
#define MM_LOOK(tab, i) mmLook[(tab) - 0x801158D5 + (i)]

s32 mm_80113C7C(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s16 temp_s2;
    s32 var_v0;
    s32 var_v0_4;
    s32 var_v0_5;
    s32 var_v1;
    s8 temp_a0;
    s8 temp_v1;
    s8 temp_v1_2;
    s8 temp_v1_3;
    s8 var_a3;
    s8 var_v0_2;
    s8 var_v0_3;
    s8 var_v0_6;
    s8 var_v0_7;

    temp_s2 = DCUR();
    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_v1 = opp->clink;
    switch (temp_v1) {
    case 0:
        if (me->p.power[0] != 0) {
            var_v0 = 1;
            if (duelWalkNum < 5) {
                var_v0 = 0;
                if (opp->p.power[0] != 0) {
block_125:
                    if (duelWalkNum == 2) {
block_126:
                        return DuelRand(100) < 0x32;
                    }
                    goto block_127;
                }
                return var_v0;
            }
            temp_v1_2 = opp->cidx;
            if (temp_v1_2 != 1) {
                var_v0 = 1;
                if (duelWalkNum < 8) {
                    if (temp_v1_2 != MM_LOOK(0x801158D5, duelWalkNum)) {
                        var_v0 = 1;
                        if (duelWalkNum < 8) {
                            if (opp->cidx < (s32) MM_LOOK(0x801158D5, duelWalkNum)) {
                                if (me->p.id[0] == 8) {
                                    var_v0 = 0;
                                    if (opp->star >= 2) {
                                        goto block_18;
                                    }
                                    return var_v0;
                                }
block_18:
                                if ((me->p.id[0] != 3) || (var_v0 = 0, ((me->p.up[0] < opp->star) != 0))) {
                                    if (me->p.id[0] == 0xA) {
                                        var_v0_3 = opp->p.hp[0];
                                    } else {
block_22:
                                        var_v0_3 = opp->p.hp[1];
                                    }
block_23:
                                    if (me->p.power[0] < (var_v0_3 + opp->star)) {
                                        if ((opp->p.id[1] != 4) || (var_v0 = 1, ((me->p.power[0] < (me->star + me->p.hp[0])) != 0))) {
                                            if ((((s8) DW->turn != DW->maxTurn) | (temp_s2 == 0)) != 0) {
                                                if (opp->p.id[0] == 8) {
                                                    var_v0 = 1;
                                                    if (me->star >= 2) {
                                                        goto block_30;
                                                    }
                                                    return var_v0;
                                                }
block_30:
                                                if ((opp->p.id[0] != 3) || (var_v0 = 1, ((opp->p.up[0] < me->star) != 0))) {
                                                    if (opp->p.id[0] != 0xA) {
                                                        var_v0 = 1;
                                                        if ((me->p.hp[1] + me->star) >= opp->p.power[0]) {
                                                            goto block_34;
                                                        }
                                                        return var_v0;
                                                    }
                                                    var_v1 = me->p.hp[0] + me->star;
                                                    var_v0_2 = opp->p.power[0];
                                                    goto block_53;
                                                }
                                                return var_v0;
                                            }
block_34:
                                            var_v0 = 0;
                                            if (me->p.power[0] == 0) {
                                                var_v0 = 0;
                                                if (me->p.id[1] != 4) {
                                                    return 1;
                                                }
                                            }
                                            return var_v0;
                                        }
                                        return var_v0;
                                    }
block_124:
                                    return 0;
                                }
                                return var_v0;
                            }
                            goto block_127;
                        }
                        return var_v0;
                    }
                    var_v0 = 0;
                    if (opp->p.id[1] == 4) {
                        var_v0_2 = me->p.power[0];
                        var_v1 = me->star + me->p.hp[0];
block_53:
                        return var_v0_2 >= var_v1;
                    }
                    return var_v0;
                }
            }
            return var_v0;
        }
    default:
block_127:
        var_v0 = 1;
        return var_v0;
    case 1:
        var_v0_4 = duelWalkNum < 6;
        if (duelWalkNum < 5) {
            if (opp->cidx != MM_LOOK(0x801158E0, duelWalkNum)) {
                var_v0_4 = duelWalkNum < 6;
                goto block_43;
            }
            var_v0 = 0;
            if (opp->p.id[1] == 4) {
                var_v0_2 = me->p.power[0];
                var_v1 = me->star + me->p.hp[0];
                goto block_53;
            }
            return var_v0;
        }
block_43:
        if ((var_v0_4 == 0) || (opp->cidx < (s32) MM_LOOK(0x801158E0, duelWalkNum))) {
            if (me->p.id[0] == 8) {
                var_v0 = 0;
                if (opp->star >= 2) {
                    goto block_48;
                }
                return var_v0;
            }
block_48:
            if ((me->p.id[0] != 3) || (var_v0 = 0, ((me->p.up[0] < opp->star) != 0))) {
                if (me->p.id[0] == 0xA) {
                    var_v0_3 = opp->p.hp[0];
                } else {
                    goto block_22;
                }
                goto block_23;
            }
            return var_v0;
        }
        goto block_126;
    case 2:
        var_v0_5 = duelWalkNum < 6;
        if (duelWalkNum < 5) {
            if (opp->cidx != MM_LOOK(0x801158E8, duelWalkNum)) {
                var_v0_5 = duelWalkNum < 6;
                goto block_57;
            }
block_92:
            var_v0 = 1;
            if (opp->p.id[1] == 4) {
                return me->p.power[0] < (me->star + me->p.hp[0]);
            }
            return var_v0;
        }
block_57:
        if ((var_v0_5 == 0) || (opp->cidx < (s32) MM_LOOK(0x801158E8, duelWalkNum))) {
            if (me->p.id[0] == 8) {
                var_v0 = 1;
                if (opp->star >= 2) {
                    goto block_62;
                }
                return var_v0;
            }
block_62:
            if ((me->p.id[0] != 3) || (var_v0 = 1, ((me->p.up[0] < opp->star) != 0))) {
                if (me->p.id[0] == 0xA) {
                    var_v0_6 = opp->p.hp[0];
                } else {
                    var_v0_6 = opp->p.hp[1];
                }
                if (me->p.power[0] >= (var_v0_6 + opp->star)) {
                    return 1;
                }
                if ((opp->p.id[1] != 4) || (var_v0 = 0, ((me->p.power[0] < (me->star + me->p.hp[0])) != 0))) {
                    if ((((s8) DW->turn != DW->maxTurn) | (temp_s2 == 0)) != 0) {
                        if (opp->p.id[0] == 8) {
                            var_v0 = 0;
                            if (me->star >= 2) {
                                goto block_75;
                            }
                            return var_v0;
                        }
block_75:
                        if ((opp->p.id[0] != 3) || (var_v0 = 0, ((opp->p.up[0] < me->star) != 0))) {
                            if (opp->p.id[0] != 0xA) {
                                var_v0 = 0;
                                if ((me->p.hp[1] + me->star) >= opp->p.power[0]) {
                                    return 1;
                                }
                                return var_v0;
                            }
block_122:
                            return opp->p.power[0] < (me->p.hp[0] + me->star);
                        }
                        return var_v0;
                    }
                    goto block_127;
                }
                return var_v0;
            }
            return var_v0;
        }
        if (duelWalkNum != 2) {
            return 1;
        }
        goto block_126;
    case 3:
    case 4:
        if (duelWalkNum != 2) {
            return DuelRand(100) < 0x46;
        }
        goto block_126;
    case 5:
        var_v0 = 1;
        if (duelWalkNum >= 5) {
            var_v0 = 1;
            if (opp->p.power[0] != 0) {
                return 0;
            }
        }
        return var_v0;
    case 6:
        var_v0 = 1;
        if (duelWalkNum >= 5) {
            if (duelWalkNum < 0xA) {
                if (opp->cidx != MM_LOOK(0x80115904, duelWalkNum)) {
                    if ((duelWalkNum >= 0xA) || (opp->cidx < (s32) MM_LOOK(0x80115904, duelWalkNum))) {
                        goto block_96;
                    }
                    goto block_125;
                }
                goto block_92;
            }
block_96:
            var_a3 = me->star;
            if (me->p.id[0] == 8) {
                var_v0 = 1;
                if (opp->star >= 2) {
                    goto block_99;
                }
                return var_v0;
            }
block_99:
            if ((me->p.id[0] != 3) || (var_v0 = 1, ((me->p.up[0] < opp->star) != 0))) {
                if (me->p.id[0] == 0xA) {
                    var_v0_7 = opp->p.hp[0];
                } else {
                    var_v0_7 = opp->p.hp[1];
                }
                if (me->p.power[0] >= (var_v0_7 + opp->star)) {
                    return 1;
                }
                if (opp->p.id[1] == 4) {
                    var_v0 = 0;
                    if (me->p.power[0] < (me->star + me->p.hp[0])) {
                        temp_a0 = me->p.power[0];
                        temp_v1_3 = me->p.hp[0];
                        if (temp_v1_3 < temp_a0) {
                            var_a3 -= temp_a0 - temp_v1_3;
                        }
                        goto block_111;
                    }
                    return var_v0;
                }
block_111:
                if (duelWalkNum == 9) {
                    if (me->p.power[1] < (opp->p.hp[0] + opp->star)) {
                        var_v0 = 1;
                        if (opp->p.id[0] == 4) {
                            return me->p.power[1] < (var_a3 + me->p.hp[1]);
                        }
                        return var_v0;
                    }
                    goto block_127;
                }
                if ((((s8) DW->turn != DW->maxTurn) | (temp_s2 == 0)) != 0) {
                    if (opp->p.id[0] == 8) {
                        var_v0 = 0;
                        if (me->star >= 2) {
                            goto block_119;
                        }
                        return var_v0;
                    }
block_119:
                    if ((opp->p.id[0] != 3) || (var_v0 = 0, ((opp->p.up[0] < me->star) != 0))) {
                        if (opp->p.id[0] == 0xA) {
                            goto block_122;
                        }
                        var_v0 = 1;
                        if ((me->p.hp[1] + me->star) < opp->p.power[0]) {
                            goto block_124;
                        }
                        return var_v0;
                    }
                    return var_v0;
                }
                goto block_127;
            }
            return var_v0;
        }
        return var_v0;
    }
}

s32 mm_80114428(void)
{
    MP3DUELPLAYER *me;
    MP3DUELPLAYER *opp;
    s16 temp_s0;
    s16 temp_s2;
    s32 var_v0;
    s32 var_v0_4;
    s32 var_v0_5;
    s32 var_v1;
    s8 temp_a0;
    s8 temp_v1;
    s8 temp_v1_2;
    s8 temp_v1_3;
    s8 var_a3;
    s8 var_v0_2;
    s8 var_v0_3;
    s8 var_v0_6;
    s8 var_v0_7;

    temp_s2 = DCUR();
    temp_s0 = DCUR() ^ 1;
    me = DP(DCUR());
    opp = DP(temp_s0);
    temp_v1 = opp->clink;
    switch (temp_v1) {
    case 3:
        if (me->p.power[0] != 0) {
            var_v0 = 1;
            if (duelWalkNum < 5) {
                var_v0 = 0;
                if (opp->p.power[0] != 0) {
block_125:
                    if (duelWalkNum == 2) {
block_126:
                        return DuelRand(100) < 0x32;
                    }
                    goto block_127;
                }
                return var_v0;
            }
            temp_v1_2 = opp->cidx;
            if (temp_v1_2 != 1) {
                var_v0 = 1;
                if (duelWalkNum < 8) {
                    if (temp_v1_2 != MM_LOOK(0x801158ED, duelWalkNum)) {
                        var_v0 = 1;
                        if (duelWalkNum < 8) {
                            if (opp->cidx < (s32) MM_LOOK(0x801158ED, duelWalkNum)) {
                                if (me->p.id[0] == 8) {
                                    var_v0 = 0;
                                    if (opp->star >= 2) {
                                        goto block_18;
                                    }
                                    return var_v0;
                                }
block_18:
                                if ((me->p.id[0] != 3) || (var_v0 = 0, ((me->p.up[0] < opp->star) != 0))) {
                                    if (me->p.id[0] == 0xA) {
                                        var_v0_3 = opp->p.hp[0];
                                    } else {
block_22:
                                        var_v0_3 = opp->p.hp[1];
                                    }
block_23:
                                    if (me->p.power[0] < (var_v0_3 + opp->star)) {
                                        if ((opp->p.id[1] != 4) || (var_v0 = 1, ((me->p.power[0] < (me->star + me->p.hp[0])) != 0))) {
                                            if ((((s8) DW->turn != DW->maxTurn) | (temp_s2 == 0)) != 0) {
                                                if (opp->p.id[0] == 8) {
                                                    var_v0 = 1;
                                                    if (me->star >= 2) {
                                                        goto block_30;
                                                    }
                                                    return var_v0;
                                                }
block_30:
                                                if ((opp->p.id[0] != 3) || (var_v0 = 1, ((opp->p.up[0] < me->star) != 0))) {
                                                    if (opp->p.id[0] != 0xA) {
                                                        var_v0 = 1;
                                                        if ((me->p.hp[1] + me->star) >= opp->p.power[0]) {
                                                            goto block_34;
                                                        }
                                                        return var_v0;
                                                    }
                                                    var_v1 = me->p.hp[0] + me->star;
                                                    var_v0_2 = opp->p.power[0];
                                                    goto block_53;
                                                }
                                                return var_v0;
                                            }
block_34:
                                            var_v0 = 0;
                                            if (me->p.power[0] == 0) {
                                                var_v0 = 0;
                                                if (me->p.id[1] != 4) {
                                                    return 1;
                                                }
                                            }
                                            return var_v0;
                                        }
                                        return var_v0;
                                    }
block_124:
                                    return 0;
                                }
                                return var_v0;
                            }
                            goto block_127;
                        }
                        return var_v0;
                    }
                    var_v0 = 0;
                    if (opp->p.id[1] == 4) {
                        var_v0_2 = me->p.power[0];
                        var_v1 = me->star + me->p.hp[0];
block_53:
                        return var_v0_2 >= var_v1;
                    }
                    return var_v0;
                }
            }
            return var_v0;
        }
    default:
block_127:
        var_v0 = 1;
        return var_v0;
    case 4:
        var_v0_4 = duelWalkNum < 6;
        if (duelWalkNum < 5) {
            if (opp->cidx != MM_LOOK(0x801158F8, duelWalkNum)) {
                var_v0_4 = duelWalkNum < 6;
                goto block_43;
            }
            var_v0 = 0;
            if (opp->p.id[1] == 4) {
                var_v0_2 = me->p.power[0];
                var_v1 = me->star + me->p.hp[0];
                goto block_53;
            }
            return var_v0;
        }
block_43:
        if ((var_v0_4 == 0) || (opp->cidx < (s32) MM_LOOK(0x801158F8, duelWalkNum))) {
            if (me->p.id[0] == 8) {
                var_v0 = 0;
                if (opp->star >= 2) {
                    goto block_48;
                }
                return var_v0;
            }
block_48:
            if ((me->p.id[0] != 3) || (var_v0 = 0, ((me->p.up[0] < opp->star) != 0))) {
                if (me->p.id[0] == 0xA) {
                    var_v0_3 = opp->p.hp[0];
                } else {
                    goto block_22;
                }
                goto block_23;
            }
            return var_v0;
        }
        goto block_126;
    case 5:
        var_v0_5 = duelWalkNum < 6;
        if (duelWalkNum < 5) {
            if (opp->cidx != MM_LOOK(0x80115900, duelWalkNum)) {
                var_v0_5 = duelWalkNum < 6;
                goto block_57;
            }
block_92:
            var_v0 = 1;
            if (opp->p.id[1] == 4) {
                return me->p.power[0] < (me->star + me->p.hp[0]);
            }
            return var_v0;
        }
block_57:
        if ((var_v0_5 == 0) || (opp->cidx < (s32) MM_LOOK(0x80115900, duelWalkNum))) {
            if (me->p.id[0] == 8) {
                var_v0 = 1;
                if (opp->star >= 2) {
                    goto block_62;
                }
                return var_v0;
            }
block_62:
            if ((me->p.id[0] != 3) || (var_v0 = 1, ((me->p.up[0] < opp->star) != 0))) {
                if (me->p.id[0] == 0xA) {
                    var_v0_6 = opp->p.hp[0];
                } else {
                    var_v0_6 = opp->p.hp[1];
                }
                if (me->p.power[0] >= (var_v0_6 + opp->star)) {
                    return 1;
                }
                if ((opp->p.id[1] != 4) || (var_v0 = 0, ((me->p.power[0] < (me->star + me->p.hp[0])) != 0))) {
                    if ((((s8) DW->turn != DW->maxTurn) | (temp_s2 == 0)) != 0) {
                        if (opp->p.id[0] == 8) {
                            var_v0 = 0;
                            if (me->star >= 2) {
                                goto block_75;
                            }
                            return var_v0;
                        }
block_75:
                        if ((opp->p.id[0] != 3) || (var_v0 = 0, ((opp->p.up[0] < me->star) != 0))) {
                            if (opp->p.id[0] != 0xA) {
                                var_v0 = 0;
                                if ((me->p.hp[1] + me->star) >= opp->p.power[0]) {
                                    return 1;
                                }
                                return var_v0;
                            }
block_122:
                            return opp->p.power[0] < (me->p.hp[0] + me->star);
                        }
                        return var_v0;
                    }
                    goto block_127;
                }
                return var_v0;
            }
            return var_v0;
        }
        if (duelWalkNum != 2) {
            return 1;
        }
        goto block_126;
    case 0:
    case 1:
        if (duelWalkNum != 2) {
            return DuelRand(100) < 0x46;
        }
        goto block_126;
    case 2:
        var_v0 = 1;
        if (duelWalkNum >= 5) {
            var_v0 = 1;
            if (opp->p.power[0] != 0) {
                return 0;
            }
        }
        return var_v0;
    case 6:
        var_v0 = 1;
        if (duelWalkNum >= 5) {
            if (duelWalkNum < 0xA) {
                if (opp->cidx != MM_LOOK(0x80115904, duelWalkNum)) {
                    if ((duelWalkNum >= 0xA) || (opp->cidx < (s32) MM_LOOK(0x80115904, duelWalkNum))) {
                        goto block_96;
                    }
                    goto block_125;
                }
                goto block_92;
            }
block_96:
            var_a3 = me->star;
            if (me->p.id[0] == 8) {
                var_v0 = 1;
                if (opp->star >= 2) {
                    goto block_99;
                }
                return var_v0;
            }
block_99:
            if ((me->p.id[0] != 3) || (var_v0 = 1, ((me->p.up[0] < opp->star) != 0))) {
                if (me->p.id[0] == 0xA) {
                    var_v0_7 = opp->p.hp[0];
                } else {
                    var_v0_7 = opp->p.hp[1];
                }
                if (me->p.power[0] >= (var_v0_7 + opp->star)) {
                    return 1;
                }
                if (opp->p.id[1] == 4) {
                    var_v0 = 0;
                    if (me->p.power[0] < (me->star + me->p.hp[0])) {
                        temp_a0 = me->p.power[0];
                        temp_v1_3 = me->p.hp[0];
                        if (temp_v1_3 < temp_a0) {
                            var_a3 -= temp_a0 - temp_v1_3;
                        }
                        goto block_111;
                    }
                    return var_v0;
                }
block_111:
                if (duelWalkNum == 9) {
                    if (me->p.power[1] < (opp->p.hp[0] + opp->star)) {
                        var_v0 = 1;
                        if (opp->p.id[0] == 4) {
                            return me->p.power[1] < (var_a3 + me->p.hp[1]);
                        }
                        return var_v0;
                    }
                    goto block_127;
                }
                if ((((s8) DW->turn != DW->maxTurn) | (temp_s2 == 0)) != 0) {
                    if (opp->p.id[0] == 8) {
                        var_v0 = 0;
                        if (me->star >= 2) {
                            goto block_119;
                        }
                        return var_v0;
                    }
block_119:
                    if ((opp->p.id[0] != 3) || (var_v0 = 0, ((opp->p.up[0] < me->star) != 0))) {
                        if (opp->p.id[0] == 0xA) {
                            goto block_122;
                        }
                        var_v0 = 1;
                        if ((me->p.hp[1] + me->star) < opp->p.power[0]) {
                            goto block_124;
                        }
                        return var_v0;
                    }
                    return var_v0;
                }
                goto block_127;
            }
            return var_v0;
        }
        return var_v0;
    }
}
