# Space Invaders

A recreation of the classic **Space Invaders** arcade game built in **C++ using OpenGL**.

The game features multiple types of enemies, player movement and shooting, scoring, lives, defensive barriers, and a bonus UFO enemy.

![Space Invaders Gameplay](screenshots/gameplay.png)

## Features

* Player-controlled spaceship
* Multiple rows of animated enemies
* Enemy and player projectiles
* Score tracking
* Lives system
* Defensive barriers
* Bonus UFO enemy
* Collision detection
* Custom OpenGL rendering and shaders

## Technologies

* C++
* OpenGL
* GLFW
* GLAD
* GLM
* GLSL shaders
* Visual Studio

## How to Run

### Requirements

* Windows
* Visual Studio with C++ development tools installed
* OpenGL-compatible graphics hardware

### Running the Project

1. Clone the repository:

```bash
git clone https://github.com/jpark011235/SpaceInvaders.git
```

2. Open the project folder.

3. Open:

```text
OpenGLTemplate.sln
```

with Visual Studio.

4. Select the appropriate `x64` build configuration.

5. Build and run the project using:

```text
Ctrl + F5
```

or use the **Local Windows Debugger** button in Visual Studio.

## Project Structure

```text
SpaceInvaders/
├── OpenGLTemplate.cpp
├── glad.c
├── shader.vs
├── shader.fs
├── shader.gs
├── shader_s.h
├── shaderinit.h
├── include/
├── glm/
├── libs/
└── OpenGLTemplate.sln
```

## About

This project was created to practice C++ game development and graphics programming with OpenGL, including rendering, shaders, transformations, collision detection, and game-state management.
