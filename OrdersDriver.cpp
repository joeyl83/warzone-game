
#include "Orders.h"
#include "Player.h"
#include "Map.h"
#include <iostream>

using namespace Warzone;

int main(){

    std::cout << "====== ORDERS DRIVER :) ======" << std::endl;

    // Creating the Orderslist
    OrdersList myOrders;

    // Creating two players
    Player player1("Player 1");
    Player player2("Player 2");

    // Creating territories for testing
    Territory territory1;
    Territory territory2;
    Territory territory3;

    territory1.territoryID = 1;
    territory1.territoryName = "Territory 1";
    territory1.territoryTroopsCount = 10;
    territory1.territoryUpdatePlayer(&player1);

    territory2.territoryID = 2;
    territory2.territoryName = "Territory 2";
    territory2.territoryTroopsCount = 5;
    territory2.territoryUpdatePlayer(&player1);

    territory3.territoryID = 3;
    territory3.territoryName = "Territory 3";
    territory3.territoryTroopsCount = 8;
    territory3.territoryUpdatePlayer(&player2);

    // Setting up adjacent territories
    territory1.territoryBordersCount = 2;
    territory1.territoryBordersArray = new Territory*[2];
    territory1.territoryBordersArray[0] = &territory2;
    territory1.territoryBordersArray[1] = &territory3;

    territory2.territoryBordersCount = 1;
    territory2.territoryBordersArray = new Territory*[1];
    territory2.territoryBordersArray[0] = &territory1;

    territory3.territoryBordersCount = 1;
    territory3.territoryBordersArray = new Territory*[1];
    territory3.territoryBordersArray[0] = &territory1;

    player1.addTerritory(&territory1);
    player1.addTerritory(&territory2);
    player2.addTerritory(&territory3);

    // Creating and adding all 6 types of orders dynamically
    // OrdersList will eventually delete these orders

    Deploy* deployOrder = new Deploy();
    deployOrder->setContext(&player1, nullptr, &territory1, 3);
    myOrders.addOrder(deployOrder);

    Advance* advanceOrder = new Advance();
    advanceOrder->setContext(&player1, &territory1, &territory3, 4);
    myOrders.addOrder(advanceOrder);

    Bomb* bombOrder = new Bomb();
    bombOrder->setContext(&player1, nullptr, &territory3, 0);
    myOrders.addOrder(bombOrder);

    Blockade* blockadeOrder = new Blockade();
    blockadeOrder->setContext(&player1, nullptr, &territory2, 0);
    myOrders.addOrder(blockadeOrder);

    Airlift* airliftOrder = new Airlift();
    airliftOrder->setContext(&player1, &territory1, &territory2, 2);
    myOrders.addOrder(airliftOrder);

    Negotiate* negotiateOrder = new Negotiate();
    negotiateOrder->setContext(&player1, nullptr, nullptr, 0, &player2);
    myOrders.addOrder(negotiateOrder);


    // Printing the original Orders List
    std::cout << "==== ORIGINAL ORDERS LIST ====" << std::endl;
    std::cout << myOrders << std::endl;


    // Testing the functions validate() and execute ()
    std::cout << "==== Validating and Executing Orders ====" << std::endl;

    for (int i = 0; i < myOrders.size(); i++){
        Order* currentOrder = myOrders.getOrder(i);

        if(currentOrder != nullptr){
            std::cout << std::endl;
            std::cout << "Order " << i << ":" << std::endl;
            std::cout << *currentOrder << std::endl;

            // Testing validate ()
            if (currentOrder->validate()){
                std::cout << "ORDER VALID" << std::endl;
            }
            else {
                std::cout << "ORDER INVALID" << std::endl;
            }

            // Test execute ()
            currentOrder->execute();
        }
    }

    // Testing invalid order
    std::cout << "\n==== TESTING INVALID ORDER ====" << std::endl;

    Bomb invalidBomb;
    invalidBomb.setContext(&player1, nullptr, &territory1, 0);

    if (!invalidBomb.validate()) {
        std::cout << "ORDER INVALID: Cannot bomb your own territory" << std::endl;
    }
    else {
        std::cout << "ERROR: Invalid Bomb was accepted" << std::endl;
    }

    invalidBomb.execute();

    // Printing after execution
    std::cout << std::endl;
    std::cout << "----- Orders After Execution -----" << std::endl;
    std::cout << myOrders << std::endl;


    // Testing move()

    std::cout << "----- Testing move() -----" << std::endl;
    std::cout << "Moving order at index 5 to index 0." << std::endl;
    myOrders.move(5, 0);
    std::cout << std::endl;
    std::cout << "Orders after move:" << std::endl;
    std::cout << myOrders << std::endl;


    // Testing remove()
    std::cout << "----- Testing remove() -----"<< std::endl;
    std::cout << "Removing order at index 2."<< std::endl;
    myOrders.remove(2);
    std::cout << std::endl;
    std::cout << "Orders after removal:" << std::endl;
    std::cout << myOrders << std::endl;


    // Testing Copy COnstructor
    std::cout << "----- Testing Copy Constructor -----"<< std::endl;
    OrdersList copiedOrders(myOrders);
    std::cout << "Original OrdersList:" << std::endl;
    std::cout << myOrders << std::endl;
    std::cout << "Copied OrdersList:" << std::endl;
    std::cout << copiedOrders << std::endl;


    // Proving that the copy is a deep copy
    // The original list should contain still the first order, not a different oen
    std::cout << "----- Testing Deep Copy -----"<< std::endl;
    std::cout << "Removing index 0 from copied list only."<< std::endl;
    copiedOrders.remove(0);
    std::cout << std::endl;
    std::cout << "Original OrdersList:" << std::endl;
    std::cout << myOrders << std::endl;
    std::cout << "Copied OrdersList after removal:" << std::endl;
    std::cout << copiedOrders << std::endl;


    // Testing the assignment operator
    std::cout << "----- Testing Assignment Operator -----"<< std::endl;
    OrdersList assignedOrders;
    assignedOrders = myOrders;
    std::cout << "Assigned OrdersList:" << std::endl;
    std::cout << assignedOrders << std::endl;


    return 0;
}
