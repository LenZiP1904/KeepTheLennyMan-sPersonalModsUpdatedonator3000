# v0.2.0 validation

Source: `aef4277` (Geode SDK 6.1.0, GD 2.2091).

- Windows source syntax checked with Clang 23 against SDK 6.1.0.
- Local Windows replacement tests passed, including preservation on failed replacement, restoring an original backup and replacing recovery records.
- GitHub Actions replacement and asset-selection tests passed on both Windows and Linux.
- GitHub Actions Android32 and Android64 release builds passed, including ZIP integrity, mod ID and native binary presence checks.
- Downloaded Android packages independently checked for mod ID, v0.2.0 metadata, ELF magic and ARM32/ARM64 machine type.
- GitHub Actions Windows release build passed, including ZIP integrity, mod ID and native binary presence checks.
- Final workflow run: `52117375352`, all five jobs passed.
- Combined package includes the Windows x64 DLL and both Android binaries; each binary's SHA-256 matches its original platform package. Windows PE machine type was independently checked as x64.

## Limits requiring device testing

An actual in-game download, replacement, restart and restore has not yet been exercised on a phone or PC. A file lock causes replacement to fail while preserving the original; there is no out-of-process retry. Power-loss durability has not been tested. Backup recovery remains available manually if the updater cannot load.

Private GitHub releases are intentionally unavailable without exposing credentials. Trigger Glow's private repository therefore reports an access limitation. Missing mods and the updater itself are not installed or updated automatically. A newer release without a compatible native binary or with incompatible GD/Geode metadata is rejected.

All updater source changes are isolated to this repository; Parallen's generator, preview, editor behavior and selection hooks are unchanged by this work.
