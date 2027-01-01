/* MP7 port: every MP7 minigame MP4 knows about (SHARED, owned by the 4-player thread).
 * Generated from Kyle's MP7 MgDataTbl and messdata_eng.bin; mic, 8-player, Bowser, DK and
 * Camp Ukiki (m762, inside m445) are left out. Order is fixed: never insert, only append.
 * MP7MG(no, mp4 type, MP7 instpic.bin file, name in MP4's font encoding)
 * MP4 types: 0 4-player, 1 1v3, 2 2v2, 4 battle, 9 duel (new), 10 DK everyone, 11 DK solo (new, DK Space only;
 * the duel/battle thread added m769-m774 under MP7 rules; the mic thread added the ten mic games,
 * m715-m732 and m788, played with buttons through src/REL/mp7/mic/mp7mic.c).
 * Bowser games (Bowser Space only, MP7 rules; board/battle.c Mp7BowserSpace): 12 Bowser everyone (m763-m765),
 * 13 Bowser solo (m766-m768, the lander is player 0), 14 Bowser special: m786 Bowser's Lovely Lift!, MP7's
 * Solo Cruise boss, never on a Bowser Space, listed with the 1-player games in Free Play. */
#ifndef MP7MG_LIST_H
#define MP7MG_LIST_H

#define MP7MG_LIST \
    MP7MG(701, 0, 0, "Catchy\x10""Tunes") /* 4P: Catchy Tunes */ \
    MP7MG(702, 0, 1, "Bubble\x10""Brawl") /* 4P: Bubble Brawl */ \
    MP7MG(703, 0, 2, "Track\x10""and\x10""Yield") /* 4P: Track & Yield */ \
    MP7MG(704, 0, 3, "Fun\x10""Run") /* 4P: Fun Run */ \
    MP7MG(705, 0, 4, "Cointagious") /* 4P: Cointagious */ \
    MP7MG(706, 0, 5, "Snow\x10""Ride") /* 4P: Snow Ride */ \
    MP7MG(708, 0, 7, "Picture\x10""This") /* 4P: Picture This */ \
    MP7MG(709, 0, 8, "Ghost\x10""in\x10""the\x10""Hall") /* 4P: Ghost in the Hall */ \
    MP7MG(710, 0, 9, "Big\x10""Dripper") /* 4P: Big Dripper */ \
    MP7MG(711, 0, 10, "Target\x10""Tag") /* 4P: Target Tag */ \
    MP7MG(712, 0, 11, "Pokey\x10""Pummel") /* 4P: Pokey Pummel */ \
    MP7MG(713, 0, 12, "Take\x10""Me\x10""Ohm") /* 4P: Take Me Ohm */ \
    MP7MG(714, 0, 13, "Kart\x10""Wheeled") /* 4P: Kart Wheeled */ \
    MP7MG(721, 1, 19, "La\x10""Bomba") /* 1v3: La Bomba */ \
    MP7MG(722, 1, 20, "Spray\x10""Anything") /* 1v3: Spray Anything */ \
    MP7MG(723, 1, 21, "Balloonatic") /* 1v3: Balloonatic */ \
    MP7MG(724, 1, 22, "Spinner\x10""Cell") /* 1v3: Spinner Cell */ \
    MP7MG(725, 1, 23, "Think\x10""Tank") /* 1v3: Think Tank */ \
    MP7MG(726, 1, 24, "Flashfright") /* 1v3: Flashfright */ \
    MP7MG(727, 1, 25, "Coin\x3D""op\x10""Bop") /* 1v3: Coin-op Bop */ \
    MP7MG(728, 1, 26, "Easy\x10""Pickings") /* 1v3: Easy Pickings */ \
    MP7MG(733, 1, 31, "Pogo\x3D""a\x3D""Go\x3D""Go") /* 1v3: Pogo-a-Go-Go */ \
    MP7MG(734, 2, 32, "Buzzstormer") /* 2v2: Buzzstormer */ \
    MP7MG(735, 2, 33, "Tile\x10""and\x10""Error") /* 2v2: Tile and Error */ \
    MP7MG(736, 2, 34, "Battery\x10""Ram") /* 2v2: Battery Ram */ \
    MP7MG(737, 2, 35, "Cardinal\x10""Rule") /* 2v2: Cardinal Rule */ \
    MP7MG(738, 2, 36, "Ice\x10""Moves") /* 2v2: Ice Moves */ \
    MP7MG(739, 2, 37, "Bumper\x10""Crop") /* 2v2: Bumper Crop */ \
    MP7MG(740, 2, 38, "Hop\x3D""O\x3D""Matic\x10""4000") /* 2v2: Hop-O-Matic 4000 */ \
    MP7MG(741, 2, 89, "Wingin\x5C""\x10""It") /* 2v2: Wingin' It */ \
    MP7MG(742, 2, 40, "Sphere\x10""Factor") /* 2v2: Sphere Factor */ \
    MP7MG(743, 2, 41, "Herbicidal\x10""Maniac") /* 2v2: Herbicidal Maniac */ \
    MP7MG(744, 2, 42, "Pyramid\x10""Scheme") /* 2v2: Pyramid Scheme */ \
    MP7MG(745, 2, 43, "World\x10""Piece") /* 2v2: World Piece */ \
    MP7MG(746, 9, 44, "Warp\x10""Pipe\x10""Dreams") /* duel: Warp Pipe Dreams */ \
    MP7MG(747, 9, 45, "Weight\x10""for\x10""It") /* duel: Weight for It */ \
    MP7MG(748, 4, 46, "Helipopper") /* battle: Helipopper */ \
    MP7MG(749, 4, 47, "Monty\x5C""s\x10""Revenge") /* battle: Monty's Revenge */ \
    MP7MG(750, 4, 48, "Deck\x10""Hands") /* battle: Deck Hands */ \
    MP7MG(751, 9, 49, "Mad\x10""Props") /* duel: Mad Props */ \
    MP7MG(752, 9, 50, "Gimme\x10""a\x10""Sign") /* duel: Gimme a Sign */ \
    MP7MG(753, 9, 51, "Bridge\x10""Work") /* duel: Bridge Work */ \
    MP7MG(754, 9, 52, "Spin\x10""Doctor") /* duel: Spin Doctor */ \
    MP7MG(755, 9, 53, "Hip\x10""Hop\x10""Drop") /* duel: Hip Hop Drop */ \
    MP7MG(756, 4, 90, "Air\x10""Farce") /* battle: Air Farce */ \
    MP7MG(757, 4, 55, "The\x10""Final\x10""Countdown") /* battle: The Final Countdown */ \
    MP7MG(758, 9, 56, "Royal\x10""Rumpus") /* duel: Royal Rumpus */ \
    MP7MG(759, 9, 57, "Light\x10""Speed") /* duel: Light Speed */ \
    MP7MG(760, 9, 58, "Apes\x10""of\x10""Wrath") /* duel: Apes of Wrath */ \
    MP7MG(761, 9, 59, "Fish\x10""and\x10""Cheeps") /* duel: Fish & Cheeps */ \
    MP7MG(775, 2, 73, "Spider\x10""Stomp") /* 2v2: Spider Stomp */ \
    MP7MG(776, 9, 91, "Stick\x10""and\x10""Spin") /* duel: Stick and Spin */ \
   MP7MG(769, 10, 67, "Peel\x10""Out") /* DK everyone: Peel Out */ \
   MP7MG(770, 10, 68, "Bananas\x10""Faster") /* DK everyone: Bananas Faster */ \
   MP7MG(771, 10, 69, "Stump\x10""Change") /* DK everyone: Stump Change */ \
   MP7MG(772, 11, 70, "Jump\x82""\x10""Man") /* DK solo: Jump, Man */ \
   MP7MG(773, 11, 71, "Vine\x10""Country") /* DK solo: Vine Country */ \
   MP7MG(774, 11, 72, "A\x10""Bridge\x10""Too\x10""Short") /* DK solo: A Bridge Too Short */ \
    MP7MG(715, 0, 14, "Balloon\x10""Busters") /* 4P (MP7 mic game, buttons): Balloon Busters */ \
    MP7MG(716, 0, 15, "Clock\x10""Watchers") /* 4P (MP7 mic game, buttons): Clock Watchers */ \
    MP7MG(717, 0, 16, "Dart\x10""Attack") /* 4P (MP7 mic game, buttons): Dart Attack */ \
    MP7MG(719, 0, 88, "Oil\x10""Crisis") /* 4P (MP7 mic game, buttons): Oil Crisis */ \
    MP7MG(788, 0, 84, "Mathemortician") /* 4P (MP7 mic game, buttons): Mathemortician */ \
    MP7MG(720, 1, 18, "Number\x10""Crunchers") /* 1v3 (MP7 mic game, buttons): Number Crunchers */ \
    MP7MG(729, 1, 27, "Wheel\x10""of\x10""Woe") /* 1v3 (MP7 mic game, buttons): Wheel of Woe */ \
    MP7MG(730, 1, 28, "Boxing\x10""Day") /* 1v3 (MP7 mic game, buttons): Boxing Day */ \
    MP7MG(731, 1, 29, "Be\x10""My\x10""Chum\xC2") /* 1v3 (MP7 mic game, buttons): Be My Chum! */ \
    MP7MG(732, 1, 30, "StratosFEAR\xC2") /* 1v3 (MP7 mic game, buttons): StratosFEAR! */ \
    MP7MG(763, 12, 61, "Funstacle\x10""Course\xC2""") /* Bowser everyone: Funstacle Course! */ \
    MP7MG(764, 12, 62, "Funderwall\xC2""") /* Bowser everyone: Funderwall! */ \
    MP7MG(765, 12, 63, "Magmagical\x10""Journey\xC2""") /* Bowser everyone: Magmagical Journey! */ \
    MP7MG(766, 13, 64, "Tunnel\x10""of\x10""Lava\xC2""") /* Bowser solo: Tunnel of Lava! */ \
    MP7MG(767, 13, 65, "Treasure\x10""Dome\xC2""") /* Bowser solo: Treasure Dome! */ \
    MP7MG(768, 13, 66, "Slot\x3D""O\x3D""Whirl\xC2""") /* Bowser solo: Slot-O-Whirl! */ \
    MP7MG(786, 14, 83, "Bowser\x5C""s\x10""Lovely\x10""Lift\xC2""") /* Bowser special (MP7 Solo Cruise boss, Free Play only): Bowser's Lovely Lift! */ \

#define MP7MG_COUNT 75
#define MP7MG_FIRST 63 /* mgInfoTbl index of the first MP7 row (MP4 has 63 rows) */

#endif
