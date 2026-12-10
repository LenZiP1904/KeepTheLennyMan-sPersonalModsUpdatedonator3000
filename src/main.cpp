#include <Geode/Geode.hpp>

using namespace geode::prelude;

$on_mod(Loaded) {
    auto* loader = Loader::get();
    log::info("Personal Mod Updater scaffold loaded (Geode {}, GD {}).",
        loader->getVersion().toVString(), loader->getGameVersion());
}
