#ifndef HEALTHBAR_HPP
#define HEALTHBAR_HPP

#include <SFML/Graphics.hpp>

/*
=== HealthBar Class ===
-> standalone class used by Game_Manager

=== Constructor ===
-> HealthBar: to create class object and load it's loaded bool to false (until all pictures loaded)

=== Functionality ===
-> loadImages: used to load all 6 images and update loaded to true
-> draw: Exactly what it sounds like. Used to draw the selected sprite for Healthbar according to life.
*/

class HealthBar {
private:
    sf::Texture images[6];   // images[3] is the picture for "3 lives left"
    bool loaded;             // true if all six PNGs were found

public:
    HealthBar();

    void loadImages();

    // Draws the bar so that its bottom-centre sits at (centerX, bottomY).
    // scale 1.0 = the original picture size, 0.6 = 60 percent of it.
    void draw(sf::RenderWindow& window, int lives, int maxLives, float centerX, float bottomY, float scale);
};

#endif