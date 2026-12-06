#ifndef GAME_MANAGER_HPP
#define GAME_MANAGER_HPP

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>
#include "Position.hpp"
#include "Player.hpp"
#include "Level.hpp"
#include "Gem.hpp"
#include "Customization.hpp"
#include "MusicPlayer.hpp"
#include "HealthBar.hpp"
#include "UtilityBelt.hpp"

/*
=== Game_Manager ===
-> Ultimate standalone class which controls everything (window, states, levels, menus, HUD)
-> Owns the Player, the current Level and the helper classes (Customization, HealthBar, UtilityBelt, MusicPlayer)

-> Private functions <-
    Setup
    -> initFonts: loads the text and title fonts
    -> loadTexture: loads one texture from file and optionally prints an error if it fails
    -> loadTextures: loads every picture the game needs (walls, snake, rocks, keys, door etc.)
    -> readTwoNumbers: reads two numbers out of a line of text (used when parsing level files)
    -> hasLevelFile: checks if a level file exists on disk
    -> buildLoadingPath: creates the path of tiles animated on the loading screen
    -> populateLevelObjects: reads the map layout and creates the gems, keys, enemies and obstacles
    -> initLevel: builds a level (normal, bonus or boss) and resets the player and counters
    -> startLevelWithLoading: switches to the loading screen, then starts the level when it finishes

    Gameplay
    -> handleEvents: processes keyboard, mouse and window events for the current state
    -> update: updates everything for one frame depending on the current state
    -> render: draws the screen for the current state
    -> handleCollisions: checks the player against gems, keys, hazards, checkpoints and the exit door
    -> processMovementInput: turns the buffered key press into a player step
    -> clampCamera: keeps the camera inside the edges of the level
    -> bankGems: pays the gems collected in this run into the gem wallet and returns the amount
    -> triggerGameOver: switches to the game over state
    -> goToMainMenu: resets the game and returns to the welcome menu
    -> showToast: shows a short pop-up message for a few seconds
    -> updateMusic: plays the right song for the current state
    -> cycleIndex: moves a menu selection up or down and wraps around at the ends
    -> giveOutfitToPlayer: applies the outfit chosen in the shop to the player

    Menu actions
    -> activateMenuItem: runs the action of the selected main menu button
    -> activatePauseItem: runs the action of the selected pause menu button
    -> activateEndItem: runs the action of the selected game over / level complete button
    -> activateDevItem: runs the action of the selected developer level select button
    -> customizeConfirm: buys or equips the selected outfit in the customize screen
    -> updateHover: highlights the button under the mouse
    -> handleClick: handles a mouse click on the buttons of the current screen

    Drawing
    -> renderMenu / renderHowToPlay / renderCustomize: draw the welcome, instructions and outfit shop screens
    -> renderDevLogin / renderDevSelect: draw the developer password and level select screens
    -> renderLoading: draws the loading screen with the walking path animation
    -> renderWorld: draws the maze, objects, player and exit door using the camera
    -> renderHud: draws the HUD, including the utility belt, on top of the world
    -> renderPauseOverlay: draws the dimmed pause menu over the game
    -> renderGameOver / renderLevelComplete: draw the end screens
    -> renderToast: draws the pop-up message
    -> drawWallet: draws the gem wallet total
    -> drawCurrencyIcon: draws the small gem currency icon
    -> drawKeyCap: draws a keyboard key label for the controls guide

-> Public functions <-
    -> Game_Manager: constructor that creates the window, loads fonts, textures and music and opens the menu
    -> ~Game_Manager: destructor that deletes the player and the current level
    -> run: the main game loop (events -> update -> render) called from main
*/

enum class GameState {
    WELCOME_MENU,
    HOW_TO_PLAY,
    CUSTOMIZE,
    DEV_LOGIN,
    DEV_LEVEL_SELECT,
    LOADING_SCREEN,
    PLAYING,
    PAUSED,
    GAME_OVER,
    LEVEL_COMPLETE
};

class Game_Manager {
public:
    Game_Manager();
    ~Game_Manager();

    void run();

private:
    // ---- core state ----
    sf::RenderWindow window;
    GameState currentState;
    GameState nextStateAfterLoading;
    bool musicEnabled;

    int currentLevelIndex;
    int maxStandardLevels;
    int currentGemGoal;
    bool isBonusLevel;
    bool bonusLevelUnlocked;
    std::string bonusLevelFile;
    bool isBossLevel;
    std::string bossLevelFile;
    bool bossCeilingRockSpawned;
    std::vector<Position> bossRockSpawnPoints;

    // ---- developer screen ----
    std::string devPasswordInput;
    std::string devStatusMessage;

    // ---- fonts and pictures ----
    sf::Font font;
    sf::Font titleFont;
    sf::Texture wallTexture, vinesTexture;
    sf::Texture snakeTexture;
    sf::Texture anacondaHeadTexture, anacondaHeadFireTexture, anacondaHeadHitTexture;
    sf::Texture anacondaBodyTexture, anacondaExplodeTexture;
    sf::Texture rockTexture, chestTexture, chestOpenTexture;
    sf::Texture gemTexture, yellowKeyTexture, blueKeyTexture;
    sf::Texture exitDoorClosedTexture, exitDoorOpenTexture;
    sf::Texture checkpointTexture, flamethrowerTexture, flameTexture;

    // ---- extra classes ----
    Customization customization;   // outfit shop + gem wallet
    HealthBar healthBar;           // the health pictures (the belt only links to it)
    UtilityBelt utilityBelt;       // bottom strip: lives, gems and keys found
    MusicPlayer musicPlayer;       // background songs

    // ---- counters for the current maze (shown in the HUD) ----
    int gemsInLevel;
    int gemsFoundInLevel;
    int yellowKeysInLevel;
    int yellowKeysFound;
    int blueKeysInLevel;
    int blueKeysFound;

    // ---- gem wallet bookkeeping ----
    int gemsBanked;          // gems from this run that were already paid into the wallet
    int gemsAtLevelStart;    // used by "try again"
    int livesAtLevelStart;
    int lastBankAmount;      // shown on the game over / complete screens

    // ---- loading screen ----
    std::vector<Position> loadingPath;
    sf::Clock loadingClock;
    float loadingDuration;
    size_t loadingPathIndex;
    float loadingStepTimer;
    bool showingLevelStarting;
    float levelStartingTimer;

    // ---- menu state ----
    float uiTime;
    int menuIndex;
    int pauseIndex;
    int endIndex;
    int devIndex;
    int customIndex;
    std::string customMessage;
    float customMessageTimer;
    std::string toastMessage;
    float toastTimer;

    // ---- input and camera ----
    int bufferedDir;         // 0 none, 1 up, 2 down, 3 left, 4 right (set by a key PRESS only)
    float bufferTimer;
    sf::Vector2f cameraPos;
    sf::View menuView;       // shows the menu "paper" inside the small window

    Player* player;
    Level* currentLevel;

    // ---- setup ----
    void initFonts();
    bool loadTexture(sf::Texture& texture, const std::string& file, bool printError);
    void loadTextures();
    void readTwoNumbers(const std::string& text, int& first, int& second);
    bool hasLevelFile(const std::string& filename) const;
    void buildLoadingPath();
    void populateLevelObjects(const std::vector<std::string>& layout);
    void initLevel(int levelIdx, bool bonusMode, bool bossMode, bool retry = false);
    void startLevelWithLoading(int levelIdx, bool bonusMode, bool bossMode, bool retry = false);

    // ---- gameplay ----
    void handleEvents();
    void update(float dt);
    void render();
    void handleCollisions();
    void processMovementInput(float dt);
    sf::Vector2f clampCamera(sf::Vector2f c) const;
    int bankGems();
    void triggerGameOver();
    void goToMainMenu();
    void showToast(const std::string& msg, float seconds = 2.5f);
    void updateMusic();
    int cycleIndex(int index, int count, int change);
    void giveOutfitToPlayer();

    // ---- menu actions ----
    void activateMenuItem(int index);
    void activatePauseItem(int index);
    void activateEndItem(int index);
    void activateDevItem(int index);
    void customizeConfirm();
    void updateHover(sf::Vector2f p);
    void handleClick(sf::Vector2f p);

    // ---- drawing ----
    void renderMenu();
    void renderHowToPlay();
    void renderCustomize();
    void renderDevLogin();
    void renderDevSelect();
    void renderLoading();
    void renderWorld();
    void renderHud();
    void renderPauseOverlay();
    void renderGameOver();
    void renderLevelComplete();
    void renderToast();
    void drawWallet();
    void drawCurrencyIcon(float cx, float cy, float size);
    void drawKeyCap(const std::string& label, float x, float y, float& widthUsed);
};

#endif