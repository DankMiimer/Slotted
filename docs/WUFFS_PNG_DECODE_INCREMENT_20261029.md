# Faster PNG texture decoding with Wuffs — 29 October 2026

Added at the user's request ("Yes, add Wuffs"). Implemented, host-tested, device-tested
and **installed** at the user's request (transaction `slotted-wuffs-20261029-201529-ae373e`,
`9b34d5ac...` -> `846f59ed...`, audit clean, preferences preserved).

## Change

- Vendored, unmodified: Wuffs `0.3.6+3407.20261020` (stable line, Apache-2.0)
  `tools/frontend/overlay/es-app/src/components/third_party/wuffs/wuffs-v0.3.c`
  (SHA-256 `8295f8cc851c6bc8bf6bd1720623372c6983a8c6dbd2875c5aace259d4b3c5d3`) with
  `LICENSE-APACHE` and a provenance README; credited in `CREDITS.md`; the candidate
  source export carries the licence (`package_candidate.py`).
- `SlotPngDecode.cpp` (new `ES_SOURCES` entry in `apply.py`): only 8-bit RGB/RGBA PNGs
  without `tRNS`, decoded straight into an SDL `RGB24`/`RGBA32` surface with SDL's own
  pitch (RGB via Wuffs' BGR output, swapped in place). Every other file — JPEGs named
  `.png`, palette, grey, 16-bit, `tRNS` — and any Wuffs error keep the SDL_image path.
- `decodeImage()` tries it first; `SLOT_SCENE_PNG_DECODER=sdl` (trial `--png-decoder sdl`)
  is the same-binary reference.

## Pixels

- Device, all **80** true-PNG textures in the installed theme (tabletop, consoles,
  local models): Wuffs RGBA output byte-identical to SDL_image's, summed decode
  9.06 -> 5.92 s (1.53x). Largest: tv-stand 1,622 -> 965 ms, table 1,333 -> 915,
  PVM albedo-03 1,039 -> 603, GBC housing 400 -> 212.
- Host: every route (flow, travel, launch, pool, GBA, reduced 4:3) and the PSP UMD
  fixture route match the installed build's captures exactly (138 images); SDL mode too.
- Device screenshots, same binary, reduced motion (`slotted-ui-20261029-195129-70958d`
  SDL, `-195632-1ef06d` Wuffs): GBA, NDS and PSP views **bit-identical**; SNES differs only
  in its status line region (battery/clock changed between the captures).

## Timing (same binary, protected trials, four real GBC game exits each)

| Configuration | Game ended -> first room frame (median) | Room open | Startup open / to first frame |
|---|---:|---:|---:|
| SDL_image (`slotted-ui-20261029-193535-919cc5`) | 3,144 ms | 1,362–1,375 | 2,258 / 2,579 ms |
| **Wuffs** (`-194031-378dc4`) | **3,094 ms** | 1,264–1,298 | **1,608 / 1,916 ms** |
| Wuffs + return uploader (`-194536-e1578f`) | 3,008 ms | 715–884 | 1,598 / 1,901 ms |

Startup's first room frame is **~0.66 s sooner** (the Old TV's textures are true PNGs).
Game exits gain only 50 ms: that room's slowest textures (PVM albedo-00/01, the wooden
table) are JPEG files, still decoded by SDL_image. The uploader adds ~86 ms here (one
run each) and stays off by default. All 12 game launches counted exactly once; every
trial COMPLETE with clean 336 + 3,470 audits and `9b34d5ac...` restored.

## Builds

ARM `846f59ed0787243c5c70551da49ada639d294c4b708ee37109aa07a99aa90f76`, host
`2c2d7390fb59e4beb949276d08f8fdcfabb3d6f81234bbed30837badc7e15fdf`. Python suite passes.
Evidence: `build/sbc-performance-20261029-wuffs/`, benchmark in
`build/sbc-performance-20261029-return-trace/decoder-bench/`.

## Next

- Game exits are now bound by the JPEG textures and the frontend's own re-init. Wuffs
  0.4 (alpha) adds a JPEG decoder; it would need the same byte-identity proof against
  SDL_image's libjpeg output before use.
- Publishing to the public repository must carry the Wuffs licence file.
