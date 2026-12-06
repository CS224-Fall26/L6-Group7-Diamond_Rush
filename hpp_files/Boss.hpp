#ifndef BOSS_HPP
#define BOSS_HPP

#include "Enemy.hpp"
#include <SFML/Graphics.hpp>
#include <vector>

class Level;

/*
=== Boss Class ===
-> Inherits from Enemy.
-> Giant Anaconda boss in the Boss lair level

=== Constructor ===
-> Boss: Initializes it's attributes and calls it's parent constructor

=== Getters ===
-> findCeilingY: Get coordinate of topMost ceiling where the Wall tile is
-> getLives: return current lives of Boss
-> getMaxLives: return max lives of Boss
-> shouldSpawnCeilingRock: returns bool if rock should spawn or not
-> isRetracting: returns bool if Boss is retracting back to it's lair
-> isVisibleAboveGround: returns bool if boss is appearning at base of maze
-> isAtBaseTile: returns bool (checked by obstacle class's child to see if stone will deal damage)
-> occupiedTile: returns bool (checked by obstacle class's child to see if a stone is blocked by a boss
    or another tile)

=== Setters/Helpers(private/public) ===
-> applyEntryPoint: calculates next position of the Boss as it advances to the next Entry point.
    -> Calculates position, vertical emergence and head location
-> advanceToNextEntryPoint: advances to next location according to if it's selected in order or randomly
-> destroyStonesInColumn: helper functions used to destroy stones that are in columns
-> checkColumnPlayerHit: function used to check if Boss's body thats shooting up hit player or no
-> checkHorizontalFlameHit: is flame from Boss hit by player, then player loses a life
-> configureUpwardsSprite: create and generate the gui sprite to create the Boss's body
-> setEntryPoints: sets initial entry point after which the game boss functionality starts
-> consumeCeilingRockSpawn: to establish the rockspawn bool to false when a rock has been spawned.
    -> basically prevent rocks from spawning again and again every frame
-> takeDamage: decrement boss's life by 1
-> update: main functionality of boss from which each state has it's own condition checking for stone hit
    and player hit, and if flame hit the player after Boss has emerged fully till ceiling
-> render: render the snakes body at each state
*/

enum class BossState {
    UNDERGROUND,
    EMERGING,
    EMERGED_PAUSE,
    SHOOTING_UP,
    AT_CEILING,
    RETRACTING
};

class Boss : public Enemy {
private:
    int lives;
    int maxLives;
    BossState state;

    std::vector<Position> entryPoints;
    size_t currentEntryIndex;
    bool randomEntryOrder;

    int baseX;
    int baseY;
    int emergeTargetY;
    int currentHeadY;
    int ceilingY;

    float stateTimer;
    float moveStepTimer;
    float hitFlickerTimer;
    bool isDying;
    float defeatTimer;
    int flameReach;
    bool pendingCeilingRockSpawn;

    const sf::Texture* headNormalTexture;
    const sf::Texture* headFireTexture;
    const sf::Texture* headHitTexture;
    const sf::Texture* bodyTexture;
    const sf::Texture* flameTexture;
    const sf::Texture* explodeTexture;

    void applyEntryPoint(size_t index, const Level* level = nullptr);
    void advanceToNextEntryPoint(const Level& level);
    int findCeilingY(const Level& level) const;
    void destroyStonesInColumn(Level& level, int topY, int bottomY);
    void checkColumnPlayerHit(Level& level, int topY, int bottomY);
    void checkHorizontalFlameHit(Level& level);
    void configureUpwardSprite(sf::Sprite& targetSprite, const sf::Texture& tex, float centerX, float centerY, sf::Color tint) const;

public:
    Boss(Position pos,
         const sf::Texture& normalHeadTex,
         const sf::Texture* fireHeadTex = nullptr,
         const sf::Texture* hitHeadTex = nullptr,
         const sf::Texture* bodyTex = nullptr,
         const sf::Texture* flameTex = nullptr,
         int hp = 3,
         bool randomEntries = false,
         const sf::Texture* explodeTex = nullptr);

    void setEntryPoints(const std::vector<Position>& points, const Level* level = nullptr);

    int getLives() const;
    int getMaxLives() const;

    bool shouldSpawnCeilingRock() const;
    void consumeCeilingRockSpawn();

    bool isRetracting() const;
    bool isVisibleAboveGround() const;
    bool isVulnerableToRock() const;
    bool isAtBaseTile(int x, int y) const;
    bool occupiesTile(int x, int y) const;

    void takeDamage(int dmg = 1);

    void update(float dt, Level& level) override;
    void render(sf::RenderWindow& window) override;
};

#endif