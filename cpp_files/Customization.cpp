#include "Customization.hpp"
#include <iostream>

Customization::Customization()
    : gems(0), equipped(0) {

    owned[0] = true;    // the starting outfit is always owned
    owned[1] = false;
    owned[2] = false;
    owned[3] = false;

    setOutfit(0, "Classic Explorer", "The trusty look of a seasoned treasure hunter.", 0,
              "Picture/player.png", "Picture/player_gem.png", "Picture/player_life.png");
    setOutfit(1, "Crimson Ranger", "A bold red vest for bold risk takers.", 25,
              "Picture/outfit_ranger.png", "Picture/outfit_ranger_gem.png", "Picture/outfit_ranger_life.png");
    setOutfit(2, "Jungle Camo", "Blend into the vines of Angkor Wat.", 50,
              "Picture/outfit_jungle.png", "Picture/outfit_jungle_gem.png", "Picture/outfit_jungle_life.png");
    setOutfit(3, "Golden Pharaoh", "Gold and royal purple, fit for a temple king.", 100,
              "Picture/outfit_pharaoh.png", "Picture/outfit_pharaoh_gem.png", "Picture/outfit_pharaoh_life.png");

}

void Customization::setOutfit(int index, const std::string& name, const std::string& description, int price,
                              const std::string& sprite, const std::string& gemPose, const std::string& lifePose) {
    outfits[index].name = name;
    outfits[index].description = description;
    outfits[index].price = price;
    outfits[index].spriteFile = sprite;
    outfits[index].gemPoseFile = gemPose;
    outfits[index].lifePoseFile = lifePose;
}

bool Customization::validIndex(int index) const {
    return index >= 0 && index < OUTFIT_COUNT;
}

// Loads one picture. Big pictures are smoothed so they don't look jagged when shrunk to 40px.
bool Customization::loadOneTexture(sf::Texture& texture, const std::string& file) {
    if (!texture.loadFromFile(file)) {
        std::cerr << "Failed to load " << file << "\n";
        return false;
    }
    if (texture.getSize().x > 64) {
        texture.setSmooth(true);
    }
    return true;
}

void Customization::loadTextures() {
    for (int i = 0; i < OUTFIT_COUNT; i++) {
        bool ok1 = loadOneTexture(playerTextures[i], outfits[i].spriteFile);
        bool ok2 = loadOneTexture(gemPoseTextures[i], outfits[i].gemPoseFile);
        bool ok3 = loadOneTexture(lifePoseTextures[i], outfits[i].lifePoseFile);

        // If an outfit picture is missing, use the classic explorer instead
        if (i > 0) {
            if (!ok1) playerTextures[i] = playerTextures[0];
            if (!ok2) gemPoseTextures[i] = gemPoseTextures[0];
            if (!ok3) lifePoseTextures[i] = lifePoseTextures[0];
        }
    }
}

int Customization::getGems() const { return gems; }

void Customization::addGems(int amount) {
    if (amount <= 0) return;
    gems += amount;
}

int Customization::getOutfitCount() const { return OUTFIT_COUNT; }

const Outfit& Customization::getOutfit(int index) const {
    if (!validIndex(index)) return outfits[0];
    return outfits[index];
}

bool Customization::isOwned(int index) const { return validIndex(index) && owned[index]; }
bool Customization::isEquipped(int index) const { return index == equipped; }
bool Customization::canAfford(int index) const { return validIndex(index) && gems >= outfits[index].price; }
int Customization::getEquippedIndex() const { return equipped; }

int Customization::purchase(int index) {
    if (!validIndex(index)) return BAD_INDEX;
    if (owned[index]) return ALREADY_OWNED;
    if (gems < outfits[index].price) return NOT_ENOUGH_GEMS;

    gems -= outfits[index].price;
    owned[index] = true;
    return BOUGHT;
}

bool Customization::equip(int index) {
    if (!validIndex(index) || !owned[index]) return false;
    equipped = index;
    return true;
}

const sf::Texture& Customization::getPlayerTexture(int index) const {
    if (!validIndex(index)) return playerTextures[0];
    return playerTextures[index];
}
const sf::Texture& Customization::getGemPoseTexture(int index) const {
    if (!validIndex(index)) return gemPoseTextures[0];
    return gemPoseTextures[index];
}
const sf::Texture& Customization::getLifePoseTexture(int index) const {
    if (!validIndex(index)) return lifePoseTextures[0];
    return lifePoseTextures[index];
}

const sf::Texture& Customization::getEquippedTexture() const { return getPlayerTexture(equipped); }
const sf::Texture& Customization::getEquippedGemPose() const { return getGemPoseTexture(equipped); }
const sf::Texture& Customization::getEquippedLifePose() const { return getLifePoseTexture(equipped); }