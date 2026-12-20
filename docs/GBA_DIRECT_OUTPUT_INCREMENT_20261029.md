# GBA 60 fps: direct scene output — 29 October 2026

Implemented, host-tested, device-tested and **installed** (29 Oct, at the user's
request): binary-only transaction `slotted-gba-direct-20261029-135000-9d66f3`
replaced ax `a1780e4a...` with `dfec1585...`; 336 data + 3,470 runtime files audited,
nothing changed or new; TV/motion/home preferences preserved; ax retained for
rollback. Models, textures, cameras, authored profiles, breathing motion and launch
ownership are unchanged.

## Cause

The RG34XXSP GPU (Mali, `mali_kbase`, `simple_ondemand`, 100 ms polling, OPPs
240/336/420/504/600/696 MHz) spends most of every view at its **240 MHz floor**
(1 Hz samples, earlier attribution trials: home/GBC/GBA/menu alike). Temperatures
stayed ~53 C, so this is DVFS, not thermal throttling. Home and GBC fit a 16.7 ms
frame at 240 MHz; GBA did not.

In full motion the selected cartridge breathes. About 1 frame in 3 then re-renders
the moved region (`partialScene`). On GBA's tight cartridge camera that region is
large: host counters show **10 draws, 26,485 triangles, 40.7% of the frame** per
partial re-render (device log: 41.2%). At 240 MHz each such frame missed vsync:
~37 of 92 frames per 2 s at ~45 fps. Missed frames add idle time, which keeps the
governor at its floor. Evidence:

- Same route with **reduced motion** (no breathing, 0/120 re-renders): GBA
  **59.57 / 59.57 / 59.49 fps**, p95 17.1 ms, GPU at 240 MHz throughout
  (`slotted-ui-20261029-055530-779a8a`).
- GBC re-renders as often (~36–40/120) at 59.6 fps; its partial region is smaller.

Geometry is not the limit (26k triangles); per-frame fill/bandwidth is.

## Change

`SlotTabletop.cpp::submit()`: when no live screen is in view and the cached scene
holds no screen holes, the composite pass would be an exact copy of the scene buffer
with alpha already opaque. The frame now returns the scene buffer itself and skips
the composite (full-screen copy, screen blends and full-screen alpha fix-up). The
scene texture is switched to linear filtering while handed out (the frontend may
scale it) and back to nearest before the composite's texel-centre copy. Holes are
tracked across partial renders (only a full render clears them). The existing
EGL fence hand-off already orders the owner's sampling of frame N before the scene
context's writes in frame N+1, exactly as for the composite target.

`SlotRoomHost.cpp::quad()`: the room frame is drawn without blending (ONE/ZERO;
the GLES20 renderer then disables blending). With the composite's opaque alpha this
is bit-identical; for the direct path it removes any dependence on alpha.

`SLOT_SCENE_DIRECT=0` always composites (A/B only); trial option
`--scene-direct on|off` (validated, recorded as `scene_direct`). The optional frame
log adds `partial redraws: draws/triangles/area` and `output: direct n/m` lines; no
work is added without `SLOT_SCENE_FRAMELOG`.

## Host evidence

ARM `dfec1585fe40d4763c84d4dfd5b2d6fd4b75ca276642df70b0fd4d41a1e9f29c` (pin
`4041b56...`, GCC 13.3, 30 verified inputs), host
`12b5a6e9714bde78cf7dcff012b956edeb42b4630534e4e886b1eb678c774667`.

- **78/78 exact native images** against the TV-preparation candidate: flow 30,
  PVM travel 22, launch 10, pool 16; matching launches, zero GL errors. Direct
  output was used in 1,101/2,520, 1,410/2,280, 635/960 and 2,155/3,120 logged frames.
- GBA full motion (10 images) and reduced-motion Panasonic 640x480 (30 images):
  identical with `SLOT_SCENE_DIRECT=0` vs on in the same binary, and identical to
  the prior candidate's captures. Off mode used direct output in 0 frames.
- Python discovery suite: 44 run, 1 skipped, passing (includes the new option checks).
- After the PSP diagnostic was reverted, the final host binary
  `5e84617d52d01862dcff4934d212bbcced8303648fee7d4151223b9038144f85` again matched
  the direct-output captures exactly (flow/travel/launch/pool/GBA, 88 images).
  Owned-source manifest (10 files) and unchanged authored-profile hashes:
  `build/sbc-performance-20261029-gba-partial/owned-source-manifest.json`.

## Device evidence (protected trials, all COMPLETE, clean 336 data + 3,470 runtime audits)

Same binary, full motion + CRT, Old TV, GBC home console, three 12 s GBA samples:

| Run | Session | Direct | GBA fps (3 samples) | p95 |
|---|---|---|---|---|
| off-1 | `slotted-ui-20261029-061718-182ae4` | off | 52.76 / 46.38 / 46.85 | 33.6–33.8 ms |
| on-1 | `slotted-ui-20261029-062213-d7b4c1` | on | **59.49 / 59.32 / 59.41** | 17.2 ms |
| on-2 | `slotted-ui-20261029-063455-5aac8d` | on | **59.57 / 59.57 / 59.49** | 17.1–17.3 ms |
| off-2 | `slotted-ui-20261029-063953-9770c6` | off | 51.68 / 46.11 / 45.99 | 33.7–34.0 ms |

The second pair ran in reverse order. In samples 2–3 of every run the GPU stayed at
240 MHz for all twelve 1 Hz readings (first samples include the 420/696 MHz ramp
down after travel). On-1's frame log shows the same breathing load (37–43 partial
re-renders per 120 frames, 10 draws / 26,485 triangles / 41.2% area) with every
frame direct. Summary: `build/sbc-performance-20261029-gba-partial/gba-pair-summary.json`.

### All-tables sweep

`slotted-ui-20261029-064512-f1d66a` (direct on): from GBC, R2 through every modelled
table; each settles, breathes 4 s, then 8 s are sampled at the governor's own clock.

| Table | fps | p95 | GPU readings |
|---|---:|---:|---|
| GBC | 59.44 | 17.05 ms | 240x6, 420x2 |
| GBA | 59.57 | 17.12 ms | 240x8 |
| NDS | 59.56 | 17.07 ms | 240x8 |
| **PSP** | **43.62** | **33.80 ms** | 240x7, 420x1 |
| PICO-8 | 59.57 | 17.06 ms | 240x8 |
| Home (in the R2 cycle) | 59.57 | 17.41 ms | 240x8 |
| NES | 59.57 | 17.22 ms | 240x8 |
| Mega Drive | 59.57 | 17.32 ms | 240x8 |
| GB | 59.57 | 17.01 ms | 240x8 |
| SNES | 59.57 | 17.41 ms | 240x8 |
| PSX | 59.57 | 17.37 ms | 240x8 |
| N64 | 59.57 | 17.24 ms | 240x8 |

PSP's UMD view is already direct (100% of frames) but its breathing redraw is
heavier: ~21 draws (overlapping faded UMDs are drawn twice), ~43k triangles,
**48% of the frame**, ~33 of 86 frames per 2 s, each missing vsync.

### PSP follow-up: hidden-TV paint is not the limit (negative result, reverted)

A diagnostic build (`2f1f4326...`, evidence `build/sbc-performance-20261029-tv-hidden/`)
added a default-off `SLOT_ROOM_TV_SKIP=1` that skipped the 640x480 TV/UI paint while
the previous room frame showed no screen. Same binary, PSP UMD view, direct on:
TV painted **50.05 / 43.73 / 43.58 fps** (`slotted-ui-20261029-065723-064a16`) vs
skipped **49.70 / 43.34 / 43.63 fps** (`slotted-ui-20261029-070231-fc1c5f`), both
COMPLETE/clean. UI CPU fell 1.88 -> 0.79 ms per frame (~4 points of one core), but
fps did not move: PSP's partial redraw itself overruns the frame at 240 MHz. With
the switch unset the diagnostic build matched the direct-output captures exactly
(88/88 images). The switch and its trial option were removed again; the final
source is the direct-output change only. Rebuilt ARM `cc6100f5...` differs from the
validated `dfec1585...` only in the embedded build time string and ELF build ID
(25 bytes).

Validation trial `slotted-ui-20261029-062753-932f38` (direct on): home 59.57 fps,
GBC 59.57, five quiet-menu intervals ~9.97 fps at ~19.4–23.0% of one core, posted
modal/notification 59.6 fps then quiet again, held input 59.58 fps, input-to-room
0.6–1.9 ms, two real GBC launches/returns with exactly-once play counts and idle
resumed after each. 6,465 frames: one preparation each, zero paint-time preparation.

## Limits

- PSP's cartridge view still misses 60 fps at the GPU floor (above).
- Views where a TV or handheld screen is visible still composite (home, TV and
  console views); the sweep covers each table's arrival view only, not every
  authored camera.
- GPU clocks are observed, never changed. No battery measurement; fewer GPU passes
  per frame is expected, not measured, to help power.
- Not installed; ax remains the device frontend.

## Next

- PSP UMD breathing at the GPU floor needs a cheaper partial redraw. Bit-exact
  options look exhausted at this level; the candidates change pixels or look and
  need the user's choice: a layered redraw (static scene without the breathing item,
  then the item and faded items in front), which can shift anti-aliased edge pixels
  slightly; a subtler/less frequent PSP breathing; or a different PSP cartridge
  camera (user-authored). Keep GPU clocks untouched.
- Game return is the larger user-facing gap: see `RETURN_TIMELINE_20261029.md`
  (frontend re-init ~1.4 s, serialized 4096² uploads ~1.1 s).
- Installed state: `build/slotted/releases/room-review-20261029-gba-direct/`
  (`installed-state.json`, `installed-home.png`).

Evidence and helpers: `build/sbc-performance-20261029-gba-partial/`.
