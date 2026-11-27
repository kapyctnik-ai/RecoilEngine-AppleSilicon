# Publication checks, 2026-11-27

Scope: source sharing of the existing macOS 2026.09.03 performance work.
No installed game or graphics configuration is replaced by this publication.

- Incremental Ninja build of spring and spring-headless: passed; both artifacts
  are Mach-O arm64. This is not the full build/parity gate by itself.
- Logging suite: `build-engine/test/test_ILog` passed 22 assertions in 7 cases,
  including StallDiagnosticsAreImmediatelyReadable.
- `bash -n scripts/build-engine.sh`: passed.
- Whitespace check on published source/docs: passed. Generated local packaging
  license churn is deliberately not part of these commits.
- rts/Sim and rts/lib/streflop source diff relative to e089805beb: empty.
- Full scripted build and mathematical parity: pending at document creation;
  result must be updated before publication.
- Graphical regression harness: not run for publication; companion harness is
  missing from this checkout. No fresh FPS or visual acceptance claim.
- Long live multiplayer and non-Apple checks: not run for publication.

Historical benchmark numbers in MACOS_PERFORMANCE_HANDOFF.md are explicitly
attributed to the earlier Neon report and are not new measurements.
