/* MP3 port: every MP3 minigame MP4 knows about. Rows follow the MP7 rows in mgInfoTbl
 * (MP3MG_FIRST on). Order is fixed: never insert, only append.
 * Generated from tools/n64mg/mp3_catalog.json via tools/n64mg/gen_mg_lists.py.
 * MP3MG(no, mp4 type, MP3 rules picture (data/mp3instpic.bin file), name in MP4's font encoding)
 */
#ifndef MP3MG_LIST_H
#define MP3MG_LIST_H

#include "mp7/mp7mg_list.h"


#define MP3MG_LIST \
    MP3MG(357, 9, 60, "Tick\x10Tock\x10Hop") /* Duel: Tick Tock Hop (MP3 ovl 0x39) */ \
    MP3MG(355, 9, 56, "Silly\x10Screws") /* Duel: Silly Screws (MP3 ovl 0x37) */ \
    MP3MG(349, 9, 50, "Vine\x10With\x10Me") /* Duel: Vine With Me (MP3 ovl 0x31) */ \
    MP3MG(322, 0, 21, "Toadstool\x10Titan") /* 4P: Toadstool Titan (MP3 ovl 0x16) */ \
    MP3MG(301, 1, 0, "Hand\x82\x10Line\x10""and\x10Sinker") /* 1v3: Hand, Line and Sinker (MP3 ovl 0x01) */ \
    MP3MG_N64(302, 1, 1, "Coconut\x10""Conk") /* 1v3: Coconut Conk (MP3 ovl 0x02) */ \
    MP3MG_N64(303, 1, 2, "Spotlight\x10Swim") /* 1v3: Spotlight Swim (MP3 ovl 0x03) */ \
    MP3MG(304, 1, 3, "Boulder\x10""Ball") /* 1v3: Boulder Ball (MP3 ovl 0x04) */ \
    MP3MG(305, 1, 4, "Crazy\x10""Cogs") /* 1v3: Crazy Cogs (MP3 ovl 0x05) */ \
    MP3MG(306, 1, 5, "Hide\x10""and\x10Sneak") /* 1v3: Hide and Sneak (MP3 ovl 0x06) */ \
    MP3MG(307, 1, 6, "Ridiculous\x10Relay") /* 1v3: Ridiculous Relay (MP3 ovl 0x07) */ \
    MP3MG(308, 1, 7, "Thwomp\x10Pull") /* 1v3: Thwomp Pull (MP3 ovl 0x08) */ \
    MP3MG(309, 1, 8, "River\x10Raiders") /* 1v3: River Raiders (MP3 ovl 0x09) */ \
    MP3MG(310, 1, 9, "Tidal\x10Toss") /* 1v3: Tidal Toss (MP3 ovl 0x0A) */ \
    MP3MG(311, 2, 10, "Eatsa\x10Pizza") /* 2v2: Eatsa Pizza (MP3 ovl 0x0B) */ \
    MP3MG(312, 2, 11, "Baby\x10""Bowser\x10""Broadside") /* 2v2: Baby Bowser Broadside (MP3 ovl 0x0C) */ \
    MP3MG(313, 2, 12, "Pump\x82\x10Pump\x10""and\x10""Away") /* 2v2: Pump, Pump and Away (MP3 ovl 0x0D) */ \
    MP3MG(314, 2, 13, "Hyper\x10Hydrants") /* 2v2: Hyper Hydrants (MP3 ovl 0x0E) */ \
    MP3MG(315, 2, 14, "Picking\x10Panic") /* 2v2: Picking Panic (MP3 ovl 0x0F) */ \
    MP3MG(316, 2, 15, "Cosmic\x10""Coaster") /* 2v2: Cosmic Coaster (MP3 ovl 0x10) */ \
    MP3MG(317, 2, 16, "Puddle\x10Paddle") /* 2v2: Puddle Paddle (MP3 ovl 0x11) */ \
    MP3MG(318, 2, 17, "Etch\x10\x5Cn\x5C\x10""Catch") /* 2v2: Etch 'n' Catch (MP3 ovl 0x12) */ \
    MP3MG(319, 2, 18, "Log\x10Jam") /* 2v2: Log Jam (MP3 ovl 0x13) */ \
    MP3MG(320, 2, 19, "Slot\x10Synch") /* 2v2: Slot Synch (MP3 ovl 0x14) */ \
    MP3MG(321, 0, 20, "Treadmill\x10Grill") /* 4P: Treadmill Grill (MP3 ovl 0x15) */ \
    MP3MG(323, 0, 22, "Aces\x10High") /* 4P: Aces High (MP3 ovl 0x17) */ \
    MP3MG(324, 0, 23, "Bounce\x10\x5Cn\x5C\x10Trounce") /* 4P: Bounce 'n' Trounce (MP3 ovl 0x18) */ \
    MP3MG(325, 0, 24, "Ice\x10Rink\x10Risk") /* 4P: Ice Rink Risk (MP3 ovl 0x19) */ \
    MP3MG(326, 4, 25, "Locked\x10Out") /* Battle: Locked Out (MP3 ovl 0x1A) */ \
    MP3MG(327, 0, 26, "Chip\x10Shot\x10""Challenge") /* 4P: Chip Shot Challenge (MP3 ovl 0x1B) */ \
    MP3MG(328, 0, 27, "Parasol\x10Plummet") /* 4P: Parasol Plummet (MP3 ovl 0x1C) */ \
    MP3MG(329, 0, 28, "Messy\x10Memory") /* 4P: Messy Memory (MP3 ovl 0x1D) */ \
    MP3MG_N64(330, 0, 29, "Picture\x10Imperfect") /* 4P: Picture Imperfect (MP3 ovl 0x1E) */ \
    MP3MG(331, 0, 32, "Mario\x5Cs\x10Puzzle\x10Party") /* 4P: Mario's Puzzle Party (MP3 ovl 0x1F) */ \
    MP3MG(332, 0, 33, "The\x10""Beat\x10Goes\x10On") /* 4P: The Beat Goes On (MP3 ovl 0x20) */ \
    MP3MG_N64(333, 0, 34, "M\x85P\x85I\x85Q\x85") /* 4P: M.P.I.Q. (MP3 ovl 0x21) */ \
    MP3MG(334, 0, 35, "Curtain\x10""Call") /* 4P: Curtain Call (MP3 ovl 0x22) */ \
    MP3MG(335, 0, 36, "Water\x10Whirled") /* 4P: Water Whirled (MP3 ovl 0x23) */ \
    MP3MG(336, 0, 37, "Frigid\x10""Bridges") /* 4P: Frigid Bridges (MP3 ovl 0x24) */ \
    MP3MG(337, 0, 38, "Awful\x10Tower") /* 4P: Awful Tower (MP3 ovl 0x25) */ \
    MP3MG(338, 0, 39, "Cheep\x10""Cheep\x10""Chase") /* 4P: Cheep Cheep Chase (MP3 ovl 0x26) */ \
    MP3MG(339, 0, 40, "Pipe\x10""Cleaners") /* 4P: Pipe Cleaners (MP3 ovl 0x27) */ \
    MP3MG(340, 0, 41, "Snowball\x10Summit") /* 4P: Snowball Summit (MP3 ovl 0x28) */ \
    MP3MG(341, 4, 42, "All\x10""Fired\x10Up") /* Battle: All Fired Up (MP3 ovl 0x29) */ \
    MP3MG(342, 4, 43, "Stacked\x10""Deck") /* Battle: Stacked Deck (MP3 ovl 0x2A) */ \
    MP3MG(343, 4, 44, "Three\x10""Door\x10Monty") /* Battle: Three Door Monty (MP3 ovl 0x2B) */ \
    MP3MG(344, 0, 45, "Rockin\x5C\x10Raceway") /* 4P: Rockin' Raceway (MP3 ovl 0x2C) */ \
    MP3MG(345, 4, 46, "Merry\x3DGo\x3D""Chomp") /* Battle: Merry-Go-Chomp (MP3 ovl 0x2D) */ \
    MP3MG(346, 4, 47, "Slap\x10""Down") /* Battle: Slap Down (MP3 ovl 0x2E) */ \
    MP3MG(347, 4, 48, "Storm\x10""Chasers") /* Battle: Storm Chasers (MP3 ovl 0x2F) */ \
    MP3MG(348, 4, 49, "Eye\x10Sore") /* Battle: Eye Sore (MP3 ovl 0x30) */ \
    MP3MG(350, 9, 51, "Popgun\x10Pick\x3DOff") /* Duel: Popgun Pick-Off (MP3 ovl 0x32) */ \
    MP3MG(351, 9, 52, "End\x10of\x10the\x10Line") /* Duel: End of the Line (MP3 ovl 0x33) */ \
    MP3MG(352, 9, 53, "Bowser\x10Toss") /* Duel: Bowser Toss (MP3 ovl 0x34) */ \
    MP3MG(353, 9, 54, "Baby\x10""Bowser\x10""Bonkers") /* Duel: Baby Bowser Bonkers (MP3 ovl 0x35) */ \
    MP3MG(354, 9, 55, "Motor\x10Rooter") /* Duel: Motor Rooter (MP3 ovl 0x36) */ \
    MP3MG(356, 9, 57, "Crowd\x10""Cover") /* Duel: Crowd Cover (MP3 ovl 0x38) */ \
    MP3MG(358, 9, 61, "Fowl\x10Play") /* Duel: Fowl Play (MP3 ovl 0x3A) */ \
    MP3MG(359, 5, 62, "Winner\x5Cs\x10Wheel") /* Item: Winner's Wheel (MP3 ovl 0x3B) */ \
    MP3MG(360, 5, 63, "Hey\x82\x10""Batter\x82\x10""Batter\xC2") /* Item: Hey, Batter, Batter! (MP3 ovl 0x3C) */ \
    MP3MG(361, 5, 64, "Bobbing\x10""Bow\x3Dloons") /* Item: Bobbing Bow-loons (MP3 ovl 0x3D) */ \
    MP3MG(362, 5, 65, "Dorrie\x10""Dip") /* Item: Dorrie Dip (MP3 ovl 0x3E) */ \
    MP3MG(363, 5, 66, "Swinging\x10with\x10Sharks") /* Item: Swinging with Sharks (MP3 ovl 0x3F) */ \
    MP3MG(364, 5, 67, "Swing\x10\x5Cn\x5C\x10Swipe") /* Item: Swing 'n' Swipe (MP3 ovl 0x40) */ \
    MP3MG(365, 5, 69, "Stardust\x10""Battle") /* Boss: Stardust Battle (MP3 ovl 0x41) */ \
    MP3MG(366, 5, 70, "Game\x10Guy\x5Cs\x10Roulette") /* GameGuy: Game Guy's Roulette (MP3 ovl 0x42) */ \
    MP3MG(367, 5, 71, "Game\x10Guy\x5Cs\x10Lucky\x10""7") /* GameGuy: Game Guy's Lucky 7 (MP3 ovl 0x43) */ \
    MP3MG(368, 5, 72, "Game\x10Guy\x5Cs\x10Magic\x10""Boxes") /* GameGuy: Game Guy's Magic Boxes (MP3 ovl 0x44) */ \
    MP3MG(369, 5, 73, "Game\x10Guy\x5Cs\x10Sweet\x10Surprise") /* GameGuy: Game Guy's Sweet Surprise (MP3 ovl 0x45) */ \
    MP3MG(370, 5, 74, "Dizzy\x10""Dinghies") /* Rare: Dizzy Dinghies (MP3 ovl 0x46) */ \
    MP3MG(371, 5, 77, "Mario\x5Cs\x10Puzzle\x10Party\x10Pro") /* Rare (shared ovl 0x1F with 331): Mario's Puzzle Party Pro (MP3 ovl 0x1F) */ \

#define MP3MG_TEXT_LIST \
    MP3MGTEXT(357, \
        "Stand\x10on\x10the\x10""clock\x5Cs\x10hour\x10hand\x0A""and\x10jump\x10the\x10minute\x10hand\x0A""as\x10you\x10spin\x10""around\xC2", \
        "\x0E\x03\x10Jump", \
        0, \
        "The\x10""clock\x10hands\x10will\x10suddenly\x0Aspeed\x10up\x82\x10slow\x10""down\x10""and\x0A""even\x10""change\x10""directions\xC2\x0AYou\x5C""d\x10""better\x10pay\x10""attention\xC2") \
    MP3MGTEXT(355, \
        "Line\x10up\x10the\x10nuts\x0A""and\x10""advance\x10rapidly\xC2", \
        "\x0E\x03\x10\x5DRepeatedly\x5E\x10Spin\x0A""Counterclockwise\x0A\x0E\x04\x10\x5DRepeatedly\x5E\x10Spin\x0A""Clockwise", \
        0, \
        "If\x10you\x10spin\x10the\x10nut\x10too\x0Aquickly\x82\x10it\x10will\x10take\x10time\x0Ato\x10stop\xC2") \
    MP3MGTEXT(349, \
        "Use\x10vines\x10to\x10swing\x10your\x10way\x0Aout\x10of\x10the\x10Piranha\x10Plant\x10""Forest\xC2", \
        "\x0E\x03\x10Release\x10Vine", \
        0, \
        "If\x10you\x10time\x10it\x10right\x82\x10there\x0Amay\x10""be\x10places\x10where\x0Ayou\x10""can\x10skip\x10""a\x10vine\xC2") \
    MP3MGTEXT(322, \
        "Break\x10the\x10""blocks\x10to\x0A""find\x10the\x10Mushroom\x85\x0A""Defeat\x10your\x10rivals\x10""by\x0A""crashing\x10into\x10them\x85", \
        "Before\x10powering\x10up\x0A\x0E\x01\x10Move\x0A\x0E\x03\x10Jump\x0A\x0E\x04\x10""Attack", \
        "After\x10powering\x10up\x0A\x0E\x01\x10Move", \
        "You\x10""cannot\x10""defeat\x10""a\x10player\x0Awho\x10has\x10powered\x10up\x85\x0AJust\x10run\x10""away\x85") \
    MP3MGTEXT(301, \
        "Reel\x10in\x10the\x10""3\x10who\x0Ahave\x10""become\x10""fish\x85\x0AIf\x10""all\x10get\x10""caught\x82\x10the\x0Asingle\x10player\x10wins\x85", \
        "\x1F\x01\x0A\x0E\x01\x10Left\x10\x5F\x10Right\x10""Aim\x0A\x0E\x01\x10""Down\x10""Adjust\x10""Distance\x0A\x0E\x03\x10""Cast\x10Magic\x10Hand", \
        "\x1F\x02\x10\x1F\x03\x10\x1F\x04\x0A\x0E\x01\x10""Adjust\x10""Direction\x0A\x0E\x03\x10Swim\x10""Forward", \
        "You\x10""can\x10move\x10the\x10Magic\x0AHand\x10""a\x10little\x10""after\x10you\x10""cast\x85") \
    MP3MGTEXT(302, \
        "Use\x10the\x10Ground\x10Pound\x10to\x0Ahit\x10the\x10player\x10in\x10the\x10""barrel\x0Awith\x10""coconuts\x85", \
        "\x1F\x01\x0A\x0E\x01\x10Move", \
        "\x1F\x02\x10\x1F\x03\x10\x1F\x04\x0A\x0E\x01\x10Move\x0A\x0E\x03\x3F\x0E\x03\x10Ground\x10Pound", \
        "Once\x10it\x5Cs\x10moving\x82\x10it\x5Cs\x10hard\x0Ato\x10stop\x10the\x10""barrel\x85\x10Move\x0A""carefully\x82\x10""and\x10""don\x5Ct\x10panic\x85") \
    MP3MGTEXT(303, \
        "Catch\x10the\x10swimmer\x10""by\x10shining\x0A""all\x10the\x10searchlights\x10on\x10him\x10or\x0Aher\x10""at\x10the\x10same\x10time\x85", \
        "\x1F\x01\x0A\x0E\x01\x10Move\x0A\x0E\x03\x10""Dive", \
        "\x1F\x02\x10\x1F\x03\x10\x1F\x04\x0A\x0E\x01\x10Move\x10Searchlight", \
        "The\x10swimmer\x10temporarily\x0Astops\x10""after\x10he\x10or\x10she\x10""dives\x85\x0ATry\x10to\x10shine\x10your\x10searchlight\x0Aon\x10the\x10swimmer\x10""at\x10that\x10point\x85") \
    MP3MGTEXT(304, \
        "Use\x10the\x10machine\x10""at\x10the\x10summit\x0Ato\x10roll\x10""boulders\x10""down\x10the\x10slope\x0A""and\x10prevent\x10the\x10other\x0A""3\x10players\x10""from\x10""climbing\x10up\x85", \
        "\x1F\x01\x0A\x0E\x01\x10""Aim\x10""Boulder\x0A\x0E\x03\x10""Drop\x10""Boulder", \
        "\x1F\x02\x10\x1F\x03\x10\x1F\x04\x0A\x0E\x01\x10Move", \
        "Knocking\x10multiple\x10players\x10""down\x0A""at\x10once\x10is\x10the\x10key\x85\x0A""As\x10you\x5Cre\x10""dropping\x10the\x10""boulder\x82\x0Atry\x10""bouncing\x10it\x10off\x10the\x10walls\x85") \
    MP3MGTEXT(305, \
        "Three\x10players\x7B\x10Try\x10to\x10""avoid\x10""all\x0Aof\x10the\x10incoming\x10""Bullet\x10""Bills\x85\x0ASingle\x10player\x7B\x10Spin\x10the\x10""cog\x10the\x0Aother\x10players\x10""are\x10standing\x10on\x85", \
        "\x1F\x01\x0A\x0E\x01\x10Spin\x10""Cog", \
        "\x1F\x02\x10\x1F\x03\x10\x1F\x04\x0A\x0E\x01\x10Move", \
        "If\x10one\x10player\x10remains\x10till\x10the\x0A""end\x82\x10the\x10""3\x3Dplayer\x10team\x10wins\x85\x0ASo\x82\x10""even\x10if\x10you\x10""are\x10""all\x10""alone\x82\x0Akeep\x10trying\x10""and\x10""don\x5Ct\x10give\x10up\x85") \
    MP3MGTEXT(306, \
        "Three\x10players\x7B\x10While\x10the\x0A""curtain\x10is\x10open\x82\x10use\x10\x0E\x01\x10to\x10hide\x85\x0AIf\x10the\x10single\x10player\x10guesses\x0Ayour\x10hiding\x10place\x82\x10you\x10lose\x85", \
        "\x1F\x01\x0A\x0E\x01\x10Move\x0A\x0E\x03\x10Push\x10Switch", \
        "\x1F\x02\x10\x1F\x03\x10\x1F\x04\x0A\x0E\x01\x10""Choose\x10Hiding\x10Place", \
        "A\x10hiding\x10place\x10will\x10""disappear\x0A""after\x10the\x10seeker\x10has\x10""chosen\x0Ait\x85\x10""Be\x10""careful\x10""as\x10the\x10hiding\x0Aplaces\x10""decrease\x85") \
    MP3MGTEXT(307, \
        "Everyone\x10has\x10""a\x10""different\x0Avehicle\x10in\x10this\x10race\x85\x0AIt\x5Cs\x10""a\x10""3\x3Don\x3D""1\x10relay\x85", \
        "\x1F\x01\x0A\x0E\x01\x10Up\x10\x5F\x10""Down\x10Move\x0A\x0E\x01\x10Right\x10Speed\x10Up\x0A\x0E\x01\x10Left\x10Slow\x10""Down", \
        "\x1F\x02\x0A\x0E\x03\x10Paddle\x10Right\x10Oar\x0A\x0E\x04\x10Paddle\x10Left\x10Oar\x0A\x1F\x03\x0A\x0E\x01\x10Up\x10\x3F\x10\x0E\x03\x10\x3F\x10\x0E\x01\x10""Down\x10\x3F\x10\x0E\x03\x10\x3F\x0A\x0E\x01\x10Up\x10\x3F\x10\x0E\x04\x10\x3F\x10\x0E\x01\x10""Down\x10\x3F\x10\x0E\x04\x0ARepeat\x10to\x10Proceed\x0A\x1F\x04\x0A\x0E\x03\x10\x5DRepeatedly\x5E\x10Proceed", \
        "The\x10""controls\x10vary\x10""for\x0A""each\x10vehicle\x85\x0A""Be\x10""careful\x10to\x10use\x10the\x0A""controls\x10""correctly\x85") \
    MP3MGTEXT(308, \
        "Press\x10the\x10""buttons\x10the\x0AThwomps\x10tell\x10you\x10to\x10with\x10good\x0Atiming\x10to\x10move\x10your\x10sled\x0A""forward\x85", \
        "\x1F\x01\x0A\x0E\x03\x5F\x0E\x04\x5F\x0E\x0C\x10Move\x10Sled", \
        "\x1F\x02\x0A\x0E\x0C\x10Move\x10Sled\x0A\x1F\x03\x0A\x0E\x04\x10Move\x10Sled\x0A\x1F\x04\x0A\x0E\x03\x10Move\x10Sled", \
        "If\x10you\x10press\x10the\x10wrong\x10""button\x82\x0Athe\x10Thwomps\x10will\x10get\x0A""confused\x10""and\x10pause\x85\x10""Be\x0A""careful\x10not\x10to\x10make\x10mistakes\x85") \
    MP3MGTEXT(309, \
        "Ride\x10on\x10Koopa\x10shells\x10""and\x0Atry\x10to\x10""collect\x10""coins\x10""as\x0Athey\x10""flow\x10""down\x10the\x10river\x85", \
        "\x0E\x01\x10Left\x10\x5F\x10Right\x10Move", \
        0, \
        "If\x10you\x10hit\x10""a\x10""floating\x10log\x82\x0Ayou\x10won\x5Ct\x10""be\x10""able\x10to\x10""collect\x0A""coins\x10""for\x10""a\x10short\x10time\x85") \
    MP3MGTEXT(310, \
        "Jump\x10to\x10""avoid\x10the\x10waves\x0A""caused\x10""by\x10the\x10player\x10in\x0Athe\x10""boat\x85", \
        "\x1F\x01\x0A\x0E\x03\x3F\x0E\x03\x10Ground\x10Pound", \
        "\x1F\x02\x10\x1F\x03\x10\x1F\x04\x0A\x0E\x01\x10Move\x0A\x0E\x03\x10Jump", \
        "The\x10size\x10of\x10the\x10wave\x10""depends\x0Aon\x10the\x10height\x10of\x10your\x10Ground\x0APound\x85\x10Just\x10jumping\x10will\x10""also\x0A""cause\x10""a\x10wave\x85") \
    MP3MGTEXT(311, \
        "Work\x10together\x10to\x10gobble\x0Aup\x10""a\x10giant\x10pizza\x85\x0AThe\x10team\x10that\x10""eats\x0Athe\x10most\x82\x10wins\x85", \
        "\x0E\x01\x10Move\x0A\x0E\x03\x10\x5DRepeatedly\x5E\x10""Eat", \
        0, \
        "Toppings\x10""are\x10tough\x10to\x10""eat\x82\x10so\x0Ayou\x10have\x10to\x10press\x10\x0E\x03\x10more\x0Atimes\x10to\x10""finish\x10them\x85") \
    MP3MGTEXT(312, \
        "Aim\x10your\x10""cannon\x10""at\x10the\x0A""Baby\x10""Bowser\x10target\x82\x10then\x0A""fire\x10""away\xC2", \
        "\x0E\x01\x10""Aim\x10""Cannon\x0A\x0E\x03\x10""Fire", \
        0, \
        "The\x10""Baby\x10""Bowser\x10target\x0Amoves\x10""about\x10randomly\x85\x0A""Aim\x10your\x10""cannon\x0A""carefully\x10""and\x10shoot\x10to\x10win\x85") \
    MP3MGTEXT(313, \
        "Press\x10\x0E\x03\x10""and\x10\x0E\x04\x10with\x10good\x0Atiming\x10to\x10pump\x10up\x10your\x0Arocket\x85\x10The\x10team\x10whose\x0Arocket\x10""flies\x10higher\x82\x10wins\x85", \
        "\x0E\x03\x10Push\x10Pump\x10""Down\x0A\x0E\x04\x10\x5D\x0E\x0C\x5E\x10Pull\x10Pump\x10Up", \
        0, \
        "Push\x10the\x10pump\x10""down\x10when\x10it\x0A""flashes\x10to\x10send\x10the\x10most\x10""air\x10to\x0Athe\x10rocket\x85") \
    MP3MGTEXT(314, \
        "Douse\x10the\x10""flames\x10""from\x10the\x0APodoboo\x85\x0AThe\x10team\x10that\x10puts\x10out\x10the\x0Amost\x10""flames\x82\x10wins\x85", \
        "\x1F\x01\x10\x1F\x03\x0A\x0E\x01\x10""Aim\x10Water\x0A\x0E\x03\x10Spray", \
        "\x1F\x02\x10\x1F\x04\x0A\x0E\x03\x10Push\x10Pump\x10""Down\x0A\x0E\x04\x10\x5D\x0E\x0C\x5E\x10Pull\x10Pump\x10Up", \
        "The\x10hose\x10will\x10spray\x10when\x0Ayou\x10press\x10\x0E\x03\x85\x10""But\x10the\x0A""distance\x10you\x10""can\x10reach\x0Awill\x10""become\x10shorter\x85") \
    MP3MGTEXT(315, \
        "Grab\x10the\x10""cherries\x10""from\x10Woody\x82\x0Athen\x10pass\x10them\x10to\x10your\x0Apartner\x10to\x10put\x10in\x10the\x10""basket\x85", \
        "\x0E\x03\x10Press\x7B\x10Grab\x10""Cherries\x0A\x0E\x03\x10Release\x7B\x10Release\x10""Cherries", \
        0, \
        "The\x10""distance\x10the\x10""cherries\x0A""fly\x10""depends\x10on\x10their\x10size\x85\x0ATry\x10to\x10match\x10your\x10timing\x0Ato\x10their\x10size\x85") \
    MP3MGTEXT(316, \
        "Hop\x10in\x10""a\x10two\x3Dperson\x10""coaster\x82\x0A""avoid\x10the\x10signs\x10""and\x10race\x0Atoward\x10the\x10goal\x85", \
        "\x0E\x01\x10Left\x10\x5F\x10Right\x10Move", \
        0, \
        "If\x10you\x10hit\x10the\x10signs\x82\x0Athe\x10speed\x10of\x10your\x10""coaster\x0Awill\x10""decrease\x85") \
    MP3MGTEXT(317, \
        "Climb\x10""aboard\x10""a\x10two\x3Dperson\x0Araft\x10""and\x10""collect\x10the\x10""coins\x0Athrown\x10""by\x10the\x10Hammer\x10""Bros\x85", \
        "\x0E\x01\x10Steer\x0A\x0E\x03\x10\x5DRepeatedly\x5E\x10Paddle", \
        0, \
        "If\x10you\x10""don\x5Ct\x10work\x10together\x82\x0Ayour\x10raft\x10will\x10""flounder\x85") \
    MP3MGTEXT(318, \
        "Toad\x10has\x10""been\x10turned\x10into\x10""a\x0Astamp\x85\x10""Draw\x10""a\x10""circle\x10""around\x0Ahim\x10with\x10your\x10magic\x10""crayon\x0Ato\x10return\x10him\x10to\x10normal\x85", \
        "\x0E\x01\x10Move", \
        0, \
        "Work\x10together\x10to\x10""encircle\x0AToad\x82\x10or\x10you\x10won\x5Ct\x10""be\x10""able\x0Ato\x10save\x10him\x85") \
    MP3MGTEXT(319, \
        "Press\x10the\x10""button\x10""displayed\x10on\x0A""each\x10log\x10to\x10split\x10""as\x10many\x0Alogs\x10""as\x10possible\x85", \
        "\x1F\x01\x10\x1F\x03\x0A\x0E\x03\x10Swing\x10""Axe\x0A\x0E\x04\x10Swing\x10""Axe\x0A\x0E\x0C\x10Swing\x10""Axe", \
        "\x1F\x02\x10\x1F\x04\x0A\x0E\x03\x10Place\x10Log\x0A\x0E\x04\x10Place\x10Log\x0A\x0E\x0C\x10Place\x10Log", \
        "If\x10you\x10press\x10the\x10wrong\x10""button\x82\x0Ayou\x10won\x5Ct\x10""be\x10""able\x10to\x10place\x10or\x0Asplit\x10logs\x85") \
    MP3MGTEXT(320, \
        "Pair\x10up\x10to\x10hit\x10""character\x10""blocks\x85\x0ATry\x10to\x10hit\x10the\x10same\x10""character\x0A""as\x10your\x10partner\x10""did\x85", \
        "\x0E\x03\x10Hit\x10""Block", \
        0, \
        "Be\x10""careful\xC2\x10If\x10you\x10get\x0A""Baby\x10""Bowser\x82\x10you\x5Cll\x0Alose\x10one\x10point\x85") \
    MP3MGTEXT(321, \
        "Try\x10to\x10knock\x10your\x10rivals\x10off\x0Athe\x10moving\x10playing\x10""field\x85\x0AIf\x10you\x10hit\x10""a\x10""flame\x82\x0Ayou\x5Cre\x10out\x85", \
        "\x0E\x01\x10Move\x0A\x0E\x03\x3F\x0E\x03\x10Ground\x10Pound\x0A\x0E\x04\x10""Attack", \
        0, \
        "Be\x10""careful\xC2\x10The\x10playing\x10""field\x0Agradually\x10gets\x10smaller\x10""as\x10time\x0Apasses\x85") \
    MP3MGTEXT(323, \
        "Climb\x10into\x10""a\x10plane\x10with\x0A""2\x10types\x10of\x10missiles\x82\x10then\x0Ashoot\x10""down\x10your\x10rivals\x85", \
        "\x0E\x01\x10Move\x0A\x0E\x03\x10""Accelerate\x0A\x0E\x04\x10""Brake\x0A\x0E\x0C\x10""Fire\x10Missiles", \
        0, \
        "You\x10""can\x10""fire\x10""a\x10""Bullet\x0A""Bill\x10""by\x10""continuously\x0Apressing\x10\x0E\x0C\x85") \
    MP3MGTEXT(324, \
        "Get\x10on\x10""a\x10""bouncing\x10""ball\x82\x0Athen\x10knock\x10your\x10rivals\x0Aoff\x10the\x10playing\x10""field\x85", \
        "\x0E\x01\x10Move\x0A\x0E\x03\x10Jump\x0A\x0E\x03\x3F\x0E\x0C\x10""Attack", \
        0, \
        "As\x10time\x10passes\x82\x10the\x10playing\x0A""field\x10""drops\x10""away\x10one\x10""block\x0A""at\x10""a\x10time\x85\x10""Be\x10""careful\x10not\x10to\x0A""drop\x10""away\x82\x10too\x85") \
    MP3MGTEXT(325, \
        "Try\x10to\x10""avoid\x10""being\x10hit\x10""by\x10the\x0Aspiked\x10Koopa\x10shell\x10that\x0Aslides\x10""around\x10the\x10""frozen\x0Aplaying\x10""field\x85", \
        "\x0E\x01\x10Move\x0A\x0E\x03\x10Jump", \
        0, \
        "The\x10more\x10the\x10Koopa\x10shell\x0Amoves\x82\x10the\x10""faster\x10it\x10""bounces\x82\x0Aso\x10watch\x10out\x85\x10The\x10last\x10player\x0Aremaining\x10wins\x10the\x10""coins\x85") \
    MP3MGTEXT(326, \
        "Grab\x10""a\x10key\x82\x10then\x10open\x0A""a\x10""door\xC2\x10The\x10mark\x10on\x10the\x0Akey\x10must\x10match\x10the\x10""door\x82\x0Aor\x10it\x10won\x5Ct\x10open\xC2", \
        "\x0E\x01\x10Move\x0A\x0E\x03\x10Get\x10Key\x0A""Drop\x10Key\x0A\x0E\x04\x10""Attack", \
        0, \
        "If\x10you\x10""attack\x10""a\x10""character\x82\x10he\x0Aor\x10she\x10will\x10""drop\x10the\x10key\xC2\x0ASteal\x10""a\x10key\x10when\x10you\x10get\x10the\x0A""chance\xC2") \
    MP3MGTEXT(327, \
        "Aim\x10""for\x10the\x10hole\x82\x10then\x10hit\x0Athe\x10""ball\x85\x10The\x10player\x10""closest\x0Ato\x10the\x10hole\x82\x10wins\x85", \
        "\x0E\x01\x10Left\x10\x5F\x10Right\x10""Aim\x10""Ball\x0A\x0E\x01\x10Up\x10\x5F\x10""Down\x10""Adjust\x10Shot\x0AStrength\x0A\x0E\x03\x10Hit\x10""Ball", \
        0, \
        "Look\x10""closely\x10""at\x10the\x10slope\x0Ato\x10plan\x10your\x10shot\x85\x0A""Any\x10player\x10who\x10hits\x10the\x10""ball\x0Ainto\x10the\x10hole\x82\x10wins\x10""coins\x85") \
    MP3MGTEXT(328, \
        "Open\x10""and\x10""close\x10your\x10umbrella\x0Ato\x10""collect\x10the\x10""coins\x10thrown\x10""by\x0Athe\x10Hammer\x10""Bros\x85", \
        "\x0E\x01\x10Move\x0A\x0E\x03\x10Open\x10Umbrella\x0A""Close\x10Umbrella", \
        0, \
        "If\x10the\x10Hammer\x10""Bros\x85\x10hit\x10you\x0Awith\x10""a\x10hammer\x82\x10you\x10will\x10""be\x0Atemporarily\x10unable\x10to\x10""collect\x0A""coins\x85") \
    MP3MGTEXT(329, \
        "Toads\x10knock\x10the\x10items\x10on\x10the\x0Ashelves\x10to\x10the\x10""floor\x85\x10Try\x10to\x0Areturn\x10""all\x10the\x10items\x10to\x0Atheir\x10proper\x10spots\x85", \
        "\x0E\x01\x10Move\x10""Cursor\x0A\x0E\x03\x10Grab\x10Item\x10\x5F\x10Place\x10Item\x0A\x0E\x0C\x10Open\x10""Curtain\x0A""Close\x10""Curtain", \
        0, \
        "Remember\x10where\x10the\x10items\x0Awere\x10originally\x10placed\x10on\x10the\x0Ashelves\x85\x10If\x10you\x10get\x10less\x10than\x10""3\x0Apoints\x82\x10you\x10""automatically\x10lose\x85") \
    MP3MGTEXT(330, \
        "Hit\x10the\x10""block\x10to\x10stop\x10the\x0A""correct\x10parts\x10""as\x10they\x10""appear\x85\x0ATry\x10to\x10re\x3D""create\x10the\x10original\x0Apicture\x85", \
        "\x0E\x03\x10Hit\x10""Block", \
        0, \
        "Each\x10set\x10of\x10parts\x10""flashes\x10more\x0Aquickly\x10on\x10the\x10screen\x10than\x10the\x0Aprevious\x10set\x85\x10The\x10player\x10with\x0Athe\x10most\x10points\x10gets\x10""coins\x85") \
    MP3MGTEXT(331, \
        "Break\x10""blocks\x10""by\x10""connecting\x0A""2\x10or\x10more\x10of\x10the\x10same\x10""color\x85\x0AThwomps\x10will\x10occasionally\x10""fall\x0A""and\x10squash\x10""blocks\x10""for\x10you\x85", \
        "\x0E\x01\x10Move\x10""Cursor\x0A\x0E\x03\x10\x5D\x0E\x04\x5E\x10Rotate\x10""Blocks\x0A\x0E\x0C\x10""Drop\x10""Blocks", \
        0, \
        "Garbage\x10""blocks\x10will\x10""break\x0Awhen\x10the\x10""colored\x10""blocks\x0Atouching\x10them\x10""are\x10""broken\x85") \
    MP3MGTEXT(332, \
        "Remember\x10the\x10order\x10in\x10which\x0Athe\x10""drums\x10""are\x10played\x82\x10then\x0A""add\x10the\x10""drum\x10of\x10your\x10""choice\x0A""at\x10the\x10""end\x85", \
        "\x0E\x03\x10Play\x10""Drum\x0A\x0E\x04\x10Play\x10""Drum\x0A\x0E\x0C\x10Play\x10""Drum", \
        0, \
        "If\x10your\x10""drum\x10timing\x10is\x10off\x82\x0Ayou\x5Cll\x10lose\x85\x0ASo\x10keep\x10the\x10""beat\xC2") \
    MP3MGTEXT(333, \
        "Hit\x10the\x10""block\x10quickly\x10""for\x10your\x0A""chance\x10to\x10""answer\x10the\x0Aquestion\x85\x10The\x10""first\x10player\x0Ato\x10reach\x10""3\x10points\x82\x10wins\x85", \
        "\x0E\x03\x10Hit\x10""Block\x0ASelect\x10""Answer\x0A\x0E\x04\x10Select\x10""Answer\x0A\x0E\x0C\x10Select\x10""Answer", \
        0, \
        "If\x10you\x10hit\x10the\x10""block\x10in\x10the\x0Amiddle\x10of\x10the\x10question\x82\x10you\x0Awon\x5Ct\x10see\x10the\x10""entire\x10question\x85") \
    MP3MGTEXT(334, \
        "Koopa\x82\x10Goomba\x10""and\x10""Boo\x0A""are\x10""dancing\x85\x0ARemember\x10who\x10""appeared\x0A""and\x10in\x10what\x10order\x85", \
        "\x0E\x01\x10Select\x10""Character\x0A\x0E\x03\x10""Confirm\x10Selection\x0A\x0E\x04\x10""Cancel\x10Selection", \
        0, \
        "Koopa\x10""and\x10""friends\x10may\x10try\x10to\x0A""fool\x10you\x82\x10so\x10pay\x10""attention\x85\x10""Any\x0Aplayer\x10who\x10""correctly\x10""answers\x0Athree\x10questions\x10gets\x10""coins\x85") \
    MP3MGTEXT(335, \
        "Jump\x10""aboard\x10""a\x10motorboat\x0A""and\x10race\x85\x0AThe\x10""first\x10to\x10""finish\x0A""5\x10laps\x82\x10wins\x85", \
        "\x0E\x01\x10Steer\x0A\x0E\x03\x10""Accelerate", \
        0, \
        "If\x10you\x10go\x10too\x10""fast\x82\x0Ayou\x10won\x5Ct\x10""corner\x10well\x85\x0AWatch\x10your\x10speed\x85") \
    MP3MGTEXT(336, \
        "Use\x10""blocks\x10to\x10""fix\x10the\x10""broken\x0Apath\x85\x10The\x10""first\x10player\x10to\x0A""carry\x10""3\x10""blocks\x10""and\x10""fix\x10the\x0Apath\x82\x10wins\x85", \
        "\x0E\x01\x10Move", \
        0, \
        "The\x10path\x10is\x10""frozen\x82\x0Aso\x10it\x5Cs\x10slippery\x85\x0A""Don\x5Ct\x10panic\x85\x10""Exercise\x0A""caution\x10""and\x10""control\x85") \
    MP3MGTEXT(337, \
        "Jump\x10""from\x10""block\x10to\x10""block\x0Ato\x10""climb\x10the\x10tower\x85\x0AThe\x10""fastest\x10""climber\x82\x10wins\x85", \
        "\x0E\x01\x10Move\x0A\x0E\x03\x10Jump", \
        0, \
        "The\x10Hammer\x10""Bros\x85\x10will\x10throw\x0Ahammers\x10""at\x10you\x10to\x10""block\x10your\x0Away\x85\x10Use\x10good\x10timing\x0Ato\x10pass\x10""by\x10them\x85") \
    MP3MGTEXT(338, \
        "Swim\x10like\x10mad\x10to\x10""avoid\x0Athe\x10hungry\x10""Cheep\x10""Cheep\x85\x0A""Dive\x10to\x10""avoid\x10the\x10""bombs\x0Ain\x10the\x10water\x85", \
        "\x0E\x03\x10\x5DRepeatedly\x5E\x10Swim\x0A\x0E\x04\x10\x5D\x0E\x0C\x5E\x10""Dive", \
        0, \
        "\x5C\xC2\x5C\x10will\x10""appear\x10over\x10your\x10head\x0Ajust\x10""before\x10the\x10""Cheep\x10""Cheep\x10is\x0Agoing\x10to\x10""catch\x10you\x85\x10Repeatedly\x0Apress\x10\x0E\x03\x10to\x10swim\x10""away\x85") \
    MP3MGTEXT(339, \
        "Hit\x10the\x10""Baby\x10""Bowsers\x10with\x0Athe\x10hammer\x10""as\x10they\x10pop\x10out\x0Aof\x10the\x10pipes\x10on\x10""either\x10side\x0Aof\x10you\x85", \
        "\x0E\x01\x10Up\x10\x3F\x10\x0E\x03\x5F\x0E\x04\x10Swing\x10Hammer\x0A\x0E\x01\x10""Down\x10\x3F\x10\x0E\x03\x5F\x0E\x04\x10Swing\x10Hammer", \
        0, \
        "The\x10""Baby\x10""Bowsers\x10will\x0Atry\x10to\x10""fool\x10you\x85\x0AThe\x10player\x10who\x10scores\x10the\x0Amost\x82\x10gets\x10""coins\x85") \
    MP3MGTEXT(340, \
        "Press\x10\x0E\x04\x10repeatedly\x10to\x10""build\x10""a\x0Asnowball\x85\x10Roll\x10it\x10""around\x10to\x0Amake\x10it\x10""bigger\x82\x10then\x10press\x0A\x0E\x03\x10to\x10roll\x10it\x10""at\x10your\x10rivals\x85", \
        "\x0E\x01\x10Move\x0APush\x10Snowball\x0A\x0E\x03\x10Release\x10Snowball\x0A\x0E\x04\x10\x5DRepeatedly\x5E\x10""Build\x10Snowball", \
        0, \
        "Bigger\x10snowballs\x10will\x10knock\x0Ayour\x10opponents\x10""farther\x82\x10""but\x0A""as\x10your\x10snowball\x10grows\x82\x0Ait\x10rolls\x10more\x10slowly\x85") \
    MP3MGTEXT(341, \
        "The\x10Podoboos\x10""are\x0A""coming\x10to\x10get\x10you\xC2\x0A""Do\x10your\x10""best\x10to\x10""avoid\x0Agetting\x10hit\x10""by\x10""a\x10Podoboo\xC2", \
        "\x0E\x01\x10Move\x0A\x0E\x03\x10Jump", \
        0, \
        "The\x10Podoboos\x10will\x0Amake\x10""circles\x82\x10""crosses\x0A""and\x10other\x10""formations\x0Ato\x10""chase\x10you\x10""down\xC2") \
    MP3MGTEXT(342, \
        "Use\x10""a\x10Ground\x10Pound\x10to\x10""flip\x10the\x0A""card\x10""and\x10""find\x10""a\x10Toad\x85\x0AIf\x10you\x10""flip\x10over\x10""a\x10""Baby\x0A""Bowser\x82\x10you\x10lose\xC2", \
        "\x0E\x01\x10Move\x0A\x0E\x03\x3F\x0E\x03\x10Ground\x10Pound", \
        0, \
        "If\x10you\x10""flip\x10over\x10""a\x10""Boo\x82\x0Athe\x10order\x10of\x10turns\x10will\x0A""change\x82\x10so\x10watch\x10out\xC2") \
    MP3MGTEXT(343, \
        "Toad\x82\x10""Boo\x10""and\x10Koopa\x10will\x10""enter\x0Athe\x10""castle\x85\x10Remember\x10which\x0A""door\x10""each\x10one\x10""enters\x82\x10then\x0A""be\x10the\x10quickest\x10to\x10""answer\xC2", \
        "\x0E\x03\x10Select\x10""Door\x0A\x0E\x04\x10Select\x10""Door\x0A\x0E\x0C\x10Select\x10""Door", \
        0, \
        "If\x10you\x10""choose\x10the\x10wrong\x0A""door\x82\x10you\x5Cre\x10out\x85\x0AHurry\x82\x10""but\x10""don\x5Ct\x10panic\xC2") \
    MP3MGTEXT(344, \
        "Saddle\x10up\x10""a\x10hobby\x10horse\x10""and\x0Arace\x85\x10Use\x10the\x10""carrot\x10panels\x10in\x0Athe\x10middle\x10of\x10the\x10track\x0Ato\x10""dash\x85", \
        "\x0E\x03\x5F\x0E\x04\x10\x5D\x0E\x0C\x5E\x0A\x5D""Alternate\x10Repeatedly\x5E\x10Proceed", \
        0, \
        "If\x10you\x10try\x10to\x10go\x10too\x10""fast\x82\x10your\x0Ahobby\x10horse\x10will\x10spin\x10out\x85\x0ASlow\x10""down\x10when\x10your\x0A""carrot\x10meter\x10gets\x10low\x85") \
    MP3MGTEXT(345, \
        "Below\x10the\x10spinning\x10pillar\x82\x10the\x0A""Chain\x10""Chomp\x10waits\x10""for\x10you\xC2\x0ATry\x10your\x10luck\x3D\x3Dpick\x10""a\x10""color\x0Ato\x10""avoid\x10the\x10""Chain\x10""Chomp\xC2", \
        "\x0E\x03\x10Select\x10""Color", \
        0, \
        "No\x10one\x10knows\x10which\x10""color\x10will\x0Astop\x10in\x10""front\x10of\x10the\x10""Chain\x0A""Chomp\xC2\x10""Choose\x10one\x10that\x0A""feels\x10lucky\xC2") \
    MP3MGTEXT(346, \
        "Quickly\x10press\x10\x0E\x03\x10when\x0Athe\x10""flower\x10on\x10""a\x10revolving\x0Apanel\x10matches\x10the\x10""big\x0A""flower\x10in\x10the\x10middle\xC2", \
        "\x0E\x03\x10Slap", \
        0, \
        "If\x10you\x10slap\x10on\x10the\x10wrong\x0A""flower\x82\x10you\x5Cll\x10""be\x10""disqualified\x85\x0AMake\x10sure\x10the\x10""flowers\x10match\xC2") \
    MP3MGTEXT(347, \
        "Hold\x10your\x10pot\x10under\x10the\x10rain\x0A""cloud\x10to\x10water\x10your\x10Piranha\x0APlant\xC2\x10The\x10more\x10you\x10water\x0Ait\x82\x10the\x10more\x10it\x10will\x10grow\xC2", \
        "\x0E\x01\x10Move", \
        0, \
        "The\x10rain\x10""cloud\x10is\x10""blowing\x10to\x0A""and\x10""fro\xC2\x10""Chase\x10it\x10""down\xC2\x10Your\x0APiranha\x10Plant\x10will\x10""flash\x10""brightly\x0Awhen\x10it\x5Cs\x10getting\x10water\xC2") \
    MP3MGTEXT(348, \
        "Run\x10""circles\x10""around\x10""Big\x10Mr\x85\x10I\x0Ato\x10shrink\x10him\x10""down\x10to\x10size\xC2\x0A""Complete\x10""15\x10laps\x10to\x10make\x0A""Big\x10Mr\x85\x10I\x10vanish\x10""completely\xC2", \
        "\x0E\x01\x10Move", \
        0, \
        "If\x10you\x10""bump\x10into\x10""Big\x10Mr\x85\x10I\x10or\x0A""a\x10Podoboo\x82\x10you\x5Cll\x10""fall\x10""down\x0A""and\x10lose\x10time\x82\x10so\x10watch\x10out\xC2") \
    MP3MGTEXT(350, \
        "Baby\x10""Bowsers\x10will\x10pop\x10up\x0Ain\x10the\x10windows\x85\x0AUse\x10the\x10\x0E\x01\x10to\x10""aim\x82\x0Athen\x10let\x10them\x10have\x10it\xC2", \
        "\x0E\x01\x10Move\x10""Cursor\x0A\x0E\x03\x10\x5DRepeatedly\x5E\x10Shoot", \
        0, \
        "If\x10you\x10""accidentally\x10hit\x10Toad\x82\x0Ayou\x10will\x10lose\x10points\x82\x10so\x10""be\x0A""careful\x85") \
    MP3MGTEXT(351, \
        "Climb\x10""aboard\x10Steamer\x82\x10then\x0Apick\x10the\x10right\x10tunnel\xC2\x0AIf\x10you\x10pick\x10the\x10wrong\x10tunnel\x82\x0Ayou\x5Cll\x10""fly\x10off\x10""a\x10""cliff\xC2", \
        "\x0E\x01\x10Left\x10\x5F\x10Right\x10Select\x10Tunnel", \
        0, \
        "Even\x10if\x10you\x10""choose\x10the\x10wrong\x0Atunnel\x82\x10you\x5Cll\x10just\x10start\x10over\x85\x0A""Don\x5Ct\x10""forget\x10which\x0Awas\x10the\x10wrong\x10one\xC2") \
    MP3MGTEXT(352, \
        "Spin\x10""Bowser\x10""by\x10the\x10tail\x10""and\x0Atoss\x10him\x10""as\x10""far\x10""as\x10you\x10""can\xC2", \
        "\x0E\x01\x10""Adjust\x10""Angle\x0A\x0E\x03\x10\x5DRepeatedly\x5E\x10Spin\x10""Bowser", \
        0, \
        "Both\x10repeatedly\x10pressing\x10\x0E\x03\x0A""and\x10""controlling\x10the\x10""angle\x10with\x0A\x0E\x01\x10""are\x10important\x10in\x10giving\x0A""Bowser\x10""a\x10""big\x10toss\xC2") \
    MP3MGTEXT(353, \
        "Lots\x10of\x10""Baby\x10""Bowsers\x10will\x0Apop\x10out\x10of\x10the\x10holes\xC2\x10Score\x0Apoints\x10""by\x10stepping\x10on\x10them\xC2", \
        "\x0E\x01\x10Move\x0A\x0E\x03\x10Jump", \
        0, \
        "If\x10you\x10time\x10it\x10right\x82\x0Ayou\x10""can\x10stomp\x10lots\x10of\x0A""Baby\x10""Bowsers\x10in\x10""a\x10row\xC2") \
    MP3MGTEXT(354, \
        "It\x5Cs\x10""a\x10Koopa\x10shell\x0Arace\x10in\x10""a\x10pipe\xC2\x0ARun\x10over\x10""an\x10""acceleration\x10panel\x0A""for\x10""a\x10quick\x10speed\x10""burst\xC2", \
        "\x0E\x01\x10Left\x10Move\x10""Clockwise\x0A\x0E\x01\x10Right\x10Move\x10""Counter\x3D\x0A""clockwise", \
        0, \
        "Amps\x10""are\x10within\x10the\x0Apipes\x10""and\x10will\x10slow\x10you\x0A""down\x10""by\x10shocking\x10you\xC2\x0ANavigate\x10well\x10to\x10""avoid\x10them\xC2") \
    MP3MGTEXT(356, \
        "Choose\x10the\x10small\x10picture\x10that\x0Amatches\x10the\x10""big\x10picture\x10on\x10the\x0Asheet\x10of\x10""drawing\x10paper\x85", \
        "\x0E\x03\x10Select\x10Picture\x0A\x0E\x04\x10Select\x10Picture\x0A\x0E\x0C\x10Select\x10Picture", \
        0, \
        "The\x10""characters\x10on\x10the\x10""drawing\x0Apaper\x10will\x10gradually\x10vanish\x0A""from\x10the\x10picture\x82\x10making\x0Athe\x10picture\x10""easier\x10to\x10see\xC2") \
    MP3MGTEXT(358, \
        "Chase\x10""down\x10""and\x10""catch\x0Athe\x10runaway\x10""chicken\xC2\x0AYou\x10""can\x10jump\x10over\x10the\x0A""fence\x82\x10too\xC2", \
        "\x0E\x01\x10Move\x0A\x0E\x03\x10Jump\x0A\x0E\x04\x10""Catch", \
        0, \
        "The\x10""chicken\x10is\x10quick\x82\x10so\x10it\x5Cs\x0A""easy\x10to\x10lose\x10sight\x10of\x10it\xC2\x0AYou\x10may\x10""be\x10""able\x10to\x10""find\x10it\x0A""by\x10""following\x10the\x10""footprints\xC2") \
    MP3MGTEXT(359, \
        "Stop\x10the\x10roulette\x10wheel\x10with\x0Agood\x10timing\x10to\x10get\x10""an\x10item\x85", \
        "\x0E\x03\x10Stop\x10Roulette\x10Wheel", \
        0, \
        "Pay\x10""close\x10""attention\x10to\x10the\x0Aroulette\x10wheel\x10lights\x10""before\x0Ayou\x10hit\x10the\x10switch\x85") \
    MP3MGTEXT(360, \
        "Hit\x10""Baby\x10""Bowser\x5Cs\x10pitch\x85\x0AHit\x10""an\x10item\x10with\x10the\x10""ball\x0Ato\x10get\x10that\x10item\x85\x10You\x10""can\x0Aswing\x10the\x10""bat\x10only\x10once\x85", \
        "\x0E\x03\x10Swing\x10""Bat", \
        0, \
        "The\x10item\x10you\x10hit\x10will\x10""change\x0Awith\x10the\x10timing\x10of\x10your\x10swing\x85\x0AWatch\x10the\x10""ball\x10""and\x10time\x0Ayour\x10swing\x10well\x85") \
    MP3MGTEXT(361, \
        "Time\x10your\x10""arrow\x10to\x0Ashoot\x10""down\x10""an\x10item\x85", \
        "\x0E\x03\x10Shoot\x10""Arrow", \
        0, \
        "Watch\x10how\x10the\x10""balloons\x10move\x82\x0Athen\x10release\x10your\x10""arrow\x0A""carefully\x85") \
    MP3MGTEXT(362, \
        "If\x10you\x10Ground\x10Pound\x10on\x0A""Dorrie\x5Cs\x10""back\x82\x10she\x5Cll\x10grab\x10""an\x0Aitem\x10""for\x10you\x85", \
        "\x0E\x03\x3F\x0E\x03\x10Ground\x10Pound", \
        0, \
        "It\x10takes\x10""a\x10little\x10time\x0A""for\x10""Dorrie\x10to\x10grab\x0A""an\x10item\x10""after\x10you\x0A""do\x10""a\x10Ground\x10Pound\x85") \
    MP3MGTEXT(363, \
        "Jump\x10""from\x10the\x10swing\x10""and\x0Aland\x10on\x10""a\x10""barrel\x10to\x10get\x10""an\x0Aitem\x85\x10Timing\x10is\x10important\x85", \
        "\x0E\x03\x10Jump", \
        0, \
        "If\x10you\x10land\x10in\x10the\x10water\x82\x10you\x5Cll\x0Aget\x10nothing\x82\x10so\x10""be\x10""careful\x85") \
    MP3MGTEXT(364, \
        "Hit\x10""a\x10""Baby\x10""Bowser\x10with\x0A""a\x10hammer\x10to\x10get\x10the\x10item\x0Ain\x10its\x10treasure\x10""chest\x85", \
        "\x0E\x01\x10Move\x0A\x0E\x03\x10Swing\x10Horizontally", \
        0, \
        "Target\x10""an\x10item\x82\x10then\x10hit\x10that\x0A""Baby\x10""Bowser\x10quickly\x10""before\x0Ayou\x10lose\x10sight\x10of\x10him\x85") \
    MP3MGTEXT(365, \
        "Gather\x10up\x10the\x10""falling\x10stars\x0Athat\x10land\x10in\x10the\x10playing\x10""field\x82\x0Athen\x10throw\x10them\x10""at\x10the\x0AMillennium\x10Star\x85", \
        "\x0E\x01\x10Move\x0A\x0E\x03\x10Jump\x0A\x0E\x04\x10Pick\x10Up\x10""Falling\x10Star\x0AThrow\x10""Falling\x10Star", \
        0, \
        "If\x10you\x10try\x10to\x10pick\x10up\x10""a\x10""falling\x0Astar\x10while\x10it\x5Cs\x10still\x10glowing\x82\x0Ayou\x5Cll\x10""be\x10out\x82\x10so\x10""be\x10""careful\x85") \
    MP3MGTEXT(366, \
        "Place\x10your\x10""bet\x82\x10then\x0Amake\x10your\x10guess\x85\x0AIf\x10the\x10shell\x10stops\x0Ain\x10the\x10""area\x10you\x10""chose\x82\x0Ayour\x10""coins\x10will\x0Aincrease\x10""according\x0Ato\x10the\x10odds\x85\x0AIf\x10the\x10shell\x10lands\x10in\x0A""another\x10""area\x82\x10your\x10""coins\x0Awill\x10""be\x10mine\x85", \
        "\x0E\x01\x10""Choose\x10Space\x0A\x0E\x03\x10""Confirm", \
        0, \
        0) \
    MP3MGTEXT(367, \
        "Hit\x10the\x10""Dice\x10""Block\x82\x10then\x0A""climb\x10up\x10that\x10many\x10steps\x85\x0AYou\x10""can\x10hit\x10the\x10""die\x10once\x0Aor\x10twice\x85\x0AIf\x10you\x10""climb\x10higher\x10than\x0Ame\x10or\x10stop\x10on\x10the\x10same\x0Astep\x10""as\x10me\x82\x0AI\x5Cll\x10""double\x10your\x10""coins\xC2\x0A""But\x10if\x10you\x10stop\x10""below\x10me\x82\x0Aor\x10if\x10you\x10""fall\x10off\x10the\x0Astairway\x82\x10I\x5Cll\x10get\x10to\x10keep\x0A""all\x10of\x10your\x10""coins\x85\x0AHowever\xC2\x10If\x10you\x10land\x0A""exactly\x10on\x10the\x10seventh\x0Astep\x82\x0Ayour\x10""coins\x10will\x10increase\x0Atenfold\xC2", \
        "\x0E\x03\x10Jump\x10to\x10Hit\x10""Block", \
        0, \
        0) \
    MP3MGTEXT(368, \
        "Toad\x10is\x10hiding\x10in\x10one\x10of\x0Athese\x10treasure\x10""chests\x85\x0AIf\x10you\x10guess\x10right\x82\x0Ayou\x5Cll\x10get\x10more\x10""coins\x85\x0A""But\x10if\x10you\x10guess\x10wrong\x82\x0Ayour\x10""coins\x10will\x10""be\x10mine\x85", \
        "\x0E\x01\x10""Choose\x10""Chest\x0A\x0E\x03\x10""Confirm", \
        0, \
        0) \
    MP3MGTEXT(369, \
        "The\x10""Big\x10""Chomp\x10""and\x10the\x0ALittle\x10""Chomp\x10will\x10have\x10""a\x0A""cake\x3D""eating\x10race\x85\x0APredict\x10which\x10one\x10will\x0A""be\x10the\x10quicker\x10""cake\x0A""eater\x85\x0AIf\x10you\x10guess\x10right\x82\x0Ayou\x5Cll\x10get\x10more\x10""coins\x85\x0A""But\x82\x10if\x10you\x10guess\x10wrong\x82\x0Ayour\x10""coins\x10will\x10""be\x10mine\x85", \
        "\x0E\x01\x10""Choose\x10""Chomp\x0A\x0E\x03\x10""Confirm", \
        0, \
        0) \
    MP3MGTEXT(370, \
        "Choose\x10""1\x10of\x10""3\x10""boat\x10types\x82\x0Athen\x10try\x10to\x10set\x10""a\x10new\x0A""course\x10record\x85", \
        "\x0E\x01\x10Steer\x0A\x0E\x03\x10Race", \
        0, \
        "Each\x10""boat\x10has\x10""different\x0Aperformance\x10""capabilities\x85\x0AHow\x10""about\x10trying\x10""different\x0A""boats\x10on\x10""different\x10""courses\xC3") \
    MP3MGTEXT(371, \
        "Score\x10""as\x10many\x10points\x10""as\x0Ayou\x10""can\x10in\x10this\x10one\x3Dplayer\x0Aversion\x10of\x10Mario\x5Cs\x10Puzzle\x10Party\x85\x0AYou\x10have\x10""3\x10minutes\x85\x10Good\x10luck\xC2", \
        "\x0E\x01\x10Move\x10""Cursor\x0A\x0E\x03\x10\x5D\x0E\x04\x5E\x10Rotate\x10""Blocks\x0A\x0E\x0C\x10""Drop\x10""Blocks", \
        0, \
        "In\x10this\x10mode\x82\x10garbage\x10""blocks\x0A""fall\x10""at\x10""every\x10""100\x10points\x85\x0AIf\x10you\x10""don\x5Ct\x10last\x10""3\x10minutes\x82\x0Ayour\x10score\x10won\x5Ct\x10""be\x10recorded\x85") \

#define MP3MG_COUNT 71
#define MP3MG_FIRST (MP7MG_FIRST + MP7MG_COUNT)
#define PORTMG_END (MP3MG_FIRST + MP3MG_COUNT) /* one past the last ported (MP7 + MP3) row */

#endif
