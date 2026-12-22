// COMP345 Assignment 3 - Joshua: runtime Strategy Pattern switching tests.
// Standalone driver. Does NOT implement teammates' computer strategies.
#include "Player.h"
#include "PlayerStrategies.h"
#include "Map.h"
#include "Orders.h"
#include "Cards.h"

#include <algorithm>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace Warzone;

namespace {
int passed = 0;
int failed = 0;

void check(bool condition, const std::string& description) {
    std::cout << (condition ? "PASS: " : "FAIL: ") << description << '\n';
    if (condition) ++passed;
    else ++failed;
}

// Temporarily feed a Human strategy automated answers. Restores standard input.
class ScriptedInput {
    std::istringstream script;
    std::streambuf* oldBuffer;
    std::ios::iostate oldState;
public:
    explicit ScriptedInput(const std::string& answers)
        : script(answers), oldBuffer(std::cin.rdbuf()), oldState(std::cin.rdstate()) {
        std::cin.clear();
        std::cin.rdbuf(script.rdbuf());
    }
    ~ScriptedInput() {
        std::cin.rdbuf(oldBuffer);
        std::cin.clear(oldState);
    }
    ScriptedInput(const ScriptedInput&) = delete;
    ScriptedInput& operator=(const ScriptedInput&) = delete;
};

// Test-only autonomous strategy, not the official Aggressive strategy.
// Uses the exact PlayerStrategy API that the team agreed upon.
class TestAutonomousStrategy : public PlayerStrategy {
public:
    static int liveInstances;
    TestAutonomousStrategy() { ++liveInstances; }
    TestAutonomousStrategy(const TestAutonomousStrategy& other)
        : PlayerStrategy(other) { ++liveInstances; }
    TestAutonomousStrategy& operator=(const TestAutonomousStrategy& other) {
        if (this != &other) PlayerStrategy::operator=(other);
        return *this;
    }
    ~TestAutonomousStrategy() override { --liveInstances; }

    bool issueOrder(Player* player) override {
        if (!player) return false;
        std::vector<Territory*> owned = toDefend(player);
        // Choose the first adjacent friendly pair with spare armies, without input.
        for (Territory* source : owned) {
            if (!source || source->territoryTroopsCount <= 2 ||
                !source->territoryBordersArray) continue;
            for (int i = 0; i < source->territoryBordersCount; ++i) {
                Territory* target = source->territoryBordersArray[i];
                if (target && target != source && target->territoryPlayer == player) {
                    Advance* order = new Advance();
                    order->setContext(player, source, target, 2);
                    player->issueOrder(order);
                    return true;
                }
            }
        }
        return false;
    }

    std::vector<Territory*> toDefend(Player* player) override {
        std::vector<Territory*> result;
        if (!player) return result;
        for (Territory* t : player->getTerritories())
            if (t && t->territoryPlayer == player) result.push_back(t);
        return result;
    }

    std::vector<Territory*> toAttack(Player* player) override {
        std::vector<Territory*> result;
        for (Territory* source : toDefend(player)) {
            if (!source->territoryBordersArray) continue;
            for (int i = 0; i < source->territoryBordersCount; ++i) {
                Territory* target = source->territoryBordersArray[i];
                if (target && target->territoryPlayer != player &&
                    std::find(result.begin(), result.end(), target) == result.end())
                    result.push_back(target);
            }
        }
        return result;
    }

    PlayerStrategy* clone() const override { return new TestAutonomousStrategy(*this); }
    const char* getName() const override { return "TestAutonomous"; }
};
int TestAutonomousStrategy::liveInstances = 0;
} // namespace

int main() {
    std::cout << "========================================\n"
              << " COMP345 ASSIGNMENT 3: STRATEGY SWITCH\n"
              << "========================================\n";

    {
        Player human("Joshua");
        Player opponent("Opponent");
        Territory a, b, c;
        a.territoryName = "A";
        b.territoryName = "B";
        c.territoryName = "C";
        a.territoryTroopsCount = 5;
        b.territoryTroopsCount = 1;
        c.territoryTroopsCount = 4;
        a.territoryUpdatePlayer(&human);
        b.territoryUpdatePlayer(&human);
        c.territoryUpdatePlayer(&opponent);
        human.addTerritory(&a);
        human.addTerritory(&b);
        opponent.addTerritory(&c);
        a.territoryBordersCount = 2;
        a.territoryBordersArray = new Territory*[2]{&b, &c};
        b.territoryBordersCount = 1;
        b.territoryBordersArray = new Territory*[1]{&a};
        c.territoryBordersCount = 1;
        c.territoryBordersArray = new Territory*[1]{&a};

        human.setStrategy(new HumanPlayerStrategy());
        check(human.getStrategy() &&
              std::string(human.getStrategy()->getName()) == "Human",
              "Human strategy attached");

        human.setReinforcementPool(3);
        {
            // Human Deploy: territory A = 1, armies = 3.
            ScriptedInput answers("1\n3\n");
            check(human.issueOrder() && human.getOrdersList()->size() == 1 &&
                  dynamic_cast<Deploy*>(human.getOrdersList()->getOrder(0)) != nullptr,
                  "Human interactively queues a Deploy order");
        }

        Player* originalAddress = &human;
        const std::size_t territoryCount = human.getTerritories().size();
        Hand* originalHand = human.getHand();
        OrdersList* originalOrders = human.getOrdersList();
        human.setStrategy(new TestAutonomousStrategy());
        check(&human == originalAddress && human.getTerritories().size() == territoryCount &&
              human.getHand() == originalHand && human.getOrdersList() == originalOrders,
              "Switching preserves Player identity, territories, Hand and OrdersList");
        check(human.getStrategy() &&
              std::string(human.getStrategy()->getName()) == "TestAutonomous" &&
              TestAutonomousStrategy::liveInstances == 1,
              "Autonomous strategy attached after replacing Human");

        const int beforeAuto = human.getOrdersList()->size();
        // No ScriptedInput is installed here: autonomous execution must not ask questions.
        bool issued = human.issueOrder();
        Order* autonomousOrder = human.getOrdersList()->getOrder(beforeAuto);
        check(issued && human.getOrdersList()->size() == beforeAuto + 1 &&
              dynamic_cast<Advance*>(autonomousOrder) != nullptr,
              "Autonomous strategy queues an Advance without user input");
        const auto defense = human.toDefend();
        const auto attack = human.toAttack();
        check(defense.size() == 2 && attack.size() == 1 && attack[0] == &c,
              "Player toDefend/toAttack delegate to the autonomous strategy");

        Order* deploy = human.getOrdersList()->getOrder(0);
        bool validOrders = deploy && deploy->validate() &&
                           autonomousOrder && autonomousOrder->validate();
        if (validOrders) {
            deploy->execute();
            autonomousOrder->execute();
        }
        check(validOrders && deploy->wasExecuted() && autonomousOrder->wasExecuted() &&
              a.territoryTroopsCount == 6 && b.territoryTroopsCount == 3,
              "Orders survive strategy replacement and execute successfully");

        Player copied(human);
        check(copied.getStrategy() && copied.getStrategy() != human.getStrategy() &&
              std::string(copied.getStrategy()->getName()) == "TestAutonomous",
              "Copy constructor clones concrete strategy");

        Player assigned("Assigned");
        assigned = human;
        check(assigned.getStrategy() && assigned.getStrategy() != human.getStrategy() &&
              std::string(assigned.getStrategy()->getName()) == "TestAutonomous",
              "Assignment operator clones concrete strategy");

        check(TestAutonomousStrategy::liveInstances == 3,
              "Three separate autonomous strategies exist after copying");

        human.setStrategy(new HumanPlayerStrategy());
        {
            // Human explicitly chooses Finish (option 3).
            ScriptedInput answers("3\n");
            check(human.getStrategy() &&
                  std::string(human.getStrategy()->getName()) == "Human" &&
                  !human.issueOrder(),
                  "Switch back to Human and finish issuing interactively");
        }
        check(TestAutonomousStrategy::liveInstances == 2,
              "Replacing autonomous strategy destroys its previous instance");

        human.setStrategy(nullptr);
        check(human.getStrategy() == nullptr && !human.issueOrder() &&
              human.toDefend().empty() && human.toAttack().empty(),
              "Null strategy is handled safely");
    }

    check(TestAutonomousStrategy::liveInstances == 0,
          "All copied autonomous strategies are destroyed at scope exit");
    std::cout << "\n========================================\n"
              << " RESULTS: " << passed << " passed, " << failed << " failed\n"
              << "========================================\n";
    return failed == 0 ? 0 : 1;
}
