#include "Obstacle.hpp"
#include "Level.hpp"
#include "Snake.hpp"
#include "Boss.hpp"
#include "Player.hpp"
#include <cmath>

Obstacle::Obstacle(Position pos, const sf::Texture& texture, bool isSolid)
    : GameObject(pos, texture), solid(isSolid) {}

bool Obstacle::isSolid() const { return solid; }

Stone::Stone(Position pos, const sf::Texture& texture)
    : Obstacle(pos, texture, false), fallTimer(0.f), rotationAngle(0.f) {
    applyTransform();
}

void Stone::applyTransform() {
    sf::Vector2u texSize = sprite.getTexture().getSize();
    if (texSize.x > 0 && texSize.y > 0) {
        sprite.setOrigin(sf::Vector2f(static_cast<float>(texSize.x) * 0.5f,
                                      static_cast<float>(texSize.y) * 0.5f));
        sprite.setScale(sf::Vector2f(40.f / static_cast<float>(texSize.x),
                                     40.f / static_cast<float>(texSize.y)));
    }
    sprite.setRotation(sf::degrees(rotationAngle));
    sprite.setPosition(sf::Vector2f(static_cast<float>(position.x * 40) + 20.f,
                                    static_cast<float>(position.y * 40) + 20.f));
}

void Stone::rotateBy(float deltaDegrees) {
    // fmod used to calculate remainder (basically % but used for float in this case)
    rotationAngle = std::fmod(rotationAngle + deltaDegrees, 360.f);
    if (rotationAngle < 0.f) {
        rotationAngle += 360.f;
    }
}

/*
-> tileBlockedObject and isAboutToRollOff used as static functions as they only are Rock physics related functions
-> However made static to keep stone class clean (don't cause any errors or bugs as no other class need them)
*/

// Is there an object on this tile that would stop the rock?
// (Snakes do not stop it, the rock crushes them. The boss is handled separately.)
// Checks against each GameObject for which it is getting blocked by and returns bool
static bool tileBlockedByObject(const GameObject* rock, Level& level, int gx, int gy) {
    for (GameObject* obj : level.getObjects()) {
        if (obj && obj != rock && obj->isActive()) {
            if (Boss* b = dynamic_cast<Boss*>(obj)) {
                if (b->occupiesTile(gx, gy)) {
                    return false;
                }
            } else if (obj->getPosition().x == gx && obj->getPosition().y == gy) {
                if (!dynamic_cast<Snake*>(obj)) {
                    return true;
                }
            }
        }
    }
    return false;
}

// True when the rock is resting on something but has free space beside it,
// so it is about to roll off the edge. A falling rock (nothing below it) is NOT an edge rock.
// returns bool for fall functionality
static bool isAboutToRollOff(const Stone* rock, Level& level) {
    int x = rock->getPosition().x;
    int y = rock->getPosition().y;
    int below = y + 1;
    Player* plyr = level.getPlayer();

    // 1. Is there floor under the rock?
    bool floorBelow = false;
    if (below >= level.getHeight() || !level.isWalkable(x, below)) {
        floorBelow = true;
    } else if (tileBlockedByObject(rock, level, x, below)) {
        floorBelow = true;
    } else if (plyr && plyr->getPosition().x == x && plyr->getPosition().y == below) {
        floorBelow = true;
    }
    if (!floorBelow) {
        return false;   // it is falling, so no shivering
    }

    // 2. Is there an open side where it would roll off?
    for (int dx = -1; dx <= 1; dx += 2) {
        int sideX = x + dx;
        if (sideX < 0 || sideX >= level.getWidth()) continue;
        if (below >= level.getHeight()) continue;

        bool sideFree = level.isWalkable(sideX, y) && !tileBlockedByObject(rock, level, sideX, y);
        bool belowSideFree = level.isWalkable(sideX, below) && !tileBlockedByObject(rock, level, sideX, below);
        if (plyr && plyr->getPosition().x == sideX && plyr->getPosition().y == y) {
            sideFree = false;
        }

        if (sideFree && belowSideFree) {
            return true;
        }
    }
    return false;
}

void Stone::update(float dt, Level& level) {
    if (!active) return;

    // A rock sitting on an edge waits a bit longer and shivers before it rolls off
    bool atEdge = isAboutToRollOff(this, level);
    float waitTime = atEdge ? 0.8f : 0.4f;

    fallTimer += dt;
    if (fallTimer <= waitTime) {
        // still waiting: shake left and right a tiny bit if it is about to fall
        float shake = 0.f;
        if (atEdge) {
            shake = std::sin(fallTimer * 70.f) * 2.f;
        }
        sprite.setPosition(sf::Vector2f(static_cast<float>(position.x * 40) + 20.f + shake,
                                        static_cast<float>(position.y * 40) + 20.f));
        return;
    }

    fallTimer = 0.f;
    int targetY = position.y + 1;

    // used to capture any local objects around it to see if any snakes or boss is around it.
    // its a c++ tool. not part of any library
    auto hasAnyActiveObjectAt = [&](int gx, int gy, Snake** outSnake = nullptr, Boss** outBoss = nullptr) -> bool {
        if (outSnake) *outSnake = nullptr;
        if (outBoss) *outBoss = nullptr;
        for (GameObject* obj : level.getObjects()) {
            if (obj && obj != this && obj->isActive()) {
                if (Boss* b = dynamic_cast<Boss*>(obj)) {
                    if (b->occupiesTile(gx, gy)) {
                        if (outBoss) *outBoss = b;
                        return false;
                    }
                } else if (obj->getPosition().x == gx && obj->getPosition().y == gy) {
                    if (Snake* s = dynamic_cast<Snake*>(obj)) {
                        if (outSnake) *outSnake = s;
                    } else {
                        return true;
                    }
                }
            }
        }
        return false;
    };

    // 1. Check falling straight down
    if (targetY < level.getHeight() && level.isWalkable(position.x, targetY)) {
        Snake* targetSnake = nullptr;
        Boss* targetBoss = nullptr;
        bool blocked = hasAnyActiveObjectAt(position.x, targetY, &targetSnake, &targetBoss);

        Player* plyr = level.getPlayer();
        if (plyr && plyr->getPosition().x == position.x && plyr->getPosition().y == targetY) {
            float stonePixelY = static_cast<float>(position.y * 40);
            float playerPixelY = static_cast<float>(plyr->getPosition().y * 40);
            if (playerPixelY - stonePixelY > 50.f) {
                if (!plyr->isFlickering()) {
                    bool passThrough = plyr->onHitByHazard(level);
                    if (!passThrough) {
                        blocked = true;
                    }
                }
            } else {
                blocked = true;
            }
        }

        if (!blocked) {
            if (targetBoss) {
                if (targetBoss->isVulnerableToRock() && targetBoss->isAtBaseTile(position.x, targetY)) {
                    targetBoss->takeDamage(1);
                }
                active = false;
                return;
            }

            if (targetSnake) {
                targetSnake->setActive(false);
                level.incrementSnakesCrushed();
            }
            position.y = targetY;
            rotateBy(45.f);
            applyTransform();
            return;
        }
    }

    // 2. If blocked below, roll toward an open edge (left or right) that has open space below it
    int dirs[2] = { -1, 1 };
    Player* plyr = level.getPlayer();
    for (int dx : dirs) {
        int sideX = position.x + dx;
        if (sideX < 0 || sideX >= level.getWidth()) continue;

        bool sideWalkable = level.isWalkable(sideX, position.y);
        bool belowSideWalkable = (targetY < level.getHeight()) && level.isWalkable(sideX, targetY);

        bool sideBlocked = hasAnyActiveObjectAt(sideX, position.y, nullptr, nullptr);
        bool belowSideBlocked = hasAnyActiveObjectAt(sideX, targetY, nullptr, nullptr);

        if (plyr && plyr->getPosition().x == sideX && plyr->getPosition().y == position.y) {
            sideBlocked = true;
        }

        if (sideWalkable && !sideBlocked && belowSideWalkable && !belowSideBlocked) {
            position.x = sideX;
            rotateBy(dx >= 0 ? 45.f : -45.f);
            applyTransform();
            return;
        }
    }

    applyTransform();
}

bool Stone::push(int dx, Level& level) {
    int targetX = position.x + dx;
    if (level.isWalkable(targetX, position.y)) {
        bool blocked = false;
        for (GameObject* obj : level.getObjects()) {
            if (obj && obj->isActive()) {
                if (dynamic_cast<Boss*>(obj)) {
                    continue;
                }
                if (obj->getPosition().x == targetX && obj->getPosition().y == position.y) {
                    blocked = true;
                    break;
                }
            }
        }
        if (level.getPlayer() && level.getPlayer()->getPosition().x == targetX && level.getPlayer()->getPosition().y == position.y) {
            blocked = true;
        }
        if (!blocked) {
            position.x = targetX;
            rotateBy(dx >= 0 ? 45.f : -45.f);
            applyTransform();
            return true;
        }
    }
    return false;
}

Chest::Chest(Position pos, const sf::Texture& closedTex, const sf::Texture& openTex, std::string reward)
    : Obstacle(pos, closedTex, true), isLocked(true), openTexture(openTex), closedTexture(closedTex), rewardType(reward) {}

bool Chest::getIsLocked() const { return isLocked; }
std::string Chest::getRewardType() const { return rewardType; }

void Chest::unlock() {
    if (isLocked) {
        isLocked = false;
        sprite.setTexture(openTexture);
        auto texSize = openTexture.getSize();
        if (texSize.x > 0) {
            sprite.setScale({40.f / static_cast<float>(texSize.x), 40.f / static_cast<float>(texSize.y)});
        }
    }
}

void Chest::update(float dt, Level& level) {
    (void)dt;
    (void)level;
}