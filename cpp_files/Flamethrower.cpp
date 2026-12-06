#include "Flamethrower.hpp"
#include "Level.hpp"
#include "Player.hpp"

Flamethrower::Flamethrower(Position pos, const sf::Texture& launcherTex, const sf::Texture* flameTex, int directionX)
    : GameObject(pos, launcherTex),
      dirX(directionX >= 0 ? 1 : -1),
      maxRange(5),
      currentReach(1),
      cycleTimer(0.f),
      stepInterval(2.5f / 5.f), // 1 to 5 blocks over a 2.5-second timer
      flameTexture(flameTex) {
    /*
    -> The launcher picture faces left. When the flames go to the right, flip the picture
    sideways, the same way the player is flipped when walking to the right.
    -> (If your picture faces right instead, change "dirX > 0" to "dirX < 0".)
    */
    sf::Vector2u size = launcherTex.getSize();
    if (dirX > 0 && size.x > 0 && size.y > 0) {
        float scaleX = 40.f / static_cast<float>(size.x);
        float scaleY = 40.f / static_cast<float>(size.y);
        sprite.setOrigin(sf::Vector2f(static_cast<float>(size.x), 0.f));   // flip around the picture's right edge
        sprite.setScale(sf::Vector2f(-scaleX, scaleY));                    // negative width = mirrored
    }
}

void Flamethrower::setFlameTexture(const sf::Texture& flameTex) {
    flameTexture = &flameTex;
}

int Flamethrower::getCurrentReach() const {
    return currentReach;
}

int Flamethrower::getDirectionX() const {
    return dirX;
}

void Flamethrower::update(float dt, Level& level) {
    if (!active) return;

    cycleTimer += dt;
    if (cycleTimer >= stepInterval) {
        cycleTimer -= stepInterval;
        if (currentReach < maxRange) {
            currentReach++;
        } else {
            currentReach = 1;
        }
    }

    int actualReach = 0;
    for (int i = 1; i <= currentReach; ++i) {
        int fx = position.x + dirX * i;
        int fy = position.y;
        if (fx < 0 || fx >= level.getWidth() || !level.isWalkable(fx, fy)) {
            break;
        }
        actualReach = i;
    }

    Player* plyr = level.getPlayer();
    if (plyr && !plyr->isFlickering()) {
        Position pPos = plyr->getPosition();
        if (pPos.y == position.y) {
            for (int i = 1; i <= actualReach; ++i) {
                int fx = position.x + dirX * i;
                if (pPos.x == fx) {
                    plyr->onHitByHazard(level);
                    break;
                }
            }
        }
    }
}

void Flamethrower::render(sf::RenderWindow& window) {
    if (!active) return;

    window.draw(sprite);

    for (int i = 1; i <= currentReach; ++i) {
        int fx = position.x + dirX * i;
        int fy = position.y;
        if (fx < 0 || fx >= 200 || fy < 0) continue;

        float px = static_cast<float>(fx * 40);
        float py = static_cast<float>(fy * 40);

        if (flameTexture && flameTexture->getSize().x > 0 && flameTexture->getSize().y > 0) {
            sf::Sprite flameSprite(*flameTexture);
            auto sz = flameTexture->getSize();
            flameSprite.setScale({40.f / static_cast<float>(sz.x), 40.f / static_cast<float>(sz.y)});
            flameSprite.setPosition(sf::Vector2f(px, py));
            window.draw(flameSprite);
        } else {
            sf::RectangleShape block(sf::Vector2f(36.f, 28.f));
            block.setFillColor(sf::Color(255, 110, 20, 210));
            block.setPosition(sf::Vector2f(px + 2.f, py + 6.f));
            window.draw(block);
        }
    }
}