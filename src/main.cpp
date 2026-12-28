#include <Geode/modify/MenuLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>
#include <Geode/ui/General.hpp>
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
    CCMenuItemSpriteExtra* updateButton = nullptr;
    float width = 440.f, height = 282.f;

    CCLabelBMFont* label(std::string const& text, float x, float y, float scale, char const* font = "bigFont.fnt") {
        auto* item = CCLabelBMFont::create(text.c_str(), font);
        item->setScale(scale); item->setPosition({x,y});
        m_mainLayer->addChild(item, 2);
        return item;
    }
    void frame() {
        m_bgSprite->setVisible(false);
        auto* background = CCLayerColor::create({0,0,0,180},width,height);
        background->setPosition({0,0});
        m_mainLayer->addChild(background,-2);
        auto* border = CCNode::create();
        border->setContentSize({width,height});
        m_mainLayer->addChild(border,0);
        geode::addListBorders(border,{width/2,height/2},{width-12.f,height-12.f});
    }
    bool init() override {
        auto win = CCDirector::get()->getWinSize();
        width = std::min(440.f, win.width - 64.f);
        height = std::min(282.f, win.height - 32.f);
        if (!Popup::init(width,height)) return false;
        frame();
        setTitle("Personal Mod Updates", "bigFont.fnt", .59f, 29.f);
        auto* arrow = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
        if (arrow) {
            setCloseButtonSpr(arrow, 1.f);
            // Viewport coordinates, independent of the popup anchor layout.
            m_closeBtn->retain();
            m_closeBtn->removeFromParentAndCleanup(false);
            addChild(m_closeBtn,100);
            m_closeBtn->setPosition({25.f,win.height-25.f});
            m_closeBtn->release();
        }
        auto& controller = updater::Controller::get();
        float top = height-63, step = (height-135)/3.f;
        for (size_t i=0; i<rows.size(); ++i) {
            float y=top-static_cast<float>(i)*step;
            label(controller.sources[i].name,width/2,y,.36f);
            versions[i]=label("",width/2,y-15,.26f);
            rows[i]=label("",width/2,y-15,.26f);
        }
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
        auto* sprite=CircleButtonSprite::create(nullptr,CircleBaseColor::Green,CircleBaseSize::MediumAlt);
        if (!sprite) return true;
        auto base=sprite->getContentSize();
        auto* p=CCLabelBMFont::create("P","goldFont.fnt");
        auto* mu=CCLabelBMFont::create("MU","goldFont.fnt");
        p->setAnchorPoint({.5f,.5f}); mu->setAnchorPoint({.5f,.5f});
        p->limitLabelWidth(base.width*.43f,1.f,.1f);
        mu->limitLabelWidth(base.width*.68f,1.f,.1f);
        auto ph=p->getScaledContentSize().height, mh=mu->getScaledContentSize().height;
        auto gap=base.height*.015f;
        auto factor=std::min(1.f,base.height*.70f/(ph+mh+gap));
        p->setScale(p->getScale()*factor); mu->setScale(mu->getScale()*factor);
        ph*=factor; mh*=factor; gap*=factor;
        p->setPosition({base.width/2,base.height/2+(mh+gap)/2});
        mu->setPosition({base.width/2,base.height/2-(ph+gap)/2});
        sprite->addChild(p,1); sprite->addChild(mu,1);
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
            menu->updateLayout();
            // Reorder after all post-init hooks have appended their buttons.
            Loader::get()->queueInMainThread([menu = Ref(menu), button = Ref(button)] {
                if (button->getParent() != menu.data()) return;
                int last=0;
                for (auto* child : CCArrayExt<CCNode*>(menu->getChildren()))
                    if (child != button.data()) last=std::max(last,child->getZOrder());
                button->removeFromParentAndCleanup(false);
                menu->addChild(button.data(),last+1);
                menu->sortAllChildren();
                menu->updateLayout();
            });
        }
        updater::Controller::get().startup(); return true;
    }
};

$on_mod(Loaded) { log::info("Personal Mod Updater loaded."); }
