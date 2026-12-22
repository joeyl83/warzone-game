// COMP345 Assignment 3 - Joshua's Strategy Pattern smoke and Advance tests.
// Compile this driver separately; do not link another file containing main().
#include "Player.h"
#include "PlayerStrategies.h"
#include "Map.h"
#include "Orders.h"

#include <iostream>
#include <string>
#include <vector>

using namespace Warzone;

static bool check(bool condition, const std::string& message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        return false;
    }
    std::cout << "PASS: " << message << '\n';
    return true;
}

int main() {
    std::cout << "================================\n"
              << " COMP345 ASSIGNMENT 3 SMOKE TEST\n"
              << "================================\n\n";

    // Test 1: Attach the Human strategy.
    std::cout << "TEST 1: Human Strategy Attachment\n";
    Player human("Joshua");
    human.setStrategy(new HumanPlayerStrategy());
    if (!check(human.getStrategy() != nullptr &&
               std::string(human.getStrategy()->getName()) == "Human",
               "Human strategy attached")) return 1;

    // Test 2: Distribute real map territories.
    std::cout << "\nTEST 2: Map Loading\n";
    Player opponent("Opponent");
    Map map;
    if (!check(map.mapLoader("maps/valid.map") && map.validate(),
               "Map loaded and validated")) return 1;
    std::vector<Player*> players{&human, &opponent};
    map.distributeMap(players);
    std::cout << "Human territories: " << human.getTerritories().size()
              << " | Opponent territories: " << opponent.getTerritories().size() << '\n';
    if (!check(!human.getTerritories().empty(), "Human owns territories")) return 1;

    // Test 3: Player delegates both territory queries.
    std::cout << "\nTEST 3: toDefend() and toAttack()\n";
    const auto defend = human.toDefend();
    const auto attack = human.toAttack();
    std::cout << "To defend: " << defend.size()
              << " | To attack: " << attack.size() << '\n';
    if (!check(!defend.empty(), "Human can select owned territories")) return 1;

    // Test 4: Issue a real Deploy order using interactive input.
    std::cout << "\nTEST 4: Human Deploy Order\n";
    human.setReinforcementPool(5);
    human.resetIssuingState();
    const int beforeDeploy = human.getOrdersList()->size();
    std::cout << "Choose a territory and deploy all 5 armies when prompted.\n";
    const bool deployed = human.issueOrder();
    if (!check(deployed && human.getOrdersList()->size() == beforeDeploy + 1,
               "A Deploy order was queued")) return 1;
    if (!check(dynamic_cast<Deploy*>(human.getOrdersList()->getOrder(beforeDeploy)) != nullptr,
               "The queued order is a Deploy")) return 1;

    // Test 5: Issue an Advance after the reinforcement pool is exhausted.
    // Deploy is still queued, not executed. Give owned territories enough
    // actual armies for a legal Advance independent of the Deploy order.
    std::cout << "\nTEST 5: Human Advance Order\n";
    human.setReinforcementPool(0);
    human.resetIssuingState();
    for (Territory* territory : human.getTerritories()) {
        if (territory != nullptr && territory->territoryPlayer == &human) {
            territory->territoryTroopsCount = 10;
        }
    }
    std::cout << "Reinforcement pool: " << human.getReinforcementPool() << '\n';
    std::cout << "Owned territories have 10 armies each for this test.\n"
              << "Choose ADVANCE (not End Turn/card), an owned source,\n"
              << "an adjacent target, and a positive army count below 10.\n";
    const int beforeAdvance = human.getOrdersList()->size();
    const bool advanced = human.issueOrder();
    if (!check(advanced && human.getOrdersList()->size() == beforeAdvance + 1,
               "An order was queued after choosing Advance")) return 1;

    Order* queued = human.getOrdersList()->getOrder(beforeAdvance);
    Advance* advanceOrder = dynamic_cast<Advance*>(queued);
    if (!check(advanceOrder != nullptr,
               "The new order is specifically an Advance")) return 1;

    // An Advance's validate() checks map adjacency, ownership and armies.
    // If validation fails, inspect the chosen source/target and amount.
    if (!check(advanceOrder->validate(),
               "The Advance order meets the game rules")) return 1;

    // Test 6: Player copy constructor clones its strategy.
    std::cout << "\nTEST 6: Copy Constructor\n";
    Player copied(human);
    if (!check(copied.getStrategy() != nullptr &&
               copied.getStrategy() != human.getStrategy() &&
               std::string(copied.getStrategy()->getName()) == "Human",
               "Copy constructor deep-copies the strategy")) return 1;

    // Test 7: Player assignment also clones its strategy.
    std::cout << "\nTEST 7: Assignment Operator\n";
    Player assigned("Assigned Player");
    assigned = human;
    if (!check(assigned.getStrategy() != nullptr &&
               assigned.getStrategy() != human.getStrategy() &&
               std::string(assigned.getStrategy()->getName()) == "Human",
               "Assignment operator deep-copies the strategy")) return 1;

    // Test 8: Replace the Human strategy and confirm it is still usable.
    // Do not compare the new pointer to the deleted old pointer: the allocator
    // is allowed to reuse an address.
    std::cout << "\nTEST 8: Strategy Replacement\n";
    human.setStrategy(new HumanPlayerStrategy());
    if (!check(human.getStrategy() != nullptr &&
               std::string(human.getStrategy()->getName()) == "Human",
               "Strategy was replaced successfully")) return 1;

    std::cout << "\n================================\n"
              << " ALL 8 SMOKE TESTS PASSED\n"
              << "================================\n";
    return 0;
}
