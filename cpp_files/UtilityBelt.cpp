#include "UtilityBelt.hpp"
#include "UI.hpp"
#include <string>

UtilityBelt::UtilityBelt(Position pos, const sf::Texture& texture)
    : GameObject(pos, texture),
      healthBar(nullptr),
      gemIcon(nullptr),
      yellowKeyIcon(nullptr),
      blueKeyIcon(nullptr),
      font(nullptr),
      lives(3),
      maxLives(5),
      gemsFound(0),
      gemsInMaze(0),
      yellowKeysFound(0),
      yellowKeysInMaze(0),
      blueKeysFound(0),
      blueKeysInMaze(0),
      gemBounceTimer(0.f) {}

void UtilityBelt::setHealthBar(HealthBar& bar) { healthBar = &bar; }

void UtilityBelt::setIcons(const sf::Texture& gem, const sf::Texture& yellowKey, const sf::Texture& blueKey) {
    gemIcon = &gem;
    yellowKeyIcon = &yellowKey;
    blueKeyIcon = &blueKey;
}

void UtilityBelt::setFont(const sf::Font& newFont) { font = &newFont; }

void UtilityBelt::setLives(int currentLives, int maximumLives) {
    lives = currentLives;
    maxLives = maximumLives;
}

void UtilityBelt::setGems(int found, int inMaze) {
    if (found > gemsFound) gemBounceTimer = 0.25f;   // a new gem was picked up
    gemsFound = found;
    gemsInMaze = inMaze;
}

void UtilityBelt::setYellowKeys(int found, int inMaze) {
    yellowKeysFound = found;
    yellowKeysInMaze = inMaze;
}

void UtilityBelt::setBlueKeys(int found, int inMaze) {
    blueKeysFound = found;
    blueKeysInMaze = inMaze;
}

void UtilityBelt::update(float dt, Level& level) {
    (void)level;
    if (gemBounceTimer > 0.f) {
        gemBounceTimer -= dt;
        if (gemBounceTimer < 0.f) gemBounceTimer = 0.f;
    }
}

// The purple adventure pouch with a gem on it, and the count "found / in maze" next to it
void UtilityBelt::drawGemPouch(sf::RenderWindow& window, float x, float y) {
    float bounce = -5.f * (gemBounceTimer / 0.25f);   // hops up a little when a gem is collected
    float cy = y + bounce;

    // the sack
    sf::CircleShape sack(14.f, 24);
    sack.setOrigin(sf::Vector2f(14.f, 14.f));
    sack.setPosition(sf::Vector2f(x, cy + 4.f));
    sack.setFillColor(sf::Color(128, 62, 176));
    sack.setOutlineThickness(2.f);
    sack.setOutlineColor(sf::Color(40, 18, 60));
    window.draw(sack);

    // neck of the sack and the drawstring
    sf::RectangleShape neck(sf::Vector2f(14.f, 7.f));
    neck.setOrigin(sf::Vector2f(7.f, 7.f));
    neck.setPosition(sf::Vector2f(x, cy - 7.f));
    neck.setFillColor(sf::Color(96, 44, 140));
    neck.setOutlineThickness(2.f);
    neck.setOutlineColor(sf::Color(40, 18, 60));
    window.draw(neck);

    sf::RectangleShape string(sf::Vector2f(18.f, 3.f));
    string.setOrigin(sf::Vector2f(9.f, 1.5f));
    string.setPosition(sf::Vector2f(x, cy - 4.f));
    string.setFillColor(sf::Color(238, 196, 84));
    window.draw(string);

    // gem picture on the sack
    if (gemIcon) UI::drawIcon(window, *gemIcon, x, cy + 6.f, 18.f);

    // the numbers
    if (!font) return;
    sf::Color numberColor = UI::GOLD_BRIGHT;
    if (gemsInMaze > 0 && gemsFound >= gemsInMaze) numberColor = sf::Color(140, 240, 140);   // all gems found
    std::string text = std::to_string(gemsFound) + " / " + std::to_string(gemsInMaze);
    UI::drawText(window, *font, text, 15, numberColor, x + 22.f, y + 2.f, UI::Align::Left, true, 1.f);
}

// One key picture with its count: "found / in maze"
void UtilityBelt::drawKeyCounter(sf::RenderWindow& window, const sf::Texture* icon, int found, int total, float x, float y) {
    if (icon) UI::drawIcon(window, *icon, x, y, 24.f);
    if (!font) return;

    sf::Color color = UI::CREAM;
    if (total == 0) color = sf::Color(150, 140, 130);                 // no key of this colour in the maze
    else if (found >= total) color = sf::Color(140, 240, 140);        // all of them collected
    std::string text = std::to_string(found) + "/" + std::to_string(total);
    UI::drawText(window, *font, text, 14, color, x + 16.f, y, UI::Align::Left, true, 1.f);
}

// A little wooden board with two hooks: yellow keys on the left, blue keys on the right
void UtilityBelt::drawKeyHook(sf::RenderWindow& window, float x, float y) {
    float boardWidth = 124.f;
    float boardHeight = 34.f;

    sf::RectangleShape board(sf::Vector2f(boardWidth, boardHeight));
    board.setPosition(sf::Vector2f(x, y - boardHeight / 2.f));
    board.setFillColor(sf::Color(70, 44, 26));
    board.setOutlineThickness(2.f);
    board.setOutlineColor(sf::Color(28, 16, 8));
    window.draw(board);

    // two small hooks on the top edge
    for (int i = 0; i < 2; i++) {
        sf::CircleShape hook(3.f, 12);
        hook.setOrigin(sf::Vector2f(3.f, 3.f));
        hook.setPosition(sf::Vector2f(x + 18.f + i * 62.f, y - boardHeight / 2.f + 4.f));
        hook.setFillColor(sf::Color(214, 176, 80));
        window.draw(hook);
    }

    drawKeyCounter(window, yellowKeyIcon, yellowKeysFound, yellowKeysInMaze, x + 18.f, y + 3.f);
    drawKeyCounter(window, blueKeyIcon, blueKeysFound, blueKeysInMaze, x + 80.f, y + 3.f);
}

void UtilityBelt::render(sf::RenderWindow& window) {
    float width = static_cast<float>(window.getSize().x);
    float height = static_cast<float>(window.getSize().y);
    float stripHeight = 46.f;

    // the leather belt strip along the bottom of the screen
    sf::RectangleShape strip(sf::Vector2f(width, stripHeight));
    strip.setPosition(sf::Vector2f(0.f, height - stripHeight));
    strip.setFillColor(sf::Color(44, 28, 18, 235));
    window.draw(strip);

    sf::RectangleShape edge(sf::Vector2f(width, 2.f));
    edge.setPosition(sf::Vector2f(0.f, height - stripHeight));
    edge.setFillColor(sf::Color(190, 140, 60));
    window.draw(edge);

    float middleY = height - stripHeight / 2.f + 1.f;

    // left: gem pouch    middle: health bar    right: key hook
    drawGemPouch(window, 24.f, middleY);

    if (healthBar) {
        healthBar->draw(window, lives, maxLives, width / 2.f, height - 6.f, 0.6f);
    }

    drawKeyHook(window, width - 134.f, middleY);
}