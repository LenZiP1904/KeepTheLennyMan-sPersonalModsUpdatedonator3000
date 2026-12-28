#include "../src/PackageFiles.hpp"
#include "../src/PackagePolicy.hpp"
#include <iostream>
#include <stdexcept>
#include <chrono>

namespace fs = std::filesystem;
std::string read(fs::path const& p) {
    std::ifstream stream(p, std::ios::binary);
    return {std::istreambuf_iterator<char>(stream), {}};
}
void require(bool okay, char const* message) { if (!okay) throw std::runtime_error(message); }
int main() {
    auto root = fs::temp_directory_path() / ("updater-files-test-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(root);
    try {
        require(updater::rankAsset("Group-Shifter", "lenzip.group-shifter", "group-shifter-v0.1.8-android64.geode", "v0.1.8", "android64") == 2, "actual Group Shifter asset rejected");
        require(updater::rankAsset("Trigger-Glow", "lenzip.trigger-glow", "TriggerGlow-v0.1.12-win.geode", "v0.1.12", "win") == 2, "actual Trigger Glow asset rejected");
        require(updater::rankAsset("Parallen", "bryce.parralen", "bryce.parralen.geode", "v0.3.98-android", "android64") == 1, "Parallen universal asset rejected");
        require(updater::rankAsset("Group-Shifter", "lenzip.group-shifter", "group-shifter-v0.1.8-android32.geode", "v0.1.8", "android64") == 0, "wrong ABI accepted");
        require(updater::rankAsset("Parallen", "bryce.parralen", "evil-bryce.parralen.geode", "v1.0.0", "win") == 0, "partial filename accepted");
        require(updater::rankAsset("Parallen","bryce.parralen","bryce.parralen.geode","v0.3.99-android","win")==0,"Android-tagged generic accepted on Windows");
        require(updater::rankAsset("Parallen","bryce.parralen","bryce.parralen.geode","v0.3.99-android","android64")==1,"Android-tagged generic rejected on ARM64");
        require(updater::rankAsset("Parallen","bryce.parralen","bryce.parralen.geode","v0.4.0-win","android64")==0,"Windows-tagged generic accepted on Android");
        require(updater::rankAsset("Parallen","bryce.parralen","bryce.parralen-v0.4.0-win.geode","v0.4.0-win","win")==2,"versioned Windows mod-ID asset rejected");
        require(updater::rankAsset("Parallen","bryce.parralen","bryce.parralen-v0.4.0-win.geode","v0.4.0","win")==2,"Windows asset on universal release rejected");
        require(updater::rankAsset("Parallen","bryce.parralen","bryce.parralen-v0.4.0-win.geode","v0.4.0","android64")==0,"Windows asset on universal release accepted on Android");
        require(updater::rankAsset("Parallen","bryce.parralen","bryce.parralen.geode","v0.4.0-android64","android32")==0,"ARM64 tagged generic accepted on ARM32");
        require(updater::rankAsset("Parallen","bryce.parralen","bryce.parralen.geode","v0.4.0-android32","android64")==0,"ARM32 tagged generic accepted on ARM64");
        require(updater::rankAsset("Parallen","bryce.parralen","bryce.parralen.geode","v0.4.0","unsupported")==0,"unknown platform accepted");
        require(updater::baseTag("v0.4.0-windows64")=="v0.4.0","Windows version suffix not stripped");
        require(updater::platformMatches("v0.4.0-android","android32"),"generic Android tag rejected for ARM32");
        require(updater::retryCompatibilityFailure("Package does not support this device"),"no platform fallback");
        require(updater::retryCompatibilityFailure("Requires a different GD or Geode version"),"no version fallback");
        require(!updater::retryCompatibilityFailure("GitHub checksum mismatch / unsupported digest"),"integrity error ignored");
        require(!updater::retryCompatibilityFailure("Package mod ID does not match"),"mod ID error ignored");
        require(updater::approvedURL("Parallen", "https://github.com/LenZiP1904/Parallen/releases/download/v1/package.geode"), "valid release URL rejected");
        require(!updater::approvedURL("Parallen", "https://github.com.attacker.test/LenZiP1904/Parallen/releases/download/v1/package.geode"), "wrong host accepted");
        require(!updater::approvedURL("Parallen", "https://github.com/Other/Parallen/releases/download/v1/package.geode"), "wrong owner accepted");
        auto target = root / "installed.geode", staged = root / "staged.download", backup = root / "previous.backup";
        require(!updater::files::write(target, "original"), "initial write failed");
        require(!updater::files::write(staged, "updated"), "stage write failed");
        fs::copy_file(target, backup);
        require(!updater::files::replace(staged, target), "replacement failed");
        require(read(target) == "updated", "updated bytes differ");
        require(read(backup) == "original", "backup changed");
        require(bool(updater::files::replace(root / "missing", target)), "missing source accepted");
        require(read(target) == "updated", "failed replacement changed original");
        require(!updater::files::replace(backup, target), "restore failed");
        require(read(target) == "original", "restored bytes differ");
        auto journal = root / "transaction.json";
        require(!updater::files::write(journal, "first"), "journal creation failed");
        require(!updater::files::write(journal, "second"), "journal replacement failed");
        require(read(journal) == "second", "journal content differs");
        fs::create_directory(root / "blocked");
        require(bool(updater::files::replace(staged, root / "blocked")), "directory replacement accepted");
        require(fs::is_directory(root / "blocked"), "failed write removed directory");
        require(!fs::exists(target.string() + ".personal-updater-tmp"), "temporary file left after success");
    } catch (std::exception const& e) {
        std::cerr << e.what() << '\n'; fs::remove_all(root); return 1;
    }
    fs::remove_all(root);
    std::cout << "Replacement, failure preservation, backup restoration and journal tests passed.\n";
}

