#ifndef GAMEENGINE_H
#define GAMEENGINE_H

#include <iostream>
#include <string>
#include <vector>
#include "LoggingObserver.h"

namespace Warzone {
    class GameEngine;
    class Player; // Added for A2
    class Map;
    class Order;
    class Deck;
    class CommandProcessor;
    class TournamentConfig;
    class PlayerStrategy;

    // Abstract class with all base methods for all Game States
    class GameState {
    public:
        GameState();
        GameState(const GameState& other);
        virtual ~GameState();
        GameState& operator=(const GameState& other);
        friend std::ostream& operator<<(std::ostream& out, const GameState& gameState);
        virtual GameState* clone() const = 0;
        virtual void processCommand(GameEngine* engine, const std::string& command) = 0;
    };

    // State subclass for the start state
    class StartState : public GameState {
    public:
        StartState();
        GameState* clone() const override;
        void processCommand(GameEngine* engine, const std::string& command) override;
    };

    // State subclass for the map loaded state
    class MapLoadedState : public GameState {
    public:
        MapLoadedState();
        GameState* clone() const override;
        void processCommand(GameEngine* engine, const std::string& command) override;
    };

    // State subclass for the map validated state
    class MapValidatedState: public GameState {
    public:
        MapValidatedState();
        GameState* clone() const override;
        void processCommand(GameEngine* engine, const std::string& command) override;
    };

    // State subclass for the players added state
    class PlayersAddedState : public GameState {
    public:
        PlayersAddedState();
        GameState* clone() const override;
        void processCommand(GameEngine* engine, const std::string& command) override;
    };

    // State subclass for the assign reinforcement state
    class AssignReinforcementState : public GameState {
    public:
        AssignReinforcementState();
        GameState* clone() const override;
        void processCommand(GameEngine* engine, const std::string& command) override;
    };

    // State subclass for the issue orders state
    class IssueOrdersState : public GameState {
    public:
        IssueOrdersState();
        GameState* clone() const override;
        void processCommand(GameEngine* engine, const std::string& command) override;
    };

    // State subclass for the execute orders state
    class ExecuteOrdersState : public GameState {
    public:
        ExecuteOrdersState();
        GameState* clone() const override;
        void processCommand(GameEngine* engine, const std::string& command) override;
    };

    // State subclass for the win state
    class WinState : public GameState {
    public:
        WinState();
        GameState* clone() const override;
        void processCommand(GameEngine* engine, const std::string& command) override;
    };

    // Class for the game engine that handles commands to trigger changes of the current state
    class GameEngine : public Subject, public ILoggable {
    private:
        GameState *currentState;
        bool isRunning;
        std::string getStateName() const; // For command validation and logging

        Map *engineCurrentMap = nullptr;
        std::vector<Player*> engineAllPlayers;
        Deck *engineDeck = nullptr;
        // A2 Josh
        Player* neutralPlayer = nullptr;

        // Tournament mode
        bool tournamentRunning = false; // true while a tournament is in progress
        std::string logMessage; // when not empty, the next notify() logs this text
        std::string lastTournamentReport; // report of the last tournament that was played

        Player* runTurns(int maxTurns, int& turnsPlayed); // plays turns until a winner or maxTurns (0 = no limit)
        void resetGameData(); // deletes the map, players, deck and neutral player
        PlayerStrategy* createStrategy(const std::string& strategyName) const; // strategy from its tournament name
        std::string playTournamentGame(const std::string& mapFile,
                                       const std::vector<std::string>& strategyNames, int maxTurns);
        std::string buildTournamentReport(const TournamentConfig& config,
                                          const std::vector<std::vector<std::string>>& results) const;

    public:
        GameEngine();
        ~GameEngine();
        GameEngine(const GameEngine& other);
        GameEngine& operator=(const GameEngine& other);
        friend std::ostream& operator<<(std::ostream& out, const GameEngine& gameEngine);

        void changeState(GameState* state);
        void processCommand(const std::string &command);
        void setIsRunning(bool isRunning);
        bool getIsRunning() const;
        void run();
        void run(CommandProcessor& processor); // same loop, commands read from the given processor (console or file)
        void refreshOwnership();
        void removeEliminatedPlayers();
        void mainGameLoop();
        void reinforcementPhase();
        void issueOrdersPhase();
        void executeOrdersPhase();
        Player* checkWinner();
        std::string stringToLog() override;
        void startGame(); // distributes the territories, sets the order of play, gives 50 armies and 2 cards

        // Josh's part A2
        void executeOrder(Order* order); // Method that executes the order
        Player* getNeutralPlayer() const; // Non-owning pointer for tests/integration

        void setMap(Map *newMap);
        Map* getMap();
        bool addPlayer(Player *newPlayer);
        std::vector<Player*> &getAllPlayers();
        void setDeck(Deck *newDeck);
        Deck* getDeck();

        // Tournament mode, plays the number of specified games on each map between the chosen strategies
        // and logs the report. Returns false if it cannot start.
        bool playTournament(const TournamentConfig& config);
        std::string getLastTournamentReport() const;
    };
}

#endif
