# Pinned versions (BAR macOS port)

| Component | Pin | Why |
|---|---|---|
| Engine (local checked build, 2026-11-18) | branch `macos-2026.09.03` = upstream tag `2026.09.03` + macOS/MetalFX layer | Installed locally: float references, 9/9 libm hashes, official full replay (13615 frames, no sync errors), graphical lobby and bundled driver checked. Previous 2026.07.04 backed up. Public release certification not performed. |
| Mesa driver | `8f272b1fe18e95366386a075f2df0db4e9ea78b9` (26.2.0-devel) + the 4 `patches/mesa/*.patch` (0004 = @rpath vulkan loader for hardened bundles) | The Zink + KosmicKrisp stack the bundle ships; built from pinned upstream source |
| SPIRV-LLVM-Translator | `v19.1.7` | Matched to brew llvm@19 for Mesa CLC step |
| LLVM (Mesa build only) | brew `llvm@19` | brew LLVM 22 can't link Mesa's KosmicKrisp CLC step |
| OpenAL | brew `openal-soft` | Apple OpenAL.framework lacks alext/efx |
| pr-downloader | ExaDev fork submodule (e6510b3d) | macOS HTTP/1.1 fix for BAR CDN |
| macOS floor | 26.0 (Tahoe) | KosmicKrisp requires Metal 4 |
