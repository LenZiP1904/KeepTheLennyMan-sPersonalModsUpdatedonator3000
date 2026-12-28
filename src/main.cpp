#include <Geode/modify/MenuLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>
#include "Updater.hpp"

using namespace geode::prelude;

namespace {
constexpr ccColor3B white{255,255,255};
constexpr ccColor3B green{105,255,82};
constexpr ccColor3B red{255,90,90};

void promptRestart() {
    createQuickPopup("Updates installed", "Restart Geometry Dash now to load the updated mods?", "Later", "Restart",
        [](auto*, bool yes) { if (yes && !updater::Controller::get().busy) utils::game::restart(true); });
}

class UpdatesPopup : public Popup {
    std::array<CCLabelBMFont*, 4> rows{};
    std::array<CCLabelBMFont*, 4> versions{};
    CCLabelBMFont* status = nullptr;
    CCMenuItemSpriteExtra* updateButton = nullptr;
    float width = 440.f, height = 282.f;

    CCLabelBMFont* label(std::string const& text, float x, float y, float scale, char const* font = "bigFont.fnt") {
        auto* item = CCLabelBMFont::create(text.c_str(), font);
        item->setScale(scale); item->setPosition({x,y});
        m_mainLayer->addChild(item, 2);
        return item;
    }
    void block(float x, float y, float w, float h, ccColor4B color, int z=0) {
        auto* layer = CCLayerColor::create(color,w,h);
        layer->setPosition({x,y}); m_mainLayer->addChild(layer,z);
    }
    void frame() {
        m_bgSprite->setVisible(false);
        block(0,0,width,height,{12,24,16,213},-2);
        block(0,0,width,2,{239,255,239,255});
        block(0,height-2,width,2,{239,255,239,255});
        block(0,0,2,height,{239,255,239,255});
        block(width-2,0,2,height,{239,255,239,255});
        block(3,3,6,height-6,{120,209,38,255});
        block(width-9,3,6,height-6,{120,209,38,255});
        block(3,height-31,width-6,28,{84,165,31,255});
        block(3,height-25,width-6,22,{139,221,50,255});
        block(3,3,width-6,8,{111,198,39,255});
        block(3,height-31,22,28,{31,187,205,255},1);
        block(width-25,height-31,22,28,{31,187,205,255},1);
        block(width/2-18,3,36,8,{31,187,205,255},1);
    }
    bool init() override {
        auto win = CCDirector::get()->getWinSize();
        width = std::min(440.f, win.width - 64.f);
        height = std::min(282.f, win.height - 32.f);
        if (!Popup::init(width,height)) return false;
        frame();
        setTitle("Personal Mod Updates", "bigFont.fnt", .59f, 17.f);
        auto* arrow = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
        if (arrow) {
            setCloseButtonSpr(arrow, 1.f);
            // Popup coordinates are centered relative to the full GD viewport.
            m_closeBtn->setPosition({(width-win.width)/2.f+25.f,
                (height+win.height)/2.f-25.f});
        }
        auto* platform = label(std::string(updater::platformLabel(updater::platform())) + " - Installed mods only", width/2, height-45,.25f);
        platform->limitLabelWidth(width-32,.25f,.14f);
        auto& controller = updater::Controller::get();
        float top = height-70, step = (height-130)/4.f;
        for (size_t i=0; i<rows.size(); ++i) {
            float y=top-static_cast<float>(i)*step;
            label(controller.sources[i].name,width/2,y,.36f);
            versions[i]=label("",width/2,y-15,.26f);
            rows[i]=label("",width/2,y-15,.26f);
        }
        status=label("",width/2,48,.24f);
        auto* sprite=ButtonSprite::create("Update All", "goldFont.fnt", "GJ_button_01.png", .65f);
        updateButton=CCMenuItemExt::createSpriteExtra(sprite, [](auto*) {
            auto& c=updater::Controller::get();
            if (c.busy || c.restartNeeded || !c.hasUpdates()) return;
            c.install([] { promptRestart(); });
        });
        updateButton->setPosition({width/2,25});
        m_buttonMenu->addChild(updateButton);
        controller.check();
        scheduleUpdate(); update(0);
        return true;
    }
    void update(float) override {
        auto& c=updater::Controller::get();
        for (size_t i=0; i<rows.size(); ++i) {
            auto const& s=c.sources[i];
            auto installed=s.installed.empty() ? "" : s.installed + (s.status.empty() ? "" : " - ");
            auto* version=versions[i];
            auto* result=rows[i];
            if (installed != version->getString() || s.status != result->getString()) {
                version->setString(installed.c_str()); result->setString(s.status.c_str());
                version->setScale(.26f); result->setScale(.26f);
                auto combined=version->getScaledContentSize().width+result->getScaledContentSize().width;
                if (combined>width-28.f) {
                    auto scale=.26f*(width-28.f)/combined;
                    version->setScale(scale); result->setScale(scale);
                }
                auto a=version->getScaledContentSize().width,b=result->getScaledContentSize().width;
                version->setPositionX(width/2-b/2); result->setPositionX(width/2+a/2);
            }
            version->setColor(s.installedCompatible ? white : red);
            bool available=s.status.rfind("Available:",0)==0;
            bool incompatible=s.status.find("compatible package")!=std::string::npos ||
                s.status.find("incompatible")!=std::string::npos || s.status.find("different GD")!=std::string::npos ||
                s.status.find("does not support")!=std::string::npos;
            result->setColor(available ? green : incompatible || !s.installedCompatible ? red : white);
        }
        if (c.message != status->getString()) {
            status->setString(c.message.c_str()); status->limitLabelWidth(width-24,.24f,.13f);
        }
        bool enabled=!c.busy && !c.restartNeeded && c.hasUpdates();
        updateButton->setEnabled(enabled);
        updateButton->setOpacity(enabled ? 255 : 120);
    }
public:
    static UpdatesPopup* create() {
        auto* popup=new UpdatesPopup;
        if (popup->init()) { popup->autorelease(); return popup; }
        delete popup; return nullptr;
    }
};
}

class $modify(PersonalUpdaterMenu, MenuLayer) {
    static void onModify(auto& self) {
        (void)self.setHookPriorityAfterPost("MenuLayer::init", "absolllute.megahack");
    }
    bool init() override {
        if (!MenuLayer::init()) return false;
        auto* menu=typeinfo_cast<CCMenu*>(getChildByID("bottom-menu"));
        bool fallback=!menu;
        if (fallback) {
            menu=CCMenu::create(); menu->setID("personal-mod-updates-menu");
            menu->setPosition({0,0}); addChild(menu,50);
        }
        auto* monogram=CCNode::create();
        monogram->setContentSize({42,41});
        auto* p=CCLabelBMFont::create("P","goldFont.fnt");
        auto* mu=CCLabelBMFont::create("MU","goldFont.fnt");
        p->limitLabelWidth(29,.65f,.2f); mu->limitLabelWidth(40,.65f,.2f);
        p->setPosition({21,30}); mu->setPosition({21,11});
        monogram->addChild(p); monogram->addChild(mu);
        auto* sprite=CircleButtonSprite::create(monogram,CircleBaseColor::Green,CircleBaseSize::MediumAlt);
        auto* button=CCMenuItemExt::createSpriteExtra(sprite, [](auto*) {
            if (auto* popup=UpdatesPopup::create()) {
                popup->show();
                if (updater::Controller::get().restartNeeded && !updater::Controller::get().busy) promptRestart();
            }
        });
        button->setID("personal-mod-updates-button");
        menu->addChild(button);
        if (fallback) {
            auto win=CCDirector::get()->getWinSize();
            button->setPosition({win.width/2,24});
        } else {
            // Mega Hack is the rightmost existing button. Appending after its hook
            // keeps normal bottom-menu layout and spacing.
            menu->updateLayout();
        }
        updater::Controller::get().startup(); return true;
    }
};

$on_mod(Loaded) { log::info("Personal Mod Updater loaded."); }
