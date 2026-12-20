# Texture residency increment — 28 October 2026

Status: implemented, host-tested and temporarily device-tested; all three trials
completed with clean recovery audits. No permanent installation or publication. This follows
`PERFORMANCE_INCREMENT_20261028.md` and the broader
`SBC_PORTABILITY_PERFORMANCE_PLAN_20261028.md`.

## Observed cause

The fixed 768 MiB conservative shared-GPU estimate discarded prepared PVM/table
entries even while the RG34XXSP reported about 800 MiB of MemAvailable. Some
evictions released zero bytes immediately because active/candidate scenes still
held the same resources. Their later release left the lookup unable to retain the
PVM for the next visit.

In diagnostic session `slotted-ui-20261028-014042-822503`, returning from NES via
home to GBC/PVM took **5,327 ms request-to-ready**. It decoded all four 4K PVM
textures again (611, 571, 798 and 1,130 ms) plus the wooden table (654 ms), then
uploaded them. The whole route decoded eight PVM images, two wooden-table images
and five copies of the other table image. This is a residency problem before it
is a geometry or disk-format problem.

A separate cached home return took **1,288 ms** with only **1 ms of actual home
preparation**. The single worker was occupied by a speculative N64 table decode
(1,352 ms), which IMG_Load cannot interrupt. The home request waited for it to
reach the existing cancellation check. Background reloads therefore affect
foreground navigation even when the requested scene is cached.

This diagnostic used binary `67935f7d6f5f87bde0116f776702281b466bc4c3a12c17c85c91f458fdc7b470`.
It completed with clean 336-data/3,470-runtime-file audits and restored ax.

## Implementation

- `SlotResourceBudget.h` derives the soft cache estimate from physical RAM:
  half MemTotal, a 64 MiB floor and a 1 GiB ceiling. An unavailable MemTotal
  retains the old 768 MiB fallback. The reference handheld reports 2,027,140 KiB,
  yielding 990 MiB (1,037,895,680 bytes). Smaller devices get smaller allowances.
- The existing **256 MiB MemAvailable reserve**, three core entries, six prepared
  entries, resource leases and release on graphics shutdown remain in effect.
  This soft allowance does not guarantee a live scene fits on every device.
- Stream diagnostics now distinguish request time from worker start, list texture
  paths/dimensions/decoded CPU bytes, and record each eviction's reason, net
  estimated release and available RAM. These additional events use the existing
  optional stream log. Device trials place that log on tmpfs.
- `--home-console gbc` sets both temporary remembered focus fields while ES is
  stopped; snapshot recovery restores them. `--gpu-budget-mb` allows only four
  bounded temporary reference values. The worker rejects unsupported binaries
  before stopping ES or mutating its settings.

The GPU estimate includes shared mesh buffers and conservatively counts RGB
textures as RGBA plus mipmaps. It is an estimate rather than a driver allocation
query. Authored layouts, models, materials, dimensions, cameras, quality settings
and firmware clock/power policy were not edited.

## Validation and evidence

Candidate ARM64 **`40f8e34c7d6056ff7a90fece0cd3b05a7fc3046d5077cf6fa13d51b7891c6faf`**
was tested at both the former 768 MiB allowance and the automatic allowance, with
full motion, Old TV home, remembered GBC console focus and the same saved layouts.
Reference: `slotted-ui-20261028-014741-2acf37`; automatic:
`slotted-ui-20261028-015317-1a41ac`. The readiness-aware script covers home/PVM
cycles, ordinary system navigation to NES, and returning to PVM.

| Matched route measurement | Former 768 MiB | Automatic ~990 MiB |
| --- | ---: | ---: |
| PVM ready after visiting NES | 5,130 ms | 335 ms |
| Same trip, including authored landing | 8,977 ms | 3,251 ms |
| Next three home returns, request to ready | 1,310 / 1,300 / 0 ms | 83 / 1 / 5 ms |
| Next three PVM returns, request to ready | 269 / 288 / 307 ms | 346 / 294 / 264 ms |
| PVM image decodes during the route | 8 | 4 |
| Wooden table image decodes | 2 | 1 |
| Other table image decodes | 5 | 2 |
| Prepared-entry evictions | 13 | 0 |
| Maximum logged shared GPU estimate | 880.0 MiB | 870.9 MiB |
| Captured process RSS high-water mark | 1,166.9 MiB | 1,145.2 MiB |
| Minimum logged MemAvailable | 792.3 MiB | 802.8 MiB |

This is one matched exploratory pair, supported by an earlier diagnostic run
that reproduced the 5,327 ms PVM reload. It establishes a concrete residency win
on this route. The higher allowance did not raise the measured high-water mark;
fewer discarded/recreated resources avoid temporary overlap here. RAM observations
are sampled rather than a claim about absolute minimum free memory under every
workload. The 256 MiB reserve was not approached in those logged observations.

Warm PVM visits still upload cartridge labels and take roughly 0.26–0.35 seconds.
First-home readiness varied **2,208 -> 5,136 ms**; first PVM readiness varied
**9,702 -> 6,056 ms**. Startup remains unresolved, and these samples do not
establish a cold-start improvement or isolate its variation. Frame intervals from
the matched route's mixed stable-phase samples still have a p95 near 33 ms
(33.73 vs 33.06 ms); this is not a controlled steady-render benchmark or 60 fps
acceptance. No idle-power improvement is claimed.

The automatic trial additionally launched a real SNES game through ordinary
frontend validation, verified playcount **0 -> 1 exactly once**, returned, and
switched systems successfully. Frontend RSS during the game was **170.3 MiB**,
confirming the room graphics were released. Its fresh post-game GL group is
excluded from the matched-route decode counts above. Device timings apply to
the exact installed runtime asset set: all **1,700 files** were verified before
each temporary trial. Native captures use the current local full-detail assets.

Host **`dbd22178c0b49318de586107bf8dd973317f6e8803c1897c2ef8a3a186256ef3`**
passes four full-motion/CRT native scenarios against the preceding accepted host
reference: **78 exact RGB images, no masks, zero GL errors**, matching launch
records. Software Mesa captures establish appearance and controls, never
target-device rendering speed. Build: `/home/mads1/slotted-asset-pool-host3-20261028`;
captures: `/home/mads1/slotted-textures-native-20261028`.

`python -m unittest tests.test_native_room tests.test_slotted_trial
tests.test_publication tests.test_scene_editor tests.test_editor_upload
tests.test_room_upload tests.test_editor_transforms` passes **87 tests**.
`sh tools/frontend/tests/run_room_checks.sh` passes resource-budget bounds,
asset-pool ownership/publication, room-session, launch/state, flight and saved-world
navigation checks, including unchanged authored-profile SHA-256 checks. Existing
misleading-indentation warnings in SceneProfile remain unrelated.

Evidence, source-before copies, narrow manifests and trial scripts are under
`build/sbc-performance-20261028-textures/`. Inputs in quarantine were not edited.
Production SDK remains `/home/mads1/slotted-asset-pool-20261028`, source pin
`4041b56a714265de81de8165b34fbd10f313a891`, GCC 13.3 and 30 verified build inputs.

Diagnostic, reference and automatic trials all restored **336 data files and
3,470 runtime files** with empty changed/new audits. Temporary settings and game
playcount changes were preserved separately and restored through the existing
session transaction. Last verified running device: Slotted + installed ax
**`a1780e4a4ecdd08c50163f89e11ef1e35271ff4015838c865ad9532fc852c2fc`**.
Art Book Slot remains available. The candidate is a tested local artifact.

## Remaining work

First startup and game-return decoding still need separate bounded-queue work and
timing. A 64 MiB ahead threshold is checked before decoding, so it can overshoot by
one image; synchronous startup/game-return futures remain unbounded. This increment
does not correct those paths. Lossless prepared texture formats require measured
SD I/O/decode comparisons before conversion.

Cartridge label residency, cold startup enumeration, render passes, active 60 fps,
idle scheduling/power and firmware adapters remain later work in the wider plan.
Only the RG34XXSP/KNULLI device is being measured here. Memory-policy unit checks
for smaller devices do not establish physical acceptance on them.
