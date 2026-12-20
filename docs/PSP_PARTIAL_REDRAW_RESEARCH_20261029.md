# Why PSP misses 60 fps, and what helps — 29 October 2026

Research requested by the user ("do some research") after the GBA direct-output
install. Device: RG34XXSP, Mali (kbase) at its 240 MHz `simple_ondemand` floor.
GPU clocks were observed, never changed.

## Sources

- Arm (Peter Harris), scissored FBO updates: regions outside the scissor are
  skipped, rounded to tiles; measure with Streamline.
  <https://community.arm.com/support-forums/f/mobile-graphics-and-gaming-forum/54664/tile-loading-on-fbo-bind-with-scissor-test-enabled>
- Arm forum, rendering part of a frame: the cost of a scissored update is the
  readback of existing contents into tile memory; MSAA surfaces carry an extra
  penalty. <https://community.arm.com/support-forums/f/graphics-gaming-and-vr-forum/4932/render-to-portion-of-a-frame>
- Arm, framebuffer handling (clears/invalidate avoid loads):
  <https://developer.arm.com/community/arm-community-blogs/b/mobile-graphics-and-gaming-blog/posts/mali-performance-2-how-to-correctly-handle-framebuffers>

No public numbers exist for this GPU, so the costs below were measured.

## Method: partial re-render probe (diagnostic, default off)

`SLOT_SCENE_PARTIAL_PROBE=1` (trial `--partial-probe`) runs throwaway passes into
the same scissored region before each breathing redraw, each bounded by
`glFinish`: clear only, the moving item only, all but faded items, moving item
with back faces culled, moving item with a lean lit program, moving item with a
bare texture fetch. The real redraw follows and covers the whole region, so the
frame is unchanged: the probed GBA host route still matched every image exactly
(69 probed redraws). Rows: `<SLOT_SCENE_FRAMELOG>.probe.tsv` with the GPU clock.
Absolute times include one `glFinish` round trip each; compare within a row.

## Results at 240 MHz (medians, generic programs; trial `slotted-ui-20261029-150826-aeccc1`)

| Table | Area | Draws | Clear | Moving item | All but faded | Real redraw |
|---|---:|---:|---:|---:|---:|---:|
| GBC | 42% | 9 | 3.3 ms | 6.4 | 7.3 | 8.7 |
| GBA | 41% | 8 | 3.2 ms | 8.8 | 10.0 | 11.8 |
| PSP | 48% | 19 | 3.4 ms | 10.1 | 16.3 | **18.8** |

Moving item variants (same run): culled back faces GBA 7.8 / PSP 9.0; lean lit
program GBA 7.1 / PSP 6.9; bare texture GBA 6.5 / PSP 6.2 ms.

Findings: the fixed load/resolve cost of a scissored MSAA redraw is ~3.3 ms;
the rest is pixel shading. The scene fragment shader evaluates window, paint, CRT
scanline (`fwidth`/`smoothstep`), cel and hole terms for every pixel and mixes
them away. PSP is worst because its UMD labels are cut-outs (`discard`), which
prevents early depth rejection on Mali, and many overlap in its close view.
GBA's 11.8 ms redraw fits a 60 Hz frame with direct output; PSP's 18.8 ms cannot.

## What was tried

| Change | Pixels | Effect |
|---|---|---|
| Skip the hidden TV paint (diagnostic) | n/a | UI CPU 1.88 -> 0.79 ms; PSP fps unchanged. Reverted. |
| **Plain programs** for the common draw state | identical on the host (every route + PSP route); on the device at most 1–2 of 255 in a few hundred pixels | First version (labels still generic): redraw GBA 11.8 -> 10.1, GBC 8.7 -> 7.5, PSP 18.8 -> 16.3 ms. Final version: **PSP 43.3 -> 58.9 fps**. |
| Cut-out labels blended with 0/1 alpha instead of `discard` | **not identical** (4 of 10 PSP images, up to 19,794 px: a label's cut-away part covers other UMDs) | Rejected. Evidence in `build/sbc-performance-20261029-plain-shader/rejected-blended-cutout/`. |

The plain programs drop only terms whose weight is exactly 0 for that draw state
(realistic style, no paint colour, not a screen or hole, full texture window),
keeping every remaining expression, including `mix(shade, 1.0, uUnlit)`, as in the
generic program. `SLOT_SCENE_SHADER=generic` (trial `--scene-shader generic`) is
the same-binary reference.

The first plain version excluded unlit draws, so every label (labels are drawn
unlit), including PSP's cut-outs, still used the generic program; it cut redraw
time 13–15% but left PSP at 43.5 fps. The final version also serves unlit draws
(keeping the `uUnlit` mix), so labels and cut-outs use the plain build too.

## Device results for the final candidate `9b34d5ac...`

ARM `9b34d5ac7853599ce095c4ee0a70af1f30c26c03cc0ae5575b1d2c27793a6d76`, host
`70b701436ce79bb570528e4a97127df0ba6a221879c7519cf9463ac9236bf58f`. Same binary,
full motion + CRT, Old TV, GPU at 240 MHz, two 12 s samples per table:

| Programs | GBA fps | PSP UMD view fps | PSP p95 |
|---|---|---|---|
| generic (`--scene-shader generic`), `slotted-ui-20261029-160838-15a11c` | 59.40 / 59.40 | 43.34 / 43.32 | 33.8–34.0 ms |
| **plain (default)**, `slotted-ui-20261029-160319-d1bff0` | 59.57 / 59.57 | **58.82 / 58.90** | **17.1–17.3 ms** |

Pixels: host renders are bit-identical on every route (138 images, including a PSP
UMD route added for this check). On the device the Mali compiler rounds the leaner
program marginally differently: reduced-motion screenshots plain vs generic differ
in 186 (GBA), 106 (NDS) and 8 (PSP) pixels by **at most 1 level of 255**; SNES
differs by at most 2 levels except its status line, whose battery/clock had
changed between the two captures. Invisible, but not bit-exact on hardware.

Validation trial `slotted-ui-20261029-162342-bd33f5` (plain, default settings):
home/GBC 59.57, five quiet-menu intervals ~9.97 fps, modal/notification wake,
held input 59.55 fps, two real GBC launches/returns exactly once, 6,417 frames
prepared once with zero paint-time preparation. Every trial in this research
(probe 1–3, four perf runs, two screenshot runs, validation) is COMPLETE with clean
336 data + 3,470 runtime audits and the installed `dfec1585...` restored.

Installed at the user's request (29 Oct, transaction
`slotted-plain-shader-20261029-172645-568947`, audit clean, preferences preserved):
`build/slotted/releases/room-review-20261029-plain-shader/` (installed state + home screenshot).
Evidence: `build/sbc-performance-20261029-partial-probe/`,
`build/sbc-performance-20261029-plain-shader/`.

## Remaining

- PSP still shows ~8 missed frames per 12 s (58.9 fps); the other tables ~0–2.
- Further headroom, if wanted: back-face culling of closed meshes (~1 ms on the
  moving item) and geometry-cut UMD windows instead of `discard`; both change
  pixels slightly or need per-asset checks.
