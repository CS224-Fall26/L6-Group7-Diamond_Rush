#include "Game_Manager.hpp"
#include "UI.hpp"
#include "Snake.hpp"
#include "Boss.hpp"
#include "Obstacle.hpp"
#include "Checkpoint.hpp"
#include "Flamethrower.hpp"
#include "Gem.hpp"
#include "YellowKey.hpp"
#include "BlueKey.hpp"
#include <cmath>
#include <fstream>
#include <iostream>

const char* DEV_DOMAIN_PASSWORD = "I_Love_DR";   // password for the developer screen
const int CHEST_GEM_REWARD = 5;                  // gems inside a gem chest
/* 
As code is long therefore boundary made to establish sections

>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<
->  Construction / setup
>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<
*/ 
Game_Manager::Game_Manager()
    : window(sf::VideoMode(sf::Vector2u(static_cast<unsigned int>(UI::SCREEN_WIDTH), static_cast<unsigned int>(UI::SCREEN_HEIGHT))),
             "Diamond Rush - Angkor Wat", sf::Style::Titlebar | sf::Style::Close),
      currentState(GameState::WELCOME_MENU),
      nextStateAfterLoading(GameState::PLAYING),
      musicEnabled(true),
      currentLevelIndex(0),
      maxStandardLevels(3),
      currentGemGoal(10),
      isBonusLevel(false),
      bonusLevelUnlocked(false),
      bonusLevelFile("Levels/bonus.txt"),
      isBossLevel(false),
      bossLevelFile("Levels/boss.txt"),
      bossCeilingRockSpawned(false),
      devPasswordInput(""),
      devStatusMessage(""),
      utilityBelt(Position(0, 0), gemTexture),
      gemsInLevel(0),
      gemsFoundInLevel(0),
      yellowKeysInLevel(0),
      yellowKeysFound(0),
      blueKeysInLevel(0),
      blueKeysFound(0),
      gemsBanked(0),
      gemsAtLevelStart(0),
      livesAtLevelStart(3),
      lastBankAmount(0),
      loadingDuration(2.0f),
      loadingPathIndex(0),
      loadingStepTimer(0.f),
      showingLevelStarting(false),
      levelStartingTimer(0.f),
      uiTime(0.f),
      menuIndex(0),
      pauseIndex(0),
      endIndex(0),
      devIndex(0),
      customIndex(0),
      customMessage(""),
      customMessageTimer(0.f),
      toastMessage(""),
      toastTimer(0.f),
      bufferedDir(0),
      bufferTimer(0.f),
      cameraPos(UI::SCREEN_WIDTH * 0.5f, UI::SCREEN_HEIGHT * 0.5f),
      player(nullptr),
      currentLevel(nullptr) {
    window.setFramerateLimit(60);
    window.setKeyRepeatEnabled(false);
    initFonts();
    loadTextures();
    customization.loadTextures();
    healthBar.loadImages();

    // The belt only links to these things; it does not own them
    utilityBelt.setHealthBar(healthBar);
    utilityBelt.setIcons(gemTexture, yellowKeyTexture, blueKeyTexture);
    utilityBelt.setFont(font);

    // The menus are drawn on an 800 x 533 "paper"; this view fits it into the 600 x 400 window
    menuView.setSize(sf::Vector2f(UI::MENU_WIDTH, UI::MENU_WIDTH * UI::SCREEN_HEIGHT / UI::SCREEN_WIDTH));
    menuView.setCenter(sf::Vector2f(UI::MENU_WIDTH * 0.5f, UI::MENU_HEIGHT * 0.5f));
    customIndex = customization.getEquippedIndex();
}

Game_Manager::~Game_Manager() {
    delete currentLevel;
    delete player;
}

void Game_Manager::initFonts() {
    const char* bodyFonts[] = {
        "C:\\Windows\\Fonts\\georgia.ttf",
        "C:\\Windows\\Fonts\\arial.ttf",
        "/System/Library/Fonts/Supplemental/Georgia.ttf",
        "/System/Library/Fonts/Supplemental/Arial.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSerif.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "Picture/font.ttf"
    };
    const char* headFonts[] = {
        "C:\\Windows\\Fonts\\georgiab.ttf",
        "C:\\Windows\\Fonts\\arialbd.ttf",
        "/System/Library/Fonts/Supplemental/Georgia Bold.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
        "Picture/title_font.ttf"
    };

    bool bodyOk = false;
    for (const char* path : bodyFonts) {
        if (font.openFromFile(path)) { bodyOk = true; break; }
    }
    if (!bodyOk) std::cerr << "Warning: no usable body font found (put one at Picture/font.ttf)\n";

    bool headOk = false;
    for (const char* path : headFonts) {
        if (titleFont.openFromFile(path)) { headOk = true; break; }
    }
    if (!headOk) {
        titleFont = font;   // fall back to the body font
    }
}

// Loads one picture from disk. Returns false if the file is missing.
bool Game_Manager::loadTexture(sf::Texture& texture, const std::string& file, bool printError) {
    if (!texture.loadFromFile(file)) {
        if (printError) std::cerr << "Failed to load " << file << "\n";
        return false;
    }
    // Big pictures get smoothed so they don't flicker when shrunk to tile size
    if (texture.getSize().x > 64) {
        texture.setSmooth(true);
    }
    return true;
}

void Game_Manager::loadTextures() {
    loadTexture(wallTexture, "Picture/wall.jpeg", true);
    loadTexture(vinesTexture, "Picture/vines.jpg", true);
    loadTexture(snakeTexture, "Picture/snake.png", true);

    // The anaconda pictures fall back to simpler ones if a file is missing
    if (!loadTexture(anacondaHeadTexture, "Picture/anaconda_head.png", false)) anacondaHeadTexture = snakeTexture;
    if (!loadTexture(anacondaHeadFireTexture, "Picture/anaconda_head_fire.png", false)) anacondaHeadFireTexture = anacondaHeadTexture;
    if (!loadTexture(anacondaHeadHitTexture, "Picture/anaconda_head_hit.png", false)) anacondaHeadHitTexture = anacondaHeadTexture;
    if (!loadTexture(anacondaBodyTexture, "Picture/anaconda_body.png", false)) anacondaBodyTexture = anacondaHeadTexture;
    loadTexture(anacondaExplodeTexture, "Picture/anaconda_explode.png", true);

    loadTexture(rockTexture, "Picture/rock.png", true);
    loadTexture(chestTexture, "Picture/chest.png", true);
    loadTexture(chestOpenTexture, "Picture/open_chest.png", true);
    loadTexture(gemTexture, "Picture/gems.png", true);
    loadTexture(yellowKeyTexture, "Picture/yellow_key.png", true);
    loadTexture(blueKeyTexture, "Picture/blue_key.png", true);
    loadTexture(exitDoorClosedTexture, "Picture/exit_doorclosed.jpeg", true);
    loadTexture(exitDoorOpenTexture, "Picture/exit_dooropen.jpeg", true);
    loadTexture(checkpointTexture, "Picture/checkpoint.png", true);
    loadTexture(flamethrowerTexture, "Picture/flamethrower.png", true);
    loadTexture(flameTexture, "Picture/fire.png", true);
}

// Reads two whole numbers from text like "12 34" (used for START= and EXIT= lines)
void Game_Manager::readTwoNumbers(const std::string& text, int& first, int& second) {
    size_t space = text.find(' ');
    if (space == std::string::npos) return;
    first = std::stoi(text.substr(0, space));
    second = std::stoi(text.substr(space + 1));
}

bool Game_Manager::hasLevelFile(const std::string& filename) const {
    std::ifstream file(filename);
    return file.good();
}

// Gives the player the picture of the outfit that is currently equipped
void Game_Manager::giveOutfitToPlayer() {
    if (!player) return;
    player->setOutfitTexture(customization.getEquippedTexture());
}

int Game_Manager::cycleIndex(int index, int count, int change) {
    return (index + change + count) % count;
}

// Picks the right song for what is on screen. playTrack() ignores the call if that song is already playing.
void Game_Manager::updateMusic() {
    int wanted = MusicPlayer::MENU_TRACK;

    bool inLevel = (currentState == GameState::LOADING_SCREEN || currentState == GameState::PLAYING ||
                    currentState == GameState::PAUSED || currentState == GameState::GAME_OVER);
    if (inLevel) {
        if (isBossLevel) wanted = MusicPlayer::MOUNTAIN_TRACK;
        else if (isBonusLevel) wanted = MusicPlayer::ADVENTURE_TRACK;
        else if (currentLevelIndex % 2 == 0) wanted = MusicPlayer::ADVENTURE_TRACK;
        else wanted = MusicPlayer::MOUNTAIN_TRACK;
    }
    musicPlayer.playTrack(wanted);
}

void Game_Manager::showToast(const std::string& msg, float seconds) {
    toastMessage = msg;
    toastTimer = seconds;
}

int Game_Manager::bankGems() {
    if (!player) return 0;
    int current = player->getGemsCollected();
    if (current <= gemsBanked) return 0;
    int earned = current - gemsBanked;
    gemsBanked = current;
    customization.addGems(earned);
    return earned;
}

void Game_Manager::triggerGameOver() {
    if (currentState == GameState::GAME_OVER) return;
    lastBankAmount = bankGems();
    endIndex = 0;
    currentState = GameState::GAME_OVER;
}

void Game_Manager::goToMainMenu() {
    bankGems();
    menuIndex = 0;
    currentState = GameState::WELCOME_MENU;
}

void Game_Manager::buildLoadingPath() {
    loadingPath.clear();
    if (!currentLevel) return;

    Position cur(1, 1);
    loadingPath.push_back(cur);

    for (int step = 0; step < 35; ++step) {
        if (cur.x + 1 < currentLevel->getWidth() && currentLevel->getTile(cur.x + 1, cur.y) != 'W') {
            cur.x += 1;
        } else if (cur.y + 1 < currentLevel->getHeight() && currentLevel->getTile(cur.x, cur.y + 1) != 'W') {
            cur.y += 1;
        } else if (cur.x - 1 > 0 && currentLevel->getTile(cur.x - 1, cur.y) != 'W') {
            cur.x -= 1;
        } else {
            break;
        }
        loadingPath.push_back(cur);
    }
}

void Game_Manager::populateLevelObjects(const std::vector<std::string>& layout) {
    (void)layout;
    const sf::Texture* fTex = flameTexture.getSize().x > 0 ? &flameTexture : nullptr;
    const sf::Texture* fireHeadTex = anacondaHeadFireTexture.getSize().x > 0 ? &anacondaHeadFireTexture : nullptr;
    const sf::Texture* hitHeadTex = anacondaHeadHitTexture.getSize().x > 0 ? &anacondaHeadHitTexture : nullptr;
    const sf::Texture* bodyTex = anacondaBodyTexture.getSize().x > 0 ? &anacondaBodyTexture : nullptr;
    const sf::Texture* expTex = anacondaExplodeTexture.getSize().x > 0 ? &anacondaExplodeTexture : nullptr;

    // start counting this maze from zero
    gemsInLevel = 0;
    gemsFoundInLevel = 0;
    yellowKeysInLevel = 0;
    yellowKeysFound = 0;
    blueKeysInLevel = 0;
    blueKeysFound = 0;

    bossRockSpawnPoints.clear();
    std::vector<Position> bossEntryPoints;
    int chestIndex = 0;

    for (int y = 0; y < currentLevel->getHeight(); ++y) {
        for (int x = 0; x < currentLevel->getWidth(); ++x) {
            char tile = currentLevel->getTile(x, y);
            if (tile == 'S') {
                currentLevel->addObject(new Snake(Position(x, y), snakeTexture, 1));
                currentLevel->setTile(x, y, 'V');
            } else if (tile == 'A') {
                bossEntryPoints.push_back(Position(x, y));
                currentLevel->setTile(x, y, 'V');
            } else if (tile == 'M') {
                bossRockSpawnPoints.push_back(Position(x, y));
                currentLevel->setTile(x, y, 'V');
            } else if (tile == 'R') {
                currentLevel->addObject(new Stone(Position(x, y), rockTexture));
                currentLevel->setTile(x, y, 'V');
            } else if (tile == 'G') {
                currentLevel->addObject(new Gem(Position(x, y), gemTexture));
                gemsInLevel++;
                currentLevel->setTile(x, y, 'V');
            } else if (tile == 'Y') {
                currentLevel->addObject(new YellowKey(Position(x, y), yellowKeyTexture));
                yellowKeysInLevel++;
                currentLevel->setTile(x, y, 'V');
            } else if (tile == 'B' || tile == 'K') {
                currentLevel->addObject(new BlueKey(Position(x, y), blueKeyTexture));
                blueKeysInLevel++;
                currentLevel->setTile(x, y, 'V');
            } else if (tile == 'C') {
                std::string reward = (chestIndex % 2 == 1) ? "Life" : "Gem";
                currentLevel->addObject(new Chest(Position(x, y), chestTexture, chestOpenTexture, reward));
                if (reward == "Gem") {
                    gemsInLevel += CHEST_GEM_REWARD;   // the gems inside the chest count towards the maze total
                }
                chestIndex++;
            } else if (tile == 'P') {
                currentLevel->addObject(new Checkpoint(Position(x, y), checkpointTexture));
                currentLevel->setTile(x, y, 'V');
            } else if (tile == 'F') {
                currentLevel->addObject(new Flamethrower(Position(x, y), flamethrowerTexture, fTex, 1));
                currentLevel->setTile(x, y, 'F');
            } else if (tile == 'L') {
                currentLevel->addObject(new Flamethrower(Position(x, y), flamethrowerTexture, fTex, -1));
                currentLevel->setTile(x, y, 'L');
            } else if (tile == 'Z') {
                // Section gates were removed: any leftover 'Z' in a level file is just open floor now.
                currentLevel->setTile(x, y, 'V');
            }
        }
    }

    if (!bossEntryPoints.empty()) {
        Boss* bossInstance = new Boss(bossEntryPoints[0], anacondaHeadTexture, fireHeadTex, hitHeadTex, bodyTex, fTex, 3, true, expTex);
        bossInstance->setEntryPoints(bossEntryPoints, currentLevel);
        currentLevel->addObject(bossInstance);
    }
}

void Game_Manager::initLevel(int levelIdx, bool bonusMode, bool bossMode, bool retry) {
    delete currentLevel;
    currentLevel = nullptr;

    isBonusLevel = bonusMode;
    isBossLevel = bossMode;
    currentLevelIndex = levelIdx;
    bossCeilingRockSpawned = false;
    bossRockSpawnPoints.clear();

    int gemGoal = 10;
    Position startPos(1, 1);
    Position exitPos(42, 47);
    std::vector<std::string> layout;

    std::string fileToOpen = bossMode
        ? bossLevelFile
        : (bonusMode ? bonusLevelFile : ("Levels/level" + std::to_string(levelIdx + 1) + ".txt"));

    std::ifstream inFile(fileToOpen);
    if (!inFile.good()) {
        std::cerr << "Error: Could not open level file " << fileToOpen << "\n";
        showToast("Could not open " + fileToOpen);
        return;
    }

    std::string line;
    while (std::getline(inFile, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty()) continue;

        if (line.rfind("GEM_GOAL=", 0) == 0) {
            gemGoal = std::stoi(line.substr(9));
        } else if (line.rfind("START=", 0) == 0) {
            readTwoNumbers(line.substr(6), startPos.x, startPos.y);
        } else if (line.rfind("EXIT=", 0) == 0) {
            readTwoNumbers(line.substr(5), exitPos.x, exitPos.y);
        } else {
            layout.push_back(line);
        }
    }

    if (layout.empty()) {
        std::cerr << "Error: Level file " << fileToOpen << " has no grid rows\n";
        showToast(fileToOpen + " has no map rows");
        return;
    }

    currentGemGoal = gemGoal;

    bool newRun = (levelIdx == 0 && !bonusMode && !bossMode);
    if (!player) {
        player = new Player("Explorer", startPos, customization.getEquippedTexture());
    } else {
        player->resetForLevel(startPos, newRun);
    }
    giveOutfitToPlayer();

    if (retry) {
        player->setGems(gemsAtLevelStart);
        player->setLives(UI::maxI(livesAtLevelStart, 3));
    } else {
        if (newRun) gemsBanked = 0;
        gemsAtLevelStart = player->getGemsCollected();
        livesAtLevelStart = player->getLives();
    }

    bufferedDir = 0;
    bufferTimer = 0.f;

    int displayNum = bossMode ? (maxStandardLevels + 2) : (bonusMode ? (maxStandardLevels + 1) : (levelIdx + 1));
    currentLevel = new Level(displayNum, gemGoal, player, exitPos, layout, exitDoorClosedTexture, exitDoorOpenTexture, bossMode);
    populateLevelObjects(layout);
}

void Game_Manager::startLevelWithLoading(int levelIdx, bool bonusMode, bool bossMode, bool retry) {
    initLevel(levelIdx, bonusMode, bossMode, retry);
    if (!currentLevel) return;
    buildLoadingPath();
    loadingPathIndex = 0;
    loadingStepTimer = 0.f;
    showingLevelStarting = false;
    levelStartingTimer = 0.f;
    nextStateAfterLoading = GameState::PLAYING;
    loadingClock.restart();
    currentState = GameState::LOADING_SCREEN;
}


/* 
>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< 
-> Gameplay
>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<
*/ 
void Game_Manager::handleCollisions() {
    if (!player || !currentLevel) return;

    Position pPos = player->getPosition();
    bool anyBossInLevel = false;
    bool anyBossAlive = false;

    for (GameObject* obj : currentLevel->getObjects()) {
        if (!obj) continue;

        if (Boss* boss = dynamic_cast<Boss*>(obj)) {
            anyBossInLevel = true;
            if (boss->isActive()) {
                anyBossAlive = true;
            }
            continue;
        }

        if (!obj->isActive()) continue;

        // Pickups and triggers work on the logical grid tile, so the smooth
        // walking animation can never collect or trigger something early.
        Position oPos = obj->getPosition();
        if (oPos.x != pPos.x || oPos.y != pPos.y) continue;

        if (Gem* gem = dynamic_cast<Gem*>(obj)) {
            player->addGem();
            gemsFoundInLevel++;
            gem->collect();
        } else if (YellowKey* yKey = dynamic_cast<YellowKey*>(obj)) {
            player->setHasYellowKey(true);
            yellowKeysFound++;
            yKey->collect();
        } else if (BlueKey* bKey = dynamic_cast<BlueKey*>(obj)) {
            player->setHasBlueKey(true);
            blueKeysFound++;
            currentLevel->getExitDoor().setUnlocked(true);
            bKey->collect();
        } else if (Checkpoint* cp = dynamic_cast<Checkpoint*>(obj)) {
            if (!cp->isActivated()) {
                cp->activate();
                player->setCheckpoint(cp->getPosition());
                showToast("Checkpoint reached!", 1.5f);
            }
        } else if (dynamic_cast<Snake*>(obj)) {
            if (!player->isFlickering()) {
                player->onHitByHazard(*currentLevel);
                if (player->getLives() <= 0) {
                    triggerGameOver();
                    return;
                }
            }
        } else if (Chest* chest = dynamic_cast<Chest*>(obj)) {
            if (chest->getIsLocked() && player->getHasYellowKey()) {
                chest->unlock();
                if (chest->getRewardType() == "Life") {
                    player->addLife(1);
                    player->setRewardShowcase(customization.getEquippedLifePose(), 1.0f);
                } else {
                    for (int i = 0; i < CHEST_GEM_REWARD; ++i) {
                        player->addGem();
                    }
                    gemsFoundInLevel += CHEST_GEM_REWARD;   // so the gem pouch counter goes up by 5 too
                    player->setRewardShowcase(customization.getEquippedGemPose(), 1.0f);
                }
            }
        }
    }

    if (currentLevel->isBossLevel()) {
        bool bossDefeated = currentLevel->areAllBossesDefeated();
        currentLevel->getExitDoor().setUnlocked(bossDefeated && player->getGemsCollected() >= currentGemGoal);
    } else if (anyBossInLevel && !anyBossAlive) {
        player->setHasBlueKey(true);
        currentLevel->getExitDoor().setUnlocked(true);
    }

    Position doorPos = currentLevel->getExitDoor().getPosition();
    if (pPos.x == doorPos.x && pPos.y == doorPos.y) {
        bool exitReady = currentLevel->isBossLevel()
            ? (currentLevel->areAllBossesDefeated() && player->getGemsCollected() >= currentGemGoal)
            : (player->getHasBlueKey() && player->getGemsCollected() >= currentGemGoal);

        if (exitReady) {
            bankGems();   // gems from this level go into the wallet
            if (!isBonusLevel && !isBossLevel && currentLevelIndex + 1 < maxStandardLevels) {
                startLevelWithLoading(currentLevelIndex + 1, false, false);
            } else if (!isBonusLevel && !isBossLevel && bonusLevelUnlocked && hasLevelFile(bonusLevelFile)) {
                startLevelWithLoading(currentLevelIndex, true, false);
            } else if (!isBossLevel && hasLevelFile(bossLevelFile)) {
                startLevelWithLoading(currentLevelIndex, false, true);
            } else {
                lastBankAmount = 0;
                endIndex = 0;
                currentState = GameState::LEVEL_COMPLETE;
            }
        }
    }
}

// The player only moves when a key is PRESSED. Holding a key does not keep walking
// (key repeat is switched off). A press made a split second before the previous step
// finishes is remembered for a moment, so quick taps are not lost.
void Game_Manager::processMovementInput(float dt) {
    if (!player || !currentLevel) return;
    if (bufferedDir == 0) return;

    int dx = 0;
    int dy = 0;
    if (bufferedDir == 1) dy = -1;
    else if (bufferedDir == 2) dy = 1;
    else if (bufferedDir == 3) dx = -1;
    else if (bufferedDir == 4) dx = 1;

    Position before = player->getPosition();
    player->move(dx, dy, *currentLevel);
    Position after = player->getPosition();
    bool moved = (after.x != before.x || after.y != before.y);

    bufferTimer -= dt;
    if (moved || bufferTimer <= 0.f) {
        bufferedDir = 0;
        bufferTimer = 0.f;
    }
}

sf::Vector2f Game_Manager::clampCamera(sf::Vector2f c) const {
    if (!currentLevel) return c;
    float levelW = static_cast<float>(currentLevel->getWidth()) * UI::TILE;
    float levelH = static_cast<float>(currentLevel->getHeight()) * UI::TILE;
    float halfW = UI::SCREEN_WIDTH * 0.5f;
    float halfH = UI::SCREEN_HEIGHT * 0.5f;

    if (levelW <= UI::SCREEN_WIDTH) c.x = levelW * 0.5f;
    else c.x = UI::maxF(halfW, UI::minF(c.x, levelW - halfW));

    if (levelH <= UI::SCREEN_HEIGHT) c.y = levelH * 0.5f;
    else c.y = UI::maxF(halfH, UI::minF(c.y, levelH - halfH));
    return c;
}

void Game_Manager::run() {
    sf::Clock clock;
    while (window.isOpen()) {
        float dt = clock.restart().asSeconds();
        if (dt > 0.05f) dt = 0.05f;   // avoid huge jumps after dragging the window etc.
        handleEvents();
        update(dt);
        render();
    }
}
/*
>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<
-> Menu actions
>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<
*/
void Game_Manager::activateMenuItem(int index) {
    switch (index) {
        case 0:
            startLevelWithLoading(0, false, false);
            break;
        case 1:
            customIndex = customization.getEquippedIndex();
            customMessage.clear();
            customMessageTimer = 0.f;
            currentState = GameState::CUSTOMIZE;
            break;
        case 2:
            currentState = GameState::HOW_TO_PLAY;
            break;
        case 3:
            devPasswordInput.clear();
            devStatusMessage.clear();
            currentState = GameState::DEV_LOGIN;
            break;
        case 4:
            window.close();
            break;
        default:
            break;
    }
}

void Game_Manager::activatePauseItem(int index) {
    switch (index) {
        case 0:
            currentState = GameState::PLAYING;
            break;
        case 1:
            startLevelWithLoading(currentLevelIndex, isBonusLevel, isBossLevel, true);
            break;
        case 2:
            goToMainMenu();
            break;
        default:
            break;
    }
}

void Game_Manager::activateEndItem(int index) {
    if (currentState == GameState::GAME_OVER) {
        if (index == 0) {
            startLevelWithLoading(currentLevelIndex, isBonusLevel, isBossLevel, true);
        } else {
            goToMainMenu();
        }
    } else if (currentState == GameState::LEVEL_COMPLETE) {
        goToMainMenu();
    }
}

void Game_Manager::activateDevItem(int index) {
    switch (index) {
        case 0:
        case 1:
        case 2:
            devStatusMessage.clear();
            startLevelWithLoading(index, false, false);
            break;
        case 3:
            if (hasLevelFile(bonusLevelFile)) {
                devStatusMessage.clear();
                startLevelWithLoading(0, true, false);
            } else {
                devStatusMessage = "Levels/bonus.txt not found.";
            }
            break;
        case 4:
            if (hasLevelFile(bossLevelFile)) {
                devStatusMessage.clear();
                startLevelWithLoading(0, false, true);
            } else {
                devStatusMessage = "Levels/boss.txt not found.";
            }
            break;
        case 5:
            devStatusMessage.clear();
            currentState = GameState::WELCOME_MENU;
            break;
        default:
            break;
    }
}

// Called when the player presses Enter on an outfit card: buy it, or wear it if already owned.
void Game_Manager::customizeConfirm() {
    int i = customIndex;
    const Outfit& outfit = customization.getOutfit(i);

    if (customization.isOwned(i)) {
        if (customization.isEquipped(i)) {
            customMessage = "You are already wearing the " + outfit.name + ".";
        } else {
            customization.equip(i);
            customMessage = outfit.name + " equipped!";
        }
    } else {
        int result = customization.purchase(i);
        if (result == Customization::BOUGHT) {
            customization.equip(i);
            customMessage = "Purchased! " + outfit.name + " equipped.";
        } else if (result == Customization::NOT_ENOUGH_GEMS) {
            int missing = outfit.price - customization.getGems();
            customMessage = "Not enough gems - you need " + std::to_string(missing) + " more.";
        } else {
            customMessage = "That outfit is not available.";
        }
    }

    customMessageTimer = 2.8f;
    giveOutfitToPlayer();
}

void Game_Manager::updateHover(sf::Vector2f p) {
    switch (currentState) {
        case GameState::WELCOME_MENU:
            for (int i = 0; i < UI::MENU_COUNT; ++i) if (UI::menuButtonRect(i).contains(p)) menuIndex = i;
            break;
        case GameState::PAUSED:
            for (int i = 0; i < UI::PAUSE_COUNT; ++i) if (UI::pauseButtonRect(i).contains(p)) pauseIndex = i;
            break;
        case GameState::GAME_OVER:
            for (int i = 0; i < 2; ++i) if (UI::endButtonRect(i).contains(p)) endIndex = i;
            break;
        case GameState::DEV_LEVEL_SELECT:
            for (int i = 0; i < UI::DEV_COUNT; ++i) if (UI::devButtonRect(i).contains(p)) devIndex = i;
            break;
        case GameState::CUSTOMIZE:
            for (int i = 0; i < customization.getOutfitCount(); ++i) if (UI::customCardRect(i).contains(p)) customIndex = i;
            break;
        default:
            break;
    }
}

void Game_Manager::handleClick(sf::Vector2f p) {
    switch (currentState) {
        case GameState::WELCOME_MENU:
            for (int i = 0; i < UI::MENU_COUNT; ++i) {
                if (UI::menuButtonRect(i).contains(p)) { menuIndex = i; activateMenuItem(i); return; }
            }
            break;
        case GameState::PAUSED:
            for (int i = 0; i < UI::PAUSE_COUNT; ++i) {
                if (UI::pauseButtonRect(i).contains(p)) { pauseIndex = i; activatePauseItem(i); return; }
            }
            break;
        case GameState::GAME_OVER:
            for (int i = 0; i < 2; ++i) {
                if (UI::endButtonRect(i).contains(p)) { endIndex = i; activateEndItem(i); return; }
            }
            break;
        case GameState::LEVEL_COMPLETE:
            if (UI::endButtonRect(0).contains(p)) activateEndItem(0);
            break;
        case GameState::DEV_LEVEL_SELECT:
            for (int i = 0; i < UI::DEV_COUNT; ++i) {
                if (UI::devButtonRect(i).contains(p)) { devIndex = i; activateDevItem(i); return; }
            }
            break;
        case GameState::HOW_TO_PLAY:
            if (UI::backButtonRect().contains(p)) currentState = GameState::WELCOME_MENU;
            break;
        case GameState::CUSTOMIZE:
            if (UI::backButtonRect().contains(p)) { currentState = GameState::WELCOME_MENU; return; }
            for (int i = 0; i < customization.getOutfitCount(); ++i) {
                if (UI::customActionRect(i).contains(p)) { customIndex = i; customizeConfirm(); return; }
                if (UI::customCardRect(i).contains(p)) { customIndex = i; return; }
            }
            break;
        default:
            break;
    }
}
/*
>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<
-> Events & update
>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<
*/
void Game_Manager::handleEvents() {
    while (const std::optional<sf::Event> event = window.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            window.close();
        }

        if (const auto* moved = event->getIf<sf::Event::MouseMoved>()) {
            updateHover(window.mapPixelToCoords(moved->position, menuView));
        }
        if (const auto* click = event->getIf<sf::Event::MouseButtonPressed>()) {
            if (click->button == sf::Mouse::Button::Left) {
                handleClick(window.mapPixelToCoords(click->position, menuView));
            }
        }

        if (currentState == GameState::DEV_LOGIN) {
            if (const auto* textEntered = event->getIf<sf::Event::TextEntered>()) {
                unsigned int unicode = textEntered->unicode;
                if (unicode == 8) {
                    if (!devPasswordInput.empty()) {
                        devPasswordInput.pop_back();
                        devStatusMessage.clear();
                    }
                } else if (unicode == 13 || unicode == 10) {
                    if (devPasswordInput == DEV_DOMAIN_PASSWORD) {
                        devPasswordInput.clear();
                        devStatusMessage.clear();
                        devIndex = 0;
                        currentState = GameState::DEV_LEVEL_SELECT;
                    } else {
                        devStatusMessage = "Incorrect password! Try again.";
                    }
                } else if (unicode == 27) {
                    devPasswordInput.clear();
                    devStatusMessage.clear();
                    currentState = GameState::WELCOME_MENU;
                } else if (unicode >= 32 && unicode < 127 && devPasswordInput.size() < 32) {
                    devPasswordInput.push_back(static_cast<char>(unicode));
                    devStatusMessage.clear();
                }
            }
        }

        const auto* keyPressed = event->getIf<sf::Event::KeyPressed>();
        if (!keyPressed) continue;
        using K = sf::Keyboard::Key;
        K code = keyPressed->code;
        bool up = (code == K::Up || code == K::W);
        bool down = (code == K::Down || code == K::S);
        bool confirm = (code == K::Enter || code == K::Space);

        if (code == K::M && currentState != GameState::DEV_LOGIN) {
            musicPlayer.toggleMute();
            showToast(musicPlayer.isEnabled() ? "Music on" : "Music off", 1.5f);
            continue;
        }

        switch (currentState) {
            case GameState::WELCOME_MENU:
                if (up) menuIndex = cycleIndex(menuIndex, UI::MENU_COUNT, -1);
                else if (down) menuIndex = cycleIndex(menuIndex, UI::MENU_COUNT, 1);
                else if (confirm) activateMenuItem(menuIndex);
                else if (code == K::Num1) activateMenuItem(0);
                else if (code == K::Num2) activateMenuItem(1);
                else if (code == K::Num3) activateMenuItem(2);
                else if (code == K::Num4) activateMenuItem(3);
                else if (code == K::Num5 || code == K::Escape) window.close();
                break;

            case GameState::HOW_TO_PLAY:
                if (code == K::Backspace || code == K::Escape || confirm) currentState = GameState::WELCOME_MENU;
                break;

            case GameState::CUSTOMIZE: {
                int count = customization.getOutfitCount();
                if (code == K::Left || code == K::A) customIndex = cycleIndex(customIndex, count, -1);
                else if (code == K::Right || code == K::D) customIndex = cycleIndex(customIndex, count, 1);
                else if (confirm) customizeConfirm();
                else if (code == K::Backspace || code == K::Escape) currentState = GameState::WELCOME_MENU;
                break;
            }

            case GameState::DEV_LOGIN:
                if (code == K::Escape) {
                    devPasswordInput.clear();
                    devStatusMessage.clear();
                    currentState = GameState::WELCOME_MENU;
                }
                break;

            case GameState::DEV_LEVEL_SELECT:
                if (up) devIndex = cycleIndex(devIndex, UI::DEV_COUNT, -1);
                else if (down) devIndex = cycleIndex(devIndex, UI::DEV_COUNT, 1);
                else if (confirm) activateDevItem(devIndex);
                else if (code == K::Num1) activateDevItem(0);
                else if (code == K::Num2) activateDevItem(1);
                else if (code == K::Num3) activateDevItem(2);
                else if (code == K::B) activateDevItem(3);
                else if (code == K::A) activateDevItem(4);
                else if (code == K::Backspace || code == K::Escape) activateDevItem(5);
                break;

            case GameState::LOADING_SCREEN:
                if (confirm) {                 // skip the intro
                    showingLevelStarting = true;
                    levelStartingTimer = 99.f;
                }
                break;

            case GameState::PLAYING:
                if (!player || !currentLevel) break;
                if (code == K::Up || code == K::W) { bufferedDir = 1; bufferTimer = 0.10f; }
                else if (code == K::Down || code == K::S) { bufferedDir = 2; bufferTimer = 0.10f; }
                else if (code == K::Left || code == K::A) { bufferedDir = 3; bufferTimer = 0.10f; }
                else if (code == K::Right || code == K::D) { bufferedDir = 4; bufferTimer = 0.10f; }
                else if (code == K::C) player->returnToCheckpoint();
                else if (code == K::Escape || code == K::P) { pauseIndex = 0; currentState = GameState::PAUSED; }
                break;

            case GameState::PAUSED:
                if (code == K::Escape || code == K::P) currentState = GameState::PLAYING;
                else if (up) pauseIndex = cycleIndex(pauseIndex, UI::PAUSE_COUNT, -1);
                else if (down) pauseIndex = cycleIndex(pauseIndex, UI::PAUSE_COUNT, 1);
                else if (confirm) activatePauseItem(pauseIndex);
                break;

            case GameState::GAME_OVER:
                if (up || down) endIndex = cycleIndex(endIndex, 2, 1);
                else if (confirm) activateEndItem(endIndex);
                else if (code == K::Escape) goToMainMenu();
                break;

            case GameState::LEVEL_COMPLETE:
                if (confirm || code == K::Escape) activateEndItem(0);
                break;
        }
    }
}

void Game_Manager::update(float dt) {
    uiTime += dt;
    updateMusic();
    if (toastTimer > 0.f) {
        toastTimer -= dt;
        if (toastTimer < 0.f) toastTimer = 0.f;
    }
    if (customMessageTimer > 0.f) {
        customMessageTimer -= dt;
        if (customMessageTimer < 0.f) customMessageTimer = 0.f;
    }

    if (currentState == GameState::LOADING_SCREEN) {
        if (!loadingPath.empty() && !showingLevelStarting) {
            loadingStepTimer += dt;
            if (loadingStepTimer >= 0.07f) {
                loadingStepTimer = 0.f;
                if (loadingPathIndex + 1 < loadingPath.size()) {
                    loadingPathIndex++;
                } else {
                    showingLevelStarting = true;
                    levelStartingTimer = 0.f;
                }
            }
        } else {
            levelStartingTimer += dt;
            if (levelStartingTimer >= 1.0f || (loadingPath.empty() && loadingClock.getElapsedTime().asSeconds() >= loadingDuration)) {
                showingLevelStarting = false;
                levelStartingTimer = 0.f;
                currentState = nextStateAfterLoading;
                if (currentState == GameState::PLAYING && player && currentLevel) {
                    cameraPos = clampCamera(player->getRenderCenter());   // start centred on the player, no swoop
                }
            }
        }
    } else if (currentState == GameState::PLAYING && currentLevel) {
        processMovementInput(dt);
        utilityBelt.update(dt, *currentLevel);

        for (GameObject* obj : currentLevel->getObjects()) {
            if (obj) {
                obj->update(dt, *currentLevel);
            }
        }
        if (player) {
            player->update(dt, *currentLevel);
            if (player->getLives() <= 0) {
                triggerGameOver();
                return;
            }
        }

        bool spawnRocksFromM = false;
        for (GameObject* obj : currentLevel->getObjects()) {
            if (Boss* boss = dynamic_cast<Boss*>(obj)) {
                if (boss->isRetracting() && boss->shouldSpawnCeilingRock()) {
                    boss->consumeCeilingRockSpawn();
                    spawnRocksFromM = true;
                }
            }
        }

        if (spawnRocksFromM && rockTexture.getSize().x > 0) {
            for (const Position& mPos : bossRockSpawnPoints) {
                int checkX = mPos.x;
                int checkY = mPos.y + 2;

                bool rockTwoRowsBelow = false;
                if (checkY >= 0 && checkY < currentLevel->getHeight()) {
                    for (GameObject* other : currentLevel->getObjects()) {
                        if (other && other->isActive() && dynamic_cast<Stone*>(other)) {
                            if (other->getPosition().x == checkX && other->getPosition().y == checkY) {
                                rockTwoRowsBelow = true;
                                break;
                            }
                        }
                    }
                }

                if (rockTwoRowsBelow) {
                    continue;
                }

                bool tileFree = true;
                for (GameObject* other : currentLevel->getObjects()) {
                    if (other && other->isActive() && dynamic_cast<Stone*>(other)) {
                        if (other->getPosition().x == mPos.x && other->getPosition().y == mPos.y) {
                            tileFree = false;
                            break;
                        }
                    }
                }
                if (player && player->getPosition().x == mPos.x && player->getPosition().y == mPos.y) {
                    tileFree = false;
                }
                if (tileFree) {
                    currentLevel->addObject(new Stone(mPos, rockTexture));
                    bossCeilingRockSpawned = true;
                }
            }
        }

        handleCollisions();

        // smooth camera follow (uses the player's glided position, not the grid cell)
        if (currentState == GameState::PLAYING && player && currentLevel) {
            sf::Vector2f target = clampCamera(player->getRenderCenter());
            float k = 1.f - std::exp(-9.f * dt);
            cameraPos += (target - cameraPos) * k;
        }
    }
}

/*
>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<
-> Rendering
>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<
*/

void Game_Manager::drawCurrencyIcon(float cx, float cy, float size) {
    if (gemTexture.getSize().x == 0) {
        UI::drawDiamond(window, cx, cy, size * 0.5f, sf::Color(170, 90, 230));
        return;
    }
    UI::drawIcon(window, gemTexture, cx, cy, size);
}

void Game_Manager::drawWallet() {
    std::string s = std::to_string(customization.getGems());
    float w = 66.f + UI::textWidth(font, s, 20, true);
    sf::FloatRect r = UI::FR(UI::MENU_WIDTH - w - 16.f, 42.f, w, 40.f);
    UI::drawPanel(window, r, UI::PANEL_FILL, UI::PANEL_EDGE, 2.f);
    drawCurrencyIcon(r.position.x + 26.f, r.position.y + 20.f, 28.f);
    UI::drawText(window, font, s, 20, UI::GOLD_BRIGHT, r.position.x + 50.f, r.position.y + 20.f, UI::Align::Left, true, 1.f);
}

void Game_Manager::renderToast() {
    if (toastTimer <= 0.f || toastMessage.empty()) return;
    window.setView(window.getDefaultView());   // real pixels, not the menu paper

    float a = UI::minF(1.f, toastTimer / 0.4f);
    unsigned char fill = static_cast<unsigned char>(235 * a);
    unsigned char edge = static_cast<unsigned char>(255 * a);
    float w = UI::textWidth(font, toastMessage, 14, true) + 30.f;
    float x = UI::SCREEN_WIDTH * 0.5f - w * 0.5f;
    UI::drawPanel(window, UI::FR(x, UI::SCREEN_HEIGHT - 92.f, w, 30.f),
                  sf::Color(24, 18, 16, fill), sf::Color(190, 140, 60, edge), 2.f);
    UI::drawText(window, font, toastMessage, 14, sf::Color(255, 240, 200, edge),
                 UI::SCREEN_WIDTH * 0.5f, UI::SCREEN_HEIGHT - 77.f, UI::Align::Center, true);
}

void Game_Manager::render() {
    window.clear(sf::Color::Black);
    window.setView(window.getDefaultView());

    switch (currentState) {
        case GameState::WELCOME_MENU:      renderMenu(); break;
        case GameState::HOW_TO_PLAY:       renderHowToPlay(); break;
        case GameState::CUSTOMIZE:         renderCustomize(); break;
        case GameState::DEV_LOGIN:         renderDevLogin(); break;
        case GameState::DEV_LEVEL_SELECT:  renderDevSelect(); break;
        case GameState::LOADING_SCREEN:    renderLoading(); break;
        case GameState::PLAYING:
            if (!currentLevel) { currentState = GameState::WELCOME_MENU; break; }
            renderWorld();
            renderHud();
            break;
        case GameState::PAUSED:
            if (!currentLevel) { currentState = GameState::WELCOME_MENU; break; }
            renderWorld();
            renderHud();
            renderPauseOverlay();
            break;
        case GameState::GAME_OVER:
            if (currentLevel) renderWorld();
            renderGameOver();
            break;
        case GameState::LEVEL_COMPLETE:    renderLevelComplete(); break;
    }

    renderToast();
    window.display();
}

/*
>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<
-> rendering menu
>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<
*/
void Game_Manager::renderMenu() {
    window.setView(menuView);
    UI::drawBackdrop(window);

    // title
    UI::drawText(window, titleFont, "DIAMOND RUSH", 70, sf::Color(0, 0, 0, 150), 404.f, 96.f, UI::Align::Center, true, 0.f);
    UI::drawText(window, titleFont, "DIAMOND RUSH", 70, UI::GOLD, 400.f, 92.f, UI::Align::Center, true, 5.f);

    // subtitle with ornaments
    const float sy = 152.f;
    UI::drawText(window, titleFont, "ANGKOR WAT", 22, UI::CREAM, 400.f, sy, UI::Align::Center, true, 2.f, 3.f);
    sf::RectangleShape line(sf::Vector2f(120.f, 2.f));
    line.setFillColor(UI::GOLD);
    line.setPosition(sf::Vector2f(110.f, sy));
    window.draw(line);
    line.setPosition(sf::Vector2f(570.f, sy));
    window.draw(line);
    UI::drawDiamond(window, 240.f, sy, 6.f, UI::GOLD_BRIGHT);
    UI::drawDiamond(window, 560.f, sy, 6.f, UI::GOLD_BRIGHT);
    UI::drawDiamond(window, 232.f, sy, 3.f, UI::GOLD);
    UI::drawDiamond(window, 568.f, sy, 3.f, UI::GOLD);

    // mascot (wearing the equipped outfit) on the left
    {
        const sf::Texture& pt = customization.getEquippedTexture();
        sf::Vector2u sz = pt.getSize();
        if (sz.x > 0 && sz.y > 0) {
            UI::drawGroundShadow(window, 118.f, 548.f, 54.f);
            sf::Sprite ps(pt);
            float k = 200.f / static_cast<float>(sz.x);
            ps.setScale(sf::Vector2f(k, k));
            ps.setOrigin(sf::Vector2f(static_cast<float>(sz.x) * 0.5f, static_cast<float>(sz.y) * 0.92f));
            ps.setPosition(sf::Vector2f(118.f, 548.f));
            window.draw(ps);
        }
    }
    // treasure gem on the right
    {
        sf::Vector2u gsz = gemTexture.getSize();
        if (gsz.x > 0 && gsz.y > 0) {
            UI::drawGroundShadow(window, 688.f, 548.f, 36.f);
            sf::Sprite gs(gemTexture);
            float k = 76.f / UI::maxF(static_cast<float>(gsz.x), static_cast<float>(gsz.y));
            gs.setScale(sf::Vector2f(k, k));
            gs.setOrigin(sf::Vector2f(static_cast<float>(gsz.x) * 0.5f, static_cast<float>(gsz.y) * 0.5f));
            gs.setPosition(sf::Vector2f(688.f, 505.f));
            window.draw(gs);
        }
    }

    static const char* labels[UI::MENU_COUNT] = {"START ADVENTURE", "CUSTOMIZE", "HOW TO PLAY", "DEVELOPER'S DOMAIN", "EXIT"};
    for (int i = 0; i < UI::MENU_COUNT; ++i) {
        UI::drawButton(window, font, UI::menuButtonRect(i), labels[i], i == menuIndex);
    }

    UI::drawText(window, font, "UP / DOWN  Select      ENTER  Confirm      M  Music on/off", 14,
             sf::Color(255, 236, 200, 220), 400.f, 548.f, UI::Align::Center, false, 1.f);
    drawWallet();
}

/*
>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<
-> How to play
>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<
*/
void Game_Manager::drawKeyCap(const std::string& label, float x, float y, float& widthUsed) {
    float w = UI::maxF(34.f, UI::textWidth(font, label, 14, true) + 20.f);
    UI::drawPanel(window, UI::FR(x + 2.f, y - 13.f, w, 30.f), sf::Color(120, 90, 50, 120), sf::Color(0, 0, 0, 0), 0.f);
    UI::drawPanel(window, UI::FR(x, y - 15.f, w, 30.f), sf::Color(252, 246, 228), sf::Color(96, 64, 28), 2.f);
    UI::drawText(window, font, label, 14, sf::Color(60, 36, 16), x + w * 0.5f, y, UI::Align::Center, true);
    widthUsed = w + 6.f;
}

void Game_Manager::renderHowToPlay() {
    window.setView(menuView);
    UI::drawBackdrop(window);
    UI::drawDim(window, 120);

    // parchment paper
    UI::drawPanel(window, UI::FR(60.f, 40.f, 680.f, 470.f), sf::Color(238, 220, 178), sf::Color(112, 74, 30), 5.f);
    UI::drawPanel(window, UI::FR(72.f, 48.f, 656.f, 454.f), sf::Color(0, 0, 0, 0), sf::Color(160, 118, 60), 1.f);

    sf::Color ink(70, 42, 18);
    sf::Color heading(128, 62, 20);
    UI::drawText(window, titleFont, "HOW TO PLAY", 36, ink, 400.f, 86.f, UI::Align::Center, true);

    sf::RectangleShape rule(sf::Vector2f(500.f, 2.f));
    rule.setFillColor(sf::Color(160, 118, 60));
    rule.setPosition(sf::Vector2f(150.f, 116.f));
    window.draw(rule);
    rule.setSize(sf::Vector2f(2.f, 340.f));
    rule.setPosition(sf::Vector2f(404.f, 146.f));
    window.draw(rule);

    // ---- left side: controls ----
    UI::drawText(window, titleFont, "CONTROLS", 20, heading, 96.f, 152.f, UI::Align::Left, true);
    float used = 0.f;
    float x = 96.f;
    float y = 196.f;

    // row 1: movement keys
    const char* moveKeys[5] = {"W", "A", "S", "D", "ARROWS"};
    for (int i = 0; i < 5; i++) {
        drawKeyCap(moveKeys[i], x, y, used);
        x += used;
    }
    UI::drawText(window, font, "Walk one step for each key press.", 13, ink, 96.f, y + 30.f, UI::Align::Left, false);

    // row 2: checkpoint
    y += 68.f;
    drawKeyCap("C", 96.f, y, used);
    UI::drawText(window, font, "Jump back to your last checkpoint.", 13, ink, 96.f, y + 30.f, UI::Align::Left, false);

    // row 3: pause
    y += 68.f;
    x = 96.f;
    drawKeyCap("ESC", x, y, used);
    x += used;
    drawKeyCap("P", x, y, used);
    UI::drawText(window, font, "Pause the game.", 13, ink, 96.f, y + 30.f, UI::Align::Left, false);

    // row 4: music
    y += 68.f;
    drawKeyCap("M", 96.f, y, used);
    UI::drawText(window, font, "Turn the music on or off.", 13, ink, 96.f, y + 30.f, UI::Align::Left, false);

    // ---- right side: what to do ----
    UI::drawText(window, titleFont, "OBJECTIVES", 20, heading, 430.f, 152.f, UI::Align::Left, true);

    const sf::Texture* icons[5] = {&gemTexture, &yellowKeyTexture, &blueKeyTexture, &rockTexture, &snakeTexture};
    std::string texts[5];
    texts[0] = "Collect gems. Reach the goal to open the exit, and spend your extras in the Outfitter!";
    texts[1] = "Yellow keys open treasure chests (an extra life or 5 gems).";
    texts[2] = "Blue keys unlock the exit door.";
    texts[3] = "Push rocks sideways. Falling rocks crush snakes and hurt bosses.";
    texts[4] = "Snakes, flames and the Anaconda cost a life. Watch out!";

    float iy = 196.f;
    for (int i = 0; i < 5; i++) {
        UI::drawPanel(window, UI::FR(428.f, iy - 22.f, 38.f, 38.f), sf::Color(60, 44, 34), sf::Color(112, 74, 30), 2.f);
        UI::drawIcon(window, *icons[i], 447.f, iy - 3.f, 28.f);
        UI::drawText(window, font, UI::wrapText(font, texts[i], 13, 236.f), 13, ink, 480.f, iy - 3.f, UI::Align::Left, false);
        iy += 62.f;
    }

    UI::drawButton(window, font, UI::backButtonRect(), "BACK", true, 18);
}
/*
>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<
-> Customization area
>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<
*/
void Game_Manager::renderCustomize() {
    window.setView(menuView);
    UI::drawBackdrop(window);
    UI::drawDim(window, 130);

    UI::drawText(window, titleFont, "OUTFITTER", 46, UI::GOLD, 400.f, 60.f, UI::Align::Center, true, 4.f);
    UI::drawText(window, font, "Spend the gems you collect on new looks for your explorer.", 15, UI::CREAM,
             400.f, 100.f, UI::Align::Center, false, 1.f);
    drawWallet();

    int count = customization.getOutfitCount();
    for (int i = 0; i < count; ++i) {
        const Outfit& o = customization.getOutfit(i);
        sf::FloatRect c = UI::customCardRect(i);
        bool selected = (i == customIndex);
        bool owned = customization.isOwned(i);
        bool equipped = customization.isEquipped(i);
        float cx = c.position.x + c.size.x * 0.5f;

        sf::Color edge = selected ? UI::GOLD_BRIGHT
                                  : (equipped ? sf::Color(110, 200, 120) : sf::Color(120, 92, 56));
        UI::drawPanel(window, c, selected ? sf::Color(52, 38, 30, 242) : sf::Color(34, 25, 22, 232), edge, selected ? 4.f : 3.f);

        // preview
        const sf::Texture& pt = customization.getPlayerTexture(i);
        sf::Vector2u sz = pt.getSize();
        float py = c.position.y + 104.f;
        UI::drawGroundShadow(window, cx, c.position.y + 172.f, 46.f);
        if (sz.x > 0 && sz.y > 0) {
            sf::Sprite ps(pt);
            float k = 150.f / static_cast<float>(sz.x);
            ps.setScale(sf::Vector2f(k, k));
            ps.setOrigin(sf::Vector2f(static_cast<float>(sz.x) * 0.5f, static_cast<float>(sz.y) * 0.5f));
            ps.setPosition(sf::Vector2f(cx, py));
            ps.setColor(owned ? sf::Color::White : sf::Color(120, 120, 135));
            window.draw(ps);
        }

        // padlock for outfits you do not own yet
        if (!owned) {
            float lx = c.position.x + c.size.x - 34.f;
            float ly = c.position.y + 18.f;
            sf::CircleShape shackle(6.f, 16);
            shackle.setFillColor(sf::Color::Transparent);
            shackle.setOutlineThickness(3.f);
            shackle.setOutlineColor(sf::Color(205, 205, 215));
            shackle.setPosition(sf::Vector2f(lx + 4.f, ly - 9.f));
            window.draw(shackle);
            sf::RectangleShape body(sf::Vector2f(22.f, 16.f));
            body.setFillColor(sf::Color(205, 205, 215));
            body.setPosition(sf::Vector2f(lx, ly));
            window.draw(body);
        }

        UI::drawText(window, titleFont, o.name, 15, selected ? UI::GOLD_BRIGHT : UI::CREAM, cx, c.position.y + 200.f, UI::Align::Center, true, 1.f);
        UI::drawText(window, font, UI::wrapText(font, o.description, 12, c.size.x - 26.f), 12, sf::Color(205, 190, 165),
                 cx, c.position.y + 240.f, UI::Align::Center, false);

        // action button
        sf::FloatRect a = UI::customActionRect(i);
        float ay = a.position.y + a.size.y * 0.5f;
        if (equipped) {
            UI::drawPanel(window, a, sf::Color(40, 104, 52), sf::Color(130, 230, 140), 2.f);
            UI::drawText(window, font, "EQUIPPED", 15, sf::Color(215, 255, 220), cx, ay, UI::Align::Center, true);
        } else if (owned) {
            UI::drawPanel(window, a, sf::Color(112, 76, 28), UI::GOLD, 2.f);
            UI::drawText(window, font, "EQUIP", 15, UI::CREAM, cx, ay, UI::Align::Center, true);
        } else {
            bool afford = customization.canAfford(i);
            UI::drawPanel(window, a, afford ? sf::Color(92, 58, 118) : sf::Color(64, 40, 42),
                      afford ? sf::Color(205, 155, 255) : sf::Color(150, 84, 84), 2.f);
            std::string price = std::to_string(o.price);
            float wBuy = UI::textWidth(font, "BUY", 15, true);
            float wPrice = UI::textWidth(font, price, 15, true);
            float total = wBuy + 12.f + 20.f + 5.f + wPrice;
            float x = cx - total * 0.5f;
            sf::Color tc = afford ? UI::CREAM : sf::Color(235, 150, 150);
            UI::drawText(window, font, "BUY", 15, tc, x, ay, UI::Align::Left, true);
            drawCurrencyIcon(x + wBuy + 12.f + 10.f, ay, 20.f);
            UI::drawText(window, font, price, 15, tc, x + wBuy + 12.f + 25.f, ay, UI::Align::Left, true);
        }
    }

    if (customMessageTimer > 0.f && !customMessage.empty()) {
        UI::drawText(window, font, customMessage, 18, UI::GOLD_BRIGHT, 400.f, 498.f, UI::Align::Center, true, 2.f);
    } else {
        UI::drawText(window, font, "Pick an outfit to buy or equip it.", 15, sf::Color(230, 215, 190, 200), 400.f, 498.f, UI::Align::Center, false, 1.f);
    }
    UI::drawText(window, font, "LEFT / RIGHT  Browse      ENTER  Buy / Equip      ESC  Back", 14,
             sf::Color(255, 236, 200, 220), 440.f, 540.f, UI::Align::Center, false, 1.f);
    UI::drawButton(window, font, UI::backButtonRect(), "BACK", false, 18);
}
/*
>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<
-> Developer's domain
>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<
*/
void Game_Manager::renderDevLogin() {
    window.setView(menuView);
    UI::drawBackdrop(window);
    UI::drawDim(window, 150);

    UI::drawPanel(window, UI::FR(180.f, 110.f, 440.f, 320.f), UI::PANEL_FILL, UI::PANEL_EDGE, 4.f);
    UI::drawText(window, titleFont, "DEVELOPER'S DOMAIN", 28, UI::GOLD, 400.f, 160.f, UI::Align::Center, true, 3.f);
    UI::drawText(window, font, "Speak the secret word, adventurer:", 16, UI::CREAM, 400.f, 215.f, UI::Align::Center, false);

    UI::drawPanel(window, UI::FR(230.f, 245.f, 340.f, 46.f), sf::Color(14, 10, 10), UI::GOLD, 2.f);
    std::string shown(devPasswordInput.size(), '*');
    if (static_cast<int>(uiTime * 2.f) % 2 == 0) shown += "_";
    UI::drawText(window, font, shown, 24, UI::GOLD_BRIGHT, 400.f, 268.f, UI::Align::Center, true);

    if (!devStatusMessage.empty()) {
        UI::drawText(window, font, devStatusMessage, 16, sf::Color(255, 110, 100), 400.f, 322.f, UI::Align::Center, true);
    }
    UI::drawText(window, font, "ENTER  Confirm        ESC  Back", 14, sf::Color(190, 175, 150), 400.f, 390.f, UI::Align::Center, false);
}

void Game_Manager::renderDevSelect() {
    window.setView(menuView);
    UI::drawBackdrop(window);
    UI::drawDim(window, 150);

    UI::drawText(window, titleFont, "DEVELOPER'S DOMAIN", 34, UI::GOLD, 400.f, 66.f, UI::Align::Center, true, 3.f);
    UI::drawText(window, font, "Choose where to begin", 16, UI::CREAM, 400.f, 108.f, UI::Align::Center, false);

    static const char* labels[UI::DEV_COUNT] = {"LEVEL 1", "LEVEL 2", "LEVEL 3", "BONUS LEVEL", "BOSS LAIR (ANACONDA)", "BACK"};
    for (int i = 0; i < UI::DEV_COUNT; ++i) {
        UI::drawButton(window, font, UI::devButtonRect(i), labels[i], i == devIndex, 19);
    }
    if (!devStatusMessage.empty()) {
        UI::drawText(window, font, devStatusMessage, 16, sf::Color(255, 110, 100), 400.f, 505.f, UI::Align::Center, true);
    }
    UI::drawText(window, font, "Shortcuts:  1 / 2 / 3   B = Bonus   A = Boss   ESC = Back", 14,
             sf::Color(210, 195, 170), 400.f, 545.f, UI::Align::Center, false);
}
/*
>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<
-> Loading screen
>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<
*/
void Game_Manager::renderLoading() {
    window.setView(menuView);
    UI::drawBackdrop(window);
    UI::drawDim(window, 190);

    std::string name = isBossLevel ? "BOSS LAIR"
                     : (isBonusLevel ? "BONUS LEVEL" : ("LEVEL " + std::to_string(currentLevelIndex + 1)));

    if (!loadingPath.empty() && !showingLevelStarting && currentLevel) {
        UI::drawText(window, titleFont, "Heading to " + name + "...", 28, UI::GOLD, 400.f, 54.f, UI::Align::Center, true, 3.f);

        int mapW = currentLevel->getWidth();
        int mapH = currentLevel->getHeight();
        float cell = UI::minF(8.f, (UI::MENU_HEIGHT - 230.f) / static_cast<float>(UI::maxI(1, mapH)));
        cell = UI::minF(cell, (UI::MENU_WIDTH - 120.f) / static_cast<float>(UI::maxI(1, mapW)));
        float mapPixelW = static_cast<float>(mapW) * cell;
        float mapPixelH = static_cast<float>(mapH) * cell;
        float offsetX = (UI::MENU_WIDTH - mapPixelW) * 0.5f;
        float offsetY = 78.f;

        UI::drawPanel(window, UI::FR(offsetX - 10.f, offsetY - 10.f, mapPixelW + 20.f, mapPixelH + 20.f),
                  sf::Color(10, 8, 8, 220), UI::PANEL_EDGE, 3.f);

        sf::RectangleShape cellShape(sf::Vector2f(cell - 1.f, cell - 1.f));
        for (int y = 0; y < mapH; ++y) {
            for (int x = 0; x < mapW; ++x) {
                char t = currentLevel->getTile(x, y);
                cellShape.setFillColor(t == 'W' ? sf::Color(76, 70, 86) : sf::Color(40, 78, 48));
                cellShape.setPosition(sf::Vector2f(offsetX + x * cell, offsetY + y * cell));
                window.draw(cellShape);
            }
        }

        size_t pathIndex = loadingPathIndex;
        if (pathIndex >= loadingPath.size()) pathIndex = loadingPath.size() - 1;
        Position cur = loadingPath[pathIndex];
        float mr = cell * (0.8f + 0.2f * std::sin(uiTime * 10.f));
        sf::CircleShape marker(mr, 16);
        marker.setOrigin(sf::Vector2f(mr, mr));
        marker.setFillColor(UI::GOLD_BRIGHT);
        marker.setOutlineThickness(1.5f);
        marker.setOutlineColor(sf::Color(120, 60, 10));
        marker.setPosition(sf::Vector2f(offsetX + cur.x * cell + cell * 0.5f, offsetY + cur.y * cell + cell * 0.5f));
        window.draw(marker);

        float frac = static_cast<float>(loadingPathIndex + 1) / static_cast<float>(loadingPath.size());
        UI::drawPanel(window, UI::FR(200.f, 522.f, 400.f, 12.f), sf::Color(20, 14, 12), sf::Color(150, 108, 52), 2.f);
        sf::RectangleShape fill(sf::Vector2f(396.f * frac, 8.f));
        fill.setPosition(sf::Vector2f(202.f, 524.f));
        fill.setFillColor(UI::GOLD);
        window.draw(fill);

        static const char* tips[5] = {
            "Tip: push rocks sideways to clear a path or crush snakes.",
            "Tip: touch a checkpoint, then press C to return to it.",
            "Tip: yellow keys open chests with extra gems or lives.",
            "Tip: spare gems can be spent on new outfits.",
            "Tip: press a direction key once for each step."
        };
        int tipIdx = (currentLevelIndex + (isBonusLevel ? 1 : 0) + (isBossLevel ? 2 : 0)) % 5;
        UI::drawText(window, font, tips[tipIdx], 14, sf::Color(235, 220, 190), 400.f, 497.f, UI::Align::Center, false, 1.f);
    } else {
        float pop = UI::minF(1.f, levelStartingTimer * 5.f);
        UI::drawText(window, titleFont, name, static_cast<unsigned>(48 + 20 * pop), UI::GOLD, 400.f, 250.f, UI::Align::Center, true, 5.f);
        UI::drawText(window, font, isBossLevel ? "The Anaconda awaits..." : "Get ready, explorer!", 22, UI::CREAM,
                 400.f, 322.f, UI::Align::Center, false, 1.f);
        UI::drawText(window, font, "Press ENTER to skip", 13, sf::Color(200, 185, 160, 180), 400.f, 530.f, UI::Align::Center, false);
    }
}
/*
>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<
-> renderHud and renderWorld
>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<
*/
void Game_Manager::renderWorld() {
    sf::Vector2f cam(std::round(cameraPos.x), std::round(cameraPos.y));
    sf::View view = window.getDefaultView();   // 600 x 400, the real window
    view.setCenter(cam);
    window.setView(view);

    int w = currentLevel->getWidth();
    int h = currentLevel->getHeight();
    int x0 = UI::maxI(0, static_cast<int>(std::floor((cam.x - UI::SCREEN_WIDTH * 0.5f) / UI::TILE)));
    int x1 = UI::minI(w - 1, static_cast<int>(std::floor((cam.x + UI::SCREEN_WIDTH * 0.5f) / UI::TILE)));
    int y0 = UI::maxI(0, static_cast<int>(std::floor((cam.y - UI::SCREEN_HEIGHT * 0.5f) / UI::TILE)));
    int y1 = UI::minI(h - 1, static_cast<int>(std::floor((cam.y + UI::SCREEN_HEIGHT * 0.5f) / UI::TILE)));

    sf::Sprite wallSprite(wallTexture);
    sf::Sprite vineSprite(vinesTexture);
    sf::Vector2u wsz = wallTexture.getSize();
    sf::Vector2u vsz = vinesTexture.getSize();
    if (wsz.x > 0 && wsz.y > 0) wallSprite.setScale(sf::Vector2f(UI::TILE / static_cast<float>(wsz.x), UI::TILE / static_cast<float>(wsz.y)));
    if (vsz.x > 0 && vsz.y > 0) vineSprite.setScale(sf::Vector2f(UI::TILE / static_cast<float>(vsz.x), UI::TILE / static_cast<float>(vsz.y)));

    for (int y = y0; y <= y1; ++y) {
        for (int x = x0; x <= x1; ++x) {
            sf::Sprite& tileSprite = (currentLevel->getTile(x, y) == 'W') ? wallSprite : vineSprite;
            tileSprite.setPosition(sf::Vector2f(static_cast<float>(x) * UI::TILE, static_cast<float>(y) * UI::TILE));
            window.draw(tileSprite);
        }
    }

    currentLevel->getExitDoor().render(window);

    for (GameObject* obj : currentLevel->getObjects()) {
        if (obj) obj->render(window);
    }

    if (player) player->render(window);
}

void Game_Manager::renderHud() {
    if (!player || !currentLevel) return;
    window.setView(window.getDefaultView());   // real pixels

    // ---- top right: level name ----
    std::string tag = "LEVEL " + std::to_string(currentLevelIndex + 1);
    if (isBossLevel) tag = "BOSS LAIR";
    else if (isBonusLevel) tag = "BONUS";
    float tagWidth = UI::textWidth(font, tag, 14, true) + 22.f;
    UI::drawPanel(window, UI::FR(UI::SCREEN_WIDTH - tagWidth - 8.f, 8.f, tagWidth, 26.f), sf::Color(22, 16, 14, 208), UI::PANEL_EDGE, 2.f);
    UI::drawText(window, font, tag, 14, UI::CREAM, UI::SCREEN_WIDTH - tagWidth * 0.5f - 8.f, 21.f, UI::Align::Center, true);

    // ---- top centre: boss health (only while a boss is alive) ----
    Boss* activeBoss = nullptr;
    for (GameObject* obj : currentLevel->getObjects()) {
        Boss* b = dynamic_cast<Boss*>(obj);
        if (b && b->isActive()) activeBoss = b;
    }
    if (activeBoss) {
        float bw = 200.f;
        float bx = (UI::SCREEN_WIDTH - bw) * 0.5f;
        float by = 22.f;
        UI::drawText(window, titleFont, "THE ANACONDA", 12, sf::Color(255, 190, 170), UI::SCREEN_WIDTH * 0.5f, 11.f, UI::Align::Center, true, 1.f);
        int maxHp = UI::maxI(1, activeBoss->getMaxLives());
        float segmentWidth = (bw - 4.f) / static_cast<float>(maxHp);
        UI::drawPanel(window, UI::FR(bx, by, bw, 16.f), sf::Color(30, 8, 8, 230), sf::Color(200, 90, 70), 2.f);
        for (int i = 0; i < activeBoss->getLives(); i++) {
            sf::RectangleShape piece(sf::Vector2f(segmentWidth - 3.f, 10.f));
            piece.setPosition(sf::Vector2f(bx + 2.f + i * segmentWidth + 1.f, by + 3.f));
            piece.setFillColor(sf::Color(220, 56, 48));
            window.draw(piece);
        }
    }

    // ---- bottom: the utility belt (lives, gems found, keys found) ----
    utilityBelt.setLives(player->getLives(), player->getMaxLives());
    utilityBelt.setGems(gemsFoundInLevel, gemsInLevel);
    utilityBelt.setYellowKeys(yellowKeysFound, yellowKeysInLevel);
    utilityBelt.setBlueKeys(blueKeysFound, blueKeysInLevel);
    utilityBelt.render(window);
}

void Game_Manager::renderPauseOverlay() {
    window.setView(menuView);
    UI::drawDim(window, 150);
    UI::drawPanel(window, UI::FR(200.f, 150.f, 400.f, 330.f), UI::PANEL_FILL, UI::PANEL_EDGE, 4.f);
    UI::drawText(window, titleFont, "PAUSED", 46, UI::GOLD, 400.f, 205.f, UI::Align::Center, true, 4.f);

    static const char* labels[UI::PAUSE_COUNT] = {"RESUME", "RESTART LEVEL", "MAIN MENU"};
    for (int i = 0; i < UI::PAUSE_COUNT; ++i) {
        UI::drawButton(window, font, UI::pauseButtonRect(i), labels[i], i == pauseIndex);
    }
    UI::drawText(window, font, "ESC / P  Resume        M  Music on/off", 13, sf::Color(200, 185, 160), 400.f, 455.f, UI::Align::Center, false);
}

void Game_Manager::renderGameOver() {
    window.setView(menuView);
    UI::drawDim(window, 185, sf::Color(60, 0, 0));

    UI::drawText(window, titleFont, "GAME OVER", 64, sf::Color(235, 70, 60), 400.f, 150.f, UI::Align::Center, true, 5.f);
    UI::drawText(window, font, "The temple claims another explorer...", 18, UI::CREAM, 400.f, 214.f, UI::Align::Center, false, 1.f);

    if (lastBankAmount > 0) {
        std::string s = "+" + std::to_string(lastBankAmount) + " gems added to your wallet";
        float w = UI::textWidth(font, s, 18, true);
        drawCurrencyIcon(400.f - w * 0.5f - 22.f, 272.f, 28.f);
        UI::drawText(window, font, s, 18, UI::GOLD_BRIGHT, 400.f + 10.f, 272.f, UI::Align::Center, true, 1.f);
    }
    UI::drawText(window, font, "Wallet: " + std::to_string(customization.getGems()) + " gems", 16, UI::CREAM,
             400.f, 312.f, UI::Align::Center, false, 1.f);

    static const char* labels[2] = {"TRY AGAIN", "MAIN MENU"};
    for (int i = 0; i < 2; ++i) {
        UI::drawButton(window, font, UI::endButtonRect(i), labels[i], i == endIndex);
    }
}

void Game_Manager::renderLevelComplete() {
    window.setView(menuView);
    UI::drawBackdrop(window);
    UI::drawDim(window, 90);

    UI::drawText(window, titleFont, "ADVENTURE COMPLETE!", 48, UI::GOLD, 400.f, 150.f, UI::Align::Center, true, 5.f);
    UI::drawText(window, font, "You conquered the temples of Angkor Wat.", 20, UI::CREAM, 400.f, 215.f, UI::Align::Center, false, 1.f);

    std::string s = "Wallet: " + std::to_string(customization.getGems()) + " gems";
    float w = UI::textWidth(font, s, 20, true);
    drawCurrencyIcon(400.f - w * 0.5f - 24.f, 290.f, 30.f);
    UI::drawText(window, font, s, 20, UI::GOLD_BRIGHT, 400.f + 10.f, 290.f, UI::Align::Center, true, 1.f);
    UI::drawText(window, font, "Visit the Outfitter to spend them!", 16, sf::Color(235, 220, 190), 400.f, 330.f, UI::Align::Center, false);

    UI::drawButton(window, font, UI::endButtonRect(0), "MAIN MENU", true);
}