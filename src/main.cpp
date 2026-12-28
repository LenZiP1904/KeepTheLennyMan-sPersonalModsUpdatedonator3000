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
    float width = 394.f, height = 280.f, frameScale = 1.f;

    CCLabelBMFont* label(std::string const& text, float x, float y, float scale, char const* font = "bigFont.fnt") {
        auto* item = CCLabelBMFont::create(text.c_str(), font);
        item->setScale(scale); item->setPosition({x,y});
        m_mainLayer->addChild(item, 2);
        return item;
    }
    void frame() {
        // Use the existing native green/cyan table frame at runtime.
        auto* top=CCSprite::createWithSpriteFrameName("GJ_table_top_001.png");
        auto* bottom=CCSprite::createWithSpriteFrameName("GJ_table_bottom_001.png");
        auto* left=CCSprite::createWithSpriteFrameName("GJ_table_side_001.png");
        auto* right=CCSprite::createWithSpriteFrameName("GJ_table_side_001.png");
        if (!top || !bottom || !left || !right) return;
        m_bgSprite->setVisible(false);
        auto* background=CCLayerColor::create({0,0,0,155},width-24.f*frameScale,height-44.f*frameScale);
        background->setPosition({12.f*frameScale,22.f*frameScale});
        m_mainLayer->addChild(background,-2);
        // The rails are designed to extend vertically. The decorative bars
        // retain their native aspect ratios, including their cyan end caps.
        auto rail=[this](CCSprite* spr,float x) {
            spr->setScaleX(frameScale);
            spr->setScaleY((height-34.f*frameScale)/spr->getContentSize().height);
            spr->setPosition({x,height/2}); m_mainLayer->addChild(spr,0);
        };
        right->setFlipX(true);
        rail(left,13.f*frameScale);
        rail(right,width-13.f*frameScale);
        top->setScale(frameScale);
        bottom->setScale(frameScale);
        top->setPosition({width/2,height-19.f*frameScale});
        bottom->setPosition({width/2,18.f*frameScale});
        m_mainLayer->addChild(top,1);
        m_mainLayer->addChild(bottom,1);
        for (float x : {width*.10f,width*.90f}) {
            if (auto* chain=CCSprite::createWithSpriteFrameName("chain_01_001.png")) {
                chain->setAnchorPoint({.5f,0.f});
                chain->setScale(.36f*frameScale);
                chain->setPosition({x,height-3.f*frameScale});
                m_mainLayer->addChild(chain,0);
            }
        }
    }
    bool init() override {
        auto win = CCDirector::get()->getWinSize();
        frameScale=std::min({1.f,(win.width-48.f)/394.f,(win.height-32.f)/280.f});
        width=394.f*frameScale;
        height=280.f*frameScale;
        if (!Popup::init(width,height)) return false;
        frame();
        setTitle("Personal Mod Updates", "bigFont.fnt", .56f*frameScale, 19.f*frameScale);
        auto* arrow = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
        if (arrow) {
            m_closeBtn->setVisible(false);
            auto* backMenu=CCMenu::create();
            backMenu->setAnchorPoint({0,0});
            backMenu->setPosition({0,0});
            auto* back=CCMenuItemExt::createSpriteExtra(arrow,[this](auto*) { onClose(nullptr); });
            back->setPosition({(width-win.width)/2+25.f,(height+win.height)/2-25.f});
            backMenu->addChild(back);
            m_mainLayer->addChild(backMenu,101);
        }
        auto& controller = updater::Controller::get();
        float top = height-55.f*frameScale, step = (height-151.f*frameScale)/3.f;
        for (size_t i=0; i<rows.size(); ++i) {
            float y=top-static_cast<float>(i)*step;
            label(controller.sources[i].name,width/2,y,.36f*frameScale);
            versions[i]=label("",width/2,y-15.f*frameScale,.26f*frameScale);
            rows[i]=label("",width/2,y-15.f*frameScale,.26f*frameScale);
        }
        auto* sprite=ButtonSprite::create("Update All", "goldFont.fnt", "GJ_button_01.png", .65f);
        updateButton=CCMenuItemExt::createSpriteExtra(sprite, [](auto*) {
            auto& c=updater::Controller::get();
            if (c.busy || c.restartNeeded || !c.hasUpdates()) return;
            c.install([] { promptRestart(); });
        });
        updateButton->setScale(frameScale);
        updateButton->setPosition({width/2,54.f*frameScale});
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
                version->setScale(.26f*frameScale); result->setScale(.26f*frameScale);
                auto combined=version->getScaledContentSize().width+result->getScaledContentSize().width;
                if (combined>width-28.f) {
                    auto scale=.26f*frameScale*(width-28.f)/combined;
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
        // Use glyph bounds rather than the font's padded line height, so the
        // visible lettering is centred and MU sits just below P.
        auto centreGlyphs=[](CCLabelBMFont* text) {
            auto size=text->getContentSize();
            float minX=size.width,minY=size.height,maxX=0.f,maxY=0.f;
            for (auto* child : CCArrayExt<CCNode*>(text->getChildren())) {
                if (!child->isVisible()) continue;
                auto b=child->boundingBox();
                minX=std::min(minX,b.getMinX()); minY=std::min(minY,b.getMinY());
                maxX=std::max(maxX,b.getMaxX()); maxY=std::max(maxY,b.getMaxY());
            }
            if (maxX<=minX || maxY<=minY || size.width<=0 || size.height<=0) return size;
            text->setAnchorPoint({(minX+maxX)/(2*size.width),(minY+maxY)/(2*size.height)});
            return CCSize{maxX-minX,maxY-minY};
        };
        auto ps=centreGlyphs(p), ms=centreGlyphs(mu);
        auto gap=base.height*.025f;
        auto factor=std::min({1.f,base.width*.60f/std::max(ps.width,ms.width),
                             (base.height*.60f-gap)/(ps.height+ms.height)});
        p->setScale(factor); mu->setScale(factor);
        auto ph=ps.height*factor, mh=ms.height*factor;
        auto opticalCentre=base.width*.525f;
        p->setPosition({opticalCentre,base.height/2+(mh+gap)/2});
        mu->setPosition({opticalCentre,base.height/2-(ph+gap)/2});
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
