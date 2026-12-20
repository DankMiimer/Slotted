# Native preparation outside TV painting — 29 October 2026

Implemented, host-tested and temporarily device-tested (all trials COMPLETE with
clean recovery/audits; not installed). **TV framebuffer reuse is still disabled.** This completes the source extraction
for step 1 of `DIRTY_TV_IMPLEMENTATION_PLAN_20261029.md`; runtime acceptance
requires the terminal trial reports below. No speedup is claimed for this
structural increment.

## Change

`SlotRoomHost` now asks Window to prepare the bottom GUI's native room before
binding/painting the 640x480 TV target. An explicit virtual hook routes through
ViewController's existing visible-view selection to SystemView/Home or the
cartridge carousel/SlotPresentation. The same logical TV dimensions apply during
preparation, including view clipping. Ordinary widgets have a no-op hook.

Home preparation now owns its model list, scene acquisition, native status and
`roomQueue()`. Home painting owns its TV cards/channels. SlotPresentation prepares
native assets, retained media, status, metadata/video pages and the frame once;
its following paint consumes that prepared result. Release clears that state.
Legacy presentation keeps its existing render path.

Window's due-saver and software-sleep checks have named lifecycle methods.
Their invocation positions stay unchanged, between the original drawing groups.
The timeout value captured at the due check is passed to the sleep check, just
as the old local variable was reused; a callback cannot silently change that
decision halfway through the pass. Saver rendering/fades and help/background
bookkeeping still run normally.

No new cache decision or idle eligibility is enabled. Native/GUI painting and
the existing paired PowerSaver ownership continue. Models, textures, cameras,
durable profiles, editor behavior and normal launch ownership are unchanged.

## Build and host evidence

- Strict source pin: `4041b56a714265de81de8165b34fbd10f313a891`.
- ARM: `edee0a4966306a82cc0b7052585e578ce441ff96f9674216eedb61c347c78d53`.
- Host: `6028905397416152069f6e7c83f5444568d74da658cb48f9f59ab0bd756b6c57`.
- Strict generator works through the module path; both builds pass. New
  `room_paint_patch.py` is included in candidate source export and its fixture.
- Relevant Python discovery suite: 44 tests run, one skipped, otherwise passing.
  The earlier explicit-module invocation failed on an existing test-local import;
  discovery supplies the expected test import path. No product fix was needed.
- Full C++ room/resource/navigation checks pass, preserving authored profiles.
- 78 exact native images match the preceding idle candidate: flow 30, PVM travel
  22, launch 10 and pool 16. Launch records match, zero GL errors. Across 9,248
  logged frames, preparation queues at most one native frame and painting queues
  **zero**. GBA and reduced-motion 4:3 variants also pass: 158 final native captures
  in total (78 baseline-route images plus two 10-image GBA sets and two 30-image
  reduced-motion sets).
- Fixed-16-ms host screenshot fixture and its status/watcher guards are preserved.
  These establish images/ownership, not physical timing.

Optional `<SLOT_SCENE_ROOMLOG>.prepare.tsv` records preparation/paint queue counts,
their separate CPU durations, and sparse `saver-due`, `saver-started`, software
sleep and wake timestamps. It is inert without the diagnostic setting; device
trials put it on tmpfs. There are no added GL waits or producer-thread GL calls.

## Protected device validation

First trial: `slotted-ui-20261029-043652-40af36` COMPLETE, clean recovery/audits.
Restored Slotted/ax baseline:
`a1780e4a4ecdd08c50163f89e11ef1e35271ff4015838c865ad9532fc852c2fc`.
Checks cover active home/GBC, five quiet-menu intervals, held input, posted
dialog/notification and two real GBC launches/returns with exactly-once counts.
All 6,317 checked frames queue during preparation and zero during painting.
Two real game returns and exactly-once counts pass.

Second trial `slotted-ui-20261029-044728-c3a20a` COMPLETE, clean 336 data + 3,470
runtime audits, ax restored. The configured 30-second video screensaver started
(`saver-due` then `saver-started`, ~1.08 s apart) and woke; all 2,877 checked frames
queue during preparation, zero during paint. Its short GBA attribution sample read
45.32 fps / swap 16.84 ms.

That GBA figure is not a regression. A matched same-route pair (full motion, Old TV,
three 12 s GBA samples, 1 Hz clocks) gave the preceding idle candidate `9acb2ddb...`
**52.84 / 46.89 / 45.83 fps** and this candidate **52.68 / 46.59 / 49.55 fps**
(`slotted-ui-20261029-054202-138416`, `-054654-bdd517`, both COMPLETE/clean).
GBA falls whenever the GPU's `simple_ondemand` governor sits at its 240 MHz floor;
temperatures stayed ~53 C. See `GBA_DIRECT_OUTPUT_INCREMENT_20261029.md` for the
cause and the fix. Final independent query after these trials: Slotted + ax
`a1780e4a...`, no game, Art Book retained, 1,800,000 ms saver timeout. Narrow source
manifest: `build/sbc-performance-20261029-tv-prepare/owned-source-manifest.json`
(12 owned files; twelve authored profile hashes unchanged).

Evidence and private reproduction helpers:
`build/sbc-performance-20261029-tv-prepare/`.
The native SDK is `/home/mads1/slotted-asset-pool-20261028`, host fixture
`/home/mads1/slotted-asset-pool-host3-20261028`. Before copies retain the changed
owned sources and the twelve authored-profile hashes.

## Next action

Done: both protected trials fetched, independent device state and the narrow source
manifest recorded (29 Oct follow-up). Next, introduce explicit TV content/composition
generations and audited mutation invalidation before enabling any FBO reuse.
Window lifecycle and native preparation must continue on reused frames.
Video-owner deadlines, full active 60 fps/GBA swap attribution, physical power,
suspend/resume and additional firmware/device acceptance remain separate gates.
