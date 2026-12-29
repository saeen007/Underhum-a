/* SPDX-License-Identifier: GPL-3.0-or-later
 * UNDERHUM: the places that are made of pieces. The ground is a line of letters, 96 pixels each:
 * 0-3 A-D flat, u d up and down 36, [ ] the ends of a cliff, a b e f a river's bed, y h its slopes, ( ) its cliffs, a space: nothing.
 * + and - lift and lower what follows by 24. */
typedef struct { int16_t x; uint16_t done; const char *n0, *n1, *a0, *a1; } tip_t;   /* past x, until these signals: a nudge, then the answer */
typedef struct { int16_t x0, x1; uint8_t z; } look_t;                        /* how close to look there, in 50ths */
typedef struct { int16_t x, y; uint8_t note; uint8_t hold; } poddef_t;       /* note: 0-4, 9 any */
typedef struct { int16_t x, y, len, top; } vine_t;
typedef struct {
    const char *name, *ground;
    uint8_t col, theme;                  /* colours; whose trees and hills */
    int16_t river, voice;                /* the water's face (0 none); a Voice (0 none) */
    const box_t *box; uint8_t nbox;
    const odef_t *obj; uint8_t nobj;
    const poddef_t *pod; uint8_t npod;
    const vine_t *vine; uint8_t nvine;
    const int16_t *safe; uint8_t nsafe;
    const tip_t *tip; uint8_t ntip;
    const look_t *look; uint8_t nlook;
} room_t;

/* ---- the Reed Beds: a weir with a gate under water; the first Tall One close to; a crate that floats */
static const odef_t RB_O[] = {
    {O_LEVER, 420, 320, 1, 0, 0, 1}, {O_DOOR, 724, 322, 48, 0, 1, 0}, {O_CARVE, 880, 320, 5, 0, 0, 0},
    {O_TALL, 1180, 226, 1640, 34, 0, 0}, {O_HIDE, 1212, 0, 74, 0, 0, 0}, {O_HIDE, 1398, 0, 74, 0, 0, 0}, {O_HIDE, 1576, 0, 74, 0, 0, 0}, {O_CRATE, 1706, 0, 0, 0, 0, 0},
    {O_CARVE, 2240, 0, 0, 0, 0, 0}};
static const box_t RB_B2[] = {{352, 226, 126, 6, B_DECK}, {700, 154, 48, 120, B_STONE}, {2036, 186, 54, 6, B_DECK}};
static const int16_t RB_S[] = {60, 1000, 1700, 2170};
static const tip_t RB_T[] = {
    {0, 1, "THE WEIR HAS A GATE", "DOWN IN THE DARK", "A LEVER ON THE RIVERBED", "BACK UNDER THE PIER"}, {960, 0, "IT SEES WHAT STANDS", "IT CAN'T SEE INTO LEAVES", "DUCK IN THE BIG LEAVES", "GO WHEN IT TURNS AWAY"},
    {1660, 0, "THE BANK IS TOO HIGH", "WHAT FLOATS?", "PUSH THE CRATE IN, SWIM IT", "OVER, CLIMB THE DECK"}, {2120, 0, "THE ROAD GOES ON", "EAST", "WALK ON", "EAST"}};
static const look_t RB_L[] = {{340, 960, 48}, {960, 1720, 44}, {1720, 2140, 41}};

/* ---- the Old Mill: plates, crates, lifts; two weights for one door; and somebody tall on the ground floor */
static const box_t MI_B[] = {{644, 168, 70, 6, B_DECK}, {800, 106, 48, 120, B_STONE}, {1160, 138, 142, 6, B_DECK}, {1436, -38, 48, 168, B_STONE}, {1744, 70, 240, 24, B_STONE}, {1936, 82, 48, 144, B_STONE}, {3264, -38, 48, 168, B_STONE}};
static const odef_t MI_O[] = {
    {O_PLATE, 470, 0, 0, 0, 0, 1}, {O_CRATE, 590, 0, 0, 0, 0, 0}, {O_LIFT, 762, 224, 104, 58, 1, 0},
    {O_PLATE, 960, 0, 0, 0, 0, 2}, {O_PLATE, 1366, 0, 0, 0, 0, 4}, {O_CRATE, 1070, 0, 0, 0, 0, 0}, {O_CRATE, 1236, 138, 0, 0, 0, 0}, {O_DOOR, 1460, 226, 96, 0, 6, 0}, {O_CARVE, 1184, 138, 1, 0, 0, 0},
    /* the way is walled up, and somebody walks before the wall. So: over his head */
    {O_LEVER, 1584, 0, 0, 0, 0, 8}, {O_LIFT, 1712, 224, 70, 58, 8, 0}, {O_TALL, 1640, 226, 1900, 36, 0, 0}, {O_HIDE, 1636, 0, 74, 0, 0, 0}, {O_HIDE, 1850, 0, 74, 0, 0, 0},
    /* the heavy guest: two plates, one crate. The other weight has legs */
    {O_CRATE, 2430, 0, 0, 0, 0, 0}, {O_PLATE, 2600, 0, 0, 0, 0, 32}, {O_TREE, 2950, 0, 0, 0, 0, 0}, {O_PLATE, 2950, 0, 0, 0, 0, 64}, {O_TALL, 2790, 226, 3110, 36, 0, 0}, {O_HIDE, 2770, 0, 74, 0, 0, 0}, {O_HIDE, 3070, 0, 74, 0, 0, 0}, {O_DOOR, 3288, 226, 96, 0, 96, 0}};
static const int16_t MI_S[] = {60, 880, 1510, 2260, 3380};
static const tip_t MI_T[] = {
    {0, 1, "THE LIFT GOES UP", "ONLY WITH WEIGHT ON THE PLATE", "CRATE ON THE PLATE, THEN UP", "BY THE DECK TO THE LIFT"}, {850, 6, "TWO PLATES, ONE DOOR", "ONE CRATE IS ABOVE YOU", "STAND ON THE LOW CRATE, CLIMB,", "PUSH THE OTHER ONE DOWN"},
    {1480, 0, "WALLED UP. BUT NOT UP THERE", "AND IT NEVER LOOKS UP", "PULL THE LEVER, RUN TO THE LIFT,", "AND GO OVER ITS HEAD"}, {2000, 0, "TWO PLATES, ONE CRATE", "WHO ELSE IS HEAVY?", "HUM IN THE TREE WHEN IT IS", "FAR WEST. HIDE EAST OF IT"}, {3300, 0, "THE ROAD GOES ON", "EAST", "WALK ON", "EAST"}};
static const look_t MI_L[] = {{420, 860, 44}, {860, 1440, 42}, {1480, 2240, 40}, {2380, 3330, 40}};

/* ---- the Hollow: a tree that keeps a sound; flowers that each know one note; and two notes at once */
static const odef_t HO_O[] = {
    {O_TREE, 440, 0, 0, 0, 0, 0}, {O_TALL, 560, 226, 1080, 40, 0, 0}, {O_HIDE, 660, 0, 74, 0, 0, 0}, {O_HIDE, 980, 0, 74, 0, 0, 0},
    {O_CARVE, 1640, 0, 4, 0, 0, 0},
    /* two notes at once: a crate as wide as a flower, and he has one voice. The crate is for the cliff beyond */
    {O_CRATE, 2030, 0, 0, 0, 0, 0}, {O_TREE, 2246, 0, 0, 0, 0, 0}};
static const poddef_t HO_P[] = {{1298, 228, 0, 40}, {1386, 220, 3, 40}, {1474, 226, 2, 40}, {2419, 227, 1, 2}, {2478, 227, 4, 2}};
static const int16_t HO_S[] = {60, 1190, 1600, 2550, 2856};
static const tip_t HO_T[] = {
    {0, 0, "IT COMES TO A SOUND", "WHAT ELSE CAN MAKE ONE?", "HUM INTO THE HOLLOW TREE,", "THEN HIDE AND LET IT PASS"}, {1120, 0, "EACH FLOWER KNOWS ONE NOTE", "ITS LIGHT SHOWS HOW HIGH", "HUM D, THEN A, THEN G", "JUMP BETWEEN THEM"},
    {1560, 0, "THE CLIFF BEYOND IS HIGH. THE", "CRATE MUST CROSS TWO FLOWERS", "CRATE TO THE EDGE. C IN THE", "TREE, THEN HUM F AND PUSH"}, {2536, 0, "THE CLIFF NEEDS A STEP", "YOU BROUGHT ONE", "PUSH THE CRATE TO THE CLIFF", "AND CLIMB"}};
static const look_t HO_L[] = {{380, 1120, 42}, {1120, 1560, 41}, {1960, 2906, 42}};

/* ---- the Listening Stones: people sang here, three at a time, and the stones let them through. He is one. The mountain answers him.
 * His echo stands where he can't; a walk, a wall painting, a climb; and then the song for three */
static const box_t LS_B[] = {{736, -38, 48, 168, B_STONE}, {2276, -38, 48, 168, B_STONE}};
static const odef_t LS_O[] = {
    {O_RING, 360, 0, 0, 0, 0, 0}, {O_PLATE, 540, 0, 0, 0, 0, 1}, {O_DOOR, 760, 226, 96, 0, 1, 0}, {O_MURAL, 1060, 0, 2, 0, 0, 0},
    {O_RING, 1980, 0, 0, 0, 0, 0}, {O_TREE, 2060, 0, 0, 0, 0, 0}, {O_CHORD, 2150, 0, 11, 0, 0, 16}, {O_DOOR, 2300, 226, 96, 0, 16, 0}, {O_SPOOK, 2480, 0, 0, 0, 0, 0}};
static const int16_t LS_S[] = {60, 840, 1420, 1680, 2370};
static const tip_t LS_T[] = {
    {0, 0, "THE STONES LISTEN", "THEN THEY REPEAT IT, ONCE", "IN THE STONES: ABILITY KEY. STAND", "ON THE PLATE. THEN TO THE DOOR"}, {800, 0, "THEY SANG IN THREES", "THE WAY IS OVER THE ROCK", "CLIMB,", "AND ON EAST"},
    {1640, 16, "THREE NOTES, ONE BREATH", "WHO ELSE CAN SING?", "SHOW IT F, HELD. QUICK: HUM D IN", "THE TREE, THEN A AT THE STONE"}, {2310, 0, "THE WAY IS OPEN", "GO EAST", "WALK ON", "EAST"}};
static const look_t LS_L[] = {{280, 800, 46}, {960, 1180, 62}, {1880, 2340, 46}, {2360, 2780, 46}};

/* ---- the Canopy: vines, flowers, a place to rest, and the first Voice */
static const odef_t CA_O[] = {{O_CARVE, 720, 0, 2, 0, 0, 0}, {O_LIFT, 1596, 224, 131, 56, 0x8000, 0}, {O_CARVE, 1796, 0, 3, 0, 0, 0}};
static const poddef_t CA_P[] = {{934, 168, 0, 40}, {1246, 190, 3, 60}};
static const vine_t CA_V[] = {{254, -96, 290, 120}, {420, -110, 290, 120}, {1046, -120, 270, 110}};
static const int16_t CA_S[] = {60, 700, 1426, 1716};
static const tip_t CA_T[] = {
    {0, 0, "ONE VINE IS NOT ENOUGH", "", "SWING HIGH ON THE FIRST,", "JUMP TO THE SECOND"}, {600, 0, "A FLOWER, A VINE, A FLOWER", "WHICH NOTES?", "HUM D. SWING. HUM A", "BEFORE YOU LET GO"}, {1346, 0, "A LIFT THAT KNOWS WEIGHT", "", "STAND ON IT", "AND WAIT"}, {1636, 0, "A GREAT HORN, JAMMED", "", "HOLD THE KEY NEXT TO JUMP", "AT THE WEDGE"}};
static const look_t CA_L[] = {{100, 640, 37}, {780, 1386, 36}, {1386, 1656, 52}};

/* ---- the Sunken Court: a stone whose song calls somebody, and water that is right both ways, but not at once */
static const box_t CO_B[] = {{896, -38, 48, 168, B_STONE},
    {1536, 264, 60, 6, B_DECK}, {1752, 250, 48, 72, B_STONE}, {2112, 226, 192, 24, B_STONE}, {2440, -38, 48, 168, B_STONE}};
static const odef_t CO_O[] = {
    {O_TREE, 384, 0, 0, 0, 0, 0}, {O_TALL, 460, 226, 840, 38, 0, 0}, {O_HIDE, 500, 0, 74, 0, 0, 0}, {O_HIDE, 780, 0, 74, 0, 0, 0}, {O_ECHO, 670, 0, 3, 0, 0, 2}, {O_DOOR, 920, 226, 96, 0, 2, 0},
    {O_CARVE, 1224, 0, 7, 0, 0, 0}, {O_CARVE, 1600, 320, 6, 0, 0, 0},
    /* high, then low: over the wall on the water, down on to the plate without it, and high again to leave */
    {O_WHEEL, 1394, 0, 334, 230, 0, 0}, {O_CRATE, 1664, 0, 0, 0, 0, 0}, {O_PLATE, 1894, 0, 0, 0, 0, 16}, {O_DOOR, 2136, 322, 72, 0, 16, 0}, {O_LEVER, 2244, 0, 1, 0, 0, 32}, {O_DOOR, 2464, 226, 96, 0, 32, 0}};
static const int16_t CO_S[] = {60, 970, 1364, 2564};
static const tip_t CO_T[] = {
    {0, 2, "ITS SONG CALLS THE TALL ONE", "KEEP IT BUSY ELSEWHERE", "HUM IN THE TREE, THEN SING", "D, A, F TO THE STONE"},
    {940, 32, "WATER CARRIES IT OVER,", "BUT NOT DOWN", "RAISE IT, CRATE OVER THE WALL,", "LOWER IT, CRATE ON THE PLATE"}, {2024, 32, "A LEVER, IN THE DRY", "THE WATER LETS YOU OUT", "PULL IT, THEN BACK TO THE", "WHEEL. SWIM TO THE FAR BANK"}, {2464, 0, "THE TEMPLE IS CLOSE", "", "WALK ON", "EAST"}};
static const look_t CO_L[] = {{330, 920, 42}, {1340, 2370, 41}};

/* ---- the Held Breath: the bell stopped the mountain, and people crossed under the Tall Ones while it was still. The dog has run ahead,
 * and is stuck behind one. Then a climb; and three floors: one lift goes up while the other comes down, but only for two weights,
 * and the second weight is a crate that stands on the middle floor */
static const box_t HB_B[] = {{2162, 104, 92, 6, B_DECK}, {2318, -26, 242, 252, B_STONE}, {2560, 100, 80, 126, B_STONE}};
static const odef_t HB_O[] = {
    {O_MURAL, 250, 0, 3, 0, 0, 0}, {O_BELL, 430, 0, 0, 0, 0, 0}, {O_TALL, 600, 226, 860, 40, 0, 0},
    {O_BELL, 2062, 0, 0, 0, 0, 0}, {O_PLATE, 2062, 0, 0, 0, 0, 1}, {O_LIFT, 2130, 224, 104, 58, 1, 0}, {O_LIFT, 2286, -26, 102, 58, 3, 0},
    {O_CRATE, 2212, 104, 0, 0, 0, 0}, {O_PLATE, 2208, 0, 0, 0, 0, 2}};
static const int16_t HB_S[] = {60, 1080, 1480, 1790, 2730};
static const tip_t HB_T[] = {
    {0, 0, "HE'S ON THE FAR SIDE", "THE BELL STOPS ALL BUT YOU", "RING IT WHEN SOMEBODY IS CLOSE,", "AND RUN PAST"}, {960, 0, "UP, IN TWO STEPS", "", "CLIMB,", "AND ON EAST"}, {1740, 0, "NOW THEY MOVE TOGETHER", "ONE UP, ONE DOWN", "RING WHEN THEY ARE CLOSEST,", "THEN CROSS BOTH, QUICKLY"},
    {1740, 2, "THE TOP LIFT WANTS TWO WEIGHTS", "WHAT IS HEAVY, AND UPSTAIRS?", "RING AT HALF WAY, GO UP, PUSH IT", "OFF, AND ON TO THE OTHER PLATE"},
    {2330, 0, "THE WAY IS OPEN", "GO EAST", "WALK ON", "EAST"}};
static const look_t HB_L[] = {{160, 345, 58}, {345, 1060, 41}, {1770, 1920, 41}, {1920, 2640, 36}};

/* ---- the Lake Below: a choir that becomes his stair, a way through the dark from breath to breath, and a song for two */
static const box_t LK_B[] = {{1560, 106, 624, 192, B_STONE}, {2816, -38, 48, 168, B_STONE}};
static const odef_t LK_O[] = {
    {O_CHOIR, 660, 158, 4, 700, 0, 1}, {O_VENT, 1770, 0, 0, 0, 0, 0}, {O_VENT, 2010, 0, 0, 0, 0, 0}, {O_LEVER, 1606, 0, 1, 0, 0, 2}, {O_DOOR, 1900, 370, 72, 0, 2, 0},
    {O_CHOIR, 2578, 118, 3, 0, 2, 4}, {O_RING, 2540, 0, 0, 0, 0, 0}, {O_DOOR, 2840, 226, 96, 0, 4, 0}};
static const int16_t LK_S[] = {60, 1200, 2470, 2900};
static const tip_t LK_T[] = {
    {0, 1, "LISTEN, THEN SING IT BACK", "IT BEGINS ON D", "NOW THEY SHOW YOU.", "LEFT TO RIGHT: D F G A C"}, {940, 2, "DOWN IS THE ONLY WAY", "BUBBLES ARE AIR", "A LEVER AT THE TUNNEL'S", "MOUTH, LEFT, ON THE BED"},
    {1920, 0, "FOLLOW THE BUBBLES", "", "STOP AT THE TUBES TO", "BREATHE, THEN GO EAST"}, {2400, 4, "THIS SONG IS FOR TWO", "TWO NOTES IN ONE BREATH", "SHOW THE STONES THE BLUE NOTES,", "HELD. THEN SING THE GOLD ONES"}};
static const look_t LK_L[] = {{420, 980, 42}, {1340, 1540, 42}, {1540, 2220, 56}, {2220, 2420, 46}, {2430, 2800, 45}};

/* ---- the Hall of Mirrors: polished shells that turn a sunbeam, plants that wake in it, and a choir in a mirror */
static const box_t HM_B[] = {{556, 130, 100, 6, B_DECK}, {840, -38, 48, 168, B_STONE}, {1200, 106, 720, 192, B_STONE}, {2352, -38, 48, 168, B_STONE}, {2928, -38, 48, 168, B_STONE},
    {3330, 168, 54, 6, B_DECK}, {3384, 130, 72, 6, B_DECK}, {3636, 130, 72, 6, B_DECK}, {3708, 168, 54, 6, B_DECK}, {3888, -38, 48, 168, B_STONE}};
static const odef_t HM_O[] = {
    {O_SUN, 300, -130, 0, 0, 0, 0}, {O_MIRROR, 300, 197, 0, 0, 0, 0}, {O_CRATE, 430, 0, 0, 0, 0, 0}, {O_MIRROR, 620, 197, 1, 0, 0, 0}, {O_MIRROR, 620, 104, 1, 0, 0, 0}, {O_BULB, 806, 104, 0, 0, 0, 1}, {O_DOOR, 864, 226, 96, 0, 1, 0},
    {O_SUN, 1112, -130, 0, 0, 0, 0}, {O_CRATE, 1112, 300, 0, 0, 0, 0}, {O_MIRROR, 1112, 344, 0, 0, 0, 0}, {O_BULB, 1420, 344, 0, 0, 0, 2}, {O_DOOR, 1560, 370, 72, 0, 2, 0}, {O_BULB, 1760, 344, 0, 0, 0, 0},
    {O_MIRROR, 2060, 344, 1, 0, 0, 0}, {O_BULB, 2060, 120, 0, 0, 0, 4}, {O_DOOR, 2376, 226, 96, 0, 4, 0}, {O_MURAL, 2520, 0, 1, 0, 0, 0}, {O_CHOIR, 2740, 96, 4, 0, 1, 8}, {O_DOOR, 2952, 226, 96, 0, 8, 0},
    /* one beam, two plants: it can't go both ways, so it goes all the way round */
    {O_SUN, 3504, -130, 0, 0, 0, 0}, {O_MIRROR, 3420, 104, 1, 0, 0, 0}, {O_MIRROR, 3420, 197, 0, 0, 0, 0}, {O_MIRROR, 3504, 197, 1, 0, 0, 0}, {O_MIRROR, 3588, 197, 1, 0, 0, 0}, {O_MIRROR, 3672, 104, 0, 0, 0, 0}, {O_MIRROR, 3672, 197, 1, 0, 0, 0},
    {O_BULB, 3462, 197, 0, 0, 0, 16}, {O_BULB, 3588, 134, 0, 0, 0, 32}, {O_DOOR, 3912, 226, 96, 0, 48, 0}};
static const int16_t HM_S[] = {60, 940, 2270, 2430, 3000, 4000};
static const tip_t HM_T[] = {
    {0, 1, "THE LIGHT CAN BE TURNED", "NOTHING MAY STAND IN IT", "GRAB TURNS A SHELL. CRATE TO", "THE DECK, THEN OUT OF THE BEAM"}, {880, 2, "THE LIGHT ENDS TOO SOON", "SOMETHING FLOATS IN IT", "SWIM THE CRATE ASIDE, DIVE", "AND TURN THE SHELL BELOW"},
    {1500, 4, "THE LIGHT GIVES AIR", "AND GOES ON", "PAST THE TUNNEL, TURN THE", "LAST SHELL UPWARDS"}, {2300, 8, "LISTEN TO THE MIRROR", "SING WHAT IT SINGS", "NOW IT SHOWS YOU. THEIR SONG,", "THE LAST NOTE FIRST"}, {2960, 48, "BOTH MUST WAKE TOGETHER", "ONE BEAM CAN DO IT", "WEST, UP, EAST ALONG THE TOP,", "DOWN, WEST, THEN UP"}};
static const look_t HM_L[] = {{160, 900, 42}, {960, 1190, 41}, {1190, 1930, 54}, {1930, 2280, 41}, {2420, 2900, 46}, {3240, 3860, 42}};

/* ---- the Workshop: what the first ones did, whose tools did the wedging, the third Voice, and then the water */
static const box_t WS_B[] = {{620, 106, 480, 192, B_STONE}, {1822, 264, 62, 6, B_DECK}, {2256, 272, 144, 24, B_STONE}, {2676, -14, 48, 168, B_STONE}, {3466, -14, 48, 168, B_STONE}};
static const odef_t WS_O[] = {{O_MURAL, 300, 0, 0, 0, 0, 0}, {O_VENT, 860, 0, 0, 0, 0, 0}, {O_BENCH, 1500, 0, 0, 0, 0, 0},
    /* the floating shell: the water says how high the light goes. Low, it opens the cage; high, the way to the Voice, if something heavy waits on the plate */
    {O_WHEEL, 1690, 0, 254, 314, 0, 0}, {O_SUN, 2080, -130, 0, 0, 0, 0}, {O_CRATE, 1960, 265, 0, 0, 0, 0}, {O_MIRROR, 1960, 205, 0, 0, 6, 0}, {O_BULB, 2230, 265, 0, 0, 0, 1}, {O_DOOR, 2268, 370, 86, 0, 1, 0}, {O_CRATE, 2338, 330, 0, 0, 0, 0},
    {O_PLATE, 2480, 0, 0, 0, 0, 2}, {O_BULB, 2620, 205, 0, 0, 0, 4}, {O_DOOR, 2700, 250, 96, 0, 6, 0},
    /* the last thing before the third Voice: two plates, far from the door, and everything he has learned */
    {O_RING, 2820, 0, 0, 0, 0, 0}, {O_PLATE, 2930, 0, 0, 0, 0, 8}, {O_BELL, 3180, 0, 0, 0, 0, 0}, {O_PLATE, 3180, 0, 0, 0, 0, 16}, {O_DOOR, 3490, 250, 96, 0, 24, 0}};
static const int16_t WS_S[] = {60, 1390, 1660, 2430, 2760, 3530, 3924};
static const tip_t WS_T[] = {{0, 0, "THE WAY IS UNDER THE STONE", "", "DIVE, BREATHE AT THE TUBES,", "COME UP ON THE FAR SIDE"}, {1250, 6, "THE SHELL FLOATS. TWO PLANTS,", "ONE LOW, ONE HIGH, ONE PLATE", "LOW WATER: LIGHT OPENS THE CAGE.", "HIGH: ITS CRATE TO THE PLATE"}, {2710, 24, "TWO PLATES, FAR FROM THE DOOR", "YOU KNOW TWO THINGS NOW", "ECHO ON THE LEFT PLATE. YOU ON", "THE RIGHT ONE: RING, AND RUN"}, {3500, 0, "A THIRD HORN, JAMMED", "", "HOLD GRAB AT THE WEDGE.", "THEN LET THE WATER LIFT YOU"}};
static const look_t WS_L[] = {{140, 470, 52}, {480, 620, 44}, {620, 1120, 56}, {1300, 1620, 74}, {1640, 2690, 40}, {2740, 3480, 40}, {3480, 3884, 42}, {3884, 4330, 40}};

/* ---- the Shore: nothing to do here. Only to see */
static const odef_t SH_O[] = {{O_HIDE, 330, 0, 74, 0, 0, 0}};
static const int16_t SH_S[] = {60};
static const tip_t SH_T[] = {{0, 0, "IT IS VERY QUIET", "", "WALK ON", "EAST"}};
static const look_t SH_L[] = {{0, 2000, 64}};

/* ---- Woof's hole: west of the village, the first evening. He learns it all by running after a dog: walk, run, jump, climb, pull, duck.
 * The way in is low: 30 high, and he is 36. (app.c: cave_) */
#define CAVE_LOG 780
static const box_t CV_B[] = {{0, 40, 150, 68, B_STONE}, {150, 40, 100, 108, B_STONE}, {CAVE_LOG, 204, 44, 24, B_STONE}};
static const odef_t CV_O[] = {{O_CRATE, 240, 40, 0, 0, 0, 0}};
static const int16_t CV_S[] = {1080};
static const tip_t CV_T[] = {{0, 0, "", "", "", ""}};
static const look_t CV_L[] = {{0, 400, 76}, {400, 2000, 66}};

#define ARR(a) a, sizeof a / sizeof a[0]
static const box_t HL_B[] = {{470, 452, 96, 112, B_STONE}, {690, 400, 144, 24, B_STONE}};
static const int16_t HL_S[] = {60};
static const tip_t HL_T[] = {{0, 0, "THE WEED HOLDS THE DOOR", "FISH EAT WEED, BUT FEAR YOU", "GET PAST A SHOAL, THEN PUSH IT.", "IN TALL WEED IT RESTS A WHILE"}};
static const look_t HL_L[] = {{0, 2000, 40}};
static const room_t ROOMS[13] = {
    {"THE REED BEDS", "012]----abefab++++[01B2A30]----efb++++++++[012Cd01", 1, 0, 246, 0, ARR(RB_B2), ARR(RB_O), 0, 0, 0, 0, ARR(RB_S), ARR(RB_T), ARR(RB_L)},
    {"THE OLD MILL", "0123AB01C2D310B2A3C0121D201B0A2C3D102", 1, 0, 0, 0, ARR(MI_B), ARR(MI_O), 0, 0, 0, 0, ARR(MI_S), ARR(MI_T), ARR(MI_L)},
    {"THE HOLLOW", "012A3B0C1D20]   [0B13A2A] [0B++++[0120", 2, 1, 0, 0, 0, 0, ARR(HO_O), ARR(HO_P), 0, 0, ARR(HO_S), ARR(HO_T), ARR(HO_L)},
    {"THE CANOPY", "1]    +++[0]     ---[1]++++[0123A1", 2, 1, 0, 2146, 0, 0, ARR(CA_O), ARR(CA_P), ARR(CA_V), ARR(CA_S), ARR(CA_T), ARR(CA_L)},
    {"THE SUNKEN COURT", "0120B13A2D0C101]----abefabef++++[0A12", 3, 2, 290, 0, ARR(CO_B), ARR(CO_O), 0, 0, 0, 0, ARR(CO_S), ARR(CO_T), ARR(CO_L)},
    {"THE LAKE BELOW", "012]----abefab++++++++[01A]----------abefabefab++++++[0B12D01", 4, 3, 246, 0, ARR(LK_B), ARR(LK_O), 0, 0, 0, 0, ARR(LK_S), ARR(LK_T), ARR(LK_L)},
    {"THE HALL OF MIRRORS", "0123AB0123]------abefabefabef++++++[0A1B2C3D012A0B3C1D201", 4, 3, 246, 0, ARR(HM_B), ARR(HM_O), 0, 0, 0, 0, ARR(HM_S), ARR(HM_T), ARR(HM_L)},
    {"THE WORKSHOP", "0123]------abefabef++++++[012A]------abefab+++++[0A1B203A0C1D2B+++++++++++[012B0", 4, 3, 254, 3624, ARR(WS_B), ARR(WS_O), 0, 0, 0, 0, ARR(WS_S), ARR(WS_T), ARR(WS_L)},
    {"THE SHORE", "0123A0B12C3D0123", 1, 0, 0, 0, 0, 0, ARR(SH_O), 0, 0, 0, 0, ARR(SH_S), ARR(SH_T), ARR(SH_L)},
    {"THE LISTENING STONES", "012A3B0C1D203+++[1A]---02B1C0A3D2012", 2, 1, 0, 0, ARR(LS_B), ARR(LS_O), 0, 0, 0, 0, ARR(LS_S), ARR(LS_T), ARR(LS_L)},
    {"THE HELD BREATH", "012A3B0C1D20+++[1+++[A2]------0B13A2D0C1B20", 3, 2, 0, 0, ARR(HB_B), ARR(HB_O), 0, 0, 0, 0, ARR(HB_S), ARR(HB_T), ARR(HB_L)},
    {"WOOF'S HOLE", "++012]--0B3A1C02", 0, 0, 0, 0, ARR(CV_B), ARR(CV_O), 0, 0, 0, 0, ARR(CV_S), ARR(CV_T), ARR(CV_L)},
    {"THE DEEP HALL", "+++++1]-------------------abefabefab+++++++++++++++++++[1", 4, 3, 246, 0, ARR(HL_B), 0, 0, 0, 0, 0, 0, ARR(HL_S), ARR(HL_T), ARR(HL_L)}};
#define CAVE 14
#define ROOM (&ROOMS[place - 3])

static struct { uint8_t s, flip; int16_t y; } pc_[48];
static int npc;
static void room_ground(const char *s)
{
    int base = 226;
    npc = 0;
    for (; *s && npc < 48; s++) {
        static const char F[] = "0123ABCD", W[] = "abef";
        int k, id = -1, fl = 0, y = base;
        if (*s == '+') { base -= 24; continue; }
        if (*s == '-') { base += 24; continue; }
        for (k = 0; k < 8; k++) if (*s == F[k]) { id = k & 3; fl = k > 3; }
        for (k = 0; k < 4; k++) if (*s == W[k]) { id = 6 + (k & 1); fl = k > 1; }
        if (*s == 'u') { id = 4; base -= 36; y = base; } else if (*s == 'd') { id = 4; fl = 1; base += 36; }
        else if (*s == 'y') { id = 8; base -= 36; y = base; } else if (*s == 'h') { id = 8; fl = 1; base += 36; }
        else if (*s == '[') id = 5; else if (*s == ']') { id = 5; fl = 1; } else if (*s == '(') id = 9; else if (*s == ')') { id = 9; fl = 1; }
        pc_[npc].s = (uint8_t)(id < 0 ? 255 : id); pc_[npc].flip = (uint8_t)fl; pc_[npc].y = (int16_t)y; npc++;
    }
}
static float room_at(float x)            /* the ground there; 600: none */
{
    int i = (int)x / KIT_W, c = ((int)x % KIT_W) >> 1;
    if (i < 0 || i >= npc || pc_[i].s == 255) return 600.0f;
    return (float)(pc_[i].y + KIT_WALK[pc_[i].s][pc_[i].flip ? KIT_W / 2 - 1 - c : c]);
}
static void room_earth(float cx, float cy)
{
    int i = cx > 80.0f ? (int)(cx - 80.0f) / KIT_W : 0, n = i + 5, keep = uw_y;
    for (; i < npc && i <= n; i++) {
        int id = pc_[i].s, cl = id == 5 || id == 9;
        float x = (float)(i * KIT_W), y = (float)(pc_[i].y - KIT_0);
        if (id == 255) continue;
        uw_y = !cl && id < 5 && (float)pc_[i].y < RIVER_Y && place != 15 ? 9999 : keep;         /* dry land is dry all the way down */
        if (cl) {                        /* and its foot, down in a deep bed */
            int j = i + (pc_[i].flip ? 1 : -1);
            float q = pc_[i].flip ? x + (float)KIT_W - 9.0f : x;
            if (j >= 0 && j < npc && pc_[j].s != 255) flat_fill(q - cx, q + 9.0f - cx, (float)pc_[j].y + 5.0f - cy, 2 << 5 | 2);
        }
        flat_fill(x - cx + (cl && !pc_[i].flip ? 8.0f : 0.0f), x + (float)KIT_W - cx - (cl && pc_[i].flip ? 8.0f : 0.0f), y + (float)KIT_H - 1.0f - cy, 2 << 5 | 2);
        stamp(S_KIT0 + id, x - (cl && !pc_[i].flip ? 8.0f : 0.0f) - cx, y - cy, L_PLAY, pc_[i].flip, 0);
    }
    uw_y = keep;
}
