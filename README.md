# Warzone

A turn-based strategy game written in C++, built by a team of five for COMP 345 (Advanced Program Design with C++) at Concordia University.

## Features

- **Main game loop** split into reinforcement, order issuing and order execution phases
- **Player decision making** that determines which orders are issued
- **Strategy design pattern** for player behaviour
- **Tournament mode** that plays multiple games on multiple maps without user input, declares a draw after a set number of turns and logs a results matrix
- **Object-oriented design** with pointer-based relationships between game objects

## How a turn works

1. **Reinforcement:** players receive new armies.
2. **Issue orders:** each player decides on and queues their orders.
3. **Execute orders:** the queued orders are carried out.

## Getting started

Requirements: a C++ compiler such as g++, Clang or MSVC.

```bash
git clone https://github.com/joeyl83/warzone-game
g++ -std=c++17 A3TournamentDriver.cpp GameEngine.cpp CommandProcessing.cpp Map.cpp Player.cpp PlayerStrategies.cpp Orders.cpp Cards.cpp LoggingObserver.cpp -o A3TournamentDriver
./A3TournamentDriver
```

## Project structure

| File | Purpose |
| --- | --- |
| `GameEngine.h` / `GameEngine.cpp` | Game flow and tournament mode |
| `Player.cpp` | Player behaviour and order issuing |
| `GameEngineDriver.cpp` | Driver for the game engine |

## Authors

Built by a team of five students.
