#ifndef UTILITYBELT_HPP
#define UTILITYBELT_HPP

#include <SFML/Graphics.hpp>
#include "GameObject.hpp"
#include "HealthBar.hpp"

class Level;

/*
=== UtilityBelt ===
-> inherits from GameObject class
-> The strip at the bottom of the screen; it only SHOWS numbers and never changes them
-> Links to (does not own) the HealthBar, icon textures and font; Game_Manager gives it the numbers

-> Private functions <-
    -> drawGemPouch: draws the purple pouch with the gems found / in maze count (bounces on pickup)
    -> drawKeyHook: draws the wooden board holding the yellow and blue key counters
    -> drawKeyCounter: draws one key icon with its found / total count, coloured by progress

-> Public functions <-
    -> UtilityBelt: constructor that sets every link to empty and every number to its default
    -> setHealthBar: links the HealthBar used to draw the lives
    -> setIcons: links the gem, yellow key and blue key pictures
    -> setFont: links the font used for the numbers
    -> setLives: sets the current and maximum lives to show
    -> setGems: sets gems found / in maze and starts the bounce when a new gem is found
    -> setYellowKeys / setBlueKeys: set the found / in maze key counts
    -> update: counts down the gem pouch bounce timer
    -> render: draws the belt strip with the gem pouch (left), health bar (middle) and key hook (right)
*/

class UtilityBelt : public GameObject {
private:
    // links to things owned somewhere else (the belt never deletes them)
    HealthBar* healthBar;
    const sf::Texture* gemIcon;
    const sf::Texture* yellowKeyIcon;
    const sf::Texture* blueKeyIcon;
    const sf::Font* font;

    // the numbers being shown
    int lives;
    int maxLives;
    int gemsFound;
    int gemsInMaze;
    int yellowKeysFound;
    int yellowKeysInMaze;
    int blueKeysFound;
    int blueKeysInMaze;

    float gemBounceTimer;   // short bounce of the pouch when a new gem is picked up

    void drawGemPouch(sf::RenderWindow& window, float x, float y);
    void drawKeyHook(sf::RenderWindow& window, float x, float y);
    void drawKeyCounter(sf::RenderWindow& window, const sf::Texture* icon, int found, int total, float x, float y);

public:
    UtilityBelt(Position pos, const sf::Texture& texture);

    // links
    void setHealthBar(HealthBar& bar);
    void setIcons(const sf::Texture& gem, const sf::Texture& yellowKey, const sf::Texture& blueKey);
    void setFont(const sf::Font& newFont);

    // numbers to show
    void setLives(int currentLives, int maximumLives);
    void setGems(int found, int inMaze);
    void setYellowKeys(int found, int inMaze);
    void setBlueKeys(int found, int inMaze);

    void update(float dt, Level& level);
    void render(sf::RenderWindow& window);
};

#endif