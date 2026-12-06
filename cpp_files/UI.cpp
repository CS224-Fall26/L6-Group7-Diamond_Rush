#include "UI.hpp"
#include <cmath>

const float UI::SCREEN_WIDTH = 600.f;
const float UI::SCREEN_HEIGHT = 400.f;
const float UI::MENU_WIDTH = 800.f;
const float UI::MENU_HEIGHT = 600.f;
const float UI::TILE = 40.f;
const float UI::PI = 3.14159265f;

const sf::Color UI::GOLD(240, 192, 82);
const sf::Color UI::GOLD_BRIGHT(255, 228, 140);
const sf::Color UI::CREAM(247, 234, 204);
const sf::Color UI::PANEL_FILL(30, 22, 20, 228);
const sf::Color UI::PANEL_EDGE(190, 140, 60);

float UI::maxF(float a, float b) { return a > b ? a : b; }
float UI::minF(float a, float b) { return a < b ? a : b; }
int UI::maxI(int a, int b) { return a > b ? a : b; }
int UI::minI(int a, int b) { return a < b ? a : b; }

sf::Color UI::lerpColor(sf::Color a, sf::Color b, float t) {
    // t = 0 gives colour a, t = 1 gives colour b, anything between is a blend
    t = maxF(0.f, minF(1.f, t));
    unsigned char r = static_cast<unsigned char>(a.r + (b.r - a.r) * t);
    unsigned char g = static_cast<unsigned char>(a.g + (b.g - a.g) * t);
    unsigned char bl = static_cast<unsigned char>(a.b + (b.b - a.b) * t);
    unsigned char al = static_cast<unsigned char>(a.a + (b.a - a.a) * t);
    return sf::Color(r, g, bl, al);
}

// y is the vertical centre of the text
void UI::drawText(sf::RenderWindow& w, const sf::Font& f, const std::string& s, unsigned size,
              sf::Color col, float x, float y, Align a, bool bold,
              float outline, float spacing) {
    sf::Text t(f, s, size);
    t.setFillColor(col);
    t.setLetterSpacing(spacing);
    if (bold) t.setStyle(sf::Text::Bold);
    if (outline > 0.f) {
        t.setOutlineColor(sf::Color(28, 16, 8, 235));
        t.setOutlineThickness(outline);
    }
    sf::FloatRect b = t.getLocalBounds();
    float ox = b.position.x;
    if (a == Align::Center) ox += b.size.x * 0.5f;
    else if (a == Align::Right) ox += b.size.x;
    t.setOrigin(sf::Vector2f(ox, b.position.y + b.size.y * 0.5f));
    t.setPosition(sf::Vector2f(x, y));
    w.draw(t);
}

float UI::textWidth(const sf::Font& f, const std::string& s, unsigned size, bool bold) {
    sf::Text t(f, s, size);
    if (bold) t.setStyle(sf::Text::Bold);
    return t.getLocalBounds().size.x;
}

std::string UI::wrapText(const sf::Font& f, const std::string& s, unsigned size, float maxW) {
    // Goes word by word and starts a new line whenever the current line gets too wide.
    std::string result = "";
    std::string line = "";
    std::string word = "";

    for (size_t i = 0; i <= s.size(); i++) {
        if (i == s.size() || s[i] == ' ') {
            if (!word.empty()) {
                std::string trial = line.empty() ? word : line + " " + word;
                if (textWidth(f, trial, size, false) > maxW && !line.empty()) {
                    result += line + "\n";
                    line = word;
                } else {
                    line = trial;
                }
                word = "";
            }
        } else {
            word += s[i];
        }
    }
    result += line;
    return result;
}

void UI::drawPanel(sf::RenderWindow& w, sf::FloatRect r, sf::Color fill, sf::Color edge, float thick) {
    sf::RectangleShape box(r.size);
    box.setPosition(r.position);
    box.setFillColor(fill);
    box.setOutlineThickness(-thick);
    box.setOutlineColor(edge);
    w.draw(box);
}

void UI::drawDiamond(sf::RenderWindow& w, float x, float y, float radius, sf::Color col) {
    sf::CircleShape d(radius, 4);
    d.setOrigin(sf::Vector2f(radius, radius));
    d.setPosition(sf::Vector2f(x, y));
    d.setFillColor(col);
    w.draw(d);
}

void UI::drawHeart(sf::RenderWindow& w, float cx, float cy, float s, sf::Color col) {
    sf::RectangleShape sq(sf::Vector2f(s, s));
    sq.setOrigin(sf::Vector2f(s * 0.5f, s * 0.5f));
    sq.setRotation(sf::degrees(45.f));
    sq.setPosition(sf::Vector2f(cx, cy + s * 0.1f));
    sq.setFillColor(col);
    w.draw(sq);

    float r = s * 0.5f;
    float off = s * 0.354f;
    sf::CircleShape c(r, 20);
    c.setOrigin(sf::Vector2f(r, r));
    c.setFillColor(col);
    c.setPosition(sf::Vector2f(cx - off, cy - off + s * 0.1f));
    w.draw(c);
    c.setPosition(sf::Vector2f(cx + off, cy - off + s * 0.1f));
    w.draw(c);
}

void UI::drawButton(sf::RenderWindow& w, const sf::Font& f, sf::FloatRect rect, const std::string& label,
                bool selected, unsigned size) {
    float pulse = selected ? 1.f : 0.f;   // selected buttons are simply drawn brighter

    sf::RectangleShape shadow(rect.size);
    shadow.setPosition(rect.position + sf::Vector2f(3.f, 4.f));
    shadow.setFillColor(sf::Color(0, 0, 0, 120));
    w.draw(shadow);

    drawPanel(w, rect,
              selected ? sf::Color(128, 82, 30, 248) : sf::Color(54, 40, 32, 235),
              selected ? lerpColor(GOLD, GOLD_BRIGHT, pulse) : sf::Color(150, 108, 52), 3.f);

    sf::RectangleShape hl(sf::Vector2f(rect.size.x - 10.f, 2.f));
    hl.setPosition(rect.position + sf::Vector2f(5.f, 6.f));
    hl.setFillColor(sf::Color(255, 255, 255, selected ? 70 : 28));
    w.draw(hl);

    float cx = rect.position.x + rect.size.x * 0.5f;
    float cy = rect.position.y + rect.size.y * 0.5f;
    drawText(w, f, label, size, selected ? sf::Color(255, 244, 205) : CREAM, cx, cy, Align::Center, true,
             selected ? 2.f : 1.f);

    if (selected) {
        float m = 12.f + pulse * 3.f;
        drawDiamond(w, rect.position.x - m - 4.f, cy, 7.f, GOLD_BRIGHT);
        drawDiamond(w, rect.position.x + rect.size.x + m + 4.f, cy, 7.f, GOLD_BRIGHT);
    }
}

// ---- scenery used on every menu-like screen ----
// A plain filled rectangle from (x0,y0) to (x1,y1) - used for the temple steps
void UI::drawBlock(sf::RenderWindow& w, sf::Color col, float x0, float y0, float x1, float y1) {
    sf::RectangleShape block(sf::Vector2f(x1 - x0, y1 - y0));
    block.setPosition(sf::Vector2f(x0, y0));
    block.setFillColor(col);
    w.draw(block);
}

void UI::drawLotusTower(sf::RenderWindow& w, float cx, float baseY, float width, float h, sf::Color col) {
    float hw = width * 0.5f;
    sf::ConvexShape s;
    s.setPointCount(11);
    s.setPoint(0, sf::Vector2f(cx - hw, baseY));
    s.setPoint(1, sf::Vector2f(cx - hw, baseY - h * 0.30f));
    s.setPoint(2, sf::Vector2f(cx - hw * 0.78f, baseY - h * 0.50f));
    s.setPoint(3, sf::Vector2f(cx - hw * 0.62f, baseY - h * 0.66f));
    s.setPoint(4, sf::Vector2f(cx - hw * 0.38f, baseY - h * 0.82f));
    s.setPoint(5, sf::Vector2f(cx, baseY - h));
    s.setPoint(6, sf::Vector2f(cx + hw * 0.38f, baseY - h * 0.82f));
    s.setPoint(7, sf::Vector2f(cx + hw * 0.62f, baseY - h * 0.66f));
    s.setPoint(8, sf::Vector2f(cx + hw * 0.78f, baseY - h * 0.50f));
    s.setPoint(9, sf::Vector2f(cx + hw, baseY - h * 0.30f));
    s.setPoint(10, sf::Vector2f(cx + hw, baseY));
    s.setFillColor(col);
    w.draw(s);
}

void UI::drawPalm(sf::RenderWindow& w, float x, float baseY, float h, float lean, sf::Color col) {
    const int segs = 8;
    sf::Vector2f prev(x, baseY);
    sf::Vector2f top = prev;
    for (int k = 1; k <= segs; ++k) {
        float f = static_cast<float>(k) / segs;
        sf::Vector2f p(x + lean * h * f * f, baseY - h * f);
        sf::Vector2f d = p - prev;
        float len = std::sqrt(d.x * d.x + d.y * d.y) + 1.f;
        float thick = 11.f - 6.f * f;
        sf::RectangleShape seg(sf::Vector2f(len, thick));
        seg.setOrigin(sf::Vector2f(0.f, thick * 0.5f));
        seg.setPosition(prev);
        seg.setRotation(sf::radians(std::atan2(d.y, d.x)));
        seg.setFillColor(col);
        w.draw(seg);
        prev = p;
        top = p;
    }
    for (int i = 0; i < 7; ++i) {
        float ang = (-165.f + i * 25.f) * PI / 180.f;
        float L = 78.f;
        sf::Vector2f dir(std::cos(ang), std::sin(ang));
        sf::Vector2f perp(-dir.y, dir.x);
        sf::Vector2f mid = top + dir * (L * 0.55f);
        sf::Vector2f tip = top + dir * L + sf::Vector2f(0.f, L * 0.30f);
        sf::ConvexShape leaf;
        leaf.setPointCount(4);
        leaf.setPoint(0, top);
        leaf.setPoint(1, mid + perp * 9.f);
        leaf.setPoint(2, tip);
        leaf.setPoint(3, mid - perp * 9.f);
        leaf.setFillColor(col);
        w.draw(leaf);
    }
}

void UI::drawVines(sf::RenderWindow& w) {
    for (int i = 0; i < 24; ++i) {
        float x = i * 34.f + static_cast<float>((i * 13) % 22);
        float len = 40.f + static_cast<float>((i * 37) % 80);
        int segs = static_cast<int>(len / 8.f);
        for (int s = 0; s < segs; ++s) {
            float f = static_cast<float>(s) / segs;
            float sway = 3.f * f;   // a slight curve so the vines do not look stiff
            sf::RectangleShape seg(sf::Vector2f(3.f, 9.f));
            seg.setPosition(sf::Vector2f(x + sway, s * 8.f));
            seg.setFillColor(sf::Color(22, 58, 34));
            w.draw(seg);
            if (s % 3 == 2) {
                sf::CircleShape leaf(5.f, 8);
                leaf.setScale(sf::Vector2f(1.f, 0.6f));
                leaf.setFillColor(sf::Color(40, 104, 52));
                leaf.setPosition(sf::Vector2f(x + sway + ((s / 3) % 2 == 0 ? -9.f : 3.f), s * 8.f));
                w.draw(leaf);
            }
        }
    }
}

void UI::drawBackdrop(sf::RenderWindow& w) {
    // sky: dusk gradient
    const int bands = 48;
    const float horizon = 410.f;
    const sf::Color top(18, 26, 66), mid(128, 58, 100), low(236, 122, 70), hor(255, 204, 108);
    for (int i = 0; i < bands; ++i) {
        float f = static_cast<float>(i) / (bands - 1);
        sf::Color c;
        if (f < 0.45f) c = lerpColor(top, mid, f / 0.45f);
        else if (f < 0.75f) c = lerpColor(mid, low, (f - 0.45f) / 0.30f);
        else c = lerpColor(low, hor, (f - 0.75f) / 0.25f);
        sf::RectangleShape band(sf::Vector2f(MENU_WIDTH, horizon / bands + 1.f));
        band.setPosition(sf::Vector2f(0.f, i * (horizon / bands)));
        band.setFillColor(c);
        w.draw(band);
    }
    sf::RectangleShape below(sf::Vector2f(MENU_WIDTH, MENU_HEIGHT - horizon));
    below.setPosition(sf::Vector2f(0.f, horizon));
    below.setFillColor(sf::Color(30, 20, 36));
    w.draw(below);

    // stars
    for (int i = 0; i < 36; ++i) {
        float x = static_cast<float>((i * 97) % 800);
        float y = static_cast<float>((i * 53) % 190);
        float a = 140.f;
        sf::RectangleShape star(sf::Vector2f(2.f, 2.f));
        star.setPosition(sf::Vector2f(x, y));
        star.setFillColor(sf::Color(255, 244, 220, static_cast<unsigned char>(a)));
        w.draw(star);
    }

    // sun with glow
    const sf::Vector2f sun(585.f, 330.f);
    const float glowR[3] = {150.f, 112.f, 82.f};
    const unsigned char glowA[3] = {26, 40, 70};
    for (int i = 0; i < 3; ++i) {
        sf::CircleShape g(glowR[i], 48);
        g.setOrigin(sf::Vector2f(glowR[i], glowR[i]));
        g.setPosition(sun);
        g.setFillColor(sf::Color(255, 214, 130, glowA[i]));
        w.draw(g);
    }
    sf::CircleShape disk(62.f, 48);
    disk.setOrigin(sf::Vector2f(62.f, 62.f));
    disk.setPosition(sun);
    disk.setFillColor(sf::Color(255, 232, 160));
    w.draw(disk);

    // clouds (they stay where they are)
    for (int i = 0; i < 5; ++i) {
        float x = i * 190.f - 60.f;
        float y = 70.f + i * 38.f;
        for (int k = 0; k < 3; ++k) {
            sf::CircleShape c(34.f - k * 6.f, 24);
            c.setScale(sf::Vector2f(1.7f, 0.5f));
            c.setFillColor(sf::Color(255, 176, 150, 54));
            c.setPosition(sf::Vector2f(x + k * 46.f, y - k * 5.f));
            w.draw(c);
        }
    }

    // far ridge
    for (int i = -1; i < 7; ++i) {
        float r = 110.f + static_cast<float>((i * 29 + 40) % 50);
        sf::CircleShape hill(r, 40);
        hill.setOrigin(sf::Vector2f(r, r));
        hill.setPosition(sf::Vector2f(i * 150.f + 40.f, horizon + 55.f));
        hill.setFillColor(sf::Color(96, 52, 96));
        w.draw(hill);
    }

    // Angkor Wat silhouette
    const sf::Color temple(38, 22, 42);
    drawBlock(w, temple, 170.f, 392.f, 630.f, 430.f);
    drawBlock(w, temple, 215.f, 362.f, 585.f, 392.f);
    drawBlock(w, temple, 268.f, 338.f, 532.f, 362.f);
    drawLotusTower(w, 400.f, 340.f, 96.f, 160.f, temple);
    drawLotusTower(w, 328.f, 350.f, 62.f, 104.f, temple);
    drawLotusTower(w, 472.f, 350.f, 62.f, 104.f, temple);
    drawLotusTower(w, 268.f, 362.f, 46.f, 72.f, temple);
    drawLotusTower(w, 532.f, 362.f, 46.f, 72.f, temple);
    for (int i = 0; i < 9; ++i) {
        float flick = 170.f;
        sf::RectangleShape door(sf::Vector2f(8.f, 15.f));
        door.setPosition(sf::Vector2f(236.f + i * 36.f, 402.f));
        door.setFillColor(sf::Color(255, 196, 96, static_cast<unsigned char>(flick)));
        w.draw(door);
    }

    // near jungle layer
    for (int i = -1; i < 9; ++i) {
        float r = 70.f + static_cast<float>((i * 41 + 17) % 40);
        sf::CircleShape bush(r, 36);
        bush.setOrigin(sf::Vector2f(r, r));
        bush.setPosition(sf::Vector2f(i * 110.f + 20.f, 560.f + static_cast<float>((i * 23) % 30)));
        bush.setFillColor((i % 2 == 0) ? sf::Color(16, 44, 34) : sf::Color(22, 58, 40));
        w.draw(bush);
    }
    drawPalm(w, 46.f, 580.f, 250.f, 0.30f, sf::Color(10, 30, 24));
    drawPalm(w, 760.f, 580.f, 280.f, -0.28f, sf::Color(10, 30, 24));
    drawVines(w);
}

void UI::drawDim(sf::RenderWindow& w, unsigned char alpha, sf::Color tint) {
    sf::RectangleShape r(sf::Vector2f(MENU_WIDTH, MENU_HEIGHT));
    r.setFillColor(sf::Color(tint.r, tint.g, tint.b, alpha));
    w.draw(r);
}

// ---- button layouts (shared by rendering, hover and click handling) ----

sf::FloatRect UI::menuButtonRect(int i) { return sf::FloatRect(sf::Vector2f(250.f, 214.f + i * 58.f), sf::Vector2f(300.f, 46.f)); }
sf::FloatRect UI::pauseButtonRect(int i) { return sf::FloatRect(sf::Vector2f(250.f, 262.f + i * 62.f), sf::Vector2f(300.f, 46.f)); }
sf::FloatRect UI::endButtonRect(int i) { return sf::FloatRect(sf::Vector2f(250.f, 400.f + i * 62.f), sf::Vector2f(300.f, 46.f)); }
sf::FloatRect UI::devButtonRect(int i) { return sf::FloatRect(sf::Vector2f(230.f, 150.f + i * 56.f), sf::Vector2f(340.f, 44.f)); }
sf::FloatRect UI::backButtonRect() { return sf::FloatRect(sf::Vector2f(30.f, 516.f), sf::Vector2f(120.f, 36.f)); }
sf::FloatRect UI::customCardRect(int i) { return sf::FloatRect(sf::Vector2f(40.f + i * 185.f, 130.f), sf::Vector2f(165.f, 330.f)); }
sf::FloatRect UI::customActionRect(int i) {
    sf::FloatRect c = customCardRect(i);
    return sf::FloatRect(sf::Vector2f(c.position.x + 12.f, c.position.y + c.size.y - 48.f), sf::Vector2f(c.size.x - 24.f, 36.f));
}



sf::FloatRect UI::FR(float x, float y, float w, float h) {
    return sf::FloatRect(sf::Vector2f(x, y), sf::Vector2f(w, h));
}

void UI::drawIcon(sf::RenderWindow& w, const sf::Texture& tex, float cx, float cy, float size) {
    sf::Vector2u sz = tex.getSize();
    if (sz.x == 0 || sz.y == 0) return;
    sf::Sprite s(tex);
    s.setOrigin(sf::Vector2f(static_cast<float>(sz.x) * 0.5f, static_cast<float>(sz.y) * 0.5f));
    float k = size / static_cast<float>(maxF(sz.x, sz.y));
    s.setScale(sf::Vector2f(k, k));
    s.setPosition(sf::Vector2f(cx, cy));
    w.draw(s);
}

void UI::drawGroundShadow(sf::RenderWindow& w, float cx, float cy, float radius) {
    sf::CircleShape sh(radius, 28);
    sh.setOrigin(sf::Vector2f(radius, radius));
    sh.setScale(sf::Vector2f(1.f, 0.28f));
    sh.setFillColor(sf::Color(0, 0, 0, 110));
    sh.setPosition(sf::Vector2f(cx, cy));
    w.draw(sh);
}