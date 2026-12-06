#ifndef CHECKPOINT_HPP
#define CHECKPOINT_HPP

#include "GameObject.hpp"

class Level;

/*
=== Checpoint Class ===
-> Inherits from GameObject and stores it's position and texture in Parent Class
-> Acts just like it sounds. if a player is stuck on where to go, it acts as a last saved location in maze 
for player to get back. (When user presses 'C)

=== Getters ===
-> isActivated: returns the current state of checkpoint if it is activated by player or not

=== Setters ===
-> Activate: Sets current status 'activated' to true when player comes in contact with a checkpoint

=== Functionality ===
-> update: No specific purpose. Only used to override parent class virtual function
-> render: create the sprite image onto gui if the class is active

=== Why Forward decleration used ===
-> To tell compiler that i am using Level class for a specific purpose.
-> In this case it's used to override virtual function
*/

class Checkpoint : public GameObject {
private:
    bool activated;

public:
    Checkpoint(Position pos, const sf::Texture& texture);

    bool isActivated() const;
    void activate();

    void update(float dt, Level& level) override;
    void render(sf::RenderWindow& window) override;
};

#endif