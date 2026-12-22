
#include <iostream>
#include <vector>
#include <algorithm>

#include "GameEngine.h"
#include "Orders.h"
#include "Player.h"
#include "Map.h"

using namespace Warzone;

// Check whether a player owns a particular territory
bool hasTerritory(Player* player, Territory* territory) {

    if (player == nullptr) {
        return false;
    }

    std::vector<Territory*> territories = player->getTerritories();

    return std::find(
        territories.begin(),
        territories.end(),
        territory
    ) != territories.end();
}

int main() {

    // STEP 1: Create the GameEngine
    GameEngine engine;

    // STEP 2: Create Joshua
    Player josh("Joshua");

    // STEP 3: Create Manitoba
    Territory manitoba;

    manitoba.territoryID = 1;
    manitoba.territoryName = "Manitoba";
    manitoba.territoryContinentID = 1;
    manitoba.territoryTroopsCount = 10;

    // STEP 4: Assign Manitoba to Joshua
    manitoba.territoryUpdatePlayer(&josh);
    josh.addTerritory(&manitoba);

    std::cout << "===== BEFORE BLOCKADE =====\n";

    std::cout << "Owner: "
              << manitoba.territoryPlayer->getName()
              << std::endl;

    std::cout << "Armies: "
              << manitoba.territoryTroopsCount
              << std::endl;

    // STEP 5: Create Blockade
    Blockade blockade;

    blockade.setContext(
        &josh,
        nullptr,
        &manitoba
    );

    // STEP 6: Execute through GameEngine
    engine.executeOrder(&blockade);

    std::cout << "\n===== AFTER BLOCKADE =====\n";

    Player* neutral = engine.getNeutralPlayer();

    std::cout << std::boolalpha;

    std::cout << "Neutral created: "
              << (neutral != nullptr)
              << std::endl;

    std::cout << "Armies: "
              << manitoba.territoryTroopsCount
              << std::endl;

    std::cout << "Owned by Neutral: "
              << (manitoba.territoryPlayer == neutral &&
                  neutral != nullptr)
              << std::endl;

    // STEP 7: Verify both territory lists
    bool joshStillOwns = hasTerritory(&josh, &manitoba);
    bool neutralOwns = hasTerritory(neutral, &manitoba);

    std::cout << "Joshua still owns Manitoba: "
              << joshStillOwns
              << std::endl;

    std::cout << "Neutral owns Manitoba: "
              << neutralOwns
              << std::endl;

    // STEP 8: Overall test
    bool passed =
        blockade.wasExecuted() &&
        neutral != nullptr &&
        manitoba.territoryTroopsCount == 20 &&
        manitoba.territoryPlayer == neutral &&
        !joshStillOwns &&
        neutralOwns;

    std::cout << "\nSTEP 4.1 TEST: "
              << (passed ? "PASS" : "FAIL")
              << std::endl;

    return passed ? 0 : 1;
}
