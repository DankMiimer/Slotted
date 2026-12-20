# Faster font reload after a game — 29 October 2026

Part of the game-exit work (`docs/RETURN_TIMELINE_20261029.md`). Implemented, host-tested,
device-tested and **installed** at the user's request: transaction
`slotted-font-copy-20261029-225334-cd508d` replaced `846f59ed...` with `b1b07a5b...`. The
audit was clean (336 + 3,470) and theme, TV, motion and home console were preserved.
`frontend-Slotted.json` now points to this build; the previous record is
`frontend-Slotted-wuffs.json`.

## Cause

After a game, `ResourceManager::reloadAll` took 0.70–0.79 s, 96% of it in 21 fonts.
`Font::rebuildTextures` re-rasterised every glyph with FreeType and uploaded each one with
its own `glTexSubImage2D`. Composing each texture in memory and uploading it once (first
attempt, `compose-on-1`) saved only ~50 ms: FreeType rasterisation dominates (reload CPU
~570 ms).

## Change (`apply.py`: `Font.h`, `Font.cpp`)

- Each `FontTexture` keeps a CPU copy of its alpha (`slotAlpha`). `getGlyph` writes the same
  tightly packed rows into it when it first uploads a glyph.
- `rebuildTextures` uploads each copied texture with one `GL_ALPHA` `glTexSubImage2D` and no
  FreeType. It then sends that texture's last glyph (in the stock loop's order) once more
  through `Renderer::updateTexture` with the same bytes. That way the renderer's record of
  the texture (type, last update size) ends exactly as before.
- Stock path kept for any texture that has a glyph without a bitmap or outside its texture,
  and for everything under `SLOT_FONT_BATCH=0` (trial `--font-batch off`, the same-binary
  reference). Only compiled with `USE_OPENGLES_20`.
- Cost: RAM equal to the font textures. Measured on the host fixture: 2.3 MB for 18 fonts
  (23 textures). The device has 21 fonts, so about the same, held while a game runs.

## Pixels

Host fixture, against the installed build's captures:

- launch route (which rebuilds 18 fonts after its game return): 10 images exact
- GBA route: 10 images exact
- launch route with `SLOT_FONT_BATCH=0`: 10 images exact
- no GL errors in any log

The first compose attempt uploaded `GL_LUMINANCE_ALPHA`, but under `USE_OPENGLES_20`
font textures are `GL_ALPHA`. That made all text vanish after the return, and this
check caught it.

## Timing (same binary `b1b07a5b...`, protected trials, four real GBC game exits each)

| Median | Copies off (`slotted-ui-20261029-213135-9b3147`) | **Copies on** (`-212705-3282e6`) |
|---|---:|---:|
| Resource reload | 746 ms | **106 ms** |
| of which fonts | 719 ms | **66 ms** |
| Game ended -> first room frame | 3,090 ms | **2,824 ms** |
| Emulator kill -> first room frame | 4,853 ms | **4,637 ms** |

The room open now starts ~0.4 s sooner, but only ~0.25 s of that reaches the first frame:

- Audio init waits longer: 300–380 ms instead of ~140 ms, at the same CPU (~90 ms). It is
  waiting on something outside the frontend once the emulator has gone.
- The decode-bound room open has less of a head start: 1.41 s instead of 1.26 s.

All 8 launches counted exactly once. Both trials COMPLETE with clean 336 + 3,470 audits and
`846f59ed...` restored.

## Builds

- ARM `b1b07a5b88acca9dceae3f12ef5687f3d1e4406a517f7531b17b1951c9a0f7cf`
- host `87df6f188724727561a0b6a82130bf9134a693bb9cb41d7846f8938464d4d768`

The Python suite passes. Release folder `build/slotted/releases/room-review-20261029-font-copy`
keeps the 12 authored profile hashes unchanged. Evidence: `build/sbc-performance-20261029-font-batch/`.

## Next

- Audio re-init after a game (`volume-audio-init`) now sits in the critical path.
- The JPEG room textures still bound the room open.
