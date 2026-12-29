#pragma once

#include <Geode/Geode.hpp>
#include <Geode/fmod/fmod.hpp>
#include <Geode/fmod/fmod_errors.h>

#include <filesystem>
#include <string>
#include <vector>
#include <optional>

struct TrackInfo {
    std::filesystem::path path;
    std::string filename;
    std::string stem;
    std::string extension;
    std::string displayName;
};

class MusicManager {
public:
    static MusicManager& get();

    void init();

    // Configuration and directory management
    std::filesystem::path getEffectiveMusicDirectory() const;
    void rescanTracks();
    std::vector<TrackInfo> const& getTracks() const;

    // Track status
    bool isEnabled() const;
    void setEnabled(bool enabled);
    std::filesystem::path getActiveTrackPath() const;
    std::string getActiveTrackUtf8() const;
    std::string getActiveTrackFilename() const;
    bool isTrackActive(std::filesystem::path const& path) const;

    // Menu loop muting (menu only, gameplay music & SFX unaffected)
    bool isMenuMuted() const;
    void setMenuMuted(bool muted);

    // Actions
    bool validateAudioFile(std::filesystem::path const& path, std::string& outError);
    bool applyTrack(std::filesystem::path const& path, std::string& outError);
    void restoreDefault();

    // Preview
    void previewTrack(std::filesystem::path const& path);
    void stopPreview();
    bool isPreviewing() const;
    std::filesystem::path getPreviewTrackPath() const;

    // Save and load
    void save();
    void load();

private:
    MusicManager();
    ~MusicManager();

    bool m_enabled = false;
    bool m_menuMuted = false;
    std::string m_selectedFilename;
    std::filesystem::path m_selectedPath;
    std::vector<TrackInfo> m_tracks;

    bool m_isPreviewing = false;
    std::filesystem::path m_previewPath;
};
