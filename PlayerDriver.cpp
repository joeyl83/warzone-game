#include "Player.h"
#include "Map.h"
#include "Cards.h"
#include "Orders.h"
#include "PlayerStrategies.h"

#include <iostream>

using namespace Warzone;

int main() {

    std::cout << "---- Player Driver ----" << std::endl;

    // Create Player
    Player player("Joshua");

    // Test territories with the completed Map module.
    Player opponent("Opponent");

    player.setStrategy(new HumanPlayerStrategy());
    opponent.setStrategy(new HumanPlayerStrategy());

    Map map;
    bool mapReady = map.mapLoader("maps/valid.map") && map.validate();
    if (mapReady) {
        std::vector<Player*> players{&player, &opponent};
        map.distributeMap(players);
        std::cout << "Loaded valid map and assigned territories to two players.\n";
    } else {
        std::cout << "Could not load maps/valid.map; territory tests will be empty.\n";
    }

    // Player Information
    std::cout << "\n---- PLAYER INFORMATION ----" << std::endl;
    std::cout << player << std::endl;


    // Testing Hand
    std::cout<< "---- PLAYER HAND ----" << std::endl;
    if(player.getHand() != nullptr){

        std::cout<< *player.getHand()<< std::endl;
    }


    // Testing Order's List

    std::cout<< "---- ADDING ORDERS ----"<< std::endl;
    player.issueOrder("deploy");
    player.issueOrder("bomb");
    player.issueOrder("airlift");
    std::cout<< *player.getOrdersList()<< std::endl;


    // Territories are now assigned from Map instead of placeholder tests.


    std::cout<< "---- TERRITORIES TO DEFEND ----"<< std::endl;
    std::vector<Territory*> defendList = player.toDefend();
    std::cout<< "Number of territories to defend: "<< defendList.size()<< std::endl;
    for (Territory* territory : defendList) {
        if (territory != nullptr) {
            std::cout << "  " << territory->territoryName << " (ID " << territory->territoryID << ")\n";
        }
    }

    std::cout<< "\n---- TERRITORIES TO ATTACK ----"<< std::endl;
    std::vector<Territory*> attackList = player.toAttack();

    std::cout << "Number of territories to attack: "<< attackList.size()<< std::endl;
    for (Territory* territory : attackList) {
        if (territory != nullptr) {
            std::cout << "  " << territory->territoryName << " (ID " << territory->territoryID << ")\n";
        }
    }
    if (mapReady) {
        std::cout << "Defend check: "
                  << (defendList.size() == map.getTerritoriesToDefend(&player).size() ? "PASS" : "FAIL")
                  << std::endl;
        std::cout << "Attack check: "
                  << (attackList.size() == map.getTerritoriesToAttack(&player).size() ? "PASS" : "FAIL")
                  << std::endl;
    }


    // Testing Copy Constructor
    std::cout<< "\n---- TEST COPY CONSTRUCTOR ----"<< std::endl;

    Player copiedPlayer(player);

    std::cout<< copiedPlayer<< std::endl;

    std::cout<< "Copied Player Orders:"<< std::endl;

    std::cout<< *copiedPlayer.getOrdersList()<< std::endl;


    // Testing Assignment Operator
    std::cout<< "----TEST ASSIGNMENT OPERATOR ----"<< std::endl;

    Player assignedPlayer;

    assignedPlayer = player;

    std::cout<< assignedPlayer<< std::endl;

    std::cout<< "Assigned Player Orders:"<< std::endl;

    std::cout<< *assignedPlayer.getOrdersList()<< std::endl;

    std::cout << "Hand deep copy: "
          << (player.getHand() != copiedPlayer.getHand() ? "PASS" : "FAIL")
          << std::endl;

    std::cout << "OrdersList deep copy: "
          << (player.getOrdersList() != copiedPlayer.getOrdersList() ? "PASS" : "FAIL")
          << std::endl;

    std::cout<< "---- END PLAYER DRIVER ----"<< std::endl;

    return 0;
}
