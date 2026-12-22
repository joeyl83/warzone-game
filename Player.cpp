#include <iostream>
#include <algorithm>
#include <memory>
#include <utility>

#include "Player.h"
#include "Map.h"
#include "Cards.h"
#include "Orders.h"
#include "PlayerStrategies.h"

#include <sstream>
#include <map>

using std::stringstream;
using std::map;

namespace Warzone {
    // Default Constructor
    Player::Player(){
        name = "Unknown Player";
        reinforcementPool = 0;
        playerConqueredTurn = false;
        deck = nullptr;
        strategy = nullptr;

        // Local guards avoid a leak if the second allocation throws.
        std::unique_ptr<Hand> newHand(new Hand()); // Player owns its Hand
        std::unique_ptr<OrdersList> newOrders(new OrdersList()); // Player owns its OrdersList
        hand = newHand.release();
        ordersList = newOrders.release();
    }

    //Defining the copy constuctor
    // Deep-copy owned Hand, OrdersList and PlayerStrategy.
    // Map territories and the shared Deck are NOT owned by Player.
    Player::Player(const Player& other) {
        hand = nullptr;
        ordersList = nullptr;
        strategy = nullptr;

        name = other.name;
        territories = other.territories;
        reinforcementPool = other.reinforcementPool;
        playerConqueredTurn = other.playerConqueredTurn;
        deck = other.deck;
        negotiatedPlayers = other.negotiatedPlayers;

        // Keep the cloned objects protected until ALL copies succeed.
        std::unique_ptr<Hand> newHand(
            other.hand ? new Hand(*other.hand) : nullptr);
        std::unique_ptr<OrdersList> newOrders(
            other.ordersList ? new OrdersList(*other.ordersList) : nullptr);
        std::unique_ptr<PlayerStrategy> newStrategy(
            other.strategy ? other.strategy->clone() : nullptr);

        hand = newHand.release();
        ordersList = newOrders.release();
        strategy = newStrategy.release();
    }

    // Constructor with parameters (Constructor overloading)
    Player::Player(const std::string& playerName) {
        name = playerName;
        reinforcementPool = 0;
        playerConqueredTurn = false;
        deck = nullptr;
        strategy = nullptr;

        std::unique_ptr<Hand> newHand(new Hand());
        std::unique_ptr<OrdersList> newOrders(new OrdersList());
        hand = newHand.release();
        ordersList = newOrders.release();
    }

    // Defining the assignment operator
    Player& Player::operator=(const Player& other) {
        if (this != &other) {
            Player temp(other);

            std::swap(name, temp.name);
            std::swap(territories, temp.territories);
            std::swap(hand, temp.hand);
            std::swap(ordersList, temp.ordersList);
            std::swap(reinforcementPool, temp.reinforcementPool);
            std::swap(playerConqueredTurn, temp.playerConqueredTurn);
            std::swap(deck, temp.deck);
            std::swap(negotiatedPlayers, temp.negotiatedPlayers);
            std::swap(strategy, temp.strategy);
        }

        return *this;
    }

    // Implementing the destructor (The Player owns these, so it is responsible for deleting them)
    Player::~Player(){
        delete hand;
        delete ordersList;
        delete strategy;

        hand = nullptr;
        ordersList = nullptr;
        // Territory* and Deck* are not deleted here because Player does not own them.
        strategy = nullptr;
    }

    // toDefend() method: A3 strategy decides which territories the player should defend
    //A3: Each concrete strategy decides which territories this player should defend or attack.
    std::vector<Territory*> Player::toDefend() {
        return strategy ? strategy->toDefend(this) : std::vector<Territory*>{};
    }


    // toAttack() method: A3 strategy decides which territories the player should attack
    std::vector<Territory*> Player::toAttack() {
        return strategy ? strategy->toAttack(this) : std::vector<Territory*>{};
    }

    // Adds an existing Order to the player's OrdersList
    void Player::issueOrder(Order* order) {
            if (order == nullptr) {
                return;
            }
            if (ordersList != nullptr) {
                ordersList->addOrder(order);
            } else {
                delete order;
            }
        }


    // Creates an Order and adds it to the player's OrdersList
    void Player::issueOrder(const std::string& type) {

        Order* order = nullptr;

        if (type == "deploy") {
            order = new Deploy();
        }
        else if (type == "advance") {
            order = new Advance();
        }
        else if (type == "bomb") {
            order = new Bomb();
        }
        else if (type == "blockade") {
            order = new Blockade();
        }
        else if (type == "airlift") {
            order = new Airlift();
        }
        else if (type == "negotiate") {
            order = new Negotiate();
        }
        else {
            std::cout << "Invalid order type." << std::endl;
            return;
        }

        if (ordersList != nullptr) {
            ordersList->addOrder(order);
        }
        else {
            delete order;
        }
    }

    // Issues one order of the current turn and returns true. Returns false once the player has nothing more to issue.
    // A3: Player delegates the decision to its attached strategy.
    bool Player::issueOrder() {
        return strategy? strategy->issueOrder(this): false;
    }

    // Retain A2 issuing-phase reset API for GameEngine compatibility.
    // Resets everything that only lasts for one issuing phase
    void Player::resetIssuingState() {
    // Decision-making state belongs to the strategy.
    if (strategy != nullptr) {
        strategy->resetForTurn();
        }
    }

    void Player::setDeck(Deck* newDeck) {
        deck = newDeck;
    }

    void Player::clearTerritories() {
        territories.clear();
    }

    // Defining the addTerritory() method
    void Player::addTerritory(Territory* territory){
        // Territories belong to Map; Player stores non-owning pointers only.
        // Avoid nulls and accidental duplicates.
        if (territory != nullptr &&
            std::find(territories.begin(), territories.end(), territory) == territories.end()) {
            territories.push_back(territory);
            }
    }

    // Defining the getters
    std::string Player::getName() const {
        return name;
    }
    std::vector<Territory*> Player::getTerritories() const {
        return territories;
    }

    Hand* Player::getHand() const {
        return hand;
    }

    OrdersList* Player::getOrdersList() const {
        return ordersList;
    }

    // Stream insertion operator
    std::ostream& operator<<(std::ostream& out, const Player& player) {

        out << "Player: " << player.name << std::endl;
        out << "Territories owned: "
            << player.territories.size()
            << std::endl;

        return out;  // Output will be like: PLayer:Joshua Territories owned: 3
    }

    // New Code A2

    // Method that removes Territory from a Player
    void Player::removeTerritory(Territory* territory) {
        auto it = std::remove(
            territories.begin(),
            territories.end(),
            territory
        );

        territories.erase(it, territories.end());
    }

    // Reinforcement tracking ------------------------------------------------------

    int Player::getReinforcementPool() const {
        return reinforcementPool;
    }
    void Player::setReinforcementPool(int amount) {
        reinforcementPool = std::max(0, amount); // Could be more than 0
    }

    void Player::addReinforcements(int amount) {
        if (amount > 0) {
            reinforcementPool += amount; // Adding amount
        }
    }

    // Set to true by the order execution when a territory is conquered
    void Player::setConqueredThisTurn(bool value) {
        playerConqueredTurn = value;
    }

    bool Player::reserveReinforcements(int amount) {
        if (amount <= 0 || amount > reinforcementPool) { // Checking if the player could actually get reinforcements
            return false;
        }

        reinforcementPool -= amount;
        return true;
    }


    // Diplomacy Tracking---------------------------------------------------
    void Player::addNegotiation(Player* other) {
        if (other == nullptr || other == this) { // Checking if a player is invalid or if the player is negotiating with themselves
            return;
        }

        // Searches through the vector container and checks it the player is not already in the negotation list and then just add them
        if (std::find(
                negotiatedPlayers.begin(),
                negotiatedPlayers.end(),
                other
            ) == negotiatedPlayers.end()) {

            negotiatedPlayers.push_back(other); // Adds the player at the end of the vector
        }
    }

    bool Player::hasNegotiatedWith(const Player* other) const {

        // Checking if the player was found and if the player negotiated with this player
        return std::find(
                negotiatedPlayers.begin(),
                negotiatedPlayers.end(),
                other
            ) != negotiatedPlayers.end();
        }

    void Player::clearNegotiations() {
        negotiatedPlayers.clear(); // Removing all the elements from the vector
    }


    // Conquest Tracking
    void Player::markConquest() {
        playerConqueredTurn = true;
    }

    bool Player::hasConqueredThisTurn() const {
        return playerConqueredTurn;
    }

    void Player::resetTurnFlags() {
        playerConqueredTurn = false;
        clearNegotiations();
    }

    // A3 Strategy Getter and Setters

    void Player::setStrategy(PlayerStrategy* newStrategy) {
        if (strategy == newStrategy) {
            return;
        }

        delete strategy;
        strategy = newStrategy;

        resetIssuingState();
    }

    PlayerStrategy* Player::getStrategy() const {
        return strategy;
    }


    Deck* Player::getDeck() const {
        return deck;
    }

}