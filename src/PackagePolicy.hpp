#pragma once
#include <string>
#include <string_view>
#include <array>

namespace updater {
// The release tag constrains the entire release, even if the asset name
// itself looks universal. Strip only known platform suffixes.
inline std::string_view tagPlatform(std::string_view tag) {
    for (auto platform : {"android64", "android32", "android", "windows64", "win64", "windows", "win"})
        if (tag.ends_with(std::string("-") + platform)) return platform;
    return {};
}
inline std::string baseTag(std::string_view tag) {
    auto suffix = tagPlatform(tag);
    return std::string(suffix.empty() ? tag : tag.substr(0,tag.size()-suffix.size()-1));
}
inline bool platformMatches(std::string_view tag, std::string_view platform) {
    auto tagged = tagPlatform(tag);
    if (platform != "win" && platform != "android64" && platform != "android32") return false;
    if (tagged.empty()) return true;
    if (tagged == "android") return platform == "android64" || platform == "android32";
    if (tagged == "windows" || tagged == "win" || tagged == "win64" || tagged == "windows64") return platform == "win";
    return tagged == platform;
}
inline int rankAsset(std::string_view repo, std::string_view id, std::string const& name,
    std::string const& tag, std::string const& platform) {
    if (!platformMatches(tag, platform)) return 0;
    auto base = baseTag(tag);
    std::array<std::string,4> prefixes{std::string(repo),std::string(id),
        repo=="Group-Shifter"?"group-shifter":std::string(repo),
        repo=="Trigger-Glow"?"TriggerGlow":std::string(repo)};
    auto exact = [&](std::string_view platformName) {
        if (name == std::string(id) + "-" + std::string(platformName) + ".geode") return true;
        for (auto const& prefix : prefixes) {
            if (name==prefix+"-"+base+"-"+std::string(platformName)+".geode" ||
                name==prefix+"-"+tag+"-"+std::string(platformName)+".geode") return true;
        }
        return false;
    };
    if (platform=="win") {
        if (exact("win") || exact("windows") || exact("win64") || exact("windows64")) return 2;
    } else {
        if (exact(platform)) return 2;
        if (exact("android")) return 1; // may support one or both ABIs; verify archive.
    }
    // Always validate the exact native binary in generic archives.
    if (name == std::string(id) + ".geode") return 1;
    return 0;
}
inline std::string_view platformLabel(std::string_view platform) {
    if (platform == "win") return "Windows x64";
    if (platform == "android64") return "Android ARM64";
    if (platform == "android32") return "Android ARM32";
    return "Unsupported platform";
}
inline bool retryCompatibilityFailure(std::string_view error) {
    return error == "Package does not support this device" ||
        error == "Requires a different GD or Geode version";
}
inline bool approvedURL(std::string_view repo, std::string const& url) {
    return url.starts_with("https://github.com/LenZiP1904/" + std::string(repo) + "/releases/download/");
}
}
