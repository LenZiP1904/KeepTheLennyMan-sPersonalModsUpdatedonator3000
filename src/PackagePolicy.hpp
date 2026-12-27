#pragma once
#include <string>
#include <string_view>

namespace updater {
inline int rankAsset(std::string_view repo, std::string_view id, std::string const& name,
    std::string const& tag, std::string const& platform) {
    auto suffix = "-" + tag + "-" + platform + ".geode";
    if (name == std::string(repo) + suffix) return 2;
    if (repo == "Group-Shifter" && name == "group-shifter" + suffix) return 2;
    if (repo == "Trigger-Glow" && name == "TriggerGlow" + suffix) return 2;
    if (name == std::string(id) + "-" + platform + ".geode") return 2;
    if (name == std::string(id) + ".geode") return 1;
    return 0;
}
inline bool approvedURL(std::string_view repo, std::string const& url) {
    return url.starts_with("https://github.com/LenZiP1904/" + std::string(repo) + "/releases/download/");
}
}
