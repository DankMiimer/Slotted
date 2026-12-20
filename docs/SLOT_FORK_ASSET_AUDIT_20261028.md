# Slot fork cartridge-asset audit

28 October 2026. Read-only public GitHub research for Slotted.

## Result and limits

The API walk discovered **81 public forks**, including forks of forks. One
listed repository, `yangch291-pixel/slot_zh`, returned HTTP 404 for repository and
branch reads, including a bounded recheck. **Upstream plus 80 accessible forks**
were inspected across **413 branch tips / 374 unique commits**. Recursive trees
were not truncated. All saved tree snapshots parse after one duplicate-commit
snapshot-write repair; the in-memory inventory used for the report was unaffected.

The inspected trees contain no files with common model extensions (`glb`,
`gltf`, `obj`, `fbx`, `blend`, `dae`, `stl`, `ply`, `mesh`, `3ds`, `usdz`,
`scad`, `3mf`, `step`, `stp`, `vox`, `vrm`). A further whole-tree check found no
ZIP/7z source archives. Source review of upstream and the relevant added-art
generators confirms PNG/SVG cartridge images and shaded height fields.
**No ready-to-import full 3D cartridge library was found.** GPU drawing or a
3D-looking cartridge screenshot is not evidence of a complete 3D model.

Coverage is the public GitHub-listed fork network and its listed branch tips at
the recorded observation times. It excludes inaccessible/private/deleted forks,
detached repositories outside the network, release attachments, tags,
unreferenced history and external files not committed to those trees. This is
not a claim that no creator has original 3D files elsewhere. GitHub's displayed
fork badge can differ from the recursive accessible network.

## Use in Slotted

- Useful candidates: optional 2D TV-list thumbnails, label-composition ideas,
  per-game shell colors, clear-plastic/board treatments and additional-system
  artwork after a per-file rights review.
- They are not drop-in replacements for the current 3D shells. Perspective,
  backs, thickness, edge detail, UVs, physical dimensions, insertion clearance
  and registered label surfaces would still need authored geometry.
- Keep Slotted's full-quality selected models. Improving loading should begin
  with resource reuse and the texture pipeline, not replacement cartridge art.
- Upstream's current source is GPL-3.0-or-later. The separately preserved MIT
  snapshot remains useful; no later fork artwork is assumed to inherit that
  older grant. Review any individual asset's origin and notices before reuse.
  Keeping independently licensed artwork separate does not automatically
  require relicensing all original Slotted code; the actual adaptation and
  distribution terms must be assessed per use.
- Do not import ROMs, scraped labels, bundled artwork packs or BIOS files as
  part of an asset experiment. Game art rights are separate from shell rights.

## Historical MIT reuse verified

Upstream pin: `1a655b8306850898bef14d2151480dc0f4ad7553`.
The six SVG files in `third_party/slot-mit/` were checked with `git hash-object`
against that pin's Git tree and all match:

| File | Matching Git blob |
|---|---|
| cart.svg | d3528d1dd57f364591778b21f62ce2f2dd238238 |
| cart_detail.svg | 27792ff5ecf1239db16926fbbeb8e8584a858dfa |
| gb_cart.svg | 600be1c90219cfc7c1ff1b5a7513c93636206315 |
| gb_cart_detail.svg | 496a276e3adb8f3a3e45b085c494a01023ecaa0b |
| gbc_cart.svg | 4cda442f70238e770f6c620f49de2844d3fe0fdf |
| gbc_cart_detail.svg | ea5e0333bef29540ea02370f4269a11f9015bc06 |

The author's [relicensing commit](https://github.com/BrandonKowalski/slot/commit/4061086982bec98ef71538e83ec81f75618ac602)
explicitly preserves the earlier release under MIT. Retain the [MIT notice at
that pin](https://github.com/BrandonKowalski/slot/blob/1a655b8306850898bef14d2151480dc0f4ad7553/LICENSE)
and Slotted's provenance. This check verifies these six copies, not every
file mentioned by older third-party documentation.

Current new-art forks checked for root licenses (`unslot`, `slotPlus`,
`machomano11/slot`, `stevolarn/slot`) carry GPL v3 text. No separate permissive
grant for the new artwork was established. A safe next asset investigation is
one exact file/creator/license record at a time; asking creators for original
3D sources or another grant is possible, but no contact was made here.

## Notable fork findings

Each link below pins the reviewed default branch rather than following future
changes. Findings distinguish tree inventory from deeper renderer/generator
review; no fork's claimed device/performance support is independently certified.

| Repository and reviewed commit | Finding |
|---|---|
| [BrandonKowalski/slot](https://github.com/BrandonKowalski/slot/tree/d2edb86da78b58b8423ac31658d705713023c2fa) (`d2edb86da78b`) | GB/GBC/GBA silhouettes, neutral/clear shells, interiors and circuit-board art. CartFace is RGBA pixel data; the runtime is a 2D compositor. |
| [cloudwithax/unslot](https://github.com/cloudwithax/unslot/tree/05d7f60cc3f5761128ff5b1268a2dd3ffed6c055) (`05d7f60cc3f5`) | Broadest extra media inventory in the inspected default branches: NES/SNES/N64, Genesis/32X/SMS, HuCard, UMD, discs, floppies, tapes and more; PNG shell artwork. |
| [roygravy/slot](https://github.com/roygravy/slot/tree/32457d8f8f68b7d9215cd12aa533606a6f56d244) (`32457d8f8f68`) | NES, SNES NTSC/PAL and Super Game Boy artwork plus tools/carts generation scripts. nes_render.py lights a height field into a front-view image; no complete 3D shell asset is supplied. |
| [fragilesilver/slot-fragile](https://github.com/fragilesilver/slot-fragile/tree/f2da56a9df30e9ccd8ef098ea5a606211f3d9c1e) (`f2da56a9df30`) | NES/SNES/DS/disc neutral images. tools/fragile/media/draw_carts.py explicitly generates shaded height-field PNGs. |
| [nelynes/slotPlus](https://github.com/nelynes/slotPlus/tree/5933e813a111d880bb3b35830a9af06356c78028) (`5933e813a111`) | WonderSwan and Lynx cart/board/interior images. assets/src/carts.py creates silhouettes, plastic shading and decals with Pillow/numpy; its output is images. |
| [machomano11/slot](https://github.com/machomano11/slot/tree/d12c4fae08655fca6f5dc67cc600b9d86d7ae1a1) (`d12c4fae0865`) | Additional SVG silhouettes/details for Famicom, NES/SNES variants, Game Gear, Mega Drive, Master System, 32X, Neo Geo Pocket and WonderSwan. |
| [stevolarn/slot](https://github.com/stevolarn/slot/tree/b0b292a2f02687979296e9091598f1b707b9eb51) (`b0b292a2f026`) | crates/shelf-ui/assets adds SVG media for NES/SNES/N64, Sega, PC Engine, PlayStation and Neo Geo Pocket variants. |
| [MarkusMaribu/slot_skeuomorphic](https://github.com/MarkusMaribu/slot_skeuomorphic/tree/94a35a0ed61cd84b3a6e3ecb5c2b36338768a623) (`94a35a0ed61c`) | Artist-related fork worth tracing for authorship. Its inspected asset tree contains SVG/PNG artwork and lettering, not downloadable 3D shell source. |
| [jgraving/slot.sp](https://github.com/jgraving/slot.sp/tree/ae7f9e2e9e660c19bb6cedc90dcdf8f91d28983b) (`ae7f9e2e9e66`) | Cart/shell preview and material tools; useful visual references. No conventional 3D asset files in the inspected branch tips. |
| [pvaibhav/slot](https://github.com/pvaibhav/slot/tree/6fa0467172cd04329c2d59008f99755af1c1ee89) (`6fa0467172cd`) | Device/power/input-lag work is useful comparative research. README claims about refresh/governor behavior are not Slotted performance evidence or settings to copy onto another firmware. |
| [ProClifo/slot-TrimUI-Smart](https://github.com/ProClifo/slot-TrimUI-Smart/tree/f4b7bc3b1f7240c00d245c82fe123181a2d5c590) (`f4b7bc3b1f72`) | Useful candidate for studying a separate device adaptation. Its presence does not establish Slotted compatibility with TrimUI firmware. |

## Complete discovered repository roster

Branch counts refer to successfully inventoried tips; all accessible branches,
including non-default branches, were scanned for model files. A zero below is
an access failure, not proof of absent assets. The JSON evidence records every
branch commit, tree hash, relevant asset blob and file size.

| Repository | Default branch | Inspected branch tips | Default commit / status |
|---|---|---:|---|
| [454135431515/slot](https://github.com/454135431515/slot) | `main` | 8 | `9d7c795e7c862f37db912f5400f0ad004ebba1c8` |
| [alejandrolm96/slot-retroachievements](https://github.com/alejandrolm96/slot-retroachievements) | `main` | 11 | `2885c4a1adaa218d1e32582c44523a95a6e118a6` |
| [anders-kaffia/slot](https://github.com/anders-kaffia/slot) | `main` | 1 | `9d7c795e7c862f37db912f5400f0ad004ebba1c8` |
| [athroughza/slot](https://github.com/athroughza/slot) | `main` | 2 | `94a35a0ed61cd84b3a6e3ecb5c2b36338768a623` |
| [Baggio94/slot-konkr](https://github.com/Baggio94/slot-konkr) | `main` | 67 | `0458e1433e7c0eb1db2d4e41a54f500e53b94bb2` |
| [bently0602/slot](https://github.com/bently0602/slot) | `main` | 1 | `db39c5d5d6d0fca0717bdc7083aea5f9d1203ec9` |
| [bossman-CT/ezGBA](https://github.com/bossman-CT/ezGBA) | `main` | 1 | `eaf9ada60203076c262a45434aa83580e787c987` |
| [bphenriques/slot](https://github.com/bphenriques/slot) | `bphenriques-improvements` | 2 | `bd0b48115102461be4c3f8067c6fd959b91b56a8` |
| [BrandonKowalski/slot](https://github.com/BrandonKowalski/slot) | `main` | 1 | `d2edb86da78b58b8423ac31658d705713023c2fa` |
| [brianeo0210-art/slot](https://github.com/brianeo0210-art/slot) | `main` | 4 | `69b983c0d9aa4b130a01fa332e8dc84cfb4aff56` |
| [captain-black/slot](https://github.com/captain-black/slot) | `main` | 1 | `5a0b63f7645ce2a81d18195be9056228e166c8ab` |
| [chiyuki0325/snowslots](https://github.com/chiyuki0325/snowslots) | `main` | 2 | `dc1df8b3214e6abb5555780ff4966bde19b46d3b` |
| [cloudwithax/unslot](https://github.com/cloudwithax/unslot) | `main` | 2 | `05d7f60cc3f5761128ff5b1268a2dd3ffed6c055` |
| [deadsam00-prog/slot-RGSP-custom](https://github.com/deadsam00-prog/slot-RGSP-custom) | `main` | 1 | `20703edd4f3b8337549e243896bc681d1b1ec62a` |
| [deanmarano/slot](https://github.com/deanmarano/slot) | `main` | 3 | `e5b12adb2a267bc6658bc80eb50bff9622fb79e4` |
| [dengzhan007/slot-66](https://github.com/dengzhan007/slot-66) | `66-mods` | 1 | `5b146a33339cc615358f8a5824557fc7e0d6d5fb` |
| [diluno/slot](https://github.com/diluno/slot) | `main` | 4 | `868631d7b131540df87c8e3295638e27445cdba2` |
| [Dmussi/slot-recharged](https://github.com/Dmussi/slot-recharged) | `main` | 1 | `20703edd4f3b8337549e243896bc681d1b1ec62a` |
| [dvydra/slot](https://github.com/dvydra/slot) | `main` | 1 | `9d7c795e7c862f37db912f5400f0ad004ebba1c8` |
| [ErioGH/slot](https://github.com/ErioGH/slot) | `main` | 2 | `db1e370b15a437452dd591040facfbefe7bab29c` |
| [EsunR/slot](https://github.com/EsunR/slot) | `66-mods` | 1 | `ae7f2f0772bcf85a78fdf70669c99f9ddc195cfc` |
| [fajardopesantezm-debug/slot-](https://github.com/fajardopesantezm-debug/slot-) | `main` | 1 | `1b20432089eb84a340466c7ac61a6cf39d589576` |
| [felipecpaiva/slot](https://github.com/felipecpaiva/slot) | `main` | 5 | `4a4ba92c51b5af3d77d288309cc28938ac5e86f3` |
| [flo333/slot](https://github.com/flo333/slot) | `main` | 2 | `1b20432089eb84a340466c7ac61a6cf39d589576` |
| [fragilesilver/slot-fragile](https://github.com/fragilesilver/slot-fragile) | `fragile` | 2 | `f2da56a9df30e9ccd8ef098ea5a606211f3d9c1e` |
| [GamerAnim/slot](https://github.com/GamerAnim/slot) | `main` | 1 | `9b2e2d57885e8f82316507b6d354f1c52c022b79` |
| [gmaster1998/slot.ps1](https://github.com/gmaster1998/slot.ps1) | `main` | 1 | `b662665eea23dd1968cd69b067377d6ce214ae0b` |
| [Goku039/slot](https://github.com/Goku039/slot) | `Slop` | 1 | `1aa78114e1b6c56368cf24b92961321822b6cf88` |
| [HugePaint/slot-CHN](https://github.com/HugePaint/slot-CHN) | `main` | 1 | `14f34c16a94c351ce07e4571911f38b126fd1251` |
| [ingobeans/slot](https://github.com/ingobeans/slot) | `main` | 2 | `20703edd4f3b8337549e243896bc681d1b1ec62a` |
| [jgraving/slot.sp](https://github.com/jgraving/slot.sp) | `main` | 84 | `ae7f9e2e9e660c19bb6cedc90dcdf8f91d28983b` |
| [jorubyp/rgsp-slot](https://github.com/jorubyp/rgsp-slot) | `main` | 1 | `2c0098a2f8a8b29415e3dd6504dc4a1846cded49` |
| [karlprieb/slot](https://github.com/karlprieb/slot) | `main` | 2 | `f4b7bc3b1f7240c00d245c82fe123181a2d5c590` |
| [LimaRocha30/slot](https://github.com/LimaRocha30/slot) | `main` | 1 | `db1e370b15a437452dd591040facfbefe7bab29c` |
| [lucascanero/slot](https://github.com/lucascanero/slot) | `main` | 1 | `4a4ba92c51b5af3d77d288309cc28938ac5e86f3` |
| [luguiyi/linkslot](https://github.com/luguiyi/linkslot) | `main` | 1 | `842649e77d570f88c297cbf32f3d8ed65e54656f` |
| [luismesas/slot](https://github.com/luismesas/slot) | `main` | 1 | `e5b12adb2a267bc6658bc80eb50bff9622fb79e4` |
| [machomano11/slot](https://github.com/machomano11/slot) | `main` | 17 | `d12c4fae08655fca6f5dc67cc600b9d86d7ae1a1` |
| [manav19aro/slot](https://github.com/manav19aro/slot) | `main` | 3 | `b0b71b5df6c7fcaaa7f0ab189dbe81e62f3f4167` |
| [marghost/slot_modded](https://github.com/marghost/slot_modded) | `main` | 1 | `16608949e1dd15bf1ee72bcc1993781bca65ffcb` |
| [markbruno/slot-plus](https://github.com/markbruno/slot-plus) | `main` | 1 | `524ba7da1bc877ada11203359d33549d89972f58` |
| [MarkusMaribu/slot_skeuomorphic](https://github.com/MarkusMaribu/slot_skeuomorphic) | `main` | 4 | `94a35a0ed61cd84b3a6e3ecb5c2b36338768a623` |
| [Maxcimkj/slot-gb-custom](https://github.com/Maxcimkj/slot-gb-custom) | `main` | 4 | `427afd32911a5466e39bde6fc39f0b04bdef5a65` |
| [nelynes/slotPlus](https://github.com/nelynes/slotPlus) | `main` | 8 | `5933e813a111d880bb3b35830a9af06356c78028` |
| [nickclyde/slot-plus](https://github.com/nickclyde/slot-plus) | `main` | 1 | `e2aefa04ba327e8e7d25d62b0cdd9084866438d0` |
| [nosai-ka/slot](https://github.com/nosai-ka/slot) | `main` | 2 | `0458e1433e7c0eb1db2d4e41a54f500e53b94bb2` |
| [paulocoe-creator/slot](https://github.com/paulocoe-creator/slot) | `main` | 8 | `0468da7909073424024d12e2dd69b62d6dc2b59c` |
| [pawndev/slot-blow](https://github.com/pawndev/slot-blow) | `main` | 5 | `e5b12adb2a267bc6658bc80eb50bff9622fb79e4` |
| [pmp174/slot](https://github.com/pmp174/slot) | `main` | 1 | `511f0e0c6f8329cb825df537a7d5ab49714d4953` |
| [ProClifo/slot-TrimUI-Smart](https://github.com/ProClifo/slot-TrimUI-Smart) | `main` | 2 | `f4b7bc3b1f7240c00d245c82fe123181a2d5c590` |
| [pvaibhav/slot](https://github.com/pvaibhav/slot) | `pvaibhav-improvements` | 2 | `6fa0467172cd04329c2d59008f99755af1c1ee89` |
| [quinnjo554/Os](https://github.com/quinnjo554/Os) | `main` | 1 | `20703edd4f3b8337549e243896bc681d1b1ec62a` |
| [radiylon/slot](https://github.com/radiylon/slot) | `main` | 3 | `fac0dc5432a187ccaaf0203e4f476f7666f81114` |
| [RetroGame66/slot](https://github.com/RetroGame66/slot) | `66-mods` | 2 | `5b146a33339cc615358f8a5824557fc7e0d6d5fb` |
| [rinzu2/slot-xmb](https://github.com/rinzu2/slot-xmb) | `main` | 1 | `8b63ba931c4745522e26dd3105cc7f735a20412f` |
| [robert-harbison/slot](https://github.com/robert-harbison/slot) | `main` | 1 | `f62a4a7834d219878415fa572805d0e7c89032d8` |
| [ronaxdevil/slot](https://github.com/ronaxdevil/slot) | `main` | 1 | `1b20432089eb84a340466c7ac61a6cf39d589576` |
| [roygravy/slot](https://github.com/roygravy/slot) | `main` | 22 | `32457d8f8f68b7d9215cd12aa533606a6f56d244` |
| [ryanmsartor/slot](https://github.com/ryanmsartor/slot) | `main` | 1 | `8770a7d6bc245aa758c31ee7834e16739578baa5` |
| [saitamasahil/slot](https://github.com/saitamasahil/slot) | `main` | 1 | `9d7c795e7c862f37db912f5400f0ad004ebba1c8` |
| [savethefails/ezGBA-640x480](https://github.com/savethefails/ezGBA-640x480) | `main` | 16 | `9cf2f359570eb6da34434ae2f8936a8f61c33119` |
| [scazadar/slot](https://github.com/scazadar/slot) | `main` | 2 | `5a0b63f7645ce2a81d18195be9056228e166c8ab` |
| [Scorbust/slot](https://github.com/Scorbust/slot) | `main` | 1 | `de336d36288167b76c6df668b47ccf16874259bf` |
| [simonaplin/slot](https://github.com/simonaplin/slot) | `pvaibhav-improvements` | 1 | `6411a2228a58a1a02a43090e8b8fcf819f2ac1a8` |
| [siramok/slot](https://github.com/siramok/slot) | `main` | 1 | `4a4ba92c51b5af3d77d288309cc28938ac5e86f3` |
| [sjeongus/slot](https://github.com/sjeongus/slot) | `net` | 2 | `e7fa4b1c47915e71e0e4b4ebd6dfbb95ca5573de` |
| [Skipper07-coder-sys/slotHub](https://github.com/Skipper07-coder-sys/slotHub) | `main` | 20 | `7b47d69ccf2110951570cd2f6ba193dfbe940831` |
| [SourCreamCulture/slot](https://github.com/SourCreamCulture/slot) | `main` | 1 | `9d7c795e7c862f37db912f5400f0ad004ebba1c8` |
| [stevolarn/slot](https://github.com/stevolarn/slot) | `main` | 5 | `b0b292a2f02687979296e9091598f1b707b9eb51` |
| [suprsomething/slot.advance](https://github.com/suprsomething/slot.advance) | `main` | 29 | `3e2c0571ee0eb953d683ac9bb16c7b93ea0a588e` |
| [taylorling/slot](https://github.com/taylorling/slot) | `main` | 1 | `72eb371c2dd8e1651c2984290c5d6bcf95063049` |
| [TheRealVivi/slot](https://github.com/TheRealVivi/slot) | `main` | 1 | `868631d7b131540df87c8e3295638e27445cdba2` |
| [therealwizywig/slot_n](https://github.com/therealwizywig/slot_n) | `main` | 1 | `868631d7b131540df87c8e3295638e27445cdba2` |
| [TNAZEP/slot](https://github.com/TNAZEP/slot) | `main` | 1 | `91ae8a1f755839886e9ec63148ef779b78dde016` |
| [Tootsby/slot-Tootsby](https://github.com/Tootsby/slot-Tootsby) | `main` | 1 | `ef8474f52eea7ab88515e8e623b646e73c6331a2` |
| [trdpatrick/slot-pot](https://github.com/trdpatrick/slot-pot) | `Slop` | 1 | `f0cf2ae23985b68c7dde03758cb752f2306bea08` |
| [xcdnlgd/slot](https://github.com/xcdnlgd/slot) | `main` | 1 | `df67b00a05ee8593dc58f392f2232b97e9feafdc` |
| [yangch291-pixel/slot_zh](https://github.com/yangch291-pixel/slot_zh) | `main` | 0 | HTTP 404; not inspected |
| [ydharma687-sketch/slot](https://github.com/ydharma687-sketch/slot) | `main` | 3 | `17b8c1d0c364982b9315f4f115ee89e5294c090c` |
| [ygordreyer/slot](https://github.com/ygordreyer/slot) | `Slop` | 2 | `1aa78114e1b6c56368cf24b92961321822b6cf88` |
| [zognic/slot](https://github.com/zognic/slot) | `main` | 2 | `f6123e834aae06e0078df4acddb81fa36e0a924a` |
| [zw-95/slot](https://github.com/zw-95/slot) | `66-mods` | 5 | `5b146a33339cc615358f8a5824557fc7e0d6d5fb` |

## Evidence and reproduction

Local research: `build/sbc-analysis-20261028/`.

- `audit_slot.py`: recursively enumerates forks via paginated GitHub API calls,
  lists each repository's branches, inventories recursive commit trees and
  detects conventional model paths. Uses the existing authenticated `gh` CLI;
  it does not read/print credentials or execute downloaded code.
- `repositories.json`, `*__branches.json`, `tree-*.json`: raw API snapshots.
- `slot-network-audit.json`, `summary.json`: complete asset/branch inventory
  and bounded summary, including the access failure and observation times.
- `snapshot-repairs.json`: receipt for re-fetching one locally malformed tree
  snapshot after simultaneous writes of the same commit; writing is now locked.
- `external-source-readings.json`: selected renderer, generator, skill and
  license text reviewed during the analysis.
- `write_fork_report.py`: produces this index from those saved records.

Raw research stays outside the public allowlist. No assets were installed,
replaced or added to Slotted. See the [implementation plan](SBC_PORTABILITY_PERFORMANCE_PLAN_20261028.md)
for loading, power, editor and CFW work.
