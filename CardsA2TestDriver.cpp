
#include <iostream>

#include "Cards.h"
#include "Orders.h"
#include "Player.h"
#include "Map.h"

using namespace Warzone;

int main() {

    Player josh("Joshua");
    Player joey("Joey");

    Deck deck(10);

    Territory manitoba;
    Territory ontario;

    manitoba.territoryName = "Manitoba";
    ontario.territoryName = "Ontario";

    manitoba.territoryTroopsCount = 10;
    ontario.territoryTroopsCount = 10;

    manitoba.territoryUpdatePlayer(&josh);
    ontario.territoryUpdatePlayer(&joey);

    josh.addTerritory(&manitoba);
    joey.addTerritory(&ontario);

    manitoba.territoryBordersCount = 1;
    manitoba.territoryBordersArray =
        new Territory*[1]{&ontario};

    // Give Joshua one Bomb card.
    josh.getHand()->addCard(new Card("bomb"));

    std::cout << "===== BEFORE =====\n";

    std::cout << "Hand: "
              << josh.getHand()->size() << "\n";

    std::cout << "Orders: "
              << josh.getOrdersList()->size() << "\n";

    std::cout << "Ontario armies: "
              << ontario.territoryTroopsCount << "\n";

    // Play the Bomb card.
    Card* bombCard = josh.getHand()->getCard(0);

    bombCard->play(
        &josh,
        &deck,
        nullptr,
        &ontario
    );

    std::cout << "\n===== AFTER PLAYING CARD =====\n";

    std::cout << "Hand: "
              << josh.getHand()->size() << "\n";

    std::cout << "Orders: "
              << josh.getOrdersList()->size() << "\n";

    std::cout << "Ontario armies: "
              << ontario.territoryTroopsCount << "\n";

    Order* issuedOrder =
        josh.getOrdersList()->getOrder(0);

    bool correctOrder =
        dynamic_cast<Bomb*>(issuedOrder) != nullptr;

    bool noImmediateDamage =
        ontario.territoryTroopsCount == 10;

    bool cardConsumed =
        josh.getHand()->size() == 0;

    bool oneOrderIssued =
        josh.getOrdersList()->size() == 1;

    if (correctOrder &&
        noImmediateDamage &&
        cardConsumed &&
        oneOrderIssued) {

        std::cout << "\nPHASE 4.2 TEST: PASS\n";
    }
    else {
        std::cout << "\nPHASE 4.2 TEST: FAIL\n";
        return 1;
    }

    // The OrdersList destructor owns and deletes the order.
    // The Deck owns the returned card.

    return 0;
}
