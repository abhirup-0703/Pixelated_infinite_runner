# Pixelated Infinite Runner

A pixel-art style **infinite runner** built with **C++** and the **Qt Framework**. Inspired by the classic offline "Dino Run" game, this version reimagines the concept as an underwater/aerial hybrid runner — dodging obstacles above and below the surface, collecting power-ups, and chasing a persistent high score, all rendered with Qt's `QPainter` on a custom grid-based canvas.

## Features

- **Custom Grid-Based Rendering** — All game elements (player, obstacles, terrain, mountains) are drawn using `QPainter` on a configurable grid system, with an adjustable **Grid Unit** control for scaling the entire game world in real time.
- **Dual-Plane Obstacle System** — Obstacles spawn both **above** (planes) and **below** (kelp, coral/pillars, sharks) the player's path, requiring quick jump/duck reflexes to survive.
- **State-Machine Player Movement** — A dedicated player state machine (`Ground`, `Jumping`, `Diving`, `Falling`, `Rising`) drives smooth, physics-based motion with velocity and acceleration rather than instant position snapping.
- **Power-Up System** — Randomly spawning power-ups grant temporary **shields** (obstacle immunity), **slow-motion** (reduced game speed), or **instant bonus points**.
- **Dynamic Difficulty Scaling** — Game speed progressively increases as the player's score climbs, with tick-rate scaling logic that ramps up challenge over time.
- **Procedural Parallax Backgrounds** — Mountains are procedurally generated and scroll at a fraction of the obstacle speed, creating a layered parallax depth effect that continuously regenerates as the player advances.
- **Day/Night Cycle** — The game automatically toggles between day and night visual themes at scored intervals for added visual variety.
- **Screen Inversion Mechanic** — A periodic "inverted controls/visuals" challenge mode is triggered at score milestones, with an on-screen warning before it activates.
- **Persistent High Score** — High scores are saved to and loaded from a local file (`highscore.txt`), persisting across sessions.
- **Interactive UI Controls** — In-app buttons and keyboard shortcuts (Jump, Duck, Pause, Retry) alongside live score and high-score displays.
- **Collision Detection** — Rectangle-based collision detection between the player and all active obstacles/power-ups, with shield-aware hit handling.

## Controls

| Action | Key | Button |
|---|---|---|
| Jump | `↑` / `W` | Jump ⮝ |
| Duck / Dive | `↓` / `S` | Duck ⮟ |
| Retry | `R` | Retry |
| Pause | `P` | Pause |

## Technologies Used

| Category | Technology |
|---|---|
| Language | C++ (C++17) |
| GUI Framework | Qt 6 (Qt Widgets module) |
| Rendering | Qt `QPainter` (custom 2D grid rendering) |
| Build System | qmake (`.pro` project file) |
| Event/Timing | Qt `QTimer` (game loop & animation ticks) |
| Persistence | Qt `QFile` / `QTextStream` (high score storage) |
| Signals & Slots | Qt's signal-slot architecture for UI-game communication |

## System Requirements

- **Qt 6** (built and tested with Qt 6.9.1)
- A **C++17**-compatible compiler (e.g., MinGW, MSVC, GCC, or Clang)
- **Qt Creator** (recommended IDE, given the included `.pro` and `.pro.user` project files)
- Supported OS: **Windows**, **macOS**, or **Linux** (any platform supported by Qt 6)

## Project Structure

```
Pixelated_infinite_runner/
├── project_draft_7.pro     # qmake project configuration (Qt modules, sources, headers)
├── main.cpp                 # Application entry point
├── mainwindow.h/.cpp         # Main window: UI layout, buttons, labels, signal-slot wiring
├── mainwindow.ui             # Qt Designer UI definition
├── game.h                    # Game class declaration: state, obstacles, power-ups, mountains
└── game.cpp                  # Core game logic: physics, collisions, rendering, difficulty scaling
```
