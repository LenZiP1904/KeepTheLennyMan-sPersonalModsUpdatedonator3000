#pragma once

#include <Geode/Geode.hpp>
#include <Geode/utils/async.hpp>
#include <Geode/utils/crypto.hpp>
#include <Geode/utils/file.hpp>
#include <Geode/utils/web.hpp>
#include <array>
#include <chrono>
#include <optional>
#include <algorithm>
#include <vector>
#include <functional>
#include "PackageFiles.hpp"
#include "PackagePolicy.hpp"

namespace updater {
using namespace geode::prelude;
namespace fs = std::filesystem;
using geode::utils::web::WebRequest;
using geode::utils::web::WebResponse;
constexpr uint64_t maxPackageBytes = 64 * 1024 * 1024;

struct Candidate {
    VersionInfo version;
    std::string tag, url, digest;
    uint64_t size;
    int rank;
};
struct Source {
    char const* name;
    char const* repo;
    char const* id;
    char const* setting;
    std::string status = "Not checked";
    std::string installed;
    std::string tag;
    std::string url;
    std::string digest;
    uint64_t size = 0;
    std::optional<VersionInfo> version;
    std::vector<Candidate> candidates;
    size_t candidateIndex=0;
    bool newerReleaseSeen=false;
    bool installedCompatible=true;
};

inline std::string jsonString(matjson::Value const& value, char const* key) {
    return value[key].asString().unwrapOr("");
}

inline std::optional<VersionInfo> releaseVersion(std::string tag) {
    tag = baseTag(tag);
    auto result = VersionInfo::parse(tag);
    if (!result) return std::nullopt;
    return result.unwrap();
}

inline std::string platform() {
#if defined(GEODE_IS_WINDOWS)
    return "win";
#elif defined(GEODE_IS_ANDROID64)
    return "android64";
#elif defined(GEODE_IS_ANDROID32)
    return "android32";
#else
    return "unsupported";
#endif
}

inline std::string binaryName(std::string const& id) {
    return id + (platform() == "win" ? ".dll" : "." + platform() + ".so");
}

inline int assetRank(Source const& source, std::string const& name, std::string const& tag) {
    // Deliberate allowlist: never guess using a partial filename match.
    return rankAsset(source.repo, source.id, name, tag, platform());
}

class Controller {
    geode::async::TaskHolder<WebResponse> request;
    size_t index = 0;
    unsigned page = 1;
    bool installing = false;
    bool startupDone = false;
    std::function<void()> restartPrompt;
    std::chrono::steady_clock::time_point lastCheck{};
    fs::path save() const { return fs::u8path(Mod::get()->getSaveDir().string()); }
    fs::path stage(Source const& s) const { return save() / (std::string(s.id) + ".download"); }
    fs::path backup(Source const& s) const { return save() / (std::string(s.id) + ".backup"); }
    fs::path journal(Source const& s) const { return save() / (std::string(s.id) + ".transaction.json"); }

    WebRequest apiRequest() {
        return WebRequest().userAgent("LenZiP-Personal-Mod-Updater/0.2.4")
            .header("Accept", "application/vnd.github+json")
            .timeout(asp::Duration::fromSecs(40));
    }

    void next() {
        ++index;
        page = 1;
        if (installing) downloadNext(); else checkNext();
    }

    bool chooseCandidate(Source& s) {
        if (s.candidateIndex >= s.candidates.size()) {
            s.url.clear(); s.tag.clear(); s.version.reset(); return false;
        }
        auto const& candidate = s.candidates[s.candidateIndex];
        s.version = candidate.version; s.tag = candidate.tag;
        s.url = candidate.url; s.digest = candidate.digest; s.size = candidate.size;
        return true;
    }
    void checkNext() {
        if (index == sources.size()) { busy = false; message = hasUpdates() ? "Updates available." : "Check complete. No compatible updates found."; return; }
        auto& s = sources[index];
        auto* mod = Loader::get()->getInstalledMod(s.id);
        s.installed = mod ? mod->getVersion().toVString() : "";
        s.installedCompatible = !mod || static_cast<bool>(mod->getMetadata().checkTargetVersions());
        if (!Mod::get()->getSettingValue<bool>(s.setting)) { s.status = "Disabled"; next(); return; }
        if (!mod) { s.status = "Not installed (skipped)"; next(); return; }
        s.installed = mod->getVersion().toVString();
        s.status = "Checking GitHub...";
        auto url = "https://api.github.com/repos/LenZiP1904/" + std::string(s.repo) +
            "/releases?per_page=100&page=" + std::to_string(page);
        request.spawn(apiRequest().get(url), [this](WebResponse response) {
            auto& s = sources[index];
            if (!response.ok()) {
                s.status = response.code() == 404 ? "Private repository or no access" :
                    response.code() == 403 || response.code() == 429 ? "GitHub rate limit; try later" : "Offline or GitHub error (" + std::to_string(response.code()) + ")";
                next(); return;
            }
            auto body = response.json();
            if (!body || !body.unwrap().isArray()) { s.status = "Invalid GitHub response"; next(); return; }
            auto const& releases = body.unwrap().asArray().unwrap();
            auto* mod = Loader::get()->getInstalledMod(s.id);
            if (!mod) { s.status = "Mod no longer installed"; next(); return; }
            for (auto const& release : releases) {
                if (release["draft"].asBool().unwrapOr(true)) continue;
                if (release["prerelease"].asBool().unwrapOr(false) && !Mod::get()->getSettingValue<bool>("include-prereleases")) continue;
                auto tag = jsonString(release, "tag_name");
                auto version = releaseVersion(tag);
                if (!version || *version <= mod->getVersion()) continue;
                s.newerReleaseSeen = true;
                if (!platformMatches(tag, platform())) continue;
                std::array<std::optional<Candidate>,3> byRank{};
                std::array<bool,3> ambiguous{};
                auto assets = release["assets"].asArray();
                if (!assets) continue;
                for (auto const& asset : assets.unwrap()) {
                    int rank = assetRank(s, jsonString(asset, "name"), tag);
                    if (!rank) continue;
                    auto url = jsonString(asset, "browser_download_url");
                    auto size = asset["size"].asUInt().unwrapOr(0);
                    if (!approvedURL(s.repo, url) || size == 0 || size > maxPackageBytes) continue;
                    if (byRank[rank]) ambiguous[rank] = true;
                    else byRank[rank] = Candidate{*version,tag,url,jsonString(asset,"digest"),size,rank};
                }
                // Keep both unambiguous exact-device and generic candidates.
                for (int rank=2;rank>=1;--rank)
                    if (byRank[rank] && !ambiguous[rank]) s.candidates.push_back(std::move(*byRank[rank]));
            }
            // Release lists are not guaranteed to be sorted by semantic version.
            if (releases.size() == 100 && page < 3) { ++page; checkNext(); return; }
            std::stable_sort(s.candidates.begin(),s.candidates.end(),[](Candidate const& a,Candidate const& b){
                if (a.version != b.version) return a.version > b.version;
                if (a.rank != b.rank) return a.rank > b.rank;
                return !tagPlatform(a.tag).empty() && tagPlatform(b.tag).empty();
            });
            s.candidateIndex=0;
            if (chooseCandidate(s)) s.status = "Available: " + s.version->toVString();
            else s.status = s.newerReleaseSeen ? "No newer " + std::string(platformLabel(platform())) + " release" : "Up to date";
            next();
        });
    }

    std::string validate(Source const& s, fs::path const& path, bool newer) {
        auto native = path.string();
        auto zip = utils::file::Unzip::create(native);
        if (!zip) return "Invalid package archive";
        if (!zip.unwrap().hasEntry(binaryName(s.id))) return "Package does not support this device";
        auto meta = ModMetadata::createFromGeodeFile(native);
        if (meta.hasErrors()) return "Invalid package metadata";
        if (meta.getID() != s.id) return "Package mod ID does not match";
        auto target = meta.checkTargetVersions();
        if (!target) return "Requires a different GD or Geode version";
        auto* installed = Loader::get()->getInstalledMod(s.id);
        if (!installed) return "Mod is no longer installed";
        if (newer && (meta.getVersion() <= installed->getVersion() || !s.version || meta.getVersion() != *s.version))
            return "Package version does not match the newer release";
        for (auto dep : meta.getDependencies()) {
            dep.setMod(Loader::get()->getInstalledMod(dep.getID()));
            if (dep.isRequired() && !dep.isResolved()) return "Missing or incompatible dependency: " + dep.getID();
        }
        for (auto conflict : meta.getIncompatibilities()) {
            conflict.setMod(Loader::get()->getInstalledMod(conflict.getID()));
            if (conflict.isBreaking() && !conflict.isResolved()) return "Incompatible installed mod: " + conflict.getID();
        }
        // Also respect installed mods that depend on, or conflict with, the
        // candidate. Looking only at the candidate's declarations misses these.
        for (auto* other : Loader::get()->getAllMods()) {
            if (!other || !other->shouldLoad() || other->getID() == s.id) continue;
            for (auto const& dep : other->getMetadata().getDependencies())
                if (dep.isRequired() && dep.getID() == s.id && !dep.getVersion().compare(meta.getVersion()))
                    return "Would break a dependency of " + std::string(other->getID());
            for (auto const& conflict : other->getMetadata().getIncompatibilities())
                if (conflict.isBreaking() && conflict.getID() == s.id && conflict.getVersion().compare(meta.getVersion()))
                    return "Conflicts with " + std::string(other->getID());
        }
        return {};
    }

    std::string commit(Source const& s, fs::path const& downloaded) {
        auto* mod = Loader::get()->getInstalledMod(s.id);
        if (!mod || mod->getVersion().toVString() != s.installed) return "Installed version changed; check again";
        auto target = fs::u8path(mod->getPackagePath().string());
        auto disk = ModMetadata::createFromGeodeFile(target.string());
        if (disk.hasErrors() || disk.getID() != s.id || disk.getVersion() != mod->getVersion())
            return "Installed package changed; restart before updating";
        auto originalHash = sha256File(target.string());
        auto incomingHash = sha256File(downloaded.string());
        if (!originalHash || !incomingHash) return "Could not read package checksum";
        std::error_code ec;
        // Do not overwrite recovery data from an earlier unacknowledged update.
        if (fs::exists(journal(s), ec)) return "Previous update awaiting restart or recovery";
        fs::copy_file(target, backup(s), fs::copy_options::overwrite_existing, ec);
        if (ec) return "Could not create backup: " + ec.message();
        auto copiedHash = sha256File(backup(s).string());
        if (!copiedHash || copiedHash.unwrap() != originalHash.unwrap()) return "Backup verification failed";
        auto record = matjson::makeObject({
            {"id", s.id}, {"target", mod->getPackagePath().string()},
            {"oldHash", originalHash.unwrap().toString()}, {"newHash", incomingHash.unwrap().toString()}
        });
        ec = files::write(journal(s), record.dump());
        if (ec) return "Could not save recovery record: " + ec.message();
        auto currentHash = sha256File(target.string());
        if (!currentHash || currentHash.unwrap() != originalHash.unwrap()) return "Package changed while preparing update";
        ec = files::replace(downloaded, target);
        if (ec) return "Replacement failed; original kept. " + ec.message();
        return {};
    }

    void downloadNext() {
        if (index == sources.size()) {
            busy = false; installing = false;
            message = restartNeeded ? "Updates applied. Restart GD to load them." : "No packages changed. See results above.";
            auto prompt = std::move(restartPrompt); restartPrompt = {};
            if (restartNeeded && prompt) prompt();
            return;
        }
        auto& s = sources[index];
        if (s.url.empty() || !Mod::get()->getSettingValue<bool>(s.setting)) { next(); return; }
        s.status = "Downloading " + s.tag + "...";
        request.spawn(WebRequest().userAgent("LenZiP-Personal-Mod-Updater/0.2.4")
            .timeout(asp::Duration::fromSecs(120)).get(s.url), [this](WebResponse response) {
            auto& s = sources[index];
            auto fail = [this, &s](std::string text) { s.status = std::move(text); next(); };
            if (!response.ok()) { fail("Download failed (" + std::to_string(response.code()) + ")"); return; }
            if (response.data().size() != s.size || response.data().size() > maxPackageBytes) { fail("Download size mismatch"); return; }
            if (!s.digest.empty() && s.digest != "sha256:" + sha256(response.data()).toString()) { fail("GitHub checksum mismatch / unsupported digest"); return; }
            auto output = stage(s).string();
            auto written = response.into(output);
            if (!written) { fail("Could not save download"); return; }
            auto error = validate(s, stage(s), true);
            if (retryCompatibilityFailure(error)) {
                std::error_code ignored;
                fs::remove(stage(s),ignored);
                ++s.candidateIndex;
                if (chooseCandidate(s)) { downloadNext(); return; }
                fail("No newer " + std::string(platformLabel(platform())) + " compatible package");
                return;
            }
            if (error.empty()) error = commit(s, stage(s));
            std::error_code ignored;
            fs::remove(stage(s), ignored);
            if (!error.empty()) { fail(error); return; }
            s.status = "Updated; restart required";
            s.url.clear();
            restartNeeded = true;
            next();
        });
    }

public:
    std::array<Source, 4> sources{{
        {"Parallen", "Parallen", "bryce.parralen", "check-parallen"},
        {"Group Shifter", "Group-Shifter", "lenzip.group-shifter", "check-group-shifter"},
        {"Trigger Glow", "Trigger-Glow", "lenzip.trigger-glow", "check-trigger-glow"},
        {"Custom Font", "Custom-Font", "lenzip.custom-font", "check-custom-font"}
    }};
    bool busy = false;
    bool restartNeeded = false;
    std::string message = "Checking for updates...";
    static Controller& get() { static Controller value; return value; }

    void check(bool automatic = false) {
        if (busy || restartNeeded) return;
        auto now = std::chrono::steady_clock::now();
        if (automatic && now - lastCheck < std::chrono::seconds(60)) return;
        lastCheck = now;
        for (auto& s : sources) { s.url.clear(); s.tag.clear(); s.version.reset(); s.candidates.clear(); s.candidateIndex=0; s.newerReleaseSeen=false; }
        busy = true; installing = false; index = 0; page = 1;
        message = automatic ? "Checking for updates in the background..." : "Checking GitHub releases...";
        checkNext();
    }

    bool hasUpdates() const { return std::any_of(sources.begin(), sources.end(), [](auto const& s) { return !s.url.empty(); }); }

    void install(std::function<void()> onRestart = {}) {
        if (busy || restartNeeded || !hasUpdates()) return;
        restartPrompt = std::move(onRestart);
        busy = true; installing = true; index = 0;
        message = "Downloading and validating packages. Please keep GD open.";
        downloadNext();
    }

    void recover() {
        std::error_code ec;
        fs::create_directories(save(), ec);
        if (ec) { message = "Cannot create the updater save folder."; return; }
        for (auto& s : sources) {
            if (!fs::exists(journal(s), ec)) continue;
            auto record = utils::file::readJson(journal(s).string());
            auto* mod = Loader::get()->getInstalledMod(s.id);
            if (!record || !mod) { s.status = "Recovery record found; keep the backup"; continue; }
            // Never trust a stored path: derive the destination from the loader.
            auto path = mod->getPackagePath().string();
            auto hash = sha256File(path);
            if (!hash) { s.status = "Package unreadable; backup preserved"; continue; }
            auto digest = hash.unwrap().toString();
            if (digest == jsonString(record.unwrap(), "oldHash")) {
                fs::remove(journal(s), ec);
                s.status = "Interrupted update; original package retained";
            } else if (digest == jsonString(record.unwrap(), "newHash")) {
                // Successful restart acknowledges the replacement. The backup
                // remains available for manual recovery.
                fs::remove(journal(s), ec);
                s.status = "Previous update loaded; backup available";
            } else s.status = "Package changed; recovery backup preserved";
        }
    }

    void startup() {
        if (startupDone) return;
        startupDone = true;
        recover();
        if (Mod::get()->getSettingValue<bool>("startup-check")) check(true);
    }

    void rollback() {
        if (busy) return;
        for (auto& s : sources) {
            auto* mod = Loader::get()->getInstalledMod(s.id);
            std::error_code ec;
            if (!mod || !fs::exists(backup(s), ec)) continue;
            auto error = validate(s, backup(s), false);
            if (!error.empty()) { s.status = "Restore rejected: " + error; continue; }
            ec = files::replace(backup(s), fs::u8path(mod->getPackagePath().string()));
            if (ec) s.status = "Restore failed: " + ec.message();
            else { s.status = "Backup restored; restart required"; restartNeeded = true; fs::remove(journal(s), ec); }
        }
        message = restartNeeded ? "Restart GD to load the restored packages." : "No compatible backups to restore.";
    }
};
} // namespace updater




