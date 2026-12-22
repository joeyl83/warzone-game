// COMP345 Assignment 3 - Joshua: Order execution regression driver
// Tests actual Order::execute() effects after a Player queues an Order.
// Uses the existing Player, Territory, Orders, Cards and PlayerStrategy APIs.
// No interactive input is necessary: one Human test uses scripted input.

#include "Player.h"
#include "PlayerStrategies.h"
#include "Map.h"
#include "Orders.h"
#include "Cards.h"

#include <algorithm>
#include <cstdlib>
#include <initializer_list>
#include <iostream>
#include <sstream>
#include <string>

using namespace Warzone;

namespace {

int testsPassed = 0;
int testsFailed = 0;

void check(bool passed, const std::string& title) {
    std::cout << (passed ? "PASS: " : "FAIL: ") << title << '\n';
    if (passed) ++testsPassed;
    else ++testsFailed;
}

bool owns(const Player& player, const Territory* territory) {
    const std::vector<Territory*> list = player.getTerritories();
    return std::find(list.begin(), list.end(), territory) != list.end();
}

void connect(Territory& from, std::initializer_list<Territory*> borders) {
    from.territoryBordersCount = static_cast<int>(borders.size());
    from.territoryBordersArray = new Territory*[borders.size()];
    int i = 0;
    for (Territory* neighbor : borders) {
        from.territoryBordersArray[i++] = neighbor;
    }
}

void assign(Player& player, Territory& territory) {
    territory.territoryUpdatePlayer(&player);
    player.addTerritory(&territory);
}

// A and C are connected; A and B are connected; C and D are connected.
// E is deliberately isolated to demonstrate nonadjacent Airlift.
// Territory destructors delete their own border arrays, not neighboring objects.
struct Battlefield {
    Player josh;
    Player opponent;
    Player neutral;
    Territory a, b, c, d, e;

    Battlefield() : josh("Joshua"), opponent("Opponent"), neutral("Neutral") {
        a.territoryName = "A"; a.territoryTroopsCount = 15;
        b.territoryName = "B"; b.territoryTroopsCount = 11;
        c.territoryName = "C"; c.territoryTroopsCount = 7;
        d.territoryName = "D"; d.territoryTroopsCount = 8;
        e.territoryName = "E"; e.territoryTroopsCount = 4;

        assign(josh, a);
        assign(opponent, b);
        assign(josh, c);
        assign(opponent, d);
        assign(josh, e);

        connect(a, {&c, &b});
        connect(b, {&a});
        connect(c, {&a, &d});
        connect(d, {&c});
    }
};

// OrdersList takes ownership of the returned pointer.
template <typename T>
T* queue(Player& player, Territory* source, Territory* target,
         int armyCount = 0, Player* targetPlayer = nullptr) {
    T* order = new T();
    order->setContext(&player, source, target, armyCount, targetPlayer);
    player.issueOrder(order);
    return order;
}

bool executeOnlyOrder(Player& player) {
    OrdersList* orders = player.getOrdersList();
    if (orders == nullptr || orders->size() != 1) return false;
    Order* order = orders->getOrder(0);
    if (order == nullptr || !order->validate()) return false;
    order->execute();
    return order->wasExecuted();
}

Card* findCard(Hand* hand, const std::string& type) {
    if (hand == nullptr) return nullptr;
    for (int i = 0; i < hand->size(); ++i) {
        Card* card = hand->getCard(i);
        if (card != nullptr && card->getType() == type) return card;
    }
    return nullptr;
}

int findCardIndex(Hand* hand, const std::string& type) {
    if (hand == nullptr) return -1;
    for (int i = 0; i < hand->size(); ++i) {
        Card* card = hand->getCard(i);
        if (card != nullptr && card->getType() == type) return i;
    }
    return -1;
}

// The five-card Deck contains one of each type. Drawing all five puts one of
// each into Hand. Do not manually add a card that the Deck still owns.
bool giveFiveCards(Deck& deck, Player& player) {
    player.setDeck(&deck);  // Deck remains non-owning in Player.
    for (int i = 0; i < 5; ++i) {
        if (deck.draw(player.getHand()) == nullptr) return false;
    }
    return player.getHand()->size() == 5;
}

// Redirects console input only within an automated Human issueOrder test.
class ScriptedInput {
    std::istringstream script;
    std::streambuf* original;
public:
    explicit ScriptedInput(const std::string& responses)
        : script(responses), original(std::cin.rdbuf()) {
        std::cin.rdbuf(script.rdbuf());
        std::cin.clear();
    }
    ~ScriptedInput() {
        std::cin.rdbuf(original);
        std::cin.clear();
    }
    ScriptedInput(const ScriptedInput&) = delete;
    ScriptedInput& operator=(const ScriptedInput&) = delete;
};

void testDeploy() {
    std::cout << "\nTEST 1: Deploy execution\n";
    Battlefield f;
    f.josh.setReinforcementPool(5);
    bool reserved = f.josh.reserveReinforcements(3);
    queue<Deploy>(f.josh, nullptr, &f.a, 3);
    bool executed = executeOnlyOrder(f.josh);
    check(reserved && executed && f.a.territoryTroopsCount == 18 &&
          f.josh.getReinforcementPool() == 2,
          "Deploy adds 3 armies to A; pool retains 2");
}

void testFriendlyAdvance() {
    std::cout << "\nTEST 2: Friendly Advance execution\n";
    Battlefield f;
    queue<Advance>(f.josh, &f.a, &f.c, 4);
    bool executed = executeOnlyOrder(f.josh);
    check(executed && f.a.territoryTroopsCount == 11 &&
          f.c.territoryTroopsCount == 11 && f.c.territoryPlayer == &f.josh,
          "Advance moves 4 armies from A to friendly C");
}

void testGuaranteedConquest() {
    std::cout << "\nTEST 3: Enemy Advance and territory conquest\n";
    Battlefield f;
    // No defenders: verifies conquest mechanics deterministically, not battle odds.
    f.b.territoryTroopsCount = 0;
    queue<Advance>(f.josh, &f.a, &f.b, 5);
    bool executed = executeOnlyOrder(f.josh);
    check(executed && f.a.territoryTroopsCount == 10 &&
          f.b.territoryTroopsCount == 5 && f.b.territoryPlayer == &f.josh &&
          owns(f.josh, &f.b) && !owns(f.opponent, &f.b) &&
          f.josh.hasConqueredThisTurn(),
          "Conquest transfers ownership, surviving armies and conquest flag");
}

void testRandomBattleInvariants() {
    std::cout << "\nTEST 4: Random enemy battle invariants\n";
    Battlefield f;
    std::srand(345);
    queue<Advance>(f.josh, &f.a, &f.b, 5);
    const bool executed = executeOnlyOrder(f.josh);
    const bool captured = (f.b.territoryPlayer == &f.josh);
    const bool ownershipConsistent = captured
        ? (owns(f.josh, &f.b) && !owns(f.opponent, &f.b) && f.josh.hasConqueredThisTurn())
        : (owns(f.opponent, &f.b) && !owns(f.josh, &f.b));
    check(executed && f.a.territoryTroopsCount == 10 &&
          f.b.territoryTroopsCount >= 0 && ownershipConsistent,
          "Combat executes; source army count and ownership stay consistent");
}

void testBomb() {
    std::cout << "\nTEST 5: Bomb execution\n";
    Battlefield f;
    queue<Bomb>(f.josh, nullptr, &f.b);
    bool executed = executeOnlyOrder(f.josh);
    check(executed && f.b.territoryTroopsCount == 5 &&
          f.b.territoryPlayer == &f.opponent,
          "Bomb reduces 11 defending armies to 5 (integer division)");
}

void testBlockade() {
    std::cout << "\nTEST 6: Blockade execution\n";
    Battlefield f;
    Blockade* order = queue<Blockade>(f.josh, nullptr, &f.a);
    order->setNeutralPlayer(&f.neutral); // Required by Orders.cpp::validate().
    bool executed = executeOnlyOrder(f.josh);
    check(executed && f.a.territoryTroopsCount == 30 &&
          f.a.territoryPlayer == &f.neutral && owns(f.neutral, &f.a) &&
          !owns(f.josh, &f.a),
          "Blockade doubles armies and transfers A to Neutral");
}

void testAirlift() {
    std::cout << "\nTEST 7: Airlift execution (nonadjacent territories)\n";
    Battlefield f;
    queue<Airlift>(f.josh, &f.a, &f.e, 4);
    bool executed = executeOnlyOrder(f.josh);
    check(executed && f.a.territoryTroopsCount == 11 &&
          f.e.territoryTroopsCount == 8 && f.e.territoryPlayer == &f.josh,
          "Airlift moves 4 armies from A to nonadjacent friendly E");
}

void testDiplomacy() {
    std::cout << "\nTEST 8: Diplomacy execution and blocked attacks\n";
    Battlefield f;
    queue<Negotiate>(f.josh, nullptr, nullptr, 0, &f.opponent);
    const bool executed = executeOnlyOrder(f.josh);
    Bomb bomb;
    bomb.setContext(&f.josh, nullptr, &f.b);
    Advance attack;
    attack.setContext(&f.josh, &f.a, &f.b, 2);
    const bool blocked = !bomb.validate() && !attack.validate();
    f.josh.resetTurnFlags();
    f.opponent.resetTurnFlags();
    const bool allowedNextTurn = bomb.validate() && attack.validate();
    check(executed && f.josh.hasNegotiatedWith(&f.opponent) == false &&
          !f.opponent.hasNegotiatedWith(&f.josh) && blocked && allowedNextTurn,
          "Negotiation blocks attacks and clears on the next turn");
}

void testInvalidOrder() {
    std::cout << "\nTEST 9: Invalid order never changes troops\n";
    Battlefield f;
    Advance* order = queue<Advance>(f.josh, &f.a, &f.b, 15);
    const bool invalid = !order->validate(); // Must leave one army in A.
    order->execute();
    check(invalid && !order->wasExecuted() &&
          f.a.territoryTroopsCount == 15 && f.b.territoryTroopsCount == 11,
          "Invalid Advance is rejected without changing the game state");
}

void testAllCardExecution() {
    std::cout << "\nTEST 10: Card::play -> queued Order -> execution\n";
    {
        Battlefield f;
        Deck deck(5);
        const bool ready = giveFiveCards(deck, f.josh);
        Card* card = findCard(f.josh.getHand(), "bomb");
        if (card) card->play(&f.josh, &deck, nullptr, &f.b);
        const bool executed = executeOnlyOrder(f.josh);
        check(ready && card != nullptr && executed && f.b.territoryTroopsCount == 5 &&
              f.josh.getHand()->size() == 4, "Bomb card creates and executes Bomb order");
    }
    {
        Battlefield f;
        Deck deck(5);
        const bool ready = giveFiveCards(deck, f.josh);
        Card* card = findCard(f.josh.getHand(), "blockade");
        if (card) card->play(&f.josh, &deck, nullptr, &f.a);
        Order* created = f.josh.getOrdersList()->getOrder(0);
        if (created) created->setNeutralPlayer(&f.neutral);
        const bool executed = executeOnlyOrder(f.josh);
        check(ready && card != nullptr && executed && f.a.territoryTroopsCount == 30 &&
              f.a.territoryPlayer == &f.neutral, "Blockade card executes after Neutral context is set");
    }
    {
        Battlefield f;
        Deck deck(5);
        const bool ready = giveFiveCards(deck, f.josh);
        Card* card = findCard(f.josh.getHand(), "airlift");
        if (card) card->play(&f.josh, &deck, &f.a, &f.e, 3);
        const bool executed = executeOnlyOrder(f.josh);
        check(ready && card != nullptr && executed && f.a.territoryTroopsCount == 12 &&
              f.e.territoryTroopsCount == 7, "Airlift card creates and executes Airlift order");
    }
    {
        Battlefield f;
        Deck deck(5);
        const bool ready = giveFiveCards(deck, f.josh);
        Card* card = findCard(f.josh.getHand(), "diplomacy");
        if (card) card->play(&f.josh, &deck, nullptr, nullptr, 0, &f.opponent);
        const bool executed = executeOnlyOrder(f.josh);
        check(ready && card != nullptr && executed &&
              f.josh.hasNegotiatedWith(&f.opponent) &&
              f.opponent.hasNegotiatedWith(&f.josh),
              "Diplomacy card creates and executes Negotiate order");
    }
    {
        Battlefield f;
        Deck deck(5);
        const bool ready = giveFiveCards(deck, f.josh);
        Card* card = findCard(f.josh.getHand(), "reinforcement");
        if (card) card->play(&f.josh, &deck);
        const bool consumed = f.josh.getHand()->size() == 4;
        const bool correctPool = f.josh.getReinforcementPool() == 5 &&
                                 f.josh.getOrdersList()->size() == 0;
        const bool reserved = f.josh.reserveReinforcements(5);
        queue<Deploy>(f.josh, nullptr, &f.a, 5);
        const bool executed = executeOnlyOrder(f.josh);
        check(ready && card != nullptr && consumed && correctPool && reserved &&
              executed && f.a.territoryTroopsCount == 20,
              "Reinforcement card adds pool armies, then Deploy executes");
    }
}

void testHumanStrategyThroughExecution() {
    std::cout << "\nTEST 11: HumanPlayerStrategy -> queued Order -> execution\n";
    {
        Battlefield f;
        f.josh.setStrategy(new HumanPlayerStrategy());
        f.josh.setReinforcementPool(5);
        bool issued = false;
        {
            ScriptedInput input("1\n3\n"); // A, then 3 armies.
            issued = f.josh.issueOrder();
        }
        const bool executed = executeOnlyOrder(f.josh);
        check(issued && executed && f.a.territoryTroopsCount == 18 &&
              f.josh.getReinforcementPool() == 2,
              "Human Deploy selection creates an Order that executes correctly");
    }
    {
        Battlefield f;
        f.josh.setStrategy(new HumanPlayerStrategy());
        bool issued = false;
        {
            // Menu 1=Advance, source 1=A, destination 1=C, amount 2.
            ScriptedInput input("1\n1\n1\n2\n");
            issued = f.josh.issueOrder();
        }
        const bool executed = executeOnlyOrder(f.josh);
        check(issued && executed && f.a.territoryTroopsCount == 13 &&
              f.c.territoryTroopsCount == 9,
              "Human Advance selection creates an Order that executes correctly");
    }
    {
        Battlefield f;
        Deck deck(5);
        const bool ready = giveFiveCards(deck, f.josh);
        f.josh.setStrategy(new HumanPlayerStrategy());
        const int bombIndex = findCardIndex(f.josh.getHand(), "bomb");
        bool issued = false;
        if (bombIndex >= 0) {
            // Menu 2=card, specific card index, target 1=B.
            const std::string choices = "2\n" + std::to_string(bombIndex + 1) + "\n1\n";
            ScriptedInput input(choices);
            issued = f.josh.issueOrder();
        }
        const bool executed = executeOnlyOrder(f.josh);
        check(ready && bombIndex >= 0 && issued && executed &&
              f.b.territoryTroopsCount == 5,
              "Human card selection creates Bomb order that executes correctly");
    }
}

} // unnamed namespace

int main() {
    std::cout << "========================================\n"
              << " COMP345 ASSIGNMENT 3: ORDER EXECUTION\n"
              << "========================================\n";

    testDeploy();
    testFriendlyAdvance();
    testGuaranteedConquest();
    testRandomBattleInvariants();
    testBomb();
    testBlockade();
    testAirlift();
    testDiplomacy();
    testInvalidOrder();
    testAllCardExecution();
    testHumanStrategyThroughExecution();

    std::cout << "\n========================================\n"
              << " RESULTS: " << testsPassed << " passed, " << testsFailed << " failed\n"
              << "========================================\n";
    return testsFailed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
