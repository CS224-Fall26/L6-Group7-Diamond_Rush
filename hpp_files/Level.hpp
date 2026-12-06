#ifndef LEVEL_HPP
#define LEVEL_HPP

#include "Player.hpp"
#include "GameObject.hpp"
#include "ExitDoor.hpp"
#include <vector>
#include <string>

/*
=== Level ===
-> Holds everything about one maze: its tile layout, objects, exit door and completion rules
-> Owns the objects added to it (deletes them in its destructor); only links to the Player

-> Public functions <-
    -> Level: constructor that stores the level number, gem goal, player, exit door and map layout
    -> ~Level: destructor that deletes every object in the level
    -> addObject: adds a game object (gem, key, snake, stone etc.) to the level
    -> getObjects: gives read access to all objects in the level
    -> getPlayer: returns the player linked to this level
    -> isBossLevel / setBossLevel: check or change whether this is a boss level
    -> areAllBossesDefeated: true only if a boss exists and every boss is no longer active
    -> incrementSnakesCrushed / getSnakesCrushedCount: count the snakes crushed by stones
    -> isWalkable: checks if a tile can be walked on (blocks walls, rocks, fire and a locked exit door)
    -> getTile / setTile: read or change one character of the layout (out of bounds counts as a wall)
    -> getWidth / getHeight: size of the maze in tiles
    -> getGemGoal: gems needed to finish the level
    -> checkCompletion: checks the gem goal and key / boss condition, and unlocks the exit door
    -> getExitDoor: returns the exit door of the level
*/

class Level {
private:
    int levelNumber;
    int gemGoal;
    bool isComplete;
    bool bossLevel;
    int snakesCrushedCount;
    std::vector<GameObject*> objects;
    Player* player;
    ExitDoor exitDoor;
    std::vector<std::string> layout;

public:
    Level(int num, int goal, Player* plyr, Position exitPos, const std::vector<std::string>& mapLayout, const sf::Texture& closedTex, const sf::Texture& openTex, bool isBoss = false);
    ~Level();

    void addObject(GameObject* obj);
    const std::vector<GameObject*>& getObjects() const;
    Player* getPlayer() const;

    bool isBossLevel() const;
    void setBossLevel(bool val);
    bool areAllBossesDefeated() const;

    void incrementSnakesCrushed();
    int getSnakesCrushedCount() const;

    bool isWalkable(Position pos) const;
    bool isWalkable(int x, int y) const;

    char getTile(int x, int y) const;
    void setTile(int x, int y, char tile);

    int getWidth() const;
    int getHeight() const;

    int getGemGoal() const;

    bool checkCompletion();
    ExitDoor& getExitDoor();
};

#endif