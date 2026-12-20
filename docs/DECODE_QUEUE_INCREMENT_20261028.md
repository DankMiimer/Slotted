# Bounded decode increment — 28 October 2026

Status: implemented, host-tested and temporarily device-tested, with clean recovery audits.
The installed frontend remains ax. No permanent installation or publication.
This follows `TEXTURE_RESIDENCY_INCREMENT_20261028.md`.

## Change

Startup and game-return preparation previously launched one `std::async` thread
per prepared texture and label. All completed surfaces could remain alive until
their upload or disposal. The first diagnostic game return reached **273,482,368
bytes (260.8 MiB)** of tracked output surfaces before reopening the scene.

`SlotDecodeQueue.h` now supplies a CPU-only queue with up to three workers (one
CPU core is left for the frontend where the core count is known), bounded byte
reservations, path deduplication and foreground priority. A claimed surface keeps
its byte reservation until GL consumes its client pixels. If speculative ready images fill
the budget and a different image is requested, they can be discarded/requeued;
the requested image cannot be starved by those optional results. Cancellation
joins running decodes and frees unclaimed results. Decoder errors propagate to
the existing scene error path. Leases may outlive the queue safely.

Prepared models and labels share the same queue across scene opening and the
first item synchronisation. Allowances are **256 MiB at >=1.5 GiB RAM, 64 MiB at
>=768 MiB RAM, and 32 MiB below that**; an unknown RAM size uses 64 MiB. These
allowances concern decoded output surfaces and reservations. SDL_image's internal
scratch allocations, mesh buffers and GPU allocations are separate.

An initial 128 MiB high-RAM profile reduced tracked outputs from 260.8 to 100.8
MiB, but two same-binary pairs showed a repeatable ~0.5–0.7 second game-return
penalty. It is not the adopted high-RAM default. The adopted 256 MiB profile
preserves observed latency while reducing peak outputs. Smaller-RAM profiles remain 32/64 MiB;
their policy checks do not establish physical acceptance on those devices.

`SlotImageFootprint.h` forecasts worst-case RGBA output size from PNG/JPEG
headers, with bounded JPEG metadata scanning. SDL_image still performs every
decode and the same RGB24/RGBA32 conversion. Unknown, oversized or unforecastable
images load through that decoder synchronously after speculative work is stopped;
full source resolution and accepted formats remain available. No image was
converted, downscaled or replaced.

Streaming also checks the next image's forecast before decoding ahead, correcting
the former 64 MiB threshold's one-image overshoot. Header I/O and decoding happen
outside the stream mutex. The temporary `--decode-queue bounded|legacy` option
allows one-binary A/B trials and verifies binary capability before device mutation.

Optional tmpfs diagnostics track live/peak output bytes, reservation peaks, worker
counts and monotonic milestones. The first native scene-frame marker records a
prepared/submitted scene, not the exact display presentation instant. Library
scanning, scene opening and game-return preparation are timed separately. Existing
controls, cameras, authored layouts, model quality and firmware power policy remain
unchanged.

Client pixels are freed immediately after `glTexImage2D` consumes them, allowing
another decode during mipmap work. Ordinary startup profiling records command
submission without adding per-image `glFinish` calls. An explicit diagnostic
`SLOT_SCENE_OPEN_SYNC=1` retains the old completion timing when needed. Full GPU
publication/warm-up/context-handoff barriers remain in place.

## Verification

Final ARM64 candidate:
`b08c2bcde21322afb01006dabece2432e6bc0676777c93859b723128bb6d60a4`.
SDK `/home/mads1/slotted-asset-pool-20261028`, source pin
`4041b56a714265de81de8165b34fbd10f313a891`, GCC 13.3, 30 verified inputs.

Host binary:
`28899b969893c4f99feba25de0c6dda45d27e8a4597c0c4b86237c390b699ca6`.
The final profile passes four full-motion/CRT scenarios with **78 exact RGB image comparisons,
no masks, zero GL errors**, with matching launch records. Captures:
`/home/mads1/slotted-decodes-native-profile-20261028`. Earlier 128 MiB variant
captures remain in `/home/mads1/slotted-decodes-native-20261028` and
`/home/mads1/slotted-decodes-native-final-20261028`.

`run_room_checks.sh` passes queue admission/backpressure, foreground priority,
consumer lifetime, cancellation races, decoder failure and stress checks; PNG,
baseline/progressive JPEG, truncation and invalid-header forecast cases; RAM
profiles; and the prior room/controls/world tests. AddressSanitizer and
UndefinedBehaviorSanitizer pass the queue stress/race suite. **87 Python tests**
pass for native fixtures, trial validation, publication, editor and uploads.

The first legacy reference transaction `slotted-ui-20261028-031255-3c27db` was
stopped by a checker assumption: it required a new GBC request after return, while
the frontend correctly reopened GBC directly and emitted generation-0 `settled`.
It is **not counted as acceptance**. The corrected checker accepts a fresh
settled/items marker from the new log segment. That failed-check transaction
restored 336 data + 3,470 runtime files with empty changed/new audits and restored
ax. Two initial long SSH-command dispatches also closed before running the
checker; the checker is now copied as a small file and invoked by path.

Evidence and narrow source copies/diffs/manifests:
`build/sbc-performance-20261028-decodes/`. No cleanup or asset deletion was done.

## Final paired device result

Both runs used final binary `b08c2bcd…`, automatic GPU residency, full motion, Old
TV home and the same installed runtime (1,700 copied files verified). Reference:
`slotted-ui-20261028-075106-dbbb7b`; bounded:
`slotted-ui-20261028-075649-a34fec`. Each launched the same real GBC game twice
through ordinary frontend validation, checked playcount **1 -> 2 -> 3 exactly
once per launch**, returned, and exercised home/GBC reuse.

| Measurement | Legacy futures | Adopted bounded profile |
| --- | ---: | ---: |
| Peak tracked decoded outputs | 260.81 MiB | 148.81 MiB |
| Peak queue reservations | unbounded | 240 MiB, within 256 MiB limit |
| First return, preparation hook -> first native frame | 3,677 ms | 3,693 ms |
| Second return, same interval | 3,730 ms | 3,485 ms |
| Emulator exit request -> first native frame | 6,207 / 5,560 ms | 6,236 / 5,309 ms |
| Startup scene opening | 2,063 ms | 2,168 ms |
| Startup scene opening -> first native frame | 2,375 ms | 2,478 ms |
| Library/image-cache stage | 818 ms | 762 ms |
| Captured process RSS high-water | 1,121.8 MiB | 1,074.7 MiB |
| Maximum observed decoded-ahead surfaces | 16.19 MiB | 16.19 MiB |

Tracked outputs fell by **112 MiB (~43%)**. Two returns show roughly preserved
latency; this is an exploratory pair, not evidence of a general return-speed
improvement. The ~105 ms startup-opening difference is also too small a sample
for an improvement claim. Decoder scratch memory is outside the output counter.
All queue teardown records return live outputs/reservations to zero. The 64 MiB
ahead-cap fix passed its checks but this route did not exercise that maximum.

Six completed validation transactions (the two diagnostic 128 MiB pairs and this
final pair) passed **12 real launches/returns**. Every completed transaction and
the initial failed checker restored **336 data + 3,470 runtime files** with empty
changed/new audits. Original game playcount was restored, along with saves,
settings, themes, selected models and authored profiles. Installed state remains
Slotted + ax **`a1780e4a4ecdd08c50163f89e11ef1e35271ff4015838c865ad9532fc852c2fc`**;
Art Book Slot remains available. No clock/power policy, source model, material
resolution, camera or editor draft was changed.

Final source/evidence manifests are narrow (18 owned files). Earlier binaries,
captures, failed-check recovery and before-state copies are retained. The two
128 MiB experiments remain documented rather than being presented as the default.

## Remaining work

Active 60 fps, idle-power scheduling and new-CFW acceptance remain open. The
next startup measurement should split ImageIO cache parsing, individual system
loads, collection/theme work and splash-render callbacks; `SystemData::loadConfig`
includes all of these, so the combined marker does not isolate ROM enumeration.
Warm cartridge-label residency and measured GPU texture-upload/mipmap preparation
remain opportunities for reducing loading further. Asset revision handling must
preserve scraper/editor updates if label lifetimes are extended.

One bounded trial localized an intermittent **13,142 ms** startup delay to the
library/image-cache stage; that stage was ~745–771 ms in the other paired runs.
Its first scene opening was 2,166 ms. These markers identify the stage to inspect
next; they do not isolate ImageIO from system parsing/directory enumeration or
prove an I/O/cache cause. The first scene is drawn before library scanning, and
the full home-console preparation finishes later.
