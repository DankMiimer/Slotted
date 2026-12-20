# Return texture increment — 28 October 2026

Implemented, host-tested and temporarily device-tested. Both recovery audits
are clean; installed Slotted + ax is restored. No permanent installation.

Game return already decoded TV/table textures and cartridge labels before
opening the room. Console and media-shell albedos were still decoded serially
during opening: GBC housing 391–421 ms and shell 82–91 ms in the reference.

Texture leases now retain their source path. At handoff, the active console's
actual meshes, controls, LCDs/flaps and active media meshes contribute a deduped
list of texture paths. Only strings survive gameplay. All scene GPU resources
and decoded pixels are still released before the ordinary emulator owner runs.
The existing bounded CPU queue decodes those paths after prepared textures and
before labels on return. Local/regional models follow their actual leases;
untextured geometry adds no fictitious image. The home console gallery is not
speculated, since home reopens from its TV/table bootstrap and streams later.

Optional `--return-models off|on` allows a same-binary reference. Unset normal
mode enables this extension. The worker validates the option and candidate
capability before stopping the frontend. Per-image wall/thread-CPU decode spans
are included in the existing optional tmpfs startup trace. Decoders, output
formats, source resolution, sampling, geometry, materials, labels and cameras
are unchanged. QOI stays off by default.

## Measured result

One controlled pair, five real GBC launches/returns in each mode, full motion,
Old TV home and the authored GBC/PVM room, same ARM binary and current assets:

| Measurement | Reference off | Extension on |
|---|---:|---:|
| Return preparation to first submitted native frame, median | 3,493.627 ms | 3,118.107 ms |
| Five individual returns, ms | 3,668 / 3,494 / 3,521 / 3,460 / 3,493 | 3,322 / 3,116 / 3,118 / 3,135 / 3,103 |
| Synchronous GBC housing image wait | 391–421 ms | 0.27–0.51 ms |
| Synchronous media-shell image wait | 82–91 ms | 0.26–0.49 ms |
| Peak tracked decoded outputs | 148.81 MiB | 168.81 MiB |
| Peak byte reservations | 240.00 MiB | 248.81 MiB |
| Output reservation budget | 256 MiB | 256 MiB |
| Queue evictions | 0 | 0 |

Median improvement is **375.520 ms (10.75%)**. This is one five-return pair on
the RG34XXSP, not a cross-device estimate. The marker is a submitted scene,
not display presentation or the exact end of emulator exit. Large image uploads
and frontend graphics reinitialisation still leave about three seconds of
preparation. This does not satisfy the no-loading/60-fps/adaptive-idle targets.

The 20 MiB output increase is the intended overlapping console/shell decode.
SDL_image scratch allocations, GPU memory and other frontend allocations are
outside this counter. Lower-RAM 32/64 MiB profiles remain unaccepted physically;
unknown/oversized images retain synchronous fallback. Speculative work that
cannot survive that fallback is a follow-up for constrained profiles.

## Verification and state

- ARM candidate `0d0b2b5733f87ac96a145446d8d9a655733ad09aa74f5aadef7a8616615f1d18`,
  verified SDK `/home/mads1/slotted-asset-pool-20261028`, source pin
  `4041b56a714265de81de8165b34fbd10f313a891`, GCC 13.3, 30 verified inputs.
- Host candidate `169f369c169d4eef0ea8fe49965b27d56eb2306059912ae4563c0380c8dbaf63`.
  Four native flow/travel/launch/pool suites: **78 exact RGB comparisons**,
  matching launch records, zero GL errors, full motion and CRT retained.
  Short synthetic descriptions match the established deterministic fixtures.
- GBA launch/return: **10 more exact before/after images**. A second isolated
  fixture deliberately omits the bundled GBA housing while retaining the local
  NeilVFX housing, producing **10 more exact images** and one launch. Local
  housing SHA-256 `7475654b790647fc3b3e13fda87e69583eafc7b38a8f61caa69a3f5d122d5297`.
  Its current housing is vertex-coloured, so only its media textures are queued.
  The first private proof incorrectly expected a local albedo; it was corrected
  without changing any production model or relaxing pixel comparisons.
- **96 relevant Python tests pass**, both ARM/host builds pass.
- Device sessions `slotted-ui-20261028-162031-e0a13b` and
  `slotted-ui-20261028-162901-3e4f4f` are COMPLETE. Ten real launches total;
  playcount advanced 1 -> 6 exactly once per launch in each mode, then restored.
  Each restored 336 data + 3,470 runtime files with empty changed/new audits;
  1,700 runtime copies verified. All 12 durable profile hashes are unchanged.
- Final read-only query: one frontend, Slotted + ax
  `a1780e4a4ecdd08c50163f89e11ef1e35271ff4015838c865ad9532fc852c2fc`,
  no running game, Art Book Slot retained. No persistence change or public push.

Evidence: `build/sbc-performance-20261028-return-assets/`, including original
before copies, narrow source manifest/diff, build logs, all native proofs, five
return measurements per mode, and both terminal recovery reports.

Next: measure sustained active/menu/static frame costs, then implement explicit
activity/deadline reporting and worker wakeups for safe adaptive idle pacing.
Keep full-motion breathing, video, scrolling, input repeat, screensavers and
status changes live; do not restore the stock 40 ms idle wait over animations.
