// Build command: g++ -std=c++17 MainGameLoopDriver.cpp GameEngine.cpp Player.cpp Map.cpp Orders.cpp Cards.cpp LoggingObserver.cpp CommandProcessing.cpp -o MainGameLoopDriver
// Run commands:
// - ./MainGameLoopDriver
#include <fstream>
#include <iostream>
#include <string>

#include "Cards.h"
#include "GameEngine.h"
#include "Map.h"
#include "Orders.h"
#include "Player.h"
#include "PlayerStrategies.h"

using namespace Warzone;
using std::cout;
using std::endl;
using std::string;

const int TERRITORY_COUNT = 15;

// Writes a small Domination map file: 15 territories in a line, 2 continents (1-3 bonus 2, 4-15 bonus 5)
string writeDemoMapFile() {
    const string fileName = "part3_demo.map";
    std::ofstream file(fileName);
    file << "[continents]\nNorth 2 blue\nSouth 5 red\n\n[countries]\n";
    for (int i = 1; i <= TERRITORY_COUNT; i++) {
        file << i << " T" << i << " " << (i <= 3 ? 1 : 2) << " 0 0\n";
    }
    file << "\n[borders]\n";
    for (int i = 1; i <= TERRITORY_COUNT; i++) {
        file << i;
        if (i > 1) file << " " << (i - 1);
        if (i < TERRITORY_COUNT) file << " " << (i + 1);
        file << "\n";
    }
    return fileName;
}

// Loads the demo map and sets the engine map to it
Map *loadDemoMap(GameEngine &engine) {
    Map *map = new Map();
    if (!map->mapLoader(writeDemoMapFile()) || !map->validate()) {
        cout << "The demo map could not be loaded" << endl;
        delete map;
        return nullptr;
    }
    engine.setMap(map);
    return map;
}

// Changes territory ownership
void giveTerritory(Map *map, int id, Player *owner, int armies) {
    Territory *territory = map->mapAllTerritories + (id - 1);
    territory->territoryUpdatePlayer(owner);
    territory->territoryTroopsCount = armies;
}

void printOrders(Player *player) {
    cout << player->getName() << " order list:" << endl << *player->getOrdersList();
}

int main(int argc, char *argv[]) {
    cout << "=============== (1) Reinforcement phase: different cases ===============" << endl;
    {
        GameEngine engine;
        Map *map = loadDemoMap(engine);
        if (map == nullptr) return 1;

        Player *alice = new Player("Alice");
        Player *bob = new Player("Bob");
        Player *carol = new Player("Carol");
        engine.addPlayer(alice);
        engine.addPlayer(bob);
        engine.addPlayer(carol);

        // Randomly giving Territories to the players
        for (int id : {1, 2, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13}) giveTerritory(map, id, alice, 3);
        giveTerritory(map, 3, bob, 3);
        giveTerritory(map, 14, bob, 3);
        giveTerritory(map, 15, carol, 3);

        cout << "Case A: floor(territories / 3), and the minimum of 3" << endl;
        engine.reinforcementPhase();

        // Alice conquers territory 3 (Bob's): she now owns the whole North continent (bonus 2)
        giveTerritory(map, 3, alice, 3);
        cout << endl << "Case B: Alice now owns the whole North continent: 13 / 3 = 4, plus the bonus of 2" << endl;
        engine.reinforcementPhase();
    }

    cout << endl << "=============== (2)(3)(4) Issue orders phase ===============" << endl;
    {
        GameEngine engine;
        Map *map = loadDemoMap(engine);
        if (map == nullptr) return 1;

        Deck *deck = new Deck(25);
        engine.setDeck(deck);

        Player *alice = new Player("Alice");
        Player *bob = new Player("Bob");

        alice->setStrategy(new AggressivePlayerStrategy());
        bob->setStrategy(new BenevolentPlayerStrategy());

        engine.addPlayer(alice);
        engine.addPlayer(bob);

// Alice owns the left half of the map, Bob the right half

        // Alice owns the left half of the map, Bob the right half
        for (int id = 1; id <= 8; id++) {
            giveTerritory(map, id, alice, id == 8 ? 6 : 2);
        }

        for (int id = 9; id <= TERRITORY_COUNT; id++) {
            giveTerritory(map, id, bob, id == 9 ? 1 : 2);
        }

        // Both players start with 2 cards, as after the startup phase
        for (int i = 0; i < 2; i++) {
            deck->draw(alice->getHand());
            deck->draw(bob->getHand());
        }
        cout << "Alice: " << *alice->getHand() << endl;
        cout << "Bob: " << *bob->getHand() << endl;

        engine.reinforcementPhase();
        cout << endl << "While the pool is not empty, only deploy orders are issued; then advance and card orders." << endl;
        engine.issueOrdersPhase();

        cout << endl;
        printOrders(alice);
        printOrders(bob);
        cout << endl << "Pools after issuing: Alice " << alice->getReinforcementPool() << ", Bob "
             << bob->getReinforcementPool() << endl;
        cout << *alice->getHand() << *bob->getHand();

        cout << endl << "=============== Execute orders phase (deploy orders first) ===============" << endl;
        engine.executeOrdersPhase();
        cout << endl << "Order lists after the turn: Alice " << alice->getOrdersList()->size()
             << " orders, Bob " << bob->getOrdersList()->size() << " orders" << endl;
    }

    cout << endl << "=============== (5)(6) Removal of a player and end of the game ===============" << endl;
    {
        GameEngine engine;
        Map *map = loadDemoMap(engine);
        if (map == nullptr) return 1;
        engine.setDeck(new Deck(25));

        Player *alice = new Player("Alice");
        Player *bob = new Player("Bob");
        Player *carol = new Player("Carol");
        engine.addPlayer(alice);
        engine.addPlayer(bob);
        engine.addPlayer(carol);

        for (int id = 1; id <= 14; id++) giveTerritory(map, id, alice, 2);
        giveTerritory(map, 15, bob, 2);
        // Carol owns no territory at all

        cout << "Alice owns 14 territories, Bob owns 1, Carol owns none" << endl;
        engine.removeEliminatedPlayers();
        cout << "Players left: " << engine.getAllPlayers().size() << " (winner: "
             << (engine.checkWinner() != nullptr ? engine.checkWinner()->getName() : "none yet") << ")" << endl;

        // Get only 1 remaining player
        cout << endl << "Alice conquers Bob's last territory..." << endl;
        giveTerritory(map, 15, alice, 2);
        engine.removeEliminatedPlayers(); // Check for players with no territories, bob will be removed
        Player *winner = engine.checkWinner();
        cout << "Players left: " << engine.getAllPlayers().size() << " (winner: "
             << (winner != nullptr ? winner->getName() : "none yet") << ")" << endl;
    }

    cout << endl << "=============== Whole mainGameLoop() ending ===============" << endl;
    {
        GameEngine engine;
        Map *map = loadDemoMap(engine);
        if (map == nullptr) return 1;
        engine.setDeck(new Deck(25));

        Player *alice = new Player("Alice");
        Player *bob = new Player("Bob");
        engine.addPlayer(alice);
        engine.addPlayer(bob);

        for (int id = 1; id <= TERRITORY_COUNT; id++) giveTerritory(map, id, alice, 2);

        engine.mainGameLoop();
    }

    return 0;
}