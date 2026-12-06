#ifndef OBSTACLE_HPP
#define OBSTACLE_HPP

#include "GameObject.hpp"
#include <string>

class Level;

/*
=== Obstacle Class ===
-> inherits from GameObject
-> Has two child classes (stone and chest)

=== Constructor ===
-> Obstacle: initlize with it's position, texture and isSolid boolean. (GameObject called in initializer list)

=== Getters ===
-> isSolid: Return bool if obstacle is solid (currently not being used)
*/

class Obstacle : public GameObject {
protected:
    bool solid;

public:
    Obstacle(Position pos, const sf::Texture& texture, bool isSolid);
    bool isSolid() const;
};

/*
=== Stone ===
-> inherits from Obstacle class
-> Private functions <-
    -> applyTransform: creates the stone image onto gui
    -> rotateBy: calculate rotating angle using fmod

-> Public functions <-
    -> Stone: Actual constructor of the class that called applyTransform to add gui of Stone
    -> update: overall fall functionality and roll functionality (if at an edge)
    -> push: checks which direction stone is being pushed and render the stone and position accordingly
*/

class Stone : public Obstacle {
private:
    float fallTimer;
    float rotationAngle;

    void applyTransform();
    void rotateBy(float deltaDegrees);

public:
    Stone(Position pos, const sf::Texture& texture);
    void update(float dt, Level& level) override;
    bool push(int dx, Level& level);
};

/*
=== Chest Class ===
-> inherits from Obstacle class

=== Constructor ===
-> Chest: Calls and initializes it's parent with it's respective position and texture and isSolid bool

=== Getters ===
-> getIsLocked: returns bool for isLocked state of chest
-> getRewardType: returns name of reward type (if it is gem or life)

=== Setters ===
-> unlock: updates current status of chest (isLocked bool)
-> update: NOP functions. Only used to override their parent class

*/

class Chest : public Obstacle {
private:
    bool isLocked;
    sf::Texture openTexture;
    sf::Texture closedTexture;
    std::string rewardType;

public:
    Chest(Position pos, const sf::Texture& closedTex, const sf::Texture& openTex, std::string reward = "Gem");
    bool getIsLocked() const;
    std::string getRewardType() const;
    void unlock();
    void update(float dt, Level& level) override;
};

#endif