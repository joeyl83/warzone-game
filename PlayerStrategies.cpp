#include "PlayerStrategies.h"

#include "Cards.h"
#include "Map.h"
#include "Orders.h"
#include "Player.h"

#include <algorithm>
#include <iostream>
#include <sstream>
#include <string>
#include <stack>

namespace Warzone {

PlayerStrategy::PlayerStrategy() = default;
// Stateless strategies have nothing to reset.
void PlayerStrategy::resetForTurn() {
}
PlayerStrategy::PlayerStrategy(const PlayerStrategy& other) = default;
PlayerStrategy& PlayerStrategy::operator=(const PlayerStrategy& other) = default;
PlayerStrategy::~PlayerStrategy() = default;

std::ostream& operator<<(std::ostream& out, const PlayerStrategy& strategy) {
    return out << strategy.getName();
}

HumanPlayerStrategy::HumanPlayerStrategy() = default;
HumanPlayerStrategy::HumanPlayerStrategy(const HumanPlayerStrategy& other)
    : PlayerStrategy(other) {}
HumanPlayerStrategy& HumanPlayerStrategy::operator=(const HumanPlayerStrategy& other) {
    if (this != &other) {
        PlayerStrategy::operator=(other);
    }
    return *this;
}
HumanPlayerStrategy::~HumanPlayerStrategy() = default;

PlayerStrategy* HumanPlayerStrategy::clone() const {
    return new HumanPlayerStrategy(*this);
}

const char* HumanPlayerStrategy::getName() const {
    return "Human";
}

namespace {

// Read one whole-line integer; -1 means that input was closed (EOF).
int askNumber(const std::string& question, int minValue, int maxValue) {
    while (true) {
        std::cout << question << " [" << minValue << "-" << maxValue << "]: ";
        std::string line;
        if (!std::getline(std::cin, line)) {
            return -1;
        }
        std::istringstream input(line);
        int number = 0;
        char extra = '\0';
        if ((input >> number) && !(input >> extra) &&
            number >= minValue && number <= maxValue) {
            return number;
        }
        std::cout << "Invalid selection. Try again.\n";
    }
}

// Allow a person to pick a territory without copying or owning it.
Territory* askTerritory(const std::vector<Territory*>& choices,
                       const std::string& heading) {
    if (choices.empty()) {
        std::cout << "No territories available for " << heading << ".\n";
        return nullptr;
    }
    std::cout << "\n" << heading << ":\n";
    for (std::size_t i = 0; i < choices.size(); ++i) {
        const Territory* t = choices[i];
        std::cout << "  " << (i + 1) << ". " << t->territoryName
                  << " (armies: " << t->territoryTroopsCount << ")\n";
    }
    int selection = askNumber("Choose a territory", 1,
                              static_cast<int>(choices.size()));
    return selection == -1 ? nullptr : choices[static_cast<std::size_t>(selection - 1)];
}

bool isAdjacent(const Territory* source, const Territory* target) {
    if (source == nullptr || target == nullptr ||
        source->territoryBordersArray == nullptr) {
        return false;
    }
    for (int i = 0; i < source->territoryBordersCount; ++i) {
        if (source->territoryBordersArray[i] == target) {
            return true;
        }
    }
    return false;
}


// Play exactly one selected card using the existing A2 Card::play() routine.
// Card::play creates the Order, removes the Card from Hand and returns it
// to Deck. This helper must NOT add another Order or delete the Card.
bool issueHumanCard(Player* player,
                    const std::vector<Territory*>& owned,
                    const std::vector<Territory*>& attackable) {
    if (player == nullptr || player->getHand() == nullptr ||
        player->getOrdersList() == nullptr || player->getDeck() == nullptr) {
        std::cout << "Cannot play cards: Hand, OrdersList or Deck is unavailable.\n";
        return false;
    }

    Hand* hand = player->getHand();
    const int cardCount = hand->size();
    if (cardCount == 0) {
        std::cout << "Your Hand is empty.\n";
        return false;
    }

    std::cout << "\nCards in your Hand:\n";
    for (int i = 0; i < cardCount; ++i) {
        Card* candidate = hand->getCard(i);
        std::cout << "  " << (i + 1) << ". "
                  << (candidate ? candidate->getType() : "invalid card") << '\n';
    }
    const int selection = askNumber("Choose a card", 1, cardCount);
    if (selection == -1) return false;

    Card* card = hand->getCard(selection - 1);
    if (card == nullptr) return false;

    const std::string type = card->getType();
    Territory* source = nullptr;
    Territory* target = nullptr;
    Player* opponent = nullptr;
    int amount = 0;

    if (type == "bomb") {
        // A bomb targets an adjacent enemy territory, respecting diplomacy.
        std::vector<Territory*> validTargets;
        for (Territory* candidate : attackable) {
            if (candidate != nullptr && candidate->territoryPlayer != nullptr &&
                !player->hasNegotiatedWith(candidate->territoryPlayer)) {
                validTargets.push_back(candidate);
            }
        }
        target = askTerritory(validTargets, "Bomb target (adjacent enemy)");
        if (target == nullptr) return false;
    }
    else if (type == "blockade") {
        // A blockade may target a territory owned by this Player.
        target = askTerritory(owned, "Blockade target (owned territory)");
        if (target == nullptr) return false;
    }
    else if (type == "airlift") {
        // Airlift travels between owned territories, adjacency not required.
        std::vector<Territory*> sources;
        for (Territory* candidate : owned) {
            if (candidate != nullptr && candidate->territoryTroopsCount >= 2) {
                sources.push_back(candidate);
            }
        }
        source = askTerritory(sources, "Airlift source (leave one army)");
        if (source == nullptr) return false;

        std::vector<Territory*> targets;
        for (Territory* candidate : owned) {
            if (candidate != source) targets.push_back(candidate);
        }
        target = askTerritory(targets, "Airlift destination (owned territory)");
        if (target == nullptr) return false;

        amount = askNumber("Armies to airlift", 1,
                           source->territoryTroopsCount - 1);
        if (amount == -1) return false;
    }
    else if (type == "diplomacy") {
        // The current Player API does not expose every player in GameEngine.
        // Offer the distinct opposing owners visible along our borders.
        std::vector<Player*> opponents;
        for (Territory* candidate : attackable) {
            Player* other = candidate ? candidate->territoryPlayer : nullptr;
            if (other != nullptr && other != player &&
                std::find(opponents.begin(), opponents.end(), other) == opponents.end()) {
                opponents.push_back(other);
            }
        }
        if (opponents.empty()) {
            std::cout << "No neighboring opponent available for Diplomacy.\n";
            return false;
        }
        std::cout << "\nDiplomacy target player:\n";
        for (std::size_t i = 0; i < opponents.size(); ++i) {
            std::cout << "  " << (i + 1) << ". "
                      << opponents[i]->getName() << '\n';
        }
        const int otherChoice = askNumber("Choose a player", 1,
                                          static_cast<int>(opponents.size()));
        if (otherChoice == -1) return false;
        opponent = opponents[static_cast<std::size_t>(otherChoice - 1)];
    }
    else if (type == "reinforcement") {
        // Card::play adds five armies to the pool. On the NEXT issueOrder()
        // call, Deploy is mandatory again until the pool is empty.
    }
    else {
        std::cout << "Unsupported card type: " << type << '\n';
        return false;
    }

    const int beforeOrders = player->getOrdersList()->size();
    const int beforeCards = hand->size();
    const int beforePool = player->getReinforcementPool();

    card->play(player, player->getDeck(), source, target, amount, opponent);

    // Never dereference 'card' here: Card::play transfers it back to Deck.
    const bool cardConsumed = hand->size() == beforeCards - 1;
    const bool correctEffect = (type == "reinforcement")
        ? (player->getReinforcementPool() == beforePool + 5 &&
           player->getOrdersList()->size() == beforeOrders)
        : (player->getOrdersList()->size() == beforeOrders + 1);

    if (cardConsumed && correctEffect) {
        std::cout << "Card played successfully: " << type << "\n";
        return true;
    }
    std::cout << "Card play did not produce the expected result.\n";
    return false;
}

} // unnamed namespace

// Human defense candidates are the territories actually owned by this Player.
// Player::issueOrder() invokes this through the Strategy interface.
std::vector<Territory*> HumanPlayerStrategy::toDefend(Player* player) {
    std::vector<Territory*> owned;
    if (player == nullptr) {
        return owned;
    }
    for (Territory* territory : player->getTerritories()) {
        if (territory != nullptr && territory->territoryPlayer == player) {
            owned.push_back(territory);
        }
    }
    return owned;
}

// Human attack candidates are adjacent territories not owned by this Player.
std::vector<Territory*> HumanPlayerStrategy::toAttack(Player* player) {
    std::vector<Territory*> result;
    if (player == nullptr) {
        return result;
    }
    for (Territory* owned : toDefend(player)) {
        if (owned->territoryBordersArray == nullptr) {
            continue;
        }
        for (int i = 0; i < owned->territoryBordersCount; ++i) {
            Territory* candidate = owned->territoryBordersArray[i];
            if (candidate != nullptr && candidate->territoryPlayer != player &&
                std::find(result.begin(), result.end(), candidate) == result.end()) {
                result.push_back(candidate);
            }
        }
    }
    return result;
}

// Each call adds one Order (or uses one Reinforcement card) and returns true;
// false means that the Human ended issuing or input was closed. The real
// GameEngine must keep calling until this method returns false.
bool HumanPlayerStrategy::issueOrder(Player* player) {
    if (player == nullptr || player->getOrdersList() == nullptr) {
        return false;
    }

    std::vector<Territory*> owned = toDefend(player);
    if (owned.empty()) {
        std::cout << "No owned territories.\n";
        return false;
    }

    const int reinforcements = player->getReinforcementPool();
    if (reinforcements > 0) {
        std::cout << "\n" << player->getName() << ": " << reinforcements
                  << " reinforcement armies must be deployed first.\n";
        Territory* target = askTerritory(owned, "Deploy destination");
        if (target == nullptr) return false;
        const int amount = askNumber("Number of armies to deploy", 1,
                                      reinforcements);
        if (amount == -1 || !player->reserveReinforcements(amount)) {
            return false;
        }
        Deploy* order = new Deploy();
        order->setContext(player, nullptr, target, amount);
        player->issueOrder(order);
        return true;
    }

    // Offer both ordinary Advance orders and hand cards. Loop on a failed
    // card selection so one unusable card does not silently end the turn.
    while (std::cin.good()) {
        std::cout << "\nHuman issuing phase - " << player->getName() << "\n"
                  << "1. Advance armies (friendly transfer or attack)\n"
                  << "2. Play a card\n"
                  << "3. Finish issuing orders\n";
        const int action = askNumber("Your choice", 1, 3);
        if (action == -1 || action == 3) return false;
        if (action == 2) {
            if (issueHumanCard(player, owned, toAttack(player))) return true;
            if (!std::cin.good()) return false;
            std::cout << "No card played. Choose another action.\n";
            continue;
        }

        std::vector<Territory*> sources;
        for (Territory* territory : owned) {
            if (territory->territoryTroopsCount >= 2) {
                sources.push_back(territory);
            }
        }
        // No legal source? Let the Human choose a card or finish instead.
        if (sources.empty()) {
            std::cout << "No owned territory has enough armies to Advance.\n";
            continue;
        }

        Territory* source = askTerritory(sources, "Advance source (leave 1 army)");
        if (source == nullptr) return false;

        std::vector<Territory*> destinations;
        for (Territory* candidate : owned) {
            if (candidate != source && isAdjacent(source, candidate)) {
                destinations.push_back(candidate);
            }
        }
        for (Territory* enemy : toAttack(player)) {
            if (isAdjacent(source, enemy) &&
                (enemy->territoryPlayer == nullptr ||
                 !player->hasNegotiatedWith(enemy->territoryPlayer))) {
                destinations.push_back(enemy);
            }
        }
        // An isolated source should not unexpectedly end the issuing phase.
        if (destinations.empty()) {
            std::cout << "No legal Advance destination from that source. "
                      << "Choose another action.\n";
            continue;
        }

        Territory* target = askTerritory(destinations, "Advance destination");
        if (target == nullptr) return false;

        const int amount = askNumber("Armies to advance", 1,
                                      source->territoryTroopsCount - 1);
        if (amount == -1) return false;
        Advance* order = new Advance();
        order->setContext(player, source, target, amount);
        player->issueOrder(order);
        return true;
    }
    return false;
}

// =========================================================================
// AGGRESSIVE PLAYER STRATEGY
// Grading sheet 1.2.2: deploys on its strongest territory, then keeps advancing to enemy territories
// until it cannot do so anymore. Grading sheet 1.3.5: own issueOrder(), toAttack() and toDefend().
// =========================================================================

namespace {

// The territories the player really owns, strongest first
std::vector<Territory*> aggressiveOwnedStrongestFirst(Player* player) {
    std::vector<Territory*> owned;
    if (player == nullptr) {
        return owned;
    }
    for (Territory* territory : player->getTerritories()) {
        if (territory != nullptr && territory->territoryPlayer == player) {
            owned.push_back(territory);
        }
    }
    std::stable_sort(owned.begin(), owned.end(), [](const Territory* first, const Territory* second) {
        return first->territoryTroopsCount > second->territoryTroopsCount;
    });
    return owned;
}

// Neighbours of the source that the player does not own. With skipPeace, the players we negotiated with
// this turn are left out because attacking them would be an illegal order.
std::vector<Territory*> aggressiveEnemyNeighbours(const Territory* source, Player* player, bool skipPeace) {
    std::vector<Territory*> enemies;
    if (source == nullptr || player == nullptr || source->territoryBordersArray == nullptr) {
        return enemies;
    }
    for (int i = 0; i < source->territoryBordersCount; ++i) {
        Territory* neighbour = source->territoryBordersArray[i];
        if (neighbour == nullptr || neighbour->territoryPlayer == player) {
            continue;
        }
        if (skipPeace && neighbour->territoryPlayer != nullptr &&
            player->hasNegotiatedWith(neighbour->territoryPlayer)) {
            continue;
        }
        if (std::find(enemies.begin(), enemies.end(), neighbour) == enemies.end()) {
            enemies.push_back(neighbour);
        }
    }
    return enemies;
}

// The enemy territory with the fewest armies (best odds for the attack)
Territory* aggressiveWeakest(const std::vector<Territory*>& enemies) {
    Territory* weakest = nullptr;
    for (Territory* enemy : enemies) {
        if (weakest == nullptr || enemy->territoryTroopsCount < weakest->territoryTroopsCount) {
            weakest = enemy;
        }
    }
    return weakest;
}

// The first step on the shortest path (through our own territories) from the source to a territory that touches
// an enemy. This moves armies from a quiet corner toward the front even when the front is several steps away.
Territory* aggressiveFrontNeighbour(const Territory* source, Player* player) {
    if (source == nullptr || player == nullptr || source->territoryBordersArray == nullptr) {
        return nullptr;
    }
    std::vector<const Territory*> visited{source};
    std::vector<const Territory*> queue{source};
    std::vector<Territory*> firstStep{nullptr}; // firstStep[i] = the neighbour of the source that leads to queue[i]
    for (std::size_t head = 0; head < queue.size(); ++head) {
        const Territory* current = queue[head];
        if (current->territoryBordersArray == nullptr) {
            continue;
        }
        for (int i = 0; i < current->territoryBordersCount; ++i) {
            Territory* neighbour = current->territoryBordersArray[i];
            if (neighbour == nullptr || neighbour->territoryPlayer != player ||
                std::find(visited.begin(), visited.end(), neighbour) != visited.end()) {
                continue;
            }
            Territory* step = (current == source) ? neighbour : firstStep[head];
            if (!aggressiveEnemyNeighbours(neighbour, player, true).empty()) {
                return step;
            }
            visited.push_back(neighbour);
            queue.push_back(neighbour);
            firstStep.push_back(step);
        }
    }
    return nullptr;
}

} // unnamed namespace

// Default constructor: a fresh strategy that remembers nothing yet
AggressivePlayerStrategy::AggressivePlayerStrategy() {
    deployBase = nullptr;
    deployedArmies = 0;
    deployedThisTurn = false;
    lastOrderCount = 0;
}

// Copy constructor (Territory pointers are not owned, so copying them is enough)
AggressivePlayerStrategy::AggressivePlayerStrategy(const AggressivePlayerStrategy& other)
    : PlayerStrategy(other) {
    deployBase = other.deployBase;
    deployedArmies = other.deployedArmies;
    deployedThisTurn = other.deployedThisTurn;
    lastOrderCount = other.lastOrderCount;
    usedSources = other.usedSources;
}

// Assignment operator
AggressivePlayerStrategy& AggressivePlayerStrategy::operator=(const AggressivePlayerStrategy& other) {
    if (this != &other) {
        PlayerStrategy::operator=(other);
        deployBase = other.deployBase;
        deployedArmies = other.deployedArmies;
        deployedThisTurn = other.deployedThisTurn;
        lastOrderCount = other.lastOrderCount;
        usedSources = other.usedSources;
    }
    return *this;
}

// Destructor: nothing is owned, so there is nothing to delete (grading sheet 1.2.10, no leaks)
AggressivePlayerStrategy::~AggressivePlayerStrategy() {
}

// Clears the memory of the previous turn
void AggressivePlayerStrategy::startNewTurn() {
    deployBase = nullptr;
    deployedArmies = 0;
    deployedThisTurn = false;
    lastOrderCount = 0;
    usedSources.clear();
}

// Issues one order per call and returns false when there is nothing left to do this turn.
// No question is ever asked to the user (grading sheet 1.2.13: computer players decide automatically).
bool AggressivePlayerStrategy::issueOrder(Player* player) {
    if (player == nullptr || player->getOrdersList() == nullptr) {
        return false;
    }
    OrdersList* orders = player->getOrdersList();

    // A new turn started if the engine gave us fresh reinforcements or emptied the OrdersList
    const bool newReinforcements = deployedThisTurn && player->getReinforcementPool() > 0;
    if (newReinforcements || orders->size() < lastOrderCount) {
        startNewTurn();
    }

    std::vector<Territory*> owned = aggressiveOwnedStrongestFirst(player);
    if (owned.empty()) {
        return false;
    }

    // Step 1: every reinforcement army goes to the strongest territory
    const int pool = player->getReinforcementPool();
    if (pool > 0) {
        Territory* strongest = owned.front();
        if (!player->reserveReinforcements(pool)) {
            return false;
        }
        Deploy* deploy = new Deploy();
        deploy->setContext(player, nullptr, strongest, pool);
        player->issueOrder(deploy);
        deployBase = strongest;
        deployedArmies = pool;
        deployedThisTurn = true;
        lastOrderCount = orders->size();
        return true;
    }

    // Step 2: advance, strongest territory first. The pending Deploy is counted because it runs before the Advances.
    auto armiesAfterDeploy = [this](const Territory* territory) {
        return territory->territoryTroopsCount + (territory == deployBase ? deployedArmies : 0);
    };
    std::stable_sort(owned.begin(), owned.end(), [&armiesAfterDeploy](const Territory* first, const Territory* second) {
        return armiesAfterDeploy(first) > armiesAfterDeploy(second);
    });

    for (Territory* source : owned) {
        if (std::find(usedSources.begin(), usedSources.end(), source) != usedSources.end()) {
            continue;
        }
        const int spareArmies = armiesAfterDeploy(source) - 1; // one army must always stay behind
        if (spareArmies < 1) {
            continue;
        }

        // Attack the weakest enemy next door; with no enemy next door, push the armies toward the front
        Territory* destination = aggressiveWeakest(aggressiveEnemyNeighbours(source, player, true));
        if (destination == nullptr) {
            destination = aggressiveFrontNeighbour(source, player);
        }
        if (destination == nullptr) {
            continue;
        }

        usedSources.push_back(source);
        Advance* advance = new Advance();
        advance->setContext(player, source, destination, spareArmies);
        player->issueOrder(advance);
        lastOrderCount = orders->size();
        return true;
    }
    return false;
}

// Territories to defend: everything we own, strongest first
std::vector<Territory*> AggressivePlayerStrategy::toDefend(Player* player) {
    return aggressiveOwnedStrongestFirst(player);
}

// Territories to attack: every enemy territory touching ours, starting with the ones next to our strongest territories
std::vector<Territory*> AggressivePlayerStrategy::toAttack(Player* player) {
    std::vector<Territory*> targets;
    for (Territory* source : aggressiveOwnedStrongestFirst(player)) {
        for (Territory* enemy : aggressiveEnemyNeighbours(source, player, false)) {
            if (std::find(targets.begin(), targets.end(), enemy) == targets.end()) {
                targets.push_back(enemy);
            }
        }
    }
    return targets;
}

// Copy used by Player's copy constructor and assignment operator
PlayerStrategy* AggressivePlayerStrategy::clone() const {
    return new AggressivePlayerStrategy(*this);
}

// Name shown when a strategy is printed
const char* AggressivePlayerStrategy::getName() const {
    return "Aggressive";
}

namespace { // for some (benevolent) strategy-specific functions
    /*
    pseudocode
    - Benevolent requires the AI to always help its weaker countries, reinforcement can go anywhere, otherwise try to maintain an "average count" of troops across the continent
    - get territories into "clusters" and try to avg them out 
    - Would be good to keep a total troops count (on every territory) divided by total territory count for an idea of the average
    - update, must use advance and deploy, advance only works on adjacent territories so must find a/the combination of territory chain allowing troop transfer from territory A to territory B (of the same cluster)
    */

    // territories owned by player, weakest first
    std::vector<Territory*> benevolentOwnedWeakestFirst(Player* player) {
        std::vector<Territory*> owned;
        if (player == nullptr) {
            return owned;
        }
        for (Territory* territory : player->getTerritories()) {
            if (territory != nullptr && territory->territoryPlayer == player) {
                owned.push_back(territory);
            }
        }
        std::stable_sort(owned.begin(), owned.end(), [](const Territory* first, const Territory* second) {
            return first->territoryTroopsCount < second->territoryTroopsCount;
        });
        return owned;
    }

    // basically a BFS to get the cluster of countries all belonging to the player, meaning troops transfer allowed
    std::vector<Territory*> benevolentTerritoryCluster(Player* player, Territory* territory) {
        std::vector<Territory*> cluster;
        // reject invalid inputs
        if (player == nullptr || territory == nullptr || territory->territoryPlayer != player) {
            return cluster;
        }

        cluster.push_back(territory); // starter territory
        for (auto i = 0; i < cluster.size(); ++i) { // size grows when new element added
            Territory* currentlyCheckedTerritory = cluster[i];
            if (currentlyCheckedTerritory->territoryBordersArray == nullptr) {
                continue;
            }
            // loop through the borders of currently checked
            for (int j = 0; j < currentlyCheckedTerritory->territoryBordersCount; ++j) {
                Territory* adjacent = currentlyCheckedTerritory->territoryBordersArray[j];
                // not null, same player, not already in cluster (find gives .end if element not found)
                if (adjacent != nullptr &&
                    adjacent->territoryPlayer == player &&
                    std::find(cluster.begin(), cluster.end(), adjacent) == cluster.end()) {
                        cluster.push_back(adjacent);
                }
            }
        }
        return cluster;
    }

    // DFS 
    namespace benevolentDFS {
        bool findRoute(Player* player, Territory* current, Territory* goal, std::vector<Territory*>& visited, std::vector<Territory*>& route) {
            if (player == nullptr || current == nullptr || goal == nullptr) {
                return false;
            }

            visited.push_back(current);
            route.push_back(current);

            if (current == goal) {
                return true;
            }

            for (int i = 0; i < current->territoryBordersCount; ++i) {
                Territory* adjacent = current->territoryBordersArray[i];
                if (adjacent == nullptr || adjacent->territoryPlayer != player) {
                    continue;
                }
                if (std::find(visited.begin(), visited.end(), adjacent) != visited.end()) {
                    continue;
                }
                if (findRoute(player, adjacent, goal, visited, route)) {
                    return true;
                }
            }

            route.pop_back();
            return false;
        }
    }

    // create stack, start territory at bottom and goal at to for transfer troops from goal to start
    std::stack<Territory*> benevolentTerritoryChain(Player* player, Territory* territoryStart, Territory* territoryGoal) {
        std::stack<Territory*> resultStack;
        if (player == nullptr || territoryStart == nullptr || territoryGoal == nullptr ||
            territoryStart->territoryPlayer != player || territoryGoal->territoryPlayer != player) {
            return resultStack;
        }

        if (territoryStart == territoryGoal) {
            resultStack.push(territoryStart);
            return resultStack;
        }

        if (isAdjacent(territoryStart, territoryGoal) || isAdjacent(territoryGoal, territoryStart)) {
            resultStack.push(territoryStart);
            resultStack.push(territoryGoal);
            return resultStack;
        }

        std::vector<Territory*> visited;
        std::vector<Territory*> route;
        if (!benevolentDFS::findRoute(player, territoryStart, territoryGoal, visited, route)) {
            return resultStack;
        }

        for (Territory* territory : route) {
            resultStack.push(territory);
        }
        return resultStack;
    }

    //copied from order.cpp
    static void transferOwnership(
        Territory* territory,
        Player* newOwner) {

        if (territory == nullptr || newOwner == nullptr) {
            return;
        }

        Player* oldOwner = territory->territoryPlayer;

        if (oldOwner == newOwner) {
            return;
        }

        if (oldOwner != nullptr) {

            // Neutral becomes Aggressive after hostile conquest.
            if (dynamic_cast<NeutralPlayerStrategy*>(
                    oldOwner->getStrategy()) != nullptr) {

                oldOwner->setStrategy(
                    new AggressivePlayerStrategy());
            }

            oldOwner->removeTerritory(territory);
        }

        territory->territoryUpdatePlayer(newOwner);

        newOwner->addTerritory(territory);
    }

} // end namespace benevolent & cheater

// Default constructor
BenevolentPlayerStrategy::BenevolentPlayerStrategy() {
    territoriesCount = 0;
    totalTroopsCount = 0;
    avgTroopsCount = 0;
    usedReinforcements = 0;
    weakestTerritory = nullptr;
    lastOrderCount = 0;
}

// Copy constructor
BenevolentPlayerStrategy::BenevolentPlayerStrategy(const BenevolentPlayerStrategy& other) : PlayerStrategy(other) {
    territoriesCount = other.territoriesCount;
    totalTroopsCount = other.totalTroopsCount;
    avgTroopsCount = other.avgTroopsCount;
    usedReinforcements = other.usedReinforcements;
    weakestTerritory = other.weakestTerritory;
    lastOrderCount = other.lastOrderCount;
    plannedAdvanceSources = other.plannedAdvanceSources;
    plannedAdvanceTargets = other.plannedAdvanceTargets;
    plannedAdvanceArmies = other.plannedAdvanceArmies;
    plannedDeployTargets = other.plannedDeployTargets;
    plannedDeployArmies = other.plannedDeployArmies;
}

// Assignment operator
BenevolentPlayerStrategy& BenevolentPlayerStrategy::operator=(const BenevolentPlayerStrategy& other) {
    if (this != &other) {
        PlayerStrategy::operator=(other);
        territoriesCount = other.territoriesCount;
        totalTroopsCount = other.totalTroopsCount;
        avgTroopsCount = other.avgTroopsCount;
        usedReinforcements = other.usedReinforcements;
        weakestTerritory = other.weakestTerritory;
        lastOrderCount = other.lastOrderCount;
        plannedAdvanceSources = other.plannedAdvanceSources;
        plannedAdvanceTargets = other.plannedAdvanceTargets;
        plannedAdvanceArmies = other.plannedAdvanceArmies;
        plannedDeployTargets = other.plannedDeployTargets;
        plannedDeployArmies = other.plannedDeployArmies;
    }
    return *this;
}

// Destructor
BenevolentPlayerStrategy::~BenevolentPlayerStrategy() {
}

std::vector<Territory*> BenevolentPlayerStrategy::toAttack(Player* player) {
    std::vector<Territory*> nothingToAttack;
    return nothingToAttack;
}

std::vector<Territory*> BenevolentPlayerStrategy::toDefend(Player* player) {
    std::vector<Territory*> territoriesWeakToStrong = benevolentOwnedWeakestFirst(player);
    return territoriesWeakToStrong;
}

// Deploy reinforcements first, then balance connected friendly territories with Advances.
bool BenevolentPlayerStrategy::issueOrder(Player* player) {
    if (player == nullptr || player->getOrdersList() == nullptr) {
        return false;
    }

    OrdersList* orders = player->getOrdersList();
    if (orders->size() < lastOrderCount) {
        plannedAdvanceSources.clear();
        plannedAdvanceTargets.clear();
        plannedAdvanceArmies.clear();
        plannedDeployTargets.clear();
        plannedDeployArmies.clear();
        usedReinforcements = 0;
    }
    lastOrderCount = orders->size();

    std::vector<Territory*> territories = toDefend(player);
    if (territories.empty()) {
        weakestTerritory = nullptr;
        usedReinforcements = 0;
        return false;
    }

    std::vector<int> simulatedTroops;
    simulatedTroops.reserve(territories.size());
    for (Territory* territory : territories) {
        simulatedTroops.push_back(territory->territoryTroopsCount);
    }

    auto territoryIndex = [&territories](Territory* territory) {
        return static_cast<std::size_t>(std::find(territories.begin(), territories.end(), territory) - territories.begin());
    };
    for (std::size_t i = 0; i < plannedAdvanceSources.size(); ++i) {
        const std::size_t sourceIndex = territoryIndex(plannedAdvanceSources[i]);
        const std::size_t targetIndex = territoryIndex(plannedAdvanceTargets[i]);
        if (sourceIndex < territories.size() && targetIndex < territories.size()) {
            simulatedTroops[sourceIndex] -= plannedAdvanceArmies[i];
            simulatedTroops[targetIndex] += plannedAdvanceArmies[i];
        }
    }

    // Include pending deployments in projected troop counts.
    for (std::size_t i = 0; i < plannedDeployTargets.size(); ++i) {
        const std::size_t index = territoryIndex(plannedDeployTargets[i]);
        if (index < simulatedTroops.size()) {
            simulatedTroops[index] += plannedDeployArmies[i];
        }
    }

    const int pool = player->getReinforcementPool();
    if (pool > 0) {
        std::vector<int> deploymentTroops = simulatedTroops;
        std::vector<int> desiredTroops = deploymentTroops;
        int unallocatedArmies = pool;
        while (unallocatedArmies > 0) {
            int lowestCount = desiredTroops.front();
            for (int count : desiredTroops) {
                lowestCount = std::min(lowestCount, count);
            }

            std::vector<std::size_t> lowestTerritories;
            int nextCount = 0;
            bool hasNextCount = false;
            for (std::size_t i = 0; i < desiredTroops.size(); ++i) {
                if (desiredTroops[i] == lowestCount) {
                    lowestTerritories.push_back(i);
                } else if (!hasNextCount || desiredTroops[i] < nextCount) {
                    nextCount = desiredTroops[i];
                    hasNextCount = true;
                }
            }

            if (hasNextCount) {
                const long long costToLevel =
                    static_cast<long long>(nextCount - lowestCount) * lowestTerritories.size();
                if (unallocatedArmies >= costToLevel) {
                    for (std::size_t index : lowestTerritories) {
                        desiredTroops[index] = nextCount;
                    }
                    unallocatedArmies -= static_cast<int>(costToLevel);
                    continue;
                }
            }

            const int armiesPerTerritory =
                unallocatedArmies / static_cast<int>(lowestTerritories.size());
            int remainder = unallocatedArmies % static_cast<int>(lowestTerritories.size());
            for (std::size_t index : lowestTerritories) {
                desiredTroops[index] += armiesPerTerritory;
                if (remainder > 0) {
                    ++desiredTroops[index];
                    --remainder;
                }
            }
            unallocatedArmies = 0;
        }

        weakestTerritory = nullptr;
        int deployAmount = 0;
        for (std::size_t i = 0; i < territories.size(); ++i) {
            const int amount = desiredTroops[i] - deploymentTroops[i];
            if (amount > 0) {
                weakestTerritory = territories[i];
                deployAmount = amount;
                break;
            }
        }
        if (weakestTerritory == nullptr || !player->reserveReinforcements(deployAmount)) {
            return false;
        }

        Deploy* deploy = new Deploy();
        deploy->setContext(player, nullptr, weakestTerritory, deployAmount);
        player->issueOrder(deploy);
        plannedDeployTargets.push_back(weakestTerritory);
        plannedDeployArmies.push_back(deployAmount);
        usedReinforcements += deployAmount;
        lastOrderCount = orders->size();
        return true;
    }

    std::vector<std::vector<Territory*>> clusters;
    std::vector<Territory*> visited;
    for (Territory* territory : territories) {
        if (std::find(visited.begin(), visited.end(), territory) != visited.end()) {
            continue;
        }
        std::vector<Territory*> cluster = benevolentTerritoryCluster(player, territory);
        visited.insert(visited.end(), cluster.begin(), cluster.end());
        clusters.push_back(cluster);
    }

    for (const std::vector<Territory*>& cluster : clusters) {
        territoriesCount = static_cast<int>(cluster.size());
        totalTroopsCount = 0;
        for (Territory* territory : cluster) {
            totalTroopsCount += simulatedTroops[territoryIndex(territory)];
        }
        avgTroopsCount = territoriesCount == 0 ? 0 : totalTroopsCount / territoriesCount;

        Territory* source = nullptr;
        Territory* target = nullptr;
        int strongestCount = -1;
        int weakestCount = 0;
        for (Territory* territory : cluster) {
            const int count = simulatedTroops[territoryIndex(territory)];
            if (source == nullptr || count > strongestCount) {
                source = territory;
                strongestCount = count;
            }
            if (target == nullptr || count < weakestCount) {
                target = territory;
                weakestCount = count;
            }
        }

        if (source == nullptr || target == nullptr || strongestCount - weakestCount <= 1) {
            continue;
        }

        std::stack<Territory*> route = benevolentTerritoryChain(player, source, target);
        std::vector<Territory*> popOrder;
        while (!route.empty()) {
            popOrder.push_back(route.top());
            route.pop();
        }
        if (popOrder.size() < 2 || popOrder.back() != source) {
            continue;
        }

        Territory* nextInChain = popOrder[popOrder.size() - 2];
        const int amount = std::min(strongestCount - 1, (strongestCount - weakestCount) / 2);
        if (nextInChain == nullptr || amount <= 0) {
            continue;
        }

        Advance* advance = new Advance();
        advance->setContext(player, source, nextInChain, amount);
        player->issueOrder(advance);
        plannedAdvanceSources.push_back(source);
        plannedAdvanceTargets.push_back(nextInChain);
        plannedAdvanceArmies.push_back(amount);
        lastOrderCount = orders->size();
        return true;
    }

    return false;
}

PlayerStrategy* BenevolentPlayerStrategy::clone() const {
    return new BenevolentPlayerStrategy(*this);
}

const char* BenevolentPlayerStrategy::getName() const {
    return "Benevolent";
}

CheaterPlayerStrategy::CheaterPlayerStrategy()
    : cheatedThisTurn(false) {
}

CheaterPlayerStrategy::CheaterPlayerStrategy(
    const CheaterPlayerStrategy& other)
    : PlayerStrategy(other),
      cheatedThisTurn(other.cheatedThisTurn) {
}

CheaterPlayerStrategy&
CheaterPlayerStrategy::operator=(
    const CheaterPlayerStrategy& other) {

    if (this != &other) {
        PlayerStrategy::operator=(other);
        cheatedThisTurn = other.cheatedThisTurn;
    }

    return *this;
}

CheaterPlayerStrategy::~CheaterPlayerStrategy() {
}

std::vector<Territory*> CheaterPlayerStrategy::toDefend(Player* player) {
    // is the same as human player one
    std::vector<Territory*> owned;
    if (player == nullptr) {
        return owned;
    }

    for (Territory* territory : player->getTerritories()) {
        if (territory != nullptr && territory->territoryPlayer == player) {
            owned.push_back(territory);
        }
    }
    return owned;
}

std::vector<Territory*> CheaterPlayerStrategy::toAttack(Player* player) {
    // is the same as human player one
    std::vector<Territory*> result;
    if (player == nullptr) {
        return result;
    }

    for (Territory* owned : toDefend(player)) {
        if (owned->territoryBordersArray == nullptr) {
            continue;
        }
        for (int i = 0; i < owned->territoryBordersCount; ++i) {
            Territory* candidate = owned->territoryBordersArray[i];
            if (candidate != nullptr && candidate->territoryPlayer != player &&
                std::find(result.begin(), result.end(), candidate) == result.end()) {
                result.push_back(candidate);
            }
        }
    }
    return result;
}

// Reset at the beginning of a new issuing phase.
void CheaterPlayerStrategy::resetForTurn() {
    cheatedThisTurn = false;
}

bool CheaterPlayerStrategy::issueOrder(Player* player) {

    // Prevent multiple conquests in the same issuing phase.
    if (player == nullptr || cheatedThisTurn) {
        return false;
    }

    cheatedThisTurn = true;

    std::vector<Territory*> territoriesToCheat =
        toAttack(player);

    for (Territory* territory : territoriesToCheat) {
        transferOwnership(territory, player);
    }

    if (!territoriesToCheat.empty()) {
        player->markConquest();
    }

    return false;
}
PlayerStrategy* CheaterPlayerStrategy::clone() const {
    return new CheaterPlayerStrategy(*this);
}

const char* CheaterPlayerStrategy::getName() const {
    return "Cheater";
}


// Neutral players skip their turn until attacked.
bool NeutralPlayerStrategy::issueOrder(Player*) {
    return false;
}

std::vector<Territory*> NeutralPlayerStrategy::toAttack(Player*) {
    return {};
}

std::vector<Territory*> NeutralPlayerStrategy::toDefend(Player*) {
    return {};
}

PlayerStrategy* NeutralPlayerStrategy::clone() const {
    return new NeutralPlayerStrategy(*this);
}

const char* NeutralPlayerStrategy::getName() const {
    return "Neutral";
}

// The four other strategies' function definitions belong to El/Yuna/Minou.
// Do not instantiate their classes until those definitions have been merged.

} // namespace Warzone