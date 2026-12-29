#include "MusicManager.hpp"
#include <Geode/Geode.hpp>

using namespace geode::prelude;

$on_mod(Loaded) {
    MusicManager::get().init();

    // Listen for settings changes with explicit types
    listenForSettingChanges<asp::fs::Path>("music-folder", [](asp::fs::Path const& newPath) {
        MusicManager::get().rescanTracks();
    });

    listenForSettingChanges<bool>("enabled", [](bool enabled) {
        MusicManager::get().setEnabled(enabled);
        auto gm = GameManager::sharedState();
        if (gm && gm->m_playLayer != nullptr) {
            return;
        }
        auto fmod = FMODAudioEngine::sharedEngine();
        if (fmod) {
            fmod->stopAllMusic(true);
        }
        if (!MusicManager::get().isMenuMuted()) {
            if (gm) {
                gm->playMenuMusic();
            }
        }
    });

    listenForSettingChanges<bool>("mute-menu-loop", [](bool muted) {
        MusicManager::get().setMenuMuted(muted);
    });

    listenForSettingChanges<bool>("hide-extension", [](bool) {
        MusicManager::get().rescanTracks();
    });

    log::info("Runtime Menu Music Switcher loaded successfully!");
}
