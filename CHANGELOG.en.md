# Changelog

[简体中文](CHANGELOG.md) | [English](CHANGELOG.en.md) · [README](README.en.md)

Features, compatibility fixes, and performance changes in Art3m1sPSV, including PSV core changes pinned by each application version. Versions are listed newest first. Historical entries are based on Git tag descriptions and their commits; dates use the tagged commit's date.

New changes go under **Unreleased** and are moved into a dated `vMAJOR.MINOR.PATCH` section when released. Beta tags on the same commit are listed as aliases, not separate releases. Experiments, temporary diagnostics, and unaccepted working-tree changes are not treated as released features. Performance improvements in individual scenes do not imply the same frame rate in every game or effect.

## Unreleased

## v1.5.6 — 2026-12-14

- Add an optional DMR memory expansion switch to launcher settings. It is off by default and takes effect after a restart. On a Vita with [DMR](https://github.com/GrapheneCt/DMR) enabled, GXM can request up to 16 MiB of main memory at startup and grow its heap from 320 MiB to at most 336 MiB. If the expansion or larger allocation fails, GXM uses the 320 MiB heap.

## v1.5.5 — 2026-11-25

- Load launcher fonts and save glyph caches in the background to reduce stalls when navigating or paging through the game list.
- Restore missing Backlog entries in some games and support native history layers. Finish intermediate transitions immediately during replay and reduce time spent rendering hidden frames and creating temporary checkpoints.
- Fix where quick saves resume and restore dialogue and input state after loading. Quick saves made after choosing a story branch record the new story position.
- Fix choice panel backgrounds covering option labels. Up and Down move the highlight while choices are visible. Up still opens Backlog during ordinary dialogue.
- Improve argument evaluation and forwarding for Lua tags, transitions, and event callbacks. Add native slider and UI removal commands, and open script URLs in the PSV system browser.
- Run Lua layer queries and exports synchronously on Vita so a script can read a PNG saved by `lysave` within the same callback. Export solid-color layers and submitted intermediate render layers.
- Add Vita save uploads and downloads for the native `unison` tag.
- Extend E-Mote player APIs for cloning, initialization, visibility, scale, rotation, color transitions, playback state assignment, and timeline queues. Add timeline, variable, character, shape, and visibility queries, plus stereoscopic eye selection.
- Add E-Mote wind and physics scaling for hair, parts, and bust motion, plus recording, playback, and text export for player API logs. Honor the PC timeline flag for clearing blends.
- Improve resource and resolution notices, About links, and README links to build artifacts and release downloads.

## v1.5.4 — 2026-11-17

- Fix startup path resolution for some Windows games so they can read the files required by their startup checks and reach the title screen.
- Starting with this release, PSV `APP_VER` combines a two-digit major version with one digit each for the minor and patch versions. For example, `v1.5.4` maps to `01.54`.

## v1.5.3 — 2026-11-17

- Show the cached game list first and load artwork only for the visible page, reducing waits when opening or paging through the launcher.
- Boost CPU and GPU clocks while holding R to fast-forward. The clocks can be adjusted in the settings menu.
- Improve compatibility with legacy Lua paths, random numbers, and malformed tags. Fix secondary-language hiding and menu text handling.
- Restore dialogue advancement after loading, manual click waits, SELECT to toggle Auto mode, and dialogue history paging.
- Preserve the original bytes of legacy save captions across restarts and keep them from interrupting the save menu.
- Continue ATRAC9 playback after invalid blocks and restore the configured volume after loading a save.
- GitHub Releases offer a VPK with bundled demos and a `-no-demo.vpk` variant. SHA-256 checksums are included for both.

## v1.5.2 — 2026-11-16

- Align script arguments, expressions, and Lua dispatch with native behavior; fix compatibility with delayed effects, voice identifiers, and wait-glyph coordinates.
- Add per-game image cache settings: 128 Lua preload entries, 64 MiB of ready data, and 96 MiB of idle cache by default. Consolidate memory and cache statistics in the right-hand Debug overlay.
- Use incremental cache accounting, queue replenishment, and on-demand maintenance to reduce hidden-image binding work, repeated resource queries, and cache lock waits. Add a bounded small-script cache and cache audio directory lookups.
- Check voice-completion music recovery across frames, query layer state on demand, and skip redundant property updates to reduce character initialization and dialogue-transition overhead during pans.
- Share immutable input bindings and history pages between checkpoints to reduce copying and destruction costs. Save JSON remains compatible; Rust callers constructing the affected core snapshot structs must adapt their fields to `Arc`.
- Request CPU 444 / GPU 222 MHz during background and character pans by default, with controls in the clock menu. Improve resource reclamation under texture pressure and memory accounting.
- Update host regression tests and release checks. These optimizations do not guarantee 60 FPS in every scene.

## v1.5.1 — 2026-11-12

- Add an opt-in Vita3K Vulkan mask compatibility setting using RGBA mask targets for issues such as white bars or empty portrait frames. It increases VRAM usage and takes effect after restarting the application.
- Correct sprite alpha premultiplication for Multiply blending to improve translucent image compositing.
- Add native script variable-array initialization, active message indentation queries, and export of the current image of a layer.

## v1.5.0 — 2026-11-11

- Default to automatic platform selection when no platform is specified. Consider platform tables and available resources instead of selecting Vita merely because its directory exists.
- Enable hardware decoding for H.264 video layers without a separate mask, with exclusive ownership of hardware decoder resources.
- Fix QuickJump targets and dialogue repaint state, hiding intermediate replay scenes and improving missing text or incorrect positions after a jump.
- Fix nested menu callbacks, Lua memory saves, and dialogue-state restoration. Allow script-controlled Auto mode to operate independently of manual input permission.
- Open Backlog through the game's registered history action, fixing directional-button and triangle-button entry points.
- Cache launcher artwork and support held directional navigation and repeated shoulder-button paging.
- Support baseline JPEGs with separate component scans; extend Lua platform compatibility, runtime memory reporting, and debugger HTTP response-body handling.

## v1.4.9 — 2026-11-08

- Fix dialogue becoming unresponsive after returning from Backlog by synchronizing immediate Lua control-flow queries and preserving the story return frame.
- Clear stale pan animations when replacing images with solid layers, and keep temporary notice text independent of dialogue coordinates and font sizes.
- Prefer actual file contents for CRC queries to fix startup validation failures.
- Add default automatic PSB cache budgeting, calculated and cached during loading, with a 32–64 MiB automatic range and manual overrides.
- Add phonetic title initials and sort switching to the game list; improve resource-path compatibility and loading error messages.
- Fix missed file-reader wakeups, optimize message snapshots, text reveal and single-sprite additive blending, and restore transition waits correctly.

- Add the Debug cache overlay toggle to the in-game Square menu, sharing its saved state with launcher settings. Hide the overlay while the menu is open to keep options visible.
- Preserve configured PSB cache entry and memory limits across project reloads. Clear old data and jobs without reverting to defaults, and log the limits when the cache is created.
- Fix PSB preload planning for numerically indexed AST blocks. Follow sequential numeric blocks or explicit successors while preserving bounded scanning and the two-model preload limit.
- Fix the new E-mote backend rejecting script mesh ratios below 1.0, which interrupted character initialization and blocked dialogue progression. Store and apply each character's ratio independently, including queries and restoration.
- Add an optional left-side performance overlay, off by default and available from launcher settings and the in-game Square menu. Show FPS, frame times, draw calls, triangle/render-pass counts and clocks, excluding overlay draw calls.
- Extend the overlay with heap/VRAM figures, GPU/display-queue waits, and texture upload counts, bytes and time; report shared-texture handoffs separately.

## v1.4.8 — 2026-10-28

- Fix color differences between OGV character animations and static images. Handle color-video and alpha-mask ranges independently, with consistent CPU and GPU conversion.
- Give each OGV layer independent GPU conversion resources and a mapped queue. At 444/222 MHz on physical hardware, controlled single-character, two-stream tests improved from about 30–31 to 60 screen FPS; overlapping characters with four streams improved from about 9–14 to 40–46 FPS. Four-stream software decoding can still skip frames; screen FPS is not each video's animation update rate.
- Isolate video-layer playback state and synchronize initial presentation so eyes do not appear before the body. Preserve video completion callback parameters and prioritize resources during fullscreen playback.
- Fix choice text layout and ungrouped computed variable reads, expose shared cache configuration, and correct the new E-mote backend selection in Windows release builds.
- Add color-range, concurrent queue lifetime, and GPU session-switching tests. Device color and alpha pixel checks passed, and VRAM returned to its original baseline after closing the test layers.

## v1.4.7 — 2026-10-27

- Center 4:3 and other non-widescreen games with their logical aspect ratio, remap touch coordinates, and ignore touches on the bars. Exclude presentation bars from transition captures and save thumbnails while retaining the existing native widescreen path. Local coordinate tests and device pixel checks passed; manual acceptance of the affected game scene remains pending.
- Add choice and history text size settings, paginate the font menu, and include L/R paging hints.
- Fix E-mote selector transitions, variable controls, and hair shadow layer blending; size layer workspaces dynamically and reuse per-layer evaluation caches.
- Improve script UI compatibility, save timestamps, history jumps, and fast-forward recovery after jumps. Restore dialogue advancement after closing script menus such as the save screen.
- Add per-game story lookahead settings alongside resource and animation cache management, with related startup and input compatibility fixes.

## v1.4.6 — 2026-10-24

- Store cover thumbnails as DXT1/BC1, reducing each disk cache entry from about 182 KiB to 23 KiB. Compression and texture layout conversion run in the background; page changes reuse button atlases.
- Resize the bundled demo cover to 640×360 to reduce asset size and initial decoding work.
- Stop the cover worker and clear its queues before starting a game. Release offscreen targets, transition captures, reserved VRAM, transient E-mote GPU resources and archive handles on exit. Two device demo entry/exit cycles returned to the same launcher memory baseline.
- Bake Chinese and English footer hints for the Square-button menu and font settings instead of loading the menu font on opening. Device demo menu first-frame time dropped from about 3.35 seconds to 58 milliseconds; closing still releases textures. Timing includes rendering waits and is not a universal end-to-end latency guarantee.

## v1.4.5 — 2026-10-24

- Add list/cover switching, a two-row cover grid, background cover loading and a disk thumbnail cache; include a night-scene cover for the bundled demo.
- Support ASTC_8BPP atlases in the new E-mote backend through validated decoding fallback and shared texture reuse.
- Optimize dense image particles, static sprite geometry and filtered scene-prefix reuse; restore looping animation clocks after loading saves.
- Add independent CPU/GPU clocks for particle and image-mask animation scenes, requesting 444/222 MHz by default.
- Fix missing characters caused by fragmented GPU memory: speculative uploads and idle caches yield to atlas demand, eligible textures relocate safely after allocation failure, and demand retries when capacity changes. Four-model stress tests and manual gameplay acceptance passed; initial loading and memory recovery may still cause brief waits.
- Unify controller icons across the launcher and settings, complete English UI translations, and refresh bilingual instructions and menu screenshots.

## v1.4.4 — 2026-10-22

- Fix the bundled demo's PSB name indices, parameter table, transform masks and draw order, restoring characters, blinking and mouth animation on the new E-mote backend; verified on device.
- Use a DXT5 demo atlas and prevent repeated model reads after creation failure from blocking story progression.
- Document oversized-texture fallback, resource-path caching and pregeneration eligibility in both READMEs.

## v1.4.3 — 2026-10-22

- Look up large texture caches directly by resource path and prefetch them in the background to reduce repeated decoding and read stalls.
- Show image decoding, resizing and compression progress. Pregeneration now includes textures with either dimension above 4096, independently of the memory threshold.
- Fix missing optional startup hooks, preserve dialogue names when voice aliases are absent, and include alpha threshold boundaries in pointer hit tests.
- Synchronize moving backgrounds with transition overlays, correct premultiplied fades and prevent synthetic input from skipping transitions. Reduce offscreen rendering for eligible transitions.
- Transition materials passed device pixel comparisons. CPU frame preparation builds and is installed, but scene performance retesting is pending; brief frame-rate drops may remain.

## v1.4.2 — 2026-10-21

- Preserve script mouth parameters through character snapshots and fix motion jumps at looping idle boundaries.
- Optimize multi-model evaluation scheduling, NEON deformation, parent-child updates and draw-packet construction to reduce CPU overhead.
- Reduce scene traversal and motion-query overhead. A matched three-model device test at CPU 444 / GPU 222 MHz and 4x4 improved from about 46.34 to 48.42 FPS without reducing mesh density or effects.
- Add native PSV name input and script dialogs, including confirmation, cancellation and prefilled default names.

## v1.4.1 — 2026-10-19

- Add per-game render subdivision for the new E-mote engine: 1x1, 2x2, 4x4, 6x6 and 8x8, defaulting to 4x4 while preserving existing preferences. Lower subdivisions can change deformation detail.
- Optimize deformation sampling and shared grid indices to reduce CPU evaluation and submission overhead; add timing breakdowns and regression evidence.
- Give eligible looping idle animations independent per-instance starting phases while preserving explicit playback, seeking and other motion semantics.
- Mouth-opening discrepancies remain under investigation; this release does not claim a lip-sync correctness fix.

## v1.4.0 — 2026-10-17

- **Substantially improve E-mote frame rates** through character snapshot, deformation chain, scene dependency reuse, and cross-model CPU parallelism improvements. On physical hardware at CPU 444 MHz / GPU 222 MHz, the verified two-character scene improved from approximately 45–47 FPS to 59–60 FPS; results in other scenes depend on model and effect workloads.
- Enable the new E-mote engine by default while keeping the old engine selectable in settings. CI release packages enable the same backend and pin the device-validated runtime sources and build options, with provenance and checksums recorded in the package.
- Optimize model switching, PSB caching, shared textures, and GPU resource retirement; reduce repeated work for background tint, blur, and combined portrait/character scenes.
- Complete Step/Skip playback semantics, fix stability during continuous fast-forward, and restore expressions correctly when loading saves.
- Initialize independent blink randomness for each character to avoid synchronized blinking; verified on physical hardware.

## v1.3.13 — 2026-10-08

- Check for updates on the game selection screen and show the notice only there. Hide it in games and other menus, and restore it when returning to the game list.
- Restyle the About button with a dark outlined surface and information icon, shifted up by 1 pixel. Move other host UI text up by 1 pixel while preserving original game-list text baselines.
- Add tests for bilingual update-notice drawing, real Release response parsing, and persistent visibility.

## v1.3.12 — 2026-10-08

- Show a one-time resource preparation notice after language selection when no external game resources are found, and save acknowledgement. Highlight the companion conversion tool and resource location at the top of both READMEs.
- Directly upload pre-swizzled DXT1/BC1 and DXT5/BC3 textures from image DDS files and E-mote PSB models.
- Bundle only the complete STARWIND_DEMO.

- Check stable GitHub Releases asynchronously once per app session when opening the first game. A newer release with an uploaded VPK produces a persistent silent notice in the top-right corner, which disappears after installing that version or newer. Failed checks do not interrupt gameplay; the HTTPS client and CA bundle are included.

- Added an EXE icon fallback when no usable PNG or PFS-matching EXE exists: cache an icon only if exactly one EXE in the folder yields one. Revalidate changed source sets to avoid stale ambiguous icons.

- Added a per-game Audio fade in/out switch, off by default, for extra short ramps on forced stops and immediate replacements. Script-requested fades remain unchanged.

## v1.3.11 — 2026-10-05

- Open and prime paired BGM loop segments in the background for direct handoff after the intro; release paired resources on stop, replacement, or cancellation and share the existing compressed-audio budget.
- Prepare BGM and looping sound decoders in the background while preserving gain, pan, and loop-file settings; prioritize playback reads over shared PFS preload traffic to reduce audio gaps during scene/UI loading.

## v1.3.10 — 2026-10-05

- Game folder names now support Chinese, Japanese, spaces, and common symbols, with path safety checks and a 100-byte UTF-8 limit.
- Standardized font-setting role labels as `Dialogue` / `Subtitle`, with matching documentation and illustrations.
- Removed incorrect clock-control plugin requirements and the development-testing status from the README.

## v1.3.9 — 2026-10-05

- Font settings now label sizes, offsets, and subtitle visibility by the script roles `dialogue` / `subtitle`, rather than implying Chinese/Japanese language detection. Stored settings and behavior are unchanged.
- Moved English setting-row labels and values up by 2 pixels for better vertical alignment, and refreshed the English illustrations. Titles, help text, the Chinese UI, and game text are unchanged.
- Added seven English menu previews to the English README, rendered from the current menu code, font, and atlas. Chinese illustrations are unchanged.

## v1.3.8 — 2026-10-05

- Added English README and CHANGELOG documents, including historical release notes and links between Chinese and English versions.
- Added an English UI. On first launch, choose Simplified Chinese or English; the saved choice prevents repeated prompts. Language can also be changed immediately in the launcher's **Language / 语言** setting. Covers game selection, settings, loading messages, About, and the host game menu without changing game dialogue language.

## v1.3.7 — 2026-10-04

- Fixed layout width being lost for spaces without glyph outlines. Font-size changes now retain spaces and reflow the text.
- Registered name and dialogue text layers in the original demo and removed the temporary per-word English layer splitting, allowing font-size overrides to work in all three languages. Retained cleanup of text layers from older demo saves.
- Bundled the complete Starwind Observatory demo and standalone E-mote demo in the VPK, including PFS resources, icons, and titles. Both offer Chinese/Japanese/English selection at the beginning and Japanese voices from VOICEVOX:ナースロボ＿タイプＴ.
- Added Chinese, Japanese, and English end credits identifying Codex-generated character, background, and dialogue assets, with voice attribution and source links.
- Built-in resources are read from app0; settings, caches, and saves still use ux0. External demos with the same name take precedence. Local builds and GitHub Actions verify bundled files and checksums against their manifest.

## v1.3.6 — 2026-10-04

- Fixed full startup self-tests still running behind a black screen when Debug was off. Normal startup only initializes validated rendering paths; Debug enables and displays self-tests. Normal rendering optimizations and the independent cache overlay remain available.
- Added per-game OGV preloading and caching, enabled by default with limits of four groups / 16 MiB. A color video and its mask form one group within the shared cache budget. Files are read in background chunks and reused for playback and looping; over-limit groups keep streaming. The overlay reports usage, group counts, and hits.
- Updated README menu screenshots and feature descriptions, including CPU image compression, OGV caching, background alpha, and cache-overlay fields.

## v1.3.5 — 2026-10-04

- Added an approximately 12 ms fade-out when audio is forcibly stopped, immediately switched, or playback exits. It reuses decoded PCM without additional file reads, preserves script-requested fades, and adds output-interval diagnostics. Waveform and resource-release tests passed; listening validation on hardware remained pending.
- Standardized the application title, launcher, About page, and VPK filename as Art3m1sPSV. Added a PSV icon based on the upstream logo, with attribution in Credits.
- Fixed save/load actions registered only with high-bit PC key codes being unavailable from the in-game menu. Added declared Backlog, dialogue-box, and choice navigation for scripts without directional bindings, while preserving existing bindings and input filters.
- Fixed pan-cache preparation stopping after a single eviction. If actual free video memory remains insufficient, it now makes bounded additional attempts, preserves a safety margin, and records the remaining shortfall. Allocation failures also trigger bounded fragmentation handling with the safety margin retained.
- Fixed some delayed dialogue lines refusing to advance early on confirmation. Timed waits that permit input now accept confirmation forwarded by game Lua. Unskippable waits, auto-mode exit, and menu input blocking remain intact. Runtime regressions and hardware acceptance passed.
- Added per-game **CPU image compression**, off by default. Users can select folders and independently configure decoded size, all-zero RGBA pixel ratio, and average zero-run length thresholds. Eligible images use ZeroSpan32 caching with direct restoration into GPU texture memory.
- Documented its use for sprites and portraits with large transparent areas. Default thresholds are 512 KiB and a 60% all-zero pixel ratio.
- Fixed missing portrait and expression-layer preloads, using actual filename resolution rules and scheduling preloads and eviction in story order.
- Unified pan-cache reuse for eligible effects. Gaussian blur, existing Kawase blur, and eligible multilayer results are reused while content, relative layer positions, and effect parameters remain unchanged. Content changes or movement beyond cached bounds trigger rebuilding.
- Preserved screen-edge handling for full-resolution Gaussian blur and separated coordinate-dependent outer effects from cacheable inner effects.
- Transparent sprites and expression layers can restore only their nontransparent area from ZeroSpan32 into a smaller GPU texture while retaining original image dimensions and coordinates. Unsupported shaders, clipping, and interactive layers retain the full-texture path.
- On texture allocation failure, rebuildable effect caches are evicted between frames first. Resources used by the current scene, transitions, and screenshots remain protected, avoiding persistent allocation failures.
- Separated platform resource status from setting rows to fix overlapping menu text.
- Added a versioned changelog and README link, and corrected the separate core repository's license link.
- Validation: 682 core tests passed, along with audio fade/resource-lifetime, effect-cache pressure, and version packaging/release tests. Dialogue skipping passed hardware acceptance. Other validation scope is noted above; high-load coverage remains ongoing.

## v1.3.4 — 2026-09-30

- Added GXM-native compressed textures in DDS/PVR containers: BC1–BC5, including supported signed variants, PVRTC/PVRTC2, and ETC1. Preload caches and native uploads retain compressed data.
- Added per-game **Ignore BG alpha**, ultimately off by default. It may reduce background compositing cost but can break scenes requiring transparency.
- Adjusted story image preparation, pre-upload, and failure retries to reduce repeated work during sprite switches.
- Extended loading progress through staged initialization until the first game frame is complete.
- Raised playback and voice-preparation thread priorities to reduce audio stalls under load.

## v1.3.3 — 2026-09-30

- Check matching image resources before generating platform fallback tables, preventing fallback based only on a platform name or table with no usable resources.
- Show platform resource status in game settings, distinguishing matched resources, fallback tables, and missing resources.
- Added independent Japanese secondary-text font size and standardized menu text sizes and layout.
- Show the build version on the About page; removed the duplicate top-toolbar visibility option from global launcher settings.

## v1.3.2 — 2026-09-29

- Added independent horizontal/vertical offsets for Chinese primary text and Japanese secondary text, plus **Hide Japanese**. Options are off by default and apply only to the current game.
- Added top-toolbar and dialogue-volume-bar visibility options to the in-game host menu, saved independently and applied immediately.
- Switched PSV archive reads to native 64-bit seeking, fixing large-file offset problems.

## v1.3.1 — 2026-09-29

- Added game-list icons and an About page with developer, project URL, and credits.
- Support common PNG icon locations. When no icon exists, extract and cache one during game loading from an EXE with the same base name as the PFS.
- Added a logging switch enabled by default; changed the default E-mote Mesh value from `0.4` to `1.0`.
- Extended boot entry points and platform-table fallback for Vita, Windows, Switch, Android, iOS, and PS4.
- Fixed script block comments, startup font state, and font-setting application failures, with improved error logging.

## v1.3.0 — 2026-09-29

- Improved E-mote model display, motion, expressions, lip sync, and nested mask compatibility.
- Support native BC3/DXT5 model texture uploads to reduce expansion and copying.
- Optimized pose, mesh, vertex, and mask reuse, and reduced mask compositing/clearing regions where safe.
- Added PSB preloading, parsed-model caching, and coordination with the shared memory budget. The debug cache overlay shows model usage and hits.
- Added per-game E-mote Mesh detail and independent E-mote CPU/ES4 settings, requesting 444/222 MHz by default.
- Added per-game top-toolbar hiding.

## v1.2.20 — 2026-09-27

Beta alias: `beta1.3.0`.

- Cache blur results with edge margins and reuse them during eligible background pans, reducing repeated blur passes.
- Preserve the opaque property of large RGB24 images using opacity evidence obtained during decoding.
- Added independent CPU and ES4 settings for effect pans, off by default; restore the applicable clocks when the scene ends.
- Adjusted the clock-settings layout to fix overlapping help text after adding new options.

## v1.2.19 — 2026-09-25

- Cache the source image for static Screen blending while preserving its blend with the live background on reuse.
- Optimized transparent single-image compositing while retaining alpha and rounding behavior.
- Fixed callback state, dialogue text, and wait-state restoration after loading saves.
- Save/load menu caches may remain after closing and are evicted first when other resources need space.

## v1.2.18 — 2026-09-25

- Reduced unnecessary menu-resource maintenance during playback.
- Reused stable overlay rendering results and narrowed effect-input dependencies to masks actually referenced.
- Retained cache budgets and image quality. Stalls in complex blur transitions remained a known limitation.

## v1.2.17 — 2026-09-25

- Optimized story-timeline preloading, UI cache eviction, staged GPU pre-upload, and first-frame effect-input reuse to reduce scene-entry stalls.
- Reduced repeated file parsing and adjusted archive reads to accommodate audio.
- Fixed optional mask parameters and animation-mask handling so boolean values are not treated as resource paths.
- Fixed Screen-blend alpha and added `L + START` as a mouse right-click shortcut.
- Added GitHub Actions support for publishing verified tag-build VPKs to their corresponding GitHub Releases.

## v1.2.16 — 2026-09-22

Beta alias: `beta1.2.0`.

- Use GXM for OGV YUV420P/YUV422P color and alpha conversion.
- Moved the production core to a pinned submodule of the separate PSV fork and adapted selected upstream input and save-restoration fixes.
- Added automatic GitHub Actions builds and verification, with versioned artifact and VPK filenames.
- Removed demos from the VPK at this version; generated test resources remained in local temporary directories.
- Added a Debug switch, off by default, controlling startup shader self-test display; background capability validation was retained at this version.
- Improved resource adaptation instructions, controls, and open-source acknowledgments.

## v1.2.15 — 2026-09-22

Beta alias: `beta1.1.0`.

- Integrated the production core and native GXM host, organizing source, dependency patches, and build entry points.
- Removed unused hosts, UI libraries, and tools; separated build outputs, temporary files, and backups.
- Derive VPK versions from official tags and retain separate packages and verification records for each build.
- Added the public README with installation, usage, and resource adaptation instructions.

## v1.2.14 — 2026-09-21

- Prioritize preloads requested by game Lua cache scripts and protect decoded images nearing first use.
- Show completed / planned Lua preloads in the debug cache overlay.
- Fixed restoration of layered character resources under GPU cache pressure.
- Consolidated PSV shader sources under `shaders/psv/`.

## v1.2.13 — 2026-09-20

Beta alias: `beta1.0.0`.

- Use single-channel alpha glyph atlases for dialogue, names, and Backlog. Pixel storage per 512 × 512 atlas decreased from 1 MiB to 256 KiB.
- Preserve Gray8 masks as single-channel GXM textures to reduce system and video memory usage.
- Retained font sizes and outline algorithms. This tag did not claim to fix the intermittent missing character layers that were still undiagnosed at the time.

## v1.2.12 — 2026-09-20

- Improved mosaic-input reuse and shared caching of nested shader inputs.
- Fixed scene caches being replaced by input caches, repeated texture uploads, and layered parameter combinations, reducing grayscale scene-entry stalls.
- Consolidated supplemental shader outputs and shared native GXM host code.
- First resource uploads and first effect compositions could still stall.

## v1.2.11 — 2026-09-20

- Smoothed cached text outlines, fixing gaps and protrusions.
- Adjusted transparent-edge sampling in glyph atlases to reduce rough text edges while preserving font size and layout.

## v1.2.10 — 2026-09-20

- Added bounded eviction of remaining idle GPU caches and retry when H.264 hardware decoder initialization fails, reducing premature software fallback under memory pressure.
- Improved actual CDRAM reclamation and video-fallback diagnostics. Some recovery scenarios still required validation at this version.

## v1.2.9 — 2026-09-20

- CPU decoded backups dynamically borrow spare shared-cache space and yield it to preloads. The shared pool remains 192 MiB and the idle GPU cache limit remains 32 MiB.
- Added the right-side cache overlay and launcher switch, off by default, showing READY, IDLE, CPU/GPU usage, and hit statistics.
- Protect preloaded backgrounds to reduce repeated grayscale-effect construction and decoding.
- Expanded built-in shaders and platform-table compatibility, added shader conversion/compilation controls, and fixed ancestor alpha in intermediate composites and text-completion behavior.

## v1.2.8 — 2026-09-15

- Fixed compatibility issues in character pans, partial grayscale, and mask compositing.
- Fixed `mask=false` hiding save thumbnails, reuse of stale transition captures after returning from saves, and wait state after closing the opening instructions.
- Improved native script commands and font-role recognition. Avoid repeated decoding after texture upload failures and limit archive lock duration.
- OGV-specific clocks request CPU 444 MHz / ES4 222 MHz by default.

## v1.2.7 — 2026-09-13

- Added hierarchical launcher settings and separate global/OGV CPU and ES4 clock controls.
- CPU choices are off / 444 MHz; removed the unsupported 500 MHz option.

## v1.2.6 — 2026-09-13

- Improved OGV software decoding, looping, and paired color/alpha playback.
- Added GXM YUV444 color and alpha conversion, reduced video-queue copies, and coordinated decoding, uploads, and GPU completion.
- Added native ATRAC9 audio support and legacy archive filename-encoding detection.
- Fixed scaled UI tables, language aliases, and dialogue display compatibility.

## v1.2.5 — 2026-09-11

- Added an in-game host-menu action to exit the current game and return to game selection.
- Scoped PS-button protection to loading to prevent accidental initialization interruption.

## v1.2.4 — 2026-09-11

- Recorded hardware acceptance of per-game font-size overrides. This tag serves as an acceptance version for existing font settings rather than introducing another rendering feature.

## v1.2.3 — 2026-09-11

- Added a CapUnlocker switch for CPU core 4, allowing background image loading and software video tasks to use that core.
- Added per-game font overrides with name and dialogue size settings.
- Standardized menu-item font sizes.

## v1.2.2 — 2026-09-11

- The host game menu uses a small, pre-baked atlas loaded on demand and released on close, reducing menu-opening cost.
- Retained native game-menu priority and adjusted startup pixel-test regions to reduce interference from performance overlays.

## v1.2.1 — 2026-09-11

- Increased the heap request to 320 MiB and the shared image cache to 192 MiB.
- Added separate chapter-mask and animation preload channels, limited to 16 MiB and 32 MiB respectively.
- Added missing inline transition-mask preloads in background, foreground, and CG commands while retaining exact resource paths.
- Improved PNG metadata preparation and cache-category statistics.

## Early versions

The original two-part tag names below are preserved; `v1.10` and `v1.20` are not rewritten as three-part versions.

### v1.20 — 2026-09-11

- Retained the tested 96 MiB shared-cache baseline, with a 32 MiB idle cache and a 192 MiB heap request.
- Improved preload priority, source/decoded data retention, PNG metadata queries, and opacity preparation. Reverted the bidirectional cache-window experiment due to insufficient benefit.
- Retained the original build binary; its packaged `APP_VER` was still `01.10`.

### v1.10 — 2026-09-09

- Established the native GXM host test baseline with per-game Vita resources, semantic input, and the host game menu.
- Optimized text layout, message snapshots, and draw-list reuse to reduce repeated scene-update allocations.
- Improved opaque drawing, visible-region clipping, background audio preparation, and GPU wait timing.

## Beta tag mapping

| Beta tag | Official version tag | Date |
| --- | --- | --- |
| `beta1.3.0` | `v1.2.20` | 2026-09-27 |
| `beta1.2.0` | `v1.2.16` | 2026-09-22 |
| `beta1.1.0` | `v1.2.15` | 2026-09-22 |
| `beta1.0.0` | `v1.2.13` | 2026-09-20 |

Related `*-core` tags, `dev` tags, and rollback snapshots are development references, not additional application releases.
