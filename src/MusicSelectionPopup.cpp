#include "MusicSelectionPopup.hpp"
#include <Geode/utils/file.hpp>
#include <asp/fs/std.hpp>

using namespace geode::prelude;

MusicSelectionPopup* MusicSelectionPopup::create() {
    auto ret = new MusicSelectionPopup();
    if (ret && ret->init(420.f, 290.f)) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

MusicSelectionPopup::~MusicSelectionPopup() {
    MusicManager::get().stopPreview();
}

void MusicSelectionPopup::onClose(cocos2d::CCObject* sender) {
    MusicManager::get().stopPreview();
    Popup::onClose(sender);
}

bool MusicSelectionPopup::init(float width, float height) {
    if (!Popup::init(width, height)) {
        return false;
    }

    // Default staged track to currently active track if any
    auto activePath = MusicManager::get().getActiveTrackPath();
    if (!activePath.empty()) {
        m_stagedPath = activePath;
    }

    setTitle("Menu Music Switcher", "goldFont.fnt", 0.75f, 20.f);

    setupUI();
    populateTrackList();

    return true;
}

void MusicSelectionPopup::setupUI() {
    auto dir = MusicManager::get().getEffectiveMusicDirectory();
    std::string dirStr = dir.string();

    // Directory Info Bar (below title)
    float const topBarY = m_size.height - 46.f;

    std::string shortPath = dirStr;
    if (shortPath.length() > 34) {
        shortPath = "..." + shortPath.substr(shortPath.length() - 31);
    }

    m_folderLabel = CCLabelBMFont::create(fmt::format("Folder: {}", shortPath).c_str(), "chatFont.fnt");
    m_folderLabel->setScale(0.65f);
    m_folderLabel->setAnchorPoint({ 0.f, 0.5f });
    m_folderLabel->setPosition({ 26.f, topBarY });
    m_folderLabel->setColor({ 200, 200, 200 });
    m_folderLabel->limitLabelWidth(245.f, 0.65f, 0.35f);
    m_mainLayer->addChild(m_folderLabel);

    // Top action buttons: Mute icon, Rescan & Folder buttons next to path
    auto topMenu = CCMenu::create();
    topMenu->setPosition({ m_size.width - 55.f, topBarY });

    bool const isMuted = MusicManager::get().isMenuMuted();

    auto muteIconSpr = CCSprite::createWithSpriteFrameName(
        isMuted ? "GJ_audioOffBtn_001.png" : "GJ_audioOnBtn_001.png"
    );
    cocos::limitNodeSize(muteIconSpr, { 26.f, 26.f }, 1.f, 0.1f);
    m_muteIconBtn = CCMenuItemSpriteExtra::create(
        muteIconSpr,
        this,
        menu_selector(MusicSelectionPopup::onMuteMenu)
    );
    m_muteIconBtn->setPosition({ -54.f, 0.f });
    topMenu->addChild(m_muteIconBtn);

    auto rescanSpr = CCSprite::createWithSpriteFrameName("GJ_updateBtn_001.png");
    cocos::limitNodeSize(rescanSpr, { 26.f, 26.f }, 1.f, 0.1f);
    auto rescanBtn = CCMenuItemSpriteExtra::create(
        rescanSpr,
        this,
        menu_selector(MusicSelectionPopup::onRescan)
    );
    rescanBtn->setPosition({ -20.f, 0.f });
    topMenu->addChild(rescanBtn);

    auto folderSpr = CircleButtonSprite::createWithSpriteFrameName(
        "gj_folderBtn_001.png",
        0.65f,
        CircleBaseColor::Blue,
        CircleBaseSize::Tiny
    );
    cocos::limitNodeSize(folderSpr, { 26.f, 26.f }, 1.f, 0.1f);
    auto folderBtn = CCMenuItemSpriteExtra::create(
        folderSpr,
        this,
        menu_selector(MusicSelectionPopup::onOpenFolder)
    );
    folderBtn->setPosition({ 14.f, 0.f });
    topMenu->addChild(folderBtn);

    m_mainLayer->addChild(topMenu);

    // Center List Box
    float const boxWidth = 370.f;
    float const boxHeight = 145.f;
    float const boxY = 142.f;

    auto listBg = NineSlice::create("square02b_001.png");
    listBg->setContentSize({ boxWidth, boxHeight });
    listBg->setPosition({ m_size.width / 2.f, boxY });
    listBg->setColor({ 0, 0, 0 });
    listBg->setOpacity(90);
    m_mainLayer->addChild(listBg);

    float const scrollWidth = 344.f;
    float const scrollHeight = 135.f;
    m_scrollLayer = ScrollLayer::create({ scrollWidth, scrollHeight });
    m_scrollLayer->setPosition({ m_size.width / 2.f - 6.f, boxY });
    m_mainLayer->addChild(m_scrollLayer);

    auto scrollbar = Scrollbar::create(m_scrollLayer);
    scrollbar->setPosition({ m_scrollLayer->getPositionX() + scrollWidth / 2.f + 9.f, boxY });
    m_mainLayer->addChild(scrollbar);

    // Status / Staged track text
    m_selectionStatusLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_selectionStatusLabel->setScale(0.7f);
    m_selectionStatusLabel->setPosition({ m_size.width / 2.f, 58.f });
    m_mainLayer->addChild(m_selectionStatusLabel);

    // Bottom Action Buttons: Apply, Restore Default, Mute Menu
    auto bottomMenu = CCMenu::create();
    bottomMenu->setPosition({ m_size.width / 2.f, 30.f });
    bottomMenu->setLayout(RowLayout::create()->setGap(8.f)->setAutoScale(false));

    auto applySpr = ButtonSprite::create("Apply", "goldFont.fnt", "GJ_button_01.png", 0.75f);
    m_applyBtn = CCMenuItemSpriteExtra::create(
        applySpr,
        this,
        menu_selector(MusicSelectionPopup::onApply)
    );
    bottomMenu->addChild(m_applyBtn);

    auto defaultSpr = ButtonSprite::create("Restore Default", "goldFont.fnt", "GJ_button_05.png", 0.75f);
    auto defaultBtn = CCMenuItemSpriteExtra::create(
        defaultSpr,
        this,
        menu_selector(MusicSelectionPopup::onRestoreDefault)
    );
    bottomMenu->addChild(defaultBtn);

    auto muteSpr = ButtonSprite::create(
        isMuted ? "Unmute Menu" : "Mute Menu",
        "goldFont.fnt",
        isMuted ? "GJ_button_02.png" : "GJ_button_06.png",
        0.75f
    );
    m_muteBtn = CCMenuItemSpriteExtra::create(
        muteSpr,
        this,
        menu_selector(MusicSelectionPopup::onMuteMenu)
    );
    bottomMenu->addChild(m_muteBtn);

    bottomMenu->updateLayout();
    m_mainLayer->addChild(bottomMenu);
}

void MusicSelectionPopup::populateTrackList() {
    auto contentLayer = m_scrollLayer->m_contentLayer;
    contentLayer->removeAllChildrenWithCleanup(true);

    auto const& tracks = MusicManager::get().getTracks();

    if (tracks.empty()) {
        auto noTracksLabel = CCLabelBMFont::create("No audio files found (.mp3, .ogg, .wav)", "bigFont.fnt");
        noTracksLabel->setScale(0.45f);
        noTracksLabel->setColor({ 255, 120, 120 });
        noTracksLabel->setPosition({ 344.f / 2.f, 135.f / 2.f + 10.f });
        contentLayer->addChild(noTracksLabel);

        auto hintLabel = CCLabelBMFont::create("Click 'Open Folder' to add audio files", "chatFont.fnt");
        hintLabel->setScale(0.7f);
        hintLabel->setColor({ 180, 180, 180 });
        hintLabel->setPosition({ 344.f / 2.f, 135.f / 2.f - 15.f });
        contentLayer->addChild(hintLabel);

        if (MusicManager::get().isMenuMuted()) {
            m_selectionStatusLabel->setString("No custom tracks available [MENU MUTED]");
            m_selectionStatusLabel->setColor({ 255, 130, 130 });
        } else {
            m_selectionStatusLabel->setString("No custom tracks available");
            m_selectionStatusLabel->setColor({ 180, 180, 180 });
        }
        m_selectionStatusLabel->limitLabelWidth(m_size.width - 40.f, 0.7f, 0.35f);
        return;
    }

    float const itemWidth = 344.f;
    float const itemHeight = 28.f;
    float const gap = 3.f;
    float totalHeight = tracks.size() * (itemHeight + gap);
    if (totalHeight < 135.f) {
        totalHeight = 135.f;
    }

    contentLayer->setContentSize({ itemWidth, totalHeight });

    // Build row items from top to bottom
    float currentY = totalHeight - (itemHeight / 2.f);

    for (size_t i = 0; i < tracks.size(); ++i) {
        auto const& track = tracks[i];
        bool isActive = MusicManager::get().isTrackActive(track.path);
        bool isStaged = (!m_stagedPath.empty() && m_stagedPath == track.path);
        bool isPreviewing = (MusicManager::get().isPreviewing() && MusicManager::get().getPreviewTrackPath() == track.path);

        // Row node
        auto rowMenu = CCMenu::create();
        rowMenu->setContentSize({ itemWidth, itemHeight });
        rowMenu->setPosition({ itemWidth / 2.f, currentY });

        // Cell background sprite
        auto cellBg = NineSlice::create("square02b_small.png");
        cellBg->setContentSize({ itemWidth, itemHeight });

        if (isStaged) {
            cellBg->setColor({ 190, 150, 40 });
            cellBg->setOpacity(115);
        } else if (isActive) {
            cellBg->setColor({ 40, 140, 60 });
            cellBg->setOpacity(115);
        } else {
            cellBg->setColor({ 0, 0, 0 });
            cellBg->setOpacity(80);
        }

        auto rowBtn = CCMenuItemSpriteExtra::create(
            cellBg,
            this,
            menu_selector(MusicSelectionPopup::onSelectTrackRow)
        );
        rowBtn->setTag(static_cast<int>(i));
        rowBtn->setPosition({ 0.f, 0.f });
        rowMenu->addChild(rowBtn);

        // Row contents placed over the button
        // Status indicator (left)
        CCSprite* statusSpr = nullptr;
        if (isActive) {
            statusSpr = CCSprite::createWithSpriteFrameName("GJ_completesIcon_001.png");
            statusSpr->setScale(0.55f);
        } else {
            statusSpr = CCSprite::createWithSpriteFrameName("GJ_musicIcon_001.png");
            statusSpr->setScale(0.45f);
            statusSpr->setOpacity(160);
        }
        statusSpr->setPosition({ -itemWidth / 2.f + 18.f, 0.f });
        rowMenu->addChild(statusSpr, 2);

        // Track Name Label
        auto nameLabel = CCLabelBMFont::create(track.displayName.c_str(), "bigFont.fnt");
        nameLabel->setScale(0.35f);
        nameLabel->setAnchorPoint({ 0.f, 0.5f });
        nameLabel->setPosition({ -itemWidth / 2.f + 36.f, 0.f });

        // Keep label from overlapping preview button
        float maxLabelWidth = itemWidth - 82.f;
        if (nameLabel->getContentSize().width * 0.35f > maxLabelWidth) {
            nameLabel->setScale(maxLabelWidth / nameLabel->getContentSize().width);
        }

        if (isActive) {
            nameLabel->setColor({ 120, 255, 120 });
        } else if (isStaged) {
            nameLabel->setColor({ 255, 240, 140 });
        } else {
            nameLabel->setColor({ 255, 255, 255 });
        }
        rowMenu->addChild(nameLabel, 2);

        // Preview / Stop button (right)
        CCSprite* previewSpr = nullptr;
        if (isPreviewing) {
            previewSpr = CCSprite::createWithSpriteFrameName("GJ_stopMusicBtn_001.png");
        } else {
            previewSpr = CCSprite::createWithSpriteFrameName("GJ_playMusicBtn_001.png");
        }
        previewSpr->setScale(0.55f);

        auto previewBtn = CCMenuItemSpriteExtra::create(
            previewSpr,
            this,
            menu_selector(MusicSelectionPopup::onPreviewTrack)
        );
        previewBtn->setTag(static_cast<int>(i));
        previewBtn->setPosition({ itemWidth / 2.f - 20.f, 0.f });
        rowMenu->addChild(previewBtn, 2);

        contentLayer->addChild(rowMenu);
        currentY -= (itemHeight + gap);
    }

    // Update status text
    bool const isMuted = MusicManager::get().isMenuMuted();
    if (isMuted) {
        if (MusicManager::get().isEnabled() && !MusicManager::get().getActiveTrackFilename().empty()) {
            m_selectionStatusLabel->setString(
                fmt::format("Active: {} [MENU MUTED]", MusicManager::get().getActiveTrackFilename()).c_str()
            );
        } else {
            m_selectionStatusLabel->setString("Default soundtrack active [MENU MUTED]");
        }
        m_selectionStatusLabel->setColor({ 255, 130, 130 });
    } else if (MusicManager::get().isEnabled() && !MusicManager::get().getActiveTrackFilename().empty()) {
        m_selectionStatusLabel->setString(
            fmt::format("Active: {}", MusicManager::get().getActiveTrackFilename()).c_str()
        );
        m_selectionStatusLabel->setColor({ 120, 240, 120 });
    } else {
        m_selectionStatusLabel->setString("Default soundtrack active (menuLoop.mp3)");
        m_selectionStatusLabel->setColor({ 200, 200, 200 });
    }
    m_selectionStatusLabel->limitLabelWidth(m_size.width - 40.f, 0.7f, 0.35f);

    m_scrollLayer->scrollToTop();
}

void MusicSelectionPopup::selectTrack(std::filesystem::path const& path) {
    m_stagedPath = path;
    populateTrackList();

    std::string name = path.filename().string();
    if (MusicManager::get().isMenuMuted()) {
        m_selectionStatusLabel->setString(fmt::format("Selected: {} (Menu is Muted)", name).c_str());
        m_selectionStatusLabel->setColor({ 255, 180, 100 });
    } else if (MusicManager::get().isTrackActive(path)) {
        m_selectionStatusLabel->setString(fmt::format("Active: {}", name).c_str());
        m_selectionStatusLabel->setColor({ 120, 240, 120 });
    } else {
        m_selectionStatusLabel->setString(fmt::format("Selected: {} (Click Apply)", name).c_str());
        m_selectionStatusLabel->setColor({ 255, 230, 100 });
    }
    m_selectionStatusLabel->limitLabelWidth(m_size.width - 40.f, 0.7f, 0.35f);
}

void MusicSelectionPopup::updateMuteUI() {
    bool const muted = MusicManager::get().isMenuMuted();
    if (m_muteBtn) {
        auto spr = ButtonSprite::create(
            muted ? "Unmute Menu" : "Mute Menu",
            "goldFont.fnt",
            muted ? "GJ_button_02.png" : "GJ_button_06.png",
            0.75f
        );
        m_muteBtn->setSprite(spr);
        if (auto parentMenu = typeinfo_cast<CCMenu*>(m_muteBtn->getParent())) {
            parentMenu->updateLayout();
        }
    }
    if (m_muteIconBtn) {
        auto spr = CCSprite::createWithSpriteFrameName(
            muted ? "GJ_audioOffBtn_001.png" : "GJ_audioOnBtn_001.png"
        );
        cocos::limitNodeSize(spr, { 26.f, 26.f }, 1.f, 0.1f);
        m_muteIconBtn->setSprite(spr);
    }
}

void MusicSelectionPopup::onMuteMenu(cocos2d::CCObject* sender) {
    bool const newMuted = !MusicManager::get().isMenuMuted();
    MusicManager::get().setMenuMuted(newMuted);

    if (newMuted) {
        Notification::create("Menu loop muted", NotificationIcon::Info, 1.5f)->show();
    } else {
        Notification::create("Menu loop unmuted", NotificationIcon::Success, 1.5f)->show();
    }

    updateMuteUI();
    populateTrackList();
}

void MusicSelectionPopup::onSelectTrackRow(cocos2d::CCObject* sender) {
    auto node = static_cast<CCNode*>(sender);
    size_t idx = static_cast<size_t>(node->getTag());
    auto const& tracks = MusicManager::get().getTracks();
    if (idx < tracks.size()) {
        selectTrack(tracks[idx].path);
    }
}

void MusicSelectionPopup::onPreviewTrack(cocos2d::CCObject* sender) {
    auto node = static_cast<CCNode*>(sender);
    size_t idx = static_cast<size_t>(node->getTag());
    auto const& tracks = MusicManager::get().getTracks();
    if (idx < tracks.size()) {
        MusicManager::get().previewTrack(tracks[idx].path);
        populateTrackList();
    }
}

void MusicSelectionPopup::onApply(cocos2d::CCObject* sender) {
    if (m_stagedPath.empty()) {
        FLAlertLayer::create("Notice", "Please select a track from the list first.", "OK")->show();
        return;
    }

    std::string err;
    if (!MusicManager::get().applyTrack(m_stagedPath, err)) {
        FLAlertLayer::create("Audio Error", fmt::format("Could not apply audio file:\n{}", err), "OK")->show();
        return;
    }

    if (MusicManager::get().isMenuMuted()) {
        Notification::create("Custom menu music applied! (Menu is muted)", NotificationIcon::Info, 2.0f)->show();
    } else {
        Notification::create("Custom menu music applied!", NotificationIcon::Success, 2.0f)->show();
    }

    populateTrackList();
}

void MusicSelectionPopup::onRestoreDefault(cocos2d::CCObject* sender) {
    MusicManager::get().restoreDefault();
    m_stagedPath.clear();
    if (MusicManager::get().isMenuMuted()) {
        Notification::create("Restored original menu soundtrack! (Menu is muted)", NotificationIcon::Info, 2.0f)->show();
    } else {
        Notification::create("Restored original menu soundtrack!", NotificationIcon::Info, 2.0f)->show();
    }
    populateTrackList();
}

void MusicSelectionPopup::onOpenFolder(cocos2d::CCObject* sender) {
    auto dir = MusicManager::get().getEffectiveMusicDirectory();
    geode::utils::file::openFolder(asp::fs::Path::fromStdPath(dir));
}

void MusicSelectionPopup::onRescan(cocos2d::CCObject* sender) {
    MusicManager::get().rescanTracks();
    populateTrackList();
    Notification::create("Rescanned music directory", NotificationIcon::Info, 1.5f)->show();
}
