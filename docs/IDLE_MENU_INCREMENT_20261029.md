# Quiet main-menu frame scheduling — 29 October 2026

Implemented, host-tested and temporarily device-tested on RG34XXSP/KNULLI.
All three protected trials passed and recovered cleanly. This is the first scope of
`ADAPTIVE_IDLE_IMPLEMENTATION_PLAN_20261029.md`, not broad idle or active-60-fps
acceptance. Installed Slotted/ax remains the baseline.

The main menu can now report that its audited widgets and native room are quiet.
The SDL loop waits until the next bounded deadline, subtracting work and swap
time already spent. Quiet frames target a period of at most 100 ms, subject to
OS/driver scheduling. Input and completed background work publish a revision
and a coalesced SDL event; a failed
event push retains the revision and the bounded timeout provides a fallback.
Stream and status producers notify outside their locks.

Unknown component types, derived widgets without an explicit audit, other menus,
scrolling text, pending images, animations, notifications, scene motion and
stream work retain active rendering. Home/console breathing stays active.
Input wakes and newly posted UI work reset the new animation's first step;
wall-clock, status polling and screensaver time continue to advance. Graphics
teardown clears the policy; a new room registers its wake path again after a
game returns. Other themes keep their existing PowerSaver behavior.

`SLOT_FRAME_IDLE=off` provides a same-binary reference. The temporary trial
wrapper supports `--frame-idle on|off`, validates the candidate capability and
records the option. Diagnostics are optional and remain on tmpfs. Room timing
now records a monotonic timestamp and flushes at least every 250 ms so low-rate
samples do not include a long buffered tail.

ARM candidate:
`9acb2ddb6a49b3c53d23baa35ed901837cf5c2044f9d62041dea43b9b3d90968`.
Final host candidate:
`0d5b14ad7266394c81e6d317b675ad1d436ab81b485e9ba6cfa4abc1b8ff342c`.
Both retain source pin `4041b56a714265de81de8165b34fbd10f313a891`.
The host's intentional fixed-16-ms screenshot fixture is preserved. Its loop
records idle eligibility but does not actually wait; native captures establish
visual correctness, while hardware trials establish cadence and wake behavior.

## Matched device comparison

Same binary, full motion + CRT, Old TV, GBC table, bounded decode and return
predecode enabled. Five eight-second menu intervals per mode, enabled first,
disabled second. GPU timing queries are off; diagnostic logs use tmpfs. Values
below are the medians of those five samples.

| Quiet main menu | Disabled reference | Enabled |
|---|---:|---:|
| Frontend render cadence | 59.568 fps | 9.972 fps |
| CPU, percent of one core | 57.368% | 19.998% |
| Render count per eight seconds | 476–477 | 80 |

This pair shows **65.14% less frontend CPU use** and **83.26% fewer redraws** in
the quiet menu. It is a single instrumented pair on this device, not a battery
power result or a broad firmware performance claim. Home and GBC breathing
remain at 59.47/59.56 fps enabled versus 59.57/59.57 fps disabled.

## Correctness and preservation evidence

- CPU scheduling tests cover conservative activity merging, deadlines, elapsed
  work/swap subtraction, no catch-up bursts, coalescing, failed push retry,
  revision races and 40,000 concurrent publications. ASan/UBSan passes.
- Python suite: 100 passed / one skipped. Six final focused trial/package tests
  pass. Full native room/resource/navigation checks pass; authored hashes stay
  unchanged.
- Initial native candidate: 78 exact images against the prior host baseline.
  Final binary: 40 flow/launch images and 10 full-detail GBA images match the
  prior host baseline; GBA also has a 10-image enabled/disabled pair, and reduced
  motion at 640x480/Panasonic has a 30-image pair. These are 120 final captures,
  with matching launch records and zero GL errors. Fixed-clock native waiting
  is disabled by the test driver, so these prove visuals, not timing.
- Enabled hardware trial `slotted-ui-20261029-035347-253b12` COMPLETE. Five
  eight-second quiet intervals run at 9.97 fps, about 20% of one CPU core.
  Home/GBC table remain 59.47/59.56 fps. Held input runs at 59.53 fps. Posted
  dialog and notification stay active, then the menu returns to idle.
- Two real GBC launch/return cycles each increment playcount exactly once;
  menu pacing resumes at 9.97/9.95 fps. Two recorded input-event-to-room-render
  intervals are 0.93/1.14 ms, excluding earlier controller/scanout latency.
  HTTP request to the first modal room frame is 31.09 ms; request to the
  notification-active policy is 42.94 ms. These measure different boundaries
  from the SDL input-event metric; they are not end-to-end display latency.
- Enabled trial restores 336 data + 3,470 runtime files with empty changed/new
  audits. All 1,700 copied runtime files are verified. Prior Slotted/ax hash
  `a1780e4a4ecdd08c50163f89e11ef1e35271ff4015838c865ad9532fc852c2fc`
  is restored. No permanent installation.
- Disabled reference `slotted-ui-20261029-040047-0ecea8` COMPLETE; held input,
  dialog and notification tests pass. It also restores 336 data + 3,470 runtime
  files with empty audits and the same installed ax hash/theme. Neither
  comparison changes models, source assets, authored profiles or power policy.
- Screensaver trial `slotted-ui-20261029-040657-49218f` COMPLETE. The configured
  random-video saver activates and injected input returns to the menu, which
  resumes quiet pacing. The deadline-adjacent room entry is at 30.052 seconds
  from the checker's input request for a 30-second timeout. Opening the saver
  occupies a 942.49 ms UI pass; the first post-activation policy is at 30.996
  seconds. This brackets the transition, not a calibrated activation-latency
  guarantee. That video-open hitch has not been optimized or compared against
  an idle-disabled saver. Screensaver and recovered menu images were inspected.
  Preservation audits are empty; original 1,800,000 ms timeout and ax restored.
- Final independent query: Slotted + ax, no game, Art Book retained. All twelve
  durable authored JSON profiles match their pre-increment SHA-256 values.
  Current source changes are retained with a narrow 22-file before/after
  manifest and copied ARM/host build receipts, including the follow-up source audit.

Evidence and owned-file build helpers are under
`build/sbc-performance-20261029-idle-menu/`.
`measurement-summary.json` contains both five-sample groups, stages of the wake
checks, held input and game counts. Each mode directory contains its fetched
terminal status/report/audits and tmpfs-derived frame logs/screenshots.

Reproduction commands, run from the project root:

```text
python -m tools.frontend.apply /path/to/pinned/frontend
SLOT_ES_BUILD_ROOT=/path/to/sdk SLOT_ES_JOBS=4 sh tools/frontend/build.sh
sh tools/frontend/tests/run_room_checks.sh
python -m unittest tests.test_slotted_trial tests.test_slotted_package
```

The actual WSL SDK is `/home/mads1/slotted-asset-pool-20261028`; host fixture is
`/home/mads1/slotted-asset-pool-host3-20261028`. Build output and strict apply
checks are saved in this increment's evidence directory. Temporary dispatch,
measurement, bounded terminal recovery/fetch and preservation assertions are
retained there as private build helpers; do not start another trial until the
previous helper has confirmed terminal recovery and clean audits.

Owned changes: strict frontend generator and its new `idle_patch.py`; shared
activity/wake headers and `SlotFramePacer`; RoomHost/Tabletop/stream activity
hooks; CPU scheduling checks and room-check runner; trial options/device worker;
candidate source export and its tests; this report, idle plan and handoff.
Generated pinned-source changes audit the root menu/widget families, Window
and watcher wake publication, plus the SDL main-loop hook. No theme/editor
asset, authored layout, camera or launch-owner change. The follow-up
`DIRTY_TV_IMPLEMENTATION_PLAN_20261029.md` is a read-only audit/design, not
another runtime change.

## Remaining acceptance

First extract the render-time saver/native-room/status duties as documented in
the dirty-TV plan, then add content generations and audit the next menu/video
owners before extending quiet eligibility. Measure the GBA presentation/render path
with GPU queries disabled; its double-refresh root cause remains unproven.
Repeat without heavy diagnostics and measure battery power before making an
energy claim. Physical button/touch/hotplug, suspend/resume, all firmware/device
families, dirty-TV generation reuse and broader menu/video activity remain open.
The GBA double-refresh intervals, general startup/return latency and full active
60 fps are separate unresolved gates. Keep full-detail models, cameras, durable
profiles, editor drafts and power settings unchanged.
