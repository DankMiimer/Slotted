# Shared assets: first measured performance increment

28 October 2026. Implements the first resource-reuse step from the
[performance/portability plan](SBC_PORTABILITY_PERFORMANCE_PLAN_20261028.md).

## Outcome

Console and cartridge resources can now share immutable GPU assets across scene
cores. In a paired temporary device trial, the maximum cumulative console-build
counter within a GL pool fell from **42 to 14**, with 30 shared-record hits.
This removes substantial repeated mesh reading, validation, control splitting,
buffer upload and first-use warming. Placements and animation state remain
separate; selected models, materials, registrations and authored cameras are
unchanged.

**The loading-time and 60 fps milestones are not achieved.** Warm return times
were similar, PVM reloading still caused multi-second waits, and the mixed
full-motion trace's p95 frame interval remained about 33.5 ms. Keep the installed
frontend unchanged while the remaining bottlenecks are addressed. This work has
not established another handheld or CFW as supported.

## Implementation

- `SlotAssetPool.h` provides thread-safe weak lookups for immutable records.
  Scene instances retain them; the lookup table cannot pin unused assets.
- `SlotTabletop.cpp` separates console/media asset data from instance ownership.
  Keys distinguish source path, registration root, model/region/alternative and
  texture sampling. A pool belongs to one GL share group. Normal editor uploads
  restart the frontend, invalidating the pool with the changed sources.
- No cache lock spans I/O, decode, GPU work or upload-ticket waits. Concurrent
  cold builders may both construct an asset, then adopt the first published
  record. This avoids making the render thread wait on a worker awaiting it.
- A completion barrier makes newly built buffers visible before cross-context
  publication. Shutdown now also clears home items before deleting the GL
  context. Exactly-once launch ownership and release of emulator memory remain.
- `SLOT_SCENE_ASSET_POOL=0` selects the unpooled comparison path. Stream logs and
  the host frame log include console/media build and hit counters. The existing
  protected trial accepts `--asset-pool on|off`; it rejects unsupported binaries
  before mutation and restores the prior environment/theme/data afterward.
- The native test clock now follows logical input-script frames. Fixed delta
  still advances flight during preparation. Previously, different load durations
  changed a later hover sample: one GBA capture differed by 22 pixels. With the
  corrected test clock, the four A/B scenarios compare exactly without masks.
  These clock changes compile only into host test builds.

## Evidence

Reference: RG34XXSP, installed KNULLI build date 2026-05-11, Linux 4.9.170,
AArch64, approximately 1.93 GiB RAM, no swap, stock `schedutil` policy. Each
temporary trial copied the exact installed theme files and verified all 1,700
runtime files, including the local GBA model and authored layouts. Snapshot
coverage was 336 data files and 3,470 runtime files.

| Evidence | Result |
|---|---|
| C++ resource tests | Shared identity, distinct variants, last-owner release, rebuild after expiry, immutable publication and concurrent first-build convergence pass. Existing room/state/travel/navigation checks pass. |
| Host Python checks | 54 native-fixture/editor/upload tests, 20 publication tests and 4 trial tests pass. |
| Native A/B correctness | Four scenarios: room/menu flow, PVM/GBA travel at 640x480, repeated launch input and SNES/NES/GBA eviction/revisit. Full motion + CRT; 78 room/TV images compare exactly, zero GL errors. Launch records agree and record one launch for rapid repeated confirmation. |
| Final ARM64 build | `f6af734c9554bba1be496afc677a5b913cfe17584974a96cfe8d560256781a86`; pinned frontend `4041b56a714265de81de8165b34fbd10f313a891`, GCC 13.3.0, 30 verified dependency/header inputs. Built and temporarily device-tested; not persistently installed. |
| Final host build | `015e283712b6bf61c11e1c4ff5817a6b9aaa5f64c5fc879ddfaa635e1e50d6cc`; the publication-barrier version also passes all four scenarios against the prior pooled captures, 78 exact images, zero GL errors. |
| Paired device trials | Initial pooling artifact `fce050f1…`, identical binary with pooling off/on. Five home/console cycles, system travel, real emulator launch/return and subsequent travel pass. All completed trials restore with clean data/runtime audits. |
| Final device regression | The publication-barrier candidate above passes the same functional sequence, including a real game launch exactly once, return, five home/console cycles and clean restore. This run followed a PSP/PVM route, so it is additional coverage rather than a matched GBC timing comparison. |

Paired measurements from `unpooled2` / `pooled`:

| Metric | Pool off | Pool on |
|---|---:|---:|
| Maximum cumulative console builds within one GL pool | 42 | 14 |
| Maximum console hits within one GL pool | 0 | 30 |
| Maximum media builds / hits within one GL pool | 25 / 0 | 24 / 5 |
| GBC/PVM returns, request -> ready, ms | 5416, 270, 262, 296, 252 | 5461, 265, 295, 293, 267 |
| Home returns, request -> ready, ms | 1, 6, 1310, 0, 39 | 1, 1311, 1, 0, 1265 |
| Mixed steady-phase frame interval p95 | 33.55 ms / 2035 samples | 33.51 ms / 1985 samples |

These are one paired exploratory run, not a statistically established speedup.
Steady-phase samples mix different rooms and hover states; they are not an
isolated home-only benchmark. Initial startup/first-open timing was not fully
aligned between the pair and is excluded from improvement claims. Earlier
checker attempts also exposed a blocking launch HTTP response and an initial
readiness assumption; their failed statuses and clean recovery audits are
retained. The final checker waits for startup settling and matches events after
the latest request, since generations/ticks can reset after game execution.

No power-on cold-boot result, five-run cold-start distribution, battery saving,
general 60 fps result or additional-CFW compatibility is claimed. Shader/GPU
allocation counters remain estimates, separate from measured process memory.

## Recovery and next action

The device has been returned to Slotted/frontend ax:
`a1780e4a4ecdd08c50163f89e11ef1e35271ff4015838c865ad9532fc852c2fc`.
The original theme, settings, saves, models and authored layouts pass the
preservation audit. Art Book Slot remains installed. No public push was made.

Next isolate why returning between home and a PVM console still evicts/redecodes
large TV textures. Trace unique live texture leases and eviction reasons,
separately account for decoded-ahead and game-return queues, then trial one
bounded texture-retention/preparation fix. Avoid blindly increasing the GPU
cache or retaining the full frontend asset set during emulation. Measure its
effect before starting an all-asset disk-cache conversion or idle scheduler.

Local evidence: `build/sbc-performance-20261028-pooling/`. Paired sessions are
`slotted-ui-20261028-004746-affb5f` and `slotted-ui-20261028-005455-e18ab8`;
final candidate session is `slotted-ui-20261028-010233-f468b3`. Raw trials, failed
attempts, receipts, original source copies and build logs are retained. Native
fixtures live under `/home/mads1/slotted-pool-native-clock-20261028` and final
publication-barrier comparisons under `/home/mads1/slotted-pool-native-final2-20261028`.
Host screenshot evidence uses synthetic metadata; real user game data remains
outside publication inputs.
