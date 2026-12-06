#ifndef CUSTOMIZATION_HPP
#define CUSTOMIZATION_HPP

#include <SFML/Graphics.hpp>
#include <string>

/*
=== Customization Class ===
-> Standalone class which inherits from nothing
-> Uses a struct specifically for the 4 outfits being used in code

=== Constructors ===
-> Customization: Initializes gem and equipped index to zero and loads all the outfits into the Outfits[4]

=== Setters ===
-> loadTextures: Exactly what it sounds. Loads the 4 outfit sprites and keeps a check if an image is not 
avalaible then load the default outfit

=== Getters ===
-> getGems: return current gems
-> getOutfitCount: return outfit count
-> getOutfit: return outfit struct according to current equipped index
-> isOwned: returns true or false according to equipped index to tell if the outdit is Owned or no
-> isEquipped: same as isOwned, just returns true or false is outfit is equipped
-> canAfford: returns true or false is user can buy this outfit
-> getEquippedIndex: return equipped index
-> purchase: returns specific number according to conditions.
    -> 0 = BOUGHT ->> if it is BOUGHT, decrement amount of gems
    -> 1 = ALREADY_OWNED
    -> 2 = NOT_ENOUGH_GEMS
    -> 3 = BAD_INDEX (if index at which you're trying to purchase is out of bounds)
-> equip: update equipped index according to owning and valid index

->> Basically just return the Textures (png images according to selected outfit) <<-
-> getPlayerTexture
-> getGemPoseTexture
-> getLifePoseTexture
-> getEquippedTexture
-> getEquippedGemPose
-> getEquippedLifePose
*/

struct Outfit {
    std::string name;
    std::string description;
    int price;
    std::string spriteFile;    // normal picture of the player
    std::string gemPoseFile;   // picture shown when a chest gives gems
    std::string lifePoseFile;  // picture shown when a chest gives a life
};

class Customization {
private:
    static const int OUTFIT_COUNT = 4;  //constant count of all the outfits

    int gems;            // the wallet
    int equipped;        // which outfit is being worn
    bool owned[4];
    Outfit outfits[4];
    sf::Texture playerTextures[4];
    sf::Texture gemPoseTextures[4];
    sf::Texture lifePoseTextures[4];

    bool validIndex(int index) const;
    void setOutfit(int index, const std::string& name, const std::string& description, int price,
                   const std::string& sprite, const std::string& gemPose, const std::string& lifePose);
    bool loadOneTexture(sf::Texture& texture, const std::string& file);

public:
    // purchase() returns one of these numbers
    static const int BOUGHT = 0;
    static const int ALREADY_OWNED = 1;
    static const int NOT_ENOUGH_GEMS = 2;
    static const int BAD_INDEX = 3;

    Customization();

    void loadTextures();      // call once after the window exists

    int getGems() const;
    void addGems(int amount);

    int getOutfitCount() const;
    const Outfit& getOutfit(int index) const;
    bool isOwned(int index) const;
    bool isEquipped(int index) const;
    bool canAfford(int index) const;
    int getEquippedIndex() const;

    int purchase(int index);   // spends gems (does not wear it)
    bool equip(int index);     // only works for outfits you own

    const sf::Texture& getPlayerTexture(int index) const;
    const sf::Texture& getGemPoseTexture(int index) const;
    const sf::Texture& getLifePoseTexture(int index) const;

    const sf::Texture& getEquippedTexture() const;
    const sf::Texture& getEquippedGemPose() const;
    const sf::Texture& getEquippedLifePose() const;
};

#endif