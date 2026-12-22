#include "GameEngine.h"
#include <algorithm>
#include <random>
#include "Player.h"
#include "Orders.h"
#include "Map.h"
#include "Cards.h"
#include "CommandProcessing.h"
#include "PlayerStrategies.h"

#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <set>
#include <sstream>
#include <memory>
#include <unordered_map>

using std::cout;
using std::endl;
using std::string;
using std::getline;
using std::cin;
using std::ostream;
using std::max;
using std::swap;
using std::set;
using std::ostringstream;
using std::streambuf;
using std::left;
using std::setw;
using std::to_string;


namespace Warzone {
    // GameState

    GameState::~GameState() = default;

    // There are no data members of gamestate to copy for the copy constructor
    GameState::GameState(const GameState &other) = default;

    // Default constructor
    GameState::GameState() = default;

    GameState& GameState::operator=(const GameState &other) {
        if (this != &other) {
            // No data members to copy
        }

        return *this;
    }

    ostream& operator<<(ostream &out, const GameState&) {
        out << "Game State"; // GameState does not yet have any unique data members that could go here
        return out;
    }

    StartState::StartState() : GameState() {

    }

    // Processes the command for start state
    void StartState::processCommand(GameEngine *engine, const string &command) {
        string checkCommand = "loadmap";
        string fileName;
        bool isLoadMap = false;
        if (command.find(checkCommand) == 0 && command.length() > 8) {
            fileName = command.substr(checkCommand.length() + 1); // substrings from length of loadmap + the space between
            isLoadMap = true;
        }

        if (isLoadMap == 1) {
            cout << "Loading map..." << endl;
            Map *mapPtr = new Map();
            engine->setMap(mapPtr);
            mapPtr->mapLoader(fileName);
            // map has some... imo unwanted behaviour, havent discussed with team yet but right now if the next file fails to open it still keeps the old one instead of failing the new one, id rather it fail cleanly. For now tell user which map is loaded rn, and if it fails you get sent back to start state when you validate
            cout << "Currently loaded map file is: " << mapPtr->mapCurrentFile << endl;
            cout << "You may loadmap filename.map or validatemap" << endl;
            engine->changeState(new MapLoadedState());

        }
        else {
            cout << "Invalid command" << endl;
            cout << "Please loadmap" << endl;
        }
    }

    MapLoadedState::MapLoadedState() : GameState() {

    }

    // Processes the command for map loaded state
    void MapLoadedState::processCommand(GameEngine *engine, const string &command) {
        string checkCommand = "loadmap";
        string fileName;
        bool isLoadMap = false;
        if (command.find(checkCommand) == 0 && command.length() > 8) {
            fileName = command.substr(checkCommand.length() + 1); // substrings from length of loadmap + the space between
            isLoadMap = true;
        }

        if (isLoadMap == 1) {
            cout << "Loading a different map..." << endl;
            Map *mapPtr = new Map();
            bool loaded = mapPtr->mapLoader(fileName);
            if (!loaded) {
                cout << "Error: could not load map: " << fileName << endl;
                delete mapPtr;
                return;
            }
            engine->setMap(mapPtr);
            engine->changeState(new MapLoadedState());
            cout << "Currently loaded map file is: " << mapPtr->mapCurrentFile << endl;
            cout << "You may loadmap filename.map or validatemap" << endl;
        }
        else if (command == "validatemap") {
            cout << "Validating map..." << endl;
            Map *mapPtr;
            mapPtr = engine -> getMap();
            bool checkValidMap = mapPtr -> validate();
            if (checkValidMap == 1) {
                cout << "You may addplayer playerName" << endl;
                engine->changeState(new MapValidatedState());
            } else {
                cout << "Map isn't valid, please loadmap filename.map" << endl;
                engine->changeState(new StartState());
            }
        }
        else {
            cout << "Invalid command" << endl;
            cout << "Please loadmap or validatemap" << endl;
        }
    }

    MapValidatedState::MapValidatedState() : GameState() {

    }

    // Processes the command for map validated state
    void MapValidatedState::processCommand(GameEngine *engine, const string &command) {
        string checkCommand = "addplayer";
        string playerName;
        bool isAddPlayer = false;
        if (command.find(checkCommand) == 0 && command.length() > 10) {
            playerName = command.substr(checkCommand.length() + 1); // substrings from length of addplayer + the space between
            isAddPlayer = true;
        }
        if (isAddPlayer == 1) {
            cout << "Adding players..." << endl;
            Player *player = new Player(playerName);
            player->setStrategy(new HumanPlayerStrategy());

            if (!engine->addPlayer(player)) {
                delete player;
            }
            int playerCount = static_cast<int>(engine->getAllPlayers().size());
            cout << "Current players count: " << playerCount << endl;
            cout << "Please addplayer playerName" << endl;
            engine->changeState(new PlayersAddedState());
        }
        else {
            cout << "Invalid command" << endl;
            cout << "Please addplayer playerName" << endl;
        }
    }

    PlayersAddedState::PlayersAddedState() : GameState() {

    }

    // Processes the command for players added state
    void PlayersAddedState::processCommand(GameEngine *engine, const string &command) {
        string checkCommand = "addplayer";
        string playerName;
        bool isAddPlayer = false;
        if (command.find(checkCommand) == 0 && command.length() > 10) {
            playerName = command.substr(checkCommand.length() + 1); // substrings from length of addplayer + the space between
            isAddPlayer = true;
        }
        int playerCount = static_cast<int>(engine->getAllPlayers().size());
        // players count check, risk usually has 2 to 6 players, less than 2 is auto win
        if (isAddPlayer == 1) {
            cout << "Adding players..." << endl;
            if (playerCount >= 6) {
                cout << "Current players count: " << playerCount << endl;
                cout << "Maximum amount of players reached, please gamestart" << endl;
            } else {
                Player *player = new Player(playerName);
                player->setStrategy(new HumanPlayerStrategy());

                if (!engine->addPlayer(player)) {
                    delete player;
                    playerCount--;
                }
                playerCount++;
                cout << "Current players count: " << playerCount << endl;
                cout << "You may addplayer playerName or gamestart" << endl;
            }
            engine->changeState(new PlayersAddedState());
        }
        else if (command == "gamestart") {
            if (playerCount < 2) {
                cout << "Not enough players to play, please addplayer playerName" << endl;
                engine->changeState(new PlayersAddedState());
            } else {
                cout << "Assigning countries, reinforcements and cards..." << endl;
                cout << "Displaying players in playing order and their cards" << endl;

                engine->startGame(); // distributes the territories, sets the order of play, gives the armies and the cards

                cout << "Entering play phase" << endl;
                engine->changeState(new AssignReinforcementState());
            }
        }
        else {
            cout << "Invalid command" << endl;
        }
    }

    AssignReinforcementState::AssignReinforcementState() : GameState() {

    }

    // Processes the command for assign reinforcement state
    void AssignReinforcementState::processCommand(GameEngine *engine, const string &command) {
        if (command == "issueorder") {
            cout << "Issuing order..." << endl;
            engine->changeState(new IssueOrdersState());
        }
        else{
            cout << "Invalid command" << endl;
        }
    }

    IssueOrdersState::IssueOrdersState() : GameState() {

    }

    // Processes the command for issue orders state
    void IssueOrdersState::processCommand(GameEngine *engine, const string &command) {
        if (command == "issueorder") {
            cout << "Issuing orders..." << endl;
            engine->changeState(new IssueOrdersState());
        }
        else if (command == "endissueorders") {
            cout << "Ending issue orders..." << endl;
            engine->changeState(new ExecuteOrdersState());
        }
        else {
            cout << "Invalid command" << endl;
        }
    }

    ExecuteOrdersState::ExecuteOrdersState() : GameState() {

    }

    // Processes the command for execute orders state
    void ExecuteOrdersState::processCommand(GameEngine *engine, const string &command) {
        if (command == "execorder") {
            cout << "Executing orders..." << endl;
            engine->changeState(new ExecuteOrdersState());
        }
        else if (command == "endexecorders") {
            cout << "Ending execute orders..." << endl;
            engine->changeState(new AssignReinforcementState());
        }
        else if (command == "win") {
            cout << "You won..." << endl;
            engine->changeState(new WinState());
        }
        else {
            cout << "Invalid command" << endl;
        }
    }

    WinState::WinState() : GameState() {

    }

    // Processes the command for win state
    void WinState::processCommand(GameEngine *engine, const string &command) {
        if (command == "replay" || command == "play") {
            cout << "Playing again..." << endl;
            engine->changeState(new StartState());
        }
        else if (command == "quit" || command == "end") {
            cout << "Ending the game..." << endl;
            engine->setIsRunning(false);
        }
        else {
            cout << "Invalid command" << endl;
        }
    }

    GameState* StartState::clone() const {
        return new StartState(*this);
    }

    GameState* MapLoadedState::clone() const {
        return new MapLoadedState(*this);
    }

    GameState* MapValidatedState::clone() const {
        return new MapValidatedState(*this);
    }

    GameState* PlayersAddedState::clone() const {
        return new PlayersAddedState(*this);
    }

    GameState* AssignReinforcementState::clone() const {
        return new AssignReinforcementState(*this);
    }

    GameState* IssueOrdersState::clone() const {
        return new IssueOrdersState(*this);
    }

    GameState* ExecuteOrdersState::clone() const {
        return new ExecuteOrdersState(*this);
    }

    GameState* WinState::clone() const {
        return new WinState(*this);
    }

    // GameEngine

    // Initializes the Game Engine instance, not running until the run() function is called, default first state is
    // start state
    GameEngine::GameEngine() {
        isRunning = false;
        currentState = new StartState();
    }

    // Copy constructor
    
    GameEngine::GameEngine(const GameEngine &other)
        : GameEngine() {

        GameState* stateCopy = other.currentState
            ? other.currentState->clone()
            : nullptr;

        delete currentState;
        currentState = stateCopy;
        isRunning = other.isRunning;

        engineCurrentMap = other.engineCurrentMap
            ? new Map(*other.engineCurrentMap)
            : nullptr;

        engineDeck = other.engineDeck
            ? new Deck(*other.engineDeck)
            : nullptr;

        // Map original pointers to their copied objects.
        std::unordered_map<const Player*, Player*> players;
        std::unordered_map<const Territory*, Territory*> territories;

        for (Player* original : other.engineAllPlayers) {
            auto copy = std::make_unique<Player>(*original);

            engineAllPlayers.push_back(copy.get());

            Player* added = copy.release();
            players.emplace(original, added);
        }

        if (other.neutralPlayer != nullptr) {
            neutralPlayer = new Player(*other.neutralPlayer);

            players.emplace(
                other.neutralPlayer, neutralPlayer);
        }

        if (engineCurrentMap != nullptr) {
            for (int i = 0;
                i < engineCurrentMap->mapAllTerritoriesCount;
                ++i) {

                territories.emplace(
                    &other.engineCurrentMap->mapAllTerritories[i],
                    &engineCurrentMap->mapAllTerritories[i]);
            }
        }

        // Redirect Player pointers.
        auto remapPlayer = [&](Player* original) -> Player* {
            auto it = players.find(original);

            return it == players.end()
                ? nullptr : it->second;
        };

        // Redirect Territory pointers.
        auto remapTerritory =
            [&](Territory* original) -> Territory* {

            auto it = territories.find(original);

            return it == territories.end()
                ? nullptr : it->second;
        };

        auto remapList = [&](std::vector<Territory*>& list) {
            for (Territory*& territory : list) {
                territory = remapTerritory(territory);
            }
        };

        // Reconnect territory ownership.
        for (const auto& entry : territories) {
            Territory* t = entry.second;

            t->territoryPlayer =
                remapPlayer(t->territoryPlayer);
        }

        // Reconnect each copied player's non-owning references.
        for (const auto& entry : players) {
            Player* p = entry.second;

            p->setDeck(
                p->getDeck() == other.engineDeck
                    ? engineDeck : nullptr);

            remapList(p->territories);

            auto& owned = p->territories;

            owned.erase(
                std::remove(
                    owned.begin(), owned.end(), nullptr),
                owned.end());

            // Reconnect diplomatic relationships.
            for (Player*& negotiated : p->negotiatedPlayers) {
                negotiated = remapPlayer(negotiated);
            }

            auto& negotiations = p->negotiatedPlayers;

            negotiations.erase(
                std::remove(
                    negotiations.begin(),
                    negotiations.end(),
                    nullptr),
                negotiations.end());

            // Reconnect pending orders.
            OrdersList* orders = p->getOrdersList();

            if (orders != nullptr) {
                for (int i = 0; i < orders->size(); ++i) {
                    Order* o = orders->getOrder(i);

                    o->issuer = remapPlayer(o->issuer);

                    o->sourceTerritory =
                        remapTerritory(o->sourceTerritory);

                    o->targetTerritory =
                        remapTerritory(o->targetTerritory);

                    o->targetPlayer =
                        remapPlayer(o->targetPlayer);

                    o->neutralPlayer =
                        remapPlayer(o->neutralPlayer);
                }
            }

            // Reconnect Aggressive turn-planning references.
            if (auto* aggressive =
                dynamic_cast<AggressivePlayerStrategy*>(
                    p->getStrategy())) {

                aggressive->deployBase =
                    remapTerritory(aggressive->deployBase);

                remapList(aggressive->usedSources);
            }

            // Reconnect Benevolent turn-planning references.
            if (auto* benevolent =
                dynamic_cast<BenevolentPlayerStrategy*>(
                    p->getStrategy())) {

                benevolent->weakestTerritory =
                    remapTerritory(benevolent->weakestTerritory);

                remapList(benevolent->plannedAdvanceSources);
                remapList(benevolent->plannedAdvanceTargets);
                remapList(benevolent->plannedDeployTargets);
            }
        }

        lastTournamentReport = other.lastTournamentReport;
    }


    // Destructor
    GameEngine::~GameEngine() {
        delete currentState;
        currentState = nullptr;


        // A2 Josh
        delete neutralPlayer;
        neutralPlayer = nullptr;
        delete engineCurrentMap;
        engineCurrentMap = nullptr;
        for(Player* p : engineAllPlayers) {
            delete p; // free player pointers
        }
        engineAllPlayers.clear(); // empty the vector
        delete engineDeck;
        engineDeck = nullptr;
    }

    // Assignment operator
    GameEngine& GameEngine::operator=(const GameEngine &other) {

        if (this != &other) {
            GameEngine copied(other);

            swap(currentState, copied.currentState);
            swap(isRunning, copied.isRunning);
            swap(engineCurrentMap, copied.engineCurrentMap);
            swap(engineAllPlayers, copied.engineAllPlayers);
            swap(engineDeck, copied.engineDeck);
            swap(neutralPlayer, copied.neutralPlayer);

            swap(lastTournamentReport,
                copied.lastTournamentReport);

            swap(tournamentRunning,
                copied.tournamentRunning);

            swap(logMessage, copied.logMessage);
        }

        return *this;
    }

    // Stream insertion operator
    ostream& operator<<(ostream &out, const GameEngine& gameEngine) {
        out << "GameEngine [running: " << (gameEngine.isRunning ? "yes" : "no") << "]";
        return out;
    }

    // Changes the current state to the given state, clearing the memory address of the previous state
    void GameEngine::changeState(GameState* state) {
        if (state == nullptr || state == currentState) return;
        delete currentState;
        currentState = state;
        if (!tournamentRunning) {
            notify(this);
        }
    }

    // Processes a command
    void GameEngine::processCommand(const string &command) {
        currentState->processCommand(this, command);
    }

    void GameEngine::setIsRunning(bool value) {
        this->isRunning = value;
    }

    bool GameEngine::getIsRunning() const {
        return isRunning;
    }

    // Begins running the engine loop, waiting for commands to process in a loop
    void GameEngine::run() {
        CommandProcessor processor;
        run(processor);
    }

    // Command loop reading from the given processor (the console CommandProcessor or a FileCommandProcessorAdapter).
    // A valid tournament command plays the whole tournament from the start state, see playTournament().
    void GameEngine::run(CommandProcessor& processor) {
        LogObserver logger;

        // Record saved commands, command effects, and game state changes.
        processor.attach(&logger);
        attach(&logger);

        isRunning = true;
        while (isRunning) {
            cout << "Please enter a command: ";
            Command* command = processor.getCommand();
            if (command == nullptr) { // End of input
                isRunning = false;
                break;
            }

            command->attach(&logger);

            if (!processor.validate(command, getStateName())) {
                cout << command->getEffect() << endl;
                continue;
            }

            if (command->getName() == "tournament") {
                const TournamentConfig* config = processor.getTournamentConfig();
                if (config != nullptr && playTournament(*config)) {
                    command->saveEffect("Tournament played; results written to the log; game state: " + getStateName());
                } else {
                    command->saveEffect("Error: the tournament could not be played.");
                    cout << command->getEffect() << endl;
                }
                continue;
            }

            processCommand(command->getCommandText());
            command->saveEffect("Command processed; game state: " + getStateName());
        }

        // logger is a local object; remove it before it is destroyed.
        detach(&logger);
        processor.detach(&logger);
    }

    // Refreshes each player's territory list from the owner stored on the map's territories
    void GameEngine::refreshOwnership() {
        for (Player *player : engineAllPlayers) {
            player->clearTerritories();
        }

        if (engineCurrentMap == nullptr) {
            return;
        }

        for (int i = 0; i < engineCurrentMap->mapAllTerritoriesCount; i++) {
            Territory *territory = engineCurrentMap->mapAllTerritories + i;
            for (Player *player : engineAllPlayers) {
                if (territory->territoryPlayer == player) {
                    player->addTerritory(territory);
                }
            }
        }
    }

    // Removes (and deletes) every player that does not control at least one territory
    void GameEngine::removeEliminatedPlayers() {
        refreshOwnership();

        for (int i = 0; i < engineAllPlayers.size();) {
            if (engineAllPlayers[i]->getTerritories().empty()) {
                cout << engineAllPlayers[i]->getName() << " controls no territory and is removed from the game." << endl;
                delete engineAllPlayers[i];
                engineAllPlayers.erase(engineAllPlayers.begin() + i);
            }
            else {
                i++;
            }
        }
    }

    // Returns the player that owns every territory of the map (or the last player standing), nullptr if none yet
    Player* GameEngine::checkWinner() {
        refreshOwnership();

        if (engineCurrentMap == nullptr || engineAllPlayers.empty()) {
            return nullptr;
        }

        if (engineAllPlayers.size() == 1) {
            return engineAllPlayers[0];
        }

        for (Player *player : engineAllPlayers) {
            if (player->getTerritories().size() == engineCurrentMap->mapAllTerritoriesCount) {
                return player;
            }
        }
        return nullptr;
    }

    // Main game loop: reinforcement, issue orders and execute orders phases, in the order of play, until a single
    // player owns all the territories of the map
    void GameEngine::mainGameLoop() {
        if (engineCurrentMap == nullptr || engineAllPlayers.size() < 2) {
            cout << "Cannot start the main game loop: a map and at least 2 players are needed." << endl;
            return;
        }

        refreshOwnership();

        // Players that own nothing from the start are removed right away
        removeEliminatedPlayers();

        if (engineAllPlayers.empty()) {
            cout << "All players eliminated. No winner.\n";
            return;
        }

        int turn = 0;
        Player *winner = runTurns(0, turn);

        if (winner == nullptr) {
            return;
        }

        changeState(new WinState());
        cout << endl << winner->getName() << " owns all the territories and wins the game!" << endl;
    }

    // Plays turns (reinforcement, issue orders, execute orders) until a player owns all the territories, or until
    // maxTurns turns were played (0 means no limit). Returns the player who won, nullptr if there is no winner (draw)
    Player* GameEngine::runTurns(int maxTurns, int& turnsPlayed) {
        turnsPlayed = 0;

        removeEliminatedPlayers();
        if (engineAllPlayers.empty()) {
            return nullptr;
        }

        Player *winner = checkWinner();

        while (winner == nullptr && (maxTurns <= 0 || turnsPlayed < maxTurns)) {
            turnsPlayed++;
            cout << endl << "========== TURN " << turnsPlayed << " ==========" << endl;

            changeState(new AssignReinforcementState());
            reinforcementPhase();

            changeState(new IssueOrdersState());
            issueOrdersPhase();

            changeState(new ExecuteOrdersState());
            executeOrdersPhase();

            removeEliminatedPlayers();
            winner = checkWinner();
        }

        return winner;
    }

    // Gives every player (territories owned / 3, rounded down) armies plus the control bonus of each continent
    // they fully own, with a minimum of 3 armies. The armies are added to the player's reinforcement pool.
    void GameEngine::reinforcementPhase() {
        cout << endl << "--- Reinforcement phase ---" << endl;

        if (engineCurrentMap == nullptr) {
            return;
        }

        refreshOwnership();

        for (Player *player : engineAllPlayers) {
            int givenArmyAmount = static_cast<int>(player->getTerritories().size() / 3);

            for (int i = 0; i < engineCurrentMap->mapAllContinentsCount; i++) {
                Continent continent = engineCurrentMap->mapAllContinents[i];
                bool ownsAllInContinent = continent.continentTerritoriesCount > 0;

                for (int j = 0; j < continent.continentTerritoriesCount; j++) {
                    if (continent.continentTerritoriesArray[j]->territoryPlayer != player) {
                        ownsAllInContinent = false;
                        break;
                    }
                }

                if (ownsAllInContinent) {
                    givenArmyAmount += continent.continentControlBonus;
                    cout << player->getName() << " controls " << continent.continentName
                         << " (+" << continent.continentControlBonus << ")" << endl;
                }
            }

            givenArmyAmount = max(givenArmyAmount, 3);
            player->addReinforcements(givenArmyAmount);

            cout << player->getName() << " owns " << player->getTerritories().size() << " territories, receives "
                 << givenArmyAmount << " armies (pool = " << player->getReinforcementPool() << ")" << endl;
        }
    }

    // Asks every player, in round-robin fashion, for one order at a time until all of them are done issuing
    void GameEngine::issueOrdersPhase() {
        cout << endl << "--- Issue orders phase ---" << endl;

        for (Player *player : engineAllPlayers) {
            player->resetIssuingState();
            player->setDeck(engineDeck);
        }

        vector<bool> isDone(engineAllPlayers.size(), false);
        vector<int> ordersIssued(engineAllPlayers.size(), 0);
        const int maxOrdersPerTurn = 5000;
        int remainingPlayers = engineAllPlayers.size();

        while (remainingPlayers > 0) {
            for (int i = 0; i < engineAllPlayers.size(); i++) {
                if (isDone[i]) {
                    continue;
                }

                int ordersBefore = engineAllPlayers[i]->getOrdersList()->size();

                if (ordersIssued[i] < maxOrdersPerTurn && engineAllPlayers[i]->issueOrder()) {
                    ordersIssued[i]++;
                    OrdersList *ordersList = engineAllPlayers[i]->getOrdersList();
                    for (int j = ordersBefore; j < ordersList->size(); j++) {
                        cout << engineAllPlayers[i]->getName() << " issues -> " << *ordersList->getOrder(j) << endl;
                    }
                }
                else {
                    isDone[i] = true;
                    remainingPlayers--;
                    cout << engineAllPlayers[i]->getName() << " is done issuing orders." << endl;
                }
            }
        }
    }

    // Returns the first order of the player that has not been executed yet and whose kind (deploy or not)
    // matches wantDeploy. Returns nullptr when there is none.
    Order* findNextOrder(Player *player, bool wantDeploy, const set<Order*> &executed) {
        OrdersList *orders = player->getOrdersList();
        for (int i = 0; i < orders->size(); i++) {
            Order *order = orders->getOrder(i);
            bool isDeploy = dynamic_cast<Deploy*>(order) != nullptr;
            if (executed.count(order) == 0 && isDeploy == wantDeploy) {
                return order;
            }
        }
        return nullptr;
    }

    // Executes the orders in round-robin fashion: all deploy orders first, then every other order. At the end of
    // the turn, a player that conquered a territory draws one card and all the order lists are emptied.
    void GameEngine::executeOrdersPhase() {
        cout << endl << "--- Execute orders phase ---" << endl;

        set<Order*> executed;

        for (int pass = 0; pass < 2; pass++) {
            bool deployPass = (pass == 0);
            bool executedSomething = true;

            while (executedSomething) {
                executedSomething = false;

                for (Player *player : engineAllPlayers) {
                    Order *order = findNextOrder(player, deployPass, executed);
                    if (order == nullptr) {
                        continue;
                    }

                    executed.insert(order);
                    executeOrder(order);
                    cout << player->getName() << " executed -> " << *order << endl;
                    executedSomething = true;
                }
            }
        }

        for (Player *player : engineAllPlayers) {
            if (player->hasConqueredThisTurn() && engineDeck != nullptr) {
                cout << player->getName() << " conquered a territory this turn and draws a card." << endl;
                engineDeck->draw(player->getHand());
            }
            player->resetTurnFlags();

            OrdersList *ordersList = player->getOrdersList();
            while (ordersList->size() > 0) {
                ordersList->remove(0);
            }
        }
    }

    // New Methods for A2 Josh
    // Executing one order
    // Create Neutral only when a Blockade requires it
    void GameEngine::executeOrder(Order* order){

        if (order == nullptr){
            return;
        }

        // Creating Neutral Player if it doesn't exsits yet
        if (dynamic_cast<Blockade*>(order) != nullptr && neutralPlayer == nullptr) {

            neutralPlayer = new Player("Neutral");
        }

        // Giving the order access to Neutral
        order -> setNeutralPlayer (neutralPlayer);

        // Executing the actual order
        order -> execute();
    }

    Player* GameEngine::getNeutralPlayer() const {
        return neutralPlayer;
    }

    void GameEngine::setMap(Map *newMap) {
        if (engineCurrentMap != newMap) {
            delete engineCurrentMap; // free old map before replacing
            engineCurrentMap = newMap;
        }
    }

    Map* GameEngine::getMap() {
        return engineCurrentMap;
    }

    bool GameEngine::addPlayer(Player *newPlayer) {
        // not null && not repeat name
        if (newPlayer == nullptr) return false;
        for (Player *p : engineAllPlayers) {
            if (p->getName() == newPlayer->getName()) {
                cout << "Duplicate player not added" << endl;
                return false;
            }
        }
        engineAllPlayers.push_back(newPlayer);
        return true;
    }

    vector<Player*>& GameEngine::getAllPlayers() {
        return engineAllPlayers;
    }

    void GameEngine::setDeck(Deck *newDeck) {
        if (engineDeck != newDeck) {
            delete engineDeck;
            engineDeck = newDeck;
        }
    }

    Deck* GameEngine::getDeck() {
        return engineDeck;
    }


    // A3: Tournament Mode

    // Distributes the territories, determines randomly the order of play, gives 50 initial armies to each player
    // (the map already put one army on each territory) and lets each player draw 2 cards from a new deck.
    void GameEngine::startGame() {
        if (engineCurrentMap == nullptr) {
            return;
        }

        // fairly distribute all the territories to the players
        engineCurrentMap->distributeMap(engineAllPlayers);

        // determine randomly the order of play of the players in the game
        for (int i = engineAllPlayers.size(); i > 1; i--) {
            swap(engineAllPlayers[i - 1], engineAllPlayers[(rand()) % i]);
        }

        // give 50 initial armies to the players
        // map automatically adds 1 troop in each territory so actual reinforcement should be 50 - #OfTerritories
        // let each player draw 2 initial cards from the deck
        setDeck(new Deck(30));
        for (Player *player : engineAllPlayers) {
            int territoryCount = static_cast<int>(player->getTerritories().size());
            player->setDeck(engineDeck);
            player->addReinforcements(50 - territoryCount);
            engineDeck->draw(player->getHand());
            engineDeck->draw(player->getHand());
        }
    }

    // Deletes the map, the players, the deck and the neutral player, and goes back to the start state
    void GameEngine::resetGameData() {
        for (Player *player : engineAllPlayers) {
            delete player;
        }
        engineAllPlayers.clear();

        delete engineCurrentMap;
        engineCurrentMap = nullptr;

        delete engineDeck;
        engineDeck = nullptr;

        delete neutralPlayer;
        neutralPlayer = nullptr;

        changeState(new StartState());
    }

    // Creates the strategy that has the given tournament name (nullptr if the name is unknown)
    PlayerStrategy* GameEngine::createStrategy(const string& strategyName) const {
        if (strategyName == "Aggressive") {
            return new AggressivePlayerStrategy();
        }
        if (strategyName == "Benevolent") {
            return new BenevolentPlayerStrategy();
        }
        if (strategyName == "Neutral") {
            return new NeutralPlayerStrategy();
        }
        if (strategyName == "Cheater") {
            return new CheaterPlayerStrategy();
        }
        return nullptr;
    }

    // Plays one complete game of a tournament on a freshly loaded map with new players, one per strategy,
    // named after their strategy. Returns the name of the winner or "Draw" if nobody won
    string GameEngine::playTournamentGame(const string& mapFile,
                                               const vector<string>& strategyNames, int maxTurns) {
        resetGameData();

        Map *gameMap = new Map();
        if (!gameMap->mapLoader(mapFile) || !gameMap->validate()) {
            delete gameMap;
            return "Invalid map";
        }
        setMap(gameMap);

        for (const string& strategyName : strategyNames) {
            Player *player = new Player(strategyName);
            player->setStrategy(createStrategy(strategyName));
            if (!addPlayer(player)) {
                delete player;
            }
        }

        startGame();

        int turnsPlayed = 0;
        Player *winner = runTurns(maxTurns, turnsPlayed);
        string result = (winner != nullptr) ? winner->getName() : "Draw";

        resetGameData();
        return result;
    }

    // Plays the entire tournament for the specified number of games on each map.
    // At the end, the report (the settings and the maps by games table) is shown and written to the log.
    // Returns false if a map cannot be used.
    bool GameEngine::playTournament(const TournamentConfig& config) {
        // The maps are loaded and validated before any game is played
        for (const string& mapFile : config.getMapFiles()) {
            Map map;
            if (!map.mapLoader(mapFile) || !map.validate()) {
                cout << "Tournament cancelled: the map '" << mapFile << "' is not a valid map." << endl;
                return false;
            }
        }

        cout << endl << config.getSummary() << endl << endl;

        vector<vector<string>> results;
        ostringstream hiddenOutput;
        streambuf *consoleOutput = cout.rdbuf();

        tournamentRunning = true;
        for (int mapIndex = 0; mapIndex < config.getMapFiles().size(); mapIndex++) {
            results.push_back(vector<string>());

            for (int game = 1; game <= config.getGamesPerMap(); game++) {
                hiddenOutput.str("");
                cout.rdbuf(hiddenOutput.rdbuf()); // the turns of the games are not displayed
                string result = playTournamentGame(config.getMapFiles()[mapIndex],
                                                        config.getStrategyNames(), config.getMaxTurns());
                cout.rdbuf(consoleOutput);

                results[mapIndex].push_back(result);
                cout << "Map " << (mapIndex + 1) << " (" << config.getMapFiles()[mapIndex] << "), game " << game
                     << ": " << result << endl;
            }
        }
        resetGameData(); // back to the start state, still without a log line
        tournamentRunning = false;

        lastTournamentReport = buildTournamentReport(config, results);
        cout << endl << lastTournamentReport << endl;

        logMessage = lastTournamentReport;
        notify(this); // writes the report to the log file
        logMessage.clear();

        return true;
    }

    string GameEngine::getLastTournamentReport() const {
        return lastTournamentReport;
    }

    // Report of the tournament: the settings, then one row per map and one column per game
    string GameEngine::buildTournamentReport(const TournamentConfig& config,
                                                  const vector<vector<string>>& results) const {
        const int columnWidth = 14;
        ostringstream report;

        report << config.getSummary() << endl << "Results:" << endl;
        report << left << setw(columnWidth) << "";
        for (int game = 1; game <= config.getGamesPerMap(); game++) {
            report << setw(columnWidth) << ("Game " + to_string(game));
        }
        report << endl;

        for (int mapIndex = 0; mapIndex < results.size(); mapIndex++) {
            report << setw(columnWidth) << ("Map " + to_string(mapIndex + 1));
            for (const string& result : results[mapIndex]) {
                report << setw(columnWidth) << result;
            }
            report << endl;
        }
        return report.str();
    }

    string GameEngine::getStateName() const {
        if (dynamic_cast<StartState*>(currentState)) return "start";
        if (dynamic_cast<MapLoadedState*>(currentState)) return "maploaded";
        if (dynamic_cast<MapValidatedState*>(currentState)) return "mapvalidated";
        if (dynamic_cast<PlayersAddedState*>(currentState)) return "playersadded";
        if (dynamic_cast<AssignReinforcementState*>(currentState)) return "assignreinforcement";
        if (dynamic_cast<IssueOrdersState*>(currentState)) return "issueorders";
        if (dynamic_cast<ExecuteOrdersState*>(currentState)) return "executeorders";
        if (dynamic_cast<WinState*>(currentState)) return "win";
        return "unknown";
    }

    string GameEngine::stringToLog() {
        if (!logMessage.empty()) {
            return logMessage; // e.g. the report of a tournament
        }
        return "Game state changed to: " + getStateName();
    }

}