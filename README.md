# COMP345 — Warzone Game

A terminal-based strategy game inspired by Risk: Global Domination, implemented in C++.

Developed as part of COMP 345 — Advanced Program Design with C++ at Concordia University, Fall 2026.

## Description

Warzone is a turn-based strategy game in which players control territories, deploy armies, execute orders, and conquer opposing territories.

The project was developed incrementally across three assignments, emphasizing object-oriented programming, software design patterns, dynamic memory management, and collaborative software development.

## Features

### Assignment 1 — Core Game Components

- Map loading and validation
- Territory and continent management
- Player implementation
- Orders and order lists
- Cards, hands, and decks
- Game engine and state management

### Assignment 2 — Game Mechanics

- Console and file-based command processing
- Game startup and player initialization
- Reinforcement, order issuing, and order execution phases
- Deploy, Advance, Bomb, Blockade, Airlift, and Negotiate orders
- Combat and territory conquest
- Game logging using the Observer design pattern

### Assignment 3 — Player Strategies and Tournament Mode

- Strategy design pattern with five player strategies
- Dynamic strategy switching during gameplay
- Interactive and autonomous player behaviors
- Automated tournaments across multiple maps
- Tournament command validation
- Winner detection and draw handling
- Tournament results and game logging

## Player Strategies

| Strategy | Description |
|---|---|
| Human | Interactively selects territories, orders, and cards. |
| Aggressive | Reinforces its strongest territories and prioritizes attacks. |
| Benevolent | Reinforces its weakest territories and focuses on defense. |
| Neutral | Remains passive until attacked, then becomes Aggressive. |
| Cheater | Automatically conquers adjacent enemy territories once per turn. |

## Design Patterns

| Pattern | Implementation |
|---|---|
| Strategy | Interchangeable player behaviors |
| State | Game engine states and transitions |
| Observer | Game event and tournament logging |
| Adapter | File-based command processing |

## Technologies

- C++20
- CMake
- Standard Template Library (STL)
- Git and GitHub
- AddressSanitizer and UndefinedBehaviorSanitizer

## Project Structure

| Module | Responsibility |
|---|---|
| `Map.h / Map.cpp` | Map loading, territories, continents, and validation |
| `Player.h / Player.cpp` | Player management and strategy delegation |
| `Orders.h / Orders.cpp` | Order validation and execution |
| `Cards.h / Cards.cpp` | Card, hand, and deck management |
| `GameEngine.h / GameEngine.cpp` | Game states, gameplay phases, and tournaments |
| `CommandProcessing.h / CommandProcessing.cpp` | Command processing and validation |
| `LoggingObserver.h / LoggingObserver.cpp` | Game event logging |
| `PlayerStrategies.h / PlayerStrategies.cpp` | Player strategy implementations |
| `maps/` | Playable maps and map validation test files |

## Build Instructions

### Requirements

- C++20-compatible compiler
- CMake 3.20 or later
- Git

### Clone and Build

```bash
git clone https://github.com/elkanybek/comp345-assignment1.git
cd comp345-assignment1

cmake -S . -B build
cmake --build build --config Debug
```

Each demonstration and test driver is compiled as an independent executable linked to the common Warzone implementation.

## Assignment 3 Demonstrations

| Driver | Description |
|---|---|
| `PlayerStrategiesDriver.cpp` | Demonstrates all five player strategies and dynamic strategy switching. |
| `A3TournamentDriver.cpp` | Demonstrates tournament command validation, automated gameplay, and result logging. |

### Windows (MinGW)

```powershell
.\build\PlayerStrategiesDriver.exe
.\build\A3TournamentDriver.exe
```

### Windows (Visual Studio)

```powershell
.\build\Debug\PlayerStrategiesDriver.exe
.\build\Debug\A3TournamentDriver.exe
```

### Linux / WSL

```bash
./build/PlayerStrategiesDriver
./build/A3TournamentDriver
```

Run all executables from the repository root to ensure that relative map and command file paths resolve correctly.

## Tournament Mode

Tournament mode supports automated games between computer-controlled players.

### Command Syntax

```text
tournament -M <maps> -P <strategies> -G <games> -D <maxturns>
```

| Parameter | Description | Range |
|---|---|---|
| `-M` | Map files | 1–5 |
| `-P` | Computer player strategies | 2–4 |
| `-G` | Games per map | 1–5 |
| `-D` | Maximum turns per game | 10–50 |

### Example

```text
tournament -M canada.map,part3_demo.map -P Aggressive,Benevolent,Neutral,Cheater -G 3 -D 20
```

Tournament results are displayed in the console and recorded in `gamelog.txt`.

## Testing and Validation

The project includes 19 demonstration and test drivers covering individual components, gameplay mechanics, player strategies, and tournament integration.

### Assignment 3 Regression Tests

| Driver | Purpose |
|---|---|
| `A3OrderExecutionTestDriver.cpp` | Order execution and integration |
| `A3StrategySwitchTestDriver.cpp` | Dynamic strategy switching |
| `A3RegressionDriver.cpp` | Strategy and gameplay regression testing |
| `StrategySmokeDriver.cpp` | Core strategy behavior |
| `HumanCardSmokeDriver.cpp` | Interactive card and order handling |

### Integration Test Results

| Test | Result |
|---|---|
| Executable targets compiled | 19/19 |
| Drivers successfully executed | 19/19 |
| A3 order execution checks | 17/17 |
| Strategy switching checks | 14/14 |
| A3 regression checks | 11/11 |
| Human card checks | 20/20 |
| A2 order execution checks | 30/30 |
| Valid map files accepted | 6/6 |
| Invalid map files correctly rejected | 7/7 |
| Maximum tournament configuration | 25/25 games completed |

No memory leaks or runtime sanitizer errors were detected during the executed integration test scenarios.

## Teammates

| Name | GitHub User |
|---|---|
| Elsana Kanybek | [elkanybek](https://github.com/elkanybek) |
| Joseph Lehman | [joeyl83](https://github.com/joeyl83) |
| Joshua Visario | [kasperjosh](https://github.com/kasperjosh) |
| Minou Jahani Moghaddam | [minoujm](https://github.com/minoujm) |
| Ya Yi Chen | [afkcya](https://github.com/afkcya) |

## Academic Information

- **University:** Concordia University
- **Course:** COMP 345 — Advanced Program Design with C++
- **Semester:** Fall 2026
- **Assignments:** 1, 2, and 3

This project was developed for educational purposes and is an independent implementation inspired by Risk and Warzone.