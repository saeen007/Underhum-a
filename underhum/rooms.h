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
    {O_LEVER, 2330, 0, 1, 0, 0, 2}, {O_DOOR, 2700, 166, 96, 0, 2, 0}, {O_CARVE, 2240, 0, 0, 0, 0, 0}};
static const box_t RB_B2[] = {{352, 226, 126, 6, B_DECK}, {700, 154, 48, 120, B_STONE}, {2036, 186, 54, 6, B_DECK}, {2676, -26, 48, 96, B_STONE}};
static const int16_t RB_S[] = {60, 1000, 1700, 2170};
static const tip_t RB_T[] = {
    {0, 1, "THE WEIR HAS A GATE", "DOWN IN THE DARK", "A LEVER ON THE RIVERBED", "BACK UNDER THE PIER"}, {960, 0, "IT SEES WHAT STANDS", "IT CAN'T SEE INTO LEAVES", "DUCK IN THE BIG LEAVES", "GO WHEN IT TURNS AWAY"},
    {1660, 0, "THE BANK IS TOO HIGH", "WHAT FLOATS?", "PUSH THE CRATE IN, SWIM IT", "OVER, CLIMB THE DECK"}, {2120, 2, "THE STONE HAS A LEVER", "LOOK AROUND", "PULL THE LEVER", "ON THE HIGH BANK"}};
static const look_t RB_L[] = {{340, 960, 48}, {960, 1720, 44}, {1720, 2140, 41}, {2560, 2760, 50}};

/* ---- the Old Mill: plates, crates, lifts; two weights for one door; and somebody tall on the ground floor */
static const box_t MI_B[] = {{644, 168, 70, 6, B_DECK}, {800, 106, 48, 120, B_STONE}, {1160, 138, 142, 6, B_DECK}, {1436, -38, 48, 168, B_STONE}, {1744, 70, 240, 24, B_STONE}, {2176, -38, 48, 168, B_STONE}, {3264, -38, 48, 168, B_STONE}};
static const odef_t MI_O[] = {
    {O_PLATE, 470, 0, 0, 0, 0, 1}, {O_CRATE, 590, 0, 0, 0, 0, 0}, {O_LIFT, 762, 224, 104, 58, 1, 0},
    {O_PLATE, 960, 0, 0, 0, 0, 2}, {O_PLATE, 1366, 0, 0, 0, 0, 4}, {O_CRATE, 1070, 0, 0, 0, 0, 0}, {O_CRATE, 1236, 138, 0, 0, 0, 0}, {O_DOOR, 1460, 226, 96, 0, 6, 0}, {O_CARVE, 1184, 138, 1, 0, 0, 0},
    {O_LEVER, 1612, 0, 0, 0, 0, 8}, {O_LIFT, 1712, 224, 70, 58, 8, 0}, {O_CRATE, 1880, 70, 0, 0, 0, 0}, {O_PLATE, 2090, 0, 0, 0, 0, 16}, {O_DOOR, 2200, 226, 96, 0, 16, 0},
    {O_TALL, 1640, 226, 2056, 36, 0, 0}, {O_HIDE, 1636, 0, 74, 0, 0, 0}, {O_HIDE, 1850, 0, 74, 0, 0, 0}, {O_HIDE, 2020, 0, 74, 0, 0, 0},
    /* the heavy guest: two plates, one crate. The other weight has legs */
    {O_CRATE, 2430, 0, 0, 0, 0, 0}, {O_PLATE, 2600, 0, 0, 0, 0, 32}, {O_TREE, 2950, 0, 0, 0, 0, 0}, {O_PLATE, 2950, 0, 0, 0, 0, 64}, {O_TALL, 2790, 226, 3110, 36, 0, 0}, {O_HIDE, 2770, 0, 74, 0, 0, 0}, {O_HIDE, 3070, 0, 74, 0, 0, 0}, {O_DOOR, 3288, 226, 96, 0, 96, 0}};
static const int16_t MI_S[] = {60, 880, 1510, 2260, 3380};
static const tip_t MI_T[] = {
    {0, 1, "THE LIFT GOES UP", "ONLY WITH WEIGHT ON THE PLATE", "CRATE ON THE PLATE, THEN UP", "BY THE DECK TO THE LIFT"}, {850, 6, "TWO PLATES, ONE DOOR", "ONE CRATE IS ABOVE YOU", "STAND ON THE LOW CRATE, CLIMB,", "PUSH THE OTHER ONE DOWN"},
    {1480, 16, "THE LEVER MOVES THE LIFT", "WHAT IS UP THERE?", "RIDE UP, PUSH THE CRATE OFF,", "THEN ON TO THE PLATE"}, {2210, 0, "TWO PLATES, ONE CRATE", "WHO ELSE IS HEAVY?", "HUM IN THE TREE WHEN IT IS", "FAR WEST. HIDE EAST OF IT"}, {3300, 0, "THE ROAD GOES ON", "EAST", "WALK ON", "EAST"}};
static const look_t MI_L[] = {{420, 860, 44}, {860, 1440, 42}, {1480, 2240, 40}, {2380, 3330, 40}};

/* ---- the Hollow: a tree that keeps a sound; flowers that each know one note; a stone that sings */
static const box_t HO_B[] = {{1876, -38, 48, 168, B_STONE}};
static const odef_t HO_O[] = {
    {O_TREE, 440, 0, 0, 0, 0, 0}, {O_TALL, 560, 226, 1080, 40, 0, 0}, {O_HIDE, 660, 0, 74, 0, 0, 0}, {O_HIDE, 980, 0, 74, 0, 0, 0},
    {O_ECHO, 1740, 0, 1, 0, 0, 1}, {O_DOOR, 1900, 226, 96, 0, 1, 0}, {O_CARVE, 1640, 0, 4, 0, 0, 0},
    {O_TREE, 1990, 0, 0, 0, 0, 0}, {O_CRATE, 2120, 0, 0, 0, 0, 0}, {O_TALL, 2190, 226, 2540, 42, 0, 0}, {O_HIDE, 2062, 0, 74, 0, 0, 0}, {O_HIDE, 2260, 0, 74, 0, 0, 0}, {O_HIDE, 2440, 0, 74, 0, 0, 0},
    /* two notes at once: a crate as wide as a flower, and he has one voice */
    {O_CRATE, 2990, 0, 0, 0, 0, 0}, {O_TREE, 3206, 0, 0, 0, 0, 0}};
static const poddef_t HO_P[] = {{1298, 228, 0, 40}, {1386, 220, 3, 40}, {1474, 226, 2, 40}, {3379, 131, 1, 2}, {3438, 131, 4, 2}};
static const int16_t HO_S[] = {60, 1190, 1600, 1950, 2640, 3510, 3816};
static const tip_t HO_T[] = {
    {0, 0, "IT COMES TO A SOUND", "WHAT ELSE CAN MAKE ONE?", "HUM INTO THE HOLLOW TREE,", "THEN HIDE AND LET IT PASS"}, {1120, 0, "EACH FLOWER KNOWS ONE NOTE", "ITS LIGHT SHOWS HOW HIGH", "HUM D, THEN A, THEN G", "JUMP BETWEEN THEM"},
    {1560, 1, "THE STONE SINGS", "SING IT BACK", "HUM A, G, F, D", "ONE AFTER THE OTHER"}, {1920, 0, "THE CLIFF NEEDS A STEP", "AND SOMEBODY IS IN THE WAY", "TREE FIRST, THEN PUSH THE", "CRATE TO THE CLIFF"}, {2640, 0, "THE CRATE MUST CROSS", "TWO FLOWERS, ONE VOICE", "CRATE TO THE EDGE. C IN THE", "TREE, THEN HUM F AND PUSH"}, {3500, 0, "TOO HIGH", "AGAIN", "PUSH THE CRATE TO THE CLIFF", "AND CLIMB"}};
static const look_t HO_L[] = {{380, 1120, 42}, {1120, 1560, 41}, {1560, 1900, 56}, {1950, 2700, 41}, {3080, 3530, 50}, {3530, 3856, 42}};

/* ---- the Listening Stones: the mountain does what he does. A plate for one; two plates and a lift for one; a way past; a chord */
static const box_t LS_B[] = {{736, -38, 48, 168, B_STONE}, {1256, 106, 240, 120, B_STONE}, {1416, -158, 48, 168, B_STONE}, {1710, 162, 300, 6, B_DECK}, {2536, -38, 48, 168, B_STONE}, {3216, -38, 48, 168, B_STONE}};
static const odef_t LS_O[] = {
    {O_RING, 360, 0, 0, 0, 0, 0}, {O_PLATE, 540, 0, 0, 0, 0, 1}, {O_DOOR, 760, 226, 96, 0, 1, 0},
    {O_PLATE, 900, 0, 0, 0, 0, 2}, {O_RING, 1000, 0, 0, 0, 0, 0}, {O_PLATE, 1080, 0, 0, 0, 0, 4}, {O_LIFT, 1224, 224, 106, 58, 2, 0}, {O_DOOR, 1440, 106, 96, 0, 4, 0},
    {O_RING, 1630, 0, 0, 0, 0, 0}, {O_PLATE, 1800, 0, 0, 0, 0, 8}, {O_TALL, 1960, 226, 2120, 34, 0, 0}, {O_DOOR, 2560, 226, 96, 20, 8, 0},
    {O_RING, 2920, 0, 0, 0, 0, 0}, {O_TREE, 3000, 0, 0, 0, 0, 0}, {O_CHORD, 3090, 0, 11, 0, 0, 16}, {O_DOOR, 3240, 226, 96, 0, 16, 0}, {O_SPOOK, 3420, 0, 0, 0, 0, 0}};
static const int16_t LS_S[] = {60, 840, 1570, 2640, 3300};
static const tip_t LS_T[] = {
    {0, 0, "THE STONES LISTEN", "THEN THEY REPEAT IT, ONCE", "IN THE STONES: ABILITY KEY. STAND", "ON THE PLATE. THEN TO THE DOOR"}, {800, 0, "ONE ECHO, TWO JOBS", "EIGHT SECONDS", "SHOW IT: LEFT PLATE, WAIT, RIGHT", "PLATE. THEN QUICK, THE LIFT"},
    {1500, 0, "IT GOES TO A SOUND", "WHOSE?", "SHOW IT A HUM ON THE PLATE, THEN", "UP. IT PASSES UNDER YOU: RUN"}, {2580, 16, "THREE NOTES, ONE BREATH", "WHO ELSE CAN SING?", "SHOW IT F, HELD. QUICK: HUM D IN", "THE TREE, THEN A AT THE STONE"}, {3250, 0, "THE WAY IS OPEN", "GO EAST", "WALK ON", "EAST"}};
static const look_t LS_L[] = {{280, 800, 46}, {840, 1500, 41}, {1560, 2620, 40}, {2820, 3280, 46}, {3300, 3648, 46}};

/* ---- the Canopy: vines, flowers, a long song, and the first Voice */
static const odef_t CA_O[] = {{O_CARVE, 720, 0, 2, 0, 0, 0}, {O_ECHO, 1390, 0, 2, 0, 0, 1}, {O_LIFT, 1500, 224, 131, 56, 0x8001, 0}, {O_CARVE, 1700, 0, 3, 0, 0, 0}};
static const poddef_t CA_P[] = {{934, 168, 0, 40}, {1166, 206, 3, 60}};
static const vine_t CA_V[] = {{350, -96, 290, 120}, {472, -110, 290, 120}, {1046, -120, 270, 110}};
static const int16_t CA_S[] = {60, 700, 1330, 1620};
static const tip_t CA_T[] = {
    {0, 0, "ONE VINE IS NOT ENOUGH", "", "SWING HIGH ON THE FIRST,", "JUMP TO THE SECOND"}, {600, 0, "A FLOWER, A VINE, A FLOWER", "WHICH NOTES?", "HUM D. SWING. HUM A", "BEFORE YOU LET GO"}, {1250, 1, "A LONGER SONG", "LISTEN TO THE STONE", "HUM D, F, G, A, C", "THEN TAKE THE LIFT"}, {1540, 0, "A GREAT HORN, JAMMED", "", "HOLD THE KEY NEXT TO JUMP", "AT THE WEDGE"}};
static const look_t CA_L[] = {{180, 640, 37}, {780, 1290, 37}, {1290, 1560, 52}};

/* ---- the Sunken Court: water that lifts a crate, a stone whose song calls somebody, and one crate too few */
static const box_t CO_B[] = {{700, 154, 48, 168, B_STONE}, {1236, -38, 48, 168, B_STONE}, {1856, -38, 48, 168, B_STONE}, {2146, 166, 66, 6, B_DECK}, {2304, 106, 96, 24, B_STONE}, {2596, -38, 48, 168, B_STONE},
    {3072, 264, 60, 6, B_DECK}, {3288, 250, 48, 72, B_STONE}, {3648, 226, 192, 24, B_STONE}, {3976, -38, 48, 168, B_STONE}};
static const odef_t CO_O[] = {
    {O_WHEEL, 230, 0, 290, 230, 0, 0}, {O_CRATE, 520, 300, 0, 0, 0, 0}, {O_LEVER, 990, 320, 1, 0, 0, 1}, {O_DOOR, 1260, 226, 96, 0, 1, 0}, {O_CARVE, 860, 320, 6, 0, 0, 0},
    {O_TREE, 1344, 0, 0, 0, 0, 0}, {O_TALL, 1420, 226, 1800, 38, 0, 0}, {O_HIDE, 1460, 0, 74, 0, 0, 0}, {O_HIDE, 1740, 0, 74, 0, 0, 0}, {O_ECHO, 1630, 0, 3, 0, 0, 2}, {O_DOOR, 1880, 226, 96, 0, 2, 0},
    {O_PLATE, 2010, 0, 0, 0, 0, 4}, {O_CRATE, 2100, 0, 0, 0, 0, 0}, {O_LIFT, 2268, 224, 106, 58, 4, 0}, {O_CRATE, 2352, 106, 0, 0, 0, 0}, {O_PLATE, 2500, 0, 0, 0, 0, 8}, {O_DOOR, 2620, 226, 96, 0, 12, 0}, {O_CARVE, 2760, 0, 7, 0, 0, 0},
    /* high, then low: over the wall on the water, down on to the plate without it, and high again to leave */
    {O_WHEEL, 2930, 0, 334, 230, 0, 0}, {O_CRATE, 3200, 0, 0, 0, 0, 0}, {O_PLATE, 3430, 0, 0, 0, 0, 16}, {O_DOOR, 3672, 322, 72, 0, 16, 0}, {O_LEVER, 3780, 0, 1, 0, 0, 32}, {O_DOOR, 4000, 226, 96, 0, 32, 0}};
static const int16_t CO_S[] = {60, 1190, 1300, 1930, 2680, 2900, 4100};
static const tip_t CO_T[] = {
    {0, 1, "WATER LIFTS WHAT FLOATS", "THE WHEEL MOVES THE WATER", "RAISE IT, SWIM THE CRATE TO", "THE WALL. LEVER BEYOND, BELOW"}, {1280, 2, "ITS SONG CALLS THE TALL ONE", "KEEP IT BUSY ELSEWHERE", "HUM IN THE TREE, THEN SING", "D, A, F, C TO THE STONE"},
    {1900, 12, "TWO PLATES AGAIN", "ONE CRATE IS ON THE LEDGE", "CRATE ON THE LEFT PLATE, UP BY", "DECK AND LIFT, PUSH IT OFF"}, {2630, 32, "WATER CARRIES IT OVER,", "BUT NOT DOWN", "RAISE IT, CRATE OVER THE WALL,", "LOWER IT, CRATE ON THE PLATE"}, {3560, 32, "A LEVER, IN THE DRY", "THE WATER LETS YOU OUT", "PULL IT, THEN BACK TO THE", "WHEEL. SWIM TO THE FAR BANK"}, {4000, 0, "THE TEMPLE IS CLOSE", "", "WALK ON", "EAST"}};
static const look_t CO_L[] = {{160, 1160, 42}, {1290, 1880, 42}, {1920, 2640, 41}, {2880, 3900, 41}};

/* ---- the Held Breath: everything stops, except him. Past a Tall One; a lift caught half way; a weight caught in passing; and both his abilities */
static const box_t HB_B[] = {{1672, 106, 240, 120, B_STONE}, {2556, -38, 48, 168, B_STONE}, {3436, -38, 48, 168, B_STONE}};
static const odef_t HB_O[] = {
    {O_BELL, 430, 0, 0, 0, 0, 0}, {O_TALL, 600, 226, 860, 40, 0, 0},
    {O_BELL, 1300, 0, 0, 0, 0, 0}, {O_PLATE, 1300, 0, 0, 0, 0, 1}, {O_LIFT, 1640, 224, 106, 58, 1, 0},
    {O_BELL, 2140, 0, 0, 0, 0, 0}, {O_TALL, 2300, 226, 2460, 24, 0, 0}, {O_PLATE, 2380, 0, 0, 0, 0, 2}, {O_DOOR, 2580, 226, 96, 0, 2, 0},
    {O_RING, 2790, 0, 0, 0, 0, 0}, {O_PLATE, 2900, 0, 0, 0, 0, 4}, {O_BELL, 3150, 0, 0, 0, 0, 0}, {O_PLATE, 3150, 0, 0, 0, 0, 8}, {O_DOOR, 3460, 226, 96, 0, 12, 0}};
static const int16_t HB_S[] = {60, 1080, 1990, 2680, 3560};
static const tip_t HB_T[] = {
    {0, 0, "THE BELL STOPS EVERYTHING", "BUT NOT YOU", "RING IT WHEN SOMEBODY IS CLOSE,", "AND RUN PAST"}, {1080, 0, "THE LIFT IS TOO QUICK", "OR TOO HIGH", "RING WHEN THE LIFT IS HALF WAY.", "RUN, CLIMB ON, AND UP"},
    {1960, 0, "SOMEBODY OPENS THE DOOR", "NOW AND THEN", "RING WHILE IT STANDS ON", "THE PLATE. RUN THROUGH"}, {2620, 0, "TWO PLATES, FAR FROM THE DOOR", "YOU KNOW TWO THINGS NOW", "ECHO ON THE LEFT PLATE. YOU ON", "THE RIGHT ONE: RING, AND RUN"}, {3470, 0, "THE WAY IS OPEN", "GO EAST", "WALK ON", "EAST"}};
static const look_t HB_L[] = {{240, 1060, 41}, {1120, 1960, 41}, {2020, 2640, 41}, {2740, 3500, 40}};

/* ---- the Lake Below: a choir that answers him, a stair of singers, a way through the dark from breath to breath */
static const box_t LK_B[] = {{1560, 106, 624, 192, B_STONE}, {2816, -38, 48, 168, B_STONE}};
static const odef_t LK_O[] = {
    {O_CHOIR, 660, 158, 4, 700, 0, 1}, {O_VENT, 1770, 0, 0, 0, 0, 0}, {O_VENT, 2010, 0, 0, 0, 0, 0}, {O_LEVER, 1606, 0, 1, 0, 0, 2}, {O_DOOR, 1900, 370, 72, 0, 2, 0},
    {O_CHOIR, 2600, 118, 5, 0, 0, 4}, {O_DOOR, 2840, 226, 96, 0, 4, 0}};
static const int16_t LK_S[] = {60, 1200, 2470, 2900};
static const tip_t LK_T[] = {
    {0, 1, "THEY SING, THEN THEY WAIT", "FOR YOU", "SEE WHICH ONE LIGHTS UP.", "LEFT TO RIGHT: D F G A C"}, {940, 2, "DOWN IS THE ONLY WAY", "BUBBLES ARE AIR", "A LEVER AT THE TUNNEL'S", "MOUTH, LEFT, ON THE BED"},
    {1920, 0, "FOLLOW THE BUBBLES", "", "STOP AT THE TUBES TO", "BREATHE, THEN GO EAST"}, {2400, 4, "MORE SINGERS,", "AND LONGER SONGS", "STAND BY THEM, SING BACK", "UP TO FIVE NOTES"}};
static const look_t LK_L[] = {{420, 980, 42}, {1340, 1540, 42}, {1540, 2220, 56}, {2220, 2420, 46}, {2440, 2800, 50}};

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
    {1500, 4, "THE LIGHT GIVES AIR", "AND GOES ON", "PAST THE TUNNEL, TURN THE", "LAST SHELL UPWARDS"}, {2300, 8, "WATCH THE MIRROR", "SING WHAT IT SINGS", "SING THEIR SONG BACKWARDS:", "THE LAST NOTE FIRST"}, {2960, 48, "BOTH MUST WAKE TOGETHER", "ONE BEAM CAN DO IT", "WEST, UP, EAST ALONG THE TOP,", "DOWN, WEST, THEN UP"}};
static const look_t HM_L[] = {{160, 900, 42}, {960, 1190, 41}, {1190, 1930, 54}, {1930, 2280, 41}, {2420, 2900, 46}, {3240, 3860, 42}};

/* ---- the Workshop: what the first ones did, whose tools did the wedging, the third Voice, and then the water */
static const box_t WS_B[] = {{620, 106, 480, 192, B_STONE}, {1822, 264, 62, 6, B_DECK}, {2256, 272, 144, 24, B_STONE}, {2676, -14, 48, 168, B_STONE}};
static const odef_t WS_O[] = {{O_MURAL, 300, 0, 0, 0, 0, 0}, {O_VENT, 860, 0, 0, 0, 0, 0}, {O_BENCH, 1500, 0, 0, 0, 0, 0},
    /* the floating shell: the water says how high the light goes. Low, it opens the cage; high, the way to the Voice, if something heavy waits on the plate */
    {O_WHEEL, 1690, 0, 254, 314, 0, 0}, {O_SUN, 2080, -130, 0, 0, 0, 0}, {O_CRATE, 1960, 265, 0, 0, 0, 0}, {O_MIRROR, 1960, 205, 0, 0, 6, 0}, {O_BULB, 2230, 265, 0, 0, 0, 1}, {O_DOOR, 2268, 370, 86, 0, 1, 0}, {O_CRATE, 2338, 330, 0, 0, 0, 0},
    {O_PLATE, 2480, 0, 0, 0, 0, 2}, {O_BULB, 2620, 205, 0, 0, 0, 4}, {O_DOOR, 2700, 250, 96, 0, 6, 0}};
static const int16_t WS_S[] = {60, 1390, 1660, 2430, 2750, 3156};
static const tip_t WS_T[] = {{0, 0, "THE WAY IS UNDER THE STONE", "", "DIVE, BREATHE AT THE TUBES,", "COME UP ON THE FAR SIDE"}, {1250, 6, "THE SHELL FLOATS. TWO PLANTS,", "ONE LOW, ONE HIGH, ONE PLATE", "LOW WATER: LIGHT OPENS THE CAGE.", "HIGH: ITS CRATE TO THE PLATE"}, {2710, 0, "A THIRD HORN, JAMMED", "", "HOLD GRAB AT THE WEDGE.", "THEN LET THE WATER LIFT YOU"}};
static const look_t WS_L[] = {{140, 470, 52}, {480, 620, 44}, {620, 1120, 56}, {1300, 1620, 74}, {1640, 2690, 40}, {2690, 3116, 42}, {3116, 3560, 40}};

/* ---- the Shore: nothing to do here. Only to see */
static const odef_t SH_O[] = {{O_HIDE, 330, 0, 74, 0, 0, 0}};
static const int16_t SH_S[] = {60};
static const tip_t SH_T[] = {{0, 0, "IT IS VERY QUIET", "", "WALK ON", "EAST"}};
static const look_t SH_L[] = {{0, 2000, 64}};

#define ARR(a) a, sizeof a / sizeof a[0]
static const room_t ROOMS[11] = {
    {"THE REED BEDS", "012]----abefab++++[01B2A30]----efb++++++++[012Cd01", 1, 0, 246, 0, ARR(RB_B2), ARR(RB_O), 0, 0, 0, 0, ARR(RB_S), ARR(RB_T), ARR(RB_L)},
    {"THE OLD MILL", "0123AB01C2D310B2A3C0121D201B0A2C3D102", 1, 0, 0, 0, ARR(MI_B), ARR(MI_O), 0, 0, 0, 0, ARR(MI_S), ARR(MI_T), ARR(MI_L)},
    {"THE HOLLOW", "012A3B0C1D20]   [0B13A2D0C1++++[0121A0] [0B++++[0120", 2, 1, 0, 0, ARR(HO_B), ARR(HO_O), ARR(HO_P), 0, 0, ARR(HO_S), ARR(HO_T), ARR(HO_L)},
    {"THE CANOPY", "01]   +++[0]    ---[1]++++[0123A1", 2, 1, 0, 2050, 0, 0, ARR(CA_O), ARR(CA_P), ARR(CA_V), ARR(CA_S), ARR(CA_T), ARR(CA_L)},
    {"THE SUNKEN COURT", "012]----abefabef++++[0B13A2D0C10B2A3C01]----abefabef++++[0A12", 3, 2, 290, 0, ARR(CO_B), ARR(CO_O), 0, 0, 0, 0, ARR(CO_S), ARR(CO_T), ARR(CO_L)},
    {"THE LAKE BELOW", "012]----abefab++++++++[01A]----------abefabefab++++++[0B12D01", 4, 3, 246, 0, ARR(LK_B), ARR(LK_O), 0, 0, 0, 0, ARR(LK_S), ARR(LK_T), ARR(LK_L)},
    {"THE HALL OF MIRRORS", "0123AB0123]------abefabefabef++++++[0A1B2C3D012A0B3C1D201", 4, 3, 246, 0, ARR(HM_B), ARR(HM_O), 0, 0, 0, 0, ARR(HM_S), ARR(HM_T), ARR(HM_L)},
    {"THE WORKSHOP", "0123]------abefabef++++++[012A]------abefab+++++[0A1B20+++++++++++[012B0", 4, 3, 254, 2856, ARR(WS_B), ARR(WS_O), 0, 0, 0, 0, ARR(WS_S), ARR(WS_T), ARR(WS_L)},
    {"THE SHORE", "0123A0B12C3D0123", 1, 0, 0, 0, 0, 0, ARR(SH_O), 0, 0, 0, 0, ARR(SH_S), ARR(SH_T), ARR(SH_L)},
    {"THE LISTENING STONES", "012A3B0C1D20B3A1C02D13A0B2C1D3012A0B12", 2, 1, 0, 0, ARR(LS_B), ARR(LS_O), 0, 0, 0, 0, ARR(LS_S), ARR(LS_T), ARR(LS_L)},
    {"THE HELD BREATH", "012A3B0C1D20B3A1C02D13A0B2C1D3012A0B1230", 3, 2, 0, 0, ARR(HB_B), ARR(HB_O), 0, 0, 0, 0, ARR(HB_S), ARR(HB_T), ARR(HB_L)}};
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
        uw_y = !cl && id < 5 && (float)pc_[i].y < RIVER_Y ? 9999 : keep;         /* dry land is dry all the way down */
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
