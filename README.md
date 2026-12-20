# Block Eater 3D

A 3D maze game in C++ with OpenGL and GLUT, made for the Computer Graphics course at AAST.

Move through the maze, eat every yellow block (+1) and avoid the red ones (-1) before the 60-second timer runs out.

![Gameplay](screenshot_game.png)

## Features

- 3D maze with a perspective camera and lighting
- Player built from 6 shapes (body, eyes, pupils, hat) that turns to face where it's going
- Smooth cell-to-cell movement that remembers your next turn, like Pac-Man
- Grid-based collision detection against the walls
- Main menu with mouse-clickable Start and Exit buttons
- Live score and countdown timer (turns red in the last 10 seconds)
- Win and time-up screens, with replay
- Patterned diamond background

## Controls

| Key | Action |
|---|---|
| Arrow keys / W A S D | Move |
| Mouse | Click Start Game or Exit |
| ESC | Quit |

## How it works

- The maze is a 2D array: `0` empty, `1` wall, `2` yellow block, `3` red block. Each cell is drawn as a cube at x = column, z = row.
- `movePlayer()` slides the player toward the next cell, then eats any block there, turns if the next direction is free, and picks the next cell.
- `timer()` runs about 60 times a second for animation; `countdown()` runs once a second for the game clock.
- The menu, score and timer are drawn in a 2D overlay on top of the 3D scene.

## Build and run (Code::Blocks on Windows)

1. Create a new GLUT project (File > New > Project > GLUT project).
2. Replace the generated `main.cpp` with this one.
3. In Project > Build options > Linker settings, link `glut32`, `glu32`, `opengl32` in that order.
4. Build and run.

On Linux: `g++ main.cpp -o block_eater -lGL -lGLU -lglut && ./block_eater`

## Team

A team project of two, led by Abdelrahman Mashaly.
