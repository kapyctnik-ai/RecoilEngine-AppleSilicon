# Apple Silicon performance patches: maintainer and agent handoff

Status: experimental source publication, 2026-11-27. Not a certified release.
This branch preserves the local `macos-2026.09.03` engine and the later
performance work. It does not update the installed application automatically.

## Start here

Read this file, AGENTS.md, docs/PORTING_PRINCIPLES.md, and
AI_POLICY.md before editing. The engine pin is upstream `2026.09.03`
(`8688dcc269`); the pre-performance local layer ends at `e089805beb`.
MetalFX also exists on the older `metalfx` branch. Do not blindly merge that
branch into this one: its macOS commits have been replayed onto the newer pin.
Use `git log` and compare equivalent patches instead.

AI provenance: MetalFX was developed with Claude Code. The later GPU
performance patches and Mesa patch were developed with Neon in Google
Antigravity. Immediate stall-log delivery was developed with OpenAI Codex.
Codex prepared this publication and documentation. The owner played local
builds, but continued reporting stalls afterwards. This is not evidence that
all freezing or desync reports are fixed. No upstream PR or acceptance is implied.

## Patch map

| Area | Symptom / proposed mechanism | Files and change |
|---|---|---|
| MetalFX, already committed | Native-resolution GPU load | MacPresentBackend.mm / MetalPresent.mm: MacRenderScale and MacUpscaler; spatial upscaling before presentation |
| Direct present | Main thread waits for a specific unfinished GPU slot | MacPresentBackend.mm: eight-slot PBO ring, probe completed older frames, bounded 20 ms probe backpressure; MetalPresent.mm: 16 cached buffer wraps |
| Uploads | Reusing in-flight buffers forces driver synchronization | UniformConstants.*, ModelsDataUploader.*, GL/RenderBuffers.*: persistent multi-slot uploads on macOS; correct byte offsets in StreamBuffer.h |
| Shared fences | Repeated buffer waits drain Mesa's worker | GL/StreamBuffer.*: generation fence shared across buffers at a swap point; zero-timeout precheck before blocking |
| Map overlays | Repeated texture uploads can stall | Map/InfoTexture/Modern/*: four texture slots and six PBO upload slots for LOS, air LOS, radar |
| Particles / Lua VBO | Uploads overwrite data still in use | NanoParticleRenderer.*: multi-slot streaming; LuaVBOImpl.cpp: orphan full-buffer uploads |
| Diagnostics | Coalescing / buffering hides later stalls from an external sampler | System/Log/Backend.cpp and FileSink.cpp: emit each draw-gap record and flush it; TestILog.cpp regression test |
| Frame attribution | A long frame lacks phase attribution | GlobalRendering.*, SpringApp.cpp and MacPresentBackend.*: sim/draw/swap/pack/fence/Metal timing and optional CSV |
| Mesa buffer-view cache | Lookup comparator / key layout can miss and accumulate duplicate views | patches/mesa/0014-zink-fix-bufferview-surface-cache-lookup.patch; separate driver patch, requires Mesa rebuild |

These are proposed explanations supported by local profiling, not a claim
that every observed freeze had the same cause. Some shared-fence, InfoTexture,
LuaVBO and particle changes are not Apple-only. Linux/Windows regression tests
are required before upstreaming them.

## Build and dependencies

```sh
git clone --recurse-submodules --branch macos-2026.09.03-performance https://github.com/kapyctnik-ai/RecoilEngine-AppleSilicon.git
cd RecoilEngine-AppleSilicon
SDKROOT=/Library/Developer/CommandLineTools/SDKs/MacOSX26.5.sdk \
BUILD_JOBS=4 MESA_PREFIX="$PWD/deps/mesa-native-release" scripts/build-engine.sh
```

Read the build-script headers for Homebrew dependencies and SDK selection.
The local toolchain rejects the installed 27.0 SDK TBD architecture; explicitly
selecting the installed 26.5 SDK avoids that linker error. Use a compatible
installed SDK path on another machine.
macOS 26+, Apple Silicon and the pinned Mesa Zink/KosmicKrisp stack are required.
`build-mesa-kk.sh` applies the sorted `patches/mesa/*.patch` set, including 0014,
and records hashes in `.driver-provenance`. An engine-only rebuild does not
update a previously packaged driver. Check the actual loaded driver identity
in the infolog. Keep custom drivers project-local.

The current build lane needs `testkit/libm-refs/double-fn-vm26.txt`; that
reference is included in this publication. The older glibc-import lane
requires its own historical reference and is not supplied here. Python 3
is used as a timeout fallback when GNU timeout is unavailable. Historical docs mention companion testkit scripts such as visreg;
those scripts are not present in this checkout. Do not claim that invoking
`--with-visreg` here establishes graphical certification without that harness.
Game archives, maps, personal configs, private logs and installed apps are not
part of this source publication. Fetch required BAR content through its official
channels. Never change rts/Sim, streflop behavior, FP flags or version identity
in an attempt to improve graphics performance.

## Controls and diagnostic caveats

| Control | Meaning |
|---|---|
| MacRenderScale | Render resolution multiplier; the local comparisons used 0.63 |
| MacUpscaler=1 / 0 | MetalFX spatial / ordinary Metal scaling; 0 saves GPU work with a different image |
| MacPresentNonBlock=1 / 0 | New completed-slot selection / legacy lag-slot wait; runtime config |
| SPRING_MAC_PRESENT_NONBLOCK=0 | Startup environment override; later runtime config changes may supersede it |
| SPRING_MAC_STREAM_BUFFERS=0 | Disable selected persistent UBO/SSBO/RenderBuffer conversions at startup; NOT a full rollback of all patches |
| SPRING_MAC_UPLOAD_BUFFERING=3..8 | Model uploader ring depth, default 6 on macOS |
| SPRING_MAC_STREAM_BUFFERING=2..8 | General stream-buffer depth, default remains 3; distinct from the selected six-slot paths |
| SPRING_MAC_FRAME_LOG=/absolute/path/frames.csv | Optional per-frame CSV; file is overwritten and buffered until flush/normal exit |
| SPRING_NO_STALL_LOG=1 | Disable draw-gap messages; default threshold is 150 ms |

CSV columns: drawFrame, gapMs, simMs, drawMs, swapMs, readPackMs,
fenceWaitMs, metalSubmitMs, lagUsed, skipped. Timings are CPU-side intervals,
not a complete GPU timeline. The CSV is buffered; the infolog stall records
are deliberately flushed immediately. A stall is reported after execution
resumes, not while the thread is stuck. A draw-frame gap is not proof of a
network stall or simulation desync.

The 20 ms probe budget is NOT a bound on the entire frame: slot reuse still
has a 100 ms wait, and drivers / Metal submission can block elsewhere.
Completed older frames trade freshness for progress. Measure presented frames,
frame age and skipped frames as well as rendering throughput (LESSON-22).
Extra buffers and textures consume additional memory.

## Verification and reported results

Historical Neon report, not independently reproduced for this publication:
- Engine build passed; nine libm reference hashes matched.
- Official-version replay completed 20,680 simulation frames without sync errors.
- All That Glitters, 2560x1440, render scale 0.63: an early combined patch run
  rendered 7,442 vs 6,551 frames (+13.6%) in a reported 65 s window.
- A later post-seek sample reported p99 gap 14.82 ms and max 44.14 ms;
  Serene Caldera 8v8 reported p99 15.48 ms, max 15.89 ms over 1,243 frames.
- These short, seeked samples do not establish long-match stability, visual
  correctness, lower input latency, or freedom from desync. No raw private
  match logs are published here. Later player reports still included stalls.

Publication-time checks and their results are in
[MACOS_PUBLICATION_CHECKS.md](MACOS_PUBLICATION_CHECKS.md).

Before promotion, reproduce a heavy replay with fixed content, resolution,
config and driver. Compare legacy/new controls with warmup and post-seek
samples excluded; record frame count, percentiles, >50/>150 ms counts,
present skips and memory growth. Capture visual regressions for particles,
LOS/radar, Lua VBOs and indexed/base-instance draws. Run long human play and
cross-platform sync validation. Never infer stable multiplayer from a build.

## Review / rollback

Use the pre-performance commit e089805beb for a full engine source baseline.
Use separate build/output directories and matching driver builds; do not
reset a working tree containing someone else's uncommitted work. Runtime
controls isolate only some changes. Mesa 0014 must be evaluated separately
with a driver rebuilt without it. Publish small upstream changes only after
accepted issues and the human verification required by AI_POLICY.md.

### Minimal repeatable commands

```sh
# After the complete build script has passed (do not rebuild spring with bare ninja):
cmake --build build-engine --target test_ILog --parallel 4
build-engine/test/test_ILog
build-engine/dfp-verify > /tmp/dfp-current.txt
diff -u testkit/libm-refs/double-fn-vm26.txt /tmp/dfp-current.txt
# Content must already be installed; choose your own replay and writable directory:
SPRING_DATADIR="$PWD/build-engine:/absolute/path/to/BAR-data" \
  build-engine/spring-headless --write-dir /absolute/path/to/replay-check \
  --only-local /absolute/path/to/replay.sdfz
```

A clean exit alone is insufficient for replay acceptance: inspect the infolog
for engine/game identity, final simulation frame and sync errors. Keep these
runs separate from a live game. Do not publish raw player data without review.
