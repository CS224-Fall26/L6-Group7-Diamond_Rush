#ifndef PLAYER_HPP
#define PLAYER_HPP
#include <SFML/Graphics.hpp>
#include <string>
#include "Position.hpp"
#include "GameObject.hpp"

class Level;

/*
=== Player ===
-> inherits from GameObject class
-> Private functions <-
    -> snapRenderPosition: instantly puts the drawn sprite on the player's current tile
    -> tilePixelPos: converts the grid position into pixel position

-> Public functions <-
    -> Player: constructor that sets starting lives, inventory, checkpoint and sprite position
    -> getName / getLives / getMaxLives / getGemsCollected: return the player's stats
    -> getHasYellowKey / getHasBlueKey: tell if the player holds each key
    -> isFlickering: true while the player is invincible after being hit
    -> getRenderCenter: smoothed centre of the sprite in pixels (used by the camera)
    -> getBounds: the 40x40 tile the player stands on, used for collisions
    -> setPosition: moves the player to a tile instantly
    -> setCheckpoint / returnToCheckpoint: save the respawn tile and send the player back to it
    -> addGem / addLife: increase gems or lives (lives cannot go above max)
    -> setGems / setLives: set the values directly while keeping them in a valid range
    -> setHasYellowKey / setHasBlueKey: give or take a key
    -> setRewardShowcase: shows a picked-up item above the player for a short time
    -> setOutfitTexture: changes the player's outfit picture
    -> resetForLevel: puts the player at the start of a level and clears keys (optionally lives and gems)
    -> onHitByHazard: takes one life and starts flickering, unless already flickering
    -> move: tries one step, handling the exit door, pushing stones and walkable checks
    -> update: counts down move cooldown, flicker and reward timers and glides the sprite to its tile
    -> render: draws the shadow and the player sprite (flipped to face direction, flickering when hit)
*/

class Player : public GameObject {
private:
    std::string name;
    Position checkpointPos;
    int lives;
    int maxLives;
    int gemsCollected;
    bool hasYellowKey;
    bool hasBlueKey;
    float moveCooldown;
    float flickerTimer;
    float rewardTimer;
    const sf::Texture* rewardTexture;
    const sf::Texture* texture;

    // Smooth-movement visuals (purely cosmetic)
    sf::Vector2f renderPos;   // pixel position the sprite is actually drawn at
    bool facingRight;

    void snapRenderPosition();
    sf::Vector2f tilePixelPos() const;

public:
    Player(const std::string& playerName, Position startPos, const sf::Texture& tex);

    std::string getName() const;
    sf::Vector2f getRenderCenter() const;   // smoothed centre of the player in pixels (for the camera)
    int getLives() const;
    int getMaxLives() const;
    int getGemsCollected() const;
    bool getHasYellowKey() const;
    bool getHasBlueKey() const;
    bool isFlickering() const;
    sf::FloatRect getBounds() const;        // the logical 40x40 tile the player stands on

    void setPosition(Position pos);
    void setCheckpoint(Position pos);
    void returnToCheckpoint();

    void addGem();
    void addLife(int amount);
    void setGems(int amount);
    void setLives(int amount);
    void setHasYellowKey(bool val);
    void setHasBlueKey(bool val);
    void setRewardShowcase(const sf::Texture& tex, float duration);
    void setOutfitTexture(const sf::Texture& tex);

    void resetForLevel(Position startPos, bool resetInventory);
    bool onHitByHazard(Level& level);

    void move(int dx, int dy, Level& level);
    void update(float dt, Level& level);
    void render(sf::RenderWindow& window);
};

#endif