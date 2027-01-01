/* MP2 port: every MP2 minigame MP4 knows about. Rows follow the MP3 rows in mgInfoTbl
 * (MP2MG_FIRST on). Order is fixed: never insert, only append.
 * Generated from tools/n64mg/mp2_catalog.json via tools/n64mg/gen_mg_lists.py.
 * MP2MG(no, type, pic, name)
 */
#ifndef MP2MG_LIST_H
#define MP2MG_LIST_H

#include "mp3/mp3mg_list.h"


#define MP2MG_LIST \
    MP2MG(241, 0, 53, "Totem\x10Pole\x10Pound") /* 4P: Totem Pole Pound (MP2 ovl 0x29) */ \
    MP2MG(201, 5, 0, "BOWSER\x10Slots") /* Item: BOWSER Slots (MP2 ovl 0x01) */ \
    MP2MG(202, 5, 1, "Roll\x10Out\x10the\x10""Barrels") /* Item: Roll Out the Barrels (MP2 ovl 0x02) */ \
    MP2MG(203, 5, 2, "Coffin\x10""Congestion") /* Item: Coffin Congestion (MP2 ovl 0x03) */ \
    MP2MG(204, 5, 3, "Hammer\x10Slammer") /* Item: Hammer Slammer (MP2 ovl 0x04) */ \
    MP2MG(205, 5, 4, "Give\x10Me\x10""a\x10""Brake\xC2") /* Item: Give Me a Brake! (MP2 ovl 0x05) */ \
    MP2MG(206, 5, 5, "Mallet\x3DGo\x3DRound") /* Item: Mallet-Go-Round (MP2 ovl 0x06) */ \
    MP2MG(207, 4, 6, "Grab\x10""Bag") /* Battle: Grab Bag (MP2 ovl 0x07) */ \
    MP2MG(208, 0, 41, "Lava\x10Tile\x10Isle") /* 4P: Lava Tile Isle (MP2 ovl 0x08) */ \
    MP2MG(209, 4, 7, "Bumper\x10""Balloon\x10""Cars") /* Battle: Bumper Balloon Cars (MP2 ovl 0x09) */ \
    MP2MG(210, 4, 8, "Rakin\x5C\x10\x5C""em\x10In") /* Battle: Rakin' 'em In (MP2 ovl 0x0A) */ \
    MP2MG(211, 4, 9, "Day\x10""at\x10the\x10Races") /* Battle: Day at the Races (MP2 ovl 0x0B) */ \
    MP2MG(212, 0, 42, "Hot\x10Rope\x10Jump") /* 4P: Hot Rope Jump (MP2 ovl 0x0C) */ \
    MP2MG(213, 4, 19, "Hot\x10""BOB\x3DOMB") /* Battle: Hot BOB-OMB (MP2 ovl 0x0D) */ \
    MP2MG(214, 1, 20, "Bowl\x10Over") /* 1v3: Bowl Over (MP2 ovl 0x0E) */ \
    MP2MG(215, 1, 23, "Rainbow\x10Run") /* 1v3: Rainbow Run (MP2 ovl 0x0F) */ \
    MP2MG(216, 1, 24, "Crane\x10Game") /* 1v3: Crane Game (MP2 ovl 0x10) */ \
    MP2MG(217, 1, 25, "Move\x10to\x10the\x10Music") /* 1v3: Move to the Music (MP2 ovl 0x11) */ \
    MP2MG(218, 1, 26, "BOB\x3DOMB\x10""Barrage") /* 1v3: BOB-OMB Barrage (MP2 ovl 0x12) */ \
    MP2MG(219, 1, 27, "Look\x10""Away") /* 1v3: Look Away (MP2 ovl 0x13) */ \
    MP2MG(220, 1, 28, "Shock\x10""Drop\x10or\x10Roll") /* 1v3: Shock Drop or Roll (MP2 ovl 0x14) */ \
    MP2MG(221, 1, 29, "Lights\x10Out") /* 1v3: Lights Out (MP2 ovl 0x15) */ \
    MP2MG(222, 1, 30, "Filet\x10Relay") /* 1v3: Filet Relay (MP2 ovl 0x16) */ \
    MP2MG(223, 1, 31, "Archer\x3Dival") /* 1v3: Archer-ival (MP2 ovl 0x17) */ \
    MP2MG(224, 2, 32, "TOAD\x10""Bandstand") /* 2v2: TOAD Bandstand (MP2 ovl 0x18) */ \
    MP2MG(225, 2, 33, "Bobsled\x10Run") /* 2v2: Bobsled Run (MP2 ovl 0x19) */ \
    MP2MG(226, 2, 34, "Handcar\x10Havoc") /* 2v2: Handcar Havoc (MP2 ovl 0x1A) */ \
    MP2MG(227, 2, 35, "Balloon\x10""Burst") /* 2v2: Balloon Burst (MP2 ovl 0x1B) */ \
    MP2MG(228, 2, 36, "Sky\x10Pilots") /* 2v2: Sky Pilots (MP2 ovl 0x1C) */ \
    MP2MG(229, 2, 37, "Speed\x10Hockey") /* 2v2: Speed Hockey (MP2 ovl 0x1D) */ \
    MP2MG(230, 2, 38, "Cake\x10""Factory") /* 2v2: Cake Factory (MP2 ovl 0x1E) */ \
    MP2MG(231, 2, 39, "Dungeon\x10""Dash") /* 2v2: Dungeon Dash (MP2 ovl 0x1F) */ \
    MP2MG(232, 2, 40, "Magnet\x10""Carta") /* 2v2: Magnet Carta (MP2 ovl 0x20) */ \
    MP2MG(233, 4, 10, "Face\x10Lift") /* Battle: Face Lift (MP2 ovl 0x21) */ \
    MP2MG(234, 0, 43, "Shell\x10Shocked") /* 4P: Shell Shocked (MP2 ovl 0x22) */ \
    MP2MG(235, 4, 16, "Crazy\x10""Cutters") /* Battle: Crazy Cutters (MP2 ovl 0x23) */ \
    MP2MG(236, 0, 46, "TOAD\x10in\x10the\x10""Box") /* 4P: TOAD in the Box (MP2 ovl 0x24) */ \
    MP2MG(237, 0, 47, "Mecha\x3DMarathon") /* 4P: Mecha-Marathon (MP2 ovl 0x25) */ \
    MP2MG(238, 0, 48, "Roll\x10""Call") /* 4P: Roll Call (MP2 ovl 0x26) */ \
    MP2MG(239, 0, 51, "Abandon\x10Ship") /* 4P: Abandon Ship (MP2 ovl 0x27) */ \
    MP2MG(240, 0, 52, "Platform\x10Peril") /* 4P: Platform Peril (MP2 ovl 0x28) */ \
    MP2MG(242, 0, 54, "Bumper\x10""Balls") /* 4P: Bumper Balls (MP2 ovl 0x2A) */ \
    MP2MG(243, 0, 57, "Bombs\x10""Away") /* 4P: Bombs Away (MP2 ovl 0x2B) */ \
    MP2MG(244, 0, 58, "Tipsy\x10Tourney") /* 4P: Tipsy Tourney (MP2 ovl 0x2C) */ \
    MP2MG(245, 0, 59, "Honeycomb\x10Havoc") /* 4P: Honeycomb Havoc (MP2 ovl 0x2D) */ \
    MP2MG(246, 0, 60, "Hexagon\x10Heat") /* 4P: Hexagon Heat (MP2 ovl 0x2E) */ \
    MP2MG(247, 0, 61, "Skateboard\x10Scamper") /* 4P: Skateboard Scamper (MP2 ovl 0x2F) */ \
    MP2MG(248, 0, 62, "Slot\x10""Car\x10""Derby") /* 4P: Slot Car Derby (MP2 ovl 0x30) */ \
    MP2MG(249, 0, 65, "Shy\x10Guy\x10Says") /* 4P: Shy Guy Says (MP2 ovl 0x31) */ \
    MP2MG(250, 0, 66, "Sneak\x10\x5Cn\x5C\x10Snore") /* 4P: Sneak 'n' Snore (MP2 ovl 0x32) */ \
    MP2MG(251, 5, 67, "Driver\x5Cs\x10""Ed") /* Special: Driver's Ed (MP2 ovl 0x33) */ \
    MP2MG(253, 2, 79, "Looney\x10Lumberjacks") /* 2v2: Looney Lumberjacks (MP2 ovl 0x35) */ \
    MP2MG(254, 0, 80, "Dizzy\x10""Dancing") /* 4P: Dizzy Dancing (MP2 ovl 0x36) */ \
    MP2MG(255, 0, 81, "Tile\x10""Driver") /* 4P: Tile Driver (MP2 ovl 0x37) */ \
    MP2MG(256, 1, 82, "Quicksand\x10""Cache") /* 1v3: Quicksand Cache (MP2 ovl 0x38) */ \
    MP2MG(257, 4, 83, "BOWSER\x5Cs\x10""Big\x10""Blast") /* Battle: BOWSER's Big Blast (MP2 ovl 0x39) */ \
    MP2MG(258, 2, 84, "Torpedo\x10Targets") /* 2v2: Torpedo Targets (MP2 ovl 0x3A) */ \
    MP2MG(259, 2, 85, "Destruction\x10""Duet") /* 2v2: Destruction Duet (MP2 ovl 0x3B) */ \
    MP2MG(260, 0, 88, "Deep\x10Sea\x10Salvage") /* 4P: Deep Sea Salvage (MP2 ovl 0x3C) */ \
    MP2MG(263, 9, 72, "Quick\x10""Draw\x10""Corks") /* Duel: Quick Draw Corks (MP2 ovl 0x3F) */ \
    MP2MG(266, 9, 73, "Saber\x10Slashes") /* Duel: Saber Slashes (MP2 ovl 0x42) */ \
    MP2MG(268, 9, 74, "Mushroom\x10""Brew") /* Duel: Mushroom Brew (MP2 ovl 0x44) */ \
    MP2MG(270, 9, 75, "Time\x10""Bomb") /* Duel: Time Bomb (MP2 ovl 0x46) */ \
    MP2MG(272, 9, 76, "Psychic\x10Safari") /* Duel: Psychic Safari (MP2 ovl 0x48) */ \
    MP2MG(274, 9, 77, "Rock\x82\x10Paper\x82\x10MARIO") /* Duel: Rock, Paper, MARIO (MP2 ovl 0x4A) */ \

#define MP2MG_TEXT_LIST \
    MP2MGTEXT(241, \
        "It\x5Cs\x10""a\x10race\x10to\x10see\x10who\x5Cll\x10""be\x10the\x0A""first\x10to\x10use\x10Hip\x10""Drops\x10to\x10pound\x0Athe\x10Totem\x10""Bros\x85\x10into\x10the\x10ground\x85", \
        "\x0E\x03\x10\x3F\x10\x0E\x03\x10Hip\x10""Drop", \
        0, \
        "The\x10higher\x10you\x10jump\x10when\x0AHip\x10""Dropping\x82\x10the\x10harder\x10you\x5Cll\x0Apound\x85") \
    MP2MGTEXT(201, \
        "It\x10takes\x10well\x3Dtimed\x10jumps\x10to\x10line\x0Aup\x10""3\x10of\x10""a\x10kind\x85\x0AMatch\x10them\x10up\x10to\x10win\xC2", \
        "\x0E\x03\x10Jump", \
        0, \
        "There\x10""are\x10""always\x10""2\x10of\x10one\x10kind\x0Ain\x10""a\x10row\x10on\x10""each\x10""block\x85\x0AWatch\x10""closely\x10when\x10jumping\x85\x0AYou\x10miss\x10if\x10you\x10""don\x5Ct\x10get\x10""3\x85") \
    MP2MGTEXT(202, \
        "They\x5Cre\x10rolling\x10out\x10the\x10""barrels\xC2\x0A""All\x10you\x10have\x10to\x10""do\x10is\x10""break\x10open\x0Athe\x10one\x10with\x10the\x10Item\x10you\x10want\xC2", \
        "\x0E\x01\x10Move\x0A\x0E\x03\x10Jump\x0A\x0E\x04\x10""Attack\x0A\x0E\x03\x10\x3F\x10\x0E\x03\x10Hip\x10""Drop", \
        0, \
        "Keep\x10your\x10""eyes\x10on\x10the\x10""barrel\x0A""containing\x10the\x10Item\x10you\x10want\x85\x0AIf\x10you\x10pick\x10the\x10one\x10with\x10""Baby\x0A""Bowser\x10inside\x82\x10you\x10miss\xC2") \
    MP2MGTEXT(203, \
        "The\x10""coffins\x10open\x10""and\x10""close\x82\x0Arevealing\x10the\x10Items\x10inside\x85\x0AOpen\x10one\x82\x10if\x10you\x10""dare\xC2", \
        "\x0E\x01\x10Move\x0A\x0E\x03\x10Jump\x0A\x0E\x04\x10""Attack\x0A\x0E\x03\x10\x3F\x10\x0E\x03\x10Hip\x10""Drop", \
        0, \
        "Pay\x10""close\x10""attention\x10to\x10where\x10the\x0AItem\x10you\x10""crave\x10has\x10moved\x85\x0A""Don\x5Ct\x10open\x10""Baby\x10""Bowser\x5Cs\x10""coffin\xC2") \
    MP2MGTEXT(204, \
        "Use\x10the\x10might\x10of\x10the\x10hammer\x10to\x0Alaunch\x10the\x10shuttle\x10to\x10the\x10Item\x0Ayou\x10want\x85", \
        "\x0E\x03\x10\x5DRepeatedly\x5E\x10Raise\x10Hammer\x0A\x0E\x04\x10""Drop\x10Hammer", \
        0, \
        "If\x10you\x10raise\x10the\x10hammer\x10too\x10high\x82\x0Athe\x10shuttle\x10will\x10get\x10""bounced\x10""back\x0A""by\x10""a\x10spring\x85\x10If\x10it\x10stops\x10""at\x10""Baby\x0A""Bowser\x82\x10you\x10miss\xC2") \
    MP2MGTEXT(205, \
        "Pull\x10the\x10""brake\x10to\x10stop\x10the\x10""circling\x0Alocomotive\x10""and\x10get\x10the\x10Item\x10that\x0Astops\x10in\x10""front\x10of\x10you\x85", \
        "\x0E\x03\x10Pull\x10""Brake", \
        0, \
        "The\x10locomotive\x10won\x5Ct\x10stop\x0Aimmediately\x10when\x10the\x10""brake\x10is\x0Apulled\x85\x10Keep\x10in\x10mind\x10that\x10it\x0A""coasts\x10to\x10""a\x10stop\x85") \
    MP2MGTEXT(206, \
        "Blocks\x10spin\x10""around\x10""and\x10""around\xC2\x0AUse\x10the\x10hammer\x10to\x10hit\x10""2\x10""blocks\x0A""and\x10knock\x10""an\x10Item\x10""down\x85", \
        "\x0E\x03\x10Swing\x10Hammer", \
        0, \
        "Each\x10time\x10you\x10hit\x10""a\x10""block\x82\x10the\x0Aremaining\x10ones\x10spin\x10""faster\x10""and\x0A""faster\x85\x0AWatch\x10your\x10timing\xC2\x10""Don\x5Ct\x10rush\xC2") \
    MP2MGTEXT(207, \
        "It\x5Cs\x10""a\x10Mushroom\x10Grab\x10""Bag\xC2\x0AGrab\x10opponents\x5C\x10""bags\x10""and\x10pull\x0Amushrooms\x10out\x10""by\x10pressing\x10the\x0A\x0E\x04\x10""Button\x10repeatedly\xC2", \
        "\x0E\x01\x10Move\x10\x0E\x03\x10Jump\x0A\x0E\x04\x10Grab\x10""Bag\x0A""After\x10Grabbing\x10Steal\x0AIf\x10Grabbed\x10Shake\x10""Free", \
        0, \
        "Someone\x5Cs\x10""bag\x10has\x10""a\x10Gold\x10Mushroom\x0Ain\x10it\x10that\x5Cs\x10worth\x10""3\x10normal\x10ones\xC2\x0AGo\x10""for\x10the\x10gold\xC2") \
    MP2MGTEXT(208, \
        "Battle\x10your\x10opponents\x10""atop\x0Athe\x10Grindel\x10tiles\x10to\x10knock\x10them\x10off\x0Athe\x10""floating\x10isle\x85\x0ALast\x10one\x10standing\x10wins\xC2", \
        "\x0E\x01\x10Move\x0A\x0E\x03\x10Jump\x0A\x0E\x04\x10""Attack\x0A\x0E\x03\x10\x3F\x10\x0E\x03\x10Hip\x10""Drop", \
        0, \
        "When\x10the\x10Grindels\x10wobble\x82\x10they\x5Cre\x0A""about\x10to\x10move\x82\x10so\x10move\x10yourself\x0Ato\x10safety\xC2") \
    MP2MGTEXT(209, \
        "Use\x10your\x10""car\x5Cs\x10spiked\x10""front\x10to\x0A""burst\x10opponents\x5C\x10""balloons\xC2\x0ATilt\x10your\x10\x0E\x01\x10up\x10to\x10move\x10""forward\x0A""and\x10""down\x10to\x10move\x10""backward\x85", \
        "\x0E\x01\x10Up\x10\x7B\x10Move\x10""Forward\x0A""Down\x10\x7B\x10Move\x10""Backward\x0ALeft\x5FRight\x10\x7B\x10""Change\x10""Direction", \
        0, \
        "Tilt\x10your\x10\x0E\x01\x10to\x10the\x10side\x10to\x10""change\x0A""direction\x85\x0AOnce\x10you\x10master\x10the\x10""controls\x82\x0A""bursting\x10""balloons\x10is\x10""a\x10""breeze\xC2") \
    MP2MGTEXT(210, \
        "Many\x10Mushrooms\x10sit\x10""atop\x10the\x0Aspinning\x10stump\x85\x0AUse\x10your\x10""crane\x10to\x10rake\x10in\x10""as\x0Amany\x10""as\x10you\x10""can\xC2", \
        "\x0E\x03\x10Move\x10""Crane\x10""Arm", \
        0, \
        "Gold\x10Mushrooms\x10""are\x10worth\x0A""3\x10normal\x10Mushrooms\x82\x10""but\x0APoison\x10Purple\x10Mushrooms\x10""are\x0Aworth\x10MINUS\x10""3\x10Mushrooms\xC2") \
    MP2MGTEXT(211, \
        "The\x10race\x10is\x10""about\x10to\x10""begin\xC2\x0APick\x10the\x10""character\x10you\x10think\x10will\x0Areach\x10the\x10""finish\x10line\x10""first\x85\x85\x85\x0A""And\x10they\x5Cre\x10off\xC2", \
        "\x0E\x01\x10Select\x10""Character\x0A\x0E\x03\x10""Confirm", \
        0, \
        "Just\x10""because\x10""a\x10""character\x10is\x0A""ahead\x10""doesn\x5Ct\x10mean\x10it\x10will\x10win\x85\x85\x85\x0AWatch\x10out\x10""for\x10""come\x3D""from\x3D""behind\x0Avictories\xC2") \
    MP2MGTEXT(212, \
        "The\x10""flaming\x10Podoboo\x10rope\x10spins\x0A""and\x10spins\x85\x0AJump\x10the\x10rope\x10without\x10touching\x0A""a\x10Podoboo\x85", \
        "\x0E\x03\x10Jump", \
        0, \
        "The\x10rope\x10""can\x10suddenly\x10speed\x10up\x0Aor\x10slow\x10""down\x85\x0AWatch\x10the\x10""flame\x10to\x10""avoid\x10the\x10heat\x85") \
    MP2MGTEXT(213, \
        "Don\x5Ct\x10let\x10the\x10""Bob\x3Domb\x10""blow\x10up\x10in\x0Ayour\x10hands\x10or\x10you\x5Cre\x10out\x85\x0AThe\x10last\x10one\x10standing\x10is\x10the\x10winner\x85", \
        "\x0E\x01\x10Pass\x10""Direction\x0A\x0E\x03\x10Throw\x10""Bob\x3Domb\x0A\x0E\x04\x10""Catch\x10""Bob\x3Domb", \
        0, \
        "If\x10you\x10""don\x5Ct\x10press\x10the\x10\x0E\x04\x10""Button\x0A""at\x10the\x10right\x10moment\x82\x10you\x5Cll\x10""drop\x0Athe\x10""Bob\x3Domb\xC2\x10If\x10you\x10""catch\x10it\x82\x0Ayou\x10""can\x10pass\x10it\x10off\x10right\x10""away\xC2") \
    MP2MGTEXT(214, \
        "Go\x10""bowling\x10with\x10""a\x10Koopa\x10shell\xC2\x0AYou\x10win\x10if\x10you\x10knock\x10""down\x10""all\x10your\x0A""bowling\x10pin\x10rivals\x85\x0AYou\x10get\x10to\x10""bowl\x10with\x10""2\x10shells\xC2", \
        "\x1F\x01\x0A\x0E\x01\x10Move\x10Left\x10or\x10Right\x0ASpin\x10Shell\x0A\x0E\x03\x10Throw\x10Shell", \
        "\x1F\x02\x10\x1F\x03\x10\x1F\x04\x0A\x0E\x01\x10""Direction\x0A\x0E\x03\x10Jump", \
        "Bowling\x10pin\x10players\x10should\x10watch\x0Awhere\x10the\x10shell\x10is\x10spinning\x10to\x82\x0Athen\x10try\x10to\x10get\x10out\x10of\x10the\x10way\xC2") \
    MP2MGTEXT(215, \
        "Keep\x10your\x10""eyes\x10on\x10your\x10goal\x10""as\x0Ayou\x10run\x10the\x10rainbow\x10""bridge\xC2\x0APlayers\x10in\x10the\x10""clouds\x10will\x10try\x10to\x0Aknock\x10you\x10off\x10with\x10""cannonballs\xC2", \
        "\x1F\x01\x0A\x0E\x01\x10Move", \
        "\x1F\x02\x10\x1F\x03\x10\x1F\x04\x0A\x0E\x01\x10""Aim\x10""Cannon\x0A\x0E\x03\x10""Fire\x10""Cannon", \
        "The\x10rainbow\x10runner\x10must\x10maintain\x0A""balance\x10to\x10""cross\x10the\x10""bridge\x0Awithout\x10getting\x10knocked\x10off\xC2") \
    MP2MGTEXT(216, \
        "It\x5Cs\x10the\x10new\x10""and\x10improved\x0A""Crane\x10Game\xC2\x10""Drop\x10""all\x10your\x10stuffed\x0Arivals\x10into\x10the\x10pipe\x10to\x10win\x85\x0ALeave\x10none\x10""behind\xC2", \
        "\x1F\x01\x0A\x0E\x01\x10Move\x0A\x0E\x03\x10""Drop\x10""Crane\x0A\x5DRepeatedly\x5E\x10Hold\x10On", \
        "\x1F\x02\x10\x1F\x03\x10\x1F\x04\x0A\x0E\x03\x10\x5DRepeatedly\x5E\x10Wiggle\x10""Free", \
        "Grab\x10the\x10""clocks\x10to\x10""add\x10the\x10number\x0Aof\x10seconds\x10shown\x10to\x10the\x10timer\x85\x0AGrab\x10""a\x10""clock\x10""by\x10pressing\x0Athe\x10\x0E\x03\x10""Button\x10once\x85") \
    MP2MGTEXT(217, \
        "Copy\x10the\x10moves\x10of\x10the\x10""dance\x0Amaster\xC2\x0AIf\x10""even\x10one\x10player\x10is\x10left\x10standing\x82\x0Athe\x10""dance\x10master\x10loses\xC2", \
        "\x0E\x01\x10Up\x82\x10""Down\x82\x10Left\x82\x10Right\x0A""Dance\x0A\x0E\x03\x10\x5F\x10\x0E\x04\x10\x5F\x10\x0E\x0C\x10""Dance", \
        0, \
        "Try\x10to\x10remember\x10the\x10""entire\x10""dance\x82\x0Aso\x10you\x5Cll\x10""be\x10ready\x10to\x10move\x0Awhen\x10your\x10turn\x10""comes\x10""along\x85") \
    MP2MGTEXT(218, \
        "The\x10player\x10""floating\x10in\x10the\x10tub\x0Amust\x10""dodge\x10the\x10""barrage\x10of\x0A""Bob\x3Dombs\x10to\x10keep\x10the\x10tub\x10""afloat\xC2", \
        "\x1F\x01\x0A\x0E\x01\x10Move\x10Tub", \
        "\x1F\x02\x10\x1F\x03\x10\x1F\x04\x0A\x0E\x01\x10""Flick\x10Throw\x10""Bob\x3Dombs", \
        "If\x10you\x10hold\x10""a\x10""Bob\x3Domb\x10""for\x10too\x0Along\x82\x10it\x10will\x10""explode\x10in\x10your\x10hands\x85\x0ASo\x82\x10""aim\x10quickly\x10""and\x10let\x10it\x10""fly\xC2") \
    MP2MGTEXT(219, \
        "Look\x10in\x10the\x10same\x10""direction\x10""as\x10""any\x0A""bottom\x10player\x10to\x10get\x10him\x10or\x10her\x10out\x85\x0AGet\x10""all\x10""3\x10out\x10in\x10""5\x10turns\xC2", \
        "\x0E\x01\x10Move\x10Head", \
        0, \
        "If\x10you\x10""don\x5Ct\x10move\x10the\x10\x0E\x01\x82\x0Ayou\x5Cll\x10""face\x10""forward\x85\x0A""Don\x5Ct\x10""forget\x10that\x10this\x10is\x10""another\x0Aoption\xC2") \
    MP2MGTEXT(220, \
        "Throw\x10the\x10lever\x10to\x10spin\x10the\x10power\x0Aturbine\x85\x0AStop\x10your\x10rivals\x10in\x10their\x10tracks\x0A""and\x10roll\x10them\x10""all\x10off\xC2", \
        "\x1F\x01\x0A\x0E\x01\x10Right\x10\x7B\x10Rotate\x10Right\x0ALeft\x10\x7B\x10Rotate\x10Left", \
        "\x1F\x02\x10\x1F\x03\x10\x1F\x04\x0A\x0E\x01\x10Right\x10\x7B\x10Run\x10Right\x0ALeft\x10\x7B\x10Run\x10Left\x0A\x0E\x03\x10Jump", \
        "Players\x10on\x10the\x10turbine\x10should\x0Ajump\x10on\x10top\x10if\x10they\x5Cre\x10""about\x10to\x10""fall\x85") \
    MP2MGTEXT(221, \
        "You\x5Cre\x10the\x10one\x10in\x10the\x10""dark\x85\x0A""But\x10hit\x10your\x10""bulb\x3D""carrying\x10rivals\x0Awith\x10the\x10hammer\x82\x10""and\x10it\x5Cs\x10lights\x0Aout\x10""for\x10them\xC2", \
        "\x1F\x01\x0A\x0E\x01\x10Move\x0A\x0E\x03\x10Vertical\x10Swing\x0A\x0E\x04\x10Horizontal\x10Swing", \
        "\x1F\x02\x10\x1F\x03\x10\x1F\x04\x0A\x0E\x01\x10Move", \
        "Press\x10the\x10\x0E\x03\x10""Button\x10to\x10""figure\x10out\x0Awhere\x10you\x10""are\xC2\x0APress\x10the\x10\x0E\x04\x10""Button\x10""for\x10""a\x10wider\x0A""attack\x10range\xC2") \
    MP2MGTEXT(222, \
        "It\x5Cs\x10""a\x10""3\x3Don\x3D""1\x10penguin\x10race\xC2\x0A""Be\x10the\x10""first\x10to\x10throw\x10the\x10""fish\x10to\x0Ayour\x10""friends\x10""at\x10the\x10""finish\xC2", \
        "\x0E\x01\x10Left\x10\x5F\x10Right\x10\x7B\x10Move\x0A\x0E\x03\x10\x5DRepeatedly\x5E\x10Run", \
        0, \
        "If\x10you\x10waddle\x10too\x10""fast\x82\x10you\x10might\x0A""fall\x10""down\xC2\x0AWhen\x10you\x10start\x10to\x10slide\x82\x10it\x5Cs\x10time\x0Ato\x10slow\x10""down\xC2") \
    MP2MGTEXT(223, \
        "Try\x10to\x10hit\x10the\x10moving\x10targets\x10with\x0Ayour\x10""arrows\xC2\x0AKnock\x10""all\x10three\x10rivals\x10""down\x10to\x10win\xC2", \
        "\x1F\x01\x0A\x0E\x01\x10Move\x10Left\x10\x5F\x10Right\x0A\x0E\x03\x10Set\x10""Arrow\x0AShoot\x10""Arrow", \
        "\x1F\x02\x10\x1F\x03\x10\x1F\x04\x0A\x0E\x01\x10Move\x10Left\x10\x5F\x10Right", \
        "Hit\x10other\x10targets\x10like\x10Toad\x82\x10""Boo\x0A""and\x10""Baby\x10""Bowser\x10to\x10win\x10""a\x10""cache\x0Aof\x10""Coins\x85") \
    MP2MGTEXT(224, \
        "It\x5Cs\x10""dueling\x10""bandstands\xC2\x0ATake\x10turns\x10playing\x10Toad\x5Cs\x10opus\x85\x0AThe\x10""best\x10performance\x10wins\xC2", \
        "\x0E\x03\x10Play\x10Instrument", \
        0, \
        "If\x10you\x10miss\x10""a\x10note\x82\x10""an\x10""acorn\x10will\x0A""fall\x10on\x10your\x10head\x85\x0AWatch\x10your\x10rhythm\x10to\x10play\x10with\x0Astyle\xC2") \
    MP2MGTEXT(225, \
        "It\x5Cs\x10""a\x10super\x3Dlong\x10""Bobsled\x10Run\xC2\x0AKeep\x10pressing\x10the\x10\x0E\x03\x10""Button\x10until\x0Ayou\x10jump\x10in\x10the\x10sled\x85", \
        "\x0E\x01\x10Left\x10\x5F\x10Right\x10\x7B\x10Steer\x0AUp\x10\x7B\x10Speed\x10Up\x0A""Down\x10\x7B\x10Slow\x10""Down\x0A\x0E\x03\x10Push\x10Sled", \
        0, \
        "Hit\x10the\x10speed\x3Dups\x10on\x10the\x10""course\x0Ato\x10""boost\x10your\x10speed\x10momentarily\x85") \
    MP2MGTEXT(226, \
        "Handcars\x10""careen\x10""down\x10the\x0Awinding\x10mine\x10track\xC2\x0AThe\x10""first\x10team\x10to\x10reach\x10the\x10""end\x0Awins\xC2", \
        "\x0E\x01\x10Lean\x10Handcar\x0A\x0E\x03\x10\x5DRepeatedly\x5E\x10Speed\x10Up\x0A\x0E\x04\x10""Brake", \
        0, \
        "Lean\x10your\x10handcar\x10into\x10the\x0A""curves\x10to\x10""corner\x10more\x10quickly\x0Awithout\x10""flying\x10off\x10the\x10track\xC2") \
    MP2MGTEXT(227, \
        "Press\x10the\x10\x0E\x03\x10""and\x10\x0E\x0C\x10""Buttons\x0A""alternately\x10to\x10pump\x10the\x10""Bowser\x0A""Balloon\x10until\x10it\x10""bursts\xC2\x0AYou\x10""can\x10""also\x10use\x10\x0E\x04\x10instead\x10of\x10\x0E\x0C\x85", \
        "\x0E\x03\x10Push\x10Pump\x10""Down\x0A\x0E\x04\x10or\x10\x0E\x0C\x10Pull\x10Pump\x10Up", \
        0, \
        "Your\x10pump\x10will\x10""flash\x10when\x10it\x5Cs\x10""full\x0Aof\x10""air\x85\x0AYou\x5Cll\x10pump\x10more\x10""air\x10if\x10the\x10pump\x10is\x0A""full\x85") \
    MP2MGTEXT(228, \
        "The\x10player\x10steering\x10the\x10plane\x10""and\x0Athe\x10player\x10""flapping\x10the\x10wings\x10must\x0A""cooperate\x10to\x10reach\x10the\x10""finish\x10line\x0A""first\xC2", \
        "\x1F\x01\x10\x1F\x03\x0A\x0E\x01\x10Steer\x10Plane", \
        "\x1F\x02\x10\x1F\x04\x0A\x0E\x01\x10""Flap\x10Wings", \
        "You\x5Cll\x10get\x10the\x10most\x10speed\x10with\x0A""fuller\x10wing\x10""flaps\x85\x0ALift\x10the\x10wings\x10high\x10""before\x10""dropping\x0Athem\x10""down\x85") \
    MP2MGTEXT(229, \
        "Knock\x10the\x10shell\x10into\x10your\x0Aopponents\x5C\x10goal\x85\x0AThe\x10""first\x10team\x10to\x10score\x10""3\x10goals\x0Awins\xC2", \
        "\x0E\x01\x10Move\x10Up\x10\x5F\x10""Down", \
        0, \
        "The\x10more\x10you\x10hit\x10it\x82\x10the\x10""faster\x0Athe\x10shell\x10moves\xC2\x0AMake\x10sure\x10you\x10""don\x5Ct\x10score\x10on\x0Ayourself\xC2") \
    MP2MGTEXT(230, \
        "Demand\x10""for\x10""cakes\x10is\x10high\xC2\x0AOne\x10player\x10places\x10""cakes\x82\x0Athe\x10other\x10strawberries\xC2\x0AThe\x10most\x10productive\x10team\x10wins\xC2", \
        "\x0E\x03\x10Press\x10\x7B\x10Grab\x10Ingredient\x0ARelease\x10\x7B\x10Place\x10Ingredient", \
        0, \
        "If\x10you\x10place\x10""a\x10strawberry\x10""first\x0Aor\x10pile\x10""2\x10""cakes\x10on\x10""each\x10other\x82\x0Ayou\x5Cll\x10ruin\x10that\x10""cake\x10""and\x10have\x10to\x0Astart\x10""again\xC2") \
    MP2MGTEXT(231, \
        "It\x5Cs\x10""a\x10""dash\x10through\x10the\x10""dungeon\xC2\x0ATeammates\x10must\x10tilt\x10their\x10\x0E\x01\x10""at\x10the\x0Asame\x10time\x10to\x10move\x10""ahead\xC2\x0A""Avoid\x10""enemies\x10that\x10""block\x10the\x10path\xC2", \
        "\x0E\x01\x10Right\x10\x7B\x10Move\x10Right\x10Leg\x0ALeft\x10\x7B\x10Move\x10Left\x10Leg", \
        0, \
        "If\x10you\x10tilt\x10your\x10\x0E\x01\x10in\x10""different\x0A""directions\x82\x10you\x5Cll\x10""fall\x10""down\x85\x0AIf\x10you\x10want\x10to\x10stop\x82\x10""don\x5Ct\x10tilt\x10the\x10\x0E\x01\x85") \
    MP2MGTEXT(232, \
        "Using\x10the\x10magnets\x10on\x10the\x10""front\x10of\x0Ayour\x10""car\x82\x10try\x10to\x10grab\x10the\x10""Coins\x0A""and\x10""chest\x82\x10""and\x10""cart\x10them\x10over\x0Ato\x10your\x10team\x5Cs\x10hole\x85", \
        "\x0E\x01\x10Up\x10\x7B\x10Move\x10""Forward\x0A""Down\x10\x7B\x10Move\x10""Backward\x0ALeft\x5FRight\x10\x7B\x10""Change\x10""Direction", \
        0, \
        "This\x10is\x10""a\x10""Bonus\x10Game\x85\x0AYou\x5Cll\x10receive\x10""as\x10many\x10""Coins\x10""as\x0Ayou\x10""collect\x85\x10""Cooperate\x10""and\x10""collect\x0A""a\x10lot\x10of\x10""Coins\xC2") \
    MP2MGTEXT(233, \
        "Fix\x10that\x10nose\xC2\x10Raise\x10those\x10""cheeks\xC2\x0ATug\x10""and\x10pull\x10your\x10""face\x10to\x10match\x0Athe\x10""example\x85\x0AThe\x10""closest\x10person\x10wins\xC2", \
        "\x0E\x01\x10Move\x10Hand\x0A\x0E\x03\x10Grab\x0A\x0E\x04\x10Reset\x10""Face", \
        0, \
        "Watch\x10the\x10hand\x10to\x10see\x10what\x10you\x0A""can\x10grab\x85\x0AWhen\x10it\x10quits\x10""blinking\x82\x10you\x10""can\x0Apress\x10the\x10\x0E\x03\x10""Button\x10to\x10grab\x85") \
    MP2MGTEXT(234, \
        "Captain\x10""a\x10Koopa\x10Tank\x10in\x10""an\x0A""all\x3Dout\x10""duel\xC2\x0AIf\x10you\x10get\x10hit\x10twice\x82\x10you\x5Cre\x0Ashell\x3Dshocked\xC2", \
        "\x0E\x01\x10Move\x0A\x0E\x03\x10Straight\x10Shot\x0A\x0E\x04\x10Lob\x10Shot\x0A\x0E\x0C\x10""Fix\x10""Aim", \
        0, \
        "Press\x10the\x10\x0E\x0C\x10""Button\x10to\x10""fix\x10your\x0A""aim\x10in\x10one\x10""direction\x10""and\x10move\x10in\x0A""another\x85") \
    MP2MGTEXT(235, \
        "Use\x10your\x10jackhammer\x10to\x10""cut\x0A""around\x10the\x10""fossilized\x10""figures\x85\x0AThe\x10""cleanest\x10""Crazy\x10""Cutter\x10wins\xC2", \
        "\x0E\x01\x10Move", \
        0, \
        "The\x10whole\x10point\x10is\x10to\x10""cut\x10""as\x10""closely\x0Ato\x10the\x10line\x10""as\x10possible\x85\x0A""Cut\x10""carefully\xC2") \
    MP2MGTEXT(236, \
        "Jump\x10up\x10to\x10hit\x10the\x10spinning\x10""blocks\x85\x0AThe\x10""first\x10one\x10to\x10get\x10""5\x10Toad\x10""faces\x0Awins\xC2", \
        "\x0E\x03\x10Jump", \
        0, \
        "If\x10you\x10stop\x10the\x10""block\x10on\x10""a\x10""face\x0Aother\x10than\x10Toad\x5Cs\x82\x10you\x10won\x5Ct\x10""be\x0A""able\x10to\x10move\x85\x0ATime\x10your\x10jumps\x10""carefully\x85") \
    MP2MGTEXT(237, \
        "See\x10how\x10""far\x10your\x10Mecha\x10""Fly\x10Guy\x0Awill\x10""fly\xC2\x0AWhoever\x10""flies\x10""farthest\x82\x10wins\xC2", \
        "\x0E\x03\x3F\x0E\x04\x10\x5DRepeatedly\x5E\x10Wind\x10Up", \
        0, \
        "Press\x10the\x10\x0E\x03\x10""and\x10\x0E\x04\x10""Buttons\x0Asimultaneously\x10to\x10wind\x10your\x0AMecha\x10""Fly\x10Guy\x85") \
    MP2MGTEXT(238, \
        "Count\x10how\x10many\x10""characters\x10""are\x0Amilling\x10""about\x85\x0AWhoever\x10is\x10right\x10when\x10roll\x10""call\x0A""comes\x82\x10wins\xC2", \
        "\x0E\x03\x10Plus\x10""1\x0A\x0E\x04\x10Minus\x10""1", \
        0, \
        "Don\x5Ct\x10""confuse\x10the\x10mushrooms\x0A""for\x10Toads\x85\x0AToads\x10move\x82\x10mushrooms\x10""don\x5Ct\x85") \
    MP2MGTEXT(239, \
        "Quickly\x10""climb\x10to\x10the\x10top\x10of\x10the\x0Amast\x10""before\x10the\x10ship\x10sinks\x0A""beneath\x10the\x10sea\x85", \
        "\x0E\x01\x10Move\x10Left\x10\x7E\x10Right\x0A\x0E\x03\x10\x5DRepeatedly\x5E\x10""Climb", \
        0, \
        "If\x10you\x10get\x10hit\x10""by\x10the\x10jumping\x0A""Cheep\x3D""cheeps\x82\x10you\x5Cll\x10""be\x10stopped\x0A""for\x10""a\x10moment\x82\x10so\x10""beware\xC2") \
    MP2MGTEXT(240, \
        "Jump\x10""across\x10the\x10platforms\x10that\x0A""fall\x10""from\x10the\x10sky\x82\x10""as\x10you\x10race\x0Ato\x10""be\x10the\x10""first\x10to\x10""cross\x10the\x0A""finish\x10line\x85", \
        "\x0E\x01\x10Move\x0A\x0E\x03\x10Jump", \
        0, \
        "Some\x10platforms\x10have\x10obstacles\x0A""and\x10""conveyor\x10""belts\x82\x10so\x10watch\x0Awhere\x10you\x10jump\x10""and\x10where\x10you\x0Aland\x85") \
    MP2MGTEXT(242, \
        "It\x5Cs\x10""an\x10""all\x3Dout\x10""Bumper\x10""Ball\x10""bash\xC2\x0AUse\x10your\x10\x0E\x01\x10to\x10roll\x10your\x10""ball\x10""and\x0A""bounce\x10your\x10opponents\x10""away\xC2", \
        "\x0E\x01\x10Move", \
        0, \
        "The\x10""faster\x10you\x5Cre\x10going\x10when\x10you\x0A""bump\x10""an\x10opponent\x82\x10the\x10""farther\x0Ayour\x10opponent\x10is\x10""bumped\x10""by\x10you\xC2") \
    MP2MGTEXT(243, \
        "The\x10""floating\x10isle\x10is\x10under\x10""fire\x0A""again\x82\x10this\x10time\x10""from\x10""Bowser\x5Cs\x0A""bombs\xC2\x0AHang\x10on\x10tight\x10to\x10win\x10the\x10prize\xC2", \
        "\x0E\x01\x10Move\x0A\x0E\x03\x10Jump", \
        0, \
        "Just\x10""as\x10time\x10is\x10running\x10out\x82\x10you\x5Cll\x0A""find\x10""Bowser\x5Cs\x10ship\x10has\x10saved\x10its\x0A""best\x10shot\x10""for\x10last\x85\x0AWatch\x10out\xC2") \
    MP2MGTEXT(244, \
        "Tip\x10the\x10picture\x10""frame\x10up\x10""and\x0A""down\x82\x10left\x10""and\x10right\x10to\x10""clear\x10the\x0Apanels\x10""and\x10reveal\x10the\x10picture\x0A""beneath\xC2", \
        "\x0E\x01\x10Move\x0A\x0E\x03\x10Jump", \
        0, \
        "The\x10""closer\x10to\x10the\x10""frame\x5Cs\x10""edge\x0Ayou\x10go\x82\x10the\x10greater\x10the\x10tilt\x10""and\x0Athe\x10""faster\x10the\x10roll\x85") \
    MP2MGTEXT(245, \
        "Hit\x10the\x10""block\x10""and\x10then\x10take\x10""as\x0Amany\x10""fruits\x10""as\x10the\x10number\x10shown\x85\x0A""Avoid\x10the\x10honeycomb\x10to\x10""be\x10the\x0Alast\x10one\x10left\x85", \
        "\x0E\x03\x10Jump", \
        0, \
        "Count\x10the\x10""fruits\x10to\x10""avoid\x10the\x10""bees\x85\x0AQuick\x10""calculation\x10will\x10keep\x10you\x0A""from\x10trouble\x85") \
    MP2MGTEXT(246, \
        "Run\x10to\x10the\x10hexagon\x10that\x10matches\x0Athe\x10""color\x10of\x10the\x10""flag\x10I\x10raise\x85\x0ALast\x10one\x10standing\x10wins\xC2", \
        "\x0E\x01\x10Move\x0A\x0E\x03\x10Jump\x0A\x0E\x03\x10\x3F\x10\x0E\x03\x10Hip\x10""Drop", \
        0, \
        "The\x10more\x10time\x10it\x10takes\x10to\x0A""determine\x10""a\x10winner\x82\x10the\x10""faster\x0Athe\x10hexagons\x10move\x85\x0AStay\x10on\x10your\x10toes\xC2") \
    MP2MGTEXT(247, \
        "It\x5Cs\x10the\x10scariest\x10scamper\x10""ever\xC2\x0AYou\x5Cre\x10trapped\x10in\x10""Boo\x5Cs\x10haunted\x0Ahouse\x10""for\x10""a\x10skateboard\x10race\x0Ato\x10safety\xC2", \
        "\x0E\x03\x10Jump\x0A\x0E\x04\x10\x5DRepeatedly\x5E\x10Skate", \
        0, \
        "Boo\x10""chases\x10""after\x10you\x10relentlessly\x85\x0A""Don\x5Ct\x10let\x10yourself\x10""fall\x10""behind\x10the\x0Aothers\x82\x10or\x10""Boo\x10will\x10get\x10you\xC2") \
    MP2MGTEXT(248, \
        "The\x10""first\x10one\x10to\x10""complete\x10""4\x10laps\x0Ain\x10the\x10Slot\x10""Car\x10""Derby\x10wins\xC2\x0A""Don\x5Ct\x10spin\x10out\x10""by\x10speeding\x10""around\x0A""curves\xC2", \
        "\x0E\x01\x10Tilt\x10\x7B\x10Speed\x10Up\x0ARelease\x10\x7B\x10Slow\x10""Down", \
        0, \
        "Tilt\x10your\x10\x0E\x01\x10""as\x10""far\x10""as\x10you\x10""can\x10on\x0Astraightaways\x10""for\x10max\x10speed\xC2") \
    MP2MGTEXT(249, \
        "The\x10Shy\x10Guy\x10will\x10raise\x10""a\x10""flag\x82\x10so\x0Ajust\x10raise\x10the\x10same\x10""color\x10""flag\x85\x0AIt\x5Cs\x10simple\x82\x10right\xC3\x10The\x10game\x0A""continues\x10until\x10only\x10one\x10remains\x85", \
        "\x0E\x03\x10Raise\x10White\x10""Flag\x0A\x0E\x04\x10Raise\x10Red\x10""Flag", \
        0, \
        "The\x10sly\x10Shy\x10Guy\x10will\x10try\x10to\x10""fake\x0Ayou\x10out\x85\x10""Don\x5Ct\x10let\x10him\x10""fool\x10you\x85\x0AIf\x10you\x10let\x10him\x10""down\x82\x10he\x5Cll\x10shoot\x0Ayou\x10""down\x85") \
    MP2MGTEXT(250, \
        "Sneak\x10to\x10the\x10red\x10""button\x10""and\x10out\x0Athe\x10""door\x10while\x10""Chain\x10""Chomp\x0Asnores\x85\x0AHide\x10in\x10the\x10""barrel\x10if\x10he\x10wakes\x85", \
        "\x0E\x01\x10""Down\x10\x7B\x10Move\x10""Forward\x0AUp\x10\x7B\x10Move\x10""Backward\x0ARelease\x10\x7B\x10Hide\x10in\x10""Barrel", \
        0, \
        "The\x10""faster\x10you\x10move\x82\x10the\x10longer\x0Ait\x10takes\x10you\x10to\x10hide\x10in\x10your\x10""barrel\x85\x0ASlower\x10is\x10safer\x85") \
    MP2MGTEXT(251, \
        "Drive\x10through\x10the\x10""cones\x10in\x10the\x0Aorder\x10written\x10on\x10the\x10""balloons\x85\x0ATry\x10to\x10""finish\x10in\x10the\x10""fastest\x10time\x0Apossible\x85", \
        "\x0E\x01\x10Up\x10\x7B\x10Move\x10""Forward\x0A""Down\x10\x7B\x10Move\x10""Backward\x0ALeft\x5FRight\x10\x7B\x10""Change\x10""Direction", \
        0, \
        "If\x10you\x10""don\x5Ct\x10pass\x10through\x10the\x0A""cones\x10in\x10the\x10""direction\x10of\x10the\x0A""arrow\x82\x10or\x10if\x10you\x10pass\x10through\x0Ain\x10the\x10wrong\x10order\x82\x10you\x10miss\x85") \
    MP2MGTEXT(253, \
        "Teammates\x10must\x10""cooperate\x10to\x10""cut\x0Athe\x10raw\x10log\x85\x0AIf\x10you\x10""both\x10pull\x10""at\x10the\x10same\x10time\x82\x0Athe\x10saw\x10won\x5Ct\x10""budge\x85", \
        "\x0E\x03\x10Pull\x10Saw\x0A\x0E\x04\x10Push\x10Saw", \
        0, \
        "The\x10""farther\x10you\x10push\x10or\x10pull\x10the\x0Asaw\x82\x10the\x10more\x10""efficient\x10your\x10""cut\x10is\x85") \
    MP2MGTEXT(254, \
        "The\x10record\x10spins\x10""and\x10spins\x82\x10""and\x0Aso\x10""does\x10your\x10head\xC2\x0A""Be\x10the\x10""first\x10of\x10the\x10""dizzy\x10""dancers\x0Ato\x10grab\x10the\x10""floating\x10musical\x10note\x85", \
        "\x0E\x01\x10Move\x0A\x0E\x03\x10Jump\x0A\x0E\x04\x10""Attack\x0A\x0E\x03\x10\x3F\x10\x0E\x03\x10Hip\x10""Drop", \
        0, \
        "Figuring\x10out\x10which\x10""direction\x10to\x0Atilt\x10your\x10\x0E\x01\x10in\x10to\x10make\x10you\x10walk\x0Astraight\x10is\x10the\x10key\x85") \
    MP2MGTEXT(255, \
        "Hip\x10""Drop\x10to\x10""flip\x10the\x10panels\x82\x10""and\x0Amatch\x10up\x10""all\x10of\x10the\x10pieces\x10in\x10the\x0Apuzzle\x85\x0AThe\x10""first\x10to\x10""finish\x10wins\x85", \
        "\x0E\x01\x10Move\x0A\x0E\x03\x10Jump\x0A\x0E\x03\x10\x3F\x0E\x03\x10Hip\x10""Drop", \
        0, \
        "The\x10panels\x10""can\x10""be\x10""flipped\x10to\x0A""form\x10three\x10""different\x10pictures\x85\x0AMake\x10sure\x10you\x5Cre\x10getting\x10the\x0Aright\x10one\x10together\x85") \
    MP2MGTEXT(256, \
        "The\x10player\x10in\x10the\x10""Bowser\x10Suit\x0A""controls\x10the\x10quicksand\x85\x0ATry\x10to\x10pull\x10""down\x10""all\x10of\x10your\x0A""Coin\x3D""collecting\x10rivals\x85", \
        "\x1F\x01\x0A\x0E\x01\x10Right\x10\x7B\x10Spin\x10Right\x0ALeft\x10\x7B\x10Spin\x10Left", \
        "\x1F\x02\x10\x1F\x03\x10\x1F\x04\x0A\x0E\x01\x10Move", \
        "Watch\x10the\x10sand\x10""and\x10keep\x0Amoving\x10so\x10that\x10you\x10""don\x5Ct\x10get\x0Asucked\x10under\xC2") \
    MP2MGTEXT(257, \
        "Take\x10turns\x10pressing\x10the\x10plungers\x85\x0AIf\x10""Bowser\x10""blows\x10up\x10on\x10you\x82\x0Ayou\x5Cre\x10out\x85\x0ALast\x10one\x10standing\x10wins\xC2", \
        "\x0E\x01\x10Move\x0A\x0E\x03\x10Press\x10Plunger", \
        0, \
        "Just\x10""because\x10""a\x10plunger\x10""detonated\x0A""Bowser\x10once\x82\x10""doesn\x5Ct\x10mean\x10it\x10will\x0A""again\x85\x85\x85\x0AOr\x10""does\x10it\xC3\x10Give\x10it\x10""a\x10try\xC2") \
    MP2MGTEXT(258, \
        "The\x10submarine\x10pilot\x10""and\x10torpedo\x0Alauncher\x10must\x10""cooperate\x10to\x10hit\x0A""as\x10many\x10targets\x10""as\x10possible\x85", \
        "\x1F\x01\x10\x1F\x03\x0A\x0E\x01\x10Steer\x10Sub\x0A\x0E\x03\x10""Forward\x0A\x0E\x04\x10Reverse", \
        "\x1F\x02\x10\x1F\x04\x0A\x0E\x01\x10Steer\x10Torpedo\x0A\x0E\x03\x10Launch\x10Torpedo", \
        "You\x10""can\x10steer\x10torpedoes\x10""after\x0Alaunching\x10them\x85\x0AYou\x5Cll\x10have\x10more\x10success\x10if\x10you\x0Akeep\x10the\x10torpedoes\x10in\x10view\x85") \
    MP2MGTEXT(259, \
        "Your\x10job\x10is\x10to\x10""be\x10the\x10""first\x0A""demolition\x10""duo\x10to\x10""demolish\x10the\x0A""Bowser\x10statue\x85", \
        "\x0E\x01\x10Move\x0A\x0E\x03\x10Jump\x10\x0E\x04\x10""Attack\x0A\x0E\x03\x10\x3F\x10\x0E\x04\x10Kick\x0A\x0E\x03\x10\x3F\x10\x0E\x03\x10Hip\x10""Drop", \
        0, \
        "Different\x10""attacks\x10""do\x10""different\x0A""amounts\x10of\x10""damage\x85\x0A""Attack\x10with\x10""different\x0A""combinations\xC2") \
    MP2MGTEXT(260, \
        "This\x10is\x10""a\x10""Bonus\x10Game\xC2\x0APilot\x10your\x10submarines\x10""and\x10grab\x0Athe\x10""Coins\x10the\x10Hammer\x10""Bros\x85\x10throw\xC2", \
        "\x0E\x01\x10Sub\x10""Direction\x0A\x0E\x03\x10\x5DRepeatedly\x5E\x10Surface", \
        0, \
        "Mines\x10""are\x10""cast\x10""along\x10with\x10the\x0A""Coins\x85\x0AHit\x10one\x82\x10""and\x10you\x5Cll\x10stop\x10""dead\x10in\x10the\x0Awater\x10""for\x10""a\x10moment\x85") \
    MP2MGTEXT(263, \
        "Quick\x10""Draw\x10""Corks\x0AThis\x10is\x10""a\x10popgun\x10""duel\xC2\x0AGoomba\x10will\x10""count\x10""down\x85\x0APress\x10the\x10\x0E\x03\x10""Button\x10""as\x10soon\x0A""as\x10Goomba\x10says\x10\x5BGO\xC2\x5B\x0AThe\x10""fastest\x10""draw\x10will\x10""be\x0A""declared\x10the\x10winner\x85", \
        "\x0E\x03\x10""Fire\x10Popgun", \
        0, \
        "Don\x5Ct\x10jump\x10the\x10gun\xC2\x10Pressing\x0Athe\x10\x0E\x03\x10""Button\x10""before\x10Goomba\x0Asays\x10\x5BGO\xC2\x5B\x10is\x10""a\x10""foul\x82\x10so\x10stay\x0A""calm\x10""and\x10react\x10""fast\xC2") \
    MP2MGTEXT(266, \
        "Saber\x10Swipes\x0AThis\x10is\x10""a\x10""fencing\x10""duel\xC2\x0APress\x10the\x10\x0E\x03\x82\x10\x0E\x04\x10""and\x10\x0E\x0C\x0A""Buttons\x10in\x10the\x10order\x0Ashown\x10on\x10the\x10screen\x85\x0AThe\x10""first\x10player\x10to\x10press\x0Athem\x10in\x10order\x10is\x10the\x10victor\xC2\x0AIf\x10you\x10mistake\x10the\x10order\x82\x0Ayou\x10must\x10start\x10over\x85\x0ASwipe\x10surely\x10""but\x10swiftly\xC2", \
        "\x0E\x03\x10\x0E\x04\x10\x0E\x0C\x10Press\x10in\x10Order", \
        0, \
        "Read\x10the\x10""entire\x10""button\x10pattern\x0A""before\x10you\x10start\x10pressing\xC2\x0AOne\x10mistake\x10resets\x10your\x10""combo\x82\x0Aso\x10""accuracy\x10""beats\x10rushing\x85") \
    MP2MGTEXT(268, \
        "Mushroom\x10""Brew\x0AStew\x10the\x10""best\x10mushroom\x10""brew\x0A""by\x10putting\x10the\x10proper\x10ingredients\x0Ainto\x10the\x10pot\x85\x10There\x10""are\x10""3\x10types\x0Aof\x10mushrooms\x85\x10""Add\x10them\x10in\x10the\x0Aorder\x10Goomba\x10tells\x10you\x82\x10""and\x10""don\x5Ct\x0A""delay\xC2\x10Press\x10the\x10\x0E\x03\x10""Button\x10""for\x10""blue\x82\x0Athe\x10\x0E\x04\x10""Button\x10""for\x10green\x82\x10""and\x10the\x0A\x0E\x0C\x10""Button\x10""for\x10gray\x10mushrooms\x85", \
        "\x0E\x03\x10\x0E\x04\x10\x0E\x0C\x10""Add\x10Ingredients", \
        0, \
        "Remember\x10the\x10""colors\x7B\x10\x0E\x03\x10is\x0A""blue\x82\x10\x0E\x04\x10is\x10green\x82\x10""and\x10\x0E\x0C\x10is\x0Agray\xC2\x10""Follow\x10Goomba\x5Cs\x10recipe\x0A""carefully\x10without\x10slipping\x10up\x85") \
    MP2MGTEXT(270, \
        "Time\x10""Bomb\x0AThis\x10is\x10""a\x10time\x10""bomb\x10""duel\xC2\x0AWait\x10just\x10""as\x10long\x10""as\x10Goomba\x0Atells\x10you\x82\x10then\x10press\x10the\x10\x0E\x03\x0A""Button\x85\x10No\x10timer\x10is\x10""displayed\x82\x10so\x0Ayou\x5Cll\x10have\x10to\x10guess\x85\x10Whoever\x10is\x0A""furthest\x10""from\x10the\x10""actual\x10time\x0Amust\x10watch\x10his\x10or\x10her\x10""bomb\x10""explode\xC2", \
        "\x0E\x03\x10Press\x10""Deactivator", \
        0, \
        "Count\x10steadily\x10in\x10your\x10head\x0A""after\x10the\x10""countdown\x10""ends\x85\x0APressing\x10too\x10""early\x10or\x10too\x10late\x0A""could\x10""cost\x10you\x10the\x10""duel\xC2") \
    MP2MGTEXT(272, \
        "Psychic\x10Safari\x0APress\x10the\x10\x0E\x03\x10""and\x10\x0E\x04\x10""Buttons\x0A""alternately\x10to\x10psychically\x10power\x0Aup\x10the\x10""ancient\x10relic\x85\x0AWhoever\x10powers\x10up\x10his\x10or\x10her\x0Arelic\x10the\x10most\x10in\x10""5\x10seconds\x0Awins\x85", \
        "\x0E\x03\x10\x0E\x04\x10""Alternate\x10Rapidly", \
        0, \
        "Press\x10\x0E\x03\x10""and\x10\x0E\x04\x10""alternately\x0Ain\x10""a\x10steady\x82\x10""fast\x10rhythm\xC2\x0APressing\x10""both\x10""at\x10the\x10same\x10time\x0Awon\x5Ct\x10power\x10up\x10your\x10relic\x85") \
    MP2MGTEXT(274, \
        "Rock\x82\x10Paper\x82\x10Mario\x0AMario\x10""beats\x10""Bowser\x85\x0APeach\x10""beats\x10Mario\x85\x0A""Bowser\x10""beats\x10Peach\x85\x0AJust\x10like\x10in\x10rock\x82\x10paper\x82\x10scissors\x82\x0Athe\x10strongest\x10one\x10wins\xC2\x10The\x10\x0E\x03\x0A""Button\x10is\x10Mario\x82\x10the\x10\x0E\x04\x10""Button\x82\x0APeach\x82\x10""and\x10the\x10\x0E\x0C\x10""Button\x82\x10""Bowser\x85", \
        "\x0E\x01\x10""Choose\x0A\x0E\x03\x10""Confirm", \
        0, \
        "Try\x10to\x10read\x10your\x10opponent\x5Cs\x0Anext\x10move\xC2\x10If\x10""both\x10players\x0A""choose\x10the\x10same\x10""character\x82\x0Athe\x10round\x10""ends\x10in\x10""a\x10""draw\x85") \

#define MP2MG_COUNT 65
#define MP2MG_FIRST (MP3MG_FIRST + MP3MG_COUNT)

#undef PORTMG_END
#define PORTMG_END (MP2MG_FIRST + MP2MG_COUNT) /* one past the last ported (MP7 + MP3 + MP2) row */

#endif
