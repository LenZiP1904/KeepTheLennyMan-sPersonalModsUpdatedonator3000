# KeepTheLennyMan'sPersonalModsUpdatedonator3000

A standalone Geode mod project for updating personal Geometry Dash mods on Windows and Android from published GitHub Releases owned by [LenZiP1904](https://github.com/LenZiP1904). The scaffold builds a mod with a load-time diagnostic. Release checks, downloads and installation are planned in [IMPLEMENTATION_PLAN.md](IMPLEMENTATION_PLAN.md).

## Build

Baseline: Geode SDK **v6.1.0**, Geometry Dash **2.2091**, Geode CLI **4.0.1+**, CMake **3.25+** and a C++23 toolchain. Use Visual Studio C++ tools for Windows and an Android NDK for Android. Set `GEODE_SDK` to the SDK v6.1.0 checkout.

Run these commands from this directory. Build each target separately.

```powershell
geode build -p windows --config Release
geode build -p android64 --config Release
geode build -p android32 --config Release
```

The CLI uses `ANDROID_NDK_ROOT` or its `--ndk` option for Android. Choose the ABI used by the installed game. Use the CLI's reported `.geode` output for a test install. After launching Geometry Dash, look for “Personal Mod Updater scaffold loaded” in the Geode log. See the [Geode build guide](https://github.com/geode-sdk/docs/blob/main/getting-started/create-mod.md).

## Release sources

The first implementation will use an explicit list of repository names under `LenZiP1904`, paired with the expected Geode mod IDs and asset names. The list starts empty pending verification of the repositories and assets. Use public GitHub Release assets, with one universal package per mod where possible or separately named packages per target.
