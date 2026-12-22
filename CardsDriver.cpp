#include <iostream>
#include "Cards.h"
#include "Orders.h"
#include "Player.h"
#include "Map.h"
#include <cstdlib>
#include <ctime>

using namespace Warzone;

int main() {
    // Seed the random number generator once for the entire program
    srand(static_cast<unsigned int>(time(nullptr)));

    // Making a first deck
    Deck *firstDeck = new Deck(15);
    std::cout << "****Printing First Deck below****" << std::endl << *firstDeck << std::endl;

    // Making an empty hand
    Player player("Cards Driver");
    Hand *hand = player.getHand();

    // Testing Copy Constructor
    Deck *secondDeck = new Deck(*firstDeck);
    std::cout << "****Printing Second Deck below****" << std::endl << *secondDeck << std::endl;

    // Drawing 10 cards from the second deck and testing assignment operator
    Deck thirdDeck = *secondDeck;
    std::cout << "**** Now drawing 10 cards from the second deck and printing them ****" << std::endl;
    for (int i = 0; i < 10; i++) {
        Card *temporaryCard = secondDeck->draw(hand);
        if (temporaryCard != nullptr) {
            std::cout << *temporaryCard << std::endl;
        }
    }
    std::cout << std::endl;

    // Showing differences after draw phase to prove deep copying works
    std::cout << "****Filled first deck below****" << std::endl << *firstDeck << std::endl;
    std::cout << "****Short second deck below****" << std::endl << *secondDeck << std::endl;
    std::cout << " ****Deep copy successful above****" << std::endl << std::endl;
    std::cout << "****Deep assignment below proved with third deck:**** " << std::endl << thirdDeck << std::endl;

    // Make sure that the hand is filled
    std::cout << "****Printing Hand****" << std::endl << *hand << "****Hand successfully filled above****" << std::endl << std::endl;

    // Getting the orders list of the player
    OrdersList* ordersList = player.getOrdersList();

    std::cout << "OrdersList size before playing: " << ordersList->size() << std::endl;


    // Suggested things from Josh A2 to test-------------------------------------------------------
    Player opponent("Opponent");

    Territory source;
    Territory friendlyTarget;
    Territory enemyTarget;

    source.territoryName = "Manitoba";
    friendlyTarget.territoryName = "Quebec";
    enemyTarget.territoryName = "Ontario";

    source.territoryTroopsCount = 10;
    friendlyTarget.territoryTroopsCount = 3;
    enemyTarget.territoryTroopsCount = 10;

    source.territoryUpdatePlayer(&player);
    friendlyTarget.territoryUpdatePlayer(&player);
    enemyTarget.territoryUpdatePlayer(&opponent);

    player.addTerritory(&source);
    player.addTerritory(&friendlyTarget);
    opponent.addTerritory(&enemyTarget);

    // Provide adjacency if the Bomb order is later executed.
    source.territoryBordersCount = 1;
    source.territoryBordersArray =
        new Territory*[1]{&enemyTarget};


    // Playing 8 cards from the hand
    /*std::cout << "**** Playing 8 cards from the hand ****" << std::endl;
    for (int i = 0; i < 8; i++) {
        // Grab the last card index in the hand using your header size method
        int lastIndex = hand->size() - 1;
        Card *cardToPlay = hand->getCard(lastIndex);

        if (cardToPlay != nullptr) {
            cardToPlay->play(hand, &ordersList, secondDeck);
        }
    }
    */

    for (int i = 0; i < 8; i++) {

        int lastIndex = hand->size() - 1;
        Card* cardToPlay = hand->getCard(lastIndex);

        if (cardToPlay == nullptr) {
            break;
        }

        std::string type = cardToPlay->getType();

        if (type == "bomb") {
            cardToPlay->play(&player, secondDeck, nullptr, &enemyTarget);
        }
        else if (type == "blockade") {
            cardToPlay->play(&player, secondDeck,nullptr, &source);
        }
        else if (type == "airlift") {
            cardToPlay->play(&player, secondDeck,&source, &friendlyTarget, 3
            );
        }
        else if (type == "diplomacy") {
            cardToPlay->play(&player, secondDeck,nullptr, nullptr, 0, &opponent
            );
        }
        else if (type == "reinforcement") {
            cardToPlay->play(&player, secondDeck);
        }
}

    std::cout << std::endl;

    std::cout << "OrdersList size after playing: " << ordersList->size() << std::endl;

    std::cout << "**** Orders created by playing cards ****" << std::endl;
    std::cout << *ordersList << std::endl;

    // Printing the hand again to show that many of the cards are gone
    std::cout << *hand << std::endl;
    std::cout << " ****We went from 10 cards to 2 above ****" << std::endl << std::endl;
    std::cout << "****The second deck is filled again below****" << std::endl << *secondDeck << std::endl;

    // Clean up heap memory allocations to prevent leaks
    delete firstDeck;
    delete secondDeck;

    firstDeck = nullptr;
    secondDeck = nullptr;

    return 0;
} //g++ -std=c++17 -Wall -Wextra -o cards_driver CardsDriver.cpp Cards.cpp Orders.cpp Player.cpp && ./cards_driver
