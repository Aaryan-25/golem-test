// lantern/look/light.c: the light of the lantern
// (It goes on in lantern/look/shadow.c.)
//
// The light of the lantern, and every shadow it throws
//
// Think of a dark wall. The words stand a little out of it, and the lantern (the diamond) hangs in front of it, beside the word
// you're on. The lantern is the only light there is. So:
//   - near the lantern the wall is lit, and further away it falls into the dark
//   - every word throws a shadow on the wall, away from the lantern. The further the word is from the lantern, the longer its shadow
//   - when the lantern moves to another word, all shadows swing
//   - a word you aren't on is itself a dark shape. Only its edge on the lantern's side catches light
//
// HOW A SHADOW IS MADE. From the lantern, a line goes through each dot at the back of a letter, and a bit further: that bit of
// the line is dark. ("The back" is the side away from the lantern. The dots in front of it would only make the same line darker.)
//
// HOW LIGHT IS MADE from only black and only white: every dot of the wall has a number of its own, from 0 to 254. It's white when
// there is more light than its number. The numbers are in a table of 64 by 64, laid out so that the white dots never clump: it
// looks like fine sand lying evenly ("blue noise").
//
// THE FLOOR. Below the line floor_line the wall ends, and flat sand comes towards you. (The idea is from bitlight, by berkboz:
// things on a floor, one lamp, only black and white dots. The code is our own.) A line of dots further down is nearer to you. So
// the light there comes from the lantern through the air, not along the wall; a shadow that comes down the wall bends at the line
// and lies down on the floor; and the wind has left ripples in the sand, wider apart the nearer they are.
//
// WHAT IT COSTS. The wall is kept, and only made anew while the lantern moves; and then not all lines at once, but as many as
// there's time for, spread over the whole height. While all is quiet a few lines are made anew in each picture, because the light
// flickers a little.

u64 grain_table[512] = {
    0xf8c2b56235729b11, 0x9217ee9a71f2ab5b, 0xadc334430aee51c0, 0xed400823a2bd60f0, 0x73971f7da0e62132, 0xde893315ef7ba504,
        0x6181f198d057edba, 0x5bb646c8186ad20e,
    0x1c85da9522cee13f, 0xe769a6311fb79234, 0x2713f9a5d019743a, 0x9acb68f5d40d819c, 0xd635f843db566fbc, 0x4373d59d4bdfb75b,
        0xea15aa4618783763, 0xf6d86535fba677b2,
    0xa46d0a56fe7d0387, 0x245be0c85263de46, 0xcb697d55ba618ad4, 0x17a957914a7232e4, 0x16bd650fae93d482, 0xfa04adc43b6c2b85,
        0x90c86f2bb38cca12, 0xa31f0a83dc2a404d,
    0xe7cc2eae45bc682b, 0xb47f088b13d18106, 0x40008ee82899fe45, 0xfb7629c2b1198b58, 0xe9a2cd8a293b0a48, 0xb6825d1d8d0afc4e,
        0x1e3a5ad6f54d259b, 0xc673b1589c01c4df,
    0xbc5ff08e15a6eb50, 0x9f34f4bd3dfc2976, 0xa4d74ab13806c314, 0xe03602ec3cdafcb7, 0x702249f377ebc75e, 0xd2304ef1d8a9c894,
        0x9efcbe127be2a66c, 0x90f14ac08cf4637d,
    0x993c2075df365dd0, 0xdc734a956daea24f, 0x24f21b76e06c8258, 0xb58ace7c619a0b6e, 0x38b25a03b867a424, 0x1aebbc7827446012,
        0x5207879961013c56, 0x1839e5266e1933b8,
    0xe84c24dd49a0eb7, 0xab0ecf245ad81bed, 0x8094c15ea1ca20ee, 0x4e69a01fad4e2dcf, 0xd27b9cda32841995, 0x879607689f80bfe1,
        0x73e53044aeeec2db, 0x7c9f0caad646eca8,
    0xceb0f900668328f8, 0x2c63e7b60286356a, 0x3b530930f8404f92, 0xd711e644f687bf63, 0x8bf81bc152e442f8, 0x46ab39e317f63109,
        0x25d568ce1f902a71, 0x4465c8568097ca0e,
    0x582a9542aac5e270, 0x873b7c9df7c547e3, 0xaae4d386af13d6bd, 0x742ec45b05dc18ee, 0x65422a6d92ad06bb, 0xfc5ec2d057af9752,
        0x4cb29ff8577fb40b, 0x93db2ffd043b608e,
    0x167d6fe91a345307, 0xfbc918522b768fa4, 0xf466f9b267a6803, 0x3b8eb17a9637729f, 0xe6a8c9ec127dcf58, 0xa0122885477221ba,
        0x821a3a7715c836e6, 0xaf1d89bc74b4dcf6,
    0xdb3abbd65ca2f2bf, 0xa35bdfad40eb08b4, 0xc81fbcf457ddb349, 0xa60ceb20cdb7548b, 0x7905984b366223f0, 0xd37892ee00decc3a,
        0x58eabb08d99b4d67, 0x3e5dec4a269d1631,
    0xf4500a8824788d13, 0x7223940d6cbe5d23, 0x337e62063b95e931, 0x6ad54c6441e326fd, 0x155c83dbf9bd9c87, 0xb95233b263a189fd,
        0xc46d91465ff18a23, 0xd57fa510cbe767ab,
    0x6896cafcb447cf6b, 0xd5bc7af3cf9b3185, 0xd54cecabcc1c8910, 0x192c99f586076baf, 0xb3d327ae720b44e1, 0xe219f5c73d0f2c6b,
        0xd128dfa82eb00340, 0x9b2ade70558b4101,
    0xac11432f6502ed36, 0xef4636881c4be8c4, 0xc8da02b7352c563, 0xb2c976a915c29b5b, 0x4fa0401790c73254, 0x94a56d7ed759ecc2,
        0x4f831cfe7dc36fcc, 0x50f605b135fa7a98,
    0x73d99f7ce394c31e, 0xa80755af65dc013c, 0x3cbd13e383fa4098, 0xfc005c33db477ce9, 0x1ddff06859e9a27f, 0x590b4a22ad9b4392,
        0xf0a43e695311ee82, 0xba6290c61fd4b813,
    0xf81e5eb0155483a0, 0x7ce5cbfe28a37e56, 0x74dc6945af00b826, 0xbe3e8cedb629cd1c, 0x7c3588b905d7226d, 0x2df9c08b14e57403,
        0x62be09cf9c243ad8, 0xe23e7c49a35c2ce4,
    0x2c8beac839d82973, 0x5d1b8f700eb992cd, 0xf397205dd3336eda, 0x93d31f4e67a48f55, 0xf954ca2a78ac4c13, 0x99b339de6731bad1,
        0x7534dc8ae9baa964, 0xead18ea6d0b8644,
    0x4dbd06496ef0a95c, 0x3d9f2fc1425ff212, 0xad30c98beea316c3, 0x61e49f8210fa3903, 0x9e11a744f79738f1, 0xe70276ca52f12461,
        0x9317b0594679144e, 0xfecd2fd796f5acc8,
    0x66a5789822ba0a45, 0x82e14fec79d537ae, 0x804cba09785691f7, 0x2e7608b9e071c1d6, 0xb570e71c63cd88b1, 0x1e865ca00da98d48,
        0x51f7276f05fa90cd, 0x938666bd533b21e0,
    0xe4d732f68764d434, 0x69b203a816992183, 0xa067fa4028e4490b, 0xc748cf5827426012, 0x3793c38108e1560d, 0x42d528fc3d7fda09,
        0xa57ecb9ad92bbf69, 0xc54e012680b60665,
    0x9411bcc55a4ea79, 0xd2275b86dd48c671, 0x2be01a9aceabbb37, 0xeea734f697b087ed, 0x5a23d74d30b87223, 0xeaac96bf1b6ac8ec,
        0x320f41b55f38a47c, 0x1df2dea2eb72d48e,
    0xfc9261b0033e12b6, 0x94c5fb6c32ef57b4, 0x537bb26f5b841f75, 0x7e668c1579d91ec6, 0xbbfe688ca2f5419a, 0x17336f4de6ae2d79,
        0xbeeee41c86f10b54, 0x9c6eae425a17fc48,
    0xa04fc0e67d8fdd52, 0x5112409ebc8d112b, 0x92d10433ea0fdbf4, 0x1a50e9c5014ba737, 0x9d033caf105ed8c0, 0xb7f30f895f924314,
        0x78586bab4bc495de, 0x2c89103795c42ba0,
    0xdc226f30f5186ac3, 0xa97dd92005cf647f, 0x6444f5c08e3f9f62, 0xacdc3db45e6dfe0c, 0x85d0e476ca289005, 0x8446c6d307dcf655,
        0xd1239600d4742962, 0xfb5fbacee5856309,
    0xc98a0fa644cd9920, 0x2be8b64c74abe73d, 0xe686a8254f6cca01, 0x32851f9c2ddfbd9f, 0x652c4a1ded546ef9, 0xa72277a03825b5a5,
        0x3db88136fd163ecf, 0x46d5077a214aacde,
    0xf04bb6d85875af36, 0x388b5c97f7345517, 0x731359dd9816b3ef, 0x6074d0f28e7f3f21, 0xf1bf94a780b53fc4, 0x355fa64bc4c7b1b,
        0xf352a2e25d8bb2eb, 0x81a2ea536bf7148d,
    0x7700659426ed04de, 0xc37018d327bd8fa5, 0xb8cb2f7afad48149, 0xfa548085616d451, 0x3d0d5dda36169de7, 0x3194df158ce86cc7,
        0x701ac70ebd4d9c6b, 0x66199032b79bc22f,
    0xc131fdc63c88ba4d, 0xa60ee240820b69dd, 0x91f3af063c5f2093, 0x24e0bc69c7aeee35, 0xe18870fb00d2874e, 0x7fc23dad2ad4039a,
        0x43d8642d77f41fd7, 0xf4c9ab40da025c7d,
    0x5a9b821ae10f5e9c, 0x54fe64c8a1f44621, 0x106a4ba1bd6f32d9, 0x7a9338fb2a779960, 0xb05125b74866f2af, 0xb60d7251ef815b31,
        0xb09aef87a93b095a, 0x2b0a72ef8228cee9,
    0xe940ae5371a6ce79, 0xb7791eaf5174cfb4, 0x85cf1ce98ec8e505, 0xc95d0c83a14702e2, 0x19eba1ca77971b2e, 0x47f7cc9d12a645ce,
        0x8f240549dec491e6, 0x8cbf581e64a54e10,
    0x7c09d22aee4320f8, 0x9b2c8c3802942f15, 0xab407c2a50148242, 0x42e5b71eead6c226, 0x927b3f0d33bf57da, 0x2e86206037befd68,
        0x39d358b76e2863a2, 0x3848e4d193feb96c,
    0x6af68dbe9565b4d8, 0x5ae0bfefd860e3a7, 0xfa9edbb5f765adf1, 0x8e71a95165397257, 0x7d562dff783a406, 0xb06bd990e57423b4,
        0x79f6a38018fbd111, 0x159fb10f34441bc5,
    0xc74a5e1035e50155, 0x186a4a7f19b88739, 0x9345c710b9626d0, 0x15f731cd891495bb, 0xf32c8aac4c21e96a, 0x39f1044bc70e8453,
        0xe60b30cc418d507b, 0x8067c67489d79d5b,
    0x9825dd7585a1c92e, 0xa709cb9d2955fb06, 0xd48f16c948bf3676, 0xd64a9b04f4aee84c, 0xa3c3591371b43dc6, 0x97b958a82f9ad939,
        0xab4d6796e401bee9, 0x90e82551f4047f29,
    0xe6a5b61bf4466fab, 0x8dfa3bad70d14379, 0x667af29cdd86ea4f, 0x812678c15a2c8020, 0x481e97efd12e915e, 0x4517d07ef763ba70,
        0x8cdeb920aa5d7323, 0xfb3d09a760b5ec3f,
    0x5b304fd4c15a220d, 0xba205fde10921ec0, 0xc4a92d3e1f5903d7, 0xb9a7e33f6cdca042, 0xe2cc7a0c649efd19, 0xdd8c6f27411bed02,
        0xc311763af5c631a4, 0xd1bc7bdf2fca6e1e,
    0xd8f7f043996e088, 0x30987b49e8b566f0, 0xe3005fedb07da368, 0x37f10d941cb50ffe, 0x8632b13ee7c10155, 0xfe08c1e7b28f57aa,
        0xfc61d78653148165, 0x4f639b479113549f,
    0xd66df8ad67ed77b5, 0xc90df2c32c8438a9, 0x528cba6fd211f743, 0x8962c74ed2883774, 0x67fa538c244975dd, 0x4c3a5f9b0c75d225,
        0x359507479ce3d1af, 0x3514f21fd685e4b1,
    0x263f9e1dcc2b109f, 0x73aa8a5900a14ec8, 0x26ce19344d9025e3, 0x21a1712ef559c099, 0x990abedfa882cfb0, 0x1fcc8050db37c243,
        0x7b27cbf1b5290e92, 0xe86dacc13a660049,
    0x58e1b9498355be45, 0x521a3cd26ffd177b, 0x47a683e19ec061b3, 0x4306e880a80968da, 0x78d61b6c5b1331ee, 0xf3a5b72cf9a317ea,
        0xe95ba76b3879576e, 0xcd298053f8a2bbd2,
    0x78b1261dafd8f02, 0xd7eb9c25bcdb95ea, 0xf80764f03f0b8133, 0x8fd8b94724e117b1, 0x4e2da239f8b89b68, 0x3300e8146b845eb5,
        0x8b0cbe1c8eedc4db, 0x5cd89509762c196f,
    0x72c3f299301aa974, 0x47967ae446033b1, 0x7d57c52a75d0fc96, 0x1b5e3698c677923d, 0xf6c57d90e30c51c9, 0x8762789648d0068d,
        0x33fa51d541059d47, 0xf01cb347c8ec419a,
    0x48283c7ab46a3ec4, 0xc74cf28e0c811ecf, 0xd41e8db217aa5922, 0x7bab0ffb5060ea30, 0x3f6403cc477329f3, 0xbdd53dc627e5a71d,
        0xb22280a3e267b123, 0x843964e088aa61dd,
    0x6aaad609e9cc51e2, 0xb63718c1e353f6a0, 0x6ced994fdf694489, 0x3fe66ed18a02bba2, 0xdeb02559acd98abe, 0x541aabf25abb3470,
        0x4b74c95c132f7efb, 0x2ba3fb0d255611c5,
    0xe75b8f4d229e1391, 0xd95da12bd33c8802, 0xa45bd36f3079ee8, 0x569d2d1cb04325cc, 0x83f196e91936a304, 0xdf9e6d0d7d9152d2,
        0x3e73a8af5d0950a, 0x8b86e99d17cf591,
    0x3618fac08560f678, 0x107efa6a9675b9c7, 0x86db117683c22e71, 0xd483c162e2f27a55, 0x162f4bbb816bfe23, 0x368a4cb621fc08a0,
        0x2e9f18adbb497260, 0xd2594bc0313eb666,
    0x9a7eb06e41da32ac, 0x3fcb4f05b3146225, 0xfd6427a657d01fad, 0xed47119471389dac, 0xc261760ecd425fb3, 0xc02aebd93bc76743,
        0x84f16b552610a7ef, 0x40e8188bed14a4d7,
    0x50d20f2aa503bb6a, 0xef8c26a7d947f4df, 0x3293e7b93ef86295, 0x7634aacc4d0cc416, 0xdb8ff9a8e19a0a8e, 0x8102a55f9875e5aa,
        0xbf44cedc7be63ecb, 0x217fa7de61775021,
    0x6b3aecc5e28e54ed, 0xabf77ea5a3085a4, 0x48d36d008b14dd4c, 0x1b5bdff9248dda5e, 0x56003b20532ec6db, 0x516fd0142f880f27,
        0x5e9606318c5c981d, 0xc8972d0145c7fe0b,
    0x1c935879461d8211, 0x69e3391d90cc08c0, 0xb21ec6509f78b630, 0xba9f017e68b8ec77, 0x7cb7d36586f56d4c, 0xfd8f3fb3f64abcef,
        0x3b75a6c2f7af0cb8, 0x3afa73d5b09482e0,
    0xfeb40664f79ad3af, 0x86579cb566f07544, 0x99f38038eb23c9a7, 0x83f02d41a6542e05, 0x6d95eba2bf10ad3a, 0x6327e27e59d79d37,
        0xb9ef154d237035da, 0x604bbd1d693627aa,
    0x80d733a2b8296ee5, 0x12d206c63f15ae29, 0x426612add85d41fd, 0xcb6291c0d41a89de, 0x124d2c19457ae825, 0x9ec11aa804691fcd,
        0x54d58865e3d08545, 0xba28d56f4e40f6c,
    0xe64c89cd123f50c1, 0x752bf58252e19e5c, 0xa457ce2d916e1897, 0x5514e00c71f738c3, 0xb184ca5ddf92049c, 0x87550ecc58e42fc,
        0x1c2d9c4100a355f0, 0x3278cd07419ec38f,
    0xca82171ecd99484, 0xe049a9703293d06c, 0x23fb87be04ee51c3, 0xfd76ae48985fb17c, 0xdb0672f5b3356ad3, 0x2fcf97392a79a360,
        0xf97fe8b3c87b17b2, 0xf224ddb3855fd047,
    0x3cf4be597e016318, 0xb7611eeabf0024b8, 0xe40d7349e1a67f34, 0x3f8830e621cf084e, 0x2ea83c8b1ec14ea9, 0xe7875eaef30be14f,
        0x5be5d3727fa9368, 0xaa3e6aeb2d1678af,
    0x8e1798432eb2fccb, 0x8ca110d68846f979, 0x34b79d3c6422d30a, 0x1abac75982ee6a93, 0x98c3e8560b7fdd28, 0x20dc114ad36bb71a,
        0x516b13da724bbc3b, 0x5a97114ea3f038e0,
    0xc962dce9c5a12248, 0x6cf93c57b268de52, 0xd65ef01ab290f345, 0xeb6c029d3da817c5, 0x7c6625d1a1f85f96, 0xa570b97e228b3ef5,
        0xa6f4998aaa0a5ac9, 0xd8ba7bc5d56e9420,
    0xae2807854f698d75, 0xbbca977c2da41535, 0x8a297ddccb57772a, 0x7b4ad9f62ab67544, 0x12914ab07042ca0e, 0x4507fb34c29d59cb,
        0x31c44522cee584f1, 0x350488285c0abb84,
    0x9ed5733b1bf00ee0, 0x510321e6d108f181, 0x1ac4f0e33a115e1, 0x33a7618d0f54dff9, 0x35d804ec2f168ab3, 0x99549062eb01e46f,
        0xd7087aef3567192b, 0xa6f6e545b1fd3f56,
    0x42fbbb95abceb628, 0x81ee60744b91be5a, 0x98c06e88fd69c6aa, 0xf2d21dbf7fcd6620, 0xbcfd835c9abde556, 0xb3e1ce14ac4c29a8,
        0xe8915fb5509fc077, 0x56671b9e8d16ca67,
    0x1f0c54e72f5d7a98, 0x32b49e39c419e270, 0x5ad1ec3bb9079341, 0x3e9a7145e62fa13d, 0x53a03e77dd246906, 0x3a1d844274d9801c,
        0x1c2ca911dc8f02d6, 0x3cbfcf722fdd7ea4,
    0x8ecf687f0243f9d6, 0xda890ffca86530b3, 0x7a2c169c4be55c1d, 0xc62913fe9305b1f4, 0xd30db81acd4aa584, 0xf36ca02df9bf9663,
        0x73f8cc4071fe495d, 0x8844df35fac0248,
    0x9d28e0a3c78a1d6b, 0x6dce5827d9874eeb, 0xbe2b46322ca7af7, 0xd8ac5eb84f6dca89, 0x892d6bef8f38f976, 0xab09cbb5580c3af3,
        0x9b54b9872131c47e, 0xeaa9240dbb3aefc1,
    0x783d4b13efaf4fc2, 0x549bc7d4101cb10, 0x539271db85a12eac, 0x528ce27e37dd1d44, 0xe4af50c50061b410, 0x2650e7669023c946,
        0xda370566e3a40e94, 0x309179e397538926
};

// the longest shadow (in cells); room for the cells of all words
enum { SHADOW_LONG = 120, SHADOW_CELLS = 24000 };
// SETTINGS: how far the light goes (in cells), are there shadows, how long (of 128), and is there a floor?
u64 light_far = 330; u64 look_shadows = 1; u64 shadow_part = 128; u64 look_floor = 1;
u8 *wall;                                                  // the lit wall: a byte for each dot, 255 = white
u8 *solid;                                                 // 1 = here is a dot of a word
u8 *darkness;                                              // for each cell: how dark the shadow on it is, 0 to 255
u64 *word_cell; u64 word_cells;                            // the cells that the words cover: x, and y * 65536
u8 light_at[2800];                                         // how bright the light is, for each distance (its square / 64)
// which lines come next, how many groups of lines are still old, and where the lantern was when the shadows were made
u64 wall_phase, wall_left, wall_x, wall_y, wall_grown;

// light_reaches: work out once how the light fades with the distance, if it goes so many cells far.
void light_reaches(u64 far)
{
    light_far = far; for (u64 i = 0; i < 2800; i++) {
        // the wide, soft light
        u64 d = i * 64; u64 far_ = light_far * light_far; u64 l = 0;
        if (d < far_) {
            l = (far_ - d) * 256 / far_; l = (l * l >> 8) * l >> 8; l = l * 92 >> 8;
        }
        // and brighter right around the lantern
        if (d < 8100) { u64 n = (8100 - d) * 256 / 8100; l = l + ((n * n >> 8) * 74 >> 8); }
        light_at[i] = (u8)l;
    }
    wall_x = 0;                                            // (so the wall is made anew)
}
// shadow_start: take the memory for wall, words and darkness.
u64 shadow_start()
{
    wall = take(fine_wide * fine_high + 8); solid = take(fine_wide * fine_high + 8);
    darkness = take(wide_ * high + 8); word_cell = (u64 *)take(SHADOW_CELLS * 8);
    if (!wall || !solid || !darkness || !word_cell) return 0;
    fill_grid(wall); fill_grid(solid); light_reaches(light_far); return 1;
}
// shadow_words: the words have new places (the list new_x, new_y): these throw the shadows now.
void shadow_words()
{
    if (!wall) return;
    fill_grid(solid); word_cells = 0; wall_grown = 0;
    for (u64 i = 0; i < new_count; i++) {
        if (new_word[i] >= DIAMOND) continue;
        u64 x = new_x[i] >> 4; u64 y = new_y[i] >> 4;
        u8 *s = solid + (y / 2 * 2) * fine_wide + x / 2 * 2;
        u64 first = !s[0] && !s[1] && !s[fine_wide] && !s[fine_wide + 1];
        solid[y * fine_wide + x] = 1;
        if (first && word_cells < SHADOW_CELLS) {
            word_cell[word_cells] = x / 2 | y / 2 << 16; word_cells++;
        }
    }
}
// shadow_none: the words have gone, so their shadows go too.
void shadow_none() { if (wall) { fill_grid(solid); word_cells = 0; wall_grown = 1000; } }
// is_edge: does this dot of a word catch the light: is there nothing in front of it, on the lantern's side? At the far side there
// is a thin edge, so the shape of each letter is closed, and you can read a word without being on it.
u64 is_edge(u64 x, u64 y)
{
    u64 a = x - lamp_x / 8; u64 b = y - lamp_y / 8; u64 p = a; if (p >> 63) p = 0 - p; u64 q = b; if (q >> 63) q = 0 - q;
    u64 i = 0; u64 j = 0;
    if (p * 5 > q * 2) {
        i = 2;
        if (a >> 63) i = 0 - i;
    }
    if (q * 5 > p * 2) {
        j = 2;
        if (b >> 63) j = 0 - j;
    }
    if (x - i >= fine_wide || y - j >= fine_high) return 1;
    if (!solid[(y - j) * fine_wide + x - i]) return 1;
    if (i) { i = 1; if (a >> 63) i = 0 - i; }
    if (j) { j = 1; if (b >> 63) j = 0 - j; }
    if (x + i >= fine_wide || y + j >= fine_high) return 1;
    return !solid[(y + j) * fine_wide + x + i];
}
