"""Exact 0xDC-byte big-endian BowserModeWork protocol (layout version 8) + complete game tables.

Mirrors include/game/bowser_mode.h, include/game/gamework_data.h, include/game/chrman.h,
and include/game/board/item*.h / orb.h byte-for-byte.
"""
import math
import struct

MAGIC = b"BWSRMODE"
LAYOUT_VERSION = 8
MEM1_START = 0x80000000
MEM1_SIZE = 0x01800000
MEM1_EXT_SIZE = 0x02000000  # 32 MB with Dolphin MEM1 override enabled

WORK_LAYOUT = [
    ("magic", "8s"), ("version", "H"), ("active", "B"), ("phase", "B"),
    ("space", "h"), ("bp", "h"),
    ("trap_charges", "B"), ("vault_stars", "B"), ("team_stars", "B"), ("star_goal", "B"),
    ("trap_space", "3h"), ("trap_type", "3B"),
    ("dice_count", "B"), ("dice", "3B"), ("roll_left", "B"), ("choice_count", "B"), ("winner", "B"),
    ("choice_space", "4h"),
    ("cmd_seq", "I"), ("cmd_ack", "I"), ("cmd_type", "B"), ("cmd_arg0", "B"), ("cmd_arg1", "h"),
    ("frame", "I"),
    ("hero_space", "4h"), ("hero_coins", "4h"), ("hero_stars", "4b"), ("hero_char", "4B"),
    ("last_event", "h"), ("last_event_arg", "h"), ("event_seq", "I"),
    ("turn", "B"), ("max_turn", "B"), ("star_space", "h"),
    ("space_table", "I"), ("space_count", "h"), ("space_stride", "H"),
    ("mg_cannon", "B"), ("mg_pending", "B"), ("board", "B"), ("star_price", "B"),
    # version 2
    ("star_cand", "8h"), ("cd_shuffle", "B"), ("cd_mg_pick", "B"), ("mg_next", "B"), ("peek", "B"),
    ("thwomp_space", "h"), ("gift_hero", "B"), ("rerolled", "B"),
    ("hero_items", "12b"), ("block_space", "h"), ("round", "B"), ("app_link", "B"),
    # version 3: Bowser's live controller
    ("pad_seq", "I"), ("pad_btn", "H"), ("pad_stk_x", "b"), ("pad_stk_y", "b"),
    ("pad_trig_l", "B"), ("pad_trig_r", "B"), ("pad_live", "B"), ("wanted", "B"),
]


def _expand(layout):
    fmt, names, offsets, off = ">", [], {}, 0
    for name, f in layout:
        count = int(f[:-1]) if len(f) > 1 and f[-1] != "s" else 1
        offsets[name] = off
        fmt += f
        if count > 1:
            names += ["%s%d" % (name, i) for i in range(count)]
        else:
            names.append(name)
        off += struct.calcsize(">" + f)
    return fmt, names, offsets, off


WORK_FMT, WORK_FIELDS, WORK_OFFSETS, WORK_SIZE = _expand(WORK_LAYOUT)
assert WORK_SIZE == 0xA0, hex(WORK_SIZE)
assert struct.calcsize(WORK_FMT) == WORK_SIZE

OFF_CMD_SEQ = WORK_OFFSETS["cmd_seq"]    # 0x2C
OFF_CMD_TYPE = WORK_OFFSETS["cmd_type"]  # 0x34
OFF_APP_LINK = WORK_OFFSETS["app_link"]  # 0x93
OFF_PAD_SEQ = WORK_OFFSETS["pad_seq"]    # 0x94
OFF_PAD_BTN = WORK_OFFSETS["pad_btn"]    # 0x98

# Version 4+: after _board_state pointer at 0xA0
OFF_PAD_PORT = 0xA4
OFF_PAD_INJECT = 0xA5
OFF_HUMAN_PORTS = 0xA6
OFF_INJECT_PORT = 0xA7

# Version 6/7: minigames, 0xA8-0xBF
OFF_MG = 0xA8
MG_FMT = ">HB4BB8B2HI"
MG_FIELDS = (
    ["mg_no", "mg_style"]
    + ["mg_info%d" % i for i in range(4)]
    + ["mg_plan_step"]
    + ["mg_plan%d" % i for i in range(8)]
    + ["mg_last0", "mg_last1", "app_beat"]
)
assert struct.calcsize(MG_FMT) == 0xC0 - 0xA8

# Version 8: debug + requests + heartbeat, 0xC0-0xCF
OFF_APP_BEAT = 0xBC
OFF_DBG = 0xC0
DBG_FMT = ">IIBBBBBBBx"
DBG_FIELDS = [
    "dbg_heap_free", "dbg_heap_low", "dbg_hero_shown", "dbg_hero_drawn",
    "dbg_pause", "mg_penalty", "dice4", "pause_req", "taunt_req",
]
assert struct.calcsize(DBG_FMT) == 0xD0 - 0xC0

OFF_PAUSE_REQ = 0xCD
OFF_TAUNT_REQ = 0xCE
OFF_PAD_SYNCED = 0xCF
REQUESTS = {"pause": (OFF_PAUSE_REQ, 1), "unpause": (OFF_PAUSE_REQ, 2), "taunt": (OFF_TAUNT_REQ, 1)}

# Ported boards & MP7 extension, 0xD0-0xDB (record total = 0xDC)
OFF_BOARDX = 0xD0
BOARDX_FMT = ">BBBx"
BOARDX_FIELDS = ["board_custom", "sunk_island", "sink_pending"]
OFF_EXT = 0xD3
OFF_PAD_SUB = 0xD4
OFF_MP7X = 0xD6
MP7X_FMT = ">HBBH"
MP7X_FIELDS = ["mg_next_no", "mg_pages", "mg_filter", "mp7_ok"]
RECORD_SIZE = 0xDC

MG_BYNO = 255
ISLANDS = ["North", "West", "East", "South"]

# struct board_space = 0x38 bytes
SPACE_FMT = ">3fI3f3fHH5H2x"
SPACE_SIZE = struct.calcsize(SPACE_FMT)

DIRECT_GAME_PHASES = ("roll", "mg_cannon", "mg_wait")
MG_PHASES = ("mg_cannon", "mg_wait", "mg_live", "mg_bomb", "game_over")
BOARD_ONLY_BITS = 0x1000 | 0x10 | 0x40 | 0x20  # Start, Z, L, R
DOORS_MG = 460
MEDIC_MG = 459
BOMBS_MG = 461
QUICKDRAW_MG = 409

PAD_BITS = {
    "left": 0x1, "right": 0x2, "down": 0x4, "up": 0x8,
    "z": 0x10, "r": 0x20, "l": 0x40,
    "a": 0x100, "b": 0x200, "x": 0x400, "y": 0x800, "start": 0x1000,
}
STICK_MAX = 72

PHASES = [
    "idle", "plan", "roll", "junction", "moving", "mg_cannon", "mg_wait",
    "game_over", "reroll", "gift", "mg_bomb", "pick_hero", "mg_live", "mg_plan", "doom_pick",
]

CMD = {
    "end_plan": 1, "roll": 2, "choose": 3, "place_trap": 4, "dice_plus": 5, "pick_cannon": 6,
    "reroll": 7, "keep": 8, "star_tax": 9, "star_shuffle": 10, "thwomp": 11, "peek": 12, "mg_pick": 13,
    "mg_live": 14, "hop": 15, "penalty": 16, "sink": 17,
}

COSTS = {
    "trap": 3, "dice_plus": 6, "reroll": 5, "thwomp": 8, "star_tax": 10,
    "star_shuffle": 15, "peek": 2, "mg_pick": 8, "hop": 12, "penalty": 10, "sink": 50,
}
BP_MAX = 50
TRAP_MAX = 3

TRAP_TYPES = ["Coin Snatch", "Item Thief"]
GIFTS = ["Take 10 coins", "Swap places", "Break an item"]
MINIGAMES = ["Random", "Hide and Go BOOM!", "Bowser's Bigger Blast"]
PENALTY_NAMES = ["All their coins", "Half their coins", "All their items"]
TWIST_STEP = {435: (4, "Wheel speed"), 436: (2, "Your bad fruit"), 437: (3, "Balloon pops at")}
MG_STYLES = ["", "hazard", "", "", "doom", "revo", "duel"]
DOOM_PICKS = [
    "Take 10 coins", "Swap places", "Break an item",
    "Back to start", "Bowser Tax (5 coins from every hero)", "Charge up (+8 BP)",
]
PLAN_STEPS = {
    1: ("Pick the loser's penalty", ["All their coins", "Half their coins", "All their items"]),
    2: ("Pick the fruit you refuse to eat",
        ["Fruit 1 (left end)", "Fruit 2", "Fruit 3", "Fruit 4", "Fruit 5", "Fruit 6", "Fruit 7", "Fruit 8 (right end)"]),
    3: ("How much air pops the balloon? (soft pump 1, medium 2, hard 3)",
        ["24 air (8 to 24 pumps)", "28 air (10 to 28 pumps)", "32 air (11 to 32 pumps)", "36 air (12 to 36 pumps)",
         "40 air (14 to 40 pumps)", "44 air (15 to 44 pumps)", "48 air (16 to 48 pumps)"]),
    4: ("How fast does the wheel spin?", ["Slow", "Normal", "Fast"]),
}

# Complete Minigame Registry (MP4 + MP5 + MP6 + MP7 + Bosses + Duels)
MG_INFO = {
    418: {"name": "Hide and Go BOOM!", "style": "own", "pick": True,
          "how": "Fire 3 of the 4 cannons (B, A, Y, X). You win if at most 1 hero is left."},
    440: {"name": "Bowser's Bigger Blast", "style": "own", "pick": True,
          "how": "Hide the bomb under one plunger. The heroes push them one by one."},
    403: {"name": "Booksquirm", "style": "hazard", "pick": True, "control": "cells",
          "how": "Pages fall on the heroes, and only the holes save them. Set the holes page by page, "
                 "starting while the heroes read the rules: 3 holes on pages 1-4, 2 on pages 5-8, then 1. "
                 "A page is set for good with its last hole. A page you have not set when it comes into view is random. "
                 "You win only if you squash all 4 heroes before the 30 pages are through.",
          "info": ["holes", "page", "pages", "standing"]},
    422: {"name": "Money Belts", "style": "hazard", "pick": True, "control": "belts",
          "how": "All 4 heroes run on the lower belt and you stand on the still upper belt above them. "
                 "Pick a lane and drop trouble off the edge. Heroes win if the team gets 30 coins together. "
                 "A block that lands on a hero stuns him, so the belt carries him toward the edge. Only a fall costs coins: 5 each. Controller: D-pad or stick picks the lane, A small block, B big block, "
                 "X side ram, Y blast the coins in your lane, L slow belt, R speed burst, L and R together fire breath (3 per game: burns the lane's coins and stuns the heroes in it). "
                 "With no controller synced, the computer plays you at the level picked here (Easy, Normal or Hard).",
          "info": ["seconds", "coins", "lane", "fire"]},
    409: {"name": "Toad's Quick Draw", "style": "hazard", "pick": True, "control": "quickdraw",
          "how": "You stand in Toad's place. Each round all 8 balloons fly up and the heroes must shoot the one "
                 "you picked. Hitting the wrong balloon or missing them all costs that hero a life, and so does "
                 "letting your target get away. Each hero has 3 lives. You win only if all 4 are out by the end "
                 "of round 12. Controller: A B X Y and the D-pad pick a balloon, L fast balloons, R fire breath fog. "
                 "Tricks: switch the target once a round while the balloons fly, 3 fast tosses and 3 fire breaths per game.",
          "info": ["round", "target", "fast", "standing"]},
    412: {"name": "Mr. Blizzard's Brigade", "style": "hazard", "pick": True, "control": "target",
          "how": "The snowmen throw at the hero you pick. One hit and that hero is out. "
                 "You win only if you knock out all 4 heroes before the minute is up.",
          "info": ["seconds", "", "", "standing"]},
    424: {"name": "Blame it on the Crane", "style": "hazard", "pick": True, "control": "crane",
          "how": "You run the crane. Hold A to swing the claw and let go to drop it on a hero's capsule. "
                 "It goes on until time is up or all 4 heroes are caught. You win only if you catch all 4. "
                 "With no controller synced to this app, the computer runs the crane for you.",
          "info": ["seconds", "caught", "", "standing"]},
    435: {"name": "Darts of Doom", "style": "doom", "pick": True,
          "how": "All 4 heroes play and one loses. You set how fast the wheel spins. The loser only pays if you bought Loser's Penalty."},
    436: {"name": "Fruits of Doom", "style": "doom", "pick": True,
          "how": "All 4 heroes play and one loses. You pick the fruit you refuse to eat. Whoever serves it loses. The loser only pays if you bought Loser's Penalty."},
    437: {"name": "Balloon of Doom", "style": "doom", "pick": True,
          "how": "All 4 heroes play and one loses. You decide how much air pops the balloon: a soft pump adds 1, a medium 2, a hard 3. The loser only pays if you bought Loser's Penalty."},
    445: {"name": "Bowser Battle", "style": "duel", "how": "You play Bowser / Koopa Kid on your controller."},
    446: {"name": "Bowser Battle", "style": "duel", "how": "You play Bowser / Koopa Kid on your controller."},
    447: {"name": "Bowser Battle", "style": "duel", "how": "You play Bowser / Koopa Kid on your controller."},
    448: {"name": "Bowser Battle", "style": "duel", "how": "You play Bowser / Koopa Kid on your controller."},
    449: {"name": "Bowser Battle", "style": "duel", "how": "You play Bowser / Koopa Kid on your controller."},
    450: {"name": "The Final Battle", "style": "boss",
          "how": "The heroes run the gauntlet as a relay: each checkpoint hands the run to the next hero, and the hero with the most stars runs the last part. "
                 "Your controller plays the enemies in the arenas. Koopa Kids: stick moves your Kid, A or B attacks, L, R or Z swaps Kids. "
                 "Clown Car: stick moves, A or B throws when ready. Bowser: stick walks, A charges, B breathes fire, X or Y throws a Bob-omb. "
                 "With no controller synced, the computer plays them."},
    459: {"name": "Mushroom Medic", "style": "duel", "control": "medic",
          "how": "Before each round pick the sick patient (1 is the left end) and, as a trick, the pulse they "
                 "have. On your controller: stick or D-pad left/right picks the patient, then A, B, X, Y or L "
                 "picks the pulse and locks in (R = a random pulse). The hero scores for finding the sick "
                 "one, you score for a wrong pick or when time runs out. First to 5 wins.",
          "info": ["mround", "pick", "score", "state"]},
    463: {"name": "Panel Panic", "style": "hazard", "pick": True, "control": "panels",
          "how": "You play Bowser on the grid with the heroes and 4 other players. While the heroes pick "
                 "their panels, pick yours (tap it, or move the cursor with the D-pad or stick and press A). "
                 "Then every round everyone stops a roulette and the panel it shows drops: press A (or STOP) "
                 "to stop yours. Last one standing wins.",
          "info": ["pmask", "pphase", "pheroA", "pheroB"]},
    460: {"name": "Doors of Doom", "style": "hazard", "pick": True, "control": "doors",
          "how": "One hero at a time runs through the rooms and picks the left or right door. You hide behind "
                 "one of them: tap Left door or Right door. On your controller: L, Y, D-pad left or stick left picks left; "
                 "R, A, D-pad right or stick right picks right.",
          "info": ["drooms", "dgoal", "drunner", "dtrap"]},
    461: {"name": "Bob-omb X-ing", "style": "hazard", "pick": True, "control": "bombs",
          "how": "All 4 heroes dodge Bob-ombs in the square for 60 seconds. L / R pick the target. A sends your big Bob-omb "
                 "(steer with stick, A blows it up). B lights every fuse (twice). X sends a walker, Y a runner.",
          "info": ["bsec", "bout", "btarget", "bcount"]},
    438: {"name": "Chain Chomp Fever", "style": "hazard", "pick": True, "control": "chomp",
          "how": "Steer the Chain Chomp on your controller and knock all 4 heroes into the lava within 60 seconds. Stick turns, A/B lunges.",
          "info": ["csec", "cout", "", ""]},
    420: {"name": "Fish n' Drips", "style": "hazard", "pick": True, "control": "drips",
          "how": "Press the 8 buttons shown over your head in order to fill the pump and soak the heroes first.",
          "info": ["dsec", "dpress", "", ""]},
    421: {"name": "Hop or Pop", "style": "hazard", "pick": True, "control": "ball",
          "how": "Ride the spike ball and squash all 4 heroes within 45 seconds. Stick rolls, A bounces.",
          "info": ["hsec", "hpop", "", ""]},
    423: {"name": "GOOOOOOOAL!!", "style": "hazard", "pick": True, "control": "goalie",
          "how": "Keep goal while all 4 heroes kick. Stick moves, A/B dives with stick or jumps without stick.",
          "info": ["gsec", "ggoal", "gsave", ""]},
    407: {"name": "Domination", "style": "hazard", "pick": True, "control": "dom",
          "how": "Mash A to ground-pound in the middle lane. Keep your Whomps above a quarter of the heroes' total.",
          "info": ["dsec", "dbowser", "dheroes", "dcom"]},
    402: {"name": "Slime Time", "style": "hazard", "pick": True, "control": "slime",
          "how": "Turn to a hero's lane with left/right and mash A to sweep fire across it. Keep every hero off your platform for 30 seconds.",
          "info": ["ssec", "starget", "smeter", "sbest"]},
    416: {"name": "Candlelight Flight", "style": "hazard", "pick": True, "control": "flame",
          "how": "Hunt the 4 heroes in the dark. Stick walks, A breathes fire. 3 hits put a candle out.",
          "info": ["fsec", "fleft", "fhits", ""]},
    425: {"name": "The Great Deflate", "style": "hazard", "pick": True, "control": "deflate",
          "how": "A jumps, A or B in the air ground-pounds. Each pound counts as 2 heroes.",
          "info": ["dsec", "dhero", "dbowser", ""]},
    419: {"name": "Tree Stomp", "style": "hazard", "pick": True, "control": "stomp",
          "how": "You drive the stump robot: A forward, B back, stick turns, Y jump stomps. Catch all 4 heroes within 60 seconds.",
          "info": ["tsec", "tout", "tready", "tcom"]},
    431: {"name": "Order Up", "style": "hazard", "pick": True, "control": "order",
          "how": "Call out 6 secret orders of 4 foods while the tables spin, plus hide a Bob-omb next to one food.",
          "info": ["ostage", "oround", "otables", "osec"]},
    432: {"name": "Dungeon Duos", "style": "hazard", "pick": True, "control": "race",
          "how": "Race the heroes on your side: stick moves, A jumps, mash B at doors, L and R in turn pump the balloon.",
          "info": ["rmin", "rsec", "rhero", "rbowser"]},
}

# MP7 games (batch 1 + batch 2 + duels + batch 3)
MG_INFO.update({
    764: {"name": "Funderwall!", "style": "hazard", "pick": True, "control": "kids", "game": 7, "mp7_bit": 0,
          "how": "Left stick + L fires left Kid; right stick + R fires right Kid; Z fires all 3 together.",
          "info": ["kz", "kleft", "kright", "kheroes"]},
    765: {"name": "Magmagical Journey!", "style": "hazard", "pick": True, "control": "rails", "game": 7, "mp7_bit": 1,
          "how": "Left stick + L rides & shoots left Kid; right stick + R rides & shoots right Kid.",
          "info": ["jleft", "jright"]},
    763: {"name": "Funstacle Course!", "style": "hazard", "pick": True, "control": "chase", "game": 7, "mp7_bit": 2,
          "how": "Left stick up/down chases closer/hangs back. A fires cannons, B fireballs at end, Y sends spiked rollers.",
          "info": ["fcannon", "ffire", "froller", "fend"]},
    712: {"name": "Pokey Pummel", "style": "hazard", "pick": True, "control": "pokeys", "game": 7, "mp7_bit": 3,
          "how": "Pick a Pokey here or with left stick and mash A to grow segments back.",
          "info": ["pseg0", "pseg1", "pseg2", "pseg3"]},
    757: {"name": "The Final Countdown", "style": "hazard", "pick": True, "control": "countdown", "game": 7, "mp7_bit": 4,
          "how": "Left stick moves, B punches, A jumps, A again belly flops (-2 on panel).",
          "info": ["npan0", "npan1", "npan2", "nbow"]},
    766: {"name": "Tunnel of Lava!", "style": "duel", "control": "ring", "game": 7,
          "how": "Pick the Mechakoopa holding the key in secret, turn the ring with L/R or stick, A breathes fire, Z/L+R calls a new wave once.",
          "info": ["rkey", "ralive0", "ralive1", "rflags"]},
    767: {"name": "Treasure Dome!", "style": "duel", "control": "chests", "game": 7,
          "how": "Pick which chest holds the key in secret each turn. Stick selects, A hides key, B shakes chest to trick the hero.",
          "info": ["cfit", "cclosed", "ccur", "cflags"]},
    768: {"name": "Slot-O-Whirl!", "style": "duel", "control": "reels", "game": 7,
          "how": "Stick speeds up or slows down the spinning reel, A jolts it past the target.",
          "info": ["sreel", "slocked", "scool", "sflags"]},
    786: {"name": "Bowser's Lovely Lift!", "style": "boss", "control": "lift", "game": 7,
          "how": "Final Battle (MP7): stick moves, A fireballs, B missile, Z/trigger calls Koopa Kid, X fires lasers with Kid.",
          "info": ["lfloor", "lalive", "ltime", "lflags"]},
})

for _no, _name in (
    (746, "Warp Pipe Dreams"), (747, "Weight for It"), (751, "Mad Props"), (752, "Gimme a Sign"),
    (753, "Bridge Work"), (754, "Spin Doctor"), (755, "Hip Hop Drop"), (758, "Royal Rumpus"),
    (759, "Light Speed"), (760, "Apes of Wrath"), (761, "Fish & Cheeps"), (776, "Stick and Spin"),
):
    MG_INFO[_no] = {
        "name": _name, "style": "duel", "game": 7,
        "how": "A Mario Party 7 duel, you against the hero. You play Bowser on your controller. A draw counts as your win.",
    }

MP7_BATCH3 = (
    (713, "Take Me Ohm", "ohm",
     "Left stick moves, A jumps, A again belly flops. 3 sparks make you Electro Bowser for 5 seconds."),
    (714, "Kart Wheeled", "oilcar",
     "Fly the Clown Car with left stick and press A to drop oil slicks (up to 3 on the track)."),
    (710, "Big Dripper", "honey",
     "Left stick moves, B punches a hero to steal their honey jar, hold A to duck when bees come."),
    (703, "Track & Yield", "lanes",
     "Stick left/right hops lanes, up/down runs. Shove all 4 heroes into the pit within 30 seconds."),
    (778, "Grin and Bar It", "barspin",
     "Rotate left stick to spin or reverse the heavy bar. Knock all 4 heroes out within 45 seconds."),
    (733, "Pogo-a-Go-Go", "pogospin",
     "Turn the platform with L and R. Hold A to breathe fire across it while fuel lasts."),
    (791, "Shock Absorbers", "bowsersays",
     "Enter left, up, right with stick or D-pad. Heroes must repeat your sequence across 10 rounds."),
    (789, "Bob-ombic Plague", "bombring",
     "Press A to pass the bomb when your side holds it. Blast takes holder and both neighbors."),
    (790, "Unhappy Trails", "trails",
     "Relay race for the jewel: run all four legs with the left stick."),
    (779, "Hammer Spammer", "hammers",
     "Left stick slides cloud, hold A to throw hammers farther, B drops giant hammer near ring."),
    (781, "Bumper to Bumper", "bumperkarts",
     "Drive hoverkart with left stick and bump heroes off the edge."),
    (783, "Rope a Dope", "ropepair",
     "Left stick runs you, right stick runs your Koopa Kid. Stay close and finish first."),
    (728, "Easy Pickings", "mine",
     "Left stick moves, A punches rocks, Z/L/R sends Koopa Kids into the heroes' mine for 5s."),
    (721, "La Bomba", "bombbelt",
     "Left stick moves, A jumps, A again stamps crates. Dodge duds thrown back."),
    (724, "Spinner Cell", "spinners",
     "Left stick turns spiked spinner (L fire), right stick turns other spinner (R electric)."),
    (723, "Balloonatic", "swimbar",
     "Left stick swims, A spits fireball, B dives, X swims to the other side."),
    (722, "Spray Anything", "soak",
     "Left stick walks, A smashes cannons, B breathes fire to dry off."),
    (725, "Think Tank", "tankhunt",
     "Left stick turns and walks, A shoots fireballs. Burn all 4 tanks in 30 seconds."),
    (726, "Flashfright", "flashkid",
     "Left stick moves Bowser, right stick aims Koopa Kid's flashlight to freeze heroes."),
    (720, "Number Crunchers", "crunchers",
     "Hold stick left/up/right for 1/2/3; A calls circles, B calls squares; Z/L/R burns middle row."),
    (730, "Boxing Day", "boxrobot",
     "R punches right, L left, A both, B rotates, X fires rocket punch."),
    (729, "Wheel of Woe", "cogjump",
     "A Bullet Bill, B Chain Chomp, Y Shy Guy, X jumps down then point stick to aim fire."),
    (731, "Be My Chum!", "seacalls",
     "A Lakitu, B Cheep Cheeps, X Blooper, Y Sushi, L/R calls 3 Koopa Kids with Bob-ombs."),
    (732, "StratosFEAR!", "skyfire",
     "Stick or D-pad up/down moves platform; A drops three fireballs."),
    (735, "Tile and Error", "tileflop",
     "Left stick walks, A jumps, A again belly flops tiles to your color, B punches."),
    (742, "Sphere Factor", "sphere",
     "Left stick walks to push your ball to the finish first."),
    (744, "Pyramid Scheme", "basket",
     "Left stick moves basket; A next to a pair grabs 5 coins from them."),
    (749, "Monty's Revenge", "hammermole",
     "Left stick walks between holes, A swings hammer to knock out peeking heroes."),
    (750, "Deck Hands", "deckhands",
     "Pick a card with stick and A to turn it into a trap (-3, -5, -10), then shuffle."),
    (748, "Helipopper", "helimap",
     "Left stick aims crosshair, A places red balloon (-3 points, up to 3 in sky)."),
    (701, "Catchy Tunes", "tunes",
     "Stick picks symbol, A drops on stage to block it, B/L/R breathes fire."),
    (702, "Bubble Brawl", "bubble",
     "Stick aims, A punches, B/L/R breathes fire, Y throws Bob-omb, X roars."),
)
MG_INFO.update({
    _no: {"name": _name, "style": "hazard", "pick": True, "control": _ctl, "game": 7, "mp7_bit": min(5 + _i, 15),
          "how": _how + " With no controller synced to this app, the computer plays you.", "info": ["v0", "v1", "v2", "v3"]}
    for _i, (_no, _name, _ctl, _how) in enumerate(MP7_BATCH3)
})

# MP5 / MP6 games (batches 1..4B + Frightmare + Duels)
MP56_ALL = (
    (559, "Rain of Fire", "firerain", "Left stick aims target, A sends big fireball (1 per wave)."),
    (565, "Fish Upon a Star", "starfish", "Left stick aims, A small Cheep Cheep, B big red Cheep Cheep."),
    (561, "Scaldin' Cauldron", "cauldrons", "Tap B, A or X to burn that cauldron; hold to fake out (up to 2)."),
    (671, "Pit Boss", "pitboss", "Left stick picks spot on ring, A throws spike balls (3 total)."),
    (673, "Dark 'n' Crispy", "darkmap", "Left stick walks, A breathes fire, B roars and charges. Use radar here!"),
    (628, "Surge and Destroy", "surgeball", "Left stick rolls left/right, right stick rolls up/down."),
    (632, "Crate and Peril", "cratetilt", "Left stick tips the box so shells hit all 4 heroes."),
    (633, "Ray of Fright", "raycannon", "L/R or left stick turns laser cannon, A fires out of both ends."),
    (612, "Memory Lane", "memorylane", "Left stick walks secret glass path; heroes must repeat from memory."),
    (665, "Verbal Assault", "assault", "A flames, B missiles, X bombs, Y lasers, L Bullet Bill, R Goombas."),
    (672, "Dizzy Rotisserie", "rotisserie", "Left stick picks statue, A lights it to breathe fire."),
    (619, "Blooper Scooper", "blooper", "Left stick aims, A tentacle, B barrel, X pull harder, L/R whirlpool direction."),
    (625, "Sink or Swim", "sinkswim", "Left stick walks, A drops mine, B lights water surface on fire."),
    (568, "Tube It or Lose It", "tubes", "Left stick steers spiked machine, A faster, B slower."),
    (520, "Revolving Fire", "revolving", "L/R turns flames, A jumps, A again ground pounds lava wave."),
    (560, "Cage-in Cookin'", "cagerace", "Press the 10 buttons shown over your head before heroes escape."),
    (505, "Pushy Penguins", "penguins", "Left stick walks, A roars at 3 rows, B big sliding penguin."),
    (570, "Fight Cards", "fightcards", "A punch, B chop, X kick. Matching a hero knocks them out."),
    (626, "Snow Brawl", "snowbrawl", "Left stick walks, B packs snowball, A throws. Freeze all 4 heroes."),
    (631, "Conveyor Bolt", "conveyor", "Left stick flies thundercloud, A drops lightning bolt."),
    (666, "Shoot Yer Mouth Off", "shymouth", "Left stick aims lever (1-9), A sends Shy Guy, B drops 3 Thwomps."),
    (670, "Fruit Talktail", "talktail", "A Strawberry, B Apple, X Melon, Y Orange, L Grape, R Banana."),
    (669, "Word Herd", "wordherd", "Left stick leads Goomba herd, A scatters, B calls Ukiki (3x)."),
    (510, "Dinger Derby", "dinger", "A normal, B fast, X slow, Y screwball. 30 pitches total."),
    (564, "Dodge Bomb", "dodgebomb", "A lifts Bob-omb, A again throws it. Knock all 4 heroes out."),
    (517, "Flatiator", "flatiator", "Left stick runs and slides ball fast to flatten all 4 heroes."),
    (522, "Heat Stroke", "heatstroke", "A punches top disc away, B bluffs/winds up."),
    (525, "Big Top Drop", "bigtop", "A drops ball from swing, B tosses it up to land later."),
    (664, "Wrasslin' Rapids", "rapids", "Left stick walks, A grabs hero, A again throws them off raft."),
    (609, "Daft Rafts", "daftrafts", "Left stick aims target, A Spiny, B fireball Podoboo."),
    (605, "Granite Getaway", "granite", "Mash A to roll faster, B bounces rock on left stick side."),
    (630, "Stage Fright", "stagefright", "A near cannon, B middle cannon, X far cannon."),
    (627, "Ball Dozers", "dozers", "Left stick walks, A punches blocks. Reach bottom first."),
    (526, "Defuse or Lose", "defuse", "Left stick walks, A breathes fire at nearest spark to speed it up."),
    (518, "Squared Away", "squared", "Left stick rolls big cube to squash all 4 heroes."),
    (523, "Beam Team", "beamteam", "Left stick flies UFO, A fires beam down."),
    (509, "Mazed & Confused", "mazed", "Left stick hunts heroes in electric maze; touch resets them."),
    (576, "Frozen Frenzy", "frenzy", "Left stick walks, B punches, A jump + A belly flop. Hold 3+ crystals."),
    (536, "Bill Blasters", "blasters", "Left stick turns, A spits fireball at turning cannons."),
    (580, "Ice Hockey", "hockey", "Left stick skates, B shoots/checks, A passes/calls pass."),
    (519, "Mario Mechs", "mechs", "Left stick walks/turns, L/R sidesteps, A fireball, B shockwave (hold 1.5s to charge)."),
)

MP47_TRIGGER_GAMES = (420, 422, 432, 450, 701, 702, 720, 728, 730, 731)
MP56_TRIGGER_GAMES = (519, 520, 560, 562, 619, 633, 665, 670)

MG_INFO.update({
    _no: {"name": _name, "style": "hazard", "pick": True, "control": _ctl, "game": _no // 100,
          "how": _how + " With no controller synced to this app, the computer plays you.", "info": ["v0", "v1", "v2", "v3"]}
    for _no, _name, _ctl, _how in MP56_ALL
})

MG_INFO[562] = {
    "name": "Frightmare", "style": "boss", "control": "frightmare", "game": 5,
    "how": "Final Battle (MP5): Mechakoopas (stick, A nearest, B all), Fire Rings (L/R pick, stick move, right stick size), "
           "Bowser (stick walk, A fire, B charge, X jump), Giant Bowser (stick aim, A attack).",
    "info": ["v0", "v1", "v2", "v3"],
}

for _no, _name in (
    (541, "Shock Absorbers"), (542, "Countdown Pound"), (543, "Whomp Maze"), (544, "Shy Guy Showdown"),
    (545, "Button Mashers"), (547, "Pump 'n' Jump"), (548, "Head Waiter"), (549, "Blown Away"),
    (550, "Merry Poppings"), (551, "Pound Peril"), (553, "Bound of Music"), (554, "Wind Wavers"),
    (555, "Sky Survivor"),
    (617, "Light Up My Night"), (624, "Cog Jog"), (651, "Black Hole Boogie"), (652, "Full Tilt"),
    (653, "Sumo of Doom-o"), (654, "O-Zone"), (655, "Pitifall"), (656, "Mass Meteor"), (657, "Lunar-tics"),
    (658, "T Minus Five"), (659, "Asteroad Rage"), (660, "Boo'd Off the Stage"), (661, "Boonanza!"),
    (662, "Trick or Tree"), (663, "Something's Amist"),
):
    MG_INFO[_no] = {
        "name": _name, "style": "duel", "game": _no // 100,
        "how": "A Mario Party %d duel, you against the hero. You play Bowser on your controller. A draw counts as your win." % (_no // 100),
    }

# Complete board tables (MP1-MP7)
BOARDS = [
    "Toad's Midway Madness", "Goomba's Greedy Gala", "Shy Guy's Jungle Jam",
    "Boo's Haunted Bash", "Koopa's Seaside Soiree", "Bowser's Gnarly Party",
]

BOARDS_CUSTOM = {
    1: (7, "Grand Canal"), 2: (7, "Bowser's Enchanted Inferno"), 3: (7, "Pagoda Peak"),
    4: (7, "Windmillville"), 5: (7, "Neon Heights"), 6: (7, "Pyramid Park"),
    7: (6, "Towering Treetop"), 8: (6, "E. Gadd's Garage"), 9: (6, "Faire Square"),
    10: (6, "Snowflake Lake"), 11: (6, "Castaway Bay"), 12: (6, "Clockwork Castle"),
    13: (3, "Chilly Waters"), 14: (3, "Deep Bloober Sea"), 15: (3, "Spiny Desert"),
    16: (3, "Woody Woods"), 17: (3, "Creepy Cavern"), 18: (3, "Waluigi's Island"),
    19: (1, "DK's Jungle Adventure"), 20: (1, "Peach's Birthday Cake"), 21: (1, "Yoshi's Tropical Island"),
    22: (1, "Wario's Battle Canyon"), 23: (1, "Luigi's Engine Room"), 24: (1, "Mario's Rainbow Castle"),
    25: (1, "Bowser's Magma Mountain"), 26: (1, "Eternal Star"),
    27: (2, "Western Land"), 28: (2, "Pirate Land"), 29: (2, "Horror Land"),
    30: (2, "Space Land"), 31: (2, "Mystery Land"), 32: (2, "Bowser Land"),
    33: (3, "Tutorial Board"),
    34: (5, "Toy Dream"), 35: (5, "Rainbow Dream"), 36: (5, "Pirate Dream"),
    37: (5, "Undersea Dream"), 38: (5, "Future Dream"), 39: (5, "Sweet Dream"),
    40: (5, "Bowser's Nightmare"),
    41: (8, "Whomp's Domino Ruins"), 42: (8, "King Bob-omb's Powderkeg Mine"),
    43: (8, "Megafruit Paradise"), 44: (8, "Kamek's Tantalizing Tower"),
    45: (9, "Yoshi's Tropical Island (MPS)"), 46: (9, "Peach's Birthday Cake (MPS)"),
    47: (9, "Space Land (MPS)"), 48: (9, "Horror Land (MPS)"), 49: (9, "Woody Woods (MPS)"),
    50: (11, "Goomba Lagoon"), 51: (11, "Western Land (Jamboree)"),
    52: (11, "Mario's Rainbow Castle (Jamboree)"), 53: (11, "Roll 'em Raceway"),
    54: (11, "Rainbow Galleria"), 55: (11, "King Bowser's Keep"),
    56: (11, "Mega Wiggler's Tree Party"),
}
PICTURE_GAMES = (1, 2, 3)

# Complete character & guest tables (matches chrman.h + bowser_work.c BowserHeroCharGet)
CHARACTERS = ["Mario", "Luigi", "Peach", "Yoshi", "Wario", "Donkey Kong", "Daisy", "Waluigi"]
GUESTS = [
    "Toad", "Toadette", "Boo", "Birdo", "Dry Bones", "Koopa Kid", "Bowser",
    "Lancelot", "Shadow", "Pangoro", "Koopa Troopa",
]

# Complete item registry covering MP4, MP4DX, MP3, MP2, MP5 Capsules, MP6/MP7 Orbs
ITEMS = [
    "Mini Mushroom", "Mega Mushroom", "Super Mini Mushroom", "Super Mega Mushroom",
    "Mini Mega Hammer", "Warp Pipe", "Swap Card", "Sparky Sticker", "Gaddlight",
    "Chomp Call", "Bowser Suit", "Crystal Ball", "Magic Lamp", "Item Bag",
]
ITEMS_DX_NEW = {
    14: "Bowser Phone", 15: "Mushroom", 16: "Golden Mushroom", 17: "Block Card",
    18: "Cellular Shopper", 19: "Barter Box", 20: "Super Warp Pipe", 21: "Chance Charm",
    22: "Wacky Watch", 23: "Plunder Chest", 24: "Gaddbrush", 25: "Skeleton Key",
    26: "Warp Block", 27: "Fly Guy", 28: "Plus Block", 29: "Minus Block",
    30: "Speed Block", 31: "Slow Block",
    0x69: "Poison Mushroom", 0x6A: "Poison Bunch", 0x6B: "Double Dip", 0x6C: "Reverse Mushroom",
    0x6D: "Mystery Box", 0x6E: "Swords", 0x6F: "Double Star",
}
ITEMS_MP3 = [
    "Mushroom", "Skeleton Key", "Poison Mushroom", "Reverse Mushroom",
    "Cellular Shopper", "Warp Block", "Plunder Chest", "Bowser Phone",
    "Dueling Glove", "Lucky Lamp", "Golden Mushroom", "Boo Bell",
    "Boo Repellent", "Bowser Suit", "Magic Lamp", "Koopa Kard",
    "Barter Box", "Lucky Charm", "Wacky Watch",
]
ITEMS_MP2 = [
    "Mushroom", "Skeleton Key", "Plunder Chest", "Bowser Bomb",
    "Dueling Glove", "Warp Block", "Golden Mushroom", "Boo Bell",
    "Bowser Suit", "Magic Lamp",
]
ITEMS_ORB = {
    0x00: "Mushroom Orb", 0x01: "Super 'Shroom Orb", 0x02: "Sluggish 'Shroom Orb",
    0x03: "Metal Mushroom Orb", 0x04: "Flutter Orb", 0x05: "Cannon / Warp Orb",
    0x06: "Snack / Flutter Orb", 0x07: "Lakitu / Cursed Orb",
    0x0A: "Hammer Bro / Spiny Orb", 0x0B: "Piranha / Goomba Orb",
    0x0C: "Spear Guy / Piranha Orb", 0x0D: "Kamek / Klepto Orb",
    0x0E: "Toady Orb", 0x0F: "Mr. Blizzard / Toady Orb",
    0x10: "Bandit / Kamek Orb", 0x11: "Pink Boo / Blizzard Orb",
    0x14: "Spiny / Podoboo Orb", 0x15: "Zap Orb", 0x16: "Tweester Orb",
    0x17: "Thwomp Orb", 0x18: "Warp Pipe / Bob-omb Orb", 0x19: "Bob-omb / Koopa Orb",
    0x1A: "Circle Throw Orb", 0x1E: "Fireball / Snack Orb", 0x1F: "Flower / Boo-Away Orb",
    0x20: "Egg / Barrel Orb", 0x21: "Vacuum Orb", 0x22: "Magic Orb",
    0x23: "Triple 'Shroom Orb", 0x24: "DK Banana Orb", 0x25: "Koopa Kid Special Orb",
    0x26: "Bowser Special Orb", 0x27: "Arondight Orb", 0x28: "Koopa Kid Orb",
}


def decode_item(item_id: int) -> str:
    """Decode any Ultimate MP4 item byte (MP4, MP4DX, MP3, MP2, MP5/6/7 Orbs/Capsules)."""
    if item_id < 0:
        return ""
    if item_id < len(ITEMS):
        return ITEMS[item_id]
    if item_id in ITEMS_DX_NEW:
        return ITEMS_DX_NEW[item_id]
    if 0x20 <= item_id < 0x20 + len(ITEMS_MP3):
        return ITEMS_MP3[item_id - 0x20]
    if 0x34 <= item_id < 0x34 + len(ITEMS_MP2):
        return ITEMS_MP2[item_id - 0x34]
    if 0x40 <= item_id < 0x69:
        oid = item_id - 0x40
        return ITEMS_ORB.get(oid, "Orb #%d" % oid)
    return "Item #%d" % item_id


ACTION_NAMES = {
    4: "Hide a trap", 5: "Extra Die", 7: "Reroll", 9: "Star Tax", 10: "Star Shuffle",
    11: "Toll Kid", 12: "Peek", 13: "Minigame Pick", 15: "Goomba Hop",
    16: "Loser's Penalty", 17: "Sink Island",
}
ACTION_COSTS = {
    4: "trap", 5: "dice_plus", 7: "reroll", 9: "star_tax", 10: "star_shuffle",
    11: "thwomp", 12: "peek", 13: "mg_pick", 15: "hop", 16: "penalty", 17: "sink",
}

WHY = {
    1: "no trap charges left. You get one back each round",
    2: "that space already has a trap",
    3: "3 traps are hidden already. One has to go off first",
    4: "traps only go on blue and red spaces",
    5: "that space is under the lava or closed right now",
    6: "no Star is for sale on this board",
    7: "the Star has its own price and place on this board",
    8: "the tax is on already. It ends when the next Star is bought",
    9: "not ready yet: {wait} more round(s) to wait",
    10: "the Star is already there. Pick another spot",
    11: "a Koopa Kid stands on that Star spot. Pick another one",
    12: "that Star spot can't be used right now. Pick another one",
    13: "a Toll Kid is already out. Only one at a time",
    14: "that is the Star's space. Pick another one",
    15: "a hero stands on that space",
    16: "you already stand on that space",
    17: "already used this round",
    18: "it doesn't work on this board",
    19: "that island is under the lava already. Pick another one",
    20: "one island is marked already. It sinks at your next turn",
    21: "that minigame can't be picked: it is off in the Minigames setting or not on the disc",
    22: "a penalty is on already for this round's minigame",
    23: "you already roll the most dice you can have this turn",
    24: "too late, this only works while Bowser plans, before he rolls",
    25: "that pick doesn't exist on this board",
}
WHY_FOR = {
    (9, 7): "the Star has its own price on this board",
    (10, 6): "there is no Star to move on this board",
    (10, 7): "the Star never moves on this board",
    (10, 5): "that Star spot is on the sunken island. Pick another one",
    (15, 17): "already used this turn",
    (15, 18): "it only works while the paths cut you off from most of the board",
}
PHASE_WHY = {
    0: "it's the heroes' turn. You can spend BP when your own turn starts",
    2: "planning is over. Hit the dice now",
    3: "you are walking. Pick a path first",
    4: "you are walking. You can spend BP on your next turn",
    7: "the party is over",
    8: "planning is over. Keep the roll or reroll it",
    11: "pick a hero first",
    14: "pick a present for the hero first",
}
PLAN_CMDS = {4, 5, 9, 10, 11, 12, 13, 15, 16, 17}

EVENTS = {
    1: "Bowser's turn started (round {arg})",
    2: "Bowser rolled {arg}",
    3: "Trap hidden on space {arg}",
    4: "A trap caught {hero}!",
    5: "Ambush! Stole a star from {hero}",
    6: "Ambush! Grabbed coins from {hero}",
    7: "Bowser won the minigame (+10 BP, heroes lose coins)",
    8: "Heroes won the minigame (+2 BP)",
    9: "The heroes reached the star goal. Bowser loses!",
    10: "Bowser's vault is full. Bowser wins!",
    11: "{bp}",
    12: "Star Tax! Stars now cost {arg} coins",
    13: "The star moved to space {arg}",
    14: "Toll Kid waiting on space {arg}",
    15: "The Toll Kid took a toll from {hero}",
    16: "Bowser's Gift landed on {hero}",
    17: "{hero} found a Vault Key and freed a star",
    18: "Rerolled: {arg}",
    19: "Stole an item from {hero}",
    20: "Time's up! The heroes fell short. Bowser wins!",
    21: "You've arrived! Bowser crashed the party",
    22: "{hero} beat you in the battle and won a Bowser Suit",
    23: "You won the battle against {hero}",
    24: "The heroes beat the Final Battle (+2 stars)",
    25: "The heroes lost the Final Battle",
    26: "Nobody won the minigame (+6 BP)",
    27: "{hero} lost your Doom minigame and pays your penalty",
    28: "{hero} beat your Doom minigame",
    29: "Space {arg} is only a bend in the path, nobody stops there. Pick a real space",
    30: "Minigame over: result value {arg} (0 = Bowser victory, 1+ = heroes survived/won)",
    31: "Goomba Hop: you leapt to space {arg}",
    32: "{hero} went Mega and wrestles you! Grab your controller: you play Bowser. Tap A, then mash L and R",
    33: "{hero} went Mega and takes you on! Grab your controller: you play Bowser. Stick to move, A to act",
    34: "{hero} lost the Doom minigame. No penalty this time: buy Loser's Penalty to make losers pay",
    35: "Loser's Penalty: {heroes} pay at the start of the next round",
    36: "Goomba Hop isn't ready yet: {arg} more turn(s) to wait",
    37: "Goomba Hop: space {arg} is too close to a hero. Pick one at least 6 spaces away",
    38: "Sink Island: the {island} island goes under at your next turn. The heroes have one turn to get off",
    39: "Bowser Time! The {island} island sank",
    40: "Star Shuffle: {hero} is 5 spaces or less from the Star, so it can't move yet",
    41: "{refusal}",
}
REFUSALS = {11, 29, 36, 37, 40, 41}
HERO_EVENTS = {4, 5, 6, 15, 16, 17, 19, 22, 23, 27, 28, 32, 33, 34, 40}

FLAG_BLOCKED = 0x06000000
FLAG_HOST = 0x04000000
FREE_TYPES = (0, 8, 10)
AREA_PERCENT = 60

BOO_BIG = "Big Boo: for 150 coins a hero takes up to 3 Stars out of your vault."
NIGHT = "Day and night change spaces. A trap that no longer fits comes back with 3 BP."
BOARD_RULES = {
    -4: [BOO_BIG],
    -6: ["Star Shuffle also turns the third bridge, so heroes can reach the new spot.",
         "The Star spot with the big Koopa Kid on it can't be picked."],
    7: [NIGHT], 8: [NIGHT], 9: [NIGHT],
    11: ["A hero who stops at Bowser's Battle Yacht loses a Star to your vault."],
    12: ["At night the board's own Bowser can take a hero's Star: into your vault."],
    18: ["Bridges turn, and you walk them as they stand. Look at the map first.",
         "The color island changes its spaces. A trap that no longer fits comes back."],
    25: ["The board's own Bowser can take a Star from a hero who passes: into your vault."],
    26: ["A Star lost to Baby Bowser goes into your vault.",
         "The Star is hidden here, so there is no Star Tax and no Star Shuffle."],
    29: [BOO_BIG],
    32: ["A hero with no coins for Bowser's bank loses a Star to your vault."],
}
BOO_N64 = "Boo robs your vault before anyone else: a hero pays him 50 coins for a Star."

HPOP_SIZE = 48 + 6 * 44


def ports_from_mask(mask: int) -> list:
    return [n + 1 for n in range(4) if mask & (1 << n)]


def sub_payload(sx, sy):
    clamp = lambda v: max(-STICK_MAX, min(STICK_MAX, int(v)))
    return clamp(sx), clamp(sy)


def pad_payload(btn, x, y, l, r):
    clamp = lambda v, lo, hi: max(lo, min(hi, int(v)))
    return (
        clamp(btn, 0, 0xFFFF) & 0x1F7F,
        clamp(x, -STICK_MAX, STICK_MAX),
        clamp(y, -STICK_MAX, STICK_MAX),
        clamp(l, 0, 255),
        clamp(r, 0, 255),
    )


def pad_raw(v):
    if not isinstance(v, (list, tuple)) or len(v) != 4:
        return None
    v = [float(x) for x in v]
    return [round(max(-1.0, min(1.0, x)), 3) for x in v] if all(map(math.isfinite, v)) else None


def decode_work(raw: bytes) -> dict:
    return dict(zip(WORK_FIELDS, struct.unpack(WORK_FMT, raw)))


def board_info(w: dict):
    custom = w.get("board_custom", 0)
    if custom:
        return BOARDS_CUSTOM.get(custom, (0, "Board %d" % custom))
    return 4, BOARDS[w["board"]] if w["board"] < len(BOARDS) else ""


def mark_dead_ways(spaces: list) -> None:
    by_id = {s["id"]: s for s in spaces}

    def dead(s, depth):
        if s["type"] != 0 or depth >= 8:
            return False
        return all(
            (l in by_id) and (by_id[l]["flag"] & FLAG_HOST or dead(by_id[l], depth + 1))
            for l in s["links"]
        )

    for s in spaces:
        s["dead"] = dead(s, 0)


def ways(by_id: dict, sid: int) -> list:
    links = [l for l in by_id[sid]["links"] if l in by_id and not by_id[l]["dead"]]
    return [l for l in links if not by_id[l]["flag"] & FLAG_BLOCKED] or [
        l for l in links if not by_id[l]["flag"] & FLAG_HOST
    ][:1]


def hop_ready(w: dict, spaces: list) -> bool:
    if not w.get("board_custom", 0):
        return w["board"] == 1
    by_id = {s["id"]: s for s in spaces}
    start = next((s["id"] for s in spaces if s["start"]), 0)
    if w["space"] not in by_id:
        return False
    seen, queue = {w["space"]}, [w["space"]]
    while queue:
        for l in ways(by_id, queue.pop()) or ([start] if start else []):
            if l not in seen:
                seen.add(l)
                queue.append(l)
    real = [s["id"] for s in spaces if s["type"] not in FREE_TYPES]
    return sum(i in seen for i in real) * 100 < len(real) * AREA_PERCENT


def reachable_spaces(w: dict, spaces: list) -> list:
    """Spaces Bowser can reach on his current dice count (max 10 per die)."""
    if not spaces:
        return []
    by_id = {s["id"]: s for s in spaces}
    cur = w.get("space", 0)
    if cur not in by_id:
        return []
    max_steps = min(40, max(1, (w.get("roll_left") or (w.get("dice_count") or 2) * 10)))
    # Dijkstra with step cost 0 on FREE_TYPES, 1 on real spaces
    dist = {cur: 0}
    queue = [(0, cur)]
    while queue:
        d, sid = queue.pop(0)
        if d > dist.get(sid, 999):
            continue
        for nxt in ways(by_id, sid):
            cost = 0 if by_id[nxt]["type"] in FREE_TYPES else 1
            nd = d + cost
            if nd <= max_steps and nd < dist.get(nxt, 999):
                dist[nxt] = nd
                queue.append((nd, nxt))
    return sorted(sid for sid, d in dist.items() if 0 < d <= max_steps and by_id[sid]["type"] not in FREE_TYPES)


def star_hold(w: dict) -> bool:
    custom = w.get("board_custom", 0)
    return custom == 10 or (custom == 6 and w["star_space"] <= 0)


def star_rules(w: dict) -> dict:
    cands = [w["star_cand%d" % i] for i in range(8)]
    if w["star_space"] <= 0:
        return {"tax": "No Star to buy on this board", "shuffle": "No Star to move on this board"}
    if any(c < 0 for c in cands):
        return {"tax": "The Star has its own price here", "shuffle": "The Star never moves here"}
    if not any(c > 0 and c != w["star_space"] for c in cands):
        return {"tax": "", "shuffle": "The Star can't be moved here"}
    return {"tax": "", "shuffle": ""}


def board_rules(w: dict, hop: bool) -> list:
    custom = w.get("board_custom", 0)
    game = board_info(w)[0]
    lines = list(BOARD_RULES.get(custom or -1 - w["board"], []))
    star = star_rules(w)
    if star_hold(w):
        return [
            "Hold Your Stars: the heroes win only if they still have %d at the end." % w["star_goal"],
            "No Star is sold here, so no Star Tax or Star Shuffle. Every Star you steal hurts.",
        ]
    if custom == 2:
        sunk, pend = w.get("sunk_island", 0xFF), w.get("sink_pending", 0xFF)
        lines = [
            "Sink Island (%d BP): the island you pick goes under the lava at your next turn." % COSTS["sink"],
            "%s is marked and sinks at your next turn." % ISLANDS[pend] if pend < 4 else
            "%s is under the lava now. Sinking another one brings it back up." % ISLANDS[sunk] if sunk < 4 else
            "Everything on it is thrown off, and the Star moves to another island.",
        ]
    if hop:
        lines.append(
            "%s (%d BP) is open: land on a far space, at least 6 away from every hero."
            % ("Bowser Leap" if custom else "Goomba Hop", COSTS["hop"])
        )
    if len(lines) < 2 and star["tax"]:
        lines.append(star["tax"] + ("." if star["tax"] == star["shuffle"] else ". %s." % star["shuffle"]))
    if len(lines) < 2 and game in PICTURE_GAMES:
        lines.append(BOO_N64)
    if not lines:
        lines.append("Nothing special on this board: all your plan actions work as usual.")
    if len(lines) < 2 and w["vault_stars"]:
        lines.append("Heroes can win Stars back from your vault with a Boo or a Vault Key.")
    return lines[:2]


def mg_pick_list(w=None) -> list:
    pages = w.get("mg_pages", 3) if w and w.get("ext") == 1 else 1
    ok = w.get("mp7_ok", 0) if w and w.get("ext") == 1 else 0
    out = []
    for no in sorted(MG_INFO, key=lambda n: (MG_INFO[n]["style"] != "own", MG_INFO[n]["name"])):
        info = MG_INFO[no]
        if not info.get("pick"):
            continue
        game = info.get("game", 4)
        if game == 7:
            if not (pages & 2) or not (ok >> info.get("mp7_bit", 0) & 1):
                continue
            mid = no
        elif game in (5, 6):
            if not (pages & (4 if game == 5 else 8)):
                continue
            mid = no
        else:
            if not (pages & 1):
                continue
            mid = no - 300 if info["style"] != "own" else (1 if no == 418 else 2)
        out.append({"id": mid, "no": no, "name": info["name"], "style": info["style"], "game": game})
    return out


def mg_next_name(mg_next: int, mg_next_no: int = 0) -> str:
    if mg_next == MG_BYNO:
        info = MG_INFO.get(mg_next_no)
        return info["name"] if info else "Random"
    if mg_next < len(MINIGAMES):
        return MINIGAMES[mg_next]
    info = MG_INFO.get(300 + mg_next) if mg_next >= 100 else None
    return info["name"] if info else "Random"


def refusal_text(w: dict, cmd: int, why: int) -> str:
    text = WHY_FOR.get((cmd, why)) or WHY.get(why) or "not possible right now"
    wait = w["cd_shuffle"] if cmd == 10 else w["cd_mg_pick"] if cmd == 13 else 0
    text = text.replace("{wait} more round(s)", "%d more round%s" % (wait, "" if wait == 1 else "s"))
    return "%s: %s" % (ACTION_NAMES.get(cmd, "That"), text)


def bp_text(w: dict, cmd: int) -> str:
    name, cost, bp = ACTION_NAMES.get(cmd, "That"), COSTS.get(ACTION_COSTS.get(cmd), 0), w["bp"]
    if bp < cost:
        return "%s: not enough BP. It costs %d, you have %d" % (name, cost, bp)
    return "%s: not possible right now" % name


def phase_refusal(phase: int, cmd: int) -> str:
    if cmd not in PLAN_CMDS or phase == 1:
        return ""
    return "%s: %s" % (
        ACTION_NAMES.get(cmd, "That"),
        PHASE_WHY.get(phase, "not during a minigame. You can spend BP when your own turn starts"),
    )


def mg_picks(no: int, w: dict) -> list:
    out = []
    if no in TWIST_STEP and w.get("mg_plan1", 0xFF) != 0xFF:
        step, label = TWIST_STEP[no]
        opts = PLAN_STEPS[step][1]
        v = w["mg_plan1"]
        out.append({"label": label, "value": opts[v] if v < len(opts) else str(v)})
    pen = w.get("mg_penalty", 0xFF)
    if pen < 3:
        out.append({"label": "Loser's Penalty", "value": PENALTY_NAMES[pen]})
    return out


def hpop_map(raw: bytes):
    if raw[:4] != b"HPOP":
        return None
    x, z, cool, out, total, left = struct.unpack_from(">hhBBBB", raw, 4)
    heroes = []
    for i in range(4):
        hx, hz, angle, points = struct.unpack_from(">hhhh", raw, 12 + i * 8)
        heroes.append({"x": hx // 160, "z": hz // 160, "angle": angle, "points": points})
    num, run = struct.unpack_from(">BB", raw, 44)
    balls = []
    for i in range(min(num, 44)):
        bx, bz, kind, on = struct.unpack_from(">hhBB", raw, 48 + i * 6)
        if on:
            balls.append({"x": bx // 160, "z": bz // 160, "kind": kind})
    return {
        "x": x // 160, "z": z // 160, "cool": cool / 10, "out": out,
        "total": total, "time": left, "run": bool(run), "heroes": heroes, "balls": balls,
    }


def mg_state(w: dict, heroes: list) -> dict:
    no = w.get("mg_no", 0)
    info = MG_INFO.get(no, {})
    style = w.get("mg_style", 0)
    names = info.get("info", [])
    status = {n: w.get("mg_info%d" % i, 0) for i, n in enumerate(names) if n}
    step = w.get("mg_plan_step", 0)
    plan = PLAN_STEPS.get(step)
    return {
        "no": no,
        "name": info.get("name", ("Minigame %d" % no) if no else ""),
        "how": info.get("how", ""),
        "style": MG_STYLES[style] if style < len(MG_STYLES) else "",
        "control": info.get("control", ""),
        "status": status,
        "live": [w.get("mg_plan%d" % i, 0xFF) for i in range(8)],
        "map": w.get("mg_map"),
        "picks": mg_picks(no, w),
        "plan_title": plan[0] if plan else "",
        "plan_options": (plan[1][:max(0, w["choice_count"])] if plan else []),
    }


def build_state(w: dict, spaces: list) -> dict:
    """Turn the decoded BowserModeWork record into the full state JSON."""
    heroes = []
    peek_items = bool(w["peek"] & 1)
    for i in range(4):
        char = w["hero_char%d" % i] & 15
        guest = w["hero_char%d" % i] >> 4
        items = None
        if peek_items:
            raw_items = [w["hero_items%d" % (i * 3 + j)] for j in range(3)]
            items = [decode_item(it) for it in raw_items if it >= 0]
        heroes.append({
            "index": i,
            "name": (
                GUESTS[guest - 1] if 0 < guest <= len(GUESTS)
                else CHARACTERS[char] if char < len(CHARACTERS)
                else "Hero %d" % (i + 1)
            ),
            "space": w["hero_space%d" % i],
            "coins": w["hero_coins%d" % i],
            "stars": w["hero_stars%d" % i],
            "items": items,
        })
    ev = w["last_event"]
    arg = w["last_event_arg"]
    event_text = ""
    if ev in EVENTS:
        hero = heroes[arg]["name"] if ev in HERO_EVENTS and 0 <= arg < 4 else "a hero"
        names = [heroes[i]["name"] for i in range(min(4, len(heroes))) if arg >> i & 1] if ev == 35 else []
        event_text = EVENTS[ev].format(
            arg=arg, hero=hero, bp=bp_text(w, arg),
            refusal=refusal_text(w, arg >> 8 & 0xFF, arg & 0xFF),
            heroes=", ".join(names) or "nobody",
            island=ISLANDS[arg].lower() if 0 <= arg < 4 else "an",
        )
    game, board = board_info(w)
    hop = hop_ready(w, spaces)
    hop_name = "Bowser Leap" if w.get("board_custom", 0) else "Goomba Hop"
    event_text = event_text.replace("Goomba Hop", hop_name)
    traps = []
    for i in range(TRAP_MAX):
        sp = w["trap_space%d" % i]
        if sp > 0:
            t = w["trap_type%d" % i]
            traps.append({"space": sp, "type": t, "name": TRAP_TYPES[t] if t < len(TRAP_TYPES) else "Trap"})
    turn, max_turn = w["turn"], w["max_turn"]
    gift = w["gift_hero"]
    return {
        "connected": True,
        "active": bool(w["active"]),
        "wanted": bool(w["wanted"]),
        "phase": PHASES[w["phase"]] if w["phase"] < len(PHASES) else "idle",
        "turn": turn,
        "max_turn": max_turn,
        "round": w["round"],
        "final_push": bool(max_turn and turn > max_turn - 5),
        "board": board,
        "board_game": game,
        "board_custom": w.get("board_custom", 0),
        "sunk_island": w.get("sunk_island", 0xFF) if w.get("sunk_island", 0xFF) < 4 else -1,
        "sink_pending": w.get("sink_pending", 0xFF) if w.get("sink_pending", 0xFF) < 4 else -1,
        "islands": ISLANDS,
        "bowser": {
            "space": w["space"],
            "bp": w["bp"],
            "bp_max": BP_MAX,
            "trap_charges": w["trap_charges"],
            "vault_stars": w["vault_stars"],
            "dice_count": w["dice_count"],
            "dice": [d for d in (w["dice0"], w["dice1"], w["dice2"], w.get("dice4", 0)) if d],
            "dice_max": 4 if (max_turn and turn > max_turn - 5) else 3,
            "roll_left": w["roll_left"],
            "rerolled": bool(w["rerolled"]),
            "reachable": reachable_spaces(w, spaces),
        },
        "team_stars": w["team_stars"],
        "star_goal": w["star_goal"],
        "star_hold": star_hold(w),
        "vault_goal": (w["star_goal"] + 1) // 2,
        "star_space": w["star_space"],
        "star_price": w["star_price"] or 20,
        "star_cand": [w["star_cand%d" % i] for i in range(8)],
        "star_rules": star_rules(w),
        "hop": {"on": hop, "name": hop_name},
        "board_rules": board_rules(w, hop),
        "cooldowns": {"star_shuffle": w["cd_shuffle"], "mg_pick": w["cd_mg_pick"]},
        "penalty": PENALTY_NAMES[w.get("mg_penalty", 0xFF)] if w.get("mg_penalty", 0xFF) < 3 else "",
        "penalty_names": PENALTY_NAMES,
        "mg_next": mg_next_name(w["mg_next"], w.get("mg_next_no", 0)),
        "mg_next_id": w["mg_next"],
        "thwomp_space": w["thwomp_space"],
        "peek": {"items": peek_items, "block": bool(w["peek"] & 2)},
        "block_space": w["block_space"] if w["peek"] & 2 else 0,
        "gift_hero": heroes[gift]["name"] if gift < 4 else "",
        "winner": ["", "heroes", "bowser"][w["winner"]] if w["winner"] < 3 else "",
        "traps": traps,
        "choices": [w["choice_space%d" % i] for i in range(min(w["choice_count"], 4))],
        "choice_count": w["choice_count"],
        "mg_cannon": None if w["mg_cannon"] == 0xFF else w["mg_cannon"],
        "bomb_count": w["choice_count"] if w["phase"] == 10 else 0,
        "heroes": heroes,
        "event": {
            "seq": w["event_seq"],
            "id": ev,
            "arg": arg,
            "text": event_text,
            "refused": ev in REFUSALS,
            "cmd": (
                arg >> 8 & 0xFF if ev == 41
                else arg if ev == 11
                else 15 if ev in (36, 37)
                else 10 if ev == 40
                else 0
            ),
        },
        "frame": w["frame"],
        "spaces": spaces,
        "pad_live": bool(w["pad_live"]),
        "costs": COSTS,
        "trap_types": TRAP_TYPES,
        "gifts": GIFTS,
        "doom_picks": DOOM_PICKS,
        "mg_pick_list": mg_pick_list(w),
        "mg_pages": w.get("mg_pages", 3) if w.get("ext") == 1 else 1,
        "mg": mg_state(w, heroes),
        "debug": {
            "frame_hex": "0x%08X" % w["frame"],
            "last_event_arg": w["last_event_arg"],
            "active": w["active"],
            "wanted": w["wanted"],
            "round": w["round"],
            "board_id": w["board"],
            "mg_cannon": w["mg_cannon"],
            "heap_free_kb": w.get("dbg_heap_free", 0) // 1024,
            "heap_low_kb": w.get("dbg_heap_low", 0) // 1024,
            "hero_shown": "".join("1" if w.get("dbg_hero_shown", 15) >> i & 1 else "0" for i in range(4)),
            "hero_drawn": "".join("1" if w.get("dbg_hero_drawn", 15) >> i & 1 else "0" for i in range(4)),
            "pause": w.get("dbg_pause", 0),
        },
    }


def link_dict(dolphin, js, synced, own_port, was_synced, playing, phase):
    pad = "port" if own_port else "synced" if synced else "lost" if (js.get("lost") or was_synced) else "none"
    return {
        "dolphin": dolphin,
        "pad": pad,
        "pad_name": (js.get("name") if synced and js.get("how") not in ("", "first") else js.get("lost")) or "",
        "com": bool(playing and pad in ("lost", "none") and phase in ("mg_wait", "mg_live")),
    }
