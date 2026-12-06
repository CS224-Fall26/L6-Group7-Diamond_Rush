#include "MusicPlayer.hpp"
#include <iostream>

MusicPlayer::MusicPlayer() : currentTrack(-1), enabled(true), volume(40.f) {
    trackFiles[MENU_TRACK] = "Music/menu_theme.mp3";
    trackFiles[ADVENTURE_TRACK] = "Music/adventure_theme.mp3";
    trackFiles[MOUNTAIN_TRACK] = "Music/mountain_theme.mp3";
}

void MusicPlayer::playTrack(int trackNumber) {
    if (trackNumber < 0 || trackNumber > 2) return;

    // Same song already playing? Then leave it alone so it doesn't restart.
    if (trackNumber == currentTrack && music.getStatus() == sf::SoundSource::Status::Playing) return;

    music.stop();
    if (!music.openFromFile(trackFiles[trackNumber])) {
        std::cerr << "Could not open " << trackFiles[trackNumber] << "\n";
        currentTrack = -1;
        return;
    }

    currentTrack = trackNumber;
    music.setLooping(true);                      // repeat forever
    music.setVolume(enabled ? volume : 0.f);
    music.play();
}

void MusicPlayer::stop() {
    music.stop();
    currentTrack = -1;
}

void MusicPlayer::toggleMute() {
    enabled = !enabled;
    music.setVolume(enabled ? volume : 0.f);
}

bool MusicPlayer::isEnabled() const {
    return enabled;
}

void MusicPlayer::setVolume(float newVolume) {
    if (newVolume < 0.f) newVolume = 0.f;
    if (newVolume > 100.f) newVolume = 100.f;
    volume = newVolume;
    music.setVolume(enabled ? volume : 0.f);
}

float MusicPlayer::getVolume() const {
    return volume;
}

int MusicPlayer::getCurrentTrack() const {
    return currentTrack;
}