#ifndef FLAMETHROWER_HPP
#define FLAMETHROWER_HPP

#include "GameObject.hpp"

class Level;

/*
=== Flamethrower ===
-> inherits from GameObject directly

=== Constructor ===
-> Flamethrower: to initialize the GameObject constructor

=== Getters ===
-> getCurrentReach: return current reach of flamethrower with it's flames 
-> getDirectionX: get current x direction

=== Setters ===
-> setFlameTexture: set flame image to be rendered onto gui
-> update: flame functionality overall 
    -> how far flames will go
    -> if player hit then decrement it's life
-> render: function to create the flames sprite
*/

class Flamethrower : public GameObject {
private:
    int dirX; // -1 for left, +1 for right
    int maxRange;
    int currentReach;
    float cycleTimer;
    float stepInterval;
    const sf::Texture* flameTexture;

public:
    Flamethrower(Position pos, const sf::Texture& launcherTex, const sf::Texture* flameTex = nullptr, int directionX = 1);

    void setFlameTexture(const sf::Texture& flameTex);
    int getCurrentReach() const;
    int getDirectionX() const;

    void update(float dt, Level& level) override;
    void render(sf::RenderWindow& window) override;
};

#endif