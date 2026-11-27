# BAR on Apple Silicon: MetalFX and GPU-stall experiments

This is **kapyctnik-ai's experimental fork** of
[benbreen's macOS Recoil port](https://github.com/benbreen/RecoilEngine-AppleSilicon).
Recoil is the engine used by Beyond All Reason. The original macOS port and
its authors provide the foundation; this fork adds MetalFX spatial upscaling
and later rendering/performance patches tested locally on an Apple M4.

**Current branch:** `macos-2026.09.03-performance`
**Engine compatibility pin:** upstream `2026.09.03`
**Publication:** source for review, not a certified binary release.

## What changed in this fork?

| Change | Purpose | Where to look |
|---|---|---|
| MetalFX spatial upscaling | Render below native resolution and upscale in Metal | rts/System/Platform/Mac/MacPresentBackend.mm and MetalPresent.mm |
| Completed-frame selection | Avoid always waiting for one specific unfinished present slot | DirectPresentFrame in MacPresentBackend.mm |
| Buffered GPU uploads | Reduce overwriting in-flight uniforms, models, particles and map overlays | rts/Rendering; patch map in the handoff |
| Shared generation fences | Reduce repeated synchronization across stream buffers | rts/Rendering/GL/StreamBuffer.cpp and .h |
| Frame/stall diagnostics | Attribute sim/draw/swap time and immediately expose draw-gap records | GlobalRendering.cpp, System/Log; optional frame CSV |
| Mesa buffer-view cache patch | Correct cache key comparison/layout in Zink | patches/mesa/0014-zink-fix-bufferview-surface-cache-lookup.patch |

**The most useful document for a maintainer or another AI:**
[Performance handoff: files, controls, build, verification and open risks](docs/MACOS_PERFORMANCE_HANDOFF.md).

## Show me the actual changes

- [November performance commits, compared with the pre-performance baseline](https://github.com/kapyctnik-ai/RecoilEngine-AppleSilicon/compare/e089805beb...macos-2026.09.03-performance).
- [MetalFX implementation commit on this engine pin](https://github.com/kapyctnik-ai/RecoilEngine-AppleSilicon/commit/9f73d3621f).
- [Earlier MetalFX branch](https://github.com/kapyctnik-ai/RecoilEngine-AppleSilicon/tree/metalfx), preserved as history; it uses an older engine base.
- [Publication-time checks](docs/MACOS_PUBLICATION_CHECKS.md), including what has **not** been verified.

The compare view above isolates the later performance work. MetalFX is already
in its baseline. The new branch also carries the previously local update of
the macOS layer onto engine 2026.09.03; it is not just the older MetalFX branch
renamed. See the handoff before cherry-picking across those branches.

## Can I download and play this version?

This publication does **not** include a new packaged DMG or installer. Build
from this branch using the [handoff instructions](docs/MACOS_PERFORMANCE_HANDOFF.md#build-and-dependencies).
The default render scale is 1.0; set `MacRenderScale = 0.63` in your own
springsettings.cfg to try lower-resolution rendering with `MacUpscaler = 1`.
The latter enables spatial MetalFX when available; the image differs from
native rendering. No user settings are distributed here.

For the original author's binaries, see
[upstream releases](https://github.com/benbreen/RecoilEngine-AppleSilicon/releases).
**Those are upstream builds, not downloads of this fork's new performance patches.**
Release/version badges were removed here so they do not imply otherwise.

## What is proven, and what remains open?

Short local benchmark runs reported improvements. They are documented as
historical reports, not independently repeated measurements or a promise of
higher FPS on every machine. The owner subsequently reported more stalls.
Long-match stability, frame freshness, visual correctness and cross-platform
regressions still need review. More buffers can increase memory use.

No new simulation-source changes are included in the November performance
commits. Cross-platform determinism remains mandatory; never relax floating
point rules to improve performance. A passing build is not multiplayer
certification. This fork is not endorsed or supported by the official BAR team.

## For coding agents

1. Read [AGENTS.md](AGENTS.md) and the [performance handoff](docs/MACOS_PERFORMANCE_HANDOFF.md).
2. Read [porting principles](docs/PORTING_PRINCIPLES.md),
   [failure modes](docs/AGENT_FAILURE_MODES.md), and [lessons](docs/LESSONS.md).
3. Check [versions](docs/VERSIONS.md) and [publication checks](docs/MACOS_PUBLICATION_CHECKS.md).
4. Read [AI_POLICY.md](AI_POLICY.md) before approaching upstream maintainers.
   This publication is not an upstream PR.

## Attribution and license

The original native macOS port is by benbreen and its contributors, building
on Recoil, Spring, ExaDev's platform work, Mesa Zink and KosmicKrisp. See the
[historical upstream README](docs/UPSTREAM_PORT_README.md) and [AUTHORS](AUTHORS)
for broader credits and the original build/architecture background.

Claude Code assisted with MetalFX. Neon in Google Antigravity developed the
later performance work and Mesa patch. OpenAI Codex developed the immediate
stall-log delivery fix and prepared this source publication/documentation.
AI attribution does not substitute for human review or testing.

Engine licensing remains GPL-2.0 as described in [COPYING](COPYING) and
[LICENSE.html](LICENSE.html); dependency licenses remain separate. BAR game
content is not included and has its own licenses.
