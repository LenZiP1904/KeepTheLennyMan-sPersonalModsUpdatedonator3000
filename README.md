# KeepTheLennyMan'sPersonalModsUpdatedonator3000

A Geode mod for updating installed LenZiP mods on Windows and Android from GitHub Releases. Open **Mod Updates** at the bottom of the GD main menu, press **Check**, then **Update All**. Confirm the download and restart GD after successful updates. Checks never install automatically.

The supported repositories are Parallen (`bryce.parralen`), Group-Shifter (`lenzip.group-shifter`) and Trigger-Glow (`lenzip.trigger-glow`). Each can be disabled in the mod's Geode settings. Test releases are enabled by default because the current LenZiP releases use prerelease tags; disable that setting for stable releases only.

Only public releases can be downloaded. A private repository reports **Private repository or no access**. The updater does not contain or request GitHub credentials. It does not install missing mods or update itself. A universal asset must actually contain the current device's binary; otherwise it is rejected during package validation.

Downloads are checked against the expected size and GitHub SHA-256 digest when published, then validated for mod ID, version, device, GD, Geode, dependencies and conflicts. Packages larger than 64 MiB are rejected. Updates run one at a time. Checks have a one-minute cooldown and examine up to 300 releases per repository. A release must have a parseable semantic version tag (an optional platform suffix is supported).

Before replacing a package, the updater copies and verifies a backup and writes a recovery record. Replacement uses a temporary file beside the destination, then the operating system's replacement operation. Failed replacement keeps the original. Recovery records are checked on the next main-menu startup. **Restore Backups** restores all available compatible backups and requires another restart. Backups are kept in this mod's Geode save directory as `<mod-id>.backup`, outside the installed-mod scan. For manual recovery, close GD and copy the desired backup over that mod's `.geode` file. Keep your own backups as well; power-loss durability and Android device behavior still require device testing.

## Build

Baseline: Geode SDK **v6.1.0**, Geometry Dash **2.2091**, Geode CLI **4.0.1+**, CMake **3.25+** and a C++23 toolchain. Use Visual Studio C++ tools for Windows and an Android NDK for Android. Set `GEODE_SDK` to the SDK v6.1.0 checkout.

Run these commands from this directory. Build each target separately.

```powershell
geode build -p windows --config Release
geode build -p android64 --config Release
geode build -p android32 --config Release
```

The CLI uses `ANDROID_NDK_ROOT` or its `--ndk` option for Android. Choose the ABI used by the installed game. GitHub Actions builds Windows, Android64 and Android32 packages and checks their contents. No build automatically installs into your game.

## Release sources

Release names are deliberately allowlisted in `src/PackagePolicy.hpp`. Current published naming conventions and `<mod-id>.geode` / `<mod-id>-<platform>.geode` are supported. A device-specific asset is preferred over a universal asset; ambiguous matches are skipped. Unrecognized, wrong-owner or non-HTTPS assets are ignored. An existing Windows or Android release for the selected device is required.

## File and selection tests

```powershell
cmake -S . -B build-files -DUPDATER_FILES_TESTS=ON
cmake --build build-files --config Release
ctest --test-dir build-files -C Release --output-on-failure
```

These exercise actual package replacement, preservation on failure, backup restoration, recovery-record replacement, approved URLs and the published asset naming rules. They do not substitute for an in-game update/restart/restore test on each device.
