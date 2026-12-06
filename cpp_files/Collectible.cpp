#include "Collectible.hpp"

Collectible::Collectible(Position pos, const sf::Texture& texture, int points) 
    : GameObject(pos, texture), pointValue(points), isCollected(false) {}

bool Collectible::getIsCollected() const { 
    return isCollected; 
}

void Collectible::collect() { 
    isCollected = true; 
    active = false; 
}

void Collectible::update(float dt, Level& level) {
    /*
    -> As function does nothing. Main purpose is to fulfill the virtual function in base class.
    -> (void)dt is a special method to tell compiler that these parameters aren't being used. Without
    giving warnings of unused parameters.
    */
    (void)dt;
    (void)level;
}