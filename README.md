# Diamond Rush — Angkor Wat

A tile-based 2D puzzle-adventure game built in **C++** using **SFML (Simple and Fast Multimedia Library)**. Inspired by classic temple-exploration arcade games, players navigate the traps of Angkor Wat, push boulders, evade hazards, collect gems and keys, unlock explorer outfits, and face off against **The Anaconda** boss.

## Table of Contents

* [Features](#features)
* [Controls](#controls)
* [Gameplay Mechanics](#gameplay-mechanics)
* [Project Architecture](#project-architecture)
* [Directory Structure & Assets](#directory-structure--assets)
* [Level File Format](#level-file-format)
* [Building & Running](#building--running)

## Features

* **Multi-Stage Campaign:** Progress through three standard temple levels (`level1.txt` – `level3.txt`), an optional bonus stage (`bonus.txt`), and a dedicated Boss Lair (`boss.txt`).
* **Physics & Puzzle Elements:** Pushable stones with edge-tipping physics that roll off ledges to crush snakes and damage the boss.
* **Hazards & Boss Fight:**
  * **Snakes:** Vertical patrolling enemies that block paths and damage the player on contact.
  * **Flamethrowers:** Directional traps cycling flame reach from 1 to 5 tiles.
  * **The Anaconda (Boss):** Multi-phase boss encounter featuring underground ambush points, ceiling climbs, horizontal fire breath, and falling ceiling boulders.
* **Explorer Outfitter (Customization Shop):** Bank gems collected across runs and purchase/equip 4 distinct outfits (*Classic Explorer*, *Crimson Ranger*, *Jungle Camo*, and *Golden Pharaoh*), complete with custom chest-reward poses.
* **Developer's Domain:** Password-protected level selector allowing instant jumping to any standard, bonus, or boss level.
* **Custom HUD & Audio:** Includes an animated loading screen path preview, a bottom **Utility Belt** HUD (gem pouch, segmented health bar, and key hooks), and dynamic background music switching.

## Controls

### In-Game

| Key | Action |
| :--- | :--- |
| `W` / `A` / `S` / `D` or `Arrow Keys` | Move one tile (discrete step per press with input buffering) / Push stones |
| `C` | Warp back to the last activated checkpoint |
| `P` or `Esc` | Pause / Resume game |
| `M` | Mute / Unmute background music |

### Menus & Outfitter

| Key / Input | Action |
| :--- | :--- |
| `Up` / `Down` or `Left` / `Right` | Navigate menu options or browse outfits |
| `Enter` / `Space` / `Left Click` | Confirm selection, buy outfit, or equip outfit |
| `Esc` / `Backspace` | Return to previous menu |
| `1` – `5` (Main Menu) | Quick-select menu items |

## Gameplay Mechanics

1. **Level Completion:** Collect enough **Gems** to meet the stage's `GEM_GOAL` and obtain the **Blue Key** (or defeat **The Anaconda** in the Boss Lair) to unlock and enter the **Exit Door**.
2. **Chests & Yellow Keys:** Pick up **Yellow Keys** to unlock treasure chests, which alternate between granting **+1 Extra Life** and **+5 Bonus Gems**.
3. **Checkpoints:** Touching a checkpoint pillar activates it (tinting it green). Pressing `C` at any time returns the explorer to that tile if stuck in a puzzle.
4. **Rock Physics:** Stones fall when unsupported and teeter/roll off corners if adjacent tiles are clear. Falling stones crush snakes on impact and deal 1 HP of damage to the Anaconda when dropped onto its base tile.

## Project Architecture

The codebase follows an object-oriented hierarchy centered around `Game_Manager` and the abstract `GameObject` base class:

```text
GameObject (Abstract Base)
├── Player              (Grid movement, smooth sprite interpolation, inventory, invulnerability frames)
├── UtilityBelt         (Bottom HUD strip: bouncing gem pouch, health bar wrapper, key hooks)
├── Checkpoint          (Respawn anchor tiles)
├── Flamethrower        (Directional timed fire-jet hazards)
├── Collectible
│   ├── Gem             (Currency and level goal items)
│   ├── YellowKey       (Unlocks treasure chests)
│   └── BlueKey         (Unlocks the level exit door)
├── Obstacle
│   ├── Stone           (Pushable boulders with gravity, edge-rolling, and crushing logic)
│   └── Chest           (Locked containers granting Lives or Gems)
└── Enemy (Abstract)
    ├── Snake           (Vertical patrolling hazard)
    └── Boss            (State-machine Anaconda boss: Underground -> Emerging -> Shooting -> Ceiling -> Retracting)
```

### Core Standalone Systems

* **`Game_Manager`:** Controls the main SFML render loop, state machine (`WELCOME_MENU`, `CUSTOMIZE`, `HOW_TO_PLAY`, `DEV_LOGIN`, `DEV_LEVEL_SELECT`, `LOADING_SCREEN`, `PLAYING`, `PAUSED`, `GAME_OVER`, `LEVEL_COMPLETE`), camera clamping, and collision resolution.
* **`Level`:** Parses level text files, maintains the 2D character grid, manages dynamic `GameObject` lifetimes, and evaluates win conditions.
* **`Customization`:** Manages the persistent gem wallet, outfit ownership, pricing, and texture fallbacks.
* **`UI`:** Static rendering helper providing consistent typography, drop shadows, parchment panels, buttons, and procedural Angkor Wat sunset backdrops.
* **`MusicPlayer` & `HealthBar`:** Handle looping audio tracks and multi-state health bar sprites.

## Directory Structure & Assets

Ensure the runtime working directory contains the following folders and assets:

```text
.
├── main.cpp
├── Game_Manager.hpp / .cpp
├── Level.hpp / .cpp
├── GameObject.hpp / .cpp
├── Player.hpp / .cpp
├── Enemy.hpp / .cpp
├── Snake.hpp / .cpp
├── Boss.hpp / .cpp
├── Obstacle.hpp / .cpp
├── Collectible.hpp / .cpp
├── Gem.hpp / .cpp
├── YellowKey.hpp / .cpp
├── BlueKey.hpp / .cpp
├── Checkpoint.hpp / .cpp
├── Flamethrower.hpp / .cpp
├── ExitDoor.hpp / .cpp
├── Customization.hpp / .cpp
├── HealthBar.hpp / .cpp
├── UtilityBelt.hpp / .cpp
├── MusicPlayer.hpp / .cpp
├── Position.hpp / .cpp
├── UI.hpp / .cpp
├── Levels/
│   ├── level1.txt
│   ├── level2.txt
│   ├── level3.txt
│   ├── bonus.txt          # (Optional)
│   └── boss.txt
├── Picture/               # Sprites, outfit variants, health_0..5.png, optional font.ttf / title_font.ttf
└── Music/                 # menu_theme.mp3, adventure_theme.mp3, mountain_theme.mp3
```

## Level File Format

Levels are plain-text files inside `Levels/` consisting of header metadata followed by a 2D ASCII tile map:

```text
GEM_GOAL=10
START=1 1
EXIT=42 47
WWWWWWWWWWWW
WVVVVGVVVVVW
...
```

### Tile Legend

| Character | Entity / Tile |
| :--- | :--- |
| `W` | Solid Temple Wall |
| `V` | Walkable Vine / Floor Tile |
| `D` | Exit Door (placed at `EXIT=x y`) |
| `G` | Gem |
| `Y` | Yellow Key |
| `B` / `K` | Blue Key |
| `C` | Treasure Chest (alternates between Gem and Life rewards) |
| `R` | Pushable / Falling Stone |
| `S` | Patrolling Snake |
| `P` | Checkpoint |
| `F` | Flamethrower (facing Right) |
| `L` | Flamethrower (facing Left) |
| `A` | Anaconda Boss Entry Point |
| `M` | Ceiling Boulder Spawn Point (Boss Level) |

## Building & Running

### Prerequisites

* **Windows** with **MinGW / g++** supporting **C++17** (or newer)
* **SFML 3.0+** installed at `C:/SFML` (`sfml-graphics`, `sfml-window`, `sfml-audio`, `sfml-system`) — *Note: Uses SFML 3 APIs such as `sf::degrees()`, `sf::Vector2u` video modes, and `std::optional<sf::Event>` polling.*

### Compilation & Execution (Windows)

```bash
g++ -std=c++17 -Wall main.cpp Game_Manager.cpp UI.cpp Customization.cpp MusicPlayer.cpp HealthBar.cpp Player.cpp Level.cpp Boss.cpp Enemy.cpp Snake.cpp GameObject.cpp Position.cpp Collectible.cpp Gem.cpp YellowKey.cpp BlueKey.cpp Checkpoint.cpp Obstacle.cpp Flamethrower.cpp ExitDoor.cpp UtilityBelt.cpp -o DiamondRush.exe -I C:/SFML/include -L C:/SFML/lib -lsfml-graphics -lsfml-window -lsfml-audio -lsfml-system
```

Run the executable from the project root directory (ensure the SFML `.dll` files from `C:/SFML/bin` are in your `PATH` or alongside `DiamondRush.exe`):

```bash
./DiamondRush.exe
```