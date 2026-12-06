#include "Checkpoint.hpp"
#include "Level.hpp"

Checkpoint::Checkpoint(Position pos, const sf::Texture& texture)
    : GameObject(pos, texture), activated(false) {}

bool Checkpoint::isActivated() const {
    return activated;
}

void Checkpoint::activate() {
    activated = true;
    sprite.setColor(sf::Color(120, 255, 120, 255));
}

void Checkpoint::update(float dt, Level& level) {
    /*
    -> As function does nothing. Main purpose is to fulfill the virtual function in base class.
    -> (void)dt is a special method to tell compiler that these parameters aren't being used. Without
    giving warnings of unused parameters.
    */
    (void)dt;
    (void)level;
}

void Checkpoint::render(sf::RenderWindow& window) {
    if (active) {
        window.draw(sprite);
    }
}