# Frame attribution — 29 October 2026

Implemented, host-tested and temporarily device-tested diagnostics. All three
device recoveries/audits are clean; installed Slotted + ax is restored. GPU
values remain provisional. No render-speed, idle-power, new firmware or
permanent-install milestone is claimed.

The optional room log now records `swap_ms` around the main loop's existing
`Renderer::swapBuffers()` call. Swap includes graphics completion/driver and
presentation/vsync waiting; it is not a GPU draw duration. Render ordering,
frame pacing, cameras, asset quality and firmware power settings are unchanged.
The wrapper does no timing calls when room diagnostics are disabled.

`--gpu-timing` exposes the existing optional extension queries through the
protected trial tool. It validates the boolean and candidate capability before
frontend shutdown, records the request and restores the prior environment.
Unsupported or zero-precision counters leave GPU timing disabled. Per-frame
logs stay on tmpfs. A private checker samples clock/governor/thermal files at
1 Hz without writing any firmware power settings.

## Initial capture

Candidate `215f74727f867f5b119145cec390bbc9ce2f29887d5cb2401a64217b035c9a4a`,
session `slotted-ui-20261029-021913-bfc776`, four approximately 24-second settled
segments, same full-motion/CRT routes as the earlier baseline:

| View | Average fps | p95 frame interval | Mean swap wait | p95 swap wait |
|---|---:|---:|---:|---:|
| Home hover | 59.57 | 17.09 ms | 12.33 ms | 14.01 ms |
| GBC table | 59.49 | 17.23 ms | 12.08 ms | 14.01 ms |
| Local GBA SP table | 48.75 | 33.70 ms | 15.49 ms | 28.94 ms |
| Quiet main menu | 59.57 | 17.50 ms | 10.59 ms | 13.14 ms |

GBA's 926 intervals at or below 25 ms averaged **16.775 ms**, including
**11.937 ms swap**, **2.645 ms scene call**, **1.578 ms UI**. Its 264 longer
intervals averaged **33.619 ms**, including **27.961 ms swap**, **3.221 ms scene
call**, **1.791 ms UI**. Most of the extra interval is observed inside swap.
This localizes the wait; it does not identify whether GPU execution, driver
scheduling, presentation or clock transitions caused the missed refresh.

Observed CPU governor was `schedutil`, GPU governor `simple_ondemand`; GPU clock
samples included 240/420/696 MHz. One-second samples cannot establish the clock
at a particular missed frame or prove causality. No governor/thermal override
was used. These are instrumented observations, not a clean performance A/B.

## GPU data integrity

The original query path produced an impossible two-second average of
**359,120.81 ms** for composite work. That raw capture is retained and its GPU
averages are not accepted as a bottleneck measurement. Zero samples likewise
do not imply zero GPU cost.

The follow-up adds per-query pending leases, all-pending disjoint invalidation,
matched begin/end calls, advertised counter-bit checks, a post-collection
disjoint-window check and a CPU wall-time upper bound. Pending objects are
polled on later frames and are not overwritten or waited on. A counter window
that could overflow is discarded. Plausible values may not exceed submission
to result-read wall time, allowing 1 ms for timer precision/rounding. Real long
stalls remain possible when the counter width and elapsed wall time allow them.
The first 16 rejected raw values remain in the optional log; accepted,
unavailable-poll, disjoint-discard and rejection counters accompany each summary.
Plausibility is not calibration or proof of every surviving driver value.

The implementation follows the availability, disjoint and precision constraints
in the [Khronos EXT_disjoint_timer_query specification](https://registry.khronos.org/OpenGL/extensions/EXT/EXT_disjoint_timer_query.txt).
No synchronous GPU wait or new `glFinish` is added by this increment.

## Verification checkpoint

The initial build passed 40 exact native flow/GBA images and 10 additional
GPU-enabled GBA images, matching launches and zero post-frame GL errors. Its
four-segment device trial is COMPLETE: no game launched, menu navigation/back
passed, 336 data + 3,470 runtime files restored with empty changed/new audits,
1,700 runtime copies verified, installed Slotted + ax restored.

The intermediate pending-lease/wall-bound build `4b4cc70cb316d1b7690b897441a895e61f8dd05cfc487d83685e59b291039091`
passed 20 more exact GBA images with timing off/on. Swap rows were present and
GPU validity summaries were opt-in. Its protected four-segment session is
`slotted-ui-20261029-023508-998620` is COMPLETE with clean recovery/audits. GBA
again measured 50.23 fps / p95 33.69 ms in that diagnostic pass.

The final counter-width/post-read-window refinement is ARM
**`8a5df0cc84dbcf5dd26a1a87294d0988f7e1513a618d16f48e29fc9548b34797`**,
host **`4c007f5d54d3338529b9e0d66069bcb9dbb1d1422bf219a1fb1a04243468fd35`**.
Verified SDK `/home/mads1/slotted-asset-pool-20261028`, pin
`4041b56a714265de81de8165b34fbd10f313a891`, GCC 13.3, 30 verified inputs.
It passed **20 exact native GBA images**, timing off/on, matching launches,
zero post-frame GL errors, populated swap rows and opt-in GPU summaries.
The deliberate host Window fixture was retained.

Final session **`slotted-ui-20261029-024251-e385c6`** is COMPLETE. Its GBA
segment measured **49.14 fps / p95 33.75 ms**, quiet menu **59.49 fps**.
GBA's 958 normal intervals averaged 16.790 ms / swap 11.940 ms; its 258 longer
intervals averaged 33.565 ms / swap 27.903 ms. This reproduces the earlier
localization. Different diagnostic passes are not a performance A/B.

The final driver advertises 64 counter bits. The captured summaries contain
4,100 accepted-by-checks results, 3,371 unavailable polls, zero disjoint discards
and **137 rejected implausible results**. The driver still returned out-of-bound
values despite reporting no disjoint event. The guard catches those values;
it does not repair or calibrate the GPU clock. Pending/unavailable filtering
also biases the surviving sample population. GPU averages remain unsuitable
for causal attribution until independently validated. Presentation waiting is
outside those query durations in any case.

Each of the three trials restored **336 data + 3,470 runtime files** with empty
changed/new audits and verified 1,700 runtime copies. No games launched in these
diagnostic trials; ordinary menu navigation/back passed. All 12 authored profile
hashes remain unchanged. Final read-only verification confirms Slotted + ax
`a1780e4a4ecdd08c50163f89e11ef1e35271ff4015838c865ad9532fc852c2fc`,
no running game and retained Art Book Slot. No permanent deployment/public push.

CPU query lifecycle/bounds tests and ASan/UBSan pass; full room/resource checks
pass on the final source. Python: 100 passed, one skipped. Evidence, intermediate
binaries, narrow source/generated-main manifests and diffs, before copies and
receipts are retained in
`build/sbc-performance-20261029-frame-attribution/`.

Next: implement the explicit activity/deadline/dirty-TV/wake contract from
`ADAPTIVE_IDLE_IMPLEMENTATION_PLAN_20261029.md`, starting with the quiet main
menu and conservative active fallback for unknown widgets. Preserve full-motion
breathing/video/scrolling and exactly-once launch ownership. In parallel planning,
the GBA render/presentation critical path needs a clean GPU-timing-off A/B;
independently calibrate the optional GPU queries before drawing GPU conclusions.
Keep source detail, authored cameras and firmware power/thermal policy intact.
