# Publication checks, 2026-11-27

Scope: source sharing of the existing macOS 2026.09.03 performance work.
No installed game or graphics configuration is replaced by this publication.

- Incremental Ninja build of spring and spring-headless: passed; both artifacts
  are Mach-O arm64. This is not the full build/parity gate by itself.
- Logging suite: `build-engine/test/test_ILog` passed 22 assertions in 7 cases,
  including StallDiagnosticsAreImmediatelyReadable.
- `bash -n scripts/build-engine.sh`: passed.
- Whitespace check on published source/docs: passed, excluding the Mesa patch
  file: its unified-diff context/trailer spaces are preserved byte-for-byte
  to retain driver-provenance hash matching. Generated local packaging license
  churn is deliberately not part of these commits.
- Local links in README and the new handoff/checks documents: resolved.
- rts/Sim and rts/lib/streflop source diff relative to e089805beb: empty.
- Full `scripts/build-engine.sh`: passed (`ENGINE_BUILD_OK`) with SDK 26.5,
  BUILD_JOBS=4 and MESA_PREFIX=deps/mesa-native-release. GCC dbl-64 swap
  completed, and the libm parity gate matched all 9 reference hashes.
  SDK 27.0 was not usable on this host: the earlier link attempt failed with
  `tapi unknown architecture arm64e.x1`; the successful check uses SDK 26.5.
- Headless replay smoke check: the local copy named `official-2026.09.03.sdfz`
  reached sim frame 13,615 and shut down normally with exit 0 (87.0 s);
  no `Sync error` / `SyncError` entries. This is not the earlier reported
  20,680-frame run, a graphics test, or a long live multiplayer certification.
- Graphical regression harness: not run for publication; companion harness is
  missing from this checkout. No fresh FPS or visual acceptance claim.
- Long live multiplayer and non-Apple checks: not run for publication.

Historical benchmark numbers in MACOS_PERFORMANCE_HANDOFF.md are explicitly
attributed to the earlier Neon report and are not new measurements.
