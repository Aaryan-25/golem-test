// lantern/avatar/body.c: Matsya, standing in the room: a solid body
// (Who he is, and which scripts make him, stands in lantern/avatar/matsya.c.)
//
// As in the lobby of a game: a whole body, from the crown to the fin, with weight. He stands on the coil of his own tail. The
// middle (0, 0, 0) lies between his collar bones; his chest is under it, the floor FLOOR dots further down. m: 1 = the side that
// is at the right of the picture when he looks at you, 0 - 1 = the other one.

enum { FLOOR = 402 };
u64 him_yaw;                                               // how far he's turned (4096 = all round)
u64 him_head;                                              // how far his head is turned
u64 sway_;                                                 // his weight goes slowly from one side to the other
// flank: how wide is something that is "a" wide and "b" deep, seen from where he stands now?
u64 flank(u64 a, u64 b)
{
    u64 p = size_(frame[0]) * a * 16 >> 14; u64 q = size_(frame[2]) * b * 16 >> 14;
    flat_ = 256 * b / a + (256 - 256 * b / a) * size_(frame[2]) / 16384;
    return root_of(p * p + q * q);
}
// chest_at: one place of the trunk.
void chest_at(u64 x, u64 y, u64 z, u64 a, u64 b) { at_fine(x * 16, y * 16, z * 16, flank(a, b)); }

// coil: the tail: down from the hips, round on the floor, and up again with the fin.
void coil()
{
    u64 w = down(sine(swim_clock) * 40, 14); from_here(); flat_ = 256; tone = 240;
    chest_at(0, 128, 0, 50, 37); chest_at(0, 160, 0 - 2, 56, 44); at(0 - 4, 206, 0 - 10, 53);
    at(0 - 14, 258, 0 - 34, 50); at(0 - 4, 312, 0 - 72, 47);
    flat_ = 256; u64 r = 104; for (u64 i = 0; i < 12; i++) {
        u64 a = 3000 + i * 400; u64 wide = 45 - i * 2; r = 96 + i * 3;
        at_fine(down(cosine(a) * r, 10), (FLOOR - wide - 12 * (i < 2) * (2 - i)) * 16,
            0 - down(sine(a + 2048) * (r * 13 / 16), 10), wide * 16);
    }
    // its end stands up behind him, and moves
    u64 a = 3000 + 12 * 400; at_fine(down(cosine(a) * 136, 10), (FLOOR - 26) * 16, down(sine(a) * 104, 10), 19 * 16);
    u64 ex = 168 * 16 + w; at_fine(ex, (FLOOR - 62) * 16, 0 - 40 * 16, 15 * 16);
    at_fine(ex + 14 * 16 + w, (FLOOR - 112) * 16, 0 - 60 * 16, 11 * 16);
    pattern_from = 0; tube(SCALES);
    for (u64 i = 0; i < 7; i++) {                          // the fin
        u64 b = 2650 + i * 140 + w; u64 l = 66 + 22 * (3 - size_(i - 3)) / 2; tone = 250;
        from_here(); u64 fx = ex + 14 * 16 + w; u64 fy = (FLOOR - 112) * 16;
        at_fine(fx, fy, 0 - 60 * 16, 60);
        at_fine(fx + down(cosine(b) * l * 8, 14), fy + down(sine(b) * l * 8, 14), 0 - 62 * 16, 150);
        at_fine(fx + down(cosine(b) * l * 16, 14), fy + down(sine(b) * l * 16, 14), 0 - 70 * 16, 130);
        at_fine(fx + down(cosine(b) * l * 20, 14), fy + down(sine(b) * l * 20, 14), 0 - 72 * 16, 8);
        flat_ = 70; tube(FIN);
    }
    flat_ = 256;
}
// trunk: the chest, the belly, and the muscles on them.
void trunk()
{
    u64 br = down(sine(him_clock * 7 / 8) * 2, 14); tone = 168; from_here();
    chest_at(0, 0 - 4, 0 - 6, 40, 26); chest_at(0, 16, 0 - 4, 66, 36);
    chest_at(0, 44, 0, 67 + br, 41); chest_at(0, 76, 1, 55, 36); chest_at(0, 104, 1, 46, 31);
    chest_at(0, 134, 0, 50, 35); tube(SKIN); flat_ = 256;
    for (u64 i = 0; i < 2; i++) {
        u64 m = 1; if (i) m = 0 - 1;
        oval(m * 29, 30, 22, 31, 23, 20 + br, SKIN);        // the breast
        // from the neck to the shoulder
        from_here(); at(m * 8, 0 - 26, 0 - 6, 12); at(m * 34, 0 - 8, 0 - 8, 17); at(m * 62, 6, 0 - 6, 16); tube(SKIN);
        // the broad muscle at his side
        from_here(); at(m * 60, 34, 0 - 8, 15); at(m * 58, 62, 0 - 6, 14); at(m * 46, 92, 0, 9); tube(SKIN);
        for (u64 k = 0; k < 3; k++) oval(m * 11, 66 + k * 19, 27 - k * 2, 11, 9, 9, SKIN);
    }
    from_here(); at(0, 0 - 46, 0 - 2, 19); at(0, 0 - 20, 0 - 4, 20); at(0, 0, 0 - 4, 26); tube(SKIN);     // the neck
}
// gear: what he wears: chains, straps, the belt and the cloth, all of it used.
void gear()
{
    u64 s = down(sine(him_clock / 2) * 60, 14);
    for (u64 i = 0; i < 2; i++) {                          // two chains, one longer
        from_here(); tone = 255;
        for (u64 k = 0; k < 7; k++) {
            u64 x = (k - 3) * (13 + i * 4); u64 y = 8 + i * 12 + 24 - (k - 3) * (k - 3) * 3;
            at(x, y, 47 + i - size_(x) * size_(k - 3) / 7, 5 - i);
        }
        lift = 60; tube(GOLD); lift = 0;
    }
    lift = 90; oval(0, 54, 44, 9, 11, 6, SKIN); tone = 1; lift = 140; oval(0, 54, 48, 4, 5, 3, LINE); lift = 0; tone = 255;
    // a strap across the chest, with studs
    tone = 120; from_here(); at(0 - 56, 0 - 8, 16, 6); at(0 - 36, 20, 44, 7); at(0 - 14, 46, 46, 7);
    at(14, 76, 41, 7); at(42, 112, 26, 7); lift = 110; flat_ = 90; tube(CLOTH); flat_ = 256;
    tone = 255; for (u64 k = 0; k < 4; k++) oval(0 - 36 + k * 22, 20 + k * 27, 50 - k * 3, 3, 3, 3, SKIN);
    lift = 0;
    // the belt, its buckle, and three pieces of cloth over the hips
    from_here();
    for (u64 k = 0; k < 9; k++) {
        u64 a = k * 256;
        at_fine(down(cosine(a) * 51 * 16, 14), (128 + size_(k - 4)) * 16, down(sine(a) * 38 * 16, 14), 9 * 16);
    }
    tube(GOLD); oval(0, 130, 38, 17, 16, 10, SKIN); tone = 1; lift = 50;
    oval(0, 130, 44, 9, 9, 5, LINE); tone = 255; oval(0, 130, 46, 5, 5, 5, SKIN); lift = 0;
    for (u64 i = 0; i < 3; i++) {
        u64 x = (i - 1) * 35; u64 l = 74 + (i == 1) * 46; u64 z = 38 - size_(i - 1) * 14;
        tone = 245; from_here(); at_fine(x * 16, 138 * 16, z * 16, 15 * 16);
        at_fine(x * 17 + s / 1 * 0 + down(s, 1), (138 + l / 2) * 16, (z + 12) * 16, 17 * 16);
        at_fine(x * 18 + s, (138 + l) * 16, (z + 8) * 16, 12 * 16);
        at_fine(x * 18 + s, (146 + l) * 16, (z + 8) * 16, 2 * 16); flat_ = 90; tube(CLOTH);
        flat_ = 256;
    }
}
// solid_arm: shoulder, elbow, hand (dots), with the muscles. big: how strong, of 16. The bracer covers the lower half.
void solid_arm(u64 *p, u64 big)
{
    u64 x = p[0]; u64 y = p[1]; u64 z = p[2]; u64 ex = p[3]; u64 ey = p[4]; u64 ez = p[5];
    u64 hx = p[6]; u64 hy = p[7]; u64 hz = p[8]; tone = 168;
    oval(x, y + 2, z, 24 * big / 16, 25 * big / 16, 24 * big / 16, SKIN); from_here(); at_fine(x * 16, y * 16, z * 16, 20 * big);
    at_fine(x * 8 + ex * 8, y * 8 + ey * 8, z * 8 + ez * 8 + 40, 22 * big);
    at_fine(ex * 16, ey * 16, ez * 16, 14 * big); tube(SKIN);
    oval(ex, ey, ez, 15 * big / 16, 15 * big / 16, 15 * big / 16, SKIN);
    from_here(); at_fine(ex * 16, ey * 16, ez * 16, 15 * big);
    at_fine(ex * 11 + hx * 5, ey * 11 + hy * 5, ez * 11 + hz * 5, 18 * big);
    at_fine(hx * 16, hy * 16, hz * 16, 9 * big); tube(SKIN);
    // the bracer, and the band on the upper arm
    tone = 255; from_here(); at_fine(ex * 9 + hx * 7, ey * 9 + hy * 7, ez * 9 + hz * 7, 19 * big);
    at_fine(ex * 5 + hx * 11, ey * 5 + hy * 11, ez * 5 + hz * 11, 17 * big);
    at_fine(ex * 2 + hx * 14, ey * 2 + hy * 14, ez * 2 + hz * 14, 14 * big); tube(GOLD);
    from_here(); at_fine(x * 8 + ex * 8, y * 8 + ey * 8, z * 8 + ez * 8 + 40, 24 * big);
    at_fine(x * 6 + ex * 10, y * 6 + ey * 10, z * 6 + ez * 10 + 30, 23 * big); tube(GOLD);
}
// grip: a closed hand. (dx, dy): which way the thing in it goes, so the fingers lie across.
void grip(u64 x, u64 y, u64 z, u64 big)
{
    tone = 176; oval(x, y, z, 13 * big / 16, 14 * big / 16, 12 * big / 16, SKIN);
    for (u64 i = 0; i < 4; i++) {
        from_here(); at(x - 11 * big / 16, y - 10 + i * 6, z + 8, 4);
        at(x, y - 11 + i * 6, z + 15, 4); at(x + 10 * big / 16, y - 9 + i * 6, z + 8, 4);
        tube(SKIN);
    }
    from_here(); at(x + 9, y - 12, z + 6, 5); at(x + 2, y - 16, z + 13, 5); at(x - 6, y - 14, z + 15, 4); tube(SKIN);
}
// shoulder_plate: three plates of scales over the shoulder.
void shoulder_plate(u64 m)
{
    for (u64 k = 0; k < 3; k++) {
        tone = 250;
        oval(m * (70 + k * 8), 2 + k * 14, 0 - 4, 32 - k * 2, 19, 31 - k * 2, k == 0 && 0); tone = 1;
        lift = 0;
    }
    tone = 255; oval(m * 72, 0 - 6, 6, 20, 13, 26, SCALES); from_here(); at(m * 60, 0 - 18, 0, 8);
    at(m * 80, 0 - 32, 0 - 4, 7); at(m * 104, 0 - 40, 0 - 8, 1); tube(SKIN);
}
// solid_mace: the gada. It stands on its head beside him, and he leans his hand on it.
void solid_mace(u64 x, u64 y, u64 z, u64 fx, u64 fz)
{
    u64 fy = FLOOR; tone = 235; from_here(); at(x, y - 34, z, 5); at(x, y - 6, z, 5);
    at((x + fx) / 1 - fx + 0, y + 40, (z + fz) / 1 - fz, 6); at(fx, fy - 84, fz, 7); tube(GOLD);
    tone = 255; oval(x, y - 38, z, 10, 10, 10, SKIN);
    oval(fx, fy - 44, fz, 45, 42, 45, SKIN); for (u64 i = 0; i < 8; i++) {     // its ribs
        u64 a = i * 512 + 200; from_here();
        for (u64 k = 0; k < 5; k++) {
            u64 b = 1024 + 380 * k + 260; u64 r = down(cosine(b - 2048) * 46, 14);
            u64 h = down(sine(b - 2048) * 43, 14);
            at(fx + down(cosine(a) * r, 14), fy - 44 - h * 1, fz + down(sine(a) * r, 14), 5);
        }
        tube(SKIN);
    }
    from_here(); at(fx, fy - 92, fz, 12); at(fx, fy - 82, fz, 24); at(fx, fy - 76, fz, 14); tube(GOLD);
}
// on_face: a line on his face goes through here. How near the skin is at that place is worked out: it's an egg. (x, y: 8 for a
// dot.)
void on_face(u64 x, u64 y, u64 w)
{
    u64 a = part(x * 256, 29 * 8); u64 b = part((y + 6 * 8) * 256, 40 * 8); u64 r = 65536 - a * a - b * b; if (r >> 63) r = 0;
    u64 z = 2 * 16 + root_of(r) * 30 / 16;                 // the skull; and lower down the jaw, if that stands out further
    a = part(x * 256, 20 * 8); b = part((y - 20 * 8) * 256, 17 * 8); r = 65536 - a * a - b * b; if (r >> 63) r = 0;
    u64 jaw = 8 * 16 + root_of(r) * 19 / 16; if (r && jaw > z) z = jaw;
    at_fine(x * 2, y * 2, z, w);
}
// solid_head: skull, jaw, face, ears, crown. He's stern: a heavy brow, and eyes in its shadow. On so few dots a face must be
// clear, so its lines are drawn, and only the big shapes are solid.
void solid_head()
{
    tone = 200; oval(0, 0 - 6, 2, 29, 40, 30, SKIN); oval(0, 20, 8, 20, 17, 19, SKIN); u64 look = part(am[LOOK_X], 3);
    u64 s = part(am[SMILE], 9); u64 o = 0; if (!(am[MOUTH] >> 63)) o = am[MOUTH] / 4;
    for (u64 i = 0; i < 2; i++) {
        u64 m = 1; if (i) m = 0 - 1;
        tone = 190; oval(m * 30, 0, 0 - 2, 5, 10, 7, SKIN); tone = 255;
        oval(m * 33, 18, 0, 7, 8, 7, SKIN); tone = 1; lift = 60; oval(m * 33, 18, 4, 3, 4, 3, LINE);
        // the hollow of the eye, the white, the iris, and the lid with its dark line, drawn out to the side
        lift = 60; tone = 60; from_here(); on_face(m * 28, 0 - 14, 20); on_face(m * 90, 0 - 40, 62);
        on_face(m * 190, 0 - 48, 20); tube(LINE);
        u64 open_ = am[LIDS]; if (open_ >> 63) open_ = 0; if (open_ > 256) open_ = 256;
        if (open_ > 50) {
            lift = 84; tone = 255; from_here(); on_face(m * 34, 6, 14);
            on_face(m * 70, 0 - 8, 30 + open_ / 6); on_face(m * 118, 0 - 14, 24 + open_ / 7);
            on_face(m * 172, 0 - 34, 8); tube(LINE);
            if (am[GLOW] < 100) {
                lift = 108; tone = 1; from_here(); on_face(m * 96 + look, 0 - 34, 40);
                on_face(m * 96 + look, 12, 40); tube(LINE);
            }
        }
        lift = 132; tone = 1; u64 lid = 40 * open_ / 256; from_here(); on_face(m * 26, 12, 12);
        on_face(m * 70, 0 - 10 - lid, 20); on_face(m * 120, 0 - 18 - lid, 24);
        on_face(m * 206, 0 - 60, 8); tube(LINE);
        from_here(); on_face(m * 50, 20, 8); on_face(m * 110, 14, 10); on_face(m * 170, 0 - 16, 8); tube(LINE);
        // the brow: heavy, its inner end low
        u64 b = am[BROW]; u64 g = am[CROSS]; from_here();
        on_face(m * 22, 0 - 56 - b / 1 + part(g, 2), 26); on_face(m * 90, 0 - 100 - b, 38);
        on_face(m * 160, 0 - 116 - b, 28); on_face(m * 214, 0 - 84 - b, 8); tube(LINE);
        // the hollow under the cheek bone
        lift = 50; tone = 95; from_here(); on_face(m * 200, 70, 8); on_face(m * 150, 118, 22);
        on_face(m * 104, 160, 8); tube(LINE);
    }
    // the nose: its ridge catches the light, its other side lies in the shadow
    lift = 0; tone = 215; from_here(); at_fine(0, 0 - 7 * 16, 31 * 16, 50);
    at_fine(0, 6 * 16, 35 * 16, 62); at_fine(0, 13 * 16, 38 * 16, 84);
    at_fine(0, 17 * 16, 34 * 16, 50); tube(SKIN);
    lift = 90; tone = 1; from_here(); on_face(24, 0 - 40, 10); on_face(34, 40, 12); on_face(52, 100, 14); tube(LINE);
    from_here(); on_face(0 - 48, 118, 12); on_face(0, 136, 16); on_face(48, 118, 12); lift = 190; tube(LINE); lift = 80;
    // the mouth, and the shadow under the lip
    from_here(); on_face(0 - 100, 184 - s, 10); on_face(0 - 40, 178 + part(s, 3), 20);
    on_face(0, 184 + o / 2 + part(s, 3), 16 + o / 2); on_face(40, 178 + part(s, 3), 20);
    on_face(100, 184 - s, 10); tube(LINE);
    tone = 110; from_here(); on_face(0 - 50, 222 + o, 8); on_face(0, 228 + o, 18); on_face(50, 222 + o, 8); tube(LINE);
    // the tilak
    tone = 255; from_here(); on_face(0 - 40, 0 - 220, 22); on_face(0 - 34, 0 - 120, 20);
    on_face(0, 0 - 66, 22); on_face(34, 0 - 120, 20); on_face(40, 0 - 220, 22); tube(LINE);
    tone = 1; from_here(); on_face(0, 0 - 220, 16); on_face(0, 0 - 100, 14); tube(LINE); lift = 0;
    // the crown: a band, three storeys, the leaf in front, and the wings at its sides
    tone = 255; from_here(); at(0, 0 - 23, 0, 33); at(0, 0 - 34, 0, 35); tube(GOLD); from_here();
    at(0, 0 - 34, 0, 30); at(0, 0 - 48, 0 - 1, 31); at(0, 0 - 62, 0 - 2, 27);
    at(0, 0 - 78, 0 - 3, 20); at(0, 0 - 92, 0 - 3, 12); at(0, 0 - 100, 0 - 3, 6); tube(GOLD);
    oval(0, 0 - 105, 0 - 3, 7, 7, 7, SKIN); from_here(); at(0, 0 - 26, 32, 9); at(0, 0 - 42, 34, 12);
    at(0, 0 - 58, 28, 8); at(0, 0 - 72, 22, 1); flat_ = 120; tube(SKIN); flat_ = 256; tone = 1;
    lift = 40; oval(0, 0 - 43, 40, 6, 7, 4, LINE); tone = 255; oval(0, 0 - 43, 42, 4, 5, 4, SKIN);
    lift = 0;
    for (u64 i = 0; i < 2; i++) {
        u64 m = 1;
        if (i) m = 0 - 1;
        from_here(); at(m * 31, 0 - 26, 0, 8); at(m * 42, 0 - 42, 0 - 6, 10);
        at(m * 50, 0 - 60, 0 - 12, 6); at(m * 50, 0 - 78, 0 - 16, 1); flat_ = 130; tube(FIN);
        flat_ = 256;
    }
}
// solid_hair: long, behind him.
void solid_hair()
{
    tone = 255; for (u64 i = 0; i < 7; i++) {
        u64 x = (i - 3) * 13; u64 s = down(sine(him_clock * 3 / 5 + i * 700) * 90, 14); from_here();
        at(x * 2 / 1 / 1 - x, 0 - 60, 0 - 22, 10); at(x + part(x, 2), 0 - 24, 0 - 30, 12);
        at_fine(x * 32 + s, 24 * 16, 0 - 42 * 16, 11 * 16);
        at_fine(x * 36 + s * 2, 74 * 16, 0 - 44 * 16, 7 * 16);
        at_fine(x * 40 + s * 2, 100 * 16, 0 - 40 * 16, 16); tube(HAIR);
    }
}
u64 arm_1[9]; u64 arm_2[9]; u64 arm_3[9]; u64 arm_4[9];
// arm_to: shoulder, elbow and hand of one arm.
void arm_to(u64 *p, u64 x, u64 y, u64 z, u64 ex, u64 ey, u64 ez, u64 hx, u64 hy, u64 hz)
{
    p[0] = x; p[1] = y; p[2] = z; p[3] = ex; p[4] = ey; p[5] = ez; p[6] = hx; p[7] = hy; p[8] = hz;
}
// solid_him: all of him. (x, y): where the floor is under him, in dots on the sheet. size: 256 = usual.
void solid_him(u64 x, u64 y, u64 size)
{
    solid_clean(); u64 top = y * 16 - down(FLOOR * 16 * size, 8); sway_ = down(sine(him_clock * 3 / 8) * 40, 14);
    frame_set(x * 16, top, 0, size); frame_turn(1, him_yaw); coil();
    // the upper body turns a bit further, breathes, and shifts its weight
    frame_set(x * 16 + sway_, top + down(sine(him_clock * 7 / 8) * 14, 14), 0, size);
    frame_turn(1, him_yaw + down(sine(him_clock / 3) * 60, 14)); frame_turn(2, part(sway_, 2));
    arm_to(arm_1, 0 - 60, 22, 0 - 24, 0 - 118, 44, 0 - 46, 0 - 134, 0 - 24, 0 - 14);
    arm_to(arm_2, 60, 22, 0 - 24, 116, 40, 0 - 46, 130, 0 - 40, 0 - 14);
    arm_to(arm_3, 0 - 74, 16, 0, 0 - 116, 78, 0 - 4, 0 - 112, 134, 52); arm_to(arm_4, 74, 16, 0, 122, 82, 0 - 14, 70, 124, 34);
    solid_hair(); trunk(); gear(); solid_arm(arm_1, 14); solid_arm(arm_2, 14); solid_arm(arm_3, 17);
    solid_arm(arm_4, 17); shoulder_plate(1); shoulder_plate(0 - 1);
    grip(0 - 134, 0 - 34, 0 - 12, 14); grip(130, 0 - 50, 0 - 12, 14);
    solid_mace(0 - 112, 144, 56, 0 - 128, 74); grip(0 - 112, 144, 54, 17); grip(66, 128, 38, 16);
    // the conch and the wheel, over the two hands behind
    tone = 255; from_here(); at(0 - 134, 0 - 112, 0 - 12, 2); at(0 - 134, 0 - 98, 0 - 12, 9);
    at(0 - 134, 0 - 76, 0 - 12, 19); at(0 - 135, 0 - 58, 0 - 12, 14);
    at(0 - 136, 0 - 40, 0 - 12, 4); tube(GOLD);
    for (u64 i = 0; i < 12; i++) {
        u64 a = spin_clock + i * 341; from_here();
        for (u64 k = 0; k < 3; k++) {
            u64 b = a + k * 180;
            at_fine(130 * 16 + down(cosine(b) * 34 * 16, 14), 0 - 100 * 16 + down(sine(b) * 34 * 16, 14), 0 - 12 * 16, 80);
        }
        tone = 255; tube(SKIN);
        from_here();
        at_fine(130 * 16 + down(cosine(a) * 36 * 16, 14), 0 - 100 * 16 + down(sine(a) * 36 * 16, 14), 0 - 12 * 16, 80);
        at_fine(130 * 16 + down(cosine(a + 130) * 50 * 16, 14), 0 - 100 * 16 + down(sine(a + 130) * 50 * 16, 14), 0 - 12 * 16, 8);
        tube(SKIN);
        if (i % 2) {
            from_here(); at(130, 0 - 100, 0 - 12, 3);
            at_fine(130 * 16 + down(cosine(a) * 32 * 16, 14), 0 - 100 * 16 + down(sine(a) * 32 * 16, 14), 0 - 12 * 16, 40);
            tube(SKIN);
        }
    }
    oval(130, 0 - 100, 0 - 10, 9, 9, 7, SKIN);
    // the head is turned by itself: it looks at you, or where the lantern goes. (And a little bigger: a face has to be read.)
    see(0, 0 - 66 * 16, 5 * 16); u64 hx = seen_x; u64 hy = seen_y; u64 hz = seen_z; frame_set(hx, hy, hz, size * 5 / 4);
    frame_turn(1, him_head + down(sine(him_clock / 4) * 70, 14)); frame_turn(0, 0 - 30); solid_head(); solid_edges();
}
