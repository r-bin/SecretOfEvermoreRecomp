# Height maps of all rooms

Written by `node tools/renderer/heights.mts` from what the 3D maps mod works out while it runs; do not edit. One dot is 4×4 room pixels. The colours are ours, not the
game's: **blue** is the ground, **green** one cliff higher, **red** two, **yellow** three; grey lies between, the lighter the higher; violet lies below the ground.
The lighter shade of a colour is where one can walk.

**How to read one:** hardly any room has cliffs, so where one walks should be one even blue. A walkable patch of another colour is a level that leaked, a thin line a
post, a grey spot in the middle of a path a bulge. The table lists what a program finds that way; it can be wrong, a look at the room decides
(`lab.mts look <room>@<x>,<y>`). `heights.mts --compare` says which rooms a change touched.

| Room | Size | Floors | Suspicious, worst first (room pixels) | |
|---|---|---|---|---|
| `0x00` | 592×1088 | one | a bump in the ground of 16 at 408,140; a bump in the ground of 16 at 488,140; a bump in the ground of 16 at 72,988; a bump in the ground of 16 at 152,988 | ![00](00.png) |
| `0x01` | 528×784 | several | a bump in the ground of 16 at 280,148; a bump in the ground of 16 at 408,596; a bump in the ground of 16 at 80,624; a bump in the ground of 16 at 132,380; a step of 30 at 212,144; 11 more | ![01](01.png) |
| `0x02` | 448×896 | several | a tower of 516 at 284,172; a bump in the ground of 516 at 284,76; a bump in the ground of 264 at 284,432; a bump in the ground of 334 at 356,280; a bump in the ground of 334 at 216,280; 21 more | ![02](02.png) |
| `0x03` | 320×896 | several | a tower of 516 at 156,172; a bump in the ground of 516 at 160,92; a bump in the ground of 334 at 176,388; a bump in the ground of 334 at 80,296; a bump in the ground of 286 at 252,336; 10 more | ![03](03.png) |
| `0x04` | 368×400 | one | – | ![04](04.png) |
| `0x05` | 768×1008 | several | a bump in the ground of 64 at 200,196; a bump in the ground of 64 at 412,196; a bump in the ground of 58 at 44,160; a bump in the ground of 64 at 368,168; a step of 80 at 356,156; 6 more | ![05](05.png) |
| `0x06` | 1280×1312 | several | a tower of 251 at 656,368; a step of 76 at 560,300; a step of 76 at 748,300; a step of 151 at 652,304; a step of 49 at 1232,988; 26 more | ![06](06.png) |
| `0x07` | 592×672 | several | – | ![07](07.png) |
| `0x08` | 768×944 | several | a bump in the ground of 16 at 352,320; a bump in the ground of 16 at 232,612; a bump in the ground of 16 at 472,608; a step of 27 at 212,472; a step of 27 at 484,472; 7 more | ![08](08.png) |
| `0x09` | 512×704 | one | a post of 42 at 244,564; a post of 42 at 268,564 | ![09](09.png) |
| `0x0A` | 768×1216 | several | a post of 64 at 340,476; a post of 64 at 436,92; a post of 64 at 228,476; a post of 61 at 532,668; a post of 62 at 324,288; 107 more | ![0a](0a.png) |
| `0x0B` | 1376×672 | several | a tower of 302 at 688,52; a bump in the ground of 16 at 1208,380; a bump in the ground of 16 at 176,388; a bump in the ground of 16 at 116,256; a post of 54 at 152,264; 8 more | ![0b](0b.png) |
| `0x0C` | 720×528 | one | a bump in the ground of 16 at 56,144; a bump in the ground of 16 at 24,432; a bump in the ground of 13 at 552,80 | ![0c](0c.png) |
| `0x0D` | 656×976 | several | a tower of 224 at 24,696; a tower of 224 at 512,44; a tower of 224 at 632,128; a post of 128 at 624,44; a post of 72 at 580,252; 2 more | ![0d](0d.png) |
| `0x0E` | 512×512 | one | a post of 48 at 328,188; a post of 36 at 272,184 | ![0e](0e.png) |
| `0x0F` | 1008×688 | several | a bump in the ground of 13 at 296,80 | ![0f](0f.png) |
| `0x10` | 384×240 | one | – | ![10](10.png) |
| `0x11` | 496×720 | several | a tower of 326 at 216,60; a bump in the ground of 22 at 96,160; a bump in the ground of 14 at 336,164 | ![11](11.png) |
| `0x12` | 1792×1440 | one | a post of 36 at 1604,420 | ![12](12.png) |
| `0x13` | 368×384 | several | – | ![13](13.png) |
| `0x14` | 512×736 | several | a tower of 204 at 8,244; a tower of 204 at 328,40; a tower of 204 at 484,440; a step of 16 at 296,364; a bump in the ground of 42 at 264,48; 5 more | ![14](14.png) |
| `0x15` | 384×384 | one | – | ![15](15.png) |
| `0x16` | 832×1360 | several | a tower of 222 at 184,44; a tower of 222 at 648,44; a bump in the ground of 270 at 412,68; a step of 270 at 140,636; a step of 140 at 696,760; 49 more | ![16](16.png) |
| `0x17` | 464×736 | one | a bump in the ground of 180 at 220,436; a bump in the ground of 180 at 220,580; a bump in the ground of 180 at 232,24; a bump in the ground of 180 at 200,40; a bump in the ground of 180 at 264,40 | ![17](17.png) |
| `0x18` | 384×512 | one | a tower of 240 at 24,52; a tower of 240 at 360,52; a bump in the ground of 64 at 56,216; a bump in the ground of 64 at 324,216; a bump in the ground of 52 at 188,160; 5 more | ![18](18.png) |
| `0x19` | 1184×1056 | one | a post of 126 at 1164,692; a post of 126 at 1100,900 | ![19](19.png) |
| `0x1A` | 1072×1312 | several | a tower of 692 at 536,384; a step of 203 at 416,844; a step of 177 at 416,796 | ![1a](1a.png) |
| `0x1B` | 1552×1808 | one | a bump in the ground of 64 at 488,196; a post of 46 at 404,212; a post of 46 at 428,212; a post of 36 at 692,1236 | ![1b](1b.png) |
| `0x1C` | 1024×448 | several | a bump in the ground of 94 at 320,12; a bump in the ground of 94 at 704,12; a bump in the ground of 94 at 404,12; a bump in the ground of 94 at 620,12; a bump in the ground of 78 at 236,12; 27 more | ![1c](1c.png) |
| `0x1D` | 1104×896 | several | a tower of 308 at 256,84; a bump in the ground of 16 at 984,820; a step of 16 at 968,796; a bump in the ground of 48 at 40,280; a bump in the ground of 48 at 200,504; 46 more | ![1d](1d.png) |
| `0x1E` | 720×384 | one | a bump in the ground of 46 at 156,64 | ![1e](1e.png) |
| `0x1F` | 800×400 | several | a bump in the ground of 16 at 320,240; a step of 16 at 316,236; a post of 52 at 736,344; a bump in the ground of 13 at 256,100; a post of 50 at 748,4; 4 more | ![1f](1f.png) |
| `0x20` | 384×352 | one | a bump in the ground of 13 at 112,340; a bump in the ground of 12 at 364,52; a bump in the ground of 13 at 376,68 | ![20](20.png) |
| `0x21` | 272×304 | one | a bump in the ground of 144 at 264,68 | ![21](21.png) |
| `0x22` | 1200×1264 | one | a post of 44 at 628,936; a post of 44 at 324,1208; a post of 44 at 292,1224; a post of 44 at 256,904; a post of 44 at 368,920; 13 more | ![22](22.png) |
| `0x23` | 496×672 | several | a bump in the ground of 14 at 296,356 | ![23](23.png) |
| `0x24` | 1136×1600 | one | a bump in the ground of 94 at 328,280; a bump in the ground of 94 at 392,440; a bump in the ground of 94 at 456,440; a bump in the ground of 94 at 776,456; a post of 40 at 484,1388; 9 more | ![24](24.png) |
| `0x25` | 1008×928 | several | a post of 61 at 636,608; a post of 29 at 60,184 | ![25](25.png) |
| `0x26` | 304×288 | one | a bump in the ground of 30 at 132,84; a bump in the ground of 30 at 152,84; a bump in the ground of 30 at 84,100; a bump in the ground of 30 at 104,100; a bump in the ground of 30 at 100,212; 1 more | ![26](26.png) |
| `0x27` | 800×768 | one | a bump in the ground of 14 at 680,468; a post of 41 at 64,392; a post of 54 at 580,716; a post of 30 at 116,688 | ![27](27.png) |
| `0x28` | 1328×1312 | one | a post of 44 at 908,96; a post of 44 at 908,272; a post of 44 at 896,112; a post of 92 at 872,1000; a post of 44 at 896,36; 2 more | ![28](28.png) |
| `0x29` | 672×1120 | several | a post of 34 at 600,400; a post of 70 at 380,180; a post of 34 at 68,392; a post of 32 at 232,356; a post of 32 at 504,356; 2 more | ![29](29.png) |
| `0x2A` | 1024×672 | several | a bump in the ground of 20 at 512,72; a step of 16 at 512,72; a bump in the ground of 20 at 840,72; a step of 16 at 840,72; a post of 40 at 536,636; 2 more | ![2a](2a.png) |
| `0x2B` | 1104×528 | several | a tower of 244 at 192,20; a tower of 244 at 864,20; a bump in the ground of 78 at 24,136; a bump in the ground of 78 at 40,44; a bump in the ground of 78 at 60,92; 17 more | ![2b](2b.png) |
| `0x2C` | 336×448 | one | – | ![2c](2c.png) |
| `0x2D` | 1680×1536 | several | a tower of 244 at 108,808; a tower of 218 at 1664,1024; a tower of 218 at 256,20; a tower of 250 at 256,928; a tower of 244 at 64,1396; 22 more | ![2d](2d.png) |
| `0x2E` | 320×240 | one | – | ![2e](2e.png) |
| `0x2F` | 1040×912 | one | a post of 84 at 716,232; a post of 68 at 700,232; a post of 43 at 408,176 | ![2f](2f.png) |
| `0x30` | 1072×736 | several | a bump in the ground of 18 at 556,140; a step of 16 at 824,484; a step of 16 at 844,464 | ![30](30.png) |
| `0x31` | 1568×320 | several | a bump in the ground of 142 at 572,72; a step of 135 at 316,28; a step of 111 at 740,44; a bump in the ground of 38 at 232,120; a bump in the ground of 18 at 712,28; 1 more | ![31](31.png) |
| `0x32` | 688×256 | several | a bump in the ground of 126 at 256,48; a bump in the ground of 52 at 360,72; a bump in the ground of 52 at 376,72; a bump in the ground of 18 at 264,72; a bump in the ground of 18 at 280,72; 6 more | ![32](32.png) |
| `0x33` | 320×256 | one | – | ![33](33.png) |
| `0x34` | 288×288 | one | – | ![34](34.png) |
| `0x35` | 1744×368 | one | – | ![35](35.png) |
| `0x36` | 400×400 | one | – | ![36](36.png) |
| `0x37` | 896×2000 | one | a post of 96 at 460,596; a post of 96 at 460,496; a post of 96 at 436,1264; a post of 96 at 780,1392; a post of 96 at 740,1132; 39 more | ![37](37.png) |
| `0x38` | 1328×1456 | one | – | ![38](38.png) |
| `0x39` | 704×608 | several | a tower of 406 at 360,112; a bump in the ground of 406 at 360,32; a tower of 254 at 24,380; a bump in the ground of 110 at 88,424; a step of 370 at 544,124; 1 more | ![39](39.png) |
| `0x3A` | 448×352 | one | – | ![3a](3a.png) |
| `0x3B` | 1280×1424 | several | – | ![3b](3b.png) |
| `0x3C` | 2032×1536 | one | a post of 96 at 980,272; a post of 96 at 484,288; a post of 96 at 1188,752; a post of 96 at 596,1296; a post of 96 at 340,792; 19 more | ![3c](3c.png) |
| `0x3D` | 1408×1200 | several | a post of 48 at 748,1176; a post of 48 at 428,360 | ![3d](3d.png) |
| `0x3E` | 1600×384 | several | a post of 48 at 1304,148; a post of 56 at 16,112; a post of 56 at 512,128; a post of 56 at 1056,128; a post of 56 at 1548,164; 10 more | ![3e](3e.png) |
| `0x3F` | 384×592 | several | – | ![3f](3f.png) |
| `0x40` | 384×672 | several | a step of 16 at 296,480; a step of 16 at 56,476; a post of 32 at 192,132 | ![40](40.png) |
| `0x41` | 976×752 | one | – | ![41](41.png) |
| `0x42` | 720×576 | several | – | ![42](42.png) |
| `0x43` | 768×288 | one | – | ![43](43.png) |
| `0x44` | 720×944 | several | a bump in the ground of 46 at 560,116; a bump in the ground of 46 at 656,116; a post of 96 at 540,540; a post of 96 at 380,520; a post of 64 at 352,304; 9 more | ![44](44.png) |
| `0x45` | 544×768 | one | – | ![45](45.png) |
| `0x46` | 784×816 | several | a bump in the ground of 72 at 360,152; a bump in the ground of 60 at 408,152; a bump in the ground of 60 at 580,152; a bump in the ground of 72 at 632,152; a bump in the ground of 16 at 496,168; 5 more | ![46](46.png) |
| `0x47` | 896×608 | one | a bump in the ground of 64 at 828,200; a bump in the ground of 13 at 752,320; a bump in the ground of 64 at 800,204; a post of 32 at 828,200; a bump in the ground of 14 at 848,324; 6 more | ![47](47.png) |
| `0x48` | 1824×1312 | several | a step of 128 at 600,888; a step of 128 at 704,888; a step of 128 at 584,180; a step of 128 at 1096,180; a step of 128 at 1608,180; 46 more | ![48](48.png) |
| `0x49` | 960×736 | several | a bump in the ground of 48 at 536,160 | ![49](49.png) |
| `0x4A` | 320×448 | one | – | ![4a](4a.png) |
| `0x4B` | 1696×2000 | one | a post of 52 at 936,520; a post of 52 at 792,1016 | ![4b](4b.png) |
| `0x4C` | 352×576 | one | a bump in the ground of 126 at 244,40; a bump in the ground of 126 at 76,36; a bump in the ground of 126 at 328,12; a bump in the ground of 126 at 8,8; a bump in the ground of 16 at 76,360; 5 more | ![4c](4c.png) |
| `0x4D` | 608×272 | several | a step of 107 at 20,132; a step of 76 at 564,132; a bump in the ground of 86 at 8,116; a bump in the ground of 104 at 488,24; a bump in the ground of 24 at 588,152; 5 more | ![4d](4d.png) |
| `0x4E` | 496×1632 | one | a post of 46 at 88,464; a post of 46 at 88,592; a post of 46 at 88,928; a post of 46 at 88,248 | ![4e](4e.png) |
| `0x4F` | 528×720 | several | – | ![4f](4f.png) |
| `0x51` | 800×896 | one | a post of 56 at 396,768 | ![51](51.png) |
| `0x52` | 512×240 | one | a bump in the ground of 30 at 336,44; a bump in the ground of 94 at 360,148; a bump in the ground of 23 at 336,76; a post of 40 at 76,128 | ![52](52.png) |
| `0x54` | 960×752 | several | a bump in the ground of 110 at 880,24; a post of 46 at 284,132; a post of 46 at 356,132; a post of 46 at 444,132; a post of 46 at 516,132; 11 more | ![54](54.png) |
| `0x55` | 1920×1168 | several | a step of 48 at 496,444; a step of 48 at 1696,780; a step of 48 at 472,544; a step of 48 at 516,544; a step of 48 at 1672,880; 1 more | ![55](55.png) |
| `0x56` | 1504×928 | several | a step of 48 at 1120,524; a step of 48 at 1096,624; a step of 48 at 1140,624; a step of 31 at 1436,876; a step of 31 at 1468,876; 2 more | ![56](56.png) |
| `0x57` | 1664×960 | several | a post of 29 at 1080,692 | ![57](57.png) |
| `0x58` | 544×544 | several | a post of 29 at 24,340; a post of 37 at 516,344; a step of 68 at 216,48; a step of 68 at 152,96; a step of 68 at 88,160; 8 more | ![58](58.png) |
| `0x59` | 928×1264 | several | a step of 96 at 808,76; a step of 48 at 352,348; a step of 48 at 268,1192; a step of 96 at 180,84; a step of 96 at 680,744; 221 more | ![59](59.png) |
| `0x5A` | 432×384 | several | a bump in the ground of 12 at 108,216; a step of 48 at 44,144; a step of 48 at 196,156 | ![5a](5a.png) |
| `0x5B` | 1152×768 | several | – | ![5b](5b.png) |
| `0x5C` | 496×416 | one | – | ![5c](5c.png) |
| `0x5D` | 320×640 | one | – | ![5d](5d.png) |
| `0x5E` | 352×832 | several | a post of 60 at 32,188; a post of 60 at 316,188; a step of 22 at 188,276; a step of 22 at 156,276; a step of 36 at 28,804; 6 more | ![5e](5e.png) |
| `0x5F` | 848×896 | one | – | ![5f](5f.png) |
| `0x60` | 352×272 | several | a bump in the ground of 13 at 40,176; a bump in the ground of 13 at 40,192; a bump in the ground of 13 at 40,208 | ![60](60.png) |
| `0x62` | 800×608 | several | a bump in the ground of 48 at 268,392; a bump in the ground of 48 at 272,420; a bump in the ground of 49 at 160,272; a bump in the ground of 49 at 624,272; a bump in the ground of 35 at 400,216; 6 more | ![62](62.png) |
| `0x63` | 752×320 | one | – | ![63](63.png) |
| `0x64` | 336×288 | one | – | ![64](64.png) |
| `0x65` | 1280×1584 | several | – | ![65](65.png) |
| `0x66` | 768×608 | one | a post of 77 at 40,388; a bump in the ground of 14 at 80,100; a post of 41 at 728,72; a post of 41 at 568,136; a post of 41 at 232,216; 8 more | ![66](66.png) |
| `0x67` | 1376×1168 | several | a step of 68 at 1196,496; a step of 60 at 712,504; a step of 48 at 296,384; a step of 48 at 84,504; a step of 20 at 416,776; 251 more | ![67](67.png) |
| `0x68` | 768×800 | several | a tower of 494 at 388,152; a step of 85 at 336,180; a step of 84 at 384,180; a post of 44 at 364,740; a post of 56 at 32,744; 12 more | ![68](68.png) |
| `0x69` | 864×1264 | several | a tower of 432 at 472,200; a tower of 200 at 592,440; a post of 48 at 252,404; a post of 53 at 740,772; a post of 48 at 700,116 | ![69](69.png) |
| `0x6B` | 768×544 | one | a post of 32 at 240,284; a post of 44 at 544,28; a post of 28 at 208,216 | ![6b](6b.png) |
| `0x6C` | 512×544 | several | a bump in the ground of 148 at 256,24; a post of 45 at 216,392; a step of 16 at 212,400 | ![6c](6c.png) |
| `0x6D` | 416×656 | several | – | ![6d](6d.png) |
| `0x6E` | 608×976 | several | a tower of 298 at 144,44; a bump in the ground of 136 at 208,504; a step of 48 at 112,408; a step of 38 at 148,376; a step of 25 at 148,248; 2 more | ![6e](6e.png) |
| `0x6F` | 608×976 | several | a tower of 298 at 144,44; a bump in the ground of 136 at 208,504; a step of 48 at 112,408; a step of 38 at 148,376; a step of 25 at 148,248; 2 more | ![6f](6f.png) |
| `0x70` | 1136×448 | several | a step of 144 at 180,332; a step of 144 at 940,328; a bump in the ground of 158 at 8,336 | ![70](70.png) |
| `0x71` | 1888×1568 | several | a tower of 202 at 16,284; a tower of 202 at 1868,280; a post of 112 at 944,1428; a post of 110 at 620,1444; a bump in the ground of 18 at 368,908; 4 more | ![71](71.png) |
| `0x72` | 976×928 | several | a post of 28 at 236,728; a post of 28 at 740,728; a step of 20 at 236,880; a step of 20 at 732,880 | ![72](72.png) |
| `0x73` | 2048×1120 | one | – | ![73](73.png) |
| `0x74` | 832×1120 | one | a bump in the ground of 13 at 360,384; a bump in the ground of 13 at 392,1008 | ![74](74.png) |
| `0x75` | 464×592 | several | a tower of 256 at 92,28; a bump in the ground of 114 at 200,376; a bump in the ground of 114 at 308,384; a tower of 256 at 116,288; a tower of 204 at 36,116; 1 more | ![75](75.png) |
| `0x76` | 832×1120 | one | a bump in the ground of 128 at 552,56; a bump in the ground of 128 at 104,36; a bump in the ground of 128 at 248,40; a bump in the ground of 32 at 264,104; a bump in the ground of 32 at 440,104 | ![76](76.png) |
| `0x77` | 480×400 | several | a step of 48 at 152,44; a step of 48 at 212,44; a step of 48 at 264,44; a step of 48 at 324,44; a step of 48 at 220,44; 2 more | ![77](77.png) |
| `0x78` | 496×720 | several | a tower of 326 at 240,60; a bump in the ground of 14 at 128,164; a bump in the ground of 14 at 368,164 | ![78](78.png) |
| `0x79` | 1792×1440 | one | a post of 48 at 284,296; a post of 48 at 372,296; a post of 48 at 732,296; a post of 48 at 820,296; a post of 48 at 548,632; 6 more | ![79](79.png) |
| `0x7A` | 272×352 | several | a step of 26 at 92,260; a step of 26 at 156,296; a step of 26 at 108,200; a step of 26 at 92,220 | ![7a](7a.png) |
| `0x7B` | 1616×768 | several | a bump in the ground of 26 at 1488,128; a bump in the ground of 26 at 172,204; a bump in the ground of 26 at 180,240; a bump in the ground of 16 at 152,500; a bump in the ground of 26 at 348,636; 20 more | ![7b](7b.png) |
| `0x7C` | 1616×960 | several | a tower of 335 at 1076,160; a tower of 277 at 1392,124; a tower of 242 at 928,556; a tower of 242 at 1296,556; a step of 132 at 1580,752; 18 more | ![7c](7c.png) |
| `0x7D` | 1744×1120 | one | a post of 80 at 372,440; a bump in the ground of 48 at 1056,436; a post of 48 at 976,176; a post of 40 at 1056,800; a post of 40 at 1212,800; 4 more | ![7d](7d.png) |
| `0x7E` | 1648×496 | one | a bump in the ground of 10 at 900,344; a bump in the ground of 10 at 444,380; a bump in the ground of 10 at 672,380; a bump in the ground of 10 at 240,368; a post of 44 at 1272,356; 11 more | ![7e](7e.png) |
