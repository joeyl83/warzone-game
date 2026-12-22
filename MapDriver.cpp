#include <fstream>
#include <iostream>
#include <string>
using std::string;
#include <vector>
using std::vector;
#include "Map.h"
#include "Player.h"

using namespace Warzone;

// to run
// g++ Map.cpp Player.cpp MapDriver.cpp Orders.cpp Cards.cpp  -o MapDriver
// .\MapDriver.exe 

int main() {

    string filename; // tempMap/canada/canada.map
    Map* map = nullptr;
    bool checkMapValidity = false;
    while (!checkMapValidity) {
        std::cout << "Please enter the name of a valid map file: " << std::endl;
        if (!std::getline(std::cin, filename)) {
            std::cout << "No more input. Exiting." << std::endl;
            return 0;
        }

        std::ifstream mapFile(filename);
        if (!mapFile.is_open()) {
            std::cout << "Could not open the map file. Please try again." << std::endl;
            continue;
        }

        map = new Map();
        if (!map->mapLoader(filename)) {
            delete map;
            map = nullptr;
            std::cout << "Could not load the map file. Please try again." << std::endl;
            continue;
        }
        checkMapValidity = map->validate();
        if (!checkMapValidity) {
            delete map;
            map = nullptr;
            std::cout << "Map was invalid. Please try another file." << std::endl;
        }
    }

    Player p1("Player 1");
    Player p2("Player 2");
    Player p3("Player 3");
    Player p4("Player 4");
    Player* p1ptr = &p1;
    Player* p2ptr = &p2;
    Player* p3ptr = &p3;
    Player* p4ptr = &p4;
    vector<Player*> playersVector;
    playersVector.push_back(p1ptr);
    playersVector.push_back(p2ptr);
    playersVector.push_back(p3ptr);
    playersVector.push_back(p4ptr);
    map -> distributeMap(playersVector);

    std::cout << "Map passed, 4 players have been automatically added." << std::endl;

    std::cout << "\nContinents own territories:" << std::endl;
    for (int i = 0; i < map->mapAllContinentsCount; i++) {
        map->mapAllContinents[i].displayInfo();
    }

    std::cout << "\nTerritories belong to a continent:" << std::endl;
    for (int i = 0; i < map->mapAllTerritoriesCount; i++) {
        map->displayBelongToContinent(&map->mapAllTerritories[i]);
    }

    std::cout << "\nTerritories belong to a player & has armies:" << std::endl;
    for (Player* player : playersVector) {
        std::cout << player->getName() << ":" << std::endl;
        vector<Territory*> territoriesToDefend = map->getTerritoriesToDefend(player);
        for (Territory* territory : territoriesToDefend) {
            map->displayBelongToPlayer(territory);
        }
    }

    delete map;

    std::cout << "Program finished running, closing now" << std::endl; // really need to know that code finished successfully, silent crashes are scary
    return 0;
}
