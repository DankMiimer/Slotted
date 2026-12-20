# Game-return timeline — 29 October 2026

Analysis only; no runtime change. Source: the first real GBC launch/return of
validation trial `slotted-ui-20261029-062753-932f38` (candidate `dfec1585...`,
full motion, Old TV home, GBC/PVM room), `stream.tsv.decode.tsv` and
`stream.tsv.startup.tsv` from `build/sbc-performance-20261029-gba-partial/on/`.

## Two clocks in the traces

Decode milestones (`monotonic_ms=`) use `steady_clock` (CLOCK_MONOTONIC). Startup
spans (`start_ms`) use `SDL_GetPerformanceCounter()`, which SDL2 bases on
CLOCK_MONOTONIC_RAW on Linux. They drift: within one frontend process the room log's
`monotonic_ms - ticks` fell 3.2 ms over 61 s (~52 ppm). After ~4.6 h of device
uptime the spans read ~0.76 s late. All three decode workers appear to start
"758 ms" after `return-begin`, although the queue reported two running decodes
3 ms after it; the gap is clock skew, not a gate. Align the two files (for example,
log both clocks at one milestone) before using cross-file intervals.

## Corrected timeline (milliseconds after `return-begin`)

| Interval | Time | What happens |
|---|---:|---|
| 0 -> 1,377 | 1.38 s | Frontend re-initialises after the emulator; three workers decode PVM albedo-00/01/02 (0.74–0.89 s each), GBC housing (0.52 s), shell, labels. |
| 1,377 -> 2,749 | 1.37 s | Room open: eight takes. The large 4096² uploads are spaced ~200–340 ms apart on the GL thread. Open waits for PVM albedo-03 (decode 1.32 s, ready ~+2,060) and the table (queued after all TV images; its worker sat idle ~290 ms first, apparently until uploads released byte budget, 244 of 256 MiB reserved at open; ready ~+2,394). |
| 2,749 -> 3,149 | 0.40 s | Labels, remaining work and the first submitted room frame. |

Earlier five-return medians: preparation hook -> first native frame 3.12 s;
emulator exit request -> native frame ~4.9 s (`RETURN_ASSET_INCREMENT_20261028.md`).

## Measured return steps (follow-up, same day)

A default-off trace (`<SLOT_SCENE_STREAMLOG>.return.tsv`, steady clock like the decode
log) now marks every step of the frontend's return (`FileData::launchGame`,
`Window::init`) up to the first room frame. Device trial
`slotted-ui-20261029-181300-30f793`, two real GBC returns:

| Step | ms |
|---|---:|
| `game-end` script event | 68–75 |
| Renderer re-init | 207–242 |
| Input re-init | 97–100 |
| `ResourceManager::reloadAll()` (UI textures/fonts) | 733–762 (533 CPU) |
| Volume/audio re-init | 199–208 |
| Room open (texture takes/uploads) | 1,370–1,400 |
| Labels | 220–235 |
| First room frame | ~180 |
| **Game ended -> first room frame** | **3,165–3,197** |

Emulator kill -> game ended adds 1.67–1.92 s (emulator shutdown; outside the frontend).

## Experiment: upload during the frontend's re-init (kept, default off)

`SLOT_SCENE_RETURN_UPLOAD=on` (trial `--return-upload on`): once the renderer is back, a
worker on the existing shared upload context takes each return texture as its decode
finishes (new `DecodeQueue::takeReady`, no foreground priority), uploads it with
`image()`'s exact calls/parameters into a pool the room adopts when it opens. Host: 138
images identical; the return routes adopted 6–7 uploaded textures. Device, same binary,
four real GBC returns each (`slotted-ui-20261029-183810-087428` off,
`-184320-4c2636` on): room open **1,384 -> 944 ms**, all 8 textures adopted, play counts
exactly once, but **game ended -> first room frame 3,176 -> 3,143 ms** (median). The
uploads compete with the re-init for the four cores (`reloadAll` 0.75 -> 0.95 s, audio
0.2 -> 0.36 s) and the last texture still waits for its PNG decode (~2.3 s). Kept but
off by default; worth enabling once decoding costs less.

## What this implies

- During a return the four A53 cores are saturated: ~5.3 s of PNG inflate for the
  room's 4096² textures, ~1.4 s of driver upload work and ~0.9 s of frontend re-init.
  Re-ordering that work saves at most ~0.1–0.2 s. A real cut needs less decode CPU:
  a faster lossless PNG decoder for the same files (for example Wuffs, roughly twice
  libpng's speed; new third-party dependency, Apache-2.0), or faster-decoding sidecars
  validated by file metadata instead of re-hashing (more storage on the SD card).
  Both are the user's call.

## Decoder benchmark on the handheld (research only, nothing installed)

`build/sbc-performance-20261029-return-trace/decoder-bench/` (cross-built, run from
`/userdata/system/slot-dev/decoder-bench`, reading the installed textures; ES running).
Wuffs `0.4.0-alpha.12+4048.20261020` (Apache-2.0, `wuffs-v0.4.c` SHA-256
`458066457347bd6d9bc3c906aa8292bea4488577727569ddd9436fdd89d5f04d`), three runs each:

| Texture (real format) | SDL_image (frontend path) | Wuffs | Pixels |
|---|---:|---:|---|
| `pvm/albedo-03.png` (PNG RGBA 4096²) | 1,033–1,040 ms | 594–602 ms | identical |
| `consoles/gbc/model.albedo.png` (PNG RGBA 2048²) | 379–395 ms | 206–210 ms | identical |
| `pvm/albedo-00.png` (actually JPEG) | 569–611 ms | not decoded (JPEG module off) | — |
| `wooden-table/albedo-00.png` (actually JPEG) | 639–642 ms | not decoded | — |

Several `.png` room textures are JPEG files (`pvm` albedo-00/01, `wooden-table`,
`panasonic` albedo-00/01); SDL_image decodes them by content. For true PNGs Wuffs is
~1.7–1.9x faster with byte-identical RGBA. For the GBC/PVM return that would remove
~1 s of the ~4.3 s decode CPU (estimate: first room frame ~0.3–0.5 s sooner, more with
the uploader on). JPEG decoding would stay on SDL_image to keep pixels identical.

## Earlier notes

- Decode CPU is ~5.3 s for this room (PNG inflate of 4096² RGB/RGBA on the A53
  cores). With three workers it is mostly hidden behind frontend re-init, except
  for the two slowest images the open needs last.
- The open's own critical path is serialized large uploads (~1.2 s), which cannot
  start before the frontend's GL context is back.
- Candidate directions, each needing its own measured pair: decode in the open's
  take order with the largest/slowest images first; start uploads as soon as the
  context exists; progressive residency (open with the already-decoded smaller mip
  levels, then add level 0 in bounded per-frame steps). Progressive residency
  changes transient pixels in close-up views and needs the user's agreement; the
  earlier QOI sidecar did not help end to end because it hashed both the source PNG
  and the payload on every load (doubling SD reads).
