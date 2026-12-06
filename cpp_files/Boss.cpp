#include "Boss.hpp"
#include "Level.hpp"
#include "Player.hpp"
#include "Obstacle.hpp"
#include <cstdlib>
#include <cstdint>


Boss::Boss(Position pos,
           const sf::Texture& normalHeadTex,
           const sf::Texture* fireHeadTex,
           const sf::Texture* hitHeadTex,
           const sf::Texture* bodyTex,
           const sf::Texture* flameTex,
           int hp,
           bool randomEntries,
           const sf::Texture* explodeTex)
    : Enemy(pos, normalHeadTex, -1),
      lives(hp),
      maxLives(hp),
      state(BossState::UNDERGROUND),
      currentEntryIndex(0),
      randomEntryOrder(randomEntries),
      baseX(pos.x),
      baseY(pos.y),
      emergeTargetY(pos.y - 1),
      currentHeadY(pos.y + 1),
      ceilingY(pos.y),
      stateTimer(0.f),
      moveStepTimer(0.f),
      hitFlickerTimer(0.f),
      isDying(false),
      defeatTimer(0.f),
      flameReach(5),
      pendingCeilingRockSpawn(false),
      headNormalTexture(&normalHeadTex),
      headFireTexture(fireHeadTex),
      headHitTexture(hitHeadTex),
      bodyTexture(bodyTex),
      flameTexture(flameTex),
      explodeTexture(explodeTex) {
    entryPoints.push_back(pos);
}

void Boss::setEntryPoints(const std::vector<Position>& points, const Level* level) {
    if (points.empty()) return;
    entryPoints = points;
    currentEntryIndex = 0;
    pendingCeilingRockSpawn = false;
    isDying = false;
    defeatTimer = 0.f;
    state = BossState::UNDERGROUND;
    stateTimer = 0.f;
    moveStepTimer = 0.f;
    applyEntryPoint(0, level);
}

void Boss::applyEntryPoint(size_t index, const Level* level) {
    if (entryPoints.empty()) return;
    currentEntryIndex = index % entryPoints.size();
    Position chosen = entryPoints[currentEntryIndex];

    baseX = chosen.x;
    baseY = chosen.y;
    ceilingY = level ? findCeilingY(*level) : baseY;
    emergeTargetY = (baseY - 1 >= ceilingY) ? (baseY - 1) : ceilingY;
    currentHeadY = baseY + 1;
    position = Position(baseX, baseY);
    pendingCeilingRockSpawn = false;
}

void Boss::advanceToNextEntryPoint(const Level& level) {
    size_t nextIdx = currentEntryIndex;
    if (entryPoints.size() > 1) {
        if (randomEntryOrder) {
            size_t candidate = static_cast<size_t>(std::rand()) % entryPoints.size();
            if (candidate == currentEntryIndex) {
                candidate = (currentEntryIndex + 1) % entryPoints.size();
            }
            nextIdx = candidate;
        } else {
            nextIdx = (currentEntryIndex + 1) % entryPoints.size();
        }
    }
    applyEntryPoint(nextIdx, &level);
    state = BossState::UNDERGROUND;
    stateTimer = 0.f;
    moveStepTimer = 0.f;
}

int Boss::getLives() const {
    return lives;
}

int Boss::getMaxLives() const {
    return maxLives;
}

bool Boss::shouldSpawnCeilingRock() const {
    return active && !isDying && pendingCeilingRockSpawn;
}

void Boss::consumeCeilingRockSpawn() {
    pendingCeilingRockSpawn = false;
}

bool Boss::isRetracting() const {
    return active && !isDying && state == BossState::RETRACTING;
}

bool Boss::isVisibleAboveGround() const {
    if (!active) return false;
    if (isDying) return true;
    return state != BossState::UNDERGROUND && currentHeadY <= baseY;
}

bool Boss::isVulnerableToRock() const {
    return active && !isDying && (state == BossState::EMERGING ||
                                  state == BossState::EMERGED_PAUSE ||
                                  state == BossState::SHOOTING_UP ||
                                  state == BossState::AT_CEILING);
}

bool Boss::isAtBaseTile(int x, int y) const {
    if (!active || isDying || x != baseX) return false;
    return (y == baseY || y == emergeTargetY);
}

bool Boss::occupiesTile(int x, int y) const {
    if (!active || isDying || state == BossState::UNDERGROUND || x != baseX) return false;
    return (y >= currentHeadY && y <= baseY);
}

void Boss::takeDamage(int dmg) {
    if (!active || isDying || lives <= 0) return;
    lives -= dmg;
    hitFlickerTimer = 0.8f;
    if (lives <= 0) {
        lives = 0;
        isDying = true;
        defeatTimer = 2.5f;
        pendingCeilingRockSpawn = false;
    }
}

int Boss::findCeilingY(const Level& level) const {
    int topY = baseY;
    while (topY - 1 >= 0 && level.getTile(baseX, topY - 1) != 'W') {
        topY--;
    }
    return topY;
}

void Boss::destroyStonesInColumn(Level& level, int topY, int bottomY) {
    for (GameObject* obj : level.getObjects()) {
        if (obj && obj != this && obj->isActive()) {
            if (Stone* stone = dynamic_cast<Stone*>(obj)) {
                Position sPos = stone->getPosition();
                if (sPos.x == baseX && sPos.y >= topY && sPos.y <= bottomY) {
                    stone->setActive(false);
                }
            }
        }
    }
}

void Boss::checkColumnPlayerHit(Level& level, int topY, int bottomY) {
    Player* plyr = level.getPlayer();
    if (!plyr || plyr->isFlickering()) return;

    Position pPos = plyr->getPosition();
    if (pPos.x == baseX && pPos.y >= topY && pPos.y <= bottomY) {
        plyr->onHitByHazard(level);
    }
}

void Boss::checkHorizontalFlameHit(Level& level) {
    Player* plyr = level.getPlayer();
    if (!plyr || plyr->isFlickering()) return;

    Position pPos = plyr->getPosition();
    if (pPos.y != currentHeadY) return;

    int dirs[2] = { -1, 1 };
    for (int dx : dirs) {
        for (int i = 1; i <= flameReach; ++i) {
            int fx = baseX + dx * i;
            if (fx < 0 || fx >= level.getWidth() || !level.isWalkable(fx, currentHeadY)) {
                break;
            }
            if (pPos.x == fx) {
                plyr->onHitByHazard(level);
                return;
            }
        }
    }
}

void Boss::configureUpwardSprite(sf::Sprite& targetSprite, const sf::Texture& tex, float centerX, float centerY, sf::Color tint) const {
    targetSprite.setTexture(tex, true);
    sf::Vector2u sz = tex.getSize();
    if (sz.x > 0 && sz.y > 0) {
        float w = static_cast<float>(sz.x);
        float h = static_cast<float>(sz.y);
        targetSprite.setOrigin(sf::Vector2f(w * 0.5f, h * 0.5f));
        targetSprite.setScale(sf::Vector2f(40.f / h, 40.f / w));
    }
    targetSprite.setRotation(sf::degrees(-90.f));
    targetSprite.setPosition(sf::Vector2f(centerX, centerY));
    targetSprite.setColor(tint);
}

void Boss::update(float dt, Level& level) {
    if (!active) return;

    if (isDying) {
        defeatTimer -= dt;
        if (defeatTimer <= 0.f) {
            defeatTimer = 0.f;
            isDying = false;
            active = false;
        }
        return;
    }

    if (hitFlickerTimer > 0.f) {
        hitFlickerTimer -= dt;
        if (hitFlickerTimer < 0.f) hitFlickerTimer = 0.f;
    }

    ceilingY = findCeilingY(level);
    emergeTargetY = (baseY - 1 >= ceilingY) ? (baseY - 1) : ceilingY;

    if (state == BossState::UNDERGROUND) {
        currentHeadY = baseY + 1;
        position = Position(baseX, baseY);

        stateTimer += dt;
        if (stateTimer >= 1.0f) {
            stateTimer = 0.f;
            moveStepTimer = 0.f;
            currentHeadY = baseY;
            destroyStonesInColumn(level, baseY, baseY);
            checkColumnPlayerHit(level, baseY, baseY);
            state = BossState::EMERGING;
        }
    } else if (state == BossState::EMERGING) {
        destroyStonesInColumn(level, currentHeadY, baseY);
        checkColumnPlayerHit(level, currentHeadY, baseY);

        moveStepTimer += dt;
        if (moveStepTimer >= 0.14f) {
            moveStepTimer = 0.f;
            if (currentHeadY > emergeTargetY) {
                currentHeadY--;
                position = Position(baseX, currentHeadY);
                destroyStonesInColumn(level, currentHeadY, baseY);
                checkColumnPlayerHit(level, currentHeadY, baseY);
            } else {
                state = BossState::EMERGED_PAUSE;
                stateTimer = 0.f;
            }
        }
    } else if (state == BossState::EMERGED_PAUSE) {
        currentHeadY = emergeTargetY;
        position = Position(baseX, currentHeadY);
        checkColumnPlayerHit(level, currentHeadY, baseY);

        stateTimer += dt;
        if (stateTimer >= 1.5f) {
            stateTimer = 0.f;
            moveStepTimer = 0.f;
            state = BossState::SHOOTING_UP;
        }
    } else if (state == BossState::SHOOTING_UP) {
        bool hitStone = false;
        for (GameObject* obj : level.getObjects()) {
            if (obj && obj != this && obj->isActive()) {
                if (Stone* stone = dynamic_cast<Stone*>(obj)) {
                    Position sPos = stone->getPosition();
                    if (sPos.x == baseX && sPos.y >= currentHeadY && sPos.y <= baseY) {
                        stone->setActive(false);
                        hitStone = true;
                    }
                }
            }
        }

        if (hitStone) {
            takeDamage(1);
            if (isDying || !active) return;
            state = BossState::RETRACTING;
            stateTimer = 0.f;
            moveStepTimer = 0.f;
            pendingCeilingRockSpawn = true;
            return;
        }

        checkColumnPlayerHit(level, currentHeadY, baseY);

        moveStepTimer += dt;
        if (moveStepTimer >= 0.045f) {
            moveStepTimer = 0.f;
            if (currentHeadY > ceilingY) {
                currentHeadY--;
                position = Position(baseX, currentHeadY);

                for (GameObject* obj : level.getObjects()) {
                    if (obj && obj != this && obj->isActive()) {
                        if (Stone* stone = dynamic_cast<Stone*>(obj)) {
                            Position sPos = stone->getPosition();
                            if (sPos.x == baseX && sPos.y >= currentHeadY && sPos.y <= baseY) {
                                stone->setActive(false);
                                hitStone = true;
                            }
                        }
                    }
                }

                if (hitStone) {
                    takeDamage(1);
                    if (isDying || !active) return;
                    state = BossState::RETRACTING;
                    stateTimer = 0.f;
                    moveStepTimer = 0.f;
                    pendingCeilingRockSpawn = true;
                    return;
                }

                checkColumnPlayerHit(level, currentHeadY, baseY);
            } else {
                state = BossState::AT_CEILING;
                stateTimer = 0.f;
            }
        }
    } else if (state == BossState::AT_CEILING) {
        currentHeadY = ceilingY;
        position = Position(baseX, currentHeadY);

        checkColumnPlayerHit(level, currentHeadY, baseY);
        checkHorizontalFlameHit(level);

        stateTimer += dt;
        if (stateTimer >= 2.0f) {
            stateTimer = 0.f;
            moveStepTimer = 0.f;
            state = BossState::RETRACTING;
            pendingCeilingRockSpawn = true;
        }
    } else if (state == BossState::RETRACTING) {
        checkColumnPlayerHit(level, currentHeadY, baseY);

        moveStepTimer += dt;
        if (moveStepTimer >= 0.06f) {
            moveStepTimer = 0.f;
            if (currentHeadY < baseY) {
                currentHeadY++;
                position = Position(baseX, currentHeadY);
            } else {
                advanceToNextEntryPoint(level);
            }
        }
    }
}

void Boss::render(sf::RenderWindow& window) {
    if (!isVisibleAboveGround()) return;

    if (isDying) {
        bool visibleFrame = (static_cast<int>(defeatTimer * 16.f) % 2) == 0;
        if (!visibleFrame) return;

        float cx = static_cast<float>(baseX * 40) + 20.f;
        float cy = static_cast<float>(position.y * 40) + 20.f;

        if (explodeTexture && explodeTexture->getSize().x > 0 && explodeTexture->getSize().y > 0) {
            sf::Sprite expSprite(*explodeTexture);
            sf::Vector2u sz = explodeTexture->getSize();
            expSprite.setOrigin(sf::Vector2f(static_cast<float>(sz.x) * 0.5f, static_cast<float>(sz.y) * 0.5f));
            expSprite.setScale(sf::Vector2f(56.f / static_cast<float>(sz.x), 56.f / static_cast<float>(sz.y)));
            expSprite.setPosition(sf::Vector2f(cx, cy));
            window.draw(expSprite);
        } else {
            sf::CircleShape boom(24.f);
            boom.setOrigin(sf::Vector2f(24.f, 24.f));
            boom.setFillColor(sf::Color(255, 130, 20));
            boom.setPosition(sf::Vector2f(cx, cy));
            window.draw(boom);
        }
        return;
    }

    std::uint8_t alpha = 255;
    if (hitFlickerTimer > 0.f) {
        alpha = (static_cast<int>(hitFlickerTimer * 16.f) % 2 == 0) ? 100 : 255;
    }

    for (int y = baseY; y > currentHeadY; --y) {
        float cx = static_cast<float>(baseX * 40) + 20.f;
        float cy = static_cast<float>(y * 40) + 20.f;

        if (bodyTexture && bodyTexture->getSize().x > 0 && bodyTexture->getSize().y > 0) {
            sf::Sprite bodySeg(*bodyTexture);
            configureUpwardSprite(bodySeg, *bodyTexture, cx, cy, sf::Color(255, 255, 255, alpha));
            window.draw(bodySeg);
        } else {
            sf::RectangleShape fallbackSeg(sf::Vector2f(32.f, 40.f));
            fallbackSeg.setFillColor(sf::Color(150, 25, 25, alpha));
            fallbackSeg.setPosition(sf::Vector2f(static_cast<float>(baseX * 40 + 4), static_cast<float>(y * 40)));
            window.draw(fallbackSeg);
        }
    }

    const sf::Texture* activeHeadTex = headNormalTexture;
    if (hitFlickerTimer > 0.f && headHitTexture && headHitTexture->getSize().x > 0) {
        activeHeadTex = headHitTexture;
    } else if (state == BossState::AT_CEILING && headFireTexture && headFireTexture->getSize().x > 0) {
        activeHeadTex = headFireTexture;
    }

    if (activeHeadTex && activeHeadTex->getSize().x > 0 && activeHeadTex->getSize().y > 0) {
        float hx = static_cast<float>(baseX * 40) + 20.f;
        float hy = static_cast<float>(currentHeadY * 40) + 20.f;
        sf::Color tint = ((state == BossState::EMERGING || state == BossState::EMERGED_PAUSE) && hitFlickerTimer <= 0.f)
            ? sf::Color(255, 245, 210, alpha)
            : sf::Color(255, 255, 255, alpha);
        configureUpwardSprite(sprite, *activeHeadTex, hx, hy, tint);
        window.draw(sprite);
    }

    if (state == BossState::AT_CEILING) {
        int dirs[2] = { -1, 1 };
        for (int dx : dirs) {
            for (int i = 1; i <= flameReach; ++i) {
                int fx = baseX + dx * i;
                int fy = currentHeadY;
                if (fx < 0 || fx >= 200) break;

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
                    block.setFillColor(sf::Color(255, 95, 15, 220));
                    block.setPosition(sf::Vector2f(px + 2.f, py + 6.f));
                    window.draw(block);
                }
            }
        }
    }
}