#ifndef UI_HPP
#define UI_HPP

#include <SFML/Graphics.hpp>
#include <string>

/*
=== UI ===
-> Static helper class (never created as an object) with shared sizes, colours and drawing tools
-> Used by Game_Manager, UtilityBelt and the other screens so they all look the same

-> Public functions <-
    Maths helpers
    -> maxF / minF / maxI / minI: larger or smaller of two float or int values
    -> lerpColor: blends between two colours
    -> FR: shortcut to create a sf::FloatRect

    Text
    -> drawText: draws text with alignment, bold, outline and spacing (y is the vertical centre)
    -> textWidth: measures how wide a piece of text is
    -> wrapText: splits text into lines that fit a maximum width

    Shapes
    -> drawPanel: draws a filled box with a border
    -> drawDiamond / drawHeart: draw the diamond and heart shapes
    -> drawButton: draws a menu button, highlighted when selected
    -> drawIcon: draws a texture centred at a point and scaled to a size
    -> drawGroundShadow: draws a soft shadow under objects
    -> drawDim: darkens the whole screen (used behind pause and end screens)

    Scenery
    -> drawBlock: draws a coloured rectangle from two corners
    -> drawLotusTower / drawPalm: draw the temple tower and palm tree decorations
    -> drawVines: draws the hanging vines
    -> drawBackdrop: draws the full menu background scene

    Button positions (used for both drawing and mouse clicks)
    -> menuButtonRect / pauseButtonRect / endButtonRect / devButtonRect: rectangle of button i on each menu
    -> backButtonRect: rectangle of the back button
    -> customCardRect / customActionRect: rectangles of outfit cards and action buttons in the shop
*/

class UI {
public:
    // ---- sizes ----
    // The real window is SCREEN_WIDTH x SCREEN_HEIGHT pixels. The menus are drawn on a bigger
    // "paper" (MENU_WIDTH x MENU_HEIGHT) that the Game_Manager shrinks to fit the window.
    static const float SCREEN_WIDTH;
    static const float SCREEN_HEIGHT;
    static const float MENU_WIDTH;
    static const float MENU_HEIGHT;
    static const float TILE;
    static const float PI;

    // how many buttons each menu has
    static const int MENU_COUNT = 5;
    static const int PAUSE_COUNT = 3;
    static const int DEV_COUNT = 6;

    // ---- colours ----
    static const sf::Color GOLD;
    static const sf::Color GOLD_BRIGHT;
    static const sf::Color CREAM;
    static const sf::Color PANEL_FILL;
    static const sf::Color PANEL_EDGE;

    enum class Align { Left, Center, Right };

    // ---- small maths helpers ----
    static float maxF(float a, float b);
    static float minF(float a, float b);
    static int maxI(int a, int b);
    static int minI(int a, int b);

    static sf::Color lerpColor(sf::Color a, sf::Color b, float t);
    static sf::FloatRect FR(float x, float y, float w, float h);

    // ---- text ----
    // y is the vertical centre of the text
    static void drawText(sf::RenderWindow& w, const sf::Font& f, const std::string& s, unsigned size,
                         sf::Color col, float x, float y, Align a = Align::Left, bool bold = false,
                         float outline = 0.f, float spacing = 1.f);
    static float textWidth(const sf::Font& f, const std::string& s, unsigned size, bool bold = false);
    static std::string wrapText(const sf::Font& f, const std::string& s, unsigned size, float maxW);

    // ---- shapes ----
    static void drawPanel(sf::RenderWindow& w, sf::FloatRect r, sf::Color fill, sf::Color edge, float thick = 3.f);
    static void drawDiamond(sf::RenderWindow& w, float x, float y, float radius, sf::Color col);
    static void drawHeart(sf::RenderWindow& w, float cx, float cy, float s, sf::Color col);
    static void drawButton(sf::RenderWindow& w, const sf::Font& f, sf::FloatRect rect, const std::string& label,
                           bool selected, unsigned size = 22);
    static void drawIcon(sf::RenderWindow& w, const sf::Texture& tex, float cx, float cy, float size);
    static void drawGroundShadow(sf::RenderWindow& w, float cx, float cy, float radius);
    static void drawDim(sf::RenderWindow& w, unsigned char alpha, sf::Color tint = sf::Color(0, 0, 0));

    // ---- scenery ----
    static void drawBlock(sf::RenderWindow& w, sf::Color col, float x0, float y0, float x1, float y1);
    static void drawLotusTower(sf::RenderWindow& w, float cx, float baseY, float width, float h, sf::Color col);
    static void drawPalm(sf::RenderWindow& w, float x, float baseY, float h, float lean, sf::Color col);
    static void drawVines(sf::RenderWindow& w);
    static void drawBackdrop(sf::RenderWindow& w);

    // ---- where the buttons are (used for drawing AND for mouse clicks) ----
    static sf::FloatRect menuButtonRect(int i);
    static sf::FloatRect pauseButtonRect(int i);
    static sf::FloatRect endButtonRect(int i);
    static sf::FloatRect devButtonRect(int i);
    static sf::FloatRect backButtonRect();
    static sf::FloatRect customCardRect(int i);
    static sf::FloatRect customActionRect(int i);
};

#endif