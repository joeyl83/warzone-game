// COMP345 Assignment 2 - Part 4: Order execution demonstration
// Compile with: g++ -std=c++17 -Wall -Wextra OrdersA2Driver.cpp Orders.cpp Player.cpp Map.cpp Cards.cpp GameEngine.cpp -o OrdersA2Driver.exe

#include <algorithm>
#include <cstdlib>
#include <initializer_list>
#include <iostream>
#include <string>
#include <vector>

#include "Orders.h"
#include "Player.h"
#include "Map.h"
#include "Cards.h"
#include "GameEngine.h"

using namespace Warzone;

namespace {
int passed = 0;
int failed = 0;

void section(const std::string& title) {
    std::cout << "\n========== " << title << " ==========\n";
}

void check(const std::string& name, bool condition) {
    std::cout << (condition ? "[PASS] " : "[FAIL] ") << name << '\n';
    condition ? ++passed : ++failed;
}

void assign(Player& owner, Territory& territory,
            const std::string& name, int armies) {
    territory.territoryName = name;
    territory.territoryTroopsCount = armies;
    territory.territoryUpdatePlayer(&owner);
    owner.addTerritory(&territory);
}

void setBorders(Territory& source, std::initializer_list<Territory*> targets) {
    // Call once per Territory. Territory's destructor owns/deletes this array.
    source.territoryBordersCount = static_cast<int>(targets.size());
    if (targets.size() == 0) return;
    source.territoryBordersArray = new Territory*[targets.size()];
    int i = 0;
    for (Territory* target : targets) {
        source.territoryBordersArray[i++] = target;
    }
}

bool owns(const Player& player, Territory* territory) {
    const auto territories = player.getTerritories();
    return std::find(territories.begin(), territories.end(), territory)
           != territories.end();
}

// Queue the order through Player, then execute through GameEngine.
// Player's OrdersList owns and deletes each dynamically allocated Order.
void issueAndExecute(GameEngine& engine, Player& issuer, Order* order) {
    issuer.issueOrder(order);
    engine.executeOrder(order);
}
}

int main() {
    std::srand(2026); // Repeatable battle demonstrations on the same C runtime.
    std::cout << "COMP345 A2 - PART 4 ORDER EXECUTION DRIVER\n";

    // REQUIREMENT 1: Deploy validation and effects, and reinforcement contract.
    {
        section("1. DEPLOY: VALID / INVALID / REINFORCEMENTS");
        GameEngine engine;
        Player josh("Joshua"), joey("Joey");
        Territory home, enemy;
        assign(josh, home, "Manitoba", 10);
        assign(joey, enemy, "Ontario", 7);

        josh.setReinforcementPool(8);
        const bool reserved = josh.reserveReinforcements(5);
        if (reserved) {
            Deploy* deploy = new Deploy();
            deploy->setContext(&josh, nullptr, &home, 5);
            issueAndExecute(engine, josh, deploy);
            check("Valid Deploy changes 10 -> 15 armies",
                  deploy->wasExecuted() && home.territoryTroopsCount == 15);
        }
        check("Five armies reserved: reinforcement pool = 3",
              reserved && josh.getReinforcementPool() == 3);
        check("Over-allocation rejected without reducing pool",
              !josh.reserveReinforcements(4) &&
              josh.getReinforcementPool() == 3);

        Deploy* invalid = new Deploy();
        invalid->setContext(&josh, nullptr, &enemy, 2);
        issueAndExecute(engine, josh, invalid);
        check("Deploy to enemy invalid; no troops changed",
              !invalid->wasExecuted() && enemy.territoryTroopsCount == 7 &&
              !invalid->getEffect().empty());
    }

    // REQUIREMENT 1: Friendly Advance and nonadjacent invalid Advance.
    {
        section("2. ADVANCE: FRIENDLY MOVE / INVALID ADJACENCY");
        GameEngine engine;
        Player josh("Joshua"), joey("Joey");
        Territory source, friendly, farEnemy;
        assign(josh, source, "Manitoba", 12);
        assign(josh, friendly, "Quebec", 2);
        assign(joey, farEnemy, "Far Enemy", 7);
        setBorders(source, {&friendly});

        Advance* move = new Advance();
        move->setContext(&josh, &source, &friendly, 4);
        issueAndExecute(engine, josh, move);
        check("Advance friendly move: source 12 -> 8, target 2 -> 6",
              move->wasExecuted() && source.territoryTroopsCount == 8 &&
              friendly.territoryTroopsCount == 6);

        Advance* invalid = new Advance();
        invalid->setContext(&josh, &source, &farEnemy, 2);
        issueAndExecute(engine, josh, invalid);
        check("Nonadjacent Advance invalid; no armies changed",
              !invalid->wasExecuted() && source.territoryTroopsCount == 8 &&
              farEnemy.territoryTroopsCount == 7);
    }

    // REQUIREMENTS 2 AND 3: Conquest and ONE reward card for two conquests.
    {
        section("3. ADVANCE: TWO CONQUESTS / ONE REWARD CARD");
        GameEngine engine;
        Deck deck(15);
        Player josh("Joshua"), joey("Joey");
        Territory source, enemy1, enemy2, defended;
        assign(josh, source, "Manitoba", 30);
        assign(joey, enemy1, "Ontario", 0); // deterministic capture
        assign(joey, enemy2, "Quebec", 0);  // deterministic capture
        assign(joey, defended, "Alberta", 3); // actual combat below
        setBorders(source, {&enemy1, &enemy2, &defended});

        Advance* first = new Advance();
        first->setContext(&josh, &source, &enemy1, 5);
        issueAndExecute(engine, josh, first);
        Advance* second = new Advance();
        second->setContext(&josh, &source, &enemy2, 5);
        issueAndExecute(engine, josh, second);

        check("Conquest transfers BOTH territory owner pointers",
              first->wasExecuted() && second->wasExecuted() &&
              enemy1.territoryPlayer == &josh && enemy2.territoryPlayer == &josh);
        check("Conquest updates BOTH players' territory lists",
              owns(josh, &enemy1) && owns(josh, &enemy2) &&
              !owns(joey, &enemy1) && !owns(joey, &enemy2));
        check("Five surviving attackers occupy each empty target",
              enemy1.territoryTroopsCount == 5 && enemy2.territoryTroopsCount == 5);
        check("Two conquests set one per-turn conquest flag",
              josh.hasConqueredThisTurn() && source.territoryTroopsCount == 20);

        // Part 4 demonstration of the reward contract. Part 3 GameEngine
        // must call this ONCE after completing all orders for the turn.
        const int handBefore = josh.getHand()->size();
        if (josh.hasConqueredThisTurn()) {
            deck.draw(josh.getHand());
        }
        check("Exactly ONE card awarded after TWO conquests",
              josh.getHand()->size() == handBefore + 1);

        // Positive defenders: exercise 60%/70% randomized battle code.
        Advance* combat = new Advance();
        combat->setContext(&josh, &source, &defended, 10);
        issueAndExecute(engine, josh, combat);
        std::cout << "Combat: " << combat->getEffect() << '\n';
        check("Advance executes an attack against armed defenders",
              combat->wasExecuted() && source.territoryTroopsCount == 10 &&
              defended.territoryTroopsCount >= 0);

        josh.resetTurnFlags();
        joey.resetTurnFlags();
        check("Next turn resets conquest flag",
              !josh.hasConqueredThisTurn());
    }

    // REQUIREMENT 1: Airlift owns BOTH territories; adjacency is unnecessary.
    {
        section("4. AIRLIFT: NONADJACENT / ENEMY TARGET INVALID");
        GameEngine engine;
        Player josh("Joshua"), joey("Joey");
        Territory source, friendly, enemy;
        assign(josh, source, "Manitoba", 10);
        assign(josh, friendly, "Quebec", 2);
        assign(joey, enemy, "Ontario", 7);
        // Intentionally no borders set: Airlift requires no adjacency.

        Airlift* valid = new Airlift();
        valid->setContext(&josh, &source, &friendly, 4);
        issueAndExecute(engine, josh, valid);
        check("Nonadjacent Airlift succeeds: 10 -> 6 and 2 -> 6",
              valid->wasExecuted() && source.territoryTroopsCount == 6 &&
              friendly.territoryTroopsCount == 6);

        Airlift* invalid = new Airlift();
        invalid->setContext(&josh, &source, &enemy, 2);
        issueAndExecute(engine, josh, invalid);
        check("Airlift into enemy territory rejected with no changes",
              !invalid->wasExecuted() && source.territoryTroopsCount == 6 &&
              enemy.territoryTroopsCount == 7);
    }

    // REQUIREMENT 1: Bomb half of enemy troops, require adjacency.
    {
        section("5. BOMB: VALID / OWN TARGET / NONADJACENT");
        GameEngine engine;
        Player josh("Joshua"), joey("Joey");
        Territory source, enemy, farEnemy;
        assign(josh, source, "Manitoba", 10);
        assign(joey, enemy, "Ontario", 9);
        assign(joey, farEnemy, "Alberta", 6);
        setBorders(source, {&enemy});

        Bomb* valid = new Bomb();
        valid->setContext(&josh, nullptr, &enemy);
        issueAndExecute(engine, josh, valid);
        check("Bomb removes half (9 -> 4) with rounded-down remainder",
              valid->wasExecuted() && enemy.territoryTroopsCount == 4);

        Bomb* own = new Bomb();
        own->setContext(&josh, nullptr, &source);
        issueAndExecute(engine, josh, own);
        check("Cannot bomb your own territory",
              !own->wasExecuted() && source.territoryTroopsCount == 10);

        Bomb* far = new Bomb();
        far->setContext(&josh, nullptr, &farEnemy);
        issueAndExecute(engine, josh, far);
        check("Cannot bomb a nonadjacent enemy territory",
              !far->wasExecuted() && farEnemy.territoryTroopsCount == 6);
    }

    // REQUIREMENT 5: Blockade doubles armies and transfers ownership to Neutral.
    {
        section("6. BLOCKADE: NEUTRAL OWNERSHIP / REUSE");
        GameEngine engine;
        Player josh("Joshua"), joey("Joey");
        Territory home, secondHome, enemy;
        assign(josh, home, "Manitoba", 10);
        assign(josh, secondHome, "Quebec", 4);
        assign(joey, enemy, "Ontario", 9);

        Blockade* first = new Blockade();
        first->setContext(&josh, nullptr, &home);
        issueAndExecute(engine, josh, first);
        Player* neutral = engine.getNeutralPlayer();
        check("Blockade doubles 10 -> 20 and transfers to Neutral",
              first->wasExecuted() && neutral != nullptr &&
              home.territoryTroopsCount == 20 && home.territoryPlayer == neutral);
        check("Blockade updates both player territory lists",
              neutral != nullptr && !owns(josh, &home) && owns(*neutral, &home));

        Blockade* second = new Blockade();
        second->setContext(&josh, nullptr, &secondHome);
        issueAndExecute(engine, josh, second);
        check("Second Blockade reuses same Neutral player",
              second->wasExecuted() && engine.getNeutralPlayer() == neutral &&
              secondHome.territoryTroopsCount == 8 && owns(*neutral, &secondHome));

        Blockade* invalid = new Blockade();
        invalid->setContext(&josh, nullptr, &enemy);
        issueAndExecute(engine, josh, invalid);
        check("Blockading enemy territory is invalid",
              !invalid->wasExecuted() && enemy.territoryTroopsCount == 9 &&
              enemy.territoryPlayer == &joey);
    }

    // REQUIREMENT 4: Diplomatic peace blocks attacks in both directions.
    {
        section("7. NEGOTIATE: PROTECT BOTH PLAYERS");
        GameEngine engine;
        Player josh("Joshua"), joey("Joey");
        Territory home, enemy;
        assign(josh, home, "Manitoba", 10);
        assign(joey, enemy, "Ontario", 8);
        setBorders(home, {&enemy});
        setBorders(enemy, {&home});

        Negotiate* negotiate = new Negotiate();
        negotiate->setContext(&josh, nullptr, nullptr, 0, &joey);
        issueAndExecute(engine, josh, negotiate);
        check("Negotiate creates mutual peace",
              negotiate->wasExecuted() && josh.hasNegotiatedWith(&joey) &&
              joey.hasNegotiatedWith(&josh));

        Advance* blockedAdvance = new Advance();
        blockedAdvance->setContext(&josh, &home, &enemy, 3);
        issueAndExecute(engine, josh, blockedAdvance);
        Bomb* blockedBomb = new Bomb();
        blockedBomb->setContext(&joey, nullptr, &home);
        issueAndExecute(engine, joey, blockedBomb);
        check("Negotiation blocks Advance and Bomb; no armies changed",
              !blockedAdvance->wasExecuted() && !blockedBomb->wasExecuted() &&
              home.territoryTroopsCount == 10 && enemy.territoryTroopsCount == 8);

        Negotiate* invalid = new Negotiate();
        invalid->setContext(&josh, nullptr, nullptr, 0, &josh);
        issueAndExecute(engine, josh, invalid);
        check("Cannot negotiate with yourself", !invalid->wasExecuted());

        josh.resetTurnFlags();
        joey.resetTurnFlags();
        check("Diplomacy ends at next turn; Advance becomes valid",
              !josh.hasNegotiatedWith(&joey) && blockedAdvance->validate());
    }

    // REQUIREMENT 6: Card-created special orders issued by Player, then
    // executed individually by GameEngine::executeOrder(Order*).
    {
        section("8. CARDS -> PLAYER ORDER LIST -> GAMEENGINE");
        GameEngine engine;
        Deck deck(15);
        Player josh("Joshua"), joey("Joey");
        Territory source, friendly, enemy;
        assign(josh, source, "Manitoba", 12);
        assign(josh, friendly, "Quebec", 4);
        assign(joey, enemy, "Ontario", 8);
        setBorders(source, {&enemy});

        // Keep Card objects in Hand first; Card::play() moves each to Deck.
        josh.getHand()->addCard(new Card("bomb"));
        josh.getHand()->addCard(new Card("airlift"));
        josh.getHand()->addCard(new Card("blockade"));
        josh.getHand()->addCard(new Card("diplomacy"));

        // Capture all four card pointers BEFORE playing (playing removes them).
        Card* bombCard = josh.getHand()->getCard(0);
        Card* airliftCard = josh.getHand()->getCard(1);
        Card* blockadeCard = josh.getHand()->getCard(2);
        Card* diplomacyCard = josh.getHand()->getCard(3);

        bombCard->play(&josh, &deck, nullptr, &enemy);
        airliftCard->play(&josh, &deck, &source, &friendly, 3);
        blockadeCard->play(&josh, &deck, nullptr, &friendly);
        diplomacyCard->play(&josh, &deck, nullptr, nullptr, 0, &joey);

        OrdersList* list = josh.getOrdersList();
        check("Four cards consumed, four configured orders queued",
              josh.getHand()->size() == 0 && list->size() == 4 &&
              dynamic_cast<Bomb*>(list->getOrder(0)) != nullptr &&
              dynamic_cast<Airlift*>(list->getOrder(1)) != nullptr &&
              dynamic_cast<Blockade*>(list->getOrder(2)) != nullptr &&
              dynamic_cast<Negotiate*>(list->getOrder(3)) != nullptr);
        check("Playing a card does not execute the queued order",
              enemy.territoryTroopsCount == 8 &&
              source.territoryTroopsCount == 12 &&
              friendly.territoryTroopsCount == 4);

        // Execute in controlled order: Bomb, Airlift, Blockade, Negotiate.
        // Do not delete the orders manually: OrdersList owns them.
        for (int i = 0; i < list->size(); ++i) {
            engine.executeOrder(list->getOrder(i));
        }
        check("GameEngine executed all four card-generated orders",
              enemy.territoryTroopsCount == 4 &&
              source.territoryTroopsCount == 9 &&
              friendly.territoryTroopsCount == 14 &&
              friendly.territoryPlayer == engine.getNeutralPlayer() &&
              josh.hasNegotiatedWith(&joey));

        josh.setReinforcementPool(0);
        josh.getHand()->addCard(new Card("reinforcement"));
        Card* reinforcementCard = josh.getHand()->getCard(0);
        const int countBefore = list->size();
        reinforcementCard->play(&josh, &deck);
        check("Reinforcement card adds five to pool (not a Deploy order)",
              josh.getReinforcementPool() == 5 &&
              list->size() == countBefore && josh.getHand()->size() == 0);
    }

    section("FINAL RESULTS");
    std::cout << "PASSED: " << passed << "  FAILED: " << failed << '\n';
    std::cout << (failed == 0 ? "PART 4 DRIVER: PASS\n" :
                               "PART 4 DRIVER: FAIL\n");
    return failed == 0 ? 0 : 1;
}
