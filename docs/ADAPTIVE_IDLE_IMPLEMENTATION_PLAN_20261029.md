# Adaptive idle implementation plan — 29 October 2026

Scope 1 (quiet main menu) is implemented, host-tested and temporarily
device-tested on RG34XXSP/KNULLI; installed ax is retained. The wider contract
below remains the implementation plan. This refines the idle
increment in `SBC_PORTABILITY_PERFORMANCE_PLAN_20261028.md` using the sustained
measurements in `FRAME_PACING_BASELINE_20261029.md`.

Before scope 1, the room explicitly paused ordinary PowerSaver and cleared its
idle lock after rendering. Quiet menus still rendered near 60 fps, using about
half a CPU core. The room retains paired PowerSaver ownership while the new
audited scheduler governs its quiet root menu. Stock
PowerSaver's default 40 ms event wait cannot simply be restored: it adds delay
over animation/vsync. Scene-cache reuse is a drawing optimization, not proof
that no animation, timer, input or video frame is due.

## 1. One explicit schedule contract

Add a small shared activity/deadline record, consumed by the main SDL loop:

- Active work requires the normal refresh cadence. Unknown components and
  unsupported player implementations conservatively report active.
- Quiet work reports its earliest next deadline in a monotonic clock, plus a
  revision/wake generation. Merge deadlines by minimum and activity by union.
- Dirty TV content and changed 3D composition have separate generations. A new
  video frame changes the TV generation even when furniture/camera is static.
- Preserve the current PowerSaver pause ownership while the room owns pacing.
  Other themes and emulator lifecycle keep their existing behavior.

Start with the quiet main menu, then extend audited component families. Do not
enable broad idle based on elapsed input time or repeated identical 3D poses.
Selected carts/consoles have a breathing animation, including a delayed start.
They remain active throughout their cycle. A saved camera must land exactly.

## 2. Report activity at the owner

| Owner | Required report |
|---|---|
| Tabletop/stream | Camera/hover/fade/insert/eject/launch/travel/warm-up activity, incomplete assets and completed generation |
| Home/presentation | Held axes/buttons and repeat deadlines, channel changes and pending launch ownership |
| GUI components | Animation maps/storyboards, marquee/description scroll phase and next delay, selection transitions |
| Video player | Playing/paused/stopped and next available frame; use active fallback if no reliable deadline |
| Window | Posted UI work, notifications, help/status changes, screensaver/sleep deadlines and active modal transitions |
| Status snapshots | Changed completed reading; no blocking registry lookup on the UI thread |

`GuiComponent::isAnimationPlaying(slot)` alone is insufficient: TextComponent's
marquee and ScrollableContainer's delayed scrolling have independent timers.
Audit component implementations before opting them into quiet scheduling.
Require a conservative default so new widgets cannot silently stop animating.

## 3. Reliable wake protocol

Use a thread-safe revision and a coalesced SDL custom event. Publish completed
work before raising the revision/wake. Producers do no GL work and notify
outside stream/watcher locks. The consumer acknowledges the event, recomputes
activity and checks revisions before waiting. A producer racing with that
acknowledgment must leave either a pending event or a changed revision.

Handle event-queue push failure by clearing the coalescing flag and retaining
the changed revision. Initially cap quiet waits at 100–250 ms as a fallback;
do not wait indefinitely on a potentially lost completion/status event. Avoid
using PowerSaver's conditional refresh event as the only wake while its state
is deliberately paused by the room. Keep the queue's upload ticket protocol:
a quiet renderer must wake and grant work rather than deadlock a worker that
needs an owner-context handoff.

## 4. Preserve time and input semantics

Wait until an absolute next deadline, subtracting work and swap time already
spent. Do not add a full idle period after a vsynced frame. An input event exits
the wait immediately and restores active cadence before its first animation.
Held input stays active and keeps existing repeat timing.

Do not pass the entire idle sleep as the first step of an animation created by
the waking input. The stock standby path already resets its animation clock
on input; preserve the equivalent behavior while allowing clock/screen-saver
deadlines to use elapsed wall time. Timer wakes and input wakes differ here.
Retain the existing game launch validation, exactly-once owner and complete GL
release. Clear stale deadlines/revisions on graphics teardown and theme change.

## 5. Validate in this order

1. CPU-only scheduling tests: merge/deadlines, input wake, repeat, timer wake,
   revision races, failed event push, cancellation and no catch-up bursts.
2. Native correctness: full/reduced motion, delayed breathing, video/scrolling,
   menus/notifications/status, all TVs, 3:2/4:3, retained insertion and exact
   authored endpoints. Unknown component fallback remains active.
3. Protected physical A/B: sustained GBA route with swap/GPU/clock attribution;
   quiet-menu redraw/CPU counts and measured wake latency; held input, worker
   completion, screensaver, sleep/wake and real game launch/return.
4. Repeat without heavy diagnostics; record battery power separately before
   claiming energy savings. Run on each accepted device/CFW profile.

Leave installed ax and user power/thermal settings intact until the broader
acceptance gates pass. No governor override or model/camera degradation is part
of this design.

## 6. Scope 1 checkpoint

Read `IDLE_MENU_INCREMENT_20261029.md`. Same-binary five-interval hardware pair:
quiet-menu median **59.568 -> 9.972 fps**, CPU **57.368 -> 19.998% of one core**,
or **65.14% less CPU / 83.26% fewer redraws**. Home/GBC breathing stay near
59.5 fps. Held input, posted modal/notification wakes, two exactly-once real GBC
launch/return cycles and random-video screensaver/wake pass. All three trials
are terminal COMPLETE with clean 336 data + 3,470 runtime audits and ax restored.
120 final native captures pass; source/policy and sanitizer checks pass.

Implemented subset: explicit conservative owner activity, a bounded 100 ms
deadline, coalesced SDL wake/revision, failed-push fallback, animation-first-step
reset and graphics-lifecycle reset. Unknown widget/view/video paths stay active.
This does **not** yet implement separate dirty-TV/composition generations or
video frame deadlines. CPU is measured; battery power is not. Screensaver
opening still has a measured ~942 ms UI pass, separate from its timer deadline.

Exact next scope: follow `DIRTY_TV_IMPLEMENTATION_PLAN_20261029.md`. Extract
lifecycle/native-frame preparation from TV painting first: the current render
call also starts the saver and queues the room/status. Then introduce content
generations while preserving active fallback, and audit each additional
menu/video owner before enabling reduced cadence. Keep GBA investigation independent and
retain installed ax until broader acceptance. More physical devices/CFW,
suspend/resume, power measurements and lighter-instrumentation repeats remain.
