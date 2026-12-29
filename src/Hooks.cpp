#include "MusicManager.hpp"
#include "MusicSelectionPopup.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>

using namespace geode::prelude;

// Hook GameManager to supply our custom menu soundtrack and handle menu loop muting
class $modify(MenuMusicGameManager, GameManager) {
    std::string getMenuMusicFile() {
        auto& mm = MusicManager::get();
        if (mm.isEnabled()) {
            auto customPath = mm.getActiveTrackUtf8();
            if (!customPath.empty()) {
                return customPath;
            }
        }
        return GameManager::getMenuMusicFile();
    }

    void playMenuMusic() {
        if (MusicManager::get().isMenuMuted()) {
            auto fmod = FMODAudioEngine::sharedEngine();
            if (fmod) {
                fmod->stopAllMusic(true);
            }
            return;
        }

        GameManager::playMenuMusic();
    }

    void fadeInMenuMusic() {
        if (MusicManager::get().isMenuMuted()) {
            auto fmod = FMODAudioEngine::sharedEngine();
            if (fmod) {
                fmod->stopAllMusic(true);
            }
            return;
        }

        GameManager::fadeInMenuMusic();
    }
};

// Hook MenuLayer to add the music switcher button in the upper-left
class $modify(MenuMusicMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        if (this->getChildByID("menu-music-switcher-menu"_spr)) {
            return true;
        }

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        auto spr = CircleButtonSprite::createWithSpriteFrameName(
            "GJ_musicIcon_001.png",
            1.0f,
            CircleBaseColor::Green,
            CircleBaseSize::Small
        );
        auto btn = CCMenuItemSpriteExtra::create(
            spr,
            this,
            menu_selector(MenuMusicMenuLayer::onMenuMusicButton)
        );
        btn->setID("menu-music-switcher-btn"_spr);

        auto menu = CCMenu::create();
        menu->setID("menu-music-switcher-menu"_spr);
        menu->addChild(btn);

        CCPoint btnPos = ccp(24.0f, winSize.height - 64.0f);
        if (auto closeMenu = this->getChildByID("close-menu")) {
            CCNode* closeBtn = closeMenu->getChildByID("close-button");
            if (!closeBtn && closeMenu->getChildrenCount() > 0) {
                closeBtn = static_cast<CCNode*>(closeMenu->getChildren()->objectAtIndex(0));
            }
            if (closeBtn) {
                auto worldPos = closeMenu->convertToWorldSpace(closeBtn->getPosition());
                btnPos = ccp(worldPos.x, worldPos.y - 42.0f);
            }
        }

        menu->setPosition(btnPos);
        this->addChild(menu, 100);

        return true;
    }

    void onMenuMusicButton(CCObject*) {
        MusicSelectionPopup::create()->show();
    }
};

// Hook LevelInfoLayer to add the music switcher button in the upper-left below the back button
class $modify(MenuMusicLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;

        if (this->getChildByID("menu-music-switcher-menu"_spr)) {
            return true;
        }

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        auto spr = CircleButtonSprite::createWithSpriteFrameName(
            "GJ_musicIcon_001.png",
            1.0f,
            CircleBaseColor::Green,
            CircleBaseSize::Small
        );
        auto btn = CCMenuItemSpriteExtra::create(
            spr,
            this,
            menu_selector(MenuMusicLevelInfoLayer::onMenuMusicButton)
        );
        btn->setID("menu-music-switcher-btn"_spr);

        auto menu = CCMenu::create();
        menu->setID("menu-music-switcher-menu"_spr);
        menu->addChild(btn);

        CCPoint btnPos = ccp(24.0f, winSize.height - 68.0f);
        if (auto backMenu = this->getChildByID("back-menu")) {
            if (auto backBtn = backMenu->getChildByID("back-button")) {
                auto worldPos = backMenu->convertToWorldSpace(backBtn->getPosition());
                btnPos = ccp(worldPos.x, worldPos.y - 45.0f);
            } else {
                auto worldPos = backMenu->convertToWorldSpace(CCPointZero);
                btnPos = ccp(worldPos.x, worldPos.y - 45.0f);
            }
        } else {
            for (auto child : CCArrayExt<CCNode*>(this->getChildren())) {
                if (auto m = typeinfo_cast<CCMenu*>(child)) {
                    for (auto item : CCArrayExt<CCNode*>(m->getChildren())) {
                        auto world = m->convertToWorldSpace(item->getPosition());
                        if (world.x < 60.0f && world.y > winSize.height - 60.0f) {
                            btnPos = ccp(world.x, world.y - 45.0f);
                            break;
                        }
                    }
                }
            }
        }

        menu->setPosition(btnPos);
        this->addChild(menu, 100);

        return true;
    }

    void onMenuMusicButton(CCObject*) {
        MusicSelectionPopup::create()->show();
    }
};
