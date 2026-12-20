# Next scope: independent TV content and room composition

Source audit and implementation plan, not an implemented cache or measured
speedup. This follows the completed quiet-main-menu candidate documented in
`IDLE_MENU_INCREMENT_20261029.md`. It uses the current strict frontend pin
`4041b56a714265de81de8165b34fbd10f313a891` plus the local overlay.

Keep the existing conservative activity contract. A quiet activity report means
no audited animation needs continuous frames; it does not establish that pixels
have stayed unchanged since the last draw. It cannot serve as a content revision.

## 1. Extract lifecycle work before skipping TV paint

`SlotRoomHost.cpp::roomRenderWindow()` clears `host.queued`, binds the 640x480
TV FBO, then calls `Window::renderContents()`. That call has these nonvisual
responsibilities today:

| Owner | Current responsibility that must continue |
|---|---|
| `Window::renderContents()` | Starts the saver when its timeout is due, calls the saver renderer even during fades, enters software sleep, resets menu-background state and help-render bookkeeping. |
| Bottom GUI / `SlotHome::render()` | Obtains the current home scene, updates native battery/network/clock geometry and calls `roomQueue()` before drawing its TV UI. |
| Bottom GUI / `SlotPresentation::render()` | Maintains resident media, updates native status, prepares dirty metadata/video pages and queues the current native presentation frame. |
| `VideoVlcComponent::render()` | Consumes a completed decoder surface and updates its GL texture, besides drawing it. |

Do not put an early return around `window->renderContents()` to reuse the TV
texture. A stable root menu can still need a status update, screen transition,
new presentation request or saver activation. The current host relies on those
render-time calls to produce the native frame for the same iteration.

First extract an explicit pre-render/lifecycle step and an explicit native-room
preparation step. Call both before deciding whether the TV FBO needs paint.
Preserve existing call order and exactly-once side effects. Other themes must
retain one ordinary render/lifecycle pass per frame, without duplicate saver
starts or duplicate room preparation. Do not move GL work to producer threads.

Add an explicit saver-due/transition condition to the scheduling contract. The
current deadline gets the renderer to the threshold, but a future paint cache
must still execute the due lifecycle work when its texture revision is unchanged.

## 2. Introduce distinct generations

Use a content revision for TV pixels and a composition revision for the native
room. Scope their last-rendered values to a graphics-context epoch. Allocate or
recreate the FBO as dirty, and clear its saved revision on release, theme/size
change and game return. Preserve the existing worker upload tickets and fences.

Capture the revision **before** painting and record that captured value when
painting completes. If a producer changes it during the paint, the next pass
must remain dirty. Reading the latest revision after painting and storing that
as rendered can incorrectly acknowledge work whose pixels were never drawn.
Coalesce event delivery, not distinct content revisions.

Initial use should be limited to an explicitly audited, cacheable root menu.
Unknown views/components and all currently active families repaint as today.
Keep an independent cache switch for same-binary enabled/disabled comparisons;
do not conflate TV reuse with the idle scheduler switch.

Native scene reuse already exists: `sameScene()`/`partialScene()` protect the
cached room, and `composite()` overlays live screens through its retained holes.
Preserve that depth/alpha/occlusion path. Do not invalidate all geometry simply
because a TV texture changes. Conversely, the GL texture handle can stay the
same while its pixels change; a handle alone cannot identify content. Keep
CRT settings, viewport, crop, screen orientation, visibility and screen pose in
the applicable invalidation/composition key.

## 3. Audit every cacheable owner's mutations

Add content invalidation at effective value changes, not every setter call.
Repeated assignment of identical values must not defeat reuse. Mutation audit
must include inherited base state and owner-private children, not just the
registered `mChildren` vector.

| Family | Minimum mutation audit |
|---|---|
| `GuiComponent` | Position/size/origin/scale/rotation, padding/clip, opacity/visibility, child add/remove/order, parent/layout and property/storyboard changes. Audit direct field writes too. |
| `TextComponent` and exact battery text | Text/font, ordinary/bonus/background colors, background enabled, case/alignment/spacing, multiline/scroll settings and padding. `setText()` alone misses color-only changes. |
| `ImageComponent` and exact status icons | All image-source overloads, completed texture upload, default/resize/min/max size, crop/flip, gradients, saturation/corners and shader changes. Pending resources stay active until usable. |
| Menu/grid/list/button/help/panel/scrollbar | Selector/focus, rows/layout, owner-private grid/box/scrollbar, colors/textures, help-grid replacement, completed animations and visibility. Force a final paint on active-to-quiet transitions. |
| Window | Stack changes, posted work, notification insertion/removal/fades, theme/background/help/clock/status, volume/controller overlays, saver lifecycle and context/size changes. |

The clock and battery/network snapshots may change while selection is stationary.
Native 3D status must also keep refreshing when TV pixels are reused. Verify both
on hardware; a static menu screenshot does not exercise these paths.

Video is a later owner audit. Its callback currently publishes completed surface
availability under its existing buffer locks; its render path uploads pixels.
Only after giving that owner a reliable generation/deadline and a wake outside
its locks should video become eligible for reduced cadence. Preserve pause,
last-frame display, looping, start/stop, hide/show and GL-context release. Retain
active fallback for every other player implementation.

## 4. Implementation and acceptance sequence

1. Extract lifecycle and native-frame preparation with caching disabled. Compare
   exact native images, room request/launch records and saver behavior to the
   current candidate. This increment should produce no intended visual change.
2. Add CPU-only revision/context-epoch tests: changed-during-paint, stale context,
   first paint, identical setter values, final animation frame, text/color-only
   and child/visibility mutations. Add meaningful mutation checks to the native
   fixture, preserving its fixed clock and existing baselines.
3. Enable FBO reuse only for audited root menus. Count requested paints, reused
   frames and invalidation reasons using optional tmpfs diagnostics. Assert that
   unchanged menus reuse, while clock/status, selection, posted dialogs and
   notifications visibly update. Test room breathing independently of TV paint.
4. Protected same-binary device pair: both cache modes use the same idle mode,
   motion, TV, route and scene data. Compare CPU and UI-pass time, input wake,
   held repeat, menu/submenu transitions, video saver and real game returns.
   Fetch terminal recovery reports and clean audits before the next trial.
5. Only then audit additional menu/video owners. Repeat without heavy diagnostics
   and measure power separately. Keep active GBA rendering/presentation profiling
   with optional GPU queries disabled; do not assume this cache fixes its misses.

No new runtime change or device trial was performed for this follow-up audit.
Installed Slotted/ax, all current assets, twelve durable authored profiles and
editor drafts remain protected. Its dependency findings refine the next scope;
they do not complete dirty-TV caching or broader idle acceptance.
