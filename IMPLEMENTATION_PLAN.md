# Implementation plan

## 1. Read-only update checks

- Store an allowlist mapping each LenZiP1904 repository to its Geode mod ID and exact universal or platform-specific asset names. Start with user-selected repositories. Show discovered mods separately and require opt-in before installing a new mod.
- Run a startup check after Geode finishes loading mods. Query GitHub Releases for each configured repository with bounded concurrency and timeouts. Use stable releases by default. Paginate as needed and handle missing releases, offline operation and rate limits. Cache result metadata and use ETags when available.
- Snapshot installed versions and the runtime Geode and GD versions on the game thread. Show installed and available versions, per-mod toggles, and a manual refresh. Compare parsed versions semantically. Treat release tags as hints and package metadata as authoritative.

## 2. Download and validate

- Enable Update All for opted-in mods. Report per-mod results and serialize package changes. Restrict downloads to approved GitHub release assets over HTTPS and enforce size limits. Verify the GitHub asset SHA-256 digest when published.
- Stage the full download away from the loader's package scan. Parse the contained metadata and require valid metadata, the expected mod ID, an eligible newer version, a supported platform binary, and compatible GD, Geode and dependencies. Reject ambiguous assets and package ID or version mismatches.

## 3. Apply and recover

- Back up the original package and record the intended replacement before committing. Recheck the installed package before changing it. Use an atomic same-volume replacement where supported, then prompt the user to restart. Preserve recoverable state on interruption and keep the original in place when replacement fails.
- Verify replacement of a loaded mod's package on Windows and both Android ABIs. If a target locks the package, keep the update staged until a supported out-of-process handoff is verified for that target. Test cancellation, disk-full, interrupted writes, restart and manual rollback. Keep backups outside the directory scanned for installed mods.
- Add self-updates after restart and rollback work for other mods. Verify that a user can recover the previous package even when the updater itself fails to load.

## APIs verified against SDK v6.1.0

| Area | Verified interface or behavior |
| --- | --- |
| Build | `setup_geode_mod(target)` packages the CMake target. The SDK defaults to GD 2.2091 and requires CLI 4.0.1 or later. [CMake](https://github.com/geode-sdk/geode/blob/v6.1.0/CMakeLists.txt) · [Packaging](https://github.com/geode-sdk/geode/blob/v6.1.0/cmake/GeodeFile.cmake) |
| HTTP | `geode::utils::web::WebRequest::get` returns a `WebFuture`. Use `geode::async::TaskHolder<web::WebResponse>` for lifecycle ownership and completion on the game thread. [Web](https://github.com/geode-sdk/geode/blob/v6.1.0/loader/include/Geode/utils/web.hpp) · [Async](https://github.com/geode-sdk/geode/blob/v6.1.0/loader/include/Geode/utils/async.hpp) |
| Inventory | `Loader::getInstalledMod(id)`, `getAllMods()`, `getLoadingState()`, `getVersion()` and `getGameVersion()`. `Mod::getVersion()` and `getPackagePath()` expose installed version and location. [Loader](https://github.com/geode-sdk/geode/blob/v6.1.0/loader/include/Geode/loader/Loader.hpp) · [Mod](https://github.com/geode-sdk/geode/blob/v6.1.0/loader/include/Geode/loader/Mod.hpp) |
| Validation | `ModMetadata::createFromGeodeFile` returns a `ModMetadata` object even on invalid input. Check `hasErrors()` and `checkTargetVersions()`. Verify the archive's target binary separately. [Metadata](https://github.com/geode-sdk/geode/blob/v6.1.0/loader/include/Geode/loader/ModMetadata.hpp) |
| Installation | `dirs::getModsDir()` resolves the loader's package directory. Geode's built-in downloader deletes the original archive before writing and uses private loader internals. Treat its code as a reference. [Directories](https://github.com/geode-sdk/geode/blob/v6.1.0/loader/include/Geode/loader/Dirs.hpp) · [Downloader](https://github.com/geode-sdk/geode/blob/v6.1.0/loader/src/server/DownloadManager.cpp) |
| Restart | `geode::utils::game::restart(true)` requests restart and saves game data. Exercise on each supported target after a verified package replacement. [Restart](https://github.com/geode-sdk/geode/blob/v6.1.0/loader/include/Geode/utils/general.hpp) |
| GitHub | Public release metadata and assets are available through GitHub's REST API. The latest-release endpoint excludes drafts and prereleases. Use the release list when searching for a compatible candidate. [Releases API](https://docs.github.com/en/rest/releases/releases) |
