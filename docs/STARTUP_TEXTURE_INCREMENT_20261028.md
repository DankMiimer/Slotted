# Startup diagnosis and optional prepared pixels

28 October 2026. Continued implementation of the
[portability/performance plan](SBC_PORTABILITY_PERFORMANCE_PLAN_20261028.md).
**Startup instrumentation implemented; lossless cache prototype tested, disabled
by default. No accepted startup-speed improvement or permanent installation.**

## Decision

Keep the normal PNG path. A QOI sidecar reduced isolated decode CPU cost, but a
same-binary handheld pair did not improve full frontend startup or game return.
The loader remains available for explicit experiments, with original-source and
payload SHA-256 validation and automatic PNG fallback. No sidecar was added to the
normal asset tree or installed theme. Full-detail models, labels, texture
resolution, registrations and authored cameras/layouts remain unchanged.

## What startup now measures

With `SLOT_SCENE_STREAMLOG` enabled, its `.startup.tsv` sidecar records monotonic
start time, thread ID, phase, tag, elapsed wall time and Linux thread CPU time.
Without diagnostics it does not open the log or sample timers. Existing logs
remain on tmpfs during device trials; no per-ROM or per-frame SD logging was added.
This separates ImageIO cache loading, system configuration, top-level folder
enumeration, gamelist parsing, save-state indexing, themes, collection loading,
worker waits, collection updates, groups, theme notification and splash drawing.
The patch still targets frontend pin
`4041b56a714265de81de8165b34fbd10f313a891`.

Protected diagnostic trial `slotted-ui-20261028-121840-9da729` measured:

| Phase | Wall time | Thread CPU time |
| --- | ---: | ---: |
| ImageIO cache | 32 ms | 23 ms |
| System configuration | 715 ms | 182 ms |
| Wait for system workers | 542 ms | 21 ms |
| First room splash | 2,523 ms | 854 ms |
| Enumeration, 183 spans combined | 878 ms; largest 181 ms | 175 ms combined |
| Gamelists, 25 spans combined | 1,339 ms; largest 302 ms | 492 ms combined |
| Themes, 29 spans combined | 435 ms; largest 48 ms | 245 ms combined |

Nested and parallel spans overlap; their sums are not total startup time. The
first splash happens before library scanning. Its table-image wait was about
1.39 s, followed by a 196 ms texture upload; four Old TV images each also took
about 49–57 ms to upload. These upload measurements time submission, without
adding a per-image `glFinish`, and do not establish exact GPU completion times.

The earlier **13,142 ms** combined library outlier did not recur. Its cause is
still unresolved; neither ImageIO nor directory scanning has been proved to be
responsible. Keep these spans for a future occurrence rather than declaring it
fixed. The later paired library intervals were 752 and 763 ms.

## Pixel-cache experiment

The authoritative `tv-stand/albedo-00.png` is 4096x4096 RGB. The installed and
local source hashes match. Experiments used its exact packed pixel bytes:

| Identity | SHA-256 |
| --- | --- |
| Original PNG | `9698c9b7eb3be9c68036945e8abc35f4c5d5c2d677c72138e27ccecebd8d2823` |
| Packed RGB pixels | `821d64b522c902a2ba60d6ddc1180721e83ce9c3e38d1ed7136eb6feed23e2dd` |
| QOI payload | `a1479a82f16d0c2dc97599677b25893f63d7ae0171d8f1d0244682fcdaab0a7f` |

Read-only device microbenchmarks, median of three runs per condition:

| Approach | Warm files | Cold-file advisory |
| --- | ---: | ---: |
| Original PNG, QOI comparison | 1,641 ms | 2,544 ms |
| QOI, both SHA checks plus decode and RGB normalization | 822 ms | 2,348 ms |
| Original PNG, separate raw comparison | 1,622 ms | 2,439 ms |
| Raw RGB, source SHA plus read | 210 ms | 3,023 ms |

Raw RGB was rejected: slower cold reads and 50,331,648 bytes versus 18,933,515
for the original PNG. Simplified PNG filters/low compression produced only small
and inconsistent gains, so no source PNG was rewritten. QOI is 19,861,351 bytes,
about 4.9% larger than the PNG. Cold-file advisories used file-specific
`POSIX_FADV_DONTNEED`; they are not a reboot or a system-wide cache purge.
Pixel hashes were checked after normalizing SDL's returned surface layout.

### Full frontend result overrides the microbenchmark

Both paired trials used binary
`56d4f38271e5ab6b4cb2e52366fdf68f04c033388f7c4972f085f8ea6aae9838`,
the same installed assets, bounded decoding, automatic RAM-scaled residency,
Old TV, full motion and remembered GBC focus. Only the table PNG had a sidecar.
Reference: `slotted-ui-20261028-132851-c42add`; experimental cache:
`slotted-ui-20261028-133506-48bedd`.

| Interval | Cache off | Cache on |
| --- | ---: | ---: |
| Startup scene opening | 2,171 ms | 2,272 ms |
| Opening to first native frame | 2,481 ms | 2,579 ms |
| Library stage | 752 ms | 763 ms |
| Game return 1, preparation hook to native frame | 3,479 ms | 3,527 ms |
| Game return 2, same interval | 3,521 ms | 3,464 ms |
| Emulator exit request to native frame | 6,012 / 5,295 ms | 6,073 / 5,203 ms |

This pair provides **no end-to-end speedup evidence**. It is not a controlled
reboot/cold-start test. Validated QOI lookup/decode took 1,747 ms during the
first splash, including 697 ms for decoding/normalization; other lookups took
1,611 and 753 ms. Source/payload I/O can consume the isolated decode savings.
The GBC return path also loads uncached PVM/table assets. The native-frame
marker records preparation/submission, not exact display presentation.

## Safe, optional implementation

- `SlotPixelCache.h` validates the versioned packet, source PNG SHA-256, payload
  SHA-256, dimensions, RGB/RGBA channel count, size limits and QOI header/trailer.
  Already-loaded OpenSSL EVP symbols provide hashing; there is no mandatory new
  library dependency. Missing symbols simply disable the derivative.
- The loader probes the existing SDL_image decoder using a tiny embedded image.
  QOI support was introduced in
  [SDL_image 2.6.0](https://wiki.libsdl.org/SDL2_image/IMG_LoadQOI_RW).
  Unsupported firmware, missing/stale/corrupt sidecars, allocation/decode failures
  and dimension mismatches fall back to the original PNG. No codec is vendored.
- **Unset or `SLOT_SCENE_PIXEL_CACHE=off` uses PNG.** Explicit `auto` looks for
  `SOURCE.png.sqoi`; an absolute experimental root uses
  `ROOT/model-name/SOURCE.png.sqoi`. Source hashes prevent same-name aliasing.
  A `pixel-cache-hit` span is a validated payload decode attempt; it is not by
  itself proof that a subsequent surface allocation succeeded.
- `python -m tools.frontend.pixel_cache SOURCE.png OUTPUT.sqoi` creates a new
  derivative and a hash/pixel provenance JSON. It refuses overwrites, performs
  a lossless round trip, and declines indexed/grayscale/16-bit, oriented,
  colour-managed and RGB colour-key transparency PNGs. Originals remain required. Cache files inherit their
  source asset's licensing restrictions.
- Trial `--pixel-cache off|auto|/userdata/system/slot-dev/...` validates the option,
  frontend capability and external directory before stopping ES. Normal snapshot,
  restore and audit handling remains in force.
- Editor batch dependency collection carries optional `.sqoi` runtime files
  alongside PNGs. It still excludes GLBs, archives and other source formats.
  This does not create caches, enable them or alter authored JSON/browser drafts.

The one generated sidecar and metadata stay in the private evidence directory
`build/sbc-performance-20261028-startup/pixel-cache/`. They have not been copied
into `build/tabletop/assets`, a public release or the installed theme.

## Verification and remaining work

Native full-motion/CRT comparisons for the cache prototype: **78 exact RGB
images**, zero GL errors, matching launch records. A deliberately corrupt
sidecar then rendered **30 exact fallback images** using the original PNG.
Host artifact: `/home/mads1/slotted-pixel-cache-native-20261028`; prototype host
SHA `d9bd15dfac3ef4da5eeaefe2c018ac22c72afaf362a97829cc47999b7094f7b5`.
The final opt-in gate is verified separately against the same image baseline:
**60 exact images**, zero GL errors. A valid adjacent sidecar is present for
both runs; unset uses PNG with zero cache attempts, explicit `auto` uses it.
Final host SHA
`fe387d7ec37a534363c678f72a38650d5cacc29941f36efb8aa9af6e240a9ec8`;
captures `/home/mads1/slotted-pixel-default-native-20261028`.

**94 Python checks pass** for native fixtures, cache encoding, publication,
trials, scene/room editing and uploads. C++ room/resource/queue/cache checks pass;
cache tests cover SHA vectors, missing crypto, stale sources, corruption,
truncation, dimensions and bit depth. AddressSanitizer and UndefinedBehaviorSanitizer
pass the cache parser checks. Final ARM and host builds succeed from the verified
SDK and preserve the host-only Window fixture.

Final ARM candidate:
`89154b44603375a8dd0cb21637bc04ae44534b6615dea81e87279d256e3d1e92`.
Its default-PNG trial `slotted-ui-20261028-134503-e394b3` passed two real GBC
launches, playcount 1 -> 2 -> 3 exactly once, home navigation and recovery.
Scene opening was 2,166 ms, opening to first native frame 2,467 ms, library
770 ms, and the two return-preparation intervals 3,549 / 3,476 ms.

All **five transactions completed**: diagnostic, historical native-upload
reference, final same-binary cache off/on, and final default build. Four included
two real launches/returns each. Every recovery restored 336 data + 3,470 runtime
files with empty changed/new audits; each trial verified 1,700 runtime copies.
Original test-game playcount, saves, settings, models and layouts were restored.
The final read-only query confirms Slotted + installed ax
`a1780e4a4ecdd08c50163f89e11ef1e35271ff4015838c865ad9532fc852c2fc`,
no running game and Art Book Slot retained. The temporary candidate is not
installed. No public push or clock/power-policy change was performed.

Evidence, experiment scripts, original copies and narrow diffs/manifests:
`build/sbc-performance-20261028-startup/` (17 owned source/document files).
Failed raw/PNG alternatives, an unused
RGBA-upload experiment and its historical captures are retained as research;
the RGBA experiment is removed from final source and was not device-accepted.

Keep ax installed pending broader acceptance. Next: use the new phase trace if
the long library pause recurs, then investigate revision-aware warm cartridge
labels and GPU upload cost. Reconsider prepared pixels only after a repeated
whole-frontend win within the RAM budget, including cold starts and game return.
Active 60 fps, adaptive idle scheduling and additional firmware/device validation
remain open; this increment makes no new CFW or power-consumption claim.
