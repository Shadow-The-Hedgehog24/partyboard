/* MP1 port: every MP1 minigame MP4 knows about. Rows follow the MP2 rows in mgInfoTbl
 * (MP1MG_FIRST on). Order is fixed: never insert, only append.
 * Generated from tools/n64mg/mp1_catalog.json via tools/n64mg/gen_mg_lists.py.
 * MP1MG(no, type, pic, name)
 */
#ifndef MP1MG_LIST_H
#define MP1MG_LIST_H

#include "mp2/mp2mg_list.h"


#define MP1MG_LIST \
    MP1MG(119, 0, 18, "Balloon\x10""Burst") /* 4P + Bowser Space: Balloon Burst (MP1 ovl 0x13) */ \
    MP1MG(100, 5, 0, "Memory\x10Match") /* 1P: Memory Match (MP1 ovl 0x00) */ \
    MP1MG(102, 5, 2, "Slot\x10Machine") /* 1P: Slot Machine (MP1 ovl 0x02) */ \
    MP1MG(103, 0, 3, "Buried\x10Treasure") /* 4P: Buried Treasure (MP1 ovl 0x03) */ \
    MP1MG(104, 0, 4, "Treasure\x10""Divers") /* 4P: Treasure Divers (MP1 ovl 0x04) */ \
    MP1MG(105, 5, 5, "Shell\x10Game") /* 1P: Shell Game (MP1 ovl 0x05) */ \
    MP1MG(107, 0, 7, "Hot\x10""Bob\x3Domb") /* 4P: Hot Bob-omb (MP1 ovl 0x07) */ \
    MP1MG(109, 1, 8, "Pipe\x10Maze") /* 1v3: Pipe Maze (MP1 ovl 0x09) */ \
    MP1MG(110, 5, 9, "Ghost\x10Guess") /* 1P: Ghost Guess (MP1 ovl 0x0A) */ \
    MP1MG(111, 0, 10, "Musical\x10Mushroom") /* 4P: Musical Mushroom (MP1 ovl 0x0B) */ \
    MP1MG(112, 5, 11, "Pedal\x10Power") /* 1P: Pedal Power (MP1 ovl 0x0C) */ \
    MP1MG(113, 0, 12, "Crazy\x10""Cutter") /* 4P: Crazy Cutter (MP1 ovl 0x0D) */ \
    MP1MG(114, 0, 13, "Face\x10Lift") /* 4P + Bowser Space: Face Lift (MP1 ovl 0x0E) */ \
    MP1MG(115, 5, 14, "Whack\x3D""a\x3DPlant") /* 1P: Whack-a-Plant (MP1 ovl 0x0F) */ \
    MP1MG(116, 1, 15, "Bash\x10\x5Cn\x5C\x10""Cash") /* 1v3 + Bowser Space: Bash 'n' Cash (MP1 ovl 0x10) */ \
    MP1MG(117, 1, 16, "Bowl\x10Over") /* 1v3: Bowl Over (MP1 ovl 0x11) */ \
    MP1MG(118, 5, 17, "Ground\x10Pound") /* 1P: Ground Pound (MP1 ovl 0x12) */ \
    MP1MG(120, 0, 19, "Coin\x10""Block\x10""Blitz") /* 4P: Coin Block Blitz (MP1 ovl 0x14) */ \
    MP1MG(121, 1, 20, "Coin\x10""Block\x10""Bash") /* 1v3: Coin Block Bash (MP1 ovl 0x15) */ \
    MP1MG(122, 0, 21, "Skateboard\x10Scamper") /* 4P: Skateboard Scamper (MP1 ovl 0x16) */ \
    MP1MG(123, 0, 22, "Box\x10Mountain\x10Mayhem") /* 4P: Box Mountain Mayhem (MP1 ovl 0x17) */ \
    MP1MG(124, 0, 23, "Platform\x10Peril") /* 4P: Platform Peril (MP1 ovl 0x18) */ \
    MP1MG(125, 5, 24, "Teetering\x10Towers") /* 1P: Teetering Towers (MP1 ovl 0x19) */ \
    MP1MG(126, 0, 25, "Mushroom\x10Mix\x3DUp") /* 4P: Mushroom Mix-Up (MP1 ovl 0x1A) */ \
    MP1MG(127, 0, 26, "Hammer\x10""Drop") /* 4P: Hammer Drop (MP1 ovl 0x1B) */ \
    MP1MG(128, 0, 27, "Grab\x10""Bag") /* 4P: Grab Bag (MP1 ovl 0x1C) */ \
    MP1MG(129, 2, 28, "Bobsled\x10Run") /* 2v2: Bobsled Run (MP1 ovl 0x1D) */ \
    MP1MG(130, 0, 29, "Bumper\x10""Balls") /* 4P: Bumper Balls (MP1 ovl 0x1E) */ \
    MP1MG(131, 1, 30, "TightRope\x10Treachery") /* 1v3: TightRope Treachery (MP1 ovl 0x1F) */ \
    MP1MG(132, 5, 31, "Knock\x10""Block\x10Tower") /* 1P: Knock Block Tower (MP1 ovl 0x20) */ \
    MP1MG(133, 0, 32, "Tipsy\x10Tourney") /* 4P: Tipsy Tourney (MP1 ovl 0x21) */ \
    MP1MG(134, 0, 33, "Bombs\x10""Away") /* 4P: Bombs Away (MP1 ovl 0x22) */ \
    MP1MG(135, 1, 34, "Crane\x10Game") /* 1v3: Crane Game (MP1 ovl 0x23) */ \
    MP1MG(136, 1, 35, "Coin\x10Shower\x10""Flower") /* 1v3: Coin Shower Flower (MP1 ovl 0x24) */ \
    MP1MG(137, 0, 36, "Slot\x10""Car\x10""Derby") /* 4P: Slot Car Derby (MP1 ovl 0x25) */ \
    MP1MG(138, 0, 37, "Mario\x10""Bandstand") /* 4P: Mario Bandstand (MP1 ovl 0x26) */ \
    MP1MG(139, 2, 38, "Desert\x10""Dash") /* 2v2: Desert Dash (MP1 ovl 0x27) */ \
    MP1MG(140, 0, 39, "Shy\x10Guy\x10Says") /* 4P: Shy Guy Says (MP1 ovl 0x28) */ \
    MP1MG(141, 5, 40, "Limbo\x10""Dance") /* 1P: Limbo Dance (MP1 ovl 0x29) */ \
    MP1MG(142, 2, 41, "Bombsketball") /* 2v2: Bombsketball (MP1 ovl 0x2A) */ \
    MP1MG(143, 0, 42, "Cast\x10""Aways") /* 4P: Cast Aways (MP1 ovl 0x2B) */ \
    MP1MG(144, 0, 43, "Key\x3Dpa\x3DWay") /* 4P: Key-pa-Way (MP1 ovl 0x2C) */ \
    MP1MG(145, 0, 44, "Running\x10of\x10the\x10""Bulb") /* 4P: Running of the Bulb (MP1 ovl 0x2D) */ \
    MP1MG(146, 0, 45, "Hot\x10Rope\x10Jump") /* 4P: Hot Rope Jump (MP1 ovl 0x2E) */ \
    MP1MG(147, 2, 46, "Handcar\x10Havoc") /* 2v2: Handcar Havoc (MP1 ovl 0x2F) */ \
    MP1MG(148, 2, 47, "Deep\x10Sea\x10""Divers") /* 2v2: Deep Sea Divers (MP1 ovl 0x30) */ \
    MP1MG(149, 1, 48, "Piranha\x5Cs\x10Pursuit") /* 1v3: Piranha's Pursuit (MP1 ovl 0x31) */ \
    MP1MG(150, 1, 49, "Tug\x10o\x5C\x10War") /* 1v3 + Bowser Space: Tug o' War (MP1 ovl 0x32) */ \
    MP1MG(151, 1, 50, "Paddle\x10""Battle") /* 1v3: Paddle Battle (MP1 ovl 0x33) */ \
    MP1MG(152, 5, 51, "Bumper\x10""Ball\x10Maze\x10""1") /* 1P: Bumper Ball Maze 1 (MP1 ovl 0x34) */ \

#define MP1MG_TEXT_LIST \
    MP1MGTEXT(119, \
        "Alternate\x10pressing\x10\x0E\x03\x10""and\x10\x0E\x0C\x0Ato\x10""blow\x10up\x10the\x10""Bowser\x10""Balloon\x85\x0A\x0E\x04\x10""can\x10""be\x10used\x10instead\x10of\x10\x0E\x0C\x85", \
        "\x0E\x03\x10Push\x10""down\x10pump\x0A\x0E\x04\x5F\x0E\x0C\x10Pull\x10up\x10pump", \
        0, \
        "When\x10the\x10pump\x10""flashes\x82\x10it\x0Ais\x10""full\x10of\x10""air\x85\x10When\x10it\x5Cs\x0A""full\x82\x10you\x10""can\x10pump\x10lots\x10of\x0A""air\x10into\x10the\x10""balloon\x85") \
    MP1MGTEXT(100, \
        "When\x10you\x10Hip\x10""Drop\x10on\x10the\x10panels\x82\x0A""a\x10picture\x10will\x10""appear\x85\x10Remember\x0Awhere\x10the\x10pictures\x10""appear\x10""and\x0Atry\x10to\x10match\x10them\x10up\x85", \
        "\x0E\x01\x10Move\x10\x0E\x03\x10Jump\x0A\x0E\x03\x3F\x0E\x03\x10Hip\x10""Drop", \
        0, \
        "If\x10you\x10land\x10on\x10the\x0A""Bowser\x10Panel\x82\x10your\x10head\x0Aspins\x10""and\x10you\x10""can\x5Ct\x10move\x0A""for\x10""a\x10""few\x10seconds\x85") \
    MP1MGTEXT(102, \
        "Jump\x10to\x10hit\x10the\x10""block\x82\x10""and\x10try\x0Ato\x10match\x10the\x10pictures\x10shown\x85\x0AIf\x10you\x10get\x10three\x10of\x10the\x10same\x0Apicture\x82\x10you\x5Cll\x10win\x10""Coins\x85", \
        "\x0E\x01\x10Move\x10\x0E\x03\x10Jump", \
        0, \
        "If\x10you\x10match\x10up\x10the\x10Hat\x10Mark\x0Aor\x10the\x10Treasure\x10""Chest\x10Mark\x82\x0Ayou\x10win\x10lots\x10of\x10""Coins\x85") \
    MP1MGTEXT(103, \
        "Uncover\x10the\x10hidden\x10""arrows\x10""and\x0Atry\x10to\x10""find\x10the\x10Treasure\x10""Chest\x85\x0APress\x10\x0E\x03\x10repeatedly\x10to\x10""dig\x85\x0ARocks\x10""are\x10harder\x10to\x10""dig\x10through\x85", \
        "\x0E\x01\x10Move\x10\x0E\x03\x10""Dig", \
        0, \
        "The\x10hidden\x10""arrows\x10show\x0Athe\x10way\x10to\x10the\x10hidden\x0ATreasure\x10""Chest\x85") \
    MP1MGTEXT(104, \
        "Dive\x10into\x10the\x10sea\x10""and\x10""bring\x10up\x0Athe\x10Treasure\x10""Chests\x10""from\x10the\x0A""bottom\x85\x0APress\x10\x0E\x03\x10to\x10""dive\x85", \
        "\x0E\x01\x10Move\x10\x0E\x03\x10Swim", \
        0, \
        "You\x5Cll\x10start\x10to\x10""drown\x10if\x10you\x0A""are\x10underwater\x10too\x10long\x85\x0A""Come\x10""back\x10to\x10the\x10surface\x0A""for\x10""a\x10""breath\x10once\x10in\x10""a\x10while\x85") \
    MP1MGTEXT(105, \
        "The\x10Koopa\x10Troopas\x10hide\x10their\x0A""chests\x85\x0A""Find\x10the\x10Koopa\x10Troopa\x10that\x0Ahas\x10the\x10treasure\x85", \
        "\x0E\x01\x10Move\x10\x0E\x03\x10Jump\x0A\x0E\x04\x10""Attack\x0A\x0E\x03\x3F\x0E\x03\x10Hip\x10""Drop", \
        0, \
        "Watch\x10""carefully\x10to\x10see\x10which\x0AKoopa\x10Troopa\x10has\x10the\x10treasure\x0A""chest\x10""filled\x10with\x10""Coins\x85") \
    MP1MGTEXT(107, \
        "The\x10""Bob\x3Domb\x10has\x10""come\x85\x0APass\x10it\x10to\x10somebody\x10with\x10\x0E\x03\x0A""before\x10it\x10""explodes\x85", \
        "\x0E\x01\x10""Choose\x10""direction\x0A\x0E\x03\x10Pass\x10""Bob\x3Domb", \
        0, \
        "The\x10""Bob\x3Domb\x10gets\x10""bigger\x0A""and\x10""bigger\x10""as\x10it\x10is\x10""about\x0Ato\x10""explode\x85") \
    MP1MGTEXT(109, \
        "Drop\x10the\x10Treasure\x10""Chest\x10into\x0Athe\x10pipe\x10so\x10it\x10""falls\x10""down\x10to\x0Ayou\x85\x10Move\x10the\x10""chest\x10with\x10\x0E\x01\x0A""and\x10""drop\x10it\x10with\x10\x0E\x03\x85", \
        "\x1F\x01\x0A\x0E\x01\x10Move\x10""Chest\x0A\x0E\x03\x10""Drop\x10""Chest", \
        0, \
        "As\x10the\x10maze\x10scrolls\x10""by\x82\x0Awatch\x10""closely\x82\x10""and\x10wind\x0Ayour\x10way\x10to\x10the\x10top\x85") \
    MP1MGTEXT(110, \
        "Find\x10the\x10leader\x10of\x10the\x10""Boos\xC2\x0AThe\x10leader\x10is\x10the\x10""first\x10of\x0A""all\x10the\x10""Boos\x10to\x10move\x85", \
        "\x0E\x01\x10Move\x10\x0E\x03\x10Jump\x0A\x0E\x04\x10""Attack\x0A\x0E\x03\x3F\x0E\x03\x10Hip\x10""Drop", \
        0, \
        "You\x10""can\x10tell\x10which\x10""Boo\x0Amoves\x10""first\x10""by\x10watching\x0Atheir\x10shadows\x85") \
    MP1MGTEXT(111, \
        "When\x10the\x10music\x10stops\x82\x0Ait\x5Cs\x10""a\x10""dash\xC2\x10""Be\x10the\x0A""first\x10to\x10jump\x10up\x10""and\x10get\x10the\x0A""chest\x10on\x10the\x10""center\x10mushroom\x85", \
        "\x0E\x01\x10Move\x10\x0E\x03\x10Jump\x0A\x0E\x04\x10""Attack\x0A\x0E\x03\x3F\x0E\x03\x10Hip\x10""Drop", \
        0, \
        "You\x10never\x10know\x10when\x10the\x0Amusic\x10will\x10stop\x85\x0AOpen\x10your\x10""ears\x82\x10""and\x0Alisten\x10""carefully\x85") \
    MP1MGTEXT(112, \
        "Light\x10up\x10the\x10room\x10""before\x0Ayou\x10get\x10""caught\x10""by\x10""Boo\xC2\x0ARotate\x10\x0E\x01\x10to\x10light\x10up\x0Athe\x10light\x10""bulb\x85", \
        "\x0E\x01\x10Rotate\x10to\x10pedal", \
        0, \
        "You\x10""can\x5Ct\x10""defeat\x10""Boo\x10with\x0A""a\x10weak\x10light\x85\x10Rotate\x0A\x0E\x01\x10""as\x10much\x10""as\x10you\x10""can\x85") \
    MP1MGTEXT(113, \
        "Cut\x10the\x10""fossilized\x0A""characters\x10""free\x85\x0AUse\x10\x0E\x01\x10to\x10move\x10""and\x0A""cut\x10""along\x10the\x10line\x85", \
        "\x0E\x01\x10Move", \
        0, \
        "The\x10point\x10is\x10to\x10""cut\x10""as\x10""cleanly\x0A""as\x10you\x10possibly\x10""can\x85\x0AYou\x5Cll\x10get\x10the\x10most\x10points\x0A""by\x10staying\x10right\x10on\x10the\x10line\x85") \
    MP1MGTEXT(114, \
        "Pull\x10""and\x10tug\x10""Bowser\x5Cs\x10""face\x0Ato\x10try\x10to\x10match\x10the\x10""example\x85\x0APress\x10\x0E\x03\x10to\x10grab\x10the\x10""face\x82\x10then\x0Ahold\x10\x0E\x03\x10""and\x10move\x10\x0E\x01\x10to\x10pull\x10it\x85", \
        "\x0E\x01\x10Move\x10\x0E\x03\x10Grab\x0A\x0E\x04\x10Undo", \
        0, \
        "Watch\x10the\x10""example\x10""closely\x85\x0AThat\x5Cs\x10the\x10shortcut\x10to\x0Asuccess\x85") \
    MP1MGTEXT(115, \
        "Jump\x10on\x10the\x10Piranha\x10Plants\x0Athat\x10""come\x10out\x10of\x10the\x10pipes\x0A""and\x10knock\x10them\x10""back\x10""down\x85\x10Get\x0A""Coins\x10""for\x10""each\x10one\x10you\x10jump\x10on\x85", \
        "\x0E\x01\x10Move\x10\x0E\x03\x10Jump", \
        0, \
        "You\x10""can\x10reach\x10the\x10""farthest\x0A""flowers\x10with\x10""a\x10long\x10jump\x85\x0AHold\x10""down\x10\x0E\x03\x10to\x10""do\x10""a\x0Along\x10jump\x85") \
    MP1MGTEXT(116, \
        "Hit\x10the\x10player\x10in\x10the\x10""Bowser\x0ASuit\x10with\x10your\x10hammer\x85\x10The\x0Aperson\x10in\x10the\x10""Bowser\x10Suit\x10must\x0Arun\x10""away\x10until\x10time\x10is\x10up\x85", \
        "\x1F\x01\x0A\x0E\x01\x10Move\x10\x0E\x03\x10Jump", \
        "\x1F\x02\x10\x1F\x03\x10\x1F\x04\x0A\x0E\x01\x10Move\x10\x0E\x03\x10""Attack", \
        "The\x10player\x10in\x10the\x10""Bowser\x10Suit\x0A""can\x10""also\x10grab\x10the\x10""Coins\x10that\x0Aget\x10""bashed\x10out\x10of\x10him\x85") \
    MP1MGTEXT(117, \
        "Let\x5Cs\x10go\x10""Bowling\xC2\x10The\x0A""bowler\x10uses\x10\x0E\x01\x10to\x10""aim\x10the\x0Ashell\x82\x10while\x10the\x10people\x10who\x0A""are\x10pins\x10try\x10to\x10jump\x10""away\x85", \
        "\x1F\x01\x0A\x0E\x01\x10Move\x0A""Aim\x10shell\x0A\x0E\x03\x10Throw", \
        "\x1F\x02\x10\x1F\x03\x10\x1F\x04\x0A\x0E\x01\x10""Direction\x10of\x10Jump\x0A\x0E\x03\x10Jump", \
        "If\x10the\x10Koopa\x10Troopa\x10shell\x0Ahits\x10the\x10""edge\x10of\x10the\x10lane\x82\x0Athere\x5Cs\x10""an\x10""electric\x10shock\x82\x0A""and\x10the\x10game\x10""ends\x85") \
    MP1MGTEXT(118, \
        "Hip\x10""Drop\x10onto\x10the\x10""flat\x3Dtopped\x0Aposts\x85\x10Try\x10to\x10remember\x10which\x0A""are\x10""flat\x10""and\x10which\x10""are\x10pointy\x0A""before\x10the\x10""butterflies\x10land\x85", \
        "\x0E\x01\x10Move\x10\x0E\x03\x10Jump\x0A\x0E\x03\x3F\x0E\x03\x10Hip\x10""Drop", \
        0, \
        "Watch\x10""carefully\x85\x0ALook\x10""beneath\x10the\x10""butterflies\x82\x0A""and\x10you\x5Cll\x10see\x10parts\x10of\x10the\x0Aposts\x85") \
    MP1MGTEXT(120, \
        "When\x10you\x10hit\x10the\x10""blocks\x82\x0A""Coins\x10""come\x10out\x85\x10Jump\x10to\x0Ahit\x10the\x10""blocks\x82\x10""and\x10take\x0A""as\x10many\x10""Coins\x10""as\x10you\x10""can\x85", \
        "\x0E\x01\x10Move\x10\x0E\x03\x10Jump", \
        0, \
        "The\x10number\x10of\x10""Coins\x10is\x0A""different\x10""for\x10""each\x10""block\x85\x0AHit\x10""as\x10many\x10""blocks\x10""as\x10you\x0A""can\x10within\x10the\x10time\x10limit\x85") \
    MP1MGTEXT(121, \
        "Coins\x10""come\x10out\x10of\x10these\x10sturdy\x0A""blocks\x10when\x10you\x10""break\x10them\x85\x0AThe\x10person\x10with\x10the\x10hammer\x0A""can\x10""break\x10them\x10in\x10one\x10hit\x85", \
        "Person\x10with\x10the\x10Hammer\x0A\x0E\x01\x10Move\x0A\x0E\x03\x10Overhead\x10Swing\x0A\x0E\x04\x10Sideways\x10Swing", \
        "People\x10without\x10Hammer\x0A\x0E\x01\x10Move\x10\x0E\x03\x10Jump\x0A\x0E\x04\x10""Attack", \
        "If\x10you\x10get\x10""attacked\x82\x10you\x0Awill\x10""drop\x10the\x10hammer\x85\x0A""Anybody\x10""can\x10grab\x10the\x0A""dropped\x10hammer\x85") \
    MP1MGTEXT(122, \
        "The\x10""floor\x10""beneath\x10you\x10""breaks\x0Aup\x10""as\x10players\x10scamper\x10""across\x85\x0APress\x10\x0E\x04\x10repeatedly\x10to\x10skate\x0A""and\x10\x0E\x03\x10to\x10jump\x85", \
        "\x0E\x03\x10Jump\x0A\x0E\x04\x10Skate", \
        0, \
        "Use\x10jump\x10not\x10only\x10to\x10get\x10past\x0Aobstacles\x82\x10""but\x10""also\x10to\x10grab\x0A""Coins\x10that\x10""are\x10""floating\x10in\x0Athe\x10""air\x85") \
    MP1MGTEXT(123, \
        "Break\x10the\x10mountain\x10of\x0Astacked\x10""boxes\x85\x0AYou\x10""can\x10""find\x10""Coins\x10inside\x85", \
        "\x0E\x01\x10Move\x10\x0E\x03\x10Jump\x0A\x0E\x04\x10""Attack\x0A\x0E\x03\x3F\x0E\x03\x10Hip\x10""Drop", \
        0, \
        "In\x10the\x10""box\x10mountain\x82\x10there\x0A""are\x10""also\x10Whomp\x10""Blocks\x10that\x0A""bounce\x10you\x10""back\x10when\x10you\x0A""attack\x10them\x85") \
    MP1MGTEXT(124, \
        "These\x10platforms\x10will\x10""fall\x10""as\x0Ayou\x10jump\x10on\x10them\x85\x10Jump\x10""across\x0Athe\x10platforms\x10""and\x10""be\x10the\x0A""first\x10to\x10""cross\x10the\x10goal\x10line\x85", \
        "\x0E\x01\x10Move\x10\x0E\x03\x10Jump", \
        0, \
        "In\x10various\x10places\x10""above\x10the\x0Aplates\x82\x10there\x10""are\x10""Coins\x0A""floating\x10in\x10the\x10""air\x85\x10The\x0A""first\x10one\x10there\x10gets\x10them\x85") \
    MP1MGTEXT(125, \
        "Jump\x10""across\x10the\x10tops\x10of\x10the\x0ATeetering\x10Towers\x85\x10""Depending\x0Aon\x10where\x10you\x10land\x82\x10the\x10towers\x0Atilt\x10in\x10""a\x10""different\x10""direction\x85", \
        "\x0E\x01\x10Move\x10\x0E\x03\x10Jump", \
        0, \
        "Once\x10the\x10tower\x10teeters\x10over\x82\x0Ajump\x10with\x10""all\x10you\x5Cve\x10got\x85\x0AThen\x10you\x10""can\x10make\x10it\x10to\x0Athe\x10next\x10tower\x85") \
    MP1MGTEXT(126, \
        "Move\x10quickly\x10to\x10the\x10same\x0A""colored\x10Mushroom\x10""as\x10Toad\x5Cs\x0A""flag\x85\x10If\x10you\x5Cre\x10too\x10slow\x82\x0Athe\x10mushrooms\x10will\x10sink\x85", \
        "\x0E\x01\x10Move\x10\x0E\x03\x10Jump\x0A\x0E\x03\x3F\x0E\x03\x10Hip\x10""Drop", \
        0, \
        "Do\x10""a\x10Hip\x10""Drop\x10on\x10others\x0A""and\x10squish\x10them\x10""down\x85\x0AIf\x10you\x10squish\x10them\x82\x10they\x0A""can\x5Ct\x10move\x10""for\x10""a\x10moment\x85") \
    MP1MGTEXT(127, \
        "Try\x10to\x10get\x10the\x10""Coins\x10that\x0Athe\x10Hammer\x10""Bro\x10throws\x10""down\x85\x0A""But\x10watch\x10out\x82\x10""because\x10he\x0Athrows\x10hammers\x10too\x85", \
        "\x0E\x01\x10Move\x10\x0E\x03\x10Jump\x0A\x0E\x03\x3F\x0E\x03\x10Hip\x10""Drop", \
        0, \
        "If\x10you\x10""are\x10hit\x10""by\x10""a\x10hammer\x0A""at\x10the\x10""edge\x10of\x10the\x10tower\x82\x0Ayou\x10may\x10get\x10knocked\x10off\x82\x0Aso\x10""be\x10""careful\x85") \
    MP1MGTEXT(128, \
        "It\x5Cs\x10""a\x10""Coin\x3Dstealing\x10""free\x3D""for\x3D\x0A""all\xC2\x10Grab\x10players\x5C\x10""bags\x10""by\x0Apressing\x10\x0E\x04\x10repeatedly\x85\x10When\x0Agrabbed\x82\x10press\x10\x0E\x04\x10to\x10""escape\x85", \
        "\x0E\x01\x10Move\x10\x0E\x03\x10Jump\x0A\x0E\x04\x10Grab\x10""bag\x0AWhen\x10grabbing\x7B\x10steal\x0AWhen\x10grabbed\x7B\x10shake\x10""free", \
        0, \
        "If\x10you\x10get\x10grabbed\x82\x10you\x0A""can\x10""escape\x10without\x10losing\x0A""any\x10""Coins\x10""by\x10repeatedly\x0Apressing\x10\x0E\x04\x85") \
    MP1MGTEXT(129, \
        "Team\x10up\x10with\x10""another\x10player\x0A""for\x10""a\x10""Bobsled\x10Run\x85\x10Use\x0A\x0E\x01\x10to\x10""adjust\x10speed\x10""and\x10\x0E\x03\x0Ato\x10push\x10the\x10sled\x10""at\x10the\x10start\x85", \
        "\x0E\x01\x10Left\x5FRight\x10Steer\x0A""Forward\x10Speed\x10Up\x0A""Back\x10Slow\x10""Down\x0A\x0E\x03\x10Push\x10Sled", \
        0, \
        "If\x10you\x10touch\x10the\x10panels\x0A""found\x10on\x10the\x10""course\x82\x0Ayour\x10""Bobsled\x10will\x0Aspeed\x10up\x85") \
    MP1MGTEXT(130, \
        "Ride\x10your\x10""ball\x10""and\x10try\x10to\x0A""bump\x10the\x10others\x10into\x10the\x10sea\x85\x0AUse\x10\x0E\x01\x10to\x10roll\x10""around\x10on\x0Ayour\x10""ball\x85", \
        "\x0E\x01\x10Move", \
        0, \
        "Don\x5Ct\x10just\x10push\x10""all\x10the\x10time\x85\x0AIf\x10you\x10retreat\x82\x10too\x82\x10the\x0Aother\x10person\x5Cs\x10momentum\x10may\x0A""carry\x10them\x10into\x10the\x10ocean\x85") \
    MP1MGTEXT(131, \
        "The\x10person\x10on\x10the\x10tightrope\x0Amust\x10walk\x10to\x10the\x10goal\x10line\x85\x0APlayers\x10in\x10""boats\x10""can\x10shoot\x0Atheir\x10""cannons\x10with\x10\x0E\x03\x85", \
        "\x1F\x01\x0A\x0E\x01\x10Move", \
        "\x1F\x02\x10\x1F\x03\x10\x1F\x04\x0A\x0E\x01\x10Move\x10""Boat\x0A\x0E\x03\x10Shoot\x10""Cannon", \
        "You\x10""can\x10lose\x10your\x10""balance\x10not\x0Aonly\x10""from\x10""cannon\x10""balls\x82\x10""but\x0A""also\x10""from\x10strong\x10winds\x85") \
    MP1MGTEXT(132, \
        "A\x10stack\x10of\x10wood\x10""blocks\x10""comes\x0A""crashing\x10""down\x85\x10""Break\x10the\x0A""boxes\x10to\x10get\x10to\x10the\x10treasure\x0A""chest\x10on\x10top\x85", \
        "\x0E\x01\x10Move\x10\x0E\x03\x10Jump\x0A\x0E\x04\x10""Attack", \
        0, \
        "Don\x5Ct\x10mistakenly\x10""attack\x0Athe\x10""Blue\x10Thwomps\x10instead\x85\x0AYou\x5Cll\x10get\x10knocked\x10""away\x85") \
    MP1MGTEXT(133, \
        "Tilt\x10the\x10""frame\x10to\x10slide\x0Athe\x10shell\x82\x10revealing\x10the\x0Apicture\x10""beneath\x10the\x10panels\x85\x0AUncover\x10the\x10whole\x10picture\x85", \
        "\x0E\x01\x10Move\x10\x0E\x03\x10Jump", \
        0, \
        "The\x10""closer\x10to\x10the\x10""edge\x10you\x0Ago\x82\x10the\x10""bigger\x10the\x10""angle\x10of\x0Atilt\x85") \
    MP1MGTEXT(134, \
        "Cannons\x10""are\x10""aimed\x10""at\x10the\x0A""floating\x10island\x85\x10The\x10island\x0A""bobs\x10""and\x10tilts\x10with\x10the\x10waves\x82\x0Aso\x10""don\x5Ct\x10""fall\x10in\xC2", \
        "\x0E\x01\x10Move\x10\x0E\x03\x10Jump", \
        0, \
        "If\x10""a\x10""cannon\x10""ball\x10hits\x10the\x0Aisland\x82\x10your\x10head\x10spins\x10""and\x0Ayou\x10""can\x5Ct\x10move\x85\x10So\x10jump\x10the\x0Amoment\x10it\x10hits\x10to\x10""dodge\x10it\x85") \
    MP1MGTEXT(135, \
        "You\x10""are\x10the\x10""Crane\x10Game\x10""crane\x85\x0ATry\x10to\x10grab\x10the\x10prizes\x10""by\x0Apressing\x10\x0E\x03\x10repeatedly\x85\x10If\x0A""caught\x82\x10wiggle\x10""free\x10with\x10\x0E\x03\x85", \
        "\x1F\x01\x0A\x0E\x01\x10Move\x0A\x0E\x03\x10Lower\x10""Crane\x0A\x5Drepeatedly\x5E\x10Grab", \
        "\x1F\x02\x10\x1F\x03\x10\x1F\x04\x0A\x0E\x03\x10\x5Drepeatedly\x5E\x10wiggle", \
        "When\x10you\x10grab\x10somebody\x82\x0Ayou\x10steal\x10one\x3Dthird\x10of\x10""all\x0Atheir\x10""Coins\x85") \
    MP1MGTEXT(136, \
        "Coins\x10""fall\x10""down\x10in\x10""a\x10shower\x0Aon\x10the\x10""flower\x85\x10""Everybody\x82\x0A""collect\x10""as\x10many\x10""Coins\x10""as\x0Ayou\x10""can\x10get\x85", \
        "\x1F\x01\x0A\x0E\x01\x10Move\x10\x0E\x03\x10Jump", \
        "\x1F\x02\x10\x1F\x03\x10\x1F\x04\x0A\x0E\x01\x10Move\x10""Boat", \
        "The\x10""closer\x10to\x10the\x10""edge\x10of\x0Athe\x10""flower\x10you\x10get\x82\x10the\x0Amore\x10it\x10tilts\x85\x10""Don\x5Ct\x10get\x0Atoo\x10greedy\x10""and\x10""fall\x10in\x85") \
    MP1MGTEXT(137, \
        "Push\x10\x0E\x01\x10lightly\x82\x10""and\x10""drive\x0Ayour\x10Slot\x10""Car\x10to\x10the\x10""finish\x0Aline\x85\x10If\x10you\x10go\x10too\x10""fast\x82\x0Ayou\x5Cll\x10spin\x10out\x10in\x10the\x10""corners\x85", \
        "\x0E\x01\x10Push\x10Speed\x10Up\x0ALet\x10Go\x10Slow\x10""Down", \
        0, \
        "Smoking\x10tires\x10is\x10""a\x10sure\x0Asign\x10of\x10going\x10too\x10""fast\x85\x0AIf\x10you\x10""don\x5Ct\x10slow\x10""down\x82\x0Ayou\x5Cll\x10""definitely\x10spin\x10out\x85") \
    MP1MGTEXT(138, \
        "Be\x10""a\x10part\x10of\x10the\x10""Bandstand\xC2\x0A""Conduct\x10with\x10\x0E\x01\x10""and\x10play\x0Ainstruments\x10with\x10\x0E\x03\x85\x10Keep\x0Atime\x10to\x10""carry\x10the\x10tune\x85", \
        "\x1F\x01\x0A\x0E\x01\x10""Conduct\x0A\x1F\x02\x10\x1F\x03\x10\x1F\x04\x0A\x0E\x03\x10Play", \
        0, \
        "An\x10""example\x10is\x10played\x10""first\x0A""each\x10time\x82\x10so\x10play\x10in\x10time\x0A""as\x10the\x10""cursor\x10lines\x10up\x10with\x0Athe\x10marks\x10on\x10the\x10sheet\x10music\x85") \
    MP1MGTEXT(139, \
        "Break\x10into\x10teams\x10""for\x0A""a\x10ski\x10race\x10in\x10the\x10""desert\x85\x0APush\x10\x0E\x01\x10in\x10the\x10same\x0A""direction\x10""at\x10the\x10same\x10time\x85", \
        "\x0E\x01\x10Right\x10Step\x10With\x10Right\x10Leg\x0ALeft\x10Step\x10With\x10Left\x10Leg", \
        0, \
        "If\x10the\x10two\x10of\x10you\x10""don\x5Ct\x10push\x0A\x0E\x01\x10""at\x10the\x10same\x10time\x82\x10you\x5Cll\x0A""fall\x10""down\x85") \
    MP1MGTEXT(140, \
        "Raise\x10the\x10same\x10""color\x10""flag\x0A""as\x10the\x10Shy\x10Guy\x85\x0A\x0E\x03\x10is\x10white\x82\x10\x0E\x04\x10is\x10red\x85", \
        "\x0E\x03\x10Raise\x10White\x10""Flag\x0A\x0E\x04\x10Raise\x10Red\x10""Flag", \
        0, \
        "The\x10Shy\x10Guy\x10will\x10try\x10to\x0Atrick\x10you\x10""by\x10raising\x10two\x0A""flags\x10""at\x10once\x82\x10so\x10""be\x0A""careful\x85") \
    MP1MGTEXT(141, \
        "Do\x10""a\x10Limbo\x10""Dance\x10under\x10""all\x0Athe\x10Limbo\x10Sticks\x85\x10Lean\x10""back\x0A""and\x10jump\x10""forward\x10""by\x10pressing\x10\x0E\x03\x85", \
        "\x0E\x03\x10Lean\x10""Back\x0AMove\x10""Forward", \
        0, \
        "Don\x5Ct\x10press\x10\x0E\x03\x10if\x10it\x10looks\x0Alike\x10you\x10might\x10""fall\x10""down\x85\x0ASlowly\x10let\x10yourself\x10stand\x10up\x85") \
    MP1MGTEXT(142, \
        "It\x5Cs\x10""2\x3Don\x3D""2\x10""Bombsketball\xC2\x0AThe\x10""first\x10team\x10to\x10score\x82\x10wins\x85\x0APress\x10\x0E\x04\x10while\x10jumping\x10to\x10shoot\x85", \
        "Offense\x0A\x0E\x01\x10Move\x10\x0E\x03\x10Jump\x0A\x0E\x04\x10Pass\x0AWhen\x10Jumping\x82\x10Shoot", \
        "Defense\x0A\x0E\x01\x10Move\x10\x0E\x03\x10Jump\x0A\x0E\x04\x10Steal\x10""Ball", \
        "The\x10""closer\x10you\x10get\x10to\x10the\x0Agoal\x82\x10the\x10""easier\x10it\x10is\x10to\x0Amake\x10it\x10when\x10you\x10shoot\x85") \
    MP1MGTEXT(143, \
        "Many\x10""Coins\x10""are\x10""drifting\x10""by\x0Ain\x10the\x10wide\x82\x10wide\x10ocean\x85\x0APush\x10\x0E\x01\x10to\x10""cast\x10your\x10line\x82\x0A""and\x10rotate\x10\x0E\x01\x10to\x10reel\x10it\x10in\x85", \
        "\x0E\x01\x10""Flick\x10""Cast\x10Line\x0ARotate\x10Reel\x10Line", \
        0, \
        "To\x10""do\x10""a\x10long\x10""cast\x82\x0Apush\x10\x0E\x01\x10hard\x85\x0ATo\x10""do\x10""a\x10short\x10""cast\x82\x0Apush\x10\x0E\x01\x10lightly\x85") \
    MP1MGTEXT(144, \
        "Open\x10the\x10""door\x10without\x10letting\x0Athe\x10Spike\x10Koopas\x10get\x10the\x10key\x85\x0AIf\x10they\x10""do\x82\x10the\x10game\x10""ends\x85\x0APress\x10\x0E\x04\x10to\x10pass\x10the\x10key\x85", \
        "\x0E\x01\x10Move\x10\x0E\x03\x10Jump\x0A\x0E\x04\x10Throw\x10Key", \
        0, \
        "It\x10gets\x10""easier\x10to\x10pass\x0Ato\x10your\x10teammates\x10""as\x0ASpike\x10Koopas\x10""approach\x85") \
    MP1MGTEXT(145, \
        "Run\x10the\x10""bulb\x10""down\x10to\x0Athe\x10socket\x85\x0APunch\x10the\x10""Boos\x10""before\x10they\x0Agrab\x10you\x85", \
        "Person\x10with\x10Light\x10""Bulb\x0A\x0E\x01\x10Move\x10\x0E\x03\x10Jump", \
        "People\x10without\x10Light\x10""Bulb\x0A\x0E\x01\x10Move\x10\x0E\x03\x10Jump\x0A\x0E\x04\x10""Attack", \
        "If\x10somebody\x10gets\x10""caught\x10""by\x0A""a\x10""Boo\x82\x10""attack\x10to\x10""free\x10them\x85") \
    MP1MGTEXT(146, \
        "The\x10""flaming\x10rope\x10spins\x0A""and\x10spins\x85\x10Jump\x10the\x0Arope\x10without\x10touching\x0Athe\x10""flame\x85", \
        "\x0E\x03\x10Jump", \
        0, \
        "The\x10rope\x10will\x10gradually\x0Aspeed\x10up\x85") \
    MP1MGTEXT(147, \
        "Race\x10the\x10handcar\x10in\x0Ateams\x10of\x10two\x85\x10The\x10more\x0Athe\x10two\x10of\x10you\x10press\x10\x0E\x03\x82\x0Athe\x10""faster\x10you\x10will\x10go\x85", \
        "\x0E\x01\x10Lean\x10""Car\x0A\x0E\x03\x10Speed\x10Up\x0A\x0E\x04\x10""Brake", \
        0, \
        "If\x10you\x10move\x10\x0E\x01\x10left\x10or\x10right\x0A""against\x10the\x10lean\x82\x10you\x10""can\x10go\x0A""around\x10""corners\x10without\x0Alosing\x10speed\x85") \
    MP1MGTEXT(148, \
        "Team\x10up\x10to\x10help\x10raise\x10the\x0Atreasure\x10""chests\x10""at\x10the\x10""bottom\x0Aof\x10the\x10ocean\x85\x10Press\x10\x0E\x03\x10to\x10swim\x0A""and\x10rotate\x10\x0E\x01\x10to\x10reel\x10in\x85", \
        "\x1F\x01\x10\x1F\x03\x0A\x0E\x01\x10Rotate\x10to\x10Reel\x10In\x0AMove\x10""Boat\x10Left\x10to\x10Right", \
        "\x1F\x02\x10\x1F\x04\x0A\x0E\x01\x10Move\x10\x0E\x03\x10Swim", \
        "It\x5Cs\x10impossible\x10to\x10""bring\x10up\x0Alarger\x10treasure\x10""chests\x10""by\x0Ayourself\x85\x10Two\x10people\x10must\x0A""cooperate\x10to\x10""bring\x10it\x10up\x85") \
    MP1MGTEXT(149, \
        "Press\x10\x0E\x04\x10repeatedly\x10to\x10""escape\x0Athe\x10Piranha\x10Plant\x85\x10Players\x0Aon\x10the\x10""cloud\x10Hip\x10""Drop\x10to\x10""feed\x0Athe\x10Piranha\x10Plant\x10with\x10rain\x85", \
        "\x1F\x01\x0A\x0E\x03\x10Jump\x0A\x0E\x04\x10Run", \
        "\x1F\x02\x10\x1F\x03\x10\x1F\x04\x0A\x0E\x01\x10Move\x10\x0E\x03\x10Jump\x0A\x0E\x03\x3F\x0E\x03\x10Hip\x10""Drop", \
        "As\x10it\x10rains\x10on\x10the\x0APiranha\x10Plant\x82\x10it\x10gets\x0A""bigger\x10""and\x10""can\x10jump\x0A""farther\x85") \
    MP1MGTEXT(150, \
        "It\x5Cs\x10""a\x10""3\x3Dvs\x3D""1\x10Tug\x10o\x5C\x10War\x0A""against\x10the\x10player\x10in\x10the\x0A""Bowser\x10Suit\x85\x10Rotate\x10\x0E\x01\x0Ato\x10pull\x10the\x10rope\x85", \
        "\x0E\x01\x10Rotate\x10to\x10Pull\x10Rope", \
        0, \
        "Just\x10rotate\x10your\x10\x0E\x01\xC2\x0AWhen\x10you\x10""fall\x10""from\x10the\x10""cliff\x82\x0Ayou\x10get\x10""eaten\x10""by\x10""a\x10giant\x0APiranha\x10Plant\x85") \
    MP1MGTEXT(151, \
        "Paddle\x10your\x10""boat\x10""down\x10the\x10river\x0Awith\x10\x0E\x01\x85\x10Shy\x10Guys\x10hiding\x10on\x0Athe\x10""banks\x10will\x10poke\x10you\x10with\x0Aspears\x10if\x10you\x10get\x10too\x10""close\x85", \
        "\x0E\x01\x10Rotate\x10to\x10Paddle", \
        0, \
        "Rotate\x10your\x10\x0E\x01\x10quickly\x0A""and\x10""completely\xC2\x0AIf\x10the\x10Shy\x10Guy\x5Cs\x10spear\x0Apokes\x10you\x82\x10you\x10lose\x10""Coins\x85") \
    MP1MGTEXT(152, \
        "Ride\x10the\x10""ball\x10""all\x10the\x0Away\x10to\x10the\x10goal\x10line\x85\x0APush\x10\x0E\x01\x10slowly\x10to\x10move\x0A""carefully\x10""along\x10the\x10path\x85", \
        "\x0E\x01\x10Move", \
        0, \
        "Be\x10""careful\x10of\x10the\x10timer\xC2\x0AIf\x10you\x10go\x10too\x10slow\x82\x0Atime\x10will\x10run\x10out\x85") \

#define MP1MG_COUNT 50
#define MP1MG_FIRST (MP2MG_FIRST + MP2MG_COUNT)

#undef PORTMG_END
#define PORTMG_END (MP1MG_FIRST + MP1MG_COUNT) /* one past the last ported (MP7 + MP3 + MP2 + MP1) row */

#endif
