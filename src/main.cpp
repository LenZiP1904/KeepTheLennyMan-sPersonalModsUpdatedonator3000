#include <Geode/modify/MenuLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include "Updater.hpp"

using namespace geode::prelude;

namespace {
class UpdatesPopup : public Popup {
    std::array<CCLabelBMFont*, 4> rows{};
    CCLabelBMFont* status = nullptr;
    CCLabelBMFont* label(std::string const& text, float x, float y, float scale) {
        auto* item = CCLabelBMFont::create(text.c_str(), "bigFont.fnt");
        item->setScale(scale); item->setPosition({x, y}); m_mainLayer->addChild(item);
        return item;
    }
    template<class Callback>
    void button(char const* title, float x, float y, Callback callback) {
        auto* sprite = ButtonSprite::create(title, "bigFont.fnt", "GJ_button_01.png", .5f);
        auto* item = CCMenuItemExt::createSpriteExtra(sprite, [callback](auto*) { callback(); });
        item->setPosition({x, y}); m_buttonMenu->addChild(item);
    }
    bool init() {
        if (!Popup::init(440, 329)) return false;
        setTitle("Personal Mod Updates");
        label(std::string(updater::platformLabel(updater::platform())) + " - Installed mods only. Restart GD after updates.", 220, 288, .25f);
        auto& controller = updater::Controller::get();
        for (size_t i = 0; i < rows.size(); ++i) {
            float y = 255 - static_cast<float>(i) * 44;
            label(controller.sources[i].name, 220, y, .38f);
            rows[i] = label("", 220, y - 16, .26f);
        }
        status = label("", 220, 88, .25f);
        button("Check", 76, 56, [] { updater::Controller::get().check(); });
        button("Update All", 220, 56, [] {
            if (updater::Controller::get().busy || updater::Controller::get().restartNeeded) return;
            createQuickPopup("Update mods?", "Download updates for enabled, installed mods? Originals will be backed up. Restart GD afterwards.", "Cancel", "Update",
                [](auto*, bool yes) { if (yes) updater::Controller::get().install(); });
        });
        button("Restart", 365, 56, [] {
            createQuickPopup("Restart GD?", "Save and restart Geometry Dash to load the updated packages?", "Cancel", "Restart",
                [](auto*, bool yes) { if (yes && !updater::Controller::get().busy) utils::game::restart(true); });
        });
        button("Restore Backups", 128, 23, [] {
            if (updater::Controller::get().busy) return;
            createQuickPopup("Restore backups?", "Restore the last backed-up versions of all your installed mods with updater backups? Restart afterwards.", "Cancel", "Restore",
                [](auto*, bool yes) { if (yes) updater::Controller::get().rollback(); });
        });
        button("OK", 334, 23, [this] { onClose(nullptr); });
        scheduleUpdate(); update(0); return true;
    }
    void update(float) override {
        auto& controller = updater::Controller::get();
        for (size_t i = 0; i < rows.size(); ++i) {
            auto const& s = controller.sources[i];
            auto text = (s.installed.empty() ? "" : s.installed + " - ") + s.status;
            if (text != rows[i]->getString()) {
                rows[i]->setString(text.c_str()); rows[i]->limitLabelWidth(402, .26f, .14f);
            }
        }
        if (controller.message != status->getString()) {
            status->setString(controller.message.c_str()); status->limitLabelWidth(402, .25f, .14f);
        }
    }
public:
    static UpdatesPopup* create() {
        auto* popup = new UpdatesPopup;
        if (popup->init()) { popup->autorelease(); return popup; }
        delete popup; return nullptr;
    }
};
}

class $modify(PersonalUpdaterMenu, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        auto* menu = typeinfo_cast<CCMenu*>(getChildByID("bottom-menu"));
        bool fallback = !menu;
        if (fallback) {
            menu = CCMenu::create(); menu->setID("personal-mod-updates-menu");
            menu->setPosition({0, 0}); addChild(menu, 50);
        }
        auto* sprite = ButtonSprite::create("Mod Updates", "bigFont.fnt", "GJ_button_01.png", .35f);
        auto* button = CCMenuItemExt::createSpriteExtra(sprite, [](auto*) {
            if (auto* popup = UpdatesPopup::create()) popup->show();
        });
        button->setID("personal-mod-updates-button");
        menu->addChild(button);
        if (fallback) {
            auto size = CCDirector::sharedDirector()->getWinSize();
            button->setPosition({size.width / 2, 24});
        } else menu->updateLayout();
        updater::Controller::get().startup(); return true;
    }
};

$on_mod(Loaded) { log::info("Personal Mod Updater loaded. Release checks start at the main menu."); }


