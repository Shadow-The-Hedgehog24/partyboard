/* Made by tools/mp10mg/make_mp10mot.py. Do not edit.
 * Mario Party 10 moves for this mod's bodies: file N of data/mp10mot_<who>.bin is move N. Frames are at 60 a
 * second and are the first character's: they differ a little from hero to hero (catalogs/<who>.csv). */
#ifndef MP10MOT_ID_H
#define MP10MOT_ID_H

/* whose archive */
#define MP10WHO_MARIO 0
#define MP10WHO_LUIGI 1
#define MP10WHO_PEACH 2
#define MP10WHO_YOSHI 3
#define MP10WHO_WARIO 4
#define MP10WHO_DONKEY 5
#define MP10WHO_DAISY 6
#define MP10WHO_WALUIGI 7
#define MP10WHO_TOAD 8
#define MP10WHO_TOADETTE 9
#define MP10WHO_BKOOPA 10
#define MP10WHO_BOWSER 11
#define MP10WHO_NUM 12

/* Mario to Waluigi, Toad and Toadette */
#define MP10MOT_APPLAUSE00 0 /* Clapping, 18 frames, loops */
#define MP10MOT_BALL_COLLIDE00 1 /* Holding a ball, bumping into someone, 31 frames */
#define MP10MOT_BALL_DMG00 2 /* Holding a ball, hit, 45 frames */
#define MP10MOT_BALL_DMG01 3 /* Holding a ball, hit 2, 75 frames */
#define MP10MOT_BALL_IDLE00 4 /* Holding a ball, waiting, 61 frames, loops */
#define MP10MOT_BALL_IDLE01 5 /* Holding a ball, waiting 2, 121 frames, loops */
#define MP10MOT_BALL_JOY00A 6 /* Holding a ball, celebrating, part 1, 110 frames */
#define MP10MOT_BALL_JOY00B 7 /* Holding a ball, celebrating, loop, 61 frames, loops */
#define MP10MOT_BALL_SORROW00A 8 /* Holding a ball, disappointed, part 1, 52 frames */
#define MP10MOT_BALL_SORROW00B 9 /* Holding a ball, disappointed, loop, 61 frames, loops */
#define MP10MOT_BALL_THROW00 10 /* Holding a ball, throwing, 25 frames */
#define MP10MOT_BALL_WALK00 11 /* Holding a ball, walking, 45 frames, loops */
#define MP10MOT_BALLOON_L_IDLE00 12 /* Pumping a balloon, waiting, to the left, 232 frames, loops */
#define MP10MOT_BALLOON_L_PUSH00 13 /* Pumping a balloon, pushing, to the left, 13 frames */
#define MP10MOT_BALLOON_R_IDLE00 14 /* Pumping a balloon, waiting, to the right, 232 frames, loops */
#define MP10MOT_BALLOON_R_PUSH00 15 /* Pumping a balloon, pushing, to the right, 13 frames */
#define MP10MOT_BALLOON_DMG00A 16 /* Pumping a balloon, hit, part 1, 45 frames */
#define MP10MOT_BALLOON_DMG00B 17 /* Pumping a balloon, hit, loop, 81 frames, loops */
#define MP10MOT_BALLOON_IDLE00 18 /* Pumping a balloon, waiting, 97 frames, loops */
#define MP10MOT_BALLOON_PUSH00 19 /* Pumping a balloon, pushing, 13 frames */
#define MP10MOT_BALLOON_SRW00A 20 /* Pumping a balloon, disappointed, part 1, 60 frames; only wario, donkey, waluigi */
#define MP10MOT_BALLOON_SRW00B 21 /* Pumping a balloon, disappointed, loop, 73 frames, loops; only wario, donkey, waluigi */
#define MP10MOT_BD_CHOICE00_B 22 /* Board car, choosing, 241 frames, loops */
#define MP10MOT_BD_CHOICE00_F 23 /* Board, choosing, 241 frames, loops */
#define MP10MOT_BD_DISAPP00_B 24 /* Board car, disappointed, 101 frames */
#define MP10MOT_BD_DMG00_B 25 /* Board car, hit, 37 frames */
#define MP10MOT_BD_DMG01_B 26 /* Board car, hit 2, 19 frames, loops */
#define MP10MOT_BD_GLAD00_B 27 /* Board car, happy, 101 frames */
#define MP10MOT_BD_GLAD01_B 28 /* Board car, happy 2, 31 frames, loops */
#define MP10MOT_BD_GROGGY00_B 29 /* Board car, dizzy, 81 frames, loops */
#define MP10MOT_BD_IDLE00_B 30 /* Board car, waiting, 121 frames, loops */
#define MP10MOT_BD_IDLE00_F 31 /* Board, waiting, 121 frames, loops */
#define MP10MOT_BD_LAND00 32 /* Board, landing, 33 frames */
#define MP10MOT_BD_PANIC00_B 33 /* Board car, panicking, 121 frames, loops */
#define MP10MOT_BD_RELIEF00_B 34 /* Board car, relieved, 101 frames */
#define MP10MOT_BD_STARTLE00A_F 35 /* Board, startled, part 1, 18 frames */
#define MP10MOT_BD_STARTLE00B_F 36 /* Board, startled, loop, 61 frames, loops */
#define MP10MOT_BD_STOOP00A_B 37 /* Board car, ducking, part 1, 18 frames */
#define MP10MOT_BD_STOOP00B_B 38 /* Board car, ducking, loop, 61 frames, loops */
#define MP10MOT_BD_STOOP01_B 39 /* Board car, ducking 2, 61 frames, loops */
#define MP10MOT_BD_SURPRISE00_B 40 /* Board car, surprised, 55 frames */
#define MP10MOT_BD_TEREMBLE00_F 41 /* Board, trembling, 241 frames, loops */
#define MP10MOT_BD_THINK00_B 42 /* Board car, thinking, 121 frames, loops */
#define MP10MOT_BDMNTN_GUTS_POSE00A 43 /* Badminton, flexing, part 1, 70 frames */
#define MP10MOT_BDMNTN_GUTS_POSE00B 44 /* Badminton, flexing, loop, 61 frames, loops */
#define MP10MOT_BDMNTN_IDLE00 45 /* Badminton, waiting, 73 frames, loops */
#define MP10MOT_BDMNTN_JOY00A 46 /* Badminton, celebrating, part 1, 110 frames */
#define MP10MOT_BDMNTN_JOY00B 47 /* Badminton, celebrating, loop, 61 frames, loops */
#define MP10MOT_BDMNTN_RUN00 48 /* Badminton, running, 33 frames, loops */
#define MP10MOT_BDMNTN_SERVE00A 49 /* Badminton, serving, part 1, 61 frames, loops */
#define MP10MOT_BDMNTN_SERVE00B 50 /* Badminton, serving, part 2, 25 frames */
#define MP10MOT_BDMNTN_SORROW00A 51 /* Badminton, disappointed, part 1, 52 frames */
#define MP10MOT_BDMNTN_SORROW00B 52 /* Badminton, disappointed, loop, 61 frames, loops */
#define MP10MOT_BDMNTN_SWING00 53 /* Badminton, swinging, 32 frames */
#define MP10MOT_BDMNTN_SWING01 54 /* Badminton, swinging 2, 38 frames */
#define MP10MOT_BDMNTN_SWING02 55 /* Badminton, swinging 3, 36 frames */
#define MP10MOT_BDMNTN_SWING03 56 /* Badminton, swinging 4, 38 frames */
#define MP10MOT_BDMNTN_SWING04 57 /* Badminton, swinging 5, 36 frames */
#define MP10MOT_BDMNTN_SWING05 58 /* Badminton, swinging 6, 51 frames */
#define MP10MOT_BINGO_IDLE00 59 /* Bingo, waiting, 121 frames, loops */
#define MP10MOT_BINGO_RELIEF00A 60 /* Bingo, relieved, part 1, 51 frames */
#define MP10MOT_BINGO_RELIEF00B 61 /* Bingo, relieved, loop, 61 frames, loops */
#define MP10MOT_BINGO_SORROW00A 62 /* Bingo, disappointed, part 1, 48 frames */
#define MP10MOT_BINGO_SORROW00B 63 /* Bingo, disappointed, loop, 61 frames, loops */
#define MP10MOT_BINGO_TREMBLE 64 /* Bingo, trembling, 25 frames, loops */
#define MP10MOT_BLINK00 65 /* Standing with arms out (face test), 351 frames, loops; only peach, yoshi, daisy */
#define MP10MOT_BLOCK_L_WALK00 66 /* Block game, walking, to the left, 19 frames, loops */
#define MP10MOT_BLOCK_R_WALK00 67 /* Block game, walking, to the right, 19 frames, loops */
#define MP10MOT_BLOCK_IDLE00 68 /* Block game, waiting, 121 frames, loops */
#define MP10MOT_BLOCK_IDLE01 69 /* Block game, waiting 2, 91 frames, loops */
#define MP10MOT_BLOCK_RUN00 70 /* Block game, running, 33 frames, loops */
#define MP10MOT_BLOCK_TRAMPLE00 71 /* Block game, stomping, 21 frames */
#define MP10MOT_BOM_IDLE00 72 /* Carrying a bomb, waiting, 61 frames, loops */
#define MP10MOT_BOM_THROW00 73 /* Carrying a bomb, throwing, 37 frames */
#define MP10MOT_BUBBLE01 74 /* Floating in a bubble 2, 121 frames, loops */
#define MP10MOT_BYE00A 75 /* Waving goodbye, part 1, 70 frames */
#define MP10MOT_BYE00B 76 /* Waving goodbye, loop, 31 frames, loops */
#define MP10MOT_BYE01 77 /* Waving goodbye 2, 70 frames; not mario */
#define MP10MOT_CANNON_FLY00 78 /* At a cannon, flying, 21 frames, loops */
#define MP10MOT_CANNON_IDLE00 79 /* At a cannon, waiting, 97 frames, loops */
#define MP10MOT_CANNON_IDLE01 80 /* At a cannon, waiting 2, 61 frames, loops */
#define MP10MOT_CANNON_RETURN00 81 /* At a cannon, returning, 81 frames */
#define MP10MOT_CANNON_SHT00 82 /* At a cannon, shooting, 25 frames */
#define MP10MOT_CANNON_SHT01 83 /* At a cannon, shooting 2, 25 frames */
#define MP10MOT_CATCH_HANG00 84 /* Caught by a crane, hanging, 121 frames, loops */
#define MP10MOT_CATCH_HANG01 85 /* Caught by a crane, hanging 2, 121 frames, loops */
#define MP10MOT_CATCH_WRIGGLE00 86 /* Caught by a crane, struggling, 37 frames, loops */
#define MP10MOT_CHAIN_JUMP00A 87 /* Chain jump, jumping, part 1, 24 frames */
#define MP10MOT_CHAIN_JUMP00B 88 /* Chain jump, jumping, loop, 49 frames, loops */
#define MP10MOT_CHASE_WIN00A 89 /* Chase, winning, part 1, 140 frames */
#define MP10MOT_CHASE_WIN00B 90 /* Chase, winning, loop, 61 frames, loops */
#define MP10MOT_CLD_DAMAGE00 91 /* Riding a cloud, hit, 27 frames */
#define MP10MOT_CLD_DAMAGE01 92 /* Riding a cloud, hit 2, 33 frames */
#define MP10MOT_CLD_GUTS00A 93 /* Riding a cloud, flexing, part 1, 70 frames */
#define MP10MOT_CLD_GUTS00B 94 /* Riding a cloud, flexing, loop, 61 frames, loops */
#define MP10MOT_CLD_IDLE00 95 /* Riding a cloud, waiting, 49 frames, loops */
#define MP10MOT_CLD_IDLE01 96 /* Riding a cloud, waiting 2, 49 frames, loops */
#define MP10MOT_CLD_IDLE02 97 /* Riding a cloud, waiting 3, 49 frames, loops */
#define MP10MOT_COLLIDE00 98 /* Bumping into someone, 30 frames */
#define MP10MOT_COLLIDE01 99 /* Bumping into someone 2, 30 frames */
#define MP10MOT_CONVEYOR_PUSH00 100 /* On a conveyor belt, pushing, 55 frames */
#define MP10MOT_CYC_ROLL00 101 /* Spinning, rolling, 2 frames, loops */
#define MP10MOT_DAMAGE00 102 /* Hit, from the front, 45 frames */
#define MP10MOT_DAMAGE00_BD 103 /* Hit, from the front, board version, 45 frames */
#define MP10MOT_DAMAGE01 104 /* Hit, from behind, 45 frames */
#define MP10MOT_DAMAGE02 105 /* Knocked onto the back, 75 frames */
#define MP10MOT_DAMAGE03 106 /* Knocked onto the front, 75 frames */
#define MP10MOT_DAMAGE04 107 /* Hit, thrown about, 27 frames */
#define MP10MOT_DICE_CATCH00 108 /* Dice, catching, 33 frames; only mario */
#define MP10MOT_DICE_IDLE00 109 /* Dice, waiting, 91 frames, loops; only mario */
#define MP10MOT_DICE_SHAKE00 110 /* Dice, shaking, 33 frames, loops; only mario */
#define MP10MOT_DICE_THROW00 111 /* Dice, throwing, 33 frames; only mario */
#define MP10MOT_DKN00 112 /* In a pipe, 31 frames */
#define MP10MOT_DKN02 113 /* In a pipe 3, 21 frames, loops */
#define MP10MOT_DKN_IN00 114 /* Diving into a pipe, 13 frames */
#define MP10MOT_DOUGHNUT_EAT00 115 /* Seated with food, taking bites, 301 frames */
#define MP10MOT_DOUGHNUT_EAT01 116 /* Seated with food, taking bites 2, 121 frames, loops */
#define MP10MOT_DOUGHNUT_IDLE00 117 /* Seated with food, waiting, 121 frames, loops */
#define MP10MOT_ELECTRIC00 118 /* Electric shock, 29 frames, loops */
#define MP10MOT_FIGHT00A 119 /* Fighting spirit, part 1, 90 frames */
#define MP10MOT_FIGHT00A_BD 120 /* Fighting spirit, part 1, board version, 90 frames */
#define MP10MOT_FIGHT00B 121 /* Fighting spirit, loop, 81 frames, loops */
#define MP10MOT_FIGHT00B_BD 122 /* Fighting spirit, loop, board version, 81 frames, loops */
#define MP10MOT_FIRE00A 123 /* Pointing ahead, part 1, 54 frames */
#define MP10MOT_FIRE00B 124 /* Pointing ahead, loop, 61 frames, loops */
#define MP10MOT_FLAT00 125 /* Squashed flat, 2 frames */
#define MP10MOT_FLAT01 126 /* Squashed, popping back, 2 frames */
#define MP10MOT_GOLF_DMG00A 127 /* Golf, hit, part 1, 44 frames */
#define MP10MOT_GOLF_DMG00B 128 /* Golf, hit, loop, 81 frames, loops */
#define MP10MOT_GOLF_DMG00C 129 /* Golf, hit, part 3, 17 frames */
#define MP10MOT_GOLF_IDLE00 130 /* Golf, waiting, 61 frames, loops */
#define MP10MOT_GOLF_SHOT00A 131 /* Golf, swinging, part 1, 44 frames */
#define MP10MOT_GOLF_SHOT00B 132 /* Golf, swinging, loop, 61 frames, loops */
#define MP10MOT_GOLF_SHOT00C 133 /* Golf, swinging, part 3, 33 frames */
#define MP10MOT_GORO_IDLE00 134 /* At a boulder, waiting, 121 frames, loops */
#define MP10MOT_GORO_PUSH00 135 /* At a boulder, pushing, 43 frames */
#define MP10MOT_GROGGY00 136 /* Dizzy, 81 frames, loops */
#define MP10MOT_GROGGY00_BD 137 /* Dizzy, board version, 81 frames, loops */
#define MP10MOT_GROGGY01 138 /* Dizzy, sitting down, 81 frames, loops */
#define MP10MOT_GROGGY02 139 /* Dizzy, then falls down, 91 frames */
#define MP10MOT_GROGGY03 140 /* Getting back up, dizzy, 59 frames */
#define MP10MOT_GROGGY04 141 /* Dizzy 5, 36 frames, loops */
#define MP10MOT_GUN_DMG00 142 /* Aiming a blaster, hit, 43 frames */
#define MP10MOT_GUN_DMG01 143 /* Aiming a blaster, hit 2, 45 frames */
#define MP10MOT_GUN_GROGGY00A 144 /* Aiming a blaster, dizzy, part 1, 91 frames */
#define MP10MOT_GUN_GROGGY00B 145 /* Aiming a blaster, dizzy, loop, 81 frames, loops */
#define MP10MOT_GUN_RUN00 146 /* Aiming a blaster, running, 33 frames, loops */
#define MP10MOT_GUN_SHT00A 147 /* Aiming a blaster, shooting, part 1, 81 frames, loops */
#define MP10MOT_GUN_SHT00B 148 /* Aiming a blaster, shooting, part 2, 41 frames */
#define MP10MOT_GUTS_POSE00A 149 /* Flexing, part 1, 70 frames */
#define MP10MOT_GUTS_POSE00B 150 /* Flexing, loop, 61 frames, loops */
#define MP10MOT_GUTS_POSE01 151 /* Flexing 2, 61 frames */
#define MP10MOT_HI_DAMAGE00 152 /* On all fours, hit, 45 frames; only donkey */
#define MP10MOT_HI_DAMAGE01 153 /* On all fours, hit 2, 45 frames; only donkey */
#define MP10MOT_HI_HIP_DROP00A 154 /* On all fours, ground pound, part 1, 10 frames; only donkey */
#define MP10MOT_HI_HIP_DROP00B 155 /* On all fours, ground pound, part 2, 17 frames; only donkey */
#define MP10MOT_HI_HIP_DROP00C 156 /* On all fours, ground pound, part 3, 37 frames; only donkey */
#define MP10MOT_HI_IDLE00 157 /* On all fours, waiting, 193 frames, loops; only donkey */
#define MP10MOT_HI_JUMP00A 158 /* On all fours, jumping, part 1, 43 frames; only donkey */
#define MP10MOT_HI_JUMP00B 159 /* On all fours, jumping, loop, 21 frames, loops; only donkey */
#define MP10MOT_HI_JUMP00C 160 /* On all fours, jumping, part 3, 33 frames; only donkey */
#define MP10MOT_HI_POSE00 161 /* On all fours, posing, 61 frames, loops; only donkey */
#define MP10MOT_HI_PUNCH00 162 /* On all fours, punching, 31 frames; only donkey */
#define MP10MOT_HI_RUN00 163 /* On all fours, running, 33 frames, loops; only donkey */
#define MP10MOT_HIP_DROP00A 164 /* Ground pound, flip, 10 frames */
#define MP10MOT_HIP_DROP00B 165 /* Ground pound, falling, 17 frames */
#define MP10MOT_HIP_DROP00C 166 /* Ground pound, landing, 31 frames */
#define MP10MOT_HIP_DROP01A 167 /* Ground pound 2, part 1, 10 frames; only peach, daisy */
#define MP10MOT_HMR_ATK00 168 /* Holding a hammer, swinging, 5 frames */
#define MP10MOT_HMR_DMG00 169 /* Holding a hammer, hit, 45 frames */
#define MP10MOT_HMR_DMG01 170 /* Holding a hammer, hit 2, 45 frames */
#define MP10MOT_HMR_DMG02 171 /* Holding a hammer, hit 3, 45 frames */
#define MP10MOT_HMR_HIT00 172 /* Holding a hammer, after a hit, 19 frames */
#define MP10MOT_HMR_IDLE00 173 /* Holding a hammer, waiting, 121 frames, loops */
#define MP10MOT_HMR_JUMP00A 174 /* Holding a hammer, jumping, part 1, 43 frames */
#define MP10MOT_HMR_JUMP00B 175 /* Holding a hammer, jumping, loop, 21 frames, loops */
#define MP10MOT_HMR_JUMP00C 176 /* Holding a hammer, jumping, part 3, 21 frames */
#define MP10MOT_HMR_MISS00 177 /* Holding a hammer, missing, 23 frames */
#define MP10MOT_HMR_PICKUP00 178 /* Holding a hammer, picking it up, 13 frames */
#define MP10MOT_HMR_RUN00 179 /* Holding a hammer, running, 33 frames, loops */
#define MP10MOT_HOV_DAMAGE00 180 /* Hovercraft, hit, 111 frames */
#define MP10MOT_HOV_GOAL00A 181 /* Hovercraft, reaching the goal, part 1, 60 frames */
#define MP10MOT_HOV_GOAL00B 182 /* Hovercraft, reaching the goal, loop, 49 frames, loops */
#define MP10MOT_HOV_L00 183 /* Hovercraft, leaning left, 19 frames */
#define MP10MOT_HOV_R00 184 /* Hovercraft, leaning right, 19 frames */
#define MP10MOT_HOV_RIDE00 185 /* Hovercraft, riding, 49 frames, loops */
#define MP10MOT_HOV_START00 186 /* Hovercraft, starting, 31 frames, loops */
#define MP10MOT_HOV_TURBO00 187 /* Hovercraft, speeding up, 31 frames */
#define MP10MOT_IDLE00 188 /* Standing, 121 frames, loops */
#define MP10MOT_IDLE00_BD 189 /* Standing, board version, 121 frames, loops */
#define MP10MOT_IDLE01 190 /* Standing 2, 121 frames, loops */
#define MP10MOT_IDLE_L00 191 /* Standing, looking left, 121 frames, loops */
#define MP10MOT_IDLE_R00 192 /* Standing, looking right, 121 frames, loops */
#define MP10MOT_JOY00A 193 /* Celebrating, part 1, 110 frames */
#define MP10MOT_JOY00B 194 /* Celebrating, loop, 61 frames, loops */
#define MP10MOT_JOY01 195 /* Celebrating 2, 121 frames */
#define MP10MOT_JOY02A 196 /* Celebrating 3, part 1, 121 frames */
#define MP10MOT_JOY02B 197 /* Celebrating 3, loop, 61 frames, loops */
#define MP10MOT_JOY03A 198 /* Celebrating 4, part 1, 121 frames; only donkey */
#define MP10MOT_JOY03B 199 /* Celebrating 4, loop, 81 frames, loops; only donkey */
#define MP10MOT_JUMP00A 200 /* Jump, take-off, 43 frames */
#define MP10MOT_JUMP00B 201 /* Jump, falling, 21 frames, loops */
#define MP10MOT_JUMP00C 202 /* Jump, landing, 21 frames */
#define MP10MOT_JUMP01A 203 /* Jump 2, take-off, 16 frames */
#define MP10MOT_JUMP01B 204 /* Jump 2, in the air, 53 frames */
#define MP10MOT_JUMP03 205 /* Jump, straight up, 81 frames */
#define MP10MOT_JUMP04 206 /* Double somersault jump, 81 frames */
#define MP10MOT_JUMP06 207 /* Running leap, 33 frames */
#define MP10MOT_JUMP07 208 /* Jump, fist up, 33 frames */
#define MP10MOT_JUMP08A 209 /* Long jump, fist up, 81 frames */
#define MP10MOT_JUMP08B 210 /* Long jump, falling, 81 frames, loops */
#define MP10MOT_JUMP_DICE00 211 /* Jumping to hit a dice block, 61 frames */
#define MP10MOT_JUMP_DICE00_BD 212 /* Jumping to hit a dice block, board version, 61 frames */
#define MP10MOT_JUMP_DICE01 213 /* Jumping to hit a dice block 2, 37 frames */
#define MP10MOT_K002_ANIM 214 /* Scene pose, 181 frames, loops; not donkey, daisy, waluigi, toad, toadette */
#define MP10MOT_KICK00 215 /* Kick, 19 frames */
#define MP10MOT_KICK01 216 /* Kick 2, 19 frames, loops */
#define MP10MOT_KICK02 217 /* Kick 3, 19 frames */
#define MP10MOT_KPJ_PANIC00 218 /* Bowser Jr. scene, panicking, 49 frames, loops */
#define MP10MOT_LADDER_L_DMG00 219 /* On a ladder, hit, to the left, 37 frames */
#define MP10MOT_LADDER_R_DMG00 220 /* On a ladder, hit, to the right, 37 frames */
#define MP10MOT_LADDER_DMG00B 221 /* On a ladder, hit, part 2, 55 frames */
#define MP10MOT_LADDER_DOWN00 222 /* On a ladder, climbing down, 25 frames, loops */
#define MP10MOT_LADDER_IDLE00 223 /* On a ladder, waiting, 61 frames, loops */
#define MP10MOT_LADDER_UP00 224 /* On a ladder, climbing up, 25 frames, loops */
#define MP10MOT_LIG_IDLE00 225 /* Holding a light, waiting, 65 frames, loops */
#define MP10MOT_LIG_RUN00 226 /* Holding a light, running, 33 frames, loops */
#define MP10MOT_LOOK00 227 /* Looking around, 241 frames, loops */
#define MP10MOT_LOTTERY_JOY00A 228 /* Lottery, celebrating, part 1, 188 frames */
#define MP10MOT_LOTTERY_JOY00B 229 /* Lottery, celebrating, loop, 92 frames, loops */
#define MP10MOT_MACHINE_L00 230 /* At a machine, to the left, 121 frames, loops */
#define MP10MOT_MACHINE_R00 231 /* At a machine, to the right, 121 frames, loops */
#define MP10MOT_MACHINE_DMG00 232 /* At a machine, hit, 19 frames, loops */
#define MP10MOT_MACHINE_IDLE00 233 /* At a machine, waiting, 121 frames, loops */
#define MP10MOT_MELON_DMG00A 234 /* Carrying a melon, hit, part 1, 47 frames */
#define MP10MOT_MELON_DMG00B 235 /* Carrying a melon, hit, loop, 81 frames, loops */
#define MP10MOT_MELON_IDLE00 236 /* Carrying a melon, waiting, 121 frames, loops */
#define MP10MOT_MELON_JOY00A 237 /* Carrying a melon, celebrating, part 1, 51 frames */
#define MP10MOT_MELON_JOY00B 238 /* Carrying a melon, celebrating, loop, 61 frames, loops */
#define MP10MOT_MELON_RUN00 239 /* Carrying a melon, running, 33 frames, loops */
#define MP10MOT_MENU_ACT00A 240 /* Menu, posing, part 1, 83 frames */
#define MP10MOT_MENU_ACT00B 241 /* Menu, posing, loop, 61 frames, loops */
#define MP10MOT_MISS00 242 /* Oops, 47 frames */
#define MP10MOT_MODE_IMAGE00 243 /* Mode screen, posing, 181 frames, loops; only mario, luigi, peach, wario */
#define MP10MOT_MODE_IMAGE01 244 /* Mode screen, posing 2, 181 frames, loops; only mario, luigi, peach, wario */
#define MP10MOT_MODE_LOSE00A 245 /* Mode screen, losing, part 1, 65 frames */
#define MP10MOT_MODE_LOSE00B 246 /* Mode screen, losing, loop, 61 frames, loops */
#define MP10MOT_MODE_WIN00A 247 /* Mode screen, winning, part 1, 173 frames */
#define MP10MOT_MODE_WIN00B 248 /* Mode screen, winning, loop, 61 frames, loops */
#define MP10MOT_NET_L_UP00A 249 /* On a net, climbing up, to the left, part 1, 17 frames */
#define MP10MOT_NET_L_UP00B 250 /* On a net, climbing up, to the left, loop, 61 frames, loops */
#define MP10MOT_NET_R_UP00A 251 /* On a net, climbing up, to the right, part 1, 17 frames */
#define MP10MOT_NET_R_UP00B 252 /* On a net, climbing up, to the right, loop, 61 frames, loops */
#define MP10MOT_NET_IDLE00 253 /* On a net, waiting, 61 frames, loops */
#define MP10MOT_PANIC00 254 /* Panicking, 37 frames, loops */
#define MP10MOT_PANIC00_BD 255 /* Panicking, board version, 37 frames, loops */
#define MP10MOT_PANIC_RUN_L00 256 /* Panicked run, to the left, 30 frames, loops */
#define MP10MOT_PANIC_RUN_R00 257 /* Panicked run, to the right, 30 frames, loops */
#define MP10MOT_PLANE_B_IDLE00 258 /* Sitting in a plane, waiting, leaning back, 61 frames, loops */
#define MP10MOT_PLANE_F_IDLE00 259 /* Sitting in a plane, waiting, leaning forward, 61 frames, loops */
#define MP10MOT_PLANE_L_IDLE00 260 /* Sitting in a plane, waiting, to the left, 61 frames, loops */
#define MP10MOT_PLANE_R_IDLE00 261 /* Sitting in a plane, waiting, to the right, 61 frames, loops */
#define MP10MOT_PLANE_DMG00 262 /* Sitting in a plane, hit, 21 frames, loops */
#define MP10MOT_PLANE_DMG01 263 /* Sitting in a plane, hit 2, 21 frames, loops */
#define MP10MOT_PLANE_GLAD00 264 /* Sitting in a plane, happy, 33 frames */
#define MP10MOT_PLANE_IDLE00 265 /* Sitting in a plane, waiting, 61 frames, loops */
#define MP10MOT_PUNCH00 266 /* Punch, 25 frames */
#define MP10MOT_PUNCH01A 267 /* Punch 2, part 1, 3 frames */
#define MP10MOT_PUNCH01B 268 /* Punch 2, loop, 31 frames, loops */
#define MP10MOT_PUNCH01C 269 /* Punch 2, part 3, 31 frames */
#define MP10MOT_PUNCH02A 270 /* Punch 3, part 1, 31 frames, loops */
#define MP10MOT_PUNCH02B 271 /* Punch 3, part 2, 15 frames */
#define MP10MOT_PUZZLE_IDLE00 272 /* Pushing a puzzle piece, waiting, 97 frames, loops */
#define MP10MOT_PUZZLE_JOY00 273 /* Pushing a puzzle piece, celebrating, 91 frames */
#define MP10MOT_PUZZLE_PUSH00 274 /* Pushing a puzzle piece, pushing, 11 frames, loops */
#define MP10MOT_RANK_1ST00A 275 /* 1st place, part 1, 150 frames */
#define MP10MOT_RANK_1ST00B 276 /* 1st place, loop, 61 frames, loops */
#define MP10MOT_RANK_2ND00A 277 /* 2nd place, part 1, 133 frames */
#define MP10MOT_RANK_2ND00B 278 /* 2nd place, loop, 61 frames, loops */
#define MP10MOT_RANK_3RD00A 279 /* 3rd place, part 1, 150 frames */
#define MP10MOT_RANK_3RD00B 280 /* 3rd place, loop, 61 frames, loops */
#define MP10MOT_RANK_4TH00A 281 /* 4th place, part 1, 107 frames */
#define MP10MOT_RANK_4TH00B 282 /* 4th place, loop, 81 frames, loops */
#define MP10MOT_READY00A 283 /* Getting ready, part 1, 29 frames */
#define MP10MOT_READY00B 284 /* Getting ready, loop, 61 frames, loops */
#define MP10MOT_RELIEF00 285 /* Relieved, 111 frames */
#define MP10MOT_RELIEF00_BD 286 /* Relieved, board version, 101 frames */
#define MP10MOT_RELIEF01 287 /* Relieved 2, 61 frames, loops */
#define MP10MOT_RESULT_FLY00 288 /* Results, flying, 241 frames, loops */
#define MP10MOT_RESULT_FLY01 289 /* Results, flying 2, 241 frames, loops */
#define MP10MOT_RESULT_SURPRISE00 290 /* Results, surprised, 60 frames */
#define MP10MOT_RIDE_IDLE00 291 /* Riding, seated, waiting, 121 frames, loops */
#define MP10MOT_RIDE_JUMP00 292 /* Riding, seated, jumping, 33 frames */
#define MP10MOT_ROLL_IDLE00 293 /* Balancing on a roller, 49 frames, loops */
#define MP10MOT_ROLL_LAND00 294 /* Landing with a flourish, 56 frames */
#define MP10MOT_RUN00 295 /* Run, 33 frames, loops */
#define MP10MOT_RUN01 296 /* Run 2, 33 frames, loops */
#define MP10MOT_SHAKE00 297 /* Shaken about, 49 frames, loops */
#define MP10MOT_SLD_L_BYE00 298 /* Sledding, waving, to the left, 31 frames, loops */
#define MP10MOT_SLD_L_TURN00 299 /* Sledding, turning, to the left, 49 frames, loops */
#define MP10MOT_SLD_R_BYE00 300 /* Sledding, waving, to the right, 31 frames, loops */
#define MP10MOT_SLD_R_TURN00 301 /* Sledding, turning, to the right, 49 frames, loops */
#define MP10MOT_SLD_DAMAGE01 302 /* Sledding, hit 2, 15 frames, loops */
#define MP10MOT_SLD_IDLE00 303 /* Sledding, waiting, 97 frames, loops */
#define MP10MOT_SLIDING00 304 /* Sliding while seated, 25 frames, loops */
#define MP10MOT_SOAP_CLASH00 305 /* Blowing bubbles, crashing, 25 frames */
#define MP10MOT_SOAP_FLY00 306 /* Blowing bubbles, flying, 91 frames */
#define MP10MOT_SOAP_IDLE00 307 /* Blowing bubbles, waiting, 121 frames, loops */
#define MP10MOT_SOAP_PANIC00 308 /* Blowing bubbles, panicking, 121 frames, loops */
#define MP10MOT_SOAP_RUN00 309 /* Blowing bubbles, running, 33 frames, loops */
#define MP10MOT_SOCCER_FEINT00 310 /* Soccer, feinting, 25 frames */
#define MP10MOT_SOCCER_KICK00 311 /* Soccer, kicking, 35 frames */
#define MP10MOT_SOCCER_SLD00 312 /* Soccer, slide tackle, 38 frames */
#define MP10MOT_SOCCER_TRAP00 313 /* Soccer, trapping the ball, 17 frames */
#define MP10MOT_SORROW00A 314 /* Sad, part 1, 52 frames */
#define MP10MOT_SORROW00B 315 /* Sad, loop, 61 frames, loops */
#define MP10MOT_SORROW01 316 /* Sad 2, 101 frames */
#define MP10MOT_SORROW02 317 /* Sad 3, 101 frames */
#define MP10MOT_STOOP00 318 /* Ducking, hands on head, 61 frames, loops */
#define MP10MOT_STOOP00_BD 319 /* Ducking, hands on head, board version, 61 frames, loops */
#define MP10MOT_SURPRISE00 320 /* Surprised, 55 frames */
#define MP10MOT_SURPRISE00_BD 321 /* Surprised, board version, 55 frames */
#define MP10MOT_SWIM00 322 /* Swimming, 25 frames, loops */
#define MP10MOT_SWIM_DMG00 323 /* In the water, hit, 45 frames */
#define MP10MOT_SWIM_FIRE00A 324 /* In the water, pointing, part 1, 31 frames */
#define MP10MOT_SWIM_FIRE00B 325 /* In the water, pointing, loop, 81 frames, loops */
#define MP10MOT_SWIM_IDLE00 326 /* In the water, waiting, 61 frames, loops */
#define MP10MOT_SWIM_JOY00 327 /* In the water, celebrating, 65 frames */
#define MP10MOT_SWIM_MISS00 328 /* In the water, missing, 61 frames */
#define MP10MOT_T_NET_IDLE00 329 /* Holding a net, waiting, 73 frames, loops */
#define MP10MOT_T_NET_RUN00 330 /* Holding a net, running, 33 frames, loops */
#define MP10MOT_T_NET_SWING00 331 /* Holding a net, swinging, 41 frames */
#define MP10MOT_TANK_F_IDLE00 332 /* Driving a tank, waiting, leaning forward, 61 frames, loops */
#define MP10MOT_TANK_L_IDLE00 333 /* Driving a tank, waiting, to the left, 61 frames, loops */
#define MP10MOT_TANK_R_IDLE00 334 /* Driving a tank, waiting, to the right, 61 frames, loops */
#define MP10MOT_TANK_DMG00 335 /* Driving a tank, hit, 25 frames */
#define MP10MOT_TANK_DMG01 336 /* Driving a tank, hit 2, 37 frames */
#define MP10MOT_TANK_GLAD00 337 /* Driving a tank, happy, 28 frames */
#define MP10MOT_TANK_IDLE00 338 /* Driving a tank, waiting, 61 frames, loops */
#define MP10MOT_TANK_SURPRISE00 339 /* Driving a tank, surprised, 37 frames */
#define MP10MOT_THINK00 340 /* Thinking, 61 frames, loops */
#define MP10MOT_THINK00_BD 341 /* Thinking, board version, 61 frames, loops */
#define MP10MOT_TIMPANI_L_BEAT00 342 /* Drumming, hitting the drum, to the left, 46 frames */
#define MP10MOT_TIMPANI_L_IDLE00 343 /* Drumming, waiting, to the left, 97 frames, loops */
#define MP10MOT_TIMPANI_R_BEAT00 344 /* Drumming, hitting the drum, to the right, 46 frames */
#define MP10MOT_TIMPANI_R_IDLE00 345 /* Drumming, waiting, to the right, 97 frames, loops */
#define MP10MOT_TIMPANI_IDLE00 346 /* Drumming, waiting, 97 frames, loops */
#define MP10MOT_TIMPANI_JOY00A 347 /* Drumming, celebrating, part 1, 110 frames */
#define MP10MOT_TIMPANI_JOY00B 348 /* Drumming, celebrating, loop, 61 frames, loops */
#define MP10MOT_TIMPANI_MISS00 349 /* Drumming, missing, 27 frames */
#define MP10MOT_TIMPANI_SORROW00A 350 /* Drumming, disappointed, part 1, 65 frames */
#define MP10MOT_TIMPANI_SORROW00B 351 /* Drumming, disappointed, loop, 61 frames, loops */
#define MP10MOT_TIMPANI_SORROW01A 352 /* Drumming, disappointed 2, part 1, 52 frames */
#define MP10MOT_TIMPANI_SORROW01B 353 /* Drumming, disappointed 2, loop, 61 frames, loops */
#define MP10MOT_TOGE_IDLE00 354 /* At a spike wall, waiting, 121 frames, loops */
#define MP10MOT_TOGE_PUSH00 355 /* At a spike wall, pushing, 25 frames */
#define MP10MOT_TRAMPLE00 356 /* Stomping, 25 frames, loops */
#define MP10MOT_TRUCK_L_00A 357 /* In a mine cart, to the left, part 1, 16 frames */
#define MP10MOT_TRUCK_L_00B 358 /* In a mine cart, to the left, loop, 61 frames, loops */
#define MP10MOT_TRUCK_R_00A 359 /* In a mine cart, to the right, part 1, 16 frames */
#define MP10MOT_TRUCK_R_00B 360 /* In a mine cart, to the right, loop, 61 frames, loops */
#define MP10MOT_TRUCK_IDLE00 361 /* In a mine cart, waiting, 121 frames, loops */
#define MP10MOT_VICTORY00A 362 /* Big victory, part 1, 148 frames */
#define MP10MOT_VICTORY00B 363 /* Big victory, loop, 81 frames, loops */
#define MP10MOT_VLY_ATTACK00A 364 /* Volleyball, spiking, part 1, 49 frames */
#define MP10MOT_VLY_ATTACK00B 365 /* Volleyball, spiking, part 2, 23 frames */
#define MP10MOT_VLY_ATTACK00C 366 /* Volleyball, spiking, part 3, 11 frames */
#define MP10MOT_VLY_MISS00 367 /* Volleyball, missing, 61 frames */
#define MP10MOT_VLY_MISS01 368 /* Volleyball, missing 2, 37 frames */
#define MP10MOT_VLY_TOSS00 369 /* Volleyball, setting the ball, 33 frames */
#define MP10MOT_VLY_TOSS01 370 /* Volleyball, setting the ball 2, 33 frames */
#define MP10MOT_VLY_TOSS_IDLE00 371 /* Volleyball, waiting to set, 73 frames, loops */
#define MP10MOT_VS00 372 /* Versus stance, 61 frames, loops */
#define MP10MOT_VS01 373 /* Versus stance 2, 61 frames, loops */
#define MP10MOT_VS_L00 374 /* Versus stance, to the left, 61 frames, loops */
#define MP10MOT_VS_L01 375 /* Versus stance, to the left 2, 61 frames, loops; only donkey */
#define MP10MOT_VS_R00 376 /* Versus stance, to the right, 61 frames, loops */
#define MP10MOT_VS_R01 377 /* Versus stance, to the right 2, 61 frames, loops; only donkey */
#define MP10MOT_WALK00 378 /* Walk, 45 frames, loops */
#define MP10MOT_WALK00_BD 379 /* Walk, board version, 45 frames, loops */
#define MP10MOT_WALK01 380 /* Walk 2, 45 frames, loops */
#define MP10MOT_WRIGGLE00 381 /* Struggling, 19 frames, loops */
#define MP10MOT_WRIGGLE00_BD 382 /* Struggling, board version, 19 frames, loops */
#define MP10MOT_WRIGGLE01 383 /* Struggling, sitting, 19 frames, loops */
#define MP10MOT_YELL00 384 /* Shouting with a jump, 71 frames */
#define MP10MOT_YELL_IDLE00 385 /* Shouting, waiting, 91 frames, loops; only wario */
#define MP10MOT_NUM 386

/* Bowser: the boards' Bowser (bkoopa) and the playable Bowser (bowser) */
#define MP10BK_BD_CHAGRINED00 0 /* Hanging on a wall, upset, 93 frames */
#define MP10BK_BD_CLIMB00 1 /* Climbing a wall, 61 frames, loops */
#define MP10BK_BD_CLIMB01 2 /* Climbing up over an edge, 61 frames */
#define MP10BK_BD_CLIMB02A 3 /* Climbing, last stretch, part 1, 65 frames */
#define MP10BK_BD_CLIMB02B 4 /* Climbing onto the top, part 2, 60 frames */
#define MP10BK_BD_CLING00A 5 /* Jump and grab a wall, part 1, 90 frames */
#define MP10BK_BD_CLING00B 6 /* Hanging on a wall, loop, 101 frames, loops */
#define MP10BK_BD_CRUSH00 7 /* Crouching slam, 60 frames */
#define MP10BK_BD_GIGANTIC00 8 /* Growing giant with a roar, 191 frames */
#define MP10BK_BD_LAUGH00 9 /* Hanging on a wall, laughing, 146 frames */
#define MP10BK_BD_POUNCE00 10 /* Leap attack from standing, 111 frames */
#define MP10BK_BD_POUNCE01 11 /* Leap attack from a wall, 81 frames */
#define MP10BK_BD_POUNCE02 12 /* Leap attack from all fours, 121 frames */
#define MP10BK_BD_POUNCE03 13 /* Wind-up and lunge, 91 frames */
#define MP10BK_BD_WHOOP00 14 /* Hanging on a wall, roaring, 127 frames */
#define MP10BK_BNG_ATTACK00 15 /* Rearing up with a roar, 176 frames */
#define MP10BK_BNG_READY00A 16 /* Reaching aside, start, 20 frames */
#define MP10BK_BNG_READY00B 17 /* Reaching aside, loop, 49 frames, loops */
#define MP10BK_BNG_READY00C 18 /* Turning back with an item held out, 85 frames */
#define MP10BK_BNG_READY00D 19 /* Holding an item out, loop, 301 frames, loops */
#define MP10BK_BNG_THROW00 20 /* Throwing with both arms, 71 frames */
#define MP10BK_CAGE00 21 /* Rattling cage bars, 73 frames, loops */
#define MP10BK_CAGE01A 22 /* Letting go of the bars, 100 frames */
#define MP10BK_CAGE01B 23 /* Standing in the cage, loop, 601 frames, loops */
#define MP10BK_CHAGRINED00 24 /* Frustrated stomp, 91 frames */
#define MP10BK_CHAGRINED01A 25 /* Lose reaction, start, 160 frames */
#define MP10BK_CHAGRINED01B 26 /* Lose reaction, shaking fists loop, 221 frames, loops */
#define MP10BK_CHAGRINED02 27 /* Frustrated stomp 2, 91 frames */
#define MP10BK_CHG_IN00 28 /* Leaping in, 71 frames */
#define MP10BK_CHG_OUT00 29 /* Leaping out, 61 frames */
#define MP10BK_CHG_RESULT00A 30 /* Result laugh, start, 10 frames */
#define MP10BK_CHG_RESULT00B 31 /* Result laugh, 191 frames, loops */
#define MP10BK_CHG_RESULT02A 32 /* Angry stamping, start, 30 frames */
#define MP10BK_CHG_RESULT02B 33 /* Angry stamping, loop, 101 frames, loops */
#define MP10BK_CHG_SIT00 34 /* Sitting, loop, 81 frames, loops */
#define MP10BK_CHG_SIT_RANK00A 35 /* Seated, leaps up overjoyed, 220 frames */
#define MP10BK_CHG_SIT_RANK00B 36 /* Overjoyed, loop, 81 frames, loops */
#define MP10BK_CHG_SIT_RANK01A 37 /* Seated, starts laughing, 50 frames */
#define MP10BK_CHG_SIT_RANK01B 38 /* Seated laugh, loop, 191 frames, loops */
#define MP10BK_CHG_SIT_RANK02A 39 /* Seated, pleased, 100 frames */
#define MP10BK_CHG_SIT_RANK02B 40 /* Seated, pleased loop, 81 frames, loops */
#define MP10BK_CHG_SIT_RANK03A 41 /* Seated, slumps, 100 frames */
#define MP10BK_CHG_SIT_RANK03B 42 /* Seated, slumped loop, 101 frames, loops */
#define MP10BK_CHG_SIT_RANK04A 43 /* Seated, furious then hides face, 90 frames */
#define MP10BK_CHG_SIT_RANK04B 44 /* Seated, face in hand loop, 101 frames, loops */
#define MP10BK_CHG_SITDOWN01 45 /* Jumping back into a seat, 171 frames */
#define MP10BK_CHG_STANDUP00 46 /* Getting up from a seat, 47 frames */
#define MP10BK_DICE00A 47 /* Holding dice up, start, 80 frames */
#define MP10BK_DICE00B 48 /* Holding dice up, loop, 81 frames, loops */
#define MP10BK_DICE01A 49 /* Dice wind-up behind him, 60 frames */
#define MP10BK_DICE01B 50 /* Dice wind-up, loop, 81 frames, loops */
#define MP10BK_DICE01C 51 /* Overarm dice throw, 78 frames */
#define MP10BK_DICE02A 52 /* Arms out for dice, start, 55 frames */
#define MP10BK_DICE02B 53 /* Arms out for dice, loop, 301 frames, loops */
#define MP10BK_DICE02C 54 /* Arms out, laughing, 186 frames */
#define MP10BK_DICE02D 55 /* Two-handed dice throw, 86 frames */
#define MP10BK_DICE03A 56 /* Looking at the dice, start, 80 frames */
#define MP10BK_DICE03B 57 /* Looking at the dice, loop, 81 frames, loops */
#define MP10BK_DICE04A 58 /* Big dice result roar and stomp, 172 frames */
#define MP10BK_DICE04B 59 /* Ready stance after the roar, loop, 81 frames, loops */
#define MP10BK_FIRE00A 60 /* Short fire breath, start, 40 frames */
#define MP10BK_FIRE00B 61 /* Fire breath, loop, 31 frames, loops */
#define MP10BK_FIRE01A 62 /* Long fire breath, start, 145 frames */
#define MP10BK_FIRE02 63 /* Quick fire puff, 47 frames */
#define MP10BK_FIRE03 64 /* Full fire breath, 181 frames */
#define MP10BK_HAM_ATTACK00A 65 /* Hammer swing, 30 frames */
#define MP10BK_HAM_ATTACK00B 66 /* Hammer held down, loop, 61 frames, loops */
#define MP10BK_HAM_ATTACK00C 67 /* Hammer lifted back up, 31 frames */
#define MP10BK_HAM_IDLE00 68 /* Hammer idle, 81 frames, loops */
#define MP10BK_HAM_LAUGH00 69 /* Hammer laugh, 146 frames */
#define MP10BK_HAM_TURN00 70 /* Hammer, turning on the spot, 55 frames, loops */
#define MP10BK_HAM_WHOOP00 71 /* Hammer roar, 117 frames */
#define MP10BK_HIPDROP00A 72 /* Ground pound, falling loop, 25 frames, loops */
#define MP10BK_HIPDROP00B 73 /* Ground pound landing, 115 frames */
#define MP10BK_IDLE00 74 /* Idle, 401 frames, loops */
#define MP10BK_IDLE01 75 /* Idle, arms out, 301 frames, loops */
#define MP10BK_IDLE02A 76 /* Raise arms into idle 2, 96 frames */
#define MP10BK_IDLE02B 77 /* Idle 2, arms forward, 601 frames, loops */
#define MP10BK_IDLE03 78 /* Low menacing idle, 401 frames, loops */
#define MP10BK_IDLE04 79 /* Low menacing laugh, 140 frames */
#define MP10BK_IDLE05 80 /* Idle 3, arms forward, 601 frames, loops */
#define MP10BK_JUMP00A 81 /* Jump, take-off, 31 frames */
#define MP10BK_JUMP00B 82 /* Jump, falling, 30 frames */
#define MP10BK_JUMP00C 83 /* Jump, landing, 21 frames */
#define MP10BK_JUMP01A 84 /* Big jump, take-off, 69 frames */
#define MP10BK_JUMP01B 85 /* Big jump, in the air, 49 frames, loops */
#define MP10BK_JUMP01C 86 /* Big jump, heavy landing, 37 frames */
#define MP10BK_JUMP02 87 /* Long crouch then jump, 121 frames */
#define MP10BK_JUMP03 88 /* High jump into ground pound, 161 frames */
#define MP10BK_LAUGH00 89 /* Laugh, 146 frames */
#define MP10BK_LAUGH01 90 /* Laugh 2, 146 frames */
#define MP10BK_MODE_IMAGE00 91 /* Prowling pose, 181 frames, loops */
#define MP10BK_PANIC00 92 /* Looking around in panic, 261 frames, loops */
#define MP10BK_PIN_HOLD00A 93 /* Lowering what he carries, 60 frames */
#define MP10BK_PIN_HOLD00B 94 /* Carrying something, loop, 61 frames, loops */
#define MP10BK_PIN_RAISE00A 95 /* Lifting something overhead, 65 frames */
#define MP10BK_PIN_RAISE00B 96 /* Holding it overhead, loop, 61 frames, loops */
#define MP10BK_RESULT00 97 /* Win spin and stomp, 119 frames */
#define MP10BK_RESULT01A 98 /* Lose reaction, start, 206 frames */
#define MP10BK_RESULT01B 99 /* Lose reaction, loop, 221 frames, loops */
#define MP10BK_RESULT02A 100 /* Win roar, start, 145 frames */
#define MP10BK_RESULT02B 101 /* Win roar, loop, 186 frames, loops */
#define MP10BK_RLT_LOOK00 102 /* Watching a roulette, 401 frames, loops */
#define MP10BK_RLT_READY00A 103 /* Grabbing a roulette wheel, 80 frames */
#define MP10BK_RLT_READY00B 104 /* Holding a roulette wheel, loop, 101 frames, loops */
#define MP10BK_RLT_ROT00 105 /* Spinning a roulette, 85 frames */
#define MP10BK_RLT_ROT01 106 /* Spinning a roulette hard, 90 frames */
#define MP10BK_RLT_STOP00A 107 /* Roulette stops, start, 60 frames */
#define MP10BK_RLT_STOP00B 108 /* Roulette stops, loop, 81 frames, loops */
#define MP10BK_ROLL_IDLE00 109 /* Hand on a drum, loop, 101 frames, loops */
#define MP10BK_ROLL_IDLE01 110 /* Hand raised at a drum, loop, 101 frames, loops */
#define MP10BK_ROLL_OP00 111 /* Big swipe at a drum, 91 frames */
#define MP10BK_ROLL_ROT00 112 /* Rolling a drum one way, 16 frames */
#define MP10BK_ROLL_ROT01 113 /* Rolling a drum the other way, 16 frames */
#define MP10BK_ROLL_STOP00A 114 /* Lean back and look, start, 40 frames */
#define MP10BK_ROLL_STOP00B 115 /* Lean back and look, loop, 61 frames, loops */
#define MP10BK_ROLL_STOP00C 116 /* Lean back and look, end, 31 frames */
#define MP10BK_RUN00A 117 /* Run, first half, 16 frames */
#define MP10BK_RUN00B 118 /* Run, second half, 17 frames */
#define MP10BK_SEL_IDLE00 119 /* Menu idle, 401 frames, loops */
#define MP10BK_SEL_IDLE01 120 /* Menu idle 2, 401 frames, loops */
#define MP10BK_SEL_IDLE02 121 /* Menu idle 3, 101 frames, loops */
#define MP10BK_SEL_WHOOP00 122 /* Menu roar, 69 frames */
#define MP10BK_SLT_LEVER00 123 /* Pulling a lever, 101 frames */
#define MP10BK_SWIM00 124 /* Swim stroke, 121 frames, loops */
#define MP10BK_SWIM01 125 /* Swim stroke 2, 97 frames, loops */
#define MP10BK_SWIM02 126 /* Swimming, loop, 161 frames, loops */
#define MP10BK_SWIM03 127 /* Treading water, 181 frames, loops */
#define MP10BK_SWIM_LAND00 128 /* Landing after a swim, 75 frames */
#define MP10BK_SWIM_WHOOP00 129 /* Swim roar, 161 frames */
#define MP10BK_TANK_B00 130 /* Driving, backwards, 121 frames, loops */
#define MP10BK_TANK_F00 131 /* Driving, forwards, 121 frames, loops */
#define MP10BK_TANK_L00 132 /* Driving, left, 121 frames, loops */
#define MP10BK_TANK_R00 133 /* Driving, right, 121 frames, loops */
#define MP10BK_TANK_DAMAGE00 134 /* Driving, hit, 30 frames */
#define MP10BK_TANK_DAMAGE01 135 /* Driving, hit hard, 56 frames */
#define MP10BK_TANK_DAMAGE02 136 /* Driving, knocked back, 40 frames */
#define MP10BK_TANK_DAMAGE_B00 137 /* Driving backwards, hit, 30 frames */
#define MP10BK_TANK_DAMAGE_F00 138 /* Driving forwards, hit, 30 frames */
#define MP10BK_TANK_DAMAGE_L00 139 /* Driving left, hit, 30 frames */
#define MP10BK_TANK_DAMAGE_R00 140 /* Driving right, hit, 30 frames */
#define MP10BK_TANK_IDLE00 141 /* Driving, idle, 161 frames, loops */
#define MP10BK_TANK_LAUGH00 142 /* Driving, laugh, 181 frames, loops */
#define MP10BK_TANK_PANIC00 143 /* Driving, panic, 121 frames, loops */
#define MP10BK_TANK_READY00 144 /* Taking the controls, 61 frames */
#define MP10BK_TANK_WHOOP00 145 /* Driving, roar, 177 frames */
#define MP10BK_THREAT00 146 /* Looming, 401 frames, loops */
#define MP10BK_THREAT01 147 /* Looming, arms raised, 601 frames, loops */
#define MP10BK_THREAT02 148 /* Looming, taking swipes, 320 frames, loops */
#define MP10BK_THREAT03 149 /* Looming, roar, 177 frames */
#define MP10BK_TOW_CLIMB00A 150 /* Tower climb, reach one side, 50 frames */
#define MP10BK_TOW_CLIMB00B 151 /* Tower climb, hold one side, 49 frames, loops */
#define MP10BK_TOW_CLIMB01A 152 /* Tower climb, reach other side, 50 frames */
#define MP10BK_TOW_CLIMB01B 153 /* Tower climb, hold other side, 49 frames, loops */
#define MP10BK_TOW_CLING00 154 /* Jump onto a tower, 120 frames */
#define MP10BK_TOW_WHOOP00 155 /* Tower roar, 177 frames */
#define MP10BK_TURN00 156 /* Turning on the spot, 55 frames, loops */
#define MP10BK_TURN01A 157 /* Turning sideways, 80 frames */
#define MP10BK_TURN01B 158 /* Facing sideways, loop, 81 frames, loops */
#define MP10BK_TURN02 159 /* Turning, arms out, 55 frames, loops */
#define MP10BK_TURN03 160 /* Turning, crouched, 55 frames, loops */
#define MP10BK_TURN04 161 /* Turning, arms forward, 55 frames, loops */
#define MP10BK_VS00A 162 /* Versus intro roar and stomp, 171 frames */
#define MP10BK_VS00B 163 /* Versus stance, loop, 81 frames, loops */
#define MP10BK_VS00C 164 /* Versus stance 2, loop, 61 frames, loops */
#define MP10BK_VS01 165 /* Versus stance 3, loop, 161 frames, loops */
#define MP10BK_WALK00 166 /* Walk, 61 frames, loops */
#define MP10BK_WALK01 167 /* Slow walk, 121 frames, loops */
#define MP10BK_WALK02A 168 /* Single step, part 1, 23 frames */
#define MP10BK_WALK02B 169 /* Single step, part 2, 21 frames */
#define MP10BK_WALK02C 170 /* Single step, part 3, 24 frames */
#define MP10BK_WALK02D 171 /* Single step, part 4, 22 frames */
#define MP10BK_WALK03A 172 /* Slow step, one foot, 50 frames */
#define MP10BK_WALK03B 173 /* Slow step, other foot, 50 frames */
#define MP10BK_WALK04A 174 /* Starting to walk, 35 frames */
#define MP10BK_WALK04B 175 /* Starting to walk, part 2, 25 frames */
#define MP10BK_WHOOP00 176 /* Roar, 177 frames */
#define MP10BK_WHOOP01 177 /* Tall roar, 117 frames */
#define MP10BK_WIN00A 178 /* Big win celebration, 380 frames */
#define MP10BK_WIN00B 179 /* Win pose, loop, 101 frames, loops */
#define MP10BK_WIN01 180 /* Win pose 2, loop, 101 frames, loops */
#define MP10BK_WRIGGLE00 181 /* Struggling, held in the air, 37 frames, loops */
#define MP10BK_NUM 182

#endif
