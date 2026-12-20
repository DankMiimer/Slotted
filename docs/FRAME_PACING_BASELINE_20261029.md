# Frame-pacing baseline — 29 October 2026

Measured on the RG34XXSP in a temporary Slotted trial, full motion, CRT, Old TV
home and the current authored console layouts/models. This is an instrumented
baseline, not completion of the 60-fps or adaptive-idle work.

| Settled view, approximately 24 seconds | Frames | Average fps | p95 interval | Worst interval | Process CPU, one core |
|---|---:|---:|---:|---:|---:|
| Home, selected console breathing | 1,449 | 59.53 | 17.24 ms | 25.69 ms | 47.3% |
| GBC table | 1,450 | 59.44 | 17.56 ms | 33.23 ms | 49.2% |
| Current local GBA SP table | 1,238 | 50.97 | 33.82 ms | 34.84 ms | 46.0% |
| Quiet main menu on GBA/PVM TV | 1,430 | 59.36 | 17.62 ms | 41.42 ms | 53.2% |

The exact recorded intervals and counts are in `pacing-checks.json`. Buffered
log boundaries differ slightly from the 24-second CPU measurement windows;
fps uses the sum of the captured frame intervals. This table measures the
frontend loop, not physical scanout. CPU is process CPU time per wall second,
where one fully occupied core is 100%, not total SoC load. No battery-power
measurement or energy-saving claim is made. Temperatures were recorded and
firmware clocks/governors/thermal protection were not changed.

The GBA trace has 209 intervals over 25 ms out of 1,238. Several two-second
segments dip to 44–50 fps even though scene-call CPU/wait time averages only
about 2.6 ms. Later segments recover near 60 fps with the same model. Existing
CPU spans do not identify GPU execution, swap/presentation waits or transient
DVFS. The next diagnostic should split swap time and collect supported,
nonblocking GPU query results alongside clock/thermal samples. Do not reduce
source detail, alter authored cameras or override firmware power protections.

The quiet menu still redraws its 640x480 TV framebuffer and composites at near
60 fps. Its UI rendering averages 3.34 ms. The settled 3D scene is mostly reused,
but that alone does not provide adaptive idle. Explicit activity/deadline data,
dirty TV generation and wake ownership are still needed before slowing updates.
Full-motion breathing, game video, marquee/description scrolling, held-input
repeat, status changes, menus, screensavers and worker completions must remain
live. Re-enabling the stock 40 ms idle wait would damage active animation.

Session `slotted-ui-20261029-015816-4c2b7a` is COMPLETE. Candidate
`0d0b2b5733f87ac96a145446d8d9a655733ad09aa74f5aadef7a8616615f1d18`.
No games were launched. The ordinary menu accepted down/up/back and returned
to the console. Recovery restored 336 data + 3,470 runtime files with empty
changed/new audits; 1,700 runtime copies were verified. Installed Slotted + ax
`a1780e4a4ecdd08c50163f89e11ef1e35271ff4015838c865ad9532fc852c2fc`
was restored. No permanent install, reboot-persistence change or public push.

The preceding session `slotted-ui-20261028-164414-705f5f` FAILED when its checker
stopped before the menu measurement completed. Its worker timed out and cleanly
restored all protected data/runtime files and ax. The subsequent user-reported
restart booted ax with Slotted and no game. Partial home/GBC samples from that
failed run are retained separately and are not used in this table. The rerun
filters incomplete log rows, waits for buffered menu state and captures errors
with a bounded recovery request instead of leaving a checker failure silent.

Evidence: `build/sbc-performance-20261029-pacing-baseline/` and the retained
failed session in `build/sbc-performance-20261028-pacing-baseline/`.
