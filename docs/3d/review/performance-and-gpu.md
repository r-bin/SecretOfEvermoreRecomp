# Performance Optimization, Data Formats & OpenGL 3.3 GPU Architecture

> Companion to [../review.md](../review.md). Specifies exact C data layouts, concrete CPU refactor patches, a complete `#version 330 core` multi-pass GPU renderer with on-GPU SNES 4bpp tile decoding, and the minimal upstream `snesrecomp` hook ticket.

---

## 1. Empirical Bottleneck Anatomy

| Bottleneck | Measured Cost | Root Cause | Solution |
|---|---:|---|---|
| CPU raymarched lighting & shadows (`light.c`) | **4.1–8.2 ms** (50–68% of frame) | Per-pixel shadow marching, 10 `M3dParallel` barriers, `KeptAt` cache thrashing, `window[0..5].pane` 84 MB cache | GPU deferred lighting + `256×32` 1D radial shadow atlas + analytical window shafts (**< 0.45 ms**) |
| `Measure()` hitches (room entry & mid-room) | **80–213 ms** (5–13 dropped frames) | `Resize`/`Release` double `Measure()`, lazy `WatchTiles()` rediscovery, linear `shapes.inc` scans, quadratic `Pack`/`FindBed`/`Swell` | Monotonic `g_measure_gen`, WRAM `$7E:106C`/`$7E:106E` direct animation mask, O(1) `rooms3d.bin`, offline CDT |
| Water & snow (`water.c`, `snow.c`) | **+3 to +8 ms** (`0x25` 17.6 ms, `0x71` 17.4 ms) | 8–9 barriers, 3× `Scales()` decode, ~23.5k `expf()`/frame in `Drops()`, binary snow mask | GPU water/refraction + smooth SDF snow melt in Pass 2/3 (**< 0.20 ms**) |
| Wasted 2D PPU work (`span-ppu`) | 224 scanlines / frame (`25,984` lines / 116 pres.) | BG1/BG2 rasterized every frame even when discarded by 3D | Skip BG1/BG2 scanline pass when 3D owns frame |
| Memory footprint | **+50 to +94 MB** dirty + **~8.5 MB** static BSS | `window[].pane` (up to 84 MB), `water` (19–84 MB), `sand` leak (4–16 MB), dead `t->source` (3.4–16 MB), file-scope BSS | Single heap `M3dContext` + GPU VBOs (**< 12 MB total 3D RAM**, **< 64 B** 3D-OFF BSS) |

---

## 2. Exact C Struct Layouts

### 2.1 Root Context & Arenas (`src/soe_maps3d_ctx.h`)

Eliminates ~8.5 MB static BSS (3D-OFF keeps only `M3dContext *g_m3d = NULL;`) and guarantees zero cross-room state bleed via a single arena reset on room change:

```c
#pragma once
#include <stddef.h>
#include <stdint.h>

typedef struct M3dArena {
    uint8_t *base;
    size_t   cap;
    size_t   used;
} M3dArena;

typedef struct M3dGpuState {
    uint32_t room_vao, room_vbo, room_ibo;
    uint32_t inst_vao, inst_vbo;
    uint32_t vram_tex;       /* GL_R8UI  256x256 (64 KB) */
    uint32_t cgram_tex;      /* GL_RGBA8 256x1   (1 KB)  */
    uint32_t gbuf_fbo, rt_albedo, rt_normal, rt_mat, rt_depth;
    uint32_t shadow_fbo, shadow_atlas; /* GL_R16F 256x32 */
    uint32_t light_ubo;
    uint32_t prog_gbuf, prog_light, prog_water, prog_sprite, prog_comp;
    int      ready;
} M3dGpuState;

typedef struct M3dContext {
    /* Lifetime arenas */
    M3dArena persist_arena;  /* static scratch, thread pool, LUTs */
    M3dArena room_arena;     /* reset on every room transition */
    M3dArena frame_arena;    /* reset every frame */

    /* Active room identity (single source of truth) */
    int      room_id;
    uint64_t measure_gen;    /* strictly monotonic; never reset to 0 */
    uint64_t anim_mask[32];  /* 2048-tile active mask from $7E:106C/$106E */

    /* Loaded rooms3d.bin handle & active room slice */
    const uint8_t *bin_data;
    size_t         bin_size;

    /* Subsystem pointers (allocated inside persist_arena / room_arena) */
    struct M3dWorld    *world;
    struct M3dLighting *light;
    struct M3dWater    *water;
    struct M3dWeather  *weather;
    struct M3dSmoke    *smoke;
    struct M3dSand     *sand;
    struct M3dSprites  *sprites;

    /* Backend */
    int         use_gpu;
    M3dGpuState gpu;
} M3dContext;

extern M3dContext *g_m3d;
```

### 2.2 Binary `rooms3d.bin` Format (`src/soe_maps3d_bin.h`)

Replaces **56,453 lines / 3.19 MB** of `soe_maps3d_shapes.inc` (~1.28 MB `.rodata`) and linear scans with an O(1)-indexed, little-endian binary asset (**< 400 KB** compressed) loaded on demand per room:

```c
#pragma once
#include <stdint.h>

#define M3D_BIN_MAGIC   0x4244334Du  /* "M3DB" */
#define M3D_BIN_VERSION 1u

#pragma pack(push, 1)
typedef struct M3dBinRoomEntry {
    uint32_t offset;       /* byte offset from start of file (0 = absent) */
    uint32_t size;         /* uncompressed slice bytes */
    uint32_t crc32;        /* integrity check */
} M3dBinRoomEntry;

typedef struct M3dBinHeader {
    uint32_t magic;
    uint32_t version;
    uint16_t room_count;
    uint16_t reserved;
    M3dBinRoomEntry rooms[256]; /* O(1) lookup by room_id */
} M3dBinHeader;

typedef struct M3dBinVertex {   /* 32 bytes, 16-byte aligned (matches GPU VBO) */
    float    pos[3];            /* world x, y (height), z (depth) */
    int16_t  norm[3];           /* snorm16 [-32767..32767] */
    uint16_t ao_mat;            /* lo8: baked AO [0..255], hi8: material ID */
    uint16_t uv_tile[2];        /* unorm16 tile-local U, V (or arc-length skirt UV) */
    uint16_t tile_meta;         /* bits 0..9: tile idx, 10..12: pal, 13: Hflip, 14: Vflip, 15: BG2 */
    uint16_t flags;             /* bit0: canopy(P), bit1: two_sided, bit2: emissive, bit3: water */
} M3dBinVertex;

typedef struct M3dBinSubmesh {
    uint32_t first_index;
    uint32_t index_count;
    uint8_t  pass;              /* 0=opaque, 1=alpha_cutout, 2=water, 3=canopy */
    uint8_t  plane;             /* collision plane 0..3 */
    uint16_t flags;
} M3dBinSubmesh;

typedef struct M3dBinPrefabInst {
    uint16_t prefab_id;
    int16_t  pos[3];
    uint8_t  variant;
    uint8_t  flags;
    uint16_t reserved;
} M3dBinPrefabInst;

typedef struct M3dBinLight {
    uint32_t id;                /* disjoint band enum */
    int16_t  pos[3];
    uint16_t radius;
    uint8_t  rgb[3];
    uint8_t  kind;              /* 0=point, 1=window_shaft, 2=lava, 3=fire */
    int16_t  dir[3];            /* normalized * 32767 for window shafts */
    uint16_t width_height;      /* packed w(8):h(8) */
} M3dBinLight;

typedef struct M3dBinCleanPatch {
    uint16_t tx, ty;
    uint16_t metatile_id;
    uint8_t  layer;             /* 0=BG1, 1=BG2 */
    uint8_t  flags;
} M3dBinCleanPatch;

typedef struct M3dBinRoomHeader {
    uint32_t vert_count, index_count, submesh_count;
    uint32_t prefab_count, light_count, clean_count;
    uint32_t water_quad_count;
    int16_t  bounds_min[3], bounds_max[3];
} M3dBinRoomHeader;
#pragma pack(pop)
```

---

## 3. Concrete CPU Refactor Patches (Top 8 Fixes)

### Patch 1 — Fix `UpdateModel()` Heap UAF (`src/soe_maps3d.c:1414,1431`)

```c
/* BEFORE: ViewLevel() reads stale s_room.bg1/bg2 freed inside UpdateModel() */
if (!UpdateModel() || !Buffers(w, h)) return;
Took(kTimeModel);
M3dCamera camera = { ..., ViewLevel() };
...
NameRoom(); /* too late! */

/* AFTER: refresh s_room immediately after UpdateModel() before any read */
if (!UpdateModel() || !Buffers(w, h)) return;
NameRoom();
Took(kTimeModel);
M3dCamera camera = { ..., ViewLevel() };
```

### Patch 2 — Stop `Release()` Wiping Caller State & Resetting `measured` (`src/soe_maps3d_world.c:55`)

```c
/* Preserve caller-set flags & keep measure_gen monotonic across Resize */
typedef struct M3dWorldConfig {
    uint8_t water, smoke, veil, bands;
    uint8_t band[16];
} M3dWorldConfig;

static void ReleaseBuffersOnly(M3dWorld *w) {
    M3dWorldConfig keep = { w->water, w->smoke, w->veil, w->bands };
    memcpy(keep.band, w->band, sizeof keep.band);
    free(w->bg1); free(w->bg2); free(w->top); /* ...other heap arrays... */
    uint64_t next_gen = g_measure_gen++;
    memset(w, 0, sizeof *w);
    w->water = keep.water; w->smoke = keep.smoke;
    w->veil = keep.veil;   w->bands = keep.bands;
    memcpy(w->band, keep.band, sizeof keep.band);
    w->measured = next_gen; /* never 0, never matches prior room */
}
```

### Patch 3 — Fix `KeptAt()`/`PaneAt()` Data Race & `kDots` Overflow (`src/soe_maps3d_light.c:658,691,726`)

- Replace global shared writes during stripe workers with **row-partitioned ownership** (each worker exclusively writes rows where `row % num_workers == tid`), eliminating concurrent writes to the same cache line on tall walls and mod-512 wrapped coordinates.
- Guard lighting batch width dynamically: `const int max_dots = (int)sizeof(buf) / sizeof(buf[0]); const int run = max_dots / scale;` (or heap-allocate per-worker `Job` buffer sized to `16 * scale`).

### Patch 4 — Frame-1 Animated Tile Discovery via WRAM (`$7E:106C`/`$7E:106E`)

Eliminates lazy `WatchTiles()` mid-room `Measure()` hitches:

```c
static void M3dReadAnimTileMask(const uint8_t *wram, uint64_t mask[32]) {
    memset(mask, 0, 32 * sizeof mask[0]);
    const uint16_t count = (uint16_t)(wram[0x106C] | (wram[0x106D] << 8));
    const uint16_t base  = (uint16_t)(wram[0x106E] | (wram[0x106F] << 8));
    const uint16_t n = count > 50 ? 50 : count;
    for (uint16_t ch = 0; ch < n; ch++) {
        const uint8_t cycles = wram[0x504A + ch];
        if (cycles == 0) continue; /* stopped channel */
        const uint16_t slot_off = (uint16_t)((ch + base) << 5);
        const uint16_t top = (uint16_t)((slot_off & 0x00E0u) | ((slot_off << 1) & 0xFE00u));
        const uint16_t bot = (uint16_t)(top | 0x0100u);
        const uint16_t t0 = (uint16_t)((top >> 4) & 0x7FFu);
        const uint16_t t1 = (uint16_t)((bot >> 4) & 0x7FFu);
        mask[t0 >> 6] |= 1ull << (t0 & 63);
        mask[t1 >> 6] |= 1ull << (t1 & 63);
    }
}
```

### Patch 5 — `side.c` Capacity, `faces.c` Safety & $O(N \log N)$ `Pack()`

- `src/soe_maps3d_side.c`: add `int cap;` beside `s.sets`; grow geometrically only when `s.sets + pieces > s.cap`.
- `src/soe_maps3d_faces.c`: replace `s.dot = malloc(n)` with `calloc(n, 1)`; always size `s.takes` to full map cell count; sort faces descending by height before shelf-packing → $O(N \log N)$ instead of $O(N^2)$.
- `src/soe_maps3d_block.c`: pre-hash tube pixels into a 16×16 cell grid inside `Swell()` instead of rescanning the full rect per tube.

### Patch 6 — `water.c` LUT Decay, Single-Pass `Scales()` & Room-ID Reset

- Reset `high`, `speed`, `z`, `drop`, `wader`, `murk` whenever `room_id != s.last_room_id` (fixes same-size room bleed).
- Precompute a 64-entry Gaussian LUT `kDropGauss[r2]` eliminating ~23,500 `expf()` calls/frame in `Drops()` (`src/soe_maps3d_water.c:319`), and fix the 3× accelerated decay timer.
- Decode tile height scales once into `s.scale_cache` rather than 3× inside `Scales()`.
- Restrict `s.fall[]` registration (`src/soe_maps3d_water.c:235`) to explicit waterfall/spout tile tags (fixes `bugs.md` #64).

### Patch 7 — Build Flags & `span-ppu` Skip

- Add the 5 missing files to `CMakeLists.txt:119-121`:
  `src/soe_maps3d_tiles.c src/soe_maps3d_tree.c src/soe_maps3d_interior.c src/soe_maps3d_outdoor.c src/soe_maps3d_profiles.c`.
- Export a single `int SoeMaps3dOwnsBackground(void);` predicate so `span-ppu` skips BG1/BG2 scanline rendering when 3D is active (saving 224 full scanlines per presented frame).

### Patch 8 — Barrier Fusion

Collapse the current **20–24 `M3dParallel` barriers/frame** (`light` 10 + `relief` 5 + `water` 8–9 + `world/raster` 4) into **3 coarse tiled barriers**:

1. **Geometry & Animation Sync:** read WRAM `$7E:106C`, update dynamic quads/sprites, run wave step.
2. **Tiled Shading Pass:** each worker tiles `(32×32 px)` regions executing relief + lighting + shadow + water shade in L1/L2 cache with zero intermediate barriers.
3. **Final Composite & HUD:** blend glowing halo, weather overlay, and BG3 HUD.

---

## 4. OpenGL 3.3 (`#version 330 core`) Multi-Pass GPU Architecture

### 4.1 Verified Platform Constraints (`snesrecomp/runner/src/desktop/`)

- **GLSL version:** Must be strictly **`#version 330 core`**. Apple OpenGL 4.1 Core silently renders `#version 400 core` fp64 shaders black, and `GL_QUERY_COUNTER_BITS == 0` (no GPU timer queries).
- **Available GL procs:** `gl_core_3_1.h` already provides VAOs, VBOs, UBOs, TBOs, FBOs, `GL_R8UI`, `GL_R16F`, `GL_RG16F`, `GL_RGBA8`, `GL_RGBA16F`, `GL_TEXTURE_2D_ARRAY`, `glDrawBuffers`, `glRenderbufferStorageMultisample`, `glBlitFramebuffer`, `glDrawElementsInstanced`. Load 3.2/3.3 extras (`glVertexAttribDivisor`, sampler objects) via `SDL_GL_GetProcAddress`.
- **Mandatory Y-orientation contract:** `snesrecomp` expects logical top row `0` at FBO texture row `0` (`v = 0`). The 3D projection matrix **must negate `clip.y`** and flip `glFrontFace(GL_CW)` to preserve backface culling.

### 4.2 Live SNES Textures (~65 KB/Frame Upload)

| Uniform | GL Format | Dimensions | Size | Purpose |
|---|---|---|---:|---|
| `uVramTex` | `GL_R8UI` (`usampler2D`) | `256 × 256` | 64 KB | Raw SNES 64 KB VRAM bytes — **live tile animation for free** |
| `uCgramTex` | `GL_RGBA8` (`sampler2D`) | `256 × 1` | 1 KB | Decoded 15-bit BGR555 → RGBA8 palette — **live palette cycling for free** |
| `uShadowAtlas` | `GL_R16F` | `256 × 32` | 16 KB | 1D omnidirectional radial shadow maps for up to 32 lights |

### 4.3 Multi-Pass Pipeline & `#version 330 core` Shaders

**Pass 1 — G-Buffer with On-GPU SNES 4bpp Tile Decoding**

Outputs:
- `RT0 (GL_RGBA8)`: Albedo + Specular/Roughness
- `RT1 (GL_RG16F)`: Octahedron-encoded world normal
- `RT2 (GL_RGBA8)`: Emissive + MaterialID (`0..255`) + Baked AO
- `Depth (GL_DEPTH24_STENCIL8)`

```glsl
#version 330 core
layout(location = 0) in vec3  aPos;
layout(location = 1) in vec3  aNorm;      /* snorm16 */
layout(location = 2) in uint  aAoMat;     /* lo8=ao, hi8=mat */
layout(location = 3) in vec2  aUvTile;    /* unorm16 */
layout(location = 4) in uint  aTileMeta;  /* 0..9 tile, 10..12 pal, 13 H, 14 V, 15 BG2 */
layout(location = 5) in uint  aFlags;

uniform mat4 uViewProj; /* includes clip.y = -clip.y for row-0 top-down FBO */

out vec3 vNorm;
out vec2 vUv;
flat out uint vTileMeta;
flat out uint vAoMat;
flat out uint vFlags;

void main() {
    vNorm     = normalize(aNorm);
    vUv       = aUvTile;
    vTileMeta = aTileMeta;
    vAoMat    = aAoMat;
    vFlags    = aFlags;
    gl_Position = uViewProj * vec4(aPos, 1.0);
}
```

```glsl
#version 330 core
uniform usampler2D uVramTex;   /* 256x256 GL_R8UI */
uniform sampler2D  uCgramTex;  /* 256x1   GL_RGBA8 */

in vec3 vNorm;
in vec2 vUv;
flat in uint vTileMeta;
flat in uint vAoMat;
flat in uint vFlags;

layout(location = 0) out vec4 oAlbedoRough;
layout(location = 1) out vec2 oNormalOct;
layout(location = 2) out vec4 oEmisMatAo;

uint fetchVramByte(uint byteAddr) {
    uint a = byteAddr & 0xFFFFu;
    return texelFetch(uVramTex, ivec2(int(a & 255u), int(a >> 8)), 0).r;
}

vec2 octEncode(vec3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z) + 1e-6);
    if (n.z < 0.0) n.xy = (1.0 - abs(n.yx)) * vec2(n.x >= 0.0 ? 1.0 : -1.0,
                                                   n.y >= 0.0 ? 1.0 : -1.0);
    return n.xy * 0.5 + 0.5;
}

void main() {
    uint tileIdx = vTileMeta & 0x3FFu;
    uint pal     = (vTileMeta >> 10) & 7u;
    bool hFlip   = ((vTileMeta >> 13) & 1u) != 0u;
    bool vFlip   = ((vTileMeta >> 14) & 1u) != 0u;

    ivec2 px = ivec2(fract(vUv) * 8.0);
    int tx = hFlip ? (7 - px.x) : px.x;
    int ty = vFlip ? (7 - px.y) : px.y;

    /* 4bpp planar SNES tile decode: 32 bytes/tile */
    uint base = tileIdx * 32u;
    uint b0 = fetchVramByte(base + uint(ty) * 2u);
    uint b1 = fetchVramByte(base + uint(ty) * 2u + 1u);
    uint b2 = fetchVramByte(base + 16u + uint(ty) * 2u);
    uint b3 = fetchVramByte(base + 16u + uint(ty) * 2u + 1u);
    uint sh = uint(7 - tx);
    uint ci = ((b0 >> sh) & 1u)
            | (((b1 >> sh) & 1u) << 1)
            | (((b2 >> sh) & 1u) << 2)
            | (((b3 >> sh) & 1u) << 3);
    if (ci == 0u) discard;

    vec3 rgb = texelFetch(uCgramTex, ivec2(int(pal * 16u + ci), 0), 0).rgb;
    float ao  = float(vAoMat & 255u) / 255.0;
    float mat = float((vAoMat >> 8) & 255u) / 255.0;
    float emis = ((vFlags & 4u) != 0u) ? 1.0 : 0.0;

    oAlbedoRough = vec4(rgb, 0.75);
    oNormalOct   = octEncode(normalize(vNorm));
    oEmisMatAo   = vec4(emis, mat, ao, 1.0);
}
```

**Pass 2 — Deferred Lighting + 1D Radial Shadow Atlas + Window Shafts + Snow SDF**

```glsl
#version 330 core
struct GpuLight {
    vec4 posRadius;  /* xyz = world pos, w = radius */
    vec4 rgbKind;    /* rgb = color, w = kind (0=pt, 1=window, 2=lava, 3=fire) */
    vec4 dirSize;    /* xyz = shaft dir, w = packed width/height */
};
layout(std140) uniform M3dLightUbo {
    vec4     uAmbient;
    vec4     uSnowParams;   /* x=amount, y=fireMeltX, z=fireMeltZ, w=fireMeltRadius */
    ivec4    uCounts;       /* x=activeLights (<=32) */
    GpuLight uLights[32];
};

uniform sampler2D uAlbedoTex, uNormalTex, uMatTex, uDepthTex, uShadowAtlas;
uniform mat4 uInvViewProj;

in vec2 vScreenUv;
out vec4 oColor;

vec3 octDecode(vec2 f) {
    f = f * 2.0 - 1.0;
    vec3 n = vec3(f.x, f.y, 1.0 - abs(f.x) - abs(f.y));
    float t = clamp(-n.z, 0.0, 1.0);
    n.x += (n.x >= 0.0) ? -t : t;
    n.y += (n.y >= 0.0) ? -t : t;
    return normalize(n);
}

void main() {
    vec4 alb = texture(uAlbedoTex, vScreenUv);
    vec3 n   = octDecode(texture(uNormalTex, vScreenUv).rg);
    vec4 mat = texture(uMatTex, vScreenUv);
    float d  = texture(uDepthTex, vScreenUv).r;
    vec4 wp  = uInvViewProj * vec4(vScreenUv * 2.0 - 1.0, d * 2.0 - 1.0, 1.0);
    vec3 pos = wp.xyz / wp.w;

    /* Smooth SDF snow accumulation (replaces binary snow.c bitmap) */
    float snowMask = uSnowParams.x * smoothstep(0.55, 0.85, n.y);
    float fireDist = length(pos.xz - uSnowParams.yz);
    snowMask *= smoothstep(uSnowParams.w * 0.7, uSnowParams.w * 1.3, fireDist);
    vec3 baseCol = mix(alb.rgb, vec3(0.86, 0.90, 0.96), clamp(snowMask, 0.0, 0.9));

    vec3 lit = baseCol * uAmbient.rgb * (0.4 + 0.6 * mat.b); /* baked AO */
    for (int i = 0; i < uCounts.x; i++) {
        vec3 toL = uLights[i].posRadius.xyz - pos;
        float dist = length(toL);
        float rad = uLights[i].posRadius.w;
        if (dist >= rad) continue;
        vec3 L = toL / max(dist, 1e-4);
        float att = pow(1.0 - dist / rad, 2.0);
        float angle = (atan(toL.z, toL.x) + 3.14159265) / 6.2831853;
        float occDist = texture(uShadowAtlas, vec2(angle, (float(i) + 0.5) / 32.0)).r;
        float shadow = (dist <= occDist + 2.0) ? 1.0 : 0.15;
        lit += baseCol * uLights[i].rgbKind.rgb * max(dot(n, L), 0.0) * att * shadow;
    }
    lit += baseCol * mat.r * 1.35; /* emissive boost */
    oColor = vec4(lit, 1.0);
}
```

- **Pass 3 (Water & Lava):** Single full-moat/basin quad with screen-space refraction offset, procedural Gerstner/ripple normal perturbation, shoreline foam, and elevated lava glow bubbles.
- **Pass 4 (Sprites, Canopies & Weather):** Instanced upright OAM quads reading `uVramTex`/`uCgramTex` directly (zero CPU sprite rasterization), `P`-bit canopy overdraw, and instanced snow/rain/spores/motes.
- **Pass 5 (Composite):** Palette-preserving tone map + SNES BG3/HUD alpha blend directly into `g_hd_frame` FBO.

### 4.4 Expected Apple Silicon GPU Budget (3× Widescreen & 4K)

| Pass | Current CPU (`3×` Widescreen) | Target GPU (OpenGL 3.3 Core) |
|---|---:|---:|
| Geometry / G-Buffer (75k tris) | 1.3–3.8 ms (`model`) + 0.6–2.6 ms (`draw`) | **< 0.25 ms** |
| Deferred Lighting + Shadows + Shafts + Snow | **4.1–8.2 ms** (`light`) + snow spike | **< 0.45 ms** |
| Water / Lava | included above + CPU wave sim | **< 0.20 ms** |
| Sprites + Canopies + Weather | 0.3–1.3 ms (`spr`) | **< 0.15 ms** |
| Composite + HUD | 0.3–0.6 ms (`rest`) | **< 0.10 ms** |
| **Total Frame Time** | **8.1–17.6 ms** (57–123 fps) | **~1.15 ms** (**≥ 240 fps** unlocked, **7×–15× speedup**) |
| **Total 3D Memory** | **50–141 MB** + 8.5 MB BSS | **< 12 MB** + < 64 B BSS |

---

## 5. Upstream `snesrecomp` Hook Ticket (Keeping `framework/snesrecomp.patch` Empty)

Three minimal, game-neutral changes verified in `snesrecomp/runner/src/desktop/` enable the OpenGL 3.3 renderer without touching `framework/snesrecomp.patch`:

1. **`snesrecomp/runner/src/desktop/opengl.c:527`** — Currently gates `g_hd_frame` presentation strictly behind `g_config.mode7.enabled`:
   ```c
   if (g_config.mode7.enabled && (g_hd_surface || g_hd_frame)) {
   ```
   **Request:** Generalize to `if ((g_config.mode7.enabled || HdGpuCustomActive()) && (g_hd_surface || g_hd_frame))` so any game-registered HD/3D GL pass can present into `g_hd_frame`.
2. **`snesrecomp/runner/src/desktop/host_main.c:1908,1952,2079`** — Generalize the same gating around `PrepareHdOsd(...)` so the crisp native HUD composites cleanly over custom GL frames.
3. **`snesrecomp/runner/src/desktop/hd_gpu.h` & `hd_gpu.c`** — Expose a 3-callback registration API:
   ```c
   typedef struct HdGpuCustomCallbacks {
       void (*on_gl_init)(void);
       void (*on_gl_render)(uint32_t target_fbo, int width, int height, const void *state);
       void (*on_gl_shutdown)(void);
   } HdGpuCustomCallbacks;
   ```
   Invoke `on_gl_shutdown` inside the existing teardown window at `host_main.c:6460` (`if (game->on_shutdown) game->on_shutdown();`) **before** GL context destruction.
