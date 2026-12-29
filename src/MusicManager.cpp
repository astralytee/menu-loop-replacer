#include "MusicManager.hpp"
#include <Geode/binding/GameManager.hpp>
#include <Geode/binding/FMODAudioEngine.hpp>
#include <algorithm>

using namespace geode::prelude;

MusicManager& MusicManager::get() {
    static MusicManager instance;
    return instance;
}

MusicManager::MusicManager() {
}

MusicManager::~MusicManager() {
}

void MusicManager::init() {
    load();
    rescanTracks();
}

std::filesystem::path MusicManager::getEffectiveMusicDirectory() const {
    auto configured = Mod::get()->getSettingValue<asp::fs::Path>("music-folder");
    if (!configured.empty()) {
        std::filesystem::path configuredPath(configured.native());
        std::error_code ec;
        if (std::filesystem::exists(configuredPath, ec) && std::filesystem::is_directory(configuredPath, ec)) {
            return configuredPath;
        }
    }

    // Default to a dedicated "music" directory in mod's config folder
    auto defaultDir = std::filesystem::path(Mod::get()->getConfigDir().native()) / "music";
    std::error_code ec;
    std::filesystem::create_directories(defaultDir, ec);
    return defaultDir;
}

void MusicManager::rescanTracks() {
    m_tracks.clear();
    auto dir = getEffectiveMusicDirectory();

    std::error_code ec;
    if (!std::filesystem::exists(dir, ec) || !std::filesystem::is_directory(dir, ec)) {
        log::warn("Music directory does not exist or is not a directory: {}", dir.string());
        return;
    }

    bool hideExt = Mod::get()->getSettingValue<bool>("hide-extension");

    for (auto const& entry : std::filesystem::directory_iterator(dir, std::filesystem::directory_options::skip_permission_denied, ec)) {
        if (ec) break;
        if (!entry.is_regular_file(ec)) continue;

        auto ext = entry.path().extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });

        if (ext == ".mp3" || ext == ".ogg" || ext == ".wav" || ext == ".flac") {
            TrackInfo info;
            info.path = entry.path();
            info.filename = entry.path().filename().string();
            info.stem = entry.path().stem().string();
            info.extension = ext;
            info.displayName = hideExt ? info.stem : info.filename;
            m_tracks.push_back(std::move(info));
        }
    }

    std::sort(m_tracks.begin(), m_tracks.end(), [](TrackInfo const& a, TrackInfo const& b) {
        return a.displayName < b.displayName;
    });

    // Re-verify the active track if one was selected
    if (!m_selectedFilename.empty()) {
        auto resolved = dir / m_selectedFilename;
        if (std::filesystem::exists(resolved, ec)) {
            m_selectedPath = resolved;
        } else if (!m_selectedPath.empty() && std::filesystem::exists(m_selectedPath, ec)) {
            // Keep existing absolute path if it still exists
        } else {
            log::warn("Saved track '{}' not found in music folder; falling back to default.", m_selectedFilename);
            m_selectedPath.clear();
        }
    }
}

std::vector<TrackInfo> const& MusicManager::getTracks() const {
    return m_tracks;
}

bool MusicManager::isEnabled() const {
    return m_enabled;
}

void MusicManager::setEnabled(bool enabled) {
    m_enabled = enabled;
    save();
}

bool MusicManager::isMenuMuted() const {
    return m_menuMuted;
}

void MusicManager::setMenuMuted(bool muted) {
    if (m_menuMuted == muted) return;
    m_menuMuted = muted;
    save();

    auto gm = GameManager::sharedState();
    if (gm && gm->m_playLayer != nullptr) {
        log::info("Menu loop {}", muted ? "muted" : "unmuted");
        return;
    }

    auto fmod = FMODAudioEngine::sharedEngine();
    if (muted) {
        stopPreview();
        if (fmod) {
            fmod->stopAllMusic(true);
        }
        log::info("Menu loop muted");
    } else {
        if (gm) {
            gm->playMenuMusic();
        }
        log::info("Menu loop unmuted");
    }
}

std::filesystem::path MusicManager::getActiveTrackPath() const {
    return m_selectedPath;
}

std::string MusicManager::getActiveTrackUtf8() const {
    if (!m_enabled || m_selectedPath.empty()) {
        return "";
    }
    std::error_code ec;
    if (!std::filesystem::exists(m_selectedPath, ec)) {
        return "";
    }
    return geode::utils::string::wideToUtf8(m_selectedPath.wstring());
}

std::string MusicManager::getActiveTrackFilename() const {
    return m_selectedFilename;
}

bool MusicManager::isTrackActive(std::filesystem::path const& path) const {
    if (!m_enabled || m_selectedPath.empty()) {
        return false;
    }
    std::error_code ec;
    return std::filesystem::equivalent(m_selectedPath, path, ec);
}

bool MusicManager::validateAudioFile(std::filesystem::path const& path, std::string& outError) {
    std::error_code ec;
    if (!std::filesystem::exists(path, ec)) {
        outError = "File does not exist on disk.";
        return false;
    }

    auto fmod = FMODAudioEngine::sharedEngine();
    if (!fmod || !fmod->m_system) {
        outError = "Audio engine (FMOD) is not initialized.";
        return false;
    }

    std::string utf8Path = geode::utils::string::wideToUtf8(path.wstring());
    FMOD::Sound* sound = nullptr;
    FMOD_RESULT res = fmod->m_system->createStream(
        utf8Path.c_str(),
        FMOD_DEFAULT,
        nullptr,
        &sound
    );

    if (res != FMOD_OK) {
        outError = FMOD_ErrorString(res);
        return false;
    }

    if (sound) {
        sound->release();
    }
    return true;
}

bool MusicManager::applyTrack(std::filesystem::path const& path, std::string& outError) {
    if (!validateAudioFile(path, outError)) {
        return false;
    }

    stopPreview();

    m_selectedPath = path;
    m_selectedFilename = path.filename().string();
    m_enabled = true;
    save();

    // Immediately replace runtime menu soundtrack
    auto fmod = FMODAudioEngine::sharedEngine();
    if (fmod) {
        fmod->stopAllMusic(true);
    }

    if (!m_menuMuted) {
        if (auto gm = GameManager::sharedState()) {
            gm->playMenuMusic();
        }
    }

    log::info("Applied custom menu music: {}", m_selectedPath.string());
    return true;
}

void MusicManager::restoreDefault() {
    stopPreview();

    m_enabled = false;
    m_selectedFilename.clear();
    m_selectedPath.clear();
    save();

    auto fmod = FMODAudioEngine::sharedEngine();
    if (fmod) {
        fmod->stopAllMusic(true);
    }

    if (!m_menuMuted) {
        if (auto gm = GameManager::sharedState()) {
            gm->playMenuMusic();
        }
    }

    log::info("Restored original menu soundtrack (menuLoop.mp3)");
}

void MusicManager::previewTrack(std::filesystem::path const& path) {
    std::error_code ec;
    if (m_isPreviewing && std::filesystem::equivalent(m_previewPath, path, ec)) {
        // Toggle stop
        stopPreview();
        return;
    }

    std::string err;
    if (!validateAudioFile(path, err)) {
        FLAlertLayer::create("Audio Error", fmt::format("Cannot preview track:\n{}", err), "OK")->show();
        return;
    }

    m_isPreviewing = true;
    m_previewPath = path;

    auto fmod = FMODAudioEngine::sharedEngine();
    if (fmod) {
        fmod->stopAllMusic(true);
        std::string utf8Path = geode::utils::string::wideToUtf8(path.wstring());
        fmod->playMusic(utf8Path, true, 0.0f, 0);
    }
}

void MusicManager::stopPreview() {
    if (!m_isPreviewing) return;

    m_isPreviewing = false;
    m_previewPath.clear();

    auto fmod = FMODAudioEngine::sharedEngine();
    if (fmod) {
        fmod->stopAllMusic(true);
    }

    if (!m_menuMuted) {
        if (auto gm = GameManager::sharedState()) {
            gm->playMenuMusic();
        }
    }
}

bool MusicManager::isPreviewing() const {
    return m_isPreviewing;
}

std::filesystem::path MusicManager::getPreviewTrackPath() const {
    return m_previewPath;
}

void MusicManager::save() {
    Mod::get()->setSavedValue<bool>("custom-music-enabled", m_enabled);
    Mod::get()->setSavedValue<bool>("menu-muted", m_menuMuted);
    Mod::get()->setSavedValue<std::string>("selected-track-file", m_selectedFilename);
    Mod::get()->setSavedValue<std::string>("selected-track-full-path", m_selectedPath.string());

    if (Mod::get()->hasSetting("mute-menu-loop")) {
        Mod::get()->setSettingValue<bool>("mute-menu-loop", m_menuMuted);
    }
}

void MusicManager::load() {
    m_enabled = Mod::get()->getSavedValue<bool>("custom-music-enabled", false);
    m_menuMuted = Mod::get()->getSavedValue<bool>("menu-muted", false);
    if (Mod::get()->hasSetting("mute-menu-loop")) {
        m_menuMuted = Mod::get()->getSettingValue<bool>("mute-menu-loop");
    }
    m_selectedFilename = Mod::get()->getSavedValue<std::string>("selected-track-file", "");
    std::string fullPathStr = Mod::get()->getSavedValue<std::string>("selected-track-full-path", "");

    if (!fullPathStr.empty()) {
        std::filesystem::path p(fullPathStr);
        std::error_code ec;
        if (std::filesystem::exists(p, ec)) {
            m_selectedPath = p;
        }
    }
}
