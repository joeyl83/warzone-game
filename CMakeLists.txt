
cmake_minimum_required(VERSION 3.20)
project(WarzoneGame LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Shared implementation for all drivers.
add_library(WarzoneCore STATIC
    Map.cpp
    Player.cpp
    PlayerStrategies.cpp
    Orders.cpp
    Cards.cpp
    GameEngine.cpp
    CommandProcessing.cpp
    LoggingObserver.cpp
)

# Each driver must have its own executable.
set(DRIVERS
    MapDriver
    PlayerDriver
    OrdersDriver
    CardsDriver
    GameEngineDriver
    CommandProcessingDriver
    GameEngineA2Driver
    MainGameLoopDriver
    OrdersA2Driver
    CardsA2TestDriver
    NeutralTestDriver
    LoggingObserverDriver
    StrategySmokeDriver
    HumanCardSmokeDriver
    A3OrderExecutionTestDriver
    A3StrategySwitchTestDriver
    A3RegressionDriver
    A3TournamentDriver
    PlayerStrategiesDriver
)

foreach(DRIVER IN LISTS DRIVERS)
    add_executable(${DRIVER} ${DRIVER}.cpp)
    target_link_libraries(${DRIVER} PRIVATE WarzoneCore)
endforeach()
