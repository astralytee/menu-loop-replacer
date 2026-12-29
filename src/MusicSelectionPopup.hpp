#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/Scrollbar.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>

#include "MusicManager.hpp"

class MusicSelectionPopup : public geode::Popup {
public:
    static MusicSelectionPopup* create();
    void onClose(cocos2d::CCObject* sender) override;

protected:
    bool init(float width, float height);
    ~MusicSelectionPopup() override;

    void setupUI();
    void populateTrackList();
    void selectTrack(std::filesystem::path const& path);
    void updateMuteUI();

    // Callbacks
    void onApply(cocos2d::CCObject* sender);
    void onRestoreDefault(cocos2d::CCObject* sender);
    void onMuteMenu(cocos2d::CCObject* sender);
    void onOpenFolder(cocos2d::CCObject* sender);
    void onRescan(cocos2d::CCObject* sender);
    void onPreviewTrack(cocos2d::CCObject* sender);
    void onSelectTrackRow(cocos2d::CCObject* sender);

private:
    std::filesystem::path m_stagedPath;
    geode::ScrollLayer* m_scrollLayer = nullptr;
    cocos2d::CCLabelBMFont* m_folderLabel = nullptr;
    cocos2d::CCLabelBMFont* m_selectionStatusLabel = nullptr;
    CCMenuItemSpriteExtra* m_applyBtn = nullptr;
    CCMenuItemSpriteExtra* m_muteBtn = nullptr;
    CCMenuItemSpriteExtra* m_muteIconBtn = nullptr;
};
