Download **lenzip1904.personal-mod-updater.geode** below. The same file supports Windows x64 and Android ARM64/ARM32. Requires **Geode 6.1.0+** and **Geometry Dash 2.2091**.

1. Import the `.geode` file into Geode, replacing the old updater if installed.
2. Restart Geometry Dash.
3. Open **Mod Updates** at the bottom of the GD main menu.
4. Press **Check**, then **Update All** and confirm.
5. Restart after updates finish.

Adds release checks for installed Parallen, Group Shifter and Trigger Glow; per-mod switches; optional startup checks; package/device/version/dependency validation; published GitHub checksum verification; backups; restart controls; and **Restore Backups**.

Startup checks never install automatically. Test releases are included by default because current LenZiP releases are marked as prereleases. Only public releases can be downloaded: Trigger Glow's private repository currently reports an access limitation. The updater does not install missing mods or update itself.

All three platform builds and both Windows/Linux file-test jobs passed. The combined archive's native binaries match the individual build outputs. **This is a test release: an actual in-game update, restart and restore still needs testing on your devices.** See `VALIDATION.md` for checks and limitations.

Backups are stored outside the installed-mod folder in this mod's Geode save directory as `<mod-id>.backup`. To recover manually, close GD and copy the backup over that mod's `.geode` file. Failed replacements retain the original package.

SHA-256 of the combined download: `7ccf6ce5e8aca407404104c31b537e74ff5ba354b5c71c33c4ba6265b721720e`.
