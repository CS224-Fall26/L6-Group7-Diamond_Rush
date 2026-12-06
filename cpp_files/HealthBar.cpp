#include "HealthBar.hpp"
#include <iostream>
#include <string>

HealthBar::HealthBar() : loaded(false) {}

void HealthBar::loadImages() {
    loaded = true;
    for (int i = 0; i <= 5; i++) {
        std::string fileName = "Picture/health_" + std::to_string(i) + ".png";
        if (!images[i].loadFromFile(fileName)) {
            std::cerr << "Could not load " << fileName << "\n";
            loaded = false;
        } else {
            images[i].setSmooth(true);   // looks cleaner when the picture is made smaller
        }
    }
}

void HealthBar::draw(sf::RenderWindow& window, int lives, int maxLives, float centerX, float bottomY, float scale) {
    // Keep the life count between 0 and 5 so we always pick a valid picture
    if (lives < 0) lives = 0;
    if (lives > 5) lives = 5;

    if (loaded) {
        sf::Sprite barSprite(images[lives]);
        float barWidth = static_cast<float>(images[lives].getSize().x) * scale;
        float barHeight = static_cast<float>(images[lives].getSize().y) * scale;
        barSprite.setScale(sf::Vector2f(scale, scale));
        barSprite.setPosition(sf::Vector2f(centerX - barWidth / 2.f, bottomY - barHeight));
        window.draw(barSprite);
        return;
    }

    // Backup drawing (used only if the PNGs are missing): simple red blocks
    float blockWidth = 30.f * scale / 0.6f;
    float totalWidth = maxLives * (blockWidth + 3.f);
    float startX = centerX - totalWidth / 2.f;
    for (int i = 0; i < maxLives; i++) {
        sf::RectangleShape block(sf::Vector2f(blockWidth, 18.f));
        block.setPosition(sf::Vector2f(startX + i * (blockWidth + 3.f), bottomY - 18.f));
        if (i < lives) block.setFillColor(sf::Color(220, 50, 60));
        else block.setFillColor(sf::Color(60, 60, 80));
        block.setOutlineThickness(2.f);
        block.setOutlineColor(sf::Color(20, 20, 30));
        window.draw(block);
    }
}