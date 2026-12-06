#include "Player.hpp"
#include "Level.hpp"
#include "Obstacle.hpp"
#include "Boss.hpp"
#include <cmath>

// Movement / animation settings
const float kTile = 40.f;
const float kMoveDelay = 0.20f;     // seconds between steps (bigger number = slower, less sensitive)
const float kFollowSpeed = 24.f;    // how quickly the drawn sprite catches up with the grid position

Player::Player(const std::string& playerName, Position startPos, const sf::Texture& tex)
    : GameObject(startPos, tex),
      name(playerName),
      checkpointPos(startPos),
      lives(5),
      maxLives(5),
      gemsCollected(0),
      hasYellowKey(false),
      hasBlueKey(false),
      moveCooldown(0.f),
      flickerTimer(0.f),
      rewardTimer(0.f),
      rewardTexture(nullptr),
      texture(&tex),
      renderPos(0.f, 0.f),
      facingRight(true) {
    snapRenderPosition();
}

sf::Vector2f Player::tilePixelPos() const {
    return sf::Vector2f(static_cast<float>(position.x) * kTile, static_cast<float>(position.y) * kTile);
}

void Player::snapRenderPosition() {
    renderPos = tilePixelPos();
}

std::string Player::getName() const { return name; }
int Player::getLives() const { return lives; }
int Player::getMaxLives() const { return maxLives; }
int Player::getGemsCollected() const { return gemsCollected; }
bool Player::getHasYellowKey() const { return hasYellowKey; }
bool Player::getHasBlueKey() const { return hasBlueKey; }
bool Player::isFlickering() const { return flickerTimer > 0.f; }

sf::Vector2f Player::getRenderCenter() const {
    return sf::Vector2f(renderPos.x + kTile * 0.5f, renderPos.y + kTile * 0.5f);
}

sf::FloatRect Player::getBounds() const {
    return sf::FloatRect(tilePixelPos(), sf::Vector2f(kTile, kTile));
}

void Player::setPosition(Position pos) {
    position = pos;
    snapRenderPosition();
}

void Player::setCheckpoint(Position pos) {
    checkpointPos = pos;
}

void Player::returnToCheckpoint() {
    position = checkpointPos;
    moveCooldown = 0.f;
    snapRenderPosition();
}

void Player::addGem() {
    gemsCollected++;
}

void Player::addLife(int amount) {
    lives += amount;
    if (lives > maxLives) {
        lives = maxLives;
    }
}

void Player::setGems(int amount) {
    gemsCollected = amount < 0 ? 0 : amount;
}

void Player::setLives(int amount) {
    lives = amount < 0 ? 0 : (amount > maxLives ? maxLives : amount);
}

void Player::setHasYellowKey(bool val) {
    hasYellowKey = val;
}

void Player::setHasBlueKey(bool val) {
    hasBlueKey = val;
}

void Player::setRewardShowcase(const sf::Texture& tex, float duration) {
    if (tex.getSize().x > 0 && tex.getSize().y > 0) {
        rewardTexture = &tex;
        rewardTimer = duration;
    }
}

void Player::setOutfitTexture(const sf::Texture& tex) {
    texture = &tex;
    sprite.setTexture(tex, true);
}

void Player::resetForLevel(Position startPos, bool resetInventory) {
    position = startPos;
    checkpointPos = startPos;
    moveCooldown = 0.f;
    flickerTimer = 0.f;
    rewardTimer = 0.f;
    rewardTexture = nullptr;
    facingRight = true;
    if (resetInventory) {
        lives = 3;
        gemsCollected = 0;
    }
    hasYellowKey = false;
    hasBlueKey = false;
    snapRenderPosition();
}

bool Player::onHitByHazard(Level& level) {
    (void)level;
    if (flickerTimer > 0.f) return false;
    lives--;
    if (lives < 0) lives = 0;
    flickerTimer = 1.2f;
    return false;
}

void Player::move(int dx, int dy, Level& level) {
    if (moveCooldown > 0.f) return;
    if (dx == 0 && dy == 0) return;

    // Face the way we are trying to walk, even if the step ends up blocked
    if (dx > 0) facingRight = true;
    else if (dx < 0) facingRight = false;

    int targetX = position.x + dx;
    int targetY = position.y + dy;

    if (targetX < 0 || targetY < 0 || targetX >= level.getWidth() || targetY >= level.getHeight()) {
        return;
    }

    char targetTile = level.getTile(targetX, targetY);
    if (targetTile == 'D') {
        bool canEnterExit = level.isBossLevel() ? level.areAllBossesDefeated() : hasBlueKey;
        if (canEnterExit) {
            position.x = targetX;
            position.y = targetY;
            level.checkCompletion();
            moveCooldown = kMoveDelay;
        }
        return;
    }

    for (GameObject* obj : level.getObjects()) {
        if (obj && obj->isActive()) {
            if (Stone* stone = dynamic_cast<Stone*>(obj)) {
                if (stone->getPosition().x == targetX && stone->getPosition().y == targetY) {
                    if (dy == 0 && dx != 0) {
                        if (stone->push(dx, level)) {
                            position.x = targetX;
                            position.y = targetY;
                            moveCooldown = kMoveDelay;
                                        }
                    }
                    return;
                }
            }
        }
    }

    if (level.isWalkable(targetX, targetY)) {
        position.x = targetX;
        position.y = targetY;
        moveCooldown = kMoveDelay;
    }
}

void Player::update(float dt, Level& level) {
    (void)level;
    if (moveCooldown > 0.f) {
        moveCooldown -= dt;
        if (moveCooldown < 0.f) moveCooldown = 0.f;
    }
    if (flickerTimer > 0.f) {
        flickerTimer -= dt;
        if (flickerTimer < 0.f) flickerTimer = 0.f;
    }
    if (rewardTimer > 0.f) {
        rewardTimer -= dt;
        if (rewardTimer <= 0.f) {
            rewardTimer = 0.f;
            rewardTexture = nullptr;
        }
    }

    // Glide the drawn sprite toward the logical tile (frame-rate independent easing)
    sf::Vector2f target = tilePixelPos();
    sf::Vector2f diff = target - renderPos;
    float distSq = diff.x * diff.x + diff.y * diff.y;
    if (distSq < 0.25f) {
        renderPos = target;
    } else if (distSq > (kTile * 4.f) * (kTile * 4.f)) {
        renderPos = target;   // teleported far away (checkpoint etc.)
    } else {
        float t = 1.f - std::exp(-kFollowSpeed * dt);
        renderPos += diff * t;
    }
}

void Player::render(sf::RenderWindow& window) {
    float cx = renderPos.x + kTile * 0.5f;
    float cy = renderPos.y + kTile * 0.5f;

    if (rewardTimer > 0.f && rewardTexture && rewardTexture->getSize().x > 0 && rewardTexture->getSize().y > 0) {
        sf::Sprite rewardSprite(*rewardTexture);
        sf::Vector2u sz = rewardTexture->getSize();
        rewardSprite.setOrigin(sf::Vector2f(static_cast<float>(sz.x) * 0.5f,
                                            static_cast<float>(sz.y) * 0.5f));
        rewardSprite.setScale(sf::Vector2f(44.f / static_cast<float>(sz.x),
                                           44.f / static_cast<float>(sz.y)));
        rewardSprite.setPosition(sf::Vector2f(cx, cy));
        window.draw(rewardSprite);
        return;
    }

    // soft shadow under the feet
    sf::CircleShape shadow(14.f, 24);
    shadow.setOrigin(sf::Vector2f(14.f, 14.f));
    shadow.setScale(sf::Vector2f(1.f, 0.32f));
    shadow.setFillColor(sf::Color(0, 0, 0, 90));
    shadow.setPosition(sf::Vector2f(cx, renderPos.y + kTile - 3.f));
    window.draw(shadow);

    sf::Vector2u sz = texture->getSize();
    if (sz.x == 0 || sz.y == 0) return;

    float sx = kTile / static_cast<float>(sz.x);
    float sy = kTile / static_cast<float>(sz.y);
    sprite.setOrigin(sf::Vector2f(static_cast<float>(sz.x) * 0.5f, static_cast<float>(sz.y) * 0.5f));
    sprite.setScale(sf::Vector2f(facingRight ? sx : -sx, sy));
    sprite.setPosition(sf::Vector2f(cx, cy));

    unsigned char alpha = 255;
    if (flickerTimer > 0.f) {
        alpha = (static_cast<int>(flickerTimer * 16.f) % 2 == 0) ? 100 : 255;
    }
    sprite.setColor(sf::Color(255, 255, 255, alpha));
    window.draw(sprite);
}