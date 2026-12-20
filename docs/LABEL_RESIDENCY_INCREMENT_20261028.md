# Recently viewed labels and artwork revisions

28 October 2026. **Implemented, host-tested and temporarily device-tested.**
Continues the [loading/portability plan](SBC_PORTABILITY_PERFORMANCE_PLAN_20261028.md).
Installed ax is retained; this candidate has not been permanently installed.

## Result

On the reference RG34XXSP, returning to a previously viewed GBC cartridge window
reuses its 12 full-resolution labels. Five revisits in each mode:

| Measurement | Cache off | Cache on |
| --- | ---: | ---: |
| Request -> worker ready, individual revisits | 237, 220, 267, 251, 288 ms | 5, 5, 4, 5, 2 ms |
| Median request -> ready | **251 ms** | **5 ms** |
| Median request -> applied native items | **252 ms** | **8 ms** |
| Label uploads per revisit | 12 | **0** |
| Warm label hits per revisit | 0 | **12** |
| Peak cache residency | 0 | **12.84 MiB**, 24 labels |

The applied-items marker is scene adoption, not exact display presentation.
These are warm revisits within two processes, not five independent cold starts.
Both modes use the same candidate, assets, Old TV home, full motion, GBC/PVM,
RAM-scaled scene budget, bounded decoding and ordinary frontend input. Repeat
trials: `slotted-ui-20261028-143613-ae9edd` and
`slotted-ui-20261028-144931-c51010`.

An earlier pair with two real launches/returns per mode also measured a revisit
at **194 -> 5 ms** ready, **194 -> 9 ms** applied. Loading an unseen window
still required 12 uploads: 365 ms off versus 415 ms on in that pair. No cold-load
improvement is claimed. Game-return preparation remained about 3.5 s:

| Interval | Off | On |
| --- | ---: | ---: |
| Scene opening at startup | 2,181 ms | 2,164 ms |
| Opening -> first native frame | 2,487 ms | 2,471 ms |
| Return preparation -> first native frame, two games | 3,648 / 3,496 ms | 3,537 / 3,523 ms |
| Emulator exit request -> first native frame | 6,132 / 5,232 ms | 5,941 / 5,321 ms |

Those small startup/return differences do not establish a speedup. Large TV/table
decode and upload costs remain. Active 60 fps and adaptive idle scheduling are
still open. No new firmware/device support or power saving is claimed.

## Implementation and memory policy

`SlotLabelCache.h` retains recently used immutable GPU label leases with a byte
and entry bounded LRU. Label textures previously lost their last owner when a
cartridge window was trimmed. The existing weak image lookup could then no
longer reuse them. A hit now skips both PNG decoding and GPU upload; speculative
decode planning also recognizes the retained, current source revision.

The optional cache is part of the existing total GPU estimate, not an additional
allowance outside it. Its automatic limits are:

| Physical RAM | Label allowance |
| --- | ---: |
| At least 1.5 GiB | 16 MiB |
| At least 768 MiB | 8 MiB |
| Less than 768 MiB | 2 MiB |
| RAM unavailable | 4 MiB |

At most 64 entries are retained. Oversize images still load normally but are not
held by this optional cache. The LRU releases its old leases first when the
scene estimate exceeds its budget or MemAvailable falls below the existing
256 MiB reserve. Active items/resident cartridges keep their own leases; their
required memory can exceed the optional allowance, as before. Small-RAM
policies are unit-tested only.

The cache belongs to one GL share group and is explicitly cleared before its
context is closed. **This cache retains GPU leases only, never decoded CPU
buffers, and is empty at game launch.** The real-game trials logged zero cache bytes/entries at
both handoffs and at final shutdown. Return uses the existing bounded fresh
decode queue. This preserves the emulator memory-release boundary rather than
claiming a game-return benefit from retained GPU assets.

`SLOT_SCENE_LABEL_CACHE=off`, or trial `--label-cache off`, provides the matched
reference. On/unset uses the RAM profile. Trial options/candidate capability are
validated before stopping the frontend. Optional `.labels.tsv` diagnostics live
beside the existing tmpfs stream log and are collected after recovery.

## Artwork freshness and source preservation

The key includes path, sampler settings, device/inode, size, mtime, ctime and
Linux/macOS nanoseconds. Checks happen when artwork is requested, not every
rendered frame. Missing/unstatable files do not reuse a cached label. Old
revisions are removed when a new revision is retained. Metadata entries are
trimmed with the visible label set.

Revision identity is included in request coalescing, local texture lookup and
pooled lookup. Replacing a file at the same path therefore cannot be mistaken
for an unchanged request under this metadata contract. An inserted cartridge
also refreshes when its face/model/revision changes, and scene adoption no
longer overwrites a fresh visible label lookup with the resident's older entry.

This is metadata-based validation, not a content hash or a continuous file
watcher. A filesystem rewrite preserving every observed stat field, including
coarse timestamps and inode, is outside its invalidation guarantee. Normal
atomic replacement is covered. Updates become visible on the next normal
artwork/view request. Editor uploads already restart the frontend.

Original PNGs, mesh/material data, registrations, source archives and licensing,
authored JSON/cameras, editor drafts and histories were not changed. The QOI
prototype remains disabled. There is no resizing, decimation or texture-format
conversion in this increment.

## Verification

- **94 Python tests pass** for native fixtures, trial/publication safety,
  scene/room editing, uploads and the prior optional pixel tool.
- C++ room/resource/queue checks pass, including label quota/LRU eviction,
  replacement, preserved-mtime atomic replacement, deletion, external pins,
  disabled mode and concurrent stress. Label checks pass ASan + UBSan.
- **78 exact RGB comparisons** against a fresh source-before binary reference,
  full motion/CRT, 720x480 and 640x480, matching launch records and zero GL errors.
- **14 further exact RGB comparisons** between cache off/on exercise unique
  synthetic labels, home revisit, insertion retained across home travel, replacement of the
  inserted game's PNG and a second replacement in the same visible window.
  The latter requires a new request despite identical game IDs and paths.
  Source updates uploaded new pixels; the inserted game remained loaded.
  Cached mode used **14 uploads versus 37**, with 34 warm hits.

The native fixtures use short descriptions in both before/after variants to
remove scrolling-text timing as a confounder. No image masks or tolerance were
used, and earlier baselines were not overwritten. An initial comparison against
the old long-description baseline differed only in its animated TV description;
that failed comparison is retained. The host-only driver gained cartridge
targets and was corrected to use the authored default camera when the frame
reports camera -1. Two stopped tests with unavailable targets remain as failed
harness evidence, not acceptance.

ARM candidate:
`2d48a6d7a774361a201a2faa79c644758397cdb74b84f23e5a5217166c7a1f2a`.
Verified SDK `/home/mads1/slotted-asset-pool-20261028`, frontend pin
`4041b56a714265de81de8165b34fbd10f313a891`, 30 verified build inputs.
Host for the 78 comparisons:
`b7ce60126ade0c8a121d9ace682039bec1b8bbd077d194bddc846a55d71696cb`;
host after the test-driver correction for artwork comparisons:
`64661ff54d149ce0bf30a94d34495e76a05f1d75c36e72fd57a0d03a6f376381`.
The production label code is identical in both host builds.

Four successful device transactions: `142244-63dc4f`, `142929-b075e0`,
`143613-ae9edd`, `144931-c51010`, all prefixed `slotted-ui-20261028-`.
The first two performed **four real GBC launches/returns**, ordinary launch
validation and playcount 1 -> 2 -> 3 exactly once in each mode. All four
restored 336 data + 3,470 runtime files with empty changed/new audits; each
verified 1,700 runtime copies. Original test-game playcount was restored.
The final read-only query confirms installed Slotted + ax
`a1780e4a4ecdd08c50163f89e11ef1e35271ff4015838c865ad9532fc852c2fc`,
no running game and Art Book Slot retained. Authored profile hashes match the
before-state manifest.

One additional applied trial failed its initial view-opening timeout and also
restored/audited cleanly. One earlier attempt was rejected by the transaction
lock before deployment while recovery was still finishing; it is not a trial
acceptance. Both records are retained. No public push, permanent installation,
clock/power policy or editor layout change was performed.

Evidence, before copies, narrow source diff/manifest and reports:
`build/sbc-performance-20261028-labels/`. Native captures:
`/home/mads1/slotted-label-fixed-native-20261028` and
`/home/mads1/slotted-label-artwork-fixed-native-20261028`.

## Newly isolated blocking view constructor

Failed checker trial `slotted-ui-20261028-144141-b2c226` captured **9,616 ms** in
`ViewController::getGameListView(gbc)`, before the cartridge request. The GUI
input frame took 9,641 ms. Sampled stacks and matching ARM disassembly identify
`BatteryIconComponent` waiting in `WatchersManager::GetComponent` on
`mWatchersLock`, while `ThemeData::makeExtras` constructs gamelist theme widgets.
The manager holds this mutex during watcher checks; the particular lock owner
or slow check was not captured. The trace does not implicate the label LRU.

The checker originally allowed only five seconds for the new request and asked
for recovery while view construction was still blocked. Its corrected bounded
timeout is 25 s; it does not resend A. The subsequent repeat trial passed.
The library stage in the failed trial was **741 ms**, so this is distinct from
the earlier unresolved 13,142 ms library outlier. Extending the checker timeout
is not a runtime fix for the stall.

**Exact next action:** remove blocking watcher lookup from theme-widget
construction with safe watcher lifetimes and current status updates; measure
first console entry and menu/theme refresh while slow checks run. Preserve the
ordinary frontend/status widgets and verify battery/network changes. Then
continue GPU upload scheduling, active-60-fps/idle pacing and firmware adapters.
Keep installed ax until those wider acceptance gates are met.
