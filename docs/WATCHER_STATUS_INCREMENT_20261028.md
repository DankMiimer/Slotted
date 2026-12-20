# Status-widget construction without watcher-lock waits

28 October 2026. **Implemented, host-tested and temporarily device-tested.**
Continues the [loading plan](SBC_PORTABILITY_PERFORMANCE_PLAN_20261028.md) and the
[9.6-second constructor diagnosis](LABEL_RESIDENCY_INCREMENT_20261028.md#newly-isolated-blocking-view-constructor).
Installed ax is retained. No permanent deployment or public push was performed.

## Result and scope

The battery/network status widgets and room status now read coherent published
values without looking up watcher objects. A controlled five-second hold of the
existing watcher registry reproduced the original blocking path and verified
that the new path can construct the same GBC view while that lock remains held.

| Measurement | Blocking lookup reference | Snapshot readers |
| --- | ---: | ---: |
| GBC view construction (`vc-getGameListView:gbc`) | **4,765.530 ms** | **84.648 ms** |
| Home input handler | 4,771.373 ms | 90.866 ms |
| Button injection -> observed native request | 5,068.571 ms | 631.448 ms |
| Registry released before request appeared | yes | **no** |
| Room frames in the interior of the held-lock interval | **0** | **265** |

The injection interval includes controller tooling, input scheduling and polling;
the view-construction probe isolates the synchronous constructor work. The frame
count uses the interval from 500 ms after hold start to 200 ms before release.
It demonstrates responsiveness in this probe, not general 60 fps acceptance.

Both runs used the same ARM binary, assets, Old TV home, full motion, remembered
GBC focus, bounded decoding and RAM-scaled caches. The reference reintroduces only
the old constructor lookup through `SLOT_STATUS_READS=legacy`; both modes use the
new published values and UI-thread updates. This is a causal injected-lock pair,
not a median of independent cold starts or a timing comparison of whole releases.

The ordinary menu opened and closed during a second five-second lock hold in
both modes. Snapshot mode recorded 255 room frames, including 192 menu frames,
in that hold's interior. The reference menu did not encounter a new status-widget
constructor and was responsive too; no menu-speed improvement is claimed.

This removes the measured status-widget lookup wait. It does not eliminate all
possible frontend I/O stalls. The particular slow watcher from the earlier
9,616 ms natural stall was not identified. The earlier 13,142 ms combined
library outlier also remains unresolved rather than being declared fixed.

## Implementation

- `SlotStatusSnapshot.h` holds one lock-free 32-bit atomic word for battery
  fields and one for network/airplane fields. Each record is coherent without
  spinning, a registry lock, a watcher pointer or a 64-bit atomic dependency.
  Battery levels use a signed 30-bit field; actual platform values are percent
  readings. Unknown/absent states and charging are preserved.
- The existing battery and network watchers publish after completing each
  measurement, including unchanged measurements. New watcher construction
  resets its record. Their query functions, intervals, registry locking,
  notification machinery and object lifetimes are unchanged.
- `BatteryIconComponent`, `BatteryTextComponent`, `NetworkIconComponent` and
  `ControllerActivityComponent` seed from snapshots and compare current values
  in their normal UI-thread updates. They no longer register as watcher
  subscribers or mutate widget fields from watcher callbacks. Normal construction
  and destruction take neither watcher registry nor notification locks.
- Battery icon/text updates no longer repeat the platform battery query on the
  UI thread. Existing icon thresholds, text sizing and controller behavior are
  retained. Battery/network setting changes and image-theme refreshes apply
  without waiting for another sensor change.
- Room status uses the same published data, replacing its process-lifetime
  subscriber/seed lookup. Before the first measurement it shows unknown status;
  during a slow check it keeps the last completed value. No UI-thread sensor or
  network query was added.

`tools/frontend/status_patch.py` regenerates the pinned upstream component and
watcher edits through exact anchors, invoked by `apply.py`. Both module and
direct-script apply commands work. Private candidate packaging now retains this
new generator alongside the overlay, so its source receipt remains complete.
Frontend pin remains `4041b56a714265de81de8165b34fbd10f313a891`.

The code uses no new status thread or continuous file polling. Normal widget
updates read atomic values; existing watchers perform measurements. Adaptive
idle wake/deadline scheduling is a separate remaining task.

## Verification

The C++ snapshot checks cover signed levels, coherent battery/network fields,
reset, concurrent publication and 100,000 reads while a registry-like mutex is
held elsewhere. ASan and UBSan pass. The complete existing C++ room/resource
suite also passes, including unchanged authored-profile hashes.

Host checks exercise the real four widget classes after SDL/renderer startup:
**15 runtime checks pass**, covering percentage text, icon thresholds, charging,
no battery, unknown percentage, connected/disconnected, airplane mode, controller
status, settings toggles and theme refresh without a sensor change. These use
scripted status values; they are not physical charger/Wi-Fi toggle tests.

**78 full-motion/CRT RGB image comparisons pass exactly**, with matching launch
records and zero GL errors, against the previous label-residency host captures.
No masks, tolerances, camera changes or baseline replacement were used. The
controlled short-description fixture is the same as that prior checkpoint.
Native captures: `/home/mads1/slotted-status-native-20261028`.

Host-only fixture additions suppress real snapshot publication when
`SLOT_ROOM_TEST_STATUS` supplies scripted values; they are absent from the ARM
sources. The existing host-only Window fixture is preserved. Ordinary native
captures run without that injection flag.

The relevant Python suite passes **96 tests**, including candidate-source
packaging and the prior native/trial/publication/editor/upload checks. The
packaging test verifies that the new patch generator is retained and authored
models/profiles are left alone.

ARM candidate:
`94a33b2802b65267c6e92355f2ae9453e682ac62a416a27d9919ba8669c9546c`.
Host:
`bcf77a6bcaac76daa96942a5f410fa5dd26469a976946f0b561587dae7c95ab0`.
Verified ARM SDK: `/home/mads1/slotted-asset-pool-20261028`, 30 verified inputs.
Host: `/home/mads1/slotted-asset-pool-host3-20261028`.

## Protected device trials

Reference: `slotted-ui-20261028-152321-50038d`; snapshot mode:
`slotted-ui-20261028-153308-0537b5`. Both completed ordinary menu checks and
two real GBC launches/returns each, with playcount **1 -> 2 -> 3 exactly once**.

The optional developer probe is deliberately constrained: trial `--watcher-probe`
sets an owned `/tmp/slotted-trial-logs/<session>` directory. The checker arms a
single 5,000 ms hold there; the watcher consumes that trigger while it owns its
normal registry lock, and writes held/released markers. It does not change
sensor values, network settings, saves or persistent clock/power policy. With
the environment unset there are no probe file checks. `--status-reads` and probe
capabilities are validated before the frontend is stopped.

Per-check wall/thread-CPU spans identify watcher types in the optional tmpfs
startup trace. Timelines correlate adjacent `image-cache` and `library-begin`
markers; SDL performance-counter and chrono absolute epochs are not assumed
to match. No per-frame SD logging was introduced.

The new spans also measured `CheckUpdatesComponent` taking 4,334 ms wall time
with 0.608 ms thread CPU in the reference session, and 1,262 ms in snapshot mode.
Thus an unrelated update check can hold the registry for seconds. This identifies
a slow check in these trials, not the proven owner of the earlier natural 9.6 s
event. The snapshot path does not wait for it.

Both recoveries restored **336 data + 3,470 runtime files**, with empty
changed/new audits, and verified 1,700 runtime copies. Original playcount,
saves, settings, models, labels and layouts were restored. Authored JSON and
browser drafts were not changed. Art Book Slot remains installed.
The final read-only query verifies Slotted + ax
`a1780e4a4ecdd08c50163f89e11ef1e35271ff4015838c865ad9532fc852c2fc`,
no running game, and retained Art Book Slot. Authored profile hashes match the
before-state manifest.

Startup opening was 2,141 ms reference versus 2,170 ms snapshot; the two return
preparation intervals were **4,192 / 3,603 ms** versus **3,446 / 3,582 ms**.
This pair is not evidence of a general startup/return improvement. Large prepared
texture decode/upload still dominates return preparation, typically ~3.5 s.
No extra device/CFW, physical status-toggle, reboot or idle-power acceptance is
claimed. Original geometry, materials, source resolution and authored cameras
remain unchanged. The earlier label cache remains bounded; QOI remains off.

Evidence, build receipts, before copies, source/output manifests, reports and
measurements: `build/sbc-performance-20261028-watchers/`.

## Next action

Measure and reduce the large TV/table texture decode/upload work during game
return and first visits, while keeping the current room alive and respecting
emulator memory release. Retain watcher spans for any other slow check or
library outlier. Then complete active-60-fps/adaptive-idle scheduling and the
firmware/device matrix. Keep ax installed pending the wider acceptance gates.
