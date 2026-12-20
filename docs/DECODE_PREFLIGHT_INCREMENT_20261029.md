# Decode preflight increment — 29 October 2026

Implemented, host-tested and temporarily device-tested; recovery/audits clean.
Installed Slotted + ax is restored. No permanent install or new CFW acceptance.

The 32 MiB queue profile cannot admit a 4096x4096 texture's conservative 64 MiB
RGBA forecast. The normal foreground path cancels speculation before decoding
an oversized image alone. Queuing smaller shells/labels behind that first TV
image therefore did work that opening was guaranteed to discard.

Return preparation now checks that first prepared TV image before adding any
speculative jobs. If its forecast is unknown or exceeds the queue allowance,
the batch is canceled immediately. Opening follows the existing synchronous
decoder with the same pixels, geometry, sampling and authored layout. The
queue logs `return-fallback` and zero queued output/reservations. A first image
that fits exactly remains eligible; later oversize assets retain normal
foreground fallback. The legacy diagnostic scheduler is unchanged.

`--decode-budget-mb 32|64|256` temporarily caps the startup/return queue for
tests. It cannot raise the RAM-derived allowance. The worker validates the
value and binary capability before stopping the frontend and records the
requested ceiling. Invalid environment values leave the normal allowance.
This ceiling does not cover streaming-ahead images, SDL_image scratch space,
mesh data or GPU allocations. A large foreground image still needs its full
source output allocation; a 4096 RGB image alone can exceed 32 MiB. No lower
resolution or replacement model is introduced.

## Verification

- ARM `16fa70c1cc64dac01e276cc4e6c6489017f304fd58c2d70bca60b7b48f195a32`,
  verified SDK `/home/mads1/slotted-asset-pool-20261028`, source pin
  `4041b56a714265de81de8165b34fbd10f313a891`, GCC 13.3, 30 verified inputs.
- Host `691218293ba867073ceb65d85c49a72e613d5d3733b240a4f1078a75204e536f`.
  **78 exact default-budget native images**, plus **10 at 32 MiB and 10 at
  64 MiB**, matching launch records and zero GL errors. Full motion/CRT, both
  viewport aspects, current local GBA geometry and authored cameras retained.
- The 32 MiB GBA/PVM return logs exactly one first-image fallback, no model
  speculation and zero return-queued output/reservations. The 64 MiB case
  retains model speculation and has no first-image fallback. Measured queue
  reservation peaks stay at or below the requested 32/64 MiB limits.
- C++ room/resource checks pass. Resource-policy tests cover all RAM classes,
  ceilings that never increase allowance, invalid values, unknown/oversized
  first images and exact-fit admission; ASan + UBSan pass.
- Python suite: 101 tests, 100 passed and one skipped. Initial module-style
  invocation exposed a test import-path dependency; the corrected established
  top-level test path passes. No production change was needed for that import.

Protected session `slotted-ui-20261029-020958-473e71` is COMPLETE. Two real GBA
launches/returns with the 32 MiB ceiling on the **2 GiB reference handheld**:
playcount 0 -> 1 -> 2 exactly once, restored afterward. Both return plans skip
unusable speculation. Preparation intervals were 6,348 / 6,032 ms; these are
functional fallback checks, not a speed claim or matched timing comparison.

During the games frontend RSS fell to about 160/176 MiB. Scene resources still
leave emulator headroom. Recovery restored 336 data + 3,470 runtime files with
empty changed/new audits; 1,700 runtime copies verified. Four modified and two
new trial files were preserved by the existing recovery process before the
original state was restored. All 12 authored profile hashes remain unchanged.
Installed Slotted + ax remains
`a1780e4a4ecdd08c50163f89e11ef1e35271ff4015838c865ad9532fc852c2fc`.
Art Book remains installed. Original models, drafts, settings and saves remain
protected. This does **not** establish acceptance on a physical 512 MiB/1 GiB
device, a smaller GLES texture limit or another firmware.

Evidence: `build/sbc-performance-20261029-decode-preflight/`, before copies,
narrow source manifest/diff, copied build receipts, native comparisons, policy
tests and final device report. Related sustained baseline and the explicit
idle implementation contract are in `FRAME_PACING_BASELINE_20261029.md` and
`ADAPTIVE_IDLE_IMPLEMENTATION_PLAN_20261029.md`.

Next: instrument the remaining swap wait and supported GPU timings on the
measured GBA route before selecting a full-quality render optimization. Then
integrate activity/deadline/dirty-TV reporting and wake ownership for idle.
