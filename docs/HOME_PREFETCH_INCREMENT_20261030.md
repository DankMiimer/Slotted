# Prepare the focused home console's room — 30 October 2026

Plan goal 1 (long loading between tables). Implemented, host-tested, device-tested and
**installed** at the user's request: transaction `slotted-home-prefetch-20261030-002327-89f415`
replaced `b1b07a5b...` with `8d25d260...`. The audit was clean (336 + 3,470) and theme, TV,
motion and home console were preserved. `frontend-Slotted.json` now points to this build;
the previous record is `frontend-Slotted-font-copy.json`.

## Cause

After boot, pressing A on the home console prepared that console's room cold. For your
GBA home console on the PVM TV this means decoding and uploading four 4096² TV textures,
the wooden table and the console: about 5.5 s. A press took 9.9 s to settle (with the
~3.5 s flight). Neighbour rooms were already prefetched once a room opened, and home
after a game, but nothing prepared the console focused on home.

## Change

- `SlotHome::prepareFrame`: once home is ready and the console focus has rested for 1 s,
  the stream prefetches that console's room. It uses the existing bounded prefetch:
  - up to 3 queued jobs
  - LRU of 3 cores with home protected
  - real memory pressure still evicts
  - a request for the same room awaits the prefetch
  - a request for another room supersedes it

  `SLOT_SCENE_HOME_PREFETCH=0` (trial `--home-prefetch off`) is the reference.
- `SlotPresentation::prefetchTable` derives the same core key as `tabletop()`. Its layout
  and TV file probes run on a short-lived thread (strings only). The first version probed
  on the main thread, where one `open()` on a busy SD card blocked rendering for **17 s**
  (stall sampler, trial `v1-on-1`).
- `slot_tabletop_prefetch` now returns whether the room is queued, so a full queue is
  retried on a later frame.
- Prefetch uploads of large images go in ~4 MB row stripes, each after a later reused frame
  (`paceUpload`, prefetch jobs only). Mipmaps are generated after the last stripe.
  `SLOT_SCENE_UPLOAD_STRIPES=0` (trial `--upload-stripes off`) makes one call per image.

## Pixels

Host fixture, against the installed build's captures:

- 186 images exact over nine runs: flow, travel, launch, pool, GBA, reduced 4:3
- flow with the prefetch off; travel and pool with the stripes off
- the travel and pool routes open a room prefetched in stripes (`gba|pvm`)

## Device (same binary `8d25d260...`, protected trials, one run each)

Startup at home on GBA (Old TV, full motion). Rest 10 s, press A, B back home, repeat.

| | Off (`slotted-ui-20261030-001649-212f3f`) | Prefetch (`-001236-6c0560`) | **Prefetch + stripes** (`-000753-16f2bf`) |
|---|---:|---:|---:|
| First GBA open, press -> settled | 9.88 s | 4.86 s | **4.70 s** |
| Second open (cached either way) | 3.47 s | 3.49 s | 3.53 s |
| Room frames > 50 ms while the GBA room prepares | 12, max 114 ms, during the lift after A | 6, max 119 ms, at home | 6, max 102 ms, at home |

- The preparation blips move from the departure lift to the home idle, and there are half
  as many. They come once per uncached room you rest on.
- Each remaining ~100 ms blip is the allocation of a 64 MB texture (`glTexImage2D` without
  data). The paced stripes after it stay under ~40 ms. The stripes' gain is small (worst
  frame 119 -> 102 ms, one run each).
- The first prefetched open is still ~1.2 s slower than a cached one: 315 ms of cartridge
  labels and the destination's first mesh warm-up.
- Every trial COMPLETE with clean 336 + 3,470 audits and `b1b07a5b...` restored. No stall
  samples in the final build.

## Builds

- ARM `8d25d260cf3ef804ddb082a9f701a1ca5b835bf66b4f779ffec67d83f13aa8c3`
- host `4aa680d986fc6a85a6f397bf9c44379bf83caf954e0542058dcf5f574be80ce4`

Python suite passes. Release `build/slotted/releases/room-review-20261030-home-prefetch`
keeps the 12 authored profile hashes. Evidence: `build/sbc-performance-20261029-home-prefetch/`
(first version under `v1-*`).

## Also measured this round (no change kept)

- Return uploader re-tested on the font-copy build (`build/sbc-performance-20261029-uploader/`):
  still slower (2,946 vs 2,805 ms game ended -> first room frame); it stays off.
- Game exit: each 4096² room texture's `glTexImage2D` costs 180–273 ms of driver CPU, and
  `glGenerateMipmap` only 4–11 ms. That serial upload chain (~1.3 s) is now the floor after
  decoding. Shortening it means smaller textures (a quality change) or parallel driver uploads
  (untested).
- The device reports no battery current (AXP2202: no `current_now`), so power can only be
  compared by CPU time.
