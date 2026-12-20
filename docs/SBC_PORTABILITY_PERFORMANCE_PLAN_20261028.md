# Slotted: loading, 60 fps and handheld portability

28 October 2026. Research and implementation plan requested by the user.
Status: **source-reviewed and asset-inventoried; no runtime change, build,
device deployment or new hardware performance result in this increment.**

## Recommendation

First improve the existing native renderer's asset lifetime, upload scheduling
and frame scheduler on RG34XXSP/KNULLI. Then separate platform integration from
that renderer and validate additional firmware families. Keep the user's full
models, materials, registrations, twelve cartridges, authored cameras, room
positions and travel paths. A switch to sprites, decimation, smaller textures
or longer animations is not the proposed fix.

The largest concrete opportunities are:

1. Share immutable console/cartridge geometry between home and console scenes.
   The pool currently shares images and prepared TV/table models, but console
   construction still reads, validates, splits and uploads its geometry again.
2. Move synchronous startup/game-return preparation into a bounded pipeline;
   prepare a lossless runtime cache so large images need not be decoded anew.
3. Replace the room's permanent power-saver override with deadline-based
   rendering: 60 fps while moving, fewer draws when the picture is unchanged,
   and immediate event-driven wakeup.
4. Add capability/firmware adapters and distinct build receipts. Today's
   "standalone" package is a self-contained **KNULLI frontend bundle**, not a
   firmware-independent executable or an XML theme that works on every ES fork.

This extends phase 4 of [the earlier forward plan](FORWARD_PLAN_20261023.md).
Its completed publication, clean-build and host-harness work should be reused.
The accepted behavior remains [Slotted plan section 11](SLOTTED_THEME_PLAN.md#11-latest-user-clarification-one-persistent-room-20-october).

## 1. What the current theme and editor actually do

### Runtime

| Part | Current behavior and implication |
|---|---|
| `tools/slotted/build.py`, `theme/slotted/` | Generate theme XML, retro TV skins, list surfaces and settings. Change the builder when changing generated output. Slotted has no Art Book Next dependency. Some generated comments still describe the historical copy-from-Art-Book install; the newer standalone packager includes the runtime explicitly. |
| `tools/frontend/apply.py` | Patches the pinned KNULLI EmulationStation tree. Integrates system/home views, the real game launch owner, Window rendering and game-exit hooks. This native extension is essential to the 3D experience. |
| `SlotPresentation.cpp`, `SlotHome.cpp` | Translate library selection, inserted games and accepted controls into scene requests. A shared tabletop survives ordinary navigation. Room-session state preserves loaded media independently of GPU objects. |
| `SlotRoomHost.cpp` | Draws normal ES widgets into a 640x480 TV framebuffer, composites it into the native room at the physical output size, and selects TV menu colors. It currently redraws the TV GUI each room frame and pauses ordinary idle waiting. |
| `SlotTabletop.cpp` | Loads native binary meshes, registrations and image textures; manages GLES resources, scene caching, region redraw, glass/screens, culling and camera composition. Full models already use prepared native geometry; GLB import is not the normal on-device load path. |
| `SlotTabletopStream.inc` | A worker and shared EGL upload context prepare scenes, cancel superseded generations and prefetch. Three scene cores, six prepared furniture/TV entries, a 768 MiB soft GPU estimate, a 256 MiB MemAvailable reserve and a 64 MiB decoded-ahead cap govern retention. These fixed values need target profiles. |
| Real game launch | `doLaunchGame` calls `shutdownTabletop()`. Workers, GL assets and caches are released before the emulator runs. On exit, `roomGameEnded()` starts image predecodes, but the first room is still reopened synchronously. Releasing memory protects the emulator; the recovery path needs improvement. |

Already implemented: asynchronous preparation, request generations, speculative
prefetch, shared image leases, prepared furniture reuse, shader-binary caching,
GPU-fence context handoff where supported, scene reuse and partial redraw,
incremental driver warmup and parallel game-return image decoding. These are
starting points, not missing features to propose again.

The latest handoff records frontend ax SHA-256
`a1780e4a4ecdd08c50163f89e11ef1e35271ff4015838c865ad9532fc852c2fc`
as installed, plus later source/build candidates. **No live device query was
made for this analysis.** The handoff's earlier au measurements include about
11.9 s to settled startup home, 5.0 s for first post-game B-to-home settling,
and roughly 848 ms for the first post-game room frame. They identify historical
problem areas; they are not new measurements of today's device or source.

### Editor and durable state

The Python loopback server supplies Three.js previews built from the same native
mesh/UV assets and registrations. Console studio uses `editor.js`; room/home
studio uses `room.js` and `source-models.js`. Room studio caches prepared models
and consoles within the page and clones instances. Console studio has a
separate loader; each page has its own texture cache. Both render continuously.

`scene-layouts/*.json` is authoritative; `.scene`/`.world` files are derivatives.
The editor retains browser drafts, undo history, explicit camera capture,
history backups and device-import drafts. Room/home saves use an expected
source hash to refuse stale writes. Console `save_profile()` preserves
equivalent native values and writes a verified history copy, but its current
save API does not have that same per-document expected-hash contract.

Batch upload already uses the project's snapshot/apply/verify/restart/audit
transaction and capability checks. Extend it for new target profiles and
derived asset formats; do not replace it with broad filesystem syncing.

## 2. Loading findings and proposed corrections

### A. Console geometry is not pooled at the asset level — high priority

`ScenePool` holds images and prepared furniture/TV `Model` objects.
`loadConsole()` calls `mesh()` and `splitControls()` for each constructed console.
Home and a console table can therefore hold separate uploaded geometry for the
same console. An evicted scene reconstructs it, and a new index-buffer identity
also loses previous driver-warmup history. `media()` retains shells within a
scene core, rather than providing one global immutable shell asset per variant.

Introduce an immutable asset record after validation/control splitting:
shared vertex/index buffers, texture leases, bounds and control/LCD/hinge
registrations. Keep placement, lid/flap/power state, hover, selected game and
label textures in scene instances. Do not share mutable animation state or
run `splitControls()` against already shared buffers.

Key records by prepared source identity, registration version, chosen model
variant, texture sampling settings and GL context generation. A compiled
manifest can supply hashes; avoid hashing large files on every navigation.
Invalidate through the uploader's changed-asset receipt. Retain labels by game
identity separately from reusable shells. Regional consoles and alternative GBA
models must remain distinct.

Gate: home -> NES -> home -> NES creates no second geometry upload for the same
asset while retained; images, cameras, controls and launch records agree with
the native baseline. Record cache hits, actual leases released and memory after
eviction, not just eviction events.

### B. Texture decode and upload volume are large — high priority

Header inventory of the current local prepared assets, including JPEG as well
as PNG, gives:

| Asset | Geometry in prepared folder | Referenced texture decode estimate | Conservative RGBA + mip storage estimate |
|---|---:|---:|---:|
| Main table | 112 triangles | 48 MiB, one 4096x4096 image | 85.3 MiB |
| TV stand | 1,084 triangles | 48 MiB, one 4096x4096 image | 85.3 MiB |
| Wooden table | 224 triangles | 48 MiB, one 4096x4096 image | 85.3 MiB |
| Old TV | 2,770 triangles | 48 MiB, four 2048x2048 images | 85.3 MiB |
| PVM | 88,865 triangles | 208 MiB, four 4096x4096 images | 341.3 MiB |
| Panasonic | 14,000 triangles | 6.19 MiB | 11.0 MiB |

These are file/header estimates, **not measured RSS or actual driver allocation**.
The geometry totals include folder parts; active hidden-part and lease behavior
can differ. Driver RGB storage, alignment and mip implementation vary. Console
folder totals in the JSON also include alternative/preview images and are upper
bounds, not simultaneous residency. A tiny compressed image file can still have
a large decoded/GPU footprint. This is why geometry decimation alone would miss
much of the loading problem.

Build a versioned, disposable runtime texture/mesh cache from the originals:
exact decoded base pixels, precomputed mip levels that reproduce current
sampling, validated upload-ready mesh data and baked bounds/control splits.
Evaluate a simple lossless chunked format or a suitable container; no runtime
compression format is mandated before measurements. Bind cache entries to
source hash, format/version, pixel layout and relevant capabilities. Write them
atomically; rebuild corrupt/stale entries. Keep authored JSON and original assets
outside the cache. Confirm license/change notices for derivatives.

Compare PNG/JPEG decode against raw or losslessly compressed cache reads on the
actual SD card. Raw pixels increase storage and I/O substantially; cache files
are not automatically faster. Test one table and one TV before converting the
whole library. GPU-compressed ETC/ASTC formats would be a separate, explicitly
reviewed quality option, with extension checks and an uncompressed fallback.
GLES2 must not acquire an ETC2/ASTC requirement.

### C. The upload worker is asynchronous but uploads still serialize — high priority

`SceneStream::begin()` waits for motion to stop and an upload ticket/awaited
request. `finish()` calls `glFinish()` per upload scope. `image()` uploads a
whole image and generates mipmaps before completing its scope. Driver warmup
uses bounded batches, but a single large texture operation can exceed a frame
budget. Source comments and existing logs already acknowledge upload waits and
first-use driver costs.

Separate read/decode, upload and first-use warmup queues. Give visible work
priority over neighbors, cancel stale work promptly and cap queued bytes as well
as job counts. Start CPU decode when focus predicts travel, before departure.
Use fixed texture allocation plus bounded subimage/mip uploads where the driver
supports and benefits from it. Select byte/time quotas from measured headroom;
the current 6 ms warmup allowance should be evaluated inside the **whole** frame
budget. Replace unnecessary completion waits with tested fences; retain the
safe fallback on drivers without working cross-context synchronization.

Do not simply remove `glFinish`, allow unlimited uploads during flight, or make
animations longer to hide a stall. Test single-context uploads as a fallback
when SDL/EGL sharing is unavailable. Worker work must wake an idle renderer,
otherwise a future idle scheduler could starve its upload tickets.

### D. Startup and game return are separate recovery paths — high priority

Startup's bootstrap already delays complete home-console loading, but initial
table/TV creation, targets, shaders and warming still occur synchronously.
Returning from a game loses the whole GL cache by design. Current return
predecode starts a future per remembered image and does not reuse the stream's
64 MiB decoded-ahead limit; measure and bound this path independently.

Keep the last authored scene, focus, inserted-game state and compiled asset
manifest as small durable/reconstructible state. On game launch, stop workers
and release speculative/large GPU resources. On exit, reopen through a priority
recovery pipeline using the lossless cache, bounded decode workers and the
already known scene dependencies. Avoid a full library scan or model re-import.

On startup, render the room as early as complete visible resources allow and
prepare the authored console fly-in without a blocking model wait. An optional
last-frame bridge could improve first feedback, but it is only a presentation
aid; report separately when the full 3D room becomes interactive. Never count a
cached picture as completed loading or cover delays with a new loading screen.

Do not retain hundreds of MiB of GPU/decoded assets throughout emulation by
default. On high-memory targets, a small retained CPU cache can be evaluated
against emulator headroom and context-loss behavior. A permanent cache daemon
is not needed for the first implementation.

## 3. 60 fps while active, low work while idle

60 fps on a 60 Hz display means a 16.67 ms presentation interval. A frame-rate
average alone can conceal visible stalls. On displays with other refresh rates,
report the actual refresh and pacing; this plan does not change panel timings.
Reducing frontend draws while idle is different from changing physical refresh.

The current room calls `PowerSaver::pause()` and `PowerSaver::lock(false)` to
avoid the stock 40 ms idle wait breaking animation. Selected consoles and carts
also sway continuously in full-motion mode. Simply restoring stock power saving
or sleeping for 33 ms would cause uneven animation or input delay.

Implement an activity/deadline API shared by room, UI, media and loader:

| State | Proposed rendering behavior |
|---|---|
| Input, held navigation/stick, camera travel, insert/eject, launch, hover settling | Render at the display-paced 60 fps target; wake immediately from idle. |
| Video or animated TV UI | Draw when the producer changes, with its next deadline; keep independent 3D motion at 60 fps when present. No video frames are discarded just to claim idle. |
| Settled room | After a short configurable quiet period, allow ambient sway to settle, then reuse the full scene and TV surface. This is an automatic idle policy, separate from the existing Reduced motion setting. Continuous ambient-animation preference necessarily limits power saving. |
| Static room/menu | Wait for input, worker completion, video frames, notifications or the next status/clock/UI deadline; only redraw changed regions/surfaces. A low-rate heartbeat may be retained where a target requires it. |
| Hidden/suspended | Stop scene drawing and speculative work; restore through the platform lifecycle. |

Use monotonic deadlines and `SDL_WaitEventTimeout` on the video/event thread.
Worker completions can post an SDL event. Preserve held-control repeat,
screensaver, menu animations, charging/Wi-Fi changes and audio behavior. Reset
animation deltas on wake so a long idle wait does not cause a catch-up jump.
Avoid a separate fixed delay on top of vsync.

Give the TV framebuffer explicit dirty reasons: list selection/scroll, metadata,
menu/widget animation, new video frame, error/notification and skin changes.
`window->renderContents()` need not recreate identical TV pixels every room
frame. Preserve the existing depth/glass compositing and region redraw; optimize
submission and state changes next if measured GPU time remains over budget.

Initial acceptance objectives, to refine from a fresh baseline:

| Metric | Initial target, not a current result |
|---|---|
| Active rendered work | p95 <= 13 ms and p99 <= 16.67 ms on the first supported device/profile, with presentation intervals and missed-vblank counts reported separately. |
| Warm table navigation | Visible response within one refresh after input; no fresh asset upload for retained objects; no load-induced hold over 100 ms. Authored flight duration is measured separately. |
| Game exit | First responsive full 3D room <= 1 s; warm retained navigation thereafter. Include frontend restoration overhead in the end-to-end result. |
| Cold frontend start | First responsive home <= 3 s after frontend process start as an initial engineering target; also measure power-on -> frontend start separately. |
| Static idle | Near-zero full-scene redraws after settling; immediate input wake. Record CPU/GPU activity and matched-condition battery/power measurements where available. |
| Memory | No OOM, stable repeated-travel high-water mark, bounded temporary decode/upload allocations and sufficient measured headroom for real emulator launch. |

The targets are deliberately testable, not a promise that every SBC can render
every chosen scene at full quality and 60 fps. Low-memory or weaker GPU targets
may remain unsupported for this full 3D profile until measured fixes suffice.

## 4. Portability architecture and rollout

### Separate three compatibility questions

1. Can the renderer build and run on this architecture/libc/SDL/GLES stack?
2. Can its frontend integration provide library, TV menus, input and status?
3. Can its firmware adapter launch the correct emulator once, preserve saves,
   suspend/release display ownership and return to Slotted normally?

A copied XML theme or successful EGL demo proves none of the other questions.
PortMaster support is useful for discovering controls, paths and app lifecycle;
it is not a universal API for launching every CFW's emulators, and a frontend
application is not automatically eligible for the PortMaster game catalogue.

### Refactor seams incrementally

Keep the existing KNULLI frontend as the first host. Move scene assets, room
session, camera/travel, renderer and frame scheduler behind explicit interfaces.
Host services should supply asset/data/cache paths, game/metadata queries, TV UI
surfaces, launch requests/results, input actions, status and suspend/resume.
Retain a single launch owner and normal ES validation on that adapter.

Two delivery paths can then share the same renderer:

- **ES integration:** separately pinned/build-tested adapters for compatible ES
  families. Preserve their native menus, emulator launchers and settings. Avoid
  treating their patches or theme formats as interchangeable.
- **Portable SDL application host:** launch alongside the installed firmware's
  app infrastructure, with a verified exclusive display/input handoff. This can
  reach muOS, Spruce and other non-ES frontends. It requires its own usable
  library/TV-menu/settings host and per-CFW emulator-launch bridge; merely
  extracting `SlotTabletop.cpp` cannot reproduce the present ES-driven TV UI.

Prototype one non-KNULLI host before committing to a broad UI rewrite. Keep
whole-firmware frontend replacement as an optional later integration, after
ordinary app launch/exit and recovery have passed.

### Hardware and firmware capability profiles

Record detected CFW/build, board/SoC, ABI, ELF interpreter/libc symbol baseline,
kernel, RAM availability, display size/rotation/refresh, SDL video/audio backend,
GL vendor/renderer/version, maximum texture size, FBO/MSAA/NPOT capabilities,
fence/timer/program-binary support and shared-context success. Capture the
effective SDL mapping through the real launch chain. Device names and paths
alone are insufficient identities.

The current build tools hard-code AArch64 checks and H700 target libraries;
`SlotThemeRoot.h`, help icons, installer and boot persistence use `/userdata`.
`SlotUploadContext.h` opens `libEGL.so.1`/`libmali.so` itself. Replace these
assumptions with adapter contracts and target-specific build receipts. On Mesa,
Wayland or another vendor stack, ensure the EGL implementation matches the one
SDL uses. Maintain a GLES2 path with optional acceleration features. Never bundle
libc, SDL or GPU drivers merely to force an H700 binary onto another CFW.

Use capability failure messages before mutation. A device limited below the
selected texture size needs an explicit asset/profile decision; it should not
silently downscale the user's originals. Tune memory/cache budgets from measured
target headroom, including UI, framebuffers, active/in-flight assets, driver
allocations, decode queues and emulator requirements. Fixed 768/256 MiB values
cannot be the portability policy for all RAM sizes.

Preserve A-insert/A-again-launch, B-eject/back, spatial navigation and loaded-game
continuity. Offer configurable equivalents for R3 and L2/R2 on devices lacking
stick clicks or extra shoulders, without consuming the firmware's exit chord.
Do not infer face-button position from the printed A/B label. Include reconnect,
axis dead zones, lid sleep and external-controller coverage where supported.

| Order | Candidate family | Integration gate; support is not established by this plan |
|---|---|---|
| 1 | RG34XXSP / current KNULLI | Refresh installed-baseline hashes, complete loading/pacing changes and preserving boot/update/rollback trial. |
| 2 | Other H700 / KNULLI layouts | Same renderer family, separate panel/input/RAM validation; start with 640x480 and 720x480. |
| 3 | ROCKNIX on representative RK3566, then RK3588 devices | Build against that release's userspace; verify compositor/EGL ownership and ES/app adapter. Faster SoC does not prove compatibility. |
| 4 | muOS on a GPU-capable target | First non-ES application-host proof; verify actual frontend launch/cleanup and emulator dispatcher contract. |
| 5 | AmberELEC and ArkOS/dArkOS on RK3326/RK3566-class devices | Check installed ABI and kernel; add armhf where actually required, plus old-driver/input/lifecycle fallbacks. Do not infer 32/64-bit userspace from the SoC. |
| 6 | Spruce on Miyoo Flip; suitable TrimUI/CrossMix targets | Separate adapters and SDL/GPU checks; Spruce and CrossMix are not interchangeable. Verify return to the firmware frontend before optional replacement. |
| Later | Other GPU-capable Linux handhelds | Enter through the same capability and functional gates. Android needs a separate launch/lifecycle/storage effort. GPU-less targets have no evidence-based full-quality 60 fps path yet. |

Expand viewport validation to square, widescreen, rotated and HDMI output after
the existing 3:2/4:3 baseline. Add non-destructive editor aspect presets, TV-canvas
letterboxing and readability/safe-area previews. Existing profiles and camera
coordinates remain authoritative; any framing adjustment is explicitly authored
and saved as a new view/profile, not applied silently at runtime.

## 5. Editor improvements that support the runtime

1. Consolidate duplicate native-mesh/material loading into a reusable module;
   retain separate scene instances and reference-count shared GPU data. Include
   bounded caches, failed-promise eviction and source-hash invalidation. Room
   studio already caches models; improve it rather than adding a second cache.
2. Serve immutable hash-addressed mesh/texture URLs with cache validation.
   Current `reply()` marks responses `no-store`, so page reloads cannot retain
   expensive assets through HTTP caching. Keep mutable profile/API responses
   fresh and preserve loopback/token protections.
3. Render on demand when static; animate only during interaction, orbit damping,
   gizmo changes, camera/path preview, asset completion or UI-dependent preview.
   Suspend hidden-tab drawing. This improves editor power use but is not proof
   of device-frame performance.
4. Add a target-budget view: unique meshes/textures, decoded/upload/mip estimates,
   maximum texture compatibility, active/in-flight residency and dependency
   completeness. Label estimates clearly. Import measured device trial receipts
   for actual load/frame data; desktop WebGL fps is not handheld fps.
5. Add the room/home expected-hash save contract to console saves and exports;
   test two stale browser tabs without overwriting either draft. Preserve
   history, atomic replacement, equivalent native-byte handling and device
   import as a draft. Consider stronger durability after fault evidence.
6. Export a versioned scene/asset dependency manifest for packaging, prefetch and
   cache invalidation. Preview native harness output from that exact export for
   camera, slot, TV clipping, status and twelve-cart checks. Keep Three.js preview
   differences visible instead of promising pixel identity with the device.

## 6. Slot and its forks: cartridge reuse conclusion

Full audit scope, pins, notable forks and the complete repository roster are in
[the fork asset audit](SLOT_FORK_ASSET_AUDIT_20261028.md).

The inspected trees supply **2D cartridge artwork**, not a ready-made 3D model
library. Slot combines silhouettes, neutral shell art, interiors, boards and
game labels. Its `CartFace` contains RGBA pixels/width/height. Several forks add
NES/SNES, Mega Drive and many other media; height-field generation scripts still
produce front-view images, not complete meshes with sides, backs and slot fits.

Consequently these assets could inform optional TV-list thumbnails, shell-color
metadata and label composition after licensing review. They do not directly
replace Slotted's true 3D cartridges or solve table model loading. Extruding a
silhouette would require new back/side geometry, UVs, physical units, labels,
hinge/slot clearance and licensing decisions; it is not an equivalent model port.

The six SVGs already in `third_party/slot-mit/` match Git blob hashes at the
verified MIT pin `1a655b8306850898bef14d2151480dc0f4ad7553`. The upstream
[relicensing commit](https://github.com/BrandonKowalski/slot/commit/4061086982bec98ef71538e83ec81f75618ac602)
explicitly preserves that earlier MIT release and moves subsequent releases to
GPL-3.0-or-later. Keep the existing pins/notices. New fork art needs its own
creator/source/license/change record; a permissive historical snapshot does not
license later additions. No new Slot code or art is imported by this analysis.

For an unrestricted future 3D cartridge set, investigate individually licensed
real 3D sources or original authored models in a separate optional asset track.
Keep the currently chosen full-detail assets until the user selects a change.

## 7. What to take from the handheld-development skill

Reviewed pin:
[`392fa440a38986d6ae51b13c0db1e8bf41d663b6`](https://github.com/Producdevity/sbc-handheld-development-skill/tree/392fa440a38986d6ae51b13c0db1e8bf41d663b6).
This was analyzed as a source; it was not installed or executed.

Adopt its measured target/input profiles, firmware-aware lifecycle boundaries,
bounded probes, real-frontend launch validation and layered evidence labels.
Its artifact discovery, read-only capability probe and controller probe designs
are useful references when the project lacks an equivalent. Our existing
snapshot/audit/deploy/harness tools remain the maintained starting point.
Versioned CFW notes are examples, not universal commands. The skill does not
make an app portable or verify a renderer's 60 fps performance.

Preserve the user's device saves/settings and exactly-once launch path. Continue
using configured device discovery, tmpfs timing logs and scoped manifests.
Avoid applying another firmware's service names, controller mapping, governor
or startup hook. Keep stock thermal/power protection and the user's settings.

## 8. Implementation increments and gates

| Increment | Deliverable | Acceptance before proceeding |
|---|---|---|
| 0. Fresh baseline | One versioned device/CFW/capability receipt and end-to-end timing traces from the actual installed binary | Same scenes, TVs, motion/CRT, library and power conditions; cold/warm/return timings distinguished; protected user-data audit clean. |
| 1. Asset pooling | Shared immutable console/media resources and honest residency counters | Native visual/input regression passes; upload counts prove reuse; repeated travel/retarget/cancel shows stable memory. |
| 2. Faster preparation | One lossless texture/mesh cache prototype and bounded startup/return decode queue | Actual card A/B beats original path; exact base pixels, equivalent sampling and authored landing preserved; corrupt-cache fallback works. |
| 3. Smooth upload and return | Deadline-aware upload/warm queues; asynchronous startup/return recovery | 60 fps active trace improves; no stale launch or old-generation landing; emulator memory and return behavior pass. |
| 4. Idle scheduler | Shared activity/deadline API and dirty TV rendering | Motion/video/menu pacing retained; static redraw/work drops; wake, held input, screensaver and notifications pass. |
| 5. Editor target support | Cache/invalidation, budget panel, stale-write protection and dependency export | Draft/history/camera preservation, two-tab conflict, import/export and exact package dependencies pass. |
| 6. First additional platform | Capability/build profiles plus one non-KNULLI adapter | Normal frontend launch, correct input, real game launch once, clean return, sleep/reconnect, install/update/rollback and persistence on the exact target. |
| 7. Coverage expansion | Tested compatibility matrix and public preview artifacts | Every supported row names actual device, CFW/build, ABI, display, artifact hashes and passed tests. Untested targets stay candidates. |

Start with increment 0, then one asset family in increment 1. Inspect its
before/after counters before expanding. Texture-cache and scheduler work can
follow separate branches of investigation, but each retained change gets its
own measured trial. Portability comes after the renderer/resource contract is
stable enough to avoid reproducing current stalls on every target.

Measurement protocol: at least five comparable runs per timing case, reporting
median, p95/p99 where sample counts support them, worst frame and missed refresh
intervals. Use longer steady-state captures for frame distributions. Distinguish
process start, first 3D frame, input-ready home, destination-ready and settled
animation; split read/decode/validation/upload/wait/warm/GUI/composite/swap work.
Capture CPU/GPU timing only with non-blocking supported queries, peak RSS and
MemAvailable, cache bytes and clocks/thermals. Compare low-instrumentation and
clean runs; no per-frame SD logging or forced cache drops during ordinary use.

Use the existing native harness for all four TVs, 720x480/640x480, full/reduced
motion and CRT variants, exact camera endpoints, rapid retarget, missing/corrupt
assets, collections, twelve carts, insert/eject, game-return persistence and
rapid repeated A exactly-once launch. Its fixed clock and stubbed host services
make it a correctness harness, not a hardware performance benchmark. Extend only
the cases affected by each increment, then validate real emulator/headroom on
device. Device mutation uses the existing snapshot/verify/restore/audit process.

## Evidence and primary sources

- Local source reviewed: `tools/frontend/overlay/es-app/src/components/`
  (`SlotPresentation`, `SlotHome`, `SlotRoomHost`, `SlotTabletop`, stream,
  upload context and theme root), `tools/frontend/apply.py`, build/packaging/
  persistence tools, editor server/profiles/room/JS, generated theme and current
  handoff/plans/license records.
- Reproducible research scripts and raw receipts:
  `build/sbc-analysis-20261028/{audit_slot.py,inventory_assets.py,summary.json,`
  `slot-network-audit.json,current-asset-inventory.json,external-source-readings.json}`.
  Research snapshots are ignored local evidence, not publication payload.
- [Handheld skill and references](https://github.com/Producdevity/sbc-handheld-development-skill/tree/392fa440a38986d6ae51b13c0db1e8bf41d663b6),
  [Slot cart renderer](https://github.com/BrandonKowalski/slot/blob/d2edb86da78b58b8423ac31658d705713023c2fa/crates/slot-ui/src/cart.rs),
  [Slot face workers](https://github.com/BrandonKowalski/slot/blob/d2edb86da78b58b8423ac31658d705713023c2fa/crates/slot/src/cart_faces.rs),
  [historical MIT license](https://github.com/BrandonKowalski/slot/blob/1a655b8306850898bef14d2151480dc0f4ad7553/LICENSE).
- [Pinned KNULLI PowerSaver](https://github.com/knulli-cfw/batocera-emulationstation/blob/4041b56a714265de81de8165b34fbd10f313a891/es-core/src/PowerSaver.cpp),
  [SDL event waiting](https://wiki.libsdl.org/SDL2/SDL_WaitEventTimeout),
  [PortMaster porting](https://portmaster.games/porting.html),
  [PortMaster packaging](https://portmaster.games/packaging.html),
  [PortMaster integration source](https://github.com/PortsMaster/PortMaster-GUI),
  [ROCKNIX source](https://github.com/ROCKNIX/distribution).
