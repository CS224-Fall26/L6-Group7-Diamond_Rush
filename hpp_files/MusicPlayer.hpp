#ifndef MUSICPLAYER_HPP
#define MUSICPLAYER_HPP

#include <SFML/Audio.hpp>
#include <string>

/*
=== MusicPlayer ===
-> Standalone class used by Game_Manager

=== Getters ===
-> isEnabled: return bool if music is muted or no
-> getVolume: return current volume of music (not used currently)
-> getCurrentTrack: return track index (not currently used as choosing track functionality not being made)

=== Setters ===
-> playTrack: checks currentTrack index and plays corresponding song. (check if song is already playing or not)
-> stop: stop music and updates track back to -1
-> toggleMute: Mutes music and change enable to false
*/

class MusicPlayer {
private:
    sf::Music music;          // the song that is currently playing
    std::string trackFiles[3];
    int currentTrack;         // -1 means nothing is loaded yet
    bool enabled;             // false = muted
    float volume;             // 0 to 100

public:
    static const int MENU_TRACK = 0;
    static const int ADVENTURE_TRACK = 1;
    static const int MOUNTAIN_TRACK = 2;

    MusicPlayer();

    void playTrack(int trackNumber);   // starts a song (does nothing if it is already playing)
    void stop();
    void toggleMute();
    bool isEnabled() const;
    void setVolume(float newVolume);
    float getVolume() const;
    int getCurrentTrack() const;
};

#endif